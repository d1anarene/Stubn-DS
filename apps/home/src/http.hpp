#pragma once

// HTTP/1.1 requests and an incremental response parser. Only what talking
// to Home Assistant and Shelly on the home network needs: one request per
// connection (Connection: close), bodies with Content-Length, chunked
// transfer coding or read until the connection closes.

#include <cstddef>
#include <string>
#include <string_view>

namespace home::http {

struct Request {
    std::string method = "GET";
    std::string host;  ///< For the Host header.
    int port = 80;
    std::string path = "/";
    std::string authorization;  ///< Full Authorization header value, if any.
    std::string body;           ///< Sent as application/json when not empty.

    std::string serialize() const;
};

class Response {
public:
    enum class State { Head, Body, Done, Bad };

    /// Feeds received bytes. Returns the state afterwards.
    State feed(std::string_view data);
    /// The peer closed the connection (ends bodies without a length).
    State closed();

    State state() const { return state_; }
    int status() const { return status_; }
    const std::string& body() const { return body_; }
    /// Value of a header (case-insensitive name), last one wins; empty if absent.
    std::string_view header(std::string_view name) const;

    static constexpr std::size_t kMaxHead = 8 * 1024;
    static constexpr std::size_t kMaxBody = 64 * 1024;

private:
    State parseHead();
    State parseBody();

    State state_ = State::Head;
    std::string buf_;
    std::string head_;
    std::string body_;
    int status_ = 0;
    bool chunked_ = false;
    long length_ = -1;  ///< Content-Length, -1 if unknown.
    long chunkLeft_ = -1;
};

}  // namespace home::http
