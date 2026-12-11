// "Stubn Sans" — the Stubn DS house pixel font. Original artwork, MIT licensed
// with the rest of the code.
//
// Cell: 11 rows. Rows 0-1 hold accents of capitals, rows 2-8 capitals and
// ascenders (cap height 7), rows 4-8 the x-height (5), rows 9-10 descenders.
// Each glyph is written as pixel art: '#' is ink, '.' is paper, '/' starts the
// next row. The second argument is the first row the art occupies.

#include <algorithm>
#include <array>

#include "stubn/gfx/font.hpp"

namespace stubn::gfx::fonts {

namespace {

constexpr Glyph glyph(char32_t cp, int top, const char* art) {
    Glyph g{};
    g.codepoint = cp;
    int width = 0;
    while (art[width] != '\0' && art[width] != '/') ++width;
    g.width = static_cast<std::uint8_t>(width);
    int row = top;
    int col = 0;
    for (const char* p = art; *p != '\0'; ++p) {
        if (*p == '/') {
            ++row;
            col = 0;
            continue;
        }
        if (*p == '#') g.rows[row] = static_cast<std::uint16_t>(g.rows[row] | (0x8000u >> col));
        ++col;
    }
    return g;
}

enum class Accent { Diaeresis, Grave, Acute };

// Places an accent above `base`. Capitals carry the accent in rows 0-1,
// lowercase letters in rows 2-3.
constexpr Glyph accented(char32_t cp, Glyph base, Accent accent, bool capital) {
    const char* art = accent == Accent::Diaeresis ? "#.#" : accent == Accent::Grave ? "#./.#" : ".#/#.";
    Glyph mark = glyph(0, capital ? 0 : 2, art);
    Glyph g{};
    g.codepoint = cp;
    int width = std::max<int>(base.width, mark.width);
    g.width = static_cast<std::uint8_t>(width);
    int baseShift = (width - base.width) / 2;
    int markShift = (width - mark.width) / 2;
    for (int r = 0; r < 16; ++r) {
        g.rows[r] = static_cast<std::uint16_t>((base.rows[r] >> baseShift) | (mark.rows[r] >> markShift));
    }
    return g;
}

// Base letter art shared by plain and accented forms.
constexpr const char* kA = ".###./#...#/#...#/#####/#...#/#...#/#...#";
constexpr const char* kE = "#####/#..../#..../####./#..../#..../#####";
constexpr const char* kI = "###/.#./.#./.#./.#./.#./###";
constexpr const char* kO = ".###./#...#/#...#/#...#/#...#/#...#/.###.";
constexpr const char* kU = "#...#/#...#/#...#/#...#/#...#/#...#/.###.";
constexpr const char* ka = ".###./....#/.####/#...#/.####";
constexpr const char* ke = ".###./#...#/#####/#..../.###.";
constexpr const char* kDotlessI = "#/#/#/#/#";
constexpr const char* ko = ".###./#...#/#...#/#...#/.###.";
constexpr const char* ku = "#...#/#...#/#...#/#...#/.####";

constexpr auto kGlyphs = [] {
    std::array glyphs{
        // Punctuation and symbols
        glyph(U'!', 2, "#/#/#/#/#/./#"),
        glyph(U'"', 2, "#.#/#.#"),
        glyph(U'#', 3, ".#.#./#####/.#.#./.#.#./#####/.#.#."),
        glyph(U'%', 2, "##..#/##.#./...#./..#../.#.../.#.##/#..##"),
        glyph(U'&', 2, ".##../#..#./#.#../.#.../#.#.#/#..#./.##.#"),
        glyph(U'\'', 2, "#/#"),
        glyph(U'(', 2, ".#/#./#./#./#./#./.#"),
        glyph(U')', 2, "#./.#/.#/.#/.#/.#/#."),
        glyph(U'*', 3, "#.#/.#./#.#"),
        glyph(U'+', 4, "..#../..#../#####/..#../..#.."),
        glyph(U',', 8, ".#/#."),
        glyph(U'-', 6, "###"),
        glyph(U'.', 8, "#"),
        glyph(U'/', 2, "..#/..#/.#./.#./.#./#../#.."),
        // Digits
        glyph(U'0', 2, ".###./#...#/#..##/#.#.#/##..#/#...#/.###."),
        glyph(U'1', 2, ".#./##./.#./.#./.#./.#./###"),
        glyph(U'2', 2, ".###./#...#/....#/...#./..#../.#.../#####"),
        glyph(U'3', 2, "####./....#/....#/.###./....#/....#/####."),
        glyph(U'4', 2, "...#./..##./.#.#./#..#./#####/...#./...#."),
        glyph(U'5', 2, "#####/#..../####./....#/....#/#...#/.###."),
        glyph(U'6', 2, ".###./#..../#..../####./#...#/#...#/.###."),
        glyph(U'7', 2, "#####/....#/...#./..#../..#../..#../..#.."),
        glyph(U'8', 2, ".###./#...#/#...#/.###./#...#/#...#/.###."),
        glyph(U'9', 2, ".###./#...#/#...#/.####/....#/....#/.###."),
        glyph(U':', 5, "#/./././#"),
        glyph(U';', 5, ".#/../../.#/#."),
        glyph(U'<', 3, "..#/.#./#../.#./..#"),
        glyph(U'=', 4, "###/.../###"),
        glyph(U'>', 3, "#../.#./..#/.#./#.."),
        glyph(U'?', 2, ".###./#...#/....#/...#./..#../...../..#.."),
        // Capitals
        glyph(U'A', 2, kA),
        glyph(U'B', 2, "####./#...#/#...#/####./#...#/#...#/####."),
        glyph(U'C', 2, ".###./#...#/#..../#..../#..../#...#/.###."),
        glyph(U'D', 2, "####./#...#/#...#/#...#/#...#/#...#/####."),
        glyph(U'E', 2, kE),
        glyph(U'F', 2, "#####/#..../#..../####./#..../#..../#...."),
        glyph(U'G', 2, ".###./#...#/#..../#.###/#...#/#...#/.####"),
        glyph(U'H', 2, "#...#/#...#/#...#/#####/#...#/#...#/#...#"),
        glyph(U'I', 2, kI),
        glyph(U'J', 2, "..###/....#/....#/....#/#...#/#...#/.###."),
        glyph(U'K', 2, "#...#/#..#./#.#../##.../#.#../#..#./#...#"),
        glyph(U'L', 2, "#.../#.../#.../#.../#.../#.../####"),
        glyph(U'M', 2, "#...#/##.##/#.#.#/#.#.#/#...#/#...#/#...#"),
        glyph(U'N', 2, "#...#/##..#/##..#/#.#.#/#..##/#..##/#...#"),
        glyph(U'O', 2, kO),
        glyph(U'P', 2, "####./#...#/#...#/####./#..../#..../#...."),
        glyph(U'Q', 2, ".###./#...#/#...#/#...#/#.#.#/#..#./.##.#"),
        glyph(U'R', 2, "####./#...#/#...#/####./#.#../#..#./#...#"),
        glyph(U'S', 2, ".###./#...#/#..../.###./....#/#...#/.###."),
        glyph(U'T', 2, "#####/..#../..#../..#../..#../..#../..#.."),
        glyph(U'U', 2, kU),
        glyph(U'V', 2, "#...#/#...#/#...#/#...#/.#.#./.#.#./..#.."),
        glyph(U'W', 2, "#...#/#...#/#...#/#.#.#/#.#.#/##.##/#...#"),
        glyph(U'X', 2, "#...#/#...#/.#.#./..#../.#.#./#...#/#...#"),
        glyph(U'Y', 2, "#...#/#...#/.#.#./..#../..#../..#../..#.."),
        glyph(U'Z', 2, "#####/....#/...#./..#../.#.../#..../#####"),
        glyph(U'[', 2, "##/#./#./#./#./#./##"),
        glyph(U']', 2, "##/.#/.#/.#/.#/.#/##"),
        glyph(U'_', 9, "#####"),
        // Lowercase
        glyph(U'a', 4, ka),
        glyph(U'b', 2, "#..../#..../####./#...#/#...#/#...#/####."),
        glyph(U'c', 4, ".###/#.../#.../#.../.###"),
        glyph(U'd', 2, "....#/....#/.####/#...#/#...#/#...#/.####"),
        glyph(U'e', 4, ke),
        glyph(U'f', 2, "..##/.#../####/.#../.#../.#../.#.."),
        glyph(U'g', 4, ".####/#...#/#...#/#...#/.####/....#/.###."),
        glyph(U'h', 2, "#..../#..../####./#...#/#...#/#...#/#...#"),
        glyph(U'i', 2, "#/./#/#/#/#/#"),
        glyph(U'j', 2, "..#/.../..#/..#/..#/..#/..#/..#/##."),
        glyph(U'k', 2, "#.../#.../#..#/#.#./##../#.#./#..#"),
        glyph(U'l', 2, "#./#./#./#./#./#./.#"),
        glyph(U'm', 4, "####./#.#.#/#.#.#/#.#.#/#.#.#"),
        glyph(U'n', 4, "####./#...#/#...#/#...#/#...#"),
        glyph(U'o', 4, ko),
        glyph(U'p', 4, "####./#...#/#...#/#...#/####./#..../#...."),
        glyph(U'q', 4, ".####/#...#/#...#/#...#/.####/....#/....#"),
        glyph(U'r', 4, "#.##/##../#.../#.../#..."),
        glyph(U's', 4, ".###/#.../.##./...#/###."),
        glyph(U't', 3, ".#./###/.#./.#./.#./..#"),
        glyph(U'u', 4, ku),
        glyph(U'v', 4, "#...#/#...#/#...#/.#.#./..#.."),
        glyph(U'w', 4, "#...#/#...#/#.#.#/#.#.#/.#.#."),
        glyph(U'x', 4, "#...#/.#.#./..#../.#.#./#...#"),
        glyph(U'y', 4, "#...#/#...#/#...#/#...#/.####/....#/.###."),
        glyph(U'z', 4, "#####/...#./..#../.#.../#####"),
        // Latin-1 and friends needed for German and Italian
        glyph(U'·', 5, "#"),  // middle dot
        glyph(U'°', 2, ".#./#.#/.#."),  // degree (°C)
        accented(U'À', glyph(0, 2, kA), Accent::Grave, true),
        accented(U'Ä', glyph(0, 2, kA), Accent::Diaeresis, true),
        accented(U'È', glyph(0, 2, kE), Accent::Grave, true),
        accented(U'É', glyph(0, 2, kE), Accent::Acute, true),
        accented(U'Ì', glyph(0, 2, kI), Accent::Grave, true),
        accented(U'Ò', glyph(0, 2, kO), Accent::Grave, true),
        accented(U'Ö', glyph(0, 2, kO), Accent::Diaeresis, true),
        accented(U'Ù', glyph(0, 2, kU), Accent::Grave, true),
        accented(U'Ü', glyph(0, 2, kU), Accent::Diaeresis, true),
        glyph(U'ß', 2, ".##./#..#/#..#/#.#./#..#/#..#/#.#."),
        accented(U'à', glyph(0, 4, ka), Accent::Grave, false),
        accented(U'ä', glyph(0, 4, ka), Accent::Diaeresis, false),
        accented(U'è', glyph(0, 4, ke), Accent::Grave, false),
        accented(U'é', glyph(0, 4, ke), Accent::Acute, false),
        accented(U'ì', glyph(0, 4, kDotlessI), Accent::Grave, false),
        accented(U'í', glyph(0, 4, kDotlessI), Accent::Acute, false),
        accented(U'ò', glyph(0, 4, ko), Accent::Grave, false),
        accented(U'ó', glyph(0, 4, ko), Accent::Acute, false),
        accented(U'ö', glyph(0, 4, ko), Accent::Diaeresis, false),
        accented(U'ù', glyph(0, 4, ku), Accent::Grave, false),
        accented(U'ü', glyph(0, 4, ku), Accent::Diaeresis, false),
        glyph(U'…', 8, "#.#.#"),  // ellipsis
    };
    std::sort(glyphs.begin(), glyphs.end(),
              [](const Glyph& a, const Glyph& b) { return a.codepoint < b.codepoint; });
    return glyphs;
}();

}  // namespace

const Font& stubnSans() {
    static constexpr Font font{
        .glyphs = kGlyphs,
        .cellHeight = 11,
        .baseline = 9,
        .letterSpacing = 1,
        .spaceWidth = 4,
        .lineHeight = 12,
    };
    return font;
}

}  // namespace stubn::gfx::fonts
