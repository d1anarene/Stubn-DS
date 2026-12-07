#pragma once

// The devices of home.cfg with their last known state. Keeps them fresh
// (one request at a time, round robin) and sends switch commands to Home
// Assistant or straight to Shelly devices.

#include <cstdint>
#include <string>
#include <vector>

#include "client.hpp"
#include "config.hpp"
#include "network.hpp"
#include "sha256.hpp"

namespace home {

enum class Status : unsigned char {
    Unknown,  ///< Not asked yet.
    Ok,
    Unavailable,   ///< Home Assistant knows it but the device is offline.
    Unreachable,   ///< No answer (wrong address, Home Assistant down).
    Unauthorized,  ///< Wrong token / Shelly password.
    NotFound,      ///< Entity id unknown to Home Assistant.
    Failed,        ///< Any other error answer.
};

struct DeviceState {
    Status status = Status::Unknown;
    bool on = false;
    int brightness = -1;  ///< 0..100 for dimmable lights that are on, else -1.
    std::string value;    ///< Sensor value or power ("21.5", "12.3 W").
    std::string unit;
    std::string friendly;  ///< Home Assistant's friendly_name.
    bool busy = false;     ///< A command or refresh is on its way.
};

class House {
public:
    House(Config config, Network& net);

    /// Call once per frame. Returns true if anything visible changed.
    bool update();

    int count() const { return static_cast<int>(config_.devices.size()); }
    const Device& device(int i) const { return config_.devices[static_cast<std::size_t>(i)]; }
    const DeviceState& state(int i) const { return states_[static_cast<std::size_t>(i)]; }
    /// Name to show: configured name, else friendly name, else entity/host.
    std::string displayName(int i) const;

    /// The main action: toggle a switch or light, run a scene/script.
    /// Sensors do nothing. Returns true if something was sent.
    bool activate(int i);
    /// Changes a light's brightness by `deltaPercent` (turning it on).
    bool dim(int i, int deltaPercent);
    /// Asks every device again, soon.
    void refreshAll();

    /// Frames between two refreshes (all devices are refreshed in turn).
    int pollGap() const;

private:
    enum class Op : unsigned char { Refresh, TurnOn, TurnOff, Run, Brightness };
    struct Job {
        int device = 0;
        Op op = Op::Refresh;
        int value = 0;
        int attempt = 0;
    };

    void queue(const Job& job, bool urgent);
    void send(const Job& job);
    http::Request request(const Job& job);
    bool handle(const HttpClient::Result& result);
    void applyState(int i, const std::string& body);

    Config config_;
    Network& net_;
    HttpClient client_;
    std::vector<DeviceState> states_;
    std::vector<DigestChallenge> challenges_;  ///< Per device (Shelly).
    std::vector<std::uint32_t> nonceCount_;
    std::vector<Job> jobs_;
    Job current_;
    int nextPoll_ = 0;  ///< Device to refresh next.
    int pollTimer_ = 0;
    std::uint32_t random_ = 0x9E3779B9u;
};

}  // namespace home
