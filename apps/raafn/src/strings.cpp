#include "strings.hpp"

#include "fight.hpp"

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
    {"Spezial", "Speciale", "Special", "Spezial"},
    {"Super", "Super", "Super", "Super"},
    {"Wähle deinen Kämpfer", "Scegli il lottatore", "Choose your fighter", "Wähl an Raafer"},
    {"Treffer", "colpi", "hits", "Treffer"},
    {"Super bereit!", "Super pronta!", "Super ready!", "Super bereit!"},
    {"Eiszapfen", "Ghiacciolo", "Icicle", "Eiszopfn"},
    {"Eispickel", "Piccozza", "Ice axe", "Eispickl"},
    {"Seidenfaden", "Filo di seta", "Silk thread", "Seidnfodn"},
    {"Tarnkappe", "Cappello magico", "Magic cap", "Tornkappe"},
    {"Gletscherzorn", "Ira del ghiacciaio", "Glacier's wrath", "Fernerzorn"},
    {"Alpenglühen", "Enrosadira", "Alpenglow", "Olpnglian"},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kStrings[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view specialName(Language lang, Special s) {
    switch (s) {
        case Special::Shard:
            return tr(lang, Text::MoveShard);
        case Special::Axe:
            return tr(lang, Text::MoveAxe);
        case Special::Thread:
            return tr(lang, Text::MoveThread);
        case Special::Cap:
            return tr(lang, Text::MoveCap);
        case Special::Blizzard:
            return tr(lang, Text::MoveBlizzard);
        case Special::Alpenglow:
            return tr(lang, Text::MoveAlpenglow);
        case Special::None:
            break;
    }
    return {};
}

std::string_view fighterName(Language lang, std::string_view id) {
    if (id == "oetzi") return tr(lang, Text::FighterOetzi);
    if (id == "laurin") return tr(lang, Text::FighterLaurin);
    return id;
}

}  // namespace raafn
