#include "capture.hpp"

#include <algorithm>

namespace studio {

void MicCapture::begin() {
    mode_ = Mode::Off;
    ring_.reset();
    silence_ = 0;
    lost_ = 0;
    peak_ = 0;
    lastIn_ = lastOut_ = 0;
    primed_ = false;
}

void MicCapture::beginFree(std::uint32_t settle) {
    begin();
    settle_ = settle;
    mode_ = Mode::Settle;
}

void MicCapture::beginWithSong(const Engine& engine) {
    begin();
    engine_ = &engine;
    mode_ = Mode::WaitForSong;
}

void MicCapture::micBlock(const std::int16_t* samples, int count, std::uint32_t now) {
    if (mode_ == Mode::Off || count <= 0) return;
    if (mode_ == Mode::Settle) {
        const auto skip =
            static_cast<int>(std::min<std::uint32_t>(settle_, static_cast<std::uint32_t>(count)));
        settle_ -= static_cast<std::uint32_t>(skip);
        samples += skip;
        count -= skip;
        if (settle_ == 0) mode_ = Mode::Free;
    } else if (mode_ == Mode::WaitForSong) {
        if (!engine_->songStarted()) return;
        // Where in the song, counted in microphone samples, the block began.
        const std::int32_t first = static_cast<std::int32_t>(now - engine_->songStart()) /
                                       static_cast<std::int32_t>(kFramesPerMicSample) -
                                   count;
        if (first + count <= 0) return;
        if (first < 0) {
            samples -= first;
            count += first;
        } else {
            silence_ = static_cast<std::uint32_t>(first);
        }
        mode_ = Mode::Song;
    }
    if (count <= 0) return;
    const auto n = static_cast<std::uint32_t>(count);
    if (ring_.space() < n) {
        lost_ = lost_ + n;
        return;
    }
    const std::uint32_t w = ring_.writePos();
    int peak = peak_;
    for (std::uint32_t i = 0; i < n; ++i) {
        const int s = samples[i];
        ring_.put(w + i, samples[i]);
        // Relative to the DC offset; close enough for a meter.
        const int a = s - static_cast<int>(lastIn_);
        peak = std::max(peak, a < 0 ? -a : a);
    }
    peak_ = std::min(peak, 32767);
    ring_.commitWrite(w + n);
}

std::uint32_t MicCapture::read(std::int16_t* out, std::uint32_t count) {
    std::uint32_t done = 0;
    while (done < count && silence_ > 0) {
        out[done++] = 0;
        silence_ = silence_ - 1;
    }
    const std::uint32_t r = ring_.readPos();
    const std::uint32_t n = std::min(count - done, ring_.available());
    for (std::uint32_t i = 0; i < n; ++i) {
        const std::int32_t in = ring_.at(r + i);
        if (!primed_) {
            lastIn_ = in;  // Start at the offset instead of with a thump.
            primed_ = true;
        }
        // High-pass at about 26 Hz.
        std::int32_t y = in - lastIn_ + ((lastOut_ * 32440) >> 15);
        y = std::clamp<std::int32_t>(y, -32768, 32767);
        lastIn_ = in;
        lastOut_ = y;
        out[done + i] = static_cast<std::int16_t>(y);
    }
    ring_.commitRead(r + n);
    return done + n;
}

int MicCapture::takePeak() {
    const int p = peak_;
    peak_ = 0;
    return p;
}

}  // namespace studio
