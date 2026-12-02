#pragma once

#include <cstdint>
#include <span>
#include <utility>

namespace kortnen {

/// Small deterministic PRNG (xorshift64*). Same seed → same sequence on every
/// platform, so hands can be replayed in tests and kept in sync over the network.
class Rng {
public:
    explicit constexpr Rng(std::uint64_t seed) : state_(seed ? seed : 0x9E3779B97F4A7C15ull) {}

    constexpr std::uint32_t next() {
        state_ ^= state_ >> 12;
        state_ ^= state_ << 25;
        state_ ^= state_ >> 27;
        return static_cast<std::uint32_t>((state_ * 0x2545F4914F6CDD1Dull) >> 32);
    }

    /// Uniform integer in [0, bound). Rejection sampling avoids modulo bias.
    constexpr std::uint32_t below(std::uint32_t bound) {
        if (bound <= 1) return 0;
        std::uint32_t limit = static_cast<std::uint32_t>(-bound) % bound;
        while (true) {
            std::uint32_t r = next();
            if (r >= limit) return r % bound;
        }
    }

    template <typename T>
    constexpr void shuffle(std::span<T> items) {
        for (std::size_t i = items.size(); i > 1; --i) {
            std::size_t j = below(static_cast<std::uint32_t>(i));
            std::swap(items[i - 1], items[j]);
        }
    }

    constexpr std::uint64_t state() const { return state_; }

private:
    std::uint64_t state_;
};

}  // namespace kortnen
