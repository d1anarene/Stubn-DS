#pragma once

// A simulated home network for tests and the desktop preview: servers are
// functions from a raw HTTP request to a raw HTTP response, answered after
// a configurable number of frames.

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "network.hpp"

namespace home {

class FakeNetwork : public Network {
public:
    using Server = std::function<std::string(const std::string& request)>;

    Wifi wifiState = Wifi::Connected;
    WifiProblem problem = WifiProblem::None;
    int connects = 0;                       ///< Calls of connect().
    std::string ssid;                       ///< Last network asked for.
    int latency = 2;                        ///< Polls before a connection is ready / data arrives.
    std::map<std::string, Server> servers;  ///< "host:port" -> server
    std::vector<std::string> requests;      ///< Every request received.

    void connect(const std::string& s, const std::string&) override {
        ++connects;
        ssid = s;
    }
    Wifi wifi() override { return wifiState; }
    WifiProblem wifiProblem() override { return problem; }
    std::string address() override { return "192.168.1.23"; }

    int open(const std::string& host, int port) override {
        const auto it = servers.find(host + ":" + std::to_string(port));
        Conn c;
        c.server = it == servers.end() ? nullptr : &it->second;
        c.wait = latency;
        conns_[next_] = c;
        return next_++;
    }
    Io connected(int h) override {
        Conn& c = conns_[h];
        if (c.server == nullptr) return --c.wait < -60 ? Io::Failed : Io::Pending;
        return --c.wait <= 0 ? Io::Ready : Io::Pending;
    }
    int send(int h, std::string_view data) override {
        Conn& c = conns_[h];
        c.in += data;
        const std::size_t end = c.in.find("\r\n\r\n");
        if (end != std::string::npos) {
            // Complete once the body (Content-Length) has arrived too.
            std::size_t length = 0;
            const std::size_t cl = c.in.find("Content-Length: ");
            if (cl != std::string::npos && cl < end) length = std::stoul(c.in.substr(cl + 16));
            if (c.in.size() >= end + 4 + length && c.out.empty()) {
                requests.push_back(c.in);
                c.out = (*c.server)(c.in);
                c.wait = latency;
            }
        }
        return static_cast<int>(data.size());
    }
    int receive(int h, char* buffer, int size) override {
        Conn& c = conns_[h];
        if (c.out.empty() || --c.wait > 0) return -1;
        if (c.pos >= c.out.size()) return 0;  // closed after the answer
        const std::size_t n = std::min(static_cast<std::size_t>(size), c.out.size() - c.pos);
        c.out.copy(buffer, n, c.pos);
        c.pos += n;
        return static_cast<int>(n);
    }
    void close(int h) override { conns_.erase(h); }
    int openConnections() const { return static_cast<int>(conns_.size()); }

private:
    struct Conn {
        Server* server = nullptr;
        int wait = 0;
        std::string in;
        std::string out;
        std::size_t pos = 0;
    };
    std::map<int, Conn> conns_;
    int next_ = 1;
};

/// An HTTP response with a JSON body.
inline std::string jsonResponse(int status, const std::string& body,
                                const std::string& extraHeaders = {}) {
    return "HTTP/1.1 " + std::to_string(status) + " X\r\nContent-Type: application/json\r\n" +
           extraHeaders + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
}

}  // namespace home
