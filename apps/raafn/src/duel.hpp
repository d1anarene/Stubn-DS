#pragma once

#include "fight.hpp"

namespace raafn {

// Two round wins take the match. Equal health at the bell replays the round.
struct Duel {
    static constexpr int kRoundTicks = 45 * 60;
    int remaining = kRoundTicks;
    int wins[2]{};
    bool roundOver = false;
    int winner = -1;

    bool complete() const { return wins[0] == 2 || wins[1] == 2; }
    void nextRound();
    void judge(int health0, int health1);
    Intent opponent(const Fight& fight);

private:
    int thinkIn_ = 10;
    unsigned choice_ = 0;
    bool reeling_ = false;
    Intent held_{};
};

}  // namespace raafn
