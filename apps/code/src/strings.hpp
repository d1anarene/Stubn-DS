#pragma once

#include <string_view>

#include "script.hpp"

namespace scode {

/// UI languages, as in the games. Südtirolerisch is the dialect.
enum class Language { German, Italian, English, SouthTyrolean, Count };

enum class Text {
    Run,
    Stop,
    Back,
    Again,
    Menu,
    New,
    Undo,
    LanguageLabel,
    LanguageName,
    Running,
    Finished,
    Stopped,
    ErrorInLine,
    HintKey,
    HintDelete,
    HintLine,
    HintCursor,
    Reference,
    ExampleHello,
    ExampleTable,
    ExampleColors,
    ExampleMountains,
    ExampleStars,
    ExampleSteer,
    HelloGreeting,
    SteerHint,
    KeyHelp,
    Help,
    TryIt,
    Count,
};

std::string_view tr(Language lang, Text text);
std::string_view problemText(Language lang, Problem p);

}  // namespace scode
