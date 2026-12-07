#pragma once

// One HTTP exchange at a time over the Network interface, advanced a little
// every frame, with a timeout.

#include <cstdint>
#include <string>

#include "http.hpp"
#include "network.hpp"

namespace home {

class HttpClient {
public:
    enum class Error { None, Unreachable, Timeout, BadReply };

    struct Result {
        int tag = 0;
        Error error = Error::None;
        int status = 0;
        std::string body;
        std::string challenge;  ///< WWW-Authenticate header, if any.
    };

    /// Frames before an exchange is given up (60 per second).
    static constexpr int kTimeoutFrames = 6 * 60;

    explicit HttpClient(Network& net) : net_(net) {}
    ~HttpClient();

    bool busy() const { return stage_ != Stage::Idle; }
    /// Starts an exchange; `tag` comes back with the result.
    void start(const http::Request& request, int tag);
    /// Advances the exchange. Returns true when `out` holds a finished result.
    bool update(Result& out);

private:
    enum class Stage { Idle, Connecting, Sending, Receiving };
    void finish(Result& out, Error error);

    Network& net_;
    Stage stage_ = Stage::Idle;
    int handle_ = -1;
    int tag_ = 0;
    int frames_ = 0;
    std::string out_;
    std::size_t sent_ = 0;
    http::Response response_;
};

}  // namespace home
