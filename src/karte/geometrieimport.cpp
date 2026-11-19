// geometrieimport.cpp - Karten-Editor, Stufe 9 Punkt 2: Geometrie zu Brushes (siehe geometrieimport.h)
//
// Portiert aus q3map2 (NRC 20260114): Regeln aus brush.cpp (CreateBrushWindings) und
// facebsp.cpp (SelectSplitPlaneNum), neu geschrieben.
//
//   Copyright (C) 1999-2006 Id Software, Inc. and contributors.
//   This program is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free Software
//   Foundation; either version 2 of the License, or (at your option) any later
//   version (LICENSE).
#include "bhed/karte/geometrieimport.h"

#include "bhed/image.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/modellimport.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/rueckgaengig.h"
#include "bhed/karte/texdef.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <tuple>
#include <unordered_map>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <assimp/DefaultIOSystem.h>
#include <assimp/IOStream.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace bhed::karte {

namespace {

struct V {
    double x = 0, y = 0, z = 0;
};
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double len(V a) { return std::sqrt(dot(a, a)); }
V norm(V a) {
    const double l = len(a);
    return l > 0 ? a * (1.0 / l) : V{};
}
V vonP(const ImportPunkt& p) { return {p.x, p.y, p.z}; }
ImportPunkt zuP(V v) { return {v.x, v.y, v.z}; }

constexpr double kEps = 0.01;      // Ebenen-Abstand (q3map2 ON_EPSILON 0.1 - feiner, die Netze sind genau)
constexpr double kGross = 131072;  // Kasten fuer CreateBrushWindings (MAX_WORLD_COORD * 2)
// OBJBRUSH: zwei Dreiecke haben dieselbe Abbildung der Texturkoordinaten, wenn die st des einen, aus dem anderen fortgesetzt, hoechstens
// so weit danebenliegen - ein Achtel Texel eines Bilds von 256 (Dateien runden st auf sechs Stellen, Atlasfelder liegen mindestens ein
// halbes Texel auseinander)
constexpr double kStGleich = 1.0 / 2048.0;

struct Ebene {
    V n;
    double d = 0;
    int quelle = -1;   // Index der Netz-Ebene, deren Flaeche hier liegt (-1: keine = caulk)
};

double abst(const Ebene& e, V p) { return dot(e.n, p) - e.d; }

// OBJBRUSH: eine gerichtete Kante an ihrer Lage (auf 1/1000, wie das Verschweissen in vorbereiten)
std::array<long long, 6> kantenLage(V von, V nach) {
    return {std::llround(von.x * 1000), std::llround(von.y * 1000), std::llround(von.z * 1000),
            std::llround(nach.x * 1000), std::llround(nach.y * 1000), std::llround(nach.z * 1000)};
}

using Wind = std::vector<V>;

// ClipWindingEpsilon: die Seite hinter der Ebene behalten
Wind hinten(const Wind& w, const Ebene& e) {
    Wind r;
    const std::size_t n = w.size();
    for (std::size_t i = 0; i < n; ++i) {
        const V a = w[i];
        const V b = w[(i + 1) % n];
        const double da = abst(e, a);
        const double db = abst(e, b);
        if (da <= kEps) { r.push_back(a); }
        if ((da < -kEps && db > kEps) || (da > kEps && db < -kEps)) { r.push_back(a + (b - a) * (da / (da - db))); }
    }
    return r;
}

void teilen(const Wind& w, const Ebene& e, Wind& vorn, Wind& hint) {
    vorn.clear();
    hint.clear();
    const std::size_t n = w.size();
    for (std::size_t i = 0; i < n; ++i) {
        const V a = w[i];
        const V b = w[(i + 1) % n];
        const double da = abst(e, a);
        const double db = abst(e, b);
        if (da >= -kEps) { vorn.push_back(a); }
        if (da <= kEps) { hint.push_back(a); }
        if ((da < -kEps && db > kEps) || (da > kEps && db < -kEps)) {
            const V m = a + (b - a) * (da / (da - db));
            vorn.push_back(m);
            hint.push_back(m);
        }
    }
}

double flaeche(const Wind& w, V n) {
    V s{};
    for (std::size_t i = 1; i + 1 < w.size(); ++i) { s = s + cross(w[i] - w[0], w[i + 1] - w[0]); }
    return 0.5 * dot(s, n);
}

// BaseWindingForPlane
Wind grundWindung(const Ebene& e) {
    const V hoch = std::fabs(e.n.z) < 0.9 ? V{0, 0, 1} : V{1, 0, 0};
    const V u = norm(cross(hoch, e.n));
    const V v = cross(e.n, u);
    const V c = e.n * e.d;
    return {c + (u * -1 + v * -1) * kGross, c + (u + v * -1) * kGross, c + (u + v) * kGross, c + (u * -1 + v) * kGross};
}

// Die Netz-Daten eines Teils: geschweisste Punkte, Dreiecke, Ebenen
struct Daten {
    std::vector<V> p;
    std::vector<std::array<double, 2>> uv;
    std::vector<std::array<std::uint32_t, 3>> tri;   // geschweisst (Position)
    std::vector<std::array<std::uint32_t, 3>> triUv; // Original-Indizes (uv)
    std::vector<std::size_t> triQuelle;              // ASEB: das Dreieck in ImportTeil::dreiecke (dreieckShader)
    std::vector<int> triEbene;
    std::vector<Ebene> ebenen;
    std::vector<int> gegen;   // die entgegengesetzte Ebene (-1)
};

Daten vorbereiten(const ImportTeil& t) {
    Daten d;
    std::map<std::tuple<long long, long long, long long>, std::uint32_t> weld;
    std::vector<std::uint32_t> neu(t.punkte.size());
    for (std::size_t i = 0; i < t.punkte.size(); ++i) {
        const auto k = std::make_tuple(std::llround(t.punkte[i].x * 1000), std::llround(t.punkte[i].y * 1000), std::llround(t.punkte[i].z * 1000));
        const auto it = weld.find(k);
        if (it != weld.end()) {
            neu[i] = it->second;
        } else {
            neu[i] = static_cast<std::uint32_t>(d.p.size());
            weld.emplace(k, neu[i]);
            d.p.push_back(vonP(t.punkte[i]));
        }
    }
    d.uv = t.uv;
    std::map<std::tuple<long long, long long, long long, long long>, int> ebIndex;
    const auto schluessel = [](V n, double dd) {
        return std::make_tuple(std::llround(n.x * 1e4), std::llround(n.y * 1e4), std::llround(n.z * 1e4), std::llround(dd * 16));
    };
    for (std::size_t q = 0; q < t.dreiecke.size(); ++q) {
        const auto& tr = t.dreiecke[q];
        if (tr[0] >= t.punkte.size() || tr[1] >= t.punkte.size() || tr[2] >= t.punkte.size()) { continue; }
        const std::array<std::uint32_t, 3> w = {neu[tr[0]], neu[tr[1]], neu[tr[2]]};
        if (w[0] == w[1] || w[1] == w[2] || w[0] == w[2]) { continue; }
        const V a = d.p[w[0]];
        const V n = cross(d.p[w[1]] - a, d.p[w[2]] - a);
        if (len(n) < 1e-6) { continue; }
        const V nn = norm(n);
        const double dd = dot(nn, a);
        const auto k = schluessel(nn, dd);
        int idx = 0;
        if (const auto it = ebIndex.find(k); it != ebIndex.end()) {
            idx = it->second;
        } else {
            idx = static_cast<int>(d.ebenen.size());
            ebIndex.emplace(k, idx);
            d.ebenen.push_back({nn, dd, idx});
        }
        d.tri.push_back(w);
        d.triUv.push_back(tr);
        d.triQuelle.push_back(q);
        d.triEbene.push_back(idx);
    }
    d.gegen.assign(d.ebenen.size(), -1);
    for (std::size_t i = 0; i < d.ebenen.size(); ++i) {
        const Ebene& e = d.ebenen[i];
        if (const auto it = ebIndex.find(schluessel(e.n * -1, -e.d)); it != ebIndex.end()) { d.gegen[i] = it->second; }
    }
    return d;
}

bool geschlossenDaten(const Daten& d) {
    if (d.tri.empty()) { return false; }
    std::map<std::pair<std::uint32_t, std::uint32_t>, int> kanten;
    for (const auto& t : d.tri) {
        for (int i = 0; i < 3; ++i) { ++kanten[{t[static_cast<std::size_t>(i)], t[static_cast<std::size_t>((i + 1) % 3)]}]; }
    }
    for (const auto& [k, n] : kanten) {
        if (n != 1) { return false; }
        const auto g = kanten.find({k.second, k.first});
        if (g == kanten.end() || g->second != 1) { return false; }
    }
    return true;
}

// Punkt in einem konvexen Polygon (auf dessen Ebene, Normale n)
bool innen(const Wind& w, V n, V q) {
    for (std::size_t i = 0; i < w.size(); ++i) {
        const V a = w[i];
        const V b = w[(i + 1) % w.size()];
        if (dot(cross(b - a, q - a), n) < -kEps) { return false; }
    }
    return true;
}

// st an einem Punkt der Dreiecksebene (affin aus dem Dreieck fortgesetzt)
std::array<double, 2> stAn(const Daten& d, std::size_t tri, V q) {
    const auto& w = d.tri[tri];
    const auto& o = d.triUv[tri];
    const V a = d.p[w[0]], b = d.p[w[1]], c = d.p[w[2]];
    const V e0 = b - a, e1 = c - a, e2 = q - a;
    const double d00 = dot(e0, e0), d01 = dot(e0, e1), d11 = dot(e1, e1), d20 = dot(e2, e0), d21 = dot(e2, e1);
    const double den = d00 * d11 - d01 * d01;
    if (std::fabs(den) < 1e-12) { return {0, 0}; }
    const double v = (d11 * d20 - d01 * d21) / den;
    const double ww = (d00 * d21 - d01 * d20) / den;
    const double u = 1.0 - v - ww;
    const auto& ua = d.uv[o[0]];
    const auto& ub = d.uv[o[1]];
    const auto& uc = d.uv[o[2]];
    return {u * ua[0] + v * ub[0] + ww * uc[0], u * ua[1] + v * ub[1] + ww * uc[1]};
}

struct Bauer {
    const Daten& d;
    const ImportTeil& t;
    std::vector<std::vector<std::size_t>> triJeEbene;
    std::vector<ImportPinsel> aus;
    std::string shader;   // Material bzw. clip
    std::vector<std::string> triShader;   // ASEB: je Dreieck (d.tri) der Shader seiner Modellflaeche (leer: shader)
    std::string caulk;
    bool alleClip = false;
    std::size_t knoten = 0;
    std::size_t grenze = 0;
    bool abgebrochen = false;
    const ImportUmgebung* umgebung = nullptr;   // OBJBRUSH: Gehrung der Prismen (prismen)

    // Ein Brush aus Halbraeumen: Windungen (CreateBrushWindings), leere Seiten weg. triFest: das Dreieck, dessen Flaeche die Seiten
    // mit einer Netz-Ebene tragen (prismen kennt es); sonst wird es unter den Dreiecken der Ebene gesucht
    void pinselAusEbenen(const std::vector<Ebene>& eb, std::size_t triFest = static_cast<std::size_t>(-1)) {
        ImportPinsel pin;
        for (std::size_t i = 0; i < eb.size(); ++i) {
            Wind w = grundWindung(eb[i]);
            for (std::size_t j = 0; j < eb.size() && w.size() >= 3; ++j) {
                if (j != i) { w = hinten(w, eb[j]); }
            }
            if (w.size() < 3 || flaeche(w, eb[i].n) < 0.01) { continue; }
            // doppelte Ebene (gleiche Normale und Abstand) nur einmal
            bool doppelt = false;
            for (std::size_t j = 0; j < i; ++j) {
                if (dot(eb[j].n, eb[i].n) > 1 - 1e-9 && std::fabs(eb[j].d - eb[i].d) < 1e-6) { doppelt = true; }
            }
            if (doppelt) { continue; }
            ImportSeite s;
            const std::size_t k = w.size();
            const V a = w[0], b = w[k / 3 == 0 ? 1 : k / 3], c = w[(2 * k) / 3 == k / 3 ? k - 1 : (2 * k) / 3];
            s.p = {zuP(a), zuP(c), zuP(b)};   // (p2-p0) x (p1-p0) = (b-a) x (c-a) = n
            s.shader = caulk;
            if (eb[i].quelle >= 0 && static_cast<std::size_t>(eb[i].quelle) < triJeEbene.size()) {
                // eine Netz-Flaeche dieser Ebene, die die Seite ueberdeckt
                V mitte{};
                for (const V& q : w) { mitte = mitte + q; }
                mitte = mitte * (1.0 / static_cast<double>(w.size()));
                std::size_t treffer = triFest;
                for (std::size_t tr : triJeEbene[static_cast<std::size_t>(eb[i].quelle)]) {
                    if (treffer != static_cast<std::size_t>(-1)) { break; }
                    const auto& ti = d.tri[tr];
                    const Wind dw = {d.p[ti[0]], d.p[ti[1]], d.p[ti[2]]};
                    const V tm = (dw[0] + dw[1] + dw[2]) * (1.0 / 3.0);
                    if (innen(dw, eb[i].n, mitte) || innen(w, eb[i].n, tm)) {
                        treffer = tr;
                        break;
                    }
                }
                if (treffer != static_cast<std::size_t>(-1)) {
                    s.shader = alleClip || triShader.empty() ? shader : triShader[treffer];
                    if (t.hatUv && !alleClip) {
                        const std::array<V, 3> pp = {a, c, b};
                        for (std::size_t m = 0; m < 3; ++m) {
                            const auto st = stAn(d, treffer, pp[m]);
                            s.st[m] = {st[0], st[1], 0};
                        }
                        s.uvGesetzt = true;
                    }
                }
            }
            if (alleClip) { s.shader = shader; }
            pin.seiten.push_back(std::move(s));
        }
        if (pin.seiten.size() >= 4) { aus.push_back(std::move(pin)); }
    }

    struct Poly {
        Wind w;
        int ebene;
    };

    // Solid-Leaf-BSP: festes Blatt = konvexer Brush
    void bsp(std::vector<Poly> polys, std::vector<Ebene>& pfad, std::vector<char>& benutzt) {
        if (abgebrochen) { return; }
        if (++knoten > grenze * 64 + 4096 || aus.size() > grenze) {
            abgebrochen = true;
            return;
        }
        // SelectSplitPlaneNum: Kandidaten aus den noch nicht benutzten Ebenen
        std::vector<int> kand;
        for (const Poly& p : polys) {
            if (!benutzt[static_cast<std::size_t>(p.ebene)] && std::find(kand.begin(), kand.end(), p.ebene) == kand.end()) { kand.push_back(p.ebene); }
        }
        if (kand.empty()) { return; }   // nur Rand-Flaechen: leeres Blatt
        int best = kand.front();
        long long bestWert = -1;
        const std::size_t schritt = std::max<std::size_t>(1, kand.size() / 24);
        for (std::size_t ci = 0; ci < kand.size(); ci += schritt) {
            const Ebene& e = d.ebenen[static_cast<std::size_t>(kand[ci])];
            long long vorn = 0, hint = 0, split = 0;
            for (const Poly& p : polys) {
                bool v = false, h = false;
                for (const V& q : p.w) {
                    const double a = abst(e, q);
                    if (a > kEps) { v = true; }
                    if (a < -kEps) { h = true; }
                }
                if (v && h) {
                    ++split;
                } else if (v) {
                    ++vorn;
                } else if (h) {
                    ++hint;
                }
            }
            long long wert = 5 * split + std::llabs(vorn - hint);
            const bool axial = std::fabs(e.n.x) > 0.9999 || std::fabs(e.n.y) > 0.9999 || std::fabs(e.n.z) > 0.9999;
            if (!axial) { wert += 5; }   // q3map2: axiale Ebenen bevorzugt
            if (bestWert < 0 || wert < bestWert) {
                bestWert = wert;
                best = kand[ci];
            }
        }
        const Ebene s = d.ebenen[static_cast<std::size_t>(best)];
        std::vector<Poly> vorn, hint;
        for (Poly& p : polys) {
            if (p.ebene == best) {
                vorn.push_back(std::move(p));   // gleich ausgerichtet auf dem Teiler: Rand der Vorderseite
                continue;
            }
            if (d.gegen[static_cast<std::size_t>(best)] == p.ebene) {
                hint.push_back(std::move(p));   // entgegengesetzt: Rand der Rueckseite
                continue;
            }
            Wind a, b;
            teilen(p.w, s, a, b);
            const bool av = a.size() >= 3 && std::fabs(flaeche(a, d.ebenen[static_cast<std::size_t>(p.ebene)].n)) > 1e-4;
            const bool bv = b.size() >= 3 && std::fabs(flaeche(b, d.ebenen[static_cast<std::size_t>(p.ebene)].n)) > 1e-4;
            bool ganzVorn = true, ganzHinten = true;
            for (const V& q : p.w) {
                const double x = abst(s, q);
                if (x < -kEps) { ganzVorn = false; }
                if (x > kEps) { ganzHinten = false; }
            }
            if (ganzVorn) {
                vorn.push_back(std::move(p));
            } else if (ganzHinten) {
                hint.push_back(std::move(p));
            } else {
                if (av) { vorn.push_back({std::move(a), p.ebene}); }
                if (bv) { hint.push_back({std::move(b), p.ebene}); }
            }
        }
        polys.clear();
        const std::size_t g = static_cast<std::size_t>(d.gegen[static_cast<std::size_t>(best)]);
        const char altS = benutzt[static_cast<std::size_t>(best)];
        const char altG = d.gegen[static_cast<std::size_t>(best)] >= 0 ? benutzt[g] : 0;
        benutzt[static_cast<std::size_t>(best)] = 1;
        if (d.gegen[static_cast<std::size_t>(best)] >= 0) { benutzt[g] = 1; }
        // Rueckseite: ohne Flaechen fest
        Ebene hs = s;
        hs.quelle = best;
        pfad.push_back(hs);
        if (hint.empty()) {
            pinselAusEbenen(pfad);
        } else {
            bsp(std::move(hint), pfad, benutzt);
        }
        pfad.pop_back();
        // Vorderseite: ohne Flaechen leer
        if (!vorn.empty()) {
            Ebene vs{s.n * -1, -s.d, d.gegen[static_cast<std::size_t>(best)]};
            pfad.push_back(vs);
            bsp(std::move(vorn), pfad, benutzt);
            pfad.pop_back();
        }
        benutzt[static_cast<std::size_t>(best)] = altS;
        if (d.gegen[static_cast<std::size_t>(best)] >= 0) { benutzt[g] = altG; }
    }

    // Offene Netze: planare, konvexe Flaechen als Prisma nach hinten.
    // OBJBRUSH (19.11.2026): die Dreiecke einer Ebene werden ueber ihre gemeinsamen Kanten zusammengelegt (je Kante der Nachbar aus
    // einer Tabelle) statt ueber alle Paare von Vielecken mit Neubeginn nach jedem Treffer - das wuchs mit der dritten Potenz der
    // Dreiecke einer Ebene (der Boden einer Stadtkarte, 8000 Dreiecke mit Luecken fuer die Haeuser: 218 s). Zusammen kommt nur, was
    // eine Brush-Seite zeigen kann: derselbe Shader und dieselbe affine Abbildung der Texturkoordinaten - Kacheln aus einem Atlas
    // nutzen je ein Feld des Bilds, an der Kachelkante springt die Abbildung (vorher bekam die ganze Flaeche die Abbildung EINES
    // Dreiecks, daneben lag das falsche Feld). Clip-Brushes tragen keine Textur, dort zaehlt nur die Form.
    void prismen(double dicke) {
        struct Vieleck {
            std::vector<std::uint32_t> p;   // Punkte (geschweisst), Umlauf wie die Dreiecke
            std::size_t tri = 0;            // ein Dreieck des Vielecks: gibt Shader und Abbildung
            bool lebt = true;
            std::vector<std::size_t> mitglieder;   // alle Dreiecke des Vielecks (ihre Kanten bilden seinen Rand: Gehrung)
        };
        const auto kante = [](std::uint32_t von, std::uint32_t nach) { return (static_cast<std::uint64_t>(von) << 32U) | nach; };
        // dieselbe Abbildung: die st der Ecken von b, aus a affin fortgesetzt, treffen die von b
        const auto vereinbar = [&](std::size_t a, std::size_t b) {
            if (alleClip) { return true; }
            if (!triShader.empty() && triShader[a] != triShader[b]) { return false; }
            if (!t.hatUv) { return true; }
            // bis auf ganze Wiederholungen des Bilds (dieselbe fuer alle drei Ecken): Kacheln, deren st je Kachel bei 0 neu beginnen
            double ganzS = 0, ganzT = 0;
            for (std::size_t k = 0; k < 3; ++k) {
                const std::array<double, 2> soll = stAn(d, a, d.p[d.tri[b][k]]);
                const std::array<double, 2>& ist = d.uv[d.triUv[b][k]];
                if (k == 0) {
                    ganzS = std::round(soll[0] - ist[0]);
                    ganzT = std::round(soll[1] - ist[1]);
                }
                if (std::fabs(soll[0] - ist[0] - ganzS) > kStGleich || std::fabs(soll[1] - ist[1] - ganzT) > kStGleich) { return false; }
            }
            return true;
        };
        for (std::size_t e = 0; e < d.ebenen.size(); ++e) {
            const Ebene& eb = d.ebenen[e];
            std::vector<Vieleck> v;
            std::unordered_map<std::uint64_t, std::size_t> besitzer;   // gerichtete Kante -> Vieleck (die erste, liegt ein Dreieck doppelt)
            v.reserve(triJeEbene[e].size());
            for (const std::size_t tr : triJeEbene[e]) {
                Vieleck x;
                x.p = {d.tri[tr][0], d.tri[tr][1], d.tri[tr][2]};
                x.tri = tr;
                x.mitglieder = {tr};
                for (std::size_t k = 0; k < 3; ++k) { besitzer.emplace(kante(x.p[k], x.p[(k + 1) % 3]), v.size()); }
                v.push_back(std::move(x));
            }
            const auto kantenWeg = [&](std::size_t i) {
                const std::vector<std::uint32_t>& q = v[i].p;
                for (std::size_t k = 0; k < q.size(); ++k) {
                    const auto it = besitzer.find(kante(q[k], q[(k + 1) % q.size()]));
                    if (it != besitzer.end() && it->second == i) { besitzer.erase(it); }
                }
            };
            // jedes Vieleck waechst ueber seine Kanten, bis kein Nachbar mehr passt (vereinbar und zusammen konvex)
            std::vector<std::size_t> schlange;
            for (std::size_t i = v.size(); i-- > 0;) { schlange.push_back(i); }
            while (!schlange.empty()) {
                const std::size_t i = schlange.back();
                schlange.pop_back();
                if (!v[i].lebt) { continue; }
                bool gewachsen = false;
                for (std::size_t ai = 0; ai < v[i].p.size() && !gewachsen; ++ai) {
                    const std::vector<std::uint32_t>& A = v[i].p;
                    const std::uint32_t a0 = A[ai], a1 = A[(ai + 1) % A.size()];
                    const auto it = besitzer.find(kante(a1, a0));
                    if (it == besitzer.end() || it->second == i || !v[it->second].lebt) { continue; }
                    const std::size_t j = it->second;
                    const std::vector<std::uint32_t>& B = v[j].p;
                    std::size_t bi = 0;
                    while (bi < B.size() && !(B[bi] == a1 && B[(bi + 1) % B.size()] == a0)) { ++bi; }
                    if (bi == B.size() || !vereinbar(v[i].tri, v[j].tri)) { continue; }
                    std::vector<std::uint32_t> m;
                    for (std::size_t k = 0; k < A.size(); ++k) { m.push_back(A[(ai + 1 + k) % A.size()]); }   // a1 ... a0
                    for (std::size_t k = 2; k < B.size(); ++k) { m.push_back(B[(bi + k) % B.size()]); }       // ohne a0, a1
                    // Kollineare Punkte weg, dann konvex?
                    bool konvex = m.size() >= 3;
                    std::vector<std::uint32_t> r;
                    for (std::size_t k = 0; k < m.size(); ++k) {
                        const V p0 = d.p[m[(k + m.size() - 1) % m.size()]], p1 = d.p[m[k]], p2 = d.p[m[(k + 1) % m.size()]];
                        const double c = dot(cross(p1 - p0, p2 - p1), eb.n);
                        if (c < -1e-6) { konvex = false; }
                        if (c > 1e-6) { r.push_back(m[k]); }
                    }
                    if (!konvex || r.size() < 3) { continue; }
                    kantenWeg(i);
                    kantenWeg(j);
                    v[j].lebt = false;
                    v[i].mitglieder.insert(v[i].mitglieder.end(), v[j].mitglieder.begin(), v[j].mitglieder.end());
                    v[j].mitglieder.clear();
                    v[i].p = std::move(r);
                    for (std::size_t k = 0; k < v[i].p.size(); ++k) { besitzer.emplace(kante(v[i].p[k], v[i].p[(k + 1) % v[i].p.size()]), i); }
                    gewachsen = true;
                }
                if (gewachsen) { schlange.push_back(i); }
            }
            for (const Vieleck& x : v) {
                if (!x.lebt) { continue; }
                std::vector<Ebene> pr;
                Ebene oben = eb;
                oben.quelle = static_cast<int>(e);
                pr.push_back(oben);
                pr.push_back({eb.n * -1, -(eb.d - dicke), -1});
                for (std::size_t k = 0; k < x.p.size(); ++k) {
                    const V a = d.p[x.p[k]], b = d.p[x.p[(k + 1) % x.p.size()]];
                    V no = norm(cross(b - a, eb.n));
                    // Gehrung: liegt jenseits der ganzen Kante genau eine Flaeche, die nach hinten wegknickt (Aussenkante), steht die
                    // Seite auf der Winkelhalbierenden - das Prisma des Nachbarn tut dasselbe, beide stossen aneinander statt sich im
                    // Eck zu schneiden. Die Kante eines zusammengelegten Vielecks besteht aus den Kanten seiner Dreiecke (kollineare
                    // Punkte sind weg): jedes Stueck muss denselben Nachbarn haben. Innenkanten (die Prismen laufen auseinander),
                    // Nachbarn in derselben Ebene, offene Raender, Messerkanten und Kanten mit mehreren Nachbarn bleiben senkrecht.
                    const V ab = b - a;
                    const double lab = len(ab);
                    if (umgebung != nullptr && lab > 1e-9) {
                        bool einig = true;
                        int stuecke = 0;
                        V nachbar{};
                        for (std::size_t mi = 0; mi < x.mitglieder.size() && einig; ++mi) {
                            const auto& dr = d.tri[x.mitglieder[mi]];
                            for (std::size_t s = 0; s < 3 && einig; ++s) {
                                const V u = d.p[dr[s]], w = d.p[dr[(s + 1) % 3]];
                                if (len(cross(u - a, ab)) > 1e-3 * lab || len(cross(w - a, ab)) > 1e-3 * lab) { continue; }   // nicht auf der Kante
                                const double tu = dot(u - a, ab) / (lab * lab), tw = dot(w - a, ab) / (lab * lab);
                                if (tu < -1e-6 || tw > 1.0 + 1e-6 || tw <= tu) { continue; }
                                int zahl = 0;
                                V n2{};
                                if (const auto it = umgebung->kanten.find(kantenLage(w, u)); it != umgebung->kanten.end()) {
                                    for (const std::array<double, 3>& q : it->second) {
                                        const V nq{q[0], q[1], q[2]};
                                        if (dot(nq, eb.n) > 0.999) { continue; }   // dieselbe Ebene (eine andere Kachel)
                                        ++zahl;
                                        n2 = nq;
                                    }
                                }
                                einig = zahl == 1 && (stuecke == 0 || dot(n2, nachbar) > 0.999);
                                nachbar = n2;
                                ++stuecke;
                            }
                        }
                        if (einig && stuecke > 0 && dot(nachbar, no) > 0.05 && dot(nachbar, eb.n) > -0.9) {
                            V m = norm(nachbar - eb.n);
                            if (dot(m, no) < 0) { m = m * -1; }
                            no = m;
                        }
                    }
                    pr.push_back({no, dot(no, a), -1});
                }
                pinselAusEbenen(pr, x.tri);
            }
        }
    }
};

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

}  // namespace

AchsWerte achsVorlage(AchsVorlage v) {
    AchsWerte w;
    switch (v) {
    case AchsVorlage::Battlefield3:
        w.achsenGesetzt = true;
        w.achse = {0, 2, 1};
        w.vorzeichen = {1, -1, 1};   // (x, -z, y)
        break;
    case AchsVorlage::Battlefront2: w.achsenGesetzt = true; break;
    case AchsVorlage::Source:
        w.achsenGesetzt = true;
        w.skala = 64.0 / 72.0;
        w.skalaSetzen = true;
        break;
    case AchsVorlage::Eigene: w.achsenGesetzt = true; break;
    case AchsVorlage::Heute: break;
    }
    return w;
}

int achsDeterminante(const std::array<int, 3>& achse, const std::array<int, 3>& vorzeichen) {
    // Vorzeichen der Permutation (eine fehlende Achse: keine Permutation, 0)
    if (achse[0] == achse[1] || achse[1] == achse[2] || achse[0] == achse[2]) { return 0; }
    int wechsel = 0;
    for (int i = 0; i < 3; ++i) {
        for (int j = i + 1; j < 3; ++j) {
            if (achse[static_cast<std::size_t>(i)] > achse[static_cast<std::size_t>(j)]) { ++wechsel; }
        }
    }
    const int perm = (wechsel % 2 == 0) ? 1 : -1;
    return perm * vorzeichen[0] * vorzeichen[1] * vorzeichen[2];
}

void umlaufUmdrehen(ImportNetz& n) {
    for (ImportTeil& t : n.teile) {
        for (auto& d : t.dreiecke) { std::swap(d[1], d[2]); }
        for (ImportPunkt& p : t.normalen) { p = {-p.x, -p.y, -p.z}; }
    }
}

std::string materialShader(const std::string& material, const ZerlegOptionen& o) {
    std::string m = material;
    const std::size_t sl = m.find_last_of("/\\");
    if (sl != std::string::npos) { m = m.substr(sl + 1); }
    const std::size_t pk = m.rfind('.');
    if (pk != std::string::npos && pk > 0) { m = m.substr(0, pk); }
    m = klein(m);
    std::string r;
    for (const char c : m) { r += (std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-') ? c : '_'; }
    if (r.empty()) { return o.ohneMaterial; }
    return o.shaderVorsatz + r;
}

std::string teilShader(const ImportTeil& t, const ZerlegOptionen& o) {
    if (!t.shaderFest.empty()) { return t.shaderFest; }   // ASEB: der Shader, den q3map2 dem Modell gaebe
    if (!t.bildShader.empty()) { return t.bildShader; }   // OBJBRUSH: das Bild der Datei im Import-Ordner
    return t.material.empty() ? o.ohneMaterial : materialShader(t.material, o);
}

bool teilGeschlossen(const ImportTeil& t) { return geschlossenDaten(vorbereiten(t)); }

namespace {

// klein, nur [a-z0-9_-], hoechstens n Zeichen
std::string sauberName(const std::string& s, std::size_t n) {
    std::string r;
    for (const char c : klein(s)) { r += (std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-') ? c : '_'; }
    if (r.size() > n) { r.resize(n); }
    return r;
}

// Sechsmal das Volumen eines Netzes (Summe der Spate gegen den Ursprung): positiv, wenn die Dreiecke von aussen gegen den Uhrzeiger laufen
double volumen6(const Daten& d) {
    double v = 0;
    for (const auto& t : d.tri) { v += dot(d.p[t[0]], cross(d.p[t[1]], d.p[t[2]])); }
    return v;
}

// Liegt ein Dreieck des Teils auf Bildpunkten mit Alpha unter 128? Abgetastet wird jedes Dreieck im Bild (st: s nach rechts, t nach
// unten, das Bild wiederholt sich) an inneren Punkten, hoechstens zwei Bildpunkte auseinander (grosse Dreiecke: 24 Schritte je Kante).
std::vector<char> nutztAusschnitt(const ImportTeil& t, const image::Image& bild) {
    std::vector<char> nutzt;
    if (!t.hatUv || bild.width <= 0 || bild.height <= 0) { return nutzt; }
    bool einer = false;
    const double W = bild.width, H = bild.height;
    const auto durchsichtig = [&](double s, double tt) {
        long long x = static_cast<long long>(std::floor(s * W)) % bild.width;
        long long y = static_cast<long long>(std::floor(tt * H)) % bild.height;
        if (x < 0) { x += bild.width; }
        if (y < 0) { y += bild.height; }
        return bild.rgba[static_cast<std::size_t>((y * bild.width + x) * 4 + 3)] < 128;
    };
    nutzt.assign(t.dreiecke.size(), 0);
    for (std::size_t di = 0; di < t.dreiecke.size(); ++di) {
        const auto& d = t.dreiecke[di];
        if (d[0] >= t.uv.size() || d[1] >= t.uv.size() || d[2] >= t.uv.size()) { continue; }
        const std::array<double, 2>& a = t.uv[d[0]];
        const std::array<double, 2>& b = t.uv[d[1]];
        const std::array<double, 2>& c = t.uv[d[2]];
        const double breite = (std::max({a[0], b[0], c[0]}) - std::min({a[0], b[0], c[0]})) * W;
        const double hoehe = (std::max({a[1], b[1], c[1]}) - std::min({a[1], b[1], c[1]})) * H;
        const int n = static_cast<int>(std::clamp(std::ceil(std::max(breite, hoehe) / 2.0), 2.0, 24.0));
        for (int i = 0; i < n && nutzt[di] == 0; ++i) {
            for (int j = 0; j + i < n; ++j) {
                // innere Punkte: ein Drittel vom Gitterpunkt zur Mitte der Zelle (nie auf der Kante: dort beginnt das Nachbarfeld)
                const double u = (i + 1.0 / 3.0) / n, v = (j + 1.0 / 3.0) / n, w = 1.0 - u - v;
                if (durchsichtig(w * a[0] + u * b[0] + v * c[0], w * a[1] + u * b[1] + v * c[1])) {
                    nutzt[di] = 1;
                    einer = true;
                    break;
                }
            }
        }
    }
    if (!einer) { nutzt.clear(); }
    return nutzt;
}

}  // namespace

std::shared_ptr<const ImportUmgebung> importUmgebung(const ImportNetz& n) {
    auto u = std::make_shared<ImportUmgebung>();
    for (const ImportTeil& t : n.teile) {
        for (const auto& d : t.dreiecke) {
            if (d[0] >= t.punkte.size() || d[1] >= t.punkte.size() || d[2] >= t.punkte.size()) { continue; }
            const V p[3] = {vonP(t.punkte[d[0]]), vonP(t.punkte[d[1]]), vonP(t.punkte[d[2]])};
            const V nn = cross(p[1] - p[0], p[2] - p[0]);
            if (len(nn) < 1e-6) { continue; }
            const V nu = norm(nn);
            for (int k = 0; k < 3; ++k) { u->kanten[kantenLage(p[k], p[(k + 1) % 3])].push_back({nu.x, nu.y, nu.z}); }
        }
    }
    return u;
}

int umlaufRichtung(const ImportNetz& n) {
    double richtig = 0, verkehrt = 0;
    for (const ImportTeil& t : n.teile) {
        const Daten d = vorbereiten(t);
        if (geschlossenDaten(d)) {
            const double v = volumen6(d);
            (v >= 0 ? richtig : verkehrt) += std::pow(std::fabs(v) / 6.0, 2.0 / 3.0);   // als Flaeche gewogen
            continue;
        }
        for (std::size_t i = 0; i < d.tri.size(); ++i) {
            const V a = d.p[d.tri[i][0]];
            const V nn = cross(d.p[d.tri[i][1]] - a, d.p[d.tri[i][2]] - a);
            const double l = len(nn);
            if (l > 1e-9 && std::fabs(nn.z) / l > 0.9) { (nn.z > 0 ? richtig : verkehrt) += 0.5 * l; }
        }
    }
    if (verkehrt > 2.0 * richtig && verkehrt > 0) { return -1; }
    if (richtig > 2.0 * verkehrt && richtig > 0) { return 1; }
    return 0;
}

BildGroessen ImportBilder::groessen() const {
    BildGroessen g;
    for (const ImportBild& b : bilder) {
        if (b.breite == 0 || b.hoehe == 0) { continue; }
        g[b.shader] = {b.breite, b.hoehe};
        if (b.ausschnitt) { g[b.shader + "_a"] = {b.breite, b.hoehe}; }   // die Dreiecke auf Bildpunkten mit Loechern
    }
    return g;
}

void importBilderBenennen(ImportNetz& netz, ImportBilder& b, const ZerlegOptionen& o) {
    b.skript.clear();
    b.skriptPfad.clear();
    for (ImportBild& x : b.bilder) {
        // Shader + "_a" + ".endung" bleibt unter MAX_QPATH (64): der Name gibt nach, nicht der Vorsatz
        const std::string ordner = o.shaderVorsatz + b.stamm + "/";
        const std::size_t platz = ordner.size() + 4 + x.endung.size() < 63 ? 63 - ordner.size() - 3 - x.endung.size() : 1;
        x.shader = ordner + x.name.substr(0, platz);
        x.pfad = x.shader + "." + x.endung;
        for (std::size_t k = 0; k < x.teile.size(); ++k) {
            if (x.teile[k] >= netz.teile.size()) { continue; }
            ImportTeil& t = netz.teile[x.teile[k]];
            t.bildShader = x.shader;
            // die Dreiecke auf durchsichtigen Bildpunkten tragen <shader>_a, die anderen das Bild ohne Skript
            t.dreieckShader.clear();
            if (k < x.dreieckAusschnitt.size() && x.dreieckAusschnitt[k].size() == t.dreiecke.size()) {
                for (const char aus : x.dreieckAusschnitt[k]) { t.dreieckShader.push_back(aus != 0 ? x.shader + "_a" : x.shader); }
            }
        }
        if (!x.ausschnitt) { continue; }
        // alphaFunc mit Lightmap wie die Gitter des Spiels: erst das Bild mit Tiefe, dann die Lightmap nur dort
        b.skript += "\n" + x.shader + "_a\n{\n\tqer_editorimage " + x.pfad + "\n\tqer_alphafunc gequal 0.5\n\tsurfaceparm alphashadow\n\tsurfaceparm trans\n" +
                    "\t{\n\t\tmap " + x.pfad + "\n\t\talphaFunc GE128\n\t\tdepthWrite\n\t\trgbGen identity\n\t}\n" +
                    "\t{\n\t\tmap $lightmap\n\t\trgbGen identity\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t\tdepthFunc equal\n\t}\n}\n";
    }
    if (!b.skript.empty()) {
        b.skriptPfad = std::string(kSpielShaderOrdner) + b.stamm + "_import.shader";
        b.skript = "// JK Studio: " + b.stamm + " (Import geometry as brushes - Bilder mit Ausschnitt)\n" + b.skript;
    }
}

ImportBilder importBilder(ImportNetz& netz, const std::string& stamm, const ZerlegOptionen& o) {
    ImportBilder r;
    r.stamm = sauberName(stamm, 16);
    if (r.stamm.empty()) { r.stamm = "import"; }
    for (std::size_t i = 0; i < netz.teile.size(); ++i) {
        ImportTeil& t = netz.teile[i];
        t.bildShader.clear();
        if (t.texturDaten.empty() || !t.shaderFest.empty()) { continue; }
        std::size_t b = 0;   // dasselbe Bild (gleiche Bytes) ist ein Eintrag
        while (b < r.bilder.size() && r.bilder[b].inhalt != t.texturDaten) { ++b; }
        if (b == r.bilder.size()) {
            ImportBild neu;
            neu.inhalt = t.texturDaten;
            neu.endung = sauberName(t.texturEndung.empty() ? std::string("png") : t.texturEndung, 4);
            std::string basis = t.textur;
            const std::size_t sl = basis.find_last_of("/\\");
            if (sl != std::string::npos) { basis = basis.substr(sl + 1); }
            const std::size_t pk = basis.rfind('.');
            if (pk != std::string::npos && pk > 0) { basis = basis.substr(0, pk); }
            basis = sauberName(basis, 24);
            if (basis.empty()) { basis = "tex"; }
            // zwei verschiedene Bilder gleichen Namens (aus verschiedenen Ordnern der Datei): _2, _3 ...
            neu.name = basis;
            for (int nr = 2;; ++nr) {
                bool vergeben = false;
                for (const ImportBild& x : r.bilder) { vergeben = vergeben || x.name == neu.name; }
                if (!vergeben) { break; }
                neu.name = basis + "_" + std::to_string(nr);
            }
            r.bilder.push_back(std::move(neu));
        }
        r.bilder[b].teile.push_back(i);
    }
    for (ImportBild& x : r.bilder) {
        const image::Image bild = image::decode(reinterpret_cast<const unsigned char*>(x.inhalt.data()), x.inhalt.size());
        if (!bild.ok || bild.width <= 0 || bild.height <= 0) { continue; }
        x.breite = static_cast<std::size_t>(bild.width);
        x.hoehe = static_cast<std::size_t>(bild.height);
        if (!bild.hasAlpha) { continue; }
        for (std::size_t p = 3; p < bild.rgba.size() && !x.alpha; p += 4) { x.alpha = bild.rgba[p] < 255; }
        if (!x.alpha) { continue; }
        for (const std::size_t teil : x.teile) {
            x.dreieckAusschnitt.push_back(nutztAusschnitt(netz.teile[teil], bild));
            x.ausschnitt = x.ausschnitt || !x.dreieckAusschnitt.back().empty();
        }
    }
    importBilderBenennen(netz, r, o);
    return r;
}

ImportNetz nachKoerpern(const ImportNetz& n) {
    // Punkte gleicher Lage (wie vorbereiten: auf 1/1000) verbinden die Dreiecke aller Teile; je Zusammenhang ein Koerper
    std::vector<std::size_t> eltern;
    const std::function<std::size_t(std::size_t)> wurzel = [&](std::size_t i) {
        while (eltern[i] != i) {
            eltern[i] = eltern[eltern[i]];
            i = eltern[i];
        }
        return i;
    };
    std::vector<std::size_t> basis;   // erster Punkt je Teil in der gemeinsamen Zaehlung
    std::map<std::tuple<long long, long long, long long>, std::size_t> lage;
    std::vector<std::size_t> ort;     // je Punkt: der erste Punkt gleicher Lage
    for (const ImportTeil& t : n.teile) {
        basis.push_back(ort.size());
        for (const ImportPunkt& p : t.punkte) {
            const auto k = std::make_tuple(std::llround(p.x * 1000), std::llround(p.y * 1000), std::llround(p.z * 1000));
            ort.push_back(lage.emplace(k, ort.size()).first->second);
            eltern.push_back(eltern.size());
        }
    }
    for (std::size_t i = 0; i < n.teile.size(); ++i) {
        for (const auto& d : n.teile[i].dreiecke) {
            if (d[0] >= n.teile[i].punkte.size() || d[1] >= n.teile[i].punkte.size() || d[2] >= n.teile[i].punkte.size()) { continue; }
            const std::size_t a = wurzel(ort[basis[i] + d[0]]);
            for (int k = 1; k < 3; ++k) { eltern[wurzel(ort[basis[i] + d[static_cast<std::size_t>(k)]])] = a; }
        }
    }
    ImportNetz r;
    std::map<std::size_t, std::size_t> koerper;   // Wurzel -> Teil in r
    std::vector<std::map<std::size_t, std::uint32_t>> neu;   // je Teil in r: Punkt (gemeinsam) -> Index
    for (std::size_t i = 0; i < n.teile.size(); ++i) {
        const ImportTeil& t = n.teile[i];
        for (const auto& d : t.dreiecke) {
            if (d[0] >= t.punkte.size() || d[1] >= t.punkte.size() || d[2] >= t.punkte.size()) { continue; }
            const std::size_t w = wurzel(ort[basis[i] + d[0]]);
            auto [it, frisch] = koerper.emplace(w, r.teile.size());
            if (frisch) {
                r.teile.emplace_back();
                r.teile.back().hatUv = true;
                neu.emplace_back();
            }
            ImportTeil& z = r.teile[it->second];
            z.hatUv = z.hatUv && t.hatUv;
            std::array<std::uint32_t, 3> e{};
            for (std::size_t k = 0; k < 3; ++k) {
                const std::size_t g = basis[i] + d[k];
                auto [pi, neuPunkt] = neu[it->second].emplace(g, static_cast<std::uint32_t>(z.punkte.size()));
                if (neuPunkt) {
                    z.punkte.push_back(t.punkte[d[k]]);
                    z.uv.push_back(d[k] < t.uv.size() ? t.uv[d[k]] : std::array<double, 2>{0, 0});
                }
                e[k] = pi->second;
            }
            z.dreiecke.push_back(e);
            z.dreieckShader.push_back(t.shaderFest.empty() ? t.material : t.shaderFest);
        }
    }
    // Name und Shader (Modell+Clip ohne Dreiecks-Shader) nach dem haeufigsten; die uebrigen in Klammern gezaehlt
    for (std::size_t i = 0; i < r.teile.size(); ++i) {
        ImportTeil& z = r.teile[i];
        std::map<std::string, std::size_t> zahl;
        for (const std::string& s : z.dreieckShader) { ++zahl[s]; }
        std::string meist;
        std::size_t best = 0;
        for (const auto& [s, k] : zahl) {
            if (k > best) {
                best = k;
                meist = s;
            }
        }
        z.shaderFest = meist;
        const std::size_t sl = meist.find_last_of('/');
        z.name = std::to_string(i + 1) + ": " + (sl == std::string::npos ? meist : meist.substr(sl + 1));
        if (zahl.size() > 1) { z.name += " (+" + std::to_string(zahl.size() - 1) + ")"; }
    }
    return r;
}

bool shaderUnterTextures(const std::string& shader) {
    static constexpr char kT[] = "textures/";
    if (shader.size() <= sizeof(kT) - 1) { return false; }
    for (std::size_t i = 0; i + 1 < sizeof(kT); ++i) {
        if (std::tolower(static_cast<unsigned char>(shader[i])) != kT[i]) { return false; }
    }
    return true;
}

TeilErgebnis teilUmwandeln(const ImportTeil& teil, TeilArt wahl, const ZerlegOptionen& o) {
    TeilErgebnis r;
    Daten d = vorbereiten(teil);
    r.geschlossen = geschlossenDaten(d);
    // OBJBRUSH: ein geschlossenes Netz hat ein Aussen. Laufen seine Dreiecke verkehrt herum (negatives Volumen: "Umlauf umdrehen" am
    // falschen Modell, aus einem Spiel geholte Netze), ergaebe die Zerlegung Brushes ohne Seiten - hier zaehlt das Volumen, nicht
    // der Umlauf der Datei.
    ImportTeil gewendet;
    if (r.geschlossen && volumen6(d) < 0) {
        gewendet = teil;
        for (auto& dr : gewendet.dreiecke) { std::swap(dr[1], dr[2]); }
        d = vorbereiten(gewendet);
    }
    const ImportTeil& t = gewendet.dreiecke.empty() ? teil : gewendet;
    r.dreiecke = d.tri.size();
    r.ebenen = d.ebenen.size();
    double groesste = 0;
    if (!d.p.empty()) {
        V mn = d.p[0], mx = d.p[0];
        for (const V& p : d.p) {
            mn = {std::min(mn.x, p.x), std::min(mn.y, p.y), std::min(mn.z, p.z)};
            mx = {std::max(mx.x, p.x), std::max(mx.y, p.y), std::max(mx.z, p.z)};
        }
        groesste = std::max({mx.x - mn.x, mx.y - mn.y, mx.z - mn.z});
    }
    r.detail = !r.geschlossen || groesste < o.detailGroesse;
    if (d.tri.empty()) { return r; }
    const auto bauen = [&](bool clip, std::size_t grenze, bool& ok) {
        Bauer b{d, t, {}, {}, clip ? o.clip : teilShader(t, o), {}, o.caulk, clip, 0, grenze, false};
        b.umgebung = o.umgebung.get();
        if (!clip && t.dreieckShader.size() == t.dreiecke.size()) {
            for (const std::size_t q : d.triQuelle) { b.triShader.push_back(t.dreieckShader[q]); }
        }
        b.triJeEbene.assign(d.ebenen.size(), {});
        for (std::size_t i = 0; i < d.tri.size(); ++i) { b.triJeEbene[static_cast<std::size_t>(d.triEbene[i])].push_back(i); }
        if (r.geschlossen) {
            std::vector<Bauer::Poly> polys;
            for (std::size_t i = 0; i < d.tri.size(); ++i) { polys.push_back({{d.p[d.tri[i][0]], d.p[d.tri[i][1]], d.p[d.tri[i][2]]}, d.triEbene[i]}); }
            std::vector<Ebene> pfad;
            std::vector<char> benutzt(d.ebenen.size(), 0);
            b.bsp(std::move(polys), pfad, benutzt);
        } else {
            b.prismen(o.dicke);
        }
        ok = !b.abgebrochen && !b.aus.empty();
        return std::move(b.aus);
    };
    bool ok = false;
    TeilArt art = wahl;
    if (wahl == TeilArt::Auto) {
        // Brush-Seiten tragen im .map nur Shader unter textures/: q3map2 setzt "textures/" vor jeden Namen (map.cpp ParseRawBrush
        // :1009 String64( "textures/", token )), der Editor schreibt ihn ohne diesen Teil (shader_get_textureName). Ein Shader wie
        // models/aseb/griff (Bild ohne Ordner neben dem Modell, model.cpp AssModelMesh :221) kaeme als textures/eb/griff an - so
        // ein Teil wird Modell+Clip, dort behaelt die Modellflaeche den Shader wie das misc_model.
        bool nurTextures = shaderUnterTextures(teilShader(t, o));
        for (const std::string& sh : t.dreieckShader) { nurTextures = nurTextures && shaderUnterTextures(sh); }
        // OBJBRUSH: ein offener Teil (oder einer mit Shadern ausserhalb von textures/) wird in jedem Fall Modell+Clip - nicht erst
        // als Brushes rechnen und verwerfen (die doppelte Zeit bei jedem Laden)
        if (r.geschlossen && nurTextures) { r.pinsel = bauen(false, o.maxPinsel, ok); }
        art = (r.geschlossen && ok && nurTextures) ? TeilArt::Pinsel : TeilArt::ModellClip;
        if (art == TeilArt::ModellClip) { r.pinsel = bauen(true, std::max<std::size_t>(o.maxPinsel, 4096), ok); }
    } else {
        r.pinsel = bauen(wahl == TeilArt::ModellClip, std::max<std::size_t>(o.maxPinsel, 4096), ok);
    }
    r.art = art;
    for (ImportPinsel& p : r.pinsel) { p.detail = r.detail || art == TeilArt::ModellClip; }
    return r;
}

EinfuegeErgebnis importEinfuegen(Karte& k, const std::vector<TeilErgebnis>& teile, const std::string& modellPfad,
                                 const std::vector<const Entitaet*>& ersetzt, int clipEbene, const BildGroessen* groessen) {
    EinfuegeErgebnis r;
    Befehl undo(k.undo, "importGeometry");
    k.auswahl.leeren();
    // ASEB "In Brushes umwandeln": die misc_model weg (dieselbe Undo-Stufe)
    for (const Entitaet* e : ersetzt) {
        if (e != nullptr && k.entitaetEntfernen(e)) { ++r.ersetzt; }
    }
    // Map_FindOrInsertWorldspawn (NRC map.cpp:539-554): eine neue Karte hat noch keinen worldspawn - rc610 TUT-GEO,
    // vorher stuerzte der Import in eine neue Karte hier ab (welt() leer)
    std::shared_ptr<Entitaet> welt;
    bool modell = false;
    const auto vek = [](const ImportPunkt& p) { return Vektor3d(p.x, p.y, p.z); };
    for (const TeilErgebnis& t : teile) {
        modell = modell || t.art == TeilArt::ModellClip;
        for (const ImportPinsel& ip : t.pinsel) {
            auto p = std::make_shared<Pinsel>();
            for (const ImportSeite& s : ip.seiten) {
                const EbenenPunkte pp{vek(s.p[0]), vek(s.p[1]), vek(s.p[2])};
                TexturProjektion proj;
                texdefStandard(k.kontext.art(), proj);
                if (s.uvGesetzt) {
                    Vektor3d st[3];
                    for (std::size_t i = 0; i < 3; ++i) { st[i] = Vektor3d(s.st[i].x, s.st[i].y, 0.0); }
                    // die Bildgroesse: was die Karte fuer den Shader kennt (64 x 64, solange das Bild fehlt)
                    auto [w, h] = k.kontext.groesse(s.shader);
                    if (groessen != nullptr) {   // OBJBRUSH: das Bild, das der Import eben erst ablegt
                        if (const auto it = groessen->find(s.shader); it != groessen->end()) {
                            w = it->second.first;
                            h = it->second.second;
                        }
                    }
                    texdefAusSt(k.kontext.art(), proj, pp, st, w, h);
                }
                // OBJBRUSH: die Projektion aus den Texturkoordinaten kommt nach dem Anlegen an die Seite (Pinsel::ebeneAusSt). Ueber
                // Flaeche(p0, p1, p2, shader, projektion) lag die Textur in Brush Primitives - der Vorgabe neuer Karten - um die
                // Bildgroesse zu klein (256fach bei einem Bild von 256), in Valve 220 waren die Achsen verloren; nur die axiale
                // Projektion stimmte.
                if (s.uvGesetzt) {
                    (void)p->ebeneAusSt(pp[0], pp[1], pp[2], s.shader, proj, k.kontext);
                } else {
                    (void)p->ebeneHinzufuegen(pp[0], pp[1], pp[2], s.shader, proj, k.kontext);
                }
            }
            if (p->anzahl() < 4) { continue; }
            // OBJBRUSH: ein Brush, dessen Seiten keine Flaechen ergeben, ist keiner (winzige Dreiecke bei zu kleinem Massstab: an
            // einer Stadtkarte mit Massstab 1 kamen 94 Brushes ohne Seiten in die Karte)
            if (p->entartet(k.kontext)) { continue; }
            if (ip.detail) { p->setzeDetail(true); }
            p->schicht = (clipEbene >= 0 && t.art == TeilArt::ModellClip) ? clipEbene : static_cast<int>(k.aktuelleSchicht);
            if (!welt) { welt = k.weltHolenOderAnlegen(); }
            welt->kindEinfuegen(p);
            k.auswahl.waehlen(welt, p);
            ++r.pinsel;
        }
    }
    if (modell && !modellPfad.empty()) {
        auto ent = k.neueEntitaet("misc_model", false);
        ent->setzen("origin", "0 0 0");
        ent->setzen("model", modellPfad);
        k.entitaetEinfuegen(ent);
        k.auswahl.waehlen(ent);
        ++r.modelle;
    }
    return r;
}

std::string modellObj(const std::vector<const ImportTeil*>& teile, const ZerlegOptionen& o) {
    std::string s = "# JK Studio: Modell+Clip-Teile (Stufe 9 Punkt 2)\n";
    std::size_t basis = 1;
    char z[160];
    for (const ImportTeil* t : teile) {
        s += "o " + (t->name.empty() ? std::string("part") : t->name) + "\n";
        // Y oben wie jede .obj: q3map2 dreht jede assimp-Szene um +90 Grad um X (model.cpp LoadModel :323-329,
        // AI_CONFIG_PP_PTV_ROOT_TRANSFORMATION, (x, y, z) -> (x, -z, y)), die .obj-Leser von assimp drehen nicht - darum
        // (x, z, -y), dann kommt der Punkt in der Karte bei (x, y, z) an (vorher lag das Modell um 90 Grad gekippt im Boden).
        for (const ImportPunkt& p : t->punkte) {
            std::snprintf(z, sizeof(z), "v %.6f %.6f %.6f\n", p.x, p.z, -p.y);
            s += z;
        }
        for (const auto& uv : t->uv) {
            std::snprintf(z, sizeof(z), "vt %.6f %.6f\n", uv[0], 1.0 - uv[1]);
            s += z;
        }
        // ASEB: ein Koerper aus mehreren Modellflaechen wechselt das Material je Dreieck
        const bool jeDreieck = t->dreieckShader.size() == t->dreiecke.size();
        const std::string teil = teilShader(*t, o);
        std::string mtl;
        for (std::size_t i = 0; i < t->dreiecke.size(); ++i) {
            const std::string& sh = jeDreieck ? t->dreieckShader[i] : teil;
            if (i == 0 || sh != mtl) {
                mtl = sh;
                s += "usemtl " + mtl + "\n";
            }
            const auto& d = t->dreiecke[i];
            std::snprintf(z, sizeof(z), "f %zu/%zu %zu/%zu %zu/%zu\n", basis + d[0], basis + d[0], basis + d[1], basis + d[1], basis + d[2], basis + d[2]);
            s += z;
        }
        basis += t->punkte.size();
    }
    return s;
}

std::string glbSchreiben(const ImportNetz& n, bool yOben) {
    std::string bin;
    const auto f32 = [&](float v) { bin.append(reinterpret_cast<const char*>(&v), 4); };
    const auto u32 = [&](std::uint32_t v) { bin.append(reinterpret_cast<const char*>(&v), 4); };
    std::string views, acc, meshes, nodes, mats, szene;
    int nv = 0, na = 0;
    const auto view = [&](std::size_t off, std::size_t len, bool index) {
        if (nv > 0) { views += ","; }
        views += "{\"buffer\":0,\"byteOffset\":" + std::to_string(off) + ",\"byteLength\":" + std::to_string(len) +
                 (index ? ",\"target\":34963}" : ",\"target\":34962}");
        return nv++;
    };
    const auto zugriff = [&](int v, int typ, std::size_t anzahl, const char* art, const std::string& extra) {
        if (na > 0) { acc += ","; }
        acc += "{\"bufferView\":" + std::to_string(v) + ",\"componentType\":" + std::to_string(typ) + ",\"count\":" + std::to_string(anzahl) +
               ",\"type\":\"" + art + "\"" + extra + "}";
        return na++;
    };
    const auto jsonText = [](const std::string& s) {
        std::string r = "\"";
        for (const char c : s) {
            if (c == '"' || c == '\\') { r += '\\'; }
            if (static_cast<unsigned char>(c) >= 0x20) { r += c; }
        }
        return r + "\"";
    };
    for (std::size_t t = 0; t < n.teile.size(); ++t) {
        const ImportTeil& teil = n.teile[t];
        // Positionen (mit Grenzen, wie glTF verlangt)
        float mn[3] = {1e30F, 1e30F, 1e30F}, mx[3] = {-1e30F, -1e30F, -1e30F};
        const std::size_t posOff = bin.size();
        for (const ImportPunkt& p : teil.punkte) {
            const float v[3] = {static_cast<float>(p.x), static_cast<float>(yOben ? p.z : p.y), static_cast<float>(yOben ? -p.y : p.z)};
            for (int i = 0; i < 3; ++i) {
                f32(v[i]);
                mn[i] = std::min(mn[i], v[i]);
                mx[i] = std::max(mx[i], v[i]);
            }
        }
        char g[200];
        std::snprintf(g, sizeof(g), ",\"min\":[%.6g,%.6g,%.6g],\"max\":[%.6g,%.6g,%.6g]", static_cast<double>(mn[0]), static_cast<double>(mn[1]),
                      static_cast<double>(mn[2]), static_cast<double>(mx[0]), static_cast<double>(mx[1]), static_cast<double>(mx[2]));
        const int aPos = zugriff(view(posOff, bin.size() - posOff, false), 5126, teil.punkte.size(), "VEC3", g);
        // UV: glTF t nach unten wie Q3 st (netzLesen rechnet 1 - v aus assimps v nach oben)
        int aUv = -1;
        if (teil.hatUv && teil.uv.size() == teil.punkte.size()) {
            const std::size_t uvOff = bin.size();
            for (const auto& uv : teil.uv) {
                f32(static_cast<float>(uv[0]));
                f32(static_cast<float>(uv[1]));
            }
            aUv = zugriff(view(uvOff, bin.size() - uvOff, false), 5126, teil.uv.size(), "VEC2", "");
        }
        const std::size_t ixOff = bin.size();
        for (const auto& d : teil.dreiecke) {
            for (const std::uint32_t i : d) { u32(i); }
        }
        const int aIx = zugriff(view(ixOff, bin.size() - ixOff, true), 5125, teil.dreiecke.size() * 3, "SCALAR", "");
        if (t > 0) {
            meshes += ",";
            nodes += ",";
            mats += ",";
            szene += ",";
        }
        mats += "{\"name\":" + jsonText(teil.material.empty() ? std::string("default") : teil.material) + "}";
        meshes += "{\"name\":" + jsonText(teil.name) + ",\"primitives\":[{\"attributes\":{\"POSITION\":" + std::to_string(aPos) +
                  (aUv >= 0 ? ",\"TEXCOORD_0\":" + std::to_string(aUv) : std::string()) + "},\"indices\":" + std::to_string(aIx) +
                  ",\"material\":" + std::to_string(t) + "}]}";
        nodes += "{\"name\":" + jsonText(teil.name) + ",\"mesh\":" + std::to_string(t) + "}";
        szene += std::to_string(t);
    }
    while (bin.size() % 4 != 0) { bin += '\0'; }
    std::string js = "{\"asset\":{\"version\":\"2.0\",\"generator\":\"JK Studio\"},\"scene\":0,\"scenes\":[{\"nodes\":[" + szene +
                     "]}],\"nodes\":[" + nodes + "],\"meshes\":[" + meshes + "],\"materials\":[" + mats + "],\"accessors\":[" + acc +
                     "],\"bufferViews\":[" + views + "],\"buffers\":[{\"byteLength\":" + std::to_string(bin.size()) + "}]}";
    while (js.size() % 4 != 0) { js += ' '; }
    std::string out;
    const auto o32 = [&](std::uint32_t v) { out.append(reinterpret_cast<const char*>(&v), 4); };
    o32(0x46546C67U);   // "glTF"
    o32(2);
    o32(static_cast<std::uint32_t>(12 + 8 + js.size() + 8 + bin.size()));
    o32(static_cast<std::uint32_t>(js.size()));
    o32(0x4E4F534AU);   // "JSON"
    out += js;
    o32(static_cast<std::uint32_t>(bin.size()));
    o32(0x004E4942U);   // "BIN\0"
    out += bin;
    return out;
}

// --- Lesen ueber assimp ---------------------------------------------------------------

namespace {

void knotenSammeln(const aiScene* sc, const aiNode* k, const aiMatrix4x4& eltern, const NetzOptionen& o, ImportNetz& out) {
    const aiMatrix4x4 m = eltern * k->mTransformation;
    for (unsigned i = 0; i < k->mNumMeshes; ++i) {
        const aiMesh* me = sc->mMeshes[k->mMeshes[i]];
        if (me == nullptr || me->mNumVertices == 0) { continue; }
        ImportTeil t;
        t.name = k->mName.length > 0 ? std::string(k->mName.C_Str()) : std::string(me->mName.C_Str());
        if (t.name.empty()) { t.name = "part" + std::to_string(out.teile.size() + 1); }
        if (me->mMaterialIndex < sc->mNumMaterials) {
            aiString n;
            const aiMaterial* mat = sc->mMaterials[me->mMaterialIndex];
            if (aiString mn; mat->Get(AI_MATKEY_NAME, mn) == AI_SUCCESS) { t.materialName = mn.C_Str(); }
            if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &n) == AI_SUCCESS && n.length > 0) {
                t.material = n.C_Str();
                t.textur = n.C_Str();
                // eingebettet (glb: "*0", fbx: der Name): die Bytes des komprimierten Bildes
                if (const aiTexture* tex = sc->GetEmbeddedTexture(n.C_Str()); tex != nullptr && tex->mHeight == 0 && tex->pcData != nullptr) {
                    t.texturDaten.assign(reinterpret_cast<const char*>(tex->pcData), tex->mWidth);
                    t.texturEndung = tex->achFormatHint[0] != '\0' ? std::string(tex->achFormatHint) : std::string("png");
                    if (t.texturEndung == "jpeg") { t.texturEndung = "jpg"; }
                }
            } else if (mat->Get(AI_MATKEY_NAME, n) == AI_SUCCESS) {
                t.material = n.C_Str();
            }
        }
        t.hatUv = me->HasTextureCoords(0);
        for (unsigned v = 0; v < me->mNumVertices; ++v) {
            const aiVector3D p = m * me->mVertices[v];
            ImportPunkt q{p.x * o.skala, p.y * o.skala, p.z * o.skala};
            if (o.achsenGesetzt) {   // CW-IMPORT Punkt 2: die Achsen der Vorlage
                const double c[3] = {p.x, p.y, p.z};
                const auto a = [&](std::size_t i) { return static_cast<double>(o.vorzeichen[i]) * c[static_cast<std::size_t>(o.achse[i]) % 3] * o.skala; };
                q = {a(0), a(1), a(2)};
            } else if (o.yOben) {
                q = {p.x * o.skala, -p.z * o.skala, p.y * o.skala};
            }
            t.punkte.push_back(q);
            if (t.hatUv) {
                // assimp liefert UV mit v nach oben (glTF wird umgedreht) - Q3: t nach unten
                t.uv.push_back({me->mTextureCoords[0][v].x, 1.0 - me->mTextureCoords[0][v].y});
            } else {
                t.uv.push_back({0, 0});
            }
        }
        // gespiegelte Lage (negative Determinante): Umlaufsinn umdrehen - CW-IMPORT Punkt 2: dazu gespiegelte Achsen und "umdrehen"
        const bool achsenSpiegel = o.achsenGesetzt && achsDeterminante(o.achse, o.vorzeichen) < 0;
        const bool spiegel = ((m.Determinant() < 0) != achsenSpiegel) != o.umdrehen;
        for (unsigned f = 0; f < me->mNumFaces; ++f) {
            const aiFace& fa = me->mFaces[f];
            if (fa.mNumIndices != 3) { continue; }
            if (spiegel) {
                t.dreiecke.push_back({fa.mIndices[0], fa.mIndices[2], fa.mIndices[1]});
            } else {
                t.dreiecke.push_back({fa.mIndices[0], fa.mIndices[1], fa.mIndices[2]});
            }
        }
        if (!t.dreiecke.empty()) { out.teile.push_back(std::move(t)); }
    }
    for (unsigned c = 0; c < k->mNumChildren; ++c) { knotenSammeln(sc, k->mChildren[c], m, o, out); }
}

}  // namespace

bool netzLesenDatei(const std::string& pfad, const NetzOptionen& o, ImportNetz& out, std::string* fehler) {
    out.teile.clear();
    std::string e = pfad.substr(pfad.find_last_of('.') == std::string::npos ? pfad.size() : pfad.find_last_of('.') + 1);
    e = klein(e);
    if (e != "obj" && e != "fbx" && e != "glb" && e != "gltf") {
        if (fehler != nullptr) { *fehler = "unsupported format ." + e; }
        return false;
    }
    Assimp::Importer imp;
    const aiScene* sc = imp.ReadFile(pfad, aiProcess_Triangulate | aiProcess_SortByPType);   // UTF-8-Pfad (DefaultIOSystem)
    if (sc == nullptr || sc->mRootNode == nullptr) {
        if (fehler != nullptr) { *fehler = imp.GetErrorString(); }
        return false;
    }
    knotenSammeln(sc, sc->mRootNode, aiMatrix4x4(), o, out);
    if (out.teile.empty()) {
        if (fehler != nullptr) { *fehler = "no triangles"; }
        return false;
    }
    // externe Texturen neben der Datei (relativ zu ihr; sonst nur der Dateiname)
    const std::size_t sl = pfad.find_last_of("/\\");
    const std::string ordner = sl == std::string::npos ? std::string() : pfad.substr(0, sl + 1);
    for (ImportTeil& t : out.teile) {
        if (t.textur.empty() || !t.texturDaten.empty() || t.textur[0] == '*') { continue; }
        std::string rel = t.textur;
        for (char& c : rel) {
            if (c == '\\') { c = '/'; }
        }
        const std::size_t ts = rel.find_last_of('/');
        for (const std::string& kandidat : {ordner + rel, ordner + (ts == std::string::npos ? rel : rel.substr(ts + 1)), rel}) {
            Assimp::DefaultIOSystem io;
            if (!io.Exists(kandidat.c_str())) { continue; }
            Assimp::IOStream* s = io.Open(kandidat.c_str(), "rb");
            if (s == nullptr) { continue; }
            t.texturDaten.resize(s->FileSize());
            if (!t.texturDaten.empty()) { (void)s->Read(t.texturDaten.data(), 1, t.texturDaten.size()); }
            io.Close(s);
            const std::size_t pk = kandidat.find_last_of('.');
            t.texturEndung = pk == std::string::npos ? std::string("png") : klein(kandidat.substr(pk + 1));
            break;
        }
    }
    return true;
}

bool netzLesen(const std::string& bytes, const std::string& endung, const NetzOptionen& o, ImportNetz& out, std::string* fehler) {
    out.teile.clear();
    const std::string e = klein(endung);
    if (e != "obj" && e != "fbx" && e != "glb" && e != "gltf") {
        if (fehler != nullptr) { *fehler = "unsupported format ." + endung; }
        return false;
    }
    if (bytes.empty()) {
        if (fehler != nullptr) { *fehler = "empty file"; }
        return false;
    }
    Assimp::Importer imp;
    // ohne eigene Normalen, ohne Optimierung: die Geometrie wie gespeichert, nur in Dreiecke zerlegt
    const aiScene* sc = imp.ReadFileFromMemory(bytes.data(), bytes.size(), aiProcess_Triangulate | aiProcess_SortByPType, e.c_str());
    if (sc == nullptr || sc->mRootNode == nullptr) {
        if (fehler != nullptr) { *fehler = imp.GetErrorString(); }
        return false;
    }
    knotenSammeln(sc, sc->mRootNode, aiMatrix4x4(), o, out);
    if (out.teile.empty()) {
        if (fehler != nullptr) { *fehler = "no triangles"; }
        return false;
    }
    return true;
}

}  // namespace bhed::karte
