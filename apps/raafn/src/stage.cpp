#include "stage.hpp"

#include "fight.hpp"

namespace raafn {
namespace {

using gfx::Canvas;
using gfx::Color;
using gfx::hex;
using gfx::Point;

// The skyline is a single broken limestone ridge. Separate sunlit facets
// below it give the towers volume without adding noise behind the fighters.
// The outlines are drawn for 256 pixels and stretched to the stage width.
int sx(const Canvas& c, int x) { return x * c.width() / 256; }

template <unsigned N>
void ridge(Canvas& c, const Point (&line)[N], int floor, Color color) {
    for (unsigned i = 1; i < N; ++i) {
        const Point a{sx(c, line[i - 1].x), line[i - 1].y}, b{sx(c, line[i].x), line[i].y};
        for (int x = a.x; x < b.x; ++x) {
            const int y = a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x);
            c.vline(x, y, floor - y, color);
        }
    }
}

void pine(Canvas& c, int x, int foot, int height, Color color) {
    c.vline(x, foot - height, height, color);
    for (int i = 0; i < height - 2; ++i) {
        const int half = i / 4 - ((i % 5 == 0 && i > 5) ? 1 : 0);
        c.hline(x - half, foot - height + i, 2 * half + 1, color);
    }
}

}  // namespace

void drawRosengarten(Canvas& c) {
    for (int y = 0; y < 144; ++y)
        c.hline(0, y, c.width(), gfx::mix(hex(0x211747), hex(0xFF828B), y * 256 / 144));

    for (int i = 0; i < 72; ++i)
        c.setPixel(sx(c, (i * 73) & 255), (i * 31 + (i >> 2)) & 63, hex(0xE0DAFF));
    constexpr int sunR = 16;
    for (int y = -sunR; y <= sunR; ++y) {
        int dx = sunR;
        while (dx * dx + y * y > sunR * sunR) --dx;
        c.hline(sx(c, 202) - dx, 55 + y, dx * 2 + 1, hex(0xFFE0A6));
    }
    const Color cloud = hex(0xEBB4A4);
    c.hline(sx(c, 174), 58, 48, cloud);
    c.hline(sx(c, 174) + 8, 60, 33, cloud);
    c.hline(sx(c, 26), 47, 29, hex(0xBE97A4));

    constexpr Point horizon[] = {{0, 86},   {20, 65},  {35, 72},  {61, 54},  {76, 66},
                                 {94, 56},  {120, 80}, {157, 52}, {171, 60}, {184, 55},
                                 {210, 81}, {235, 61}, {256, 72}};
    ridge(c, horizon, 145, hex(0x9755AB));
    constexpr Point massif[] = {{0, 105},  {12, 97},  {27, 73},  {34, 71},  {37, 52},  {42, 48},
                                {45, 52},  {49, 51},  {52, 65},  {59, 67},  {66, 47},  {72, 45},
                                {75, 53},  {78, 52},  {82, 74},  {90, 77},  {97, 57},  {102, 56},
                                {107, 67}, {113, 66}, {119, 83}, {133, 90}, {147, 84}, {161, 93},
                                {174, 81}, {180, 67}, {185, 65}, {190, 77}, {196, 79}, {201, 71},
                                {206, 74}, {213, 91}, {225, 96}, {238, 82}, {245, 85}, {256, 74}};
    ridge(c, massif, 146, hex(0x503780));
    auto facet = [&](int x, int y, int width, int depth) {
        for (int i = 0; i < depth; ++i) {
            const int drift = i / 5;
            const int w = width * (depth - i) / depth + 1;
            c.hline(sx(c, x) - drift, y + i, w, hex(0xEF769E));
            if (i < depth / 2) c.hline(sx(c, x) - drift, y + i, w / 2 + 1, hex(0xFFC1A1));
        }
    };
    facet(37, 53, 7, 36);
    facet(67, 48, 5, 45);
    facet(97, 59, 5, 30);
    facet(181, 69, 4, 26);
    constexpr Point scree[] = {{0, 126},   {34, 108},  {53, 110},  {68, 103},
                               {91, 112},  {117, 98},  {139, 105}, {159, 101},
                               {179, 110}, {215, 104}, {241, 116}, {256, 105}};
    ridge(c, scree, 151, hex(0x392E69));
    constexpr Point hill[] = {{0, 112},   {25, 119},  {48, 117},  {90, 132},
                              {112, 129}, {139, 121}, {161, 120}, {190, 113},
                              {213, 109}, {240, 112}, {256, 106}};
    ridge(c, hill, 154, hex(0x22264C));
    constexpr Point meadow[] = {{0, 141},   {35, 137},  {77, 143},  {111, 141},
                                {158, 147}, {207, 134}, {234, 137}, {256, 130}};
    ridge(c, meadow, 161, hex(0x263358));
    for (int x = -2; x < c.width() + 8; x += 7 + ((x + 4) & 3))
        pine(c, x, 150 - ((x + 2) & 3), 9 + ((x + 5) & 7), hex(0x151930));

    c.fillRect({0, 153, c.width(), 39}, hex(0x63527C));
    c.hline(0, 153, c.width(), hex(0xED89A4));
    for (int x = 1; x < c.width(); x += 13 + (x & 7)) {
        c.hline(x, 158 + (x & 7), 3 + (x & 3), hex(0x917499));
        c.hline(x + 4, 176 + (x & 3), 4, hex(0x4F446D));
    }
    c.fillRect({0, kGroundY + 4, c.width(), 7}, hex(0x44395C));
}

}  // namespace raafn
