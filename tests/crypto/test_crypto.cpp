#include <array>
#include <cstring>
#include <string>

#include "stubn/crypto/crypto.hpp"
#include "test.hpp"

using namespace stubn::crypto;

namespace {

template <std::size_t N>
std::array<std::uint8_t, N> fromHex(const char* hex) {
    std::array<std::uint8_t, N> out{};
    for (std::size_t i = 0; i < N; ++i) {
        auto nib = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
        out[i] = static_cast<std::uint8_t>(nib(hex[2 * i]) * 16 + nib(hex[2 * i + 1]));
    }
    return out;
}

Bytes text(const char* s) {
    return Bytes(reinterpret_cast<const std::uint8_t*>(s), std::strlen(s));
}

}  // namespace

TEST(blake2b_matches_rfc7693_vector) {
    std::array<std::uint8_t, 64> out{};
    hash(out, {text("a"), text("bc")});  // parts are concatenated
    CHECK(out == fromHex<64>("ba80a53f981c4d0d6a2797b69f12f6e94c212f14685ac4b74b12bb6fdbffa2d1"
                             "7d87c5392aab792dc252d5de4533cc9518d38aa8dbf1925ab92386edd4009923"));
}

TEST(x25519_matches_rfc7748_vectors) {
    const Key alice =
        fromHex<32>("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a");
    const Key bob = fromHex<32>("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb");
    CHECK(publicKey(alice) ==
          fromHex<32>("8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a"));
    CHECK(publicKey(bob) ==
          fromHex<32>("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f"));
    // Both sides derive the same key from the same context.
    Key ka{}, kb{};
    CHECK(sharedKey(ka, alice, publicKey(bob), {text("ctx")}));
    CHECK(sharedKey(kb, bob, publicKey(alice), {text("ctx")}));
    CHECK(ka == kb);
    Key other{};
    sharedKey(other, alice, publicKey(bob), {text("other context")});
    CHECK(other != ka);
}

TEST(degenerate_peer_key_is_refused) {
    const Key alice =
        fromHex<32>("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a");
    Key zero{}, out{};
    CHECK(!sharedKey(out, alice, zero, {}));
}

TEST(seal_and_open_round_trip_and_detect_tampering) {
    Key key{};
    key[0] = 7;
    Nonce nonce{};
    nonce[3] = 9;
    const std::array<std::uint8_t, 9> plain{1, 2, 3, 4, 5, 6, 7, 8, 9};
    std::array<std::uint8_t, 9> cipher{}, back{};
    Tag mac{};
    seal(cipher, mac, key, nonce, plain);
    CHECK(cipher != plain);
    CHECK(open(back, key, nonce, cipher, mac));
    CHECK(back == plain);
    cipher[4] ^= 1;
    CHECK(!open(back, key, nonce, cipher, mac));
    cipher[4] ^= 1;
    Nonce wrong = nonce;
    wrong[0] = 1;
    CHECK(!open(back, key, wrong, cipher, mac));
}

TEST(entropy_never_repeats_and_depends_on_input) {
    Entropy a, b;
    a.mix(1u);
    b.mix(2u);
    std::array<std::uint8_t, 16> a1{}, a2{}, b1{};
    a.draw(a1);
    a.draw(a2);
    b.draw(b1);
    CHECK(a1 != a2);
    CHECK(a1 != b1);
    std::array<std::uint8_t, 100> big{};
    a.draw(big);  // longer than one hash block
    CHECK(std::memcmp(big.data(), big.data() + 64, 16) != 0);
}

TEST_MAIN()
