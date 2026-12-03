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
    {"Watten lernen", "Impara Watten", "Learn Watten", "Wattn lernen"},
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
    {"Halten", "Tengo", "Hold", "Holtn"},
    {"Gehen", "Lascio", "Fold", "Gian"},
    {"Biete!", "Rilancio!", "Raise!", "Biat!"},
    {"Halten!", "Tengo!", "Hold!", "Holtn!"},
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
    // Multiplayer
    {"Mehrspieler", "Multigiocatore", "Multiplayer", "Mehrspieler"},
    {"Spiel eröffnen", "Crea partita", "Host a game", "Spiel aufmachn"},
    {"Spiel beitreten", "Unisciti", "Join a game", "Mitspieln"},
    {"Zu zweit miteinander", "In due, insieme", "Two as partners", "Zu zwoat mitnond"},
    {"Zu zweit gegeneinander", "In due, uno contro l'altro", "Two as opponents", "Zu zwoat gegnnond"},
    {"Zu viert", "In quattro", "Four players", "Zu viert"},
    {"Starten", "Inizia", "Start", "Lousgian"},
    {"Abbrechen", "Annulla", "Cancel", "Obbrechn"},
    {"Suche Spiele\u2026", "Cerco partite\u2026", "Searching for games\u2026", "I suach Spiel\u2026"},
    {"Verbinde\u2026", "Connessione\u2026", "Connecting\u2026", "Verbind\u2026"},
    {"Warte auf Mitspieler", "In attesa di giocatori", "Waiting for players", "Wort af Mitspieler"},
    {"Warte auf den Gastgeber", "In attesa di chi ospita", "Waiting for the host", "Wort afn Gostgeber"},
    {"Verbindung verloren", "Connessione persa", "Connection lost", "Verbindung verlorn"},
    {"Verbindung fehlgeschlagen", "Connessione fallita", "Could not connect", "Hot nit klappt"},
    {"Kein Funk verfügbar", "Wireless non disponibile", "Wireless not available", "Koa Funk do"},
    {"Spieler", "Giocatore", "Player", "Spieler"},
    {"CPU", "CPU", "CPU", "CPU"},
    {"frei", "libero", "open", "frei"},
    {"Spielt ohne Router oder Internet\nmit bis zu vier Konsolen.\nAlle brauchen Kortnen DS.",
     "Gioca senza router né internet\ncon fino a quattro console.\nServe Kortnen DS su ognuna.",
     "Play without a router or internet\nwith up to four consoles.\nEach one needs Kortnen DS.",
     "Spielt ohne Router oder Internet\nmit bis zu vier Konsoln.\nOlle brauchn Kortnen DS."},
    {"Kartenreihenfolge", "Ordine delle carte", "Card ranking", "Kortnreihenfolge"},
    {"Guater", "Guater", "Guater", "Guater"},
    {"Rechter", "Rechter", "Rechter", "Rechter"},
    {"Blinde", "Blinde", "Blinde", "Blinde"},
    {"Dann Trumpf:", "Poi briscola:", "Then trumps:", "Nocher Trumpf:"},
    {"Zuletzt: die ausgespielte Farbe", "Infine: il seme di uscita", "Last: the suit led", "Zlescht: di ausgspielte Forb"},
    {"Guater > Rechter > Blinde\n> Trumpf > ausgespielte Farbe",
     "Guater > Rechter > Blinde\n> briscola > seme di uscita",
     "Guater > Rechter > Blinde\n> trumps > suit led",
     "Guater > Rechter > Blinde\n> Trumpf > ausgspielte Forb"},
    {"Einstellungen", "Impostazioni", "Settings", "Einstellungen"},
    {"Spiel bis", "Partita a", "Play to", "Spiel bis"},
    {"Trumpfzwang", "Obbligo briscola", "Answer trumps", "Trumpfzwong"},
    {"alle", "tutti", "everyone", "olle"},
    {"Ansager", "annunciatori", "announcers", "Ansoger"},
    {"keiner", "nessuno", "nobody", "koaner"},
    {"Gestrichen", "Gestrichen", "Gestrichen", "Gestrichn"},
    {"Vier", "quattro", "four", "Vier"},
    {"kein Bieten", "niente rilanci", "no raising", "koa Biatn"},
    {"Weli", "Weli", "Weli", "Weli"},
    {"kleinste Schell", "Sonagli più basso", "lowest bell", "kloanste Schell"},
    {"kleinster Trumpf", "briscola più bassa", "lowest trump", "kloanster Trumpf"},
    {"Ab 2 Punkten vor dem Ziel darf\nniemand bieten. Liegt der Gegner\n4 zurück, gehen die Vier.",
     "A 2 punti dalla fine nessuno\nrilancia. Se l'altra squadra è\n4 indietro, si gioca per 4.",
     "2 points from the target nobody\nmay raise. If the others are 4\nbehind, the hand is worth 4.",
     "2 Punkte vorn Ziel derf neamend\nbiatn. Isch der Gegner 4 hintn,\ngian die Vier."},
    {"Der Weli (Schell 6) ist meist die\nkleinste Schell, mancherorts\nder kleinste Trumpf.",
     "Il Weli (Sonagli 6) di solito è\nil Sonaglio più basso, a volte\nla briscola più bassa.",
     "The Weli (bells 6) is usually\nthe lowest bell, in some places\nthe lowest trump.",
     "Der Weli (Schell 6) isch meist\ndi kloanste Schell, mancherorts\nder kloanste Trumpf."},
    {"Wattn", "Watten", "Wattn", "Wattn"},
    {"Südtiroler Watten: zwei gegen zwei,\nmit Schlag, Trumpf und Bieten.", "Watten altoatesino: due contro due,\ncon Schlag, briscola e rilanci.", "South Tyrolean Watten: two against\ntwo, with Schlag, trumps and raising.", "Südtiroler Wattn: zwoa gegn zwoa,\nmit Schlog, Trumpf und Biatn."},
    {"Neues Spiel", "Nuova partita", "New game", "Neis Spiel"},
    {"Fortsetzen", "Continua", "Continue", "Weiterspieln"},
    {"Zur Spielesammlung", "Alla raccolta", "Back to collection", "Zur Spielsommlung"},
    {"Einstellungen", "Impostazioni", "Settings", "Einstellungen"},
    {"Darstellung & Ton", "Aspetto e suono", "Look & sound", "Ausschaugn & Ton"},
    {"Name", "Nome", "Name", "Nome"},
    {"Gegner", "Avversari", "Opponents", "Gegner"},
    {"leicht", "facili", "easy", "leicht"},
    {"normal", "normali", "normal", "normal"},
    {"stark", "forti", "strong", "stork"},
    {"Spielart", "Modalità", "Mode", "Spielort"},
    {"offen", "aperto", "open", "offn"},
    {"blind", "alla cieca", "blind", "blind"},
    {"Tempo", "Velocità", "Speed", "Tempo"},
    {"langsam", "lenta", "slow", "longsom"},
    {"normal", "normale", "normal", "normal"},
    {"schnell", "veloce", "fast", "gschwind"},
    {"sofort", "subito", "instant", "sofort"},
    {"Stich weiter", "Dopo la presa", "After a trick", "Stich weiter"},
    {"automatisch", "automatico", "automatic", "von selber"},
    {"mit A", "con A", "press A", "mit A"},
    {"Hilfe", "Aiuto", "Help", "Hilfe"},
    {"an", "sì", "on", "un"},
    {"aus", "no", "off", "aus"},
    {"Spiel starten", "Inizia", "Start game", "Lousgian"},
    {"Ton", "Suono", "Sound", "Ton"},
    {"Animationen", "Animazioni", "Animations", "Animationen"},
    {"Lebende Figuren", "Figure animate", "Animated figures", "Lebige Figurn"},
    {"Karten", "Carte", "Cards", "Kortn"},
    {"Rückseite", "Dorso", "Card back", "Ruckseitn"},
    {"Tisch", "Tavolo", "Table", "Tisch"},
    {"Speichern & beenden", "Salva ed esci", "Save and exit", "Speichern & aufhearn"},
    {"Neu starten", "Ricomincia", "Restart match", "Nei unfongen"},
    {"Hauptmenü", "Menu principale", "Main menu", "Hauptmenü"},
    {"Revanche", "Rivincita", "Rematch", "Revanche"},
    {"Einstellungen", "Impostazioni", "Settings", "Einstellungen"},
    {"Der Spielstand ist beschädigt\nund wurde entfernt.", "Il salvataggio è danneggiato\ned è stato rimosso.", "The saved game was damaged\nand has been removed.", "Der Spielstond isch kaputt\nund isch gelöscht."},
    {"Der Spielstand stammt aus einer\nanderen Version und wurde entfernt.", "Il salvataggio è di un'altra\nversione ed è stato rimosso.", "The saved game is from another\nversion and has been removed.", "Der Spielstond isch vo an ondern\nVersion und isch gelöscht."},
    {"Ohne SD-Karte kann nicht\ngespeichert werden.", "Senza scheda SD non si\npuò salvare.", "Saving needs an SD card.", "Ohne SD-Kortn konn man\nnit speichern."},
    {"Dein Name für Mehrspieler-Partien\nund Ergebnisse.", "Il tuo nome per il multigiocatore\ne i risultati.", "Your name for multiplayer games\nand results.", "Dei Nome fir Mehrspieler-Partien\nund Ergebnisse."},
    {"Wie gut die Computerspieler\nspielen.", "Quanto giocano bene\ni giocatori del computer.", "How well the computer\nplayers play.", "Wia guat di Computerspieler\nspieln."},
    {"Offen: alle kennen Schlag und Trumpf.\nBlind: nur die zwei Ansager.", "Aperto: tutti conoscono Schlag\ne briscola. Alla cieca: solo i due\nche li annunciano.", "Open: everyone knows Schlag and\ntrumps. Blind: only the two\nannouncers do.", "Offn: olle kennen Schlog und Trumpf.\nBlind: lei di zwoa Ansoger."},
    {"Wie schnell die Computerspieler\nziehen.", "Quanto velocemente giocano\ni giocatori del computer.", "How quickly the computer\nplayers move.", "Wia gschwind di Computerspieler\nziachn."},
    {"Automatisch oder erst nach A\nzum nächsten Stich.", "Passare alla presa seguente da\nsolo o dopo aver premuto A.", "Move on to the next trick by\nitself or after pressing A.", "Von selber oder erscht nach A\nzum nächstn Stich."},
    {"Tipps, Erklärungen und\nempfohlene Karten.", "Consigli, spiegazioni e\ncarte consigliate.", "Tips, explanations and\nrecommended cards.", "Tipps, Erklärungen und\nempfohlene Kortn."},
    {"Karten, Tisch, Sprache, Ton\nund Animationen wählen.", "Scegli carte, tavolo, lingua,\nsuono e animazioni.", "Choose cards, table, language,\nsound and animations.", "Kortn, Tisch, Sproch, Ton\nund Animationen aussuachn."},
    {"Los geht's!", "Si comincia!", "Let's play!", "Lous geats!"},
    {"Gespeichert.", "Salvato.", "Saved.", "Gspeichert."},
    {"Stiche", "Prese", "Tricks", "Stich"},
    {"noch {1}", "ancora {1}", "{1} to go", "no {1}"},
    {"Stiche dieser Runde", "Prese della mano", "Tricks this hand", "Stich vo der Rundn"},
    {"sticht", "prende", "wins", "sticht"},
    {"ja", "sì", "yes", "jo"},
    {"nein", "no", "no", "na"},
    {"Wer zuerst so viele Punkte hat,\ngewinnt die Partie. Üblich: 15.",
     "Vince chi arriva per primo\na questi punti. Di solito: 15.",
     "The first team to reach this\nscore wins. Usually 15.",
     "Wer zerscht so viel Punkte hot,\ngwinnt di Partie. Meistns 15."},
    {"Wird Trumpf ausgespielt, muss man\nTrumpf oder Schlag zugeben.\nRechter und Guater sind frei.",
     "Se esce briscola, bisogna\nrispondere con briscola o Schlag.\nRechter e Guater sono liberi.",
     "When trumps are led you must\nanswer with a trump or Schlag.\nRechter and Guater are exempt.",
     "Weard Trumpf ausgspielt, muaß man\nTrumpf oder Schlog zuagebn.\nRechter und Guater sein frei."},
    {"Der Trumpf über dem Schlag\nsticht sogar den Rechten.",
     "La briscola sopra lo Schlag\nbatte perfino il Rechter.",
     "The trump one rank above the\nSchlag beats even the Rechter.",
     "Der Trumpf iber in Schlog\nsticht sogor in Rechtn."},
    {"Partien", "Partite", "Matches", "Partien"},
    {"gewonnen", "vinte", "won", "gwunnen"},
    {"Ergebnis wird geprüft ...", "Verifica del risultato ...", "Checking the result ...",
     "Ergebnis werd kontrolliert ..."},
    {"Ergebnis bestätigt", "Risultato confermato", "Result confirmed", "Ergebnis passt"},
    {"Ergebnis nicht bestätigt", "Risultato non confermato", "Result not confirmed", "Ergebnis passt nit"},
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
