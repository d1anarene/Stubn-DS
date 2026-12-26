#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace stubn::net {

/// Local wireless link between consoles (no router, no internet). The DS
/// implementation uses DSWifi's local multiplayer mode; desktop builds have
/// no radio, tests use a simulated one.
///
/// Packets are small fixed-size byte arrays exchanged once per frame: the
/// host broadcasts, every client answers.
class Radio {
public:
    struct HostInfo {
        int id = -1;
        std::string name;  ///< Host's player name (ASCII/Latin-1 only)
        int players = 0;
        int maxPlayers = 0;
        bool open = false;
    };

    enum class JoinState { Idle, Connecting, Connected, Failed };

    virtual ~Radio() = default;

    /// False if this build/console has no usable radio.
    virtual bool available() const = 0;
    /// Stable per-console identifier (e.g. derived from the MAC address).
    virtual std::uint32_t token() const = 0;
    /// The console owner's name (UTF-8), e.g. from the DS firmware settings.
    virtual std::string playerName() const { return {}; }

    // Host
    virtual bool startHost(int maxClients) = 0;
    virtual void hostSend(std::span<const std::uint8_t> packet) = 0;
    /// Calls `fn(link, packet)` for every client packet received since the last call.
    virtual void hostReceive(void (*fn)(void* ctx, int link, std::span<const std::uint8_t>),
                             void* ctx) = 0;
    /// Stops accepting new consoles (call when the match starts).
    virtual void closeLobby() = 0;

    // Client
    virtual bool startScan() = 0;
    /// Compatible hosts found so far.
    virtual int hosts(std::span<HostInfo> out) = 0;
    virtual void join(int hostId) = 0;
    virtual JoinState joinState() = 0;
    virtual void clientSend(std::span<const std::uint8_t> packet) = 0;
    /// Copies the newest host packet into `out`; false if none arrived.
    virtual bool clientReceive(std::span<std::uint8_t> out) = 0;

    /// Leaves host/client mode and powers the radio down.
    virtual void stop() = 0;
};

/// Radio for builds without wireless hardware.
class NullRadio final : public Radio {
public:
    bool available() const override { return false; }
    std::uint32_t token() const override { return 0; }
    bool startHost(int) override { return false; }
    void hostSend(std::span<const std::uint8_t>) override {}
    void hostReceive(void (*)(void*, int, std::span<const std::uint8_t>), void*) override {}
    void closeLobby() override {}
    bool startScan() override { return false; }
    int hosts(std::span<HostInfo>) override { return 0; }
    void join(int) override {}
    JoinState joinState() override { return JoinState::Failed; }
    void clientSend(std::span<const std::uint8_t>) override {}
    bool clientReceive(std::span<std::uint8_t>) override { return false; }
    void stop() override {}
};

}  // namespace stubn::net
