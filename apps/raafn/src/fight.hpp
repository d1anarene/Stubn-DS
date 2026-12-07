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
    bool special = false;   ///< Pressed: the legend's special (with crouch: the second one).
    bool ultimate = false;  ///< Pressed: the ultimate, once the meter is full.
};

/// Special moves. They reuse the punch and kick poses; the effects are drawn
/// on top (simple shapes until the special art exists).
enum class Special : std::uint8_t {
    None,
    Shard,      ///< Ötzi: thrown icicle, freezes on hit.
    Axe,        ///< Ötzi: lunging ice-axe strike, also catches jumpers.
    Thread,     ///< Laurin: long silk-thread lash that pulls the opponent in.
    Cap,        ///< Laurin: invisibility cap, reappears behind the opponent.
    Blizzard,   ///< Ötzi's ultimate: glacier storm.
    Alpenglow,  ///< Laurin's ultimate: the Rosengarten glows, he regains strength.
};

constexpr bool isUltimate(Special s) {
    return s == Special::Blizzard || s == Special::Alpenglow;
}

/// A legend's specials: X, crouch + X, and the ultimate (Y with a full meter).
struct Moveset {
    Special special;
    Special lowSpecial;
    Special ultimate;
};
const Moveset& moveset(const FighterArt& art);

inline constexpr int kMaxHealth = 100;
inline constexpr int kPunchDamage = 8;
inline constexpr int kKickDamage = 12;
/// Fighter art is drawn at 3/2 its size. Positions are world pixels; the
/// stage is wider than the screen and a camera follows the fight.
inline constexpr int kArtNum = 3;
inline constexpr int kArtDen = 2;
/// An art distance (e.g. reach) in world pixels. Rounds down, also below 0.
constexpr int artPx(int v) { return (v * kArtNum) >> 1; }
inline constexpr int kWorldWidth = 384;
inline constexpr int kStageLeft = 24;
inline constexpr int kStageRight = kWorldWidth - 24;
inline constexpr int kMinDistance = 38;   ///< Feet never get closer than this.
inline constexpr int kMaxDistance = 180;  ///< ...nor further apart: both stay on screen.
inline constexpr int kGroundY = 182;     ///< Soles on the top screen.
inline constexpr int kMaxMeter = 100;    ///< Ultimate meter, filled by fighting.
inline constexpr int kSuperFlash = 45;   ///< Frames the fight pauses for an ultimate.
inline constexpr int kShotSpeed = 5;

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
    Special bufferedSpecial = Special::None;  ///< Special pressed slightly early.
    int specialBufferTicks = 0;

    Special special = Special::None;  ///< Special in progress (uses the move's pose).
    int meter = 0;                    ///< 0..kMaxMeter.
    int stun = 0;                     ///< Frames left reeling after a hit.
    int frozen = 0;                   ///< Frames left frozen in ice.
    int hidden = 0;                   ///< Frames left under the invisibility cap.
    int cooldown = 0;                 ///< Frames until the next special.
    int lunge = 0;                    ///< Frames of forward rush left (ice axe).
    bool connected = false;           ///< The current attack hit: it can be cancelled.
    int combo = 0;                    ///< Hits taken in a row without recovering.
    bool knockedOut() const { return move == Move::Ko; }
    /// Frame of the current move's clip.
    const gfx::AnimFrame& frame() const;
    void start(Move m);
};

/// Total duration of `clip` in ticks.
std::uint32_t clipLength(const gfx::AnimClip& clip);

enum class HitResult { None, Hit, Blocked, KnockOut };

/// A thrown icicle.
struct Shot {
    bool active = false;
    int x = 0;
    int dir = 1;
    int age = 0;
};

class Fight {
public:
    Fight(const FighterArt& left, int leftCostume, const FighterArt& right, int rightCostume);

    /// Advances one frame. Returns what happened to each fighter (being hit).
    struct Events {
        HitResult toFighter[2]{HitResult::None, HitResult::None};
        Special started[2]{Special::None, Special::None};  ///< Specials begun this frame.
        Special landed[2]{Special::None, Special::None};   ///< Special behind toFighter[i].
    };
    Events update(const Intent& p0, const Intent& p1);

    const Fighter& fighter(int i) const { return f_[i]; }
    Fighter& fighter(int i) { return f_[i]; }
    const Shot& shot(int i) const { return shots_[i]; }

    /// Ultimate in progress: frames of the pause left, and who used it.
    int superFlash() const { return superTicks_; }
    int superBy() const { return superBy_; }
    /// The ultimate's aftermath (drawn effect): frames left and kind.
    int effectTicks() const { return effectTicks_; }
    Special effect() const { return effect_; }

private:
    void control(int i, const Intent& in, Events& ev);
    bool startSpecial(int i, Special s, Events& ev);
    HitResult checkAttack(Fighter& attacker, Fighter& target);
    HitResult strike(int attacker, int damage, bool blocked, Events& ev);
    void moveShot(int i, Events& ev);
    void resolveUltimate(Events& ev);
    Fighter f_[2];
    Shot shots_[2];
    int superTicks_ = 0;
    int superBy_ = -1;
    int effectTicks_ = 0;
    Special effect_ = Special::None;
};

/// Draws `f` with its soles at `groundY` (frozen: in an ice block; under the
/// invisibility cap: only a flicker).
void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY = kGroundY);
/// Draws the specials' effects: icicles, the silk thread, the ultimates.
void drawEffects(gfx::Canvas& canvas, const Fight& fight, std::uint32_t frame);

}  // namespace raafn
