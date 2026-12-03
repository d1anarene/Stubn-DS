#pragma once

// Layered, palette-swappable sprite animation for pixel art.
//
// A figure is one palette-indexed base image plus layers drawn on top. A
// layer either re-draws a region of the base at an offset (a body part that
// moves: torso breathing, an arm waving) or draws its own small frames (eyes
// blinking). Layers can follow a parent layer's movement. A sequence picks
// one clip per layer (idle, selected, ...). Colours come from a palette passed
// at draw time, so one figure serves every suit and theme.
//
// Everything is constant data generated at build time (see
// tools/cards/build_deck.py); drawing allocates nothing. Time is counted in
// ticks (display frames, 60 per second).

#include <cstdint>

#include "stubn/gfx/canvas.hpp"

namespace stubn::gfx {

struct AnimFrame {
    const std::uint8_t* pixels;  ///< Own pixels (layer size), or null: region layers / draw nothing.
    std::uint16_t ticks;         ///< Duration.
    std::int8_t dx, dy;          ///< Layer offset during this frame.
};

struct AnimClip {
    const AnimFrame* frames;
    std::uint8_t count;
    bool loop;  ///< Otherwise the last frame holds.
};

struct AnimLayer {
    std::int16_t x, y;            ///< Position in the figure.
    std::uint8_t width, height;
    std::int8_t parent;           ///< Layer whose offset is added (-1: none; parents come first).
    const std::uint8_t* restingPixels;  ///< Isolated region, or null for a layer with frame art.
};

struct AnimFigure {
    std::uint8_t width, height;
    const std::uint8_t* base;     ///< width * height palette indices.
    const AnimLayer* layers;
    std::uint8_t layerCount;
    /// clips[sequence * layerCount + layer]; null = the layer rests.
    const AnimClip* const* clips;
    std::uint8_t sequenceCount;
};

inline constexpr int kMaxAnimLayers = 8;

/// Index of the frame `clip` shows `tick` ticks after it started.
int clipFrame(const AnimClip& clip, std::uint32_t tick);

/// Draws `figure` playing `sequence` at time `tick` with its top-left at
/// (x, y). If `offsets` is given it receives each layer's displacement
/// (layerCount entries), so callers can attach extra sprites to a layer.
void drawFigure(Canvas& canvas, const AnimFigure& figure, const Color* palette, int sequence, std::uint32_t tick,
                int x, int y, Point* offsets = nullptr);

/// A value that changes exactly when the figure's picture changes between
/// two ticks: compare it to redraw only when needed.
std::uint32_t figureKey(const AnimFigure& figure, int sequence, std::uint32_t tick);

}  // namespace stubn::gfx
