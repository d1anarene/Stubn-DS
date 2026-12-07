#pragma once

// SHA-256 (FIPS 180-4) and HTTP Digest authentication with SHA-256
// (RFC 7616), which Shelly Gen2+ devices use when a password is set.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace home {

class Sha256 {
public:
    Sha256();
    void update(std::string_view data);
    std::array<std::uint8_t, 32> finish();

    /// Lower-case hex digest of `data`.
    static std::string hex(std::string_view data);

private:
    void block(const std::uint8_t* p);
    std::uint32_t h_[8];
    std::uint8_t buf_[64];
    std::size_t used_ = 0;
    std::uint64_t length_ = 0;
};

/// A parsed `WWW-Authenticate: Digest ...` challenge.
struct DigestChallenge {
    std::string realm;
    std::string nonce;
    std::string opaque;
    std::string algorithm;
    bool qopAuth = false;
    bool valid() const { return !realm.empty() && !nonce.empty(); }
};

/// Parses the value of a WWW-Authenticate header (`Digest realm="..", ...`).
DigestChallenge parseDigestChallenge(std::string_view header);

/// The value of the `Authorization` header answering `ch` (qop=auth).
std::string digestAuthorization(const DigestChallenge& ch, std::string_view user,
                                std::string_view password, std::string_view method,
                                std::string_view uri, std::string_view cnonce, std::uint32_t nc);

}  // namespace home
