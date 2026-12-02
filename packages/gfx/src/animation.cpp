#include "stubn/gfx/animation.hpp"

namespace stubn::gfx {

int clipFrame(const AnimClip& clip, std::uint32_t tick) {
    if (clip.count <= 1) return 0;
    std::uint32_t total = 0;
    for (int i = 0; i < clip.count; ++i) total += clip.frames[i].ticks;
    if (total == 0) return 0;
    if (clip.loop) {
        tick %= total;  // once per clip per frame: not a hot loop
    } else if (tick >= total) {
        return clip.count - 1;
    }
    for (int i = 0; i < clip.count; ++i) {
        if (tick < clip.frames[i].ticks) return i;
        tick -= clip.frames[i].ticks;
    }
    return clip.count - 1;
}

namespace {

const AnimClip* clipOf(const AnimFigure& f, int sequence, int layer) {
    if (sequence < 0 || sequence >= f.sequenceCount) sequence = 0;
    return f.clips[sequence * f.layerCount + layer];
}

}  // namespace

void drawFigure(Canvas& canvas, const AnimFigure& f, const Color* palette, int sequence, std::uint32_t tick, int x,
                int y, Point* offsets) {
    canvas.drawIndexed(f.base, f.width, f.height, f.width, palette, x, y);
    Point local[kMaxAnimLayers]{};
    Point* off = offsets ? offsets : local;
    for (int i = 0; i < f.layerCount && i < kMaxAnimLayers; ++i) {
        const AnimLayer& l = f.layers[i];
        Point o = l.parent >= 0 ? off[l.parent] : Point{0, 0};
        const AnimClip* clip = clipOf(f, sequence, i);
        const AnimFrame* fr = clip ? &clip->frames[clipFrame(*clip, tick)] : nullptr;
        if (fr) o = {o.x + fr->dx, o.y + fr->dy};
        off[i] = o;
        const int lx = x + l.x + o.x;
        const int ly = y + l.y + o.y;
        if (l.fromBase) {
            // Resting region layers are already part of the base.
            if (o.x != 0 || o.y != 0) {
                canvas.drawIndexed(f.base + l.y * f.width + l.x, l.width, l.height, f.width, palette, lx, ly);
            }
        } else if (fr && fr->pixels) {
            canvas.drawIndexed(fr->pixels, l.width, l.height, l.width, palette, lx, ly);
        }
    }
}

std::uint32_t figureKey(const AnimFigure& f, int sequence, std::uint32_t tick) {
    std::uint32_t key = static_cast<std::uint32_t>(sequence) + 1;
    for (int i = 0; i < f.layerCount; ++i) {
        const AnimClip* clip = clipOf(f, sequence, i);
        key = key * 31u + (clip ? static_cast<std::uint32_t>(clipFrame(*clip, tick)) + 1u : 0u);
    }
    return key;
}

}  // namespace stubn::gfx
