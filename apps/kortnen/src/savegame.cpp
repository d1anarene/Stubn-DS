#include "savegame.hpp"

#include <cstdio>

#include "settings.hpp"
#include "wattn/net.hpp"

namespace kortnen {

using namespace wattn;

namespace {

// 2: house rules for Schlagtausch, better cards and the Weli's Guater.
constexpr std::uint8_t kSaveVersion = 2;

std::uint16_t sum16(std::span<const std::uint8_t> d) {
    std::uint16_t s = 0x3C3C;
    for (std::uint8_t b : d) s = static_cast<std::uint16_t>((s << 1 | s >> 15) ^ b);
    return s;
}

struct Reader {
    std::span<const std::uint8_t> d;
    std::size_t pos = 0;
    bool ok = true;
    std::uint8_t u8() {
        if (pos >= d.size()) {
            ok = false;
            return 0;
        }
        return d[pos++];
    }
    std::uint32_t u32() {
        std::uint32_t v = 0;
        for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(u8()) << (8 * i);
        return v;
    }
};

void put32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

std::uint8_t ruleFlags(const Rules& r) {
    return static_cast<std::uint8_t>((r.guater ? 1 : 0) | (r.weliAlwaysTrump ? 2 : 0) | (r.guaterLeadForcesTrump ? 4 : 0) |
                                     (r.schellAssGuaterIsWeli ? 16 : 0) |
                                     (r.cutterSeesBottomCard ? 32 : 0) | (r.dealerSeesTopAndBottom ? 64 : 0) |
                                     (r.blind ? 128 : 0));
}

void setRuleFlags(std::uint8_t f, Rules& r) {
    r.guater = f & 1;
    r.weliAlwaysTrump = f & 2;
    r.guaterLeadForcesTrump = f & 4;
    r.schellAssGuaterIsWeli = f & 16;
    r.cutterSeesBottomCard = f & 32;
    r.dealerSeesTopAndBottom = f & 64;
    r.blind = f & 128;
}

}  // namespace

std::vector<std::uint8_t> encodeSave(const Match& m) {
    const MatchSetup& s = m.setup();
    std::vector<std::uint8_t> out{'K', 'S', 'V', kSaveVersion};
    put32(out, static_cast<std::uint32_t>(s.seed));
    put32(out, static_cast<std::uint32_t>(s.seed >> 32));
    out.push_back(static_cast<std::uint8_t>(s.firstDealer));
    out.push_back(static_cast<std::uint8_t>(s.difficulty));
    for (SeatKind k : s.seats) out.push_back(static_cast<std::uint8_t>(k));
    out.push_back(static_cast<std::uint8_t>(s.rules.targetScore));
    out.push_back(static_cast<std::uint8_t>(s.rules.baseValue));
    out.push_back(static_cast<std::uint8_t>(s.rules.gespanntMargin));
    out.push_back(static_cast<std::uint8_t>(s.rules.trumpObligation));
    out.push_back(static_cast<std::uint8_t>(s.rules.limitRule));
    out.push_back(static_cast<std::uint8_t>(s.rules.vierFoldPoints));
    out.push_back(ruleFlags(s.rules));
    out.push_back(static_cast<std::uint8_t>(static_cast<unsigned>(s.rules.weliGuater) | (s.rules.schlagSwap ? 0x10u : 0u) |
                                            (s.rules.betterCards ? 0x20u : 0u)));
    put32(out, static_cast<std::uint32_t>(m.log().size()));
    for (const LogEntry& e : m.log()) {
        out.push_back(static_cast<std::uint8_t>(e.seat));
        auto enc = net::encodeAction(e.action);
        out.push_back(enc[0]);
        out.push_back(enc[1]);
    }
    const std::uint16_t c = sum16(out);
    out.push_back(static_cast<std::uint8_t>(c));
    out.push_back(static_cast<std::uint8_t>(c >> 8));
    return out;
}

std::optional<SavedMatch> decodeSave(std::span<const std::uint8_t> d, SaveError& error) {
    error = SaveError::Corrupt;
    if (d.size() < 8 || d[0] != 'K' || d[1] != 'S' || d[2] != 'V') return std::nullopt;
    if (d[3] < 1 || d[3] > kSaveVersion) {
        error = SaveError::Incompatible;
        return std::nullopt;
    }
    const std::size_t end = d.size() - 2;
    if (sum16(d.subspan(0, end)) != static_cast<std::uint16_t>(d[end] | (d[end + 1] << 8))) return std::nullopt;

    Reader r{d.subspan(0, end), 4};
    SavedMatch saved;
    MatchSetup& s = saved.setup;
    const std::uint64_t lo = r.u32();
    s.seed = lo | (static_cast<std::uint64_t>(r.u32()) << 32);
    s.firstDealer = r.u8() % kSeats;
    s.difficulty = static_cast<Difficulty>(r.u8() % 3);
    for (SeatKind& k : s.seats) k = r.u8() ? SeatKind::Cpu : SeatKind::Human;
    s.rules.targetScore = r.u8();
    s.rules.baseValue = r.u8();
    s.rules.gespanntMargin = r.u8();
    s.rules.trumpObligation = static_cast<TrumpObligation>(r.u8() % 3);
    s.rules.limitRule = static_cast<LimitRule>(r.u8() % 2);
    s.rules.vierFoldPoints = r.u8();
    const std::uint8_t flags = r.u8();
    setRuleFlags(flags, s.rules);
    if (d[3] >= 2) {
        const std::uint8_t more = r.u8();
        if ((more & 0x0F) >= cards::kRankCount) return std::nullopt;
        s.rules.weliGuater = static_cast<Rank>(more & 0x0F);
        s.rules.schlagSwap = more & 0x10;
        s.rules.betterCards = more & 0x20;
    } else {
        // A match from before these rules goes on without them.
        s.rules.weliGuater = (flags & 8) ? Rank::Seven : Rank::Six;
        s.rules.schlagSwap = s.rules.betterCards = false;
    }
    const std::uint32_t count = r.u32();
    if (!r.ok || count > 4096 || s.rules.targetScore < 1) return std::nullopt;
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto seat = static_cast<std::int8_t>(r.u8());
        const std::uint8_t kind = r.u8(), payload = r.u8();
        auto action = net::decodeAction(kind, payload);
        if (!r.ok || (seat != LogEntry::kNextHand && (!action || seat < 0 || seat >= kSeats))) return std::nullopt;
        saved.log.push_back({seat, action ? *action : Action::accept()});
    }
    // Validate by replaying: every entry must be legal.
    Match check(s);
    for (const LogEntry& e : saved.log)
        if (!check.appendFromHost(e)) return std::nullopt;
    error = SaveError::None;
    return saved;
}

Match restoreMatch(const SavedMatch& saved) {
    Match m(saved.setup);
    for (const LogEntry& e : saved.log) m.appendFromHost(e);
    return m;
}

bool SaveFile::save(const Match& match) const { return writeFile(path_, encodeSave(match)); }

std::optional<SavedMatch> SaveFile::load(SaveError& error) const {
    const auto data = readFile(path_);
    if (data.empty()) {
        error = SaveError::Missing;
        return std::nullopt;
    }
    return decodeSave(data, error);
}

bool SaveFile::exists() const {
    std::FILE* f = std::fopen(path_.c_str(), "rb");
    if (!f) return false;
    std::fclose(f);
    return true;
}

void SaveFile::remove() const { std::remove(path_.c_str()); }

}  // namespace kortnen
