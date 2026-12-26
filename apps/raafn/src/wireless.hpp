#pragma once

#include <array>
#include <span>

#include "duel.hpp"
#include "stubn/net/radio.hpp"

namespace raafn {

// The host is always fighter 0. Both machines run the same simulation.
class Wireless {
public:
    using Radio = stubn::net::Radio;
    static constexpr std::uint32_t kGameId = 0x52414146;  // RAAF
    static constexpr int kBytes = 32;
    static constexpr int kTimeout = 300;
    enum class State { Off, Hosting, Scanning, Joining, Playing, Lost, Mismatch };
    struct Step {
        Intent input[2]{};
        bool proceed[2]{};
    };

    explicit Wireless(Radio* radio = nullptr) : radio_(radio) {}
    void start(bool host, int fighter, std::uint32_t seed);
    int scan(std::span<Radio::HostInfo> out);
    void join(int id);
    void pollLobby();
    void stop();
    State state() const { return state_; }
    int side() const { return host_ ? 0 : 1; }
    std::string playerName() const { return radio_ ? radio_->playerName() : std::string{}; }
    int opponent() const { return opponent_; }
    std::uint32_t frame() const { return frame_; }
    bool stalled() const { return idle_ >= 20; }
    // Called even during the results screen. An unconfirmed step never advances time.
    bool exchange(Intent local, bool proceed, const Fight& fight, const Duel& duel, unsigned ready,
                  Step& step);
    static std::uint32_t checksum(const Fight&, const Duel&, unsigned ready);

private:
    using Packet = std::array<std::uint8_t, kBytes>;
    void send(bool playing);
    void receive();
    void accept(std::span<const std::uint8_t> bytes);
    void fail(State why);
    Radio* radio_;
    State state_ = State::Off;
    bool host_ = false;
    int pick_ = 0, opponent_ = -1, idle_ = 0;
    std::uint32_t session_ = 0, frame_ = 0, remoteFrame_ = 0;
    bool received_ = false, sampled_ = false;
    std::uint16_t pending_ = 0;
    // Ring slots cover [frame - 4, frame + 3], including three future inputs.
    std::array<std::uint16_t, 8> local_{}, remote_{};
    std::array<std::uint32_t, 8> checks_{};
};
}  // namespace raafn
