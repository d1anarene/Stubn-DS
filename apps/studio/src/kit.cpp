#include "kit.hpp"

#include <initializer_list>

namespace studio {

namespace {

constexpr int kKickLength = 9000;
constexpr int kSnareLength = 6000;
constexpr int kHatLength = 2200;
constexpr int kClapLength = 6500;
constexpr int kClickLength = 1200;
constexpr int kCycle = 128;

std::int16_t gKick[kKickLength + 1];
std::int16_t gSnare[kSnareLength + 1];
std::int16_t gHat[kHatLength + 1];
std::int16_t gClap[kClapLength + 1];
std::int16_t gClick[kClickLength + 1];
std::int16_t gBass[kCycle + 1];
std::int16_t gLead[kCycle + 1];
std::int16_t gPad[8 * kCycle + 1];

Sample gSamples[8];

/// Sine by parabolas; `phase` wraps at 2^16, result is Q15.
std::int32_t sine(std::uint32_t phase) {
    const auto p = static_cast<std::int32_t>(static_cast<std::int16_t>(phase));  // -32768..32767
    const std::int32_t a = p < 0 ? -p : p;
    return ((p * ((32768 - a) >> 1)) >> 12) * 32767 >> 15;
}

struct Noise {
    std::uint32_t state = 0x2545F491;
    std::int32_t next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<std::int16_t>(state >> 16);
    }
};

/// Exponential decay, Q15 with extra precision.
struct Decay {
    std::int32_t value;
    int shift;
    std::int32_t next() {
        value -= value >> shift;
        return value >> 15;
    }
};
constexpr std::int32_t kFull = 32767 << 15;

std::int16_t clip(std::int32_t s) {
    return static_cast<std::int16_t>(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
}

/// Fades the last 256 samples and adds the guard sample.
void finish(std::int16_t* data, int length) {
    for (int i = 0; i < 256; ++i) {
        std::int16_t& s = data[length - 256 + i];
        s = static_cast<std::int16_t>((s * (255 - i)) >> 8);
    }
    data[length] = 0;
}

void makeKick() {
    Decay amp{kFull, 11};
    Decay sweep{kFull, 9};
    std::uint32_t phase = 0;
    for (int i = 0; i < kKickLength; ++i) {
        // 50 Hz, starting near 300 Hz. One Hz is 2^32 / 32728 phase units.
        const std::uint32_t hz = 50 + static_cast<std::uint32_t>((sweep.next() * 250) >> 15);
        phase += hz * 131232u;
        gKick[i] = clip((sine(phase >> 16) * amp.next()) >> 15);
    }
    finish(gKick, kKickLength);
}

void makeSnare() {
    Noise noise;
    Decay body{kFull, 9};
    Decay rattle{kFull, 10};
    std::uint32_t phase = 0;
    for (int i = 0; i < kSnareLength; ++i) {
        phase += 185 * 131232u;
        const std::int32_t tone = (sine(phase >> 16) * body.next()) >> 15;
        const std::int32_t hiss = (noise.next() * rattle.next()) >> 15;
        gSnare[i] = clip((tone >> 1) + (hiss >> 1));
    }
    finish(gSnare, kSnareLength);
}

void makeHat() {
    Noise noise;
    Decay amp{kFull, 8};
    std::int32_t last = 0;
    for (int i = 0; i < kHatLength; ++i) {
        const std::int32_t n = noise.next();
        const std::int32_t bright = (n - last) >> 1;  // High-pass
        last = n;
        gHat[i] = clip((bright * amp.next()) >> 15);
    }
    finish(gHat, kHatLength);
}

void makeClap() {
    Noise noise;
    Decay amp{kFull, 7};
    std::int32_t low = 0;
    std::int32_t band = 0;
    for (int i = 0; i < kClapLength; ++i) {
        // Three quick hits, then the longer tail.
        if (i == 330 || i == 660) amp = {kFull, 7};
        if (i == 990) amp = {kFull, 10};
        // Band-pass around 1.2 kHz (state-variable filter).
        const std::int32_t high = (noise.next() >> 1) - low - (band >> 1);
        band += high >> 2;
        low += band >> 2;
        gClap[i] = clip((clip(band * 2) * amp.next()) >> 15);
    }
    finish(gClap, kClapLength);
}

void makeClick() {
    Decay amp{kFull, 7};
    std::uint32_t phase = 0;
    for (int i = 0; i < kClickLength; ++i) {
        phase += 1000 * 131232u;
        gClick[i] = clip((sine(phase >> 16) * amp.next()) >> 15);
    }
    finish(gClick, kClickLength);
}

/// Sums harmonics into a cycle; `weight` is Q15 per harmonic.
void addHarmonic(std::int16_t* out, int length, int cycles, std::int32_t weight) {
    for (int i = 0; i < length; ++i) {
        const auto phase = static_cast<std::uint32_t>(i * cycles) * (65536u / kCycle) /
                           static_cast<std::uint32_t>(length / kCycle);
        out[i] = clip(out[i] + ((sine(phase) * weight) >> 15));
    }
}

void makeWaves() {
    for (std::int16_t& s : gBass) s = 0;
    for (std::int16_t& s : gLead) s = 0;
    for (std::int16_t& s : gPad) s = 0;
    // Few harmonics keep high notes free of aliasing.
    for (int h = 1; h <= 8; ++h) addHarmonic(gBass, kCycle, h, 16000 / h);
    for (int h = 1; h <= 9; h += 2) addHarmonic(gLead, kCycle, h, 18000 / h);
    // Eight cycles, so the fifth above (12 cycles) also loops cleanly.
    for (int h = 1; h <= 4; ++h) {
        addHarmonic(gPad, 8 * kCycle, 8 * h, 9000 / h);
        addHarmonic(gPad, 8 * kCycle, 12 * h, 6000 / h);
    }
    gBass[kCycle] = gBass[0];
    gLead[kCycle] = gLead[0];
    gPad[8 * kCycle] = gPad[0];
}

/// 261.63 Hz * 128 samples / 32728.5 Hz in 16.16.
constexpr std::uint32_t kCycleStep = 67056;

void set(int i, const std::int16_t* data, std::uint32_t length, std::uint32_t loop) {
    gSamples[i].data = data;
    gSamples[i].length = length;
    gSamples[i].loopLength = loop;
    gSamples[i].baseStep = loop != 0 ? kCycleStep : 65536;
}

}  // namespace

void buildKit() {
    if (gSamples[0].length != 0) return;
    makeKick();
    makeSnare();
    makeHat();
    makeClap();
    makeClick();
    makeWaves();
    set(0, gKick, kKickLength, 0);
    set(1, gSnare, kSnareLength, 0);
    set(2, gHat, kHatLength, 0);
    set(3, gClap, kClapLength, 0);
    set(4, gBass, kCycle, kCycle);
    set(5, gLead, kCycle, kCycle);
    set(6, gPad, 8 * kCycle, 8 * kCycle);
    set(7, gClick, kClickLength, 0);
}

Instrument kitInstrument(int track) {
    Instrument ins;
    ins.sample = &gSamples[track];
    switch (track) {
        case 0:
            ins.level = 17000;
            break;
        case 1:
            ins.level = 12500;
            break;
        case 2:
            ins.level = 8000;
            ins.pan = 78;
            break;
        case 3:
            ins.level = 10000;
            ins.pan = 50;
            break;
        case 4:
            ins.level = 9500;
            ins.attack = 2;
            ins.decayShift = 7;
            ins.sustain = 3500;
            ins.gate = 110;
            break;
        case 5:
            ins.level = 6000;
            ins.pan = 74;
            ins.attack = 3;
            ins.decayShift = 6;
            ins.sustain = 2200;
            ins.gate = 120;
            ins.releaseShift = 6;
            break;
        case 6:
            ins.level = 4500;
            ins.pan = 54;
            ins.attack = 60;
            ins.gate = 500;
            ins.releaseShift = 7;
            break;
        default:
            break;
    }
    return ins;
}

Instrument kitClick() {
    Instrument ins;
    ins.sample = &gSamples[7];
    ins.level = 16000;
    return ins;
}

int defaultNote(int track) {
    switch (track) {
        case 4:
            return 36;
        case 5:
            return 72;
        default:
            return kBaseNote;
    }
}

void clearSong(Engine& engine) {
    for (Pattern& p : engine.patterns) p = Pattern{};
    engine.song.length = 1;
    for (std::uint8_t& b : engine.song.bars) b = 0;
}

void loadDemo(Engine& engine) {
    clearSong(engine);
    const auto line = [](Pattern& p, int track, const std::uint8_t(&notes)[kSteps]) {
        for (int s = 0; s < kSteps; ++s) p.notes[track][s] = notes[s];
    };
    const auto drum = [](Pattern& p, int track, std::initializer_list<int> steps) {
        for (int s : steps) p.notes[track][s] = kBaseNote;
    };
    // A: the groove, A minor and F.
    Pattern& a = engine.patterns[0];
    drum(a, 0, {0, 4, 8, 12});
    drum(a, 1, {4, 12});
    drum(a, 2, {2, 6, 10, 14, 15});
    drum(a, 3, {12});
    line(a, 4, {33, 0, 33, 0, 0, 33, 0, 36, 29, 0, 29, 0, 0, 31, 0, 31});
    line(a, 5, {69, 0, 0, 72, 0, 0, 76, 0, 77, 0, 0, 76, 0, 74, 0, 71});
    line(a, 6, {57, 0, 0, 0, 0, 0, 0, 0, 53, 0, 0, 0, 0, 0, 0, 0});
    // B: answers with C and G, and a fill at the end.
    Pattern& b = engine.patterns[1];
    drum(b, 0, {0, 4, 8, 12});
    drum(b, 1, {4, 12, 14, 15});
    drum(b, 2, {2, 6, 10});
    drum(b, 3, {4, 12});
    line(b, 4, {36, 0, 36, 0, 0, 36, 0, 38, 31, 0, 31, 0, 0, 31, 0, 32});
    line(b, 5, {79, 0, 0, 76, 0, 0, 72, 0, 74, 0, 0, 71, 0, 74, 0, 0});
    line(b, 6, {60, 0, 0, 0, 0, 0, 0, 0, 55, 0, 0, 0, 0, 0, 0, 0});
    // C: the intro.
    Pattern& c = engine.patterns[2];
    drum(c, 0, {0, 8});
    drum(c, 2, {2, 6, 10, 14});
    line(c, 4, {33, 0, 0, 0, 0, 0, 0, 0, 29, 0, 0, 0, 0, 0, 31, 0});
    line(c, 6, {57, 0, 0, 0, 0, 0, 0, 0, 53, 0, 0, 0, 0, 0, 0, 0});
    constexpr std::uint8_t order[] = {2, 2, 0, 0, 1, 0, 1, 1};
    for (int i = 0; i < 8; ++i) engine.song.bars[i] = order[i];
    engine.song.length = 8;
}

}  // namespace studio
