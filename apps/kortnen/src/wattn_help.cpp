#include "wattn_help.hpp"

namespace kortnen {

using namespace wattn;

std::string cardName(Language lang, cards::Card card) {
    return format(help(lang, Help::CardName), suitName(lang, card.suit), rankName(lang, card.rank));
}

std::string adviceText(Language lang, const Advice& a) {
    auto rank = [&] { return std::string(rankName(lang, a.action.rank)); };
    auto suit = [&] { return std::string(suitName(lang, a.action.suit)); };
    auto card = [&] { return cardName(lang, a.action.card); };
    switch (a.reason) {
        case Reason::SchlagWeli: return std::string(help(lang, Help::SchlagWeli));
        case Reason::SchlagWeliRechter: return std::string(help(lang, Help::SchlagWeliRechter));
        case Reason::AskBetter: return std::string(help(lang, Help::AskBetter));
        case Reason::AskSwap: return std::string(help(lang, Help::AskSwap));
        case Reason::RequestAgree: return std::string(help(lang, Help::RequestAgree));
        case Reason::RequestRefuse: return std::string(help(lang, Help::RequestRefuse));
        case Reason::SchlagPair: return format(help(lang, Help::SchlagPair), rank(), std::to_string(a.count));
        case Reason::SchlagHigh: return format(help(lang, Help::SchlagHigh), rank());
        case Reason::TrumpRechter: return format(help(lang, Help::TrumpRechter), suit());
        case Reason::TrumpGuater: return format(help(lang, Help::TrumpGuater), suit());
        case Reason::TrumpLength: return format(help(lang, Help::TrumpLength), suit());
        case Reason::LeadSureWinner: return format(help(lang, Help::LeadSureWinner), card());
        case Reason::LeadLow: return format(help(lang, Help::LeadLow), card());
        case Reason::PartnerWinning: return format(help(lang, Help::PartnerWinning), card());
        case Reason::BeatCheapest: return format(help(lang, Help::BeatCheapest), card());
        case Reason::CannotBeat: return format(help(lang, Help::CannotBeat), card());
        case Reason::MustAnswerTrump: return format(help(lang, Help::MustAnswerTrump), card());
        case Reason::RaiseSafe: return format(help(lang, Help::RaiseSafe), std::to_string(a.count));
        case Reason::AcceptStrong: return std::string(help(lang, Help::AcceptStrong));
        case Reason::AcceptChance: return std::string(help(lang, Help::AcceptChance));
        case Reason::FoldWeak: return std::string(help(lang, Help::FoldWeak));
        case Reason::RaiseNotNow: return {};
        case Reason::BlindGuess: return std::string(help(lang, Help::BlindGuess));
    }
    return {};
}

std::string trickText(Language lang, const TrickExplanation& e, std::string_view winner) {
    Help h = Help::TrickLed;
    switch (e.role) {
        case CardRole::Guater: h = Help::TrickGuater; break;
        case CardRole::Rechter: h = Help::TrickRechter; break;
        case CardRole::Blind: h = e.firstOfEqualBlinde ? Help::TrickFirstBlind : Help::TrickBlind; break;
        case CardRole::Trump: h = Help::TrickTrump; break;
        case CardRole::Plain: h = Help::TrickLed; break;
    }
    return format(help(lang, h), winner);
}

std::string roleText(Language lang, CardRole role, bool guaterExists) {
    switch (role) {
        case CardRole::Guater: return std::string(help(lang, Help::RoleGuater));
        case CardRole::Rechter: return std::string(help(lang, guaterExists ? Help::RoleRechter : Help::RoleRechterTop));
        case CardRole::Blind: return std::string(help(lang, Help::RoleBlind));
        case CardRole::Trump: return std::string(help(lang, Help::RoleTrump));
        case CardRole::Plain: return std::string(help(lang, Help::RolePlain));
    }
    return {};
}

std::string phaseText(Language lang, const Game& g, int me, const SeatNamer& name) {
    const int seat = g.currentSeat();
    const bool mine = seat == me;
    switch (g.phase()) {
        case Phase::AnnounceSchlag:
            return mine ? std::string(help(lang, Help::PhaseSchlagYou)) : format(help(lang, Help::PhaseSchlagOther), name(seat));
        case Phase::AnnounceTrump:
            return mine ? std::string(help(lang, Help::PhaseTrumpYou)) : format(help(lang, Help::PhaseTrumpOther), name(seat));
        case Phase::Play:
            return mine ? std::string(help(lang, Help::PhasePlayYou)) : format(help(lang, Help::PhasePlayOther), name(seat));
        case Phase::RaisePending:
            if (!mine) return format(help(lang, Help::PhaseRaiseOther), name(seat));
            if (g.vierDecision()) return format(help(lang, Help::PhaseVierYou), std::to_string(g.rules().vierFoldPoints));
            return format(help(lang, Help::PhaseRaiseYou), std::to_string(g.handValue() + 1), std::to_string(g.handValue()));
        case Phase::RequestPending:
            if (!mine) return format(help(lang, Help::PhaseRequestOther), name(seat));
            if (g.request() == Request::Better) return format(help(lang, Help::PhaseRequestBetter), name(g.requester()));
            return format(help(lang, Help::PhaseRequestSwap), name(g.requester()),
                          tr(lang, me == g.schlagSeat() ? Text::Trump : Text::Schlag));
        default:
            return {};
    }
}

std::optional<Advice> currentAdvice(const Game& g, int me) {
    if (g.currentSeat() != me) return std::nullopt;
    const PlayerView v = g.view(me);
    switch (g.phase()) {
        case Phase::AnnounceSchlag:
        case Phase::AnnounceTrump:
            if (auto ask = adviseRequest(v)) return ask;
            return g.phase() == Phase::AnnounceSchlag ? adviseSchlag(v) : adviseTrump(v);
        case Phase::RequestPending: return adviseRequestAnswer(v);
        case Phase::RaisePending: return adviseAnswer(v);
        case Phase::Play: {
            Advice r = adviseRaise(v);
            if (r.action.kind == Action::Kind::Raise) return r;
            return advisePlay(v);
        }
        default: return std::nullopt;
    }
}

}  // namespace kortnen
