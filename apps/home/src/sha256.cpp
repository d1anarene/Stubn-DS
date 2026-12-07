#include "sha256.hpp"

#include <cstring>

namespace home {

namespace {

constexpr std::uint32_t kK[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

std::uint32_t rotr(std::uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}

}  // namespace

Sha256::Sha256()
    : h_{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
         0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19} {}

void Sha256::block(const std::uint8_t* p) {
    std::uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = (std::uint32_t{p[4 * i]} << 24) | (std::uint32_t{p[4 * i + 1]} << 16) |
               (std::uint32_t{p[4 * i + 2]} << 8) | std::uint32_t{p[4 * i + 3]};
    }
    for (int i = 16; i < 64; ++i) {
        const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    std::uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3], e = h_[4], f = h_[5], g = h_[6],
                  h = h_[7];
    for (int i = 0; i < 64; ++i) {
        const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        const std::uint32_t ch = (e & f) ^ (~e & g);
        const std::uint32_t t1 = h + s1 + ch + kK[i] + w[i];
        const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const std::uint32_t t2 = s0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    h_[0] += a;
    h_[1] += b;
    h_[2] += c;
    h_[3] += d;
    h_[4] += e;
    h_[5] += f;
    h_[6] += g;
    h_[7] += h;
}

void Sha256::update(std::string_view data) {
    length_ += data.size();
    for (char ch : data) {
        buf_[used_++] = static_cast<std::uint8_t>(ch);
        if (used_ == 64) {
            block(buf_);
            used_ = 0;
        }
    }
}

std::array<std::uint8_t, 32> Sha256::finish() {
    const std::uint64_t bits = length_ * 8;
    buf_[used_++] = 0x80;
    if (used_ > 56) {
        while (used_ < 64) buf_[used_++] = 0;
        block(buf_);
        used_ = 0;
    }
    while (used_ < 56) buf_[used_++] = 0;
    for (int i = 0; i < 8; ++i) buf_[56 + i] = static_cast<std::uint8_t>(bits >> (56 - 8 * i));
    block(buf_);
    std::array<std::uint8_t, 32> out{};
    for (int i = 0; i < 8; ++i) {
        for (int k = 0; k < 4; ++k) {
            out[static_cast<std::size_t>(4 * i + k)] =
                static_cast<std::uint8_t>(h_[i] >> (24 - 8 * k));
        }
    }
    return out;
}

std::string Sha256::hex(std::string_view data) {
    Sha256 s;
    s.update(data);
    const auto d = s.finish();
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (std::uint8_t b : d) {
        out += kHex[b >> 4];
        out += kHex[b & 15];
    }
    return out;
}

DigestChallenge parseDigestChallenge(std::string_view h) {
    DigestChallenge ch;
    std::size_t i = 0;
    while (i < h.size() && h[i] == ' ') ++i;
    if (h.substr(i, 6) != "Digest" && h.substr(i, 6) != "digest") return ch;
    i += 6;
    while (i < h.size()) {
        while (i < h.size() && (h[i] == ' ' || h[i] == ',')) ++i;
        const std::size_t keyStart = i;
        while (i < h.size() && h[i] != '=' && h[i] != ',') ++i;
        std::string_view key = h.substr(keyStart, i - keyStart);
        while (!key.empty() && key.back() == ' ') key.remove_suffix(1);
        if (i >= h.size() || h[i] != '=') continue;
        ++i;
        std::string value;
        if (i < h.size() && h[i] == '"') {
            ++i;
            while (i < h.size() && h[i] != '"') {
                if (h[i] == '\\' && i + 1 < h.size()) ++i;
                value += h[i++];
            }
            ++i;
        } else {
            while (i < h.size() && h[i] != ',') value += h[i++];
            while (!value.empty() && value.back() == ' ') value.pop_back();
        }
        if (key == "realm") ch.realm = value;
        if (key == "nonce") ch.nonce = value;
        if (key == "opaque") ch.opaque = value;
        if (key == "algorithm") ch.algorithm = value;
        if (key == "qop") {
            // A list such as "auth,auth-int": we use auth.
            std::string_view q = value;
            while (!q.empty()) {
                const std::size_t comma = q.find(',');
                std::string_view item = q.substr(0, comma);
                while (!item.empty() && item.front() == ' ') item.remove_prefix(1);
                while (!item.empty() && item.back() == ' ') item.remove_suffix(1);
                if (item == "auth") ch.qopAuth = true;
                if (comma == std::string_view::npos) break;
                q.remove_prefix(comma + 1);
            }
        }
    }
    return ch;
}

std::string digestAuthorization(const DigestChallenge& ch, std::string_view user,
                                std::string_view password, std::string_view method,
                                std::string_view uri, std::string_view cnonce, std::uint32_t nc) {
    const std::string ha1 =
        Sha256::hex(std::string(user) + ":" + ch.realm + ":" + std::string(password));
    const std::string ha2 = Sha256::hex(std::string(method) + ":" + std::string(uri));
    char ncText[9];
    static constexpr char kHex[] = "0123456789abcdef";
    for (int i = 0; i < 8; ++i) ncText[i] = kHex[(nc >> (28 - 4 * i)) & 15];
    ncText[8] = 0;
    const std::string response = ch.qopAuth
                                     ? Sha256::hex(ha1 + ":" + ch.nonce + ":" + ncText + ":" +
                                                   std::string(cnonce) + ":auth:" + ha2)
                                     : Sha256::hex(ha1 + ":" + ch.nonce + ":" + ha2);
    std::string out = "Digest username=\"" + std::string(user) + "\", realm=\"" + ch.realm +
                      "\", nonce=\"" + ch.nonce + "\", uri=\"" + std::string(uri) +
                      "\", algorithm=SHA-256, response=\"" + response + "\"";
    if (ch.qopAuth) {
        out += ", qop=auth, nc=" + std::string(ncText) + ", cnonce=\"" + std::string(cnonce) + "\"";
    }
    if (!ch.opaque.empty()) out += ", opaque=\"" + ch.opaque + "\"";
    return out;
}

}  // namespace home
