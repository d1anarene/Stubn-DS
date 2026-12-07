#include "settings.hpp"

#include "fight.hpp"

#include "stubn/storage/file.hpp"

namespace raafn {

namespace {
constexpr std::uint8_t kVersion = 1;
constexpr std::size_t kSize = 4 + 4 + 2;

int inRange(int v, int max, int fallback) {
    return v >= 0 && v <= max ? v : fallback;
}
}  // namespace

std::vector<std::uint8_t> encodeSettings(const Settings& s) {
    std::vector<std::uint8_t> out{'R',
                                  'D',
                                  'S',
                                  kVersion,
                                  static_cast<std::uint8_t>(s.language),
                                  static_cast<std::uint8_t>(s.music),
                                  static_cast<std::uint8_t>(s.effects),
                                  static_cast<std::uint8_t>(s.fighter)};
    const std::uint16_t c = stubn::storage::checksum16(out);
    out.push_back(static_cast<std::uint8_t>(c));
    out.push_back(static_cast<std::uint8_t>(c >> 8));
    return out;
}

std::optional<Settings> decodeSettings(std::span<const std::uint8_t> d) {
    if (d.size() < kSize || d[0] != 'R' || d[1] != 'D' || d[2] != 'S' || d[3] < 1)
        return std::nullopt;
    const std::size_t end = d.size() - 2;
    if (stubn::storage::checksum16(d.subspan(0, end)) !=
        static_cast<std::uint16_t>(d[end] | (d[end + 1] << 8)))
        return std::nullopt;
    Settings s;
    s.language = static_cast<Language>(
        inRange(d[4], static_cast<int>(Language::Count) - 1, 0));
    s.music = inRange(d[5], 10, 10);
    s.effects = inRange(d[6], 10, 10);
    s.fighter = inRange(d[7], kLegendCount - 1, 0);
    return s;
}

}  // namespace raafn
