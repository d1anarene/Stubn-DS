# Monocypher 4.0.2 (vendored, unmodified)

Small, allocation-free cryptography library by Loup Vaillant and
contributors, dual-licensed BSD-2-Clause OR CC0-1.0 (see LICENCE.md).
<https://monocypher.org>

Source: `monocypher.c` and `monocypher.h` from the PyPI source package
`pymonocypher-4.0.2.8.tar.gz` (sha256
`0f5bd73568ebff6301de328412855715e38937d63672021aa61185c1b02f3389`), which
vendors Monocypher 4.0.2; the upstream download host was not reachable from
the development container. `tests/crypto/test_crypto.cpp` checks the parts we
use against published test vectors (RFC 7748 X25519, RFC 7693 BLAKE2b) plus seal/open round trips.

Used by `stubn::crypto`; see DECISIONS.md D18.
