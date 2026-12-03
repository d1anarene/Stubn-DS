#pragma once

// Small C++ face of the vendored Monocypher (see DECISIONS.md D18): BLAKE2b
// hashing, X25519 key exchange, XChaCha20-Poly1305 sealing and an entropy
// pool. Nothing allocates; secrets are wiped where Monocypher would.

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>

namespace stubn::crypto {

using Bytes = std::span<const std::uint8_t>;
using Key = std::array<std::uint8_t, 32>;
using Tag = std::array<std::uint8_t, 16>;
using Nonce = std::array<std::uint8_t, 24>;

/// BLAKE2b of the concatenation of `parts`; `out` is 1..64 bytes.
void hash(std::span<std::uint8_t> out, std::initializer_list<Bytes> parts);

/// The X25519 public key for `secret` (32 random bytes).
Key publicKey(const Key& secret);

/// Derives a symmetric key from our secret and their public key, bound to
/// `context` (e.g. both public keys). False for a degenerate peer key.
bool sharedKey(Key& out, const Key& mySecret, const Key& theirPublic,
               std::initializer_list<Bytes> context);

/// Encrypts and authenticates `plain` into `cipher` (same size). A nonce must
/// never be reused for different plaintext under the same key.
void seal(std::span<std::uint8_t> cipher, Tag& mac, const Key& key, const Nonce& nonce,
          Bytes plain);
/// Decrypts `cipher` into `plain`; false (and `plain` zeroed) if it was forged.
bool open(std::span<std::uint8_t> plain, const Key& key, const Nonce& nonce, Bytes cipher,
          const Tag& mac);

/// Constant-time equality of two 16-byte values.
bool equal16(const std::uint8_t* a, const std::uint8_t* b);

void wipe(void* secret, std::size_t size);

/// Collects unpredictable events (input timing, hardware counters, radio
/// noise) and turns them into random bytes. The DS has no hardware random
/// number generator, so everything that varies goes in here.
class Entropy {
public:
    void mix(Bytes data);
    void mix(std::uint32_t value);
    /// Fills `out` with random bytes; never repeats.
    void draw(std::span<std::uint8_t> out);

private:
    std::array<std::uint8_t, 64> pool_{};
    std::uint64_t counter_ = 0;
};

}  // namespace stubn::crypto
