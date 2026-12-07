#include "client.hpp"

namespace home {

HttpClient::~HttpClient() {
    if (handle_ >= 0) net_.close(handle_);
}

void HttpClient::start(const http::Request& request, int tag) {
    if (handle_ >= 0) net_.close(handle_);
    tag_ = tag;
    frames_ = 0;
    out_ = request.serialize();
    sent_ = 0;
    response_ = http::Response{};
    handle_ = net_.open(request.host, request.port);
    stage_ = Stage::Connecting;
}

void HttpClient::finish(Result& out, Error error) {
    out = Result{};
    out.tag = tag_;
    out.error = error;
    if (error == Error::None) {
        out.status = response_.status();
        out.body = response_.body();
        out.challenge = std::string(response_.header("WWW-Authenticate"));
    }
    if (handle_ >= 0) net_.close(handle_);
    handle_ = -1;
    stage_ = Stage::Idle;
}

bool HttpClient::update(Result& out) {
    if (stage_ == Stage::Idle) return false;
    if (handle_ < 0) {
        finish(out, Error::Unreachable);
        return true;
    }
    if (++frames_ > kTimeoutFrames) {
        finish(out, stage_ == Stage::Connecting ? Error::Unreachable : Error::Timeout);
        return true;
    }
    if (stage_ == Stage::Connecting) {
        const Network::Io io = net_.connected(handle_);
        if (io == Network::Io::Failed) {
            finish(out, Error::Unreachable);
            return true;
        }
        if (io == Network::Io::Pending) return false;
        stage_ = Stage::Sending;
    }
    if (stage_ == Stage::Sending) {
        const int n = net_.send(handle_, std::string_view(out_).substr(sent_));
        if (n < 0) {
            finish(out, Error::Unreachable);
            return true;
        }
        sent_ += static_cast<std::size_t>(n);
        if (sent_ < out_.size()) return false;
        stage_ = Stage::Receiving;
    }
    // Receiving: read what is there (bounded per frame).
    char buf[1024];
    for (int reads = 0; reads < 16; ++reads) {
        const int n = net_.receive(handle_, buf, sizeof buf);
        if (n == -1) return false;  // nothing yet
        http::Response::State st;
        if (n == -2) {
            st = http::Response::State::Bad;
        } else if (n == 0) {
            st = response_.closed();
        } else {
            st = response_.feed(std::string_view(buf, static_cast<std::size_t>(n)));
        }
        if (st == http::Response::State::Done) {
            finish(out, Error::None);
            return true;
        }
        if (st == http::Response::State::Bad) {
            finish(out, Error::BadReply);
            return true;
        }
    }
    return false;
}

}  // namespace home
