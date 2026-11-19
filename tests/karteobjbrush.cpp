// karteobjbrush.cpp - OBJBRUSH (19.11.2026): "Import geometry as brushes" an ganzen Karten (ctest karte_objbrush)
//
// Die Faelle stellen nach, was eine aus einem Spiel geholte Stadtkarte zeigte (die Karte selbst liegt nicht im Repo):
// grosse ebene Flaechen aus tausenden Dreiecken, Kacheln mit Texturkoordinaten aus einem Atlas (jede Kachel nutzt dasselbe
// Feld des Bilds - an der gemeinsamen Kante springt die Abbildung).
//
// "karteobjbrush tempo <n> [loecher]" misst nur die Umwandlung eines Bodens aus n x n Kacheln (fuer den Vergleich vorher/nachher).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "bhed/image.h"
#include "bhed/karte/geometrieimport.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/kartenformat.h"
#include "bhed/karte/pinsel.h"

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
}  // namespace

int main(int argc, char** argv) {
    if (argc > 2 && std::strcmp(argv[1], "tempo") == 0) { return tempo(std::atoi(argv[2]), argc > 3); }
    ZerlegOptionen opt;
    opt.shaderVorsatz = "textures/import/";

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

    std::printf("%s (%d Fehler)\n", g_fehler == 0 ? "OK" : "FEHLER", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
