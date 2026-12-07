#include "help.hpp"

#include <array>

namespace scode {

namespace {

using Row = std::array<std::string_view, static_cast<std::size_t>(Language::Count)>;

// German, Italian, English, South Tyrolean.
constexpr std::array<Row, kHelpPages> kTitles{{
    {"Erste Schritte", "Primi passi", "First steps", "Ounfongen"},
    {"Variablen und Rechnen", "Variabili e calcoli", "Variables and maths",
     "Variablen und Rechnen"},
    {"Text ausgeben", "Scrivere testo", "Printing text", "Text ausgebm"},
    {"Entscheiden", "Decidere", "Making decisions", "Entscheidn"},
    {"Wiederholen", "Ripetere", "Repeating", "Widerholn"},
    {"Zeichnen", "Disegnare", "Drawing", "Zeichnen"},
    {"Bewegung und Tasten", "Movimento e tasti", "Movement and buttons", "Bewegung und Tostn"},
    {"Fehler finden", "Trovare errori", "Finding mistakes", "Fehler suachn"},
}};

constexpr std::array<Row, kHelpPages> kBodies{{
    {"Ein Programm ist eine Liste von Befehlen, einer pro Zeile. Tippe unten auf der "
     "Tastatur, START oder Starten führt es aus. Alles nach # ist ein Kommentar: den liest "
     "nur der Mensch.",
     "Un programma è un elenco di comandi, uno per riga. Scrivi con la tastiera in basso, "
     "START o Avvia lo esegue. Tutto ciò che segue # è un commento: lo legge solo l'uomo.",
     "A program is a list of commands, one per line. Type on the keyboard below; START or "
     "Run runs it. Everything after # is a comment: only people read it.",
     "A Programm isch a Listn mit Befehle, oaner pro Zeil. Tipp unten af der Tastatur, START "
     "oder Lafn lossn fiahrt's aus. Ols noch # isch a Kommentar: den liest lei der Mensch."},
    {"Eine Variable merkt sich eine Zahl: x = 5. Rechnen geht mit + - * / % und Klammern. Es "
     "gibt nur ganze Zahlen: 7 / 2 ist 3, und 7 % 2 ist der Rest 1.",
     "Una variabile ricorda un numero: x = 5. Si calcola con + - * / % e parentesi. Esistono "
     "solo numeri interi: 7 / 2 fa 3 e 7 % 2 è il resto 1.",
     "A variable remembers a number: x = 5. Calculate with + - * / % and brackets. There are "
     "only whole numbers: 7 / 2 is 3, and 7 % 2 is the remainder 1.",
     "A Variable merkt sich a Zohl: x = 5. Rechnen geat mit + - * / % und Klammern. Es gib "
     "lei gonze Zohln: 7 / 2 isch 3, und 7 % 2 isch der Rest 1."},
    {"print schreibt eine Zeile auf den oberen Bildschirm. Text steht zwischen \"...\", "
     "Zahlen und Variablen ohne; mehrere Teile trennt ein Komma. color wählt die Schriftfarbe "
     "(0 bis 15).",
     "print scrive una riga sullo schermo superiore. Il testo va tra \"...\", numeri e "
     "variabili senza; le parti si separano con una virgola. color sceglie il colore del "
     "testo (da 0 a 15).",
     "print writes a line on the top screen. Text goes between \"...\", numbers and variables "
     "without; a comma separates the parts. color picks the text colour (0 to 15).",
     "print schreib a Zeil afn oberen Bildschirm. Text steat zwischn \"...\", Zohln und "
     "Variablen ohne; mehrere Teil trennt a Komma. color suacht die Schriftforb aus (0 bis 15)."},
    {"if prüft eine Bedingung. Nur wenn sie stimmt, laufen die Zeilen bis else oder end; "
     "sonst die nach else. Vergleiche: = <> < > <= >=, verbunden mit and, or und not.",
     "if controlla una condizione. Solo se è vera vengono eseguite le righe fino a else o "
     "end; altrimenti quelle dopo else. Confronti: = <> < > <= >=, uniti con and, or e not.",
     "if checks a condition. Only when it is true do the lines up to else or end run; "
     "otherwise the ones after else. Compare with = <> < > <= >=, combine with and, or, not.",
     "if schaug nouch, ob eppas stimmt. Lei wenn's stimmt, laffn die Zeiln bis else oder end; "
     "sinsch die noch else. Vergleiche: = <> < > <= >=, mit and, or und not."},
    {"for zählt eine Variable von einem Wert bis zu einem anderen; step ändert die "
     "Schrittweite. while wiederholt, solange die Bedingung stimmt. Jede Schleife endet mit "
     "end.",
     "for conta una variabile da un valore a un altro; step cambia il passo. while ripete "
     "finché la condizione è vera. Ogni ciclo finisce con end.",
     "for counts a variable from one value to another; step changes the step size. while "
     "repeats as long as the condition is true. Every loop ends with end.",
     "for zählt a Variable vu oan Wert bis zu an ondern; step ändert die Schrittl. while "
     "widerholt, solong die Bedingung stimmt. Jede Schleif hört mit end au."},
    {"Der obere Bildschirm hat 256 mal 192 Punkte, 0, 0 ist oben links. cls füllt ihn mit "
     "einer Farbe, plot setzt einen Punkt, rect ein Rechteck, line eine Linie. Die 16 Farben "
     "zeigt das Menü.",
     "Lo schermo superiore ha 256 per 192 punti, 0, 0 è in alto a sinistra. cls lo riempie di "
     "un colore, plot disegna un punto, rect un rettangolo, line una linea. Il menu mostra i "
     "16 colori.",
     "The top screen has 256 by 192 dots; 0, 0 is the top left. cls fills it with a colour, "
     "plot sets a dot, rect draws a rectangle, line a line. The menu shows the 16 colours.",
     "Der obere Bildschirm hot 256 mol 192 Punkt, 0, 0 isch obn links. cls füllt ihn mit "
     "oaner Forb, plot setzt an Punkt, rect a Rechteck, line a Linie. Die 16 Forbn zoag's "
     "Menü."},
    {"wait n wartet n Bilder (60 pro Sekunde). key() sagt, welche Taste gedrückt ist (die "
     "Liste steht im Menü). Ein Vergleich ergibt 1 oder 0, damit kann man rechnen. START "
     "hält jedes Programm an.",
     "wait n aspetta n immagini (60 al secondo). key() dice quale tasto è premuto (l'elenco è "
     "nel menu). Un confronto dà 1 o 0 e si può usare nei calcoli. START ferma ogni programma.",
     "wait n waits n frames (60 a second). key() tells which button is held (the list is in "
     "the menu). A comparison gives 1 or 0, so you can calculate with it. START stops every "
     "program.",
     "wait n wortet n Bilder (60 in der Sekund). key() sog, welche Tostn druckt isch (die "
     "Listn steat im Menü). A Vergleich gib 1 oder 0, do konnsch mit rechnen. START holt jeds "
     "Programm au."},
    {"Versteht Stubn Code eine Zeile nicht, wird sie rot markiert, und unten steht, was nicht "
     "passt. Oft ist es ein Tippfehler, ein vergessenes end oder eine Division durch 0. "
     "Probier es aus: hier fehlt ein end.",
     "Se Stubn Code non capisce una riga, la segna in rosso e sotto spiega cosa non va. Spesso "
     "è un errore di battitura, un end dimenticato o una divisione per 0. Prova: qui manca un "
     "end.",
     "If Stubn Code does not understand a line, it marks it red and says below what is wrong. "
     "Often it is a typo, a forgotten end or a division by 0. Try it: an end is missing here.",
     "Versteat Stubn Code a Zeil nit, werd sie rot markiert, und unten steat, wos nit passt. "
     "Oft isch's a Tippfehler, a vergessenes end oder a Division durch 0. Probier's: do fehlt "
     "a end."},
}};

constexpr std::string_view kCode[kHelpPages] = {
    "# Servus!\n"
    "print \"Servus!\"\n"
    "print 6 * 7\n",

    "x = 5\n"
    "y = x * 2 + 1\n"
    "print x, y\n"
    "print 7 / 2, 7 % 2\n"
    "print (1 + 2) * 3\n",

    "n = 3\n"
    "print \"Runde\", n\n"
    "color 2\n"
    "print \"Rot / rosso / red\"\n"
    "color 0\n"
    "print n * 100, \"Punkte\"\n",

    "x = rnd(10)\n"
    "print x\n"
    "if x > 4 and x <> 7\n"
    "  print \"> 4\"\n"
    "else\n"
    "  print \"<= 4 / 7\"\n"
    "end\n",

    "for i = 1 to 9 step 2\n"
    "  print i\n"
    "end\n"
    "n = 1\n"
    "while n < 100\n"
    "  n = n * 2\n"
    "end\n",

    "cls 11\n"
    "rect 0, 150, 256, 42, 3\n"
    "line 40, 150, 90, 60, 8\n"
    "line 90, 60, 140, 150, 8\n"
    "rect 196, 20, 24, 24, 12\n"
    "plot 128, 100, 0\n",

    "cls 0\n"
    "x = 128\n"
    "while 1\n"
    "  x = x + (key() = 2) - (key() = 1)\n"
    "  plot x, 96, 5\n"
    "  wait 1\n"
    "end\n",

    "for i = 1 to 3\n"
    "  print i\n"
    "print \"Ende\"\n",
};

int clampPage(int page) {
    return page < 0 ? 0 : (page >= kHelpPages ? kHelpPages - 1 : page);
}

}  // namespace

std::string_view helpTitle(Language lang, int page) {
    return kTitles[static_cast<std::size_t>(clampPage(page))][static_cast<std::size_t>(lang)];
}

std::string_view helpBody(Language lang, int page) {
    return kBodies[static_cast<std::size_t>(clampPage(page))][static_cast<std::size_t>(lang)];
}

std::string_view helpCode(int page) {
    return kCode[clampPage(page)];
}

}  // namespace scode
