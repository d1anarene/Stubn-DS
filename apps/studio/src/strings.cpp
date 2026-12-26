#include "strings.hpp"

#include <array>

namespace studio {

namespace {

constexpr std::size_t kLanguages = static_cast<std::size_t>(Language::Count);
using Row = std::array<std::string_view, kLanguages>;

// German, Italian, English, South Tyrolean.
constexpr std::array<Row, static_cast<std::size_t>(Text::Count)> kTexts{{
    {"Beat", "Beat", "Beat", "Beat"},
    {"Song", "Brano", "Song", "Song"},
    {"Sample", "Sample", "Sample", "Sample"},
    {"Gesang", "Voce", "Vocal", "Gsong"},
    {"Mehr", "Altro", "More", "Mehr"},
    {"Start", "Avvia", "Play", "Start"},
    {"Stopp", "Stop", "Stop", "Stopp"},
    {"Leeren", "Svuota", "Clear", "Leern"},
    {"Aufnehmen", "Registra", "Record", "Aufnemmen"},
    {"Ton", "Nota", "Note", "Ton"},
    {"Anhören", "Ascolta", "Listen", "Losn"},
    {"Gesang: an", "Voce: sì", "Vocal: on", "Gsong: un"},
    {"Gesang: aus", "Voce: no", "Vocal: off", "Gsong: aus"},
    {"Neuer Song", "Nuovo brano", "New song", "Nuier Song"},
    {"Demo laden", "Carica demo", "Load demo", "Demo lodn"},
    {"Deutsch", "Italiano", "English", "Südtirolerisch"},
    {"A Schritt  X/Y Ton  L/R Spur", "A passo  X/Y nota  L/R traccia",
     "A step  X/Y note  L/R track", "A Schritt  X/Y Ton  L/R Spur"},
    {"B + links/rechts Tempo  B + A leeren", "B + sin./des. tempo  B + A svuota",
     "B + left/right tempo  B + A clear", "B + links/rechts Tempo  B + A leern"},
    {"B + L/R Pattern  B + unten/oben kopieren/einf.", "B + L/R pattern  B + giù/su copia/incolla",
     "B + L/R pattern  B + down/up copy/paste", "B + L/R Pattern  B + unten/obn kopiern/einf."},
    {"X/Y Pattern  A einfügen  B löschen", "X/Y pattern  A inserisci  B elimina",
     "X/Y pattern  A insert  B delete", "X/Y Pattern  A einfügn  B löschn"},
    {"START spielt ab hier  L Anfang  R Ende", "START suona da qui  L inizio  R fine",
     "START plays from here  L start  R end", "START spielt ab do  L Unfong  R Ende"},
    {"Stift: Takt wählen, dann Buchstaben tippen", "Penna: scegli la battuta, poi la lettera",
     "Stylus: pick a bar, then tap a letter", "Stift: Takt wähln, nor Buachstobm tippn"},
    {"X Aufnahme  A spielen  L/R Oktave", "X registra  A suona  L/R ottava",
     "X record  A play  L/R octave", "X Aufnohm  A spieln  L/R Oktav"},
    {"Das Sample liegt auf der Spur Mic.", "Il sample è sulla traccia Mic.",
     "The sample is on the Mic track.", "Es Sample isch af der Spur Mic."},
    {"X Aufnahme  START anhören", "X registra  START ascolta", "X record  START listen",
     "X Aufnohm  START losn"},
    {"A an/aus  links/rechts verschieben", "A sì/no  sinistra/destra sposta",
     "A on/off  left/right shift", "A un/aus  links/rechts verschiabm"},
    {"SELECT nächste Seite", "SELECT pagina successiva", "SELECT next page", "SELECT nächste Seit"},
    {"Noch kein Sample. Nimm etwas auf!", "Nessun sample. Registra qualcosa!",
     "No sample yet. Record something!", "Nou koa Sample. Nimm eppes au!"},
    {"Zu leise. Näher ans Mikrofon!", "Troppo piano. Più vicino al microfono!",
     "Too quiet. Move closer to the mic!", "Zu leis. Gea nächner zin Mikro!"},
    {"Fertig. Spiel es auf den Tasten.", "Fatto. Suonalo con i tasti.",
     "Done. Play it on the pads.", "Fertig. Spiels af di Tastn."},
    {"Gleich geht's los ...", "Pronti ...", "Get ready ...", "Glei geats los ..."},
    {"Aufnahme läuft", "Registrazione in corso", "Recording", "Aufnohm laft"},
    {"Einzähler ...", "Conteggio ...", "Count-in ...", "Einzähln ..."},
    {"Noch kein Gesang aufgenommen.", "Nessuna voce registrata.", "No vocal recorded yet.",
     "Nou koan Gsong augnummen."},
    {"Gesang läuft mit dem Beat mit.", "La voce suona insieme al beat.",
     "The vocal plays along with the beat.", "Der Gsong laft mitn Beat mit."},
    {"Mit Kopfhörern hört das Mikrofon den Beat nicht.",
     "Con le cuffie il microfono non sente il beat.",
     "With headphones, the mic won't hear the beat.", "Mit Kopfhörer heart es Mikro in Beat net."},
    {"Keine SD-Karte: Gesang nicht möglich.", "Nessuna scheda SD: voce non disponibile.",
     "No SD card: vocals are unavailable.", "Koa SD-Kort: Gsong geat net."},
    {"Fehler beim Schreiben auf die SD-Karte.", "Errore di scrittura sulla scheda SD.",
     "Could not write to the SD card.", "Fehler ban Schreibm af di SD-Kort."},
    {"Das Mikrofon startet nicht.", "Il microfono non parte.", "The microphone won't start.",
     "Es Mikro startet net."},
    {"Versatz", "Scarto", "Shift", "Versotz"},
    {"Konsole", "Console", "Console", "Konsole"},
    {"Mixer-Last (höchste)", "Carico mixer (max)", "Mixer load (highest)", "Mixer-Lost (hechste)"},
    {"SD-Karte, längste Pause", "Scheda SD, pausa più lunga", "SD card, longest wait",
     "SD-Kort, längste Paus"},
    {"Aussetzer (Gesang / Mikrofon)", "Interruzioni (voce / microfono)", "Dropouts (vocal / mic)",
     "Aussetzer (Gsong / Mikro)"},
    {"Takt", "Battuta", "Bar", "Takt"},
    {"Pattern kopieren", "Copia pattern", "Copy pattern", "Pattern kopiern"},
    {"Kopie einfügen", "Incolla copia", "Paste copy", "Kopie einfügn"},
    {"Song ersetzen? Nochmal drücken", "Sostituire il brano? Premi ancora",
     "Replace the song? Press again", "Song ersetzn? Nomol druckn"},
}};

constexpr std::string_view kTracksShort[] = {"Kick", "Snr",  "Hat", "Clap",
                                             "Bass", "Lead", "Pad", "Mic"};
constexpr std::string_view kNotes[] = {"C",  "C#", "D",  "D#", "E",  "F",
                                       "F#", "G",  "G#", "A",  "A#", "B"};

}  // namespace

std::string_view tr(Language lang, Text text) {
    return kTexts[static_cast<std::size_t>(text)][static_cast<std::size_t>(lang)];
}

std::string_view trackName(int track) {
    return kTracksShort[track];
}
std::string_view noteName(int semitone) {
    return kNotes[semitone];
}

}  // namespace studio
