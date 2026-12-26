#include <vector>

#include "stubn/gfx/canvas.hpp"
#include "stubn/gfx/color.hpp"
#include "test.hpp"

using namespace stubn::gfx;

namespace {
struct Buffer {
    std::vector<Color> px;
    Canvas canvas;
    Buffer(int w, int h) : px(static_cast<std::size_t>(w * h), 0), canvas(px.data(), w, h) {}
};
}  // namespace

TEST(rgb_packs_to_ds_bgr555_with_opaque_bit) {
    CHECK_EQ(rgb(255, 0, 0), Color{0x801F});
    CHECK_EQ(rgb(0, 255, 0), Color{0x83E0});
    CHECK_EQ(rgb(0, 0, 255), Color{0xFC00});
    CHECK_EQ(hex(0xFFFFFF), Color{0xFFFF});
    CHECK_EQ(hex(0x000000), Color{0x8000});
}

TEST(to_rgb8_round_trips_extremes) {
    Rgb8 white = toRgb8(hex(0xFFFFFF));
    CHECK_EQ(white.r, 255);
    CHECK_EQ(white.b, 255);
    Rgb8 black = toRgb8(hex(0x000000));
    CHECK_EQ(black.g, 0);
}

TEST(mix_interpolates_channels) {
    CHECK_EQ(mix(hex(0x000000), hex(0xFFFFFF), 0), hex(0x000000));
    CHECK_EQ(mix(hex(0x000000), hex(0xFFFFFF), 256), hex(0xFFFFFF));
    Color half = mix(hex(0x000000), hex(0xFFFFFF), 128);
    CHECK_EQ(half & 31, 15);
}

TEST(fill_rect_is_clipped_to_bounds) {
    Buffer b(8, 8);
    b.canvas.fillRect({-4, -4, 6, 6}, 7);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{7});
    CHECK_EQ(b.canvas.pixel(1, 1), Color{7});
    CHECK_EQ(b.canvas.pixel(2, 2), Color{0});
    b.canvas.fillRect({6, 6, 100, 100}, 9);
    CHECK_EQ(b.canvas.pixel(7, 7), Color{9});
}

TEST(clip_rect_limits_drawing) {
    Buffer b(8, 8);
    b.canvas.setClip({2, 2, 2, 2});
    b.canvas.clear(5);
    CHECK_EQ(b.canvas.pixel(1, 1), Color{0});
    CHECK_EQ(b.canvas.pixel(2, 2), Color{5});
    CHECK_EQ(b.canvas.pixel(3, 3), Color{5});
    CHECK_EQ(b.canvas.pixel(4, 4), Color{0});
    b.canvas.resetClip();
    b.canvas.setPixel(7, 7, 1);
    CHECK_EQ(b.canvas.pixel(7, 7), Color{1});
}

TEST(stroke_rect_draws_border_only) {
    Buffer b(6, 6);
    b.canvas.strokeRect({0, 0, 6, 6}, 3);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{3});
    CHECK_EQ(b.canvas.pixel(5, 3), Color{3});
    CHECK_EQ(b.canvas.pixel(2, 2), Color{0});
}

TEST(round_rect_cuts_corners_but_fills_edges) {
    Buffer b(20, 12);
    b.canvas.fillRoundRect({0, 0, 20, 12}, 5, 1);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{0});
    CHECK_EQ(b.canvas.pixel(19, 11), Color{0});
    CHECK_EQ(b.canvas.pixel(10, 0), Color{1});
    CHECK_EQ(b.canvas.pixel(0, 6), Color{1});
    CHECK_EQ(b.canvas.pixel(10, 6), Color{1});
}

TEST(draw_mask_scales_pixels) {
    Buffer b(8, 8);
    static constexpr std::uint16_t rows[] = {0b1000000000000000, 0b0100000000000000};
    b.canvas.drawMask({2, 2, rows}, 0, 0, 4, 2);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{4});
    CHECK_EQ(b.canvas.pixel(1, 1), Color{4});
    CHECK_EQ(b.canvas.pixel(2, 0), Color{0});
    CHECK_EQ(b.canvas.pixel(2, 2), Color{4});
    CHECK_EQ(b.canvas.pixel(3, 3), Color{4});
}

TEST(fill_pattern_draws_diagonals) {
    Buffer b(8, 8);
    b.canvas.fillPattern({0, 0, 8, 8}, 1, 2, 4);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{2});
    CHECK_EQ(b.canvas.pixel(1, 0), Color{1});
    CHECK_EQ(b.canvas.pixel(4, 0), Color{2});
    CHECK_EQ(b.canvas.pixel(3, 1), Color{2});
    CHECK_EQ(b.canvas.pixel(5, 3), Color{2});
}

TEST(tint_blends_toward_color) {
    Buffer b(4, 4);
    b.canvas.clear(hex(0x000000));
    b.canvas.tint({0, 0, 2, 4}, hex(0xFFFFFF), 256);
    CHECK_EQ(b.canvas.pixel(0, 0), hex(0xFFFFFF));
    CHECK_EQ(b.canvas.pixel(3, 0), hex(0x000000));
}

TEST(rect_geometry) {
    Rect r{10, 20, 30, 40};
    CHECK(r.contains({10, 20}));
    CHECK(!r.contains({40, 20}));
    CHECK_EQ(r.inset(2), (Rect{12, 22, 26, 36}));
    CHECK(r.intersect({100, 100, 5, 5}).empty());
    CHECK_EQ(r.center(), (Point{25, 40}));
}

TEST(sprite_draws_palette_indices_and_skips_transparent) {
    Buffer b(6, 4);
    b.canvas.clear(1);
    const std::uint8_t px[] = {0, 1, 2, 2, 1, 0};
    const Color pal[] = {0, 10, 20};
    const Sprite s{3, 2, px, pal};
    b.canvas.drawSprite(s, 1, 1);
    CHECK_EQ(b.canvas.pixel(1, 1), Color{1});  // transparent keeps the background
    CHECK_EQ(b.canvas.pixel(2, 1), Color{10});
    CHECK_EQ(b.canvas.pixel(3, 1), Color{20});
    CHECK_EQ(b.canvas.pixel(1, 2), Color{20});
    CHECK_EQ(b.canvas.pixel(3, 2), Color{1});
    // Scaled and clipped at the buffer edge without writing outside.
    b.canvas.drawSprite(s, 4, 2, 2);
    CHECK_EQ(b.canvas.pixel(4, 2), Color{1});
    CHECK_EQ(b.canvas.pixel(5, 2), Color{1});
    CHECK_EQ(b.canvas.pixel(4, 3), Color{1});
}

TEST(indexed_draw_mirrors_with_flip_x) {
    Buffer b(4, 1);
    b.canvas.clear(1);
    const std::uint8_t px[] = {1, 2, 0};
    const Color pal[] = {0, 10, 20};
    b.canvas.drawIndexed(px, 3, 1, 3, pal, 0, 0, 1, true);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{1});  // mirrored transparent pixel
    CHECK_EQ(b.canvas.pixel(1, 0), Color{20});
    CHECK_EQ(b.canvas.pixel(2, 0), Color{10});
}

TEST(scaled_indexed_draw_spans_three_halves) {
    Buffer b(8, 3);
    b.canvas.clear(1);
    const std::uint8_t px[] = {1, 2, 1, 2, 0, 0, 0, 0};
    const Color pal[] = {0, 10, 20};
    b.canvas.drawIndexedScaled(px, 4, 2, 4, pal, 0, 0, 3, 2);
    // Columns 1, 2, 1, 2 pixels wide; rows 1 and 2 high (the second is transparent).
    const Color row0[] = {10, 20, 20, 10, 20, 20, 1, 1};
    for (int x = 0; x < 8; ++x) CHECK_EQ(b.canvas.pixel(x, 0), row0[x]);
    CHECK_EQ(b.canvas.pixel(0, 1), Color{1});
    CHECK_EQ(b.canvas.pixel(0, 2), Color{1});
}

TEST(origin_shifts_drawing_but_not_the_clip) {
    Buffer b(8, 4);
    b.canvas.setOrigin({100, 1});
    b.canvas.fillRect({102, 1, 2, 1}, 5);
    b.canvas.setPixel(107, 3, 6);
    b.canvas.setPixel(108, 3, 7);  // off screen after the shift
    CHECK_EQ(b.canvas.pixel(2, 0), Color{5});
    CHECK_EQ(b.canvas.pixel(3, 0), Color{5});
    CHECK_EQ(b.canvas.pixel(7, 2), Color{6});
    CHECK_EQ(b.canvas.clip().x, 0);
}

TEST(fill_circle_is_round_and_symmetric) {
    std::vector<Color> px(20 * 20, 0);
    Canvas c(px.data(), 20, 20);
    c.fillCircle({2, 2}, 16, 1);
    auto at = [&](int x, int y) { return px[static_cast<std::size_t>(y * 20 + x)]; };
    // Centre and the middle of each edge are filled; corners are not.
    CHECK_EQ(at(10, 10), 1);
    CHECK_EQ(at(2, 9), 1);
    CHECK_EQ(at(17, 9), 1);
    CHECK_EQ(at(9, 2), 1);
    CHECK_EQ(at(9, 17), 1);
    CHECK_EQ(at(2, 2), 0);
    CHECK_EQ(at(17, 17), 0);
    CHECK_EQ(at(1, 9), 0);
    CHECK_EQ(at(18, 9), 0);
    // Mirror symmetric both ways.
    for (int y = 0; y < 20; ++y) {
        for (int x = 0; x < 20; ++x) {
            CHECK_EQ(at(x, y), at(19 - x, y));
            CHECK_EQ(at(x, y), at(x, 19 - y));
        }
    }
}

TEST(scaled_sprites_match_a_plain_pixel_by_pixel_drawing) {
    constexpr int kSrcW = 9, kSrcH = 7, kStride = 11, kSize = 40;
    std::uint8_t art[kSrcH * kStride];
    for (int i = 0; i < kSrcH * kStride; ++i) art[i] = static_cast<std::uint8_t>(i * 7 % 5);
    const Color palette[5] = {1, 2, 3, 4, 5};
    for (int num : {3, 6, 7, 8, 12, 17}) {
        for (int at = -14; at < 40; at += 3) {
            for (bool flip : {false, true}) {
                std::vector<Color> a(kSize * kSize, 99), b(kSize * kSize, 99);
                Canvas fast(a.data(), kSize, kSize), plain(b.data(), kSize, kSize);
                for (Canvas* c : {&fast, &plain}) {
                    c->setOrigin({4, -3});
                    c->setClip({5, 6, 27, 21});
                }
                const int y = 25 - at;
                fast.drawIndexedScaled(art, kSrcW, kSrcH, kStride, palette, at, y, num, 8, flip);
                for (int sy = 0; sy < kSrcH; ++sy) {
                    for (int sx = 0; sx < kSrcW; ++sx) {
                        const int v = art[sy * kStride + (flip ? kSrcW - 1 - sx : sx)];
                        if (v == 0) continue;
                        const int x0 = sx * num / 8, x1 = (sx + 1) * num / 8;
                        const int y0 = sy * num / 8, y1 = (sy + 1) * num / 8;
                        plain.fillRect({at + x0, y + y0, x1 - x0, y1 - y0}, palette[v]);
                    }
                }
                CHECK(a == b);
            }
        }
    }
}

TEST_MAIN()
