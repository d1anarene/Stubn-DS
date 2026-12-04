#pragma once

// Fight rules: two fighters on a flat stage, platform-independent and
// deterministic (one update per display frame, integer pixels).

#include <cstdint>

#include "fighter_art.hpp"
#include "stubn/gfx/canvas.hpp"

namespace raafn {

/// What a player (or CPU) wants this frame.
struct Intent {
    bool forward = false;  ///< Toward the opponent.
    bool back = false;     ///< Away from the opponent.
    bool punch = false;    ///< Pressed this frame.
    bool kick = false;     ///< Pressed this frame.
    bool jump = false;
    bool crouch = false;
    bool block = false;  ///< Held.
};

inline constexpr int kMaxHealth = 100;
inline constexpr int kPunchDamage = 8;
inline constexpr int kKickDamage = 12;
/// Fighter art is drawn at twice its size: bold, readable figures on the
/// 256x192 screen. Positions are screen pixels; art distances (reach) scale.
inline constexpr int kArtScale = 2;
inline constexpr int kStageLeft = 28;
inline constexpr int kStageRight = 228;
inline constexpr int kMinDistance = 50;  ///< Feet never get closer than this.
inline constexpr int kGroundY = 182;     ///< Soles on the top screen.

struct Fighter {
    const FighterArt* art = nullptr;
    int costume = 0;
    int x = 0;  ///< Feet centre on the stage.
    bool facingRight = true;
    Move move = Move::Idle;
    std::uint32_t moveTick = 0;
    int jumpTick = 0;  ///< Independent arc continues on an aerial strike or hit.
    int height() const;
    void advanceFrame();
    int health = kMaxHealth;
    bool attackDone = false;  ///< The current attack already hit or missed.
    Move bufferedMove = Move::Idle;
    int bufferTicks = 0;

    bool knockedOut() const { return move == Move::Ko; }
    /// Frame of the current move's clip.
    const gfx::AnimFrame& frame() const;
    void start(Move m);
};

/// Total duration of `clip` in ticks.
std::uint32_t clipLength(const gfx::AnimClip& clip);

enum class HitResult { None, Hit, Blocked, KnockOut };

class Fight {
public:
    Fight(const FighterArt& left, int leftCostume, const FighterArt& right, int rightCostume);

    /// Advances one frame. Returns what happened to each fighter (being hit).
    struct Events {
        HitResult toFighter[2]{HitResult::None, HitResult::None};
    };
    Events update(const Intent& p0, const Intent& p1);

    const Fighter& fighter(int i) const { return f_[i]; }
    Fighter& fighter(int i) { return f_[i]; }

private:
    void control(Fighter& f, const Intent& in);
    HitResult checkAttack(Fighter& attacker, const Fighter& target);
    Fighter f_[2];
};

/// Draws `f` with its soles at `groundY`.
void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY = kGroundY);

}  // namespace raafn
