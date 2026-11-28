// karteobjbrush.cpp - OBJBRUSH (19.11.2026): "Import geometry as brushes" an ganzen Karten (ctest karte_objbrush)
//
// Die Faelle stellen nach, was eine aus einem Spiel geholte Stadtkarte zeigte (die Karte selbst liegt nicht im Repo):
// grosse ebene Flaechen aus tausenden Dreiecken, Kacheln mit Texturkoordinaten aus einem Atlas (jede Kachel nutzt dasselbe
// Feld des Bilds - an der gemeinsamen Kante springt die Abbildung).
//
// "karteobjbrush tempo <n> [loecher]" misst nur die Umwandlung eines Bodens aus n x n Kacheln (fuer den Vergleich vorher/nachher).
// "karteobjbrush messen <datei> [--basis <ordner>] [--skala s] [--art auto|pinsel|clip] [--raster n] [--teile]" misst eine Datei von
// aussen (OBJBRUSH2, karteobjbrush_messen.inc).
#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "bhed/image.h"
#include "bhed/kollision.h"
#include "bhed/navlauf.h"
#include "bhed/karte/geometrieimport.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/kartenformat.h"
#include "bhed/karte/modell.h"
#include "bhed/karte/modellimport.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/spielkollision.h"
#include "bhed/karte/texturen.h"

namespace {
int g_fehler = 0;
void expect(const char* was, bool ok) {
    std::printf("  %s  %s\n", ok ? "ok  " : "FEHL", was);
    if (!ok) { ++g_fehler; }
}
using namespace bhed::karte;
using Uhr = std::chrono::steady_clock;
double msSeit(Uhr::time_point t) { return std::chrono::duration<double, std::milli>(Uhr::now() - t).count(); }

// Ein Boden aus nx x ny Kacheln (z = 0, Oberseite nach +z, von oben gegen den Uhrzeiger), je Kachel vier eigene Punkte und zwei
// Dreiecke. atlas: jede Kachel nutzt das Feld (0..0,5) x (0..0,5) des Bilds; sonst laeuft die Abbildung ueber den ganzen Boden
// durch (eine Kachel = ein Viertel des Bilds). loecher: jede dritte Kachel jeder dritten Reihe fehlt (ein Platz mit Saeulen) - dann
// lassen sich die Dreiecke nicht mehr zu einem Rechteck zusammenlegen.
ImportTeil kachelboden(int nx, int ny, double kachel, bool atlas, bool loecher = false) {
    ImportTeil t;
    t.name = "Boden";
    t.material = "boden";
    t.hatUv = true;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            if (loecher && x % 3 == 1 && y % 3 == 1) { continue; }
            const auto basis = static_cast<std::uint32_t>(t.punkte.size());
            for (int e = 0; e < 4; ++e) {
                const int ex = (e == 1 || e == 2) ? 1 : 0, ey = e >= 2 ? 1 : 0;
                t.punkte.push_back({(x + ex) * kachel, (y + ey) * kachel, 0.0});
                if (atlas) {
                    t.uv.push_back({ex * 0.5, ey * 0.5});
                } else {
                    t.uv.push_back({(x + ex) * 0.25, (y + ey) * 0.25});
                }
            }
            t.dreiecke.push_back({basis, basis + 1, basis + 2});
            t.dreiecke.push_back({basis, basis + 2, basis + 3});
        }
    }
    return t;
}

struct V3 {
    double x, y, z;
};
V3 minus(const ImportPunkt& a, const ImportPunkt& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

// Die Seite eines Brushs, die nach +z zeigt (Normale (p2-p0) x (p1-p0)); nullptr: keine
const ImportSeite* oberseite(const ImportPinsel& b) {
    for (const ImportSeite& s : b.seiten) {
        const V3 u = minus(s.p[2], s.p[0]), v = minus(s.p[1], s.p[0]);
        const double nz = u.x * v.y - u.y * v.x;
        const double nx = u.y * v.z - u.z * v.y, ny = u.z * v.x - u.x * v.z;
        if (nz > 0 && std::fabs(nx) < 1e-6 * nz && std::fabs(ny) < 1e-6 * nz) { return &s; }
    }
    return nullptr;
}

// Liegt q in einem Brush? (hinter allen Seiten-Ebenen, Normale (p2-p0) x (p1-p0))
bool imPinsel(const ImportPinsel& b, double x, double y, double z) {
    for (const ImportSeite& s : b.seiten) {
        const V3 u = minus(s.p[2], s.p[0]), v = minus(s.p[1], s.p[0]);
        const double nx = u.y * v.z - u.z * v.y, ny = u.z * v.x - u.x * v.z, nz = u.x * v.y - u.y * v.x;
        const double l = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (((x - s.p[0].x) * nx + (y - s.p[0].y) * ny + (z - s.p[0].z) * nz) / l > -0.01) { return false; }
    }
    return true;
}

// Die Texturkoordinaten, die die Oberseite (z = 0) am Punkt (x, y) zeigt: der Brush darunter, st affin aus seinen drei Punkten.
// Rueckgabe: wie viele Brushes den Punkt unter sich haben (st vom ersten).
int stOben(const std::vector<ImportPinsel>& v, double x, double y, double& s, double& t) {
    int n = 0;
    for (const ImportPinsel& b : v) {
        const ImportSeite* o = oberseite(b);
        if (o == nullptr || !o->uvGesetzt || !imPinsel(b, x, y, -0.5)) { continue; }
        if (++n > 1) { continue; }
        const double ax = o->p[1].x - o->p[0].x, ay = o->p[1].y - o->p[0].y, bx = o->p[2].x - o->p[0].x, by = o->p[2].y - o->p[0].y;
        const double det = ax * by - ay * bx;
        const double u = ((x - o->p[0].x) * by - (y - o->p[0].y) * bx) / det;
        const double w = (ax * (y - o->p[0].y) - ay * (x - o->p[0].x)) / det;
        s = o->st[0].x + u * (o->st[1].x - o->st[0].x) + w * (o->st[2].x - o->st[0].x);
        t = o->st[0].y + u * (o->st[1].y - o->st[0].y) + w * (o->st[2].y - o->st[0].y);
    }
    return n;
}

// Jedes Bild ist 256 x 128 gross (nicht quadratisch: s und t duerfen nicht vertauscht skaliert werden)
struct FesteGroesse final : TexturGroessen {
    [[nodiscard]] std::pair<std::size_t, std::size_t> groesse(const std::string&) const override { return {256, 128}; }
};

// Eine Kachel (64 x 64, Feld (0..0,5) x (0..0,5) des Bilds) als Brush in eine Karte des Formats einfuegen; der groesste Fehler der
// Texturkoordinaten, die der Editor an den Ecken der Oberseite zeichnet (Wicklung), gegen die der Datei. -1: keine Oberseite.
// spaeter: beim Einfuegen kennt die Karte das Bild noch nicht (64 x 64, das Ersatzbild) - der Import gibt die Groesse mit; die
// Karte lernt sie danach (ihr Suchpfad wird neu gelesen).
double fehlerInKarte(PinselFormat format, bool spaeter = false) {
    static const FesteGroesse groessen;
    ZerlegOptionen opt;
    opt.shaderVorsatz = "textures/import/";
    Karte k;
    (void)karteLesen("{\n\"classname\" \"worldspawn\"\n}\n", k);
    k.anmelden();
    k.kontext.format = format;
    k.kontext.texturen = spaeter ? nullptr : &groessen;
    const ImportTeil t = kachelboden(1, 1, 64.0, true);
    const BildGroessen mit = {{"textures/import/boden", {256, 128}}};
    (void)importEinfuegen(k, {teilUmwandeln(t, TeilArt::Pinsel, opt)}, "", {}, -1, spaeter ? &mit : nullptr);
    k.kontext.texturen = &groessen;
    double groesster = -1.0;
    const auto welt = k.welt();
    if (!welt) { return groesster; }
    for (const auto& kind : welt->kinder()) {
        if (kind->art() != Primitiv::Art::Pinsel) { continue; }
        const auto pinsel = std::static_pointer_cast<Pinsel>(kind);
        (void)pinsel->ecken(k.kontext);   // B-Rep
        for (const auto& f : pinsel->flaechen()) {
            if (f->shader() != "textures/import/boden") { continue; }
            f->texturkoordinatenSetzen(k.kontext);
            const Wicklung& w = f->wicklung();
            for (std::size_t i = 0; i < w.numpoints; ++i) {
                // bis auf ganze Wiederholungen des Bilds
                const double fs = static_cast<double>(w[i].texcoord[0]) - w[i].vertex[0] / 64.0 * 0.5;
                const double ft = static_cast<double>(w[i].texcoord[1]) - w[i].vertex[1] / 64.0 * 0.5;
                groesster = std::max(groesster, std::max(std::fabs(fs - std::round(fs)), std::fabs(ft - std::round(ft))));
            }
        }
    }
    return groesster;
}

// OBJBRUSH2: ein Teil aus Vierecken (je zwei Dreiecke, gegen den Uhrzeiger von aussen); uv aus der Lage, projiziert auf die Ebene
// quer zur groessten Achse der Normale (je 64 Einheiten ein Bild)
using Viereck = std::array<std::array<double, 3>, 4>;
ImportTeil ausVierecken(const std::vector<Viereck>& q, const char* material) {
    ImportTeil t;
    t.name = material;
    t.material = material;
    t.hatUv = true;
    for (const Viereck& v : q) {
        const auto basis = static_cast<std::uint32_t>(t.punkte.size());
        const double ux = v[1][0] - v[0][0], uy = v[1][1] - v[0][1], uz = v[1][2] - v[0][2];
        const double wx = v[2][0] - v[0][0], wy = v[2][1] - v[0][1], wz = v[2][2] - v[0][2];
        const double nx = std::fabs(uy * wz - uz * wy), ny = std::fabs(uz * wx - ux * wz), nz = std::fabs(ux * wy - uy * wx);
        for (const auto& e : v) {
            t.punkte.push_back({e[0], e[1], e[2]});
            if (nz >= nx && nz >= ny) {
                t.uv.push_back({e[0] / 64.0, e[1] / 64.0});
            } else if (ny >= nx) {
                t.uv.push_back({e[0] / 64.0, e[2] / 64.0});
            } else {
                t.uv.push_back({e[1] / 64.0, e[2] / 64.0});
            }
        }
        t.dreiecke.push_back({basis, basis + 1, basis + 2});
        t.dreiecke.push_back({basis, basis + 2, basis + 3});
    }
    return t;
}

// Die Seiten eines Kastens [0, b] x [0, b] x [z0, z1] (gegen den Uhrzeiger von aussen); boden: mit Unterseite
std::vector<Viereck> kastenSeiten(double b, double z0, double z1, bool boden) {
    std::vector<Viereck> v = {
        {{{0, 0, z1}, {b, 0, z1}, {b, b, z1}, {0, b, z1}}},   // oben
        {{{0, 0, z0}, {b, 0, z0}, {b, 0, z1}, {0, 0, z1}}},   // -y
        {{{b, b, z0}, {0, b, z0}, {0, b, z1}, {b, b, z1}}},   // +y
        {{{0, b, z0}, {0, 0, z0}, {0, 0, z1}, {0, b, z1}}},   // -x
        {{{b, 0, z0}, {b, b, z0}, {b, b, z1}, {b, 0, z1}}},   // +x
    };
    if (boden) { v.push_back({{{0, 0, z0}, {0, b, z0}, {b, b, z0}, {b, 0, z0}}}); }
    return v;
}

// Wie viele Brushes enthalten q?
int brushesAn(const std::vector<ImportPinsel>& v, double x, double y, double z) {
    int n = 0;
    for (const ImportPinsel& b : v) { n += imPinsel(b, x, y, z) ? 1 : 0; }
    return n;
}

// Die Huelle: Dreiecke, hinter deren Mitte kein Brush liegt und davor auch keiner (das Netz hat dort ein Loch in den Brushes)
int huellenLoecher(const ImportTeil& t, const std::vector<ImportPinsel>& v) {
    int loecher = 0;
    for (const auto& d : t.dreiecke) {
        const ImportPunkt& a = t.punkte[d[0]];
        const ImportPunkt& b = t.punkte[d[1]];
        const ImportPunkt& c = t.punkte[d[2]];
        const V3 u = minus(b, a), w = minus(c, a);
        double nx = u.y * w.z - u.z * w.y, ny = u.z * w.x - u.x * w.z, nz = u.x * w.y - u.y * w.x;
        const double l = std::sqrt(nx * nx + ny * ny + nz * nz);
        nx /= l;
        ny /= l;
        nz /= l;
        const double mx = (a.x + b.x + c.x) / 3, my = (a.y + b.y + c.y) / 3, mz = (a.z + b.z + c.z) / 3;
        if (brushesAn(v, mx - nx * 0.1, my - ny * 0.1, mz - nz * 0.1) == 0 && brushesAn(v, mx + nx * 0.1, my + ny * 0.1, mz + nz * 0.1) == 0) { ++loecher; }
    }
    return loecher;
}

// Shader, die eine Seite der Brushes traegt
bool shaderSichtbar(const std::vector<ImportPinsel>& v, const std::string& shader) {
    for (const ImportPinsel& b : v) {
        for (const ImportSeite& s : b.seiten) {
            if (s.shader == shader) { return true; }
        }
    }
    return false;
}

// Die st, die die Oberseite in Hoehe 64 am Punkt (x, y) zeigt (wie stOben)
int stOben64(const std::vector<ImportPinsel>& v, double x, double y, double& s, double& t) {
    int n = 0;
    for (const ImportPinsel& b : v) {
        const ImportSeite* o = oberseite(b);
        if (o == nullptr || !o->uvGesetzt || std::fabs(o->p[0].z - 64) > 1e-6 || !imPinsel(b, x, y, 63.5)) { continue; }
        if (++n > 1) { continue; }
        const double ax = o->p[1].x - o->p[0].x, ay = o->p[1].y - o->p[0].y, bx = o->p[2].x - o->p[0].x, by = o->p[2].y - o->p[0].y;
        const double det = ax * by - ay * bx;
        const double u = ((x - o->p[0].x) * by - (y - o->p[0].y) * bx) / det;
        const double w = (ax * (y - o->p[0].y) - ay * (x - o->p[0].x)) / det;
        s = o->st[0].x + u * (o->st[1].x - o->st[0].x) + w * (o->st[2].x - o->st[0].x);
        t = o->st[0].y + u * (o->st[1].y - o->st[0].y) + w * (o->st[2].y - o->st[0].y);
    }
    return n;
}

int tempo(int n, bool loecher) {
    const ImportTeil t = kachelboden(n, n, 64.0, false, loecher);
    ZerlegOptionen opt;
    opt.shaderVorsatz = "textures/import/";
    const auto t0 = Uhr::now();
    const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
    std::printf("Boden %d x %d Kacheln%s (%zu Dreiecke in einer Ebene): %zu Brushes nach %.0f ms\n", n, n, loecher ? " mit Loechern" : "", t.dreiecke.size(),
                r.pinsel.size(), msSeit(t0));
    return 0;
}

#include "karteobjbrush_messen.inc"
}  // namespace

int main(int argc, char** argv) {
    if (argc > 2 && std::strcmp(argv[1], "tempo") == 0) { return tempo(std::atoi(argv[2]), argc > 3); }
    if (argc > 2 && std::strcmp(argv[1], "messen") == 0) { return mess::messen(argc, argv); }
    ZerlegOptionen opt;
    opt.shaderVorsatz = "textures/import/";
    // OBJBRUSH2: "karteobjbrush alt" - dieselben Pruefungen mit dem Verfahren bis rc613 (Prismen statt Zellen): die Faelle von OBJBRUSH2 rot
    if (argc > 1 && std::strcmp(argv[1], "alt") == 0) { opt.volumen = false; }
    // OBJBRUSH3: "karteobjbrush t1" - Zellen wie OBJBRUSH2 Teil 1, ohne Deckel fuer ebene Oeffnungen: die Faelle von T2a rot
    if (argc > 1 && std::strcmp(argv[1], "t1") == 0) { opt.deckel = false; }

    std::printf("--- Tempo: ein Boden aus 80 x 80 Kacheln (12800 Dreiecke in einer Ebene) ---\n");
    {
        const ImportTeil t = kachelboden(80, 80, 64.0, false);
        const auto t0 = Uhr::now();
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        const double ms = msSeit(t0);
        std::printf("      %zu Brushes nach %.0f ms\n", r.pinsel.size(), ms);
        // gemessen 19.11.: vorher wuchs die Zeit mit der dritten Potenz der Dreiecke einer Ebene (Minuten bis Stunden)
        expect("fertig in unter 5 Sekunden", ms < 5000.0);
        bool alleOben = !r.pinsel.empty();
        for (const ImportPinsel& b : r.pinsel) {
            const ImportSeite* s = oberseite(b);
            alleOben = alleOben && s != nullptr && s->shader == "textures/import/boden";
        }
        expect("jeder Brush traegt oben das Material", alleOben);
        expect("die durchlaufende Abbildung laesst zusammenlegen: hoechstens ein Brush je Kachelreihe", !r.pinsel.empty() && r.pinsel.size() <= 80);
    }

    std::printf("--- Tempo: ein Boden aus 60 x 60 Kacheln mit Loechern (6400 Dreiecke, nicht zu einem Rechteck zusammenlegbar) ---\n");
    {
        const ImportTeil t = kachelboden(60, 60, 64.0, false, true);
        const auto t0 = Uhr::now();
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        const double ms = msSeit(t0);
        std::printf("      %zu Brushes nach %.0f ms\n", r.pinsel.size(), ms);
        // gemessen 19.11. vor der Aenderung: 256 / 576 / 1024 / 1600 / 2304 Dreiecke -> 4 / 35 / 181 / 681 / 2004 ms (dritte Potenz);
        // 6400 Dreiecke waeren rund 43 s gewesen
        expect("fertig in unter 5 Sekunden", ms < 5000.0);
        // jede Kachel liegt unter genau einem Brush, jedes Loch unter keinem
        bool deckung = true;
        for (int y = 0; y < 60 && deckung; y += 7) {
            for (int x = 0; x < 60 && deckung; ++x) {
                double s = 0, st = 0;
                const bool loch = x % 3 == 1 && y % 3 == 1;
                deckung = stOben(r.pinsel, 32.0 + 64.0 * x, 32.0 + 64.0 * y, s, st) == (loch ? 0 : 1);
            }
        }
        expect("jede Kachel liegt unter genau einem Brush, jedes Loch unter keinem", deckung);
    }

    std::printf("--- Atlas: zwei Kacheln nebeneinander, jede mit dem Feld (0..0,5) des Bilds ---\n");
    {
        const ImportTeil t = kachelboden(2, 1, 64.0, true);
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes\n", r.pinsel.size());
        expect("zwei Brushes: an der Kante springt die Abbildung, die Kacheln bleiben getrennt", r.pinsel.size() == 2);
        // in der Mitte jeder Kachel zeigt der Brush darunter die Mitte des Felds (0,25 | 0,25), wie die Datei
        bool stRichtig = true;
        double groesster = 0;
        for (int kachel = 0; kachel < 2; ++kachel) {
            double s = 0, st = 0;
            if (stOben(r.pinsel, 32.0 + 64.0 * kachel, 32.0, s, st) != 1) {
                stRichtig = false;
                continue;
            }
            groesster = std::max(groesster, std::max(std::fabs(s - 0.25), std::fabs(st - 0.25)));
        }
        std::printf("      groesster Fehler der st in den Kachelmitten: %.4f (0,5 = ein ganzes Feld daneben)\n", groesster);
        expect("die Texturkoordinaten in der Mitte jeder Kachel sind die der Datei", stRichtig && groesster < 1e-6);
        // Clip-Brushes brauchen keine Textur: dort darf alles zusammen
        const TeilErgebnis c = teilUmwandeln(t, TeilArt::ModellClip, opt);
        expect("als Modell + Clip: ein Clip-Brush fuer beide Kacheln", c.pinsel.size() == 1);
        // jede Kachel zeigt das ganze Bild (st 0..1 je Kachel): an der Kante springt st um genau 1 - bei einem Bild, das sich
        // wiederholt, ist das dieselbe Abbildung
        ImportTeil ganz = kachelboden(2, 1, 64.0, true);
        for (auto& st : ganz.uv) { st = {st[0] * 2.0, st[1] * 2.0}; }
        const TeilErgebnis g = teilUmwandeln(ganz, TeilArt::Pinsel, opt);
        double s = 0, st = 0;
        const int unter = g.pinsel.size() == 1 ? stOben(g.pinsel, 96.0, 32.0, s, st) : 0;
        std::printf("      ganzes Bild je Kachel: %zu Brushes, st in der Mitte der zweiten Kachel %.3f %.3f\n", g.pinsel.size(), s, st);
        expect("ganzes Bild je Kachel: ein Brush, die zweite Kachel zeigt wieder die Bildmitte (bis auf eine ganze Wiederholung)",
               g.pinsel.size() == 1 && unter == 1 && std::fabs(s - std::floor(s) - 0.5) < 1e-6 && std::fabs(st - std::floor(st) - 0.5) < 1e-6);
    }

    std::printf("--- Ein geschlossener Wuerfel, dessen Dreiecke verkehrt herum laufen (aus einem Spiel geholt) ---\n");
    {
        ImportTeil t;
        t.name = "Kiste";
        t.material = "kiste";
        t.hatUv = true;
        for (int i = 0; i < 8; ++i) {
            t.punkte.push_back({(i & 1) != 0 ? 48.0 : 0.0, (i & 2) != 0 ? 48.0 : 0.0, (i & 4) != 0 ? 48.0 : 0.0});
            t.uv.push_back({(i & 1) != 0 ? 1.0 : 0.0, (i & 4) != 0 ? 0.0 : 1.0});
        }
        // von aussen gegen den Uhrzeiger: unten, oben, vorn, rechts, hinten, links - hier jedes Dreieck umgedreht
        const int f[12][3] = {{0, 2, 3}, {3, 1, 0}, {4, 5, 7}, {7, 6, 4}, {0, 1, 5}, {5, 4, 0}, {1, 3, 7}, {7, 5, 1}, {3, 2, 6}, {6, 7, 3}, {2, 0, 4}, {4, 6, 2}};
        for (const auto& d : f) { t.dreiecke.push_back({static_cast<std::uint32_t>(d[0]), static_cast<std::uint32_t>(d[2]), static_cast<std::uint32_t>(d[1])}); }
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::size_t seiten = 0;
        for (const ImportPinsel& b : r.pinsel) { seiten += b.seiten.size(); }
        std::printf("      geschlossen %d, %zu Brushes, %zu Seiten\n", r.geschlossen ? 1 : 0, r.pinsel.size(), seiten);
        expect("ein Brush mit sechs Seiten, die Mitte liegt darin (das Volumen zaehlt, nicht der Umlauf)",
               r.geschlossen && r.pinsel.size() == 1 && seiten == 6 && imPinsel(r.pinsel[0], 24.0, 24.0, 24.0));
        bool material = !r.pinsel.empty();
        for (const ImportPinsel& b : r.pinsel) {
            for (const ImportSeite& s : b.seiten) { material = material && s.shader == "textures/import/kiste" && s.uvGesetzt; }
        }
        expect("alle sechs Seiten tragen das Material mit Texturkoordinaten", material);
    }

    std::printf("--- Gehrung: Dach und Wand treffen sich an einer Aussenkante (zwei Teile, verschiedenes Material) ---\n");
    {
        // Dach: z = 64, x 0..64, zeigt nach oben. Wand: x = 64, z 0..64, zeigt nach +x. Beide y 0..64; das Haus liegt bei x < 64, z < 64.
        ImportNetz n;
        ImportTeil dach = kachelboden(1, 1, 64.0, true);
        for (ImportPunkt& q : dach.punkte) { q.z = 64.0; }
        dach.material = "dach";
        ImportTeil wand;
        wand.name = "Wand";
        wand.material = "wand";
        wand.hatUv = true;
        const double w[4][3] = {{64, 0, 0}, {64, 64, 0}, {64, 64, 64}, {64, 0, 64}};   // von +x gesehen gegen den Uhrzeiger
        for (const auto& q : w) {
            wand.punkte.push_back({q[0], q[1], q[2]});
            wand.uv.push_back({q[1] / 64.0, 1.0 - q[2] / 64.0});
        }
        wand.dreiecke = {{0, 1, 2}, {0, 2, 3}};
        n.teile = {dach, wand};
        const auto zaehle = [&](const ZerlegOptionen& o, double x, double y, double z) {
            int treffer = 0;
            for (const ImportTeil& t : n.teile) {
                for (const ImportPinsel& b : teilUmwandeln(t, TeilArt::Pinsel, o).pinsel) { treffer += imPinsel(b, x, y, z) ? 1 : 0; }
            }
            return treffer;
        };
        ZerlegOptionen mit = opt;
        mit.umgebung = importUmgebung(n);
        // im Eck (4 unter dem Dach, 2 hinter der Wand bzw. umgekehrt), tief unter dem Dach, tief hinter der Wand
        const int ohneEck = zaehle(opt, 61.0, 32.0, 61.0);
        const int eckDach = zaehle(mit, 58.0, 32.0, 62.0), eckWand = zaehle(mit, 62.0, 32.0, 58.0);
        const int dachInnen = zaehle(mit, 32.0, 32.0, 60.0), wandInnen = zaehle(mit, 60.0, 32.0, 32.0);
        std::printf("      im Eck ohne Umgebung %d Brushes; mit Umgebung %d und %d, unter dem Dach %d, hinter der Wand %d\n", ohneEck, eckDach, eckWand, dachInnen,
                    wandInnen);
        expect("ohne Umgebung schneiden sich die beiden Prismen im Eck (wie bisher)", ohneEck == 2);
        expect("mit Umgebung stossen sie auf der Winkelhalbierenden aneinander: jeder Punkt im Eck liegt in genau einem Brush", eckDach == 1 && eckWand == 1);
        expect("unter dem Dach und hinter der Wand bleibt je ein Brush", dachInnen == 1 && wandInnen == 1);
        // eine Innenkante (Boden und Wand eines Raums) bleibt senkrecht: die Prismen laufen auseinander
        ImportNetz raum;
        ImportTeil boden = kachelboden(1, 1, 64.0, true);
        for (ImportPunkt& q : boden.punkte) { q.x += 64.0; }   // x 64..128, zeigt nach oben; die Wand bei x = 64 zeigt in den Raum
        raum.teile = {boden, wand};
        ZerlegOptionen mitRaum = opt;
        mitRaum.umgebung = importUmgebung(raum);
        const TeilErgebnis rb = teilUmwandeln(raum.teile[0], TeilArt::Pinsel, mitRaum);
        expect("Innenkante: das Prisma des Bodens reicht senkrecht bis unter die Kante", rb.pinsel.size() == 1 && imPinsel(rb.pinsel[0], 64.5, 32.0, -7.0));
    }

    std::printf("--- Umlauf erkennen ---\n");
    {
        ImportNetz boden;
        boden.teile.push_back(kachelboden(4, 4, 64.0, true));
        const int richtig = umlaufRichtung(boden);
        umlaufUmdrehen(boden);
        const int verkehrt = umlaufRichtung(boden);
        ImportNetz wand;   // eine senkrechte Flaeche sagt nichts
        wand.teile.push_back(kachelboden(1, 1, 64.0, true));
        for (ImportPunkt& p : wand.teile[0].punkte) { p = {p.x, 0.0, p.y}; }
        std::printf("      Boden %d, umgedreht %d, Wand %d\n", richtig, verkehrt, umlaufRichtung(wand));
        expect("Boden nach oben: richtig (+1); umgedreht: verkehrt (-1); nur eine Wand: nicht zu sagen (0)",
               richtig == 1 && verkehrt == -1 && umlaufRichtung(wand) == 0);
    }

    std::printf("--- Die Bilder der Datei als Texturen (importBilder) ---\n");
    {
        // ein Bild 4 x 4 mit Alpha: die rechte Haelfte ist durchsichtig
        std::vector<unsigned char> rgba(4 * 4 * 4, 255);
        for (int y = 0; y < 4; ++y) {
            for (int x = 2; x < 4; ++x) { rgba[static_cast<std::size_t>((y * 4 + x) * 4 + 3)] = 0; }
        }
        const std::vector<unsigned char> tga = bhed::image::encodeTga(rgba.data(), 4, 4);
        const std::string bytes(tga.begin(), tga.end());
        ImportNetz n;
        // zwei Teile mit demselben Bild: der erste nutzt nur die linke Haelfte (deckend), der zweite das ganze Bild
        for (int i = 0; i < 2; ++i) {
            ImportTeil t = kachelboden(1, 1, 64.0, true);   // st 0..0,5
            t.name = i == 0 ? "Wand" : "Gitter";
            t.material = "Tex 1.TGA";
            t.textur = "C:\\Rip\\Tex 1.TGA";
            t.texturDaten = bytes;
            t.texturEndung = "tga";
            if (i == 1) {
                for (auto& st : t.uv) { st = {st[0] * 2.0, st[1] * 2.0}; }
                for (ImportPunkt& p : t.punkte) { p.x += 128.0; }
            }
            n.teile.push_back(std::move(t));
        }
        ImportTeil ohne = kachelboden(1, 1, 64.0, true);   // ein Teil ohne Bild: Vorsatz + Material wie bisher
        ohne.material = "crate01";
        n.teile.push_back(ohne);
        ImportBilder b = importBilder(n, "Mos Espa", opt);
        const bool eins = b.bilder.size() == 1;
        if (eins) {
            std::printf("      %s -> %s, %zu x %zu, Alpha %d, Ausschnitt %d, Skript %s\n", b.bilder[0].shader.c_str(), b.bilder[0].pfad.c_str(), b.bilder[0].breite,
                        b.bilder[0].hoehe, b.bilder[0].alpha ? 1 : 0, b.bilder[0].ausschnitt ? 1 : 0, b.skriptPfad.c_str());
        }
        expect("ein Bild fuer beide Teile, Shader <Vorsatz><datei>/<bild>, Datei = Shader + Endung, 4 x 4",
               eins && b.bilder[0].shader == "textures/import/mos_espa/tex_1" && b.bilder[0].pfad == "textures/import/mos_espa/tex_1.tga" &&
                   b.bilder[0].breite == 4 && b.bilder[0].hoehe == 4 && b.bilder[0].inhalt == bytes && b.bilder[0].teile.size() == 2);
        expect("die Teile nennen den Shader des Bilds, der Teil ohne Bild Vorsatz + Material",
               teilShader(n.teile[0], opt) == "textures/import/mos_espa/tex_1" && teilShader(n.teile[1], opt) == "textures/import/mos_espa/tex_1" &&
                   teilShader(n.teile[2], opt) == "textures/import/crate01");
        expect("das Gitter liegt auf durchsichtigen Bildpunkten: Shader tex_1_a mit alphaFunc im Skript shaders/mos_espa_import.shader",
               eins && b.bilder[0].alpha && b.bilder[0].ausschnitt && b.skriptPfad == "shaders/mos_espa_import.shader" &&
                   b.skript.find("textures/import/mos_espa/tex_1_a\n{") != std::string::npos && b.skript.find("alphaFunc GE128") != std::string::npos &&
                   b.skript.find("map textures/import/mos_espa/tex_1.tga") != std::string::npos && b.skript.find("$lightmap") != std::string::npos);
        bool nurGitter = n.teile[0].dreieckShader.empty() && n.teile[1].dreieckShader.size() == n.teile[1].dreiecke.size();
        for (const std::string& sh : n.teile[1].dreieckShader) { nurGitter = nurGitter && sh == "textures/import/mos_espa/tex_1_a"; }
        expect("nur die Dreiecke des Gitters tragen tex_1_a, die Wand mit demselben Bild bleibt beim Bild ohne Skript (deckend)", nurGitter);
        const BildGroessen g = b.groessen();
        expect("die Groesse des Bilds je Shader, auch fuer den mit alphaFunc",
               g.size() == 2 && g.count("textures/import/mos_espa/tex_1") == 1 && g.count("textures/import/mos_espa/tex_1_a") == 1 && g.begin()->second.first == 4);
        // nur die Wand (deckende Haelfte): kein Skript
        ImportNetz nurWand;
        nurWand.teile.push_back(n.teile[0]);
        const ImportBilder w = importBilder(nurWand, "mos_espa", opt);
        expect("nutzt kein Dreieck durchsichtige Bildpunkte, bleibt es beim Bild ohne Skript",
               w.bilder.size() == 1 && w.bilder[0].alpha && !w.bilder[0].ausschnitt && w.skriptPfad.empty() && w.skript.empty());
        // ein anderer Vorsatz benennt um
        ZerlegOptionen anders = opt;
        anders.shaderVorsatz = "textures/stadt/";
        importBilderBenennen(n, b, anders);
        expect("anderer Vorsatz: Shader, Datei, Skript und Teile folgen",
               b.bilder[0].shader == "textures/stadt/mos_espa/tex_1" && b.bilder[0].pfad == "textures/stadt/mos_espa/tex_1.tga" &&
                   teilShader(n.teile[1], anders) == "textures/stadt/mos_espa/tex_1" && b.skript.find("textures/stadt/mos_espa/tex_1_a\n{") != std::string::npos &&
                   !n.teile[1].dreieckShader.empty() && n.teile[1].dreieckShader[0] == "textures/stadt/mos_espa/tex_1_a");
        // die Brush-Seiten tragen den Shader des Bilds
        const TeilErgebnis r = teilUmwandeln(n.teile[0], TeilArt::Pinsel, anders);
        const ImportSeite* o = r.pinsel.empty() ? nullptr : oberseite(r.pinsel[0]);
        expect("die Brush-Seite traegt den Shader des Bilds", o != nullptr && o->shader == "textures/stadt/mos_espa/tex_1");
        const TeilErgebnis rg = teilUmwandeln(n.teile[1], TeilArt::Pinsel, anders);
        const ImportSeite* og = rg.pinsel.empty() ? nullptr : oberseite(rg.pinsel[0]);
        expect("die Brush-Seite des Gitters traegt den Shader mit alphaFunc", og != nullptr && og->shader == "textures/stadt/mos_espa/tex_1_a");
    }

    std::printf("--- Eingefuegt, bevor die Karte das Bild kennt (sie nennt 64 x 64, das Bild ist 256 x 128) ---\n");
    {
        const double ap = fehlerInKarte(PinselFormat::Quake3, true);
        const double bp = fehlerInKarte(PinselFormat::Quake3BP, true);
        const double valve = fehlerInKarte(PinselFormat::Quake3Valve220, true);
        std::printf("      groesster Fehler der st an den Ecken: axial %.5f, Brush Primitives %.5f, Valve 220 %.5f\n", ap, bp, valve);
        expect("mit der mitgegebenen Bildgroesse stimmen alle drei Formate, sobald die Karte das Bild kennt",
               ap >= 0.0 && ap < 1e-4 && bp >= 0.0 && bp < 1e-4 && valve >= 0.0 && valve < 1e-4);
    }

    std::printf("--- Eingefuegt: die Texturkoordinaten des Editors in jedem Kartenformat (Bild 256 x 128) ---\n");
    {
        const double ap = fehlerInKarte(PinselFormat::Quake3);
        const double bp = fehlerInKarte(PinselFormat::Quake3BP);
        const double valve = fehlerInKarte(PinselFormat::Quake3Valve220);
        std::printf("      groesster Fehler der st an den Ecken: axial %.5f, Brush Primitives %.5f, Valve 220 %.5f\n", ap, bp, valve);
        expect("axiale Projektion (Quake3): wie die Datei", ap >= 0.0 && ap < 1e-4);
        expect("Brush Primitives (Vorgabe neuer Karten): wie die Datei", bp >= 0.0 && bp < 1e-4);
        expect("Valve 220: wie die Datei", valve >= 0.0 && valve < 1e-4);
    }

    // OBJBRUSH2 (21.11.2026): "Convert model to brushes" machte aus Modellen des Spiels bis zu 2000 Brushes mit Innenteilen - jede
    // ebene Flaeche eines offenen Teils wurde ein Prisma (8 tief nach innen). Modelle haben selten einen Boden, duenne Teile sind
    // duenner als das Prisma, Flaechen im Inneren bekamen eigene Brushes.
    std::printf("--- OBJBRUSH2: eine Kiste ohne Boden (wie die Kisten des Spiels) ist ein Brush ---\n");
    {
        const ImportTeil t = ausVierecken(kastenSeiten(64, 0, 64, false), "kiste");
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, Mitte in %d, unter dem Boden in %d, Loecher der Huelle %d\n", r.pinsel.size(), brushesAn(r.pinsel, 32, 32, 32),
                    brushesAn(r.pinsel, 32, 32, -2), huellenLoecher(t, r.pinsel));
        expect("ein Brush (vorher fuenf Prismen)", r.pinsel.size() == 1);
        expect("die Kiste ist voll: ihre Mitte liegt in einem Brush (vorher hohl)", brushesAn(r.pinsel, 32, 32, 32) == 1);
        expect("nichts unter der Unterkante", brushesAn(r.pinsel, 32, 32, -2) == 0);
        expect("die Huelle ist dicht", huellenLoecher(t, r.pinsel) == 0);
    }
    std::printf("--- OBJBRUSH2: eine duenne Platte ohne Unterseite (4 hoch) - nichts ragt unten heraus ---\n");
    {
        const ImportTeil t = ausVierecken(kastenSeiten(64, 0, 4, false), "platte");
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, unter der Platte in %d, Loecher der Huelle %d\n", r.pinsel.size(), brushesAn(r.pinsel, 32, 32, -2), huellenLoecher(t, r.pinsel));
        expect("ein Brush", r.pinsel.size() == 1);
        expect("das Prisma der Oberseite (8 tief) ragt nicht mehr unten heraus", brushesAn(r.pinsel, 32, 32, -2) == 0 && brushesAn(r.pinsel, 32, 32, -6) == 0);
        expect("die Huelle ist dicht", huellenLoecher(t, r.pinsel) == 0);
    }
    std::printf("--- OBJBRUSH2: ein Regalboden im Inneren der Kiste (beidseitig) bekommt keinen Brush ---\n");
    {
        ImportTeil t = ausVierecken(kastenSeiten(64, 0, 64, false), "kiste");
        const ImportTeil innen = ausVierecken({{{{0, 0, 32}, {64, 0, 32}, {64, 64, 32}, {0, 64, 32}}}, {{{0, 0, 32}, {0, 64, 32}, {64, 64, 32}, {64, 0, 32}}}}, "regal");
        const auto basis = static_cast<std::uint32_t>(t.punkte.size());
        for (std::size_t i = 0; i < innen.punkte.size(); ++i) {
            t.punkte.push_back(innen.punkte[i]);
            t.uv.push_back(innen.uv[i]);
        }
        for (const auto& d : innen.dreiecke) { t.dreiecke.push_back({basis + d[0], basis + d[1], basis + d[2]}); }
        t.dreieckShader.assign(10, "textures/import/kiste");
        t.dreieckShader.resize(14, "textures/import/regal");
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, Regal sichtbar %d\n", r.pinsel.size(), shaderSichtbar(r.pinsel, "textures/import/regal") ? 1 : 0);
        expect("ein Brush (vorher sieben: fuenf Prismen und zwei fuer das Regal)", r.pinsel.size() == 1);
        expect("keine Seite zeigt das Regal (es liegt innen)", !shaderSichtbar(r.pinsel, "textures/import/regal"));
    }
    std::printf("--- OBJBRUSH2: eine Saeule (16 Seiten und Deckel, ohne Boden) ist ein Brush ---\n");
    {
        std::vector<Viereck> v;
        ImportTeil t;
        for (int i = 0; i < 16; ++i) {
            const double a0 = i * 3.14159265358979323846 / 8, a1 = (i + 1) * 3.14159265358979323846 / 8;
            v.push_back({{{32 * std::cos(a0), 32 * std::sin(a0), 0}, {32 * std::cos(a1), 32 * std::sin(a1), 0}, {32 * std::cos(a1), 32 * std::sin(a1), 128},
                          {32 * std::cos(a0), 32 * std::sin(a0), 128}}});
        }
        t = ausVierecken(v, "saeule");
        const auto mitte = static_cast<std::uint32_t>(t.punkte.size());
        t.punkte.push_back({0, 0, 128});
        t.uv.push_back({0, 0});
        for (int i = 0; i < 16; ++i) {
            const auto a = static_cast<std::uint32_t>(t.punkte.size());
            const double a0 = i * 3.14159265358979323846 / 8, a1 = (i + 1) * 3.14159265358979323846 / 8;
            t.punkte.push_back({32 * std::cos(a0), 32 * std::sin(a0), 128});
            t.punkte.push_back({32 * std::cos(a1), 32 * std::sin(a1), 128});
            t.uv.push_back({std::cos(a0) / 2, std::sin(a0) / 2});
            t.uv.push_back({std::cos(a1) / 2, std::sin(a1) / 2});
            t.dreiecke.push_back({mitte, a, a + 1});
        }
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, Achse in %d, Loecher der Huelle %d\n", r.pinsel.size(), brushesAn(r.pinsel, 0, 0, 64), huellenLoecher(t, r.pinsel));
        expect("ein Brush (vorher 17 Prismen)", r.pinsel.size() == 1);
        expect("die Achse liegt im Brush", brushesAn(r.pinsel, 0, 0, 64) == 1);
        expect("die Huelle ist dicht", huellenLoecher(t, r.pinsel) == 0);
    }
    std::printf("--- OBJBRUSH2: zwei Felder eines Atlas auf dem Deckel - die Zelle wird geteilt, jede Seite zeigt ihr Feld ---\n");
    {
        ImportTeil t = ausVierecken(kastenSeiten(64, 0, 64, false), "kiste");
        // das zweite Dreieck des Deckels (0, 2, 3) nutzt ein anderes Feld: uv um 0,5 verschoben
        const auto basis = static_cast<std::uint32_t>(t.punkte.size());
        for (const std::uint32_t k : {0U, 2U, 3U}) {
            t.punkte.push_back(t.punkte[k]);
            t.uv.push_back({t.uv[k][0] + 0.5, t.uv[k][1]});
        }
        t.dreiecke[1] = {basis, basis + 1, basis + 2};
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        double s1 = 0, t1 = 0, s2 = 0, t2 = 0;
        const int n1 = stOben64(r.pinsel, 48, 16, s1, t1), n2 = stOben64(r.pinsel, 16, 48, s2, t2);
        const double f1 = std::max(std::fabs(s1 - 48.0 / 64), std::fabs(t1 - 16.0 / 64)), f2 = std::max(std::fabs(s2 - 16.0 / 64 - 0.5), std::fabs(t2 - 48.0 / 64));
        std::printf("      %zu Brushes, Fehler der st auf Feld 1 %.4f, Feld 2 %.4f\n", r.pinsel.size(), f1, f2);
        expect("hoechstens zwei Brushes", r.pinsel.size() <= 2);
        expect("jedes Dreieck des Deckels zeigt sein Feld", n1 == 1 && n2 == 1 && f1 < 1e-6 && f2 < 1e-6);
        expect("die Huelle ist dicht", huellenLoecher(t, r.pinsel) == 0);
    }
    std::printf("--- OBJBRUSH2: eine einzelne Flaeche bleibt ein Prisma ---\n");
    {
        const ImportTeil t = ausVierecken({{{{0, 0, 0}, {64, 0, 0}, {64, 64, 0}, {0, 64, 0}}}}, "blatt");
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        expect("ein Brush, 8 tief unter der Flaeche", r.pinsel.size() == 1 && brushesAn(r.pinsel, 32, 32, -4) == 1 && brushesAn(r.pinsel, 32, 32, -9) == 0);
    }

    // OBJBRUSH3 T2a (22.11.2026): eine offene Stelle, die nicht am Kasten des Teils liegt (der Fuss einer Saeule ueber dem Sockel, die
    // Enden eines Rohrs), liess alle Zellen auslaufen - dann je Flaeche ein Prisma. Ebene, konvexe Oeffnungen bekommen jetzt einen
    // unsichtbaren Deckel (caulk).
    const auto vieleckSaeule = [](double r, double z0, double z1, double x0, bool deckelOben) {
        std::vector<Viereck> v;
        for (int i = 0; i < 16; ++i) {
            const double a0 = i * 3.14159265358979323846 / 8, a1 = (i + 1) * 3.14159265358979323846 / 8;
            v.push_back({{{x0 + r * std::cos(a0), r * std::sin(a0), z0}, {x0 + r * std::cos(a1), r * std::sin(a1), z0}, {x0 + r * std::cos(a1), r * std::sin(a1), z1},
                          {x0 + r * std::cos(a0), r * std::sin(a0), z1}}});
        }
        ImportTeil t = ausVierecken(v, "saeule");
        if (deckelOben) {
            const auto mitte = static_cast<std::uint32_t>(t.punkte.size());
            t.punkte.push_back({x0, 0, z1});
            t.uv.push_back({x0 / 64.0, 0});
            for (int i = 0; i < 16; ++i) {
                const auto a = static_cast<std::uint32_t>(t.punkte.size());
                const double a0 = i * 3.14159265358979323846 / 8, a1 = (i + 1) * 3.14159265358979323846 / 8;
                t.punkte.push_back({x0 + r * std::cos(a0), r * std::sin(a0), z1});
                t.punkte.push_back({x0 + r * std::cos(a1), r * std::sin(a1), z1});
                t.uv.push_back({(x0 + r * std::cos(a0)) / 64.0, r * std::sin(a0) / 64.0});
                t.uv.push_back({(x0 + r * std::cos(a1)) / 64.0, r * std::sin(a1) / 64.0});
                t.dreiecke.push_back({mitte, a, a + 1});
            }
        }
        return t;
    };
    const auto anhaengen = [](ImportTeil& t, const ImportTeil& x) {
        const auto basis = static_cast<std::uint32_t>(t.punkte.size());
        for (std::size_t i = 0; i < x.punkte.size(); ++i) {
            t.punkte.push_back(x.punkte[i]);
            t.uv.push_back(x.uv[i]);
        }
        for (const auto& d : x.dreiecke) { t.dreiecke.push_back({basis + d[0], basis + d[1], basis + d[2]}); }
    };
    std::printf("--- OBJBRUSH3 T2a: eine Saeule mit offenem Fuss ueber der Unterkante des Teils (daneben ein Wuerfel am Boden) ---\n");
    {
        ImportTeil t = vieleckSaeule(32, 16, 128, 0, true);
        std::vector<Viereck> w = kastenSeiten(8, 0, 8, true);
        for (Viereck& q : w) {
            for (auto& e : q) { e[0] += 64; }
        }
        anhaengen(t, ausVierecken(w, "saeule"));
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, Achse in %d, unter dem Fuss in %d, Loecher der Huelle %d, Deckel %zu von %zu Raendern\n", r.pinsel.size(),
                    brushesAn(r.pinsel, 0, 0, 64), brushesAn(r.pinsel, 0, 0, 8), huellenLoecher(t, r.pinsel), r.zellen.deckel, r.zellen.raender);
        expect("zwei Brushes: die Saeule und der Wuerfel (vorher 18: je Flaeche ein Prisma)", r.pinsel.size() == 2);
        expect("die Achse liegt im Brush", brushesAn(r.pinsel, 0, 0, 64) == 1);
        expect("unter dem offenen Fuss liegt nichts", brushesAn(r.pinsel, 0, 0, 8) == 0 && brushesAn(r.pinsel, 0, 0, 15) == 0);
        expect("die Huelle ist dicht", huellenLoecher(t, r.pinsel) == 0);
        bool deckelUnsichtbar = true;   // die Seite auf z = 16 (der Deckel) ist caulk
        for (const ImportPinsel& b : r.pinsel) {
            for (const ImportSeite& sei : b.seiten) {
                const bool unten = std::fabs(sei.p[0].z - 16) < 1e-6 && std::fabs(sei.p[1].z - 16) < 1e-6 && std::fabs(sei.p[2].z - 16) < 1e-6;
                if (unten && sei.shader != "textures/system/caulk") { deckelUnsichtbar = false; }
            }
        }
        expect("der Deckel ist unsichtbar (caulk)", deckelUnsichtbar);
    }
    std::printf("--- OBJBRUSH3 T2a: ein Rohr mit Wandstaerke ohne Stirnflaechen - die Wand wird voll, das Loch bleibt frei ---\n");
    {
        ImportTeil t = ausVierecken(kastenSeiten(64, 16, 64, false), "rohr");
        t.dreiecke.erase(t.dreiecke.begin(), t.dreiecke.begin() + 2);   // ohne Deckel: aussen offen oben und unten
        // die Innenwand (16 .. 48), nach innen gerichtet, oben und unten offen
        const std::vector<Viereck> innen = {
            {{{16, 16, 16}, {16, 16, 64}, {48, 16, 64}, {48, 16, 16}}}, {{{48, 48, 16}, {48, 48, 64}, {16, 48, 64}, {16, 48, 16}}},
            {{{16, 48, 16}, {16, 48, 64}, {16, 16, 64}, {16, 16, 16}}}, {{{48, 16, 16}, {48, 16, 64}, {48, 48, 64}, {48, 48, 16}}}};
        anhaengen(t, ausVierecken(innen, "rohr"));
        std::vector<Viereck> w = kastenSeiten(8, 0, 8, true);   // ein Wuerfel unten daneben: die Enden liegen nicht am Kasten
        for (Viereck& q : w) {
            for (auto& e : q) { e[0] += 96; }
        }
        anhaengen(t, ausVierecken(w, "rohr"));
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, Wand in %d, Loch in %d, Loecher der Huelle %d, Deckel %zu von %zu Raendern\n", r.pinsel.size(), brushesAn(r.pinsel, 8, 32, 40),
                    brushesAn(r.pinsel, 32, 32, 40), huellenLoecher(t, r.pinsel), r.zellen.deckel, r.zellen.raender);
        expect("hoechstens fuenf Brushes: vier Wandstuecke und der Wuerfel (vorher neun Prismen)", r.pinsel.size() <= 5);
        expect("die Wand ist voll", brushesAn(r.pinsel, 8, 32, 40) == 1 && brushesAn(r.pinsel, 56, 32, 40) == 1);
        expect("das Loch bleibt frei", brushesAn(r.pinsel, 32, 32, 40) == 0);
        expect("die Huelle ist dicht (auch die Innenwand)", huellenLoecher(t, r.pinsel) == 0);
    }
    std::printf("--- OBJBRUSH3 T2a: eine Flaeche im Inneren, die man durch die Oeffnung sieht, behaelt ihre Oeffnung ---\n");
    {
        // eine Saeule mit offenem Fuss ueber dem Boden, darin ein Boden, der nach unten schaut (von unten durch die Oeffnung zu sehen)
        ImportTeil t = vieleckSaeule(32, 16, 128, 0, true);
        anhaengen(t, ausVierecken({{{{-16, -16, 64}, {-16, 16, 64}, {16, 16, 64}, {16, -16, 64}}}}, "saeule"));
        std::vector<Viereck> w = kastenSeiten(8, 0, 8, true);
        for (Viereck& q : w) {
            for (auto& e : q) { e[0] += 64; }
        }
        anhaengen(t, ausVierecken(w, "saeule"));
        const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
        std::printf("      %zu Brushes, Deckel %zu, nicht %d, Loecher der Huelle %d\n", r.pinsel.size(), r.zellen.deckel, r.zellen.deckelNicht, huellenLoecher(t, r.pinsel));
        expect("kein Deckel: die Flaeche waere sonst verdeckt", r.zellen.deckel == 0 && r.zellen.deckelNicht == 2);
        expect("die Huelle ist dicht", huellenLoecher(t, r.pinsel) == 0);
    }

    // OBJBRUSH3 T2b (22.11.2026): "Simplify curved surfaces" - eine gekruemmte offene Flaeche hat je Dreieck eine Ebene und wurde ein
    // Brush je Dreieck. Mit einer Abweichung ueber 0 wird sie vorher vereinfacht; kein Punkt einer sichtbaren Seite liegt weiter als die
    // Abweichung vom Netz, der Rand bleibt genau. 0: dasselbe Ergebnis wie ohne die Einstellung.
    std::printf("--- OBJBRUSH3 T2b: ein Gewoelbe (Kugelkappe von innen, Halbmesser 256, 40 Grad, 992 Dreiecke) mit 0, 1, 2, 4 und 8 Einheiten Abweichung ---\n");
    {
        ImportTeil t;
        t.name = "kappe";
        t.material = "kappe";
        t.hatUv = true;
        const double R = 256, pi = 3.14159265358979323846;
        const int ringe = 17, teile = 32;
        const auto punkt = [&](int i, int j) {
            const double th = 40.0 * pi / 180.0 * i / (ringe - 1), ph = 2 * pi * j / teile;
            return ImportPunkt{R * std::sin(th) * std::cos(ph), R * std::sin(th) * std::sin(ph), R * std::cos(th)};
        };
        t.punkte.push_back(punkt(0, 0));
        t.uv.push_back({0, 0});
        for (int i = 1; i < ringe; ++i) {
            for (int j = 0; j < teile; ++j) {
                const ImportPunkt q = punkt(i, j);
                t.punkte.push_back(q);
                t.uv.push_back({q.x / 64.0, q.y / 64.0});
            }
        }
        const auto idx = [&](int i, int j) { return i == 0 ? 0U : static_cast<std::uint32_t>(1 + (i - 1) * teile + ((j % teile) + teile) % teile); };
        for (int j = 0; j < teile; ++j) { t.dreiecke.push_back({idx(0, 0), idx(1, j + 1), idx(1, j)}); }   // von innen zu sehen
        for (int i = 1; i + 1 < ringe; ++i) {
            for (int j = 0; j < teile; ++j) {
                t.dreiecke.push_back({idx(i, j), idx(i + 1, j + 1), idx(i + 1, j)});
                t.dreiecke.push_back({idx(i, j), idx(i, j + 1), idx(i + 1, j + 1)});
            }
        }
        std::vector<std::array<mess::P, 3>> netz;
        for (const auto& d : t.dreiecke) {
            netz.push_back({mess::P{t.punkte[d[0]].x, t.punkte[d[0]].y, t.punkte[d[0]].z}, mess::P{t.punkte[d[1]].x, t.punkte[d[1]].y, t.punkte[d[1]].z},
                            mess::P{t.punkte[d[2]].x, t.punkte[d[2]].y, t.punkte[d[2]].z}});
        }
        ZerlegOptionen o = opt;
        const TeilErgebnis r0 = teilUmwandeln(t, TeilArt::Pinsel, o);
        std::size_t vorher = r0.pinsel.size();
        std::printf("      0 (exakt): %zu Brushes\n", vorher);
        expect("0: ein Brush je ebenem Viereck (gekruemmt, 512)", r0.pinsel.size() >= 500);
        bool gleich = true;   // 0 ist dasselbe wie die Vorgabe der Optionen
        {
            o.naeherung = 0.0;
            const TeilErgebnis r00 = teilUmwandeln(t, TeilArt::Pinsel, o);
            gleich = r00.pinsel.size() == r0.pinsel.size();
            for (std::size_t i = 0; gleich && i < r0.pinsel.size(); ++i) {
                gleich = r00.pinsel[i].seiten.size() == r0.pinsel[i].seiten.size();
                for (std::size_t k = 0; gleich && k < r0.pinsel[i].seiten.size(); ++k) {
                    const ImportSeite& a = r0.pinsel[i].seiten[k];
                    const ImportSeite& b = r00.pinsel[i].seiten[k];
                    gleich = a.shader == b.shader && std::memcmp(&a.p, &b.p, sizeof(a.p)) == 0 && std::memcmp(&a.st, &b.st, sizeof(a.st)) == 0;
                }
            }
        }
        expect("0 (Vorgabe): Ergebnis Bit fuer Bit wie ohne die Einstellung", gleich);
        for (const double dlt : {1.0, 2.0, 4.0, 8.0}) {
            o.naeherung = dlt;
            const auto t0 = Uhr::now();
            const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, o);
            const double ms = msSeit(t0);
            const mess::Abweichung a = mess::abweichung(netz, r.pinsel, 0.25);
            std::printf("      %.0f: %zu Brushes (%zu Dreiecke), Seiten -> Netz hoechstens %.3f, Netz -> Seiten hoechstens %.3f, %.0f ms\n", dlt, r.pinsel.size(),
                        r.zellen.naeherungDreiecke, a.seiteMax, a.netzMax, ms);
            char was[160];
            std::snprintf(was, sizeof(was), "%.0f: weniger Brushes als bei der naechst kleineren Abweichung", dlt);
            expect(was, r.pinsel.size() < vorher);
            std::snprintf(was, sizeof(was), "%.0f: keine sichtbare Seite weiter als %.0f vom Netz (gemessen alle 0,25)", dlt, dlt);
            expect(was, a.seiteProben > 0 && a.seiteMax <= dlt + 1e-3);
            std::snprintf(was, sizeof(was), "%.0f: kein Punkt des Netzes weiter als %.0f von einer sichtbaren Seite", dlt, dlt);
            expect(was, a.netzFern == 0 && a.netzMax <= dlt + 1e-3);
            vorher = r.pinsel.size();
        }
        expect("8: hoechstens ein Viertel der Brushes von 0", vorher * 4 <= r0.pinsel.size());
    }

    // OBJBRUSH4: Formtreue im exakten Modus. Ein geschlossener Wuerfel (64, je Seite 4 x 4 Vierecke), jeder innere Punkt um -2..2 x 1/64
    // entlang der Normalen verschoben wie das Raster der md3 - viele fast gleiche Ebenen. Bis T2b: Splitter-Zellen halb ausserhalb des Netzes
    // mit Textur, Seiten, deren Ebene hinten() leer schnitt (Keile bis 35 neben dem Wuerfel), verworfene Brushes und caulk auf sichtbaren
    // Flaechen (Loecher). Jetzt: kein Strahl von aussen sieht eine gezeichnete Seite mehr als 0,5 vor oder hinter dem Netz oder dort, wo das
    // Netz nichts zeigt; keine sichtbare Seite weiter als 0,1 vom Netz (ausser Stuecken schmaler als 0,05).
    // OBJBRUSH5: und jeder Brush kommt so in der Karte an (bis T2b verwarf importEinfuegen 3 bis 14 Splitter je Kiste wortlos, die Messung
    // zaehlte sie mit), kein struktureller, dem q3map2 weniger als 4 Seiten laesst ("ignoring malformed structural brush"), keine
    // Ebenenpunkte jenseits der Welt (OBJBRUSH4: bis 131072 - der Kasten aus den Punkten lag jenseits der Welt, "leaked").
    {
        std::printf("  Formtreue: geschlossene Kiste mit fast gleichen Ebenen (Raster 1/64)\n");
        for (int saat = 1; saat <= 6; ++saat) {
            ImportTeil t;
            t.name = "kiste";
            t.material = "stein";
            std::map<std::array<long long, 3>, std::uint32_t> index;
            std::uint64_t zufall = 0x9E3779B97F4A7C15ULL * static_cast<std::uint64_t>(saat);
            const double h = 32.0;
            const int n = 4;
            for (int achse = 0; achse < 3; ++achse) {
                for (const int vz : {-1, 1}) {
                    const int u = (achse + 1) % 3, v = (achse + 2) % 3;
                    std::vector<std::vector<std::uint32_t>> gitter(n + 1, std::vector<std::uint32_t>(n + 1));
                    for (int i = 0; i <= n; ++i) {
                        for (int j = 0; j <= n; ++j) {
                            double q[3] = {0, 0, 0};
                            q[achse] = vz * h;
                            q[u] = -h + 2 * h * i / n;
                            q[v] = -h + 2 * h * j / n;
                            const std::array<long long, 3> k = {std::llround(q[0] * 64), std::llround(q[1] * 64), std::llround(q[2] * 64)};
                            auto it = index.find(k);
                            if (it == index.end()) {
                                int amRand = 0;
                                for (const double x : q) { amRand += std::fabs(std::fabs(x) - h) < 1e-9 ? 1 : 0; }
                                zufall = zufall * 6364136223846793005ULL + 1442695040888963407ULL;
                                const double wackeln = amRand > 1 ? 0.0 : static_cast<double>(static_cast<int>((zufall >> 33) % 5) - 2) / 64.0;
                                q[achse] += vz * wackeln;
                                it = index.emplace(k, static_cast<std::uint32_t>(t.punkte.size())).first;
                                t.punkte.push_back({q[0], q[1], q[2]});
                            }
                            gitter[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = it->second;
                        }
                    }
                    for (std::size_t i = 0; i < static_cast<std::size_t>(n); ++i) {
                        for (std::size_t j = 0; j < static_cast<std::size_t>(n); ++j) {
                            const std::uint32_t qa = gitter[i][j], qb = gitter[i + 1][j], qc = gitter[i + 1][j + 1], qd = gitter[i][j + 1];
                            if (vz > 0) {
                                t.dreiecke.push_back({qa, qb, qc});
                                t.dreiecke.push_back({qa, qc, qd});
                            } else {
                                t.dreiecke.push_back({qa, qc, qb});
                                t.dreiecke.push_back({qa, qd, qc});
                            }
                        }
                    }
                }
            }
            std::vector<std::array<mess::P, 3>> netz;
            for (const auto& d : t.dreiecke) {
                netz.push_back({mess::P{t.punkte[d[0]].x, t.punkte[d[0]].y, t.punkte[d[0]].z}, mess::P{t.punkte[d[1]].x, t.punkte[d[1]].y, t.punkte[d[1]].z},
                                mess::P{t.punkte[d[2]].x, t.punkte[d[2]].y, t.punkte[d[2]].z}});
            }
            const TeilErgebnis r = teilUmwandeln(t, TeilArt::Pinsel, opt);
            const mess::Ergebnis e = mess::auswerten(netz, r.pinsel, 64);
            const mess::Abweichung a = mess::abweichung(netz, r.pinsel, 0.25);
            std::printf("    Saat %d: %zu Brushes, geschlossen %d | Strahlen %zu: Brush spaeter %zu, frueher %zu, nur Netz %zu, nur Brushes %zu | "
                        "sichtbare Seiten -> Netz hoechstens %.3f (ohne Stuecke schmaler als 0,05: %.3f)\n",
                        saat, r.pinsel.size(), r.geschlossen ? 1 : 0, e.bildStrahlen, e.bildSpaeter, e.bildFrueher, e.bildNurNetz, e.bildNurPinsel, a.seiteMax,
                        a.seiteMaxBreit);
            char was[200];
            std::snprintf(was, sizeof(was), "Saat %d: kein Strahl sieht eine gezeichnete Seite mehr als 0,5 vor dem Netz oder wo das Netz nichts zeigt", saat);
            expect(was, r.geschlossen && e.bildFrueher == 0 && e.bildNurPinsel == 0);
            std::snprintf(was, sizeof(was), "Saat %d: kein Strahl sieht durch caulk oder ein Loch mehr als 0,5 hinter das Netz", saat);
            expect(was, e.bildSpaeter == 0 && e.bildNurNetz * 2000 <= e.bildStrahlen);
            std::snprintf(was, sizeof(was), "Saat %d: keine sichtbare Seite weiter als 0,1 vom Netz (ausser Stuecken schmaler als 0,05)", saat);
            expect(was, a.seiteProben > 0 && a.seiteMaxBreit <= 0.1);
            const mess::Einfuegen ein = mess::einfuegenPruefen(r.pinsel);
            std::printf("    Saat %d: im Editor %zu von %zu (weggelassen %zu), q3map2 strukturell unter 4 Seiten %zu (detail %zu), Ebenenpunkte jenseits 65536: %zu\n",
                        saat, ein.editor, ein.erzeugt, r.zellen.unbaubar, ein.q3unter4, r.zellen.q3detail, ein.fern);
            std::snprintf(was, sizeof(was), "Saat %d: jeder Brush kommt im Editor an, jeder strukturelle hat fuer q3map2 4 Seiten und 0,1 Dicke, Punkte in der Welt", saat);
            expect(was, ein.editor == ein.erzeugt && ein.q3unter4 == 0 && ein.q3duenn == 0 && ein.fern == 0);
            // OBJBRUSH7: und so, wie die .map ihn schreibt (nur Seiten mit Wicklung im Editor) und q3map2 ihn liest: bis rc614 fehlten
            // Seiten, deren Normale eine andere bis 0,001 gleich hat (plane_unique) - der Brush ragte in der .map heraus, bis an den Weltrand
            const std::vector<ImportPinsel> wl = mess::wiederGelesen({r});
            std::size_t offen = 0;
            for (const ImportPinsel& ip : wl) { offen += mess::koerperAus(ip).offen ? 1 : 0; }
            const mess::Ergebnis ew = mess::auswerten(netz, wl, 64);
            std::printf("    Saat %d: wieder gelesen %zu Brushes, offen %zu | Strahlen %zu: Brush spaeter %zu, frueher %zu, nur Netz %zu, nur Brushes %zu\n", saat,
                        wl.size(), offen, ew.bildStrahlen, ew.bildSpaeter, ew.bildFrueher, ew.bildNurNetz, ew.bildNurPinsel);
            std::snprintf(was, sizeof(was), "Saat %d: die wieder gelesene .map hat jeden Brush, keinen bis an den Weltrand und keine Seite vor dem Netz", saat);
            expect(was, wl.size() == r.pinsel.size() && offen == 0 && ew.bildFrueher == 0 && ew.bildNurPinsel == 0 && ew.bildSpaeter == 0 &&
                            ew.bildNurNetz * 2000 <= ew.bildStrahlen);
        }
    }

    std::printf("%s (%d Fehler)\n", g_fehler == 0 ? "OK" : "FEHLER", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
