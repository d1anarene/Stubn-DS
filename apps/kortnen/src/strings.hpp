#pragma once

#include <string_view>

namespace kortnen {

/// UI languages. Südtirolerisch is the optional South Tyrolean dialect.
enum class Language { German, Italian, English, SouthTyrolean, Count };

enum class Text {
    Tagline,
    PlayWattn,
    LanguageLabel,
    LanguageName,
    About,
    Back,
    HintMove,
    HintConfirm,
    WattnTitle,
    WattnBody,
    AboutTitle,
    AboutBody,
    Count
};

std::string_view tr(Language lang, Text text);

Language nextLanguage(Language lang);

}  // namespace kortnen
