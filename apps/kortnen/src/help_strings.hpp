#pragma once

// Sentences for the beginner assistance and the tutorial, in all four
// languages. `{1}`, `{2}` are placeholders filled in by format().

#include <string>
#include <string_view>

#include "strings.hpp"

namespace kortnen {

enum class Help {
    CardName,  // {1} suit, {2} rank
    // Phases
    PhaseSchlagYou,
    PhaseSchlagOther,
    PhaseTrumpYou,
    PhaseTrumpOther,
    PhasePlayYou,
    PhasePlayOther,
    PhaseRaiseYou,
    PhaseVierYou,
    PhaseRaiseOther,
    // Advice
    SchlagWeli,
    SchlagPair,
    SchlagHigh,
    TrumpRechter,
    TrumpGuater,
    TrumpLength,
    LeadSureWinner,
    LeadLow,
    PartnerWinning,
    BeatCheapest,
    CannotBeat,
    MustAnswerTrump,
    RaiseSafe,
    RaiseRisk,
    AcceptStrong,
    AcceptChance,
    FoldWeak,
    // Tricks
    TrickGuater,
    TrickRechter,
    TrickBlind,
    TrickFirstBlind,
    TrickTrump,
    TrickLed,
    // Card roles (inspecting a card)
    RoleGuater,
    RoleRechter,
    RoleRechterTop,
    RoleBlind,
    RoleTrump,
    RolePlain,
    NotAllowed,
    TapAgain,
    // Contextual tips
    TipTitle,
    TipTable,
    TipDealer,
    TipSchlag,
    TipTrump,
    TipPlay,
    TipTrick,
    TipRaise,
    TipVier,
    TipScore,
    TipCut,
    HelpTitle,
    TipPrefix,
    HelpOn,
    HelpOff,
    Concede,
    BlindGuess,
    TrickUnknown,
    AnnouncedHidden,
    // Requests between the announcers
    PhaseRequestBetter,
    PhaseRequestSwap,
    PhaseRequestOther,
    AskBetter,
    AskSwap,
    RequestAgree,
    RequestRefuse,
    SchlagWeliRechter,
    TipAsk,
    Count
};

std::string_view help(Language lang, Help h);

/// Replaces {1} and {2} in `text`.
std::string format(std::string_view text, std::string_view a = {}, std::string_view b = {});

}  // namespace kortnen
