#pragma once

// The sequencer and mixer. Platform independent: the console calls render()
// from the sound interrupt, tests and the desktop renderer call it directly
// and get exactly the same samples.

#include <cstdint>

#include "audio_format.hpp"
#include "ring.hpp"

namespace studio {

inline constexpr int kTracks = 8;
inline constexpr int kSteps = 16;
inline constexpr int kPatterns = 8;
inline constexpr int kMaxBars = 64;
inline constexpr int kMicTrack = 7;
inline constexpr int kMinBpm = 60;
inline constexpr int kMaxBpm = 200;
inline constexpr int kBaseNote = 60;  ///< C4: samples play at their own pitch.
inline constexpr int kLowestNote = 24;
inline constexpr int kHighestNote = 95;

/// 16-bit mono audio. `data` holds one guard sample after `length` (the loop
/// start for loops, otherwise silence) for the interpolation.
struct Sample {
    const std::int16_t* data = nullptr;
    /// Set to 0 before changing `data`'s contents: voices then fall silent.
    volatile std::uint32_t length = 0;
    std::uint32_t loopLength = 0;  ///< 0: plays once. Else the end repeats.
    std::uint32_t baseStep = 0;    ///< 16.16 samples per output frame at C4.
};

/// How a track plays its sample. Times count control periods (32 frames,
/// about 1 ms).
struct Instrument {
    const Sample* sample = nullptr;
    std::int32_t level = 0;    ///< 0..32767
    int pan = 64;              ///< 0 left, 64 centre, 128 right
    int attack = 0;            ///< Periods until full level.
    int decayShift = 0;        ///< Bigger is slower; 0 holds the level.
    std::int32_t sustain = 0;  ///< Level the decay ends at.
    int gate = 0;              ///< Periods until release; 0: whole sample.
    int releaseShift = 4;
};

/// One bar of notes. 0 is a rest, otherwise a MIDI note number.
struct Pattern {
    std::uint8_t notes[kTracks][kSteps] = {};
};

/// The order in which the song plays the patterns, one per bar.
struct Arrangement {
    std::uint8_t bars[kMaxBars] = {};
    volatile int length = 1;  ///< 1..kMaxBars
};

class Engine {
public:
    static constexpr int kVoices = 12;
    static constexpr int kControl = 32;
    static constexpr int kCountInSteps = 16;
    using TapeRing = SampleRing<32768>;  ///< 2 s of the vocal track.

    Engine();

    // --- Main program ---------------------------------------------------
    Pattern patterns[kPatterns];
    Arrangement song;
    Instrument instruments[kTracks];

    void setBpm(int bpm);
    int bpm() const { return bpm_; }

    struct Start {
        bool song = false;     ///< Play the arrangement; else loop one pattern.
        bool countIn = false;  ///< A bar of clicks first; then `bar` must be 0.
        int bar = 0;           ///< First bar of the song.
        /// End of the vocal track in `tape`, in samples since the top of the
        /// song. 0: none.
        std::uint32_t tapeEnd = 0;
        std::int32_t tapeGainQ12 = 4096;
    };
    void play(const Start& start);
    /// The pattern to loop. While playing it changes at the next bar.
    void setLoopPattern(int pattern) { loopPattern_ = pattern; }
    /// Step at which the song stops by itself; 0: repeats until stop().
    void setSongEnd(int step) { songEnd_ = step; }
    /// Output frames from the top of the song to `step`.
    std::uint32_t framesTo(int step) const {
        return (stepLength_ * static_cast<std::uint32_t>(step)) >> 8;
    }
    void stop();
    /// Plays a note right away (pads, previews).
    void trigger(int track, int note);

    bool playing() const { return playing_; }
    /// -16..-1 during the count-in, then steps since the song began.
    int step() const { return step_; }
    /// The pattern sounding now; only meaningful while playing.
    int playingPattern() const { return playingPattern_; }
    bool playingSong() const { return songMode_; }
    /// Rendered frames since power-on. render() runs ahead of the speaker.
    std::uint32_t rendered() const { return rendered_; }
    /// The song's first beat has been rendered; songStart() is valid.
    bool songStarted() const { return songStarted_; }
    /// Value of rendered() at the song's first beat. If playback began at a
    /// later bar, this is when that beat would have been.
    std::uint32_t songStart() const { return songStart_; }

    /// Counts started songs: play() has taken effect once this changes.
    std::uint32_t runs() const { return runs_; }

    /// Vocal track, filled by TapePlayer. Mute it before resetting the ring.
    TapeRing tape;
    void muteTape() { tapeEnd_ = 0; }
    /// Output frames that were silent because the SD card was too slow.
    std::uint32_t tapeUnderruns() const { return tapeUnderruns_; }
    int activeVoices() const;

    // --- Sound interrupt ------------------------------------------------
    /// Writes `frames` interleaved stereo frames.
    void render(std::int16_t* out, int frames);

private:
    enum class Stage : std::uint8_t { Off, Attack, Decay, Release, Cut };
    struct Voice {
        const Sample* sample = nullptr;
        std::uint32_t pos = 0;
        std::uint32_t frac = 0;
        std::uint32_t step = 0;
        std::int32_t gain = 0;  ///< Q15 << 8, ramps by `slope` per frame.
        std::int32_t slope = 0;
        std::int32_t target = 0;
        std::int32_t panL = 0, panR = 0;  ///< Q7
        const Instrument* instrument = nullptr;
        int gate = 0;
        int track = 0;
        Stage stage = Stage::Off;
    };
    enum class Kind : std::uint8_t { Play, Stop, Note };
    struct Command {
        Kind kind;
        std::uint8_t track;
        std::uint8_t note;
        Start start{};
    };

    void push(Command c);
    void runCommands();
    void fireStep();
    void startVoice(int track, const Instrument& ins, int note);
    void controlTick(Voice& v);
    static void mixVoice(Voice& v, std::int32_t* mix, int frames);
    void mixTape(std::int32_t* mix, int frames);

    Voice voices_[kVoices];
    Instrument click_;

    static constexpr std::uint32_t kCommands = 16;
    Command commands_[kCommands] = {};
    volatile std::uint32_t commandWrite_ = 0;
    volatile std::uint32_t commandRead_ = 0;

    int bpm_ = 0;
    volatile std::uint32_t stepLength_ = 0;  ///< Q8 frames per 16th note.
    std::uint32_t untilStep_ = 0;            ///< Q8
    int control_ = 0;
    volatile bool playing_ = false;
    volatile bool songStarted_ = false;
    volatile bool songMode_ = false;
    volatile int step_ = 0;
    volatile int loopPattern_ = 0;
    volatile int playingPattern_ = 0;
    volatile int songEnd_ = 0;
    volatile std::uint32_t rendered_ = 0;
    volatile std::uint32_t songStart_ = 0;

    volatile std::uint32_t runs_ = 0;
    volatile std::uint32_t tapeEnd_ = 0;
    std::int32_t tapeGain_ = 0;
    volatile std::uint32_t tapeUnderruns_ = 0;
};

}  // namespace studio
