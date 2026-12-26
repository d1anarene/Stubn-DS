#pragma once

#include <atomic>
#include <cstdint>

namespace studio {

/// Fixed-size sample queue between one writer and one reader, where one of
/// them runs in an interrupt. Positions count samples since reset() and never
/// wrap in practice (32 bits are 36 hours), so both sides can talk about the
/// same moment in time even after a dropout.
///
/// The DS has a single ARM9 core: `volatile` plus compiler fences are enough,
/// and the ARMv5 has no lock-free std::atomic.
template <std::uint32_t kSize>
class SampleRing {
    static_assert((kSize & (kSize - 1)) == 0, "size must be a power of two");

public:
    static constexpr std::uint32_t capacity() { return kSize; }

    /// Only while the interrupt side is idle.
    void reset(std::uint32_t pos = 0) {
        read_ = pos;
        write_ = pos;
    }

    std::uint32_t readPos() const { return read_; }
    std::uint32_t writePos() const { return write_; }
    /// Samples waiting; 0 if the reader has overtaken the writer (underrun).
    std::uint32_t available() const {
        const auto n = static_cast<std::int32_t>(write_ - read_);
        return n > 0 ? static_cast<std::uint32_t>(n) : 0;
    }
    std::uint32_t space() const { return kSize - available(); }

    std::int16_t at(std::uint32_t pos) const { return data_[pos & (kSize - 1)]; }
    void put(std::uint32_t pos, std::int16_t s) { data_[pos & (kSize - 1)] = s; }

    void commitWrite(std::uint32_t pos) {
        std::atomic_signal_fence(std::memory_order_release);
        write_ = pos;
    }
    void commitRead(std::uint32_t pos) {
        std::atomic_signal_fence(std::memory_order_release);
        read_ = pos;
    }

private:
    std::int16_t data_[kSize] = {};
    volatile std::uint32_t read_ = 0;
    volatile std::uint32_t write_ = 0;
};

}  // namespace studio
