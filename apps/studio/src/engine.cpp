#include "engine.hpp"

#include <algorithm>

#include "kit.hpp"

// The per-sample loops run from the ARM9's fast instruction memory as ARM
// code; everywhere else this is ordinary C++.
#if defined(NINTENDO_DS) || defined(__NDS__)
#define STUDIO_FAST_CODE __attribute__((section(".itcm.text.studio"), target("arm"), noinline))
#else
#define STUDIO_FAST_CODE
#endif

namespace studio {

namespace {

constexpr int kGainShift = 8;

/// 2^(n/12) in 16.16.
constexpr std::uint32_t kSemitones[12] = {65536, 69433, 73562,  77936,  82570,  87480,
                                          92682, 98193, 104032, 110218, 116772, 123715};

std::uint32_t stepFor(std::uint32_t baseStep, int note) {
    int octave = 0;
    int semitone = note - kBaseNote;
    while (semitone < 0) semitone += 12, --octave;
    while (semitone >= 12) semitone -= 12, ++octave;
    const auto s = static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(baseStep) * kSemitones[semitone]) >> 16);
    return octave >= 0 ? s << octave : s >> -octave;
}

}  // namespace

Engine::Engine() {
    click_ = kitClick();
    setBpm(110);
}

void Engine::setBpm(int bpm) {
    bpm_ = std::clamp(bpm, kMinBpm, kMaxBpm);
    // A 16th lasts 15 / bpm seconds; one frame is 1024 bus ticks.
    stepLength_ = kBusClock / 4 * 15 / static_cast<std::uint32_t>(bpm_);
}

void Engine::push(Command c) {
    const std::uint32_t w = commandWrite_;
    if (w - commandRead_ >= kCommands) return;
    commands_[w % kCommands] = c;
    std::atomic_signal_fence(std::memory_order_release);
    commandWrite_ = w + 1;
}

void Engine::play(const Start& start) {
    muteTape();
    push({Kind::Play, 0, 0, start});
}

void Engine::stop() {
    push({Kind::Stop, 0, 0, {}});
}
void Engine::trigger(int track, int note) {
    push({Kind::Note, static_cast<std::uint8_t>(track), static_cast<std::uint8_t>(note), {}});
}

int Engine::activeVoices() const {
    int n = 0;
    for (const Voice& v : voices_) n += v.stage != Stage::Off;
    return n;
}

void Engine::runCommands() {
    while (commandRead_ != commandWrite_) {
        const Command c = commands_[commandRead_ % kCommands];
        commandRead_ = commandRead_ + 1;
        switch (c.kind) {
            case Kind::Play:
                songStarted_ = false;
                songMode_ = c.start.song;
                step_ = (c.start.countIn ? -kCountInSteps : c.start.bar * kSteps) - 1;
                untilStep_ = 0;
                tapeUnderruns_ = 0;
                tapeGain_ = c.start.tapeGainQ12;
                tapeEnd_ = c.start.tapeEnd;
                playing_ = true;
                runs_ = runs_ + 1;
                break;
            case Kind::Stop:
                playing_ = false;
                songStarted_ = false;
                tapeEnd_ = 0;
                for (Voice& v : voices_)
                    if (v.stage != Stage::Off) v.stage = Stage::Cut;
                break;
            case Kind::Note:
                startVoice(c.track, instruments[c.track], c.note);
                break;
        }
    }
}

void Engine::fireStep() {
    const int s = step_ + 1;
    step_ = s;
    if (s < 0) {
        if (s % 4 == 0) startVoice(kTracks, click_, s == -kCountInSteps ? 72 : 60);
        return;
    }
    if (songMode_ && songEnd_ != 0 && s >= songEnd_) {
        // The last notes ring out.
        playing_ = false;
        songStarted_ = false;
        tapeEnd_ = 0;
        return;
    }
    if (!songStarted_) {
        songStart_ = rendered_ - framesTo(s);
        songStarted_ = true;
    }
    // Bars start with a new pattern; edits within a bar are heard at once.
    if (s % kSteps == 0)
        playingPattern_ = songMode_ ? song.bars[(s / kSteps) % song.length] : loopPattern_;
    const Pattern& pattern = patterns[playingPattern_];
    for (int t = 0; t < kTracks; ++t) {
        const int note = pattern.notes[t][s % kSteps];
        if (note != 0) startVoice(t, instruments[t], note);
    }
}

void Engine::startVoice(int track, const Instrument& ins, int note) {
    if (!ins.sample || ins.sample->length == 0) return;
    // A track plays one note at a time; the old one fades out within 1 ms.
    for (Voice& v : voices_)
        if (v.stage != Stage::Off && v.track == track) v.stage = Stage::Cut;
    Voice* slot = nullptr;
    for (Voice& v : voices_) {
        if (v.stage == Stage::Off) {
            slot = &v;
            break;
        }
        if (!slot || v.gain < slot->gain) slot = &v;
    }
    Voice& v = *slot;
    v = Voice{};
    v.sample = ins.sample;
    v.instrument = &ins;
    v.track = track;
    v.step = stepFor(ins.sample->baseStep, note);
    v.panL = std::min(128, 2 * (128 - ins.pan));
    v.panR = std::min(128, 2 * ins.pan);
    v.gate = ins.gate;
    if (ins.attack == 0) {
        v.stage = Stage::Decay;
        v.gain = v.target = ins.level << kGainShift;
    } else {
        v.stage = Stage::Attack;
    }
}

void Engine::controlTick(Voice& v) {
    const Instrument& ins = *v.instrument;
    v.gain = v.target;  // End of the last ramp, free of rounding.
    if (v.stage == Stage::Attack) {
        v.target += (ins.level << kGainShift) / ins.attack;
        if (v.target >= ins.level << kGainShift) {
            v.target = ins.level << kGainShift;
            v.stage = Stage::Decay;
        }
    } else if (v.stage == Stage::Decay) {
        if (ins.decayShift > 0)
            v.target -= (v.target - (ins.sustain << kGainShift)) >> ins.decayShift;
    } else if (v.stage == Stage::Release) {
        v.target -= (v.target >> ins.releaseShift) + (1 << kGainShift);
    } else if (v.stage == Stage::Cut) {
        v.target = 0;
    }
    if (v.target <= 0 && v.gain <= 0) {
        v.stage = Stage::Off;
        return;
    }
    v.target = std::max<std::int32_t>(v.target, 0);
    v.slope = (v.target - v.gain) >> 5;
    static_assert(kControl == 1 << 5);
    if (v.gate > 0 && --v.gate == 0 && v.stage != Stage::Cut) v.stage = Stage::Release;
}

STUDIO_FAST_CODE void Engine::mixVoice(Voice& v, std::int32_t* mix, int frames) {
    const std::int16_t* data = v.sample->data;
    const std::uint32_t length = v.sample->length;
    const std::uint32_t loop = v.sample->loopLength;
    std::uint32_t pos = v.pos;
    std::uint32_t frac = v.frac;
    const std::uint32_t step = v.step;
    std::int32_t gain = v.gain;
    const std::int32_t slope = v.slope;
    const std::int32_t panL = v.panL;
    const std::int32_t panR = v.panR;
    for (int i = 0; i < frames; ++i) {
        if (pos >= length) {
            if (loop == 0 || length < loop) {
                v.stage = Stage::Off;
                return;
            }
            while (pos >= length) pos -= loop;
        }
        const std::int32_t a = data[pos];
        const std::int32_t b = data[pos + 1];
        const std::int32_t s = a + (((b - a) * static_cast<std::int32_t>(frac >> 1)) >> 15);
        const std::int32_t g = (s * (gain >> kGainShift)) >> 15;
        mix[2 * i] += g * panL;
        mix[2 * i + 1] += g * panR;
        gain += slope;
        frac += step;
        pos += frac >> 16;
        frac &= 0xFFFF;
    }
    v.pos = pos;
    v.frac = frac;
    v.gain = gain;
}

STUDIO_FAST_CODE void Engine::mixTape(std::int32_t* mix, int frames) {
    const std::uint32_t written = tape.writePos();
    std::uint32_t frame = rendered_ - songStart_;
    for (int i = 0; i < frames; ++i, ++frame) {
        const std::uint32_t pos = frame >> 1;
        if (pos + 1 >= tapeEnd_) break;
        if (static_cast<std::int32_t>(written - (pos + 1)) <= 0) {
            tapeUnderruns_ = tapeUnderruns_ + 1;
            continue;
        }
        const std::int32_t a = tape.at(pos);
        const std::int32_t s = (frame & 1) != 0 ? (a + tape.at(pos + 1)) >> 1 : a;
        const std::int32_t g = ((s * tapeGain_) >> 12) * 128;
        mix[2 * i] += g;
        mix[2 * i + 1] += g;
    }
    tape.commitRead(frame >> 1);
}

STUDIO_FAST_CODE void Engine::render(std::int16_t* out, int frames) {
    runCommands();
    std::int32_t mix[2 * kControl];
    while (frames > 0) {
        if (control_ == 0)
            for (Voice& v : voices_)
                if (v.stage != Stage::Off) controlTick(v);
        if (playing_ && untilStep_ < 256) {
            fireStep();
            untilStep_ += stepLength_;
        }
        int n = std::min(frames, kControl - control_);
        if (playing_) n = std::min(n, static_cast<int>(untilStep_ >> 8));
        for (int i = 0; i < 2 * n; ++i) mix[i] = 0;
        for (Voice& v : voices_)
            if (v.stage != Stage::Off) mixVoice(v, mix, n);
        if (songStarted_ && tapeEnd_ != 0) mixTape(mix, n);
        for (int i = 0; i < 2 * n; ++i) {
            std::int32_t s = mix[i] >> 7;
            if (s > 32767) s = 32767;
            if (s < -32768) s = -32768;
            *out++ = static_cast<std::int16_t>(s);
        }
        if (playing_) untilStep_ -= static_cast<std::uint32_t>(n) << 8;
        control_ = (control_ + n) & (kControl - 1);
        rendered_ = rendered_ + static_cast<std::uint32_t>(n);
        frames -= n;
    }
}

}  // namespace studio
