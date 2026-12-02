#include <vector>

#include "stubn/gfx/png.hpp"
#include "test.hpp"

using namespace stubn::gfx;

TEST(png_has_signature_and_ihdr) {
    std::vector<Color> px(4 * 3, hex(0xFF0000));
    Canvas c(px.data(), 4, 3);
    auto png = encodePng(c, 2);
    CHECK(png.size() > 33);
    CHECK_EQ(png[0], std::uint8_t{0x89});
    CHECK_EQ(png[1], std::uint8_t{'P'});
    // IHDR width/height (big endian) after scaling.
    CHECK_EQ(png[19], std::uint8_t{8});
    CHECK_EQ(png[23], std::uint8_t{6});
    // Known CRC of "IEND" chunk.
    std::size_t n = png.size();
    CHECK_EQ(png[n - 4], std::uint8_t{0xAE});
    CHECK_EQ(png[n - 1], std::uint8_t{0x82});
}

TEST_MAIN()
