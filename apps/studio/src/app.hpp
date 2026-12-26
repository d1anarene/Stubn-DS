#pragma once

// Stubn Studio: a step sequencer with a microphone sampler and a vocal track.
// Platform independent; the DS entry point and the desktop tools drive it.
// Big (about 300 KB): never put it on the stack.

#include <cstdint>
#include <string>

#include "capture.hpp"
#include "device.hpp"
#include "engine.hpp"
#include "mic_sample.hpp"
#include "strings.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"
#include "tape.hpp"

namespace studio {

namespace gfx = stubn::gfx;

struct Redraw {
    bool top = false;
    bool bottom = false;
    bool any() const { return top || bottom; }
};

class App {
public:
    enum class Page { Beat, Song, Sample, Vocal, Setup, Count };
    enum class Mic { Off, Sampling, Arming, Vocal };

    /// `engine` is the one the sound interrupt renders. `dataDir`: folder for
    /// the song and recordings; empty means no card.
    App(Engine& engine, AudioDevice& device, std::string dataDir = {});

    Redraw update(const stubn::ui::InputFrame& in);
    void draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what);

    Page page() const { return page_; }
    Mic mic() const { return mic_; }
    Language language() const { return lang_; }
    int track() const { return track_; }
    int cursor() const { return cursor_; }
    int pattern() const { return pattern_; }
    int bar() const { return bar_; }
    const MicSample& sample() const { return sample_; }
    std::uint32_t vocalLength() const { return player_.length(); }
    bool vocalOn() const { return vocalOn_; }
    int offsetMs() const { return offsetMs_; }

    void saveSong();

    /// Longest vocal take: 10 minutes, about 19 MB.
    static constexpr std::uint32_t kMaxVocal = kMicRate * 600;

    // Layout (bottom screen), for touch and tests.
    static gfx::Rect tab(int i) { return {2 + i * 51, 2, 49, 26}; }
    static gfx::Rect trackButton(int t) { return {4 + t * 31, 32, 30, 26}; }
    static gfx::Rect stepButton(int s) { return {4 + (s % 8) * 31, 62 + (s / 8) * 37, 30, 35}; }
    static gfx::Rect noteDown() { return {4, 137, 26, 25}; }
    static gfx::Rect noteUp() { return {94, 137, 26, 25}; }
    static gfx::Rect tempoDown() { return {132, 137, 26, 25}; }
    static gfx::Rect tempoUp() { return {226, 137, 26, 25}; }
    static gfx::Rect playButton() { return {4, 165, 72, 25}; }
    static gfx::Rect patternDown() { return {80, 165, 26, 25}; }
    static gfx::Rect patternUp() { return {146, 165, 26, 25}; }
    static gfx::Rect clearButton() { return {176, 165, 76, 25}; }
    /// Song page: 32 bars at a time.
    static constexpr int kBarsShown = 32;
    static gfx::Rect barButton(int i) { return {4 + (i % 8) * 31, 31 + (i / 8) * 27, 30, 26}; }
    static gfx::Rect letterButton(int p) { return {4 + p * 31, 141, 30, 24}; }
    static gfx::Rect songPlay() { return {4, 167, 92, 24}; }
    static gfx::Rect barInsert() { return {100, 167, 42, 24}; }
    static gfx::Rect barDelete() { return {146, 167, 42, 24}; }
    static gfx::Rect barPage() { return {192, 167, 60, 24}; }
    static gfx::Rect padButton(int i) { return {4 + (i % 6) * 42, 34 + (i / 6) * 42, 38, 40}; }
    static gfx::Rect octaveDown() { return {4, 122, 38, 28}; }
    static gfx::Rect octaveUp() { return {214, 122, 38, 28}; }
    static gfx::Rect sampleRecord() { return {4, 156, 248, 34}; }
    static gfx::Rect vocalRecord() { return {4, 36, 248, 38}; }
    static gfx::Rect vocalPlay() { return {4, 78, 122, 34}; }
    static gfx::Rect vocalToggle() { return {130, 78, 122, 34}; }
    static gfx::Rect offsetDown() { return {4, 118, 38, 30}; }
    static gfx::Rect offsetUp() { return {214, 118, 38, 30}; }
    static gfx::Rect setupItem(int i) { return {24, 34 + i * 31, 208, 28}; }
    static constexpr int kSetupItems = 5;

private:
    enum class Notice { None, Quiet, Ready, NoMic, CardError };

    void updateBeat(const stubn::ui::InputFrame& in);
    void updateSong(const stubn::ui::InputFrame& in);
    void updateSample(const stubn::ui::InputFrame& in);
    void updateVocal(const stubn::ui::InputFrame& in);
    void updateSetup(const stubn::ui::InputFrame& in);
    void updateMic();
    void pumpCard();

    void setPage(Page p);
    void selectTrack(int t);
    void toggleStep(int s);
    void changeNote(int delta);
    void changeTempo(int delta);
    void clearTrack();
    void selectPattern(int p);
    void copyPattern();
    void pastePattern();
    void setBar(int pattern);
    void insertBar();
    void deleteBar();
    void moveBar(int to);
    enum class Start { Loop, Song, Take };
    void start(Start what, int bar = 0);
    void updateSongEnd();
    Pattern& shown() { return engine_.patterns[pattern_]; }
    const Pattern& shown() const { return engine_.patterns[pattern_]; }
    void stopSong();
    void togglePlay();
    void playPad(int pad);
    void toggleSampling();
    void toggleVocalTake();
    void finishVocal();
    void setOffset(int ms);
    std::int32_t offsetSamples() const { return offsetMs_ * static_cast<int>(kMicRate) / 1000; }
    void setupAction(int item);

    void songChanged() {
        unsaved_ = 1;
        all();
    }
    void all() { dirty_ = {true, true}; }
    bool hasCard() const { return !dir_.empty(); }
    std::string path(const char* name) const { return dir_ + "/" + name; }
    void loadSong();

    void drawTop(gfx::Canvas& c) const;
    void drawTopBeat(gfx::Canvas& c) const;
    void drawTopSong(gfx::Canvas& c) const;
    void drawTopSample(gfx::Canvas& c) const;
    void drawTopVocal(gfx::Canvas& c) const;
    void drawTopSetup(gfx::Canvas& c) const;
    void drawBottom(gfx::Canvas& c) const;
    void drawMeter(gfx::Canvas& c, const gfx::Rect& r) const;

    Engine& engine_;
    AudioDevice& device_;
    std::string dir_;
    MicCapture capture_;
    MicSample sample_;
    TapePlayer player_{engine_};
    WavWriter writer_;

    Page page_ = Page::Beat;
    Mic mic_ = Mic::Off;
    Notice notice_ = Notice::None;
    Language lang_ = Language::German;
    Redraw dirty_{true, true};
    int track_ = 0;
    int cursor_ = 0;
    int pattern_ = 0;  ///< Shown and edited on the Beat page.
    Pattern copied_;
    bool hasCopy_ = false;
    int bar_ = 0;                       ///< Song cursor; the song's length means "after the end".
    std::uint8_t brush_[kTracks] = {};  ///< Note for new steps.
    int pad_ = 0;
    int octave_ = 4;
    int setupFocus_ = 0;
    int confirm_ = -1;       ///< Setup item waiting for a second press.
    bool wantPlay_ = false;  ///< The song runs, or is about to.
    bool tapeOn_ = false;    ///< The vocal is part of this playback.
    int startBar_ = 0;
    bool recordingTake_ = false;
    std::uint32_t runBefore_ = 0;
    bool vocalOn_ = true;
    int offsetMs_ = 0;
    int vocalPeak_ = 0;
    std::int32_t vocalGain_ = 4096;  ///< Q12, brings the take to full level.
    int level_ = 0;
    std::uint32_t cardSlowest_ = 0;  ///< Output frames
    std::uint32_t lost_ = 0;
    int shownStep_ = -100;
    std::uint32_t tick_ = 0;
    int unsaved_ = 0;  ///< Frames since a change; 0: saved.
};

}  // namespace studio
