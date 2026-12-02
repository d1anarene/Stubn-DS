#include "settings.hpp"

#include <cstdio>
#include <sys/stat.h>

namespace kortnen {

namespace {

constexpr std::uint8_t kVersion = 4;
constexpr std::size_t kV2Size = 8;  // versions 1-2 were 8 bytes long

// Checksum over the first `size - 1` bytes (the last byte holds it).
std::uint8_t checksum(const SettingsBlob& b, std::size_t size) {
    std::uint8_t sum = 0x5A;
    for (std::size_t i = 0; i + 1 < size; ++i) sum = static_cast<std::uint8_t>((sum << 1 | sum >> 7) ^ b[i]);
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
                   static_cast<std::uint8_t>(static_cast<unsigned>(s.trumpObligation) | (s.guater ? 0x10u : 0u) |
                                             (s.weliAlwaysTrump ? 0x20u : 0u) |
                                             (s.limitRule == wattn::LimitRule::NoRaise ? 0x40u : 0u))};
    b[7] = static_cast<std::uint8_t>(s.matchesPlayed);
    b[8] = static_cast<std::uint8_t>(s.matchesPlayed >> 8);
    b[9] = static_cast<std::uint8_t>(s.matchesWon);
    b[10] = static_cast<std::uint8_t>(s.matchesWon >> 8);
    b[11] = s.assist ? 0 : 1;  // stored inverted so older files keep help on
    b.back() = checksum(b, b.size());
    return b;
}

std::optional<Settings> decodeSettings(const SettingsBlob& b) {
    if (b[0] != 'K' || b[1] != 'D' || b[2] != 'S' || b[3] < 1 || b[3] > kVersion) return std::nullopt;
    const std::size_t size = b[3] >= 3 ? b.size() : kV2Size;
    if (b[size - 1] != checksum(b, size)) return std::nullopt;
    if (b[4] >= static_cast<std::uint8_t>(Language::Count)) return std::nullopt;
    Settings s;
    s.language = static_cast<Language>(b[4]);
    if (b[3] >= 2) {
        bool knownTarget = false;
        for (int t : kTargetScores) knownTarget = knownTarget || t == b[5];
        if (!knownTarget || (b[6] & 0x0F) > 2) return std::nullopt;
        s.targetScore = b[5];
        const unsigned obligation = b[6] & 0x0F;
        if (b[3] >= 4) {
            s.trumpObligation = static_cast<wattn::TrumpObligation>(obligation);
            s.weliAlwaysTrump = (b[6] & 0x20) != 0;
            s.limitRule = (b[6] & 0x40) ? wattn::LimitRule::NoRaise : wattn::LimitRule::Vier;
        } else {
            // v2/v3 stored always / first trick only / never.
            s.trumpObligation = obligation == 2 ? wattn::TrumpObligation::None : wattn::TrumpObligation::AllPlayers;
        }
        s.guater = (b[6] & 0x10) != 0;
    }
    if (b[3] >= 3) {
        s.matchesPlayed = b[7] | (b[8] << 8);
        s.matchesWon = b[9] | (b[10] << 8);
        if (s.matchesWon > s.matchesPlayed) return std::nullopt;
        s.assist = (b[11] & 1) == 0;
    }
    return s;
}

std::optional<Settings> SettingsFile::load() const {
    std::FILE* f = std::fopen(path_.c_str(), "rb");
    if (!f) return std::nullopt;
    SettingsBlob b{};
    const std::size_t got = std::fread(b.data(), 1, b.size(), f);
    std::fclose(f);
    if (got < kV2Size) return std::nullopt;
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
