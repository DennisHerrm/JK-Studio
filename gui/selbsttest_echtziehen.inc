// selbsttest_echtziehen.inc - ECHTZIEHEN: Meldung eines Testers vom 20.11. zum Karten-Editor.
//   A) "sometimes when we are in real time, moving things in the editor is much slower" - Ziehen im Echtzeit-Licht
//   B) "sometimes that 3 arrow moves to left and right for no reason when i move the camera" - die Pfeile des Verschiebe-Griffs
//
// Allein: BHED_KARTE_NUR=echtziehen (Modus karteneditor), Teile mit BHED_EZ=klein,gross,pfeile (ohne: alle; gross nur mit
// BHED_KARTE_GROSS). Notizen: docs/intern/NOTIZEN_echtziehen_2011.md.
//
// Teil A zieht in der XY-Ansicht wie ein Mensch (Maus gedrueckt, je Bild ein Stueck weiter, zurueck zum Anfang, loslassen) und
// schreibt je Bild auf, was das Bearbeiten kostete: Bildabstand (Wanduhr), Kamera (Prozessor), Neubau der Kamera-Szene, die Teile
// des Echtzeit-Lichts, Effekte; dazu, was nicht von der Last abhaengt: Budget der Schattenwuerfel, gerechnete Wuerfel, Neubauten der
// Schattengeometrie und ihre Dreiecke. Nach dem Loslassen wartet er, bis alle Schattenwuerfel fertig sind, und vergleicht das Bild der
// Kamera Byte fuer Byte mit dem vor dem Ziehen (der Griff endet am Anfang: dieselbe Karte, dasselbe Bild). ECHTRENNEN: entschieden wird
// mit je einem Bild mit 1 Probe; die Bilder mit den Proben des Ziehens (8) misst er nur - NVIDIA rundet mit Mehrfachabtastung an Kanten
// je nach Befehlsfolge und Zeit anders (docs/intern/NOTIZEN_echtrennen_2111.md).
namespace echtziehen {

namespace ke = karteneditor;

// BHED_EZ_VORHER=1: die Rechnungen bis ECHTZIEHEN (das grosse Budget der Schattenwuerfel wie ECHTRUCKLER, pivot_scale wie NRC
// ueber die volle Inverse) - derselbe Test zeigt dann den Fehler (rot)
bool vorher() {
    const char* v = std::getenv("BHED_EZ_VORHER");
    return v != nullptr && v[0] == '1';
}

// BHED_EZ_PROBE=1: Pruefsummen und Gegenproben der schnelleren Wege (echtLichtSummen) - kostet Zeit, die Zeiten gelten dann nicht
bool probe() {
    const char* v = std::getenv("BHED_EZ_PROBE");
    return v != nullptr && v[0] == '1';
}

// ECHTRENNEN: BHED_EZ_MSAA=<n> - die Kamera der Teile klein und gross mit n Proben (Vorgabe: KameraEinstellungen::msaa)
int msaaTest() {
    const char* v = std::getenv("BHED_EZ_MSAA");
    return v != nullptr ? std::atoi(v) : 0;
}

// ECHTRENNEN: "nach dem Loslassen dasselbe Bild wie vor dem Ziehen" entscheidet ohne Mehrfachabtastung (je ein Bild der Kamera mit
// 1 Probe vor und nach dem Ziehen); die Bilder mit den Proben des Ziehens (Vorgabe 8) misst er nur. NVIDIA rundet mit
// Mehrfachabtastung an Kanten je nach Befehlsfolge und Zeit um 1-2 Stufen anders (BILDSPEICHER; docs/intern/NOTIZEN_echtrennen_2111.md).
// BHED_EZ_BILD8=1: entscheidet wie bis ECHTRENNEN mit den Bildern des Ziehens (rot unter Last bzw. mit BHED_EZ_MUSTER=1).
bool bild8() {
    const char* v = std::getenv("BHED_EZ_BILD8");
    return v != nullptr && v[0] == '1';
}

// ECHTRENNEN: BHED_EZ_MUSTER=1 - vom Bild vorher bis nach den Bildern nachher die Konstanten der Kamera bei jedem Zeichenaufruf neu
// hochladen (kartegpu::konstantenImmerHochladen, wie bis BILDSPEICHER): dieselbe Szene, dieselben Werte, nur eine andere Befehlsfolge -
// stellt das Rennen der Last ohne Zufall nach
bool muster() {
    const char* v = std::getenv("BHED_EZ_MUSTER");
    return v != nullptr && v[0] == '1';
}

bool teilGewaehlt(const char* name) {
    const char* t = std::getenv("BHED_EZ");
    if (t == nullptr || t[0] == '\0') { return true; }
    return ("," + std::string(t) + ",").find("," + std::string(name) + ",") != std::string::npos;
}

std::uint64_t bildSumme(const std::vector<unsigned char>& d) {
    std::uint64_t h = 1469598103934665603ULL;
    for (const unsigned char c : d) { h = (h ^ c) * 1099511628211ULL; }
    return h;
}

// Das Bild der Kamera (RGBA) und seine Pruefsumme
struct KameraBild {
    std::vector<unsigned char> rgba;
    int breite = 0;
    int hoehe = 0;
    std::uint64_t summe = 0;
    bool da = false;
};

KameraBild kameraBildLesen() {
    KameraBild b;
    b.da = ke::kameraBild(b.rgba, b.breite, b.hoehe) && !b.rgba.empty();
    if (b.da) { b.summe = bildSumme(b.rgba); }
    return b;
}

// ECHTRENNEN: was die Kamera ausser Karte und Echtzeit-Licht im letzten Bild zeichnete - die Pruefsummen der Netze der Effekte (feste
// Effektuhr) und der Halme; gleich vor und nach dem Ziehen, wenn sie dasselbe zeichnen
std::string netzText() {
    const ke::Editor& e = ke::editor();
    char t[120];
    std::snprintf(t, sizeof(t), "Effekte %016llx (%zu Ecken), Halme %016llx", static_cast<unsigned long long>(e.echtLicht.effektPruefsumme), e.echtLicht.effektEcken,
                  static_cast<unsigned long long>(e.echtLicht.grasPruefsumme));
    return t;
}

// Wie viele Bildpunkte zweier Bilder verschieden sind, und um wie viel hoechstens (Stufen je Farbe)
std::string bildVergleich(const KameraBild& a, const KameraBild& b, std::size_t& anders) {
    anders = 0;
    int groesste = 0;
    if (!a.da || !b.da || a.breite != b.breite || a.hoehe != b.hoehe) {
        anders = static_cast<std::size_t>(-1);
        return "nicht vergleichbar";
    }
    for (std::size_t i = 0; i + 3 < a.rgba.size(); i += 4) {
        int d = 0;
        for (int k = 0; k < 3; ++k) { d = std::max(d, std::abs(static_cast<int>(a.rgba[i + k]) - static_cast<int>(b.rgba[i + k]))); }
        if (d > 0) {
            ++anders;
            groesste = std::max(groesste, d);
        }
    }
    return std::to_string(anders) + " Bildpunkte anders, hoechstens " + std::to_string(groesste) + " Stufen";
}

// --- Teil A: Ziehen ---------------------------------------------------------------------------------------------------------

// Was ein Bild des Ziehens kostete (Prozessor in ms, Bildabstand nach der Wanduhr) und tat
struct ZiehBild {
    double abstand = 0;     // seit dem vorigen Bild (Wanduhr)
    double kamera = 0;      // kameraZeichnen (Prozessor), 0 wenn die Kamera nicht zeichnete
    double neubau = 0;      // Neubau der Kamera-Szene (Geometrie oder Rest), 0 ohne Neubau
    double licht = 0;       // echtLichtBildVorbereiten gesamt, 0 ohne Aufruf
    double welt = 0;        // davon: Lichter der Karte
    double geo = 0;         //        Schattengeometrie neu und Wuerfel verteilen
    double wuerfelMs = 0;   //        Schattenwuerfel
    double rest = 0;        //        Auswahl, Sonnenkarten, Lichtliste
    double effekt = 0;      // Effekte der Echtzeit-Ansicht
    double gras = 0;        // Halme der Echtzeit-Ansicht
    double wetter = 0;      // Wetter der Echtzeit-Ansicht
    double budget = 0;      // Budget der Schattenwuerfel
    int grund = 0;          // Grund des Budgets (karteneditor.h, EchtTeile::grund)
    std::size_t gerechnet = 0;   // Schattenwuerfel gerechnet
    std::size_t geoBauten = 0;   // Neubauten der Schattengeometrie
    std::size_t geoDreiecke = 0; // ... ihre Dreiecke
    double geoBauMs = 0;         // ... ihre Zeit
    std::size_t ungueltig = 0;   // Wuerfel, die eine Aenderung ungueltig machte
    std::size_t szene = 0;       // Neubauten der Kamera-Szene (Geometrie)
    bool echt = false;           // das Echtzeit-Licht lief in diesem Bild
    std::size_t gezeichnet = 0;  // Lichter im Bild gezeichnet
    std::size_t fehlend = 0;     // Lichter im Bild, die fehlten (Wuerfel steht aus)
    // der Neubau der Schattengeometrie in diesem Bild (geoBauten > 0): Teile und Pruefsummen (echtLichtSummen)
    double geoTeile[7] = {0, 0, 0, 0, 0, 0, 0};   // Kaesten, Flaechen, Leere, Patches, Modelle, Eimer, Hoch
    double szeneTeile[4] = {0, 0, 0, 0};          // Neubau der Kamera-Szene: Nebel teilen, Bewegtes, Geometrie, Rest
    double weltFlaechen = 0;
    double weltEntitaeten = 0;
    std::uint64_t geoSumme = 0;
    std::uint64_t weltSumme = 0;
};

// Zaehlerstaende zum Vergleich von Bild zu Bild
struct Zaehler {
    std::size_t aufrufe = 0;
    std::size_t kamBilder = 0;
    std::size_t geoBauten = 0;
    std::size_t geoDreiecke = 0;
    double geoBauMs = 0;
    std::size_t ungueltig = 0;
    std::size_t geoNeubauten = 0;
    std::size_t restNeubauten = 0;
    std::size_t schattenNeu = 0;
    std::size_t gross = 0;
    std::size_t ziehBauten = 0;
    double ziehMs = 0;
};

Zaehler zaehlerJetzt() {
    const ke::Editor& e = ke::editor();
    Zaehler z;
    z.aufrufe = e.echtLicht.wuerfelAufrufe;
    z.kamBilder = e.kamFenster.bilder;
    z.geoBauten = e.echtLicht.geoBauten;
    z.geoDreiecke = e.echtLicht.geoDreiecke;
    z.geoBauMs = e.echtLicht.geoBauMs;
    z.ungueltig = e.echtLicht.wuerfelUngueltig;
    z.geoNeubauten = e.geoNeubauten;
    z.restNeubauten = e.restNeubauten;
    z.schattenNeu = e.echtLicht.schattenNeu;
    z.gross = e.echtLicht.wuerfelGross;
    z.ziehBauten = e.echtLicht.ziehBauten;
    z.ziehMs = e.echtLicht.ziehMs;
    return z;
}

// Was das ganze Ziehen tat
struct Ziehen {
    std::string name;
    std::vector<ZiehBild> bilder;    // die Bilder mit gedrueckter Maus
    Zaehler start;
    Zaehler losgelassen;
    Zaehler ruhig;
    int bilderBisRuhig = 0;
    double msBisRuhig = 0;
    KameraBild nachher;
    KameraBild nachher1;   // ECHTRENNEN: dasselbe mit 1 Probe (entscheidet)
    std::string zustand;   // ECHTRENNEN: echtLichtZustandText beim Bild nachher
    std::string netze1;    // ECHTRENNEN: netzText beim Bild nachher mit 1 Probe
    bool fertig = false;
    std::chrono::steady_clock::time_point uhr;
    std::chrono::steady_clock::time_point losUhr;
    Zaehler vorBild;
    std::string foto;      // nicht leer: das Bild der Kamera an der weitesten Stelle als <BHED_FOTOS>/<foto>_mitte.png, danach _nachher.png
};

// Das Bild der Kamera als PNG in den Fotoordner (BHED_FOTOS)
void kameraFoto(const KameraBild& b, const std::string& name) {
    const char* ordner = std::getenv("BHED_FOTOS");
    if (ordner == nullptr || ordner[0] == '\0' || !b.da) { return; }
    const std::string png = modell::texmalen::pngSchreiben(b.rgba.data(), b.breite, b.hoehe, false);
    std::ofstream f(std::string(ordner) + "\\" + name + ".png", std::ios::binary);
    f.write(png.data(), static_cast<std::streamsize>(png.size()));
}

ZiehBild bildAus(const Zaehler& vor, const Zaehler& jetzt, double abstand) {
    const ke::Editor& e = ke::editor();
    ZiehBild b;
    b.abstand = abstand;
    if (jetzt.kamBilder != vor.kamBilder) { b.kamera = e.kamFenster.zeichenMs; }
    b.szene = jetzt.geoNeubauten - vor.geoNeubauten;
    if (b.szene > 0 || jetzt.restNeubauten != vor.restNeubauten) {
        b.neubau = e.kameraNeubauMs;
        std::copy(e.kameraNeubauTeile.begin(), e.kameraNeubauTeile.end(), b.szeneTeile);
    }
    if (jetzt.aufrufe != vor.aufrufe) {
        const auto& t = e.echtLicht.teile;
        b.licht = e.echtLicht.lichtMs;
        b.welt = t.welt;
        b.geo = t.geo;
        b.wuerfelMs = e.echtLicht.wuerfelMs;
        b.rest = t.auswahl + t.sonnen + t.liste;
        b.budget = e.echtLicht.wuerfelBudgetMs;
        b.grund = t.grund;
        b.effekt = e.echtLicht.effektMs;
        b.gras = e.echtLicht.grasMs;
        b.wetter = e.echtLicht.wetterMs;
        b.echt = true;
        b.gezeichnet = e.echtLicht.gezeichnet;
        b.fehlend = e.echtLicht.fehlend;
        b.weltFlaechen = t.weltFlaechen;
        b.weltEntitaeten = t.weltEntitaeten;
        b.weltSumme = t.weltSumme;
        if (t.geoNeu) {
            const double g[7] = {t.geoKaesten, t.geoFlaechen, t.geoLeere, t.geoPatches, t.geoModelle, t.geoEimer, t.geoHoch};
            std::copy(g, g + 7, b.geoTeile);
            b.geoSumme = t.geoSumme;
        }
    }
    b.gerechnet = jetzt.schattenNeu - vor.schattenNeu;
    b.geoBauten = jetzt.geoBauten - vor.geoBauten;
    b.geoDreiecke = jetzt.geoDreiecke - vor.geoDreiecke;
    b.geoBauMs = jetzt.geoBauMs - vor.geoBauMs;
    b.ungueltig = jetzt.ungueltig - vor.ungueltig;
    return b;
}

// Weltpunkt -> Bildpunkt der XY-Ansicht
ImVec2 aufXy(const karte::Vektor3f& p) {
    const ke::XyFenster& f = ke::editor().xy[0];
    const auto b = f.ansicht.zuBild(p);
    return ImVec2{f.bildX + b[0], f.bildY + b[1]};
}

// Ziehen in der XY-Ansicht: am Punkt `von` druecken, `bilder` Bilder lang je Bild `schritt` Einheiten weiter in x (die erste
// Haelfte hin, die zweite zurueck - am Ende wieder am Anfang), loslassen; dann warten, bis kein Schattenwuerfel mehr aussteht.
Schritt ziehen(const std::string& text, std::function<karte::Vektor3f()> von, int bilder, int jeBilder, float schritt, std::shared_ptr<Ziehen> z) {
    auto start = std::make_shared<karte::Vektor3f>(0.0F, 0.0F, 0.0F);
    auto aufrufeLos = std::make_shared<std::size_t>(0);
    auto ruhigAb = std::make_shared<std::size_t>(0);
    const int bilderGesamt = bilder * jeBilder;   // je Stelle jeBilder Bilder: das erste mit der neuen Stelle, die anderen still
    return {text, [=](int b) {
                ImGuiIO& io = ImGui::GetIO();
                const auto jetztUhr = std::chrono::steady_clock::now();
                const ke::Editor& e = ke::editor();
                if (b == 0) {
                    *start = von();
                    z->name = text;
                    z->bilder.clear();
                    z->fertig = false;
                    setzeMaus(aufXy(*start));
                    return false;
                }
                if (b == 1) {
                    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
                    return false;
                }
                if (b == 2) {   // gedrueckt; ab hier je Bild aufschreiben
                    z->start = zaehlerJetzt();
                    z->vorBild = z->start;
                    z->uhr = jetztUhr;
                }
                const int i = b - 2;   // Bild i des Ziehens
                if (i >= 1 && i <= bilderGesamt + 1) {
                    const Zaehler jetzt = zaehlerJetzt();
                    z->bilder.push_back(bildAus(z->vorBild, jetzt, std::chrono::duration<double, std::milli>(jetztUhr - z->uhr).count()));
                    z->vorBild = jetzt;
                    z->uhr = jetztUhr;
                }
                if (i == bilderGesamt / 2 + 1 && !z->foto.empty()) { kameraFoto(kameraBildLesen(), z->foto + "_mitte"); }
                if (i < bilderGesamt) {
                    if (i % jeBilder == 0) {   // die naechste Stelle (hin, dann zurueck)
                        const int k = i / jeBilder + 1;
                        const int hin = bilder / 2;
                        const float weg = schritt * static_cast<float>(k <= hin ? k : bilder - k);
                        setzeMaus(aufXy(*start + karte::Vektor3f(weg, 0, 0)));
                    }
                    return false;
                }
                if (i == bilderGesamt) {
                    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
                    return false;
                }
                if (i == bilderGesamt + 1) {
                    z->losgelassen = zaehlerJetzt();
                    z->losUhr = jetztUhr;
                    *aufrufeLos = e.echtLicht.wuerfelAufrufe;
                    *ruhigAb = e.kamFenster.bilder;
                    return false;
                }
                // ruhig: das Echtzeit-Licht lief nach dem Loslassen zweimal (das erste Bild danach baut die Szene, das Licht ruht),
                // kein Wuerfel steht aus, die Kamera hat danach noch zwei Bilder gezeichnet
                const bool lichtGelaufen = !ke::echtLichtAktiv() || e.echtLicht.wuerfelAufrufe >= *aufrufeLos + 2;
                if (!lichtGelaufen || e.echtLicht.wuerfelAusstehend != 0) {
                    *ruhigAb = e.kamFenster.bilder;
                    if (i > bilderGesamt + 3000) {
                        meldeFehler(text + ": die Schattenwuerfel werden nicht fertig");
                        return true;
                    }
                    return false;
                }
                if (e.kamFenster.bilder < *ruhigAb + 2) { return false; }
                z->ruhig = zaehlerJetzt();
                z->bilderBisRuhig = i - bilderGesamt - 1;
                z->msBisRuhig = std::chrono::duration<double, std::milli>(jetztUhr - z->losUhr).count();
                z->nachher = kameraBildLesen();
                z->zustand = ke::echtLichtAktiv() ? ke::echtLichtZustandText() + "; " + netzText() : std::string();
                if (!z->foto.empty()) { kameraFoto(z->nachher, z->foto + "_nachher"); }
                z->fertig = true;
                return true;
            }};
}

// Mittel, Median und Hoechstes einer Spalte der Bilder
struct Werte {
    double mittel = 0;
    double median = 0;
    double max = 0;
    double summe = 0;
};
Werte werte(const std::vector<ZiehBild>& v, double ZiehBild::*feld) {
    Werte w;
    std::vector<double> x;
    for (const ZiehBild& b : v) { x.push_back(b.*feld); }
    if (x.empty()) { return w; }
    std::sort(x.begin(), x.end());
    for (const double d : x) { w.summe += d; }
    w.mittel = w.summe / static_cast<double>(x.size());
    w.median = x[x.size() / 2];
    w.max = x.back();
    return w;
}

// Die Zeilen eines Ziehens ins Protokoll: je Bild und zusammengefasst
void ziehenMelden(const Ziehen& z) {
    char t[700];
    int n = 0;
    for (const ZiehBild& b : z.bilder) {
        std::snprintf(t, sizeof(t),
                      "ZIEHEN %s Bild %d: Abstand %.1f ms, Kamera %.1f ms, Szene neu %zu (%.1f ms), Licht %.1f ms (Welt %.1f, Geometrie %.1f [%zu Neubau, %zu Dreiecke, "
                      "%.1f ms], Wuerfel %.1f [Budget %.0f, Grund %d, %zu gerechnet, %zu ungueltig], Rest %.1f), Effekte %.1f ms, Halme %.1f ms, Wetter %.1f ms; Lichter "
                      "gezeichnet %zu, fehlend %zu",
                      z.name.c_str(), n++, b.abstand, b.kamera, b.szene, b.neubau, b.licht, b.welt, b.geo, b.geoBauten, b.geoDreiecke, b.geoBauMs, b.wuerfelMs,
                      b.budget, b.grund, b.gerechnet, b.ungueltig, b.rest, b.effekt, b.gras, b.wetter, b.gezeichnet, b.fehlend);
        diag::detail(t);
        if (b.neubau > 0) {
            std::snprintf(t, sizeof(t), "ZIEHEN %s Bild %d Szene: Nebel teilen %.1f, Bewegtes %.1f, Geometrie %.1f, Rest %.1f ms", z.name.c_str(), n - 1,
                          b.szeneTeile[0], b.szeneTeile[1], b.szeneTeile[2], b.szeneTeile[3]);
            diag::detail(t);
        }
        if (b.geoBauten > 0) {
            std::snprintf(t, sizeof(t),
                          "ZIEHEN %s Bild %d Neubau: Kaesten %.1f, Flaechen %.1f, Leere %.1f, Patches %.1f, Modelle %.1f, Eimer %.1f, Grafikkarte %.1f ms; "
                          "Lichter aus der Geometrie %.1f ms, aus den Entities %.1f ms; Summen %016llx %016llx",
                          z.name.c_str(), n - 1, b.geoTeile[0], b.geoTeile[1], b.geoTeile[2], b.geoTeile[3], b.geoTeile[4], b.geoTeile[5], b.geoTeile[6],
                          b.weltFlaechen, b.weltEntitaeten, static_cast<unsigned long long>(b.geoSumme), static_cast<unsigned long long>(b.weltSumme));
            diag::detail(t);
        }
    }
    {   // die Pruefsummen aller Neubauten des Ziehens zusammen (Reihenfolge zaehlt)
        std::uint64_t h = 1469598103934665603ULL;
        std::size_t neubauten = 0;
        for (const ZiehBild& b : z.bilder) {
            if (b.geoBauten == 0) { continue; }
            ++neubauten;
            for (const std::uint64_t x : {b.geoSumme, b.weltSumme}) { h = (h ^ x) * 1099511628211ULL; }
        }
        std::snprintf(t, sizeof(t), "ZIEHEN %s Pruefsumme der %zu Neubauten (Schattengeometrie und Lichter): %016llx", z.name.c_str(), neubauten,
                      static_cast<unsigned long long>(h));
        diag::detail(t);
    }
    // ohne das erste Bild (druecken) und das letzte (loslassen): die Bilder, in denen sich die Auswahl bewegte
    std::vector<ZiehBild> mitte(z.bilder.begin() + std::min<std::ptrdiff_t>(1, static_cast<std::ptrdiff_t>(z.bilder.size())), z.bilder.end());
    if (!mitte.empty()) { mitte.pop_back(); }
    std::vector<ZiehBild> mitStelle;
    std::vector<ZiehBild> still;
    for (const ZiehBild& b : mitte) { (b.geoBauten == 0 ? mitStelle : still).push_back(b); }
    const Werte abStelle = werte(mitStelle, &ZiehBild::abstand);
    const Werte abStill = werte(still, &ZiehBild::abstand);
    const Werte liStill = werte(still, &ZiehBild::licht);
    const Werte neStelle = werte(mitStelle, &ZiehBild::neubau);
    const Werte ab = werte(mitte, &ZiehBild::abstand);
    const Werte ka = werte(mitte, &ZiehBild::kamera);
    const Werte ne = werte(mitte, &ZiehBild::neubau);
    const Werte li = werte(mitte, &ZiehBild::licht);
    const Werte we = werte(mitte, &ZiehBild::welt);
    const Werte ge = werte(mitte, &ZiehBild::geo);
    const Werte wu = werte(mitte, &ZiehBild::wuerfelMs);
    const Werte re = werte(mitte, &ZiehBild::rest);
    const Werte ef = werte(mitte, &ZiehBild::effekt);
    std::size_t gross = 0;
    std::size_t gerechnet = 0;
    std::size_t bauten = 0;
    std::size_t dreiecke = 0;
    std::size_t ungueltig = 0;
    std::size_t fehlendMax = 0;
    std::size_t fehlendSumme = 0;
    for (const ZiehBild& b : mitte) {
        fehlendMax = std::max(fehlendMax, b.fehlend);
        fehlendSumme += b.fehlend;
        gross += b.budget > 100.0 ? 1U : 0U;
        gerechnet += b.gerechnet;
        bauten += b.geoBauten;
        dreiecke += b.geoDreiecke;
        ungueltig += b.ungueltig;
    }
    std::snprintf(t, sizeof(t),
                  "ZIEHEN %s gesamt: %zu Bilder; Abstand Mittel %.1f / Median %.1f / max %.1f ms; Kamera Median %.1f ms; Szene neu Median %.1f ms; "
                  "Licht Median %.1f ms (Welt %.1f, Geometrie %.1f, Wuerfel %.1f, Rest %.1f); Effekte Median %.1f ms",
                  z.name.c_str(), mitte.size(), ab.mittel, ab.median, ab.max, ka.median, ne.median, li.median, we.median, ge.median, wu.median, re.median,
                  ef.median);
    diag::detail(t);
    std::snprintf(t, sizeof(t),
                  "ZIEHEN %s Arbeit: %zu Bilder mit grossem Budget, %zu Wuerfel gerechnet (%.1f je Bild), %zu Neubauten der Schattengeometrie mit %zu Dreiecken, "
                  "%zu Wuerfel ungueltig; Lichter fehlend je Bild Mittel %.1f, max %zu; nach dem Loslassen bis ruhig %d Bilder, %.0f ms, %zu Wuerfel, %zu Neubauten",
                  z.name.c_str(), gross, gerechnet, mitte.empty() ? 0.0 : static_cast<double>(gerechnet) / static_cast<double>(mitte.size()), bauten, dreiecke,
                  ungueltig, mitte.empty() ? 0.0 : static_cast<double>(fehlendSumme) / static_cast<double>(mitte.size()), fehlendMax, z.bilderBisRuhig, z.msBisRuhig,
                  z.ruhig.schattenNeu - z.losgelassen.schattenNeu, z.ruhig.geoBauten - z.losgelassen.geoBauten);
    diag::detail(t);
    std::snprintf(t, sizeof(t),
                  "ZIEHEN %s Bilder ohne Neubau der Schattengeometrie: %zu, Abstand Mittel %.1f / max %.1f ms, Szene neu Mittel %.1f ms; Bilder mit: %zu, "
                  "Abstand Mittel %.1f / max %.1f ms, Licht Mittel %.1f / max %.1f ms",
                  z.name.c_str(), mitStelle.size(), abStelle.mittel, abStelle.max, neStelle.mittel, still.size(), abStill.mittel, abStill.max, liStill.mittel,
                  liStill.max);
    diag::detail(t);
    std::snprintf(t, sizeof(t), "ZIEHEN %s Mitlaufen: %zu Bauten des Gezogenen, zusammen %.1f ms (mit der Karte ohne das Gezogene beim Beginn)", z.name.c_str(),
                  z.losgelassen.ziehBauten - z.start.ziehBauten, z.losgelassen.ziehMs - z.start.ziehMs);
    diag::detail(t);
    tempo::zeit("ECHTZIEHEN " + z.name + ": Bildabstand Median", ab.median);
}

std::size_t grosseBudgets(const Ziehen& z) {
    std::size_t n = 0;
    for (std::size_t i = 1; i + 1 < z.bilder.size(); ++i) { n += z.bilder[i].budget > 100.0 ? 1U : 0U; }
    return n;
}

// --- die kleine Karte ---
// Ein Raum 1024 x 1024 x 384 (Boden bei z 0) mit 16 Punktlichtern (light 300, jede Huelle deckt den Raum), acht Saeulen, einem
// misc_model und einem Licht, das gezogen wird. Jede Aenderung im Raum trifft die Huelle jedes Lichts.
std::string kleineKarte() { return karteTestPfad("ez_raum.map"); }
constexpr const char* kModell = "models/map_objects/imperial/crate_banded.md3";

void kleineKarteSchreiben() {
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    const auto quader = [&](const karte::Vektor3f& mitte, const karte::Vektor3f& halb) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, halb), "textures/yavin/temple_stone2", proj, k.kontext);
        welt->kindEinfuegen(p);
    };
    quader(karte::Vektor3f(0, 0, -8), karte::Vektor3f(512, 512, 8));      // Boden
    quader(karte::Vektor3f(0, 0, 392), karte::Vektor3f(512, 512, 8));     // Decke
    quader(karte::Vektor3f(-520, 0, 192), karte::Vektor3f(8, 528, 208));  // Waende
    quader(karte::Vektor3f(520, 0, 192), karte::Vektor3f(8, 528, 208));
    quader(karte::Vektor3f(0, -520, 192), karte::Vektor3f(512, 8, 208));
    quader(karte::Vektor3f(0, 520, 192), karte::Vektor3f(512, 8, 208));
    for (int i = 0; i < 8; ++i) {   // acht Saeulen; die erste (bei -128 -256) wird gezogen
        const float x = -384.0F + 256.0F * static_cast<float>(i % 4);
        const float y = i < 4 ? -256.0F : 256.0F;
        quader(karte::Vektor3f(x == -384.0F && y < 0 ? -128.0F : x, y, 96), karte::Vektor3f(16, 16, 96));
    }
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            auto l = k.neueEntitaet("light", false);
            char o[64];
            std::snprintf(o, sizeof(o), "%d %d 320", -384 + 256 * i, -384 + 256 * j);
            l->setzen("origin", o);
            l->setzen("light", "300");
            k.entitaetEinfuegen(l);
        }
    }
    auto gezogen = k.neueEntitaet("light", false);   // das Licht, das gezogen wird
    gezogen->setzen("origin", "128 -128 160");
    gezogen->setzen("light", "200");
    gezogen->setzen("_color", "1 0.6 0.3");
    k.entitaetEinfuegen(gezogen);
    auto modell = k.neueEntitaet("misc_model", false);
    modell->setzen("origin", "-128 128 0");
    modell->setzen("model", kModell);
    k.entitaetEinfuegen(modell);
    auto start = k.neueEntitaet("info_player_start", false);
    start->setzen("origin", "-448 0 24");
    k.entitaetEinfuegen(start);
    (void)karte::karteSpeichern(kleineKarte(), k, false);
}

// Ziele des Ziehens: ein Pinsel, ein Licht, ein misc_model
std::shared_ptr<karte::Pinsel> pinselBei(float x, float y) {
    const ke::Editor& e = ke::editor();
    std::shared_ptr<karte::Pinsel> bester;
    float abstand = 1e30F;
    for (const auto& p : e.karte.welt()->kinder()) {
        if (p->art() != karte::Primitiv::Art::Pinsel) { continue; }
        const auto pi = std::static_pointer_cast<karte::Pinsel>(p);
        const karte::Kasten g = pi->grenzen(e.karte.kontext);
        const float d = std::fabs(g.origin[0] - x) + std::fabs(g.origin[1] - y) + std::max(g.extents[0], g.extents[1]) * 0.01F;
        if (d < abstand) {
            abstand = d;
            bester = pi;
        }
    }
    return bester;
}

std::shared_ptr<karte::Entitaet> entitaetMit(const std::string& klasse, const std::string& schluessel, const std::string& wert) {
    for (const auto& e : ke::editor().karte.entitaeten()) {
        if (e->klassenname() == klasse && (schluessel.empty() || e->wert(schluessel) == wert)) { return e; }
    }
    return nullptr;
}

karte::Vektor3f entitaetOrt(const std::shared_ptr<karte::Entitaet>& e) {
    double v[3] = {0, 0, 0};
    if (e) { (void)std::sscanf(e->wert("origin").c_str(), "%lf %lf %lf", &v[0], &v[1], &v[2]); }
    return karte::Vektor3f(static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2]));
}

void waehlePinsel(const std::shared_ptr<karte::Pinsel>& p) {
    ke::Editor& e = ke::editor();
    e.karte.auswahl.leeren();
    if (p) { e.karte.auswahl.waehlen(e.karte.welt(), p); }
    ke::auswahlGeaendert();
}

void waehleEntitaet(const std::shared_ptr<karte::Entitaet>& ent) {
    ke::Editor& e = ke::editor();
    e.karte.auswahl.leeren();
    if (ent) { e.karte.auswahl.waehlen(ent); }
    ke::auswahlGeaendert();
}

// Echtzeit-Licht an oder aus, Kamera und XY-Ansicht auf den Ort
void ansichtSetzen(const karte::Vektor3f& kamera, const karte::Vektor3f& winkel, const karte::Vektor3f& xyMitte, float massstab) {
    ke::Editor& e = ke::editor();
    e.kamera.ursprung = kamera;
    e.kamera.winkel = winkel;
    e.xy[0].ansicht.setzeUrsprung(xyMitte);
    e.xy[0].ansicht.setzeMassstab(massstab);
}

// Alle Schattenwuerfel fertig und zwei weitere Bilder der Kamera
Schritt ruhigWarten(const std::string& text) {
    auto ab = std::make_shared<std::size_t>(0);
    return {text, [=](int b) {
                const ke::Editor& e = ke::editor();
                if (b == 0 || e.echtLicht.wuerfelAusstehend != 0) {
                    *ab = e.kamFenster.bilder;
                    if (b > 3000) {
                        meldeFehler(text + ": nicht ruhig");
                        return true;
                    }
                    return false;
                }
                return e.kamFenster.bilder >= *ab + 2 || b > 3000;
            }};
}

// Eine Folge: waehlen, Bild vorher, ziehen, Bild nachher gleich?
struct Folge {
    std::string name;
    Ziehen z;
    KameraBild vorher;
    KameraBild vorher1;          // ECHTRENNEN: dasselbe mit 1 Probe (entscheidet)
    std::string zustandVorher;   // ECHTRENNEN: echtLichtZustandText beim Bild vorher
    std::string netzeVorher1;    // ECHTRENNEN: netzText beim Bild vorher mit 1 Probe
};

// ECHTRENNEN: die Kamera mit n Proben (n <= 0: wie der Teil sie eingestellt hat) - sie zeichnet neu (neues Ziel)
int g_folgeMsaa = 8;   // die Proben des Teils (beim Waehlen gemerkt)
void kameraProben(int n) {
    ke::editor().kameraE.msaa = n > 0 ? n : g_folgeMsaa;
    ke::neuZeichnen();
}

// Wie gezogen wird: die Regel des grossen Budgets (echtLichtBudgetRegel: 0 jetzt, 1 Uhr wie rc613, 2 wie ECHTRUCKLER), veraltete
// Schattenwuerfel zeigen (echtLichtVeraltetZeigen), Fotos (Name, leer: keine)
// wieVorher: das Ziehen wie bis ECHTZIEHEN (in jedem Bild ohne neue Stelle Lichter und Schattengeometrie der ganzen Karte neu, in
// Bildern mit neuer Geometrie kein Echtzeit-Licht; echtLichtZiehenWieVorher)
struct ZiehArt {
    int regel = 0;
    bool veraltet = true;
    bool wieVorher = false;
    bool mitlaufen = true;   // Schritt 2: der Schatten des Gezogenen laeuft mit (echtLichtSchattenMitlaufen)
    std::string foto;
};
// wie jetzt (mit BHED_EZ_VORHER=1: wie karte1 bis ECHTZIEHEN), wie rc613, wie karte1 (ECHTRUCKLER)
ZiehArt artJetzt() {
    ZiehArt a;
    if (vorher()) {
        a.regel = 2;
        a.veraltet = false;
        a.wieVorher = true;
    }
    return a;
}
ZiehArt artRc613() {
    ZiehArt a;
    a.regel = 1;
    a.veraltet = false;
    a.wieVorher = true;
    return a;
}
ZiehArt artKarte1() {
    ZiehArt a;
    a.regel = 2;
    a.veraltet = false;
    a.wieVorher = true;
    return a;
}
void artSetzen(const ZiehArt& a) {
    ke::echtLichtBudgetRegel(a.regel);
    ke::echtLichtVeraltetZeigen(a.veraltet);
    ke::echtLichtZiehenWieVorher(a.wieVorher);
    ke::echtLichtSchattenMitlaufen(a.mitlaufen);
}
ZiehArt artOhneMitlaufen() {
    ZiehArt a = artJetzt();
    a.mitlaufen = false;
    return a;
}

std::string artText(const ZiehArt& a) {
    std::string t;
    if (a.regel == 1) { t += ", Budget nach der Uhr (wie rc613)"; }
    if (a.regel == 2) { t += ", Budget wie ECHTRUCKLER (karte1)"; }
    if (!a.veraltet) { t += ", Lichter mit ausstehendem Wuerfel fehlen"; }
    if (a.wieVorher) { t += ", Ziehen wie bis ECHTZIEHEN"; }
    if (!a.wieVorher && !a.mitlaufen) { t += ", Schatten des Gezogenen laeuft nicht mit"; }
    return t;
}

std::vector<Schritt> ziehenFolge(const std::string& name, std::function<void()> waehlen, std::function<karte::Vektor3f()> griff, int bilder, float schritt,
                                 const ZiehArt& art, std::shared_ptr<Folge> f, int jeBilder = 2) {
    std::vector<Schritt> s;
    auto z = std::shared_ptr<Ziehen>(f, &f->z);
    s.push_back(tu("ECHTZIEHEN " + name + ": waehlen" + artText(art), [waehlen, art, f, name] {
        f->name = name;
        f->z.foto = art.foto;
        artSetzen(art);
        waehlen();
        g_folgeMsaa = ke::editor().kameraE.msaa;
    }));
    s.push_back(ruhigWarten("ECHTZIEHEN " + name + ": ruhig vor dem Ziehen"));
    // ECHTRENNEN: das entscheidende Bild mit 1 Probe, dann zurueck zu den Proben des Teils
    s.push_back(tu("ECHTZIEHEN " + name + ": Kamera mit 1 Probe", [] { kameraProben(1); }));
    s.push_back(ruhigWarten("ECHTZIEHEN " + name + ": ruhig mit 1 Probe"));
    s.push_back(tu("ECHTZIEHEN " + name + ": Bild der Kamera vorher mit 1 Probe", [f] {
        f->vorher1 = kameraBildLesen();
        f->netzeVorher1 = netzText();
        kameraProben(0);
    }));
    s.push_back(ruhigWarten("ECHTZIEHEN " + name + ": ruhig mit den Proben des Teils"));
    s.push_back(tu("ECHTZIEHEN " + name + ": Bild der Kamera vorher", [f] {
        f->vorher = kameraBildLesen();
        f->zustandVorher = ke::echtLichtAktiv() ? ke::echtLichtZustandText() + "; " + netzText() : std::string();
        if (!f->z.foto.empty()) { kameraFoto(f->vorher, f->z.foto + "_vorher"); }
        if (muster()) { kartegpu::konstantenImmerHochladen(true); }
    }));
    s.push_back(ziehen("ECHTZIEHEN " + name + ": in XY ziehen (" + std::to_string(bilder) + " Stellen hin und zurueck, je " + std::to_string(jeBilder) +
                           " Bilder)",
                       griff, bilder, jeBilder, schritt, z));
    s.push_back(tu("ECHTZIEHEN " + name + ": Kamera mit 1 Probe nach dem Ziehen", [] { kameraProben(1); }));
    s.push_back(ruhigWarten("ECHTZIEHEN " + name + ": ruhig mit 1 Probe nach dem Ziehen"));
    s.push_back(tu("ECHTZIEHEN " + name + ": Bild der Kamera nachher mit 1 Probe", [f] {
        f->z.nachher1 = kameraBildLesen();
        f->z.netze1 = netzText();
        kartegpu::konstantenImmerHochladen(false);
        kameraProben(0);
    }));
    s.push_back(ruhigWarten("ECHTZIEHEN " + name + ": ruhig mit den Proben des Teils nach dem Ziehen"));
    s.push_back(tu("ECHTZIEHEN " + name + ": melden", [f] {
        ziehenMelden(f->z);
        artSetzen(artJetzt());
    }));
    return s;
}

// Variante 2 (Entscheidung main 20.11.): in jedem Bild des Ziehens lief das Echtzeit-Licht, keines baute Lichter oder Schattengeometrie
// der ganzen Karte neu, kein Licht im Bild fehlte (veraltete Wuerfel zeigen ihren alten Schatten)
Schritt variante2Pruefen(const std::string& text, std::shared_ptr<Folge> f) {
    return pruefe(text, [f] {
        const std::vector<ZiehBild>& v = f->z.bilder;
        std::size_t ohneLicht = 0;
        std::size_t neubauten = 0;
        std::size_t fehlend = 0;
        for (std::size_t i = 1; i + 1 < v.size(); ++i) {
            ohneLicht += v[i].echt ? 0U : 1U;
            neubauten += v[i].geoBauten;
            fehlend = std::max(fehlend, v[i].fehlend);
        }
        char t[300];
        std::snprintf(t, sizeof(t), "ZIEHEN %s Variante 2: %zu Bilder, ohne Echtzeit-Licht %zu, Neubauten der Schattengeometrie %zu, Lichter fehlend hoechstens %zu",
                      f->name.c_str(), v.size() >= 2 ? v.size() - 2 : 0U, ohneLicht, neubauten, fehlend);
        diag::detail(t);
        return f->z.fertig && v.size() > 4 && ohneLicht == 0 && neubauten == 0 && fehlend == 0;
    });
}

// ECHTRENNEN: die verschiedenen Bildpunkte (Kasten, die ersten 16 mit Farben vorher -> nachher) und beide Bilder in den Fotoordner
void bildUnterschiedMelden(const std::string& name, const KameraBild& a, const KameraBild& b) {
    if (!a.da || !b.da || a.breite != b.breite || a.hoehe != b.hoehe) { return; }
    int x0 = a.breite;
    int y0 = a.hoehe;
    int x1 = -1;
    int y1 = -1;
    std::string punkte;
    int gezeigt = 0;
    for (int y = 0; y < a.hoehe; ++y) {
        for (int x = 0; x < a.breite; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(a.breite) + static_cast<std::size_t>(x)) * 4U;
            if (a.rgba[i] == b.rgba[i] && a.rgba[i + 1] == b.rgba[i + 1] && a.rgba[i + 2] == b.rgba[i + 2]) { continue; }
            x0 = std::min(x0, x);
            y0 = std::min(y0, y);
            x1 = std::max(x1, x);
            y1 = std::max(y1, y);
            if (gezeigt++ < 16) {
                char t[96];
                std::snprintf(t, sizeof(t), " (%d %d: %d %d %d -> %d %d %d)", x, y, a.rgba[i], a.rgba[i + 1], a.rgba[i + 2], b.rgba[i], b.rgba[i + 1], b.rgba[i + 2]);
                punkte += t;
            }
        }
    }
    char k[160];
    std::snprintf(k, sizeof(k), "ECHTRENNEN %s: Bild %d x %d, anders im Kasten %d..%d x %d..%d:", name.c_str(), a.breite, a.hoehe, x0, x1, y0, y1);
    diag::detail(k + punkte);
    std::string datei = "ez_anders_" + name;
    for (char& c : datei) {
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) { c = '_'; }
    }
    kameraFoto(a, datei + "_vorher");
    kameraFoto(b, datei + "_nachher");
}

// ECHTRENNEN: entschieden wird mit den Bildern mit 1 Probe (mit BHED_EZ_BILD8=1 wie bisher mit denen des Ziehens); beide werden gemeldet
Schritt bildGleichPruefen(const std::string& text, std::shared_ptr<Folge> f) {
    return pruefe(text, [f] {
        std::size_t anders1 = 0;
        const std::string v1 = bildVergleich(f->vorher1, f->z.nachher1, anders1);
        std::size_t anders = 0;
        const std::string v = bildVergleich(f->vorher, f->z.nachher, anders);
        diag::detail("ZIEHEN " + f->name + " Bild nach dem Loslassen gegen vorher" + (bild8() ? "" : " (1 Probe, entscheidet)") + ": " + (bild8() ? v : v1));
        diag::detail("ZIEHEN " + f->name + " Bild mit " + std::to_string(g_folgeMsaa) + " Proben nach dem Loslassen gegen vorher" + (bild8() ? " (entscheidet)" : " (misst nur)") +
                     ": " + (bild8() ? v1 + " mit 1 Probe; " + v : v));
        if (!f->zustandVorher.empty() || !f->z.zustand.empty()) {
            diag::detail("ECHTRENNEN " + f->name + " Echtzeit-Licht vorher: " + f->zustandVorher);
            diag::detail("ECHTRENNEN " + f->name + " Echtzeit-Licht nachher: " + f->z.zustand);
            diag::detail("ECHTRENNEN " + f->name + " mit 1 Probe vorher: " + f->netzeVorher1 + "; nachher: " + f->z.netze1);
        }
        if (anders1 != 0 && anders1 != static_cast<std::size_t>(-1)) { bildUnterschiedMelden(f->name + " 1 Probe", f->vorher1, f->z.nachher1); }
        if (anders != 0 && anders != static_cast<std::size_t>(-1)) { bildUnterschiedMelden(f->name, f->vorher, f->z.nachher); }
        return f->z.fertig && (bild8() ? anders : anders1) == 0;
    });
}

std::vector<Schritt> klein() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("ECHTZIEHEN klein: Raum mit 16 Punktlichtern, acht Saeulen, misc_model; Echtzeit-Licht an", [] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.echtLicht.backen = false;
        kleineKarteSchreiben();
        (void)ke::karteOeffnen(kleineKarte());
        e.kameraE.modus = karte::KameraModus::Textur;
        if (msaaTest() > 0) { e.kameraE.msaa = msaaTest(); }
        (void)ke::ausfuehren("MouseDrag");
        ansichtSetzen(karte::Vektor3f(-440, -440, 300), karte::Vektor3f(-25, 45, 0), karte::Vektor3f(0, 0, 0), 0.5F);
        e.echtLicht.an = true;
    }));
    add(warteBis("ECHTZIEHEN klein: Texturen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(ruhigWarten("ECHTZIEHEN klein: alle Schattenwuerfel"));
    add(pruefe("ECHTZIEHEN klein: Echtzeit-Licht mit 17 Lichtern, alle Wuerfel fertig", [] {
        const ke::Editor& e = ke::editor();
        diag::detail("ZIEHEN klein: Lichter " + std::to_string(e.echtLicht.lichter) + ", Wuerfel " + std::to_string(e.echtLicht.wuerfel) + ", Szene " +
                     std::to_string(e.karte.entitaeten().size()) + " Entities");
        return ke::echtLichtAktiv() && e.echtLicht.lichter == 17 && e.echtLicht.wuerfelAusstehend == 0;
    }));
    const auto pinsel = [] { waehlePinsel(pinselBei(-128, -256)); };
    const auto pinselGriff = [] { return karte::Vektor3f(-128, -256, 0); };
    const auto licht = [] { waehleEntitaet(entitaetMit("light", "light", "200")); };
    const auto lichtGriff = [] { return entitaetOrt(entitaetMit("light", "light", "200")); };
    const auto modell = [] { waehleEntitaet(entitaetMit("misc_model", "", "")); };
    const auto modellGriff = [] { return entitaetOrt(entitaetMit("misc_model", "", "")); };
    struct Alle {
        std::shared_ptr<Folge> pinselUhr = std::make_shared<Folge>();
        std::shared_ptr<Folge> pinselEr = std::make_shared<Folge>();
        std::shared_ptr<Folge> pinselOhneMit = std::make_shared<Folge>();
        std::shared_ptr<Folge> pinsel = std::make_shared<Folge>();
        std::shared_ptr<Folge> licht = std::make_shared<Folge>();
        std::shared_ptr<Folge> modell = std::make_shared<Folge>();
        std::shared_ptr<Folge> ohne = std::make_shared<Folge>();
    };
    auto a = std::make_shared<Alle>();
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const ZiehArt jetzt = artJetzt();
    const ZiehArt uhr = artRc613();
    const ZiehArt echtruckler = artKarte1();
    // Saeule: mit der Regel bis ECHTRUCKLER (rc613), wie ECHTRUCKLER (karte1), mit der jetzigen, mit veralteten Wuerfeln
    dazu(ziehenFolge("klein Saeule (Uhr)", pinsel, pinselGriff, 40, 4.0F, uhr, a->pinselUhr));
    add(bildGleichPruefen("ECHTZIEHEN klein Saeule (Uhr): nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->pinselUhr));
    dazu(ziehenFolge("klein Saeule (ECHTRUCKLER)", pinsel, pinselGriff, 40, 4.0F, echtruckler, a->pinselEr));
    add(bildGleichPruefen("ECHTZIEHEN klein Saeule (ECHTRUCKLER): nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->pinselEr));
    dazu(ziehenFolge("klein Saeule (ohne Mitlaufen)", pinsel, pinselGriff, 40, 4.0F, artOhneMitlaufen(), a->pinselOhneMit));
    add(bildGleichPruefen("ECHTZIEHEN klein Saeule (ohne Mitlaufen): nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->pinselOhneMit));
    dazu(ziehenFolge("klein Saeule", pinsel, pinselGriff, 40, 4.0F, jetzt, a->pinsel));
    add(bildGleichPruefen("ECHTZIEHEN klein Saeule: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->pinsel));
    add(pruefe("ECHTZIEHEN klein Saeule: kein Bild des Ziehens bekommt das grosse Budget der Schattenwuerfel (1500 ms)", [a] {
        const std::size_t n = grosseBudgets(a->pinsel->z);
        diag::detail("ZIEHEN klein Saeule: Bilder des Ziehens mit grossem Budget " + std::to_string(n) + " von " + std::to_string(a->pinsel->z.bilder.size()) +
                     " (Uhr wie rc613: " + std::to_string(grosseBudgets(a->pinselUhr->z)) + ", wie ECHTRUCKLER: " + std::to_string(grosseBudgets(a->pinselEr->z)) + ")");
        return a->pinsel->z.fertig && n == 0;
    }));
    add(variante2Pruefen("ECHTZIEHEN klein Saeule: Echtzeit-Licht in jedem Bild des Ziehens, kein Neubau waehrend des Ziehens, kein Licht fehlt", a->pinsel));
    dazu(ziehenFolge("klein Licht", licht, lichtGriff, 40, 4.0F, jetzt, a->licht));
    add(bildGleichPruefen("ECHTZIEHEN klein Licht: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->licht));
    add(variante2Pruefen("ECHTZIEHEN klein Licht: Echtzeit-Licht in jedem Bild des Ziehens, kein Neubau waehrend des Ziehens, kein Licht fehlt", a->licht));
    dazu(ziehenFolge("klein misc_model", modell, modellGriff, 40, 4.0F, jetzt, a->modell));
    add(bildGleichPruefen("ECHTZIEHEN klein misc_model: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->modell));
    add(variante2Pruefen("ECHTZIEHEN klein misc_model: Echtzeit-Licht in jedem Bild des Ziehens, kein Neubau waehrend des Ziehens, kein Licht fehlt", a->modell));
    // Fotos fuer die Entscheidung, was waehrend des Ziehens zu sehen ist (Kamera 1920 x 1080): an der weitesten Stelle des Ziehens
    // und danach, je Regel
    add(tu("ECHTZIEHEN klein: Kamera fuer die Fotos 1920 x 1080", [] {
        ke::editor().kamFenster.messBreite = 1920;
        ke::editor().kamFenster.messHoehe = 1080;
    }));
    for (const auto& [art, foto] : {std::pair<ZiehArt, const char*>{artRc613(), "ez_klein_rc613"}, std::pair<ZiehArt, const char*>{artKarte1(), "ez_klein_karte1"},
                                     std::pair<ZiehArt, const char*>{artJetzt(), "ez_klein_jetzt"}}) {
        ZiehArt f = art;
        f.foto = foto;
        dazu(ziehenFolge(std::string("klein Foto ") + foto, pinsel, pinselGriff, 40, 4.0F, f, std::make_shared<Folge>()));
    }
    add(tu("ECHTZIEHEN klein: Kamera wieder in Fenstergroesse", [] {
        ke::editor().kamFenster.messBreite = 0;
        ke::editor().kamFenster.messHoehe = 0;
    }));
    // zum Vergleich: dieselbe Saeule ohne Echtzeit-Licht
    add(tu("ECHTZIEHEN klein: Echtzeit-Licht aus", [] { ke::editor().echtLicht.an = false; }));
    add(pause(0.3));
    dazu(ziehenFolge("klein Saeule ohne Echtzeit-Licht", pinsel, pinselGriff, 40, 4.0F, jetzt, a->ohne));
    add(tu("ECHTZIEHEN klein: Ende", [] {
        ke::Editor& e = ke::editor();
        e.kameraE.msaa = karte::KameraEinstellungen().msaa;
        e.echtLicht.an = false;
        e.karte.undo.alsGespeichertMarkieren();
    }));
    return s;
}

// --- die grosse Karte (BHED_KARTE_GROSS, duel_mos_espa) ---
// Dazu ein Licht und ein misc_model am ersten info_player_deathmatch; gezogen werden der Pinsel, dessen Mitte ihm am naechsten
// liegt, das Licht und das Modell.
std::vector<Schritt> gross() {
    std::vector<Schritt> s;
    const char* pfad = std::getenv("BHED_KARTE_GROSS");
    if (pfad == nullptr || pfad[0] == '\0') { return s; }
    const std::string karte = pfad;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto anker = std::make_shared<karte::Vektor3f>(0.0F, 0.0F, 0.0F);
    add(tu("ECHTZIEHEN gross: " + karte + ", Licht und misc_model dazu, Echtzeit-Licht an", [karte, anker] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.echtLicht.backen = false;
        (void)ke::karteOeffnen(karte);
        *anker = entitaetOrt(entitaetMit("info_player_deathmatch", "", ""));
        {
            karte::Befehl b(e.karte.undo, "entityCreate");
            auto l = e.karte.neueEntitaet("light", false);
            char o[96];
            std::snprintf(o, sizeof(o), "%.0f %.0f %.0f", static_cast<double>((*anker)[0] + 96.0F), static_cast<double>((*anker)[1]),
                          static_cast<double>((*anker)[2] + 96.0F));
            l->setzen("origin", o);
            l->setzen("light", "200");
            e.karte.entitaetEinfuegen(l);
            auto m = e.karte.neueEntitaet("misc_model", false);
            std::snprintf(o, sizeof(o), "%.0f %.0f %.0f", static_cast<double>((*anker)[0] - 96.0F), static_cast<double>((*anker)[1]),
                          static_cast<double>((*anker)[2] - 24.0F));
            m->setzen("origin", o);
            m->setzen("model", kModell);
            e.karte.entitaetEinfuegen(m);
        }
        e.kameraE.modus = karte::KameraModus::Textur;
        if (msaaTest() > 0) { e.kameraE.msaa = msaaTest(); }
        (void)ke::ausfuehren("MouseDrag");
        ansichtSetzen(*anker + karte::Vektor3f(-256, -256, 96), karte::Vektor3f(-15, 45, 0), *anker, 0.5F);
        // die Zeit der Shader, der Effekte und der Bewegung fest: das Bild nach dem Ziehen ist mit dem davor vergleichbar
        ke::spielbildZeitFest(10.0);
        ke::echtEffekteZeitFest(10000.0);
        ke::bewegungZeitFest(0.0);
        e.echtLicht.an = true;
    }));
    add(warteBis("ECHTZIEHEN gross: Texturen", [] { return ke::kameraBilderFertig(); }, 6000));
    add(ruhigWarten("ECHTZIEHEN gross: alle Schattenwuerfel"));
    add(tu("ECHTZIEHEN gross: Lage", [anker] {
        const ke::Editor& e = ke::editor();
        const auto p = pinselBei((*anker)[0], (*anker)[1]);
        const karte::Kasten g = p ? p->grenzen(e.karte.kontext) : karte::Kasten();
        char z[300];
        std::snprintf(z, sizeof(z), "ZIEHEN gross: Anker %.0f %.0f %.0f, Lichter %zu, Wuerfel %zu, Pinsel am Anker Mitte %.0f %.0f %.0f Ausdehnung %.0f %.0f %.0f",
                      static_cast<double>((*anker)[0]), static_cast<double>((*anker)[1]), static_cast<double>((*anker)[2]), e.echtLicht.lichter, e.echtLicht.wuerfel,
                      static_cast<double>(g.origin[0]), static_cast<double>(g.origin[1]), static_cast<double>(g.origin[2]), static_cast<double>(g.extents[0]),
                      static_cast<double>(g.extents[1]), static_cast<double>(g.extents[2]));
        diag::detail(z);
    }));
    struct Alle {
        std::shared_ptr<Folge> pinselUhr = std::make_shared<Folge>();
        std::shared_ptr<Folge> pinselEr = std::make_shared<Folge>();
        std::shared_ptr<Folge> pinselOhneMit = std::make_shared<Folge>();
        std::shared_ptr<Folge> pinsel = std::make_shared<Folge>();
        std::shared_ptr<Folge> licht = std::make_shared<Folge>();
        std::shared_ptr<Folge> modell = std::make_shared<Folge>();
        std::shared_ptr<Folge> ohne = std::make_shared<Folge>();
    };
    auto a = std::make_shared<Alle>();
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const auto pinsel = [anker] { waehlePinsel(pinselBei((*anker)[0], (*anker)[1])); };
    const auto pinselGriff = [anker] {
        const auto p = pinselBei((*anker)[0], (*anker)[1]);
        return p ? p->grenzen(ke::editor().karte.kontext).origin : *anker;
    };
    const auto licht = [] { waehleEntitaet(entitaetMit("light", "light", "200")); };
    const auto lichtGriff = [] { return entitaetOrt(entitaetMit("light", "light", "200")); };
    const auto modell = [] { waehleEntitaet(entitaetMit("misc_model", "model", kModell)); };
    const auto modellGriff = [] { return entitaetOrt(entitaetMit("misc_model", "model", kModell)); };
    const ZiehArt jetzt = artJetzt();
    const ZiehArt uhr = artRc613();
    const ZiehArt echtruckler = artKarte1();
    dazu(ziehenFolge("gross Pinsel (Uhr)", pinsel, pinselGriff, 24, 4.0F, uhr, a->pinselUhr));
    add(bildGleichPruefen("ECHTZIEHEN gross Pinsel (Uhr): nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->pinselUhr));
    dazu(ziehenFolge("gross Pinsel (ECHTRUCKLER)", pinsel, pinselGriff, 24, 4.0F, echtruckler, a->pinselEr));
    dazu(ziehenFolge("gross Pinsel (ohne Mitlaufen)", pinsel, pinselGriff, 24, 4.0F, artOhneMitlaufen(), a->pinselOhneMit));
    dazu(ziehenFolge("gross Pinsel", pinsel, pinselGriff, 24, 4.0F, jetzt, a->pinsel));
    add(bildGleichPruefen("ECHTZIEHEN gross Pinsel: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->pinsel));
    add(variante2Pruefen("ECHTZIEHEN gross Pinsel: Echtzeit-Licht in jedem Bild des Ziehens, kein Neubau waehrend des Ziehens, kein Licht fehlt", a->pinsel));
    dazu(ziehenFolge("gross Licht", licht, lichtGriff, 24, 4.0F, jetzt, a->licht));
    add(bildGleichPruefen("ECHTZIEHEN gross Licht: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->licht));
    add(variante2Pruefen("ECHTZIEHEN gross Licht: Echtzeit-Licht in jedem Bild des Ziehens, kein Neubau waehrend des Ziehens, kein Licht fehlt", a->licht));
    dazu(ziehenFolge("gross misc_model", modell, modellGriff, 24, 4.0F, jetzt, a->modell));
    add(bildGleichPruefen("ECHTZIEHEN gross misc_model: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", a->modell));
    add(variante2Pruefen("ECHTZIEHEN gross misc_model: Echtzeit-Licht in jedem Bild des Ziehens, kein Neubau waehrend des Ziehens, kein Licht fehlt", a->modell));
    // Fotos fuer den Bericht (Kamera 1920 x 1080): wie rc613 und jetzt, je vor, mitten im und nach dem Ziehen
    add(tu("ECHTZIEHEN gross: Kamera fuer die Fotos 1920 x 1080", [] {
        ke::editor().kamFenster.messBreite = 1920;
        ke::editor().kamFenster.messHoehe = 1080;
    }));
    for (const auto& [art, foto] : {std::pair<ZiehArt, const char*>{artRc613(), "ez_gross_rc613"}, std::pair<ZiehArt, const char*>{artJetzt(), "ez_gross_jetzt"}}) {
        ZiehArt f = art;
        f.foto = foto;
        dazu(ziehenFolge(std::string("gross Foto ") + foto, pinsel, pinselGriff, 24, 4.0F, f, std::make_shared<Folge>()));
    }
    add(tu("ECHTZIEHEN gross: Kamera wieder in Fenstergroesse", [] {
        ke::editor().kamFenster.messBreite = 0;
        ke::editor().kamFenster.messHoehe = 0;
    }));
    add(tu("ECHTZIEHEN gross: Echtzeit-Licht aus", [] { ke::editor().echtLicht.an = false; }));
    add(pause(0.3));
    dazu(ziehenFolge("gross Pinsel ohne Echtzeit-Licht", pinsel, pinselGriff, 24, 4.0F, jetzt, a->ohne));
    add(tu("ECHTZIEHEN gross: Ende, neue Karte", [] {
        ke::Editor& e = ke::editor();
        ke::spielbildZeitFest(-1.0);
        ke::echtEffekteZeitFest(-1.0);
        ke::bewegungZeitFest(-1.0);
        e.kamFenster.messBreite = 0;
        e.kamFenster.messHoehe = 0;
        e.kameraE.msaa = karte::KameraEinstellungen().msaa;
        e.echtLicht.an = false;
        e.karte.undo.alsGespeichertMarkieren();
        ke::neueKarte();
    }));
    add(pause(0.3));
    return s;
}

// --- Teil B: die Pfeile des Verschiebe-Griffs ---------------------------------------------------------------------------------
// Ein misc_model und ein Pinsel weit weg vom Ursprung (wie in vielen Karten), Werkzeug Translate (W). Die Kamera kreist um den
// Gewaehlten (Abstand 256, je Bild 3 Grad weiter, Neigung -30 und -10), je Bild die Pfeile aus der Zeichnung des Griffs
// (manipulatorZeichnung, Weltpunkte): Wie weit weicht jeder Pfeil von seiner Weltachse ab, und wie weit springt sein Ende im Bild?
// NRC zeichnet den Griff mit Pivot2World_worldSpace (libs/pivot.h) als volle 4x4-Matrix in OpenGL: die Pfeile liegen auf den
// Weltachsen, ihre Laenge bleibt im Bild gleich.
struct PfeilMessung {
    double abweichungMax = 0;   // Grad zwischen Pfeil (Welt) und Achse
    double sprungMax = 0;       // Bildpunkte: Ende des Pfeils gegen das vorige Bild, abzueglich der Bewegung der Mitte
    double laengeMin = 1e9;     // Bildpunkte der Pfeile
    double laengeMax = 0;
    int bilder = 0;
    int ohnePfeile = 0;
};

bool aufBild(const karte::Blick& bk, const karte::Vektor3f& p, double& x, double& y) {
    const karte::Matrix4& m = bk.sicht();
    const double w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15];
    if (w <= 1e-6) { return false; }
    x = (m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12]) / w;
    y = (m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13]) / w;
    const karte::Matrix4& v = bk.bildfeld();
    x *= v[0];
    y *= v[5];
    return true;
}

std::vector<Schritt> pfeile() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("ECHTZIEHEN Pfeile: leere Karte, misc_model bei (5000 -3000 200) und Pinsel bei (-6000 7000 64), Werkzeug Translate", [] {
        karteDialogeZu();
        setzeMaus(ImVec2{4.0F, 4.0F});   // nicht ueber einer Ansicht (sonst hebt sie einen Pfeil hervor)
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.karte.undo.alsGespeichertMarkieren();   // New Map ohne Rueckfrage
        ke::neueKarte();
        karte::pivotMassstabWieNrc(vorher());
        {
            karte::Befehl b(e.karte.undo, "entityCreate");
            auto m = e.karte.neueEntitaet("misc_model", false);
            m->setzen("origin", "5000 -3000 200");
            m->setzen("model", kModell);
            e.karte.entitaetEinfuegen(m);
            karte::TexturProjektion proj;
            karte::texdefStandard(karte::TexdefArt::Quake, proj);
            auto p = std::make_shared<karte::Pinsel>();
            p->quaderBauen(karte::Kasten(karte::Vektor3f(-6000, 7000, 64), karte::Vektor3f(32, 32, 32)), "textures/yavin/temple_stone2", proj,
                           e.karte.kontext);
            e.karte.weltHolenOderAnlegen()->kindEinfuegen(p);
        }
        e.kameraE.modus = karte::KameraModus::Textur;
        (void)ke::ausfuehren("MouseTranslate");
    }));
    struct Lauf {
        PfeilMessung m;
        karte::Vektor3f mitte{0, 0, 0};
        double vorher[3][2] = {};
        double mitteVorher[2] = {};
        bool vorherDa = false;
    };
    const auto kreisen = [&add](const std::string& name, std::function<void()> waehlen, std::function<karte::Vektor3f()> mitte, float neigung,
                                std::shared_ptr<PfeilMessung> aus) {
        auto l = std::make_shared<Lauf>();
        add(tu("ECHTZIEHEN Pfeile " + name + ": waehlen", [waehlen, l, mitte] {
            waehlen();
            l->mitte = mitte();
        }));
        add(pause(0.2));
        add({"ECHTZIEHEN Pfeile " + name + ": Kamera kreist (120 Bilder, je 3 Grad)", [l, neigung, aus, name](int b) {
                 ke::Editor& e = ke::editor();
                 // die Zeichnung dieses Bilds gehoert zur Kamera des vorigen Schritts (blicke[3] baut kameraZeichnen)
                 if (b >= 2) {
                     const karte::ManipZeichnung mz = ke::manipulatorZeichnung(3);
                     const karte::Blick& bk = e.blicke[3];
                     const karte::ManipFarbe farben[3] = {karte::kFarbeX, karte::kFarbeY, karte::kFarbeZ};
                     int gefunden = 0;
                     double mx = 0;
                     double my = 0;
                     double ende[3][2] = {};
                     for (int a = 0; a < 3; ++a) {
                         for (const auto& li : mz.draht) {
                             if (!(li.farbe == farben[a])) { continue; }
                             karte::Vektor3f d = li.b - li.a;
                             const double n = std::sqrt(static_cast<double>(d[0]) * d[0] + static_cast<double>(d[1]) * d[1] + static_cast<double>(d[2]) * d[2]);
                             if (n <= 0) { continue; }
                             const double c = std::clamp(static_cast<double>(d[a]) / n, -1.0, 1.0);
                             aus->abweichungMax = std::max(aus->abweichungMax, std::acos(c) * 180.0 / 3.14159265358979);
                             double ax = 0;
                             double ay = 0;
                             double bx = 0;
                             double by = 0;
                             if (aufBild(bk, li.a, ax, ay) && aufBild(bk, li.b, bx, by)) {
                                 ende[a][0] = bx;
                                 ende[a][1] = by;
                                 mx = ax;
                                 my = ay;
                                 const double lp = std::hypot(bx - ax, by - ay);
                                 aus->laengeMin = std::min(aus->laengeMin, lp);
                                 aus->laengeMax = std::max(aus->laengeMax, lp);
                                 ++gefunden;
                             }
                             break;
                         }
                     }
                     if (gefunden == 3) {
                         if (l->vorherDa) {
                             for (int a = 0; a < 3; ++a) {
                                 const double sx = (ende[a][0] - mx) - (l->vorher[a][0] - l->mitteVorher[0]);
                                 const double sy = (ende[a][1] - my) - (l->vorher[a][1] - l->mitteVorher[1]);
                                 aus->sprungMax = std::max(aus->sprungMax, std::hypot(sx, sy));
                             }
                         }
                         for (int a = 0; a < 3; ++a) {
                             l->vorher[a][0] = ende[a][0];
                             l->vorher[a][1] = ende[a][1];
                         }
                         l->mitteVorher[0] = mx;
                         l->mitteVorher[1] = my;
                         l->vorherDa = true;
                         ++aus->bilder;
                     } else {
                         ++aus->ohnePfeile;
                         l->vorherDa = false;
                     }
                 }
                 // Kamera fuer das naechste Bild: 3 Grad weiter um die Mitte
                 const float gier = 3.0F * static_cast<float>(b);
                 const double g = gier * 3.14159265358979 / 180.0;
                 const double n = neigung * 3.14159265358979 / 180.0;
                 const karte::Vektor3f vorn(static_cast<float>(std::cos(n) * std::cos(g)), static_cast<float>(std::cos(n) * std::sin(g)), static_cast<float>(std::sin(n)));
                 e.kamera.ursprung = l->mitte - vorn * 256.0F;
                 e.kamera.winkel = karte::Vektor3f(neigung, gier, 0);
                 ke::neuZeichnen();
                 if (b < 121) { return false; }
                 char z[300];
                 std::snprintf(z, sizeof(z), "PFEILE %s: %d Bilder (ohne Pfeile %d), Abweichung von der Weltachse hoechstens %.3f Grad, Sprung der Pfeilenden hoechstens %.1f "
                               "Bildpunkte je 3 Grad, Laenge %.1f bis %.1f Bildpunkte",
                               name.c_str(), aus->bilder, aus->ohnePfeile, aus->abweichungMax, aus->sprungMax, aus->laengeMin, aus->laengeMax);
                 diag::detail(z);
                 return true;
             }});
    };
    auto modellUnten = std::make_shared<PfeilMessung>();
    auto modellFlach = std::make_shared<PfeilMessung>();
    auto pinselUnten = std::make_shared<PfeilMessung>();
    const auto modellWaehlen = [] { waehleEntitaet(entitaetMit("misc_model", "", "")); };
    const auto pinselWaehlen = [] { waehlePinsel(pinselBei(-6000, 7000)); };
    const auto modellMitte = [] { return karte::Vektor3f(5000, -3000, 200); };
    const auto pinselMitte = [] { return karte::Vektor3f(-6000, 7000, 64); };
    kreisen("misc_model, Neigung -30", modellWaehlen, modellMitte, -30.0F, modellUnten);
    kreisen("misc_model, Neigung -10", modellWaehlen, modellMitte, -10.0F, modellFlach);
    kreisen("Pinsel, Neigung -30", pinselWaehlen, pinselMitte, -30.0F, pinselUnten);
    add(pruefe("ECHTZIEHEN Pfeile: die drei Pfeile liegen in jedem Bild auf ihren Weltachsen (weniger als 0,1 Grad), am misc_model und am Pinsel",
               [modellUnten, modellFlach, pinselUnten] {
                   bool gut = true;
                   for (const auto& m : {modellUnten, modellFlach, pinselUnten}) { gut = gut && m->bilder >= 60 && m->abweichungMax < 0.1; }
                   return gut;
               }));
    add(tu("ECHTZIEHEN Pfeile: Werkzeug Resize, neue Karte", [] {
        karte::pivotMassstabWieNrc(false);
        (void)ke::ausfuehren("MouseDrag");
        ke::editor().karte.undo.alsGespeichertMarkieren();
        ke::neueKarte();
    }));
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s = stufe9c::einrichten();
    s.push_back(tu(std::string("ECHTZIEHEN: Rechnungen ") + (vorher() ? "bis ECHTZIEHEN (BHED_EZ_VORHER=1)" : "von jetzt"), [] {
        artSetzen(artJetzt());
        ke::echtLichtSummen(probe());
    }));
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    std::vector<Schritt> innen;
    const auto innenDazu = [&innen](std::vector<Schritt> v) {
        for (Schritt& x : v) { innen.push_back(std::move(x)); }
    };
    if (teilGewaehlt("pfeile")) { innenDazu(pfeile()); }
    if (teilGewaehlt("klein")) { innenDazu(klein()); }
    if (teilGewaehlt("gross")) { innenDazu(gross()); }
    dazu(mitEditorZeichner("ECHTZIEHEN", std::move(innen)));
    if (probe()) {
        s.push_back(pruefe("ECHTZIEHEN: Gegenproben der schnelleren Wege (Raster der Leere, gemerkte Antworten der Shader) ohne Abweichung", [] {
            std::size_t proben = 0;
            const std::size_t ab = ke::echtLichtProbeAbweichungen(&proben);
            diag::detail("ZIEHEN Gegenproben: " + std::to_string(proben) + " verglichen, " + std::to_string(ab) + " Abweichungen");
            return proben > 0 && ab == 0;
        }));
    }
    s.push_back(tu("ECHTZIEHEN: neue Karte, zurueck zu Events", [] {
        ke::echtLichtBudgetRegel(0);
        ke::echtLichtVeraltetZeigen(true);
        ke::echtLichtZiehenWieVorher(false);
        ke::echtLichtSchattenMitlaufen(true);
        ke::echtLichtSummen(false);
        karte::pivotMassstabWieNrc(false);
        ke::editor().karte.undo.alsGespeichertMarkieren();
        ke::neueKarte();
        g_app->leftMode = 0;
    }));
    return s;
}

}  // namespace echtziehen
