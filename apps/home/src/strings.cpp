#include "strings.hpp"

#include <array>

namespace home {

namespace {

constexpr std::size_t kLanguages = static_cast<std::size_t>(Language::Count);
using Row = std::array<std::string_view, kLanguages>;

// German, Italian, English, South Tyrolean.
constexpr std::array<Row, static_cast<std::size_t>(Text::Count)> kTexts{{
    {"Menü", "Menu", "Menu", "Menü"},
    {"Zurück", "Indietro", "Back", "Zrugg"},
    {"Alle aktualisieren", "Aggiorna tutti", "Refresh all", "Olls nui frogn"},
    {"Verbindung", "Connessione", "Connection", "Verbindung"},
    {"Geräte", "Dispositivi", "Devices", "Gerät"},
    {"Nochmal", "Riprova", "Retry", "Nomol"},
    {"Sprache", "Lingua", "Language", "Sproch"},
    {"Deutsch", "Italiano", "English", "Südtirolerisch"},
    {"Ein", "Acceso", "On", "Un"},
    {"Aus", "Spento", "Off", "Aus"},
    {"Ausführen", "Avvia", "Run", "Lossn"},
    {"Frage nach ...", "Chiedo ...", "Asking ...", "Frog nou ..."},
    {"Sende ...", "Invio ...", "Sending ...", "Schick ..."},
    {"Helligkeit", "Luminosità", "Brightness", "Helligkeit"},
    {"Seite", "Pagina", "Page", "Seitn"},
    {"Zeile", "Riga", "Line", "Zeil"},
    {"WLAN aus", "Wi-Fi spento", "Wi-Fi off", "WLAN aus"},
    {"Verbinde mit dem WLAN ...", "Connessione al Wi-Fi ...", "Connecting to Wi-Fi ...",
     "Verbind mitn WLAN ..."},
    {"WLAN verbunden", "Wi-Fi connesso", "Wi-Fi connected", "WLAN verbundn"},
    {"Keine WLAN-Verbindung", "Nessuna connessione Wi-Fi", "No Wi-Fi connection",
     "Koa WLAN-Verbindung"},
    {"Keine home.cfg gefunden", "home.cfg non trovato", "No home.cfg found", "Koa home.cfg gfundn"},
    {"Lege home.cfg auf die SD-Karte in den Ordner /data/stubn-home/. Wie sie aussieht, steht "
     "in docs/apps/stubn-home.md.",
     "Copia home.cfg sulla scheda SD nella cartella /data/stubn-home/. Il formato è descritto "
     "in docs/apps/stubn-home.md.",
     "Copy home.cfg to the SD card, folder /data/stubn-home/. The format is described in "
     "docs/apps/stubn-home.md.",
     "Leg home.cfg af die SD-Kortn in Ordner /data/stubn-home/. Wia sie ausschaug, steat in "
     "docs/apps/stubn-home.md."},
    {"home.cfg ist in Ordnung", "home.cfg è a posto", "home.cfg is fine", "home.cfg passt"},
    {"Fehler in home.cfg", "Errori in home.cfg", "Mistakes in home.cfg", "Fehler in home.cfg"},
    {"Keine Geräte in home.cfg", "Nessun dispositivo in home.cfg", "No devices in home.cfg",
     "Koane Gerät in home.cfg"},
    {"Schalten", "Accendi", "Switch", "Schaltn"},
    {"Seite", "Pagina", "Page", "Seitn"},
    {"Schalter", "Interruttore", "Switch", "Schalter"},
    {"Licht", "Luce", "Light", "Liacht"},
    {"Szene", "Scena", "Scene", "Szene"},
    {"Sensor", "Sensore", "Sensor", "Sensor"},
}};

constexpr Row kWifiAdvice[] = {
    {"", "", "", ""},
    {"Kein WLAN eingestellt. Trage es in home.cfg unter [wifi] ein oder speichere es in den "
     "WLAN-Einstellungen des DS.",
     "Nessuna rete Wi-Fi impostata. Inseriscila in home.cfg sotto [wifi] o salvala nelle "
     "impostazioni Wi-Fi del DS.",
     "No Wi-Fi set up. Add it to home.cfg under [wifi] or save it in the DS's Wi-Fi settings.",
     "Koa WLAN eingstellt. Trog's in home.cfg unter [wifi] ein oder speichers in die "
     "WLAN-Einstellungen vom DS."},
    {"Das WLAN aus home.cfg ist nicht zu finden. Prüfe den Namen (ssid) oder geh näher zum "
     "Router.",
     "La rete di home.cfg non si trova. Controlla il nome (ssid) o avvicinati al router.",
     "The network from home.cfg is not in range. Check its name (ssid) or move closer to the "
     "router.",
     "'s WLAN aus home.cfg isch nit zu findn. Schau in Nomen (ssid) no oder geh nacher zun "
     "Router."},
    {"Dieses WLAN nutzt WPA2. Das kann nur ein DSi. Für einen DS nimm ein offenes oder "
     "WEP-Gastnetz, das nur Home Assistant erreicht.",
     "Questa rete usa WPA2, che funziona solo sul DSi. Per un DS usa una rete ospiti aperta o "
     "WEP che raggiunga solo Home Assistant.",
     "This network uses WPA2, which only a DSi can do. For a DS use an open or WEP guest network "
     "that only reaches Home Assistant.",
     "Des WLAN nimmt WPA2. Des konn lei a DSi. Fir an DS nimm a offenes oder WEP-Gastnetz, des "
     "lei Home Assistant derreicht."},
    {"Verbindung abgelehnt. Prüfe das Passwort und ob der Router neue Geräte zulässt.",
     "Connessione rifiutata. Controlla la password e che il router accetti nuovi dispositivi.",
     "Connection refused. Check the password and that the router lets new devices in.",
     "Verbindung obglehnt. Schau 's Passwort no und ob der Router nuie Gerät einlosst."},
};

constexpr std::array<Row, static_cast<std::size_t>(ConfigProblem::Count)> kConfigProblems{{
    {"", "", "", ""},
    {"unbekannter Abschnitt", "sezione sconosciuta", "unknown section", "unbekonnter Obschnitt"},
    {"unbekannter Eintrag", "voce sconosciuta", "unknown key", "unbekonnter Eintrog"},
    {"nur http://, kein https://", "solo http://, non https://", "http:// only, no https://",
     "lei http://, koa https://"},
    {"Adresse ungültig", "indirizzo non valido", "bad address", "Adress passt nit"},
    {"Zahl ungültig", "numero non valido", "bad number", "Zohl passt nit"},
    {"Gerät ohne entity oder shelly", "dispositivo senza entity o shelly",
     "device without entity or shelly", "Gerät ohne entity oder shelly"},
    {"url oder token fehlt", "manca url o token", "url or token missing", "url oder token fahlt"},
    {"mehr als 30 Geräte", "più di 30 dispositivi", "more than 30 devices", "mehr als 30 Gerät"},
}};

constexpr Row kStatus[] = {
    {"", "", "", ""},
    {"", "", "", ""},
    {"Gerät nicht verfügbar", "Dispositivo non disponibile", "Device unavailable",
     "Gerät nit verfiegbor"},
    {"Keine Antwort: Adresse prüfen", "Nessuna risposta: controlla l'indirizzo",
     "No answer: check the address", "Koa Antwort: Adress nochschaugn"},
    {"Abgelehnt: Token oder Passwort prüfen", "Accesso negato: controlla token o password",
     "Access denied: check token or password", "Obglehnt: Token oder Passwort nochschaugn"},
    {"Home Assistant kennt diese entity nicht", "Home Assistant non conosce questa entity",
     "Home Assistant doesn't know this entity", "Home Assistant kennt die entity nit"},
    {"Fehler beim Gerät", "Errore del dispositivo", "Device error", "Fehler bein Gerät"},
};

std::string_view pick(const Row& row, Language lang) {
    return row[static_cast<std::size_t>(lang)];
}

}  // namespace

std::string_view tr(Language lang, Text text) {
    return pick(kTexts[static_cast<std::size_t>(text)], lang);
}

std::string_view wifiAdvice(Language lang, Network::WifiProblem p) {
    return pick(kWifiAdvice[static_cast<std::size_t>(p)], lang);
}

std::string_view configProblemText(Language lang, ConfigProblem p) {
    return pick(kConfigProblems[static_cast<std::size_t>(p)], lang);
}

std::string_view statusText(Language lang, Status s) {
    return pick(kStatus[static_cast<std::size_t>(s)], lang);
}

}  // namespace home
