// The Tirol deck: every card readable in every animation frame.

#include <vector>

#include "stubn/carddeck/tyrol.hpp"
#include "test.hpp"

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::Rect;
using stubn::theme::CardFace;
using stubn::theme::CardMotion;

namespace {

struct Image {
    int w, h;
    std::vector<Color> px;
    Image(int w_, int h_) : w(w_), h(h_), px(static_cast<std::size_t>(w_ * h_), 0) {}
    Canvas canvas() { return {px.data(), w, h}; }
    bool sameRows(const Image& o, int y0, int y1) const {
        for (int y = y0; y < y1; ++y)
            for (int x = 0; x < w; ++x)
                if (px[static_cast<std::size_t>(y * w + x)] != o.px[static_cast<std::size_t>(y * w + x)]) return false;
        return true;
    }
};

constexpr CardMotion kMotions[] = {CardMotion::Idle, CardMotion::Selected, CardMotion::Played, CardMotion::Winning};
constexpr int kSizes[][2] = {{40, 56}, {46, 64}};
constexpr int kIndexRows = 15;  // rank glyph and suit symbol live above this row

std::vector<CardFace> allCards() {
    std::vector<CardFace> cards{{1, 0}};
    for (int s = 0; s < 4; ++s)
        for (int r = 1; r <= 8; ++r) cards.push_back({s, r});
    return cards;
}

}  // namespace

TEST(deck_offers_animation) {
    const auto& deck = stubn::carddeck::tyrolDeck();
    CHECK(deck.draw && deck.drawSuit && deck.drawAnimated && deck.animationKey);
}

TEST(animation_never_touches_the_index_or_the_card_edge) {
    const auto& deck = stubn::carddeck::tyrolDeck();
    for (const auto& size : kSizes) {
        for (CardFace card : allCards()) {
            Image still(size[0], size[1]);
            auto sc = still.canvas();
            deck.draw(sc, card, {0, 0, size[0], size[1]});
            for (CardMotion m : kMotions) {
                for (std::uint32_t tick = 0; tick < 400; tick += 7) {
                    Image moving(size[0], size[1]);
                    auto mc = moving.canvas();
                    deck.drawAnimated(mc, card, {0, 0, size[0], size[1]}, m, tick);
                    CHECK(moving.sameRows(still, 0, kIndexRows));
                    // Card outline: first/last column and last row unchanged.
                    for (int y = 0; y < size[1]; ++y) {
                        CHECK_EQ(moving.px[static_cast<std::size_t>(y * size[0])], still.px[static_cast<std::size_t>(y * size[0])]);
                        CHECK_EQ(moving.px[static_cast<std::size_t>(y * size[0] + size[0] - 1)],
                                 still.px[static_cast<std::size_t>(y * size[0] + size[0] - 1)]);
                    }
                    CHECK(moving.sameRows(still, size[1] - 1, size[1]));
                }
            }
        }
    }
}

TEST(idle_at_tick_zero_equals_the_still_picture) {
    const auto& deck = stubn::carddeck::tyrolDeck();
    for (CardFace card : allCards()) {
        Image a(46, 64), b(46, 64);
        auto ac = a.canvas();
        auto bc = b.canvas();
        deck.draw(ac, card, {0, 0, 46, 64});
        deck.drawAnimated(bc, card, {0, 0, 46, 64}, CardMotion::Idle, 0);
        CHECK(a.px == b.px);
    }
}

TEST(animation_key_changes_exactly_when_pixels_change) {
    const auto& deck = stubn::carddeck::tyrolDeck();
    for (CardFace card : allCards()) {
        for (CardMotion m : kMotions) {
            Image prev(46, 64);
            auto pc = prev.canvas();
            deck.drawAnimated(pc, card, {0, 0, 46, 64}, m, 0);
            std::uint32_t prevKey = deck.animationKey(card, m, 0);
            for (std::uint32_t tick = 1; tick < 480; ++tick) {
                Image cur(46, 64);
                auto cc = cur.canvas();
                deck.drawAnimated(cc, card, {0, 0, 46, 64}, m, tick);
                const std::uint32_t key = deck.animationKey(card, m, tick);
                // Same key => same picture (so skipping a redraw is safe).
                if (key == prevKey) CHECK(cur.px == prev.px);
                prev = cur;
                prevKey = key;
            }
        }
    }
}

TEST(number_cards_and_weli_do_not_move) {
    const auto& deck = stubn::carddeck::tyrolDeck();
    for (CardFace card : {CardFace{0, 1}, CardFace{2, 4}, CardFace{1, 0}, CardFace{3, 8}}) {
        CHECK_EQ(deck.animationKey(card, CardMotion::Winning, 0), 0u);
        CHECK_EQ(deck.animationKey(card, CardMotion::Winning, 123), 0u);
    }
}

TEST(figures_really_move) {
    const auto& deck = stubn::carddeck::tyrolDeck();
    for (int rank = 5; rank <= 7; ++rank) {
        const CardFace card{0, rank};
        bool changed = false;
        for (std::uint32_t t = 1; t < 400 && !changed; ++t)
            changed = deck.animationKey(card, CardMotion::Winning, t) != deck.animationKey(card, CardMotion::Winning, 0);
        CHECK(changed);
    }
}

TEST_MAIN()
