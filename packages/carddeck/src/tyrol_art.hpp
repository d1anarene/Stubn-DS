#pragma once

// Sprites generated from assets/cards/tyrol/ (see tyrol_art.cpp).

#include <cstdint>

#include "stubn/gfx/animation.hpp"
#include "stubn/gfx/canvas.hpp"

namespace stubn::carddeck::tyrol_art {

extern const gfx::Sprite suit_herz, suit_schelln, suit_laab, suit_oachl;
extern const gfx::Sprite pip_herz, pip_schelln, pip_laab, pip_oachl;
extern const gfx::Sprite rank_w, rank_7, rank_8, rank_9, rank_10, rank_u, rank_o, rank_k, rank_a;
extern const gfx::Sprite ornament_herz, ornament_schelln, ornament_laab, ornament_oachl;
extern const gfx::Sprite weli;

/// A per-suit detail (pipe, edelweiss, ...) that moves with a figure layer.
struct Decor {
    const gfx::Sprite* sprite;  ///< null: none for this suit
    std::int8_t layer;          ///< -1: fixed
    std::int16_t x, y;
};

/// An animated face-card figure: one indexed image shared by all suits,
/// recoloured through figurePalette[suit].
struct FigureArt {
    const gfx::AnimFigure* anim;
    std::int16_t holdX, holdY;  ///< where the suit symbol is held
    std::int8_t holdLayer;      ///< layer the symbol moves with (-1: fixed)
    Decor decor[4];
};

/// Sequences in every figure, matching theme::CardMotion.
enum Sequence { kIdle, kSelected, kPlayed, kWinning };

extern const gfx::Color* const figurePalette[4];
extern const FigureArt figures[3];  ///< Unter, Ober, König

}  // namespace stubn::carddeck::tyrol_art
