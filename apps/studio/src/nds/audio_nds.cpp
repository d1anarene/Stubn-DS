#include "audio_nds.hpp"

#include <maxmod9.h>
#include <nds.h>

#include <algorithm>
#include <cstring>

namespace studio {

namespace {

// Maxmod asks for half the buffer at a time: 512 frames, every 15.6 ms.
constexpr mm_word kBufferFrames = 1024;
// Maxmod calculates with 2^25 Hz, so this makes one frame exactly 1024 ticks
// of the bus clock (see audio_format.hpp).
constexpr mm_word kStreamRate = 32768;
// Samples per microphone interrupt (15.6 ms).
constexpr int kMicBlock = 256;
static_assert(-TIMER_FREQ(static_cast<int>(kMicRate)) == 2048);

Engine* gEngine = nullptr;
MicSink* volatile gSink = nullptr;
volatile int gLoad = 0;
volatile int gMaxLoad = 0;
alignas(32) std::int16_t gMicBuffer[2 * kMicBlock];

/// Timers 1 and 2 as one 32-bit counter of 1024 bus ticks: output frames.
std::uint32_t frameClock() {
    std::uint16_t high = TIMER_DATA(2);
    while (true) {
        const std::uint16_t low = TIMER_DATA(1);
        const std::uint16_t again = TIMER_DATA(2);
        if (again == high) return static_cast<std::uint32_t>(high) << 16 | low;
        high = again;
    }
}

mm_word fillStream(mm_word length, mm_addr dest, mm_stream_formats) {
    const std::uint32_t before = frameClock();
    gEngine->render(static_cast<std::int16_t*>(dest), static_cast<int>(length));
    // Only full requests: the frame clock is too coarse for tiny ones.
    if (length >= kBufferFrames / 2) {
        const int load = static_cast<int>((frameClock() - before) * 100 / length);
        gLoad = load;
        if (load > gMaxLoad) gMaxLoad = load;
    }
    return length;
}

void micBlockDone(void* buffer, int bytes) {
    MicSink* sink = gSink;
    if (!sink || bytes <= 0) return;
    // The ARM7 wrote it behind the cache's back.
    sink->micBlock(static_cast<const std::int16_t*>(memUncached(buffer)), bytes / 2, frameClock());
}

}  // namespace

bool NdsAudio::begin(Engine& engine) {
    gEngine = &engine;
    if (!mmInitNoSoundbank()) return false;
    mm_stream stream{};
    stream.sampling_rate = kStreamRate;
    stream.buffer_length = kBufferFrames;
    stream.callback = fillStream;
    stream.format = MM_STREAM_16BIT_STEREO;
    stream.timer = MM_TIMER0;
    stream.manual = false;
    mmStreamOpen(&stream);
    // The speaker starts with frame 0 now.
    TIMER_CR(1) = 0;
    TIMER_CR(2) = 0;
    TIMER_DATA(1) = 0;
    TIMER_DATA(2) = 0;
    TIMER_CR(2) = TIMER_ENABLE | TIMER_CASCADE;
    TIMER_CR(1) = TIMER_ENABLE | TIMER_DIV_1024;
    return true;
}

std::uint32_t NdsAudio::playedFrames() const {
    return frameClock();
}

bool NdsAudio::startMic(MicSink& sink) {
    DC_FlushRange(gMicBuffer, sizeof(gMicBuffer));
    gSink = &sink;
    if (soundMicRecord(gMicBuffer, sizeof(gMicBuffer), MicFormat_12Bit, static_cast<int>(kMicRate),
                       micBlockDone) != 0)
        return true;
    gSink = nullptr;
    return false;
}

void NdsAudio::stopMic() {
    soundMicOff();
    gSink = nullptr;
}

AudioDevice::Stats NdsAudio::stats() const {
    return {isDSiMode(), gLoad, gMaxLoad};
}

}  // namespace studio
