#pragma once

// Platform interface for Wi-Fi and non-blocking TCP. The DS implements it
// with dswifi (nds/network_nds.cpp); tests and the desktop preview use a
// simulated home (host/fake_network.hpp). Nothing here may block: the app
// calls it every frame.

#include <string>
#include <string_view>

namespace home {

class Network {
public:
    enum class Wifi { Off, Connecting, Connected, Failed };
    /// Why Wi-Fi failed, for advice on the status screen.
    enum class WifiProblem {
        None,
        NoSettings,     ///< No [wifi] in home.cfg and no network saved in the console.
        NotFound,       ///< The network from home.cfg is not in range.
        NeedsDsi,       ///< WPA/WPA2 network, but a DS (not DSi) only does open/WEP.
        CannotConnect,  ///< Wrong password, refused, or no address (DHCP).
    };
    /// Results of polling a connection.
    enum class Io { Pending, Ready, Failed };

    virtual ~Network() = default;

    /// Starts connecting (again): to `ssid` with `password`, or with the
    /// console's own Wi-Fi settings if `ssid` is empty. Returns at once.
    virtual void connect(const std::string& ssid, const std::string& password) = 0;
    /// Advances connecting; called once per frame.
    virtual void update() {}
    virtual Wifi wifi() = 0;
    /// The console's IP address once connected ("192.168.1.23").
    virtual std::string address() = 0;
    virtual WifiProblem wifiProblem() { return WifiProblem::None; }

    /// Starts connecting; returns a handle >= 0, or -1 if that is impossible
    /// (unknown host, no sockets left).
    virtual int open(const std::string& host, int port) = 0;
    /// Pending while connecting, Ready once data can be sent.
    virtual Io connected(int handle) = 0;
    /// Bytes accepted (0: try again later), -1 on error.
    virtual int send(int handle, std::string_view data) = 0;
    /// Bytes received (> 0), 0 when the peer closed, -1 if nothing yet,
    /// -2 on error.
    virtual int receive(int handle, char* buffer, int size) = 0;
    virtual void close(int handle) = 0;
};

}  // namespace home
