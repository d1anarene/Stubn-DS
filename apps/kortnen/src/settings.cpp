#include "settings.hpp"

#include <cstdio>
#include <sys/stat.h>

namespace kortnen {

namespace {

constexpr std::uint8_t kVersion = 2;

std::uint8_t checksum(const SettingsBlob& b) {
    std::uint8_t sum = 0x5A;
    for (std::size_t i = 0; i + 1 < b.size(); ++i) sum = static_cast<std::uint8_t>((sum << 1 | sum >> 7) ^ b[i]);
    return sum;
}

// Creates every directory on the way to `path` (ignores errors: the open
// that follows reports them).
void makeParents(const std::string& path) {
    for (std::size_t i = 1; i < path.size(); ++i) {
        if (path[i] == '/') mkdir(path.substr(0, i).c_str(), 0777);
    }
}

}  // namespace

SettingsBlob encodeSettings(const Settings& s) {
    SettingsBlob b{'K',
                   'D',
                   'S',
                   kVersion,
                   static_cast<std::uint8_t>(s.language),
                   static_cast<std::uint8_t>(s.targetScore),
                   static_cast<std::uint8_t>(static_cast<unsigned>(s.trumpObligation) | (s.guater ? 0x10u : 0u)),
                   0};
    b.back() = checksum(b);
    return b;
}

std::optional<Settings> decodeSettings(const SettingsBlob& b) {
    if (b[0] != 'K' || b[1] != 'D' || b[2] != 'S' || b.back() != checksum(b)) return std::nullopt;
    if (b[3] < 1 || b[3] > kVersion) return std::nullopt;
    if (b[4] >= static_cast<std::uint8_t>(Language::Count)) return std::nullopt;
    Settings s;
    s.language = static_cast<Language>(b[4]);
    if (b[3] >= 2) {
        bool knownTarget = false;
        for (int t : kTargetScores) knownTarget = knownTarget || t == b[5];
        if (!knownTarget || (b[6] & 0x0F) > static_cast<unsigned>(wattn::TrumpObligation::Never)) return std::nullopt;
        s.targetScore = b[5];
        s.trumpObligation = static_cast<wattn::TrumpObligation>(b[6] & 0x0F);
        s.guater = (b[6] & 0x10) != 0;
    }
    return s;
}

std::optional<Settings> SettingsFile::load() const {
    std::FILE* f = std::fopen(path_.c_str(), "rb");
    if (!f) return std::nullopt;
    SettingsBlob b{};
    const bool complete = std::fread(b.data(), 1, b.size(), f) == b.size();
    std::fclose(f);
    if (!complete) return std::nullopt;
    return decodeSettings(b);
}

bool SettingsFile::save(const Settings& s) const {
    makeParents(path_);
    std::FILE* f = std::fopen(path_.c_str(), "wb");
    if (!f) return false;
    const SettingsBlob b = encodeSettings(s);
    const bool ok = std::fwrite(b.data(), 1, b.size(), f) == b.size();
    return std::fclose(f) == 0 && ok;
}

}  // namespace kortnen
