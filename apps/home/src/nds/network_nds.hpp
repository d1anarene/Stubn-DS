#pragma once

// Network on the console: dswifi for Wi-Fi and its lwIP sockets for TCP.
// Everything is polled once per frame; nothing blocks.

#include <string>

#include "network.hpp"

namespace home {

class NdsNetwork : public Network {
public:
    NdsNetwork();

    void connect(const std::string& ssid, const std::string& password) override;
    void update() override;
    Wifi wifi() override { return wifi_; }
    std::string address() override;
    WifiProblem wifiProblem() override { return problem_; }

    int open(const std::string& host, int port) override;
    Io connected(int handle) override;
    int send(int handle, std::string_view data) override;
    int receive(int handle, char* buffer, int size) override;
    void close(int handle) override;

private:
    enum class Phase { Idle, Scanning, Associating };
    void fail(WifiProblem p);

    bool ready_ = false;  ///< dswifi initialised.
    Phase phase_ = Phase::Idle;
    Wifi wifi_ = Wifi::Off;
    WifiProblem problem_ = WifiProblem::None;
    std::string ssid_;
    std::string password_;
    int timer_ = 0;  ///< Frames spent in the current phase.
};

}  // namespace home
