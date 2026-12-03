#include <vector>

#include "stubn/gfx/animation.hpp"
#include "test.hpp"

using namespace stubn::gfx;

namespace {

// 4x3 figure: a 2x1 "head" region at the top that moves, and own-pixel eyes.
constexpr std::uint8_t kBase[] = {
    0, 0, 0, 0,  //
    2, 2, 2, 2,  //
    2, 2, 2, 2,
};
constexpr std::uint8_t kHead[] = {1, 1};
constexpr Color kPal[] = {0, 10, 20, 30};
constexpr std::uint8_t kClosed[] = {3};
constexpr AnimFrame kBob[] = {{nullptr, 2, 0, 0}, {nullptr, 3, 1, 0}};
constexpr AnimFrame kBlink[] = {{nullptr, 4, 0, 0}, {kClosed, 1, 0, 0}};
constexpr AnimFrame kOnce[] = {{nullptr, 2, 0, 1}, {nullptr, 2, 0, 0}};
constexpr AnimClip kBobClip{kBob, 2, true};
constexpr AnimClip kBlinkClip{kBlink, 2, true};
constexpr AnimClip kOnceClip{kOnce, 2, false};
constexpr AnimLayer kLayers[] = {{0, 0, 2, 1, -1, kHead}, {0, 0, 1, 1, 0, nullptr}};
constexpr const AnimClip* kClips[] = {&kBobClip, &kBlinkClip,  // sequence 0
                                      nullptr, nullptr};       // sequence 1: at rest
constexpr AnimFigure kFig{4, 3, kBase, kLayers, 2, kClips, 2};

struct Buffer {
    std::vector<Color> px = std::vector<Color>(16, 0);
    Canvas canvas{px.data(), 4, 4};
};

}  // namespace

TEST(clip_frames_loop_or_hold) {
    CHECK_EQ(clipFrame(kBobClip, 0), 0);
    CHECK_EQ(clipFrame(kBobClip, 1), 0);
    CHECK_EQ(clipFrame(kBobClip, 2), 1);
    CHECK_EQ(clipFrame(kBobClip, 4), 1);
    CHECK_EQ(clipFrame(kBobClip, 5), 0);  // loops after 5 ticks
    CHECK_EQ(clipFrame(kOnceClip, 3), 1);
    CHECK_EQ(clipFrame(kOnceClip, 1000), 1);  // holds the last frame
}

TEST(region_layers_move_and_children_follow) {
    Buffer b;
    drawFigure(b.canvas, kFig, kPal, 0, 0, 0, 0);
    CHECK_EQ(b.canvas.pixel(0, 0), Color{10});
    CHECK_EQ(b.canvas.pixel(2, 0), Color{0});
    Buffer m;
    Point offsets[2];
    drawFigure(m.canvas, kFig, kPal, 0, 4, 0, 0, offsets);  // head moved right, eyes closed
    CHECK_EQ(offsets[0], (Point{1, 0}));
    CHECK_EQ(offsets[1], (Point{1, 0}));  // eyes follow their parent
    CHECK_EQ(m.canvas.pixel(0, 0), Color{0});  // the old outline is gone
    CHECK_EQ(m.canvas.pixel(2, 0), Color{10});
    CHECK_EQ(m.canvas.pixel(1, 0), Color{30});  // closed eye drawn at the moved position
}

TEST(resting_sequence_draws_the_base_only) {
    Buffer a, b;
    drawFigure(a.canvas, kFig, kPal, 1, 0, 0, 0);
    drawFigure(b.canvas, kFig, kPal, 1, 99, 0, 0);
    CHECK(a.px == b.px);
    CHECK_EQ(a.canvas.pixel(0, 1), Color{20});
}

TEST(figure_key_changes_with_the_picture) {
    CHECK_EQ(figureKey(kFig, 0, 0), figureKey(kFig, 0, 1));
    CHECK(figureKey(kFig, 0, 1) != figureKey(kFig, 0, 2));
    CHECK(figureKey(kFig, 0, 0) != figureKey(kFig, 1, 0));
    CHECK_EQ(figureKey(kFig, 1, 0), figureKey(kFig, 1, 50));
}

TEST_MAIN()
