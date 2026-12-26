#include "tutorial.hpp"

#include <array>

namespace kortnen {

using cards::Card;
using cards::Rank;
using cards::Suit;
using stubn::ui::CoachMessage;
using stubn::ui::Highlight;
using namespace wattn;

namespace {

constexpr Card C(Suit s, Rank r) { return {s, r}; }
constexpr Suit H = Suit::Herz, S = Suit::Schelln, L = Suit::Laab, E = Suit::Oachl;

// Lesson texts. Columns: German, Italian, English, South Tyrolean.
enum class T {
    Title,
    Welcome,
    Teams,
    Dealer,
    Schlag,
    Ranking,
    Weli,
    Lead,
    Zugeben,
    Blind,
    BlindWon,
    Partner,
    HandWon,
    Score,
    YouDeal,
    Trump,
    Raise,
    BeatBlind,
    Guater,
    Last,
    Finish,
    InstrSchlag,
    InstrTrump,
    InstrPlay,
    InstrHold,
    Count
};

constexpr int kLanguages = static_cast<int>(Language::Count);
using Row = std::array<std::string_view, kLanguages>;

constexpr std::array<Row, static_cast<int>(T::Count)> kText{{
    {"Watten lernen", "Impara Watten", "Learn Wattn", "Wattn lernen"},
    {"Servus! Wir spielen eine kurze Partie bis 5 Punkte. Ich erkläre alles genau dann, wenn es wichtig wird.",
     "Ciao! Giochiamo una breve partita a 5 punti. Ti spiego tutto proprio quando serve.",
     "Hello! We'll play a short match to 5 points. I'll explain each thing right when it matters.",
     "Servus! Miar spieln a kurze Partie bis 5 Punkte. I derklär olls, wenn's wichtig weard."},
    {"Watten spielen zwei Teams zu zweit. Moidl sitzt dir gegenüber: sie ist deine Partnerin (rot). Luis und Sepp spielen gegen euch (blau).",
     "A Watten giocano due squadre da due. Moidl è di fronte a te: è la tua compagna (rosso). Luis e Sepp giocano contro (blu).",
     "Watten is played by two teams of two. Moidl sits opposite: she is your partner (red). Luis and Sepp play against you (blue).",
     "Wattn spieln zwoa Teams zu zwoat. Moidl sitzt dir gegnüber: sie isch dei Partnerin (rot). Luis und Sepp spieln gegn enk (blau)."},
    {"Sepp hat gegeben (Kartenstapel): jeder hat 5 Karten. Der Geber sagt Trumpf an, sein linker Nachbar den Schlag. Das bist du!",
     "Sepp ha dato le carte (mazzo): 5 a testa. Chi dà sceglie la briscola, il vicino a sinistra lo Schlag. Sei tu!",
     "Sepp dealt (little deck): everyone has 5 cards. The dealer calls trumps, the player on the left calls the Schlag. That's you!",
     "Sepp hot gebn (Kortnstopl): jeder hot 5 Kortn. Der Geber sogt Trumpf un, sei linker Nochber in Schlog. Des bisch du!"},
    {"Der Schlag ist ein Kartenwert, z.B. König. Alle Karten dieses Werts werden sehr stark. Du hast zwei Könige: sag König!",
     "Lo Schlag è un valore, es. Re. Tutte le carte di quel valore diventano fortissime. Hai due Re: scegli Re!",
     "The Schlag is a card rank, e.g. King. All cards of that rank become very strong. You hold two Kings: call King!",
     "Der Schlog isch a Kortnwert, z.B. Kini. Olle Kortn mit dem Wert wearn sauber stork. Du hosch zwoa Kini: sog Kini!"},
    {"Sepp sagt Herz. Jetzt steht die Reihenfolge fest: Guater = Herz Ass (die höchste), Rechter = Herz König (deiner!), Blinde = die anderen Könige, dann die übrigen Herz.",
     "Sepp sceglie Cuori. Ora l'ordine è: Guater = Asso di Cuori (la più alta), Rechter = Re di Cuori (tuo!), Blinde = gli altri Re, poi le altre Cuori.",
     "Sepp calls Hearts. Now the order is set: Guater = Ace of Hearts (highest), Rechter = King of Hearts (yours!), Blinde = the other Kings, then the other Hearts.",
     "Sepp sogt Herz. Iatz steat di Reihnfolge: Guater = Herz Ass (di hechste), Rechter = Herz Kini (deiner!), Blinde = di ondern Kini, nor di übrign Herz."},
    {"Sonderkarte Weli (Schell 6): sagt man ihn als Schlag an, ist er die höchste Karte. Mit START siehst du die Reihenfolge jederzeit.",
     "Carta speciale Weli (Sonagli 6): se lo scegli come Schlag è la carta più alta. Con START vedi l'ordine quando vuoi.",
     "Special card Weli (bells 6): called as Schlag it becomes the top card. Press START to see the order any time.",
     "Sonderkortn Weli (Schell 6): sogsch'n als Schlog un, isch er di hechste Kortn. Mit START siechsch di Reihnfolge."},
    {"Du spielst aus. Wer zuerst 3 Stiche macht, gewinnt die Runde. Spiel den Rechten: nur der Guater ist höher. Tippe zweimal darauf oder drücke A.",
     "Inizi tu. Chi fa prima 3 prese vince la mano. Gioca il Rechter: solo il Guater è più alto. Toccalo due volte o premi A.",
     "You lead. The first team to take 3 tricks wins the hand. Play the Rechter: only the Guater is higher. Tap it twice or press A.",
     "Du spielsch aus. Wer zerscht 3 Stich mocht, gwinnt di Rundn. Spiel in Rechtn: lei der Guater isch hecher. Zwoamol tippn oder A."},
    {"Trumpf wurde ausgespielt: wer Trumpf hat, muss Trumpf zugeben. Moidl behielt den Guater, der muss nie zugegeben werden. Dein Stich!",
     "È uscita briscola: chi ne ha deve rispondere. Moidl ha tenuto il Guater, che non si deve mai dare. Presa tua!",
     "Trumps were led: whoever holds a trump must answer with one. Moidl kept the Guater, which never has to be given. Your trick!",
     "Trumpf isch ausgspielt: wer Trumpf hot, muaß zuagebn. Moidl hot in Guater bholtn, den muasch nia zuagebn. Dei Stich!"},
    {"Dein Laab König ist ein Blinder: ein Schlag in einer anderen Farbe. Blinde schlagen jeden Trumpf. Spiel ihn!",
     "Il tuo Re di Foglie è un Blinder: uno Schlag di un altro seme. I Blinde battono ogni briscola. Giocalo!",
     "Your King of Leaves is a Blinder: a Schlag in another suit. Blinde beat every trump. Play it!",
     "Dei Laab Kini isch a Blinder: a Schlog in an ondern Forb. Blinde schlogn jedn Trumpf. Spiel'n!"},
    {"Sepp warf Herz 10, aber ein Blinder sticht jeden Trumpf. Ihr habt 2 Stiche: siehe die Punkte oben links.",
     "Sepp ha giocato il 10 di Cuori, ma un Blinder batte ogni briscola. Avete 2 prese: guarda in alto a sinistra.",
     "Sepp played the 10 of Hearts, but a Blinder beats every trump. You have 2 tricks: see the dots top left.",
     "Sepp hot Herz 10 gworfn, ober a Blinder sticht jedn Trumpf. Ihr hobs 2 Stich: schaug obn links."},
    {"Noch ein Stich fehlt. Spiel Eichel 7: vielleicht sticht deine Partnerin. Farbe bedienen muss man beim Watten nicht.",
     "Manca una presa. Gioca il 7 di Ghiande: forse prende la tua compagna. Non serve rispondere al seme.",
     "One more trick needed. Play the 7 of Acorns: maybe your partner wins it. In Watten you need not follow suit.",
     "Oan Stich brauchts no. Spiel Oachl 7: vielleicht sticht dei Partnerin. Forb bedienen muasch nit."},
    {"Moidl sticht mit dem Guater. 3 Stiche: ihr gewinnt die Runde!",
     "Moidl prende col Guater. 3 prese: la mano è vostra!",
     "Moidl wins with the Guater. 3 tricks: your team wins the hand!",
     "Moidl sticht mitn Guater. 3 Stich: ihr gwinnts di Rundn!"},
    {"Eine Runde bringt 2 Punkte. Normal spielt man bis 15, hier bis 5. Jetzt gibt der Nächste links: du.",
     "Una mano vale 2 punti. Di solito si gioca a 15, qui a 5. Ora dà le carte il prossimo a sinistra: tu.",
     "A hand scores 2 points. Normally you play to 15, here to 5. Now the next player on the left deals: you.",
     "A Rundn bringt 2 Punkte. Normal spielt man bis 15, do bis 5. Iatz gip der Nächste links: du."},
    {"Du bist Geber. Luis links von dir sagt den Schlag an, dann sagst du Trumpf an.",
     "Ora dai tu le carte. Luis alla tua sinistra sceglie lo Schlag, poi tu la briscola.",
     "You are the dealer. Luis on your left calls the Schlag, then you call trumps.",
     "Du bisch Geber. Luis links vo dir sogt in Schlog un, nor sogsch du Trumpf un."},
    {"Luis sagt Ober. Wähle Trumpf so, dass deine Karten stark werden: mit Eichel wird dein Eichel Ober zum Rechten und Eichel König zum Guater!",
     "Luis sceglie Ober. Scegli la briscola che rende forti le tue carte: con Ghiande il tuo Ober diventa Rechter e il Re il Guater!",
     "Luis calls Ober. Pick trumps that make your cards strong: with Acorns your Ober becomes the Rechter and your King the Guater!",
     "Luis sogt Ober. Nimm in Trumpf, wo dei Kortn stork wearn: mit Oachl weard dei Ober zum Rechtn und der Kini zum Guater!"},
    {"Sepp bietet: die Runde soll 3 statt 2 Punkte zählen. Halten heißt um 3 weiterspielen, Gehen heißt aufgeben: dann bekämen sie 2. Mit Guater und Rechtem: halte!",
     "Sepp rilancia: la mano vale 3 invece di 2. Tenere significa giocare per 3, lasciare significa arrendersi: prenderebbero 2. Con Guater e Rechter: tieni!",
     "Sepp raises: the hand should be worth 3 instead of 2. Hold means play on for 3, fold means give up: they would score 2. With Guater and Rechter: hold!",
     "Sepp biatet: di Rundn soll 3 statt 2 zähln. Holtn hoaßt um 3 weiterspieln, Gian hoaßt aufgebn: nor kriagatn sui 2. Mit Guater und Rechtn: holtn!"},
    {"Luis spielt einen Blinden (Herz Ober). Blinde schlagen Trümpfe, aber nicht Rechten und Guater. Stich mit deinem Rechten!",
     "Luis gioca un Blinder (Ober di Cuori). I Blinde battono le briscole, ma non Rechter e Guater. Prendi col tuo Rechter!",
     "Luis plays a Blinder (Ober of Hearts). Blinde beat trumps, but not the Rechter and Guater. Win it with your Rechter!",
     "Luis spielt an Blindn (Herz Ober). Blinde schlogn Trümpf, ober nit Rechtn und Guater. Stich mit deim Rechtn!"},
    {"Den Guater kann keine Karte schlagen. Spiel ihn aus: alle mit Trumpf müssen zugeben.",
     "Nessuna carta batte il Guater. Giocalo: chi ha briscola deve rispondere.",
     "No card beats the Guater. Lead it: everyone holding trumps must answer.",
     "In Guater konn koa Kortn schlogn. Spiel'n aus: olle mit Trumpf miassn zuagebn."},
    {"Spiel Eichel 8. Moidl hat noch Trumpf und hilft dir.",
     "Gioca l'8 di Ghiande. Moidl ha ancora briscola e ti aiuta.",
     "Play the 8 of Acorns. Moidl still has a trump and will help you.",
     "Spiel Oachl 8. Moidl hot no Trumpf und hilft dir."},
    {"Geschafft: 3 Punkte für diese Runde, 5 gesamt, die Partie ist gewonnen! Im Spiel zeigt START die Kartenreihenfolge und ? erklärt jede Lage. Viel Spaß beim Watten!",
     "Fatto: 3 punti per questa mano, 5 in totale, partita vinta! In gioco START mostra l'ordine delle carte e ? spiega ogni situazione. Buon divertimento!",
     "Done: 3 points for this hand, 5 in total, match won! In a game START shows the card order and ? explains every situation. Have fun playing Watten!",
     "Gschofft: 3 Punkte fir de Rundn, 5 insgesomt, di Partie isch gwunnen! Im Spiel zoagt START di Reihnfolge und ? derklärt olls. Viel Spaß!"},
    {"Sag den Schlag an: {1}", "Scegli lo Schlag: {1}", "Call the Schlag: {1}", "Sog in Schlog un: {1}"},
    {"Sag Trumpf an: {1}", "Scegli la briscola: {1}", "Call trumps: {1}", "Sog Trumpf un: {1}"},
    {"Spiel {1} (zweimal tippen oder A).", "Gioca {1} (tocca due volte o A).", "Play {1} (tap twice or A).",
     "Spiel {1} (zwoamol tippn oder A)."},
    {"Halten!", "Tieni!", "Hold!", "Holtn!"},
}};

std::string text(Language lang, T t) {
    return std::string(kText[static_cast<std::size_t>(t)][static_cast<std::size_t>(lang)]);
}

CoachMessage msg(Language lang, T t, std::optional<Highlight> h = std::nullopt) {
    return {text(lang, T::Title), text(lang, t), h};
}

LogEntry E_(int seat, Action a) { return {static_cast<std::int8_t>(seat), a}; }

// Positions (indices into the script) where the player decides.
constexpr std::size_t kSchlag = 0, kLead = 2, kBlind = 6, kPartner = 10;
constexpr std::size_t kTrump = 16, kHold = 18, kBeatBlind = 22, kGuater = 23, kLast = 27;

}  // namespace

MatchSetup Tutorial::setup() {
    MatchSetup s;
    s.rules.targetScore = kTargetScore;
    // The lessons are about calling and playing: no requests in between.
    s.rules.schlagSwap = s.rules.betterCards = false;
    s.seed = 1;
    s.firstDealer = 3;  // Sepp deals first, so the player calls the Schlag
    s.seats = {SeatKind::Human, SeatKind::Human, SeatKind::Human, SeatKind::Human};  // all moves are scripted
    s.deals = {
        Deal{{{C(H, Rank::Koenig), C(L, Rank::Koenig), C(H, Rank::Nine), C(E, Rank::Seven), C(S, Rank::Eight)},
              {C(E, Rank::Eight), C(L, Rank::Ass), C(E, Rank::Ober), C(S, Rank::Ten), C(L, Rank::Nine)},
              {C(H, Rank::Seven), C(H, Rank::Ass), C(E, Rank::Nine), C(L, Rank::Seven), C(S, Rank::Unter)},
              {C(H, Rank::Eight), C(H, Rank::Ten), C(S, Rank::Ass), C(L, Rank::Ober), C(E, Rank::Ten)}}},
        Deal{{{C(E, Rank::Ober), C(E, Rank::Koenig), C(E, Rank::Eight), C(S, Rank::Seven), C(L, Rank::Ten)},
              {C(H, Rank::Ober), C(H, Rank::Nine), C(L, Rank::Ass), C(S, Rank::Nine), C(H, Rank::Unter)},
              {C(E, Rank::Ass), C(L, Rank::Koenig), C(H, Rank::Seven), C(S, Rank::Ober), C(E, Rank::Ten)},
              {C(L, Rank::Ober), C(H, Rank::Ass), C(H, Rank::Koenig), C(S, Rank::Ass), C(L, Rank::Eight)}}},
    };
    return s;
}

const std::vector<LogEntry>& Tutorial::script() {
    static const std::vector<LogEntry> kScript = {
        // Hand 1: Sepp (3) deals, the player (0) calls the Schlag.
        E_(0, Action::schlag(C(H, Rank::Koenig))), E_(3, Action::trump(C(H, Rank::Eight))),
        E_(0, Action::play(C(H, Rank::Koenig))), E_(1, Action::play(C(E, Rank::Eight))),
        E_(2, Action::play(C(H, Rank::Seven))), E_(3, Action::play(C(H, Rank::Eight))),
        E_(0, Action::play(C(L, Rank::Koenig))), E_(1, Action::play(C(L, Rank::Ass))),
        E_(2, Action::play(C(E, Rank::Nine))), E_(3, Action::play(C(H, Rank::Ten))),
        E_(0, Action::play(C(E, Rank::Seven))), E_(1, Action::play(C(E, Rank::Ober))),
        E_(2, Action::play(C(H, Rank::Ass))), E_(3, Action::play(C(L, Rank::Ober))),
        // Hand 2: the player deals and calls trumps; Sepp raises.
        E_(LogEntry::kNextHand, Action::accept()),
        E_(1, Action::schlag(C(H, Rank::Ober))), E_(0, Action::trump(C(E, Rank::Ober))),
        E_(3, Action::raise()), E_(0, Action::accept()),
        E_(1, Action::play(C(H, Rank::Ober))), E_(2, Action::play(C(L, Rank::Koenig))),
        E_(3, Action::play(C(L, Rank::Ober))), E_(0, Action::play(C(E, Rank::Ober))),
        E_(0, Action::play(C(E, Rank::Koenig))), E_(1, Action::play(C(H, Rank::Nine))),
        E_(2, Action::play(C(E, Rank::Ten))), E_(3, Action::play(C(L, Rank::Eight))),
        E_(0, Action::play(C(E, Rank::Eight))), E_(1, Action::play(C(H, Rank::Unter))),
        E_(2, Action::play(C(E, Rank::Ass))), E_(3, Action::play(C(H, Rank::Koenig))),
    };
    return kScript;
}

Tutorial::Tutorial() { start(); }

void Tutorial::start() { match_.emplace(setup()); }

void Tutorial::submit(const Action& action) {
    const auto& s = script();
    const std::size_t i = match_->log().size();
    if (i < s.size() && s[i].seat == 0) {
        const Action& want = s[i].action;
        const bool same = want.kind == action.kind &&
                          (want.kind != Action::Kind::Play || want.card == action.card) &&
                          (want.kind != Action::Kind::AnnounceSchlag || want.rank == action.rank) &&
                          (want.kind != Action::Kind::AnnounceTrump || want.suit == action.suit);
        if (same) match_->submit(0, action);
    }
}

void Tutorial::advanceHand() {
    const auto& s = script();
    const std::size_t i = match_->log().size();
    if (i < s.size() && s[i].seat == LogEntry::kNextHand) match_->nextHand();
}

void Tutorial::update() {
    // The other players make their scripted moves; the table screen shows
    // them at a human pace.
    const auto& s = script();
    while (match_->log().size() < s.size()) {
        const LogEntry& e = s[match_->log().size()];
        if (e.seat == 0 || e.seat == LogEntry::kNextHand) break;
        if (!match_->submit(e.seat, e.action)) break;
    }
}

std::optional<Action> Tutorial::required(const Game&, int) const {
    const auto& s = script();
    const std::size_t i = match_->log().size();
    if (i < s.size() && s[i].seat == 0) return s[i].action;
    return std::nullopt;
}

std::string Tutorial::instruction(const Game&, int, Language lang) const {
    auto req = required(match_->game(), 0);
    if (!req) return {};
    switch (req->kind) {
        case Action::Kind::AnnounceSchlag: return format(text(lang, T::InstrSchlag), rankName(lang, req->rank));
        case Action::Kind::AnnounceTrump: return format(text(lang, T::InstrTrump), suitName(lang, req->suit));
        case Action::Kind::Play: return format(text(lang, T::InstrPlay), cardName(lang, req->card));
        case Action::Kind::Accept: return text(lang, T::InstrHold);
        default: return {};
    }
}

void Tutorial::onHandShown(const Env& env) {
    if (env.game.handsPlayed() == 0) {
        env.coach.say(msg(env.lang, T::Welcome));
        env.coach.say(msg(env.lang, T::Teams, Highlight{true, env.plaque(2)}));
        env.coach.say(msg(env.lang, T::Dealer, Highlight{true, env.plaque(env.game.dealer())}));
    } else if (env.game.handsPlayed() == 1) {
        env.coach.say(msg(env.lang, T::YouDeal, Highlight{true, env.plaque(0)}));
    }
}

void Tutorial::onEntryShown(const Env& env, const LogEntry& e) {
    if (e.seat == 3 && e.action.kind == Action::Kind::AnnounceTrump) {
        env.coach.say(msg(env.lang, T::Ranking, Highlight{true, {150, 0, 106, 18}}));
        env.coach.say(msg(env.lang, T::Weli));
    }
}

void Tutorial::onHumanTurn(const Env& env) {
    switch (match_->log().size()) {
        case kSchlag: env.coach.say(msg(env.lang, T::Schlag)); break;
        case kLead: env.coach.say(msg(env.lang, T::Lead)); break;
        case kBlind: env.coach.say(msg(env.lang, T::Blind)); break;
        case kPartner: env.coach.say(msg(env.lang, T::Partner)); break;
        case kTrump: env.coach.say(msg(env.lang, T::Trump)); break;
        case kHold: env.coach.say(msg(env.lang, T::Raise, Highlight{true, env.plaque(3)})); break;
        case kBeatBlind: env.coach.say(msg(env.lang, T::BeatBlind)); break;
        case kGuater: env.coach.say(msg(env.lang, T::Guater)); break;
        case kLast: env.coach.say(msg(env.lang, T::Last, Highlight{true, env.plaque(2)})); break;
        default: break;
    }
}

void Tutorial::onTrickShown(const Env& env, const TrickExplanation&) {
    const Game& g = env.game;
    if (g.phase() == Phase::HandOver && g.handsPlayed() == 1) {
        env.coach.say(msg(env.lang, T::HandWon));
        return;
    }
    if (g.handsPlayed() != 0) return;
    switch (g.trickNumber()) {
        case 1: env.coach.say(msg(env.lang, T::Zugeben)); break;
        case 2: env.coach.say(msg(env.lang, T::BlindWon, Highlight{true, {0, 0, 120, 18}})); break;
        default: break;
    }
}

void Tutorial::onResultShown(const Env& env) {
    if (env.game.phase() == Phase::MatchOver) {
        env.coach.say(msg(env.lang, T::Finish));
    } else {
        env.coach.say(msg(env.lang, T::Score, Highlight{true, {0, 0, 120, 18}}));
    }
}

}  // namespace kortnen
