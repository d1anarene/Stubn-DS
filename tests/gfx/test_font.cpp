#include <string_view>
#include <vector>

#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "test.hpp"

using namespace stubn::gfx;

TEST(utf8_decodes_ascii_and_multibyte) {
    std::string_view s = "aä€😀";
    std::size_t pos = 0;
    CHECK_EQ(static_cast<unsigned>(decodeUtf8(s, pos)), unsigned{'a'});
    CHECK_EQ(static_cast<unsigned>(decodeUtf8(s, pos)), 0xE4u);
    CHECK_EQ(static_cast<unsigned>(decodeUtf8(s, pos)), 0x20ACu);
    CHECK_EQ(static_cast<unsigned>(decodeUtf8(s, pos)), 0x1F600u);
    CHECK_EQ(pos, s.size());
}

TEST(utf8_rejects_truncated_sequences) {
    std::string_view s = "\xC3";
    std::size_t pos = 0;
    CHECK_EQ(static_cast<unsigned>(decodeUtf8(s, pos)), static_cast<unsigned>(kReplacementChar));
    CHECK_EQ(pos, std::size_t{1});
    std::string_view bad = "\xE2\x28\xA1";
    pos = 0;
    CHECK_EQ(static_cast<unsigned>(decodeUtf8(bad, pos)), static_cast<unsigned>(kReplacementChar));
}

TEST(font_glyphs_are_sorted_and_unique) {
    const Font& f = fonts::stubnSans();
    for (std::size_t i = 1; i < f.glyphs.size(); ++i) CHECK(f.glyphs[i - 1].codepoint < f.glyphs[i].codepoint);
}

TEST(font_covers_printable_ascii_letters_and_digits) {
    const Font& f = fonts::stubnSans();
    for (char32_t c = U'A'; c <= U'Z'; ++c) CHECK(f.find(c) != nullptr);
    for (char32_t c = U'a'; c <= U'z'; ++c) CHECK(f.find(c) != nullptr);
    for (char32_t c = U'0'; c <= U'9'; ++c) CHECK(f.find(c) != nullptr);
}

TEST(font_covers_german_and_italian_letters) {
    const Font& f = fonts::stubnSans();
    for (char32_t c : std::u32string_view(U"ÄÖÜäöüßàèéìíòóùÀÈÉÌÒÙ")) CHECK(f.find(c) != nullptr);
}

TEST(glyphs_fit_in_cell) {
    const Font& f = fonts::stubnSans();
    for (const Glyph& g : f.glyphs) {
        CHECK(g.width > 0 && g.width <= 16);
        for (int r = f.cellHeight; r < 16; ++r) CHECK_EQ(g.rows[r], std::uint16_t{0});
        // No bits outside the glyph's declared width.
        for (int r = 0; r < f.cellHeight; ++r) {
            std::uint16_t outside = static_cast<std::uint16_t>(0xFFFFu >> g.width);
            CHECK_EQ(static_cast<unsigned>(g.rows[r] & outside), 0u);
        }
    }
}

TEST(accented_capitals_keep_the_base_letter) {
    const Font& f = fonts::stubnSans();
    const Glyph* a = f.find(U'A');
    const Glyph* ae = f.find(U'Ä');
    for (int r = 2; r < f.cellHeight; ++r) CHECK_EQ(ae->rows[r], a->rows[r]);
    CHECK(ae->rows[0] != 0);
}

TEST(measure_text) {
    const Font& f = fonts::stubnSans();
    CHECK_EQ(measureText(f, ""), 0);
    CHECK_EQ(measureText(f, "A"), 5);
    CHECK_EQ(measureText(f, "AA"), 11);
    CHECK_EQ(measureText(f, "A A"), 5 + 1 + 4 + 5);
    CHECK_EQ(measureText(f, "AA", 2), 22);
    CHECK_EQ(measureText(f, "A\nAAA"), 17);
    CHECK_EQ(countLines("a\nb\nc"), 3);
}

TEST(draw_text_renders_ink_inside_measured_box) {
    std::vector<Color> px(64 * 16, 0);
    Canvas c(px.data(), 64, 16);
    int end = drawText(c, fonts::stubnSans(), "Hi", 0, 0, 1);
    CHECK_EQ(end, measureText(fonts::stubnSans(), "Hi") + 1);
    // 'H' left stem occupies x=0 for the 7 capital rows (2..8).
    for (int y = 2; y <= 8; ++y) CHECK_EQ(c.pixel(0, y), Color{1});
    CHECK_EQ(c.pixel(0, 1), Color{0});
    CHECK_EQ(c.pixel(0, 9), Color{0});
}

TEST(missing_glyph_draws_fallback_box) {
    std::vector<Color> px(16 * 16, 0);
    Canvas c(px.data(), 16, 16);
    drawText(c, fonts::stubnSans(), "\xE2\x98\x83", 0, 0, 1);  // snowman, not in font
    CHECK_EQ(c.pixel(0, 2), Color{1});
    CHECK_EQ(c.pixel(3, 8), Color{1});
}

TEST_MAIN()
