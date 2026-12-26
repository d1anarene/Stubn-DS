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
    Special,
    Super,
    ChooseFighter,
    Hits,
    SuperReady,
    Versus,
    Boss,
    NextRival,
    NoSettingsStorage,
    SettingsNotSaved,
    Attacks,
    Roster,
    Health,
    Power,
    Speed,
    Slow,
    Normal,
    Fast,
    Damage,
    FullMeter,
    Story,
    FightNow,
    Ending,
    Title,
    Garden,
    Arcades,
    Parlour,
    Pass,
    Glacier,
    Schlern,
    Roses,
    Tracks,
    Ember,
    Bell,
    Ice,
    Beast,
    Local,
    Host,
    Join,
    Waiting,
    Searching,
    Connecting,
    Disconnected,
    OutOfSync,
    Ready,
    LinkPause,
    LocalHelp,

    BrawlMode,
    ArenaRosengarten,  ///< The arenas in the order of `arena()`.
    ArenaCableCar,
    ArenaReschen,
    Rivals,
    Fight,
    LeapHint,
    BrawlWon,
    BrawlLost,
    Count,
};

std::string_view tr(Language lang, Text text);

enum class Special : unsigned char;
/// Name of a special move or ultimate.
std::string_view specialName(Language lang, Special s);

std::string_view specialDescription(Language lang, Special s);
std::string_view fighterBio(Language lang, int index);

/// Display name of a fighter by asset id ("oetzi"); the id if unknown.
std::string_view fighterName(Language lang, std::string_view id);

}  // namespace raafn
