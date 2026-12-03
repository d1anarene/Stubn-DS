#include "stubn/crypto/crypto.hpp"

#include "monocypher.h"

namespace stubn::crypto {

void hash(std::span<std::uint8_t> out, std::initializer_list<Bytes> parts) {
    crypto_blake2b_ctx ctx;
    crypto_blake2b_init(&ctx, out.size());
    for (Bytes p : parts) crypto_blake2b_update(&ctx, p.data(), p.size());
    crypto_blake2b_final(&ctx, out.data());
}

Key publicKey(const Key& secret) {
    Key pub{};
    crypto_x25519_public_key(pub.data(), secret.data());
    return pub;
}

bool sharedKey(Key& out, const Key& mySecret, const Key& theirPublic,
               std::initializer_list<Bytes> context) {
    Key raw{};
    crypto_x25519(raw.data(), mySecret.data(), theirPublic.data());
    // A low-order peer key yields all zeros: refuse it.
    std::uint8_t any = 0;
    for (std::uint8_t b : raw) any |= b;
    crypto_blake2b_ctx ctx;
    crypto_blake2b_init(&ctx, out.size());
    crypto_blake2b_update(&ctx, raw.data(), raw.size());
    for (Bytes p : context) crypto_blake2b_update(&ctx, p.data(), p.size());
    crypto_blake2b_final(&ctx, out.data());
    crypto_wipe(raw.data(), raw.size());
    return any != 0;
}

void seal(std::span<std::uint8_t> cipher, Tag& mac, const Key& key, const Nonce& nonce,
          Bytes plain) {
    crypto_aead_lock(cipher.data(), mac.data(), key.data(), nonce.data(), nullptr, 0, plain.data(),
                     plain.size());
}

bool open(std::span<std::uint8_t> plain, const Key& key, const Nonce& nonce, Bytes cipher,
          const Tag& mac) {
    return crypto_aead_unlock(plain.data(), mac.data(), key.data(), nonce.data(), nullptr, 0,
                              cipher.data(), cipher.size()) == 0;
}

bool equal16(const std::uint8_t* a, const std::uint8_t* b) {
    return crypto_verify16(a, b) == 0;
}

void wipe(void* secret, std::size_t size) {
    crypto_wipe(secret, size);
}

void Entropy::mix(Bytes data) {
    crypto_blake2b_ctx ctx;
    crypto_blake2b_init(&ctx, pool_.size());
    crypto_blake2b_update(&ctx, pool_.data(), pool_.size());
    crypto_blake2b_update(&ctx, data.data(), data.size());
    crypto_blake2b_final(&ctx, pool_.data());
}

void Entropy::mix(std::uint32_t value) {
    const std::uint8_t b[4] = {
        static_cast<std::uint8_t>(value), static_cast<std::uint8_t>(value >> 8),
        static_cast<std::uint8_t>(value >> 16), static_cast<std::uint8_t>(value >> 24)};
    mix(Bytes(b, 4));
}

void Entropy::draw(std::span<std::uint8_t> out) {
    std::uint8_t c[8];
    for (std::size_t i = 0; i < out.size(); i += 64) {
        ++counter_;
        for (int k = 0; k < 8; ++k) c[k] = static_cast<std::uint8_t>(counter_ >> (8 * k));
        const std::size_t n = out.size() - i < 64 ? out.size() - i : 64;
        crypto_blake2b_ctx ctx;
        crypto_blake2b_init(&ctx, n);
        crypto_blake2b_update(&ctx, pool_.data(), pool_.size());
        crypto_blake2b_update(&ctx, c, sizeof(c));
        crypto_blake2b_final(&ctx, out.data() + i);
    }
    // Move the pool forward so earlier output cannot be recomputed from it.
    mix(Bytes(c, sizeof(c)));
}

}  // namespace stubn::crypto
