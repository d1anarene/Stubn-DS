#include "app.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "kit.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/storage/file.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace studio {

namespace ui = stubn::ui;
namespace e = stubn::ui::tokens::evening;
using gfx::Align;
using gfx::Canvas;
using gfx::Color;
using gfx::Rect;
using ui::PillVariant;

namespace {

const gfx::Font& font() {
    return gfx::fonts::stubnSans();
}

constexpr int kSaveDelay = 120;          ///< Frames after the last change.
constexpr std::uint32_t kSettle = 8192;  ///< Half a second for the microphone.
constexpr std::uint32_t kPumpSamples = 4096;
constexpr int kOffsetStep = 5;
constexpr int kMaxOffset = 500;
constexpr std::uint8_t kMagic[4] = {'S', 'T', 'U', '2'};
constexpr std::size_t kSongNotes = 14;  ///< Offset of the patterns
constexpr std::size_t kPatternSize = kTracks * kSteps;
constexpr std::size_t kSongBars = kSongNotes + kPatterns * kPatternSize;
constexpr std::size_t kSongSize = kSongBars + 1 + kMaxBars + 2;
/// The prototype's file ("STU1"): the same up to one single pattern.
constexpr std::size_t kSongSizeV1 = kSongNotes + kPatternSize + 2;

constexpr Color kTrackColors[kTracks] = {e::alert, e::lamp, e::text,   e::lampDeep,
                                         e::mint,  e::sky,  e::violet, e::alert};
constexpr Color kPatternColors[kPatterns] = {e::mint,  e::sky,      e::lamp, e::violet,
                                             e::alert, e::lampDeep, e::text, e::muted};

std::string letter(int pattern) {
    return std::string(1, static_cast<char>('A' + pattern));
}

std::string noteText(int note) {
    return std::string(noteName(note % 12)) + std::to_string(note / 12 - 1);
}

std::string timeText(std::uint32_t samples) {
    const std::uint32_t tenths = samples / (kMicRate / 10);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%u:%02u.%u", static_cast<unsigned>(tenths / 600),
                  static_cast<unsigned>(tenths / 10 % 60), static_cast<unsigned>(tenths % 10));
    return buf;
}

std::int32_t gainFor(int peak) {
    // Bring the loudest moment near full scale, but at most 18 dB up.
    return peak <= 0 ? 4096 : std::clamp<std::int32_t>(28000 * 4096 / peak, 2048, 8 * 4096);
}

}  // namespace

App::App(Engine& engine, AudioDevice& device, std::string dataDir)
    : engine_(engine), device_(device), dir_(std::move(dataDir)) {
    buildKit();
    for (int t = 0; t < kTracks; ++t) brush_[t] = static_cast<std::uint8_t>(defaultNote(t));
    for (int t = 0; t < kMicTrack; ++t) engine_.instruments[t] = kitInstrument(t);
    engine_.instruments[kMicTrack] = sample_.instrument();
    loadDemo(engine_);
    if (hasCard()) {
        loadSong();
        sample_.load(path("sample.wav"));
        player_.open(path("vocal.wav"));
    }
}

// --- Song file ------------------------------------------------------------

void App::saveSong() {
    unsaved_ = 0;
    if (!hasCard()) return;
    std::uint8_t d[kSongSize] = {};
    std::memcpy(d, kMagic, 4);
    d[4] = static_cast<std::uint8_t>(lang_);
    d[5] = static_cast<std::uint8_t>(engine_.bpm());
    d[6] = vocalOn_ ? 1 : 0;
    const auto offset = static_cast<std::int16_t>(offsetMs_);
    std::memcpy(d + 8, &offset, 2);
    std::memcpy(d + 10, &vocalGain_, 4);
    for (int p = 0; p < kPatterns; ++p)
        std::memcpy(d + kSongNotes + static_cast<std::size_t>(p) * kPatternSize,
                    engine_.patterns[p].notes, kPatternSize);
    d[kSongBars] = static_cast<std::uint8_t>(engine_.song.length);
    std::memcpy(d + kSongBars + 1, engine_.song.bars, kMaxBars);
    const std::uint16_t sum = stubn::storage::checksum16({d, kSongSize - 2});
    std::memcpy(d + kSongSize - 2, &sum, 2);
    if (!stubn::storage::writeFile(path("song.dat"), d)) notice_ = Notice::CardError;
}

void App::loadSong() {
    const auto d = stubn::storage::readFile(path("song.dat"));
    const bool v1 = d.size() == kSongSizeV1;
    if (!v1 && d.size() != kSongSize) return;
    if (std::memcmp(d.data(), kMagic, 3) != 0 || d[3] != (v1 ? '1' : '2')) return;
    std::uint16_t sum;
    std::memcpy(&sum, d.data() + d.size() - 2, 2);
    if (sum != stubn::storage::checksum16({d.data(), d.size() - 2})) return;
    if (d[4] < static_cast<int>(Language::Count)) lang_ = static_cast<Language>(d[4]);
    engine_.setBpm(d[5]);
    std::int16_t offset;
    std::memcpy(&offset, d.data() + 8, 2);
    vocalOn_ = d[6] != 0;
    offsetMs_ = std::clamp(int{offset}, -kMaxOffset, kMaxOffset);
    std::int32_t gain;
    std::memcpy(&gain, d.data() + 10, 4);
    vocalGain_ = std::clamp<std::int32_t>(gain, 2048, 8 * 4096);
    clearSong(engine_);
    const std::uint8_t* note = d.data() + kSongNotes;
    for (int p = 0; p < (v1 ? 1 : kPatterns); ++p)
        for (auto& track : engine_.patterns[p].notes)
            for (std::uint8_t& n : track) {
                n = *note >= kLowestNote && *note <= kHighestNote ? *note : std::uint8_t{0};
                ++note;
            }
    if (v1) return;
    engine_.song.length = std::clamp(int{d[kSongBars]}, 1, kMaxBars);
    for (std::size_t i = 0; i < kMaxBars; ++i) {
        const std::uint8_t p = d[kSongBars + 1 + i];
        engine_.song.bars[i] = p < kPatterns ? p : std::uint8_t{0};
    }
}

// --- Input ----------------------------------------------------------------

Redraw App::update(const ui::InputFrame& in) {
    dirty_ = {};
    ++tick_;
    const bool locked = mic_ != Mic::Off;  // Stay on the page while recording.
    if (!locked) {
        if (in.isPressed(ui::kButtonSelect))
            setPage(
                static_cast<Page>((static_cast<int>(page_) + 1) % static_cast<int>(Page::Count)));
        for (int i = 0; i < static_cast<int>(Page::Count); ++i)
            if (in.touchPressed && tab(i).contains(in.touch)) setPage(static_cast<Page>(i));
    }
    switch (page_) {
        case Page::Beat:
            updateBeat(in);
            break;
        case Page::Song:
            updateSong(in);
            break;
        case Page::Sample:
            updateSample(in);
            break;
        case Page::Vocal:
            updateVocal(in);
            break;
        case Page::Setup:
            updateSetup(in);
            break;
        case Page::Count:
            break;
    }
    if (in.isPressed(ui::kButtonStart)) togglePlay();
    updateMic();
    pumpCard();

    if (wantPlay_ && mic_ == Mic::Off && engine_.runs() != runBefore_ && !engine_.playing()) {
        wantPlay_ = false;  // The song reached its end.
        tapeOn_ = false;
        all();
    }
    const int step = engine_.playing() ? engine_.step() : -100;
    if (step != shownStep_) {
        shownStep_ = step;
        dirty_.top = true;
    }
    // Meters and clocks at 15 frames a second.
    if (tick_ % 4 == 0 && (mic_ != Mic::Off || page_ == Page::Vocal)) dirty_.top = true;
    if (tick_ % 30 == 0 && page_ == Page::Setup) dirty_.top = true;
    // The card is busy enough during a take.
    if (unsaved_ > 0 && mic_ == Mic::Off && ++unsaved_ > kSaveDelay) saveSong();
    return dirty_;
}

void App::setPage(Page p) {
    if (p == page_) return;
    page_ = p;
    confirm_ = -1;
    notice_ = Notice::None;
    all();
}

void App::updateBeat(const ui::InputFrame& in) {
    if (in.touchPressed) {
        for (int t = 0; t < kTracks; ++t)
            if (trackButton(t).contains(in.touch)) {
                selectTrack(t);
                if (!engine_.playing()) engine_.trigger(t, brush_[t]);
            }
        for (int s = 0; s < kSteps; ++s)
            if (stepButton(s).contains(in.touch)) {
                cursor_ = s;
                toggleStep(s);
            }
        if (noteDown().contains(in.touch)) changeNote(-1);
        if (noteUp().contains(in.touch)) changeNote(1);
        if (tempoDown().contains(in.touch)) changeTempo(-1);
        if (tempoUp().contains(in.touch)) changeTempo(1);
        if (playButton().contains(in.touch)) togglePlay();
        if (clearButton().contains(in.touch)) clearTrack();
        if (patternDown().contains(in.touch)) selectPattern(pattern_ - 1);
        if (patternUp().contains(in.touch)) selectPattern(pattern_ + 1);
    }
    if (in.isHeld(ui::kButtonB)) {
        if (in.isRepeated(ui::kButtonLeft)) changeTempo(-1);
        if (in.isRepeated(ui::kButtonRight)) changeTempo(1);
        if (in.isPressed(ui::kButtonA)) clearTrack();
        if (in.isPressed(ui::kButtonL)) selectPattern(pattern_ - 1);
        if (in.isPressed(ui::kButtonR)) selectPattern(pattern_ + 1);
        if (in.isPressed(ui::kButtonDown)) copyPattern();
        if (in.isPressed(ui::kButtonUp)) pastePattern();
        return;
    }
    const int before = cursor_;
    if (in.isRepeated(ui::kButtonLeft)) cursor_ = (cursor_ + kSteps - 1) % kSteps;
    if (in.isRepeated(ui::kButtonRight)) cursor_ = (cursor_ + 1) % kSteps;
    if (in.isPressed(ui::kButtonUp | ui::kButtonDown)) cursor_ = (cursor_ + 8) % kSteps;
    if (cursor_ != before) all();
    if (in.isPressed(ui::kButtonA)) toggleStep(cursor_);
    if (in.isRepeated(ui::kButtonX)) changeNote(1);
    if (in.isRepeated(ui::kButtonY)) changeNote(-1);
    if (in.isPressed(ui::kButtonL)) selectTrack((track_ + kTracks - 1) % kTracks);
    if (in.isPressed(ui::kButtonR)) selectTrack((track_ + 1) % kTracks);
}

void App::selectTrack(int t) {
    track_ = t;
    all();
}

void App::toggleStep(int s) {
    std::uint8_t& n = shown().notes[track_][s];
    n = n != 0 ? std::uint8_t{0} : brush_[track_];
    if (n != 0 && !engine_.playing()) engine_.trigger(track_, n);
    songChanged();
}

void App::changeNote(int delta) {
    std::uint8_t& n = shown().notes[track_][cursor_];
    const int from = n != 0 ? n : brush_[track_];
    brush_[track_] = static_cast<std::uint8_t>(std::clamp(from + delta, kLowestNote, kHighestNote));
    if (n != 0) n = brush_[track_];
    if (!engine_.playing()) engine_.trigger(track_, brush_[track_]);
    songChanged();
}

void App::changeTempo(int delta) {
    engine_.setBpm(engine_.bpm() + delta);
    songChanged();
}

void App::clearTrack() {
    for (std::uint8_t& n : shown().notes[track_]) n = 0;
    songChanged();
}

void App::selectPattern(int p) {
    pattern_ = (p + kPatterns) % kPatterns;
    engine_.setLoopPattern(pattern_);
    all();
}

void App::copyPattern() {
    copied_ = shown();
    hasCopy_ = true;
}

void App::pastePattern() {
    if (!hasCopy_) return;
    shown() = copied_;
    songChanged();
}

void App::start(Start what, int bar) {
    Engine::Start s;
    s.song = what != Start::Loop;
    s.countIn = what == Start::Take;
    s.bar = bar;
    s.tapeGainQ12 = vocalGain_;
    startBar_ = bar;
    tapeOn_ = what == Start::Song && vocalOn_ && player_.length() > 0;
    if (tapeOn_) s.tapeEnd = player_.prepare(offsetSamples(), engine_.framesTo(bar * kSteps) / 2);
    engine_.setLoopPattern(pattern_);
    runBefore_ = engine_.runs();
    recordingTake_ = what == Start::Take;
    updateSongEnd();
    engine_.play(s);
    wantPlay_ = true;
    all();
}

/// The song plays through once. It goes on from the top while a take is
/// recorded, or up to the bar in which a longer vocal ends.
void App::updateSongEnd() {
    int bars = engine_.song.length;
    if (tapeOn_) {
        const std::uint32_t bar = engine_.framesTo(kSteps) / kFramesPerMicSample;
        bars = std::max(bars, static_cast<int>((player_.endWith(offsetSamples()) - 1) / bar) + 1);
    }
    engine_.setSongEnd(recordingTake_ ? 0 : bars * kSteps);
}

void App::stopSong() {
    engine_.stop();
    wantPlay_ = false;
    tapeOn_ = false;
    all();
}

void App::togglePlay() {
    if (mic_ == Mic::Arming || mic_ == Mic::Vocal) {
        finishVocal();
    } else if (wantPlay_) {
        stopSong();
    } else if (page_ == Page::Song) {
        start(Start::Song, bar_ < engine_.song.length ? bar_ : 0);
    } else {
        start(page_ == Page::Vocal ? Start::Song : Start::Loop);
    }
}

// --- Song -------------------------------------------------------------------

void App::updateSong(const ui::InputFrame& in) {
    const auto hit = [&](const Rect& r) { return in.touchPressed && r.contains(in.touch); };
    const int first = bar_ / kBarsShown * kBarsShown;
    for (int i = 0; i < kBarsShown; ++i)
        if (hit(barButton(i))) {
            moveBar(first + i);
            break;
        }
    for (int p = 0; p < kPatterns; ++p)
        if (hit(letterButton(p))) {
            setBar(p);
            moveBar(bar_ + 1);  // Ready for the next one: tap a song together.
            break;
        }
    if (in.isRepeated(ui::kButtonLeft)) moveBar(bar_ - 1);
    if (in.isRepeated(ui::kButtonRight)) moveBar(bar_ + 1);
    if (in.isRepeated(ui::kButtonUp)) moveBar(bar_ - 8);
    if (in.isRepeated(ui::kButtonDown)) moveBar(bar_ + 8);
    if (in.isPressed(ui::kButtonL)) moveBar(0);
    if (in.isPressed(ui::kButtonR)) moveBar(kMaxBars);
    const int here = bar_ < engine_.song.length ? engine_.song.bars[bar_] : -1;
    if (in.isRepeated(ui::kButtonX)) setBar((here + 1) % kPatterns);
    if (in.isRepeated(ui::kButtonY)) setBar(here <= 0 ? kPatterns - 1 : here - 1);
    if (in.isPressed(ui::kButtonA) || hit(barInsert())) insertBar();
    if (in.isPressed(ui::kButtonB) || hit(barDelete())) deleteBar();
    if (hit(songPlay())) togglePlay();
    if (hit(barPage())) moveBar(first == 0 ? kBarsShown : 0);
}

void App::moveBar(int to) {
    // One place after the last bar, to append there.
    bar_ = std::clamp(to, 0, std::min(int{engine_.song.length}, kMaxBars - 1));
    all();
}

void App::setBar(int pattern) {
    engine_.song.bars[bar_] = static_cast<std::uint8_t>(pattern);
    if (bar_ == engine_.song.length) engine_.song.length = bar_ + 1;
    updateSongEnd();
    songChanged();
}

void App::insertBar() {
    Arrangement& a = engine_.song;
    const int n = a.length;
    if (n == kMaxBars) return;
    // A copy of the bar under the cursor; at the end, of the last bar.
    const std::uint8_t p = a.bars[std::min(bar_, n - 1)];
    for (int i = n; i > bar_; --i) a.bars[i] = a.bars[i - 1];
    a.bars[bar_] = p;
    a.length = n + 1;
    moveBar(bar_ + 1);
    updateSongEnd();
    songChanged();
}

void App::deleteBar() {
    Arrangement& a = engine_.song;
    const int n = a.length;
    if (n == 1 || bar_ >= n) {
        moveBar(bar_ - 1);
        return;
    }
    a.length = n - 1;
    for (int i = bar_; i < n - 1; ++i) a.bars[i] = a.bars[i + 1];
    moveBar(bar_);
    updateSongEnd();
    songChanged();
}

// --- Sampler ----------------------------------------------------------------

void App::playPad(int pad) {
    pad_ = pad;
    if (mic_ == Mic::Off) engine_.trigger(kMicTrack, (octave_ + 1) * 12 + pad);
    all();
}

void App::updateSample(const ui::InputFrame& in) {
    if (in.touchPressed) {
        for (int i = 0; i < 12; ++i)
            if (padButton(i).contains(in.touch)) playPad(i);
        if (sampleRecord().contains(in.touch)) toggleSampling();
    }
    const auto octave = [&](int d) {
        octave_ = std::clamp(octave_ + d, 2, 6);
        all();
    };
    if (in.isPressed(ui::kButtonL) || (in.touchPressed && octaveDown().contains(in.touch)))
        octave(-1);
    if (in.isPressed(ui::kButtonR) || (in.touchPressed && octaveUp().contains(in.touch))) octave(1);
    const int before = pad_;
    if (in.isRepeated(ui::kButtonLeft)) pad_ = (pad_ + 11) % 12;
    if (in.isRepeated(ui::kButtonRight)) pad_ = (pad_ + 1) % 12;
    if (in.isPressed(ui::kButtonUp | ui::kButtonDown)) pad_ = (pad_ + 6) % 12;
    if (pad_ != before) all();
    if (in.isPressed(ui::kButtonA)) playPad(pad_);
    if (in.isPressed(ui::kButtonX)) toggleSampling();
}

void App::toggleSampling() {
    all();
    if (mic_ == Mic::Sampling) {
        capture_.end();
        device_.stopMic();
        mic_ = Mic::Off;
        const std::uint32_t n = std::min(sample_.space(), capture_.available());
        sample_.recorded(capture_.read(sample_.writeBuffer(), n));
        lost_ += capture_.lost();
        if (!sample_.finishRecording()) {
            notice_ = Notice::Quiet;
            // Keep the sample of last time, if there is one.
            if (hasCard()) sample_.load(path("sample.wav"));
            return;
        }
        notice_ = Notice::Ready;
        if (hasCard() && !sample_.save(path("sample.wav"))) notice_ = Notice::CardError;
        return;
    }
    if (mic_ != Mic::Off) return;
    sample_.beginRecording();
    capture_.beginFree(kSettle);
    if (!device_.startMic(capture_)) {
        capture_.end();
        notice_ = Notice::NoMic;
        if (hasCard()) sample_.load(path("sample.wav"));
        return;
    }
    notice_ = Notice::None;
    mic_ = Mic::Sampling;
}

// --- Vocal track --------------------------------------------------------------

void App::updateVocal(const ui::InputFrame& in) {
    const auto hit = [&](const Rect& r) { return in.touchPressed && r.contains(in.touch); };
    if (in.isPressed(ui::kButtonX) || hit(vocalRecord())) toggleVocalTake();
    if (hit(vocalPlay())) togglePlay();
    if (mic_ != Mic::Off) return;
    if (in.isPressed(ui::kButtonA) || hit(vocalToggle())) {
        vocalOn_ = !vocalOn_;
        songChanged();
        if (wantPlay_ && engine_.playingSong()) start(Start::Song, startBar_);
    }
    if (in.isRepeated(ui::kButtonLeft) || hit(offsetDown())) setOffset(offsetMs_ - kOffsetStep);
    if (in.isRepeated(ui::kButtonRight) || hit(offsetUp())) setOffset(offsetMs_ + kOffsetStep);
}

void App::setOffset(int ms) {
    offsetMs_ = std::clamp(ms, -kMaxOffset, kMaxOffset);
    songChanged();
    if (tapeOn_) start(Start::Song, startBar_);
}

void App::toggleVocalTake() {
    all();
    if (mic_ == Mic::Arming || mic_ == Mic::Vocal) {
        finishVocal();
        return;
    }
    if (mic_ != Mic::Off || !hasCard()) return;
    engine_.muteTape();
    player_.close();  // The new take replaces the old file.
    if (!writer_.open(path("vocal.wav"), kMicRate)) {
        writer_.close();
        notice_ = Notice::CardError;
        return;
    }
    capture_.end();
    if (!device_.startMic(capture_)) {
        writer_.close();
        notice_ = Notice::NoMic;
        return;
    }
    notice_ = Notice::None;
    vocalPeak_ = 0;
    mic_ = Mic::Arming;
    start(Start::Take);
}

void App::finishVocal() {
    capture_.end();
    device_.stopMic();
    mic_ = Mic::Off;
    lost_ += capture_.lost();
    std::int16_t buf[256];
    while (const std::uint32_t n = capture_.read(buf, 256)) {
        for (std::uint32_t i = 0; i < n; ++i)
            vocalPeak_ = std::max(vocalPeak_, std::abs(int{buf[i]}));
        if (!writer_.append(buf, n)) break;
    }
    if (!writer_.close()) notice_ = Notice::CardError;
    vocalGain_ = gainFor(vocalPeak_);
    vocalOn_ = true;
    player_.open(path("vocal.wav"));
    stopSong();
    songChanged();
}

// --- Every frame ----------------------------------------------------------------

void App::updateMic() {
    if (mic_ == Mic::Off) return;
    level_ = std::max(capture_.takePeak(), level_ - level_ / 4);
    if (mic_ == Mic::Arming) {
        // Only once the count-in runs: until then the engine may still report
        // the previous song.
        if (engine_.runs() == runBefore_) return;
        capture_.beginWithSong(engine_);
        mic_ = Mic::Vocal;
    } else if (mic_ == Mic::Sampling) {
        const std::uint32_t n = std::min(sample_.space(), capture_.available());
        sample_.recorded(capture_.read(sample_.writeBuffer(), n));
        if (sample_.space() == 0) toggleSampling();
    }
}

void App::pumpCard() {
    const std::uint32_t before = device_.playedFrames();
    bool worked = false;
    if (mic_ == Mic::Vocal) {
        static std::int16_t buf[2048];
        std::uint32_t budget = kPumpSamples;
        while (budget > 0 && capture_.available() >= 2048) {
            const std::uint32_t n = capture_.read(buf, 2048);
            for (std::uint32_t i = 0; i < n; ++i)
                vocalPeak_ = std::max(vocalPeak_, std::abs(int{buf[i]}));
            worked = true;
            budget -= n;
            if (!writer_.append(buf, n)) {
                finishVocal();
                notice_ = Notice::CardError;
                return;
            }
        }
        if (writer_.length() >= kMaxVocal) finishVocal();
    } else if (tapeOn_) {
        player_.pump(kPumpSamples);
        worked = true;
    }
    if (worked) cardSlowest_ = std::max(cardSlowest_, device_.playedFrames() - before);
}

// --- Setup ------------------------------------------------------------------------

void App::updateSetup(const ui::InputFrame& in) {
    const int before = setupFocus_;
    if (in.isRepeated(ui::kButtonUp)) setupFocus_ = (setupFocus_ + kSetupItems - 1) % kSetupItems;
    if (in.isRepeated(ui::kButtonDown)) setupFocus_ = (setupFocus_ + 1) % kSetupItems;
    if (setupFocus_ != before) {
        confirm_ = -1;
        all();
    }
    if (in.isPressed(ui::kButtonA)) setupAction(setupFocus_);
    for (int i = 0; i < kSetupItems; ++i)
        if (in.touchPressed && setupItem(i).contains(in.touch)) {
            setupFocus_ = i;
            setupAction(i);
        }
}

void App::setupAction(int item) {
    // These two replace the song: ask once.
    if (item >= 3 && confirm_ != item) {
        confirm_ = item;
        all();
        return;
    }
    confirm_ = -1;
    if (item == 0) {
        lang_ = static_cast<Language>((static_cast<int>(lang_) + 1) %
                                      static_cast<int>(Language::Count));
        songChanged();
    } else if (item == 1) {
        copyPattern();
        setPage(Page::Beat);
    } else if (item == 2) {
        pastePattern();
        setPage(Page::Beat);
    } else {
        if (item == 3)
            clearSong(engine_);
        else
            loadDemo(engine_);
        selectPattern(0);
        bar_ = 0;
        updateSongEnd();
        songChanged();
        setPage(Page::Beat);
    }
}

// --- Drawing ------------------------------------------------------------------------

void App::draw(Canvas& top, Canvas& bottom, Redraw what) {
    if (what.top) drawTop(top);
    if (what.bottom) drawBottom(bottom);
}

void App::drawTop(Canvas& c) const {
    c.clear(e::night);
    gfx::drawText(c, font(), "Stubn Studio", 6, 5, e::mint);
    const std::string bpm = std::to_string(engine_.bpm()) + " BPM";
    gfx::drawTextIn(c, font(), bpm, {150, 2, 100, 16}, e::lamp, Align::Right);
    c.hline(0, 20, gfx::kScreenWidth, e::line);
    switch (page_) {
        case Page::Beat:
            drawTopBeat(c);
            break;
        case Page::Song:
            drawTopSong(c);
            break;
        case Page::Sample:
            drawTopSample(c);
            break;
        case Page::Vocal:
            drawTopVocal(c);
            break;
        default:
            drawTopSetup(c);
            break;
    }
}

void App::drawTopBeat(Canvas& c) const {
    constexpr int kLeft = 40;
    constexpr int kTop = 24;
    constexpr int kCellW = 13;
    constexpr int kCellH = 16;
    gfx::drawTextIn(c, font(), "Pattern " + letter(pattern_), {90, 2, 90, 16},
                    kPatternColors[pattern_]);
    const bool here = shownStep_ >= 0 && engine_.playingPattern() == pattern_;
    const int now = here ? shownStep_ % kSteps : -1;
    for (int t = 0; t < kTracks; ++t) {
        const int y = kTop + t * kCellH;
        gfx::drawText(c, font(), trackName(t), 6, y + 3, t == track_ ? e::text : e::muted);
        for (int s = 0; s < kSteps; ++s) {
            const int note = shown().notes[t][s];
            const Rect r{kLeft + s * kCellW, y, kCellW - 1, kCellH - 2};
            c.fillRect(r, s % 8 < 4 ? e::raised : e::line);
            if (note != 0) {
                // Higher notes sit higher in the cell.
                const int h = isPitched(t) ? 5 : r.h;
                const int rise =
                    isPitched(t) ? (note - kLowestNote) * (r.h - h) / (kHighestNote - kLowestNote)
                                 : 0;
                c.fillRect({r.x, r.bottom() - h - rise, r.w, h}, kTrackColors[t]);
            }
            if (t == track_ && s == cursor_) c.strokeRect(r, e::mint);
        }
    }
    if (now >= 0)
        c.strokeRect({kLeft + now * kCellW - 1, kTop - 2, kCellW + 1, kTracks * kCellH + 2},
                     e::text);
    gfx::drawText(c, font(), tr(lang_, Text::HintBeat1), 6, 156, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintBeat2), 6, 168, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintBeat3), 6, 180, e::muted);
}

void App::drawTopSong(Canvas& c) const {
    const int length = engine_.song.length;
    const bool running = shownStep_ >= 0 && engine_.playingSong();
    const int bar = running ? (shownStep_ / kSteps) % length : std::min(bar_, length - 1);
    const int p = engine_.song.bars[bar];
    gfx::drawTextIn(c, font(), letter(p), {0, 28, 256, 44}, kPatternColors[p], Align::Center, 5);
    const std::string where = std::string(tr(lang_, Text::Bar)) + " " + std::to_string(bar + 1) +
                              " / " + std::to_string(length);
    gfx::drawTextIn(c, font(), where, {0, 78, 256, 14}, e::text);

    // The whole song, and the vocal below it, on one time scale.
    const std::uint32_t barFrames = engine_.framesTo(kSteps);
    const std::uint32_t vocalEnd = player_.endWith(offsetSamples()) * kFramesPerMicSample;
    const int vocalSteps = static_cast<int>(vocalEnd / (barFrames / kSteps));
    const int total = std::max(length * kSteps, vocalSteps);
    constexpr Rect kLine{8, 100, 240, 18};
    const auto x = [&](int step) { return kLine.x + step * kLine.w / total; };
    for (int s = 0; s < total; s += kSteps) {
        const int b = s / kSteps;
        const int q = engine_.song.bars[b % length];
        const int left = x(s);
        const int w = std::max(x(std::min(s + kSteps, total)) - left - 1, 1);
        // Repeats under a longer vocal are drawn thinner.
        const int inset = b < length ? 0 : 6;
        c.fillRect({left, kLine.y + inset, w, kLine.h - 2 * inset}, kPatternColors[q]);
    }
    if (vocalSteps > 0) {
        gfx::drawText(c, font(), tr(lang_, vocalOn_ ? Text::VocalOn : Text::VocalOff), 8, 134,
                      e::muted);
        c.fillRect({kLine.x, 122, std::max(x(vocalSteps) - kLine.x, 1), 8},
                   vocalOn_ ? e::alert : e::line);
    }
    if (running) c.vline(std::min(x(shownStep_), kLine.right() - 1), kLine.y - 4, 38, e::text);
    // Bars are at most four seconds: the sum fits 32 bits.
    const std::string time =
        timeText(barFrames / kFramesPerMicSample * static_cast<std::uint32_t>(length));
    gfx::drawTextIn(c, font(), time, {178, 132, 70, 14}, e::lamp, Align::Right);
    gfx::drawText(c, font(), tr(lang_, Text::HintSong1), 6, 156, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintSong2), 6, 168, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintSong3), 6, 180, e::muted);
}

void App::drawMeter(Canvas& c, const Rect& r) const {
    c.fillRect(r, e::raised);
    const int w = level_ * r.w / 32768;
    c.fillRect({r.x, r.y, w, r.h}, w > r.w * 9 / 10 ? e::alert : e::mint);
}

void App::drawTopSample(Canvas& c) const {
    const Rect box{8, 30, MicSample::kColumns, 96};
    c.fillRect(box, e::raised);
    const int mid = box.y + box.h / 2;
    c.hline(box.x, mid, box.w, e::line);
    Text status = Text::SampleEmpty;
    if (mic_ == Mic::Sampling) {
        const std::uint32_t n = sample_.recordedLength();
        status = n == 0 ? Text::GetReady : Text::Recording;
        c.fillRect(
            {box.x, box.bottom() - 6,
             static_cast<int>(n * static_cast<std::uint32_t>(box.w) / MicSample::kMaxLength), 6},
            e::alert);
        drawMeter(c, {box.x + 20, mid - 8, box.w - 40, 16});
    } else if (!sample_.empty()) {
        status = Text::SampleReady;
        for (int x = 0; x < MicSample::kColumns; ++x) {
            const int h = sample_.overview()[x] * 44 / 127;
            c.vline(box.x + x, mid - h, 2 * h + 1, e::sky);
        }
    }
    if (notice_ == Notice::Quiet) status = Text::SampleQuiet;
    if (notice_ == Notice::NoMic) status = Text::NoMic;
    if (notice_ == Notice::CardError) status = Text::CardError;
    const Color color = mic_ != Mic::Off || notice_ >= Notice::NoMic ? e::alert : e::text;
    gfx::drawText(c, font(), tr(lang_, status), 8, 132, color);
    const std::uint32_t length =
        mic_ == Mic::Sampling ? sample_.recordedLength() : sample_.length();
    if (length > 0)
        gfx::drawTextIn(c, font(), timeText(length), {190, 130, 58, 14}, e::lamp, Align::Right);
    gfx::drawText(c, font(), tr(lang_, Text::HintSample2), 8, 150, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintSample1), 6, 178, e::muted);
}

void App::drawTopVocal(Canvas& c) const {
    Text status = Text::VocalEmpty;
    std::uint32_t length = player_.length();
    if (mic_ == Mic::Arming || (mic_ == Mic::Vocal && !engine_.songStarted())) {
        status = Text::CountIn;
        length = 0;
        if (engine_.step() < 0 && engine_.step() >= -kSteps) {
            const std::string beat = std::to_string((engine_.step() + kSteps) / 4 + 1);
            gfx::drawTextIn(c, font(), beat, {0, 30, 256, 44}, e::lamp, Align::Center, 4);
        }
    } else if (mic_ == Mic::Vocal) {
        status = Text::Recording;
        length = writer_.length();
    } else if (length > 0) {
        status = Text::VocalReady;
        if (engine_.songStarted()) {
            const std::uint32_t pos = (engine_.rendered() - engine_.songStart()) / 2;
            length = std::min(pos, length);
        }
    }
    if (length > 0)
        gfx::drawTextIn(c, font(), timeText(length), {0, 30, 256, 44},
                        mic_ == Mic::Vocal ? e::alert : e::text, Align::Center, 3);
    if (mic_ != Mic::Off) drawMeter(c, {20, 80, 216, 14});
    if (!hasCard()) status = Text::NoCard;
    if (notice_ == Notice::NoMic) status = Text::NoMic;
    if (notice_ == Notice::CardError) status = Text::CardError;
    gfx::drawTextIn(c, font(), tr(lang_, status), {0, 100, 256, 16}, e::text);
    const std::string tip = gfx::wrapText(font(), tr(lang_, Text::Headphones), 232);
    gfx::drawText(c, font(), tip, 12, 126, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintVocal1), 6, 166, e::muted);
    gfx::drawText(c, font(), tr(lang_, Text::HintVocal2), 6, 178, e::muted);
}

void App::drawTopSetup(Canvas& c) const {
    const AudioDevice::Stats s = device_.stats();
    const auto row = [&](int i, Text label, const std::string& value) {
        const int y = 34 + i * 24;
        gfx::drawText(c, font(), tr(lang_, label), 8, y, e::muted);
        gfx::drawTextIn(c, font(), value, {168, y - 3, 80, 16}, e::text, Align::Right);
    };
    row(0, Text::Console, s.dsiMode ? "DSi" : "DS");
    row(1, Text::SoundLoad, std::to_string(s.load) + "% (" + std::to_string(s.maxLoad) + "%)");
    row(2, Text::CardSlowest, std::to_string(cardSlowest_ * 1000 / kOutputRate) + " ms");
    row(3, Text::Dropouts, std::to_string(engine_.tapeUnderruns()) + " / " + std::to_string(lost_));
    gfx::drawText(c, font(), tr(lang_, Text::HintSetup), 6, 178, e::muted);
}

void App::drawBottom(Canvas& c) const {
    c.clear(e::night);
    constexpr Text kTabs[] = {Text::TabBeat, Text::TabSong, Text::TabSample, Text::TabVocal,
                              Text::TabSetup};
    for (int i = 0; i < static_cast<int>(Page::Count); ++i) {
        const bool here = static_cast<int>(page_) == i;
        ui::drawPill(c, tab(i), tr(lang_, kTabs[i]),
                     here               ? PillVariant::Primary
                     : mic_ != Mic::Off ? PillVariant::Quiet
                                        : PillVariant::Secondary,
                     {});
    }
    const auto pill = [&](const Rect& r, std::string_view label, bool primary = false,
                          bool focused = false) {
        ui::drawPill(c, r, label, primary ? PillVariant::Primary : PillVariant::Secondary,
                     {focused, false});
    };
    const auto value = [&](const Rect& left, const Rect& right, const std::string& text) {
        pill(left, "-");
        pill(right, "+");
        gfx::drawTextIn(c, font(), text, {left.right(), left.y, right.x - left.right(), left.h},
                        e::text);
    };
    const Text playText = wantPlay_ ? Text::Stop : Text::Play;
    if (page_ == Page::Beat) {
        for (int t = 0; t < kTracks; ++t) {
            const Rect r = trackButton(t);
            c.fillRoundRect(r, 5, t == track_ ? kTrackColors[t] : e::raised);
            gfx::drawTextIn(c, font(), trackName(t), r, t == track_ ? e::night : e::text);
        }
        for (int s = 0; s < kSteps; ++s) {
            const Rect r = stepButton(s);
            const int note = shown().notes[track_][s];
            if (s == cursor_) c.fillRoundRect(r.inset(-1), 6, e::text);
            c.fillRoundRect(r, 5,
                            note != 0   ? kTrackColors[track_]
                            : s % 8 < 4 ? e::raised
                                        : e::line);
            if (note != 0 && (isPitched(track_) || note != kBaseNote))
                gfx::drawTextIn(c, font(), noteText(note), r, e::night);
        }
        const int note = shown().notes[track_][cursor_];
        value(
            noteDown(), noteUp(),
            std::string(tr(lang_, Text::Note)) + " " + noteText(note != 0 ? note : brush_[track_]));
        value(tempoDown(), tempoUp(), std::to_string(engine_.bpm()) + " BPM");
        pill(playButton(), tr(lang_, playText), true);
        pill(clearButton(), tr(lang_, Text::Clear));
        pill(patternDown(), "<");
        pill(patternUp(), ">");
        gfx::drawTextIn(c, font(), letter(pattern_),
                        {patternDown().right(), patternDown().y,
                         patternUp().x - patternDown().right(), patternDown().h},
                        kPatternColors[pattern_], Align::Center, 2);
    } else if (page_ == Page::Song) {
        const int first = bar_ / kBarsShown * kBarsShown;
        const int length = engine_.song.length;
        for (int i = 0; i < kBarsShown; ++i) {
            const Rect r = barButton(i);
            const int b = first + i;
            const int p = engine_.song.bars[b];
            if (b == bar_) c.fillRoundRect(r.inset(-1), 6, e::text);
            c.fillRoundRect(r, 5, b < length ? kPatternColors[p] : e::raised);
            if (b < length) {
                gfx::drawTextIn(c, font(), letter(p), r, e::night);
            } else if (b == length) {
                gfx::drawTextIn(c, font(), "+", r, e::muted);
            }
        }
        for (int p = 0; p < kPatterns; ++p) {
            const Rect r = letterButton(p);
            c.fillRoundRect(r, 8, kPatternColors[p]);
            c.fillRoundRect(r.inset(2), 6, e::night);
            gfx::drawTextIn(c, font(), letter(p), r, kPatternColors[p]);
        }
        pill(songPlay(), tr(lang_, playText), true);
        pill(barInsert(), "+");
        pill(barDelete(), "-");
        ui::drawPill(c, barPage(), first == 0 ? "1-32" : "33-64",
                     length >= kBarsShown ? PillVariant::Secondary : PillVariant::Quiet, {});
    } else if (page_ == Page::Sample) {
        for (int i = 0; i < 12; ++i) {
            ui::drawPill(c, padButton(i), noteName(i),
                         sample_.empty() ? PillVariant::Quiet : PillVariant::Secondary,
                         {i == pad_, false});
        }
        value(octaveDown(), octaveUp(), "C" + std::to_string(octave_));
        pill(sampleRecord(), tr(lang_, mic_ == Mic::Sampling ? Text::Stop : Text::Record), true);
    } else if (page_ == Page::Vocal) {
        const bool recording = mic_ != Mic::Off;
        ui::drawPill(c, vocalRecord(), tr(lang_, recording ? Text::Stop : Text::Record),
                     hasCard() ? PillVariant::Primary : PillVariant::Quiet, {});
        const bool have = !recording && player_.length() > 0;
        const PillVariant v = have ? PillVariant::Secondary : PillVariant::Quiet;
        ui::drawPill(c, vocalPlay(), tr(lang_, wantPlay_ ? Text::Stop : Text::Listen),
                     recording ? PillVariant::Quiet : PillVariant::Secondary, {});
        ui::drawPill(c, vocalToggle(), tr(lang_, vocalOn_ ? Text::VocalOn : Text::VocalOff), v, {});
        value(offsetDown(), offsetUp(),
              std::string(tr(lang_, Text::Offset)) + ": " + std::to_string(offsetMs_) + " ms");
    } else {
        pill(setupItem(0), tr(lang_, Text::LanguageName), false, setupFocus_ == 0);
        const std::string here = " (" + letter(pattern_) + ")";
        pill(setupItem(1), std::string(tr(lang_, Text::CopyPattern)) + here, false,
             setupFocus_ == 1);
        pill(setupItem(2), std::string(tr(lang_, Text::PastePattern)) + here, false,
             setupFocus_ == 2);
        pill(setupItem(3), tr(lang_, confirm_ == 3 ? Text::ReallyReplace : Text::NewSong), false,
             setupFocus_ == 3);
        pill(setupItem(4), tr(lang_, confirm_ == 4 ? Text::ReallyReplace : Text::DemoSong), false,
             setupFocus_ == 4);
    }
}

}  // namespace studio
