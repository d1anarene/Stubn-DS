#pragma once

// Simulated radio for desktop tools and tests: several Radio objects sharing
// one `Air` behave like consoles in range of each other (lossless).

#include <cstring>
#include <deque>
#include <utility>
#include <vector>

#include "stubn/net/radio.hpp"

namespace stubn::net {

/// The shared "air" between simulated radios.
struct Air {
    std::vector<std::uint8_t> hostPacket;  // latest broadcast
    std::uint32_t hostSeq = 0;
    bool hostUp = false;
    int players = 1;
    std::deque<std::pair<int, std::vector<std::uint8_t>>> toHost;
};

class LoopRadio final : public Radio {
public:
    LoopRadio(Air& air, std::uint32_t token, int link) : air_(air), token_(token), link_(link) {}

    bool available() const override { return true; }
    std::uint32_t token() const override { return token_; }
    std::string playerName() const override { return token_ == 111 ? "Vroni" : "Hansi"; }
    bool startHost(int) override {
        air_.hostUp = true;
        isHost_ = true;
        return true;
    }
    void hostSend(std::span<const std::uint8_t> p) override {
        air_.hostPacket.assign(p.begin(), p.end());
        ++air_.hostSeq;
    }
    void hostReceive(void (*fn)(void*, int, std::span<const std::uint8_t>), void* ctx) override {
        while (!air_.toHost.empty()) {
            auto msg = air_.toHost.front();
            air_.toHost.pop_front();
            fn(ctx, msg.first, msg.second);
        }
    }
    void closeLobby() override {}
    bool startScan() override {
        scanning_ = true;
        return true;
    }
    int hosts(std::span<HostInfo> out) override {
        if (!scanning_ || !air_.hostUp || out.empty()) return 0;
        out[0] = HostInfo{0, "Vroni", 1, 4, true};
        return 1;
    }
    void join(int) override { joined_ = true; }
    JoinState joinState() override { return joined_ ? JoinState::Connected : JoinState::Idle; }
    void clientSend(std::span<const std::uint8_t> p) override {
        if (joined_) air_.toHost.emplace_back(link_, std::vector<std::uint8_t>(p.begin(), p.end()));
    }
    bool clientReceive(std::span<std::uint8_t> out) override {
        if (!joined_ || air_.hostSeq == seen_ || air_.hostPacket.size() > out.size()) return false;
        std::memcpy(out.data(), air_.hostPacket.data(), air_.hostPacket.size());
        seen_ = air_.hostSeq;
        return true;
    }
    void stop() override {
        if (isHost_) air_.hostUp = false;
        joined_ = scanning_ = isHost_ = false;
    }

private:
    Air& air_;
    std::uint32_t token_;
    int link_;
    bool isHost_ = false, scanning_ = false, joined_ = false;
    std::uint32_t seen_ = 0;
};

}  // namespace stubn::net
