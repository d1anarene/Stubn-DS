#pragma once

#include "stubn/net/radio.hpp"

namespace stubn::nds {

using net::Radio;

/// Radio over DSWifi local multiplayer mode (see
/// documentation/local_multiplayer_mode.md in the DSWifi sources). The library
/// is initialised lazily with WIFI_LOCAL_ONLY, so single-player games never
/// power up the radio and the IP stack's RAM is never allocated.
class NdsRadio final : public Radio {
public:
    static constexpr int kReplyBytes = 32;
    static constexpr int kMaxBroadcastBytes = 96;
    NdsRadio(const char* beacon, std::uint32_t gameId, int broadcastSize)
        : beacon_(beacon), gameId_(gameId), broadcastSize_(broadcastSize) {}
    bool available() const override { return true; }
    std::uint32_t token() const override { return token_; }
    std::string playerName() const override;

    bool startHost(int maxClients) override;
    void hostSend(std::span<const std::uint8_t> packet) override;
    void hostReceive(void (*fn)(void*, int, std::span<const std::uint8_t>), void* ctx) override;
    void closeLobby() override;

    bool startScan() override;
    int hosts(std::span<HostInfo> out) override;
    void join(int hostId) override;
    JoinState joinState() override;
    void clientSend(std::span<const std::uint8_t> packet) override;
    bool clientReceive(std::span<std::uint8_t> out) override;

    void stop() override;

private:
    enum class Mode { Off, HostStarting, Host, ClientStarting, Scanning, Joining, Client };

    bool ensureInit();

    Mode mode_ = Mode::Off;
    bool initialised_ = false;
    std::uint32_t token_ = 0;
    const char* beacon_;
    std::uint32_t gameId_;
    int broadcastSize_;
};

}  // namespace stubn::nds
