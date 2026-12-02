#pragma once

#include <string_view>

#include "cards/card.hpp"

namespace kortnen {

/// UI languages. Südtirolerisch is the optional South Tyrolean dialect.
enum class Language { German, Italian, English, SouthTyrolean, Count };

enum class Text {
    Tagline,
    PlayWattn,
    LearnWattn,
    LanguageLabel,
    LanguageName,
    About,
    Back,
    HintMove,
    HintConfirm,
    AboutTitle,
    AboutBody,
    // Wattn table
    You,
    TeamUs,
    TeamThem,
    Schlag,
    Trump,
    PlayingFor,
    ChooseSchlag,
    ChooseTrump,
    PlayACard,
    IsThinking,
    OpponentsRaise,
    Raise,
    Accept,
    Fold,
    SaysRaise,
    SaysAccept,
    SaysFold,
    HandWon,
    HandLost,
    Points,
    MatchWon,
    MatchLost,
    Continue,
    ToMenu,
    Paused,
    Resume,
    // Multiplayer
    Multiplayer,
    HostGame,
    JoinGame,
    ModePartners,
    ModeOpponents,
    ModeFour,
    StartMatch,
    Cancel,
    Searching,
    Connecting,
    WaitingForPlayers,
    WaitingForHost,
    ConnectionLost,
    ConnectFailed,
    NoWireless,
    Player,
    Cpu,
    SeatFree,
    MultiplayerIntro,
    RankingTitle,
    Guater,
    Rechter,
    Blinde,
    ThenTrumps,
    ThenLedSuit,
    RankingGeneral,
    SettingsTitle,
    PlayTo,
    TrumpRule,
    ObligationAll,
    ObligationAnnouncers,
    ObligationNone,
    LimitLabel,
    LimitVier,
    LimitNoRaise,
    WeliLabel,
    WeliSchell,
    WeliTrump,
    HelpLimit,
    HelpWeli,
    Yes,
    No,
    HelpTarget,
    HelpTrumpRule,
    HelpGuater,
    Matches,
    Won,
    Count
};

std::string_view tr(Language lang, Text text);
std::string_view rankName(Language lang, cards::Rank rank);
std::string_view suitName(Language lang, cards::Suit suit);

Language nextLanguage(Language lang);

}  // namespace kortnen
