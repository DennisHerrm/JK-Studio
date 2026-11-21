// app_karte_echtlicht.cpp - Karten-Editor Stufe 7 Punkt 5: Echtzeit-Licht in der
// Kamera und Schnell-Backen im Hintergrund (eigene Funktion, nicht in
// NetRadiant-Custom; siehe karte_echtlicht.h).
//
// a) Vorschau: die Lichter der Karte wie q3map2 -light (bhed/karte/echtlicht.h),
//    rc610 LICHT1: alle, deren Huelle im Bild liegt; jedes Licht mit seinem
//    Schattenwuerfel, der bleibt, bis sich in seiner Huelle etwas aendert (beim
//    Einschalten alle vorberechnet); die Sonne mit einer Schattenkarte ueber die
//    ganze Karte. Beschriftet als Vorschau - kein Bounce, kein Filter.
// b) Schnell-Backen: nach einer Pause ohne Aenderung baut bhed_q3map2 die Karte
//    (-bsp -meta, -vis -fast, -light -fast) in einen eigenen temporaeren Ordner,
//    mit Prioritaet "Leerlauf"; eine neue Aenderung bricht den Bau ab. Danach
//    zeigt die Kamera die gebauten Flaechen mit ihren echten Lightmaps, bis sich
//    die Karte wieder aendert. Die Karte des Anwenders und eine .bsp neben ihr
//    bleiben unberuehrt.
//
//   Copyright (C) 2026 BehavEd-Remake contributors. GPL v2 (LICENSE).
#include "karte_echtlicht.h"

#include "karte_bau_plattform.h"
#include "karte_dxr.h"   // DXR (rc612): Schattenstrahlen statt Schattenkarten
#include "karteneditor.h"
#include "platform.h"

#include "bhed/bspgeo.h"
#include "bhed/diag.h"
#include "bhed/gpuconst.h"
#include "bhed/gpushader.h"
#include "bhed/i18n.h"
#include "bhed/karte/echtlicht.h"
#include "bhed/karte/kartenformat.h"
#include "bhed/karte/optimierer.h"
#include "bhed/karte/patch.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/spielkollision.h"
#include "bhed/mapview.h"
#include "bhed/schattenatlas.h"
#include "bhed/stabilsort.h"
#include "bhed/regelwerk.h"
#include "bhed/wave.h"

#include <process.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <set>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace bhed::gui {
bool lumpEditKarteSpielbild(std::shared_ptr<const std::string>& daten, std::uint64_t& nummer);   // app_lumpedit.cpp
int drawfogJetzt();   // app_regelwerk.cpp, NEBEL2: r_drawfog wie im Spiel
bool nebel3Aus(char punkt);   // app_regelwerk.cpp, NEBEL3: nur Selbsttest (BHED_NEBEL3_AUS)
}  // namespace bhed::gui

namespace bhed::gui::karteneditor {

using i18n::Str;

namespace {

namespace fs = std::filesystem;
using karte::EchtLicht;
using karte::Vektor3f;

Editor& ed() { return editor(); }

// --- a) Vorschau --------------------------------------------------------------------

std::string kleinName(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

// REST8: der Eintrag eines Shaders, den bhed_q3map2 beim Bauen nimmt (Spielkontext::q3map2, bhed/karte/q3map2shader.h) - bis
// REST8 der des Shader-Inventars von NetRadiant-Custom (erste Definition in NRCs Ladefolge), der bei doppelten Namen oft ein
// anderer ist. nullptr: q3map2 kennt kein Skript dieses Namens.
const karte::Q3map2ShaderEintrag* q3map2Eintrag(const std::string& shader) {
    if (!ed().karteSpiel) { return nullptr; }
    const auto& m = ed().karteSpiel->q3map2.eintraege;
    const auto it = m.find(kleinName(shader));
    return it == m.end() ? nullptr : &it->second;
}

// ECHTGLOW (Tester 20.11.: Kristalle leuchten im Spiel, im Echtzeit-Licht nicht): der Eintrag des Spiels fuer einen Shader, den
// bhed_q3map2 nicht kennt. Gibt es <shaderPath>/shaderlist.txt, liest q3map2 nur die dort genannten Dateien (LoadShaderInfo,
// q3map2/shaders.cpp:1806-1856) - Jedi Academy bringt eine lose base/shaders/shaderlist.txt mit 40 Dateien mit, die .shader eines
// eigenen Pakets steht nicht darin. Das Spiel liest jede .shader unter shaders/ (ScanAndLoadShaderFiles, tr_shader.cpp OpenJK:
// ri.FS_ListFiles( "shaders", ".shader" ), MD9 gleich) und zeichnet die Flaeche mit ihren Stufen; q3map2 baut sie wie eine Textur
// ohne Skript. Was der Bau aus dem Skript liest (Licht, nodraw, Ecklicht, Nebel), bleibt bei q3map2; was das Spiel zeichnet
// (Stufen, erste Stufe, Himmel, Portal), nimmt fuer solche Shader den Eintrag des Spiels. nullptr: q3map2 kennt ihn (REST8) oder
// das Spiel auch nicht. BHED_EG_VORHER=1: wie bis ECHTGLOW (nur q3map2).
const std::string* spielEintragOhneQ3map2(const std::string& shader) {
    if (!ed().karteSpiel || echtGlowVorher() || q3map2Eintrag(shader) != nullptr) { return nullptr; }
    const auto& m = ed().karteSpiel->spielShader;
    const auto it = m.find(kleinName(shader));
    return it == m.end() ? nullptr : &it->second;
}

// Shader-Skripte (q3map_surfacelight, q3map_sun, q3map_lightRGB), je Shader einmal zerlegt.
// ECHTZIEHEN: Hashtabelle statt std::map (die Namen haben lange gleiche Anfaenge "textures/..."; die Schattengeometrie fragt je
// Flaeche) und der zuletzt gefragte Name vorweg (die Flaechen eines Pinsels tragen meist denselben Shader). Die Eintraege einer
// std::unordered_map behalten ihre Adresse, solange sie nicht geloescht werden (g_skripte.clear() setzt auch den letzten zurueck).
std::unordered_map<std::string, karte::ShaderSkript> g_skripte;
const std::string* g_skriptLetzterName = nullptr;
const karte::ShaderSkript* g_skriptLetzter = nullptr;
const karte::ShaderSkript& skript(const std::string& shader) {
    if (g_skriptLetzter != nullptr && *g_skriptLetzterName == shader) { return *g_skriptLetzter; }
    auto it = g_skripte.find(shader);
    if (it == g_skripte.end()) {
        karte::ShaderSkript s;
        if (const karte::Q3map2ShaderEintrag* e = q3map2Eintrag(shader)) { s = karte::shaderSkriptLesen(e->text, shader); }
        it = g_skripte.emplace(shader, s).first;
    }
    g_skriptLetzterName = &it->first;
    g_skriptLetzter = &it->second;
    return it->second;
}

// LoadShaderImages (shaders.cpp): lightImage = q3map_lightImage, sonst das Shaderbild;
// si.color = ColorNormalize(averageColor) (die Normierung macht echtlicht.cpp).
std::map<std::string, Vektor3f> g_lichtBildFarben;
Vektor3f shaderFarbe(const std::string& sh) {
    const karte::ShaderSkript& s = skript(sh);
    if (!s.lichtBild.empty()) {
        const auto it = g_lichtBildFarben.find(s.lichtBild);
        if (it != g_lichtBildFarben.end()) { return it->second; }
        std::vector<unsigned char> rgba;
        int b = 0;
        int h = 0;
        if (kartenBildRgba(s.lichtBild, rgba, b, h) && b > 0 && h > 0) {
            double c[3] = {0, 0, 0};
            const std::size_t n = static_cast<std::size_t>(b) * static_cast<std::size_t>(h);
            for (std::size_t i = 0; i < n; ++i) {
                for (int k = 0; k < 3; ++k) { c[k] += rgba[i * 4 + static_cast<std::size_t>(k)]; }
            }
            const Vektor3f f(static_cast<float>(c[0] / n), static_cast<float>(c[1] / n), static_cast<float>(c[2] / n));
            g_lichtBildFarben.emplace(s.lichtBild, f);
            return f;
        }
        // "if no light image, use shader image" (shaders.cpp LoadShaderImages)
    }
    float rgb[3] = {1, 1, 1};
    if (kameraLichtFarbe(sh, rgb)) { return Vektor3f(rgb[0], rgb[1], rgb[2]); }
    return Vektor3f(1, 1, 1);
}

// SkyProbes: die sechs Bilder der skyParms (je Name einmal)
std::map<std::string, std::vector<karte::EchtSonne::Probe>> g_himmelsProben;
const std::vector<karte::EchtSonne::Probe>& himmelsProben(const std::string& basis) {
    const auto it = g_himmelsProben.find(basis);
    if (it != g_himmelsProben.end()) { return it->second; }
    static const char* const endungen[6] = {"_lf", "_rt", "_ft", "_bk", "_up", "_dn"};
    std::vector<unsigned char> bilder[6];
    int b[6] = {0, 0, 0, 0, 0, 0};
    int h[6] = {0, 0, 0, 0, 0, 0};
    const std::vector<unsigned char>* zeiger[6] = {};
    for (int i = 0; i < 6; ++i) {
        if (kartenBildRgba(basis + endungen[i], bilder[i], b[i], h[i])) { zeiger[i] = &bilder[i]; }
    }
    return g_himmelsProben.emplace(basis, karte::echtHimmelsProben(zeiger, b, h)).first->second;
}

struct LichtWelt {
    std::size_t geoStand = static_cast<std::size_t>(-1);
    std::size_t entStand = static_cast<std::size_t>(-1);
    std::vector<EchtLicht> flaechen;   // Flaechenlicht und Sonnen der Himmel (haengen an der Geometrie)
    karte::EchtLichtWelt welt;         // alles zusammen
    karte::Kasten grenzen{Vektor3f(0, 0, 0), Vektor3f(0, 0, 0)};
    std::size_t nummer = 0;            // rc610 LICHT1: je neu gesammelter Lichterliste eins mehr
};
LichtWelt g_welt;

// Die Schluessel der Lichter (und ihrer Ziele) - aendert sich auch beim Ziehen,
// ehe ein Rueckgaengig-Schritt entsteht.
std::size_t lichtSignatur() {
    std::size_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const std::string& s) {
        for (const unsigned char c : s) { h = (h ^ c) * 1099511628211ULL; }
        h = (h ^ 0xFF) * 1099511628211ULL;
    };
    for (const auto& e : ed().karte.entitaeten()) {
        const std::string& k = e->klassenname();
        const bool licht = k.size() >= 5 && (k[0] == 'l' || k[0] == 'L');
        if (!licht && e->wert("targetname").empty() && e != ed().karte.welt()) { continue; }
        for (const auto& [s, w] : e->schluessel()) {
            dazu(s);
            dazu(w);
        }
    }
    return h;
}

std::size_t g_neuGeladenStand = 0;   // Stufe 9d: ed.neuGeladen beim letzten Leeren der Shader-Zwischenspeicher
// FIX2 P11: spielDarstellung je Shader (haengt an skript() und echtShaderInfo, also an denselben Ereignissen wie deren Speicher)
std::map<std::string, SpielDarstellung> g_darstellungen;

// Stufe 9d: Flush & Reload Shaders - die Skripte neu lesen. NEBEL613: eigene Funktion, weil schon die Geometrie der Kamera (vor
// weltAktualisieren) ueber nebelListe die Skripte fragt - sonst laege dort ein Bild lang der alte Nebel.
void shaderSpeicherPruefen() {
    if (g_neuGeladenStand == ed().neuGeladen) { return; }
    g_neuGeladenStand = ed().neuGeladen;
    g_skriptLetzterName = nullptr;
    g_skriptLetzter = nullptr;
    g_skripte.clear();
    g_darstellungen.clear();
    g_lichtBildFarben.clear();
    g_himmelsProben.clear();
}

// ECHTZIEHEN (Selbsttest): Pruefsummen der Schattengeometrie und der Lichter nach jedem Bau (echtLichtSummen), dazu Gegenproben der
// schnelleren Wege (Raster der Leere gegen alle Kaesten, gemerkte Antworten der Shader gegen neu gefragte): Abweichungen gesamt
bool g_summen = false;
std::size_t g_probeAbweichungen = 0;
std::size_t g_proben = 0;
// ECHTZIEHEN (Entscheidung main 20.11., Variante 2): waehrend eines Ziehens - ein Befehl bleibt ueber Bilder offen (Griff, Ziehen in
// 2D, neuer Pinsel, Gelaende formen) - bleiben die Lichter aus der Geometrie und die Schattengeometrie auf dem Stand vor dem Ziehen;
// neu gebaut wird nach dem Loslassen. Bis ECHTZIEHEN baute jedes Bild ohne neue Stelle beides fuer die ganze Karte neu (duel_mos_espa
// rund 65 + 98 ms), und in jedem Bild mit neuer Stelle setzte das Echtzeit-Licht aus. g_ziehenWieVorher: Selbsttest, wie bis dahin.
bool g_ziehenWieVorher = false;
// ECHTZIEHEN Schritt 2 (main 20.11.): der Schatten des Gezogenen laeuft waehrend des Ziehens mit (nur Schattenwuerfel; Sonnenkarten und
// Schattenstrahlen bleiben auf dem Stand vor dem Ziehen). g_mitlaufen: Schalter (Selbsttest, Messung mit und ohne)
bool g_mitlaufen = true;
std::uint64_t summeDazu(std::uint64_t h, const void* d, std::size_t n) {
    const auto* b = static_cast<const unsigned char*>(d);
    for (std::size_t i = 0; i < n; ++i) { h = (h ^ b[i]) * 1099511628211ULL; }
    return h;
}
// die Werte der Lichter ohne den Zeiger auf die Entitaet (zwischen zwei Programmen vergleichbar)
std::uint64_t lichterSumme(const karte::EchtLichtWelt& w) {
    std::uint64_t h = 1469598103934665603ULL;
    const float u[9] = {w.umgebung[0], w.umgebung[1], w.umgebung[2], w.minimum[0], w.minimum[1], w.minimum[2], w.minimumEcken[0], w.minimumEcken[1],
                        w.minimumEcken[2]};
    h = summeDazu(h, u, sizeof(u));
    for (const EchtLicht& l : w.lichter) {
        const float f[19] = {l.ursprung[0], l.ursprung[1], l.ursprung[2], l.farbe[0], l.farbe[1], l.farbe[2], l.photonen, l.fade, l.winkelSkala, l.extraAbstand,
                             l.normale[0], l.normale[1], l.normale[2], l.radiusJeAbstand, l.sonnenRichtung[0], l.sonnenRichtung[1], l.sonnenRichtung[2], l.huelle,
                             l.add};
        const int i[8] = {static_cast<int>(l.art), l.linear ? 1 : 0, l.winkel ? 1 : 0, l.negativ ? 1 : 0, l.stil, l.zweiseitig ? 1 : 0, l.himmel ? 1 : 0,
                          l.sonnenGruppe * 1000 + l.sonnenProbe};
        h = summeDazu(summeDazu(h, f, sizeof(f)), i, sizeof(i));
        for (const Vektor3f& v : l.wicklung) { h = summeDazu(h, &v[0], 3 * sizeof(float)); }
    }
    return h;
}

// halten: ein Ziehen laeuft - die Lichter aus der Geometrie bleiben (ECHTZIEHEN), die der Entities folgen
void weltAktualisieren(std::size_t geoStand, bool halten) {
    LichtWelt& w = g_welt;
    static std::size_t weltNeuGeladen = 0;
    shaderSpeicherPruefen();
    if (weltNeuGeladen != ed().neuGeladen) {
        weltNeuGeladen = ed().neuGeladen;
        w.geoStand = static_cast<std::size_t>(-1);
        w.entStand = static_cast<std::size_t>(-1);
    }
    const auto tFlaechen = std::chrono::steady_clock::now();
    if (w.geoStand != geoStand && !(halten && w.geoStand != static_cast<std::size_t>(-1))) {
        w.geoStand = geoStand;
        // ECHTZIEHEN: die Antworten je Shader merken - echtLichterSammeln fragt je Flaeche; die Antwort haengt nur am Namen
        std::unordered_map<std::string, karte::EchtFlaechenShader> flaechenMerk;
        const auto flaechenRoh = [](const std::string& sh) {
                const karte::ShaderSkript& s = skript(sh);
                karte::EchtFlaechenShader r;
                r.flaechenlicht = static_cast<float>(s.flaechenlicht);
                if (s.lichtFarbe) {
                    r.farbe = Vektor3f(static_cast<float>(s.lichtRGB[0]), static_cast<float>(s.lichtRGB[1]), static_cast<float>(s.lichtRGB[2]));
                } else {
                    r.farbe = shaderFarbe(sh);
                }
                r.unterteilung = static_cast<float>(s.lichtUnterteilung);
                r.backsplashAnteil = static_cast<float>(s.backsplashAnteil);
                r.backsplashWeite = static_cast<float>(s.backsplashWeite);
                r.himmel = s.himmel;
                r.zweiseitig = s.zweiseitig || s.nebel;
                r.autosprite = s.autosprite;   // Stufe 9d
                return r;
        };
        // TEMPO Teil 3: die letzte Antwort vorweg (die Flaechen eines Pinsels haben meist denselben Shader)
        std::string letzterName;
        karte::EchtFlaechenShader letzteAntwort;
        bool letzteDa = false;
        const karte::EchtLichtWelt f = karte::echtLichterSammeln(
            ed().karte,
            [&flaechenMerk, &flaechenRoh, &letzterName, &letzteAntwort, &letzteDa](const std::string& sh) {
                if (letzteDa && !g_summen && sh == letzterName) { return letzteAntwort; }
                const auto it = flaechenMerk.find(sh);
                if (it != flaechenMerk.end() && g_summen) {   // Gegenprobe: neu gefragt dasselbe?
                    const karte::EchtFlaechenShader n = flaechenRoh(sh);
                    const karte::EchtFlaechenShader& a = it->second;
                    ++g_proben;
                    g_probeAbweichungen += (n.flaechenlicht == a.flaechenlicht && n.farbe == a.farbe && n.unterteilung == a.unterteilung &&
                                            n.backsplashAnteil == a.backsplashAnteil && n.backsplashWeite == a.backsplashWeite && n.himmel == a.himmel &&
                                            n.zweiseitig == a.zweiseitig && n.autosprite == a.autosprite)
                                               ? 0U
                                               : 1U;
                }
                const karte::EchtFlaechenShader& a = it != flaechenMerk.end() ? it->second : flaechenMerk.emplace(sh, flaechenRoh(sh)).first->second;
                letzterName = sh;
                letzteAntwort = a;
                letzteDa = true;
                return a;
            },
            [](const std::string& sh) {
                const karte::ShaderSkript& s = skript(sh);
                karte::EchtSonne r;
                r.da = s.sonne;
                r.farbe = Vektor3f(static_cast<float>(s.sonneFarbe[0]), static_cast<float>(s.sonneFarbe[1]), static_cast<float>(s.sonneFarbe[2]));
                r.staerke = static_cast<float>(s.sonneStaerke);
                r.grad = static_cast<float>(s.sonneGrad);
                r.hoehe = static_cast<float>(s.sonneHoehe);
                for (const karte::ShaderSkript::Sonne& so : s.sonnen) {
                    r.sonnen.push_back({Vektor3f(static_cast<float>(so.farbe[0]), static_cast<float>(so.farbe[1]), static_cast<float>(so.farbe[2])),
                                        static_cast<float>(so.staerke), static_cast<float>(so.grad), static_cast<float>(so.hoehe),
                                        static_cast<float>(so.abweichung * 3.14159265358979 / 180.0), so.proben});   // Stufe 9d: q3map_sunExt
                }
                for (const karte::ShaderSkript::Himmelslicht& h : s.himmelsLichter) {
                    r.himmel.push_back({static_cast<float>(h.wert), h.schritte, h.horizontMin, h.horizontMax});
                }
                if (!r.himmel.empty()) {
                    r.shaderFarbe = shaderFarbe(sh);
                    if (!s.himmelsBild.empty()) { r.proben = himmelsProben(s.himmelsBild); }
                }
                return r;
            });
        w.flaechen.clear();
        for (const EchtLicht& l : f.lichter) {
            if (l.art == EchtLicht::Art::Flaeche || (l.art == EchtLicht::Art::Sonne && l.quelle == nullptr)) {
                w.flaechen.push_back(l);
                // Flaechenlichter mit Ecken: die Ecken haengen am Licht
            }
        }
        // Grenzen der Welt (fuer die Schattenkarte der Sonne)
        bool erst = true;
        Vektor3f mn(0, 0, 0);
        Vektor3f mx(0, 0, 0);
        for (const auto& e : ed().karte.entitaeten()) {
            for (const auto& p : e->kinder()) {
                if (p->art() != karte::Primitiv::Art::Pinsel) { continue; }
                const karte::Kasten b = static_cast<const karte::Pinsel&>(*p).grenzen(ed().karte.kontext);
                const Vektor3f a = b.origin - b.extents;
                const Vektor3f z = b.origin + b.extents;
                for (int i = 0; i < 3; ++i) {
                    mn[i] = erst ? a[i] : std::min(mn[i], a[i]);
                    mx[i] = erst ? z[i] : std::max(mx[i], z[i]);
                }
                erst = false;
            }
        }
        w.grenzen = karte::Kasten((mn + mx) * 0.5F, (mx - mn) * 0.5F);
        w.entStand = static_cast<std::size_t>(-1);
    }
    const auto tEnt = std::chrono::steady_clock::now();
    const std::size_t sig = lichtSignatur();
    if (w.entStand != sig) {
        w.entStand = sig;
        karte::EchtLichtWelt e = karte::echtLichterSammeln(ed().karte, nullptr, nullptr);
        e.lichter.insert(e.lichter.end(), w.flaechen.begin(), w.flaechen.end());
        w.welt = std::move(e);
        ++w.nummer;
        if (g_summen) { ed().echtLicht.teile.weltSumme = lichterSumme(w.welt); }
    }
    const auto tFertig = std::chrono::steady_clock::now();
    ed().echtLicht.teile.weltFlaechen = std::chrono::duration<double, std::milli>(tEnt - tFlaechen).count();
    ed().echtLicht.teile.weltEntitaeten = std::chrono::duration<double, std::milli>(tFertig - tEnt).count();
}

std::size_t g_bild = 0;
// Sonnenkarten: Kaskade 0 (ganze Karte), 1 (um die Kamera), Himmelssonnen
struct SonnenKarte {
    bool gueltig = false;
    Vektor3f richtung{0, 0, 0};
    Vektor3f mitte{0, 0, 0};
    std::size_t geoStand = 0;
};
std::array<SonnenKarte, 2> g_kaskade;
std::array<SonnenKarte, kartegpu::kHimmelSonnenMax> g_himmelKarten;

bool gleicherOrt(const Vektor3f& a, const Vektor3f& b) {
    return std::fabs(a[0] - b[0]) < 0.01F && std::fabs(a[1] - b[1]) < 0.01F && std::fabs(a[2] - b[2]) < 0.01F;
}

kartegpu::LichtGpu gpuLicht(const EchtLicht& l, std::vector<float>& ecken) {
    kartegpu::LichtGpu g{};
    g.pos[0] = l.ursprung[0];
    g.pos[1] = l.ursprung[1];
    g.pos[2] = l.ursprung[2];
    g.pos[3] = l.photonen;
    g.farbe[0] = l.farbe[0];
    g.farbe[1] = l.farbe[1];
    g.farbe[2] = l.farbe[2];
    g.farbe[3] = l.art == EchtLicht::Art::Punkt ? 0.0F : l.art == EchtLicht::Art::Spot ? 1.0F : l.art == EchtLicht::Art::Sonne ? 2.0F : 3.0F;
    const Vektor3f r = l.art == EchtLicht::Art::Sonne ? l.sonnenRichtung : l.normale;
    g.richtung[0] = r[0];
    g.richtung[1] = r[1];
    g.richtung[2] = r[2];
    g.richtung[3] = l.radiusJeAbstand;
    g.werte[0] = l.linear ? 1.0F : 0.0F;
    g.werte[1] = l.winkel ? 1.0F : 0.0F;
    g.werte[2] = l.fade;
    g.werte[3] = l.huelle;
    g.mehr[0] = -1.0F;
    g.mehr[1] = 0;
    g.mehr[2] = l.winkelSkala;
    g.mehr[3] = l.extraAbstand;
    if (l.art == EchtLicht::Art::Flaeche && l.wicklung.size() >= 3) {
        g.flaeche[0] = l.add;
        g.flaeche[1] = l.zweiseitig ? 1.0F : 0.0F;
        g.flaeche[2] = static_cast<float>(ecken.size() / 3);
        g.flaeche[3] = static_cast<float>(l.wicklung.size());
        float radius = 0;
        for (const Vektor3f& v : l.wicklung) {
            ecken.push_back(v[0]);
            ecken.push_back(v[1]);
            ecken.push_back(v[2]);
            const Vektor3f d = v - l.ursprung;
            radius = std::max(radius, std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
        }
        float flaeche = 0;
        for (std::size_t i = 2; i < l.wicklung.size(); ++i) {
            const Vektor3f a = l.wicklung[i - 1] - l.wicklung[0];
            const Vektor3f b = l.wicklung[i] - l.wicklung[0];
            const Vektor3f x(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
            flaeche += 0.5F * std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
        }
        g.zusatz[1] = flaeche;
        g.zusatz[2] = radius;
    }
    g.zusatz[0] = l.negativ ? 1.0F : 0.0F;
    return g;
}

// --- Stufe 9c: Schattengeometrie nach den Regeln von q3map2 ------------------------------
//
// light_trace.cpp PopulateWithBSPModel: nur Flaechen mit castShadows (worldspawn und
// func_group 1, andere Entities _castShadows/_cs, sonst 0 - ENTITY_CAST_SHADOWS),
// ohne C_NODRAW, durchscheinende nur mit alphashadow/lightfilter, Patches nur mit
// -patchshadows, Himmel nie. SetupTraceNodes_r: Blaetter in strukturell deckenden
// Pinseln sind fest (Punkt-/Spot-/Flaechenlicht: TraceLine ohne testAll haelt dort);
// fuer die Sonne (testAll) zaehlen sie nur, wenn der Strahl vorher keinen Himmel traf.
// rc610 LICHT1: der Inhalt eines Eimers (Pruefsumme der Ecken, Art, Bild) und seine Grenzen - aendert er sich, gelten
// die Wuerfel nicht mehr, deren Huelle die alten oder neuen Grenzen trifft
using EimerSchluessel = std::tuple<int, int, int, int, std::string>;
struct EimerInhalt {
    std::uint64_t summe = 0;
    float mn[3]{0, 0, 0};
    float mx[3]{0, 0, 0};
};
struct SchattenGeo {
    std::size_t geoStand = static_cast<std::size_t>(-1);
    bool patches = false;
    unsigned geraet = ~0U;
    kartegpu::Puffer3 puffer;
    std::vector<kartegpu::SchattenTeil> teile;
    std::size_t dreiecke = 0;
    std::size_t modellDreiecke = 0;   // Stufe 9d: davon aus misc_model
    std::map<EimerSchluessel, EimerInhalt> inhalt;
    std::vector<std::array<float, 6>> geaendert;   // Grenzen der seit dem letzten Bau geaenderten Eimer (mn, mx)
    bool alleGeaendert = true;                     // erster Bau, neues Geraet: jeder Wuerfel neu
    // DXR (rc612): mit Schattenstrahlen gebaut werden sollte (strahlenWahl) und wurde (strahlen: die Eimer stehen als
    // Beschleunigungsstruktur, kartegpu::dxr) - sonst gelten die Schattenkarten
    bool strahlenWahl = false;
    bool strahlen = false;
    // DXR (rc612): alphashadow-/lightfilter-Shader, deren Bild beim Bau noch nicht geladen war - ihre Teile verdecken solange
    // ganz; sobald eines da ist, wird neu gebaut (schattenBildDa)
    std::vector<std::string> bildFehlt;
};
SchattenGeo g_schatten;
// ECHTZIEHEN Schritt 2: die Schattengeometrie waehrend eines Ziehens - die Karte ohne das Gezogene (beim Beginn), das Gezogene an seiner
// Stelle jetzt, beide zusammen fuer die Wuerfel; die Grenzen des Gezogenen beim letzten Bau
struct ZiehSchatten {
    bool aktiv = false;
    std::unique_ptr<SchattenGeo> statisch;    // Puffer3 laesst sich nicht kopieren: frei mit reset()
    std::unique_ptr<SchattenGeo> dynamisch;
    std::vector<kartegpu::SchattenTeil> teile;
    std::size_t stand = static_cast<std::size_t>(-1);
    bool grenzenDa = false;
    std::array<float, 6> grenzen{};
};
ZiehSchatten g_zieh;

// FNV-1a ueber 8-Byte-Worte (Ecken der Schattengeometrie)
std::uint64_t pruefsumme(const void* daten, std::size_t bytes, std::uint64_t h) {
    const auto* b = static_cast<const unsigned char*>(daten);
    std::size_t i = 0;
    for (; i + 8 <= bytes; i += 8) {
        std::uint64_t w = 0;
        std::memcpy(&w, b + i, 8);
        h = (h ^ w) * 1099511628211ULL;
    }
    for (; i < bytes; ++i) { h = (h ^ b[i]) * 1099511628211ULL; }
    return h;
}

// rc609 L: ParseEntityCompileParams (map.cpp) - worldspawn und func_group WORLDSPAWN_CAST_SHADOWS (1), andere
// ENTITY_CAST_SHADOWS (0); danach GetEntityShadowFlags (bspfile_abstract.cpp): _castShadows bzw. _cs, wenn
// gesetzt - auch bei worldspawn und func_group (bis rc608 galt dort immer 1)
int entitaetWirft(const karte::Entitaet& e, bool welt) {
    for (const char* k : {"_castShadows", "_cs"}) {
        const std::string w = e.wert(k);
        if (!w.empty()) { return std::atoi(w.c_str()); }
    }
    return welt ? 1 : 0;
}

// games.cpp game_sof2 (game_ja, game_jk2): "default patchMeta subdivisions tolerance" (patchSubdivisions)
constexpr int kPatchUnterteilungen = 8;

// ECHTZIEHEN Schritt 2: welche Primitive gebaut werden - alle, die Karte ohne das Gezogene, nur das Gezogene (die Auswahl; eine
// gewaehlte Entitaet mit Pinseln zieht alle ihre Pinsel mit)
enum class SchattenWas { Alle, OhneAuswahl, NurAuswahl };
bool gezogen(const karte::Entitaet& e, const karte::Primitiv* p) {
    const karte::Auswahl& a = ed().karte.auswahl;
    return a.gewaehlt(&e, p) || (p != nullptr && a.gewaehlt(&e, nullptr));
}
// Wirft das Gezogene Schatten (Pinsel, Patches, misc_model)? Ein gezogenes Licht allein braucht keine eigene Schattengeometrie.
bool auswahlWirftSchatten() {
    for (const auto& w : ed().karte.auswahl.elemente()) {
        if (!w.primitiv.expired()) { return true; }
        const auto ent = w.entitaet.lock();
        if (ent && (!ent->kinder().empty() || ent->klassenname() == "misc_model")) { return true; }
    }
    return false;
}

void schattenGeoBauen(SchattenGeo& sg, std::size_t geoStand, bool patches, bool strahlen, SchattenWas was = SchattenWas::Alle) {
    const bool ganzeKarte = was == SchattenWas::Alle;
    const bool nurAuswahl = was == SchattenWas::NurAuswahl;
    sg.teile.clear();
    sg.bildFehlt.clear();
    sg.dreiecke = 0;
    sg.modellDreiecke = 0;
    std::size_t patchDreiecke = 0;
    using Uhr = std::chrono::steady_clock;
    const auto ms = [](Uhr::time_point a, Uhr::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    auto& teileMs = ed().echtLicht.teile;
    const auto t0 = Uhr::now();
    double leereMs = 0;
    double patchMs = 0;
    struct Messen {   // misst einen Block mit continue
        double& ziel;
        Uhr::time_point a = Uhr::now();
        ~Messen() { ziel += std::chrono::duration<double, std::milli>(Uhr::now() - a).count(); }
    };
    // Eimer: Art, Zelle (512er Raster), Shader (nur alphashadow). ECHTZIEHEN: ueber eine Hashtabelle (je Dreieck ein Zugriff,
    // vorher std::map mit dem Schluessel samt Text); ausgegeben werden die Eimer am Ende in der Reihenfolge der Schluessel wie
    // bisher (dieselben Puffer, Byte fuer Byte). Der zuletzt benutzte Eimer vorweg: die Dreiecke einer Flaeche liegen meist in einem.
    struct EimerHash {
        std::size_t operator()(const EimerSchluessel& k) const {
            std::size_t h = std::hash<std::string>()(std::get<4>(k));
            for (const int x : {std::get<0>(k), std::get<1>(k), std::get<2>(k), std::get<3>(k)}) { h = (h ^ static_cast<std::size_t>(x)) * 1099511628211ULL; }
            return h;
        }
    };
    std::unordered_map<EimerSchluessel, std::vector<kartegpu::Punkt3>, EimerHash> eimer;
    EimerSchluessel letzterSchluessel{-1, 0, 0, 0, std::string()};
    std::vector<kartegpu::Punkt3>* letzterEimer = nullptr;
    const auto dreieck = [&eimer, &letzterSchluessel, &letzterEimer](int art, const std::string& sh, const Vektor3f* p, const Vektor3f& n,
                                                                     const karte::Vektor2f* st) {
        const Vektor3f m = (p[0] + p[1] + p[2]) / 3.0F;
        const auto zelle = [](float v) { return static_cast<int>(std::floor(v / 512.0F)); };
        const int zx = zelle(m[0]);
        const int zy = zelle(m[1]);
        const int zz = zelle(m[2]);
        if (letzterEimer == nullptr || std::get<0>(letzterSchluessel) != art || std::get<1>(letzterSchluessel) != zx || std::get<2>(letzterSchluessel) != zy ||
            std::get<3>(letzterSchluessel) != zz || (art == 3 && std::get<4>(letzterSchluessel) != sh)) {
            letzterSchluessel = EimerSchluessel{art, zx, zy, zz, art == 3 ? sh : std::string()};
            letzterEimer = &eimer[letzterSchluessel];
        }
        auto& v = *letzterEimer;
        for (int i = 0; i < 3; ++i) {
            kartegpu::Punkt3 q{};
            q.pos[0] = p[i][0];
            q.pos[1] = p[i][1];
            q.pos[2] = p[i][2];
            q.normale[0] = n[0];
            q.normale[1] = n[1];
            q.normale[2] = n[2];
            q.st[0] = st != nullptr ? st[i][0] : 0.0F;
            q.st[1] = st != nullptr ? st[i][1] : 0.0F;
            q.farbe = 0xFFFFFFFFU;
            v.push_back(q);
        }
    };
    const auto welt = ed().karte.welt();
    // TESTER1811 Punkt 1c: eine Himmelsseite, vor der Leere liegt (die Aussenseite eines Himmelspinsels, der ringsum den Himmelsshader
    // traegt), gibt es in der gebauten Karte nicht: q3map2 fuellt alles, was kein Entity erreicht (FloodEntities portals.cpp:529,
    // FillOutside :787), und legt nur die sichtbaren Teile der Seiten an (ClipSidesIntoTree surface.cpp:1378). Der Editor hat
    // keinen BSP-Baum - als Leere gilt eine Stelle, von der aus ein Strahl entlang einer der sechs Achsen keinen Pinsel mehr
    // trifft (dicht umschlossen ist nur das Innere der Karte). Ohne das zaehlte die Aussenseite der gegenueberliegenden Himmelswand
    // als "Himmel ueber der Stelle" (die tiefste von der Sonne abgewandte Himmelsflaeche der Sonnenspalte): bei tiefer Sonne
    // blieben die oberen Teile hoher Bauten schwarz, nur der Boden bekam Sonne (Bild des Testers).
    const bool leereVorher = t1811Vorher("sonne");   // Selbsttest (Rot): wie vor TESTER1811
    // Selbsttest (Zeitvergleich): die Seiten zur Leere als Volumen in der Schattengeometrie wie im Stand bis 19.11. Sie koennen
    // nichts im Inneren der Karte verschatten, machten aber die Schattengeometrie der Punktlichter groesser.
    const bool leereAlsVolumen = t1811Vorher("sonne4");
    std::vector<std::array<Vektor3f, 2>> pinselKaesten;
    bool himmelDa = false;
    bool kaestenDa = false;
    // ECHTZIEHEN Schritt 2: die Kaesten aller Pinsel (fuer die Pruefung zur Leere) - fuer die ganze Karte wie bisher vorab, fuer
    // "nur das Gezogene" erst an seiner ersten Himmelsseite (dann gibt es Himmel in der Karte)
    const auto kaestenSammeln = [&] {
        kaestenDa = true;
        for (const auto& ep : ed().karte.entitaeten()) {
            for (const auto& prim : ep->kinder()) {
                if (prim->art() != karte::Primitiv::Art::Pinsel) { continue; }
                const auto& pinsel = static_cast<const karte::Pinsel&>(*prim);
                const karte::Kasten b = pinsel.grenzen(ed().karte.kontext);
                pinselKaesten.push_back({b.origin - b.extents, b.origin + b.extents});
                for (const auto& fl : pinsel.flaechen()) { himmelDa = himmelDa || skript(fl->shader()).himmel; }
            }
        }
    };
    if (!nurAuswahl) { kaestenSammeln(); }
    // ECHTZIEHEN: die Kaesten je Achse in einem Raster der beiden anderen Achsen (Zellen 1024, ein Kasten in jeder Zelle, die er
    // beruehrt; Kaesten ueber mehr als 64 Zellen in einer Liste fuer alle) - die Pruefung fragt nur die Kaesten der Zelle, in der
    // die Stelle liegt, statt aller Pinsel (TESTER1811 fragte je Himmelsseite alle Pinselkaesten). Dieselbe Bedingung je Kasten,
    // also dasselbe Ergebnis.
    struct LeereRaster {
        std::unordered_map<std::int64_t, std::vector<std::uint32_t>> zellen;
        std::vector<std::uint32_t> gross;
    };
    std::array<LeereRaster, 3> leereRaster;
    constexpr float kLeereZelle = 1024.0F;
    const auto leereZelle = [](float v) { return static_cast<std::int64_t>(std::floor(v / kLeereZelle)); };
    const auto leereSchluessel = [](std::int64_t a, std::int64_t b) { return (a << 32) ^ (b & 0xFFFFFFFFLL); };
    const auto rasterBauen = [&] {
        for (int achse = 0; achse < 3; ++achse) {
            const int a1 = (achse + 1) % 3;
            const int a2 = (achse + 2) % 3;
            LeereRaster& r = leereRaster[static_cast<std::size_t>(achse)];
            for (std::uint32_t i = 0; i < pinselKaesten.size(); ++i) {
                const auto& k = pinselKaesten[i];
                const std::int64_t x0 = leereZelle(k[0][a1]);
                const std::int64_t x1 = leereZelle(k[1][a1]);
                const std::int64_t y0 = leereZelle(k[0][a2]);
                const std::int64_t y1 = leereZelle(k[1][a2]);
                if ((x1 - x0 + 1) * (y1 - y0 + 1) > 64) {
                    r.gross.push_back(i);
                    continue;
                }
                for (std::int64_t x = x0; x <= x1; ++x) {
                    for (std::int64_t y = y0; y <= y1; ++y) { r.zellen[leereSchluessel(x, y)].push_back(i); }
                }
            }
        }
    };
    if (himmelDa) { rasterBauen(); }
    const auto vorLeereAlle = [&pinselKaesten](const Vektor3f& q) {   // wie bis ECHTZIEHEN (Gegenprobe)
        for (int achse = 0; achse < 3; ++achse) {
            const int a1 = (achse + 1) % 3;
            const int a2 = (achse + 2) % 3;
            bool plus = false;
            bool minus = false;
            for (const auto& k : pinselKaesten) {
                if (q[a1] < k[0][a1] || q[a1] > k[1][a1] || q[a2] < k[0][a2] || q[a2] > k[1][a2]) { continue; }
                plus = plus || k[1][achse] >= q[achse];
                minus = minus || k[0][achse] <= q[achse];
                if (plus && minus) { break; }
            }
            if (!plus || !minus) { return true; }
        }
        return false;
    };
    const auto vorLeere = [&pinselKaesten, &leereRaster, &leereZelle, &leereSchluessel](const Vektor3f& q) {
        for (int achse = 0; achse < 3; ++achse) {
            const int a1 = (achse + 1) % 3;
            const int a2 = (achse + 2) % 3;
            bool plus = false;
            bool minus = false;
            const LeereRaster& r = leereRaster[static_cast<std::size_t>(achse)];
            const auto pruefen = [&](const std::vector<std::uint32_t>& liste) {
                for (const std::uint32_t i : liste) {
                    const auto& k = pinselKaesten[i];
                    if (q[a1] < k[0][a1] || q[a1] > k[1][a1] || q[a2] < k[0][a2] || q[a2] > k[1][a2]) { continue; }
                    plus = plus || k[1][achse] >= q[achse];
                    minus = minus || k[0][achse] <= q[achse];
                    if (plus && minus) { return; }
                }
            };
            pruefen(r.gross);
            if (!(plus && minus)) {
                const auto it = r.zellen.find(leereSchluessel(leereZelle(q[a1]), leereZelle(q[a2])));
                if (it != r.zellen.end()) { pruefen(it->second); }
            }
            if (!plus || !minus) { return true; }
        }
        return false;
    };
    const auto tKaesten = Uhr::now();
    std::vector<const karte::ShaderSkript*> flaechenSkripte;   // TEMPO Teil 3
    ed().tempo.schattenSkriptFragen = 0;
    for (const auto& ep : ed().karte.entitaeten()) {
        const karte::Entitaet& ent = *ep;
        const bool istWelt = ep == welt || ent.klassenname() == "func_group";
        const int wirft = entitaetWirft(ent, istWelt);
        for (const auto& prim : ent.kinder()) {
            if (!ganzeKarte && gezogen(ent, prim.get()) != nurAuswahl) { continue; }   // ECHTZIEHEN Schritt 2
            if (prim->art() == karte::Primitiv::Art::Pinsel) {
                const auto& pinsel = static_cast<const karte::Pinsel&>(*prim);
                bool durch = false;
                bool himmel = false;
                // TEMPO Teil 3: die Skripte der Flaechen einmal (vorher hier und unten noch einmal je Flaeche)
                flaechenSkripte.clear();
                for (const auto& fl : pinsel.flaechen()) {
                    const karte::ShaderSkript& s = skript(fl->shader());
                    ++ed().tempo.schattenSkriptFragen;
                    flaechenSkripte.push_back(&s);
                    durch = durch || s.durchscheinend;
                    himmel = himmel || s.himmel;
                }
                std::size_t flaechenNr = 0;
                // SetBrushContents: durchscheinende Pinsel sind immer detail; deckend = keine durchscheinende Seite
                const bool volumen = istWelt && !pinsel.istDetail() && !durch;
                for (const auto& fl : pinsel.flaechen()) {
                    const karte::ShaderSkript& s = *flaechenSkripte[flaechenNr++];
                    if (!fl->traegtBei()) { continue; }
                    const karte::Wicklung& wk = fl->wicklung();
                    if (wk.numpoints < 3) { continue; }
                    int art = -1;
                    if (s.himmel) {
                        art = 2;
                        // TESTER1811: vor der Seite liegt Leere - kein Himmel und kein Teil der Schattengeometrie (fuer Punkt- und
                        // Flaechenlichter zaehlte eine Himmelsseite auch vorher nicht)
                        if (!kaestenDa) {   // nur das Gezogene: die Kaesten erst jetzt
                            kaestenSammeln();
                            rasterBauen();
                        }
                        if (himmelDa && !leereVorher) {
                            const karte::Vektor3d& hn = fl->ebene().normal();
                            Vektor3f mitte(0, 0, 0);
                            for (std::size_t i = 0; i < wk.numpoints; ++i) { mitte = mitte + Vektor3f(wk[i].vertex); }
                            mitte = mitte / static_cast<float>(wk.numpoints);
                            const Vektor3f davor(mitte[0] + static_cast<float>(hn[0]), mitte[1] + static_cast<float>(hn[1]), mitte[2] + static_cast<float>(hn[2]));
                            const auto tl = Uhr::now();
                            const bool leer = vorLeere(davor);
                            leereMs += ms(tl, Uhr::now());
                            if (g_summen) {   // Gegenprobe: alle Kaesten wie bis ECHTZIEHEN
                                ++g_proben;
                                g_probeAbweichungen += leer == vorLeereAlle(davor) ? 0U : 1U;
                            }
                            if (leer) { art = (volumen && leereAlsVolumen) ? 4 : -1; }
                        }
                    } else if (s.nichtZeichnen || wirft <= 0 || (s.durchscheinend && !s.alphaSchatten && !s.lichtFilter)) {
                        art = volumen ? (himmel ? 4 : 1) : -1;
                    } else {
                        art = (s.alphaSchatten || s.lichtFilter) ? 3 : 0;
                    }
                    if (art < 0) { continue; }
                    const karte::Vektor3d& nd = fl->ebene().normal();
                    const Vektor3f n(static_cast<float>(nd[0]), static_cast<float>(nd[1]), static_cast<float>(nd[2]));
                    for (std::size_t i = 2; i < wk.numpoints; ++i) {
                        const Vektor3f p[3] = {Vektor3f(wk[0].vertex), Vektor3f(wk[i - 1].vertex), Vektor3f(wk[i].vertex)};
                        const karte::Vektor2f st[3] = {karte::Vektor2f(static_cast<float>(wk[0].texcoord[0]), static_cast<float>(wk[0].texcoord[1])),
                                                       karte::Vektor2f(static_cast<float>(wk[i - 1].texcoord[0]), static_cast<float>(wk[i - 1].texcoord[1])),
                                                       karte::Vektor2f(static_cast<float>(wk[i].texcoord[0]), static_cast<float>(wk[i].texcoord[1]))};
                        dreieck(art, fl->shader(), p, n, st);
                    }
                }
            } else if (prim->art() == karte::Primitiv::Art::Patch && patches && wirft > 0) {
                const Messen messen{patchMs};
                const auto& patch = static_cast<const karte::Patch&>(*prim);
                const karte::ShaderSkript& s = skript(patch.shader());
                if (s.himmel || s.nichtZeichnen || (s.durchscheinend && !s.alphaSchatten && !s.lichtFilter)) { continue; }
                const int art = (s.alphaSchatten || s.lichtFilter) ? 3 : 0;
                // rc609 L: das Netz von -light statt der Editor-Ansicht - PopulateWithBSPModel (light_trace.cpp):
                // TessellatedMesh( ds, info.patchIterations ), patchIterations = IterationsForCurve( longestCurve,
                // patchSubdivisions ) (lightmaps_ydnar.cpp), longestCurve aus ParsePatch; entartete Patches
                // verwirft ParsePatch schon in -bsp
                std::vector<karte::EchtNetzPunkt> netz;
                for (const karte::PatchPunkt& pp : patch.punkte()) { netz.push_back(karte::EchtNetzPunkt{pp.vertex, Vektor3f(0, 0, 0), {pp.texcoord[0], pp.texcoord[1]}}); }
                int breite = static_cast<int>(patch.breite());
                int hoehe = static_cast<int>(patch.hoehe());
                float kurve = 0;
                if (!karte::echtPatchSteuernetz(netz, breite, hoehe, kurve)) { continue; }
                karte::echtNetzTesselieren(netz, breite, hoehe, karte::echtIterationenFuerKurve(kurve, kPatchUnterteilungen));
                // MeshQuadIterator (q3map2.h): je Viereck (q0 q1 q2) und (q0 q2 q3), die Ecken nach (x + y) & 1
                for (int y = 0; y + 1 < hoehe; ++y) {
                    for (int x = 0; x + 1 < breite; ++x) {
                        const int pw[5] = {x + (y * breite), x + ((y + 1) * breite), x + 1 + ((y + 1) * breite), x + 1 + (y * breite), x + (y * breite)};
                        const int r = (x + y) & 1;
                        const auto P = [&netz, &pw, r](int i) -> const karte::EchtNetzPunkt& { return netz[static_cast<std::size_t>(pw[r + i])]; };
                        for (const std::array<int, 3>& d : {std::array<int, 3>{0, 1, 2}, std::array<int, 3>{0, 2, 3}}) {
                            const Vektor3f p[3] = {P(d[0]).ort, P(d[1]).ort, P(d[2]).ort};
                            const karte::Vektor2f st[3] = {karte::Vektor2f(P(d[0]).st[0], P(d[0]).st[1]), karte::Vektor2f(P(d[1]).st[0], P(d[1]).st[1]),
                                                           karte::Vektor2f(P(d[2]).st[0], P(d[2]).st[1])};
                            dreieck(art, patch.shader(), p, P(d[0]).normale, st);
                            ++patchDreiecke;
                        }
                    }
                }
            }
        }
    }
    const auto tPinsel = Uhr::now();
    // Stufe 9d: misc_model werfen Schatten wie in -light - ihre Dreiecke stehen in der .bsp (AddTriangleModels,
    // castShadows in der Welt 1, sonst die Schluessel _castShadows/_cs); ohne C_NODRAW, durchscheinende nur mit
    // alphashadow/lightfilter, Himmel als Himmel. Gruppen (castShadows > 1) werfen auf alles mit
    // recvShadows 1 - wie die Vorgabe.
    const auto modellFilter = [nurAuswahl](const karte::Entitaet& e) { return gezogen(e, nullptr) == nurAuswahl; };
    karte::echtModellFlaechen(ed().karte, [&dreieck, &sg](const karte::EchtModellFlaeche& f) {
        if (f.wirft <= 0) { return; }
        const karte::ShaderSkript& s = skript(f.shader);
        int art = 0;
        if (s.himmel) {
            art = 2;
        } else if (s.nichtZeichnen || (s.durchscheinend && !s.alphaSchatten && !s.lichtFilter)) {
            return;
        } else if (s.alphaSchatten || s.lichtFilter) {
            art = 3;
        }
        for (std::size_t i = 0; i + 2 < f.ort.size(); i += 3) {
            const Vektor3f p[3] = {f.ort[i], f.ort[i + 1], f.ort[i + 2]};
            const karte::Vektor2f st[3] = {f.st[i], f.st[i + 1], f.st[i + 2]};
            dreieck(art, f.shader, p, f.normale[i], st);
        }
        sg.modellDreiecke += f.ort.size() / 3;
    }, ganzeKarte ? std::function<bool(const karte::Entitaet&)>() : std::function<bool(const karte::Entitaet&)>(modellFilter));
    const auto tModelle = Uhr::now();
    std::vector<kartegpu::Punkt3> alle;
    std::map<EimerSchluessel, EimerInhalt> inhalt;
    // die Eimer in der Reihenfolge der Schluessel (wie std::map)
    std::vector<std::pair<const EimerSchluessel*, std::vector<kartegpu::Punkt3>*>> reihe;
    reihe.reserve(eimer.size());
    std::size_t gesamt = 0;
    for (auto& [k, v] : eimer) {
        reihe.emplace_back(&k, &v);
        gesamt += v.size();
    }
    std::sort(reihe.begin(), reihe.end(), [](const auto& a, const auto& b) { return *a.first < *b.first; });
    alle.reserve(gesamt);
    for (auto& [schluesselZeiger, vZeiger] : reihe) {
        const EimerSchluessel& schluessel = *schluesselZeiger;
        std::vector<kartegpu::Punkt3>& v = *vZeiger;
        kartegpu::SchattenTeil teil;
        teil.puffer = &sg.puffer;
        teil.erstes = alle.size();
        teil.anzahl = v.size();
        teil.art = std::get<0>(schluessel);
        if (teil.art == 3) { teil.bild = kameraTexturBild(std::get<4>(schluessel)); }
        for (int i = 0; i < 3; ++i) {
            teil.mn[i] = 1e30F;
            teil.mx[i] = -1e30F;
        }
        for (const kartegpu::Punkt3& q : v) {
            for (int i = 0; i < 3; ++i) {
                teil.mn[i] = std::min(teil.mn[i], q.pos[i]);
                teil.mx[i] = std::max(teil.mx[i], q.pos[i]);
            }
        }
        if (teil.art == 3 && teil.bild == nullptr) {   // Bild noch nicht da: deckend, bis es geladen ist
            teil.art = 0;
            sg.bildFehlt.push_back(std::get<4>(schluessel));
        }
        EimerInhalt& in = inhalt.emplace_hint(inhalt.end(), schluessel, EimerInhalt{})->second;
        in.summe = pruefsumme(v.data(), v.size() * sizeof(kartegpu::Punkt3), 1469598103934665603ULL);
        const std::uintptr_t bild = reinterpret_cast<std::uintptr_t>(teil.bild);
        in.summe = pruefsumme(&teil.art, sizeof(teil.art), pruefsumme(&bild, sizeof(bild), in.summe));
        std::copy(teil.mn, teil.mn + 3, in.mn);
        std::copy(teil.mx, teil.mx + 3, in.mx);
        alle.insert(alle.end(), v.begin(), v.end());
        sg.teile.push_back(teil);
    }
    // rc610 LICHT1: welche Eimer sich geaendert haben (neu, weg, anderer Inhalt) - alte und neue Grenzen
    sg.geaendert.clear();
    const auto dazu = [&sg](const EimerInhalt& x) { sg.geaendert.push_back({x.mn[0], x.mn[1], x.mn[2], x.mx[0], x.mx[1], x.mx[2]}); };
    for (const auto& [k, x] : inhalt) {
        const auto alt = sg.inhalt.find(k);
        if (alt == sg.inhalt.end() || alt->second.summe != x.summe) {
            dazu(x);
            if (alt != sg.inhalt.end()) { dazu(alt->second); }
        }
    }
    for (const auto& [k, x] : sg.inhalt) {
        if (inhalt.find(k) == inhalt.end()) { dazu(x); }
    }
    sg.alleGeaendert = sg.alleGeaendert || sg.geraet != kartegpu::geraetStand() || sg.geaendert.size() * 2 > inhalt.size() + sg.inhalt.size();
    if (ganzeKarte) { ed().echtLicht.geoAlleGeaendert += sg.alleGeaendert ? 1U : 0U; }
    sg.inhalt = std::move(inhalt);
    sg.dreiecke = alle.size() / 3;
    if (ganzeKarte) {
        ed().echtLicht.geoDreiecke += sg.dreiecke;
        ed().echtLicht.schattenModellDreiecke = sg.modellDreiecke;
        ed().echtLicht.schattenPatchDreiecke = patchDreiecke;
    }
    const auto tEimer = Uhr::now();
    if (g_summen && ganzeKarte) {   // ECHTZIEHEN (Selbsttest): Ecken und Teile ohne Zeiger
        std::uint64_t h = summeDazu(1469598103934665603ULL, alle.data(), alle.size() * sizeof(kartegpu::Punkt3));
        for (const kartegpu::SchattenTeil& t : sg.teile) {
            const std::uint64_t w[3] = {t.erstes, t.anzahl, static_cast<std::uint64_t>(t.art)};
            h = summeDazu(h, w, sizeof(w));
        }
        teileMs.geoSumme = h;
    }
    const auto tHoch = Uhr::now();
    if (!alle.empty()) { (void)sg.puffer.setzen(alle.data(), alle.size() * sizeof(kartegpu::Punkt3)); }
    sg.geoStand = geoStand;
    sg.patches = patches;
    sg.geraet = kartegpu::geraetStand();
    // DXR (rc612): dieselben Eimer als Beschleunigungsstruktur - je Eimer eine untere Struktur, die bleibt, solange seine
    // Pruefsumme gleich ist (karte_dxr.h). sg.inhalt und sg.teile stehen in derselben Reihenfolge (beide aus `eimer`).
    sg.strahlenWahl = strahlen;
    sg.strahlen = false;
    if (strahlen) {
        std::vector<kartegpu::dxr::Teil> dt;
        dt.reserve(sg.teile.size());
        std::size_t i = 0;
        for (const auto& [schluessel, in] : sg.inhalt) {
            const kartegpu::SchattenTeil& t = sg.teile[i++];
            kartegpu::dxr::Teil d;
            const int zelle[4] = {std::get<0>(schluessel), std::get<1>(schluessel), std::get<2>(schluessel), std::get<3>(schluessel)};
            const std::string& sh = std::get<4>(schluessel);
            d.kennung = pruefsumme(sh.data(), sh.size(), pruefsumme(zelle, sizeof(zelle), 1469598103934665603ULL));
            d.summe = in.summe;
            d.erstes = t.erstes;
            d.anzahl = t.anzahl;
            d.art = t.art;
            d.bild = t.bild;
            if (t.art == 3) {   // TraceTriangle: alphashadow mal (255 - Alpha) / 255, lightfilter mal Farbe
                const karte::ShaderSkript& sk = skript(sh);
                d.filter = (sk.alphaSchatten ? 1 : 0) | (sk.lichtFilter ? 2 : 0);
            }
            dt.push_back(d);
        }
        sg.strahlen = kartegpu::dxr::geoSetzen(alle, dt);
    }
    if (!ganzeKarte) { return; }
    teileMs.geoKaesten = ms(t0, tKaesten);
    teileMs.geoLeere = leereMs;
    teileMs.geoPatches = patchMs;
    teileMs.geoFlaechen = ms(tKaesten, tPinsel) - leereMs - patchMs;
    teileMs.geoModelle = ms(tPinsel, tModelle);
    teileMs.geoEimer = ms(tModelle, tEimer);
    teileMs.geoHoch = ms(tHoch, Uhr::now());
}

// Ein Bild, das beim Bau der Schattengeometrie noch fehlte, ist jetzt geladen
bool schattenBildDa() {
    for (const std::string& sh : g_schatten.bildFehlt) {
        if (kameraTexturBild(sh) != nullptr) { return true; }
    }
    return false;
}

// --- b) Schnell-Backen ------------------------------------------------------------------

struct Ergebnis {
    BspGeometry geo;
    BspMesh netz;
    std::string daten;   // rc608 Teil 11: die .bsp selbst (Spielbild: Entities, Lichtstile, eigenes Netz mit Himmel)
};

struct Backen {
    std::thread faden;
    std::atomic<bool> abbrechen{false};
    std::atomic<int> stand{0};         // 0 nichts, 2 laeuft, 3 fertig, 4 abgebrochen, 5 Fehler
    std::mutex mutex;
    std::unique_ptr<Ergebnis> ergebnis;
    std::string fehler;
    double sekunden = 0;
    std::size_t kartenStand = 0;       // der gebaute Stand
    std::string wahl;                  // Stufe 8d: was GPU bake Auto gewaehlt hat und warum
    // REST Punkt 4: welcher Schritt laeuft (0 -meta, 1 -vis, 2 -light, -1 keiner) und seit wann (Selbsttest: Zustand beim Warten)
    std::atomic<int> schritt{-1};
    std::atomic<long long> schrittSeitMs{0};
};
Backen g_backen;
std::size_t g_letzterStand = static_cast<std::size_t>(-1);
std::chrono::steady_clock::time_point g_letzteAenderung = std::chrono::steady_clock::now();
std::size_t g_gebackenStand = static_cast<std::size_t>(-1);
std::size_t g_fehlerStand = static_cast<std::size_t>(-1);   // dieser Stand scheiterte: nicht noch einmal

// was die Kamera zeigt
struct Gebacken {
    kartegpu::GebackenNetz netz;
    std::vector<void*> lightmaps;
    struct Teil {
        std::string shader;
        int lightmap = -1;
        std::uint32_t erster = 0;
        std::uint32_t anzahl = 0;
    };
    std::vector<Teil> teile;
    unsigned geraet = ~0U;
    std::shared_ptr<const std::string> daten;   // rc608 Teil 11: fuer das Spielbild
    std::uint64_t nummer = 0;                   // je uebernommenem Ergebnis neu
    void leeren() {
        netz.leeren();
        daten.reset();
        for (void* l : lightmaps) {
            if (l != nullptr) { kartegpu::bildFreigeben(l); }
        }
        lightmaps.clear();
        teile.clear();
    }
};
// nie zerstoert: beim Beenden ist das Grafikgeraet schon weg (ein Release im
// statischen Destruktor stuerzte ab); der Prozess gibt alles frei
Gebacken& g_gebacken = *new Gebacken;

void fadenAbwarten() {
    if (g_backen.faden.joinable()) {
        g_backen.abbrechen = true;
        g_backen.faden.join();
    }
}

std::string q3map2Pfad() {
    std::string p = platform::executableDirectory();
    if (!p.empty() && p.back() != '/' && p.back() != '\\') { p += '/'; }
    return p + "bhed_q3map2.exe";
}

std::string tempOrdner() {
    std::error_code ec;
    fs::path t = fs::temp_directory_path(ec);
    if (ec) { t = fs::path(platform::executableDirectory()); }
    t /= "bhed_schnellbacken_" + std::to_string(static_cast<unsigned long>(_getpid()));
    return t.string();
}

}  // namespace

std::string schnellBspFuer(std::size_t kartenStand) {
    if (!ed().echtLicht.backen || g_gebackenStand != kartenStand || g_backen.stand.load() == 2) { return std::string(); }
    const fs::path p = fs::path(tempOrdner()) / "maps" / "schnell.bsp";
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) { return std::string(); }
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

namespace {

void schnellBauStarten(std::size_t kartenStand) {
    fadenAbwarten();
    Editor& e = ed();
    const std::string ordner = tempOrdner();
    std::error_code ec;
    fs::create_directories(fs::path(ordner) / "maps", ec);
    const std::string stamm = "schnell";
    const std::string karte = (fs::path(ordner) / "maps" / (stamm + ".map")).string();
    std::string fehlerText;
    if (!karte::karteSpeichern(karte, e.karte, false, &fehlerText)) {
        e.echtLicht.bauStand = 5;
        return;
    }
    e.echtLicht.bauOrdner = ordner;
    // rc610 R3: die Extra Resource Paths und der Import-Ordner wie im Build-Menue (bauVariablen "ExtraResourcePaths", NRC
    // ToolXMLConstructor::flush: -fs_pakpath) - sonst findet q3map2 dort liegende Modelle nicht und backt die misc_model nicht ein
    const std::string grund = "\"" + q3map2Pfad() + "\" -game " + (kartenSpielNummer() == kRegelwerkJediOutcast ? "jk2" : "ja") +
                              " -fs_basepath \"" + enginePfadAnzeige() + "\" -fs_homepath \"\" -fs_game " + bauSpielName() +
                              bauVariablen()["ExtraResourcePaths"] + " ";
    const std::string bsp = karte.substr(0, karte.size() - 4) + ".bsp";
    // -vis nur mit einer .prt (eine Karte, die leckt, hat keine - waehrend des Bauens
    // oft der Fall; -light geht auch ohne Sichtbarkeit)
    // Stufe 8g: mit Build > GPU bake rechnet die GPU das Licht (ohne die Nachpruefung: schnell).
    // Stufe 8d: Auto - bhed_q3map2 waehlt mit den gemerkten Zeiten des Schnell-Backens dieser Karte
    const karte::GpuBacken modus = e.bau.gpuBacken;
    const karte::GpuZeiten zeiten = modus == karte::GpuBacken::Auto ? gpuZeitenHolen(e.name, "-light -fast") : karte::GpuZeiten{};
    const std::string gpu = modus == karte::GpuBacken::Ein    ? "-bhedgpubake -bhedgpubakecheck 0 "
                            : modus == karte::GpuBacken::Auto ? "-bhedgpubakeauto -bhedgpubakezeiten " + std::to_string(zeiten.cpuMs) + " " +
                                                                    std::to_string(zeiten.gpuMs) + " -bhedgpubakecheck 0 "
                                                              : std::string();
    const std::vector<std::string> befehle = {grund + "-meta \"" + karte + "\"", grund + "-vis -fast \"" + bsp + "\"",
                                              grund + "-light -fast " + std::string(patchSchattenAn() ? "-patchshadows " : "") + gpu + "\"" + bsp + "\""};
    const std::string kartenName = e.name;
    g_backen.abbrechen = false;
    g_backen.stand = 2;
    g_backen.kartenStand = kartenStand;
    e.echtLicht.bauStand = 2;
    g_backen.faden = std::thread([befehle, bsp, modus, zeiten, kartenName] {
        const auto t0 = std::chrono::steady_clock::now();
        for (std::size_t schritt = 0; schritt < befehle.size(); ++schritt) {
            const std::string& b = befehle[schritt];
            std::error_code ec;
            if (schritt == 1 && !fs::exists(fs::path(bsp.substr(0, bsp.size() - 4) + ".prt"), ec)) { continue; }
            g_backen.schritt = static_cast<int>(schritt);
            g_backen.schrittSeitMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            bauplattform::Prozess p;
            p.niedrigePrioritaet(true);
            std::string grund;
            // Stufe 8d: beim -light-Schritt die Ausgabe lesen (die Auto-Wahl) und die Dauer messen
            const bool licht = schritt == 2;
            const auto lichtStart = std::chrono::steady_clock::now();
            std::string ausgabe;
            if (!p.starten(b, std::string(), licht, grund)) {
                std::lock_guard<std::mutex> l(g_backen.mutex);
                g_backen.fehler = "bhed_q3map2: " + grund;
                g_backen.stand = 5;
                return;
            }
            while (!p.warten(30)) {
                if (licht) { ausgabe += p.lesen(); }
                if (g_backen.abbrechen) {
                    p.beenden();
                    g_backen.stand = 4;
                    return;
                }
            }
            if (licht) {
                ausgabe += p.lesen();
                karte::GpuBackBericht bericht;
                std::size_t a = 0;
                while (a < ausgabe.size()) {
                    std::size_t z = ausgabe.find('\n', a);
                    if (z == std::string::npos) { z = ausgabe.size(); }
                    std::string zeile = ausgabe.substr(a, z - a);
                    if (!zeile.empty() && zeile.back() == '\r') { zeile.pop_back(); }
                    (void)karte::gpuBackZeile(zeile, bericht);
                    a = z + 1;
                }
                const double sek = std::chrono::duration<double>(std::chrono::steady_clock::now() - lichtStart).count();
                if (p.rueckgabe() == 0 && modus != karte::GpuBacken::Aus) {
                    gpuZeitMerken(kartenName, "-light -fast", gpuWegDesLaufs(bericht, modus), sek);
                }
                std::lock_guard<std::mutex> l(g_backen.mutex);
                g_backen.wahl = gpuWahlText(bericht, zeiten);
            }
            if (p.rueckgabe() != 0) {
                std::lock_guard<std::mutex> l(g_backen.mutex);
                g_backen.fehler = "bhed_q3map2 ended with code " + std::to_string(p.rueckgabe());
                g_backen.stand = 5;
                return;
            }
        }
        std::string bytes;
        {
            std::ifstream f(fs::path(bsp), std::ios::binary);
            std::ostringstream s;
            s << f.rdbuf();
            bytes = s.str();
        }
        auto r = std::make_unique<Ergebnis>();
        std::string fehler;
        if (!readBspGeometry(bytes, r->geo, &fehler)) {
            std::lock_guard<std::mutex> l(g_backen.mutex);
            g_backen.fehler = "reading the quick bake: " + fehler;
            g_backen.stand = 5;
            return;
        }
        r->netz = buildMesh(r->geo, 4, true);
        r->daten = std::move(bytes);
        std::lock_guard<std::mutex> l(g_backen.mutex);
        g_backen.ergebnis = std::move(r);
        g_backen.sekunden = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        g_backen.stand = 3;
    });
}

// Ein gebautes Netz auf die Grafikkarte (Schnell-Backen, Stufe 8a: die Vorlage)
void netzUebernehmen(Gebacken& ziel, std::unique_ptr<Ergebnis> r) {
    if (!r) { return; }
    ziel.leeren();
    std::vector<kartegpu::GebackenPunkt> punkte;
    punkte.reserve(r->netz.verts.size());
    for (const BspVertex& v : r->netz.verts) {
        kartegpu::GebackenPunkt p{};
        std::copy(v.xyz, v.xyz + 3, p.pos);
        std::copy(v.st, v.st + 2, p.st);
        std::copy(v.lightmap, v.lightmap + 2, p.lm);
        std::copy(v.normal, v.normal + 3, p.normale);
        p.farbe = static_cast<std::uint32_t>(v.colour[0]) | (static_cast<std::uint32_t>(v.colour[1]) << 8U) |
                  (static_cast<std::uint32_t>(v.colour[2]) << 16U) | (static_cast<std::uint32_t>(v.colour[3]) << 24U);
        punkte.push_back(p);
    }
    if (!ziel.netz.setzen(punkte, r->netz.indexes)) { return; }
    static std::uint64_t nummern = 0;
    ziel.daten = std::make_shared<const std::string>(std::move(r->daten));
    ziel.nummer = ++nummern;
    for (std::size_t i = 0; i < r->geo.lightmaps.size(); ++i) {
        ziel.lightmaps.push_back(kartegpu::lightmapAnlegen(r->geo.lightmaps[i].data(), r->geo.lightmapW(i), r->geo.lightmapH(i)));
    }
    for (const BspMesh::Batch& b : r->netz.batches) {
        if (b.shader < 0 || static_cast<std::size_t>(b.shader) >= r->geo.shaders.size()) { continue; }
        const BspShader& sh = r->geo.shaders[static_cast<std::size_t>(b.shader)];
        if (!sh.isDrawn() || sh.isSky()) { continue; }
        ziel.teile.push_back({sh.name, b.lightmap, b.firstIndex, b.numIndexes});
    }
    ziel.geraet = kartegpu::geraetStand();
}

// Codepruefung seit rc611, R1: nach einem Geraeteverlust ist das Netz einer fertigen .bsp (Vorlage, Schnell-Backen) leer - seine
// Puffer und Lightmaps gehoerten dem alten Geraet. Aus den Bytes der .bsp wie beim Laden neu hochladen; nur mit einem Geraet
// (sonst blieben Netz und Bytes leer).
bool nachVerlustNeuHochladen(Gebacken& g) {
    if (!g.daten || g.geraet == kartegpu::geraetStand() || !kartegpu::verfuegbar()) { return false; }
    const std::shared_ptr<const std::string> daten = g.daten;
    auto r = std::make_unique<Ergebnis>();
    std::string fehler;
    if (!readBspGeometry(*daten, r->geo, &fehler)) { return false; }
    r->netz = buildMesh(r->geo, 4, true);
    r->daten = *daten;
    netzUebernehmen(g, std::move(r));
    neuZeichnen();
    return true;
}

void ergebnisUebernehmen() {
    std::unique_ptr<Ergebnis> r;
    {
        std::lock_guard<std::mutex> l(g_backen.mutex);
        r = std::move(g_backen.ergebnis);
    }
    netzUebernehmen(g_gebacken, std::move(r));
}

// Stufe 8a Punkt 5c: die Vorlage - eine fertige .bsp, gezeichnet und nicht bearbeitbar
Gebacken& g_vorlage = *new Gebacken;
std::unique_ptr<Ergebnis> g_vorlageWartet;          // gelesen, noch nicht auf der Grafikkarte
std::vector<karte::Linie> g_vorlageLinien;          // Kanten fuer die 2D-Ansichten
std::size_t g_vorlageStand = 0;
std::string g_vorlagePfad;

}  // namespace

bool echtLichtAktiv() {
    const Editor& e = ed();
    return e.echtLicht.an && (e.kameraE.modus == karte::KameraModus::Textur || e.kameraE.modus == karte::KameraModus::TexturDraht) &&
           kartegpu::echtLichtVerfuegbar();
}

// rc610 R2a: alle Stufen (parseShaderScript wie die Vorschau); REST8: aus dem Eintrag, den bhed_q3map2 nimmt (q3map2Eintrag), je
// Shader einmal zerlegt
const ShaderInfo* echtShaderInfo(const std::string& shader) {
    static std::map<std::string, ShaderMap> zerlegt;
    static std::size_t neuGeladen = static_cast<std::size_t>(-1);
    static const void* spiel = nullptr;
    if (neuGeladen != ed().neuGeladen || spiel != ed().karteSpiel.get()) {   // Flush & Reload Shaders, anderes Spiel
        neuGeladen = ed().neuGeladen;
        spiel = ed().karteSpiel.get();
        zerlegt.clear();
    }
    const std::string k = kleinName(shader);
    auto d = zerlegt.find(k);
    if (d == zerlegt.end()) {
        ShaderMap m;
        if (const karte::Q3map2ShaderEintrag* e = q3map2Eintrag(k)) {
            parseShaderScript(e->text, m);
        } else if (const std::string* sp = spielEintragOhneQ3map2(k)) {
            parseShaderScript(*sp, m);   // ECHTGLOW: q3map2 kennt ihn nicht, das Spiel zeichnet ihn mit diesem Eintrag
        }
        d = zerlegt.emplace(k, std::move(m)).first;
    }
    const auto it = d->second.find(k);
    return it == d->second.end() ? nullptr : &it->second;
}

namespace {
std::string& t1811Teile() {
    static std::string teile = [] {
        const char* v = std::getenv("BHED_T1811_VORHER");
        std::string s = (v != nullptr && v[0] == '1') ? ",wolken,stufen,sonne," : ",";
        if (const char* o = std::getenv("BHED_T1811_OHNE")) { s += std::string(o) + ","; }
        return s;
    }();
    return teile;
}
}  // namespace

bool t1811Vorher(const char* teil) { return t1811Teile().find("," + std::string(teil) + ",") != std::string::npos; }

SpielStufe spielStufe(const ShaderInfo::Stage& st) {
    SpielStufe s;
    // GL_-Faktoren wie ShaderSkript::mischQuelle (1 ONE ... 10 ONE_MINUS_DST_ALPHA); GL_SRC_ALPHA_SATURATE wie der Leser als SRC_ALPHA
    const auto code = [](BlendFactor f) {
        switch (f) {
            case BlendFactor::One: return 1;
            case BlendFactor::Zero: return 2;
            case BlendFactor::SrcAlpha:
            case BlendFactor::SrcAlphaSaturate: return 3;
            case BlendFactor::OneMinusSrcAlpha: return 4;
            case BlendFactor::DstColor: return 5;
            case BlendFactor::OneMinusDstColor: return 6;
            case BlendFactor::SrcColor: return 7;
            case BlendFactor::OneMinusSrcColor: return 8;
            case BlendFactor::DstAlpha: return 9;
            case BlendFactor::OneMinusDstAlpha: return 10;
        }
        return 1;
    };
    const bool deckend = st.srcFactor == BlendFactor::One && st.dstFactor == BlendFactor::Zero;
    if (!deckend) {
        s.mischQuelle = code(st.srcFactor);
        s.mischZiel = code(st.dstFactor);
    }
    // tr_shader.cpp NameToAFunc: GT0 (> 0), LT128 (< 0.5), GE128 (>= 0.5), GE192 (>= 0.75)
    switch (st.alphaTest) {
        case AlphaTest::Gt0: s.alphaFunktion = 3; s.alphaRef = 0.0F; break;
        case AlphaTest::Lt128: s.alphaFunktion = 2; s.alphaRef = 0.5F; break;
        case AlphaTest::Ge128: s.alphaFunktion = 5; s.alphaRef = 0.5F; break;
        case AlphaTest::Ge192: s.alphaFunktion = 5; s.alphaRef = 0.75F; break;
        case AlphaTest::None: break;
    }
    // ParseStage: "Wer blendFunc schreibt, schreibt keine Tiefe" (ausser depthWrite)
    s.tiefeSchreiben = deckend || st.depthWrite;
    for (int c = 0; c < 3; ++c) {
        if (st.rgbConst[c] >= 0.0F) { s.farbe[c] = st.rgbConst[c]; }
    }
    if (st.alphaConst >= 0.0F) { s.farbe[3] = st.alphaConst; }
    if (st.alphaGen == AlphaGen::Portal) { s.portalWeite = st.portalWeite; }
    // MERGE4: der Name mit Endung - das Spielbild sucht die Datei wie R_LoadImage (textureCandidates: die genannte Endung zuerst
    // bzw. unter Jedi Outcast jpg, tga), der Editor schneidet sie selbst ab (bildLaden)
    if (!st.image.empty()) { s.bild = "?" + st.image; }
    // p_render: animMap (R_BindAnimatedImage, tr_shade.cpp), tcGen, tcMod, Wellen - je Bild in stufeJetzt
    if (st.animImages.size() > 1U) {
        for (const std::string& a : st.animImages) { s.bilder.push_back("?" + a); }
        s.animFreq = st.animFreq;
        s.animEinmal = st.animOneShot;
    }
    s.texGen = st.texGen;
    for (int k = 0; k < 6; ++k) { s.tcGenVec[k] = st.tcGenVec[k]; }
    s.numTexMods = std::min(st.numTexMods, kMaxTexMods);
    for (int k = 0; k < s.numTexMods; ++k) { s.texMods[k] = st.texMods[k]; }
    s.rgbWave = st.rgbWave;
    s.alphaWave = st.alphaWave;
    s.keinTc = st.keinTc;
    s.rgbArt = st.rgbArt;   // ECHTGLOW
    s.glanz = st.alphaGen == AlphaGen::LightingSpecular;
    s.alphaFest = st.alphaGen == AlphaGen::Const || st.alphaConst >= 0.0F || st.alphaWave.active();
    s.glow = st.glow;
    return s;
}

bool echtGlowVorher() {
    static const bool v = [] {
        const char* e = std::getenv("BHED_EG_VORHER");
        return e != nullptr && e[0] == '1';
    }();
    return v;
}

StufenFarbe stufenFarbe(const SpielStufe& w, bool welt) {
    if (echtGlowVorher()) { return w.eckFarbe ? StufenFarbe::Licht : StufenFarbe::Fest; }
    switch (w.rgbArt) {
        case RgbGenArt::Vertex:
        case RgbGenArt::ExactVertex: return StufenFarbe::Licht;
        // RB_CalcDiffuseColor / RB_CalcDiffuseEntityColor (tr_shade_calc.cpp:1106-1163 OpenJK): auf der Welt mit dem Licht von
        // tr.worldEntity (null), an einer Entity das Licht ihres Orts (R_SetupEntityLighting) - im Echtzeit-Licht das Licht je Bildpunkt
        case RgbGenArt::LightingDiffuse:
        case RgbGenArt::LightingDiffuseEntity: return welt ? StufenFarbe::Null : StufenFarbe::Licht;
        // RB_CalcColorFromEntity: shaderRGBA der Entity - die Welt hat 0 0 0 0; an einer Entity kennt der Editor ihn nicht: weg
        case RgbGenArt::Entity: return welt ? StufenFarbe::Null : StufenFarbe::Weg;
        default: break;
    }
    // alphaGen lightingSpecular: auf der Welt mit dem festen lightOrigin (RB_CalcSpecularAlpha, tr_shade_calc.cpp:1044-1069), an einem
    // Modell mit der Lichtrichtung seines Orts (currentEntity->lightDir) - die kennt das Echtzeit-Licht nicht: weg
    if (w.glanz && !welt) { return StufenFarbe::Weg; }
    return StufenFarbe::Fest;
}

float nullAlpha(const SpielStufe& w) { return w.rgbArt == RgbGenArt::LightingDiffuse ? 0.0F : 1.0F; }

std::string stufeBildJetzt(const SpielStufe& w, double zeit) {
    if (w.bilder.size() <= 1U) { return w.bild; }
    // R_BindAnimatedImage: index = Q_ftol(shaderTime * speed * FUNCTABLE_SIZE) >> FUNCTABLE_SIZE2, % bzw. oneShot klemmen
    return w.bilder[animBildIndex(static_cast<float>(zeit), w.animFreq, w.bilder.size(), w.animEinmal)];
}

void stufeJetzt(const SpielStufe& w, double zeit, kartegpu::Zustand3& z, bool farbeAuch) {
    const auto t = static_cast<float>(zeit);
    // ComputeTexCoords (code/rd-vanilla/tr_shade.cpp): erst tcGen, dann die tcMod-Kette (RB_CalcScrollTexCoords usw.,
    // tr_shade_calc.cpp) - FIX4 P33 je Schritt wie die Vorschau (gpu::tcKette), turb im Shader nach dem Ort
    z.tcGen = w.texGen == TexGen::Environment ? 1 : w.texGen == TexGen::Vector ? 2 : 0;
    for (int k = 0; k < 6; ++k) { z.tcGenVec[k] = w.tcGenVec[k]; }
    gpu::tcKetteLegen(gpu::tcKette(w.texMods, w.numTexMods, t), z.tcVorn, z.tcHinten);
    if (!farbeAuch) { return; }
    // ComputeColors: rgbGen wave (RB_CalcWaveColor) ersetzt die Farbe, auf 0..1 geklemmt; alphaGen wave (RB_CalcWaveAlpha,
    // EvalWaveFormClamped) - wie die Vorschau (mapview.cpp batchStateAus), FIX5 als Byte wie im Spiel (waveFarbe)
    if (w.rgbWave.active()) {
        const float g = waveFarbe(w.rgbWave, t);
        z.farbe[0] = z.farbe[1] = z.farbe[2] = g;
    }
    if (w.alphaWave.active()) { z.farbe[3] = waveFarbe(w.alphaWave, t); }
}

namespace {

// rc610 R3: wie viele Stufen das Echtzeit-Licht als Grundstufe zeichnet (das Bild mit seinem Licht statt Lightmap mal Bild):
// die $lightmap-Stufe und die Bildstufe, die mit ihr multipliziert (GL_DST_COLOR GL_ZERO bzw. GL_ZERO GL_SRC_COLOR, in beiden
// Reihenfolgen), ohne Lightmap die erste. 0: eine andere Form (Lightmap allein oder weiter hinten) - dann keine weiteren Stufen.
std::size_t basisStufen(const ShaderInfo& si) {
    if (si.stages.empty()) { return 0; }
    const auto filter = [](const ShaderInfo::Stage& s) {
        return (s.srcFactor == BlendFactor::DstColor && s.dstFactor == BlendFactor::Zero) ||
               (s.srcFactor == BlendFactor::Zero && s.dstFactor == BlendFactor::SrcColor);
    };
    if (si.stages.size() >= 2 && si.stages[0].lightmap != si.stages[1].lightmap && filter(si.stages[1])) { return 2; }
    for (const ShaderInfo::Stage& s : si.stages) {
        if (s.lightmap) { return 0; }
    }
    return 1;
}

// rc610 R3: eine Stufe, die die Echtzeit-Ansicht genau so zeichnet wie RB_IterateStagesGeneric: ein festes Bild (kein animMap mit
// mehreren, kein Video), tcGen base ohne tcMod, rgbGen identity/identityLighting/const bzw. keins (ParseStage: identity oder
// identityLighting, beide am Schirm 1 - gpustate.h, Licht), alphaGen aus dem Bild, identity oder const; sonst bleibt sie weg.
// p_render: dazu animMap, tcGen environment/vector, jede tcMod-Kette und rgbGen/alphaGen wave (stufeJetzt); weiter nicht: Video,
// rgbGen vertex/lightingDiffuse/entity, alphaGen entity/vertex/specular.
// TESTER1811 Punkt 1d: mit eckFarbe auch rgbGen vertex / exactVertex (nur in Shadern mit gemischter erster Stufe, siehe
// spielDarstellungRechnen) - das Echtzeit-Licht je Bildpunkt steht dann fuer die Eckfarbe.
bool eckFarbStufe(const ShaderInfo::Stage& s) { return s.rgbArt == RgbGenArt::Vertex || s.rgbArt == RgbGenArt::ExactVertex; }
// ECHTGLOW (Tester 20.11.: "ingame my crystals are glowing but in real time it do not show"): dazu in jedem Shader rgbGen vertex /
// exactVertex (Licht je Bildpunkt fuer die Eckfarbe), rgbGen lightingDiffuse, lightingDiffuseEntity und entity, alphaGen
// lightingSpecular - wie das Echtzeit-Licht sie zeichnet, sagt stufenFarbe. Bis ECHTGLOW blieben diese Stufen weg, mit ihnen ihr
// glow: in den Spieldaten unter anderem 61 Modell-Shader { Bild rgbGen lightingDiffuse } { Leuchten glow }, deren Grundstufe
// beleuchtet statt schwarz war, und models/map_objects/factory/s_light_bulbs (Leuchten mit rgbGen vertex) ganz ohne Leuchten.
bool stufeDarstellbar(const ShaderInfo::Stage& s, bool eckFarbe = false) {
    const bool neu = !echtGlowVorher();
    const bool farbe = s.rgbArt == RgbGenArt::Keins || s.rgbArt == RgbGenArt::Identity || s.rgbArt == RgbGenArt::IdentityLighting ||
                       s.rgbArt == RgbGenArt::Const || s.rgbArt == RgbGenArt::Wave || ((eckFarbe || neu) && eckFarbStufe(s)) ||
                       (neu && (s.rgbArt == RgbGenArt::LightingDiffuse || s.rgbArt == RgbGenArt::LightingDiffuseEntity || s.rgbArt == RgbGenArt::Entity));
    const bool alpha = s.alphaGen == AlphaGen::FromImage || s.alphaGen == AlphaGen::Identity || s.alphaGen == AlphaGen::Const ||
                       (neu && s.alphaGen == AlphaGen::LightingSpecular);
    return !s.lightmap && !s.weiss && !s.image.empty() && s.video.empty() && !s.ss.aktiv() && farbe && alpha && !s.alphaEntity;
}

}  // namespace

namespace {

SpielDarstellung spielDarstellungRechnen(const std::string& shader) {
    SpielDarstellung d;
    const karte::ShaderSkript& sq = skript(shader);
    d.unsichtbar = sq.nichtZeichnen;   // C_NODRAW: q3map2 laesst die Flaeche weg
    d.eckLicht = sq.eckLicht;          // rc608 Teil 11: C_VERTEXLIT
    // ECHTGLOW: was das Spiel zeichnet (erste Stufe, Himmel, Portal) bei einem Shader, den q3map2 nicht kennt, aus dem Eintrag des
    // Spiels (spielEintragOhneQ3map2); der Bau (oben, und Nebelflaeche unten) bleibt bei q3map2
    const std::string* spielText = spielEintragOhneQ3map2(shader);
    const karte::ShaderSkript sSpiel = spielText != nullptr ? karte::shaderSkriptLesen(*spielText, shader) : karte::ShaderSkript{};
    const karte::ShaderSkript& s = spielText != nullptr ? sSpiel : sq;
    d.zweiseitig = spielText != nullptr && s.zweiseitig;
    // tr_shader.cpp NameToAFunc: GT0 (> 0), LT128 (< 0.5), GE128 (>= 0.5)
    if (s.stufeAlpha == 1) {
        d.alphaFunktion = 3;
        d.alphaRef = 0.0F;
    } else if (s.stufeAlpha == 2) {
        d.alphaFunktion = 2;
        d.alphaRef = 0.5F;
    } else if (s.stufeAlpha == 3) {
        d.alphaFunktion = 5;
        d.alphaRef = 0.5F;
    }
    d.mischQuelle = s.mischQuelle;
    d.mischZiel = s.mischZiel;
    // das Spiel nimmt das Bild der Stufe (mit seinem Alpha), nicht qer_editorimage (oft ein .jpg)
    if ((d.alphaFunktion != 0 || d.mischQuelle != 0) && !s.stufeBild.empty()) { d.bild = "?" + s.stufeBild; }
    // Stufe 9d: fogParms ohne Stufe - das Spiel zeichnet nur den Nebel darueber (RB_FogPass, FP_LE)
    d.nebelFlaeche = sq.nebelParms && !sq.stufeGefunden;
    d.himmel = s.himmel;
    // MR7 P40: allowTC der Bilder (ParseStage / ParseSkyParms mit !shader.noTC, wie es beim Lesen stand); ohne Skript nimmt das
    // Spiel das Bild mit allowTC (R_FindShader -> R_FindImageFile(..., qtrue, ...))
    if (const ShaderInfo* si = echtShaderInfo(shader)) {
        d.keinTc = si->bildKeinTc;
        d.himmelKeinTc = si->himmelKeinTc;
    }
    // rc609 P: SS_PORTAL; ohne jede Stufe setzt FinishShader (tr_shader.cpp) sort auf SS_FOG - dann ist es kein Portal
    d.portal = s.portal && s.stufeGefunden;
    d.portalWeite = static_cast<float>(s.portalWeite);
    // Nur fuer den Selbsttest (t1811Vorher: Vergleich mit dem Stand vor TESTER1811 im selben Programm, je Teil).
    const bool vorherStufen = t1811Vorher("stufen");
    const bool vorherWolken = t1811Vorher("wolken");
    // TESTER1811 Punkt 1d: ein Shader mit gemischter erster Stufe (eine Fluessigkeit, ein Glas). RB_StageIteratorGeneric
    // (tr_shade.cpp) zeichnet jede seiner Stufen - auch eine spaete { map $lightmap blendFunc GL_DST_COLOR GL_ZERO }
    // (textures/common/water2: zwei Wasserstufen, dann die Lightmap ueber allem, dann Sterne) und Stufen mit rgbGen vertex /
    // exactVertex (textures/bespin/water2: die Eckfarben aus q3map2). Vorher blieb es bei der ersten Stufe ohne Licht, sobald
    // irgendwo eine Lightmap-Stufe stand (basisStufen 0), und Stufen mit Eckfarbe fielen weg. Das Licht je Bildpunkt steht im
    // Echtzeit-Licht fuer Lightmap und Eckfarbe.
    const auto gemischtErste = [&](const ShaderInfo& si) {
        return !vorherStufen && !d.portal && d.mischQuelle != 0 && !si.stages.empty() && !si.stages[0].lightmap;
    };
    const auto basisAb = [&](const ShaderInfo& si) {
        const std::size_t ab = basisStufen(si);
        return ab == 0U && gemischtErste(si) ? std::size_t{1} : ab;
    };
    // rc610 R2a: eine Portalflaeche zeichnet das Spiel mit RB_StageIteratorGeneric - alle Stufen ueber der Spiegel- bzw.
    // Portalsicht (Spiegel-Shader des Testers: die zweite Stufe ist der Boden darueber)
    if (d.portal) {
        if (const ShaderInfo* si = echtShaderInfo(shader)) {
            for (std::size_t i = 1; i < si->stages.size(); ++i) {
                if (si->stages[i].ss.aktiv() || si->stages[i].image.empty()) { continue; }   // surfaceSprites: keine Schicht
                d.weitere.push_back(spielStufe(si->stages[i]));
            }
        }
    } else if (const ShaderInfo* si = echtShaderInfo(shader); si != nullptr && si->stages.size() > 1U) {
        // rc610 R3 (Tester: "glow texture should be seeable too"): RB_StageIteratorGeneric zeichnet jede weitere Stufe ueber die
        // Grundstufe - im Shader des Testers die dritte ({ _glw GL_ONE GL_ONE glow }); die Stufen mit glow gehen dazu ins Gluehen
        const std::size_t ab = basisAb(*si);
        const bool gemischt = gemischtErste(*si);
        for (std::size_t i = ab; ab > 0 && i < si->stages.size(); ++i) {
            if (gemischt && si->stages[i].lightmap) {   // TESTER1811 Punkt 1d: die Lightmap ueber den Stufen davor
                SpielStufe l = spielStufe(si->stages[i]);
                if (l.mischQuelle == 0) { continue; }   // deckend ueber allem: bleibt weg wie bisher
                l.lichtkarte = true;
                l.bild.clear();
                l.bilder.clear();
                d.weitere.push_back(l);
                continue;
            }
            if (!stufeDarstellbar(si->stages[i], gemischt)) { continue; }
            d.weitere.push_back(spielStufe(si->stages[i]));
            d.weitere.back().eckFarbe = gemischt && eckFarbStufe(si->stages[i]);
            d.weitere.back().nummer = i;   // ECHTGLOW
            if (si->stages[i].glow) { d.glueh.push_back(d.weitere.back()); }
        }
    }
    // rc610 R3: eine leuchtende Grundstufe ohne Lightmap ({ map bild glow }) geht ebenso ins Gluehen
    if (const ShaderInfo* si = echtShaderInfo(shader); si != nullptr && !si->stages.empty() && si->stages[0].glow && basisStufen(*si) == 1U &&
                                                       stufeDarstellbar(si->stages[0])) {
        d.glueh.insert(d.glueh.begin(), spielStufe(si->stages[0]));
    }
    // p_render: die Bildstufe der Grundstufe (ohne Lightmap die erste, sonst die des Paars) mit tcMod, tcGen, Welle oder animMap
    if (const ShaderInfo* si = echtShaderInfo(shader)) {
        const std::size_t ab = basisAb(*si);
        const ShaderInfo::Stage* g = ab == 1U ? &si->stages[0] : ab == 2U ? (si->stages[0].lightmap ? &si->stages[1] : &si->stages[0]) : nullptr;
        if (g != nullptr && stufeDarstellbar(*g, gemischtErste(*si)) && !d.portal) {
            d.grund = spielStufe(*g);
            d.grundBewegt = d.grund.bewegt();
        }
        // REST2 P2: ihr Bild auch fuer das ruhende Spielbild (sonst lud es qer_editorimage)
        if (g != nullptr && d.bild.empty() && !g->lightmap && !g->weiss && !g->image.empty() && g->video.empty()) { d.grundBild = "?" + g->image; }
    }
    // TESTER1811: ein Himmelsshader zeichnet seine Stufen als Wolkenschichten (RB_StageIteratorSky) - nicht als weitere Stufen auf
    // der Flaeche. Vorher ging jede Stufe nach der ersten noch einmal mit dem Himmelswuerfel bzw. dem Portalbild ueber den Himmel
    // (zwei Stufen GL_DST_COLOR GL_ZERO: Himmel mal Himmel, mit misc_skyportal hoch 4 - das Bild des Testers).
    // Mit BHED_T1811_VORHER=1 (siehe oben) ohne diesen Zweig.
    // TESTER1811 Punkt 1d: rgbGen const / alphaGen const der gemischten ersten Stufe (die Grundstufe einer Fluessigkeit, eines
    // Glases), und ob sie Eckfarbe traegt (rgbGen vertex / exactVertex)
    if (const ShaderInfo* si = echtShaderInfo(shader); si != nullptr && gemischtErste(*si)) {
        const ShaderInfo::Stage& e0 = si->stages[0];
        d.ersteEckFarbe = eckFarbStufe(e0);
        if (e0.rgbConst[0] >= 0.0F || e0.alphaConst >= 0.0F) {
            const SpielStufe ss = spielStufe(e0);
            d.ersteFarbeDa = true;
            for (int c = 0; c < 4; ++c) { d.ersteFarbe[c] = ss.farbe[c]; }
        }
    }
    if (const ShaderInfo* si = echtShaderInfo(shader); !vorherWolken && si != nullptr && si->wolkenHoehe > 0.0F) {
        d.weitere.clear();
        d.glueh.clear();
        d.grundBewegt = false;
        d.wolkenHoehe = si->wolkenHoehe;
        for (const ShaderInfo::Stage& st : si->stages) {
            // ECHTGLOW: nur Stufen mit fester Farbe wie bisher (die Wolken zeichnen ihre Farbe ohne Licht)
            if (stufeDarstellbar(st) && (echtGlowVorher() || (stufenFarbe(spielStufe(st), true) == StufenFarbe::Fest && !spielStufe(st).glanz))) {
                d.wolken.push_back(spielStufe(st));
            }
        }
    }
    // ECHTGLOW: die erste Stufe eines Shaders ohne Lightmap (basisStufen 1) - das Spiel zeichnet sie mit ihrer eigenen Farbquelle
    // (ComputeColors): rgbGen identity bzw. keins voll hell (CGEN_IDENTITY(_LIGHTING), ParseStage tr_shader.cpp:1748-1756 OpenJK),
    // const/wave ihre Farbe, vertex die Eckfarbe aus q3map2, lightingDiffuse auf der Welt schwarz. Bis ECHTGLOW bekam sie immer das
    // Licht je Bildpunkt wie eine Lightmap.
    if (const ShaderInfo* si = echtShaderInfo(shader); !echtGlowVorher() && si != nullptr && !d.portal && d.wolkenHoehe <= 0.0F && basisAb(*si) == 1U &&
                                                       stufeDarstellbar(si->stages[0], true)) {
        d.ersteDa = true;
        d.erste = spielStufe(si->stages[0]);
    }
    return d;
}

}  // namespace

const SpielDarstellung& spielDarstellung(const std::string& shader) {
    // dieselben Ereignisse wie echtShaderInfo (Flush & Reload Shaders, anderer Spielkontext); das Leeren von skript() in
    // weltAktualisieren leert g_darstellungen mit. Der Spielkontext als weak_ptr: ein neuer an derselben Adresse zaehlt als neu.
    static std::size_t neuGeladen = static_cast<std::size_t>(-1);
    static std::weak_ptr<Spielkontext> spiel;
    const std::shared_ptr<Spielkontext>& jetzt = ed().karteSpiel;
    if (neuGeladen != ed().neuGeladen || spiel.owner_before(jetzt) || jetzt.owner_before(spiel)) {
        neuGeladen = ed().neuGeladen;
        spiel = jetzt;
        g_darstellungen.clear();
    }
    const auto it = g_darstellungen.find(shader);
    if (it != g_darstellungen.end()) { return it->second; }
    return g_darstellungen.emplace(shader, spielDarstellungRechnen(shader)).first->second;
}

bool shaderWeltEigen(const std::string& shader) {
    if (echtGlowVorher()) { return false; }
    const SpielDarstellung& d = spielDarstellung(shader);
    const auto eigen = [](const SpielStufe& w) {
        return w.rgbArt == RgbGenArt::LightingDiffuse || w.rgbArt == RgbGenArt::LightingDiffuseEntity || w.rgbArt == RgbGenArt::Entity || w.glanz;
    };
    if (d.ersteDa && eigen(d.erste)) { return true; }
    for (const SpielStufe& w : d.weitere) {
        if (eigen(w)) { return true; }
    }
    return false;
}

namespace {

// Bildrechteck (Kacheln) einer Kugel; false: ausserhalb des Bilds. vp spaltenweise (clip = M p).
bool kugelImBild(const float* vp, int breite, int hoehe, const Vektor3f& c, float r, int kachelnX, int kachelnY, int& x0, int& y0, int& x1, int& y1) {
    float mnx = 1e30F;
    float mny = 1e30F;
    float mxx = -1e30F;
    float mxy = -1e30F;
    bool hinten = false;
    int vorn = 0;
    for (int k = 0; k < 8; ++k) {
        const float p[3] = {c[0] + ((k & 1) != 0 ? r : -r), c[1] + ((k & 2) != 0 ? r : -r), c[2] + ((k & 4) != 0 ? r : -r)};
        const float x = vp[0] * p[0] + vp[4] * p[1] + vp[8] * p[2] + vp[12];
        const float y = vp[1] * p[0] + vp[5] * p[1] + vp[9] * p[2] + vp[13];
        const float w = vp[3] * p[0] + vp[7] * p[1] + vp[11] * p[2] + vp[15];
        if (w <= 1.0F) {
            hinten = true;
            continue;
        }
        ++vorn;
        const float sx = (x / w * 0.5F + 0.5F) * static_cast<float>(breite);
        const float sy = (0.5F - y / w * 0.5F) * static_cast<float>(hoehe);
        mnx = std::min(mnx, sx);
        mny = std::min(mny, sy);
        mxx = std::max(mxx, sx);
        mxy = std::max(mxy, sy);
    }
    if (hinten) {
        if (vorn == 0) {
            // ganz hinter dem Auge? Nur, wenn auch der Mittelpunkt weit hinten liegt
            const float w = vp[3] * c[0] + vp[7] * c[1] + vp[11] * c[2] + vp[15];
            if (w < -r) { return false; }
        }
        x0 = 0;
        y0 = 0;
        x1 = kachelnX - 1;
        y1 = kachelnY - 1;
        return true;
    }
    if (mxx < 0 || mxy < 0 || mnx > static_cast<float>(breite) || mny > static_cast<float>(hoehe)) { return false; }
    x0 = std::clamp(static_cast<int>(mnx) / kartegpu::kKachel, 0, kachelnX - 1);
    y0 = std::clamp(static_cast<int>(mny) / kartegpu::kKachel, 0, kachelnY - 1);
    x1 = std::clamp(static_cast<int>(mxx) / kartegpu::kKachel, 0, kachelnX - 1);
    y1 = std::clamp(static_cast<int>(mxy) / kartegpu::kKachel, 0, kachelnY - 1);
    return true;
}

// rc610 LICHT1: die Kacheln einer Kugel enger als der Kasten um sie (kugelImBild) - je Kachelspalte und -zeile die beiden
// Ebenen durch das Auge (clip.x - a * clip.w = 0 bzw. clip.y - b * clip.w = 0); eine Kugel trifft die Spalte, wenn sie
// beide Halbraeume beruehrt. Konservativ: was sichtbar ist, liegt in beiden; das Bild bleibt gleich, die Bildpunkte
// pruefen weniger Lichter.
struct KachelEbenen {
    std::vector<float> a;    // Spaltengrenzen in NDC (links nach rechts)
    std::vector<float> an;   // |Normale| der Ebene clip.x - a * clip.w
    std::vector<float> b;    // Zeilengrenzen in NDC (oben nach unten)
    std::vector<float> bn;
};

void kachelEbenenSetzen(const float* vp, int breite, int hoehe, int kachelnX, int kachelnY, KachelEbenen& k) {
    const auto laenge = [](float x, float y, float z) { return std::sqrt(x * x + y * y + z * z); };
    k.a.resize(static_cast<std::size_t>(kachelnX) + 1);
    k.an.resize(k.a.size());
    for (std::size_t i = 0; i < k.a.size(); ++i) {
        const float a = std::min(1.0F, static_cast<float>(static_cast<int>(i) * kartegpu::kKachel) / static_cast<float>(breite)) * 2.0F - 1.0F;
        k.a[i] = a;
        k.an[i] = laenge(vp[0] - a * vp[3], vp[4] - a * vp[7], vp[8] - a * vp[11]);
    }
    k.b.resize(static_cast<std::size_t>(kachelnY) + 1);
    k.bn.resize(k.b.size());
    for (std::size_t i = 0; i < k.b.size(); ++i) {
        const float b = 1.0F - std::min(1.0F, static_cast<float>(static_cast<int>(i) * kartegpu::kKachel) / static_cast<float>(hoehe)) * 2.0F;
        k.b[i] = b;
        k.bn[i] = laenge(vp[1] - b * vp[3], vp[5] - b * vp[7], vp[9] - b * vp[11]);
    }
}

// Engt das Rechteck [x0, x1] x [y0, y1] ein; false: keine Kachel
bool kugelKacheln(const float* vp, const KachelEbenen& k, const Vektor3f& c, float r, int& x0, int& y0, int& x1, int& y1) {
    const float lx = vp[0] * c[0] + vp[4] * c[1] + vp[8] * c[2] + vp[12];
    const float ly = vp[1] * c[0] + vp[5] * c[1] + vp[9] * c[2] + vp[13];
    const float lw = vp[3] * c[0] + vp[7] * c[1] + vp[11] * c[2] + vp[15];
    int von = x1 + 1;
    int bis = x0 - 1;
    for (int j = x0; j <= x1; ++j) {
        const auto u = static_cast<std::size_t>(j);
        if (lx - k.a[u] * lw >= -r * k.an[u] && k.a[u + 1] * lw - lx >= -r * k.an[u + 1]) {
            von = std::min(von, j);
            bis = j;
        }
    }
    if (von > bis) { return false; }
    x0 = von;
    x1 = bis;
    von = y1 + 1;
    bis = y0 - 1;
    for (int j = y0; j <= y1; ++j) {
        const auto u = static_cast<std::size_t>(j);
        if (k.b[u] * lw - ly >= -r * k.bn[u] && ly - k.b[u + 1] * lw >= -r * k.bn[u + 1]) {
            von = std::min(von, j);
            bis = j;
        }
    }
    if (von > bis) { return false; }
    y0 = von;
    y1 = bis;
    return true;
}

// --- rc610 LICHT1: ein Schattenwuerfel je Licht, behalten --------------------------------
//
// Meldung (Nutzer, 05.11.): am Anfang eines Hangars fehlte das Licht am Ende. Bis rc609 bekamen je Bild nur die 128
// staerksten Lichter (nach dem Beitrag am Auge) einen Wuerfel (32 zu 512, 96 zu 256, hoechstens 8 neu je Bild, Plaetze
// nach Rang neu vergeben), die weiteren leuchteten ohne Schatten, und mehr als 512 Lichter je Bild fielen weg.
// Jetzt: jedes Licht (ausser den Sonnen) hat seinen Wuerfel im Atlas (bhed/schattenatlas.h), Schluessel Ort und
// Weite (gleiche Lichter teilen sich einen). Neu gerechnet wird er nur, wenn sich in seiner Huelle ein Eimer der
// Schattengeometrie aendert, wenn das Licht wandert oder seine Weite sich aendert, oder bei einem neuen Grafikgeraet.
// Das erste Bild nach dem Einschalten rechnet alle (bis kErstesBildMs), danach jedes Bild bis kBildMs, die im Bild
// zuerst; wer noch wartet, fehlt (sonst leuchtete es kurz durch die Waende), die Ecke zeigt den Fortschritt. Passt nicht
// alles ins Budget, bekommen die kleinsten Huellen kleinere bzw. keine Wuerfel - die Statuszeile sagt es.
// ECHTRUCKLER: "das erste Bild" kommt von Ereignissen, nicht von der Uhr - die Ansicht faengt neu an, wenn die Kamera das
// Echtzeit-Licht nach einem Bild ohne zeigt (eingeschaltet, Textur-Modus, gebackene Ansicht vorbei) oder ihr Fenster wieder da
// ist (anderer Tab, geschlossen; echtLichtNeuAnfang), wenn eine Karte geladen wurde (ladeZaehler) oder kein Wuerfel mehr fertig
// ist (alle ungueltig: neue Karte, neues Grafikgeraet, zurueck von den Schattenstrahlen). Bis dahin galten mehr als 0,25 s seit
// dem letzten Aufruf als neuer Anfang: auch ein einzelnes langes Bild derselben Ansicht (der Rechner ist beschaeftigt) gab dem
// naechsten Bild 1500 ms, solange Wuerfel ausstanden - und machte es wieder lang.
constexpr double kErstesBildMs = 1500.0;
constexpr double kBildMs = 8.0;
constexpr double kLangerAufrufMs = 100.0;   // ECHTRUCKLER: ab hier meldet echtLichtBildVorbereiten seine Zeiten im Protokoll

struct Wuerfel {
    AtlasPlatz platz;
    Vektor3f pos{0, 0, 0};
    float weite = 0;
    bool fertig = false;
    // ECHTZIEHEN: der Platz im Atlas traegt schon gerechnete Schatten dieses Lichts - nach einer Aenderung der Schattengeometrie
    // in seiner Huelle veraltet (fertig false), aber da; nicht bei einem neuen Platz (neues Licht, neue Groesse, neu verteilt)
    bool inhalt = false;
    // ECHTZIEHEN Schritt 2: waehrend eines Ziehens mit der Karte ohne das Gezogene und dem Gezogenen an einer Zwischenstelle gerechnet -
    // nach dem Loslassen neu (mit der ganzen Karte)
    bool imZiehen = false;
};
std::unordered_map<std::uint64_t, Wuerfel> g_wuerfel;
SchattenAtlas g_atlas;
std::vector<Wuerfel*> g_lichtWuerfel;   // je Licht von g_welt.welt.lichter sein Wuerfel (nullptr: Sonne); Elemente einer
                                        // unordered_map behalten ihre Adresse, bis sie entfernt werden (nur in wuerfelVerteilen)
std::size_t g_wuerfelStand = static_cast<std::size_t>(-1);   // g_welt.nummer der Verteilung
unsigned g_wuerfelGeraet = ~0U;
int g_wuerfelFest = 0;      // Selbsttest: alle Wuerfel dieser Groesse (0: nach der Huelle)
int g_wuerfelFestStand = 0;
std::size_t g_ohnePlatz = 0;
std::string g_meldung;      // die zuletzt in die Statuszeile geschriebene Meldung
bool g_zaehlen = true;      // Wuerfel neu zaehlen (nach Verteilen, Rechnen, Pruefen) - nicht jedes Bild
bool g_neuAnfang = true;    // ECHTRUCKLER: der naechste Aufruf faengt die Ansicht neu an (echtLichtNeuAnfang)
std::size_t g_ladeStand = 0;   // ECHTRUCKLER: ladeZaehler beim letzten Aufruf
int g_budgetRegel = 0;         // ECHTZIEHEN, Selbsttest: die Regel des Budgets (echtLichtBudgetRegel)
bool g_veraltetZeigen = true;  // ECHTZIEHEN: Lichter mit veraltetem Wuerfel (inhalt, nicht fertig) mit ihm zeigen statt weglassen

// ECHTRUCKLER: alle Wuerfel ungueltig - es gibt Wuerfel mit Platz im Atlas, aber keiner ist fertig.
// ECHTZIEHEN: und keiner hat schon gerechnete Schatten (inhalt) - alle Plaetze sind neu: neues Grafikgeraet, zurueck von den
// Schattenstrahlen, alles neu verteilt. Eine Aenderung der Karte, die jeden Wuerfel trifft (ein Ziehschritt in einem Raum, den
// jede Huelle deckt), ist kein neuer Anfang: bis ECHTZIEHEN bekam dann jedes Bild des Ziehens 1500 ms und rechnete alle Wuerfel
// neu (Tester 20.11.: "moving things in the editor is much slower").
bool alleWuerfelUngueltig() {
    bool mitPlatz = false;
    for (const auto& [k, x] : g_wuerfel) {
        if (!x.platz.gueltig()) { continue; }
        if (x.fertig || (x.inhalt && g_budgetRegel != 2)) { return false; }   // Regel 2: wie ECHTRUCKLER (karte1 bis ECHTZIEHEN)
        mitPlatz = true;
    }
    return mitPlatz;
}

float wuerfelWeite(const EchtLicht& l) { return std::min(l.huelle, 65536.0F); }

std::uint64_t wuerfelSchluessel(const EchtLicht& l) {
    const float w[4] = {l.ursprung[0], l.ursprung[1], l.ursprung[2], wuerfelWeite(l)};
    return pruefsumme(w, sizeof(w), 1469598103934665603ULL) | 1U;   // nie 0
}

// ein Viertel des Budgets des Grafikspeichers, 256 MiB bis 2 GiB (ohne Angabe 1 GiB)
std::size_t atlasBudget() {
    constexpr std::size_t kMiB = 1024U * 1024U;
    const std::size_t b = kartegpu::grafikBudget();
    return b == 0 ? 1024U * kMiB : std::clamp(b / 4U, 256U * kMiB, 2048U * kMiB);
}

// Wuerfel und Lichter zuordnen (neue Lichter, Groessen im Budget); bei neuem Lichterstand, Geraet oder Selbsttest-Groesse
void wuerfelVerteilen(const karte::EchtLichtWelt& w) {
    const bool geraetNeu = g_wuerfelGeraet != kartegpu::geraetStand();
    if (!geraetNeu && g_wuerfelStand == g_welt.nummer && g_wuerfelFestStand == g_wuerfelFest) { return; }
    if (geraetNeu) {
        g_wuerfel.clear();
        g_atlas.leeren();
        g_atlas.budgetSetzen(atlasBudget());
        g_wuerfelGeraet = kartegpu::geraetStand();
    }
    g_wuerfelStand = g_welt.nummer;
    g_wuerfelFestStand = g_wuerfelFest;
    std::vector<std::uint64_t> schluessel;
    std::vector<float> weiten;
    std::vector<Vektor3f> orte;
    std::unordered_set<std::uint64_t> schon;
    std::vector<std::uint64_t> jeLicht(w.lichter.size(), 0);
    for (std::size_t i = 0; i < w.lichter.size(); ++i) {
        const EchtLicht& l = w.lichter[i];
        if (l.art == EchtLicht::Art::Sonne) { continue; }
        const std::uint64_t k = wuerfelSchluessel(l);
        jeLicht[i] = k;
        if (!schon.insert(k).second) { continue; }
        schluessel.push_back(k);
        weiten.push_back(wuerfelWeite(l));
        orte.push_back(l.ursprung);
    }
    const std::vector<int> groessen = g_wuerfelFest > 0 ? std::vector<int>(weiten.size(), g_wuerfelFest) : wuerfelGroessenVerteilen(weiten, g_atlas.budget());
    for (auto it = g_wuerfel.begin(); it != g_wuerfel.end();) {   // nicht mehr gebraucht
        if (schon.count(it->first) == 0) {
            g_atlas.freigeben(it->second.platz);
            it = g_wuerfel.erase(it);
        } else {
            ++it;
        }
    }
    std::vector<std::size_t> reihe(schluessel.size());   // die grossen zuerst
    for (std::size_t i = 0; i < reihe.size(); ++i) { reihe[i] = i; }
    std::stable_sort(reihe.begin(), reihe.end(), [&groessen](std::size_t a, std::size_t b) { return groessen[a] > groessen[b]; });
    const auto belegen = [&](bool alleNeu) {
        bool gut = true;
        for (const std::size_t i : reihe) {
            Wuerfel& x = g_wuerfel[schluessel[i]];
            x.pos = orte[i];
            x.weite = weiten[i];
            if (alleNeu || x.platz.groesse != groessen[i]) {
                g_atlas.freigeben(x.platz);
                x.platz = AtlasPlatz{};
                x.fertig = false;
                x.inhalt = false;
            }
            if (groessen[i] > 0 && !x.platz.gueltig()) {
                x.platz = g_atlas.belegen(groessen[i]);
                x.fertig = false;
                x.inhalt = false;
                gut = gut && x.platz.gueltig();
            }
        }
        return gut;
    };
    // Seiten zersplittert (kein Platz) oder halb leer (andere Karte, viele Lichter weg): alles neu verteilen - so belegt
    // der Atlas nur, was die Lichter brauchen
    if ((!belegen(false) && g_wuerfelFest == 0) || g_atlas.belegteSeiten() * 2 < g_atlas.seiten()) {
        g_atlas.leeren();
        for (auto& [k, x] : g_wuerfel) {
            x.platz = AtlasPlatz{};
            x.inhalt = false;
        }
        (void)belegen(true);
    }
    g_atlas.kuerzen();
    if (!kartegpu::schattenAtlasSeiten(g_atlas.seiten())) {   // kein Grafikspeicher: ohne Wuerfel
        g_atlas.leeren();
        for (auto& [k, x] : g_wuerfel) {
            x.platz = AtlasPlatz{};
            x.fertig = false;
            x.inhalt = false;
        }
    }
    g_ohnePlatz = 0;
    for (const auto& [k, x] : g_wuerfel) { g_ohnePlatz += x.platz.gueltig() ? 0U : 1U; }
    g_zaehlen = true;
    g_lichtWuerfel.assign(w.lichter.size(), nullptr);
    for (std::size_t i = 0; i < jeLicht.size(); ++i) {
        if (jeLicht[i] != 0) { g_lichtWuerfel[i] = &g_wuerfel[jeLicht[i]]; }
    }
}

// DXR (rc612): mit Schattenstrahlen braucht kein Licht einen Wuerfel - Atlas und Wuerfel freigeben (einmal); die
// naechste Verteilung (zurueck zu den Schattenkarten) beginnt von vorn
void wuerfelAus(const karte::EchtLichtWelt& w) {
    if (!g_wuerfel.empty() || g_atlas.seiten() > 0 || kartegpu::schattenAtlasBytes() > 0) {
        g_wuerfel.clear();
        g_atlas.leeren();
        (void)kartegpu::schattenAtlasSeiten(0);
        g_zaehlen = true;
    }
    g_wuerfelStand = static_cast<std::size_t>(-1);
    g_ohnePlatz = 0;
    if (g_lichtWuerfel.size() != w.lichter.size() || std::any_of(g_lichtWuerfel.begin(), g_lichtWuerfel.end(), [](const Wuerfel* z) { return z != nullptr; })) {
        g_lichtWuerfel.assign(w.lichter.size(), nullptr);
    }
}

// Nach einem Neubau der Schattengeometrie: die Wuerfel, deren Huelle einen geaenderten Eimer trifft
void wuerfelPruefen() {
    SchattenGeo& sg = g_schatten;
    for (auto& [k, x] : g_wuerfel) {
        if (!x.fertig) { continue; }
        bool trifft = sg.alleGeaendert;
        for (std::size_t j = 0; j < sg.geaendert.size() && !trifft; ++j) {
            const std::array<float, 6>& b = sg.geaendert[j];
            float d2 = 0;
            for (int i = 0; i < 3; ++i) {
                const float v = x.pos[i] < b[static_cast<std::size_t>(i)] ? b[static_cast<std::size_t>(i)] - x.pos[i]
                                : x.pos[i] > b[static_cast<std::size_t>(i) + 3] ? x.pos[i] - b[static_cast<std::size_t>(i) + 3] : 0.0F;
                d2 += v * v;
            }
            trifft = d2 <= x.weite * x.weite;
        }
        if (trifft) {
            x.fertig = false;
            g_zaehlen = true;
            ++ed().echtLicht.wuerfelUngueltig;   // ECHTZIEHEN
        }
    }
    sg.alleGeaendert = false;
    sg.geaendert.clear();
}

}  // namespace

// --- Stufe 9d: Nebel (RB_FogPass) ---------------------------------------------------------
struct NebelWelt {
    std::size_t geoStand = static_cast<std::size_t>(-1);
    std::size_t entStand = static_cast<std::size_t>(-1);
    std::vector<karte::EchtNebel> nebel;
};
NebelWelt g_nebel;

// NEBEL613: die Nebel der Karte - fuer das Bild (nebelBildSetzen) und fuer die Geometrie der Kamera (nebelTeilerFuer), die vor
// dem Bild gebaut wird
const std::vector<karte::EchtNebel>& nebelListe(std::size_t geoStand) {
    NebelWelt& w = g_nebel;
    shaderSpeicherPruefen();
    static std::size_t nebelNeuGeladen = 0;   // nach Flush & Reload Shaders (fogParms geaendert)
    if (nebelNeuGeladen != ed().neuGeladen) {
        nebelNeuGeladen = ed().neuGeladen;
        w.geoStand = static_cast<std::size_t>(-1);
    }
    const std::string globalAlt = w.nebel.empty() || !w.nebel.back().global ? std::string() : w.nebel.back().shader;
    const auto welt = ed().karte.welt();
    std::string globalNeu = welt ? welt->wert("_fog") : std::string();
    if (globalNeu.empty() && welt) { globalNeu = welt->wert("fog"); }
    if (w.geoStand != geoStand || globalAlt != globalNeu) {
        w.geoStand = geoStand;
        // ECHTZIEHEN: die Antworten je Shader merken (echtNebelSammeln fragt je Flaeche zweimal; die Antwort haengt nur am Namen)
        std::unordered_map<std::string, karte::EchtNebelShader> merk;
        ed().tempo.nebelAbfragen = 0;   // TEMPO: Zaehler ohne Uhr
        ed().tempo.nebelNachgeschlagen = 0;
        // TEMPO: die Flaechen eines Pinsels haben meist denselben Shader - die letzte Antwort vorweg (ohne Hash des Namens)
        std::string letzter;
        karte::EchtNebelShader letzteAntwort;
        bool letzteDa = false;
        w.nebel = karte::echtNebelSammeln(ed().karte, [&](const std::string& sh) {
            ++ed().tempo.nebelAbfragen;
            if (letzteDa && sh == letzter) { return letzteAntwort; }
            ++ed().tempo.nebelNachgeschlagen;
            const auto it = merk.find(sh);
            if (it != merk.end()) {
                letzter = sh;
                letzteAntwort = it->second;
                letzteDa = true;
                return it->second;
            }
            const karte::ShaderSkript& s = skript(sh);
            karte::EchtNebelShader r;
            r.nebel = s.nebelParms;
            r.farbe = Vektor3f(static_cast<float>(s.nebelFarbe[0]), static_cast<float>(s.nebelFarbe[1]), static_cast<float>(s.nebelFarbe[2]));
            r.tiefe = static_cast<float>(s.nebelTiefe);
            r.richtung = Vektor3f(static_cast<float>(s.nebelRichtung[0]), static_cast<float>(s.nebelRichtung[1]), static_cast<float>(s.nebelRichtung[2]));
            r.nichtZeichnen = s.nichtZeichnen;
            r.deckend = !s.durchscheinend && !s.himmel;
            merk.emplace(sh, r);
            letzter = sh;
            letzteAntwort = r;
            letzteDa = true;
            return r;
        });
        ed().echtLicht.nebel = w.nebel.size();
    }
    return w.nebel;
}

// NEBEL613: die Nebelpinsel fuer kameraSzeneBauen (FogDrawSurfaces/ChopFaceSurfaceByBrush wie q3map2). stand aendert sich nur,
// wenn sich die Pinsel der Nebel aendern (Ebenen, Kasten) - dann baut die Kamera ihre Geometrie neu; 0 und nullptr ohne Nebelpinsel.
struct NebelTeilerStand {
    std::vector<float> schluessel;
    std::size_t stand = 0;
    std::unique_ptr<karte::NebelTeiler> teiler;
};
NebelTeilerStand g_nebelTeiler;

karte::NebelTeiler* nebelTeilerFuer(std::size_t geoStand, std::size_t& stand) {
    const std::vector<karte::EchtNebel>& liste = nebelListe(geoStand);
    std::vector<float> schluessel;
    std::vector<karte::NebelPinsel> pinsel;
    for (const karte::EchtNebel& n : liste) {
        if (n.global || !n.kasten || n.ebenen.size() < 16) { continue; }
        karte::NebelPinsel p;
        for (std::size_t i = 0; i + 3 < n.ebenen.size(); i += 4) { p.seiten.push_back({n.ebenen[i], n.ebenen[i + 1], n.ebenen[i + 2], n.ebenen[i + 3]}); }
        for (std::size_t a = 0; a < 3; ++a) {
            p.mins[a] = n.mins[a];
            p.maxs[a] = n.maxs[a];
        }
        // NEBEL2 Punkt E: die Nummer des Nebels in der Liste des Bilds (nebelBildSetzen: dieselbe Reihenfolge, hoechstens kNebelMax)
        const std::size_t nr = static_cast<std::size_t>(&n - liste.data());
        p.index = nr < static_cast<std::size_t>(kartegpu::kNebelMax) ? static_cast<int>(nr) : -1;
        schluessel.insert(schluessel.end(), n.ebenen.begin(), n.ebenen.end());
        schluessel.insert(schluessel.end(), std::begin(n.mins), std::end(n.mins));
        schluessel.insert(schluessel.end(), std::begin(n.maxs), std::end(n.maxs));
        schluessel.push_back(static_cast<float>(p.index));
        pinsel.push_back(std::move(p));
    }
    NebelTeilerStand& t = g_nebelTeiler;
    if (schluessel != t.schluessel || (t.teiler == nullptr) != pinsel.empty()) {
        t.schluessel = std::move(schluessel);
        ++t.stand;
        t.teiler = pinsel.empty() ? nullptr : std::make_unique<karte::NebelTeiler>(pinsel);
    }
    stand = t.teiler != nullptr ? t.stand : 0;
    return t.teiler.get();
}

bool nebelPinselIst(const karte::Pinsel& p) {   // TEMPO Teil 3
    for (const karte::EchtNebel& n : g_nebel.nebel) {
        if (n.pinsel == &p) { return true; }
    }
    return false;
}

bool nebelSeiteVerdeckt(const karte::Flaeche& fl) {
    for (const karte::EchtNebel& n : g_nebel.nebel) {
        if (std::find(n.verdeckt.begin(), n.verdeckt.end(), &fl) != n.verdeckt.end()) { return true; }
    }
    return false;
}

void echtNebelKaesten(std::size_t geoStand, std::vector<BspGeometry::Nebel>& kaesten, std::vector<std::array<float, 2>>& farbeRG) {
    kaesten.clear();
    farbeRG.clear();
    if (nebel3Aus('3')) { return; }   // nur Selbsttest: Effekte ohne Nebel wie vorher
    for (const karte::EchtNebel& n : nebelListe(geoStand)) {
        if (kaesten.size() >= static_cast<std::size_t>(kartegpu::kNebelMax)) { break; }   // wie nebelBildSetzen
        BspGeometry::Nebel k;
        k.shader = n.shader;
        k.global = n.global;
        k.gueltig = n.global || n.kasten;
        for (int a = 0; a < 3; ++a) {
            k.mins[a] = n.mins[a];
            k.maxs[a] = n.maxs[a];
        }
        kaesten.push_back(k);
        farbeRG.push_back({n.farbe[0], n.farbe[1]});
    }
}

bool shaderOhneNebel(const std::string& shader) {
    const karte::ShaderEintrag* se = ed().karteSpiel ? ed().karteSpiel->inventar.shaderFinden(shader) : nullptr;
    return se != nullptr && se->q3KeinNebel;
}

void nebelBildSetzen(const Vektor3f& auge, const float* vp, std::size_t geoStand) {
    const std::vector<karte::EchtNebel>& liste = nebelListe(geoStand);
    std::vector<kartegpu::NebelEcht> gpu;
    std::vector<float> ebenen;
    int global = -1;
    for (const karte::EchtNebel& n : liste) {
        if (gpu.size() >= static_cast<std::size_t>(kartegpu::kNebelMax)) { break; }
        kartegpu::NebelEcht x{};
        x.farbe[0] = n.farbe[0];
        x.farbe[1] = n.farbe[1];
        x.farbe[2] = n.farbe[2];
        x.farbe[3] = n.tcScale;
        std::memcpy(x.flaeche, n.ebene, sizeof(x.flaeche));
        x.info[0] = static_cast<float>(ebenen.size() / 4);
        x.info[1] = n.global ? 0.0F : static_cast<float>(n.ebenen.size() / 4);
        x.info[2] = n.hatFlaeche ? 1.0F : 0.0F;
        x.info[3] = n.hatFlaeche ? auge[0] * n.ebene[0] + auge[1] * n.ebene[1] + auge[2] * n.ebene[2] + n.ebene[3] : 1.0F;   // eye_t
        if (n.global && global < 0) { global = static_cast<int>(gpu.size()); }
        ebenen.insert(ebenen.end(), n.ebenen.begin(), n.ebenen.end());
        gpu.push_back(x);
    }
    // Blickrichtung: die w-Zeile der Kameramatrix (Abstand vor dem Auge)
    float vorn[4] = {vp[3], vp[7], vp[11], 0};
    const float l = std::sqrt(vorn[0] * vorn[0] + vorn[1] * vorn[1] + vorn[2] * vorn[2]);
    if (l > 0) {
        for (int i = 0; i < 3; ++i) { vorn[i] /= l; }
    }
    vorn[3] = vorn[0] * auge[0] + vorn[1] * auge[1] + vorn[2] * auge[2];
    // NEBEL2 Punkt B: r_drawfog wie im Spiel (Regelwerk, Nebelschalter der Ansicht); mit 2 der globale Nebel als GL-Nebel GL_EXP2,
    // Dichte logtestExp2 / depthForOpaque (tr_shade.cpp:1798, 1850 OpenJK)
    const int drawfog = drawfogJetzt();
    float glDichte = 0.0F;
    // NEBEL3 Punkt 5: worldspawn "linFogStart" (tr.rangedFog = -Wert, R_LoadEntities tr_bsp.cpp:1296-1300) und "distanceCull"
    // (Vorgabe 12000) - der GL-Nebel des globalen Nebels dann GL_LINEAR (tr_shade.cpp:1813-1845)
    float glLinear[3] = {0.0F, 0.0F, 0.0F};
    for (const karte::EchtNebel& n : liste) {
        if (n.global) {
            glDichte = static_cast<float>(std::sqrt(-std::log(1.0 / 255.0))) / n.tiefe;
            float rangedFog = 0.0F;
            float distanceCull = 12000.0F;
            if (const auto welt = ed().karte.welt()) {
                // R_LoadEntities vergleicht die Schluessel ohne Gross- und Kleinschreibung (Q_stricmp)
                const auto gleich = [](const std::string& a, const char* b) {
                    return a.size() == std::strlen(b) &&
                           std::equal(a.begin(), a.end(), b, [](char x, char y) { return std::tolower(static_cast<unsigned char>(x)) == y; });
                };
                for (const auto& [sk, sw] : welt->schluessel()) {
                    float wert = 0.0F;
                    if (gleich(sk, "linfogstart") && std::sscanf(sw.c_str(), "%f", &wert) == 1 && wert != 0.0F && !nebel3Aus('5')) { rangedFog = -wert; }
                    if (gleich(sk, "distancecull") && std::sscanf(sw.c_str(), "%f", &wert) == 1) { distanceCull = wert; }
                }
            }
            gpu::glNebelLinear(rangedFog, n.tiefe, distanceCull, glLinear);
            break;
        }
    }
    kartegpu::nebelSetzen(gpu, ebenen, global, vorn, drawfog, glDichte, glLinear);
}

namespace {

// --- TEMPO (12.11.2026): die Lichtauswahl eines Blicks merken --------------------------------
//
// Die Auswahl (Schritt 1 und 2: welche Lichter im Bild liegen, ihr Rang, ihre Kacheln) haengt nur an der Kamera (Matrix,
// Auge, Bildgroesse) und an der Lichterliste (g_welt.nummer). Die Lichtliste fuer die Grafikkarte (Schritt 5 und 6) haengt
// dazu am Stand der Schattenwuerfel und Sonnenkarten genau dieser Lichter. Bisher rechnete jedes Bild beides neu - bei
// stehender Kamera rund die Haelfte des Hauptfadens, mit Spiegel oder Himmelsportal den Hauptblick dazu dreimal je Bild.
// Jetzt je Blick gemerkt (vier Plaetze, der am laengsten ungenutzte weicht) und nur neu gerechnet, wenn sich einer der
// Eingaenge aendert. Verglichen wird Wert fuer Wert; was die Grafikkarte bekommt, ist dasselbe (Gegenprobe:
// echtLichtMerkProbe rechnet bei jedem Treffer neu und vergleicht).
struct Wahl {
    std::size_t i = 0;
    float wert = 0;
    float faktor = 1;   // Himmelssonnen: Energie der weggelassenen
    int platz = -1;     // Sonne: Schicht bzw. -3 Kaskaden
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
};
bool gleicheWahl(const Wahl& a, const Wahl& b) {
    return a.i == b.i && std::memcmp(&a.wert, &b.wert, sizeof(float)) == 0 && std::memcmp(&a.faktor, &b.faktor, sizeof(float)) == 0 && a.platz == b.platz &&
           a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1;
}
// Was Schritt 5 vom Wuerfel eines Lichts liest (20 Byte ohne Luecken: mit memcmp vergleichbar)
struct WuerfelBild {
    int da = 0;   // 0 kein Wuerfel (Sonne), 1 wartet, 2 fertig
    int groesse = 0;
    int seite = -1;
    int wuerfel = -1;
    float weite = 0;
};
struct BlickMerk {
    bool belegt = false;
    std::size_t zuletzt = 0;   // g_bild des letzten Gebrauchs
    // Eingaenge der Auswahl
    float vp[16] = {};
    float auge[3] = {};
    int breite = 0;
    int hoehe = 0;
    std::size_t weltNummer = 0;
    std::vector<Wahl> wahl;   // die Lichter im Bild nach dem Rang
    std::vector<Wahl> sw;     // die Sonnen
    // Eingaenge der Lichtliste: der Stand der Wuerfel (je Eintrag von wahl) und der Sonnenkarten (je Eintrag von sw)
    bool listeDa = false;
    std::uint32_t listenArt = 0;   // was die Liste ausser Wuerfeln und Sonnenkarten bestimmt (siehe echtLichtBildVorbereiten)
    std::vector<WuerfelBild> wuerfel;
    std::vector<std::uint8_t> karten;
    // die Lichtliste, wie lichtSetzen sie bekommt
    std::vector<kartegpu::LichtGpu> gpu;
    std::vector<float> ecken;
    std::vector<std::uint32_t> kacheln;
    std::vector<std::uint32_t> zbins;
    int sonnenZahl = 0;
    int worte = 1;
    std::size_t fehlend = 0;
    std::size_t ohneSchatten = 0;
};
std::array<BlickMerk, 4> g_blicke;
EchtLichtMerkStand g_merkStand;
bool g_merkProbe = false;
bool g_merkProbeGelesen = false;

// gpuLicht je Licht einmal je Lichterliste: die Werte haengen nur am Licht. Die Ecken eines Flaechenlichts liegen in
// g_lichtFestEcken; ihr Platz in der Eckenliste des Bilds (flaeche[2]) kommt beim Gebrauch dazu, wie gpuLicht ihn setzt.
struct LichtFest {
    kartegpu::LichtGpu g{};
    std::uint32_t eckenAb = 0;
    std::uint32_t eckenZahl = 0;
    bool da = false;
};
std::vector<LichtFest> g_lichtFest;
std::vector<float> g_lichtFestEcken;
std::size_t g_lichtFestNummer = static_cast<std::size_t>(-1);

kartegpu::LichtGpu gpuLichtGemerkt(const karte::EchtLichtWelt& w, std::size_t i, std::vector<float>& ecken) {
    if (g_lichtFestNummer != g_welt.nummer || g_lichtFest.size() != w.lichter.size()) {
        g_lichtFestNummer = g_welt.nummer;
        g_lichtFest.assign(w.lichter.size(), LichtFest{});
        g_lichtFestEcken.clear();
    }
    LichtFest& f = g_lichtFest[i];
    if (!f.da) {
        const std::size_t ab = g_lichtFestEcken.size();
        f.g = gpuLicht(w.lichter[i], g_lichtFestEcken);
        f.eckenAb = static_cast<std::uint32_t>(ab);
        f.eckenZahl = static_cast<std::uint32_t>(g_lichtFestEcken.size() - ab);
        f.da = true;
    }
    kartegpu::LichtGpu g = f.g;
    if (f.eckenZahl > 0U) {
        g.flaeche[2] = static_cast<float>(ecken.size() / 3);
        const auto von = g_lichtFestEcken.begin() + static_cast<std::ptrdiff_t>(f.eckenAb);
        ecken.insert(ecken.end(), von, von + static_cast<std::ptrdiff_t>(f.eckenZahl));
    }
    return g;
}

// Schritt 1 und 2: die Lichter im Bild nach dem Rang (wahl) und die Sonnen (sw)
void auswahlRechnen(const karte::EchtLichtWelt& w, const Vektor3f& auge, const float* vp, int breite, int hoehe, int kachelnX, int kachelnY,
                    std::vector<Wahl>& wahl, std::vector<Wahl>& sw) {
    // Zwischenspeicher ueber die Bilder: keine Speicheranforderung je Bild
    static std::vector<Wahl> roh;
    static std::vector<float> schluessel;
    static std::vector<std::uint32_t> reihe;
    static std::vector<std::uint64_t> arbeit;
    static KachelEbenen ebenen;
    static std::vector<std::size_t> sonnen;
    roh.clear();
    sonnen.clear();
    wahl.clear();
    sw.clear();
    // 1. Sichtbarkeit (Huelle im Bild) und Rang nach dem Beitrag am Auge
    kachelEbenenSetzen(vp, breite, hoehe, kachelnX, kachelnY, ebenen);
    for (std::size_t i = 0; i < w.lichter.size(); ++i) {
        const EchtLicht& l = w.lichter[i];
        if (l.art == EchtLicht::Art::Sonne) {
            sonnen.push_back(i);
            continue;
        }
        Wahl x;
        x.i = i;
        if (!kugelImBild(vp, breite, hoehe, l.ursprung, std::min(l.huelle, 65536.0F), kachelnX, kachelnY, x.x0, x.y0, x.x1, x.y1) ||
            !kugelKacheln(vp, ebenen, l.ursprung, std::min(l.huelle, 65536.0F), x.x0, x.y0, x.x1, x.y1)) {
            continue;
        }
        const Vektor3f d = l.ursprung - auge;
        const float ab = std::max(16.0F, std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
        x.wert = l.linear ? std::max(0.0F, l.photonen * karte::kEchtLinearSkala - ab * l.fade) : l.photonen / (ab * ab);
        roh.push_back(x);
    }
    // Die Reihenfolge von std::stable_sort mit a.wert > b.wert (bhed/stabilsort.h), ohne die Eintraege n log n mal zu bewegen
    schluessel.resize(roh.size());
    for (std::size_t k = 0; k < roh.size(); ++k) { schluessel[k] = roh[k].wert; }
    if (stabileReihenfolge(schluessel.data(), roh.size(), true, reihe, arbeit)) {
        wahl.resize(roh.size());
        for (std::size_t k = 0; k < roh.size(); ++k) { wahl[k] = roh[reihe[k]]; }
    } else {   // ein NaN als Wert: wie bisher
        wahl = roh;
        std::stable_sort(wahl.begin(), wahl.end(), [](const Wahl& a, const Wahl& b) { return a.wert > b.wert; });
    }
    // 2. Sonnen: die staerkste ohne q3map_skyLight bekommt die Kaskaden, die anderen
    // je eine Karte (zu viele: gleichmaessig ausgewaehlt, Energie erhalten)
    {
        std::size_t haupt = static_cast<std::size_t>(-1);
        for (const std::size_t i : sonnen) {
            if (!w.lichter[i].himmel && (haupt == static_cast<std::size_t>(-1) || w.lichter[i].photonen > w.lichter[haupt].photonen)) { haupt = i; }
        }
        std::vector<std::size_t> andere;
        std::vector<std::size_t> proben;   // Stufe 9d: die anderen Proben der Hauptsonne (q3map_sunExt, _samples)
        for (const std::size_t i : sonnen) {
            if (i == haupt) { continue; }
            if (haupt != static_cast<std::size_t>(-1) && w.lichter[i].sonnenGruppe != 0 && w.lichter[i].sonnenGruppe == w.lichter[haupt].sonnenGruppe) {
                proben.push_back(i);
            } else {
                andere.push_back(i);
            }
        }
        if (haupt != static_cast<std::size_t>(-1)) {
            Wahl x;
            x.i = haupt;
            x.platz = -3;
            x.x1 = kachelnX - 1;
            x.y1 = kachelnY - 1;
            sw.push_back(x);
            // die Proben teilen die Kaskaden der Hauptsonne (Schatten aus ihrer Richtung, Licht aus der eigenen) -
            // eine eigene Karte ueber die ganze Karte waere grob und liesse Licht durch
            for (const std::size_t i : proben) {
                Wahl y = x;
                y.i = i;
                y.platz = -4;
                sw.push_back(y);
            }
        }
        const std::size_t n = andere.size();
        const std::size_t m = std::min<std::size_t>(n, kartegpu::kHimmelSonnenMax);
        double alle = 0;
        double gewaehlt = 0;
        for (const std::size_t i : andere) { alle += w.lichter[i].photonen; }
        std::vector<std::size_t> auswahl;
        for (std::size_t j = 0; j < m; ++j) {
            auswahl.push_back(andere[j * n / m]);
            gewaehlt += w.lichter[auswahl.back()].photonen;
        }
        for (std::size_t j = 0; j < auswahl.size(); ++j) {
            Wahl x;
            x.i = auswahl[j];
            x.platz = static_cast<int>(j);
            x.faktor = gewaehlt > 0 ? static_cast<float>(alle / gewaehlt) : 1.0F;
            x.x1 = kachelnX - 1;
            x.y1 = kachelnY - 1;
            sw.push_back(x);
        }
    }
}

// Schritt 5 und 6: die Lichtliste des Blicks fuer lichtSetzen (m.gpu, m.ecken, m.zbins, m.kacheln)
// listenArt: siehe echtLichtBildVorbereiten (0 Schattenkarten, 1 DXR-Schattenstrahlen; wer die Liste nach einer weiteren
// Groesse baut, liest sie hier)
void listeRechnen(const karte::EchtLichtWelt& w, const float* vp, int kachelnX, int kachelnY, std::uint32_t listenArt, BlickMerk& m) {
    const bool strahlen = (listenArt & 1U) != 0U;   // DXR: dieses Bild rechnet seine Schatten mit Strahlen
    const bool veraltet = (listenArt & 2U) != 0U;   // ECHTZIEHEN: veraltete Wuerfel zeigen (echtLichtVeraltetZeigen)
    struct Tief {
        const Wahl* x = nullptr;
        float tiefe = 0;
    };
    static std::vector<const Wahl*> liste;
    static std::vector<Tief> tiefRoh;
    static std::vector<Tief> tief;
    static std::vector<float> schluessel;
    static std::vector<std::uint32_t> reihe;
    static std::vector<std::uint64_t> arbeit;
    const std::vector<Wahl>& wahl = m.wahl;
    const std::vector<Wahl>& sw = m.sw;
    // 5. Lichtliste: die Sonnen vorn, dann die Lichter nach der Tiefe ihres Mittelpunkts; wer auf seinen Wuerfel wartet,
    // fehlt in diesem Bild (sonst leuchtete es kurz durch die Waende), wer keinen Platz hat, kommt ohne Schatten
    std::vector<kartegpu::LichtGpu>& gpu = m.gpu;
    std::vector<float>& ecken = m.ecken;
    gpu.clear();
    ecken.clear();
    liste.clear();
    gpu.reserve(sw.size() + wahl.size());
    for (const Wahl& x : sw) {
        kartegpu::LichtGpu g = gpuLichtGemerkt(w, x.i, ecken);
        g.pos[3] *= x.faktor;
        const bool karte = x.platz <= -3 ? g_kaskade[0].gueltig : g_himmelKarten[static_cast<std::size_t>(x.platz)].gueltig;
        if (!karte && !strahlen) { continue; }   // die Karte kommt in einem der naechsten Bilder (DXR: braucht keine)
        g.mehr[0] = static_cast<float>(std::max(x.platz, -3));
        gpu.push_back(g);
        liste.push_back(&x);
    }
    const int sonnenZahl = static_cast<int>(gpu.size());
    // Tiefe = w der Kamera (wie SV_Position.w im Shader); eine Huelle reicht |w-Zeile| * r weit
    const float wZeile = std::sqrt(vp[3] * vp[3] + vp[7] * vp[7] + vp[11] * vp[11]);
    tiefRoh.clear();
    m.fehlend = 0;
    m.ohneSchatten = 0;
    for (const Wahl& x : wahl) {
        const Wuerfel* z = g_lichtWuerfel[x.i];
        if (z != nullptr && z->platz.gueltig() && !z->fertig && !(veraltet && z->inhalt)) {
            ++m.fehlend;
            continue;
        }
        const Vektor3f& o = w.lichter[x.i].ursprung;
        tiefRoh.push_back({&x, vp[3] * o[0] + vp[7] * o[1] + vp[11] * o[2] + vp[15]});
    }
    // Die Reihenfolge von std::stable_sort mit a.tiefe < b.tiefe (bhed/stabilsort.h)
    schluessel.resize(tiefRoh.size());
    for (std::size_t k = 0; k < tiefRoh.size(); ++k) { schluessel[k] = tiefRoh[k].tiefe; }
    if (stabileReihenfolge(schluessel.data(), tiefRoh.size(), false, reihe, arbeit)) {
        tief.resize(tiefRoh.size());
        for (std::size_t k = 0; k < tiefRoh.size(); ++k) { tief[k] = tiefRoh[reihe[k]]; }
    } else {   // ein NaN als Tiefe: wie bisher
        tief = tiefRoh;
        std::stable_sort(tief.begin(), tief.end(), [](const Tief& a, const Tief& b) { return a.tiefe < b.tiefe; });
    }
    std::vector<std::uint32_t>& zbins = m.zbins;
    zbins.assign(static_cast<std::size_t>(kartegpu::kZbins) * 2U, 0U);
    std::array<bool, static_cast<std::size_t>(kartegpu::kZbins)> zbinBelegt{};
    for (const Tief& t : tief) {
        const EchtLicht& l = w.lichter[t.x->i];
        kartegpu::LichtGpu g = gpuLichtGemerkt(w, t.x->i, ecken);
        const Wuerfel* z = g_lichtWuerfel[t.x->i];
        if (z != nullptr && z->platz.gueltig()) {
            // die Ecke des Wuerfels in seiner Seite (Vielfache von 64): je Zeile 512 / Groesse Wuerfel zu sechs Seiten
            const AtlasPlatz& p = z->platz;
            const int jeZeile = 512 / p.groesse;
            const int ex = (p.wuerfel % jeZeile) * 6 * p.groesse;
            const int ey = (p.wuerfel / jeZeile) * p.groesse;
            g.mehr[0] = static_cast<float>((p.seite * 64 + ex / 64) * 64 + ey / 64);
            g.mehr[1] = z->weite;
            g.zusatz[3] = static_cast<float>(p.groesse);
        } else if (!strahlen) {   // DXR: jeder Schatten kommt vom Strahl
            ++m.ohneSchatten;
        }
        const auto j = static_cast<std::uint32_t>(gpu.size());
        gpu.push_back(g);
        liste.push_back(t.x);
        // die Tiefenstufen, die die Huelle trifft (eine Stufe Rand je Seite gegen Rundung)
        const float r = wuerfelWeite(l) * wZeile;
        const int b0 = std::max(0, kartegpu::zbinFuer(t.tiefe - r) - 1);
        const int b1 = std::min(kartegpu::kZbins - 1, kartegpu::zbinFuer(t.tiefe + r) + 1);
        for (int b = b0; b <= b1; ++b) {
            const auto bb = static_cast<std::size_t>(b);
            if (!zbinBelegt[bb]) {
                zbinBelegt[bb] = true;
                zbins[bb * 2] = j;
            }
            zbins[bb * 2 + 1] = j + 1;
        }
    }
    // 6. Kachelmasken (die Sonnen gelten ueberall und stehen nicht darin)
    const int worte = std::max(1, static_cast<int>((gpu.size() + 31) / 32));
    std::vector<std::uint32_t>& kacheln = m.kacheln;
    kacheln.assign(static_cast<std::size_t>(kachelnX) * static_cast<std::size_t>(kachelnY) * static_cast<std::size_t>(worte), 0U);
    for (std::size_t j = static_cast<std::size_t>(sonnenZahl); j < liste.size(); ++j) {
        const Wahl& x = *liste[j];
        const std::uint32_t bit = 1U << (j % 32U);
        const std::size_t wort = j / 32U;
        if (x.x0 > x.x1) { continue; }
        // dieselben Plaetze wie (ky * kachelnX + kx) * worte + wort, mit einem laufenden Platz je Zeile
        const auto schritt = static_cast<std::size_t>(worte);
        const std::size_t breit = static_cast<std::size_t>(x.x1 - x.x0) + 1U;
        std::uint32_t* const feld = kacheln.data();
        for (int ky = x.y0; ky <= x.y1; ++ky) {
            std::size_t platz = (static_cast<std::size_t>(ky) * static_cast<std::size_t>(kachelnX) + static_cast<std::size_t>(x.x0)) * schritt + wort;
            for (std::size_t n = 0; n < breit; ++n, platz += schritt) { feld[platz] |= bit; }
        }
    }
    m.sonnenZahl = sonnenZahl;
    m.worte = worte;
}

// Gegenprobe (echtLichtMerkProbe): zwei Lichtlisten gleich, Wert fuer Wert?
bool gleicheListe(const BlickMerk& a, const BlickMerk& b) {
    const auto gleich = [](const void* x, const void* y, std::size_t bytes) { return bytes == 0 || std::memcmp(x, y, bytes) == 0; };
    return a.sonnenZahl == b.sonnenZahl && a.worte == b.worte && a.fehlend == b.fehlend && a.ohneSchatten == b.ohneSchatten && a.gpu.size() == b.gpu.size() &&
           a.ecken.size() == b.ecken.size() && a.kacheln.size() == b.kacheln.size() && a.zbins.size() == b.zbins.size() &&
           gleich(a.gpu.data(), b.gpu.data(), a.gpu.size() * sizeof(kartegpu::LichtGpu)) && gleich(a.ecken.data(), b.ecken.data(), a.ecken.size() * sizeof(float)) &&
           gleich(a.kacheln.data(), b.kacheln.data(), a.kacheln.size() * sizeof(std::uint32_t)) &&
           gleich(a.zbins.data(), b.zbins.data(), a.zbins.size() * sizeof(std::uint32_t));
}

}  // namespace

void echtLichtNeuAnfang() { g_neuAnfang = true; }
void echtLichtBudgetRegel(int regel) { g_budgetRegel = regel; }
void echtLichtSummen(bool an) { g_summen = an; }
void echtLichtZiehenWieVorher(bool an) { g_ziehenWieVorher = an; }
void echtLichtSchattenMitlaufen(bool an) { g_mitlaufen = an; }
bool echtLichtZiehenLaeuft() { return ed().karte.undo.befehlOffen() && !g_ziehenWieVorher; }
std::size_t echtLichtProbeAbweichungen(std::size_t* proben) {
    if (proben != nullptr) { *proben = g_proben; }
    return g_probeAbweichungen;
}
void echtLichtVeraltetZeigen(bool an) { g_veraltetZeigen = an; }

EchtLichtMerkStand echtLichtMerkStand() { return g_merkStand; }
void echtLichtMerkProbe(bool an) {
    g_merkProbe = an;
    g_merkProbeGelesen = true;
}

namespace {

// ECHTZIEHEN Schritt 2: die Schattengeometrie des Ziehens - beim Beginn die Karte ohne das Gezogene (dieselben Eimer wie sonst; die
// Wuerfel um die Stelle des Gezogenen vor dem Ziehen gelten danach nicht mehr), je neuem Stand das Gezogene; ungueltig werden die
// Wuerfel, deren Huelle seine alte oder neue Lage trifft. Sie zeigen bis zum neuen Wuerfel ihren alten Schatten.
void ziehSchattenPflegen(std::size_t geoStand, bool patches) {
    Editor& e = ed();
    ZiehSchatten& z = g_zieh;
    std::vector<std::array<float, 6>> geaendert;
    const auto t0 = std::chrono::steady_clock::now();
    if (!z.aktiv) {
        z.aktiv = true;
        z.statisch = std::make_unique<SchattenGeo>();
        schattenGeoBauen(*z.statisch, geoStand, patches, false, SchattenWas::OhneAuswahl);
        // die Eimer der ganzen Karte vor dem Ziehen, die ohne das Gezogene anders sind: dort lag es
        for (const auto& [k, x] : g_schatten.inhalt) {
            const auto it = z.statisch->inhalt.find(k);
            if (it == z.statisch->inhalt.end() || it->second.summe != x.summe) {
                geaendert.push_back({x.mn[0], x.mn[1], x.mn[2], x.mx[0], x.mx[1], x.mx[2]});
            }
        }
    }
    if (z.stand != geoStand) {
        z.stand = geoStand;
        if (!z.dynamisch) { z.dynamisch = std::make_unique<SchattenGeo>(); }
        schattenGeoBauen(*z.dynamisch, geoStand, patches, false, SchattenWas::NurAuswahl);
        if (z.grenzenDa) { geaendert.push_back(z.grenzen); }
        z.grenzenDa = false;
        for (const kartegpu::SchattenTeil& t : z.dynamisch->teile) {
            for (int i = 0; i < 3; ++i) {
                const auto a = static_cast<std::size_t>(i);
                z.grenzen[a] = z.grenzenDa ? std::min(z.grenzen[a], t.mn[i]) : t.mn[i];
                z.grenzen[a + 3] = z.grenzenDa ? std::max(z.grenzen[a + 3], t.mx[i]) : t.mx[i];
            }
            z.grenzenDa = true;
        }
        if (z.grenzenDa) { geaendert.push_back(z.grenzen); }
        z.teile = z.statisch->teile;
        z.teile.insert(z.teile.end(), z.dynamisch->teile.begin(), z.dynamisch->teile.end());
        ++e.echtLicht.ziehBauten;
    }
    for (auto& [k, x] : g_wuerfel) {
        if (!x.fertig) { continue; }
        for (const std::array<float, 6>& b : geaendert) {
            float d2 = 0;
            for (std::size_t i = 0; i < 3; ++i) {
                const float v = x.pos[i] < b[i] ? b[i] - x.pos[i] : x.pos[i] > b[i + 3] ? x.pos[i] - b[i + 3] : 0.0F;
                d2 += v * v;
            }
            if (d2 <= x.weite * x.weite) {
                x.fertig = false;
                g_zaehlen = true;
                ++e.echtLicht.wuerfelUngueltig;
                break;
            }
        }
    }
    e.echtLicht.ziehMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

}  // namespace

void echtLichtBildVorbereiten(const Vektor3f& auge, const float* vp, int breite, int hoehe, std::size_t geoStand) {
    Editor& e = ed();
    const auto t0 = std::chrono::steady_clock::now();
    ++g_bild;
    if (!g_merkProbeGelesen) {   // BHED_ECHTLICHT_MERKPROBE=1: jeden Treffer neu rechnen und vergleichen (Selbsttest)
        g_merkProbeGelesen = true;
        const char* p = std::getenv("BHED_ECHTLICHT_MERKPROBE");
        g_merkProbe = p != nullptr && p[0] == '1';
    }
    const bool ziehen = e.karte.undo.befehlOffen() && !g_ziehenWieVorher;   // ECHTZIEHEN: ein Ziehen laeuft (Variante 2)
    weltAktualisieren(geoStand, ziehen);
    const auto tWelt = std::chrono::steady_clock::now();
    bool geoNeu = false;
    static std::size_t schattenNeuGeladen = 0;   // Stufe 9d: nach Flush & Reload Shaders auch die Schattengeometrie (Shader-Regeln)
    const bool patches = patchSchattenAn();   // rc609 L: die Einstellung der Karte
    // DXR (rc612): die Schattenart - Schattenstrahlen, wenn gewaehlt und moeglich (Direct3D 12 mit DXR 1.1), sonst Schattenkarten
    const bool strahlenWahl = strahlenGewaehlt() && kartegpu::dxr::moeglich();
    if (!strahlenGewaehlt() && g_schatten.strahlen) { kartegpu::dxr::loesen(); }   // abgewaehlt: die Strukturen gehen zurueck
    // ECHTZIEHEN Schritt 2: das Ziehen ist vorbei - was mit der Geometrie des Ziehens gerechnet wurde, rechnet neu
    const bool mitlaufen = ziehen && g_mitlaufen && !strahlenWahl && !g_schatten.strahlen && g_schatten.geoStand != static_cast<std::size_t>(-1) &&
                           (g_zieh.aktiv || auswahlWirftSchatten());
    if (g_zieh.aktiv && !mitlaufen) {
        for (auto& [k, x] : g_wuerfel) {
            if (!x.imZiehen) { continue; }
            x.imZiehen = false;
            x.fertig = false;
            g_zaehlen = true;
        }
        g_zieh.aktiv = false;
        g_zieh.statisch.reset();
        g_zieh.dynamisch.reset();
        g_zieh.teile.clear();
        g_zieh.stand = static_cast<std::size_t>(-1);
        g_zieh.grenzenDa = false;
    }
    // ECHTZIEHEN: waehrend eines Ziehens nicht wegen der Geometrie (einmal danach); alles andere wie bisher
    const bool geoAnders = g_schatten.geoStand != geoStand && !(ziehen && g_schatten.geoStand != static_cast<std::size_t>(-1));
    if (geoAnders || g_schatten.patches != patches || g_schatten.geraet != kartegpu::geraetStand() ||
        schattenNeuGeladen != e.neuGeladen || g_schatten.strahlenWahl != strahlenWahl || (g_schatten.strahlen && !kartegpu::dxr::szeneSteht()) ||
        schattenBildDa()) {
        schattenNeuGeladen = e.neuGeladen;
        geoNeu = true;
        const auto tBau = std::chrono::steady_clock::now();
        schattenGeoBauen(g_schatten, geoStand, patches, strahlenWahl);
        ++e.echtLicht.geoBauten;   // ECHTZIEHEN
        e.echtLicht.geoBauMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tBau).count();
        wuerfelPruefen();
        for (SonnenKarte& k : g_kaskade) { k.gueltig = false; }
        for (SonnenKarte& k : g_himmelKarten) { k.gueltig = false; }
    }
    const karte::EchtLichtWelt& w = g_welt.welt;
    const bool strahlen = g_schatten.strahlen;   // DXR: dieses Bild rechnet seine Schatten mit Strahlen
    kartegpu::dxr::bildSetzen(strahlen);
    e.echtLicht.strahlenAktiv = kartegpu::dxr::aktiv();
    if (strahlen) {
        wuerfelAus(w);
    } else {
        wuerfelVerteilen(w);
    }
    if (mitlaufen) { ziehSchattenPflegen(geoStand, patches); }   // ECHTZIEHEN Schritt 2
    e.echtLicht.lichter = w.lichter.size();
    const auto tGeo = std::chrono::steady_clock::now();
    const int kachelnX = std::max(1, (breite + kartegpu::kKachel - 1) / kartegpu::kKachel);
    const int kachelnY = std::max(1, (hoehe + kartegpu::kKachel - 1) / kartegpu::kKachel);
    // 1. und 2. Die Auswahl dieses Blicks: gemerkt oder neu (auswahlRechnen)
    const float augeJetzt[3] = {auge[0], auge[1], auge[2]};
    BlickMerk* m = nullptr;
    BlickMerk* frei = nullptr;
    for (BlickMerk& b : g_blicke) {
        if (b.belegt && b.weltNummer == g_welt.nummer && b.breite == breite && b.hoehe == hoehe && std::memcmp(b.vp, vp, sizeof(b.vp)) == 0 &&
            std::memcmp(b.auge, augeJetzt, sizeof(b.auge)) == 0) {
            m = &b;
            break;
        }
        if (frei == nullptr || (frei->belegt && (!b.belegt || b.zuletzt < frei->zuletzt))) { frei = &b; }
    }
    if (m != nullptr) {
        ++g_merkStand.auswahlGemerkt;
        if (g_merkProbe) {
            std::vector<Wahl> wahlNeu;
            std::vector<Wahl> swNeu;
            auswahlRechnen(w, auge, vp, breite, hoehe, kachelnX, kachelnY, wahlNeu, swNeu);
            bool gleich = wahlNeu.size() == m->wahl.size() && swNeu.size() == m->sw.size();
            for (std::size_t k = 0; gleich && k < wahlNeu.size(); ++k) { gleich = gleicheWahl(wahlNeu[k], m->wahl[k]); }
            for (std::size_t k = 0; gleich && k < swNeu.size(); ++k) { gleich = gleicheWahl(swNeu[k], m->sw[k]); }
            g_merkStand.abweichungen += gleich ? 0U : 1U;
        }
    } else {
        m = frei;
        m->belegt = true;
        std::memcpy(m->vp, vp, sizeof(m->vp));
        std::memcpy(m->auge, augeJetzt, sizeof(m->auge));
        m->breite = breite;
        m->hoehe = hoehe;
        m->weltNummer = g_welt.nummer;
        m->listeDa = false;
        auswahlRechnen(w, auge, vp, breite, hoehe, kachelnX, kachelnY, m->wahl, m->sw);
        ++g_merkStand.auswahlNeu;
    }
    m->zuletzt = g_bild;
    const std::vector<Wahl>& wahl = m->wahl;
    const std::vector<Wahl>& sw = m->sw;
    // --- Haken "nach der Lichtauswahl": ab hier stehen wahl (Lichter im Bild nach dem Rang) und sw (Sonnen) dieses Blicks
    // fest, gemerkt oder neu gerechnet - wie vorher nach Schritt 2. Was die Lichtliste (Schritt 5 und 6) ausser dem Stand
    // der Wuerfel und Sonnenkarten bestimmt, gehoert in listenArt: der Wert ist Teil des Schluessels der gemerkten Liste
    // und geht an listeRechnen (z. B. eine andere Schattenart: 1 statt 0 - sonst bliebe bei stehender Kamera die alte Liste).
    const std::uint32_t listenArt = (strahlen ? 1U : 0U) | (g_veraltetZeigen ? 2U : 0U);   // DXR: Schattenstrahlen; ECHTZIEHEN (listeRechnen)
    const auto tAuswahl = std::chrono::steady_clock::now();
    // 3. Sonnenkarten: hoechstens eine Kaskade und zwei Himmelskarten je Bild neu. ECHTZIEHEN: gueltig fuer den Stand der
    // Schattengeometrie (ausserhalb eines Ziehens der Stand der Karte, waehrend eines Ziehens der davor)
    const std::size_t schattenStand = g_schatten.geoStand;
    const Vektor3f wm = g_welt.grenzen.origin;
    const Vektor3f we = g_welt.grenzen.extents;
    const float radius = std::sqrt(we[0] * we[0] + we[1] * we[1] + we[2] * we[2]) + 64.0F;
    int sonnenBudget = strahlen ? 0 : 1;   // DXR: keine Sonnenkarten
    int himmelBudget = strahlen ? 0 : 2;
    bool hauptDa = false;
    for (const Wahl& x : sw) {
        const EchtLicht& l = w.lichter[x.i];
        const float r[3] = {l.sonnenRichtung[0], l.sonnenRichtung[1], l.sonnenRichtung[2]};
        if (x.platz == -3) {
            hauptDa = true;
            SonnenKarte& k0 = g_kaskade[0];
            if ((!k0.gueltig || k0.geoStand != schattenStand || !gleicherOrt(k0.richtung, l.sonnenRichtung)) && sonnenBudget > 0) {
                const float mi[3] = {wm[0], wm[1], wm[2]};
                k0.gueltig = kartegpu::sonnenKaskade(0, r, mi, radius, radius + 64.0F, g_schatten.teile);
                k0.richtung = l.sonnenRichtung;
                k0.geoStand = schattenStand;
                g_kaskade[1].gueltig = false;
                --sonnenBudget;
            }
            SonnenKarte& k1 = g_kaskade[1];
            const Vektor3f dk = auge - k1.mitte;
            const bool weg = std::sqrt(dk[0] * dk[0] + dk[1] * dk[1] + dk[2] * dk[2]) > 256.0F;
            if (k0.gueltig && (!k1.gueltig || k1.geoStand != schattenStand || !gleicherOrt(k1.richtung, l.sonnenRichtung) || weg) && sonnenBudget > 0) {
                const float mi[3] = {auge[0], auge[1], auge[2]};
                const Vektor3f dz = auge - wm;
                const float tiefe = radius + std::sqrt(dz[0] * dz[0] + dz[1] * dz[1] + dz[2] * dz[2]) + 64.0F;
                k1.gueltig = kartegpu::sonnenKaskade(1, r, mi, 1536.0F, tiefe, g_schatten.teile);
                k1.richtung = l.sonnenRichtung;
                k1.mitte = auge;
                k1.geoStand = schattenStand;
                --sonnenBudget;
            }
        } else if (x.platz >= 0) {
            SonnenKarte& k = g_himmelKarten[static_cast<std::size_t>(x.platz)];
            if ((!k.gueltig || k.geoStand != schattenStand || !gleicherOrt(k.richtung, l.sonnenRichtung)) && himmelBudget > 0) {
                const float mi[3] = {wm[0], wm[1], wm[2]};
                k.gueltig = kartegpu::himmelsSonne(x.platz, r, mi, radius, radius + 64.0F, g_schatten.teile);
                k.richtung = l.sonnenRichtung;
                k.geoStand = schattenStand;
                --himmelBudget;
            }
        }
    }
    if (!hauptDa) { kartegpu::sonnenSchattenAus(); }
    const auto tSonnen = std::chrono::steady_clock::now();
    // 4. Schattenwuerfel: erst die der Lichter im Bild (nach Rang), dann die uebrigen - bis das Zeitbudget des Bilds
    // erschoepft ist (das erste Bild, wenn die Ansicht neu anfaengt, wartet laenger)
    {
        const auto jetzt = std::chrono::steady_clock::now();
        // ECHTRUCKLER: nach Ereignissen, nicht nach dem Abstand zum letzten Aufruf (ein langes Bild derselben Ansicht bekommt kBildMs)
        const int grund = g_neuAnfang ? 1 : g_ladeStand != e.ladeZaehler ? 2 : alleWuerfelUngueltig() ? 3 : 0;
        bool neuAnfang = grund != 0;
        g_neuAnfang = false;
        g_ladeStand = e.ladeZaehler;
        // ECHTZIEHEN, Selbsttest (Vergleich): die Regel bis ECHTRUCKLER (45958daa9) - mehr als 0,25 s seit dem letzten Aufruf
        static std::chrono::steady_clock::time_point uhrLetzter{};
        if (g_budgetRegel == 1) { neuAnfang = std::chrono::duration<double>(jetzt - uhrLetzter).count() > 0.25; }
        uhrLetzter = jetzt;
        e.echtLicht.teile.grund = !neuAnfang ? 0 : grund != 0 ? grund : 4;   // 4: nur nach der Uhr
        const double budgetMs = neuAnfang ? kErstesBildMs : kBildMs;
        bool weiter = true;
        const auto rechnen = [&](Wuerfel* z) {
            if (!weiter || z == nullptr || z->fertig || !z->platz.gueltig()) { return; }
            if (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - jetzt).count() > budgetMs) {
                weiter = false;
                return;
            }
            Wuerfel& x = *z;
            const float pos[3] = {x.pos[0], x.pos[1], x.pos[2]};
            x.fertig = true;
            x.inhalt = true;
            x.imZiehen = g_zieh.aktiv;
            if (!kartegpu::schattenWuerfel(x.platz.seite, x.platz.wuerfel, x.platz.groesse, pos, x.weite, g_zieh.aktiv ? g_zieh.teile : g_schatten.teile)) {
                g_atlas.freigeben(x.platz);   // geht nicht: ohne Schatten statt jedes Bild wieder
                x.platz = AtlasPlatz{};
                x.inhalt = false;
                ++g_ohnePlatz;
            }
            ++e.echtLicht.schattenNeu;
            g_zaehlen = true;
        };
        const std::size_t neuVorher = e.echtLicht.schattenNeu;
        for (const Wahl& x : wahl) { rechnen(g_lichtWuerfel[x.i]); }
        for (Wuerfel* z : g_lichtWuerfel) { rechnen(z); }
        // ECHTRUCKLER: Budget und Verbrauch dieses Aufrufs (Selbsttest)
        e.echtLicht.wuerfelBudgetMs = budgetMs;
        e.echtLicht.wuerfelMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - jetzt).count();
        e.echtLicht.wuerfelImAufruf = e.echtLicht.schattenNeu - neuVorher;
        ++e.echtLicht.wuerfelAufrufe;
        e.echtLicht.wuerfelGross += budgetMs > kBildMs ? 1U : 0U;
    }
    if (g_zaehlen) {
        g_zaehlen = false;
        std::size_t ausstehend = 0;
        std::size_t mitPlatz = 0;
        for (const auto& [k, x] : g_wuerfel) {
            mitPlatz += x.platz.gueltig() ? 1U : 0U;
            ausstehend += x.platz.gueltig() && !x.fertig ? 1U : 0U;
        }
        e.echtLicht.wuerfel = mitPlatz;
        e.echtLicht.wuerfelAusstehend = ausstehend;
    }
    e.echtLicht.wuerfelOhnePlatz = g_ohnePlatz;
    e.echtLicht.wuerfelBytes = kartegpu::schattenAtlasBytes();
    // Grenze des Budgets: in die Statuszeile (statt still fehlender Schatten)
    if (g_ohnePlatz > 0) {
        char z[300];
        std::snprintf(z, sizeof(z), trK(Str::KeLichtWuerfelGrenze), static_cast<int>(g_ohnePlatz), static_cast<int>(g_wuerfel.size()),
                      static_cast<int>(g_atlas.budget() / (1024U * 1024U)));
        if (g_meldung != z) {
            g_meldung = z;
            e.statusBefehl = z;
        }
    } else if (!g_meldung.empty()) {
        if (e.statusBefehl == g_meldung) { e.statusBefehl.clear(); }
        g_meldung.clear();
    }
    // 5. und 6. Die Lichtliste: neu nur, wenn sich am Stand der Wuerfel oder der Sonnenkarten dieser Lichter etwas geaendert hat
    {
        static std::vector<WuerfelBild> wuerfelJetzt;
        static std::vector<std::uint8_t> kartenJetzt;
        wuerfelJetzt.resize(wahl.size());
        for (std::size_t k = 0; k < wahl.size(); ++k) {
            const Wuerfel* z = g_lichtWuerfel[wahl[k].i];
            WuerfelBild& b = wuerfelJetzt[k];
            b = WuerfelBild{};
            if (z != nullptr) {
                b.da = (z->fertig || (g_veraltetZeigen && z->inhalt)) ? 2 : 1;   // ECHTZIEHEN: veraltet gezeigt - dieselbe Liste wie fertig
                b.groesse = z->platz.groesse;
                b.seite = z->platz.seite;
                b.wuerfel = z->platz.wuerfel;
                b.weite = z->weite;
            }
        }
        kartenJetzt.resize(sw.size());
        for (std::size_t k = 0; k < sw.size(); ++k) {
            const bool gilt = sw[k].platz <= -3 ? g_kaskade[0].gueltig : g_himmelKarten[static_cast<std::size_t>(sw[k].platz)].gueltig;
            kartenJetzt[k] = static_cast<std::uint8_t>(gilt ? 1 : 0);
        }
        const bool gemerkt = m->listeDa && m->listenArt == listenArt && m->wuerfel.size() == wuerfelJetzt.size() && m->karten == kartenJetzt &&
                             (wuerfelJetzt.empty() || std::memcmp(m->wuerfel.data(), wuerfelJetzt.data(), wuerfelJetzt.size() * sizeof(WuerfelBild)) == 0);
        if (!gemerkt) {
            listeRechnen(w, vp, kachelnX, kachelnY, listenArt, *m);
            m->listenArt = listenArt;
            m->wuerfel = wuerfelJetzt;
            m->karten = kartenJetzt;
            m->listeDa = true;
            ++g_merkStand.listeNeu;
        } else {
            ++g_merkStand.listeGemerkt;
            if (g_merkProbe) {
                BlickMerk probe;
                probe.wahl = m->wahl;
                probe.sw = m->sw;
                listeRechnen(w, vp, kachelnX, kachelnY, listenArt, probe);
                g_merkStand.abweichungen += gleicheListe(probe, *m) ? 0U : 1U;
            }
        }
    }
    e.echtLicht.fehlend = m->fehlend;
    e.echtLicht.ohneSchatten = m->ohneSchatten;
    const float umgebung[3] = {w.umgebung[0], w.umgebung[1], w.umgebung[2]};
    const float minimum[3] = {w.minimum[0], w.minimum[1], w.minimum[2]};
    const float minimumEcken[3] = {w.minimumEcken[0], w.minimumEcken[1], w.minimumEcken[2]};
    kartegpu::lichtSetzen(m->gpu, m->sonnenZahl, m->ecken, m->kacheln, kachelnX, kachelnY, m->worte, m->zbins, umgebung, minimum, minimumEcken);
    nebelBildSetzen(auge, vp, geoStand);   // Stufe 9d
    e.echtLicht.gezeichnet = m->gpu.size();
    const auto tEnde = std::chrono::steady_clock::now();
    e.echtLicht.lichtMs = std::chrono::duration<double, std::milli>(tEnde - t0).count();
    {   // ECHTZIEHEN: die Teile dieses Aufrufs
        const auto ms = [](std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b) {
            return std::chrono::duration<double, std::milli>(b - a).count();
        };
        auto& t = e.echtLicht.teile;
        t.welt = ms(t0, tWelt);
        t.geo = ms(tWelt, tGeo);
        t.auswahl = ms(tGeo, tAuswahl);
        t.sonnen = ms(tAuswahl, tSonnen);
        t.liste = ms(tSonnen, tEnde) - e.echtLicht.wuerfelMs;
        t.geoNeu = geoNeu;
    }
    // ECHTRUCKLER: ein langer Aufruf schreibt auf, wohin seine Zeit ging (wie "D3D12: langes Bild" im Abgeber)
    if (e.echtLicht.lichtMs >= kLangerAufrufMs && diag::detailOn()) {
        const auto ms = [](std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b) {
            return std::chrono::duration<double, std::milli>(b - a).count();
        };
        char z[400];
        std::snprintf(z, sizeof(z),
                      "Echtzeit-Licht: langer Aufruf %.0f ms - Lichter der Karte %.1f ms, Schattengeometrie%s und Wuerfel verteilen %.1f ms, Auswahl %.1f ms, "
                      "Sonnenkarten %.1f ms, Schattenwuerfel %.1f ms (Budget %.0f ms, %zu gerechnet, %zu stehen aus), Lichtliste und Nebel %.1f ms",
                      e.echtLicht.lichtMs, ms(t0, tWelt), geoNeu ? " (neu gebaut)" : "", ms(tWelt, tGeo), ms(tGeo, tAuswahl), ms(tAuswahl, tSonnen),
                      e.echtLicht.wuerfelMs, e.echtLicht.wuerfelBudgetMs, e.echtLicht.wuerfelImAufruf, e.echtLicht.wuerfelAusstehend,
                      ms(tSonnen, tEnde) - e.echtLicht.wuerfelMs);
        diag::detail(z);
    }
}

std::string echtLichtHinweis() {
    const Editor& e = ed();
    char z[256];
    if (e.echtLicht.spielbildGezeigt) {   // rc608 Teil 11
        std::snprintf(z, sizeof(z), trK(Str::KeLichtSpielbild), e.echtLicht.gebackenZeigen ? e.echtLicht.bauSekunden : 0.0);
        return e.echtLicht.gebackenZeigen ? std::string(z) : std::string(trK(Str::KeLichtSpielbildVorlage));
    }
    if (e.echtLicht.gebackenZeigen) {
        std::snprintf(z, sizeof(z), trK(Str::KeLichtGebacken), e.echtLicht.bauSekunden);
        return z;
    }
    std::string s = trK(Str::KeLichtVorschau);
    if (e.echtLicht.strahlenAktiv) { s += std::string(" - ") + trK(Str::KeStrahlenHinweis); }   // DXR: die Schattenart dieses Bilds
    if (e.echtLicht.wuerfelAusstehend > 0) {   // rc610 LICHT1: die Schattenwuerfel werden noch gerechnet
        std::snprintf(z, sizeof(z), trK(Str::KeLichtWuerfelFortschritt), static_cast<int>(e.echtLicht.wuerfel - e.echtLicht.wuerfelAusstehend),
                      static_cast<int>(e.echtLicht.wuerfel));
        s += std::string(" - ") + z;
    }
    if (e.echtLicht.backen && e.echtLicht.bauStand == 2) { s += std::string(" - ") + trK(Str::KeLichtBaeckt); }
    return s;
}

void echtLichtSchritt(std::size_t kartenStand) {
    Editor& e = ed();
    if (kartegpu::dxr::nachziehenFaellig()) { neuZeichnen(); }   // DXR: ein bewegter Teil ruht - ein Bild, das ihn nachzieht
    // fertigen Bau abholen
    const int st = g_backen.stand.load();
    if (st == 3) {
        if (g_backen.faden.joinable()) { g_backen.faden.join(); }
        ergebnisUebernehmen();
        neuZeichnen();   // rc610 R1: das gebackene Bild zeigen
        g_gebackenStand = g_backen.kartenStand;
        e.echtLicht.bauSekunden = g_backen.sekunden;
        e.echtLicht.bauStand = 3;
        {   // Stufe 8d: die Wahl von Auto in der Konsole - nur wenn sie sich aendert
            std::lock_guard<std::mutex> l(g_backen.mutex);
            if (!g_backen.wahl.empty() && g_backen.wahl != e.bau.gpuWahlText) {
                e.bau.gpuWahlText = g_backen.wahl;
                konsoleSchreiben(KonsolenZeile::Art::Ausgabe, g_backen.wahl + "\n");
            }
        }
        g_backen.stand = 0;
    } else if (st == 4 || st == 5) {
        if (g_backen.faden.joinable()) { g_backen.faden.join(); }
        e.echtLicht.bauStand = st;
        if (st == 5) {
            g_fehlerStand = g_backen.kartenStand;
            std::lock_guard<std::mutex> l(g_backen.mutex);
            fehler(g_backen.fehler);
        }
        g_backen.stand = 0;
    }
    if (kartenStand != g_letzterStand) {
        g_letzterStand = kartenStand;
        g_letzteAenderung = std::chrono::steady_clock::now();
        if (g_backen.stand.load() == 2) {   // eine neue Aenderung bricht den laufenden Bau ab
            g_backen.abbrechen = true;
            ++e.echtLicht.baueAbgebrochen;
        }
    }
    (void)nachVerlustNeuHochladen(g_gebacken);
    e.echtLicht.gebackenZeigen = e.echtLicht.backen && g_gebackenStand == kartenStand && g_gebacken.netz.gueltig() &&
                                 g_gebacken.geraet == kartegpu::geraetStand();
    if (!e.echtLicht.backen) {
        if (g_backen.stand.load() == 2) { g_backen.abbrechen = true; }
        return;
    }
    const bool leer = e.karte.entitaeten().empty();
    if (!leer && g_backen.stand.load() == 0 && !g_backen.faden.joinable() && g_gebackenStand != kartenStand && g_fehlerStand != kartenStand &&
        std::chrono::duration<double>(std::chrono::steady_clock::now() - g_letzteAenderung).count() >= e.echtLicht.pauseSekunden) {
        if (e.echtLicht.bauStand == 4 || e.echtLicht.bauStand == 5 || e.echtLicht.bauStand == 3 || e.echtLicht.bauStand == 0 ||
            e.echtLicht.bauStand == 1) {
            schnellBauStarten(kartenStand);
        }
    } else if (g_backen.stand.load() == 0 && g_gebackenStand != kartenStand) {
        e.echtLicht.bauStand = 1;   // wartet auf die Pause
    }
}

void echtLichtWuerfelFest(int groesse) { g_wuerfelFest = groesse; }

std::string echtLichtBauZustand() {
    const Editor& e = ed();
    const long long jetzt = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const int st = g_backen.stand.load();
    std::string z = "bauStand " + std::to_string(e.echtLicht.bauStand) + ", Faden " + std::to_string(st);
    if (st == 2 && g_backen.schritt.load() >= 0) {
        static const char* const kName[3] = {"-meta", "-vis", "-light"};
        z += ", Schritt " + std::string(kName[std::clamp(g_backen.schritt.load(), 0, 2)]) + " seit " +
             std::to_string((jetzt - g_backen.schrittSeitMs.load()) / 1000) + " s";
    }
    z += ", gebacken " + std::to_string(g_gebackenStand == static_cast<std::size_t>(-1) ? 0 : 1) + ", gescheitert " +
         std::to_string(g_fehlerStand == static_cast<std::size_t>(-1) ? 0 : 1) + ", abgebrochen " + std::to_string(e.echtLicht.baueAbgebrochen);
    return z;
}

void echtLichtBeenden() {
    fadenAbwarten();   // die Grafik-Teile bleiben (das Geraet kann schon weg sein)
}

bool vorlageLaden(const std::string& bytes, const std::string& pfad, std::string* fehlerText) {
    auto r = std::make_unique<Ergebnis>();
    std::string f;
    if (!readBspGeometry(bytes, r->geo, &f)) {
        if (fehlerText != nullptr) { *fehlerText = f; }
        return false;
    }
    r->netz = buildMesh(r->geo, 4, true);
    r->daten = bytes;
    // Kanten (je Dreieck drei, doppelte einmal) fuer die 2D-Ansichten
    g_vorlageLinien.clear();
    std::set<std::pair<std::uint32_t, std::uint32_t>> schon;
    const karte::Farbe grau = 0xFF707070U;
    for (std::size_t i = 0; i + 2 < r->netz.indexes.size(); i += 3) {
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t a = r->netz.indexes[i + static_cast<std::size_t>(k)];
            const std::uint32_t b = r->netz.indexes[i + static_cast<std::size_t>((k + 1) % 3)];
            if (a >= r->netz.verts.size() || b >= r->netz.verts.size() || !schon.insert({std::min(a, b), std::max(a, b)}).second) { continue; }
            const BspVertex& va = r->netz.verts[a];
            const BspVertex& vb = r->netz.verts[b];
            g_vorlageLinien.push_back({Vektor3f(va.xyz[0], va.xyz[1], va.xyz[2]), Vektor3f(vb.xyz[0], vb.xyz[1], vb.xyz[2]), grau});
        }
    }
    g_vorlageWartet = std::move(r);
    g_vorlagePfad = pfad;
    ++g_vorlageStand;
    ++ed().sichtStand;
    return true;
}

void vorlageEntfernen() {
    g_vorlage.leeren();
    g_vorlageWartet.reset();
    g_vorlageLinien.clear();
    g_vorlagePfad.clear();
    ++g_vorlageStand;
    ++ed().sichtStand;
}

bool vorlageAktiv() { return !g_vorlagePfad.empty(); }
const std::string& vorlagePfad() { return g_vorlagePfad; }
const std::vector<karte::Linie>& vorlageLinien() { return g_vorlageLinien; }
std::size_t vorlageStand() { return g_vorlageStand; }

bool vorlageZeichnen(const float* matrix) {
    if (g_vorlageWartet) { netzUebernehmen(g_vorlage, std::move(g_vorlageWartet)); }
    (void)nachVerlustNeuHochladen(g_vorlage);
    if (!vorlageAktiv() || !g_vorlage.netz.gueltig()) { return false; }
    for (const Gebacken::Teil& t : g_vorlage.teile) {
        kartegpu::Zustand3 z;
        z.matrix = matrix;
        z.wegschneiden = true;
        float rgb[3] = {1, 1, 1};
        void* bild = kameraTexturBild(t.shader);
        if (bild == nullptr && kameraTexturFarbe(t.shader, rgb)) {
            z.farbe[0] = rgb[0];
            z.farbe[1] = rgb[1];
            z.farbe[2] = rgb[2];
        }
        z.bild = bild;
        void* lm = (t.lightmap >= 0 && static_cast<std::size_t>(t.lightmap) < g_vorlage.lightmaps.size()) ? g_vorlage.lightmaps[static_cast<std::size_t>(t.lightmap)] : nullptr;
        kartegpu::gebackenZeichnen(g_vorlage.netz, t.erster, t.anzahl, lm, z);
    }
    return true;
}

// rc608 Teil 11: Die gebaute Karte im Spielbild - Schnell-Backen, sonst die Vorlage.
namespace {
const Gebacken* spielQuelle() {
    if (g_vorlageWartet) { netzUebernehmen(g_vorlage, std::move(g_vorlageWartet)); }
    (void)nachVerlustNeuHochladen(g_vorlage);
    if (ed().echtLicht.gebackenZeigen && g_gebacken.netz.gueltig() && g_gebacken.daten) { return &g_gebacken; }
    if (vorlageAktiv() && g_vorlage.netz.gueltig() && g_vorlage.daten) { return &g_vorlage; }
    return nullptr;
}
}  // namespace

namespace {
bool g_lumpSpielbild = false;       // rc609 J: die bearbeitete fertige Karte zeigen
bool g_lumpSpielbildGezeigt = false;
}  // namespace

bool lumpSpielbildAn() { return g_lumpSpielbild && ed().echtLicht.spielbild; }
void lumpSpielbildSetzen(bool an) {
    g_lumpSpielbild = an;
    if (an) { ed().echtLicht.spielbild = true; }
    ++ed().sichtStand;
}
bool lumpSpielbildGezeigt() { return g_lumpSpielbildGezeigt; }

void* spielbildFuerKamera(const karte::Kamera& k, int breite, int hoehe, bool echtFolgt) {
    g_lumpSpielbildGezeigt = false;
    if (!ed().echtLicht.spielbild) { return nullptr; }
    // rc609 J: die geoeffnete .bsp mit den bearbeiteten Shadern, Nebeln und Flaechen - durch denselben
    // Zeichner; die Pinsel treten zurueck wie beim Schnell-Backen.
    if (g_lumpSpielbild) {
        std::shared_ptr<const std::string> daten;
        std::uint64_t nummer = 0;
        if (lumpEditKarteSpielbild(daten, nummer)) {
            void* bild = spielbildZeichnen(daten, nummer, ed().bspHerkunft.quelle, k, breite, hoehe);
            g_lumpSpielbildGezeigt = bild != nullptr;
            return bild;
        }
    }
    const Gebacken* q = spielQuelle();
    if (q == nullptr) { return nullptr; }
    // NEBEL3 Punkt 1: ersetzt das Spielbild die Pinsel nicht (die Vorlage ohne Schnell-Backen) und zeichnet das Echtzeit-Licht
    // danach darueber, legt die Kamera die Tabelle von r_gammaShaders am Ende ueber das ganze Bild (RB_GammaCorrectRender laeuft
    // im Spiel einmal je Bild) - hier dann nicht
    const bool tabelleSpaeter = echtFolgt && !ed().echtLicht.gebackenZeigen;
    return spielbildZeichnen(q->daten, q->nummer, q == &g_vorlage ? g_vorlagePfad : ed().letzteKarte, k, breite, hoehe, tabelleSpaeter);
}

void spielbildTiefe(const float* matrix) {
    const Gebacken* q = spielQuelle();
    if (q == nullptr) { return; }
    for (const Gebacken::Teil& t : q->teile) {
        kartegpu::Zustand3 z;
        z.matrix = matrix;
        z.wegschneiden = true;
        z.mischen = kartegpu::Mischen::NurTiefe;
        kartegpu::gebackenZeichnen(q->netz, t.erster, t.anzahl, nullptr, z);
    }
}

bool gebackenZeichnen(const float* matrix) {
    if (!ed().echtLicht.gebackenZeigen) { return false; }
    for (const Gebacken::Teil& t : g_gebacken.teile) {
        kartegpu::Zustand3 z;
        z.matrix = matrix;
        z.wegschneiden = true;
        void* bild = nullptr;
        float rgb[3] = {1, 1, 1};
        bild = kameraTexturBild(t.shader);
        if (bild == nullptr && kameraTexturFarbe(t.shader, rgb)) {
            z.farbe[0] = rgb[0];
            z.farbe[1] = rgb[1];
            z.farbe[2] = rgb[2];
        }
        z.bild = bild;
        void* lm = (t.lightmap >= 0 && static_cast<std::size_t>(t.lightmap) < g_gebacken.lightmaps.size()) ? g_gebacken.lightmaps[static_cast<std::size_t>(t.lightmap)] : nullptr;
        kartegpu::gebackenZeichnen(g_gebacken.netz, t.erster, t.anzahl, lm, z);
    }
    return true;
}

}  // namespace bhed::gui::karteneditor
