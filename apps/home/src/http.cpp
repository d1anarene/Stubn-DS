#include "http.hpp"

namespace home::http {

namespace {

char lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool equalsNoCase(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (lower(a[i]) != lower(b[i])) return false;
    }
    return true;
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r'))
        s.remove_suffix(1);
    return s;
}

bool parseDecimal(std::string_view s, long& out) {
    s = trim(s);
    if (s.empty() || s.size() > 9) return false;
    out = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        out = out * 10 + (c - '0');
    }
    return true;
}

bool parseHex(std::string_view s, long& out) {
    s = trim(s);
    const std::size_t semi = s.find(';');  // chunk extensions
    if (semi != std::string_view::npos) s = trim(s.substr(0, semi));
    if (s.empty() || s.size() > 7) return false;
    out = 0;
    for (char c : s) {
        int d = -1;
        if (c >= '0' && c <= '9') d = c - '0';
        if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        if (d < 0) return false;
        out = out * 16 + d;
    }
    return true;
}

}  // namespace

std::string Request::serialize() const {
    std::string out = method + " " + path + " HTTP/1.1\r\nHost: " + host;
    if (port != 80) out += ":" + std::to_string(port);
    out += "\r\nUser-Agent: StubnHome/1\r\nAccept: application/json\r\nConnection: close\r\n";
    if (!authorization.empty()) out += "Authorization: " + authorization + "\r\n";
    if (!body.empty() || method == "POST") {
        out += "Content-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) +
               "\r\n";
    }
    out += "\r\n";
    out += body;
    return out;
}

std::string_view Response::header(std::string_view name) const {
    std::string_view found;
    std::string_view h = head_;
    std::size_t start = h.find("\r\n");  // skip the status line
    while (start != std::string_view::npos && start + 2 < h.size()) {
        start += 2;
        const std::size_t end = h.find("\r\n", start);
        const std::string_view line =
            h.substr(start, end == std::string_view::npos ? end : end - start);
        const std::size_t colon = line.find(':');
        if (colon != std::string_view::npos && equalsNoCase(trim(line.substr(0, colon)), name)) {
            found = trim(line.substr(colon + 1));
        }
        start = end;
    }
    return found;
}

Response::State Response::parseHead() {
    const std::size_t end = buf_.find("\r\n\r\n");
    if (end == std::string::npos) {
        return buf_.size() > kMaxHead ? State::Bad : State::Head;
    }
    head_ = buf_.substr(0, end + 2);
    buf_.erase(0, end + 4);
    // "HTTP/1.1 200 OK"
    if (head_.compare(0, 5, "HTTP/") != 0) return State::Bad;
    const std::size_t sp = head_.find(' ');
    long code = 0;
    if (sp == std::string::npos || !parseDecimal(std::string_view(head_).substr(sp + 1, 3), code)) {
        return State::Bad;
    }
    status_ = static_cast<int>(code);
    const std::string_view te = header("Transfer-Encoding");
    chunked_ = te.size() >= 7 && equalsNoCase(te.substr(te.size() - 7), "chunked");
    const std::string_view cl = header("Content-Length");
    if (!chunked_ && !cl.empty() && !parseDecimal(cl, length_)) return State::Bad;
    if (!chunked_ && length_ > static_cast<long>(kMaxBody)) return State::Bad;
    if (status_ == 204 || status_ == 304 || (status_ >= 100 && status_ < 200)) length_ = 0;
    return State::Body;
}

Response::State Response::parseBody() {
    if (!chunked_) {
        body_ += buf_;
        buf_.clear();
        if (body_.size() > kMaxBody) return State::Bad;
        if (length_ >= 0 && body_.size() >= static_cast<std::size_t>(length_)) {
            body_.resize(static_cast<std::size_t>(length_));
            return State::Done;
        }
        return State::Body;
    }
    while (true) {
        if (chunkLeft_ < 0) {
            const std::size_t eol = buf_.find("\r\n");
            if (eol == std::string::npos) return buf_.size() > 64 ? State::Bad : State::Body;
            long size = 0;
            if (!parseHex(std::string_view(buf_).substr(0, eol), size)) return State::Bad;
            buf_.erase(0, eol + 2);
            if (size == 0) return State::Done;  // trailers are ignored
            chunkLeft_ = size;
        }
        // Data plus its CRLF.
        if (buf_.size() < static_cast<std::size_t>(chunkLeft_) + 2) {
            return body_.size() + buf_.size() > kMaxBody ? State::Bad : State::Body;
        }
        body_.append(buf_, 0, static_cast<std::size_t>(chunkLeft_));
        if (buf_.compare(static_cast<std::size_t>(chunkLeft_), 2, "\r\n") != 0) return State::Bad;
        buf_.erase(0, static_cast<std::size_t>(chunkLeft_) + 2);
        chunkLeft_ = -1;
        if (body_.size() > kMaxBody) return State::Bad;
    }
}

Response::State Response::feed(std::string_view data) {
    if (state_ == State::Done || state_ == State::Bad) return state_;
    buf_.append(data);
    if (state_ == State::Head) state_ = parseHead();
    if (state_ == State::Body) state_ = parseBody();
    return state_;
}

Response::State Response::closed() {
    if (state_ == State::Body && !chunked_ && length_ < 0) {
        state_ = State::Done;
    } else if (state_ != State::Done) {
        state_ = State::Bad;
    }
    return state_;
}

}  // namespace home::http
