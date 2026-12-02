#pragma once

// Local multiplayer for Wattn, independent of the radio hardware.
//
// The host console is the authority: it owns the Match, runs the CPU seats and
// validates every action. Every frame it broadcasts one HostPacket (match
// setup, seat owners and a window of the action log); every client answers
// with one ClientPacket (how much of the log it has, plus at most one pending
// action of its own). Lost packets need no special handling: the next frame
// repeats the same information. See docs/architecture.md.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

#include "wattn/match.hpp"

namespace kortnen::wattn::net {

inline constexpr std::uint8_t kProtocolVersion = 1;
inline constexpr std::size_t kHostPacketSize = 96;
inline constexpr std::size_t kClientPacketSize = 32;
/// Player names travel as up to 12 UTF-8 bytes (10 firmware characters).
inline constexpr std::size_t kNameBytes = 12;
using PlayerName = std::array<char, kNameBytes + 1>;  // zero-terminated

/// Copies `name` into a PlayerName, cutting at a UTF-8 character boundary.
PlayerName makeName(std::string_view name);
inline constexpr int kMaxEntriesPerPacket = 20;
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

/// Packs an action into two bytes (kind, payload) and back.
std::array<std::uint8_t, 2> encodeAction(const Action& a);
std::optional<Action> decodeAction(std::uint8_t kind, std::uint8_t payload);

/// The authoritative side of a networked match.
class HostSession {
public:
    HostSession(TableMode mode, const Rules& rules, std::uint32_t hostToken);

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
    bool ready() const { return humansJoined() == humansNeeded(); }
    /// Seat owner tokens (0 = CPU or free).
    const std::array<std::uint32_t, kSeats>& seatTokens() const { return tokens_; }
    /// Names of the humans at the table ("" for CPU or free seats).
    std::string_view seatName(int seat) const { return names_[static_cast<std::size_t>(seat)].data(); }
    void setHostName(std::string_view name) { names_[0] = makeName(name); }

    /// Starts the match once everyone has joined.
    bool start(std::uint64_t seed);
    void close() { state_ = HostState::Closed; }

    Match* match() { return match_ ? &*match_ : nullptr; }
    const Match* match() const { return match_ ? &*match_ : nullptr; }
    /// Bit `s` set when seat `s` was taken over by a CPU after a disconnect.
    std::uint8_t replacedSeats() const { return replaced_; }

private:
    struct Client {
        std::uint32_t token = 0;
        int link = -1;
        int seat = -1;
        std::uint16_t ack = 0;
        int silentFrames = 0;
    };

    Client* findClient(std::uint32_t token);
    void dropClient(Client& c);

    TableMode mode_;
    Rules rules_;
    HostState state_ = HostState::Lobby;
    std::array<std::uint32_t, kSeats> tokens_{};
    std::array<Client, kSeats - 1> clients_{};
    std::array<PlayerName, kSeats> names_{};
    std::optional<Match> match_;
    std::uint8_t replaced_ = 0;
};

/// A console that joined a host. Keeps a replica of the match.
class ClientSession {
public:
    explicit ClientSession(std::uint32_t token, std::string_view name = {}) : token_(token), name_(makeName(name)) {}

    void receive(std::span<const std::uint8_t> packet);
    void tick() { ++silentFrames_; }
    ClientBuffer buildPacket() const;

    /// Queues the local player's action until the host has applied it.
    void submit(const Action& action);

    std::uint32_t token() const { return token_; }
    bool hostLost() const { return silentFrames_ > kTimeoutFrames || hostState_ == HostState::Closed; }
    bool heardFromHost() const { return heard_; }
    HostState hostState() const { return hostState_; }
    TableMode mode() const { return mode_; }
    /// Our seat, or -1 while the host has not given us one.
    int seat() const;
    int humansJoined() const;
    const std::array<std::uint32_t, kSeats>& seatTokens() const { return tokens_; }
    std::string_view seatName(int seat) const { return names_[static_cast<std::size_t>(seat)].data(); }
    Match* match() { return match_ ? &*match_ : nullptr; }
    const Match* match() const { return match_ ? &*match_ : nullptr; }

private:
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
};

}  // namespace kortnen::wattn::net
