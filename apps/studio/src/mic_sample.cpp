#include "mic_sample.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>

#include "wav.hpp"

namespace studio {

namespace {
constexpr int kAudible = 300;  ///< Quieter recordings count as silence.
constexpr std::uint32_t kLeadIn = 64;
constexpr std::uint32_t kTail = 1024;
constexpr std::uint32_t kFade = 64;

int magnitude(std::int16_t s) {
    return s < 0 ? -s : s;
}
}  // namespace

void MicSample::beginRecording() {
    sample_.length = 0;
    std::atomic_signal_fence(std::memory_order_release);
    recorded_ = 0;
}

bool MicSample::finishRecording() {
    int peak = 0;
    for (std::uint32_t i = 0; i < recorded_; ++i) peak = std::max(peak, magnitude(data_[i]));
    if (peak < kAudible) {
        publish(0);
        return false;
    }
    const int threshold = std::max(peak / 16, kAudible / 2);
    std::uint32_t first = 0;
    while (magnitude(data_[first]) < threshold) ++first;
    std::uint32_t last = recorded_ - 1;
    while (magnitude(data_[last]) < threshold) --last;
    first = first > kLeadIn ? first - kLeadIn : 0;
    last = std::min(last + kTail, recorded_);
    const std::uint32_t length = last - first;

    const std::int32_t gain = std::min(30000 * 256 / peak, 16 * 256);  // Q8
    for (std::uint32_t i = 0; i < length; ++i)
        data_[i] = static_cast<std::int16_t>((data_[first + i] * gain) >> 8);
    for (std::uint32_t i = 0; i < kFade && i < length; ++i) {
        std::int16_t& s = data_[length - 1 - i];
        s = static_cast<std::int16_t>(s * static_cast<std::int32_t>(i) /
                                      static_cast<std::int32_t>(kFade));
    }
    publish(length);
    return true;
}

void MicSample::publish(std::uint32_t length) {
    std::memset(overview_, 0, sizeof(overview_));
    const std::uint32_t perColumn = length / kColumns + 1;
    std::uint32_t i = 0;
    for (int c = 0; c < kColumns && i < length; ++c) {
        int peak = 0;
        for (std::uint32_t k = 0; k < perColumn && i < length; ++k, ++i)
            peak = std::max(peak, magnitude(data_[i]));
        overview_[c] = static_cast<std::uint8_t>(std::min(peak >> 8, 127));
    }
    data_[length] = 0;
    sample_.data = data_;
    sample_.loopLength = 0;
    sample_.baseStep = 65536 / kFramesPerMicSample;
    std::atomic_signal_fence(std::memory_order_release);
    sample_.length = length;
}

Instrument MicSample::instrument() const {
    Instrument ins;
    ins.sample = &sample_;
    ins.level = 18000;
    return ins;
}

bool MicSample::save(const std::string& path) const {
    WavWriter w;
    return w.open(path, kMicRate) && w.append(data_, sample_.length) && w.close();
}

bool MicSample::load(const std::string& path) {
    WavReader r;
    if (!r.open(path)) return false;
    beginRecording();
    const std::uint32_t n = std::min(r.length(), kMaxLength);
    const std::uint32_t got = r.read(data_, n);
    publish(got);
    return got > 0;
}

}  // namespace studio
