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
#include "bhed/karte/kartenformat.h"
#include "bhed/karte/modellimport.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/rueckgaengig.h"
#include "bhed/karte/texdef.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <queue>
#include <set>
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

// OBJBRUSH2: Zustaende im Baum der Zellen, Abstand der Proben vor und hinter einer Flaeche
constexpr int kLeer = 0;
constexpr int kFest = 1;
constexpr int kGemischt = 2;
constexpr int kAusgelaufen = 3;   // war fest, ist ueber eine offene Seite nach aussen ausgelaufen (zaehlt wie leer)
constexpr double kZellProbe = 0.03;
// OBJBRUSH3 T2a: die Probe jenseits einer Seite beim Auslaufen (auslaufen)
constexpr double kAuslaufProbe = 0.001;
// OBJBRUSH3 T2a: ein Dreieck einer anderen Ebene gilt als in einer Ebene, wenn jede Ecke hoechstens so weit von ihr liegt
constexpr double kNahe = 0.06;
// OBJBRUSH2: Teile mit mehr Dreiecken bleiben bei Prismen bzw. bsp (Zeit und Zahl der Zellen)
constexpr std::size_t kZellenHoechstens = 6000;
// OBJBRUSH3 T2b: Teile mit mehr Dreiecken werden nicht vereinfacht (Zeit)
constexpr std::size_t kVereinfachenHoechstens = 20000;

struct Ebene {
    V n;
    double d = 0;
    int quelle = -1;   // Index der Netz-Ebene, deren Flaeche hier liegt (-1: keine = caulk)
    int netz = -1;     // OBJBRUSH2 (zellen): die Netz-Ebene, auf der sie liegt, gleich in welcher Richtung (-1: Kasten, Teilung)
};

double abst(const Ebene& e, V p) { return dot(e.n, p) - e.d; }

// OBJBRUSH: eine gerichtete Kante an ihrer Lage (auf 1/1000, wie das Verschweissen in vorbereiten)
std::array<long long, 6> kantenLage(V von, V nach) {
    return {std::llround(von.x * 1000), std::llround(von.y * 1000), std::llround(von.z * 1000),
            std::llround(nach.x * 1000), std::llround(nach.y * 1000), std::llround(nach.z * 1000)};
}

using Wind = std::vector<V>;

// ClipWindingEpsilon: die Seite hinter der Ebene behalten. OBJBRUSH6: hintenIn schreibt in einen vorhandenen Puffer r (nicht w) - dieselbe
// Rechnung, ohne neuen Speicher je Schnitt (die Ketten unten wechseln zwischen zwei Puffern)
void hintenIn(const Wind& w, const Ebene& e, Wind& r) {
    r.clear();
    const std::size_t n = w.size();
    for (std::size_t i = 0; i < n; ++i) {
        const V a = w[i];
        const V b = w[(i + 1) % n];
        const double da = abst(e, a);
        const double db = abst(e, b);
        if (da <= kEps) { r.push_back(a); }
        if ((da < -kEps && db > kEps) || (da > kEps && db < -kEps)) { r.push_back(a + (b - a) * (da / (da - db))); }
    }
}
Wind hinten(const Wind& w, const Ebene& e) {
    Wind r;
    hintenIn(w, e, r);
    return r;
}

// OBJBRUSH6: die Kette von CreateBrushWindings - w der Reihe nach an eb[0..n) ausser eb[ausser] geschnitten (hinten), bis weniger als drei
// Punkte bleiben; puffer ist Arbeitsspeicher
void kette(Wind& w, const std::vector<Ebene>& eb, std::size_t n, std::size_t ausser, Wind& puffer) {
    for (std::size_t j = 0; j < n && w.size() >= 3; ++j) {
        if (j == ausser) { continue; }
        hintenIn(w, eb[j], puffer);
        w.swap(puffer);
    }
}

// OBJBRUSH4: wie hinten, aber ohne kEps (die genaue Seite - fuer die Ecken, an denen geprueft wird, ob ein Brush in seiner Zelle bleibt).
// OBJBRUSH6: hintenGenauIn wie hintenIn in einen vorhandenen Puffer
void hintenGenauIn(const Wind& w, const Ebene& e, Wind& r) {
    r.clear();
    const std::size_t n = w.size();
    for (std::size_t i = 0; i < n; ++i) {
        const V a = w[i];
        const V b = w[(i + 1) % n];
        const double da = abst(e, a);
        const double db = abst(e, b);
        if (da <= 0) { r.push_back(a); }
        if ((da < 0 && db > 0) || (da > 0 && db < 0)) { r.push_back(a + (b - a) * (da / (da - db))); }
    }
}
Wind hintenGenau(const Wind& w, const Ebene& e) {
    Wind r;
    hintenGenauIn(w, e, r);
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

// OBJBRUSH4: die genauen Ecken des Koerpers aus Halbraeumen
std::vector<V> eckenGenau(const std::vector<Ebene>& eb) {
    std::vector<V> r;
    Wind puffer;
    for (std::size_t i = 0; i < eb.size(); ++i) {
        Wind w = grundWindung(eb[i]);
        for (std::size_t j = 0; j < eb.size() && w.size() >= 3; ++j) {
            if (j != i) {
                hintenGenauIn(w, eb[j], puffer);   // OBJBRUSH6: zwischen zwei Puffern
                w.swap(puffer);
            }
        }
        if (w.size() >= 3) { r.insert(r.end(), w.begin(), w.end()); }
    }
    return r;
}

// OBJBRUSH4: die Ebenen aus soll, ueber die eine genaue Ecke von ist mehr als kEps hinausragt (1: fehlt in ist)
std::vector<char> ueberragt(const std::vector<Ebene>& ist, const std::vector<Ebene>& soll) {
    std::vector<char> r(soll.size(), 0);
    for (const V& q : eckenGenau(ist)) {
        for (std::size_t j = 0; j < soll.size(); ++j) { r[j] = r[j] != 0 || abst(soll[j], q) > kEps ? 1 : 0; }
    }
    return r;
}

// OBJBRUSH6: die Windung jeder Ebene eines Koerpers wie in CreateBrushWindings - die Grundwindung, der Reihe nach an jeder anderen Ebene
// geschnitten (hinten), bis weniger als drei Punkte bleiben (die bleiben, wie sie sind)
std::vector<Wind> windungenAus(const std::vector<Ebene>& eb) {
    std::vector<Wind> r(eb.size());
    Wind puffer;
    for (std::size_t i = 0; i < eb.size(); ++i) {
        Wind w = grundWindung(eb[i]);
        kette(w, eb, eb.size(), i, puffer);
        r[i] = std::move(w);
    }
    return r;
}

// OBJBRUSH6: dieselben Windungen fuer eb mit der Ebene neu hinten dran, aus den Windungen ws von eb - Bit fuer Bit dieselbe Rechnung wie
// windungenAus: die Kette jeder alten Ebene ist die alte, um den Schnitt an neu verlaengert (endete sie schon, bleibt sie), die von neu
// laeuft ueber alle alten Ebenen. Statt n mal n Schnitte nur n + n.
std::vector<Wind> windungenMit(const std::vector<Ebene>& eb, const std::vector<Wind>& ws, const Ebene& neu) {
    std::vector<Wind> r;
    r.reserve(ws.size() + 1);
    for (const Wind& w : ws) { r.push_back(w.size() >= 3 ? hinten(w, neu) : w); }
    Wind w = grundWindung(neu);
    Wind puffer;
    kette(w, eb, eb.size(), static_cast<std::size_t>(-1), puffer);
    r.push_back(std::move(w));
    return r;
}

// OBJBRUSH6: von den ersten n Ebenen aus eb nur die Windungen mit mindestens drei Punkten, mit ihrer Ebene (Index), der Reihe nach - die
// Seiten einer Zelle im Baum (blattNeu). Eine Kette mit weniger als drei Punkten endet und bleibt leer, auch mit mehr Ebenen.
using Seiten = std::vector<std::pair<std::size_t, Wind>>;
Seiten seitenAus(const std::vector<Ebene>& eb, std::size_t n) {
    Seiten r;
    Wind puffer;
    for (std::size_t i = 0; i < n; ++i) {
        Wind w = grundWindung(eb[i]);
        kette(w, eb, n, i, puffer);
        if (w.size() >= 3) { r.emplace_back(i, std::move(w)); }
    }
    return r;
}

// OBJBRUSH6: die Seiten der ersten n + 1 Ebenen aus eb, aus den Seiten s der ersten n (wie windungenMit: die Kette jeder alten Ebene um den
// Schnitt an eb[n] verlaengert, die von eb[n] ueber die ersten n)
Seiten seitenMit(const std::vector<Ebene>& eb, std::size_t n, const Seiten& s) {
    const Ebene& neu = eb[n];
    Seiten r;
    r.reserve(s.size() + 1);
    for (const auto& [i, w] : s) {
        Wind x = hinten(w, neu);
        if (x.size() >= 3) { r.emplace_back(i, std::move(x)); }
    }
    Wind w = grundWindung(neu);
    Wind puffer;
    kette(w, eb, n, static_cast<std::size_t>(-1), puffer);
    if (w.size() >= 3) { r.emplace_back(n, std::move(w)); }
    return r;
}

// OBJBRUSH6: die Seiten der Zellen auf dem Pfad von zellen (Bauer), je Stufe erst, wenn ein Blatt sie braucht (blattNeu: jedes Blatt eines
// geschlossenen Teils, bei offenen Teilen die Blaetter, deren Probe nicht in der Zelle liegt) - dann aus der tiefsten Stufe darueber, die sie
// schon hat (seitenMit), statt aus dem ganzen Pfad. Stufe s gehoert zu den ersten basis + s Ebenen des Pfads.
struct PfadSeiten {
    std::size_t basis = 0;
    std::vector<Seiten> stufe;
    std::vector<char> da;
    void hinein() {
        stufe.emplace_back();
        da.push_back(0);
    }
    void heraus() {
        stufe.pop_back();
        da.pop_back();
    }
    const Seiten& oben(const std::vector<Ebene>& pfad) {
        std::size_t a = da.size();
        while (a > 0 && da[a - 1] == 0) { --a; }
        if (a == 0) {
            stufe[0] = seitenAus(pfad, basis);
            da[0] = 1;
            a = 1;
        }
        for (std::size_t s = a; s < da.size(); ++s) {
            stufe[s] = seitenMit(pfad, basis + s - 1, stufe[s - 1]);
            da[s] = 1;
        }
        return stufe.back();
    }
};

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

// OBJBRUSH3 T2a: die Deckel eines offenen Teils. Ein Rand ist eine Schleife aus Kanten, die nur ein Dreieck haben (geschweisst, ohne
// Gegenkante); laeuft durch einen Punkt mehr als ein Rand oder hat eine Kante mehrere Dreiecke, bleibt die Stelle offen. Liegt ein Rand in
// einer Ebene (hoechstens kDeckelEben daneben) und ist er konvex (jede Ecke knickt gleich herum, zusammen eine Umdrehung), schliesst ihn ein
// Faecher aus Dreiecken mit umgekehrtem Umlauf - dieselbe Richtung nach aussen wie das Netz. Die Deckel-Dreiecke haengen hinten an den
// Dreiecken des Teils (dieselben Punkte und uv), ihr Shader ist caulk.
constexpr double kDeckelEben = 0.05;
struct Deckel {
    ImportTeil t;                 // der Teil mit den Deckel-Dreiecken hinten
    std::size_t raender = 0;      // Schleifen
    std::size_t ebenKonvex = 0;   // davon mit Deckel
};
Deckel deckelSuchen(const Daten& d, const ImportTeil& t, const std::string& caulk) {
    Deckel r;
    std::map<std::pair<std::uint32_t, std::uint32_t>, int> kanten;
    std::vector<std::uint32_t> quelle(d.p.size(), 0);   // geschweisster Punkt -> ein Punkt des Teils (Lage und uv)
    for (std::size_t i = 0; i < d.tri.size(); ++i) {
        for (std::size_t k = 0; k < 3; ++k) {
            ++kanten[{d.tri[i][k], d.tri[i][(k + 1) % 3]}];
            quelle[d.tri[i][k]] = d.triUv[i][k];
        }
    }
    std::map<std::uint32_t, std::vector<std::uint32_t>> raus;   // Randkanten je Anfangspunkt
    std::vector<char> mehrfach(d.p.size(), 0);   // eine Kante mit mehreren Dreiecken beruehrt den Punkt
    for (const auto& [k, n] : kanten) {
        const auto g = kanten.find({k.second, k.first});
        const int gegen = g == kanten.end() ? 0 : g->second;
        if (n > 1 || gegen > 1) {
            mehrfach[k.first] = 1;
            mehrfach[k.second] = 1;
            continue;
        }
        if (n == 1 && gegen == 0) { raus[k.first].push_back(k.second); }
    }
    std::vector<std::vector<std::uint32_t>> schleifen;
    std::map<std::pair<std::uint32_t, std::uint32_t>, char> benutzt;
    for (const auto& [a0, ziele] : raus) {
        for (const std::uint32_t b0 : ziele) {
            if (benutzt.count({a0, b0}) != 0) { continue; }
            std::vector<std::uint32_t> s = {a0};
            bool gut = true;
            std::uint32_t a = a0, b = b0;
            benutzt[{a, b}] = 1;
            while (b != a0) {
                const auto it = raus.find(b);
                if (it == raus.end() || it->second.size() != 1 || s.size() > d.p.size()) {
                    gut = false;
                    break;
                }
                s.push_back(b);
                a = b;
                b = it->second.front();
                if (benutzt.count({a, b}) != 0) {
                    gut = false;
                    break;
                }
                benutzt[{a, b}] = 1;
            }
            ++r.raender;
            if (!gut || raus.at(a0).size() != 1 || s.size() < 3) { continue; }
            bool sauber = true;
            for (const std::uint32_t q : s) { sauber = sauber && mehrfach[q] == 0; }
            if (sauber) { schleifen.push_back(std::move(s)); }
        }
    }
    r.t = t;
    for (const std::vector<std::uint32_t>& s : schleifen) {
        const std::size_t n = s.size();
        V c{};
        for (const std::uint32_t q : s) { c = c + d.p[q]; }
        c = c * (1.0 / static_cast<double>(n));
        V nn{};
        for (std::size_t i = 0; i < n; ++i) { nn = nn + cross(d.p[s[i]] - c, d.p[s[(i + 1) % n]] - c); }
        if (len(nn) < 1e-9) { continue; }
        nn = norm(nn);   // Umlauf des Randes wie im Netz; der Deckel zeigt in die Gegenrichtung
        bool eben = true;
        for (const std::uint32_t q : s) { eben = eben && std::fabs(dot(nn, d.p[q] - c)) <= kDeckelEben; }
        if (!eben) { continue; }
        // konvex: jede Ecke knickt um nn herum (gerade Durchgaenge erlaubt), zusammen genau eine Umdrehung
        bool konvex = true;
        double winkel = 0;
        std::size_t ecke = n;
        for (std::size_t i = 0; i < n && konvex; ++i) {
            const V e1 = d.p[s[i]] - d.p[s[(i + n - 1) % n]];
            const V e2 = d.p[s[(i + 1) % n]] - d.p[s[i]];
            const double l1 = len(e1), l2 = len(e2);
            if (l1 < 1e-9 || l2 < 1e-9) {
                konvex = false;
                break;
            }
            const double sinus = dot(cross(e1, e2), nn) / (l1 * l2);
            const double cosinus = dot(e1, e2) / (l1 * l2);
            if (sinus < -1e-3) { konvex = false; }
            if (sinus > 1e-3 && ecke == n) { ecke = i; }
            winkel += std::atan2(sinus, cosinus);
        }
        if (!konvex || ecke == n || std::fabs(winkel - 2.0 * 3.14159265358979323846) > 1e-3) { continue; }
        // Faecher von einer echten Ecke aus, Umlauf umgekehrt (die Kante a -> b des Netzes ist im Deckel b -> a)
        for (std::size_t k = 1; k + 1 < n; ++k) {
            const std::uint32_t p0 = s[ecke], p1 = s[(ecke + k + 1) % n], p2 = s[(ecke + k) % n];
            r.t.dreiecke.push_back({quelle[p0], quelle[p1], quelle[p2]});
            if (!t.dreieckShader.empty()) { r.t.dreieckShader.push_back(caulk); }
        }
        ++r.ebenKonvex;
    }
    return r;
}

// OBJBRUSH3 T2b: der naechste Punkt des Dreiecks (a, b, c) zu p (Ericson, Real-Time Collision Detection 5.1.5)
V naechsterPunkt(V p, V a, V b, V c) {
    const V ab = b - a, ac = c - a, ap = p - a;
    const double d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) { return a; }
    const V bp = p - b;
    const double d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) { return b; }
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) { return a + ab * (d1 / (d1 - d3)); }
    const V cp = p - c;
    const double d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) { return c; }
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) { return a + ac * (d2 / (d2 - d6)); }
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) { return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6))); }
    const double den = 1.0 / (va + vb + vc);
    return a + ab * (vb * den) + ac * (vc * den);
}

// OBJBRUSH3 T2b: die Dreiecke eines Netzes in einem Raster (Abstandsfragen in der Naehe)
struct DreieckRaster {
    std::vector<std::array<V, 3>> tri;
    V mn{};
    double zelle = 1;
    int nx = 1, ny = 1, nz = 1;
    std::vector<std::vector<std::uint32_t>> zellen;
    void bauen(std::vector<std::array<V, 3>> t, double z) {
        tri = std::move(t);
        V mx{-1e300, -1e300, -1e300};
        mn = {1e300, 1e300, 1e300};
        for (const auto& d : tri) {
            for (const V& q : d) {
                mn = {std::min(mn.x, q.x), std::min(mn.y, q.y), std::min(mn.z, q.z)};
                mx = {std::max(mx.x, q.x), std::max(mx.y, q.y), std::max(mx.z, q.z)};
            }
        }
        if (tri.empty()) { return; }
        zelle = std::max(z, std::max({mx.x - mn.x, mx.y - mn.y, mx.z - mn.z}) / 96.0);
        nx = static_cast<int>((mx.x - mn.x) / zelle) + 1;
        ny = static_cast<int>((mx.y - mn.y) / zelle) + 1;
        nz = static_cast<int>((mx.z - mn.z) / zelle) + 1;
        zellen.assign(static_cast<std::size_t>(nx) * static_cast<std::size_t>(ny) * static_cast<std::size_t>(nz), {});
        for (std::size_t i = 0; i < tri.size(); ++i) {
            V a{1e300, 1e300, 1e300}, b{-1e300, -1e300, -1e300};
            for (const V& q : tri[i]) {
                a = {std::min(a.x, q.x), std::min(a.y, q.y), std::min(a.z, q.z)};
                b = {std::max(b.x, q.x), std::max(b.y, q.y), std::max(b.z, q.z)};
            }
            besuchen(a, b, [&](std::size_t k) { zellen[k].push_back(static_cast<std::uint32_t>(i)); });
        }
    }
    template <class F>
    void besuchen(V a, V b, F f) const {
        const auto ix = [&](double v, double m, int n) { return std::clamp(static_cast<int>(std::floor((v - m) / zelle)), 0, n - 1); };
        const int x0 = ix(a.x, mn.x, nx), x1 = ix(b.x, mn.x, nx), y0 = ix(a.y, mn.y, ny), y1 = ix(b.y, mn.y, ny), z0 = ix(a.z, mn.z, nz), z1 = ix(b.z, mn.z, nz);
        for (int z = z0; z <= z1; ++z) {
            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) { f((static_cast<std::size_t>(z) * static_cast<std::size_t>(ny) + static_cast<std::size_t>(y)) * static_cast<std::size_t>(nx) + static_cast<std::size_t>(x)); }
            }
        }
    }
    // der kleinste Abstand von p zu einem Dreieck, hoechstens r (sonst r und kein Dreieck); naechster: welches, und der Punkt darauf
    double abstand(V p, double r, std::uint32_t* naechster = nullptr, V* punkt = nullptr) const {
        double best = r;
        if (tri.empty()) { return best; }
        besuchen(p - V{r, r, r}, p + V{r, r, r}, [&](std::size_t k) {
            for (const std::uint32_t i : zellen[k]) {
                const V q = naechsterPunkt(p, tri[i][0], tri[i][1], tri[i][2]);
                const double dd = len(q - p);
                if (dd < best) {
                    best = dd;
                    if (naechster != nullptr) { *naechster = i; }
                    if (punkt != nullptr) { *punkt = q; }
                }
            }
        });
        return best;
    }
};

// OBJBRUSH3 T2b: "Simplify curved surfaces" - ein offener Teil wird vor dem Zerlegen vereinfacht, damit gekruemmte Flaechen (je Dreieck
// eine Ebene: ein Prisma je Dreieck) weniger Ebenen haben. Halbkanten zusammenlegen (ein Punkt u faellt auf seinen Nachbarn v; die
// uebrigen Punkte behalten Lage und uv), der Reihe nach nach dem Fehler der Quadriken (Garland/Heckbert 1997), aber nur, wenn
//   - u im Inneren liegt (jede Kante mit zwei Dreiecken, ein Faecher), keine Naht hat (ein uv, ein Shader) - Raender, Naehte und
//     Atlasgrenzen bleiben genau, und keine Nachbarschaft entsteht doppelt (Link-Bedingung),
//   - kein neues Dreieck kippt (Normale hoechstens 60 Grad gedreht),
//   - kein Punkt der neuen Dreiecke weiter als delta vom Netz liegt: Proben im Abstand h, der Abstand zum Netz ist 1-lipschitz, also
//     gilt zwischen den Proben hoechstens Probe + 0,58 h - genommen nur, wenn das unter delta bleibt,
//   - die Punkte, Kantenmitten und Schwerpunkte des Netzes unter dem Faecher hoechstens delta von den neuen Dreiecken liegen,
//   - die Textur an jeder Probe hoechstens delta (in Einheiten auf der Flaeche) verschoben ist.
struct Vereinfacher {
    const Daten& d;
    const ImportTeil& t;
    std::vector<std::string> triShader;   // je d.tri (leer: einer)
    double delta = 0;
    DreieckRaster netz;
    std::vector<std::array<std::uint32_t, 3>> tri, triUv;   // aktuell (geschweisst) und uv-Indizes (ImportTeil)
    std::vector<char> lebt;
    std::vector<std::vector<std::uint32_t>> anPunkt;   // Dreiecke je Punkt
    std::vector<char> frei;
    std::vector<std::uint32_t> stand;   // je Punkt: aendert sich sein Faecher, gelten alte Kandidaten nicht mehr
    std::vector<char> punktWeg;
    struct Probe {
        V p;
    };
    std::vector<Probe> proben;                         // Punkte, Kantenmitten, Schwerpunkte des Netzes
    std::vector<std::vector<std::uint32_t>> probenAn;  // je Dreieck die Proben, die es vertritt
    std::vector<double> stProEinheit;                   // je Dreieck des Netzes: Einheiten auf der Flaeche je Einheit st (0: ohne)

    V normale(const std::array<std::uint32_t, 3>& x) const { return cross(d.p[x[1]] - d.p[x[0]], d.p[x[2]] - d.p[x[0]]); }

    std::array<double, 2> uvVon(std::uint32_t uvIndex) const {
        return uvIndex < d.uv.size() ? d.uv[uvIndex] : std::array<double, 2>{0, 0};
    }

    void vorbereiten() {
        tri = d.tri;
        triUv = d.triUv;
        lebt.assign(tri.size(), 1);
        anPunkt.assign(d.p.size(), {});
        for (std::size_t i = 0; i < tri.size(); ++i) {
            for (const std::uint32_t q : tri[i]) { anPunkt[q].push_back(static_cast<std::uint32_t>(i)); }
        }
        stand.assign(d.p.size(), 0);
        punktWeg.assign(d.p.size(), 0);
        std::map<std::pair<std::uint32_t, std::uint32_t>, int> kanten;
        for (const auto& x : tri) {
            for (std::size_t k = 0; k < 3; ++k) { ++kanten[{x[k], x[(k + 1) % 3]}]; }
        }
        frei.assign(d.p.size(), 1);
        for (const auto& [k, n] : kanten) {
            const auto g = kanten.find({k.second, k.first});
            if (n != 1 || g == kanten.end() || g->second != 1) {
                frei[k.first] = 0;
                frei[k.second] = 0;
            }
        }
        for (std::size_t q = 0; q < d.p.size(); ++q) {
            if (frei[q] == 0 || anPunkt[q].empty()) {
                frei[q] = 0;
                continue;
            }
            // ein Faecher: so viele Nachbarn wie Dreiecke; ein uv und ein Shader
            std::vector<std::uint32_t> nb;
            const std::uint32_t erst = anPunkt[q].front();
            std::array<double, 2> uv0{};
            for (const std::uint32_t i : anPunkt[q]) {
                for (std::size_t k = 0; k < 3; ++k) {
                    if (tri[i][k] == q) {
                        const std::array<double, 2> uv = uvVon(triUv[i][k]);
                        if (i == erst) { uv0 = uv; }
                        if (t.hatUv && (std::fabs(uv[0] - uv0[0]) > kStGleich || std::fabs(uv[1] - uv0[1]) > kStGleich)) { frei[q] = 0; }
                    } else if (std::find(nb.begin(), nb.end(), tri[i][k]) == nb.end()) {
                        nb.push_back(tri[i][k]);
                    }
                }
                if (!triShader.empty() && triShader[i] != triShader[erst]) { frei[q] = 0; }
            }
            if (nb.size() != anPunkt[q].size()) { frei[q] = 0; }
        }
        std::vector<std::array<V, 3>> alle;
        for (const auto& x : tri) { alle.push_back({d.p[x[0]], d.p[x[1]], d.p[x[2]]}); }
        netz.bauen(std::move(alle), std::max(delta * 2.0, 1.0));
        // Proben des Netzes: je Dreieck sein Schwerpunkt, die Mitten seiner Kanten, seine Ecken (jeder Punkt einmal)
        probenAn.assign(tri.size(), {});
        std::vector<char> punktGenommen(d.p.size(), 0);
        std::set<std::pair<std::uint32_t, std::uint32_t>> kanteGenommen;
        stProEinheit.assign(tri.size(), 0.0);
        for (std::size_t i = 0; i < tri.size(); ++i) {
            const auto& x = tri[i];
            const auto neu = [&](V q) {
                probenAn[i].push_back(static_cast<std::uint32_t>(proben.size()));
                proben.push_back({q});
            };
            neu((d.p[x[0]] + d.p[x[1]] + d.p[x[2]]) * (1.0 / 3.0));
            for (std::size_t k = 0; k < 3; ++k) {
                const std::uint32_t a = x[k], b = x[(k + 1) % 3];
                if (kanteGenommen.insert({std::min(a, b), std::max(a, b)}).second) { neu((d.p[a] + d.p[b]) * 0.5); }
                if (punktGenommen[a] == 0) {
                    punktGenommen[a] = 1;
                    neu(d.p[a]);
                }
            }
            if (t.hatUv) {
                const auto u0 = uvVon(triUv[i][0]), u1 = uvVon(triUv[i][1]), u2 = uvVon(triUv[i][2]);
                const double fst = std::fabs((u1[0] - u0[0]) * (u2[1] - u0[1]) - (u2[0] - u0[0]) * (u1[1] - u0[1]));
                const double fw = len(normale(x));
                if (fst > 1e-12) { stProEinheit[i] = std::sqrt(fw / fst); }
            }
        }
    }

    // die Abbildung eines (neuen) Dreiecks an p: baryzentrisch aus seinen Ecken
    static std::array<double, 3> bary(V p, V a, V b, V c) {
        const V v0 = b - a, v1 = c - a, v2 = p - a;
        const double d00 = dot(v0, v0), d01 = dot(v0, v1), d11 = dot(v1, v1), d20 = dot(v2, v0), d21 = dot(v2, v1);
        const double den = d00 * d11 - d01 * d01;
        if (std::fabs(den) < 1e-18) { return {1, 0, 0}; }
        const double v = (d11 * d20 - d01 * d21) / den, w = (d00 * d21 - d01 * d20) / den;
        return {1 - v - w, v, w};
    }

    // Die neuen Dreiecke liegen hoechstens delta vom Netz, ihre Textur ist hoechstens delta verschoben
    bool nahAmNetz(const std::array<std::uint32_t, 3>& x, const std::array<std::uint32_t, 3>& xuv) const {
        const V a = d.p[x[0]], b = d.p[x[1]], c = d.p[x[2]];
        const double kante = std::max({len(b - a), len(c - b), len(a - c)});
        const int n = std::clamp(static_cast<int>(std::ceil(kante / (delta * 0.5))), 1, 64);
        const double h = kante / n;
        const double grenze = delta - 0.58 * h;
        if (grenze <= 0) { return false; }
        const auto ua = uvVon(xuv[0]), ub = uvVon(xuv[1]), uc = uvVon(xuv[2]);
        for (int i = 0; i <= n; ++i) {
            for (int j = 0; i + j <= n; ++j) {
                const double wb = static_cast<double>(i) / n, wc = static_cast<double>(j) / n;
                const V p = a * (1 - wb - wc) + b * wb + c * wc;
                std::uint32_t k = 0;
                V q{};
                const double ab = netz.abstand(p, delta + 1e-9, &k, &q);
                if (ab > grenze) { return false; }
                if (t.hatUv && stProEinheit[k] > 0) {
                    const auto& o = d.tri[k];
                    const auto w = bary(q, d.p[o[0]], d.p[o[1]], d.p[o[2]]);
                    const auto o0 = uvVon(d.triUv[k][0]), o1 = uvVon(d.triUv[k][1]), o2 = uvVon(d.triUv[k][2]);
                    const double so = o0[0] * w[0] + o1[0] * w[1] + o2[0] * w[2], to = o0[1] * w[0] + o1[1] * w[1] + o2[1] * w[2];
                    const double sn = ua[0] * (1 - wb - wc) + ub[0] * wb + uc[0] * wc, tn = ua[1] * (1 - wb - wc) + ub[1] * wb + uc[1] * wc;
                    if (std::hypot(sn - so, tn - to) * stProEinheit[k] > delta) { return false; }
                }
            }
        }
        return true;
    }

    // u faellt auf v; false: nicht erlaubt (nichts geaendert)
    bool zusammenlegen(std::uint32_t u, std::uint32_t v) {
        if (frei[u] == 0 || punktWeg[u] != 0 || punktWeg[v] != 0 || u == v) { return false; }
        std::vector<std::uint32_t> nbU, nbV, beide;
        for (const std::uint32_t i : anPunkt[u]) {
            for (const std::uint32_t q : tri[i]) {
                if (q != u && std::find(nbU.begin(), nbU.end(), q) == nbU.end()) { nbU.push_back(q); }
            }
        }
        if (std::find(nbU.begin(), nbU.end(), v) == nbU.end()) { return false; }
        for (const std::uint32_t i : anPunkt[v]) {
            for (const std::uint32_t q : tri[i]) {
                if (q != v && std::find(nbV.begin(), nbV.end(), q) == nbV.end()) { nbV.push_back(q); }
            }
        }
        std::vector<std::uint32_t> mitV;   // die Dreiecke mit der Kante u-v (fallen weg)
        for (const std::uint32_t i : anPunkt[u]) {
            if (tri[i][0] == v || tri[i][1] == v || tri[i][2] == v) { mitV.push_back(i); }
        }
        if (mitV.size() != 2) { return false; }
        for (const std::uint32_t q : nbU) {
            if (std::find(nbV.begin(), nbV.end(), q) != nbV.end()) { beide.push_back(q); }
        }
        if (beide.size() != 2) { return false; }   // Link-Bedingung: nur die beiden Spitzen der Dreiecke an u-v
        // das uv von v auf dieser Seite (beide Dreiecke an u-v gleich)
        std::uint32_t uvV = 0;
        for (std::size_t m = 0; m < mitV.size(); ++m) {
            for (std::size_t k = 0; k < 3; ++k) {
                if (tri[mitV[m]][k] != v) { continue; }
                if (m == 0) {
                    uvV = triUv[mitV[m]][k];
                } else if (t.hatUv) {
                    const auto a = uvVon(uvV), b = uvVon(triUv[mitV[m]][k]);
                    if (std::fabs(a[0] - b[0]) > kStGleich || std::fabs(a[1] - b[1]) > kStGleich) { return false; }
                }
            }
        }
        // die neuen Dreiecke
        std::vector<std::uint32_t> geaendert;
        std::vector<std::array<std::uint32_t, 3>> neuTri, neuUv;
        for (const std::uint32_t i : anPunkt[u]) {
            if (std::find(mitV.begin(), mitV.end(), i) != mitV.end()) { continue; }
            std::array<std::uint32_t, 3> x = tri[i], xu = triUv[i];
            for (std::size_t k = 0; k < 3; ++k) {
                if (x[k] == u) {
                    x[k] = v;
                    xu[k] = uvV;
                }
            }
            const V n0 = normale(tri[i]), n1 = normale(x);
            if (len(n1) < 1e-6 || dot(norm(n0), norm(n1)) < 0.5) { return false; }
            if (!triShader.empty() && triShader[i] != triShader[mitV.front()]) { return false; }
            if (!nahAmNetz(x, xu)) { return false; }
            geaendert.push_back(i);
            neuTri.push_back(x);
            neuUv.push_back(xu);
        }
        // die Proben unter dem Faecher von u: jede hoechstens delta von einem der neuen Dreiecke
        std::vector<std::pair<std::uint32_t, std::uint32_t>> umzug;   // Probe -> neues Dreieck (Index in geaendert)
        for (const std::uint32_t i : anPunkt[u]) {
            for (const std::uint32_t pr : probenAn[i]) {
                double best = 1e300;
                std::uint32_t wo = 0;
                for (std::size_t m = 0; m < neuTri.size(); ++m) {
                    const V q = naechsterPunkt(proben[pr].p, d.p[neuTri[m][0]], d.p[neuTri[m][1]], d.p[neuTri[m][2]]);
                    const double dd = len(q - proben[pr].p);
                    if (dd < best) {
                        best = dd;
                        wo = static_cast<std::uint32_t>(m);
                    }
                }
                if (best > delta) { return false; }
                umzug.emplace_back(pr, wo);
            }
        }
        // ausfuehren
        for (const std::uint32_t i : mitV) {
            lebt[i] = 0;
            for (const std::uint32_t q : tri[i]) {
                auto& l = anPunkt[q];
                l.erase(std::remove(l.begin(), l.end(), i), l.end());
            }
        }
        for (const std::uint32_t i : anPunkt[u]) { probenAn[i].clear(); }
        for (const std::uint32_t i : mitV) { probenAn[i].clear(); }
        for (std::size_t m = 0; m < geaendert.size(); ++m) {
            tri[geaendert[m]] = neuTri[m];
            triUv[geaendert[m]] = neuUv[m];
            anPunkt[v].push_back(geaendert[m]);
        }
        for (const auto& [pr, wo] : umzug) { probenAn[geaendert[wo]].push_back(pr); }
        anPunkt[u].clear();
        punktWeg[u] = 1;
        ++stand[v];
        for (const std::uint32_t q : nbU) { ++stand[q]; }
        return true;
    }

    // Kosten u -> v: Quadrik der Ebenen um u, an v
    double kosten(std::uint32_t u, std::uint32_t v) const {
        double k = 0;
        for (const std::uint32_t i : anPunkt[u]) {
            const V n = norm(normale(tri[i]));
            const double dd = dot(n, d.p[v] - d.p[tri[i][0]]);
            k += dd * dd;
        }
        return k;
    }

    void laufen() {
        struct Kand {
            double k;
            std::uint32_t u, v, stand;
            bool operator<(const Kand& o) const { return k > o.k; }   // kleinste Kosten zuerst
        };
        std::priority_queue<Kand> schlange;
        const auto anbieten = [&](std::uint32_t u) {
            if (frei[u] == 0 || punktWeg[u] != 0) { return; }
            std::vector<std::uint32_t> nb;
            for (const std::uint32_t i : anPunkt[u]) {
                for (const std::uint32_t q : tri[i]) {
                    if (q != u && std::find(nb.begin(), nb.end(), q) == nb.end()) { nb.push_back(q); }
                }
            }
            for (const std::uint32_t v : nb) { schlange.push({kosten(u, v), u, v, stand[u]}); }
        };
        for (std::uint32_t q = 0; q < static_cast<std::uint32_t>(d.p.size()); ++q) { anbieten(q); }
        while (!schlange.empty()) {
            const Kand k = schlange.top();
            schlange.pop();
            if (punktWeg[k.u] != 0 || punktWeg[k.v] != 0 || k.stand != stand[k.u]) { continue; }
            if (!zusammenlegen(k.u, k.v)) { continue; }
            std::vector<std::uint32_t> neu = {k.v};
            for (const std::uint32_t i : anPunkt[k.v]) {
                for (const std::uint32_t q : tri[i]) {
                    if (std::find(neu.begin(), neu.end(), q) == neu.end()) { neu.push_back(q); }
                }
            }
            for (const std::uint32_t q : neu) { anbieten(q); }
        }
    }
};

ImportTeil vereinfachen(const ImportTeil& t, const Daten& d, double delta) {
    Vereinfacher v{d, t};
    v.delta = delta;
    if (t.dreieckShader.size() == t.dreiecke.size()) {
        for (const std::size_t q : d.triQuelle) { v.triShader.push_back(t.dreieckShader[q]); }
    }
    v.vorbereiten();
    v.laufen();
    ImportTeil r = t;
    r.dreiecke.clear();
    r.dreieckShader.clear();
    for (std::size_t i = 0; i < v.tri.size(); ++i) {
        if (v.lebt[i] == 0) { continue; }
        r.dreiecke.push_back(v.triUv[i]);   // die uv-Indizes sind Punkte des Teils (Lage wie der geschweisste Punkt)
        if (!v.triShader.empty()) { r.dreieckShader.push_back(v.triShader[i]); }
    }
    return r;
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

// OBJBRUSH2: die verallgemeinerte Windungszahl eines Netzes schnell (Barill et al. 2018, "Fast Winding Numbers for Soups and Clouds",
// erste Ordnung): eine ferne Gruppe von Dreiecken zaehlt als ein Dipol (Summe Flaeche mal Normale in ihrem Schwerpunkt), nahe Dreiecke
// genau mit ihrem Raumwinkel (van Oosterom und Strackee). Fern heisst weiter als dreimal der Radius der Gruppe.
struct WindungsBaum {
    struct Knoten {
        V mitte{};
        V normale{};
        double radius = 0;
        int a = -1;
        int b = -1;
        std::size_t von = 0;
        std::size_t bis = 0;
    };
    std::vector<std::array<V, 3>> tri;
    std::vector<Knoten> k;

    void bauen(std::vector<std::array<V, 3>> t) {
        tri = std::move(t);
        k.clear();
        if (!tri.empty()) { (void)teil(0, tri.size()); }
    }

    int teil(std::size_t von, std::size_t bis) {
        Knoten n;
        double summe = 0;
        V mn{1e300, 1e300, 1e300}, mx{-1e300, -1e300, -1e300}, schwer{};
        for (std::size_t i = von; i < bis; ++i) {
            const auto& t = tri[i];
            const V c = (t[0] + t[1] + t[2]) * (1.0 / 3.0);
            const V a = cross(t[1] - t[0], t[2] - t[0]) * 0.5;
            n.normale = n.normale + a;
            n.mitte = n.mitte + c * len(a);
            schwer = schwer + c;
            summe += len(a);
            mn = {std::min(mn.x, c.x), std::min(mn.y, c.y), std::min(mn.z, c.z)};
            mx = {std::max(mx.x, c.x), std::max(mx.y, c.y), std::max(mx.z, c.z)};
        }
        n.mitte = summe > 1e-12 ? n.mitte * (1.0 / summe) : schwer * (1.0 / static_cast<double>(bis - von));
        for (std::size_t i = von; i < bis; ++i) {
            for (const V& q : tri[i]) { n.radius = std::max(n.radius, len(q - n.mitte)); }
        }
        const int ich = static_cast<int>(k.size());
        k.push_back(n);
        if (bis - von <= 8) {
            k[static_cast<std::size_t>(ich)].von = von;
            k[static_cast<std::size_t>(ich)].bis = bis;
            return ich;
        }
        const V ausd = mx - mn;
        const int achse = ausd.x >= ausd.y && ausd.x >= ausd.z ? 0 : (ausd.y >= ausd.z ? 1 : 2);
        const auto lage = [achse](const std::array<V, 3>& t) {
            const V c = t[0] + t[1] + t[2];
            return achse == 0 ? c.x : (achse == 1 ? c.y : c.z);
        };
        const std::size_t m = von + (bis - von) / 2;
        std::nth_element(tri.begin() + static_cast<std::ptrdiff_t>(von), tri.begin() + static_cast<std::ptrdiff_t>(m), tri.begin() + static_cast<std::ptrdiff_t>(bis),
                         [&](const std::array<V, 3>& x, const std::array<V, 3>& y) { return lage(x) < lage(y); });
        const int a = teil(von, m);
        const int b = teil(m, bis);
        k[static_cast<std::size_t>(ich)].a = a;
        k[static_cast<std::size_t>(ich)].b = b;
        return ich;
    }

    [[nodiscard]] double wert(V q) const {
        double summe = 0;
        std::vector<int> stapel;
        if (!k.empty()) { stapel.push_back(0); }
        while (!stapel.empty()) {
            const Knoten& n = k[static_cast<std::size_t>(stapel.back())];
            stapel.pop_back();
            const V r = n.mitte - q;
            const double ab = len(r);
            if (ab > 3.0 * n.radius && ab > 1e-12) {
                summe += dot(r, n.normale) / (ab * ab * ab);
                continue;
            }
            if (n.a < 0) {
                for (std::size_t i = n.von; i < n.bis; ++i) {
                    const V a = tri[i][0] - q, b = tri[i][1] - q, c = tri[i][2] - q;
                    const double la = len(a), lb = len(b), lc = len(c);
                    summe += 2.0 * std::atan2(dot(a, cross(b, c)), la * lb * lc + dot(a, b) * lc + dot(b, c) * la + dot(c, a) * lb);
                }
                continue;
            }
            stapel.push_back(n.a);
            stapel.push_back(n.b);
        }
        return summe / (4.0 * 3.14159265358979323846);
    }
};

}  // namespace

struct ImportWindung {
    WindungsBaum baum;
};

namespace {

// OBJBRUSH5: die Ebene einer Seite aus ihren drei Punkten ((p2-p0) x (p1-p0) = n)
Ebene ebeneAusSeite(const ImportSeite& s) {
    const V a = vonP(s.p[0]), b = vonP(s.p[1]), c = vonP(s.p[2]);
    const V n = norm(cross(c - a, b - a));
    return {n, dot(n, a), -1};
}

// OBJBRUSH7: behaelt q3map2 den Brush, wie die .map ihn schreibt? Die Punkte der Seiten so, wie q3map2 sie liest (kartenformat.cpp dezimal:
// "%10.10lf", Parse1DMatrix: atof), dann wie q3map2 (NRC 20260114):
// - map.cpp MapPlaneFromPoints :439 (PlaneFromPoints qmath.h :196 in double), FindFloatPlane :340 (Plane3f, SnapPlaneImproved :301 mit
//   SnapNormal :139, PlaneEqual :60 mit normalEpsilon 0,00005 und distanceEpsilon 0,005 aus q3map2.h :2084/:2098, dazu die drei Punkte
//   naeher als distanceEpsilon) und RemoveDuplicateBrushPlanes :1128: keine Ebene (bad normal), doppelt oder gespiegelt - gespiegelt
//   verwirft q3map2 den Brush, die beiden anderen melden sich ("degenerate plane", "duplicate plane"). Verglichen wird nur mit den Ebenen
//   desselben Brushs (die der anderen kennt der Import nicht).
// - brush.cpp CreateBrushWindings :318-405 (brushMinMaxFromPlanes :297, solve3Planes :254, BaseWindingForPlaneAccu polylib.cpp :150,
//   ChopWindingInPlaceAccu :478, FixWindingAccu :217 mit SnapWeldVectorAccu :113, float-Windungen) und BoundBrush :48 (der Kasten der
//   Windungen in jeder Achse echt ausgedehnt und in +-65536). Sonst verwirft q3map2 ihn ohne Meldung (FinishBrush map.cpp :786).
namespace q3 {

struct D3 {
    double v[3] = {0, 0, 0};
    double& operator[](std::size_t i) { return v[i]; }
    double operator[](std::size_t i) const { return v[i]; }
};
D3 minus(const D3& a, const D3& b) { return {{a[0] - b[0], a[1] - b[1], a[2] - b[2]}}; }
double punkt(const D3& a, const D3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
D3 kreuz(const D3& a, const D3& b) { return {{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}}; }

struct EbeneD {   // Plane3
    D3 n;
    double d = 0;
};
struct EbeneF {   // Plane3f
    float n[3] = {0, 0, 0};
    float d = 0;
};

constexpr double kNormalEps = 0.00005;    // normalEpsilon (Q3MAP2_EXPERIMENTAL_SNAP_NORMAL_FIX)
constexpr double kAbstandEps = 0.005;     // distanceEpsilon (Q3MAP2_EXPERIMENTAL_HIGH_PRECISION_MATH_FIXES)
constexpr double kOnEps = 0.1;            // ON_EPSILON (polylib.h)
constexpr double kEntartet = 0.1;         // DEGENERATE_EPSILON (brush.cpp :159)
constexpr double kSnap = 0.01;            // SNAP_EPSILON (brush.cpp :67)
constexpr double kFein = static_cast<double>(1.1920928955078125e-07F) * 0.5;   // ChopWindingInPlaceAccu: FLT_EPSILON * 0.5
constexpr float kWelt = 65536.0F;         // MAX_WORLD_COORD

// SnapNormal (map.cpp :139-199, Q3MAP2_EXPERIMENTAL_SNAP_NORMAL_FIX)
bool snapNormal(float (&n)[3]) {
    bool geaendert = false;
    if ((n[0] != 0 || n[1] != 0) && std::fabs(n[0]) < 0.00025F && std::fabs(n[1]) < 0.00025F) {
        n[0] = n[1] = 0;
        geaendert = true;
    } else if ((n[0] != 0 || n[2] != 0) && std::fabs(n[0]) < 0.00025F && std::fabs(n[2]) < 0.00025F) {
        n[0] = n[2] = 0;
        geaendert = true;
    } else if ((n[2] != 0 || n[1] != 0) && std::fabs(n[2]) < 0.00025F && std::fabs(n[1]) < 0.00025F) {
        n[2] = n[1] = 0;
        geaendert = true;
    }
    for (float& c : n) {
        if (c != 0 && -kNormalEps < c && c < kNormalEps) {
            c = 0;
            geaendert = true;
        }
    }
    if (geaendert) {   // VectorNormalize (qmath.h :143): in double
        const double x = n[0], y = n[1], z = n[2];
        const double l = std::sqrt(x * x + y * y + z * z);
        if (l == 0) {
            n[0] = n[1] = n[2] = 0;
        } else {
            n[0] = static_cast<float>(x / l);
            n[1] = static_cast<float>(y / l);
            n[2] = static_cast<float>(z / l);
        }
    }
    return geaendert;
}

// SnapPlaneImproved (map.cpp :301-328) mit den drei Punkten
void snapEbene(EbeneF& e, const std::array<D3, 3>& p) {
    if (snapNormal(e.n)) {
        D3 c{};
        for (const D3& q : p) {
            for (std::size_t i = 0; i < 3; ++i) { c[i] += q[i]; }
        }
        for (std::size_t i = 0; i < 3; ++i) { c[i] /= 3.0; }
        e.d = static_cast<float>(static_cast<double>(e.n[0]) * c[0] + static_cast<double>(e.n[1]) * c[1] + static_cast<double>(e.n[2]) * c[2]);
    }
    int null = 0;
    for (const float c : e.n) { null += c == 0 ? 1 : 0; }
    if (null > 1) {   // VectorIsOnAxis (qmath.h :170)
        const float ganz = std::rint(e.d);
        if (-kAbstandEps < e.d - ganz && e.d - ganz < kAbstandEps) { e.d = ganz; }
    }
}

// PlaneEqual (map.cpp :60-79)
bool ebeneGleich(const EbeneF& p, const EbeneF& e) {
    const auto ne = static_cast<float>(kNormalEps);
    const auto de = static_cast<float>(kAbstandEps);
    if (!(p.d == e.d || std::fabs(p.d - e.d) < de)) { return false; }
    for (std::size_t i = 0; i < 3; ++i) {
        if (!(p.n[i] == e.n[i] || std::fabs(p.n[i] - e.n[i]) < ne)) { return false; }
    }
    return true;
}

double abstandF(const EbeneF& e, const D3& q) {   // plane3_distance_to_point (plane.h :162)
    return q[0] * static_cast<double>(e.n[0]) + q[1] * static_cast<double>(e.n[1]) + q[2] * static_cast<double>(e.n[2]) - static_cast<double>(e.d);
}

// solve3Planes (brush.cpp :254-295)
bool dreiEbenen(const EbeneD& p1, const EbeneD& p2, const EbeneD& p3, D3& aus) {
    const double m[3][3] = {{p1.n[0], p1.n[1], p1.n[2]}, {p2.n[0], p2.n[1], p2.n[2]}, {p3.n[0], p3.n[1], p3.n[2]}};
    const double b[3] = {p1.d, p2.d, p3.d};
    const auto det3 = [](const double (&a)[3][3]) {
        return a[0][0] * (a[1][1] * a[2][2] - a[2][1] * a[1][2]) - a[0][1] * (a[1][0] * a[2][2] - a[2][0] * a[1][2]) +
               a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
    };
    const double det = det3(m);
    if (std::fabs(det) < 1e-9) { return false; }
    const double mx[3][3] = {{b[0], m[0][1], m[0][2]}, {b[1], m[1][1], m[1][2]}, {b[2], m[2][1], m[2][2]}};
    const double my[3][3] = {{m[0][0], b[0], m[0][2]}, {m[1][0], b[1], m[1][2]}, {m[2][0], b[2], m[2][2]}};
    const double mz[3][3] = {{m[0][0], m[0][1], b[0]}, {m[1][0], m[1][1], b[1]}, {m[2][0], m[2][1], b[2]}};
    aus[0] = det3(mx) / det;
    aus[1] = det3(my) / det;
    aus[2] = det3(mz) / det;
    return true;
}

// SnapWeldVectorAccu (brush.cpp :113-151)
D3 schweissen(const D3& a, const D3& b) {
    D3 r;
    for (std::size_t i = 0; i < 3; ++i) {
        const double ai = std::rint(a[i]), bi = std::rint(b[i]);
        const double ad = std::fabs(ai - a[i]), bd = std::fabs(bi - b[i]);
        if (ad < bd) {
            r[i] = ad < kSnap ? ai : a[i];
        } else {
            r[i] = bd < kSnap ? bi : b[i];
        }
    }
    return r;
}

// FixWindingAccu (brush.cpp :217-250)
void reparieren(std::vector<D3>& w) {
    while (w.size() > 1) {
        bool fertig = true;
        for (std::size_t j = 0, i = w.size() - 1; j < w.size(); i = j++) {
            const D3 d = minus(w[i], w[j]);
            if (std::sqrt(punkt(d, d)) < kEntartet) {
                w[i] = schweissen(w[i], w[j]);
                w.erase(w.begin() + static_cast<std::ptrdiff_t>(j));
                fertig = false;
                break;
            }
        }
        if (fertig) { break; }
    }
}

// ChopWindingInPlaceAccu (polylib.cpp :478-596) mit crudeEpsilon 0: die Vorderseite bleibt. f, ab, seite: Arbeitsspeicher
struct Puffer {
    std::vector<D3> f;
    std::vector<double> ab;
    std::vector<int> seite;
};
void hacken(std::vector<D3>& w, const EbeneD& e, Puffer& pu) {
    const std::size_t n = w.size();
    std::vector<double>& ab = pu.ab;
    std::vector<int>& seite = pu.seite;
    ab.resize(n + 1);
    seite.resize(n + 1);
    std::size_t vorn = 0, hinten = 0;
    for (std::size_t i = 0; i < n; ++i) {
        ab[i] = punkt(w[i], e.n) - e.d;
        seite[i] = ab[i] > kFein ? 0 : (ab[i] < -kFein ? 1 : 2);
        vorn += seite[i] == 0 ? 1 : 0;
        hinten += seite[i] == 1 ? 1 : 0;
    }
    seite[n] = seite[0];
    ab[n] = ab[0];
    if (vorn == 0) {
        w.clear();
        return;
    }
    if (hinten == 0) { return; }
    std::vector<D3>& f = pu.f;
    f.clear();
    for (std::size_t i = 0; i < n; ++i) {
        const D3& p1 = w[i];
        if (seite[i] == 2 || seite[i] == 0) {
            f.push_back(p1);
            if (seite[i] == 2) { continue; }
        }
        if (seite[i + 1] == 2 || seite[i + 1] == seite[i]) { continue; }
        const D3& p2 = w[(i + 1) % n];
        const double t = ab[i] / (ab[i] - ab[i + 1]);
        D3 mitte;
        for (std::size_t j = 0; j < 3; ++j) {
            if (e.n[j] == 1) {
                mitte[j] = e.d;
            } else if (e.n[j] == -1) {
                mitte[j] = -e.d;
            } else {
                mitte[j] = p1[j] + (t * (p2[j] - p1[j]));
            }
        }
        f.push_back(mitte);
    }
    w.swap(f);
}

// die Zahl, wie q3map2 sie aus der .map liest: dezimal ("%10.10lf": der genaue Wert auf 10 Nachkommastellen gerundet; Nullen hinten
// weg) und atof (genau gerundet). Ohne den Text (der hier die meiste Zeit kostete): N = die naechste ganze Zahl zu v * 10^10 (fma gibt
// den Rest des Produkts genau, nur bei x genau auf einer Haelfte entscheidet er), dann N / 10^10 - Zaehler und Nenner genau, die Division
// also genau gerundet wie atof. Ein genauer Gleichstand (sehr selten) und Werte ab 1e5 gehen ueber dezimal.
double gelesen(double v) {
    if (!(std::fabs(v) < 1e5)) { return std::strtod(dezimal(v).c_str(), nullptr); }
    const double x = v * 1e10;
    const double rest = std::fma(v, 1e10, -x);   // x + rest = v * 10^10 genau
    double n = std::rint(x);
    const double d = x - n;   // genau, |d| <= 0,5
    if ((d == 0.5 || d == -0.5) && rest == 0) { return std::strtod(dezimal(v).c_str(), nullptr); }
    if (d == 0.5 && rest > 0) {
        n += 1;
    } else if (d == -0.5 && rest < 0) {
        n -= 1;
    }
    return n / 1e10;
}

bool behaelt(const std::vector<std::array<ImportPunkt, 3>>& seiten) {
    std::vector<EbeneD> eb;
    std::vector<EbeneF> gefunden;   // je Seite die Ebene, die FindFloatPlane ihr gab
    for (const auto& s : seiten) {
        std::array<D3, 3> p{};
        for (std::size_t k = 0; k < 3; ++k) { p[k] = {{gelesen(s[k].x), gelesen(s[k].y), gelesen(s[k].z)}}; }
        // PlaneFromPoints: normal = (p2 - p0) x (p1 - p0), VectorNormalize, dist = p0 . normal
        D3 n = kreuz(minus(p[2], p[0]), minus(p[1], p[0]));
        const double l = std::sqrt(punkt(n, n));
        if (l == 0) { return false; }   // FloatPlane: bad normal -> "degenerate plane"
        for (std::size_t i = 0; i < 3; ++i) { n[i] = n[i] / l; }
        EbeneD e{n, punkt(p[0], n)};
        eb.push_back(e);
        EbeneF f;
        for (std::size_t i = 0; i < 3; ++i) { f.n[i] = static_cast<float>(e.n[i]); }
        f.d = static_cast<float>(e.d);
        snapEbene(f, p);
        if (std::sqrt(static_cast<double>(f.n[0]) * f.n[0] + static_cast<double>(f.n[1]) * f.n[1] + static_cast<double>(f.n[2]) * f.n[2]) < 0.5) {
            return false;   // CreateNewFloatPlane :101: bad normal
        }
        // FindFloatPlane: eine vorhandene Ebene (beide Richtungen), die gleich ist und der alle drei Punkte naeher als distanceEpsilon liegen
        for (std::size_t j = 0; j < gefunden.size(); ++j) {
            for (const int r : {1, -1}) {
                EbeneF g = gefunden[j];
                if (r < 0) {
                    for (float& c : g.n) { c = -c; }
                    g.d = -g.d;
                }
                if (!ebeneGleich(g, f)) { continue; }
                bool nah = true;
                for (const D3& q : p) {
                    const double d = std::fabs(abstandF(g, q));
                    nah = nah && (d == 0 || d < kAbstandEps);
                }
                if (nah) { return false; }   // doppelt ("duplicate plane") oder gespiegelt ("mirrored plane": der Brush faellt weg)
            }
        }
        gefunden.push_back(f);
    }
    // brushMinMaxFromPlanes: jede Ecke dreier Ebenen, die keiner Ebene um ON_EPSILON oder mehr voraus liegt
    // Schneller bei vielen Seiten, dieselben Ecken: liegt die Gerade zweier Ebenen nirgends in allen um ON_EPSILON erweiterten Halbraeumen
    // (mit Spielraum fuer die Rundung), gibt keine dritte Ebene mit ihnen eine gueltige Ecke, ebenso keine, deren Schnittpunkt mit der
    // Geraden ausserhalb des Stuecks darin liegt - fuer alle anderen rechnet die Schleife wie brushMinMaxFromPlanes.
    const bool vorpruefen = eb.size() > 12;
    double mn[3] = {1e300, 1e300, 1e300}, mx[3] = {-1e300, -1e300, -1e300};
    for (std::size_t i = 0; i < eb.size(); ++i) {
        for (std::size_t j = i + 1; j < eb.size(); ++j) {
            D3 dir{}, p0{};
            double t0 = -1e300, t1 = 1e300;
            if (vorpruefen) {
                dir = kreuz(eb[i].n, eb[j].n);
                const double dd = punkt(dir, dir);
                if (dd < 0.25e-18) { continue; }   // |n_i x n_j| < 0,5e-9: jedes det < 1e-9 (solve3Planes verwirft)
                const double nij = punkt(eb[i].n, eb[j].n), nii = punkt(eb[i].n, eb[i].n), njj = punkt(eb[j].n, eb[j].n);
                const double a = (eb[i].d * njj - eb[j].d * nij) / dd, b = (eb[j].d * nii - eb[i].d * nij) / dd;
                for (std::size_t q = 0; q < 3; ++q) { p0[q] = a * eb[i].n[q] + b * eb[j].n[q]; }
                bool leer = false;
                for (std::size_t q = 0; q < eb.size() && !leer; ++q) {
                    const double s = punkt(eb[q].n, dir), w = punkt(eb[q].n, p0) - eb[q].d;
                    const double grenze = kOnEps + 1e-6 * (1 + std::fabs(w));
                    if (std::fabs(s) < 1e-12) {
                        leer = w >= grenze + 1e-6;
                    } else if (s > 0) {
                        t1 = std::min(t1, (grenze - w) / s);
                    } else {
                        t0 = std::max(t0, (grenze - w) / s);
                    }
                    leer = leer || t0 > t1 + 1e-6 * (1 + std::fabs(t0) + std::fabs(t1));
                }
                if (leer) { continue; }
            }
            for (std::size_t k = j + 1; k < eb.size(); ++k) {
                if (vorpruefen) {
                    const double s = punkt(eb[k].n, dir);
                    if (std::fabs(s) >= 0.5e-9) {
                        const double t = (eb[k].d - punkt(eb[k].n, p0)) / s;
                        const double spiel = 1e-6 * (1 + std::fabs(t0) + std::fabs(t1) + std::fabs(t));
                        if (t < t0 - spiel || t > t1 + spiel) { continue; }
                    }
                }
                D3 v;
                if (!dreiEbenen(eb[i], eb[j], eb[k], v)) { continue; }
                bool drin = true;
                for (std::size_t q = 0; q < eb.size() && drin; ++q) { drin = punkt(v, eb[q].n) - eb[q].d < kOnEps; }
                if (!drin) { continue; }
                for (std::size_t a = 0; a < 3; ++a) {
                    mn[a] = std::min(mn[a], v[a]);
                    mx[a] = std::max(mx[a], v[a]);
                }
            }
        }
    }
    for (std::size_t a = 0; a < 3; ++a) {
        if (!(mn[a] < mx[a])) { return false; }
    }
    D3 off;
    for (std::size_t a = 0; a < 3; ++a) {
        off[a] = (mn[a] + mx[a]) * 0.5;
        mx[a] -= off[a];
        mn[a] -= off[a];
    }
    std::vector<EbeneD> schnitt;   // plane3_translated( plane3_flipped( p ), -offset )
    for (const EbeneD& e : eb) { schnitt.push_back({{{-e.n[0], -e.n[1], -e.n[2]}}, -e.d + punkt(e.n, off)}); }
    float kmn[3] = {3.4e38F, 3.4e38F, 3.4e38F}, kmx[3] = {-3.4e38F, -3.4e38F, -3.4e38F};
    Puffer pu;
    std::vector<D3> w;
    for (std::size_t i = 0; i < eb.size(); ++i) {
        // BaseWindingForPlaneAccu( plane3_flipped( planes[ i ] ), minmax )
        const D3 n = {{-schnitt[i].n[0], -schnitt[i].n[1], -schnitt[i].n[2]}};
        const double dist = -schnitt[i].d;
        const std::size_t zi = std::fabs(n[2]) > std::fabs(n[std::fabs(n[1]) > std::fabs(n[0]) ? 1 : 0]) ? 2 : (std::fabs(n[1]) > std::fabs(n[0]) ? 1 : 0);
        const std::size_t xi = zi == 2 ? 0 : zi + 1;
        const std::size_t yi = xi == 2 ? 0 : xi + 1;
        if (std::fabs(n[zi]) < 0.56) { return false; }
        const auto ecke = [&](double px, double py) {
            D3 q;
            q[xi] = px;
            q[yi] = py;
            q[zi] = (dist - q[xi] * n[xi] - q[yi] * n[yi]) / n[zi];
            return q;
        };
        const D3 a = ecke(mx[xi], mx[yi]), b = ecke(mx[xi], mn[yi]), c = ecke(mn[xi], mn[yi]), d = ecke(mn[xi], mx[yi]);
        w.clear();
        if (n[zi] > 0) {
            w.push_back(a);
            w.push_back(b);
            w.push_back(c);
            w.push_back(d);
        } else {
            w.push_back(d);
            w.push_back(c);
            w.push_back(b);
            w.push_back(a);
        }
        for (std::size_t j = 0; j < eb.size() && !w.empty(); ++j) {
            if (j != i) { hacken(w, schnitt[j], pu); }
        }
        reparieren(w);
        if (w.size() < 3) { continue; }
        for (const D3& q : w) {   // + offset, CopyWindingAccuToRegular (float), WindingExtendBounds
            for (std::size_t k = 0; k < 3; ++k) {
                const auto f = static_cast<float>(q[k] + off[k]);
                kmn[k] = std::min(kmn[k], f);
                kmx[k] = std::max(kmx[k], f);
            }
        }
    }
    for (std::size_t k = 0; k < 3; ++k) {   // BoundBrush: valid() und c_worldMinmax.surrounds
        if (!(kmn[k] < kmx[k]) || kmn[k] < -kWelt || kmx[k] > kWelt) { return false; }
    }
    return true;
}

}  // namespace q3

// OBJBRUSH5: legt der Editor den Brush so an wie importEinfuegen (Pinsel aus den drei Punkten je Seite, buildBRep)? Weniger als 4 Seiten
// oder entartet (eine Seite bleibt offen) - dann verwarf importEinfuegen ihn wortlos.
// OBJBRUSH7 (R10): kommt er so in die .map und durch q3map2, wie er gerechnet ist? Die .map schreibt nur die Seiten, denen der Editor
// eine Wicklung gibt (kartenformat.cpp pinselSchreiben wie NRC BrushTokenExporter). Fehlt eine, die den Brush begrenzt, ist er in der
// .map (und im Editor nach dem Laden) groesser als gerechnet - bis an den Rand der Welt, dann verwirft q3map2 ihn. Gibt der Editor keiner
// Seite eine Wicklung (weniger als 4 beitragende, bRepBauen), steht nur "// brush n" in der .map. Urteil: 0 gut, 1 nicht so anzulegen
// (verdicken oder weglassen wie R8), 2 teilen - Seite weg bekommt keine Wicklung, weil Seite mit fast dieselbe Normale hat (plane_unique,
// plane3_inside: jede Komponente bis 0,001 gleich, die mit dem groesseren Abstand faellt weg, auch als Schnittebene), und der Brush
// braucht sie: dann laesst er sich an der Linie der beiden in zwei teilen, von denen jeder nur eine der beiden hat.
struct EditorUrteil {
    int art = 0;
    bool zwingend = false;             // der Editor legt ihn nicht an (keine Seite in der .map) oder q3map2 verwirft ihn
    std::vector<std::size_t> gruppe;   // art 2: die Seiten, deren Normalen der Editor fuer gleich haelt (zusammenhaengend), aufsteigend
    std::vector<V> ueber, ecken;       // die Ecken des geschriebenen Brushs, die mehr als kEps ueber den gerechneten hinausragen; alle
};

// wie weit liegen die Ecken des Brushs aus eb[nur] ueber den Ebenen von eb hinaus (offen: bis an die Grundwindung)
double ragtUeber(const std::vector<Ebene>& eb, const std::vector<std::size_t>& nur) {
    std::vector<Ebene> teil;
    for (const std::size_t i : nur) { teil.push_back(eb[i]); }
    double m = 0;
    for (const V& q : eckenGenau(teil)) {
        for (const Ebene& e : eb) { m = std::max(m, abst(e, q)); }
    }
    return m;
}

EditorUrteil editorUrteil(const ImportPinsel& ip) {
    const Kontext kx;
    auto p = std::make_shared<Pinsel>();
    for (const ImportSeite& s : ip.seiten) {
        (void)p->ebeneHinzufuegen(Vektor3d(s.p[0].x, s.p[0].y, s.p[0].z), Vektor3d(s.p[1].x, s.p[1].y, s.p[1].z), Vektor3d(s.p[2].x, s.p[2].y, s.p[2].z),
                                  s.shader, TexturProjektion(), kx);
    }
    EditorUrteil r;
    if (p->anzahl() < 4 || p->entartet(kx)) {
        r.art = 1;
        r.zwingend = true;
        return r;
    }
    const auto& fl = p->flaechen();
    std::vector<std::size_t> bleiben;
    for (std::size_t i = 0; i < fl.size(); ++i) {
        if (fl[i]->traegtBei()) { bleiben.push_back(i); }
    }
    if (bleiben.size() < 4) {
        r.art = 1;
        r.zwingend = true;
        return r;
    }
    std::vector<std::array<ImportPunkt, 3>> geschrieben;
    for (const std::size_t i : bleiben) { geschrieben.push_back(ip.seiten[i].p); }
    r.zwingend = !q3::behaelt(geschrieben);
    if (bleiben.size() < fl.size()) {
        std::vector<Ebene> eb, ge;
        for (const ImportSeite& s : ip.seiten) { eb.push_back(ebeneAusSeite(s)); }
        for (const std::size_t i : bleiben) { ge.push_back(eb[i]); }
        r.ecken = eckenGenau(ge);
        for (const V& q : r.ecken) {
            double m = 0;
            for (const Ebene& e : eb) { m = std::max(m, abst(e, q)); }
            if (m > kEps) { r.ueber.push_back(q); }
        }
        if (!r.ueber.empty()) {
            r.art = 1;
            for (std::size_t i = 0; i < fl.size() && r.art != 2; ++i) {
                if (fl[i]->traegtBei() || !ebeneGueltig(fl[i]->ebene())) { continue; }
                bool einzig = true;
                for (std::size_t j = 0; j < fl.size() && einzig; ++j) { einzig = j == i || ebeneInnen(fl[i]->ebene(), fl[j]->ebene(), i < j); }
                if (einzig) { continue; }
                std::vector<std::size_t> ohne;
                for (std::size_t k = 0; k < fl.size(); ++k) {
                    if (k != i) { ohne.push_back(k); }
                }
                if (ragtUeber(eb, ohne) <= kEps) { continue; }
                // die Gruppe: alle Seiten, die ueber "fast gleiche Normale" (gleichEps 0,001 wie plane3_inside) mit i verbunden sind
                std::vector<char> drin(fl.size(), 0);
                r.gruppe = {i};
                drin[i] = 1;
                for (std::size_t q = 0; q < r.gruppe.size(); ++q) {
                    for (std::size_t j = 0; j < fl.size(); ++j) {
                        if (drin[j] == 0 && ebeneGueltig(fl[j]->ebene()) && gleichEps(fl[r.gruppe[q]]->ebene().normal(), fl[j]->ebene().normal(), 0.001)) {
                            drin[j] = 1;
                            r.gruppe.push_back(j);
                        }
                    }
                }
                std::sort(r.gruppe.begin(), r.gruppe.end());
                r.art = 2;
            }
        }
    }
    if (r.art == 0 && r.zwingend) { r.art = 1; }
    return r;
}


// OBJBRUSH5: drei Punkte fuer die Ebene e, 64 Einheiten um den Fusspunkt von zentrum, in den Richtungen der Grundwindung (BaseWindingForPlane)
std::array<ImportPunkt, 3> punkteNah(const Ebene& e, V zentrum) {
    const Wind gw = grundWindung(e);
    const V gc = e.n * e.d;
    const V fuss = zentrum - e.n * abst(e, zentrum);
    constexpr double kNah = 64.0 / kGross;
    const V a = fuss + (gw[0] - gc) * kNah, b = fuss + (gw[1] - gc) * kNah, c = fuss + (gw[2] - gc) * kNah;
    return {zuP(a), zuP(c), zuP(b)};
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
    // OBJBRUSH2: der Baum der Zellen (zellen) - je Knoten die Teilungsebene, Blaetter leer oder fest; feste Zellen werden erst nach dem
    // ganzen Baum zu Brushes (dann kennt pinselAusEbenen den Nachbarn jeder Seite)
    struct Knoten {
        Ebene s;
        int vorn = -1;
        int hint = -1;
        signed char blatt = -1;   // -1 Knoten, 0 leer, 1 fest, 3 ausgelaufen
    };
    std::vector<Knoten> baum;
    std::vector<std::vector<Ebene>> festeZellen;
    std::vector<int> festKnoten;   // OBJBRUSH2: je fester Zelle ihr Knoten im Baum (auslaufen leert ihn)
    // OBJBRUSH6: je fester Zelle ihre Seiten (seitenAus), aus zellen mitgebracht oder beim ersten Bedarf gerechnet (festSeiten) - auslaufen
    // prueft jede Zelle in jedem Durchgang, zellenVereinen beginnt mit jeder
    std::vector<Seiten> festeSeiten;
    std::vector<char> festeSeitenDa;
    const Seiten& festSeiten(std::size_t z) {
        if (festeSeitenDa[z] == 0) {
            festeSeiten[z] = seitenAus(festeZellen[z], festeZellen[z].size());
            festeSeitenDa[z] = 1;
        }
        return festeSeiten[z];
    }
    V kastenMin{}, kastenMax{};
    bool zellModus = false;
    WindungsBaum windungen;
    std::size_t verworfen = 0;   // OBJBRUSH2: Splitter, deren Seiten den Brush nicht schliessen
    // OBJBRUSH2 T2: die Windungszahl des ganzen Netzes (alle Teile) und ob dieser Teil dafuer umgedreht wurde (teilUmwandeln)
    const ImportWindung* gesamt = nullptr;
    bool gewendet = false;
    std::size_t inAnderen = 0;   // Zellen, die ganz in anderen Teilen liegen
    std::size_t ausgelaufen = 0;   // OBJBRUSH2: feste Zellen, die nicht umschlossen waren (auslaufen)
    std::size_t splitter = 0;      // OBJBRUSH2: Brushes aus Zellen, schmaler als 1
    std::size_t zellenFest = 0;    // OBJBRUSH2: feste Zellen vor dem Auslaufen
    std::size_t ergaenzt = 0;   // OBJBRUSH4: Brushes, die erst mit erzwungenen Seiten in ihrer Zelle bleiben (pinselAusEbenen)
    std::size_t umgeordnet = 0;    // OBJBRUSH4: Blaetter, die die Mehrheit der Proben anders einordnet als die eine Probe (blattNeu)
    std::size_t unbaubar = 0;      // OBJBRUSH5: Brushes, die der Editor nicht anlegen kann (weggelassen, pinselAusEbenen)
    std::size_t verdickt = 0;      // OBJBRUSH5: Splitter, die erst verdickt der Editor anlegt (verdicken)
    std::size_t geteilt = 0;       // OBJBRUSH7: Brushes, die an zwei Seiten fast gleicher Normale geteilt wurden (editorUrteil, pinselAusEbenen)
    int verdickTiefe = 0;          // OBJBRUSH7: aufteilen verdickt Teile nur ausserhalb von verdicken (sonst ohne Ende)
    bool geschlossen = false;      // OBJBRUSH2: der Teil ist geschlossen (teilUmwandeln) - nichts kann auslaufen
    // OBJBRUSH3 T2a: je Dreieck (d.tri), ob es ein Deckel ist (unsichtbar: caulk, kein Prisma); Seiten, die Deckel und Netzflaeche zeigen
    const std::vector<char>* deckel = nullptr;
    std::size_t gemischt = 0;
    std::size_t ueberLeer = 0;   // OBJBRUSH3 T2a: sichtbare Seiten, die an einer Probe ueber keinem Netzdreieck liegen (Deckelweg)
    // OBJBRUSH3 T2a: je Ebene die Dreiecke anderer Ebenen, die fast in ihr liegen (Normale bis 0,999 gleich oder entgegen, jede Ecke
    // hoechstens kNahe von ihr) - das Raster 1/64 der md3 macht aus einer ebenen Flaeche Dreiecke mit leicht verschiedenen Ebenen
    std::vector<std::vector<std::size_t>> naheTri;
    void naheBerechnen() {
        naheTri.assign(d.ebenen.size(), {});
        for (std::size_t e = 0; e < d.ebenen.size(); ++e) {
            for (std::size_t q = 0; q < d.ebenen.size(); ++q) {
                if (q == e || std::fabs(dot(d.ebenen[e].n, d.ebenen[q].n)) < 0.999) { continue; }
                for (const std::size_t tr : triJeEbene[q]) {
                    bool nah = true;
                    for (std::size_t k = 0; k < 3 && nah; ++k) { nah = std::fabs(abst(d.ebenen[e], d.p[d.tri[tr][k]])) <= kNahe; }
                    if (nah) { naheTri[e].push_back(tr); }
                }
            }
        }
    }
    bool istDeckel(std::size_t tr) const { return deckel != nullptr && tr < deckel->size() && (*deckel)[tr] != 0; }

    // OBJBRUSH5: ein Splitter eines geschlossenen Teils, den der Editor nicht anlegen kann (fast parallele Seiten, duenner als seine
    // Genauigkeit: c_PLANE_DIST_EPSILON 0,02, ON_EPSILON 1/256). Die Seiten mit Netzflaeche bleiben, die breiten caulk-Seiten (die zur festen
    // Nachbarzelle, mindestens 0,25 breit; schmale Streifen an einer Kante bleiben, sonst ragte er dort aus dem Netz) ruecken um 0,5, 0,25
    // oder 0,1 nach aussen, dazu als caulk der Kasten des Splitters, in diese Richtungen erweitert. Genommen nur, wenn jede Ecke des neuen
    // Brushs (ein Hundertstel zur Mitte) im Netz liegt und der Editor ihn anlegt - dann zeigen seine Seiten mit Netzflaeche, was der Splitter
    // zeigte; ohne ihn sah man durch die caulk-Seite der Nachbarzelle ins Leere. nahSeiten: die Seiten, deren Punkte keine Ecken sind.
    // OBJBRUSH7: ragt der geschriebene Brush nur ins Innere eines geschlossenen Teils (jede ueberstehende Ecke, ein Hundertstel zur Mitte
    // seiner Ecken, im Netz - wie verdicken prueft), aendert das nichts, was man sieht oder woran man stoesst
    bool nurInnen(const EditorUrteil& u) const {
        if (u.art == 0 || u.zwingend || !geschlossen || !zellModus || u.ueber.empty() || u.ecken.empty()) { return false; }
        V mitte{};
        for (const V& q : u.ecken) { mitte = mitte + q; }
        mitte = mitte * (1.0 / static_cast<double>(u.ecken.size()));
        for (const V& q : u.ueber) {
            const V x = q + (mitte - q) * 0.01;
            const bool imK = x.x >= kastenMin.x && x.y >= kastenMin.y && x.z >= kastenMin.z && x.x <= kastenMax.x && x.y <= kastenMax.y && x.z <= kastenMax.z;
            if (!imK || windung(x) <= 0.5) { return false; }
        }
        return true;
    }
    // OBJBRUSH7 (R10): pin nach der Gruppe von Seiten fast gleicher Normale aufteilen - je Seite k der Gruppe der Teil, in dem k begrenzt
    // (n_k . p - d_k >= n_j . p - d_j fuer jede andere Seite j der Gruppe, als Halbraum (n_j - n_k) . p <= d_j - d_k). Dort liegen die
    // anderen Seiten der Gruppe ausserhalb (n_j . p - d_j <= n_k . p - d_k <= 0) und fallen weg; die Teilungsseiten sind caulk zwischen den
    // Teilen, die Seiten von pin bleiben, wie sie sind (Shader, Punkte, st). Leere Teile ergeben keinen Brush. Jeder Teil muss so in die
    // .map und durch q3map2 kommen (oder nur nach innen groesser sein); hat er selbst wieder so eine Gruppe, wird er weiter aufgeteilt.
    // Legt der Editor einen Teil nicht an oder verwirft q3map2 ihn, wie R8: verdicken, sonst faellt er weg (wie er auch in der .map bzw.
    // bei q3map2 wegfiele); ragt ein Teil nur hinaus, bleibt er. false: tiefer als 8 Stufen (dann R8 fuer den ganzen Brush).
    // Die Zaehler (weggelassen, verdickt) erst, wenn es geht.
    bool aufteilen(const ImportPinsel& pin, const std::vector<std::size_t>& gruppe, std::vector<ImportPinsel>& teile, int tiefe) {
        std::size_t weg = 0, dick = 0;
        if (!aufteilenZaehlen(pin, gruppe, teile, tiefe, weg, dick)) { return false; }
        unbaubar += weg;
        verdickt += dick;
        return true;
    }
    bool aufteilenZaehlen(const ImportPinsel& pin, const std::vector<std::size_t>& gruppe, std::vector<ImportPinsel>& teile, int tiefe, std::size_t& weg,
                          std::size_t& dick) {
        if (tiefe >= 8) { return false; }
        std::vector<Ebene> eb;
        for (const ImportSeite& s : pin.seiten) { eb.push_back(ebeneAusSeite(s)); }
        std::vector<char> inGruppe(eb.size(), 0);
        for (const std::size_t k : gruppe) { inGruppe[k] = 1; }
        std::vector<ImportPinsel> neu;
        for (const std::size_t k : gruppe) {
            std::vector<Ebene> te;
            std::vector<int> quelle;   // Seite von pin, -1 Teilungsseite
            for (std::size_t i = 0; i < eb.size(); ++i) {
                if (i == k || inGruppe[i] == 0) {
                    te.push_back(eb[i]);
                    quelle.push_back(static_cast<int>(i));
                }
            }
            for (const std::size_t j : gruppe) {
                if (j == k) { continue; }
                const V dn = eb[j].n - eb[k].n;
                const double m = len(dn);
                if (m <= 0) { continue; }
                te.push_back({dn * (1.0 / m), (eb[j].d - eb[k].d) / m, -1, -1});
                quelle.push_back(-1);
            }
            const std::vector<V> ecken = eckenGenau(te);
            if (ecken.size() < 4) { continue; }   // k begrenzt nirgends: kein Teil
            V zentrum{};
            for (const V& q : ecken) { zentrum = zentrum + q; }
            zentrum = zentrum * (1.0 / static_cast<double>(ecken.size()));
            ImportPinsel teil;
            teil.detail = pin.detail;
            Wind puffer;
            for (std::size_t i = 0; i < te.size(); ++i) {
                Wind w = grundWindung(te[i]);
                for (std::size_t j = 0; j < te.size() && w.size() >= 3; ++j) {
                    if (j != i) {
                        hintenGenauIn(w, te[j], puffer);
                        w.swap(puffer);
                    }
                }
                if (w.size() < 3 || std::fabs(flaeche(w, te[i].n)) <= 1e-6) { continue; }
                if (quelle[i] >= 0) {
                    teil.seiten.push_back(pin.seiten[static_cast<std::size_t>(quelle[i])]);
                } else {
                    ImportSeite s;
                    s.p = punkteNah(te[i], zentrum);
                    s.shader = caulk;
                    teil.seiten.push_back(std::move(s));
                }
            }
            if (teil.seiten.size() < 4) { continue; }
            const EditorUrteil u = editorUrteil(teil);
            if (u.art == 2) {
                std::vector<ImportPinsel> st;
                std::size_t w2 = 0, d2 = 0;
                if (aufteilenZaehlen(teil, u.gruppe, st, tiefe + 1, w2, d2)) {
                    for (ImportPinsel& x : st) { neu.push_back(std::move(x)); }
                    weg += w2;
                    dick += d2;
                    continue;
                }
            }
            if (u.art == 0 || nurInnen(u)) {
                neu.push_back(std::move(teil));
                continue;
            }
            ImportPinsel kopie = teil;
            std::vector<std::size_t> nah;
            std::vector<ImportPinsel> st;
            if (geschlossen && verdickTiefe == 0) {
                ++verdickTiefe;
                const bool ok = verdicken(kopie, nah, st);
                --verdickTiefe;
                if (ok) {
                    ++dick;
                    if (st.empty()) { st.push_back(std::move(kopie)); }
                    for (ImportPinsel& x : st) { neu.push_back(std::move(x)); }
                    continue;
                }
            }
            if (u.zwingend) {
                ++weg;
                continue;
            }
            neu.push_back(std::move(teil));
        }
        for (ImportPinsel& x : neu) { teile.push_back(std::move(x)); }
        return true;
    }
    bool verdicken(ImportPinsel& pin, std::vector<std::size_t>& nahSeiten, std::vector<ImportPinsel>& teile) {
        if (alleClip) { return false; }   // alle Seiten clip: welche zum Netz gehoeren, ist nicht zu sehen
        std::vector<Ebene> eb;
        for (const ImportSeite& s : pin.seiten) { eb.push_back(ebeneAusSeite(s)); }
        const std::vector<V> ecken = eckenGenau(eb);
        if (ecken.size() < 4) { return false; }
        std::vector<char> schieben(eb.size(), 0);
        for (std::size_t i = 0; i < eb.size(); ++i) {
            if (pin.seiten[i].shader != caulk) { continue; }
            Wind w = grundWindung(eb[i]);
            for (std::size_t j = 0; j < eb.size() && w.size() >= 3; ++j) {
                if (j != i) { w = hintenGenau(w, eb[j]); }
            }
            if (w.size() < 3) { continue; }
            double umfang = 0;
            for (std::size_t k = 0; k < w.size(); ++k) { umfang += len(w[(k + 1) % w.size()] - w[k]); }
            schieben[i] = umfang > 0 && 2 * std::fabs(flaeche(w, eb[i].n)) / umfang >= 0.25 ? 1 : 0;   // Breite ~ 2 Flaeche / Umfang
        }
        for (const double delta : {0.5, 0.25, 0.1}) {
            if (verdickenUm(pin, eb, ecken, schieben, delta, nahSeiten, teile)) { return true; }
        }
        return false;
    }
    bool verdickenUm(ImportPinsel& pin, const std::vector<Ebene>& eb, const std::vector<V>& ecken, const std::vector<char>& schieben, double delta,
                     std::vector<std::size_t>& nahSeiten, std::vector<ImportPinsel>& teile) {
        V mn{1e300, 1e300, 1e300}, mx{-1e300, -1e300, -1e300};
        const auto erweitern = [&](V q) {
            mn = {std::min(mn.x, q.x), std::min(mn.y, q.y), std::min(mn.z, q.z)};
            mx = {std::max(mx.x, q.x), std::max(mx.y, q.y), std::max(mx.z, q.z)};
        };
        for (const V& q : ecken) {
            erweitern(q);
            for (std::size_t i = 0; i < eb.size(); ++i) {
                if (schieben[i] != 0) { erweitern(q + eb[i].n * delta); }
            }
        }
        ImportPinsel neu;
        neu.detail = pin.detail;
        std::vector<Ebene> ne;
        std::vector<std::size_t> nah;
        for (std::size_t i = 0; i < eb.size(); ++i) {
            ImportSeite s = pin.seiten[i];
            if (schieben[i] != 0) {
                for (ImportPunkt& q : s.p) { q = zuP(vonP(q) + eb[i].n * delta); }
                ne.push_back({eb[i].n, eb[i].d + delta, -1});
                nah.push_back(neu.seiten.size());
            } else {
                ne.push_back(eb[i]);
            }
            neu.seiten.push_back(std::move(s));
        }
        const V zentrum = (mn + mx) * 0.5;
        const Ebene kasten[6] = {{{1, 0, 0}, mx.x, -1}, {{-1, 0, 0}, -mn.x, -1}, {{0, 1, 0}, mx.y, -1},
                                 {{0, -1, 0}, -mn.y, -1}, {{0, 0, 1}, mx.z, -1}, {{0, 0, -1}, -mn.z, -1}};
        for (const Ebene& k : kasten) {
            bool doppelt = false;   // q3map2 meldete "duplicate plane" (RemoveDuplicateBrushPlanes), der Editor laesst sie leer
            for (const Ebene& e : ne) { doppelt = doppelt || (dot(e.n, k.n) > 1 - 1e-6 && std::fabs(e.d - k.d) < 0.05); }
            if (doppelt) { continue; }
            std::vector<Ebene> mit = ne;
            mit.push_back(k);
            Wind w = grundWindung(k);
            for (std::size_t j = 0; j + 1 < mit.size() && w.size() >= 3; ++j) { w = hintenGenau(w, mit[j]); }
            if (w.size() < 3 || flaeche(w, k.n) < 0.01) { continue; }   // die Kastenseite beruehrt den neuen Brush nicht
            ne.push_back(k);
            ImportSeite s;
            s.p = punkteNah(k, zentrum);
            s.shader = caulk;
            nah.push_back(neu.seiten.size());
            neu.seiten.push_back(std::move(s));
        }
        const std::vector<V> neuEcken = eckenGenau(ne);
        if (neuEcken.size() < 4) { return false; }
        V m{};
        for (const V& q : neuEcken) { m = m + q; }
        m = m * (1.0 / static_cast<double>(neuEcken.size()));
        for (const V& q : neuEcken) {
            const V x = q + (m - q) * 0.01;
            const bool imK = x.x >= kastenMin.x && x.y >= kastenMin.y && x.z >= kastenMin.z && x.x <= kastenMax.x && x.y <= kastenMax.y && x.z <= kastenMax.z;
            if (!imK || windung(x) <= 0.5) { return false; }
        }
        // OBJBRUSH7: so in der .map und bei q3map2 (oder nur nach innen groesser) - fehlt ihm dort eine Seite wegen fast gleicher Normale,
        // in Teilen (aufteilen)
        // (bei den Prismen wie bisher: nur, ob der Editor ihn anlegt und q3map2 ihn behaelt)
        const EditorUrteil u = editorUrteil(neu);
        if (!zellModus) {
            if (u.zwingend) { return false; }
        } else if (u.art == 2) {
            std::vector<ImportPinsel> st;
            if (!aufteilen(neu, u.gruppe, st, 0)) { return false; }
            teile = std::move(st);
        } else if (u.art != 0 && !nurInnen(u)) {
            return false;
        }
        pin = std::move(neu);
        nahSeiten = std::move(nah);
        return true;
    }

    // Ein Brush aus Halbraeumen: Windungen (CreateBrushWindings), leere Seiten weg. triFest: das Dreieck, dessen Flaeche die Seiten
    // mit einer Netz-Ebene tragen (prismen kennt es); sonst wird es unter den Dreiecken der Ebene gesucht
    // OBJBRUSH4: muss - je Ebene von eb, ob sie in jedem Fall eine Seite wird (zweiter Versuch, wenn der Brush sonst ueber seine Zelle ragt)
    // OBJBRUSH6: fertig - die Windungen von eb (windungenAus), wenn der Aufrufer sie schon hat (zelleAusgeben, der zweite Versuch)
    void pinselAusEbenen(const std::vector<Ebene>& eb, std::size_t triFest = static_cast<std::size_t>(-1), const std::vector<char>* muss = nullptr,
                         const std::vector<Wind>* fertig = nullptr) {
        std::vector<Wind> eigen;
        if (fertig == nullptr) {
            eigen = windungenAus(eb);
            fertig = &eigen;
        }
        const std::vector<Wind>& ws = *fertig;
        ImportPinsel pin;
        const std::size_t gemischtVorher = gemischt, ueberLeerVorher = ueberLeer;
        V zentrum{};
        bool zentrumDa = false;
        std::vector<std::size_t> nahSeiten;   // OBJBRUSH5: Seiten, deren Punkte nicht auf der Seite liegen (punkteNah) - keine Ecken
        std::vector<std::size_t> seiteEbene;  // OBJBRUSH7: je Seite von pin ihre Ebene in eb
        for (std::size_t i = 0; i < eb.size(); ++i) {
            const bool erzwungen = muss != nullptr && (*muss)[i] != 0;
            const bool klein = ws[i].size() < 3 || flaeche(ws[i], eb[i].n) < 0.01;
            if (klein && !erzwungen) { continue; }
            Wind w = ws[i];
            // doppelte Ebene (gleiche Normale und Abstand) nur einmal
            bool doppelt = false;
            for (std::size_t j = 0; j < i; ++j) {
                if (dot(eb[j].n, eb[i].n) > 1 - 1e-9 && std::fabs(eb[j].d - eb[i].d) < 1e-6) { doppelt = true; }
            }
            if (doppelt) { continue; }
            ImportSeite s;
            if (w.size() < 3) { w = grundWindung(eb[i]); }   // OBJBRUSH4: erzwungen, ohne Stueck: nur die Ebene (caulk)
            const std::size_t k = w.size();
            const V a = w[0], b = w[k / 3 == 0 ? 1 : k / 3], c = w[(2 * k) / 3 == k / 3 ? k - 1 : (2 * k) / 3];
            s.p = {zuP(a), zuP(c), zuP(b)};   // (p2-p0) x (p1-p0) = (b-a) x (c-a) = n
            if (klein) {
                // OBJBRUSH4: die Punkte einer winzigen Seite liegen zu eng fuer eine genaue Ebene - die Ebene aus ihrer Grundwindung.
                // OBJBRUSH5: deren Richtungen, aber 64 Einheiten um den Fusspunkt der Mitte der Zelle - mit den Ecken der Grundwindung (bis
                // 131072) lagen die Ebenenpunkte der .map weit jenseits der Welt (q3map2 liest sie als float; der Kasten aus ihnen lag dort)
                if (!zentrumDa) {
                    const std::vector<V> ecken = eckenGenau(eb);
                    for (const V& q : ecken) { zentrum = zentrum + q; }
                    if (!ecken.empty()) { zentrum = zentrum * (1.0 / static_cast<double>(ecken.size())); }
                    zentrumDa = true;
                }
                s.p = punkteNah(eb[i], zentrum);
                nahSeiten.push_back(pin.seiten.size());
            }
            s.shader = caulk;
            if (eb[i].quelle >= 0 && static_cast<std::size_t>(eb[i].quelle) < triJeEbene.size() && !klein) {
                // eine Netz-Flaeche dieser Ebene, die die Seite ueberdeckt
                V mitte{};
                for (const V& q : w) { mitte = mitte + q; }
                mitte = mitte * (1.0 / static_cast<double>(w.size()));
                std::size_t treffer = triFest;
                if (zellModus) {
                    // OBJBRUSH2: das erste Dreieck, das von aussen sichtbar auf der Seite liegt; keins - die Seite ist innen (davor eine
                    // feste Zelle oder ein anderer Teil): caulk
                    const std::vector<std::size_t> sicht = sichtbareDreiecke(w, eb[i]);
                    // OBJBRUSH3 T2a: ein Deckel ist unsichtbar - liegt auf der Seite nur Deckel, bleibt sie caulk
                    bool mitDeckel = false;
                    for (const std::size_t x : sicht) {
                        if (istDeckel(x)) {
                            mitDeckel = true;
                        } else if (treffer == static_cast<std::size_t>(-1)) {
                            treffer = x;
                        }
                    }
                    if (mitDeckel && treffer != static_cast<std::size_t>(-1)) { ++gemischt; }
                    // OBJBRUSH3 T2a: bei einem offenen Teil darf eine sichtbare Seite nur ueber Netzdreiecken liegen - wo sie ueber einer
                    // Oeffnung oder einem Deckel laege, saehe man von aussen eine Flaeche, die das Modell nicht hat (die Unterseite einer
                    // Zelle in der Ebene der Fussflaechen, ueber dem offenen Boden). Proben: Schwerpunkt und Ecken ein Fuenftel zur Mitte;
                    // jede liegt in einem Dreieck der Ebene (oder fast in ihr, gleiche Richtung) oder ist verdeckt.
                    if (!geschlossen && treffer != static_cast<std::size_t>(-1) && !alleClip) {
                        std::vector<std::size_t> netz;
                        for (const std::size_t x : triJeEbene[static_cast<std::size_t>(eb[i].quelle)]) {
                            if (!istDeckel(x)) { netz.push_back(x); }
                        }
                        if (static_cast<std::size_t>(eb[i].quelle) < naheTri.size()) {
                            for (const std::size_t x : naheTri[static_cast<std::size_t>(eb[i].quelle)]) {
                                if (!istDeckel(x) && dot(d.ebenen[static_cast<std::size_t>(d.triEbene[x])].n, eb[i].n) > 0) { netz.push_back(x); }
                            }
                        }
                        std::vector<V> proben = {mitte};
                        for (const V& q : w) { proben.push_back(q + (mitte - q) * 0.2); }
                        bool leer = false;
                        for (const V& q : proben) {
                            const V vor = q + eb[i].n * kZellProbe;
                            if (festAn(vor) || andere(vor) > 0.5) { continue; }
                            bool drauf = false;
                            for (std::size_t nk = 0; nk < netz.size() && !drauf; ++nk) {
                                bool drin = true;
                                for (std::size_t m = 0; m < 3 && drin; ++m) {
                                    const V a0 = d.p[d.tri[netz[nk]][m]], b0 = d.p[d.tri[netz[nk]][(m + 1) % 3]];
                                    const double l = len(b0 - a0);
                                    drin = l < 1e-9 || dot(cross(b0 - a0, q - a0), eb[i].n) / l >= -0.05;
                                }
                                drauf = drin;
                            }
                            leer = leer || !drauf;
                        }
                        if (leer) { ++ueberLeer; }
                    }
                }
                for (std::size_t tr : triJeEbene[static_cast<std::size_t>(eb[i].quelle)]) {
                    if (treffer != static_cast<std::size_t>(-1) || zellModus) { break; }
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
            seiteEbene.push_back(i);
        }
        if (pin.seiten.size() < 4) { return; }
        // OBJBRUSH2: eine Seite unter 0,01 Flaeche faellt weg - schliessen die uebrigen den Brush dann nicht mehr (ein Splitter), waere er
        // viel groesser als die Zelle (bis an den Rand der Welt). So einer wird nicht ausgegeben (Zellmodus; Prismen wie bisher).
        if (zellModus) {
            std::vector<Ebene> rest;
            for (const ImportSeite& sei : pin.seiten) {
                const V a = vonP(sei.p[0]), b = vonP(sei.p[1]), c = vonP(sei.p[2]);
                const V n = norm(cross(c - a, b - a));
                rest.push_back({n, dot(n, a), -1});
            }
            V mn{1e300, 1e300, 1e300}, mx{-1e300, -1e300, -1e300};
            for (const Wind& w : ws) {
                for (const V& q : w) {
                    mn = {std::min(mn.x, q.x), std::min(mn.y, q.y), std::min(mn.z, q.z)};
                    mx = {std::max(mx.x, q.x), std::max(mx.y, q.y), std::max(mx.z, q.z)};
                }
            }
            // OBJBRUSH4: ragt der Brush ueber seine Zelle hinaus (eine Seite fiel weg, weil hinten() sie an fast parallelen Ebenen leer oder
            // winzig schnitt - die uebrigen laufen erst weit draussen zusammen), kommen die ueberragten Ebenen der Zelle als Seiten dazu
            if (muss == nullptr) {
                std::vector<char> fehlt = ueberragt(rest, eb);
                if (std::find(fehlt.begin(), fehlt.end(), 1) != fehlt.end()) {
                    gemischt = gemischtVorher;
                    ueberLeer = ueberLeerVorher;
                    ++ergaenzt;
                    pinselAusEbenen(eb, triFest, &fehlt, &ws);
                    return;
                }
            }
            for (std::size_t i = 0; i < rest.size(); ++i) {
                Wind w = grundWindung(rest[i]);
                for (std::size_t j = 0; j < rest.size() && w.size() >= 3; ++j) {
                    if (j != i) { w = hinten(w, rest[j]); }
                }
                for (const V& q : w) {
                    if (q.x < mn.x - 0.5 || q.y < mn.y - 0.5 || q.z < mn.z - 0.5 || q.x > mx.x + 0.5 || q.y > mx.y + 0.5 || q.z > mx.z + 0.5) {
                        ++verworfen;
                        return;
                    }
                }
            }
        }
        // OBJBRUSH5: legt der Editor ihn nicht an (ein Splitter mit fast parallelen Seiten, duenner als seine Genauigkeit), wird er bei einem
        // geschlossenen Teil verdickt; sonst kommt er nicht heraus (importEinfuegen verwarf ihn bisher wortlos, die Messung zaehlte ihn mit)
        // OBJBRUSH7 (R10): kommt er nicht so in die .map und durch q3map2, wie er gerechnet ist - fehlt ihm dort eine Seite, weil andere
        // fast dieselbe Normale haben (plane_unique), wird er nach diesen Seiten aufgeteilt (aufteilen); ragt er nur ins Innere des Netzes,
        // bleibt er; sonst wie R8.
        const EditorUrteil urteil = editorUrteil(pin);
        // Bei den Prismen (Fill volumes aus wie bis rc613, Notfall, offene Teile) nur R8 wie bisher fuer das, was der Editor nicht anlegt
        // oder q3map2 verwirft - Aufteilen und "nur innen" gehoeren zu den Zellen
        const bool harmlos = nurInnen(urteil);
        std::vector<ImportPinsel> teile;
        if (zellModus && !harmlos && urteil.art == 2 && aufteilen(pin, urteil.gruppe, teile, 0)) {
            ++geteilt;
            for (ImportPinsel& x : teile) { pinselAusgeben(std::move(x), nullptr); }
            return;
        }
        if (!harmlos && urteil.art != 0 && (zellModus || urteil.zwingend)) {
            // R8: verdicken (geschlossene Teile). Geht das nicht und legt der Editor ihn gar nicht an bzw. verwirft q3map2 ihn, wird er
            // weggelassen wie bisher; ragt er nur hinaus, bleibt er, wie er ist (weggelassen gaebe er ein Loch)
            if (geschlossen && verdicken(pin, nahSeiten, teile)) {
                ++verdickt;
                if (!teile.empty()) {
                    ++geteilt;
                    for (ImportPinsel& x : teile) { pinselAusgeben(std::move(x), nullptr); }
                    return;
                }
            } else if (urteil.zwingend) {
                ++unbaubar;
                return;
            }
        }
        pinselAusgeben(std::move(pin), &nahSeiten);
    }

    // OBJBRUSH7: einen fertigen Brush ausgeben (vorher am Ende von pinselAusEbenen). nahSeiten: Seiten, deren Punkte keine Ecken sind
    // nahSeiten nullptr (Teile aus aufteilen): die genauen Ecken aus den Ebenen der Seiten
    void pinselAusgeben(ImportPinsel&& pin, const std::vector<std::size_t>* nahSeiten) {
        if (zellModus) {
            // OBJBRUSH2: die schmalste Breite des Brushs (ueber die Normalen seiner Seiten) - unter 1 ein Splitter
            std::vector<V> ecken;
            if (nahSeiten == nullptr) {
                std::vector<Ebene> eb;
                for (const ImportSeite& s : pin.seiten) { eb.push_back(ebeneAusSeite(s)); }
                ecken = eckenGenau(eb);
            }
            for (std::size_t i = 0; i < pin.seiten.size() && nahSeiten != nullptr; ++i) {
                if (std::find(nahSeiten->begin(), nahSeiten->end(), i) != nahSeiten->end()) { continue; }   // OBJBRUSH5: keine Ecken
                for (const ImportPunkt& q : pin.seiten[i].p) { ecken.push_back(vonP(q)); }
            }
            double schmal = 1e300;
            for (const ImportSeite& sei : pin.seiten) {
                const V a = vonP(sei.p[0]), b = vonP(sei.p[1]), c = vonP(sei.p[2]);
                const V n = norm(cross(c - a, b - a));
                double lo = 1e300, hi = -1e300;
                for (const V& q : ecken) {
                    lo = std::min(lo, dot(n, q));
                    hi = std::max(hi, dot(n, q));
                }
                schmal = std::min(schmal, hi - lo);
            }
            if (schmal < 1.0) { ++splitter; }
        }
        aus.push_back(std::move(pin));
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
        const int best = teilerWaehlen(polys, kand);
        const Ebene s = d.ebenen[static_cast<std::size_t>(best)];
        std::vector<Poly> vorn, hint;
        aufteilen(polys, best, vorn, hint);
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

    // OBJBRUSH2 (21.11.2026): die verallgemeinerte Windungszahl des Netzes an q (Raumwinkel jedes Dreiecks, van Oosterom und Strackee;
    // Jacobson et al. 2013): 1 im Inneren eines geschlossenen Netzes, 0 draussen; ein Netz mit Luecken (ein Modell ohne Boden) liegt
    // dazwischen und faellt nach aussen hin ab. Ein Raum, dessen Waende nach innen zeigen, zaehlt -1 - er bleibt leer.
    double windung(V q) const { return windungen.wert(q); }

    // OBJBRUSH2 T2: die Windungszahl der anderen Teile an q (die des ganzen Netzes ohne die dieses Teils, so gerichtet wie im Netz)
    double andere(V q) const {
        if (gesamt == nullptr) { return 0.0; }
        if (!geschlossen) { return gesamt->baum.wert(q); }   // nur geschlossene Teile stehen im Baum (importUmgebung)
        return gesamt->baum.wert(q) - (gewendet ? -windung(q) : windung(q));
    }

    // Ein Blatt des Baums: fest, wenn die Probe q (knapp vor bzw. hinter einer Flaeche, die die Zelle begrenzt) im Kasten liegt und
    // das Netz sie umschliesst (Windungszahl ueber einhalb). Die Windungszahl ist in einer Zelle ohne Flaeche ueberall gleich.
    // OBJBRUSH2: liegt die Probe nicht in der Zelle (eine Zelle duenner als kZellProbe - die Probe laege in der Nachbarzelle, ein
    // Splitter ausserhalb des Netzes wuerde fest), zaehlt der Schwerpunkt der Zelle; eine Zelle ohne Raum ist leer.
    // OBJBRUSH4: aufteilen legt eine Flaeche, die hoechstens kEps jenseits des Teilers reicht, ganz auf eine Seite. In einer Zelle duenner als
    // 2 kZellProbe (zwei fast gleiche Ebenen, das Raster 1/64 der md3) kann dann doch noch Netz liegen - die Windungszahl ist in ihr nicht
    // gleich, und je nach Probe wurde ein Splitter fest, der zur Haelfte ausserhalb des Netzes lag (atst: 0,011 duenn, mit Textur bis 3,5
    // neben dem Netz; x_wing 3,4). Bei geschlossenen Teilen (dort ist die Windungszahl 0 oder 1) wird so eine Zelle an ihrem Schwerpunkt und an
    // ihren Ecken ein Viertel zur Mitte hin geprueft; sind sie sich nicht einig, bleibt sie leer - die festen Nachbarn zeigen dann ihre Seite
    // auf der fast gleichen Ebene. Offene Teile und dicke Zellen wie bisher.
    // OBJBRUSH6: ps - die Seiten der Zellen auf dem Pfad (zelle ist der Pfad), sonst aus zelle neu
    int blattNeu(V q, const std::vector<Ebene>& zelle, int& zustand, PfadSeiten* ps = nullptr) {
        bool drin = true;
        for (const Ebene& e : zelle) { drin = drin && abst(e, q) < -1e-7; }
        bool raum = true;
        std::vector<V> eckpunkte;
        std::vector<std::size_t> traeger;   // OBJBRUSH4: die Ebenen mit einer Seite (fuer die Breite)
        if (!drin || geschlossen) {
            Seiten eigen;
            const Seiten* fertig = nullptr;
            if (ps != nullptr) {
                fertig = &ps->oben(zelle);
            } else {
                eigen = seitenAus(zelle, zelle.size());
                fertig = &eigen;
            }
            V m{};
            std::size_t ecken = 0;
            double vol = 0;
            for (const auto& [i, w] : *fertig) {
                for (const V& x : w) { m = m + x; }
                ecken += w.size();
                if (geschlossen) {
                    traeger.push_back(i);
                    for (const V& x : w) {
                        bool neuPunkt = true;
                        for (const V& y : eckpunkte) { neuPunkt = neuPunkt && len(x - y) > 1e-6; }
                        if (neuPunkt) { eckpunkte.push_back(x); }
                    }
                }
            }
            if (ecken > 0) {
                m = m * (1.0 / static_cast<double>(ecken));
                for (const auto& [i, w] : *fertig) { vol += std::fabs(flaeche(w, zelle[i].n)) * (zelle[i].d - dot(zelle[i].n, m)) / 3.0; }
            }
            if (!drin) {
                raum = ecken >= 4 && vol > 1e-6;
                q = m;
            }
            if (geschlossen && raum && eckpunkte.size() >= 4) {
                double schmal = 1e300;
                for (const std::size_t i : traeger) {
                    double lo = 1e300, hi = -1e300;
                    for (const V& x : eckpunkte) {
                        lo = std::min(lo, dot(zelle[i].n, x));
                        hi = std::max(hi, dot(zelle[i].n, x));
                    }
                    schmal = std::min(schmal, hi - lo);
                }
                if (schmal < 2 * kZellProbe) {
                    const auto festBei = [&](V x) {
                        const bool imK = x.x >= kastenMin.x && x.y >= kastenMin.y && x.z >= kastenMin.z && x.x <= kastenMax.x && x.y <= kastenMax.y && x.z <= kastenMax.z;
                        return imK && windung(x) > 0.5;
                    };
                    const bool f0 = festBei(q);
                    bool einig = festBei(m) == f0;
                    for (std::size_t k = 0; k < eckpunkte.size() && einig; ++k) { einig = festBei(eckpunkte[k] + (m - eckpunkte[k]) * 0.25) == f0; }
                    if (!einig) {
                        umgeordnet += f0 ? 1 : 0;
                        zustand = kLeer;
                        baum.push_back({{}, -1, -1, static_cast<signed char>(zustand)});
                        return static_cast<int>(baum.size()) - 1;
                    }
                }
            }
        }
        const bool imKasten = q.x >= kastenMin.x && q.y >= kastenMin.y && q.z >= kastenMin.z && q.x <= kastenMax.x && q.y <= kastenMax.y && q.z <= kastenMax.z;
        zustand = raum && imKasten && windung(q) > 0.5 ? kFest : kLeer;
        baum.push_back({{}, -1, -1, static_cast<signed char>(zustand)});
        return static_cast<int>(baum.size()) - 1;
    }

    // Die Probe neben dem groessten Vieleck der Ebene e unter polys: sein Schwerpunkt, um kZellProbe vor (seite 1) bzw. hinter (-1) ihm
    V probeAn(const std::vector<Poly>& polys, int e, double seite) const {
        const Poly* best = nullptr;
        double groesste = -1;
        for (const Poly& q : polys) {
            if (q.ebene != e) { continue; }
            const double f = std::fabs(flaeche(q.w, d.ebenen[static_cast<std::size_t>(e)].n));
            if (f > groesste) {
                groesste = f;
                best = &q;
            }
        }
        V m{};
        if (best == nullptr || best->w.empty()) { return m; }
        for (const V& q : best->w) { m = m + q; }
        m = m * (1.0 / static_cast<double>(best->w.size()));
        return m + d.ebenen[static_cast<std::size_t>(e)].n * (seite * kZellProbe);
    }

    // Der Zustand des Blatts an q (der Baum von der Wurzel; ausserhalb des Kastens leer)
    int zustandAn(V q) const {
        if (q.x < kastenMin.x || q.y < kastenMin.y || q.z < kastenMin.z || q.x > kastenMax.x || q.y > kastenMax.y || q.z > kastenMax.z) { return kLeer; }
        int i = baum.empty() ? -1 : 0;
        while (i >= 0) {
            const Knoten& k = baum[static_cast<std::size_t>(i)];
            if (k.blatt >= 0) { return k.blatt; }
            i = abst(k.s, q) < 0 ? k.hint : k.vorn;
        }
        return kLeer;
    }

    // Liegt q in einer festen Zelle?
    bool festAn(V q) const { return zustandAn(q) == kFest; }

    // OBJBRUSH2: Zellen statt Prismen. Der Raum im Kasten des Teils wird an den Ebenen der Dreiecke geteilt (Regeln wie bsp), bis keine
    // Flaeche mehr in einer Zelle liegt; jede Zelle ist dann leer oder fest nach der Windungszahl. Zwei feste Haelften eines Knotens
    // bleiben eine Zelle. Fuer geschlossene Netze dieselben Zellen wie bsp, aber auch fuer Modelle ohne Boden, mit Luecken, mit Teilen
    // ineinander: Flaechen im Inneren tragen keinen Brush mehr, und statt eines Prismas je Flaeche fuellt ein Brush das Volumen.
    // Ohne Rekursion (ein Stein mit 2000 Flaechen teilt 2000 Ebenen tief), die Rahmen auf einem Stapel.
    struct Rahmen {
        std::vector<Poly> polys;   // zuerst die Flaechen der Zelle, nach dem Teilen die der Vorderseite
        V probe{};                 // fuer ein Blatt: die Probe aus dem Elternknoten
        int phase = 0;             // 0 teilen, 1 Rueckseite fertig, 2 Vorderseite fertig
        int best = -1;
        char altS = 0;
        char altG = 0;
        int ich = -1;
        int zh = kLeer;
        int kh = -1;
        V probeV{};
        Seiten seitenH;   // OBJBRUSH6: die Seiten der Rueckseite (aus PfadSeiten, wenn ein Blatt sie brauchte)
        char seitenHDa = 0;
    };
    int zellen(std::vector<Poly> polys, std::vector<Ebene>& pfad, std::vector<char>& benutzt, int& zustandAus) {
        std::vector<Rahmen> stapel;
        stapel.push_back({std::move(polys), V{}, 0});
        int rz = kLeer;   // Zustand und Knoten des zuletzt fertigen Teilbaums
        int rk = -1;
        // OBJBRUSH6: je Stufe des Pfads die Seiten der Zelle, sobald ein Blatt sie braucht
        PfadSeiten ps;
        ps.basis = pfad.size();
        ps.hinein();
        while (!stapel.empty() && !abgebrochen) {
            const std::size_t i = stapel.size() - 1;
            if (stapel[i].phase == 0) {
                if (++knoten > grenze * 64 + 4096 || festeZellen.size() > grenze) {
                    abgebrochen = true;
                    break;
                }
                std::vector<int> kand;
                for (const Poly& q : stapel[i].polys) {
                    if (!benutzt[static_cast<std::size_t>(q.ebene)] && std::find(kand.begin(), kand.end(), q.ebene) == kand.end()) { kand.push_back(q.ebene); }
                }
                if (kand.empty()) {
                    rk = blattNeu(stapel[i].probe, pfad, rz, &ps);
                    stapel.pop_back();
                    continue;
                }
                const int best = teilerWaehlen(stapel[i].polys, kand);
                std::vector<Poly> vorn, hint;
                aufteilen(stapel[i].polys, best, vorn, hint);
                // die Flaechen auf dem Teiler liegen vorn: neben ihrem groessten Vieleck liegen die Proben beider Haelften
                stapel[i].probeV = probeAn(vorn, best, 1.0);
                const V probeH = probeAn(vorn, best, -1.0);
                const std::size_t g = static_cast<std::size_t>(d.gegen[static_cast<std::size_t>(best)]);
                stapel[i].altS = benutzt[static_cast<std::size_t>(best)];
                stapel[i].altG = d.gegen[static_cast<std::size_t>(best)] >= 0 ? benutzt[g] : 0;
                benutzt[static_cast<std::size_t>(best)] = 1;
                if (d.gegen[static_cast<std::size_t>(best)] >= 0) { benutzt[g] = 1; }
                stapel[i].ich = static_cast<int>(baum.size());
                baum.push_back({d.ebenen[static_cast<std::size_t>(best)], -1, -1, -1});
                Ebene hs = d.ebenen[static_cast<std::size_t>(best)];
                hs.quelle = best;
                hs.netz = best;
                pfad.push_back(hs);
                ps.hinein();
                stapel[i].best = best;
                stapel[i].polys = std::move(vorn);
                stapel[i].phase = 1;
                if (hint.empty()) {
                    rk = blattNeu(probeH, pfad, rz, &ps);
                } else {
                    stapel.push_back({std::move(hint), probeH, 0});
                }
                continue;
            }
            const int best = stapel[i].best;
            const Ebene& s = d.ebenen[static_cast<std::size_t>(best)];
            if (stapel[i].phase == 1) {
                // Rueckseite fertig: die Vorderseite (sie hat immer Flaechen - die auf dem Teiler)
                stapel[i].zh = rz;
                stapel[i].kh = rk;
                pfad.pop_back();
                stapel[i].seitenHDa = ps.da.back();
                if (ps.da.back() != 0) { stapel[i].seitenH = std::move(ps.stufe.back()); }
                ps.heraus();
                pfad.push_back({s.n * -1, -s.d, d.gegen[static_cast<std::size_t>(best)], best});
                ps.hinein();
                stapel[i].phase = 2;
                std::vector<Poly> vorn = std::move(stapel[i].polys);
                const V probe = stapel[i].probeV;
                stapel.push_back({std::move(vorn), probe, 0});
                continue;
            }
            // beide Seiten fertig
            const Ebene vs = pfad.back();
            pfad.pop_back();
            const char seitenVDa = ps.da.back();
            Seiten seitenV;
            if (seitenVDa != 0) { seitenV = std::move(ps.stufe.back()); }
            ps.heraus();
            Ebene hs = s;
            hs.quelle = best;
            hs.netz = best;
            benutzt[static_cast<std::size_t>(best)] = stapel[i].altS;
            if (d.gegen[static_cast<std::size_t>(best)] >= 0) { benutzt[static_cast<std::size_t>(d.gegen[static_cast<std::size_t>(best)])] = stapel[i].altG; }
            const int zh = stapel[i].zh, zv = rz;
            baum[static_cast<std::size_t>(stapel[i].ich)].hint = stapel[i].kh;
            baum[static_cast<std::size_t>(stapel[i].ich)].vorn = rk;
            const int kv = rk;
            rk = stapel[i].ich;
            if (zh == kFest && zv == kFest) {
                rz = kFest;
            } else {
                if (zh == kFest) {
                    festeZellen.push_back(pfad);
                    festeZellen.back().push_back(hs);
                    festKnoten.push_back(stapel[i].kh);
                    festeSeiten.push_back(std::move(stapel[i].seitenH));
                    festeSeitenDa.push_back(stapel[i].seitenHDa);
                }
                if (zv == kFest) {
                    festeZellen.push_back(pfad);
                    festeZellen.back().push_back(vs);
                    festKnoten.push_back(kv);
                    festeSeiten.push_back(std::move(seitenV));
                    festeSeitenDa.push_back(seitenVDa);
                }
                rz = zh == kLeer && zv == kLeer ? kLeer : kGemischt;
            }
            stapel.pop_back();
        }
        zustandAus = abgebrochen ? kGemischt : rz;
        return rk;
    }

    // Zellen fuer den ganzen Teil, danach Prismen fuer die Dreiecke, hinter denen keine feste Zelle liegt (eine einzelne Flaeche, ein
    // Zaun, ein Blatt - was kein Volumen umschliesst) und vor denen auch keine (Flaechen im Inneren fallen weg). false: abgebrochen.
    bool volumen(double dicke) {
        if (d.p.empty()) { return false; }
        kastenMin = kastenMax = d.p[0];
        for (const V& q : d.p) {
            kastenMin = {std::min(kastenMin.x, q.x), std::min(kastenMin.y, q.y), std::min(kastenMin.z, q.z)};
            kastenMax = {std::max(kastenMax.x, q.x), std::max(kastenMax.y, q.y), std::max(kastenMax.z, q.z)};
        }
        // der Kasten des Teils schliesst die Zellen (ein Modell ohne Boden endet an seiner Unterkante)
        std::vector<Ebene> pfad = {{{1, 0, 0}, kastenMax.x, -1}, {{-1, 0, 0}, -kastenMin.x, -1}, {{0, 1, 0}, kastenMax.y, -1},
                                   {{0, -1, 0}, -kastenMin.y, -1}, {{0, 0, 1}, kastenMax.z, -1}, {{0, 0, -1}, -kastenMin.z, -1}};
        std::vector<Poly> polys;
        std::vector<std::array<V, 3>> alle;
        for (std::size_t i = 0; i < d.tri.size(); ++i) {
            polys.push_back({{d.p[d.tri[i][0]], d.p[d.tri[i][1]], d.p[d.tri[i][2]]}, d.triEbene[i]});
            alle.push_back({d.p[d.tri[i][0]], d.p[d.tri[i][1]], d.p[d.tri[i][2]]});
        }
        windungen.bauen(std::move(alle));
        naheBerechnen();   // OBJBRUSH3 T2a (offene Teile: bedeckt, sichtbareDreiecke); OBJBRUSH4: auch geschlossene (sichtbareDreiecke)
        std::vector<char> benutzt(d.ebenen.size(), 0);
        int zustand = kLeer;
        (void)zellen(std::move(polys), pfad, benutzt, zustand);
        if (abgebrochen) { return false; }
        if (zustand == kFest) {
            festeZellen.push_back(pfad);
            festKnoten.push_back(0);
            festeSeiten.emplace_back();
            festeSeitenDa.push_back(0);
        }
        zellenFest = festeZellen.size();
        if (!geschlossen) { auslaufen(); }   // ein geschlossenes Netz hat keine offene Stelle
        zellModus = true;   // pinselAusEbenen: Seiten mit einer festen Zelle davor sind innen
        zellenVereinen();
        for (const Zelle& z : vereint) {
            if (inAnderemTeil(z)) {
                ++inAnderen;
                continue;
            }
            zelleAusgeben(z.eb, 0, windungenAus(z.eb));
        }
        // Dreiecke ohne Brush dahinter und davor: als Prisma (nach den ausgegebenen Brushes - eine Zelle, die keinen Brush ergab, laesst
        // ihre Flaechen nicht ohne)
        std::vector<std::vector<Ebene>> halb;   // je Brush seine Halbraeume
        std::vector<std::pair<V, V>> kasten;
        for (const ImportPinsel& pin : aus) {
            std::vector<Ebene> h;
            V mn{1e300, 1e300, 1e300}, mx{-1e300, -1e300, -1e300};
            for (const ImportSeite& sei : pin.seiten) {
                const V a = vonP(sei.p[0]), b = vonP(sei.p[1]), c = vonP(sei.p[2]);
                const V n = norm(cross(c - a, b - a));
                h.push_back({n, dot(n, a), -1});
                for (const ImportPunkt& q : sei.p) {
                    const V v = vonP(q);
                    mn = {std::min(mn.x, v.x), std::min(mn.y, v.y), std::min(mn.z, v.z)};
                    mx = {std::max(mx.x, v.x), std::max(mx.y, v.y), std::max(mx.z, v.z)};
                }
            }
            halb.push_back(std::move(h));
            kasten.emplace_back(mn, mx);
        }
        const auto imBrush = [&](V q) {
            for (std::size_t k = 0; k < halb.size(); ++k) {
                const V& mn = kasten[k].first;
                const V& mx = kasten[k].second;
                if (q.x < mn.x - 0.1 || q.y < mn.y - 0.1 || q.z < mn.z - 0.1 || q.x > mx.x + 0.1 || q.y > mx.y + 0.1 || q.z > mx.z + 0.1) { continue; }
                bool drin = true;
                for (const Ebene& e : halb[k]) {
                    if (abst(e, q) > 1e-4) {
                        drin = false;
                        break;
                    }
                }
                if (drin) { return true; }
            }
            return false;
        };
        std::vector<char> rest(d.tri.size(), 0);
        bool irgendein = false;
        for (std::size_t i = 0; i < d.tri.size(); ++i) {
            if (istDeckel(i)) { continue; }   // OBJBRUSH3 T2a: ein Deckel bekommt nie ein Prisma
            const V n = d.ebenen[static_cast<std::size_t>(d.triEbene[i])].n;
            const V a = d.p[d.tri[i][0]], b = d.p[d.tri[i][1]], c = d.p[d.tri[i][2]];
            static constexpr double kW[4][3] = {{1.0 / 3, 1.0 / 3, 1.0 / 3}, {4.0 / 6, 1.0 / 6, 1.0 / 6}, {1.0 / 6, 4.0 / 6, 1.0 / 6}, {1.0 / 6, 1.0 / 6, 4.0 / 6}};
            for (const auto& w : kW) {
                const V q = a * w[0] + b * w[1] + c * w[2];
                if (!imBrush(q - n * kZellProbe) && !imBrush(q + n * kZellProbe)) {
                    rest[i] = 1;
                    break;
                }
            }
            // OBJBRUSH3 T2a: mit Deckeln bleiben mehr Zellen stehen, die ein Dreieck nur zum Teil tragen (der Rest lief aus) - vier Proben
            // fanden das nicht immer. Hier ein Raster von 28 Proben (ein Siebtel Abstand, bis an die Kanten); ohne Brush davor und dahinter
            // an einer davon: Prisma
            if (deckel != nullptr && rest[i] == 0) {
                for (int u = 0; u <= 6 && rest[i] == 0; ++u) {
                    for (int v = 0; u + v <= 6; ++v) {
                        const double wb = (u + 0.25) / 6.75, wc = (v + 0.25) / 6.75;
                        const V q = a * (1 - wb - wc) + b * wb + c * wc;
                        if (!imBrush(q - n * kZellProbe) && !imBrush(q + n * kZellProbe)) {
                            rest[i] = 1;
                            break;
                        }
                    }
                }
            }
            // OBJBRUSH2 T2: ein Dreieck ganz im Volumen anderer Teile ist von aussen nicht zu sehen
            if (rest[i] != 0 && gesamt != nullptr) {
                bool verdeckt = true;
                for (const auto& w : kW) { verdeckt = verdeckt && andere(a * w[0] + b * w[1] + c * w[2]) > 0.5; }
                // OBJBRUSH4: und an den 28 Proben bis an die Kanten - ragt das Dreieck zum Teil aus dem anderen Teil heraus, ist es zu sehen
                for (int u = 0; u <= 6 && verdeckt; ++u) {
                    for (int v = 0; u + v <= 6 && verdeckt; ++v) {
                        const double wb = (u + 0.25) / 6.75, wc = (v + 0.25) / 6.75;
                        verdeckt = andere(a * (1 - wb - wc) + b * wb + c * wc) > 0.5;
                    }
                }
                if (verdeckt) { rest[i] = 0; }
            }
            irgendein = irgendein || rest[i] != 0;
        }
        zellModus = false;
        if (irgendein) { prismen(dicke, &rest); }
        return true;
    }

    // Dieselbe Abbildung der Texturkoordinaten (und derselbe Shader) zweier Dreiecke einer Ebene: die st der Ecken von b, aus a affin
    // fortgesetzt, treffen die von b bis auf ganze Wiederholungen des Bilds (prismen, zelleAusgeben)
    bool abbildungGleich(std::size_t a, std::size_t b) const {
        if (alleClip) { return true; }
        if (istDeckel(a) || istDeckel(b)) { return istDeckel(a) && istDeckel(b); }   // OBJBRUSH3 T2a: die Zelle wird am Deckelrand geteilt
        if (!triShader.empty() && triShader[a] != triShader[b]) { return false; }
        if (!t.hatUv) { return true; }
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
    }

    // OBJBRUSH2: die Dreiecke der Ebene e.quelle, deren Stueck auf der Seite w (Flaeche ueber 0,01) von aussen zu sehen ist - vor ihrem
    // Schwerpunkt oder einer seiner Ecken (ein Fuenftel zur Mitte hin) liegt weder eine feste Zelle noch ein anderer Teil. Eine Seite
    // kann halb innen liegen (die Vorderseite einer Stufe, die unten an die naechste stoesst).
    std::vector<std::size_t> sichtbareDreiecke(const Wind& w, const Ebene& e) const {
        std::vector<std::size_t> r;
        if (e.quelle < 0 || static_cast<std::size_t>(e.quelle) >= triJeEbene.size()) { return r; }
        // OBJBRUSH3 T2a: zeigt die Seite kein Dreieck ihrer Ebene, die Dreiecke, die fast in ihr liegen (gleiche Richtung)
        std::vector<std::size_t> nahe;
        if (static_cast<std::size_t>(e.quelle) < naheTri.size()) {
            for (const std::size_t tr : naheTri[static_cast<std::size_t>(e.quelle)]) {
                if (dot(d.ebenen[static_cast<std::size_t>(d.triEbene[tr])].n, e.n) > 0) { nahe.push_back(tr); }
            }
        }
        for (int runde = 0; runde < 2 && r.empty(); ++runde) {
            for (const std::size_t tr : runde == 0 ? triJeEbene[static_cast<std::size_t>(e.quelle)] : nahe) {
                Wind x = {d.p[d.tri[tr][0]], d.p[d.tri[tr][1]], d.p[d.tri[tr][2]]};
                for (std::size_t k = 0; k < w.size() && x.size() >= 3; ++k) {
                    const V kn = norm(cross(w[(k + 1) % w.size()] - w[k], e.n));
                    x = hinten(x, Ebene{kn, dot(kn, w[k]), -1});
                }
                if (x.size() < 3 || std::fabs(flaeche(x, e.n)) <= 0.01) { continue; }
                V m{};
                for (const V& q : x) { m = m + q; }
                m = m * (1.0 / static_cast<double>(x.size()));
                std::vector<V> proben = {m};
                for (const V& q : x) { proben.push_back(q + (m - q) * 0.2); }
                for (const V& q : proben) {
                    const V vor = q + e.n * kZellProbe;
                    if (!festAn(vor) && andere(vor) <= 0.5) {
                        r.push_back(tr);
                        break;
                    }
                }
            }
        }
        return r;
    }

    // Liegt p (auf der Netz-Ebene e) in einem Dreieck dieser oder der entgegengesetzten Ebene? (bis 0,05 neben dem Rand)
    bool bedeckt(int e, V p) const {
        const auto auf = [&](int ebene) {
            if (ebene < 0 || static_cast<std::size_t>(ebene) >= triJeEbene.size()) { return false; }
            const V n = d.ebenen[static_cast<std::size_t>(ebene)].n;
            std::vector<std::size_t> kandidaten = triJeEbene[static_cast<std::size_t>(ebene)];
            if (static_cast<std::size_t>(ebene) < naheTri.size()) {   // OBJBRUSH3 T2a
                kandidaten.insert(kandidaten.end(), naheTri[static_cast<std::size_t>(ebene)].begin(), naheTri[static_cast<std::size_t>(ebene)].end());
            }
            for (const std::size_t tr : kandidaten) {
                const double richtung = dot(d.ebenen[static_cast<std::size_t>(d.triEbene[tr])].n, n) < 0 ? -1.0 : 1.0;
                bool drin = true;
                for (std::size_t k = 0; k < 3 && drin; ++k) {
                    const V a = d.p[d.tri[tr][k]], b = d.p[d.tri[tr][(k + 1) % 3]];
                    const double l = len(b - a);
                    drin = l < 1e-9 || richtung * dot(cross(b - a, p - a), n) / l >= -0.05;
                }
                if (drin) { return true; }
            }
            return false;
        };
        return auf(e) || auf(d.gegen[static_cast<std::size_t>(e)]);
    }

    // Alle Blaetter unter dem Knoten leer
    void leeren(int wurzel) {
        std::vector<int> st = {wurzel};
        while (!st.empty()) {
            const int k = st.back();
            st.pop_back();
            if (k < 0) { continue; }
            Knoten& kn = baum[static_cast<std::size_t>(k)];
            if (kn.blatt >= 0) {
                kn.blatt = static_cast<signed char>(kAusgelaufen);
                continue;
            }
            st.push_back(kn.vorn);
            st.push_back(kn.hint);
        }
    }

    // OBJBRUSH2: eine feste Zelle, die ueber eine Seite ohne Netzflaeche an eine leere Zelle grenzt, ist nicht umschlossen (eine Mulde,
    // eine Tuer, eine offene Stelle - die Windungszahl allein fuellte sie): sie wird leer, und das so lange, bis keine mehr auslaeuft.
    // Offen sein darf ein Teil nur zu seinem Kasten hin (ein Modell ohne Boden endet an seiner Unterkante, eine Wand ohne Rueckseite an
    // ihrer). Proben je Seite: der Schwerpunkt und die Ecken ein Fuenftel zur Mitte hin.
    void auslaufen() {
        std::vector<char> lebt(festeZellen.size(), 1);
        bool weiter = true;
        while (weiter) {
            weiter = false;
            for (std::size_t z = 0; z < festeZellen.size(); ++z) {
                if (lebt[z] == 0) { continue; }
                const std::vector<Ebene>& eb = festeZellen[z];
                bool leck = false;
                for (const auto& [i, w] : festSeiten(z)) {   // OBJBRUSH6: nur die Windungen mit drei Punkten, einmal je Zelle
                    if (leck) { break; }
                    if (eb[i].netz < 0) { continue; }   // der Kasten
                    if (std::fabs(flaeche(w, eb[i].n)) < 0.01) { continue; }
                    V m{};
                    for (const V& q : w) { m = m + q; }
                    m = m * (1.0 / static_cast<double>(w.size()));
                    std::vector<V> proben = {m};
                    for (const V& q : w) { proben.push_back(q + (m - q) * 0.2); }
                    for (const V& q : proben) {
                        // jenseits: fest - kein Leck; leer nur dann, wenn es draussen ist (ausgelaufen oder Windungszahl unter einhalb) -
                        // eine leere Zelle im Inneren (ein Splitter, dessen Probe neben ihm lag) laesst nichts auslaufen
                        // OBJBRUSH3 T2a: knapp jenseits (kAuslaufProbe) - zwischen zwei fast gleichen Ebenen (das Raster 1/64 der md3) liegen
                        // Zellen duenner als kZellProbe; eine Probe dahinter sprang ueber sie hinweg nach draussen, und das ganze Innere lief aus
                        const V jenseits = q + eb[i].n * kAuslaufProbe;
                        const int z2 = zustandAn(jenseits);
                        if (z2 == kFest || bedeckt(eb[i].netz, q)) { continue; }
                        if (z2 != kAusgelaufen && windung(jenseits) > 0.5) { continue; }
                        leck = true;
                        break;
                    }
                }
                if (leck) {
                    lebt[z] = 0;
                    leeren(festKnoten[z]);
                    ++ausgelaufen;
                    weiter = true;
                }
            }
        }
        std::vector<std::vector<Ebene>> bleibt;
        std::vector<int> bleibtKnoten;
        std::vector<Seiten> bleibtSeiten;
        std::vector<char> bleibtDa;
        for (std::size_t z = 0; z < festeZellen.size(); ++z) {
            if (lebt[z] == 0) { continue; }
            bleibt.push_back(std::move(festeZellen[z]));
            bleibtKnoten.push_back(festKnoten[z]);
            bleibtSeiten.push_back(std::move(festeSeiten[z]));
            bleibtDa.push_back(festeSeitenDa[z]);
        }
        festeZellen = std::move(bleibt);
        festKnoten = std::move(bleibtKnoten);
        festeSeiten = std::move(bleibtSeiten);
        festeSeitenDa = std::move(bleibtDa);
    }

    // OBJBRUSH2: eine Seite kann nur eine Abbildung zeigen. Ueberdeckt eine sichtbare Seite einer festen Zelle Dreiecke mit verschiedener
    // Abbildung (ein Atlas, zwei Felder auf einer Flaeche), wird die Zelle an einer Kante geteilt, die zwei solche Dreiecke trennt
    // (senkrecht zur Flaeche) - wie prismen nur Dreiecke gleicher Abbildung zusammenlegt.
    // OBJBRUSH6: ws - die Windungen von eb (windungenAus). Jede Teilung haengt ihre Ebene hinten an, die Windungen der beiden Haelften kommen
    // aus denen der Zelle (windungenMit) statt neu aus allen Ebenen; pinselAusEbenen bekommt sie mit. Dieselbe Rechnung, Bit fuer Bit - eine
    // Zelle eines Gewoelbes traegt Hunderte Ebenen (je Viereck eine), die meisten beruehren ihre Haelften nicht mehr, kosteten aber je Stufe
    // n mal n Schnitte.
    void zelleAusgeben(const std::vector<Ebene>& eb, int tiefe, const std::vector<Wind>& ws) {
        if (!alleClip && tiefe < 24) {
            for (std::size_t i = 0; i < eb.size(); ++i) {
                if (eb[i].quelle < 0 || static_cast<std::size_t>(eb[i].quelle) >= triJeEbene.size()) { continue; }
                const Wind& w = ws[i];
                if (w.size() < 3 || std::fabs(flaeche(w, eb[i].n)) < 0.01) { continue; }
                // die Dreiecke der Ebene, die von aussen sichtbar auf der Seite liegen (innen: caulk, die Abbildung zaehlt nicht)
                const std::vector<std::size_t> drauf = sichtbareDreiecke(w, eb[i]);
                for (std::size_t a = 0; a < drauf.size(); ++a) {
                    for (std::size_t b = a + 1; b < drauf.size(); ++b) {
                        if (abbildungGleich(drauf[a], drauf[b])) { continue; }
                        // eine Kante des einen Dreiecks, jenseits derer das andere ganz liegt
                        for (int seite = 0; seite < 2; ++seite) {
                            const std::size_t ta = seite == 0 ? drauf[a] : drauf[b], tb = seite == 0 ? drauf[b] : drauf[a];
                            for (std::size_t k = 0; k < 3; ++k) {
                                const V p0 = d.p[d.tri[ta][k]], p1 = d.p[d.tri[ta][(k + 1) % 3]];
                                const V kn = norm(cross(p1 - p0, eb[i].n));
                                const Ebene te{kn, dot(kn, p0), -1};
                                bool getrennt = true;
                                for (std::size_t m = 0; m < 3 && getrennt; ++m) { getrennt = abst(te, d.p[d.tri[tb][m]]) >= -kEps; }
                                if (!getrennt) { continue; }
                                // teilt die Ebene die Seite wirklich?
                                bool vorn = false, hint = false;
                                for (const V& q : w) {
                                    vorn = vorn || abst(te, q) > kEps;
                                    hint = hint || abst(te, q) < -kEps;
                                }
                                if (!vorn || !hint) { continue; }
                                std::vector<Ebene> h = eb, v = eb;
                                h.push_back(te);
                                v.push_back({te.n * -1, -te.d, -1});
                                zelleAusgeben(h, tiefe + 1, windungenMit(eb, ws, h.back()));
                                zelleAusgeben(v, tiefe + 1, windungenMit(eb, ws, v.back()));
                                return;
                            }
                        }
                    }
                }
            }
        }
        pinselAusEbenen(eb, static_cast<std::size_t>(-1), nullptr, &ws);
    }

    // OBJBRUSH2: eine feste Zelle mit nur den Ebenen, die eine Seite tragen (doppelte einmal - die des Netzes vor der des Kastens), ihrem
    // Volumen und Kasten
    struct Zelle {
        std::vector<Ebene> eb;
        double vol = 0;
        V mn{}, mx{};
        std::vector<V> ecken;
    };

    // OBJBRUSH2 T2: liegt die Zelle ganz im Volumen anderer Teile? Proben: ihre Mitte und jede Ecke ein Hundertstel zur Mitte hin
    bool inAnderemTeil(const Zelle& z) const {
        if (gesamt == nullptr || z.ecken.empty()) { return false; }
        V mitte{};
        for (const V& q : z.ecken) { mitte = mitte + q; }
        mitte = mitte * (1.0 / static_cast<double>(z.ecken.size()));
        if (andere(mitte) <= 0.5) { return false; }
        for (const V& q : z.ecken) {
            if (andere(q + (mitte - q) * 0.01) <= 0.5) { return false; }
        }
        return true;
    }
    std::vector<Zelle> vereint;

    // OBJBRUSH4: muss - Ebenen, die bleiben, auch wenn hinten() ihre Seite leer schneidet (sonst waere die Zelle groesser als im Baum)
    // OBJBRUSH6: fertig - die Seiten von eb (seitenAus), wenn der Aufrufer sie hat; die Windungen und die doppelten Ebenen haengen nicht von
    // muss ab, sie werden fuer alle Runden einmal gerechnet
    static Zelle zelleAus(const std::vector<Ebene>& eb, const Seiten* fertig = nullptr) {
        Seiten eigen;
        if (fertig == nullptr) {
            eigen = seitenAus(eb, eb.size());
            fertig = &eigen;
        }
        // doppelt: dieselbe Ebene schon vorher (bzw. spaeter mit Netzflaeche, wenn diese keine hat). OBJBRUSH6: geprueft werden nur die
        // Paare, deren Abstaende hoechstens 2e-6 auseinander liegen (nach d geordnet) - alle anderen verfehlen die Bedingung (1e-6) ohnehin;
        // das Ergebnis haengt nicht von der Reihenfolge ab (irgendein Partner, der die Regel erfuellt)
        std::vector<char> doppelt(eb.size(), 0);
        std::vector<std::size_t> nachD(eb.size());
        for (std::size_t i = 0; i < eb.size(); ++i) { nachD[i] = i; }
        std::sort(nachD.begin(), nachD.end(), [&eb](std::size_t a, std::size_t b) { return eb[a].d < eb[b].d || (eb[a].d == eb[b].d && a < b); });
        for (std::size_t a = 0; a < nachD.size(); ++a) {
            const std::size_t i = nachD[a];
            std::size_t von = a, bis = a + 1;
            while (von > 0 && eb[nachD[von - 1]].d >= eb[i].d - 2e-6) { --von; }
            while (bis < nachD.size() && eb[nachD[bis]].d <= eb[i].d + 2e-6) { ++bis; }
            bool dop = false;
            for (std::size_t b = von; b < bis && !dop; ++b) {
                const std::size_t j = nachD[b];
                if (j == i || dot(eb[j].n, eb[i].n) < 1 - 1e-9 || std::fabs(eb[j].d - eb[i].d) > 1e-6) { continue; }
                dop = (eb[j].quelle >= 0 && eb[i].quelle < 0) || ((eb[j].quelle >= 0) == (eb[i].quelle >= 0) && j < i);
            }
            doppelt[i] = dop ? 1 : 0;
        }
        std::vector<char> muss(eb.size(), 0);
        for (int runde = 0; runde < 4; ++runde) {
            Zelle z = zelleAusMit(eb, muss, *fertig, doppelt);
            const std::vector<char> fehlt = ueberragt(z.eb, eb);
            bool neu = false;
            for (std::size_t j = 0; j < eb.size(); ++j) {
                if (fehlt[j] != 0 && muss[j] == 0) {
                    muss[j] = 1;
                    neu = true;
                }
            }
            if (!neu) { return z; }
        }
        return zelleAusMit(eb, muss, *fertig, doppelt);
    }
    static Zelle zelleAusMit(const std::vector<Ebene>& eb, const std::vector<char>& muss, const Seiten& sei, const std::vector<char>& doppelt) {
        Zelle z;
        std::vector<Wind> fl;
        z.mn = {1e300, 1e300, 1e300};
        z.mx = {-1e300, -1e300, -1e300};
        V mitte{};
        std::size_t ecken = 0;
        std::size_t k = 0;   // OBJBRUSH6: die naechste Seite in sei (nach Ebene geordnet; fehlt eine Ebene, hatte ihre Windung unter drei Punkte)
        for (std::size_t i = 0; i < eb.size(); ++i) {
            if (doppelt[i] != 0) { continue; }
            while (k < sei.size() && sei[k].first < i) { ++k; }
            const Wind* w = k < sei.size() && sei[k].first == i ? &sei[k].second : nullptr;
            if (w == nullptr || std::fabs(flaeche(*w, eb[i].n)) < 1e-6) {
                if (muss[i] != 0) {   // OBJBRUSH4
                    z.eb.push_back(eb[i]);
                    fl.emplace_back();
                }
                continue;
            }
            for (const V& q : *w) {
                mitte = mitte + q;
                z.ecken.push_back(q);
                z.mn = {std::min(z.mn.x, q.x), std::min(z.mn.y, q.y), std::min(z.mn.z, q.z)};
                z.mx = {std::max(z.mx.x, q.x), std::max(z.mx.y, q.y), std::max(z.mx.z, q.z)};
            }
            ecken += w->size();
            z.eb.push_back(eb[i]);
            fl.push_back(*w);
        }
        if (ecken == 0) { return z; }
        mitte = mitte * (1.0 / static_cast<double>(ecken));
        for (std::size_t i = 0; i < z.eb.size(); ++i) { z.vol += std::fabs(flaeche(fl[i], z.eb[i].n)) * (z.eb[i].d - dot(z.eb[i].n, mitte)) / 3.0; }
        return z;
    }

    // OBJBRUSH2: das Teilen schneidet feste Bereiche an Ebenen, die von Flaechen anderswo herkommen - es entstehen Scheiben und Splitter.
    // Zwei feste Zellen, die eine Seite gegeneinander haben und zusammen konvex sind (die Zelle aus allen uebrigen Ebenen hat genau ihr
    // Volumen), werden eine. Der Reihe nach, bis keine mehr passt.
    void zellenVereinen() {
        vereint.clear();
        for (std::size_t z = 0; z < festeZellen.size(); ++z) {
            Zelle c = zelleAus(festeZellen[z], &festSeiten(z));
            if (c.vol > 1e-9) { vereint.push_back(std::move(c)); }
        }
        const auto schluessel = [](const V& n, double dd) {
            return std::make_tuple(std::llround(n.x * 1e4), std::llround(n.y * 1e4), std::llround(n.z * 1e4), std::llround(dd * 64));
        };
        std::vector<char> lebt(vereint.size(), 1);
        std::vector<char> neu(vereint.size(), 1);   // geaendert seit dem letzten Durchgang: nur solche Paare werden neu geprueft
        bool weiter = true;
        while (weiter) {
            weiter = false;
            std::vector<char> neuDanach(vereint.size(), 0);
            std::map<std::tuple<long long, long long, long long, long long>, std::vector<std::size_t>> anEbene;
            for (std::size_t i = 0; i < vereint.size(); ++i) {
                if (lebt[i] == 0) { continue; }
                for (const Ebene& e : vereint[i].eb) { anEbene[schluessel(e.n, e.d)].push_back(i); }
            }
            for (std::size_t a = 0; a < vereint.size(); ++a) {
                if (lebt[a] == 0) { continue; }
                bool vereinigt = false;
                for (std::size_t ea = 0; ea < vereint[a].eb.size() && !vereinigt; ++ea) {
                    const Ebene& e = vereint[a].eb[ea];
                    const auto it = anEbene.find(schluessel(e.n * -1, -e.d));
                    if (it == anEbene.end()) { continue; }
                    for (const std::size_t b : it->second) {
                        if (b == a || lebt[b] == 0 || (neu[a] == 0 && neu[b] == 0)) { continue; }
                        const Zelle& A = vereint[a];
                        const Zelle& B = vereint[b];
                        if (A.mn.x > B.mx.x + 0.01 || B.mn.x > A.mx.x + 0.01 || A.mn.y > B.mx.y + 0.01 || B.mn.y > A.mx.y + 0.01 || A.mn.z > B.mx.z + 0.01 ||
                            B.mn.z > A.mx.z + 0.01) {
                            continue;
                        }
                        // alle Ebenen beider ausser der gemeinsamen
                        std::vector<Ebene> u;
                        for (const Ebene& x : A.eb) {
                            if (!(dot(x.n, e.n) > 1 - 1e-9 && std::fabs(x.d - e.d) < 1e-6)) { u.push_back(x); }
                        }
                        for (const Ebene& x : B.eb) {
                            if (!(dot(x.n, e.n) < -1 + 1e-9 && std::fabs(x.d + e.d) < 1e-6)) { u.push_back(x); }
                        }
                        Zelle c = zelleAus(u);
                        const double soll = A.vol + B.vol;
                        if (std::fabs(c.vol - soll) > 1e-6 * soll + 1e-6) { continue; }
                        vereint[a] = std::move(c);
                        lebt[b] = 0;
                        neuDanach[a] = 1;
                        vereinigt = true;
                        weiter = true;
                        break;
                    }
                }
            }
            neu = std::move(neuDanach);
        }
        std::vector<Zelle> r;
        for (std::size_t i = 0; i < vereint.size(); ++i) {
            if (lebt[i] != 0) { r.push_back(std::move(vereint[i])); }
        }
        vereint = std::move(r);
    }

    // SelectSplitPlaneNum: Kandidaten aus den noch nicht benutzten Ebenen (bsp, zellen)
    int teilerWaehlen(const std::vector<Poly>& polys, const std::vector<int>& kand) const {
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
        return best;
    }

    // Die Flaechen an der Ebene best teilen (bsp, zellen): gleich ausgerichtet auf dem Teiler vorn, entgegengesetzt hinten
    void aufteilen(std::vector<Poly>& polys, int best, std::vector<Poly>& vorn, std::vector<Poly>& hint) const {
        const Ebene& s = d.ebenen[static_cast<std::size_t>(best)];
        for (Poly& p : polys) {
            if (p.ebene == best) {
                vorn.push_back(std::move(p));
                continue;
            }
            if (d.gegen[static_cast<std::size_t>(best)] == p.ebene) {
                hint.push_back(std::move(p));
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
    }

    // Offene Netze: planare, konvexe Flaechen als Prisma nach hinten.
    // OBJBRUSH (19.11.2026): die Dreiecke einer Ebene werden ueber ihre gemeinsamen Kanten zusammengelegt (je Kante der Nachbar aus
    // einer Tabelle) statt ueber alle Paare von Vielecken mit Neubeginn nach jedem Treffer - das wuchs mit der dritten Potenz der
    // Dreiecke einer Ebene (der Boden einer Stadtkarte, 8000 Dreiecke mit Luecken fuer die Haeuser: 218 s). Zusammen kommt nur, was
    // eine Brush-Seite zeigen kann: derselbe Shader und dieselbe affine Abbildung der Texturkoordinaten - Kacheln aus einem Atlas
    // nutzen je ein Feld des Bilds, an der Kachelkante springt die Abbildung (vorher bekam die ganze Flaeche die Abbildung EINES
    // Dreiecks, daneben lag das falsche Feld). Clip-Brushes tragen keine Textur, dort zaehlt nur die Form.
    void prismen(double dicke, const std::vector<char>* nur = nullptr) {
        struct Vieleck {
            std::vector<std::uint32_t> p;   // Punkte (geschweisst), Umlauf wie die Dreiecke
            std::size_t tri = 0;            // ein Dreieck des Vielecks: gibt Shader und Abbildung
            bool lebt = true;
            std::vector<std::size_t> mitglieder;   // alle Dreiecke des Vielecks (ihre Kanten bilden seinen Rand: Gehrung)
        };
        const auto kante = [](std::uint32_t von, std::uint32_t nach) { return (static_cast<std::uint64_t>(von) << 32U) | nach; };
        // dieselbe Abbildung: die st der Ecken von b, aus a affin fortgesetzt, treffen die von b
        // bis auf ganze Wiederholungen des Bilds (dieselbe fuer alle drei Ecken): Kacheln, deren st je Kachel bei 0 neu beginnen
        const auto vereinbar = [&](std::size_t a, std::size_t b) { return abbildungGleich(a, b); };
        for (std::size_t e = 0; e < d.ebenen.size(); ++e) {
            const Ebene& eb = d.ebenen[e];
            std::vector<Vieleck> v;
            std::unordered_map<std::uint64_t, std::size_t> besitzer;   // gerichtete Kante -> Vieleck (die erste, liegt ein Dreieck doppelt)
            v.reserve(triJeEbene[e].size());
            for (const std::size_t tr : triJeEbene[e]) {
                if (nur != nullptr && (*nur)[tr] == 0) { continue; }   // OBJBRUSH2: das Dreieck traegt schon eine Zelle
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
// OBJBRUSH3 T2a: je Dreieck d.tri[0 .. anzahl): liegt vor ihm (eine der vier Proben wie in Bauer::volumen, kZellProbe vor der Flaeche)
// ein Brush? Dann ist es in der gebauten Karte nicht zu sehen.
std::vector<char> vorneVerdeckt(const Daten& d, std::size_t anzahl, const std::vector<ImportPinsel>& aus) {
    std::vector<std::vector<Ebene>> halb;
    std::vector<std::pair<V, V>> kasten;
    for (const ImportPinsel& pin : aus) {
        std::vector<Ebene> h;
        V mn{1e300, 1e300, 1e300}, mx{-1e300, -1e300, -1e300};
        for (const ImportSeite& sei : pin.seiten) {
            const V a = vonP(sei.p[0]), b = vonP(sei.p[1]), c = vonP(sei.p[2]);
            const V n = norm(cross(c - a, b - a));
            h.push_back({n, dot(n, a), -1});
            for (const ImportPunkt& q : sei.p) {
                const V v = vonP(q);
                mn = {std::min(mn.x, v.x), std::min(mn.y, v.y), std::min(mn.z, v.z)};
                mx = {std::max(mx.x, v.x), std::max(mx.y, v.y), std::max(mx.z, v.z)};
            }
        }
        halb.push_back(std::move(h));
        kasten.emplace_back(mn, mx);
    }
    const auto imBrush = [&](V q) {
        for (std::size_t k = 0; k < halb.size(); ++k) {
            const V& mn = kasten[k].first;
            const V& mx = kasten[k].second;
            if (q.x < mn.x - 0.1 || q.y < mn.y - 0.1 || q.z < mn.z - 0.1 || q.x > mx.x + 0.1 || q.y > mx.y + 0.1 || q.z > mx.z + 0.1) { continue; }
            bool drin = true;
            for (const Ebene& e : halb[k]) {
                if (abst(e, q) > 1e-4) {
                    drin = false;
                    break;
                }
            }
            if (drin) { return true; }
        }
        return false;
    };
    std::vector<char> r(std::min(anzahl, d.tri.size()), 0);
    static constexpr double kW[4][3] = {{1.0 / 3, 1.0 / 3, 1.0 / 3}, {4.0 / 6, 1.0 / 6, 1.0 / 6}, {1.0 / 6, 4.0 / 6, 1.0 / 6}, {1.0 / 6, 1.0 / 6, 4.0 / 6}};
    for (std::size_t i = 0; i < r.size(); ++i) {
        const V n = d.ebenen[static_cast<std::size_t>(d.triEbene[i])].n;
        const V a = d.p[d.tri[i][0]], b = d.p[d.tri[i][1]], c = d.p[d.tri[i][2]];
        for (const auto& w : kW) {
            if (imBrush(a * w[0] + b * w[1] + c * w[2] + n * kZellProbe)) {
                r[i] = 1;
                break;
            }
        }
    }
    return r;
}

// OBJBRUSH3 T2a: war das Dreieck tri von aussen zu sehen? Gezeichnet wird nur die Vorderseite einer Flaeche (die Prismen sind hinten
// caulk): ein Blick von aussen auf tri endet nur an einer Flaeche, die ihm entgegen schaut. Strahlen von vier Proben vor tri in 64
// Richtungen der Vorderseite (Fibonacci-Kugel); einer, der keine Flaeche trifft, deren Vorderseite in seine Richtung zeigt, kommt hinaus.
bool vonAussenSichtbar(const Daten& d, std::size_t tri, std::size_t anzahl) {
    static const std::vector<V> richtungen = [] {
        std::vector<V> r;
        const double gold = 3.14159265358979323846 * (3.0 - std::sqrt(5.0));
        for (int i = 0; i < 64; ++i) {
            const double z = 1.0 - (i + 0.5) * 2.0 / 64.0, rad = std::sqrt(std::max(0.0, 1.0 - z * z));
            r.push_back({std::cos(gold * i) * rad, std::sin(gold * i) * rad, z});
        }
        return r;
    }();
    const V n = d.ebenen[static_cast<std::size_t>(d.triEbene[tri])].n;
    const V a = d.p[d.tri[tri][0]], b = d.p[d.tri[tri][1]], c = d.p[d.tri[tri][2]];
    static constexpr double kW[4][3] = {{1.0 / 3, 1.0 / 3, 1.0 / 3}, {4.0 / 6, 1.0 / 6, 1.0 / 6}, {1.0 / 6, 4.0 / 6, 1.0 / 6}, {1.0 / 6, 1.0 / 6, 4.0 / 6}};
    for (const auto& w : kW) {
        const V o = a * w[0] + b * w[1] + c * w[2] + n * kZellProbe;
        for (const V& r : richtungen) {
            if (dot(r, n) < 0.05) { continue; }
            bool versperrt = false;
            for (std::size_t j = 0; j < anzahl && j < d.tri.size() && !versperrt; ++j) {
                if (j == tri || dot(d.ebenen[static_cast<std::size_t>(d.triEbene[j])].n, r) <= 0) { continue; }
                // Moeller-Trumbore
                const V p0 = d.p[d.tri[j][0]], e1 = d.p[d.tri[j][1]] - p0, e2 = d.p[d.tri[j][2]] - p0;
                const V h = cross(r, e2);
                const double det = dot(e1, h);
                if (std::fabs(det) < 1e-12) { continue; }
                const double f = 1.0 / det;
                const V sv = o - p0;
                const double u = f * dot(sv, h);
                if (u < 0.0 || u > 1.0) { continue; }
                const V q = cross(sv, e1);
                const double v = f * dot(r, q);
                if (v < 0.0 || u + v > 1.0) { continue; }
                versperrt = f * dot(e2, q) > 1e-6;
            }
            if (!versperrt) { return true; }
        }
    }
    return false;
}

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
    std::vector<std::array<V, 3>> alle;
    for (const ImportTeil& t : n.teile) {
        const bool zu = teilGeschlossen(t);   // OBJBRUSH2 T2: nur geschlossene Teile umschliessen sicher ein Volumen
        for (const auto& d : t.dreiecke) {
            if (d[0] >= t.punkte.size() || d[1] >= t.punkte.size() || d[2] >= t.punkte.size()) { continue; }
            const V p[3] = {vonP(t.punkte[d[0]]), vonP(t.punkte[d[1]]), vonP(t.punkte[d[2]])};
            const V nn = cross(p[1] - p[0], p[2] - p[0]);
            if (len(nn) < 1e-6) { continue; }
            const V nu = norm(nn);
            for (int k = 0; k < 3; ++k) { u->kanten[kantenLage(p[k], p[(k + 1) % 3])].push_back({nu.x, nu.y, nu.z}); }
            if (zu) { alle.push_back({p[0], p[1], p[2]}); }
        }
    }
    auto w = std::make_shared<ImportWindung>();   // OBJBRUSH2 T2
    w->baum.bauen(std::move(alle));
    u->windung = std::move(w);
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

namespace {

// OBJBRUSH5: jeder Brush soll so in der Karte und in der .bsp ankommen, wie er gerechnet ist.
// - Der Editor legt ihn wie importEinfuegen an (editorUrteil): pinselAusEbenen, durch das jeder Brush kommt (Zellen, Prismen, Deckel), gibt
//   keinen aus, den er nicht anlegen kann (verdickt oder weggelassen).
// - q3map2 verschweisst in CreateBrushWindings die Kanten unter 0,1 (brush.cpp :387 FixWindingAccu, DEGENERATE_EPSILON :159). Bleibt keine
//   Seite, verwirft es den Brush ohne Meldung (BoundBrush :48) - hier auch. Bleiben einem strukturellen weniger als 4, meldet es "ignoring
//   malformed structural brush: sides < 4: would break bsp tree" und macht ihn detail (facebsp.cpp :361-366). Ebenso bricht ein
//   struktureller Brush duenner als ON_EPSILON 0,1 (polylib.h) den Baum, auch wenn seine Seiten gross sind (ein flaches Tetraeder 0,02 dick
//   ueber einer gewackelten Kistenseite: "Entity in solid", "leaked"). Beide macht hier schon der Import detail: dieselbe .bsp, keine Meldung.
void haltbarMachen(TeilErgebnis& r) {
    constexpr double kVerschweissen = 0.1;   // DEGENERATE_EPSILON
    constexpr double kDuenn = 0.1;           // ON_EPSILON (polylib.h)
    std::vector<ImportPinsel> bleibt;
    bleibt.reserve(r.pinsel.size());
    for (ImportPinsel& ip : r.pinsel) {
        std::vector<Ebene> eb;
        for (const ImportSeite& s : ip.seiten) { eb.push_back(ebeneAusSeite(s)); }
        std::size_t seiten = 0;
        std::vector<V> ecken;
        for (std::size_t i = 0; i < eb.size(); ++i) {
            Wind w = grundWindung(eb[i]);
            for (std::size_t j = 0; j < eb.size() && w.size() >= 3; ++j) {
                if (j != i) { w = hintenGenau(w, eb[j]); }
            }
            if (w.size() >= 3) { ecken.insert(ecken.end(), w.begin(), w.end()); }
            // FixWindingAccu: Nachbarpunkte naeher als 0,1 verschmelzen, bis keine mehr da sind
            while (w.size() > 1) {
                bool fertig = true;
                for (std::size_t j = 0, i0 = w.size() - 1; j < w.size(); i0 = j++) {
                    if (len(w[i0] - w[j]) < kVerschweissen) {
                        w[i0] = (w[i0] + w[j]) * 0.5;
                        w.erase(w.begin() + static_cast<std::ptrdiff_t>(j));
                        fertig = false;
                        break;
                    }
                }
                if (fertig) { break; }
            }
            seiten += w.size() >= 3 ? 1 : 0;
        }
        if (seiten == 0) {
            ++r.zellen.unbaubar;
            continue;
        }
        if (!ip.detail) {
            double breite = 1e300;   // die schmalste Breite ueber die Normalen der Seiten
            for (const Ebene& e : eb) {
                double lo = 1e300, hi = -1e300;
                for (const V& q : ecken) {
                    lo = std::min(lo, dot(e.n, q));
                    hi = std::max(hi, dot(e.n, q));
                }
                breite = std::min(breite, hi - lo);
            }
            if (seiten < 4 || breite < kDuenn) {
                ip.detail = true;
                ++r.zellen.q3detail;
            }
        }
        bleibt.push_back(std::move(ip));
    }
    r.pinsel = std::move(bleibt);
}

}  // namespace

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
    // OBJBRUSH3 T2b: ein offener Teil wird mit "Simplify curved surfaces" vorher vereinfacht (nur mit Fill volumes)
    ImportTeil vereinfacht;
    const std::size_t dreieckeVorher = d.tri.size();
    if (o.volumen && o.naeherung > 0 && !r.geschlossen && d.tri.size() <= kVereinfachenHoechstens) {
        vereinfacht = vereinfachen(teil, d, o.naeherung);
        if (vereinfacht.dreiecke.size() < d.tri.size()) {
            d = vorbereiten(vereinfacht);
            r.zellen.naeherungDreiecke = d.tri.size();
        } else {
            vereinfacht = {};
        }
    }
    const ImportTeil& t = !vereinfacht.dreiecke.empty() ? vereinfacht : gewendet.dreiecke.empty() ? teil : gewendet;
    r.dreiecke = dreieckeVorher;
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
    // notfall: bricht das Teilen in Zellen ab (zu viele Brushes), Prismen statt nichts - nicht beim Versuch von Auto
    const auto bauen = [&](bool clip, std::size_t grenze, bool& ok, bool notfall) {
        Bauer b{d, t, {}, {}, clip ? o.clip : teilShader(t, o), {}, o.caulk, clip, 0, grenze, false};
        b.umgebung = o.umgebung.get();
        b.gesamt = o.umgebung ? o.umgebung->windung.get() : nullptr;   // OBJBRUSH2 T2
        b.gewendet = !gewendet.dreiecke.empty();
        b.geschlossen = r.geschlossen;
        if (!clip && t.dreieckShader.size() == t.dreiecke.size()) {
            for (const std::size_t q : d.triQuelle) { b.triShader.push_back(t.dreieckShader[q]); }
        }
        b.triJeEbene.assign(d.ebenen.size(), {});
        for (std::size_t i = 0; i < d.tri.size(); ++i) { b.triJeEbene[static_cast<std::size_t>(d.triEbene[i])].push_back(i); }
        if (o.volumen && d.tri.size() <= kZellenHoechstens) {
            // OBJBRUSH2: Zellen; bricht es ab (zu viele Brushes), Prismen wie bisher
            const bool zellenOk = b.volumen(o.dicke);
            if (!zellenOk && (notfall || !r.geschlossen)) {
                b.aus.clear();
                b.abgebrochen = false;
                b.prismen(o.dicke);
            } else if (zellenOk && !r.geschlossen) {
                // Ein offener Teil, der kaum Volumen umschliesst (eine gekruemmte Wand, Gelaende), zerfaellt in Zellen zu Splittern: dann
                // bleibt es bei einem Prisma je Flaeche - Zellen nur, wenn sie weniger Brushes ergeben, jeder Splitter doppelt gezaehlt.
                // OBJBRUSH3 T2a: und nur, wenn keine sichtbare Seite ueber einer Oeffnung liegt (ueberLeer)
                Bauer p{d, t, {}, {}, b.shader, b.triShader, o.caulk, clip, 0, grenze, false};
                p.umgebung = b.umgebung;
                p.triJeEbene = b.triJeEbene;
                p.prismen(o.dicke);
                if (b.ueberLeer > 0 || b.aus.size() + b.splitter >= p.aus.size()) {
                    b.aus = std::move(p.aus);
                    r.zellen.prismenGewaehlt = true;
                }
            }
            r.zellen.fest = b.zellenFest;
            r.zellen.ausgelaufen = b.ausgelaufen;
            r.zellen.inAnderen = b.inAnderen;
            r.zellen.verworfen = b.verworfen;
            r.zellen.splitter = b.splitter;
            r.zellen.unbaubar = b.unbaubar;   // OBJBRUSH5
            r.zellen.verdickt = b.verdickt;
            r.zellen.geteilt = b.geteilt;   // OBJBRUSH7
            if (o.deckel && !r.geschlossen) {
                // OBJBRUSH3 T2a: ebene, konvexe Oeffnungen bekommen einen unsichtbaren Deckel, dann umschliesst der Teil sein Volumen
                // (ein Kasten ohne Boden ueber seiner Unterkante wurde sonst bis an sie gefuellt oder lief ganz aus). Genommen, wenn es nicht
                // mehr Brushes ergibt (Splitter doppelt wie oben), keine Seite Deckel und Netzflaeche zugleich zeigt und kein Dreieck dadurch
                // verdeckt wird, das vorher von aussen zu sehen war - durch die Oeffnung sah man vorher hinein, jetzt auf caulk.
                const Deckel dk = deckelSuchen(d, t, o.caulk);
                r.zellen.raender = dk.raender;
                r.zellen.ebenKonvex = dk.ebenKonvex;
                if (dk.ebenKonvex > 0) {
                    const Daten d2 = vorbereiten(dk.t);
                    std::vector<char> istDeckel(d2.tri.size(), 0);
                    for (std::size_t i = 0; i < d2.tri.size(); ++i) { istDeckel[i] = d2.triQuelle[i] >= t.dreiecke.size() ? 1 : 0; }
                    Bauer c{d2, dk.t, {}, {}, b.shader, {}, o.caulk, clip, 0, grenze, false};
                    c.umgebung = b.umgebung;
                    c.gesamt = b.gesamt;
                    c.deckel = &istDeckel;
                    if (!b.triShader.empty() && dk.t.dreieckShader.size() == dk.t.dreiecke.size()) {
                        for (const std::size_t q : d2.triQuelle) { c.triShader.push_back(dk.t.dreieckShader[q]); }
                    }
                    c.triJeEbene.assign(d2.ebenen.size(), {});
                    for (std::size_t i = 0; i < d2.tri.size(); ++i) { c.triJeEbene[static_cast<std::size_t>(d2.triEbene[i])].push_back(i); }
                    const bool cOk = c.volumen(o.dicke);
                    if (!cOk) {
                        r.zellen.deckelNicht = 4;
                    } else if (c.aus.size() + c.splitter > b.aus.size()) {
                        r.zellen.deckelNicht = 1;
                    } else if (c.gemischt > 0 || c.ueberLeer > 0) {
                        r.zellen.deckelNicht = 3;
                    } else {
                        const std::vector<char> vorher = vorneVerdeckt(d, d.tri.size(), b.aus);
                        const std::vector<char> nachher = vorneVerdeckt(d2, d.tri.size(), c.aus);
                        bool neuVerdeckt = false;
                        for (std::size_t i = 0; i < vorher.size() && i < nachher.size() && !neuVerdeckt; ++i) {
                            neuVerdeckt = nachher[i] != 0 && vorher[i] == 0 && vonAussenSichtbar(d, i, d.tri.size());
                        }
                        if (neuVerdeckt) {
                            r.zellen.deckelNicht = 2;
                        } else {
                            b.aus = std::move(c.aus);
                            b.abgebrochen = false;
                            r.zellen.deckel = dk.ebenKonvex;
                            r.zellen.prismenGewaehlt = false;
                            r.zellen.fest = c.zellenFest;
                            r.zellen.ausgelaufen = c.ausgelaufen;
                            r.zellen.inAnderen = c.inAnderen;
                            r.zellen.verworfen = c.verworfen;
                            r.zellen.splitter = c.splitter;
                            r.zellen.unbaubar = c.unbaubar;   // OBJBRUSH5
                            r.zellen.verdickt = c.verdickt;
                            r.zellen.geteilt = c.geteilt;   // OBJBRUSH7
                        }
                    }
                }
            }
        } else if (r.geschlossen) {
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
        if (r.geschlossen && nurTextures) { r.pinsel = bauen(false, o.maxPinsel, ok, false); }
        art = (r.geschlossen && ok && nurTextures) ? TeilArt::Pinsel : TeilArt::ModellClip;
        if (art == TeilArt::ModellClip) { r.pinsel = bauen(true, std::max<std::size_t>(o.maxPinsel, 4096), ok, true); }
    } else {
        r.pinsel = bauen(wahl == TeilArt::ModellClip, std::max<std::size_t>(o.maxPinsel, 4096), ok, true);
    }
    r.art = art;
    for (ImportPinsel& p : r.pinsel) { p.detail = r.detail || art == TeilArt::ModellClip; }
    haltbarMachen(r);   // OBJBRUSH5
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
