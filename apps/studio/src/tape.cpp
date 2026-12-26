#include "tape.hpp"

#include <algorithm>

namespace studio {

std::uint32_t TapePlayer::endWith(std::int32_t offset) const {
    const std::int64_t end = static_cast<std::int64_t>(length()) + offset;
    return length() > 0 && end > 0 ? static_cast<std::uint32_t>(end) : 0;
}

std::uint32_t TapePlayer::prepare(std::int32_t offset, std::uint32_t from) {
    engine_.muteTape();
    engine_.tape.reset(from);
    offset_ = offset;
    end_ = endWith(offset);
    filePos_ = 0;
    if (end_ <= from || !reader_.seek(0)) return end_ = 0;
    pump(Engine::TapeRing::capacity());
    return end_;
}

void TapePlayer::pump(std::uint32_t maxSamples) {
    auto& ring = engine_.tape;
    std::uint32_t w = ring.writePos();
    // After a stall the song has moved on: skip ahead, stay in time.
    const std::uint32_t r = ring.readPos();
    if (static_cast<std::int32_t>(r - w) > 0) w = r;
    static std::int16_t buf[1024];
    while (maxSamples > 0 && w < end_) {
        const auto used = static_cast<std::int32_t>(w - ring.readPos());
        const std::uint32_t space = Engine::TapeRing::capacity() -
                                    static_cast<std::uint32_t>(std::max<std::int32_t>(used, 0));
        std::uint32_t n = std::min({space, end_ - w, maxSamples, std::uint32_t{1024}});
        if (n < 1024 && n < end_ - w && n < maxSamples) break;  // Whole blocks only
        const std::int64_t from = static_cast<std::int64_t>(w) - offset_;
        if (from < 0) {
            n = static_cast<std::uint32_t>(std::min<std::int64_t>(n, -from));
            std::fill_n(buf, n, std::int16_t{0});
        } else {
            const auto at = static_cast<std::uint32_t>(from);
            if (at != filePos_ && !reader_.seek(at)) return;
            const std::uint32_t got = reader_.read(buf, n);
            filePos_ = at + got;
            if (got < n) std::fill_n(buf + got, n - got, std::int16_t{0});
        }
        for (std::uint32_t i = 0; i < n; ++i) ring.put(w + i, buf[i]);
        w += n;
        ring.commitWrite(w);
        maxSamples -= n;
    }
}

}  // namespace studio
