#include "strings.hpp"

#include <array>

namespace raafn {

namespace {

constexpr int kLanguages = static_cast<int>(Language::Count);
using Row = std::array<std::string_view, kLanguages>;

// German, Italian, English, South Tyrolean.
constexpr std::array<Row, static_cast<int>(Text::Count)> kStrings{{
    {"Südtiroler Sagen raufen", "Leggende altoatesine in lotta", "South Tyrolean legends brawl",
     "Südtiroler Sogn raafn"},
    {"Trainingsraum", "Allenamento", "Training room", "Trainingsraum"},
    {"Sprache", "Lingua", "Language", "Sproch"},
    {"Deutsch", "Italiano", "English", "Südtirolerisch"},
    {"Auswählen", "Scegli", "Select", "Auswähln"},
    {"Zurück", "Indietro", "Back", "Zrugg"},
    {"Gehen", "Muoviti", "Move", "Gian"},
    {"Schlag", "Pugno", "Punch", "Watschn"},
    {"Tritt", "Calcio", "Kick", "Tritt"},
    {"Block", "Parata", "Block", "Deckn"},
    {"K.O.!", "K.O.!", "K.O.!", "K.O.!"},
    {"Übungspartner", "Sparring", "Sparring partner", "Iebungspartner"},
    {"Ötzi", "Ötzi", "Ötzi", "Ötzi"},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kStrings[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view fighterName(Language lang, std::string_view id) {
    if (id == "oetzi") return tr(lang, Text::FighterOetzi);
    return id;
}

}  // namespace raafn
