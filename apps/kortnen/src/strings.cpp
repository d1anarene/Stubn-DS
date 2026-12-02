#include "strings.hpp"

#include <array>

namespace kortnen {

namespace {

constexpr int kLanguages = static_cast<int>(Language::Count);
constexpr int kTexts = static_cast<int>(Text::Count);
using Row = std::array<std::string_view, kLanguages>;

// Rows follow the order of `Text`; columns the order of `Language`:
// German, Italian, English, South Tyrolean dialect.
constexpr std::array<Row, kTexts> kStrings{{
    {"Traditionelle Kartenspiele\naus Südtirol", "Giochi di carte tradizionali\ndell'Alto Adige",
     "Traditional card games\nfrom South Tyrol", "Olte Kortnspiel\nfa Südtirol"},
    {"Wattn spielen", "Gioca a Watten", "Play Wattn", "Wattn"},
    {"Sprache", "Lingua", "Language", "Sproch"},
    {"Deutsch", "Italiano", "English", "Südtirolerisch"},
    {"Info", "Info", "About", "Info"},
    {"Zurück", "Indietro", "Back", "Zrugg"},
    {"Wählen", "Scegli", "Move", "Aussuachn"},
    {"OK", "OK", "OK", "OK"},
    {"Über Kortnen DS", "Informazioni", "About Kortnen DS", "Über Kortnen DS"},
    {"Ein Open-Source-Projekt von\nStubn DS für den Nintendo DS.\n\nKein offizielles Nintendo-Produkt.",
     "Un progetto open source di\nStubn DS per Nintendo DS.\n\nNon è un prodotto ufficiale Nintendo.",
     "An open-source project by\nStubn DS for the Nintendo DS.\n\nNot an official Nintendo product.",
     "An Open-Source-Projekt fa\nStubn DS fir in Nintendo DS.\n\nKoan offizielles Nintendo-Produkt."},
    // Wattn table
    {"Du", "Tu", "You", "Du"},
    {"Wir", "Noi", "Us", "Mir"},
    {"Sie", "Loro", "Them", "Sie"},
    {"Schlag", "Schlag", "Schlag", "Schlog"},
    {"Trumpf", "Briscola", "Trumps", "Trumpf"},
    {"um", "per", "for", "um"},
    {"Sag den Schlag an", "Scegli lo Schlag", "Call the Schlag", "Sog in Schlog un"},
    {"Sag Trumpf an", "Scegli la briscola", "Call trumps", "Sog Trumpf un"},
    {"Spiel eine Karte", "Gioca una carta", "Play a card", "Spiel a Kortn"},
    {"überlegt", "ci pensa", "is thinking", "studiert"},
    {"Die Gegner bieten", "Gli avversari rilanciano", "Opponents raise to", "Die ondern biatn"},
    {"Bieten", "Rilancia", "Raise", "Biatn"},
    {"Annehmen", "Accetto", "Accept", "Ja"},
    {"Gehen", "Lascio", "Fold", "Gian"},
    {"Biete!", "Rilancio!", "Raise!", "Biat!"},
    {"Ja!", "Accetto!", "Accept!", "Ja!"},
    {"Gehe.", "Lascio.", "Fold.", "I gea."},
    {"Wir gewinnen", "Vinciamo noi", "We win", "Mir gwinnen"},
    {"Sie gewinnen", "Vincono loro", "They win", "Sie gwinnen"},
    {"Punkte", "punti", "points", "Punkte"},
    {"Partie gewonnen!", "Partita vinta!", "Match won!", "Partie gwunnen!"},
    {"Partie verloren", "Partita persa", "Match lost", "Partie verlorn"},
    {"Weiter", "Avanti", "Continue", "Weiter"},
    {"Zum Menü", "Al menu", "To menu", "Zum Menü"},
    {"Pause", "Pausa", "Paused", "Pause"},
    {"Weiterspielen", "Riprendi", "Resume", "Weiterspieln"},
}};

constexpr std::array<Row, cards::kRankCount> kRanks{{
    {"Weli", "Weli", "Weli", "Weli"},
    {"7", "7", "7", "7"},
    {"8", "8", "8", "8"},
    {"9", "9", "9", "9"},
    {"10", "10", "10", "10"},
    {"Unter", "Unter", "Unter", "Unter"},
    {"Ober", "Ober", "Ober", "Ober"},
    {"König", "Re", "King", "Kini"},
    {"Ass", "Asso", "Ace", "Ass"},
}};

constexpr std::array<Row, cards::kSuitCount> kSuits{{
    {"Herz", "Cuori", "Hearts", "Herz"},
    {"Schellen", "Sonagli", "Bells", "Schelln"},
    {"Laub", "Foglie", "Leaves", "Laab"},
    {"Eichel", "Ghiande", "Acorns", "Oachl"},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kStrings[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view rankName(Language lang, cards::Rank rank) {
    return kRanks[static_cast<std::size_t>(rank)][static_cast<std::size_t>(lang)];
}

std::string_view suitName(Language lang, cards::Suit suit) {
    return kSuits[static_cast<std::size_t>(suit)][static_cast<std::size_t>(lang)];
}

Language nextLanguage(Language lang) {
    return static_cast<Language>((static_cast<int>(lang) + 1) % kLanguages);
}

}  // namespace kortnen
