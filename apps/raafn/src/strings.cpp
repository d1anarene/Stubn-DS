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
    {"König Laurin", "Re Laurino", "King Laurin", "Kinig Laurin"},
    {"Duell", "Duello", "Duel", "Duell"},
    {"Sprung", "Salto", "Jump", "Hupfn"},
    {"Hocke", "Accovacciati", "Crouch", "Duckn"},
    {"Tiefschlag", "Pugno basso", "Low punch", "Tiaf schlagn"},
    {"Lowkick", "Calcio basso", "Low kick", "Tiaf tretn"},
    {"Rundensieg", "Round vinto", "Round won", "Runde gwunnen"},
    {"Runde verloren", "Round perso", "Round lost", "Runde verlorn"},
    {"Unentschieden", "Pareggio", "Draw", "Gleichstand"},
    {"Duell gewonnen", "Duello vinto", "Duel won", "Duell gwunnen"},
    {"Duell verloren", "Duello perso", "Duel lost", "Duell verlorn"},
    {"Nächste Runde", "Prossimo round", "Next round", "Negschte Runde"},
    {"Revanche", "Rivincita", "Rematch", "Revanche"},
    {"Zwei Rundensiege", "Vinci due round", "First to two", "Zwoa Rundnsiege"},
    {"Musik", "Musica", "Music", "Musig"},
    {"Geräusche", "Effetti sonori", "Sound effects", "Gereisch"},
    {"an", "sì", "on", "un"},
    {"aus", "no", "off", "aus"},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kStrings[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view fighterName(Language lang, std::string_view id) {
    if (id == "oetzi") return tr(lang, Text::FighterOetzi);
    if (id == "laurin") return tr(lang, Text::FighterLaurin);
    return id;
}

}  // namespace raafn
