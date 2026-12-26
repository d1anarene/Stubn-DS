#include "stage.hpp"

#include <iterator>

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
int sx(const Canvas& c, int x) {
    return x * c.width() / 256;
}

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

void drawSchlern(Canvas& c) {
    for (int y = 0; y < 144; ++y)
        c.hline(0, y, c.width(), gfx::mix(hex(0x0E1B4A), hex(0x6FA8D8), y * 256 / 144));
    for (int i = 0; i < 50; ++i)
        c.setPixel(sx(c, (i * 73) & 255), (i * 31 + (i >> 2)) & 47, hex(0xD8E6FF));
    c.fillCircle({sx(c, 200), 18}, 20, hex(0xF4F0E0));
    c.fillCircle({sx(c, 200) - 6, 15}, 19, hex(0x213468));
    constexpr Point far[] = {{0, 92}, {40, 80}, {90, 90}, {150, 76}, {205, 88}, {256, 78}};
    ridge(c, far, 145, hex(0x5480B4));
    // The table mountain with its two needles, Santner and Euringer.
    constexpr Point table[] = {{0, 118},  {38, 104}, {52, 66},  {58, 60},  {120, 56}, {158, 60},
                               {164, 84}, {168, 84}, {171, 62}, {174, 60}, {178, 86}, {181, 88},
                               {184, 72}, {187, 74}, {192, 100}, {226, 112}, {256, 108}};
    ridge(c, table, 146, hex(0x33508C));
    constexpr Point lit[] = {{54, 74}, {58, 62}, {120, 58}, {156, 62}, {160, 80}};
    ridge(c, lit, 82, hex(0x8FB6DC));
    constexpr Point woods[] = {{0, 124}, {60, 116}, {120, 126}, {190, 114}, {256, 122}};
    ridge(c, woods, 150, hex(0x1C2C58));
    for (int x = -2; x < c.width() + 8; x += 9 + ((x + 4) & 3))
        pine(c, x, 134 - ((x + 2) & 3), 10 + ((x + 5) & 7), hex(0x14204A));
}

void drawReschen(Canvas& c) {
    for (int y = 0; y < 144; ++y)
        c.hline(0, y, c.width(), gfx::mix(hex(0x3A2466), hex(0xFFB48C), y * 256 / 144));
    for (int k = 0; k < 6; ++k)  // long evening clouds
        c.fillRoundRect({sx(c, (k * 53) & 255), 18 + k * 9, 70 - k * 6, 3}, 1, hex(0xD07A98));
    constexpr Point ortler[] = {{0, 98},   {30, 84},  {58, 88},  {86, 54},  {98, 46},  {112, 58},
                                {130, 52}, {152, 74}, {178, 62}, {196, 78}, {224, 70}, {256, 90}};
    ridge(c, ortler, 146, hex(0x6A5296));
    constexpr Point snow[] = {{66, 78}, {86, 55}, {98, 47}, {112, 59}, {130, 53}, {148, 71}};
    constexpr Point under[] = {{66, 79}, {80, 72}, {92, 84}, {104, 68}, {118, 82}, {130, 66},
                               {148, 73}};
    ridge(c, snow, 84, hex(0xFFE4DC));
    ridge(c, under, 88, hex(0x6A5296));
    constexpr Point shore[] = {{0, 112}, {50, 104}, {110, 118}, {170, 116}, {214, 102}, {256, 110}};
    ridge(c, shore, 150, hex(0x3A2F62));
}

namespace {
void sky(Canvas& c, int high, int low) {
    for (int y = 0; y < 153; ++y)
        c.hline(0, y, c.width(), gfx::mix(hex(high), hex(low), y * 256 / 153));
}

void paving(Canvas& c, Color base, Color seam, Color light, int span) {
    c.fillRect({0, 153, c.width(), 39}, base);
    for (int row = 0; row < 5; ++row) {
        const int y = 153 + row * 8;
        c.hline(0, y, c.width(), seam);
        c.hline(0, y + 1, c.width(), light);
        for (int x = (row % 2) * span / 2; x < c.width(); x += span) {
            c.vline(x, y, 8, seam);
            c.hline(x + 5, y + 4, span / 4, light);
        }
    }
}

void arcades(Canvas& c) {
    sky(c, 0x5989A3, 0xF9D7A0);
    constexpr Point peaks[] = {{0, 103},  {34, 75},  {62, 85}, {89, 53},
                               {137, 90}, {182, 65}, {256, 95}};
    ridge(c, peaks, 153, hex(0x838599));
    for (int x = 0; x < c.width(); x += 32) {
        const int y = 98 + (x / 32 * 13) % 16;
        c.fillRect({x, y, 32, 55}, x % 64 ? hex(0xCC9074) : hex(0xDFB986));
        c.fillRect({x, y - 4, 32, 5}, hex(0x874F49));
        c.fillRect({x + 10, 134, 12, 19}, hex(0x865651));
        c.hline(x + 8, 133, 16, hex(0xF5D29F));
        c.vline(x + 16, 134, 19, hex(0x64474D));
        for (int i = 5; i < 28; i += 14) {
            c.fillRect({x + i, y + 7, 7, 13}, hex(0x506265));
            c.vline(x + i + 3, y + 7, 13, hex(0xE2B180));
            c.hline(x + i - 1, y + 20, 9, hex(0xFFF0C3));
        }
    }
    const Color shadow = hex(0x563D49), stone = hex(0xBD8467);
    c.fillRect({0, 0, c.width(), 47}, shadow);
    for (int x = 0; x < c.width(); x += 96) {
        for (int i = -40; i <= 40; ++i) {
            int h = 40;
            while (h * h + i * i > 1600) --h;
            c.vline(x + 48 + i, 46, 43 - h, shadow);
            c.vline(x + 48 + i, 45, 38 - h > 0 ? 38 - h : 1, stone);
        }
        for (int side : {x, x + 96}) {
            c.fillRect({side - 8, 43, 16, 110}, shadow);
            c.fillRect({side - 6, 43, 9, 110}, stone);
            c.vline(side - 6, 87, 64, hex(0xF3C48C));
            for (int y : {82, 88, 145}) {
                c.fillRect({side - 12, y, 24, 5}, shadow);
                c.hline(side - 12, y, 24, hex(0xE5AE79));
            }
        }
        c.vline(x + 48, 51, 13, shadow);
        c.fillRect({x + 43, 63, 11, 16}, shadow);
        c.fillRect({x + 45, 66, 7, 10}, hex(0xFFDE83));
        c.vline(x + 48, 66, 10, stone);
    }
    c.hline(0, 44, c.width(), hex(0xF0BE84));
    paving(c, hex(0xBA9787), hex(0x886E70), hex(0xD5B39A), 39);
}

void parlour(Canvas& c) {
    const Color oak = hex(0x643D32), shade = hex(0x3E2C30), gold = hex(0xE59E55);
    c.clear(oak);
    for (int x = 0; x < c.width(); x += 16) {
        c.vline(x, 0, 153, shade);
        c.vline(x + 1, 0, 153, hex(0x93603C));
    }
    for (int y : {37, 118, 138}) {
        c.fillRect({0, y, c.width(), 9}, shade);
        c.hline(0, y, c.width(), hex(0xBF7743));
    }
    for (int x = 34; x < c.width(); x += 128) {
        c.fillRect({x - 5, 49, 70, 62}, shade);
        for (int i = 0; i < 52; ++i)
            c.hline(x, 54 + i, 60, gfx::mix(hex(0x45496A), hex(0xF99860), i * 4));
        for (int i = 0; i < 60; i += 8) pine(c, x + i, 105, 14 + i % 17, hex(0x363549));
        for (int i : {18, 39}) c.fillRect({x + i, 54, 3, 52}, oak);
        c.fillRect({x, 77, 60, 3}, oak);
        c.fillRect({x - 8, 107, 76, 5}, hex(0xB77844));
        for (int i = -25; i <= 25; ++i) {
            const int y = 49 - i * i / 48;
            c.hline(x + 30 + i, y, 2, hex(0x6B8544));
            if (i % 8 == 0) c.fillRoundRect({x + 27 + i, y, 6, 6}, 3, hex(0xB65C42));
        }
        c.fillRect({x + 83, 100, 6, 18}, gold);
        c.fillRoundRect({x + 84, 93, 4, 8}, 2, hex(0xFFF3AA));
        c.fillRect({x + 70, 104, 10, 14}, hex(0x39504B));
        c.fillRect({x + 73, 96, 4, 10}, hex(0x39504B));
    }
    paving(c, hex(0x956041), shade, hex(0xB57B4B), 92);
}

void alpine(Canvas& c, Stage stage) {
    const bool night = stage == Stage::Schlern, ice = stage == Stage::Glacier;
    if (night) {
        sky(c, 0x171C43, 0xBD7996);
        for (int i = 0; i < 82; ++i)
            c.hline(i * 71 % c.width(), 32 + i * 31 % 55, 1, hex(0xD4CBFF));
        for (int y = -13; y <= 13; ++y) {
            int half = 13;
            while (half * half + y * y > 169) --half;
            c.hline(246 - half, 47 + y, 2 * half + 1, hex(0xFFF3D1));
        }
    } else
        sky(c, ice ? 0x306598 : 0x2884A7, ice ? 0xD5F5FF : 0xFCE2A9);
    constexpr Point far[] = {{0, 68},   {40, 91},  {61, 57},  {96, 84},
                             {139, 49}, {190, 94}, {228, 61}, {256, 73}};
    ridge(c, far, 153, night ? hex(0x63517B) : hex(0x96B7CA));
    constexpr Point towers[] = {{0, 96},    {17, 80},  {27, 83},  {33, 55},  {44, 53},
                                {46, 67},   {52, 65},  {57, 44},  {70, 48},  {76, 79},
                                {105, 104}, {132, 83}, {145, 58}, {156, 56}, {161, 68},
                                {165, 57},  {183, 62}, {190, 89}, {208, 83}, {256, 100}};
    constexpr Point plateau[] = {{0, 99},   {25, 89},  {53, 85},  {61, 57},  {64, 55},
                                 {68, 87},  {74, 64},  {80, 62},  {84, 73},  {91, 60},
                                 {141, 54}, {157, 56}, {170, 78}, {200, 95}, {256, 73}};
    constexpr Point glacier[] = {{0, 105},  {38, 66},  {52, 74},  {84, 43},  {97, 52}, {109, 49},
                                 {143, 89}, {180, 60}, {201, 71}, {220, 53}, {256, 92}};
    const auto mountain = [&](const auto& points, Color sun, Color rock) {
        ridge(c, points, 153, sun);
        for (unsigned i = 1; i < sizeof(points) / sizeof(Point); ++i) {
            const auto a = points[i - 1], b = points[i];
            for (int x = sx(c, a.x); x < sx(c, b.x); ++x) {
                int y = a.y + (b.y - a.y) * (x - sx(c, a.x)) / (sx(c, b.x) - sx(c, a.x));
                const int span = sx(c, b.x) - sx(c, a.x);
                const int offset = x - sx(c, a.x);
                const int depth = 2 + (a.y < b.y ? 0 : 13 * offset / span) + (x / 4) % 4;
                const Color facet = gfx::mix(rock, sun, a.y < b.y ? 18 : 72);
                c.vline(x, y + depth, 153 - y - depth, rock);
                const int slope = (a.y < b.y ? offset : span - offset);
                c.vline(x, y + depth, 4 + 35 * slope / span, facet);
            }
        }
    };
    if (night)
        mountain(plateau, hex(0x936E9F), hex(0x403B65));
    else if (ice)
        mountain(glacier, hex(0xF3FAFF), hex(0x779BC2));
    else
        mountain(towers, hex(0xFAD4A8), hex(0xA88982));
    constexpr Point hill[] = {{0, 101},   {42, 112},  {83, 126}, {121, 118},
                              {149, 125}, {199, 103}, {256, 116}};
    ridge(c, hill, 153, night ? hex(0x302F50) : ice ? hex(0xBEDFEF) : hex(0x78966B));
    if (ice) {
        constexpr Point moraine[] = {{0, 116},   {35, 130},  {61, 112},  {73, 115}, {96, 132},
                                     {155, 125}, {178, 110}, {200, 126}, {256, 107}};
        ridge(c, moraine, 153, hex(0x90BADA));
        constexpr Point seracs[] = {{0, 140},   {21, 129},  {27, 147},  {42, 136},  {51, 113},
                                    {63, 130},  {79, 132},  {105, 145}, {119, 133}, {128, 136},
                                    {161, 118}, {175, 133}, {185, 127}, {193, 140}, {226, 114},
                                    {243, 132}, {256, 129}};
        ridge(c, seracs, 153, hex(0xE0F5FB));
        for (unsigned i = 1; i < std::size(seracs); ++i) {
            const auto a = seracs[i - 1], b = seracs[i];
            if (b.y <= a.y) continue;
            for (int x = sx(c, a.x); x < sx(c, b.x); ++x) {
                const int y = a.y + (b.y - a.y) * (x - sx(c, a.x)) / (sx(c, b.x) - sx(c, a.x));
                c.vline(x, y + 2, 151 - y, hex(0x77AACB));
                c.vline(x, y + 2, (153 - y) / 2, hex(0xABDAEB));
            }
        }
    } else {
        for (int x = 0; x < c.width(); x += 9)
            pine(c, x, 151, 12 + (x * 7) % 29, night ? hex(0x1D233E) : hex(0x395D57));
        if (!night) {
            for (int x = 0; x < c.width(); ++x) c.hline(x, 37 + x / 12, 1, hex(0x45535A));
            for (int x = 36; x < c.width(); x += 142) {
                const int y = 37 + x / 12;
                c.vline(x, y, 9, hex(0x394857));
                c.fillRoundRect({x - 9, y + 8, 19, 14}, 3, hex(0xAE4238));
                c.fillRect({x - 7, y + 10, 15, 6}, hex(0xD3EEF0));
                c.vline(x, y + 10, 6, hex(0x75404A));
            }
        }
    }
    const Color ground = night ? hex(0x5F5779) : ice ? hex(0xC9E6F3) : hex(0xA7AE74);
    c.fillRect({0, 153, c.width(), 39}, ground);
    for (int x = 0; x < c.width(); x += 7 + x % 11) {
        const int y = 155 + ((x * 37) ^ (x / 3)) % 35;
        c.hline(x, y, 3 + x % 9, gfx::mix(ground, hex(0xFFFFFF), 70));
        c.hline(x + 6, y + 1, 2 + x % 5, gfx::mix(ground, hex(0x263344), 47));
    }
    c.hline(0, 153, c.width(), gfx::mix(ground, hex(0xFFFFFF), 96));
}
}  // namespace

void drawBackdrop(Canvas& c, Stage stage) {
    switch (stage) {
        case Stage::Garden:
            drawRosengarten(c);
            break;
        case Stage::Arcades:
            arcades(c);
            break;
        case Stage::Parlour:
            parlour(c);
            break;
        case Stage::Pass:
        case Stage::Glacier:
        case Stage::Schlern:
            alpine(c, stage);
            break;
        case Stage::Count:
            break;
    }
}
}  // namespace raafn
