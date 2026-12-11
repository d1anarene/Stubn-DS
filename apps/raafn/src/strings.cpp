#include "strings.hpp"

#include "fight.hpp"

#include <array>

namespace raafn {

namespace {

constexpr int kLanguages = static_cast<int>(Language::Count);
using Row = std::array<std::string_view, kLanguages>;

// German, Italian, English, South Tyrolean.
constexpr std::array<Row, static_cast<int>(Text::Count)> kStrings{{
    {"Südtirol Legends", "Südtirol Legends", "Südtirol Legends", "Südtirol Legends"},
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
    {"gegen", "contro", "vs", "gegn"},
    {"Endgegner", "Boss finale", "Final boss", "Endgegner"},
    {"Nächster Gegner", "Prossimo avversario", "Next opponent", "Negschter Gegner"},
    {"Ohne SD nur vorübergehend", "Senza SD, solo per ora",
     "No SD. This session only.", "Koa SD. Nor für derweil."},
    {"Speichern fehlgeschlagen.", "Errore di salvataggio.",
     "Could not save settings.", "Speichern isch nit gongen."},
}};

// In legend order (see kLegends in fight.cpp).
constexpr std::array<Row, kLegendCount> kFighterNames{{
    {"Ötzi", "Ötzi", "Ötzi", "Ötzi"},
    {"König Laurin", "Re Laurino", "King Laurin", "Kinig Laurin"},
    {"Andreas Hofer", "Andreas Hofer", "Andreas Hofer", "Andreas Hofer"},
    {"Krampus", "Krampus", "Krampus", "Krampus"},
    {"Schlernhexe", "Strega dello Sciliar", "Schlern Witch", "Schlernhex"},
    {"Yeti", "Yeti", "Yeti", "Yeti"},
    {"Dolasilla", "Dolasilla", "Dolasilla", "Dolasilla"},
    {"Pfeifer Huisele", "Pfeifer Huisele", "Pfeifer Huisele", "Pfeifer Huisele"},
    {"Salvan", "Salvan", "Salvan", "Salvan"},
    {"Sommerfrischler", "Villeggiante", "Summer tourist", "Summerfrischler"},
    {"Tatzelwurm", "Tatzelwurm", "Tatzelwurm", "Tatzlwurm"},
}};

// In Special order; index 0 (None) is empty.
constexpr std::array<Row, kSpecialCount> kSpecialNames{{
    {"", "", "", ""},
    {"Eiszapfen", "Ghiacciolo", "Icicle", "Eiszopfn"},
    {"Eispickel", "Piccozza", "Ice axe", "Eispickl"},
    {"Seidenfaden", "Filo di seta", "Silk thread", "Seidnfodn"},
    {"Tarnkappe", "Cappello magico", "Magic cap", "Tornkappe"},
    {"Gletscherzorn", "Ira del ghiacciaio", "Glacier's wrath", "Fernerzorn"},
    {"Alpenglühen", "Enrosadira", "Alpenglow", "Olpnglian"},
    {"Säbelhieb", "Sciabolata", "Sabre slash", "Sobl-Hieb"},
    {"Bartramme", "Carica di barba", "Beard ram", "Bort-Rammer"},
    {"Schützensalve", "Salva degli Schützen", "Schützen volley", "Schitznsalve"},
    {"Kettenpeitsche", "Frusta di catene", "Chain whip", "Kettnpeitsch"},
    {"Rutenhieb", "Colpo di verga", "Birch rod", "Ruatnhieb"},
    {"Glockengetöse", "Campanacci", "Bell din", "Schelln-Lärm"},
    {"Hagelwolke", "Nube di grandine", "Hail cloud", "Schauerwolkn"},
    {"Besensturz", "Picchiata in scopa", "Broom dive", "Besnsturz"},
    {"Schlerngewitter", "Temporale", "Schlern storm", "Schlerngwitter"},
    {"Schneeball", "Palla di neve", "Snowball", "Schneeballe"},
    {"Urschrei", "Ruggito", "Roar", "Plärrer"},
    {"Lawine", "Valanga", "Avalanche", "Lahn"},
    {"Silberpfeil", "Freccia d'argento", "Silver arrow", "Silberpfeil"},
    {"Fanes-Schild", "Scudo dei Fanes", "Fanes shield", "Fanes-Schild"},
    {"Sturmangriff", "Carica dei Fanes", "Fanes charge", "Sturmongriff"},
    {"Zauberpfiff", "Fischio magico", "Magic whistle", "Zauberpfiff"},
    {"Teufelspakt", "Patto col diavolo", "Devil's pact", "Teifelspakt"},
    {"Teufelstanz", "Danza del diavolo", "Devil's dance", "Teifelstonz"},
    {"Bergwurf", "Lancio", "Mountain throw", "Bergwurf"},
    {"Baumstamm", "Tronco", "Tree trunk", "Baamstomm"},
    {"Felssturz", "Frana", "Rockfall", "Steinschlog"},
    {"Wanderstöcke", "Bastoncini", "Walking poles", "Wonderstecke"},
    {"Sonnencreme", "Crema solare", "Sun cream", "Sunnencreme"},
    {"Selfie-Blitz", "Flash del selfie", "Selfie flash", "Selfie-Blitz"},
    {"Feueratem", "Soffio di fuoco", "Fire breath", "Feuerschnaufer"},
    {"Eingraben", "Sotterrarsi", "Burrow", "Eingrobn"},
    {"Feuersturm", "Tempesta di fuoco", "Firestorm", "Feuersturm"},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kStrings[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view specialName(Language lang, Special s) {
    const int i = static_cast<int>(s);
    if (i <= 0 || i >= kSpecialCount) return {};
    return kSpecialNames[static_cast<std::size_t>(i)][static_cast<std::size_t>(lang)];
}

std::string_view fighterName(Language lang, std::string_view id) {
    for (int i = 0; i < kLegendCount; ++i)
        if (id == legend(i).id)
            return kFighterNames[static_cast<std::size_t>(i)][static_cast<std::size_t>(lang)];
    return id;
}

}  // namespace raafn
