#include "strings.hpp"

#include <array>

namespace kortnen {

namespace {

constexpr int kLanguages = static_cast<int>(Language::Count);
constexpr int kTexts = static_cast<int>(Text::Count);

// Rows follow the order of `Text`; columns the order of `Language`:
// German, Italian, English, South Tyrolean dialect.
constexpr std::array<std::array<std::string_view, kLanguages>, kTexts> kStrings{{
    {"Traditionelle Kartenspiele\naus Südtirol", "Giochi di carte tradizionali\ndell'Alto Adige",
     "Traditional card games\nfrom South Tyrol", "Olte Kortnspiel\nfa Südtirol"},
    {"Wattn spielen", "Gioca a Watten", "Play Wattn", "Wattn"},
    {"Sprache", "Lingua", "Language", "Sproch"},
    {"Deutsch", "Italiano", "English", "Südtirolerisch"},
    {"Info", "Info", "About", "Info"},
    {"Zurück", "Indietro", "Back", "Zrugg"},
    {"Wählen", "Scegli", "Move", "Aussuachn"},
    {"OK", "OK", "OK", "OK"},
    {"Wattn", "Watten", "Wattn", "Wattn"},
    {"Die Spielregeln werden gerade\nprogrammiert. Bald geht's los!",
     "Le regole sono in fase di\nprogrammazione. A presto!",
     "The rules are being\nprogrammed. Coming soon!",
     "Die Regl wearn grod\nprogrammiert. Bold geats lous!"},
    {"Über Kortnen DS", "Informazioni", "About Kortnen DS", "Über Kortnen DS"},
    {"Ein Open-Source-Projekt von\nStubn DS für den Nintendo DS.\n\nKein offizielles Nintendo-Produkt.",
     "Un progetto open source di\nStubn DS per Nintendo DS.\n\nNon è un prodotto ufficiale Nintendo.",
     "An open-source project by\nStubn DS for the Nintendo DS.\n\nNot an official Nintendo product.",
     "An Open-Source-Projekt fa\nStubn DS fir in Nintendo DS.\n\nKoan offizielles Nintendo-Produkt."},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kStrings[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

Language nextLanguage(Language lang) {
    return static_cast<Language>((static_cast<int>(lang) + 1) % kLanguages);
}

}  // namespace kortnen
