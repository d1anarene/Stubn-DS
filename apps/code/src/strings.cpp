#include "strings.hpp"

#include <array>

namespace scode {

namespace {

using Row = std::array<std::string_view, static_cast<std::size_t>(Language::Count)>;

// German, Italian, English, South Tyrolean.
constexpr std::array<Row, static_cast<std::size_t>(Text::Count)> kTexts{{
    {"Starten", "Avvia", "Run", "Lafn lossn"},
    {"Stopp", "Ferma", "Stop", "Holt"},
    {"Zurück", "Indietro", "Back", "Zrugg"},
    {"Nochmal", "Ancora", "Again", "Nomol"},
    {"Menü", "Menu", "Menu", "Menü"},
    {"Neu", "Nuovo", "New", "Nui"},
    {"Rückgängig", "Annulla", "Undo", "Zrugg mochn"},
    {"Sprache", "Lingua", "Language", "Sproch"},
    {"Deutsch", "Italiano", "English", "Südtirolerisch"},
    {"Läuft...", "In esecuzione...", "Running...", "Lafft..."},
    {"Fertig.", "Finito.", "Finished.", "Fertig."},
    {"Angehalten.", "Fermato.", "Stopped.", "Gholtn."},
    {"Fehler in Zeile", "Errore alla riga", "Error in line", "Fehler in Zeil"},
    {"Taste", "Tasto", "Key", "Taste"},
    {"Löschen", "Cancella", "Delete", "Löschn"},
    {"Zeile", "Riga", "Line", "Zeil"},
    {"Cursor", "Cursore", "Cursor", "Cursor"},
    {"Befehle", "Comandi", "Commands", "Befehle"},
    {"Hallo Welt", "Ciao mondo", "Hello world", "Servus Welt"},
    {"Einmaleins", "Tabelline", "Times table", "Oanmoloans"},
    {"Farben", "Colori", "Colours", "Forbn"},
    {"Berge", "Montagne", "Mountains", "Berg"},
    {"Sterne", "Stelle", "Stars", "Stearn"},
    {"Steuern", "Guidare", "Steer", "Steirn"},
    {"Hallo, Stube!", "Ciao, Stube!", "Hello, Stube!", "Servus, Stube!"},
    {"Steuerkreuz bewegt, START hört auf", "Croce direzionale muove, START ferma",
     "D-pad moves, START stops", "Kreiz bewegt, START hört au"},
    {"key(): 1 links, 2 rechts, 3 hoch, 4 runter, 5 A, 6 B, 7 X, 8 Y",
     "key(): 1 sinistra, 2 destra, 3 su, 4 giù, 5 A, 6 B, 7 X, 8 Y",
     "key(): 1 left, 2 right, 3 up, 4 down, 5 A, 6 B, 7 X, 8 Y",
     "key(): 1 links, 2 rechts, 3 au, 4 o, 5 A, 6 B, 7 X, 8 Y"},
    {"Hilfe", "Aiuto", "Help", "Hilfe"},
    {"Ausprobieren", "Prova", "Try it", "Probiern"},
}};

constexpr std::array<Row, static_cast<std::size_t>(Problem::Count)> kProblems{{
    {"", "", "", ""},
    {"Das verstehe ich nicht.", "Non capisco.", "I don't understand this.", "Des versteh i nit."},
    {"Unbekannter Befehl.", "Comando sconosciuto.", "Unknown command.", "Den Befehl kenn i nit."},
    {"Hier fehlt ein end.", "Manca un end.", "An end is missing.", "Do fehlt a end."},
    {"end oder else ohne Block.", "end o else senza blocco.", "end or else without a block.",
     "end oder else ohne Block."},
    {"Division durch 0.", "Divisione per 0.", "Division by 0.", "Durch 0 teiln geat nit."},
    {"Zu viele Variablen.", "Troppe variabili.", "Too many variables.", "Zu viel Variablen."},
    {"Programm zu groß.", "Programma troppo grande.", "Program too big.", "Programm zu groaß."},
}};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kTexts[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view problemText(Language lang, Problem p) {
    return kProblems[static_cast<std::size_t>(p)][static_cast<std::size_t>(lang)];
}

}  // namespace scode
