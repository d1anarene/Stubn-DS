#pragma once

// Fighter artwork: full-frame, palette-indexed poses grouped into moves.
// The data is generated from assets/fighters/ by tools/fighters/build_fighters.py.

#include <cstdint>

#include "stubn/gfx/animation.hpp"

namespace raafn {

enum class Move : std::uint8_t {
    Idle,
    Walk,  ///< Running at the opponent.
    Back,  ///< Guarded backstep, still facing the opponent.
    Punch,
    Kick,
    Hit,
    Block,
    Ko,
    Jump,
    Crouch,
    LowPunch,
    LowKick,
    Super,
    Special,     ///< Visual clips only. Combat timing comes from SpecialSpec::pose.
    LowSpecial,
    Count
};
inline constexpr int kMoveCount = static_cast<int>(Move::Count);

constexpr bool isLowAttack(Move m) {
    return m == Move::LowPunch || m == Move::LowKick;
}

constexpr bool isAttack(Move m) {
    return m == Move::Punch || m == Move::Kick || isLowAttack(m);
}

struct FighterMove {
    stubn::gfx::AnimClip clip;  ///< Frames are full poses (width x height).
    std::int8_t activeFrame;    ///< Attacks: the frame that can hit (-1: none).
    std::uint8_t reach;         ///< Attacks: max distance between the fighters' feet.
};

struct FighterArt {
    const char* id;
    std::uint8_t width, height;
    std::uint8_t anchor;                   ///< x of the feet's centre when facing right.
    std::uint8_t scale;                    ///< Drawn at scale / 4 of the art size.
    const stubn::gfx::Color* palettes[2];  ///< Two costumes (mirror matches).
    FighterMove moves[kMoveCount];

    const FighterMove& move(Move m) const { return moves[static_cast<int>(m)]; }
};

extern const FighterArt& oetziArt;
extern const FighterArt& laurinArt;
extern const FighterArt* const kRoster[];
extern const int kRosterSize;

namespace gfx = stubn::gfx;

}  // namespace raafn
