#include "help_strings.hpp"

#include <array>

namespace kortnen {

namespace {

constexpr int kLanguages = static_cast<int>(Language::Count);
using Row = std::array<std::string_view, kLanguages>;

// Order follows `Help`. Columns: German, Italian, English, South Tyrolean.
constexpr std::array<Row, static_cast<int>(Help::Count)> kHelp{{
    {"{1} {2}", "{2} di {1}", "{2} of {1}", "{1} {2}"},
    // Phases
    {"Du sagst den Schlag an: einen Kartenwert. Alle Karten dieses Werts werden stark.",
     "Tu scegli lo Schlag: un valore. Tutte le carte di quel valore diventano forti.",
     "You call the Schlag: a card rank. All cards of that rank become strong.",
     "Du sogsch in Schlog un: an Kortnwert. Olle Kortn mit dem Wert wearn stork."},
    {"{1} sagt den Schlag an.", "{1} sceglie lo Schlag.", "{1} calls the Schlag.", "{1} sogt in Schlog un."},
    {"Du sagst Trumpf an: eine Farbe, die alle anderen Farben sticht.",
     "Tu scegli la briscola: un seme che batte tutti gli altri.",
     "You call trumps: a suit that beats all other suits.",
     "Du sogsch Trumpf un: a Forb, de olle ondern sticht."},
    {"{1} sagt Trumpf an.", "{1} sceglie la briscola.", "{1} calls trumps.", "{1} sogt Trumpf un."},
    {"Spiel eine Karte. Das Team mit zuerst 3 Stichen gewinnt die Runde.",
     "Gioca una carta. La squadra che fa prima 3 prese vince la mano.",
     "Play a card. The first team to win 3 tricks wins the hand.",
     "Spiel a Kortn. Wer zerscht 3 Stich hot, gwinnt di Rundn."},
    {"{1} ist am Zug.", "Tocca a {1}.", "It is {1}'s turn.", "{1} isch dran."},
    {"Die Gegner bieten. Halten: weiter um {1}. Gehen: sie bekommen {2}.",
     "Gli avversari rilanciano. Tengo: si gioca per {1}. Lascio: prendono {2}.",
     "The others raise. Hold: play on for {1}. Fold: they score {2}.",
     "Di ondern biatn. Holtn: weiter um {1}. Gian: sui kriagn {2}."},
    {"Es gehen die Vier! Halten: um 4 spielen. Gehen: die Gegner bekommen {1}.",
     "Si gioca per 4! Tengo: si gioca per 4. Lascio: gli avversari prendono {1}.",
     "The four are on! Hold: play for 4. Fold: the others score {1}.",
     "Es gian di Vier! Holtn: um 4 spieln. Gian: di ondern kriagn {1}."},
    {"{1} muss entscheiden: halten oder gehen.", "{1} deve decidere: tenere o lasciare.",
     "{1} must decide: hold or fold.", "{1} muaß entscheidn: holtn oder gian."},
    // Advice
    {"Tipp: Weli. Als Schlag ist er die höchste Karte.", "Consiglio: Weli. Come Schlag è la carta più alta.",
     "Tip: Weli. As Schlag it is the top card.", "Tipp: Weli. Als Schlog isch er di hechste Kortn."},
    {"Tipp: {1}. Du hast {2} davon: Rechter und Blinde.", "Consiglio: {1}. Ne hai {2}: Rechter e Blinde.",
     "Tip: {1}. You hold {2}: Rechter and Blinde.", "Tipp: {1}. Du hosch {2} dervun: Rechter und Blinde."},
    {"Tipp: {1}. Diese Karte wird ein starker Schlag.", "Consiglio: {1}. Questa carta diventa uno Schlag forte.",
     "Tip: {1}. That card becomes a strong Schlag.", "Tipp: {1}. De Kortn weard a storker Schlog."},
    {"Tipp: {1}. Damit wird dein Schlag zum Rechten.", "Consiglio: {1}. Così il tuo Schlag diventa Rechter.",
     "Tip: {1}. It makes your Schlag card the Rechter.", "Tipp: {1}. Domit weard dei Schlog zum Rechtn."},
    {"Tipp: {1}. Dann hältst du den Guater.", "Consiglio: {1}. Così hai il Guater.",
     "Tip: {1}. Then you hold the Guater.", "Tipp: {1}. Nor hosch du in Guater."},
    {"Tipp: {1}. Davon hast du die meisten Karten.", "Consiglio: {1}. Ne hai più carte.",
     "Tip: {1}. You hold the most cards of it.", "Tipp: {1}. Dervun hosch di meistn Kortn."},
    {"Tipp: {1}. Keine Karte kann sie mehr stechen.", "Consiglio: {1}. Nessuna carta può più batterla.",
     "Tip: {1}. No card left can beat it.", "Tipp: {1}. Koane Kortn konn sie mehr stechn."},
    {"Tipp: {1}. Halte deine guten Karten zurück.", "Consiglio: {1}. Tieni le carte buone per dopo.",
     "Tip: {1}. Keep your good cards for later.", "Tipp: {1}. Hebb di guatn Kortn zrugg."},
    {"Tipp: {1}. Dein Partner hat den Stich schon.", "Consiglio: {1}. Il compagno prende già.",
     "Tip: {1}. Your partner is already winning.", "Tipp: {1}. Dei Partner hot in Stich schun."},
    {"Tipp: {1}. Sie sticht die bisher beste Karte.", "Consiglio: {1}. Batte la carta migliore.",
     "Tip: {1}. It beats the best card so far.", "Tipp: {1}. Sie sticht di beste Kortn bisher."},
    {"Tipp: {1}. Stechen geht nicht, gib die schwächste.", "Consiglio: {1}. Non puoi prendere: dai la più bassa.",
     "Tip: {1}. You can't win it: give your weakest.", "Tipp: {1}. Stechn geat nit, gib di schwächste."},
    {"Tipp: {1}. Trumpf ist ausgespielt: zugeben!", "Consiglio: {1}. È uscita briscola: rispondi!",
     "Tip: {1}. Trumps were led: you must answer.", "Tipp: {1}. Trumpf isch ausgspielt: zuagebn!"},
    {"Tipp: Bieten! Du hast {1} sichere Stiche.", "Consiglio: rilancia! Hai {1} prese sicure.",
     "Tip: raise! You hold {1} sure tricks.", "Tipp: Biatn! Du hosch {1} sichere Stich."},
    {"Bieten (X): um 1 mehr. Gehen die Gegner, bekommt ihr {1}.",
     "Rilancio (X): +1. Se lasciano, prendete {1}.",
     "Raise (X): worth 1 more. If they fold, you score {1}.",
     "Biatn (X): um 1 mehr. Gian di ondern, kriagts ihr {1}."},
    {"Tipp: Halten. Deine Karten sind stark genug.", "Consiglio: tieni. Le tue carte bastano.",
     "Tip: hold. Your cards are strong enough.", "Tipp: Holtn. Dei Kortn sein stork gnua."},
    {"Tipp: Halten. Mit Trumpf und Schlag hast du Chancen.", "Consiglio: tieni. Con briscole e Schlag hai chance.",
     "Tip: hold. With trumps and Schläge you have a chance.", "Tipp: Holtn. Mit Trumpf und Schlog hosch Chancen."},
    {"Tipp: Gehen. Verlieren würde mehr kosten.", "Consiglio: lascia. Perdere costerebbe di più.",
     "Tip: fold. Losing would cost more.", "Tipp: Gian. Verliern tat mehr kostn."},
    // Tricks
    {"{1} sticht mit dem Guater, der höchsten Karte.", "{1} prende col Guater, la carta più alta.",
     "{1} wins with the Guater, the top card.", "{1} sticht mitn Guater, der hechstn Kortn."},
    {"{1} sticht mit dem Rechten.", "{1} prende col Rechter.", "{1} wins with the Rechter.",
     "{1} sticht mitn Rechtn."},
    {"{1} sticht mit einem Blinden (Schlag).", "{1} prende con un Blinder (Schlag).",
     "{1} wins with a Blinder (Schlag).", "{1} sticht mit an Blindn (Schlog)."},
    {"{1} sticht: der erste Blinde gewinnt.", "{1} prende: vince il primo Blinder.",
     "{1} wins: the first Blinder played wins.", "{1} sticht: der erste Blinde gwinnt."},
    {"{1} sticht mit dem höchsten Trumpf.", "{1} prende con la briscola più alta.",
     "{1} wins with the highest trump.", "{1} sticht mitn hechstn Trumpf."},
    {"{1} sticht: höchste Karte der ausgespielten Farbe.", "{1} prende: carta più alta del seme di uscita.",
     "{1} wins: highest card of the suit led.", "{1} sticht: hechste Kortn vo dor ausgspieltn Forb."},
    // Card roles
    {"Guater: die höchste Karte.", "Guater: la carta più alta.", "Guater: the top card.",
     "Guater: di hechste Kortn."},
    {"Rechter: nur der Guater ist höher.", "Rechter: solo il Guater è più alto.",
     "Rechter: only the Guater is higher.", "Rechter: lei der Guater isch hecher."},
    {"Rechter: die höchste Karte.", "Rechter: la carta più alta.", "Rechter: the top card.",
     "Rechter: di hechste Kortn."},
    {"Blinder: schlägt jeden Trumpf.", "Blinder: batte ogni briscola.", "Blinder: beats every trump.",
     "Blinder: schlog jedn Trumpf."},
    {"Trumpf: sticht jede andere Farbe.", "Briscola: batte ogni altro seme.", "Trump: beats every other suit.",
     "Trumpf: sticht jede ondere Forb."},
    {"Sticht nur, wenn ihre Farbe ausgespielt ist.", "Prende solo se il suo seme è uscito.",
     "Wins only if its suit was led.", "Sticht lei, wenn ihre Forb ausgspielt isch."},
    {"Nicht erlaubt: Trumpf ist ausgespielt.", "Non permesso: è uscita briscola.", "Not allowed: trumps were led.",
     "Nit derlabt: Trumpf isch ausgspielt."},
    {"Nochmal tippen zum Ausspielen.", "Tocca di nuovo per giocarla.", "Tap again to play it.",
     "Nomol tippn zum Ausspieln."},
    // Tips
    {"Tipp", "Consiglio", "Tip", "Tipp"},
    {"Du spielst mit {1} gegen {2}. Partner sitzen sich gegenüber. Rot seid ihr, blau die Gegner.",
     "Giochi con {1} contro {2}. I compagni stanno di fronte. Rossi siete voi, blu gli avversari.",
     "You play with {1} against {2}. Partners sit opposite. Red is your team, blue the others.",
     "Du spielsch mit {1} gegn {2}. Partner sitzn sich gegnüber. Rot seids ihr, blau di ondern."},
    {"Der Kartenstapel zeigt den Geber. Er sagt Trumpf an, sein linker Nachbar den Schlag.",
     "Il mazzo indica chi dà le carte. Sceglie la briscola, il vicino a sinistra lo Schlag.",
     "The little deck marks the dealer. The dealer calls trumps, the player on the left the Schlag.",
     "Der Kortnstopl zoagt in Geber. Er sogt Trumpf un, sei linker Nochber in Schlog."},
    {"Wähle eine Handkarte. Ihr Wert wird Schlag. Bestätige mit A oder tippe zweimal. Die Karte bleibt auf der Hand.",
     "Scegli una carta in mano. Il valore diventa lo Schlag. Conferma con A o due tocchi. Tieni la carta.",
     "Choose a card for its rank. Confirm with A or tap twice. That rank is the Schlag. You keep the card.",
     "Suach a Kortn aus. Ihr Wert weard Schlog. Mit A oder zwoamol tippen bestätign. Du beholtsch die Kortn."},
    {"Wähle eine Handkarte für die Trumpffarbe. Nach dem Bestätigen zeigt ihr euch kurz eure beiden Karten.",
     "Scegli una carta per il seme di briscola. Dopo la conferma vedrete per poco la carta scelta dall'altro.",
     "Choose a card for its trump suit. After both calls, each caller briefly sees the other player's card.",
     "Nimm a Kortn fir die Trumpfforb. Wenn beide bestätigt hobn, zoagts enk kurz die Kortn."},
    {"Wer zuerst 3 Stiche macht, gewinnt. Farbe bedienen muss man nicht, nur Trumpf zugeben.",
     "Chi fa prima 3 prese vince. Non serve rispondere al seme, solo alla briscola.",
     "First to 3 tricks wins. You need not follow suit, only answer trumps.",
     "Wer zerscht 3 Stich mocht, gwinnt. Forb muasch nit bedienen, lei Trumpf zuagebn."},
    {"Reihenfolge: Guater > Rechter > Blinde > Trumpf > ausgespielte Farbe. START zeigt sie jederzeit.",
     "Ordine: Guater > Rechter > Blinde > briscola > seme di uscita. START la mostra.",
     "Order: Guater > Rechter > Blinde > trumps > suit led. START shows it any time.",
     "Reihnfolge: Guater > Rechter > Blinde > Trumpf > ausgspielte Forb. START zoagt sie."},
    {"Bieten erhöht den Wert der Runde. Die Gegner halten (weiterspielen) oder gehen (aufgeben).",
     "Rilanciare alza il valore. Gli avversari tengono (continuano) o lasciano (si arrendono).",
     "Raising makes the hand worth more. The others hold (play on) or fold (give up).",
     "Biatn mocht di Rundn mehr wert. Di ondern holtn (weiterspieln) oder gian (aufgebn)."},
    {"Ein Team ist kurz vor dem Ziel und weit vorn: diese Runde zählt 4, außer es geht.",
     "Una squadra è quasi alla fine e molto avanti: la mano vale 4, se non lascia.",
     "One team is near the goal and far ahead: this hand is worth 4 unless they fold.",
     "A Team isch kurz vorm Ziel und weit vorn: de Rundn zählt 4, außer es geat."},
    {"Eine Runde bringt 2 Punkte, mit Bieten mehr. Wer zuerst {1} Punkte hat, gewinnt die Partie.",
     "Una mano vale 2 punti, con i rilanci di più. Chi arriva a {1} vince la partita.",
     "A hand scores 2 points, more after raising. First to {1} points wins the match.",
     "A Rundn bringt 2 Punkte, mit Biatn mehr. Wer zerscht {1} hot, gwinnt di Partie."},
    {"Du hast abgehoben und unten {1} gesehen. Diese Karte ist nicht im Spiel.",
     "Hai alzato e visto in fondo {1}. Quella carta non è in gioco.",
     "You cut and saw {1} at the bottom. That card is out of play.",
     "Du hosch obghebt und untn {1} gsechn. De Kortn isch nit im Spiel."},
    {"Hilfe", "Aiuto", "Help", "Hilfe"},
    {"Tipp", "Consiglio", "Tip", "Tipp"},
    {"Hilfe: an", "Aiuto: sì", "Help: on", "Hilfe: un"},
    {"Hilfe: aus", "Aiuto: no", "Help: off", "Hilfe: aus"},
    {"Runde aufgeben", "Arrendersi", "Give up hand", "Rundn aufgebn"},
    {"Blind: Schlag und Trumpf kennst du nicht. Achte, wer womit sticht.",
     "Alla cieca: non conosci Schlag e briscola. Guarda chi prende e con cosa.",
     "Blind: you don't know Schlag and trumps. Watch who wins with what.",
     "Blind: Schlog und Trumpf kennsch nit. Schaug, wer mit wos sticht."},
    {"{1} gewinnt den Stich.", "{1} prende.", "{1} wins the trick.", "{1} gwinnt in Stich."},
    {"Angesagt!", "Annunciato!", "Called!", "Ungsogt!"},
    // Requests between the announcers
    {"{1} fragt um Bessere: ihr zwei Ansager bekommt neue Karten.",
     "{1} chiede carte migliori: carte nuove per voi due che annunciate.",
     "{1} asks for better cards: new cards for you two announcers.",
     "{1} frogt um Bessere: ihr zwoa Ansoger kriagts nuie Kortn."},
    {"{1} will Schlagtausch: dann sagst du {2} an.", "{1} vuole lo scambio: poi tu scegli {2}.",
     "{1} wants to swap: then you call {2}.", "{1} will Schlogtausch: nor sogsch du {2} un."},
    {"{1} überlegt, ob das passt.", "{1} decide se va bene.", "{1} is deciding.", "{1} studiert, ob des passt."},
    {"Tipp: Bessere! Deine Karten sind schwach.", "Consiglio: carte migliori! Le tue sono deboli.",
     "Tip: better cards! Yours are weak.", "Tipp: Bessere! Dei Kortn sein schwoch."},
    {"Tipp: Schlagtausch! Die andere Ansage passt dir besser.", "Consiglio: scambio! L'altro annuncio ti conviene.",
     "Tip: swap! The other call suits you better.", "Tipp: Schlogtausch! Di ondere Ansog passt dir besser."},
    {"Tipp: Passt! Das hilft auch dir.", "Consiglio: va bene! Aiuta anche te.", "Tip: fine! It helps you, too.",
     "Tipp: Passt! Des hilft dir a."},
    {"Tipp: Nein. So stehst du besser da.", "Consiglio: no. Così stai meglio.", "Tip: no. You are better off as it is.",
     "Tipp: Na. Asou steasch besser do."},
    {"Tipp: Weli. Als Schlag ist er der Rechte.", "Consiglio: Weli. Come Schlag è il Rechter.",
     "Tip: Weli. As Schlag it is the Rechter.", "Tipp: Weli. Als Schlog isch er der Rechte."},
    {"Vor dem Ansagen kannst du fragen: Bessere (X) = neue Karten für beide Ansager, Schlagtausch (Y) = ihr tauscht Schlag und Trumpf.",
     "Prima di annunciare puoi chiedere: carte migliori (X) per voi due, o scambio (Y) di Schlag e briscola.",
     "Before you call you may ask: better cards (X) for both announcers, or a swap (Y) of Schlag and trumps.",
     "Vorn Ansogn konnsch frogn: Bessere (X) = nuie Kortn fir olle zwoa Ansoger, Schlogtausch (Y) = ihr tauschts Schlog und Trumpf."},
}};

}  // namespace

std::string_view help(Language lang, Help h) {
    return kHelp[static_cast<std::size_t>(h)][static_cast<std::size_t>(lang)];
}

std::string format(std::string_view text, std::string_view a, std::string_view b) {
    std::string out;
    out.reserve(text.size() + a.size() + b.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '{' && i + 2 < text.size() && text[i + 2] == '}') {
            if (text[i + 1] == '1') {
                out += a;
                i += 2;
                continue;
            }
            if (text[i + 1] == '2') {
                out += b;
                i += 2;
                continue;
            }
        }
        out += text[i];
    }
    return out;
}

}  // namespace kortnen
