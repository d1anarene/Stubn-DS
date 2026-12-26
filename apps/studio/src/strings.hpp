#pragma once

#include <string_view>

namespace studio {

/// UI languages, as in the other apps.
enum class Language { German, Italian, English, SouthTyrolean, Count };

enum class Text {
    TabBeat,
    TabSong,
    TabSample,
    TabVocal,
    TabSetup,
    Play,
    Stop,
    Clear,
    Record,
    Note,
    Listen,
    VocalOn,
    VocalOff,
    NewSong,
    DemoSong,
    LanguageName,
    HintBeat1,
    HintBeat2,
    HintBeat3,
    HintSong1,
    HintSong2,
    HintSong3,
    HintSample1,
    HintSample2,
    HintVocal1,
    HintVocal2,
    HintSetup,
    SampleEmpty,
    SampleQuiet,
    SampleReady,
    GetReady,
    Recording,
    CountIn,
    VocalEmpty,
    VocalReady,
    Headphones,
    NoCard,
    CardError,
    NoMic,
    Offset,
    Console,
    SoundLoad,
    CardSlowest,
    Dropouts,
    Bar,
    CopyPattern,
    PastePattern,
    ReallyReplace,
    Count,
};

std::string_view tr(Language lang, Text text);
/// Short track name; the same in every language.
std::string_view trackName(int track);
/// "C4", "F#2"
std::string_view noteName(int semitone);

}  // namespace studio
