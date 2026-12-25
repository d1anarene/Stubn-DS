#pragma once

// Fight rules: two fighters on a flat stage, platform-independent and
// deterministic (one update per display frame, integer pixels with a
// fixed-point remainder for speeds in between).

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
    /// With a direction: start this jump, punch or kick as if already running
    /// that way (the stylus had to leave the arrow for it).
    bool running = false;
};

/// Special moves. They reuse the punch and kick poses; the effects are drawn
/// on top (simple shapes until the special art exists). Every legend has
/// two specials and an ultimate; their behaviour comes from `specialSpec`.
enum class Special : std::uint8_t {
    None,
    Shard,      ///< Ötzi: thrown icicle, freezes on hit.
    Axe,        ///< Ötzi: lunging ice-axe strike, also catches jumpers.
    Thread,     ///< Laurin: long silk-thread lash that pulls the opponent in.
    Cap,        ///< Laurin: invisibility cap, reappears behind the opponent.
    Blizzard,   ///< Ötzi's ultimate: glacier storm.
    Alpenglow,  ///< Laurin's ultimate: the Rosengarten glows, he regains strength.
    Sabre,      ///< Hofer: heavy sabre slash that knocks back.
    BeardRam,   ///< Hofer: charging headbutt.
    Volley,     ///< Hofer's ultimate: the Schützen fire a volley.
    ChainWhip,  ///< Krampus: long chain lash.
    BirchRod,   ///< Krampus: low rush with the birch rod (block it crouching).
    BellDin,    ///< Krampus' ultimate: bells that leave the opponent dazed.
    HailCloud,  ///< Schlernhexe: a cloud over the opponent, hail after a moment.
    BroomDive,  ///< Schlernhexe: diving rush on the broom.
    Storm,      ///< Schlernhexe's ultimate: thunderstorm over the Schlern.
    Snowball,   ///< Yeti: big, slow snowball.
    Roar,       ///< Yeti: roar that dazes a grounded opponent nearby.
    Avalanche,  ///< Yeti's ultimate: avalanche, freezes.
    Arrow,      ///< Dolasilla: fast silver arrow at head height.
    Shield,     ///< Dolasilla: the Fanes shield turns every attack from the front.
    Charge,     ///< Dolasilla's ultimate: the Fanes charge.
    Whistle,    ///< Huisele: magic whistle, the opponent has to dance.
    Pact,       ///< Huisele: devil's pact, health for ultimate meter.
    DevilDance, ///< Huisele's ultimate: a long dance with the devil.
    Throw,      ///< Salvan: grabs and throws the opponent over himself.
    Trunk,      ///< Salvan: low tree-trunk swing.
    Rockfall,   ///< Salvan's ultimate: rockfall.
    Poles,      ///< Sommerfrischler: walking-pole poke from afar.
    SunCream,   ///< Sommerfrischler: sun-cream squirt, the opponent slips.
    Selfie,     ///< Sommerfrischler's ultimate: selfie flash, dazzles.
    FireBreath, ///< Tatzelwurm: short burst of fire.
    Burrow,     ///< Tatzelwurm: burrows and comes up behind the opponent.
    Firestorm,  ///< Tatzelwurm's ultimate.
    Count,
};
inline constexpr int kSpecialCount = static_cast<int>(Special::Count);

/// How a special works; the numbers come with it in `SpecialSpec`.
enum class SpecialKind : std::uint8_t {
    None,
    Projectile,  ///< Flies along the ground at `height`: duck, jump or block.
    Drop,        ///< Falls where the opponent stood after a moment: walk away or block.
    Lunge,       ///< Rush forward for `lunge` frames, then strike.
    Lash,        ///< Strike with `reach`; `push` > 0 knocks back, < 0 pulls in.
    Teleport,    ///< Hidden for a moment, reappears behind the opponent.
    Daze,        ///< Unblockable within `reach`, but only on the ground: jump it.
    Shield,      ///< Turns every attack from the front for `stun` frames.
    Pact,        ///< Costs `damage` health, fills the meter.
    Throw,       ///< Unblockable grab within `reach`; jump or keep away.
    Ultimate,    ///< Full meter: pause, then strikes wherever the opponent is.
};

/// What a special looks like (colours and shapes of the drawn effect).
enum class Look : std::uint8_t {
    Ice, Silk, Glow, Steel, Chain, Wood, Hail, Storm, Snow, Silver, Gold, Sound, Fire, Earth,
    Cream, Flash, Smoke,
};

struct SpecialSpec {
    SpecialKind kind;
    Move pose;            ///< Pose that carries it (low poses make it a low attack).
    std::int8_t damage;
    std::uint8_t reach;   ///< Lash/Daze/Throw: world pixels; Lunge: added to the pose's.
    std::uint8_t speed;   ///< Projectile: pixels per frame.
    std::uint8_t height;  ///< Projectile: above the ground (low ones are jumped).
    std::int8_t push;     ///< On a hit: knock back (+) or pull in (-).
    std::uint8_t freeze;  ///< On a hit: frames frozen in ice.
    std::uint8_t stun;    ///< On a hit: frames dazed (Shield: frames it lasts).
    std::uint8_t heal;    ///< Ultimate: health back for the user.
    std::uint8_t cooldown;
    std::uint8_t lunge;   ///< Lunge: frames of the rush.
    bool catchesJumpers;
    Look look;
};
const SpecialSpec& specialSpec(Special s);

inline bool isUltimate(Special s) { return specialSpec(s).kind == SpecialKind::Ultimate; }

/// A legend's specials: X, crouch + X, and the ultimate (Y with a full meter).
struct Moveset {
    Special special;
    Special lowSpecial;
    Special ultimate;
};

/// A playable legend, in select-screen order (the index is saved).
struct Legend {
    const char* id;  ///< Art id (assets/fighters/<id>).
    Moveset moves;
    std::int8_t walk;    ///< -1 slow, 0 normal, 1 fast.
    std::uint8_t power;  ///< Damage in percent.

    int damageFor(int base) const { return (base * power + 50) / 100; }
};
inline constexpr int kLegendCount = 11;
const Legend& legend(int i);
/// The legend drawn with `art` (Ötzi if unknown).
const Legend& legendOf(const FighterArt& art);
const FighterArt& legendArt(int i);
const Moveset& moveset(const FighterArt& art);

inline constexpr int kMaxHealth = 100;
inline constexpr int kPunchDamage = 8;
inline constexpr int kKickDamage = 12;
/// Fighter art is drawn at 3/2 its size, giants at 7/4. Positions are world
/// pixels; the stage is wider than the screen and a camera follows the fight.
/// An art distance (e.g. reach) in world pixels. Rounds down, also below 0.
constexpr int artPx(const FighterArt& art, int v) {
    return (v * art.scale) >> 2;
}
inline constexpr int kWorldWidth = 384;
inline constexpr int kStageLeft = 24;
inline constexpr int kStageRight = kWorldWidth - 24;
inline constexpr int kMinDistance = 38;   ///< Feet never get closer than this.
inline constexpr int kMaxDistance = 180;  ///< ...nor further apart: both stay on screen.
inline constexpr int kGroundY = 182;      ///< Soles on the top screen.
inline constexpr int kMaxMeter = 100;     ///< Ultimate meter, filled by fighting.
inline constexpr int kSuperFlash = 45;    ///< Frames the fight pauses for an ultimate.
inline constexpr int kLungeSpeed = 5;     ///< Pixels per frame: a rush outruns every run.

/// Speeds are 1/256 pixel per frame.
inline constexpr int kSubpixelBits = 8;
struct GroundSpeed {
    int forward, back;
};
/// The walk and back clips are timed to these speeds (feet stay planted).
constexpr GroundSpeed groundSpeed(int walk) {
    if (walk < 0) return {768, 512};   // 3 and 2 pixels
    if (walk > 0) return {1152, 768};  // 4.5 and 3 pixels
    return {960, 640};                 // 3.75 and 2.5 pixels
}

struct Fighter {
    const FighterArt* art = nullptr;
    int costume = 0;
    int x = 0;     ///< Feet centre on the stage.
    int vx = 0;    ///< Voluntary momentum in 1/256 pixel per frame (+: right).
    int subX = 0;  ///< Part of a pixel not walked yet, with the sign of the movement.
    bool facingRight = true;
    Move move = Move::Idle;
    std::uint32_t moveTick = 0;
    int jumpTick = 0;  ///< Independent arc continues on an aerial strike or hit.
    int height() const;
    void advanceFrame();
    int health = kMaxHealth;
    bool attackDone = false;         ///< The current attack already hit or missed.
    int jumpBufferTicks = 0;         ///< A jump pressed slightly early...
    Move bufferedMove = Move::Idle;  ///< ...and an attack: both can wait at once.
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
    int shield = 0;                   ///< Frames the Fanes shield still turns attacks.
    int dazed = 0;                    ///< Frames left dazed (dancing, seeing stars).
    Special vanished = Special::None; ///< How it is hidden (cap or burrow).
    bool connected = false;           ///< The current attack hit: it can be cancelled.
    int combo = 0;                    ///< Hits taken in a row without recovering.
    bool knockedOut() const { return move == Move::Ko; }
    /// Frame of the current move's clip.
    const gfx::AnimFrame& frame() const;
    void start(Move m);
    void slide();  ///< Moves by the momentum.
    void halt();   ///< Drops the momentum.
};

/// Total duration of `clip` in ticks.
std::uint32_t clipLength(const gfx::AnimClip& clip);

enum class HitResult { None, Hit, Blocked, KnockOut };

/// A thrown icicle, snowball, arrow... or a hail cloud (`dir` 0) waiting to drop.
struct Shot {
    bool active = false;
    int x = 0;
    int dir = 1;
    int age = 0;
    Special kind = Special::None;
};
inline constexpr int kDropDelay = 40;  ///< Frames from the cloud to the hail.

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
    int effectX() const { return effectX_; }
    int effectDir() const { return effectDir_; }
    Special effect() const { return effect_; }

private:
    void control(int i, const Intent& in, Events& ev);
    bool startSpecial(int i, Special s, Events& ev);
    HitResult checkAttack(Fighter& attacker, Fighter& target);
    HitResult meets(const Fighter& a, const Fighter& t, const FighterMove& mv,
                    const SpecialSpec& sp) const;
    HitResult strike(int attacker, int damage, bool blocked, Events& ev);
    void moveShot(int i, Events& ev);
    /// Freeze, daze, knock back or throw the opponent of `i` after a special hit.
    void applyEffect(int i, Special sp, int dir);
    void resolveUltimate(Events& ev);
    Fighter f_[2];
    Shot shots_[2];
    int superTicks_ = 0;
    int superBy_ = -1;
    int effectTicks_ = 0;
    int effectX_ = 0;
    int effectDir_ = 1;
    Special effect_ = Special::None;
};

/// Draws `f` with its soles at `groundY` (frozen: in an ice block; under the
/// invisibility cap: only a flicker).
void drawFighter(gfx::Canvas& canvas, const Fighter& f, int groundY = kGroundY);
struct SpecialLook {
    gfx::Color main, edge;
};
SpecialLook specialLook(Special s);
/// Parts of the effects, with the ground at kGroundY (the brawl moves the origin).
void drawShot(gfx::Canvas& canvas, const Shot& shot, std::uint32_t tick);
void drawImpact(gfx::Canvas& canvas, Special ultimate, int ticksLeft, int x, int dir);
/// Draws the specials' effects: shots, lashes, ice, shields, the ultimates.
void drawEffects(gfx::Canvas& canvas, const Fight& fight, std::uint32_t frame);

}  // namespace raafn
