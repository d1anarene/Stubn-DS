#include "table_guide.hpp"

namespace kortnen {

using namespace wattn;
using stubn::ui::CoachMessage;
using stubn::ui::Highlight;

namespace {

enum TipKey : std::uint16_t { kTable = 1, kDealer, kSchlag, kTrump, kPlay, kTrick, kRaise, kVier, kScore, kCut, kAsk };

CoachMessage tip(Language lang, std::string body, std::optional<Highlight> h = std::nullopt) {
    return {std::string(help(lang, Help::TipTitle)), std::move(body), h};
}

}  // namespace

void Assistant::onHandShown(const Env& env) {
    const Game& g = env.game;
    const int me = env.me;
    const std::string partner = env.name((me + 2) % kSeats);
    const std::string others = env.name((me + 1) % kSeats) + " & " + env.name((me + 3) % kSeats);
    env.coach.sayOnce(kTable, tip(env.lang, format(help(env.lang, Help::TipTable), partner, others),
                                  Highlight{true, env.plaque((me + 2) % kSeats)}));
    env.coach.sayOnce(kDealer, tip(env.lang, std::string(help(env.lang, Help::TipDealer)),
                                   Highlight{true, env.plaque(g.dealer())}));
    if (me == g.cutter() && !g.knownOut(me).empty()) {
        // Shown every hand: it's specific information, not a concept.
        env.coach.say(tip(env.lang, format(help(env.lang, Help::TipCut), cardName(env.lang, g.knownOut(me)[0]))));
    }
}

void Assistant::onEntryShown(const Env& env, const LogEntry& e) {
    if (e.seat == LogEntry::kNextHand) return;
    if (e.action.kind == Action::Kind::Raise) {
        env.coach.sayOnce(kRaise, tip(env.lang, std::string(help(env.lang, Help::TipRaise))));
    }
}

void Assistant::onHumanTurn(const Env& env) {
    const Game& g = env.game;
    const bool mayAsk = g.canAsk(env.me, Request::Better) && g.canAsk(env.me, Request::Swap);
    switch (g.phase()) {
        case Phase::AnnounceSchlag:
            env.coach.sayOnce(kSchlag, tip(env.lang, std::string(help(env.lang, Help::TipSchlag))));
            if (mayAsk) env.coach.sayOnce(kAsk, tip(env.lang, std::string(help(env.lang, Help::TipAsk))));
            break;
        case Phase::AnnounceTrump:
            env.coach.sayOnce(kTrump, tip(env.lang, std::string(help(env.lang, Help::TipTrump))));
            if (mayAsk) env.coach.sayOnce(kAsk, tip(env.lang, std::string(help(env.lang, Help::TipAsk))));
            break;
        case Phase::Play:
            env.coach.sayOnce(kPlay, tip(env.lang, std::string(help(env.lang, Help::TipPlay))));
            break;
        case Phase::RaisePending:
            if (g.vierDecision()) env.coach.sayOnce(kVier, tip(env.lang, std::string(help(env.lang, Help::TipVier))));
            else env.coach.sayOnce(kRaise, tip(env.lang, std::string(help(env.lang, Help::TipRaise))));
            break;
        default:
            break;
    }
}

void Assistant::onTrickShown(const Env& env, const TrickExplanation&) {
    env.coach.sayOnce(kTrick, tip(env.lang, std::string(help(env.lang, Help::TipTrick))));
}

void Assistant::onResultShown(const Env& env) {
    env.coach.sayOnce(kScore, tip(env.lang, format(help(env.lang, Help::TipScore),
                                                   std::to_string(env.game.rules().targetScore))));
}

}  // namespace kortnen
