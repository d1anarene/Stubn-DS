#include "wattn/net.hpp"

#include <algorithm>

namespace kortnen::wattn::net {

namespace {

constexpr std::uint8_t kHostMagic = 'K';
constexpr std::uint8_t kClientMagic = 'k';
constexpr std::size_t kHeaderSize = 32;
constexpr std::uint8_t kNoAction = 0xFF;

// Little-endian helpers; packets are byte arrays so layout never depends on
// struct padding or the CPU.
void put16(std::uint8_t* p, std::uint16_t v) {
    p[0] = static_cast<std::uint8_t>(v);
    p[1] = static_cast<std::uint8_t>(v >> 8);
}
void put32(std::uint8_t* p, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = static_cast<std::uint8_t>(v >> (8 * i));
}
std::uint16_t get16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
std::uint32_t get32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

std::uint8_t encodeRuleFlags(const Rules& r) {
    return static_cast<std::uint8_t>((r.guater ? 1 : 0) | (r.weliAlwaysTrump ? 2 : 0) |
                                     (r.limitRule == LimitRule::NoRaise ? 4 : 0) |
                                     (r.guaterLeadForcesTrump ? 8 : 0) | (r.weliSchlagHasGuater ? 16 : 0) |
                                     (r.schellAssGuaterIsWeli ? 32 : 0) | (r.cutterSeesBottomCard ? 64 : 0) |
                                     (r.dealerSeesTopAndBottom ? 128 : 0));
}

void decodeRuleFlags(std::uint8_t f, Rules& r) {
    r.guater = f & 1;
    r.weliAlwaysTrump = f & 2;
    r.limitRule = (f & 4) ? LimitRule::NoRaise : LimitRule::Vier;
    r.guaterLeadForcesTrump = f & 8;
    r.weliSchlagHasGuater = f & 16;
    r.schellAssGuaterIsWeli = f & 32;
    r.cutterSeesBottomCard = f & 64;
    r.dealerSeesTopAndBottom = f & 128;
}

constexpr int kTwoPartners[] = {0, 2};
constexpr int kTwoOpponents[] = {0, 1};
constexpr int kFour[] = {0, 1, 2, 3};

MatchSetup setupFor(TableMode mode, const Rules& rules, std::uint64_t seed) {
    MatchSetup s;
    s.rules = rules;
    s.seed = seed;
    s.firstDealer = 3;
    s.seats = {SeatKind::Cpu, SeatKind::Cpu, SeatKind::Cpu, SeatKind::Cpu};
    for (int seat : humanSeats(mode)) s.seats[static_cast<std::size_t>(seat)] = SeatKind::Human;
    return s;
}

constexpr std::size_t kClientNameOffset = 16;
constexpr std::size_t kLobbyNamesOffset = kHeaderSize;  // lobby packets carry no log

}  // namespace

PlayerName makeName(std::string_view name) {
    PlayerName out{};
    std::size_t n = std::min(name.size(), kNameBytes);
    // Don't cut a multi-byte UTF-8 sequence in half.
    while (n > 0 && n < name.size() && (static_cast<unsigned char>(name[n]) & 0xC0) == 0x80) --n;
    for (std::size_t i = 0; i < n; ++i) out[i] = name[i];
    return out;
}

namespace {
PlayerName readName(const std::uint8_t* p) {
    std::size_t len = 0;
    while (len < kNameBytes && p[len] != 0) ++len;
    return makeName(std::string_view(reinterpret_cast<const char*>(p), len));
}
void writeName(std::uint8_t* p, const PlayerName& name) {
    for (std::size_t i = 0; i < kNameBytes; ++i) p[i] = static_cast<std::uint8_t>(name[i]);
}
}  // namespace

std::span<const int> humanSeats(TableMode mode) {
    switch (mode) {
        case TableMode::TwoPartners: return kTwoPartners;
        case TableMode::TwoOpponents: return kTwoOpponents;
        case TableMode::FourHumans:
        default: return kFour;
    }
}

std::array<std::uint8_t, 2> encodeAction(const Action& a) {
    std::uint8_t payload = 0;
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag: payload = static_cast<std::uint8_t>(a.rank); break;
        case Action::Kind::AnnounceTrump: payload = static_cast<std::uint8_t>(a.suit); break;
        case Action::Kind::Play: payload = static_cast<std::uint8_t>(a.card.index()); break;
        default: break;
    }
    return {static_cast<std::uint8_t>(a.kind), payload};
}

std::optional<Action> decodeAction(std::uint8_t kind, std::uint8_t payload) {
    switch (static_cast<Action::Kind>(kind)) {
        case Action::Kind::AnnounceSchlag:
            if (payload >= cards::kRankCount) return std::nullopt;
            return Action::schlag(static_cast<Rank>(payload));
        case Action::Kind::AnnounceTrump:
            if (payload >= cards::kSuitCount) return std::nullopt;
            return Action::trump(static_cast<Suit>(payload));
        case Action::Kind::Play:
            if (payload >= cards::kWattenDeckSize) return std::nullopt;
            return Action::play(Card::fromIndex(payload));
        case Action::Kind::Raise: return Action::raise();
        case Action::Kind::Accept: return Action::accept();
        case Action::Kind::Fold: return Action::fold();
        case Action::Kind::Concede: return Action::concede();
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// HostSession

HostSession::HostSession(TableMode mode, const Rules& rules, std::uint32_t hostToken)
    : mode_(mode), rules_(rules) {
    tokens_[0] = hostToken;
}

HostSession::Client* HostSession::findClient(std::uint32_t token) {
    for (Client& c : clients_)
        if (c.token == token && token != 0) return &c;
    return nullptr;
}

int HostSession::humansJoined() const {
    int n = 0;
    for (int seat : humanSeats(mode_))
        if (tokens_[static_cast<std::size_t>(seat)] != 0) ++n;
    return n;
}

void HostSession::dropClient(Client& c) {
    if (c.seat >= 0) {
        tokens_[static_cast<std::size_t>(c.seat)] = 0;
        names_[static_cast<std::size_t>(c.seat)] = PlayerName{};
        if (state_ == HostState::Playing) replaced_ = static_cast<std::uint8_t>(replaced_ | (1u << c.seat));
        if (match_) match_->setSeatKind(c.seat, SeatKind::Cpu);
    }
    c = Client{};
    if (match_) match_->runCpus();
}

void HostSession::receive(int link, std::span<const std::uint8_t> p) {
    if (p.size() < kClientPacketSize || p[0] != kClientMagic || p[1] != kProtocolVersion) return;
    const std::uint32_t token = get32(&p[4]);
    if (token == 0 || token == tokens_[0]) return;

    Client* c = findClient(token);
    if (!c && state_ == HostState::Lobby) {
        // New console: give it the next free human seat.
        for (int seat : humanSeats(mode_)) {
            if (tokens_[static_cast<std::size_t>(seat)] != 0) continue;
            for (Client& slot : clients_) {
                if (slot.token != 0) continue;
                slot = Client{token, link, seat, 0, 0};
                tokens_[static_cast<std::size_t>(seat)] = token;
                c = &slot;
                break;
            }
            break;
        }
    }
    if (!c) return;  // table full, or a stranger during a match
    names_[static_cast<std::size_t>(c->seat)] = readName(&p[kClientNameOffset]);
    c->link = link;
    c->silentFrames = 0;
    c->ack = get16(&p[8]);

    if (!match_ || !(p[2] & 1)) return;
    const std::uint16_t base = get16(&p[12]);
    std::optional<Action> a = decodeAction(p[10], p[11]);
    // Only act on intents made against the current log: anything older was
    // already handled (or overtaken) and must not be applied twice.
    if (a && base == match_->log().size() && match_->submit(c->seat, *a)) match_->runCpus();
}

void HostSession::tick() {
    for (Client& c : clients_) {
        if (c.token != 0 && ++c.silentFrames > kTimeoutFrames) dropClient(c);
    }
}

bool HostSession::start(std::uint64_t seed) {
    if (state_ != HostState::Lobby || !ready()) return false;
    // Only 32 bits of seed travel over the air; use exactly those here too.
    match_.emplace(setupFor(mode_, rules_, seed & 0xFFFFFFFFull));
    match_->runCpus();
    state_ = HostState::Playing;
    return true;
}

HostBuffer HostSession::buildPacket() const {
    HostBuffer b{};
    b[0] = kHostMagic;
    b[1] = kProtocolVersion;
    b[2] = static_cast<std::uint8_t>(state_);
    b[3] = static_cast<std::uint8_t>(mode_);
    for (int s = 0; s < kSeats; ++s) put32(&b[4 + 4 * static_cast<std::size_t>(s)], tokens_[static_cast<std::size_t>(s)]);
    if (!match_) {
        for (int s = 0; s < kSeats; ++s)
            writeName(&b[kLobbyNamesOffset + kNameBytes * static_cast<std::size_t>(s)], names_[static_cast<std::size_t>(s)]);
        return b;
    }

    const MatchSetup& setup = match_->setup();
    put32(&b[20], static_cast<std::uint32_t>(setup.seed));
    b[24] = static_cast<std::uint8_t>(setup.rules.targetScore);
    b[25] = static_cast<std::uint8_t>(static_cast<unsigned>(setup.rules.trumpObligation) | (setup.rules.blind ? 0x80u : 0u));
    b[26] = encodeRuleFlags(setup.rules);
    b[27] = static_cast<std::uint8_t>((replaced_ & 0x0F) | ((setup.rules.vierFoldPoints & 0x0F) << 4));

    // Send the log from the slowest client onwards.
    const auto& log = match_->log();
    std::size_t first = log.size();
    for (const Client& c : clients_)
        if (c.token != 0) first = std::min<std::size_t>(first, c.ack);
    const std::size_t count = std::min<std::size_t>(log.size() - first, kMaxEntriesPerPacket);
    put16(&b[28], static_cast<std::uint16_t>(first));
    b[30] = static_cast<std::uint8_t>(count);
    b[31] = static_cast<std::uint8_t>((setup.rules.baseValue & 0x0F) | ((setup.rules.gespanntMargin & 0x0F) << 4));
    for (std::size_t i = 0; i < count; ++i) {
        const LogEntry& e = log[first + i];
        std::uint8_t* q = &b[kHeaderSize + 3 * i];
        q[0] = static_cast<std::uint8_t>(e.seat);
        auto enc = encodeAction(e.action);
        q[1] = enc[0];
        q[2] = enc[1];
    }
    return b;
}

// ---------------------------------------------------------------------------
// ClientSession

int ClientSession::seat() const {
    for (int s = 0; s < kSeats; ++s)
        if (tokens_[static_cast<std::size_t>(s)] == token_) return s;
    return -1;
}

int ClientSession::humansJoined() const {
    int n = 0;
    for (int seat : humanSeats(mode_))
        if (tokens_[static_cast<std::size_t>(seat)] != 0) ++n;
    return n;
}

void ClientSession::submit(const Action& action) {
    if (!match_) return;
    intent_ = action;
    intentBase_ = static_cast<std::uint16_t>(match_->log().size());
}

void ClientSession::receive(std::span<const std::uint8_t> p) {
    if (p.size() < kHostPacketSize || p[0] != kHostMagic || p[1] != kProtocolVersion) return;
    heard_ = true;
    silentFrames_ = 0;
    hostState_ = static_cast<HostState>(p[2]);
    mode_ = static_cast<TableMode>(p[3]);
    for (int s = 0; s < kSeats; ++s) tokens_[static_cast<std::size_t>(s)] = get32(&p[4 + 4 * static_cast<std::size_t>(s)]);
    if (hostState_ != HostState::Playing) {
        // Names are only sent in the lobby; keep them for the match.
        for (int s = 0; s < kSeats; ++s)
            names_[static_cast<std::size_t>(s)] = readName(&p[kLobbyNamesOffset + kNameBytes * static_cast<std::size_t>(s)]);
        return;
    }

    if (!match_) {
        MatchSetup setup;
        setup.seed = get32(&p[20]);
        setup.rules.targetScore = p[24];
        setup.rules.trumpObligation = static_cast<TrumpObligation>(p[25] & 0x0F);
        setup.rules.blind = (p[25] & 0x80) != 0;
        decodeRuleFlags(p[26], setup.rules);
        setup.rules.vierFoldPoints = p[27] >> 4;
        setup.rules.baseValue = p[31] & 0x0F;
        setup.rules.gespanntMargin = p[31] >> 4;
        setup.firstDealer = 3;
        // Replicas never run CPUs: the host decides for them.
        setup.seats = {SeatKind::Human, SeatKind::Human, SeatKind::Human, SeatKind::Human};
        match_.emplace(setup);
    }

    const std::size_t first = get16(&p[28]);
    const std::size_t count = std::min<std::size_t>(p[30], kMaxEntriesPerPacket);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t index = first + i;
        if (index < match_->log().size()) continue;  // already have it
        if (index > match_->log().size()) break;     // gap: wait for resend
        const std::uint8_t* q = &p[kHeaderSize + 3 * i];
        std::optional<Action> a = decodeAction(q[1], q[2]);
        LogEntry e{static_cast<std::int8_t>(q[0]), a ? *a : Action::accept()};
        if ((e.seat != LogEntry::kNextHand && !a) || !match_->appendFromHost(e)) break;
    }
    if (intent_ && match_->log().size() > intentBase_) intent_.reset();
}

ClientBuffer ClientSession::buildPacket() const {
    ClientBuffer b{};
    b[0] = kClientMagic;
    b[1] = kProtocolVersion;
    put32(&b[4], token_);
    put16(&b[8], static_cast<std::uint16_t>(match_ ? match_->log().size() : 0));
    writeName(&b[kClientNameOffset], name_);
    if (intent_) {
        b[2] = 1;
        auto enc = encodeAction(*intent_);
        b[10] = enc[0];
        b[11] = enc[1];
        put16(&b[12], intentBase_);
    } else {
        b[10] = kNoAction;
    }
    return b;
}

}  // namespace kortnen::wattn::net
