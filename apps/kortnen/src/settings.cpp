#include "settings.hpp"

#include "stubn/storage/file.hpp"

namespace kortnen {

namespace {

constexpr std::uint8_t kVersion = 5;

enum Tag : std::uint8_t {
    kLanguage = 1,
    kName,
    kDeck,
    kBack,
    kTable,
    kSound,
    kAnimations,
    kDifficulty,
    kSpeed,
    kManualTricks,
    kAssist,
    kBlind,
    kTarget,
    kObligation,
    kGuater,
    kLimit,
    kWeliTrump,
    kPlayed,
    kWon,
    kCardFigures,
    kMusic,
    kSoundVolume,  // since 1.0: volumes; kSound/kMusic stay as on/off for older builds
    kMusicVolume,
    kWeliGuater,
    kSchlagSwap,
    kBetterCards,
};

std::uint16_t sum16(std::span<const std::uint8_t> d) {
    return stubn::storage::checksum16(d);
}

// --- Versions 1–4: fixed layout, kept so older cards still load. ---
std::uint8_t legacyChecksum(std::span<const std::uint8_t> b, std::size_t size) {
    std::uint8_t sum = 0x5A;
    for (std::size_t i = 0; i + 1 < size; ++i) sum = static_cast<std::uint8_t>((sum << 1 | sum >> 7) ^ b[i]);
    return sum;
}

std::optional<Settings> decodeLegacy(std::span<const std::uint8_t> b) {
    const std::uint8_t version = b[3];
    const std::size_t size = version >= 3 ? 16 : 8;
    if (b.size() < size || b[size - 1] != legacyChecksum(b, size)) return std::nullopt;
    if (b[4] >= static_cast<std::uint8_t>(Language::Count)) return std::nullopt;
    Settings s;
    s.language = static_cast<Language>(b[4]);
    if (version >= 2) {
        bool knownTarget = false;
        for (int t : kTargetScores) knownTarget = knownTarget || t == b[5];
        if (!knownTarget) return std::nullopt;
        s.targetScore = b[5];
        const unsigned obligation = b[6] & 0x0F;
        if (version >= 4) {
            s.trumpObligation = static_cast<wattn::TrumpObligation>(obligation > 2 ? 0 : obligation);
            s.weliAlwaysTrump = (b[6] & 0x20) != 0;
            s.limitRule = (b[6] & 0x40) ? wattn::LimitRule::NoRaise : wattn::LimitRule::Vier;
        } else {
            s.trumpObligation = obligation == 2 ? wattn::TrumpObligation::None : wattn::TrumpObligation::AllPlayers;
        }
        s.guater = (b[6] & 0x10) != 0;
    }
    if (version >= 3) {
        s.matchesPlayed = b[7] | (b[8] << 8);
        s.matchesWon = b[9] | (b[10] << 8);
        if (s.matchesWon > s.matchesPlayed) return std::nullopt;
        s.assist = (b[11] & 1) == 0;
    }
    return s;
}

void put(std::vector<std::uint8_t>& out, Tag tag, int value) {
    out.insert(out.end(), {tag, 2, static_cast<std::uint8_t>(value), static_cast<std::uint8_t>(value >> 8)});
}

template <typename E>
E pick(int v, E max, E fallback) {
    return v >= 0 && v <= static_cast<int>(max) ? static_cast<E>(v) : fallback;
}

}  // namespace

std::vector<std::uint8_t> encodeSettings(const Settings& s) {
    std::vector<std::uint8_t> out{'K', 'D', 'S', kVersion};
    put(out, kLanguage, static_cast<int>(s.language));
    const std::size_t nameLen = std::min(s.playerName.size(), kMaxNameBytes);
    out.push_back(kName);
    out.push_back(static_cast<std::uint8_t>(nameLen));
    out.insert(out.end(), s.playerName.begin(), s.playerName.begin() + static_cast<std::ptrdiff_t>(nameLen));
    put(out, kDeck, s.deckTheme);
    put(out, kBack, s.backTheme);
    put(out, kTable, s.tableTheme);
    put(out, kSound, s.sound > 0);
    put(out, kAnimations, s.animations);
    put(out, kCardFigures, s.cardFigures);
    put(out, kMusic, s.music > 0);
    put(out, kSoundVolume, s.sound);
    put(out, kMusicVolume, s.music);
    put(out, kDifficulty, static_cast<int>(s.difficulty));
    put(out, kSpeed, static_cast<int>(s.speed));
    put(out, kManualTricks, s.manualTricks);
    put(out, kAssist, s.assist);
    put(out, kBlind, s.blind);
    put(out, kTarget, s.targetScore);
    put(out, kObligation, static_cast<int>(s.trumpObligation));
    put(out, kGuater, s.guater);
    put(out, kLimit, static_cast<int>(s.limitRule));
    put(out, kWeliTrump, s.weliAlwaysTrump);
    put(out, kWeliGuater, static_cast<int>(s.weliGuater));
    put(out, kSchlagSwap, s.schlagSwap);
    put(out, kBetterCards, s.betterCards);
    put(out, kPlayed, s.matchesPlayed);
    put(out, kWon, s.matchesWon);
    const std::uint16_t c = sum16(out);
    out.push_back(static_cast<std::uint8_t>(c));
    out.push_back(static_cast<std::uint8_t>(c >> 8));
    return out;
}

std::optional<Settings> decodeSettings(std::span<const std::uint8_t> d) {
    if (d.size() < 8 || d[0] != 'K' || d[1] != 'D' || d[2] != 'S' || d[3] < 1) return std::nullopt;
    if (d[3] < kVersion) return decodeLegacy(d);
    const std::size_t end = d.size() - 2;
    if (sum16(d.subspan(0, end)) != static_cast<std::uint16_t>(d[end] | (d[end + 1] << 8))) return std::nullopt;

    Settings s;
    std::size_t pos = 4;
    while (pos + 2 <= end) {
        const std::uint8_t tag = d[pos], len = d[pos + 1];
        pos += 2;
        if (pos + len > end) return std::nullopt;
        const auto v = d.subspan(pos, len);
        const int num = len >= 2 ? v[0] | (v[1] << 8) : (len == 1 ? v[0] : 0);
        switch (tag) {
            case kLanguage: s.language = pick(num, Language::SouthTyrolean, Language::German); break;
            case kName: s.playerName.assign(reinterpret_cast<const char*>(v.data()), std::min<std::size_t>(len, kMaxNameBytes)); break;
            case kDeck: s.deckTheme = num; break;
            case kBack: s.backTheme = num; break;
            case kTable: s.tableTheme = num; break;
            case kSound: s.sound = num != 0 ? 10 : 0; break;
            case kSoundVolume: s.sound = num < 0 ? 0 : (num > 10 ? 10 : num); break;
            case kMusicVolume: s.music = num < 0 ? 0 : (num > 10 ? 10 : num); break;
            case kAnimations: s.animations = num != 0; break;
            case kCardFigures: s.cardFigures = num != 0; break;
            case kMusic: s.music = num != 0 ? 10 : 0; break;
            case kDifficulty: s.difficulty = pick(num, wattn::Difficulty::Hard, wattn::Difficulty::Normal); break;
            case kSpeed: s.speed = pick(num, Speed::Instant, Speed::Normal); break;
            case kManualTricks: s.manualTricks = num != 0; break;
            case kAssist: s.assist = num != 0; break;
            case kBlind: s.blind = num != 0; break;
            case kTarget:
                for (int t : kTargetScores)
                    if (t == num) s.targetScore = num;
                break;
            case kObligation: s.trumpObligation = pick(num, wattn::TrumpObligation::None, wattn::TrumpObligation::AllPlayers); break;
            case kGuater: s.guater = num != 0; break;
            case kLimit: s.limitRule = pick(num, wattn::LimitRule::NoRaise, wattn::LimitRule::Vier); break;
            case kWeliTrump: s.weliAlwaysTrump = num != 0; break;
            case kWeliGuater: s.weliGuater = pick(num, cards::Rank::Ass, cards::Rank::Six); break;
            case kSchlagSwap: s.schlagSwap = num != 0; break;
            case kBetterCards: s.betterCards = num != 0; break;
            case kPlayed: s.matchesPlayed = num; break;
            case kWon: s.matchesWon = num; break;
            default: break;  // from a newer version: skip
        }
        pos += len;
    }
    if (s.matchesWon > s.matchesPlayed) s.matchesWon = s.matchesPlayed;
    return s;
}

std::optional<Settings> SettingsFile::load() const {
    const auto data = readFile(path_);
    if (data.empty()) return std::nullopt;
    return decodeSettings(data);
}

bool SettingsFile::save(const Settings& s) const { return writeFile(path_, encodeSettings(s)); }

}  // namespace kortnen
