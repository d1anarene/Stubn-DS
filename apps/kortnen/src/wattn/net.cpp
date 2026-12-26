#include "wattn/net.hpp"

#include <algorithm>
#include <cstring>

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
std::uint16_t get16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
std::uint32_t get32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

std::uint8_t encodeRuleFlags(const Rules& r) {
    return static_cast<std::uint8_t>(
        (r.guater ? 1 : 0) | (r.weliAlwaysTrump ? 2 : 0) |
        (r.limitRule == LimitRule::NoRaise ? 4 : 0) | (r.guaterLeadForcesTrump ? 8 : 0) |
        (r.schellAssGuaterIsWeli ? 32 : 0) |
        (r.cutterSeesBottomCard ? 64 : 0) | (r.dealerSeesTopAndBottom ? 128 : 0));
}

void decodeRuleFlags(std::uint8_t f, Rules& r) {
    r.guater = f & 1;
    r.weliAlwaysTrump = f & 2;
    r.limitRule = (f & 4) ? LimitRule::NoRaise : LimitRule::Vier;
    r.guaterLeadForcesTrump = f & 8;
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

// Host packet layout (protocol 4). Bytes 0..19: magic, version, state, mode,
// seat tokens. Lobby: [20] page, [21] commitment mask, page body from 32.
// Match: [20] body kind, [21] finished hands, [22..23] their contracts,
// [24..31] rules and log window, body from 32. A log body
// ends with the Schlags taken back; the final reveal uses all of its body, so
// rules must stay in the header.
constexpr std::size_t kPage = 20;
constexpr std::size_t kCommitMask = 21;
constexpr std::size_t kRosterEpoch = 22;  // counts roster changes
constexpr std::size_t kBodyKind = 20;
constexpr std::size_t kFinishedHands = 21;
constexpr std::size_t kLobbyNamesOffset = kHeaderSize;  // page 0
constexpr int kLobbyPages = 3;
constexpr std::uint8_t kBodyLog = 0;
constexpr std::uint8_t kBodyReveal = 1;
// Private block (one guest per frame), after the log entries.
constexpr std::size_t kPrivate = kHeaderSize + 3 * kMaxEntriesPerPacket;  // 59
constexpr std::size_t kPrivateCipher = kPrivate + 3;
// 5 cards, 2 peeks, Schlags 1|2, Schlag 3|Trumpf, counterpart card, 5 new cards.
// Everything stays in it for the rest of the hand, so a guest can replay any
// earlier step from the newest version.
constexpr std::size_t kPrivatePlain = 15;
constexpr std::size_t kPrivateMac = kPrivateCipher + kPrivatePlain;
constexpr std::size_t kWithdrawn = kPrivateMac + 16;  // Schlags taken back in the last two hands
static_assert(kWithdrawn + 2 <= kHostPacketSize);
// Header byte with the number of log entries (low half) and the rank of the
// Guater over the Weli (high half, 0 = none).
constexpr std::size_t kCountAndGuater = 30;
static_assert(kMaxEntriesPerPacket < 16);
/// A Schlag can be taken back twice (better cards and Schlagtausch).
constexpr int kMaxSchlags = 3;
constexpr std::uint8_t kHiddenPayload = 0xFF;
constexpr std::uint8_t kNoCard = 0xFF;

// Client packet layout: [2] bit 0 intent, bits 1..7 table view (lobby) or verdict (match), [3]
// chunk id, [4..7] token, [8..9] log ack, [10..13] pending action, [14] requested hand, [15]
// roster epoch, [16..31] rotating 16-byte chunk (name, key halves, commitment, sealed secret).
constexpr std::size_t kChunkId = 3;
constexpr std::size_t kRequestedHand = 14;
constexpr std::size_t kEpoch = 15;
constexpr std::size_t kChunk = 16;
enum Chunk : std::uint8_t {
    kChunkName,
    kChunkPubLow,
    kChunkPubHigh,
    kChunkCommit,
    kChunkSealed,
    kChunkMac,
    kChunkCount
};

using stubn::crypto::Bytes;

/// 7-bit digest of the table as a console sees it (tokens and shown
/// commitments). Guests send theirs so the host only starts once everyone
/// has seen every commitment; a guest checks the commitments itself later.
std::uint8_t viewOf(const std::array<std::uint32_t, kSeats>& tokens,
                    const std::array<Commitment, kSeats>& commits) {
    std::uint32_t h = 2166136261u;
    for (std::uint32_t t : tokens)
        for (int i = 0; i < 4; ++i) h = (h ^ ((t >> (8 * i)) & 0xFFu)) * 16777619u;
    for (const Commitment& c : commits)
        for (std::uint8_t byte : c) h = (h ^ byte) * 16777619u;
    return static_cast<std::uint8_t>((h ^ (h >> 7) ^ (h >> 14) ^ (h >> 21)) & 0x7F);
}

Bytes tokenBytes(std::uint8_t (&b)[4], std::uint32_t t) {
    for (int i = 0; i < 4; ++i) b[i] = static_cast<std::uint8_t>(t >> (8 * i));
    return Bytes(b, 4);
}

stubn::crypto::Key sessionKeyOr(bool& ok, const stubn::crypto::Key& mySecret,
                                const stubn::crypto::Key& theirPublic,
                                const stubn::crypto::Key& hostPub,
                                const stubn::crypto::Key& guestPub) {
    stubn::crypto::Key k{};
    static constexpr std::uint8_t kLabel[] = {'K', 'D', 'S', '2', ' ', 'k', 'e', 'y'};
    ok = stubn::crypto::sharedKey(k, mySecret, theirPublic,
                                  {Bytes(kLabel, sizeof(kLabel)), hostPub, guestPub});
    return k;
}

stubn::crypto::Nonce privateNonce(int seat, int hand, int version) {
    stubn::crypto::Nonce n{};
    n[0] = 'P';
    n[1] = static_cast<std::uint8_t>(seat);
    n[2] = static_cast<std::uint8_t>(hand);
    n[3] = static_cast<std::uint8_t>(hand >> 8);
    n[4] = static_cast<std::uint8_t>(version);
    return n;
}

stubn::crypto::Nonce revealNonce(const Commitment& c) {
    stubn::crypto::Nonce n{};
    n[0] = 'R';
    for (std::size_t i = 0; i < c.size(); ++i) n[1 + i] = c[i];
    return n;
}

// Contract of a finished hand: bits 0..3 Schlag (15 = never announced),
// bits 4..5 Trumpf, bit 6 set when no Trumpf was announced (a hand can end
// by a refused raise in between). 0xFF: nothing to reveal.
constexpr std::uint8_t kNoRank = 0x0F;
constexpr std::uint8_t kNoSuit = 0x40;
constexpr unsigned kNoTrump = 0x0F;
std::uint8_t packContract(std::optional<Rank> r, std::optional<Suit> s) {
    if (!r && !s) return 0xFF;
    return static_cast<std::uint8_t>((r ? static_cast<unsigned>(*r) : kNoRank) |
                                     (s ? static_cast<unsigned>(*s) << 4 : kNoSuit));
}

bool isAnnouncement(const Action& a) {
    return a.kind == Action::Kind::AnnounceSchlag || a.kind == Action::Kind::AnnounceTrump;
}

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
        case TableMode::TwoPartners:
            return kTwoPartners;
        case TableMode::TwoOpponents:
            return kTwoOpponents;
        case TableMode::FourHumans:
        default:
            return kFour;
    }
}

Commitment commitTo(const Secret& secret, std::uint32_t token) {
    static constexpr std::uint8_t kLabel[] = {'K', 'D', 'S', '2', ' ', 'c',
                                              'o', 'm', 'm', 'i', 't'};
    std::uint8_t t[4];
    Commitment c{};
    stubn::crypto::hash(c, {Bytes(kLabel, sizeof(kLabel)), tokenBytes(t, token), secret});
    return c;
}

std::uint64_t deriveSeed(const std::array<std::uint32_t, kSeats>& tokens,
                         const std::array<Secret, kSeats>& secrets) {
    static constexpr std::uint8_t kLabel[] = {'K', 'D', 'S', '2', ' ', 's', 'e', 'e', 'd'};
    std::uint8_t t[kSeats][4];
    std::array<std::uint8_t, 8> out{};
    stubn::crypto::hash(
        out, {Bytes(kLabel, sizeof(kLabel)), tokenBytes(t[0], tokens[0]), secrets[0],
              tokenBytes(t[1], tokens[1]), secrets[1], tokenBytes(t[2], tokens[2]), secrets[2],
              tokenBytes(t[3], tokens[3]), secrets[3]});
    std::uint64_t seed = 0;
    for (int i = 0; i < 8; ++i)
        seed |= static_cast<std::uint64_t>(out[static_cast<std::size_t>(i)]) << (8 * i);
    return seed;
}

Verification verifyMatch(const MatchSetup& setup, std::span<const LogEntry> log, int mySeat,
                         std::span<const Deal> myDeals, std::span<const HandPeeks> myPeeks,
                         std::uint8_t replacedSeats, const std::array<int, 2>& claimedScores) {
    // Replay everything with full knowledge: every move must be legal, every
    // CPU move must be exactly what the CPU decides, our cards must be the
    // ones we were dealt, and the score must be the one we saw.
    MatchSetup full = setup;
    full.perspective = -1;
    full.deals.clear();
    full.peeks.clear();
    for (int s = 0; s < kSeats; ++s) {
        // A seat taken over by a CPU after a disconnect may hold any legal
        // moves (we cannot know from when on the CPU played).
        if (replacedSeats & (1u << s)) full.seats[static_cast<std::size_t>(s)] = SeatKind::Human;
    }
    Match m(full);
    for (std::size_t i = 0; i < log.size(); ++i) {
        const LogEntry& e = log[i];
        if (e.seat == LogEntry::kNextHand) {
            if (!m.nextHand()) return Verification::Failed;
            continue;
        }
        const bool ourNewCards = e.action.kind == Action::Kind::Accept &&
                                 m.game().request() == Request::Better && m.game().isAnnouncer(mySeat);
        if (e.hidden || e.seat < 0 || e.seat >= kSeats) return Verification::Failed;
        if (full.seats[static_cast<std::size_t>(e.seat)] == SeatKind::Cpu) {
            if (m.game().currentSeat() != e.seat) return Verification::Failed;
            CpuPlayer cpu(Match::cpuSeed(full.seed, i, e.seat), full.difficulty);
            Action expected = cpu.decide(m.game().view(e.seat));
            if (isAnnouncement(expected) && !e.action.hasCard) expected.hasCard = false;
            if (encodeAction(expected) != encodeAction(e.action))
                return Verification::Failed;
        }
        Action replay = e.action;
        if (isAnnouncement(replay) && !replay.hasCard) {
            // The public log omits the exact card. Check that the real hand
            // contained the announced value before replaying it.
            for (Card card : m.game().hand(e.seat).cards()) {
                if (replay.kind == Action::Kind::AnnounceSchlag && card.rank == replay.rank)
                    replay = Action::schlag(card);
                if (replay.kind == Action::Kind::AnnounceTrump && card.suit == replay.suit)
                    replay = Action::trump(card);
                if (replay.hasCard) break;
            }
        }
        if (!m.submit(e.seat, replay)) return Verification::Failed;
        if (ourNewCards) {
            // The better cards must come from the committed shuffle, too.
            const auto cards = m.game().hand(mySeat).cards();
            if (!e.newCards || !std::equal(cards.begin(), cards.end(), e.newCards->begin(), e.newCards->end()))
                return Verification::Failed;
        }
    }
    if (m.game().phase() != Phase::MatchOver || m.game().scores() != claimedScores)
        return Verification::Failed;
    if (static_cast<int>(myDeals.size()) != m.handsDealt()) return Verification::Failed;
    const auto me = static_cast<std::size_t>(mySeat);
    for (int h = 0; h < m.handsDealt(); ++h) {
        const auto hi = static_cast<std::size_t>(h);
        if (m.dealt(h)[me] != myDeals[hi][me]) return Verification::Failed;
        const HandPeeks& truth = m.dealtPeeks(h);
        if (hi < myPeeks.size()) {
            if (truth.count[me] != myPeeks[hi].count[me]) return Verification::Failed;
            for (int k = 0; k < truth.count[me]; ++k)
                if (truth.cards[me][static_cast<std::size_t>(k)] !=
                    myPeeks[hi].cards[me][static_cast<std::size_t>(k)])
                    return Verification::Failed;
        }
    }
    return Verification::Confirmed;
}

std::array<std::uint8_t, 2> encodeAction(const Action& a) {
    std::uint8_t payload = 0;
    switch (a.kind) {
        case Action::Kind::AnnounceSchlag:
            payload = static_cast<std::uint8_t>(a.rank);
            break;
        case Action::Kind::AnnounceTrump:
            payload = static_cast<std::uint8_t>(a.suit);
            break;
        case Action::Kind::Play:
            payload = static_cast<std::uint8_t>(a.card.index());
            break;
        default:
            break;
    }
    if (isAnnouncement(a) && a.hasCard) payload = static_cast<std::uint8_t>(0x80 + a.card.index());
    return {static_cast<std::uint8_t>(a.kind), payload};
}

std::optional<Action> decodeAction(std::uint8_t kind, std::uint8_t payload) {
    if (payload >= 0x80 && payload < 0x80 + cards::kWattenDeckSize) {
        const Card card = Card::fromIndex(payload - 0x80);
        if (kind == static_cast<unsigned>(Action::Kind::AnnounceSchlag)) return Action::schlag(card);
        if (kind == static_cast<unsigned>(Action::Kind::AnnounceTrump)) return Action::trump(card);
    }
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
        case Action::Kind::Raise:
            return Action::raise();
        case Action::Kind::Accept:
            return Action::accept();
        case Action::Kind::Fold:
            return Action::fold();
        case Action::Kind::Concede:
            return Action::concede();
        case Action::Kind::AskBetter:
            return Action::askBetter();
        case Action::Kind::AskSwap:
            return Action::askSwap();
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// HostSession

HostSession::HostSession(TableMode mode, const Rules& rules, std::uint32_t hostToken,
                         const SessionSeed& random)
    : mode_(mode), rules_(rules) {
    tokens_[0] = hostToken;
    stubn::crypto::Entropy e;
    e.mix(random);
    e.draw(secretKey_);
    e.draw(secret_);
    publicKey_ = stubn::crypto::publicKey(secretKey_);
    commit_ = commitTo(secret_, hostToken);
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

bool HostSession::ready() const {
    if (humansJoined() != humansNeeded()) return false;
    const std::uint8_t epoch = epoch_;
    std::array<Commitment, kSeats> commits{};
    shownCommits(commits);
    const std::uint8_t view = viewOf(tokens_, commits);
    for (const Client& c : clients_) {
        if (c.token == 0) continue;
        if (!c.hasKey || !c.hasCommit || !c.revealed || c.epoch != epoch || c.view != view)
            return false;
    }
    return true;
}

void HostSession::dropClient(Client& c) {
    if (c.seat >= 0) {
        tokens_[static_cast<std::size_t>(c.seat)] = 0;
        ++epoch_;
        names_[static_cast<std::size_t>(c.seat)] = PlayerName{};
        if (state_ == HostState::Playing)
            replaced_ = static_cast<std::uint8_t>(replaced_ | (1u << c.seat));
        if (match_) match_->setSeatKind(c.seat, SeatKind::Cpu);
    }
    c = Client{};
    if (match_) match_->runCpus();
}

void HostSession::readLobbyChunk(Client& c, std::uint8_t id, const std::uint8_t* d) {
    switch (id) {
        case kChunkName:
            names_[static_cast<std::size_t>(c.seat)] = readName(d);
            break;
        case kChunkPubLow:
        case kChunkPubHigh: {
            const std::size_t at = id == kChunkPubLow ? 0 : 16;
            if (std::memcmp(&c.pub[at], d, 16) != 0) {
                std::memcpy(&c.pub[at], d, 16);
                c.hasKey = false;
            }
            c.pubParts = static_cast<std::uint8_t>(c.pubParts | (id == kChunkPubLow ? 1 : 2));
            if (c.pubParts == 3 && !c.hasKey) {
                bool ok = false;
                c.key = sessionKeyOr(ok, secretKey_, c.pub, publicKey_, c.pub);
                c.hasKey = ok;
            }
            break;
        }
        case kChunkCommit:
            if (!c.hasCommit || std::memcmp(c.commit.data(), d, 16) != 0) {
                std::memcpy(c.commit.data(), d, 16);
                c.hasCommit = true;
                c.revealed = false;  // a new commitment needs a new reveal
            }
            break;
        case kChunkSealed:
            std::memcpy(c.sealed.data(), d, 16);
            c.sealedParts = static_cast<std::uint8_t>(c.sealedParts | 1);
            break;
        case kChunkMac:
            std::memcpy(c.sealedMac.data(), d, 16);
            c.sealedParts = static_cast<std::uint8_t>(c.sealedParts | 2);
            break;
        default:
            break;
    }
    if ((id == kChunkSealed || id == kChunkMac) && c.sealedParts == 3 && c.hasKey && c.hasCommit &&
        !c.revealed) {
        // Chunks of an older secret fail here and are simply retried.
        Secret r{};
        if (stubn::crypto::open(r, c.key, revealNonce(c.commit), c.sealed, c.sealedMac) &&
            commitTo(r, c.token) == c.commit) {
            c.secret = r;
            c.revealed = true;
        }
    }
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
                slot = Client{};
                slot.token = token;
                slot.link = link;
                slot.seat = seat;
                tokens_[static_cast<std::size_t>(seat)] = token;
                ++epoch_;
                c = &slot;
                break;
            }
            break;
        }
    }
    if (!c) return;  // table full, or a stranger during a match
    c->link = link;
    c->silentFrames = 0;
    c->ack = get16(&p[8]);
    c->requestedHand = p[kRequestedHand];
    if (state_ == HostState::Playing && ((p[2] >> 1) & 3) <= static_cast<int>(Verification::Failed))
        c->verdict = static_cast<Verification>((p[2] >> 1) & 3);
    if (state_ == HostState::Lobby) {
        // The epoch belongs to the commitment: take both from the same packet,
        // or an old commitment could be shown as made for the new table.
        if (p[kChunkId] == kChunkCommit) c->epoch = p[kEpoch];
        c->view = static_cast<std::uint8_t>(p[2] >> 1);
        readLobbyChunk(*c, p[kChunkId], &p[kChunk]);
    }

    if (!match_ || !(p[2] & 1)) return;
    const std::uint16_t base = get16(&p[12]);
    std::optional<Action> a = decodeAction(p[10], p[11]);
    // An announcement intent carries a hand position, never a face-up card.
    if (p[10] == static_cast<unsigned>(Action::Kind::AnnounceSchlag) ||
        p[10] == static_cast<unsigned>(Action::Kind::AnnounceTrump)) {
        const auto cards = match_->game().hand(c->seat).cards();
        if (p[11] >= cards.size()) return;
        const Card card = cards[p[11]];
        a = p[10] == static_cast<unsigned>(Action::Kind::AnnounceSchlag)
                ? Action::schlag(card) : Action::trump(card);
    }
    // Only act on intents made against the current log: anything older was
    // already handled (or overtaken) and must not be applied twice.
    if (a && base == match_->log().size() && match_->submit(c->seat, *a)) match_->runCpus();
}

Verification HostSession::guestsVerdict() const {
    Verification v = Verification::Confirmed;
    for (const Client& c : clients_) {
        if (c.token == 0) continue;
        if (c.verdict == Verification::Failed) return Verification::Failed;
        if (c.verdict == Verification::Pending) v = Verification::Pending;
    }
    return v;
}

void HostSession::tick() {
    ++frame_;
    for (Client& c : clients_) {
        if (c.token != 0 && ++c.silentFrames > kTimeoutFrames) dropClient(c);
    }
}

bool HostSession::start() {
    if (state_ != HostState::Lobby || !ready()) return false;
    startTokens_ = tokens_;
    secrets_ = {};
    secrets_[0] = secret_;
    for (const Client& c : clients_)
        if (c.token != 0) secrets_[static_cast<std::size_t>(c.seat)] = c.secret;
    match_.emplace(setupFor(mode_, rules_, deriveSeed(startTokens_, secrets_)));
    match_->runCpus();
    state_ = HostState::Playing;
    return true;
}

std::uint8_t HostSession::shownCommits(std::array<Commitment, kSeats>& out) const {
    // Commitments are shown only once made for the current table.
    out = {};
    out[0] = commit_;
    std::uint8_t mask = 1;
    const std::uint8_t epoch = epoch_;
    for (const Client& c : clients_) {
        if (c.token == 0 || !c.hasCommit || c.epoch != epoch) continue;
        out[static_cast<std::size_t>(c.seat)] = c.commit;
        mask = static_cast<std::uint8_t>(mask | (1u << c.seat));
    }
    return mask;
}

void HostSession::writeLobbyPage(HostBuffer& b) const {
    const int page = static_cast<int>(frame_ % kLobbyPages);
    b[kPage] = static_cast<std::uint8_t>(page);
    std::array<Commitment, kSeats> commits{};
    const std::uint8_t mask = shownCommits(commits);
    b[kCommitMask] = mask;
    b[kRosterEpoch] = epoch_;
    auto putCommit = [&](std::size_t at, int seat) {
        if (mask & (1u << seat))
            std::memcpy(&b[at], commits[static_cast<std::size_t>(seat)].data(), 16);
    };
    if (page == 0) {
        for (int s = 0; s < kSeats; ++s)
            writeName(&b[kLobbyNamesOffset + kNameBytes * static_cast<std::size_t>(s)],
                      names_[static_cast<std::size_t>(s)]);
    } else if (page == 1) {
        std::memcpy(&b[32], publicKey_.data(), 32);
        putCommit(64, 0);
        putCommit(80, 1);
    } else {
        putCommit(32, 2);
        putCommit(48, 3);
    }
}

void HostSession::writePrivateBlock(std::uint8_t* out) const {
    out[0] = 0xFF;
    // One guest per frame, in turn.
    std::array<const Client*, kSeats - 1> active{};
    int n = 0;
    for (const Client& c : clients_)
        if (c.token != 0 && c.hasKey) active[static_cast<std::size_t>(n++)] = &c;
    if (n == 0) return;
    const Client& c = *active[frame_ % static_cast<std::uint32_t>(n)];
    const int current = match_->handsDealt() - 1;
    const int hand = std::min<int>(c.requestedHand, current);
    const auto seat = static_cast<std::size_t>(c.seat);

    std::array<std::uint8_t, kPrivatePlain> plain{};
    const Deal& d = match_->dealt(hand);
    for (std::size_t i = 0; i < kHandSize; ++i)
        plain[i] = static_cast<std::uint8_t>(d[seat][i].index());
    const HandPeeks& pk = match_->dealtPeeks(hand);
    plain[5] = pk.count[seat] > 0 ? static_cast<std::uint8_t>(pk.cards[seat][0].index()) : kNoCard;
    plain[6] = pk.count[seat] > 1 ? static_cast<std::uint8_t>(pk.cards[seat][1].index()) : kNoCard;
    // A guest may still be replaying a previous deal. Recover its calls
    // from the log, so a dropped packet cannot skip the private reveal.
    // The version counts what was added: it is part of the nonce, so the same
    // version always means the same plaintext.
    int version = 0;
    std::array<unsigned, kMaxSchlags> schlags;
    schlags.fill(kNoRank);
    unsigned trump = kNoTrump;
    std::fill(plain.begin() + 9, plain.end(), kNoCard);
    const int dealer = (match_->setup().firstDealer + hand) % kSeats;
    if (c.seat == dealer || c.seat == nextSeat(dealer)) {
        int index = 0;
        std::size_t named = 0;
        const LogEntry* schlag = nullptr;
        Request pending = Request::None;
        for (const auto& entry : match_->log()) {
            if (entry.seat == LogEntry::kNextHand) {
                if (++index > hand) break;
                continue;
            }
            if (index != hand) continue;
            const Action& a = entry.action;
            if (a.kind == Action::Kind::AnnounceSchlag) {
                schlag = &entry;
                if (named < schlags.size()) schlags[named++] = static_cast<unsigned>(a.rank);
                ++version;
            } else if (a.kind == Action::Kind::AnnounceTrump) {
                if (!schlag) break;
                trump = static_cast<unsigned>(a.suit);
                plain[9] = static_cast<std::uint8_t>((schlag->seat == c.seat ? a.card : schlag->action.card).index());
                ++version;
                break;
            } else if (a.kind == Action::Kind::AskBetter) {
                pending = Request::Better;
            } else if (a.kind == Action::Kind::AskSwap) {
                pending = Request::Swap;
            } else if (a.kind == Action::Kind::Accept && pending == Request::Better) {
                if (const auto& better = match_->betterDeal(hand))
                    for (std::size_t i = 0; i < kHandSize; ++i)
                        plain[10 + i] = static_cast<std::uint8_t>((*better)[seat][i].index());
                ++version;
            }
        }
    }
    plain[7] = static_cast<std::uint8_t>(schlags[0] | (schlags[1] << 4));
    plain[8] = static_cast<std::uint8_t>(schlags[2] | (trump << 4));
    out[0] = static_cast<std::uint8_t>(c.seat);
    out[1] = static_cast<std::uint8_t>(hand);
    out[2] = static_cast<std::uint8_t>(version);
    stubn::crypto::Tag mac{};
    stubn::crypto::seal(std::span<std::uint8_t>(out + 3, kPrivatePlain), mac, c.key,
                        privateNonce(c.seat, hand, version), plain);
    std::memcpy(out + 3 + kPrivatePlain, mac.data(), mac.size());
}

HostBuffer HostSession::buildPacket() const {
    HostBuffer b{};
    b[0] = kHostMagic;
    b[1] = kProtocolVersion;
    b[2] = static_cast<std::uint8_t>(state_);
    b[3] = static_cast<std::uint8_t>(mode_);
    for (int s = 0; s < kSeats; ++s)
        put32(&b[4 + 4 * static_cast<std::size_t>(s)], tokens_[static_cast<std::size_t>(s)]);
    if (!match_) {
        writeLobbyPage(b);
        return b;
    }

    const MatchSetup& setup = match_->setup();
    const Game& g = match_->game();
    b[24] = static_cast<std::uint8_t>(setup.rules.targetScore);
    b[25] = static_cast<std::uint8_t>(static_cast<unsigned>(setup.rules.trumpObligation) |
                                      (setup.rules.schlagSwap ? 0x10u : 0u) |
                                      (setup.rules.betterCards ? 0x20u : 0u) |
                                      (setup.rules.blind ? 0x80u : 0u));
    b[26] = encodeRuleFlags(setup.rules);
    b[kCountAndGuater] = static_cast<std::uint8_t>(static_cast<unsigned>(setup.rules.weliGuater) << 4);
    b[27] =
        static_cast<std::uint8_t>((replaced_ & 0x0F) | ((setup.rules.vierFoldPoints & 0x0F) << 4));
    b[31] = static_cast<std::uint8_t>((setup.rules.baseValue & 0x0F) |
                                      ((setup.rules.gespanntMargin & 0x0F) << 4));

    const auto& log = match_->log();
    // Contracts per hand, for revealing finished hidden ones (Blindwatten).
    const int finished = g.handsPlayed();
    std::uint8_t revealed[2] = {0xFF, 0xFF};
    std::uint8_t withdrawn[2] = {0xFF, 0xFF};
    {
        int hand = 0;
        std::optional<Rank> r;
        std::optional<Suit> su;
        std::uint8_t back1 = 0xFF;  // Schlags taken back, first in the low half
        auto close = [&]() {
            const int back = finished - 1 - hand;  // 0: last finished, 1: the one before
            if (back < 0 || back >= 2) return;
            revealed[back] = packContract(r, su);
            withdrawn[back] = back1;
        };
        for (const LogEntry& e : log) {
            if (e.seat == LogEntry::kNextHand) {
                close();
                ++hand;
                r.reset();
                su.reset();
                back1 = 0xFF;
            } else if (e.action.kind == Action::Kind::AnnounceSchlag) {
                if (r) {
                    const auto was = static_cast<unsigned>(*r);
                    back1 = static_cast<std::uint8_t>(back1 == 0xFF ? 0xF0 | was : (back1 & 0x0F) | (was << 4));
                }
                r = e.action.rank;
            } else if (e.action.kind == Action::Kind::AnnounceTrump) {
                su = e.action.suit;
            }
        }
        close();
    }
    b[kFinishedHands] = static_cast<std::uint8_t>(finished);
    b[22] = revealed[0];
    b[23] = revealed[1];

    std::size_t first = log.size();
    bool everyoneDone = true;
    for (const Client& c : clients_) {
        if (c.token == 0) continue;
        first = std::min<std::size_t>(first, c.ack);
        everyoneDone &= c.ack == log.size();
    }
    if (g.phase() == Phase::MatchOver && everyoneDone) {
        // Everyone has the whole log: reveal the random bytes so every guest
        // can replay and check the match.
        b[kBodyKind] = kBodyReveal;
        for (int s = 0; s < kSeats; ++s)
            std::memcpy(&b[kHeaderSize + 16 * static_cast<std::size_t>(s)],
                        secrets_[static_cast<std::size_t>(s)].data(), 16);
        return b;
    }
    b[kBodyKind] = kBodyLog;
    b[kWithdrawn] = withdrawn[0];
    b[kWithdrawn + 1] = withdrawn[1];

    // Send the log from the slowest client onwards. Announcements of the
    // running hand stay hidden in Blindwatten.
    const std::size_t count = std::min<std::size_t>(log.size() - first, kMaxEntriesPerPacket);
    put16(&b[28], static_cast<std::uint16_t>(first));
    b[kCountAndGuater] = static_cast<std::uint8_t>(b[kCountAndGuater] | count);
    int handOfFirst = 0;
    for (std::size_t i = 0; i < first; ++i) handOfFirst += log[i].seat == LogEntry::kNextHand;
    const int currentHand = match_->handsDealt() - 1;
    const bool live = g.phase() != Phase::HandOver && g.phase() != Phase::MatchOver;
    int hand = handOfFirst;
    for (std::size_t i = 0; i < count; ++i) {
        const LogEntry& e = log[first + i];
        if (e.seat == LogEntry::kNextHand) ++hand;
        std::uint8_t* q = &b[kHeaderSize + 3 * i];
        q[0] = static_cast<std::uint8_t>(e.seat);
        Action publicAction = e.action;
        publicAction.hasCard = false;
        auto enc = encodeAction(publicAction);
        q[1] = enc[0];
        q[2] = enc[1];
        if (e.action.kind == Action::Kind::Play && e.seat != LogEntry::kNextHand &&
            e.trickWinner >= 0)
            q[2] = static_cast<std::uint8_t>(q[2] | (e.trickWinner << 6));
        if (setup.rules.blind && live && hand == currentHand && e.seat != LogEntry::kNextHand &&
            isAnnouncement(e.action))
            q[2] = kHiddenPayload;
    }
    writePrivateBlock(&b[kPrivate]);
    return b;
}

// ---------------------------------------------------------------------------
// ClientSession

ClientSession::ClientSession(std::uint32_t token, std::string_view name, const SessionSeed& random)
    : token_(token), name_(makeName(name)) {
    entropy_.mix(random);
    entropy_.draw(secretKey_);
    publicKey_ = stubn::crypto::publicKey(secretKey_);
    entropy_.draw(secret_);
    commit_ = commitTo(secret_, token_);
}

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

void ClientSession::refreshSecret() {
    // Our random bytes belong to this table: if the players or the host's
    // commitment change, or another commitment changes after we revealed
    // (someone may have seen ours by then), we start over with fresh bytes.
    std::array<std::uint8_t, 32> binding{};
    std::uint8_t t[kSeats][4];
    const std::uint8_t epoch[1] = {epoch_};
    stubn::crypto::hash(binding, {tokenBytes(t[0], tokens_[0]), tokenBytes(t[1], tokens_[1]),
                                  tokenBytes(t[2], tokens_[2]), tokenBytes(t[3], tokens_[3]),
                                  commits_[0], Bytes(epoch, 1)});
    bool renew = binding != secretFor_;
    if (revealing_) {
        const int me = seat();
        for (int s = 0; s < kSeats; ++s)
            if (s != me && commits_[static_cast<std::size_t>(s)] !=
                               commitsAtReveal_[static_cast<std::size_t>(s)])
                renew = true;
    }
    if (!renew) return;
    entropy_.mix(frame_);
    entropy_.draw(secret_);
    commit_ = commitTo(secret_, token_);
    secretFor_ = binding;
    revealing_ = false;
}

bool ClientSession::mayReveal() const {
    const int me = seat();
    if (!hasHostKey_ || me < 0 || humansJoined() != static_cast<int>(humanSeats(mode_).size()))
        return false;
    if ((lobbyPages_ & 0x7) != 0x7) return false;  // a full round of pages since the last change
    for (int s : humanSeats(mode_))
        if (!(commitMask_ & (1u << s))) return false;
    return commits_[static_cast<std::size_t>(me)] == commit_;  // the host shows our current one
}

void ClientSession::readLobby(std::span<const std::uint8_t> p) {
    const int page = p[kPage] % kLobbyPages;
    if (p[kRosterEpoch] != epoch_) {
        epoch_ = p[kRosterEpoch];
        lobbyPages_ = 0;
    }
    if (p[kCommitMask] != commitMask_) {
        commitMask_ = p[kCommitMask];
        lobbyPages_ = 0;
    }
    lobbyPages_ = static_cast<std::uint8_t>(lobbyPages_ | (1u << page));
    auto getCommit = [&](std::size_t at, int seat) {
        Commitment c{};
        if (commitMask_ & (1u << seat)) std::memcpy(c.data(), &p[at], 16);
        commits_[static_cast<std::size_t>(seat)] = c;
    };
    if (page == 0) {
        // Names are only sent in the lobby; keep them for the match.
        for (int s = 0; s < kSeats; ++s)
            names_[static_cast<std::size_t>(s)] =
                readName(&p[kLobbyNamesOffset + kNameBytes * static_cast<std::size_t>(s)]);
    } else if (page == 1) {
        stubn::crypto::Key hostPub{};
        std::memcpy(hostPub.data(), &p[32], 32);
        if (!hasHostKey_ || hostPub != hostKey_) {
            hostKey_ = hostPub;
            bool ok = false;
            key_ = sessionKeyOr(ok, secretKey_, hostKey_, hostKey_, publicKey_);
            hasHostKey_ = ok;
        }
        getCommit(64, 0);
        getCommit(80, 1);
    } else {
        getCommit(32, 2);
        getCommit(48, 3);
    }
    refreshSecret();
    if (!revealing_ && mayReveal()) {
        revealing_ = true;
        commitsAtReveal_ = commits_;
    }
}

void ClientSession::readPrivate(const std::uint8_t* block) {
    const int me = seat();
    if (me < 0 || block[0] != me || !hasHostKey_) return;
    const int hand = block[1];
    const int version = block[2];
    std::array<std::uint8_t, kPrivatePlain> plain{};
    stubn::crypto::Tag mac{};
    std::memcpy(mac.data(), block + 3 + kPrivatePlain, mac.size());
    if (!stubn::crypto::open(plain, key_, privateNonce(me, hand, version),
                             Bytes(block + 3, kPrivatePlain), mac))
        return;
    const auto seatIndex = static_cast<std::size_t>(me);
    if (hand == static_cast<int>(deals_.size())) {
        Deal d{};
        for (auto& h : d) h.fill(Card::weli());  // placeholders for hands we may not see
        HandPeeks pk{};
        for (std::size_t i = 0; i < kHandSize; ++i) {
            if (plain[i] >= cards::kWattenDeckSize) return;
            d[seatIndex][i] = Card::fromIndex(plain[i]);
        }
        for (std::size_t k = 0; k < 2; ++k) {
            if (plain[5 + k] == kNoCard) break;
            if (plain[5 + k] >= cards::kWattenDeckSize) return;
            pk.cards[seatIndex][k] = Card::fromIndex(plain[5 + k]);
            pk.count[seatIndex] = static_cast<std::uint8_t>(k + 1);
        }
        deals_.push_back(d);
        peeks_.push_back(pk);
        if (match_) match_->addDeal(d, pk);
    }
    if (hand == privateHand_ ? version > privateVersion_ : hand > privateHand_) {
        privateHand_ = hand;
        privateVersion_ = static_cast<std::uint8_t>(version);
        privateSchlags_ = {static_cast<std::uint8_t>(plain[7] & 0x0F), static_cast<std::uint8_t>(plain[7] >> 4),
                           static_cast<std::uint8_t>(plain[8] & 0x0F)};
        const unsigned trump = plain[8] >> 4;
        privateTrump_.reset();
        if (trump < cards::kSuitCount) privateTrump_ = static_cast<Suit>(trump);
        privateCard_ = plain[9];
        privateNewCards_.reset();
        if (plain[10] < cards::kWattenDeckSize) {
            HandCards fresh{};
            for (std::size_t i = 0; i < kHandSize; ++i)
                fresh[i] = Card::fromIndex(std::min<int>(plain[10 + i], cards::kWattenDeckSize - 1));
            privateNewCards_ = fresh;
        }
    }
}

int ClientSession::schlagsThisHand() const {
    int n = 0;
    const auto& log = match_->log();
    for (std::size_t i = log.size(); i-- > 0 && log[i].seat != LogEntry::kNextHand;)
        n += log[i].action.kind == Action::Kind::AnnounceSchlag;
    return n;
}

void ClientSession::readLog(std::span<const std::uint8_t> p) {
    const int me = seat();
    const std::size_t first = get16(&p[28]);
    const std::size_t count = std::min<std::size_t>(p[kCountAndGuater] & 0x0F, kMaxEntriesPerPacket);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t index = first + i;
        if (index < match_->log().size()) continue;  // already have it
        if (index > match_->log().size()) break;     // gap: wait for resend
        const std::uint8_t* q = &p[kHeaderSize + 3 * i];
        LogEntry e{static_cast<std::int8_t>(q[0]), Action::accept()};
        if (e.seat != LogEntry::kNextHand) {
            std::uint8_t payload = q[2];
            const bool announcement =
                q[1] == static_cast<std::uint8_t>(Action::Kind::AnnounceSchlag) ||
                q[1] == static_cast<std::uint8_t>(Action::Kind::AnnounceTrump);
            if (q[1] == static_cast<std::uint8_t>(Action::Kind::Play)) {
                e.trickWinner = static_cast<std::int8_t>(payload >> 6);
                payload &= 0x3F;
            }
            if (announcement && payload == kHiddenPayload) {
                if (match_->game().knowsContract(me)) {
                    // We are an announcer: the host tells us privately.
                    const bool schlag =
                        q[1] == static_cast<std::uint8_t>(Action::Kind::AnnounceSchlag);
                    if (privateHand_ != handIndex_) break;  // not yet
                    if (schlag) {
                        const auto nth = static_cast<std::size_t>(schlagsThisHand());
                        if (nth >= privateSchlags_.size() || privateSchlags_[nth] == kNoRank) break;
                        payload = privateSchlags_[nth];
                    } else {
                        if (!privateTrump_) break;
                        payload = static_cast<std::uint8_t>(*privateTrump_);
                    }
                } else {
                    e.hidden = true;
                    payload = 0;  // placeholder, never shown
                }
            }
            std::optional<Action> a = decodeAction(q[1], payload);
            if (!a) break;
            e.action = *a;
            const Game& g = match_->game();
            if (a->kind == Action::Kind::Accept && g.request() == Request::Better && g.isAnnouncer(me)) {
                if (privateHand_ != handIndex_ || !privateNewCards_) break;
                e.newCards = privateNewCards_;
            }
            if (a->kind == Action::Kind::AnnounceTrump && g.isAnnouncer(me)) {
                if (privateHand_ != handIndex_ || !privateTrump_) break;
                if (privateCard_ < cards::kWattenDeckSize) e.shownCard = Card::fromIndex(privateCard_);
            }
        }
        if (!match_->appendFromHost(e)) break;
        if (e.seat == LogEntry::kNextHand) ++handIndex_;
    }
    if (intent_ && match_->log().size() > intentBase_) intent_.reset();
}

void ClientSession::readReveal(std::span<const std::uint8_t> p) {
    if (verification_ != Verification::Pending || !match_) return;
    if (match_->game().phase() != Phase::MatchOver) return;
    std::array<Secret, kSeats> secrets{};
    for (int s = 0; s < kSeats; ++s) {
        auto& sec = secrets[static_cast<std::size_t>(s)];
        std::memcpy(sec.data(), &p[kHeaderSize + 16 * static_cast<std::size_t>(s)], 16);
        const std::uint32_t t = startTokens_[static_cast<std::size_t>(s)];
        // Every human's bytes must be the ones committed to before anyone
        // revealed; ours must be ours.
        if (t != 0 && commitTo(sec, t) != commits_[static_cast<std::size_t>(s)]) {
            verification_ = Verification::Failed;
            return;
        }
    }
    const int me = seat();
    if (me < 0 || secrets[static_cast<std::size_t>(me)] != secret_) {
        verification_ = Verification::Failed;
        return;
    }
    // Fill in the hidden announcements from the host's reveals.
    std::vector<LogEntry> log = match_->log();
    int hand = 0;
    int named = 0;  // Schlags so far in this hand
    for (std::size_t i = 0; i < log.size(); ++i) {
        LogEntry& e = log[i];
        if (e.seat == LogEntry::kNextHand) {
            ++hand;
            named = 0;
            continue;
        }
        const bool schlag = e.action.kind == Action::Kind::AnnounceSchlag;
        const int nth = schlag ? named++ : 0;
        if (!e.hidden) continue;
        const Revealed known = static_cast<std::size_t>(hand) < contracts_.size()
                                   ? contracts_[static_cast<std::size_t>(hand)]
                                   : Revealed{};
        std::uint8_t c = known.contract;
        if (schlag) {
            // Taken back later? Then it is not the contract's Schlag.
            bool last = true;
            for (std::size_t k = i + 1; k < log.size() && log[k].seat != LogEntry::kNextHand; ++k)
                last &= log[k].action.kind != Action::Kind::AnnounceSchlag;
            if (!last) c = nth < 2 ? static_cast<std::uint8_t>((known.withdrawn >> (4 * nth)) & 0x0F) : kNoRank;
            if ((c & 0x0F) >= cards::kRankCount) c = kNoRank;
        }
        if (c == 0xFF || (schlag ? (c & 0x0F) == kNoRank : (c & kNoSuit) != 0)) {
            verification_ = Verification::Failed;
            return;
        }
        e.action = schlag ? Action::schlag(static_cast<Rank>(c & 0x0F))
                          : Action::trump(static_cast<Suit>((c >> 4) & 0x03));
        e.hidden = false;
    }
    MatchSetup setup = setupFor(mode_, rules_, deriveSeed(startTokens_, secrets));
    verification_ = verifyMatch(setup, log, me, deals_, peeks_, replaced_, match_->game().scores());
}

void ClientSession::receive(std::span<const std::uint8_t> p) {
    if (p.size() < kHostPacketSize || p[0] != kHostMagic || p[1] != kProtocolVersion) return;
    heard_ = true;
    silentFrames_ = 0;
    hostState_ = static_cast<HostState>(p[2]);
    mode_ = static_cast<TableMode>(p[3]);
    std::array<std::uint32_t, kSeats> tokens{};
    for (int s = 0; s < kSeats; ++s)
        tokens[static_cast<std::size_t>(s)] = get32(&p[4 + 4 * static_cast<std::size_t>(s)]);
    if (tokens != tokens_) {
        tokens_ = tokens;
        lobbyPages_ = 0;
    }
    if (hostState_ != HostState::Playing) {
        readLobby(p);
        return;
    }

    if (startTokens_ == std::array<std::uint32_t, kSeats>{}) startTokens_ = tokens_;
    rules_.targetScore = p[24];
    rules_.trumpObligation = static_cast<TrumpObligation>(p[25] & 0x03);
    rules_.schlagSwap = (p[25] & 0x10) != 0;
    rules_.betterCards = (p[25] & 0x20) != 0;
    const int weliGuater = p[kCountAndGuater] >> 4;
    rules_.weliGuater = static_cast<Rank>(weliGuater < cards::kRankCount ? weliGuater : 0);
    rules_.blind = (p[25] & 0x80) != 0;
    decodeRuleFlags(p[26], rules_);
    rules_.vierFoldPoints = p[27] >> 4;
    rules_.baseValue = p[31] & 0x0F;
    rules_.gespanntMargin = p[31] >> 4;
    replaced_ = static_cast<std::uint8_t>(replaced_ | (p[27] & 0x0F));

    // Contracts of finished hands (Blindwatten), kept for the final check.
    const int finished = p[kFinishedHands];
    for (int back = 0; back < 2; ++back) {
        const int h = finished - 1 - back;
        if (h < 0 || p[22 + back] == 0xFF) continue;
        if (contracts_.size() <= static_cast<std::size_t>(h))
            contracts_.resize(static_cast<std::size_t>(h) + 1);
        Revealed& r = contracts_[static_cast<std::size_t>(h)];
        r.contract = p[22 + back];
        // Whoever has the whole log also got a log body with these.
        if (p[kBodyKind] == kBodyLog) r.withdrawn = p[kWithdrawn + static_cast<std::size_t>(back)];
    }

    if (p[kBodyKind] == kBodyReveal) {
        readReveal(p);
        return;
    }
    readPrivate(&p[kPrivate]);
    if (!match_) {
        if (deals_.empty() || seat() < 0) return;  // waiting for our first cards
        MatchSetup setup = setupFor(mode_, rules_, 0);
        // Replicas never run CPUs: the host decides for them.
        setup.seats = {SeatKind::Human, SeatKind::Human, SeatKind::Human, SeatKind::Human};
        setup.perspective = seat();
        setup.deals = deals_;
        setup.peeks = peeks_;
        match_.emplace(setup);
    }
    readLog(p);
}

ClientBuffer ClientSession::buildPacket() const {
    ClientBuffer b{};
    b[0] = kClientMagic;
    b[1] = kProtocolVersion;
    put32(&b[4], token_);
    put16(&b[8], static_cast<std::uint16_t>(match_ ? match_->log().size() : 0));
    // Request the next private deal only once this one is fully replayed.
    const bool next = match_ && match_->game().phase() == Phase::HandOver;
    b[kRequestedHand] = static_cast<std::uint8_t>(handIndex_ + (next ? 1 : 0));
    b[kEpoch] = epoch_;
    // The view includes our *current* commitment: the host must not start
    // while it still shows one we have replaced.
    // During the match the same bits carry our verdict on the result.
    std::array<Commitment, kSeats> view = commits_;
    if (seat() >= 0) view[static_cast<std::size_t>(seat())] = commit_;
    b[2] = static_cast<std::uint8_t>((hostState_ == HostState::Playing
                                          ? static_cast<unsigned>(verification_)
                                          : viewOf(tokens_, view))
                                     << 1);
    if (intent_) {
        b[2] |= 1;
        auto enc = encodeAction(*intent_);
        b[10] = enc[0];
        b[11] = enc[1];
        if (isAnnouncement(*intent_) && match_ && seat() >= 0) {
            b[11] = kNoCard;
            const auto cards = match_->game().hand(seat()).cards();
            for (std::size_t i = 0; i < cards.size(); ++i)
                if (intent_->hasCard && cards[i] == intent_->card) b[11] = static_cast<std::uint8_t>(i);
        }
        put16(&b[12], intentBase_);
    } else {
        b[10] = kNoAction;
    }
    // Rotating chunk: name and key always, the sealed secret once allowed.
    std::uint8_t chunks[kChunkCount];
    int n = 0;
    chunks[n++] = kChunkName;
    if (hostState_ == HostState::Lobby || !heard_) {
        chunks[n++] = kChunkPubLow;
        chunks[n++] = kChunkPubHigh;
        // Commit only once bound to the host's commitment and our seat;
        // an earlier one would be replaced and make everyone start over.
        if (hasHostKey_ && seat() >= 0) chunks[n++] = kChunkCommit;  // page 1 seen
        if (revealing_) {
            chunks[n++] = kChunkSealed;
            chunks[n++] = kChunkMac;
        }
    }
    const std::uint8_t id = chunks[frame_ % static_cast<std::uint32_t>(n)];
    b[kChunkId] = id;
    std::uint8_t* d = &b[kChunk];
    switch (id) {
        case kChunkName:
            writeName(d, name_);
            break;
        case kChunkPubLow:
            std::memcpy(d, publicKey_.data(), 16);
            break;
        case kChunkPubHigh:
            std::memcpy(d, publicKey_.data() + 16, 16);
            break;
        case kChunkCommit:
            std::memcpy(d, commit_.data(), 16);
            break;
        case kChunkSealed:
        case kChunkMac: {
            std::array<std::uint8_t, 16> sealed{};
            stubn::crypto::Tag mac{};
            stubn::crypto::seal(sealed, mac, key_, revealNonce(commit_), secret_);
            std::memcpy(d, id == kChunkSealed ? sealed.data() : mac.data(), 16);
            break;
        }
        default:
            break;
    }
    return b;
}

}  // namespace kortnen::wattn::net
