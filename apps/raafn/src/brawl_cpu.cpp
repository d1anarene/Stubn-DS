#include "brawl.hpp"

namespace raafn {
namespace {
int absInt(int v) { return v < 0 ? -v : v; }
}  // namespace

unsigned BrawlCpu::roll(unsigned mask) {
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return (random_ >> 8) & mask;
}

BrawlInput BrawlCpu::play(const Brawl& brawl, int i) {
    const Brawler& me = brawl.brawler(i);
    BrawlInput in = held_;
    in.jump = in.punch = in.kick = in.special = in.ultimate = in.up = false;
    if (!me.present()) return held_ = {};
    const int x = me.px(), y = me.py();

    // Over the abyss: back to solid ground, whatever else is going on.
    if (me.airborne() && brawl.groundBelow(x, y - 4) < 0) {
        const int heading = x + (me.vx >> 3);  // where the flight is going
        int home = 0, best = 1 << 20;
        for (int p = 0; p < brawl.platformCount(); ++p) {
            const Platform& q = brawl.platform(p);
            const int d = absInt(q.x + q.w / 2 - heading);
            if (q.depth > 0 && d < best) best = d, home = p;
        }
        const Platform& q = brawl.platform(home);
        in = {};
        in.right = x < q.x + 10;
        in.left = x > q.x + q.w - 10;
        if (me.vy > 200 && y > q.y - 30) {
            if (me.airJump) {
                in.jump = roll(3) == 0;  // not to the frame
            } else if (!me.leapt && y > q.y + 10) {
                in.special = in.up = roll(3) == 0;
            }
        }
        held_ = in;
        thinkIn_ = 4;
        return in;
    }
    if (--thinkIn_ > 0) return in;
    thinkIn_ = 10 + static_cast<int>(roll(7));
    in = {};
    const int target = brawl.nearest(i);
    if (target < 0) return held_ = in;
    const Brawler& t = brawl.brawler(target);
    const int dx = t.px() - x, dy = t.py() - y;
    const int far = absInt(dx);
    const bool right = dx > 0;
    const unsigned r = roll(15);
    const bool level = absInt(dy) < 26;
    auto toward = [&] { (right ? in.right : in.left) = true; };

    const Special first = moveset(*me.art).special;
    const SpecialKind kind = specialSpec(first).kind;
    const bool ranged = kind == SpecialKind::Projectile || kind == SpecialKind::Drop;
    if (me.meter >= kMaxMeter && far < 100 && absInt(dy) < 70 && r < 8) {
        toward();
        in.ultimate = true;
    } else if (t.safe > 30) {  // just back: keep away from it
        if (far < 60) (right ? in.left : in.right) = true;
    } else if (level && far < 32) {
        if (isAttack(t.move) && !me.airborne() && r < 6) {
            in.block = true;
        } else if (r == 0) {  // step back
            (right ? in.left : in.right) = true;
        } else {
            if (me.facingRight != right || me.airborne()) toward();
            if (t.dazed > 0 || t.frozen > 0) in.kick = true;  // a free hit: the strong one
            else if (r < 6) in.punch = true;
            else if (r < 11) in.kick = true;
            else if (r < 14) in.down = in.kick = true;
            else in.special = true;
        }
    } else if (level && far < 150 && (ranged ? far > 50 : far < 50) && r < 4 && me.cooldown == 0) {
        toward();
        in.special = true;
    } else if (dy < -26 && far < 60) {  // above: jump after it
        if (far > 12) toward();
        in.jump = r < 11;
        if (me.airborne() && dy > -50) in.kick = r < 8;
    } else if (dy > 26 && far < 50) {  // below: down through the platform
        if (!me.airborne() && brawl.platform(me.ground).depth == 0) in.down = true;
        else toward();
    } else {
        toward();
        if (!me.airborne() && r == 15) in.jump = true;
    }
    // Look before running over an edge.
    if (!me.airborne() && (in.left || in.right)) {
        const int ahead = x + (in.right ? 22 : -22);
        if (brawl.groundBelow(ahead, y - 4) < 0) {
            const bool across = brawl.groundBelow(t.px(), t.py() - 4) >= 0 && far > 40;
            if (across && r < 12) in.jump = true;  // to the other shore
            else in.left = in.right = false;
        }
    }
    held_ = in;
    return in;
}

}  // namespace raafn
