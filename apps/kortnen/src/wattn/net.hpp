#pragma once

// Local multiplayer for Wattn, independent of the radio hardware.
//
// The host console is the authority: it owns the Match, runs the CPU seats and
// validates every action. Every frame it broadcasts one HostPacket (seat
// owners, rules, a window of the action log and one encrypted private block);
// every client answers with one ClientPacket (how much of the log it has, at
// most one pending action of its own, and a rotating lobby chunk). Lost packets
// need no special handling: the next frame repeats the same information.
//
// Fair play (protocol 3, docs/design/fair-play.md): nobody chooses the shuffle
// alone (commit-reveal of random bytes from every console), guests receive only
// their own cards (encrypted per guest after an X25519 key exchange), and at
// the end every guest replays the whole match from the revealed seed and
// confirms the result only if it matches. See docs/architecture.md.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

#include "stubn/crypto/crypto.hpp"
#include "wattn/match.hpp"

namespace kortnen::wattn::net {

inline constexpr std::uint8_t kProtocolVersion = 4;
inline constexpr std::size_t kHostPacketSize = 96;
inline constexpr std::size_t kClientPacketSize = 32;
/// Player names travel as up to 12 UTF-8 bytes (10 firmware characters).
inline constexpr std::size_t kNameBytes = 12;
using PlayerName = std::array<char, kNameBytes + 1>;  // zero-terminated

/// Copies `name` into a PlayerName, cutting at a UTF-8 character boundary.
PlayerName makeName(std::string_view name);
inline constexpr int kMaxEntriesPerPacket = 9;
/// Random bytes each console contributes to the shuffle.
inline constexpr std::size_t kSecretBytes = 16;
using Secret = std::array<std::uint8_t, kSecretBytes>;
using Commitment = std::array<std::uint8_t, 16>;
/// Fresh randomness handed to a session when it is created.
using SessionSeed = std::array<std::uint8_t, 32>;

/// Binds a console's random bytes to its token before anyone reveals.
Commitment commitTo(const Secret& secret, std::uint32_t token);
/// The match seed: a hash over every human seat's token and random bytes.
std::uint64_t deriveSeed(const std::array<std::uint32_t, kSeats>& tokens,
                         const std::array<Secret, kSeats>& secrets);

/// Outcome of a guest's check of the finished match.
enum class Verification : std::uint8_t {
    Pending,    ///< Match running, or the host's reveal has not arrived yet.
    Confirmed,  ///< Replayed from the revealed seed: same deals, legal moves, same score.
    Failed,     ///< Something did not match: the result is not confirmed.
};
/// Frames without hearing from the other side before it counts as gone.
inline constexpr int kTimeoutFrames = 180;
/// Game ID announced in beacons so only Kortnen hosts are listed.
inline constexpr std::uint32_t kGameId = 0x4B4F5254;  // "KORT"

/// Who plays at the table. The host always takes seat 0.
enum class TableMode : std::uint8_t {
    TwoPartners,   ///< Human + Human vs CPU + CPU
    TwoOpponents,  ///< Human + CPU vs Human + CPU
    FourHumans,    ///< Human + Human vs Human + Human
};

/// Seats taken by humans in `mode`, in the order consoles are given them.
std::span<const int> humanSeats(TableMode mode);

enum class HostState : std::uint8_t { Lobby, Playing, Closed };

using HostBuffer = std::array<std::uint8_t, kHostPacketSize>;
using ClientBuffer = std::array<std::uint8_t, kClientPacketSize>;

/// What one replay of a finished match found (see verifyMatch).
Verification verifyMatch(const MatchSetup& setup, std::span<const LogEntry> log, int mySeat,
                         std::span<const Deal> myDeals, std::span<const HandPeeks> myPeeks,
                         std::uint8_t replacedSeats, const std::array<int, 2>& claimedScores);

/// Packs an action into two bytes (kind, payload) and back.
std::array<std::uint8_t, 2> encodeAction(const Action& a);
std::optional<Action> decodeAction(std::uint8_t kind, std::uint8_t payload);

/// The authoritative side of a networked match.
class HostSession {
public:
    HostSession(TableMode mode, const Rules& rules, std::uint32_t hostToken,
                const SessionSeed& random);

    TableMode mode() const { return mode_; }
    HostState state() const { return state_; }

    /// Handles a packet from the client reachable through `link`.
    void receive(int link, std::span<const std::uint8_t> packet);
    /// Advances timeouts by one frame. Clients silent for too long lose their
    /// seat (in the lobby) or are replaced by a CPU player (during a match).
    void tick();
    /// Writes this frame's broadcast packet.
    HostBuffer buildPacket() const;

    /// Seats already owned by humans (host included).
    int humansJoined() const;
    int humansNeeded() const { return static_cast<int>(humanSeats(mode_).size()); }
    /// Everyone has joined and every guest's key and random bytes arrived.
    bool ready() const;
    /// Seat owner tokens (0 = CPU or free).
    const std::array<std::uint32_t, kSeats>& seatTokens() const { return tokens_; }
    /// Names of the humans at the table ("" for CPU or free seats).
    std::string_view seatName(int seat) const {
        return names_[static_cast<std::size_t>(seat)].data();
    }
    void setHostName(std::string_view name) { names_[0] = makeName(name); }

    /// Starts the match once ready(); the seed comes from every console.
    bool start();
    void close() { state_ = HostState::Closed; }

    Match* match() { return match_ ? &*match_ : nullptr; }
    const Match* match() const { return match_ ? &*match_ : nullptr; }
    /// Bit `s` set when seat `s` was taken over by a CPU after a disconnect.
    std::uint8_t replacedSeats() const { return replaced_; }
    /// Failed if any guest could not confirm the match, Confirmed once all did.
    Verification guestsVerdict() const;

private:
    struct Client {
        std::uint32_t token = 0;
        int link = -1;
        int seat = -1;
        std::uint16_t ack = 0;
        int silentFrames = 0;
        // Lobby crypto, assembled from rotating chunks.
        stubn::crypto::Key pub{};
        std::uint8_t pubParts = 0;  ///< bit 0: low half, bit 1: high half
        bool hasKey = false;
        stubn::crypto::Key key{};  ///< Session key shared with this guest.
        bool hasCommit = false;
        Commitment commit{};
        std::array<std::uint8_t, 16> sealed{};
        stubn::crypto::Tag sealedMac{};
        std::uint8_t sealedParts = 0;
        bool revealed = false;
        Secret secret{};
        std::uint8_t requestedHand = 0;  ///< Private deal the guest is replaying.
        std::uint8_t epoch = 0xFF;    ///< Roster epoch the guest's commitment was made for.
        std::uint8_t view = 0;        ///< Digest of the commitments the guest has seen.
        Verification verdict = Verification::Pending;  ///< The guest's check of the match.
    };

    Client* findClient(std::uint32_t token);
    void dropClient(Client& c);
    void readLobbyChunk(Client& c, std::uint8_t id, const std::uint8_t* data);
    void writePrivateBlock(std::uint8_t* out) const;
    void writeLobbyPage(HostBuffer& b) const;
    /// Commitments currently shown to everyone; returns the seat mask.
    std::uint8_t shownCommits(std::array<Commitment, kSeats>& out) const;

    TableMode mode_;
    Rules rules_;
    HostState state_ = HostState::Lobby;
    std::array<std::uint32_t, kSeats> tokens_{};
    std::array<Client, kSeats - 1> clients_{};
    std::array<PlayerName, kSeats> names_{};
    std::optional<Match> match_;
    std::uint8_t replaced_ = 0;
    std::uint32_t frame_ = 0;
    std::uint8_t epoch_ = 0;  ///< Counts roster changes; commitments are made for one.
    stubn::crypto::Key secretKey_{};
    stubn::crypto::Key publicKey_{};
    Secret secret_{};
    Commitment commit_{};
    std::array<Secret, kSeats> secrets_{};  ///< Everyone's random bytes, kept from start().
    std::array<std::uint32_t, kSeats> startTokens_{};
};

/// A console that joined a host. Keeps a replica of the match.
class ClientSession {
public:
    ClientSession(std::uint32_t token, std::string_view name, const SessionSeed& random);

    void receive(std::span<const std::uint8_t> packet);
    void tick() {
        ++silentFrames_;
        ++frame_;
    }
    ClientBuffer buildPacket() const;

    /// Queues the local player's action until the host has applied it.
    void submit(const Action& action);

    std::uint32_t token() const { return token_; }
    bool hostLost() const {
        return silentFrames_ > kTimeoutFrames || hostState_ == HostState::Closed;
    }
    bool heardFromHost() const { return heard_; }
    HostState hostState() const { return hostState_; }
    TableMode mode() const { return mode_; }
    /// Our seat, or -1 while the host has not given us one.
    int seat() const;
    int humansJoined() const;
    const std::array<std::uint32_t, kSeats>& seatTokens() const { return tokens_; }
    std::string_view seatName(int seat) const {
        return names_[static_cast<std::size_t>(seat)].data();
    }
    Match* match() { return match_ ? &*match_ : nullptr; }
    const Match* match() const { return match_ ? &*match_ : nullptr; }
    /// Whether this guest confirmed the finished match (see Verification).
    Verification verification() const { return verification_; }

private:
    void readLobby(std::span<const std::uint8_t> p);
    void readPrivate(const std::uint8_t* block);
    void readLog(std::span<const std::uint8_t> p);
    /// Announcements of the Schlag in the current hand so far.
    int schlagsThisHand() const;
    void readReveal(std::span<const std::uint8_t> p);
    void refreshSecret();
    bool mayReveal() const;

    std::uint32_t token_;
    PlayerName name_{};
    std::array<PlayerName, kSeats> names_{};
    bool heard_ = false;
    int silentFrames_ = 0;
    HostState hostState_ = HostState::Lobby;
    TableMode mode_ = TableMode::FourHumans;
    std::array<std::uint32_t, kSeats> tokens_{};
    std::optional<Match> match_;
    std::optional<Action> intent_;
    std::uint16_t intentBase_ = 0;
    std::uint32_t frame_ = 0;
    Rules rules_{};
    // Fair play.
    stubn::crypto::Entropy entropy_;
    stubn::crypto::Key secretKey_{};
    stubn::crypto::Key publicKey_{};
    Secret secret_{};
    Commitment commit_{};
    std::array<std::uint8_t, 32>
        secretFor_{};         ///< Roster and host commitment our secret is bound to.
    bool revealing_ = false;  ///< We have started sending our secret.
    std::array<Commitment, kSeats> commitsAtReveal_{};
    bool hasHostKey_ = false;
    stubn::crypto::Key hostKey_{};
    stubn::crypto::Key key_{};  ///< Session key shared with the host.
    std::array<Commitment, kSeats> commits_{};
    std::uint8_t commitMask_ = 0;
    std::uint8_t epoch_ = 0;       ///< The host's roster epoch.
    std::uint8_t lobbyPages_ = 0;  ///< Lobby pages seen since the last change.
    // Hidden information of the current hand (Blindwatten knowers).
    int privateHand_ = -1;
    std::uint8_t privateVersion_ = 0;
    std::array<std::uint8_t, 3> privateSchlags_{};  ///< Every Schlag named (0x0F: none), in order.
    std::optional<Suit> privateTrump_;
    std::uint8_t privateCard_ = 0xFF;               ///< The other announcer's card.
    std::optional<HandCards> privateNewCards_;      ///< Our cards after "better cards".
    int handIndex_ = 0;        ///< Hand of the current log position.
    std::vector<Deal> deals_;  ///< Our private deals, by hand.
    std::vector<HandPeeks> peeks_;
    struct Revealed {
        std::uint8_t contract = 0xFF;   ///< See packContract; 0xFF unknown.
        std::uint8_t withdrawn = 0xFF;  ///< Schlag ranks taken back, first in the low half.
    };
    std::vector<Revealed> contracts_;  ///< Per finished hand.
    std::array<std::uint32_t, kSeats> startTokens_{};
    std::uint8_t replaced_ = 0;
    Verification verification_ = Verification::Pending;
};

}  // namespace kortnen::wattn::net
