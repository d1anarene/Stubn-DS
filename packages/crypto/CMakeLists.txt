# stubn::crypto — hashing, key exchange, authenticated encryption and an
# entropy pool, on top of the vendored Monocypher (DECISIONS.md D18).
# Platform independent; builds for host and DS.

# Third-party C code keeps its own (quiet) flags and is always optimised: it
# runs on a 67 MHz CPU.
add_library(stubn_monocypher STATIC third_party/monocypher/monocypher.c)
target_include_directories(stubn_monocypher PUBLIC third_party/monocypher)
target_compile_options(stubn_monocypher PRIVATE -O2)
set_target_properties(stubn_monocypher PROPERTIES C_STANDARD 99)

add_library(stubn_crypto STATIC src/crypto.cpp)
add_library(stubn::crypto ALIAS stubn_crypto)
target_include_directories(stubn_crypto PUBLIC include)
target_link_libraries(stubn_crypto PUBLIC stubn::options PRIVATE stubn_monocypher)
