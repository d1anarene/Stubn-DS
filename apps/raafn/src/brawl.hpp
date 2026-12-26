#pragma once

// Summit brawl: up to four legends on floating platforms. Hits add up in
// percent and send their target flying ever further; whoever leaves the arena
// loses a life. Uses the duel's poses and specials, but rules of its own.
// Deterministic, one update per display frame, 1/256-pixel fixed point.

#include <cstdint>

#include "fight.hpp"

namespace raafn {

inline constexpr int kMaxBrawlers = 4;
inline constexpr int kArenaCount = 3;
inline constexpr int kMaxPlatforms = 5;

inline constexpr int kBrawlWidth = 512;  ///< What the camera can show.
/// Beyond these lines a life is lost.
inline constexpr int kBlastLeft = -60, kBlastRight = kBrawlWidth + 60;
inline constexpr int kBlastTop = -30, kBlastBottom = 400;

inline constexpr int kLives = 3;
inline constexpr int kBrawlTicks = 3 * 60 * 60;
inline constexpr int kMaxPercent = 999;
inline constexpr int kMaxGuard = 150;    ///< Frames a fresh guard can be held.
inline constexpr int kRespawnTicks = 60;  ///< Away after a fall.
inline constexpr int kSafeTicks = 120;    ///< Untouchable after coming back.

/// Legends are drawn at half their size in the duel.
constexpr int brawlPx(const FighterArt& art, int v) {
    return (v * art.scale) >> 3;
}

struct Platform {
    int x, y, w;  ///< Left end, top and width.
    int depth;    ///< Solid ground this deep; 0: jump up through it, drop down with "crouch".
};

struct Arena {
    Platform platforms[kMaxPlatforms];
    int count;
    int gondola;                 ///< Platform that travels along the cable (-1: none).
    int spawnX[kMaxBrawlers];
};
const Arena& arena(int i);
/// The cable car's way: from `kCableLeft` up to `kCableRight` and back.
inline constexpr int kCableLeft = 24, kCableRight = 424;
constexpr int cableY(int x) { return 212 - ((x - kCableLeft) >> 3); }

struct BrawlInput {
    bool left = false, right = false, down = false;
    bool up = false;  ///< Held: "special" becomes the rescue leap.
    bool block = false;
    // Pressed this frame:
    bool jump = false, punch = false, kick = false, special = false, ultimate = false;
    /// With a direction: already running that way (see Intent::running).
    bool running = false;
};

struct Brawler {
    const FighterArt* art = nullptr;
    int costume = 0;
    int x = 0, y = 0;    ///< Feet, 1/256 pixel; y grows downward.
    int vx = 0, vy = 0;  ///< 1/256 pixel per frame.
    /// Rounded, so left and right are alike.
    int px() const { return (x + 128) >> kSubpixelBits; }
    int py() const { return y >> kSubpixelBits; }

    bool facingRight = true;
    Move move = Move::Idle;
    std::uint32_t moveTick = 0;
    int ground = -1;         ///< Platform under the feet; -1: in the air.
    bool airJump = true;     ///< The second jump is left.
    bool leapt = false;      ///< Rescue leap used: only steering until the landing.
    int dropTicks = 0;       ///< Falling through soft platforms.
    int downTicks = 0;       ///< How long "crouch" has been held.
    int lag = 0;             ///< Frames without control (climbing a ledge).

    int percent = 0;
    int lives = kLives;
    int meter = 0;
    int guard = kMaxGuard;
    int stun = 0;    ///< Flying or reeling after a hit.
    int frozen = 0;
    int dazed = 0;
    int hidden = 0;
    Special vanished = Special::None;
    int shield = 0;
    int cooldown = 0;
    int lunge = 0;
    int safe = 0;     ///< Cannot be hit.
    int respawn = 0;  ///< Frames until coming back.

    Special special = Special::None;
    bool attackDone = false;
    std::uint8_t hitMask = 0;  ///< Who the current attack already struck.

    int jumpWait = 0;  ///< Presses wait a few frames, like in the duel.
    int moveWait = 0;
    Move waiting = Move::Idle;
    int specialWait = 0;
    Special waitingSpecial = Special::None;
    bool waitingLeap = false;

    bool out() const { return lives == 0; }
    bool present() const { return lives > 0 && respawn == 0; }
    bool airborne() const { return ground < 0; }
    bool guarding() const { return move == Move::Block && special == Special::None; }
    int bodyHeight() const;
    const gfx::AnimFrame& frame() const;
    void start(Move m);
};

struct BrawlShot {
    bool active = false;
    int x = 0, y = 0;  ///< Pixels; `y` is the height of the shot itself (cloud: the ground below).
    int dir = 1;       ///< 0: a hail cloud.
    int age = 0;
    Special kind = Special::None;
};

class Brawl {
public:
    /// `count` legends (2 to 4) in the given arena.
    Brawl(int arena, const FighterArt* const* arts, int count);

    struct Events {
        HitResult to[kMaxBrawlers]{};
        Special landed[kMaxBrawlers]{};
        Special started[kMaxBrawlers]{};
        bool fell[kMaxBrawlers]{};
        bool leapt[kMaxBrawlers]{};
    };
    Events update(const BrawlInput (&in)[kMaxBrawlers]);

    int count() const { return count_; }
    const Brawler& brawler(int i) const { return b_[i]; }
    Brawler& brawler(int i) { return b_[i]; }
    const BrawlShot& shot(int i) const { return shots_[i]; }
    int arenaIndex() const { return arena_; }
    int platformCount() const { return raafn::arena(arena_).count; }
    const Platform& platform(int i) const { return platforms_[i]; }
    /// Highest platform top at or below `y` over column `x`; -1: only the abyss.
    int groundBelow(int x, int y) const;
    /// The closest opponent of `i` still in the fight; -1: none.
    int nearest(int i) const;

    int remaining() const { return remaining_; }
    bool over() const { return over_; }
    int winner() const { return winner_; }  ///< -1: a draw.

    int superFlash() const { return superTicks_; }
    int superBy() const { return superBy_; }
    int effectTicks() const { return effectTicks_; }
    int effectX() const { return effectX_; }
    int effectY() const { return effectY_; }
    int effectDir() const { return effectDir_; }
    Special effect() const { return effect_; }

private:
    void buffer(Brawler& b, const BrawlInput& in);
    void moveGondola();
    void control(int i, const BrawlInput& in, Events& ev);
    bool startSpecial(int i, Special s, Events& ev);
    void travel(Brawler& b, const BrawlInput& in);
    void land(Brawler& b, int platform);
    bool meets(const Brawler& a, const Brawler& t) const;
    void strike(int i, int target, Special by, Move pose, int dir, Events& ev);
    void moveShot(int i, Events& ev);
    void resolveUltimate(Events& ev);
    void judge(Events& ev);

    int arena_;
    int count_;
    Platform platforms_[kMaxPlatforms];
    int gondolaX_ = 0;  ///< 1/256 pixel.
    int gondolaDir_ = 1;
    Brawler b_[kMaxBrawlers];
    BrawlShot shots_[kMaxBrawlers];
    int remaining_ = kBrawlTicks;
    int pause_ = 0;  ///< A strong hit holds everything for a moment.
    bool over_ = false;
    int winner_ = -1;
    int superTicks_ = 0, superBy_ = -1;
    int effectTicks_ = 0, effectX_ = 0, effectY_ = 0, effectDir_ = 1;
    Special effect_ = Special::None;
};

/// CPU players. They see what is on the screen and look again every few frames.
class BrawlCpu {
public:
    explicit BrawlCpu(std::uint32_t seed = 1) : random_(seed | 1u) {}
    BrawlInput play(const Brawl& brawl, int i);

private:
    unsigned roll(unsigned mask);
    std::uint32_t random_;
    int thinkIn_ = 30;
    BrawlInput held_{};
};

/// The arena's far view, for a buffer kWorldWidth wide.
void drawArenaBackdrop(gfx::Canvas& canvas, int arena);
/// Platforms, legends and effects in world coordinates (set the canvas origin).
void drawBrawl(gfx::Canvas& canvas, const Brawl& brawl, std::uint32_t tick);
gfx::Color brawlerColor(int i);

}  // namespace raafn
