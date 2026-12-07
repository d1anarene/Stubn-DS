#pragma once

#include <string_view>

namespace raafn {

/// UI languages, as in Kortnen DS. Südtirolerisch is the dialect.
enum class Language { German, Italian, English, SouthTyrolean, Count };

enum class Text {
    Tagline,
    Training,
    LanguageLabel,
    LanguageName,
    Select,
    Back,
    Move,
    Punch,
    Kick,
    Block,
    KnockOut,
    Sparring,
    FighterOetzi,
    FighterLaurin,
    DuelMode,
    Jump,
    Crouch,
    LowPunch,
    LowKick,
    WonRound,
    LostRound,
    DrawRound,
    Victory,
    Defeat,
    Continue,
    Rematch,
    FirstToTwo,
    Music,
    Sound,
    On,
    Off,
    Count,
};

std::string_view tr(Language lang, Text text);

/// Display name of a fighter by asset id ("oetzi"); the id if unknown.
std::string_view fighterName(Language lang, std::string_view id);

}  // namespace raafn
