// kameraszene.cpp - Karten-Editor: was die 3D-Kamera zeichnet.
// Portiert aus NetRadiant-Custom 20260114 (Quellen in kameraszene.h).
//
//   Copyright (C) 1999-2006 Id Software, Inc. and contributors.
//   For a list of contributors, see the accompanying CONTRIBUTORS file.
//   This file is part of GtkRadiant.
//
//   GtkRadiant is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free
//   Software Foundation; either version 2 of the License, or (at your option)
//   any later version. GtkRadiant is distributed in the hope that it will be
//   useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
//   Public License for more details (LICENSE).
#include "bhed/karte/kameraszene.h"

#include "bhed/karte/modell.h"

#include "bhed/karte/karte.h"
#include "bhed/karte/patch.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/spielkollision.h"
#include "bhed/regelwerk.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>

namespace bhed::karte {

namespace {

std::string klein(const std::string& s) {
    std::string r = s;
    for (char& c : r) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return r;
}

// aabb_corners (aabb.h:187-200)
std::array<Vektor3f, 8> kastenEcken(const Kasten& k) {
    const Vektor3f mn = k.origin - k.extents;
    const Vektor3f mx = k.origin + k.extents;
    return {Vektor3f(mn[0], mx[1], mx[2]), Vektor3f(mx[0], mx[1], mx[2]), Vektor3f(mx[0], mn[1], mx[2]),
            Vektor3f(mn[0], mn[1], mx[2]), Vektor3f(mn[0], mx[1], mn[2]), Vektor3f(mx[0], mx[1], mn[2]),
            Vektor3f(mx[0], mn[1], mn[2]), Vektor3f(mn[0], mn[1], mn[2])};
}

// Ein Dreieck mit Umriss (GL_LINE eines GL_TRIANGLES / Streifen-Dreiecks).
void dreieck(const KameraPunkt& a, const KameraPunkt& b, const KameraPunkt& c, std::vector<KameraPunkt>& dreiecke,
             std::vector<KameraKante>* kanten) {
    dreiecke.push_back(a);
    dreiecke.push_back(b);
    dreiecke.push_back(c);
    if (kanten != nullptr) {
        kanten->push_back({a.pos, b.pos, c.pos, a.farbe, b.farbe, true});
        kanten->push_back({b.pos, c.pos, a.pos, b.farbe, c.farbe, true});
        kanten->push_back({c.pos, a.pos, b.pos, c.farbe, a.farbe, true});
    }
}

// string_parse_vector3
bool dreiZahlen(const std::string& s, Vektor3f& v) {
    float a = 0;
    float b = 0;
    float c = 0;
    char rest = 0;
    const int n = std::sscanf(s.c_str(), "%f %f %f %c", &a, &b, &c, &rest);
    if (n != 3) { return false; }
    v = Vektor3f(a, b, c);
    return true;
}

Vektor3f ursprungVon(const Entitaet& ent) {
    Vektor3f o(0, 0, 0);
    if (!dreiZahlen(ent.wert("origin"), o)) { o = Vektor3f(0, 0, 0); }
    return o;
}

Farbe klassenFarbe(const EntitaetsKlasse* kl) {
    return kl != nullptr ? farbeAus(kl->farbe[0], kl->farbe[1], kl->farbe[2]) : farbeAus(0, 0.5F, 0);
}

// Die zuletzt gesetzte Normale vor einem Pfeil: aabb_draw_flatshade endet mit
// aabb_normals[5] = (0, 0, -1). Bei Gruppen ist sie nicht bestimmbar (der
// vorige Eintrag im selben Zustand) - dieselbe Annahme.
const Vektor3f kPfeilNormale(0, 0, -1);

}  // namespace

// --- Einzelteile ------------------------------------------------------------

void polygonFuellung(const std::vector<KameraPunkt>& ecken, std::vector<KameraPunkt>& dreiecke,
                     std::vector<KameraKante>* kanten) {
    const std::size_t n = ecken.size();
    if (n < 3) { return; }
    for (std::size_t i = 1; i + 1 < n; ++i) {
        dreiecke.push_back(ecken[0]);
        dreiecke.push_back(ecken[i]);
        dreiecke.push_back(ecken[i + 1]);
    }
    if (kanten != nullptr) {
        for (std::size_t i = 0; i < n; ++i) {
            const KameraPunkt& a = ecken[i];
            const KameraPunkt& b = ecken[(i + 1) % n];
            kanten->push_back({a.pos, b.pos, ecken[(i + 2) % n].pos, a.farbe, b.farbe, true});
        }
    }
}

void kastenFuellung(const Kasten& k, Farbe farbe, std::vector<KameraPunkt>& dreiecke, std::vector<KameraKante>* kanten) {
    const std::array<Vektor3f, 8> p = kastenEcken(k);
    // aabb_draw_flatshade (entitylib.h:140-180) mit aabb_normals (aabb.h:243-250)
    static const int quads[6][4] = {{2, 1, 5, 6}, {1, 0, 4, 5}, {0, 1, 2, 3}, {0, 3, 7, 4}, {3, 2, 6, 7}, {7, 6, 5, 4}};
    static const float normalen[6][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {-1, 0, 0}, {0, -1, 0}, {0, 0, -1}};
    std::vector<KameraPunkt> ecken(4);
    for (int q = 0; q < 6; ++q) {
        for (int i = 0; i < 4; ++i) {
            ecken[static_cast<std::size_t>(i)] = {p[static_cast<std::size_t>(quads[q][i])],
                                                  Vektor3f(normalen[q][0], normalen[q][1], normalen[q][2]), Vektor2f(0, 0), farbe};
        }
        polygonFuellung(ecken, dreiecke, kanten);
    }
}

void lichtOktaederFuellung(const Kasten& k, Farbe farbe, std::vector<KameraPunkt>& dreiecke, std::vector<KameraKante>* kanten) {
    // light_vertices (light.cpp:488-500): oben, unten, Mitte +y, +x, -y, -x
    const Vektor3f mx = k.origin + k.extents;
    const Vektor3f mn = k.origin - k.extents;
    const Vektor3f& m = k.origin;
    const Vektor3f p[6] = {Vektor3f(m[0], m[1], mx[2]), Vektor3f(m[0], m[1], mn[2]), Vektor3f(m[0], mx[1], m[2]),
                           Vektor3f(mx[0], m[1], m[2]), Vektor3f(m[0], mn[1], m[2]), Vektor3f(mn[0], m[1], m[2])};
    // light_draw, Zweig RENDER_LIGHTING (light.cpp:521-593): glNormal steht
    // jeweils vor der dritten Ecke, die ersten beiden Ecken eines Dreiecks
    // tragen also die Normale des vorigen. Vor dem ersten Dreieck gilt die
    // zuletzt gesetzte - beim vorigen Licht normals[4].
    const float f = 0.70710678F;
    const Vektor3f n[8] = {Vektor3f(0, f, f),  Vektor3f(f, 0, f),  Vektor3f(0, -f, f),  Vektor3f(-f, 0, f),
                           Vektor3f(0, f, -f), Vektor3f(f, 0, -f), Vektor3f(0, -f, -f), Vektor3f(-f, 0, -f)};
    struct D {
        int a, b, c;
        int na, nc;   // Normale der ersten beiden Ecken, der dritten
    };
    static const D folge[8] = {{0, 2, 3, 4, 0}, {0, 3, 4, 0, 1}, {0, 4, 5, 1, 2}, {0, 5, 2, 2, 3},
                               {1, 2, 5, 3, 7}, {1, 5, 4, 7, 6}, {1, 4, 3, 6, 5}, {1, 3, 2, 5, 4}};
    for (const D& d : folge) {
        const KameraPunkt a{p[d.a], n[d.na], Vektor2f(0, 0), farbe};
        const KameraPunkt b{p[d.b], n[d.na], Vektor2f(0, 0), farbe};
        const KameraPunkt c{p[d.c], n[d.nc], Vektor2f(0, 0), farbe};
        dreieck(a, b, c, dreiecke, kanten);
    }
}

const std::vector<Vektor3f>& kugelPunkte() {
    static const std::vector<Vektor3f> punkte = [] {
        // sphere_construct_fill (light.cpp:179-202), SPHERE_FILL_SIDES 12
        constexpr int kSeiten = 12;
        std::vector<Vektor3f> v;
        v.reserve(553);
        const double step = kPi / kSeiten;
        const auto kart = [](double lon, double lat) {   // cartesian
            return Vektor3f(static_cast<float>(std::cos(lon) * std::fabs(std::cos(lat))),
                            static_cast<float>(std::sin(lon) * std::fabs(std::cos(lat))), static_cast<float>(std::sin(lat)));
        };
        v.push_back(Vektor3f(0, 0, -1));
        for (int i = 0; i < kSeiten * 2; i += 2) {
            for (int j = -kSeiten / 2 + 1; j < kSeiten / 2; ++j) {
                v.push_back(kart(step * i, step * j));
                v.push_back(kart(step * (i + 1), step * j));
            }
            v.push_back(Vektor3f(0, 0, 1));
            for (int j = kSeiten / 2 - 1; j > -kSeiten / 2; --j) {
                v.push_back(kart(step * (i + 1), step * j));
                v.push_back(kart(step * (i + 2), step * j));
            }
            v.push_back(Vektor3f(0, 0, -1));
        }
        return v;
    }();
    return punkte;
}

void kugelFuellung(const Vektor3f& mitte, float radius, Farbe farbe, std::vector<KameraPunkt>& dreiecke,
                   std::vector<KameraKante>* kanten) {
    if (!(radius > 0)) { return; }
    const std::vector<Vektor3f>& p = kugelPunkte();
    // sphere_draw_fill sendet keine Normale: es gilt die zuletzt gesetzte,
    // hier die OpenGL-Vorgabe (0, 0, 1).
    const auto ecke = [&](std::size_t i) { return KameraPunkt{mitte + p[i] * radius, Vektor3f(0, 0, 1), Vektor2f(0, 0), farbe}; };
    // GL_TRIANGLE_STRIP: Dreieck k ist (k, k+1, k+2), bei ungeradem k (k+1, k, k+2)
    for (std::size_t k = 0; k + 2 < p.size(); ++k) {
        if ((k & 1U) == 0U) {
            dreieck(ecke(k), ecke(k + 1), ecke(k + 2), dreiecke, kanten);
        } else {
            dreieck(ecke(k + 1), ecke(k), ecke(k + 2), dreiecke, kanten);
        }
    }
}

void pfeilLinien(const Vektor3f& ursprung, const Vektor3f& winkel, Farbe farbe, const Vektor3f& normale,
                 std::vector<KameraKante>& aus) {
    std::vector<Linie> l;
    pfeil(ursprung, winkel, farbe, l);
    for (const Linie& x : l) { aus.push_back({x.a, x.b, normale, farbe, farbe, false}); }
}

LichtRadien lichtRadien(const std::string& lightUnterstrich, const std::string& light, const std::string& scale,
                        const std::string& fade, const std::string& spawnflags) {
    // string_read_float / string_read_int (atof, atoi)
    const float primaer = static_cast<float>(std::atof(lightUnterstrich.c_str()));
    const float sekundaer = static_cast<float>(std::atof(light.c_str()));
    float s = static_cast<float>(std::atof(scale.c_str()));
    if (s <= 0) { s = 1; }
    float f = static_cast<float>(std::atof(fade.c_str()));
    if (f <= 0) { f = 1; }
    const int flags = std::atoi(spawnflags.c_str());
    LichtRadien r;
    r.linear = (flags & 1) != 0;   // spawnflags_linear (LIGHTTYPE_DEFAULT)
    const float staerke = primaer != 0 ? primaer : sekundaer != 0 ? sekundaer : 300.0F;   // getIntensity
    const float intensitaet = std::fabs(staerke * s);
    constexpr float kPunkt = 7500.0F;           // c_pointScale
    constexpr float kLinear = 1.0F / 8000.0F;   // c_linearScale
    const float toleranz[3] = {1.0F, 48.0F, 255.0F};
    for (std::size_t i = 0; i < 3; ++i) {
        if (r.linear) {
            r.r[i] = ((intensitaet * kPunkt * kLinear) - toleranz[i]) / f;   // light_radius_linear / m_fade
        } else {
            r.r[i] = std::sqrt(intensitaet * kPunkt / toleranz[i]);   // light_radius
        }
    }
    return r;
}

void kugelDraht(const Vektor3f& mitte, float radius, Farbe farbe, std::vector<Linie>& aus) {
    if (!(radius > 0)) { return; }
    // sphere_construct_wire (light.cpp:406-432), SPHERE_WIRE_SIDES 24
    constexpr int kSeiten = 24;
    for (int kreis = 0; kreis < 3; ++kreis) {
        Vektor3f p[kSeiten];
        for (int i = 0; i < kSeiten; ++i) {
            const float ds = static_cast<float>(std::sin((i * 2 * kPi) / kSeiten));
            const float dc = static_cast<float>(std::cos((i * 2 * kPi) / kSeiten));
            p[i] = kreis == 0 ? Vektor3f(dc, ds, 0) : kreis == 1 ? Vektor3f(dc, 0, ds) : Vektor3f(0, dc, ds);
        }
        for (int i = 0; i < kSeiten; ++i) {   // GL_LINE_LOOP
            aus.push_back({mitte + p[i] * radius, mitte + p[(i + 1) % kSeiten] * radius, farbe});
        }
    }
}

Vektor3f lichtFarbeNormiert(const std::string& wert) {
    Vektor3f c(1, 1, 1);
    if (!dreiZahlen(wert, c)) { return Vektor3f(1, 1, 1); }
    const float m = std::max({c[0], c[1], c[2]});   // vector3_max_component
    if (m == 0) { return Vektor3f(1, 1, 1); }
    return c / m;
}

void workzone3d(const Kasten& b, float raster, std::vector<KameraKante>& rot, std::vector<KameraKante>& weiss) {
    constexpr std::size_t kPlatz = 9999;   // std::array<Vector3, 9999> m_verticesarr
    for (std::size_t i = 0; i < 3; ++i) {
        const std::size_t i2 = (i + 1) % 3;
        const std::size_t i3 = (i + 2) % 3;
        const float offset = 1024;
        const Vektor3f a2 = kAchsen[i2] * b.extents;
        const Vektor3f a3 = kAchsen[i3] * b.extents;
        std::vector<Vektor3f> punkte;
        punkte.push_back(b.origin + a2 + a3);
        if (b.extents[i2] != 0) { punkte.push_back(b.origin - a2 + a3); }
        if (b.extents[i3] != 0) {
            punkte.push_back(b.origin + a2 - a3);
            if (b.extents[i2] != 0) { punkte.push_back(b.origin - a2 - a3); }
        }
        float grid = raster;
        const float ausdehnung = std::max(0.0F, b.extents[i]);
        std::size_t ungefaehr = static_cast<std::size_t>((ausdehnung + offset) * 4 / grid + 8);
        if (ungefaehr > kPlatz) {   // prevent overlow
            ungefaehr = kPlatz;
            grid = (ausdehnung + offset) * 4 / static_cast<float>(ungefaehr - 8);
            grid = std::exp2(std::ceil(std::log2(grid)));   // round to next PoT
        }
        float coord = zahlEingerastet(b.origin[i] - ausdehnung - offset, grid);
        const bool start0 = zahlEingerastet(coord, grid * 2) == coord;
        std::vector<float> lage;          // Koordinate auf Achse i je Ecke
        std::vector<unsigned> alpha;      // Colour4b(..., alpha * 255)
        std::vector<bool> kante;          // edgearr
        std::size_t count = 0;
        const auto alphaFuer = [&](float c) {
            const float a = std::clamp((offset + b.extents[i] - std::fabs(c - b.origin[i])) / offset, 0.0F, 1.0F);
            return static_cast<unsigned>(static_cast<unsigned char>(a * 255));
        };
        for (; count + 4 < ungefaehr; count += 4) {
            const unsigned a0 = alphaFuer(coord);
            lage.push_back(coord);
            lage.push_back(coord);
            alpha.push_back(a0);
            alpha.push_back(a0);
            coord += grid;
            const unsigned a2w = alphaFuer(coord);
            lage.push_back(coord);
            lage.push_back(coord);
            alpha.push_back(a2w);
            alpha.push_back(a2w);
            coord += grid;
            kante.push_back(false);
            kante.push_back(true);
            kante.push_back(false);
            kante.push_back(true);
        }
        if (punkte.size() == 1) {
            punkte.push_back(punkte[0] + kAchsen[i2] * 8.0F);
            for (std::size_t k = 0; k < count; k += 4) { kante[k + 1] = false; }
        }
        for (std::size_t j = 0; j + 1 < punkte.size(); j += 2) {
            const Vektor3f& pj = punkte[j];
            const Vektor3f& pjj = punkte[j + 1];
            const auto ecke = [&](std::size_t v) {
                const std::size_t r = v % 4;
                Vektor3f p = (r == 0 || r == 3) ? pj : pjj;
                p[i] = lage[v];
                return p;
            };
            const auto quads = [&](std::size_t erste, std::size_t anzahl, bool roh, std::vector<KameraKante>& aus) {
                for (std::size_t q = erste; q + 4 <= erste + anzahl; q += 4) {
                    for (std::size_t e = 0; e < 4; ++e) {
                        const std::size_t v = q + e;
                        const std::size_t w = q + ((e + 1) % 4);
                        if (!kante[v]) { continue; }
                        const Farbe fa = roh ? (0x000000FFU | (alpha[v] << 24)) : (0x00FFFFFFU | (alpha[v] << 24));
                        const Farbe fb = roh ? (0x000000FFU | (alpha[w] << 24)) : (0x00FFFFFFU | (alpha[w] << 24));
                        aus.push_back({ecke(v), ecke(w), ecke(q + ((e + 2) % 4)), fa, fb, true});
                    }
                }
            };
            // glDrawArrays( GL_QUADS, start0? 0 : 2, count - ( start0? 4 : 2 ) ) usw.
            if (count >= (start0 ? 4U : 2U)) { quads(start0 ? 0 : 2, count - (start0 ? 4 : 2), true, rot); }
            if (count >= (start0 ? 2U : 4U)) { quads(start0 ? 2 : 0, count - (start0 ? 2 : 4), false, weiss); }
        }
    }
}

// --- NEBEL613: Pinselflaechen an den Nebelpinseln teilen ----------------------------------------
namespace {

struct NebelStueck {
    std::vector<KameraPunkt> ecken;
    bool imNebel = false;   // FogDrawSurfaces gibt ihm einen Nebel (fogNum)
};

// FogDrawSurfaces (fog.cpp): je Nebel die Stuecke, die es vor ihm gab - liegt eines (zum Teil) darin, ersetzt es das Stueck
// drinnen, die Stuecke draussen kommen hinten dazu. Die Ecken der Stuecke bekommen Normale und Farbe der Flaeche und st aus
// derselben ebenen Abbildung wie die Flaeche (st ist auf der Ebene affin: aus drei Ecken der Flaeche).
std::vector<NebelStueck> nebelStuecke(const std::vector<KameraPunkt>& ecken, const std::array<float, 4>& ebene, NebelTeiler& teiler) {
    using P3 = std::array<float, 3>;
    std::vector<std::vector<P3>> teile(1);
    std::vector<bool> imNebel(1, false);
    for (const KameraPunkt& e : ecken) { teile[0].push_back({e.pos[0], e.pos[1], e.pos[2]}); }
    bool geteilt = false;
    std::vector<P3> drinnen;
    std::vector<std::vector<P3>> draussen;
    for (std::size_t n = 0; n < teiler.zahl(); ++n) {
        const NebelPinsel& np = teiler.pinsel(n);
        const std::size_t basis = teile.size();
        for (std::size_t i = 0; i < basis; ++i) {
            P3 mn = teile[i][0];
            P3 mx = teile[i][0];
            for (const P3& p : teile[i]) {
                for (std::size_t a = 0; a < 3; ++a) {
                    mn[a] = std::min(mn[a], p[a]);
                    mx[a] = std::max(mx[a], p[a]);
                }
            }
            bool beruehrt = true;   // MinMax::test
            for (std::size_t a = 0; a < 3; ++a) { beruehrt = beruehrt && np.maxs[a] >= mn[a] && np.mins[a] <= mx[a]; }
            if (!beruehrt || !teiler.teilen(n, teile[i], ebene, drinnen, draussen)) { continue; }
            const bool vorher = imNebel[i];
            imNebel[i] = true;
            if (draussen.empty()) { continue; }   // ganz im Nebel: das Stueck bleibt, wie es ist
            geteilt = true;
            teile[i] = drinnen;
            for (auto& d : draussen) {
                teile.push_back(std::move(d));
                imNebel.push_back(vorher);   // newds->fogNum = ds.fogNum (der Nebel davor)
            }
        }
    }
    std::vector<NebelStueck> aus;
    if (!geteilt) {
        aus.push_back({ecken, imNebel[0]});
        return aus;
    }
    // st = st0 + a (st1 - st0) + b (st2 - st0) mit p - p0 = a (p1 - p0) + b (p2 - p0): die drei Ecken mit der groessten Flaeche
    const auto minus = [](const Vektor3f& a, const Vektor3f& b) { return Vektor3f(a[0] - b[0], a[1] - b[1], a[2] - b[2]); };
    const auto skalar = [](const Vektor3f& a, const Vektor3f& b) {
        return static_cast<double>(a[0]) * b[0] + static_cast<double>(a[1]) * b[1] + static_cast<double>(a[2]) * b[2];
    };
    std::size_t i1 = 1;
    std::size_t i2 = 2;
    double besteFlaeche = -1;
    for (std::size_t a = 1; a + 1 < ecken.size(); ++a) {
        for (std::size_t b = a + 1; b < ecken.size(); ++b) {
            const Vektor3f u = minus(ecken[a].pos, ecken[0].pos);
            const Vektor3f v = minus(ecken[b].pos, ecken[0].pos);
            const double f = skalar(u, u) * skalar(v, v) - skalar(u, v) * skalar(u, v);
            if (f > besteFlaeche) {
                besteFlaeche = f;
                i1 = a;
                i2 = b;
            }
        }
    }
    const Vektor3f u = minus(ecken[i1].pos, ecken[0].pos);
    const Vektor3f v = minus(ecken[i2].pos, ecken[0].pos);
    const double uu = skalar(u, u);
    const double uv = skalar(u, v);
    const double vv = skalar(v, v);
    const double det = uu * vv - uv * uv;
    for (std::size_t s = 0; s < teile.size(); ++s) {
        NebelStueck stueck;
        stueck.imNebel = imNebel[s];
        stueck.ecken.reserve(teile[s].size());
        for (const P3& p : teile[s]) {
            KameraPunkt q = ecken[0];
            q.pos = Vektor3f(p[0], p[1], p[2]);
            const Vektor3f w = minus(q.pos, ecken[0].pos);
            const double wu = skalar(w, u);
            const double wv = skalar(w, v);
            const double a = det != 0 ? (wu * vv - wv * uv) / det : 0.0;
            const double b = det != 0 ? (wv * uu - wu * uv) / det : 0.0;
            for (std::size_t c = 0; c < 2; ++c) {
                q.st[c] = static_cast<float>(ecken[0].st[c] + a * (ecken[i1].st[c] - ecken[0].st[c]) + b * (ecken[i2].st[c] - ecken[0].st[c]));
            }
            stueck.ecken.push_back(q);
        }
        aus.push_back(std::move(stueck));
    }
    return aus;
}

// Ein Stueck im Nebel in Dreiecke wie q3map2 -meta (StripFaceSurface, FanFaceSurface als Rueckfall): RB_CalcFogTexCoords rechnet
// t je Ecke, GL mischt es im Dreieck linear - an einer schraegen Flaeche haengt das Bild also an der Diagonale. Jedes Dreieck im
// Umlauf der Flaeche (wie der Faecher); der Mittelpunkt von FanFaceSurface mit dem Mittel der st.
void streifenFuellung(const std::vector<KameraPunkt>& ecken, NebelTeiler& teiler, std::vector<KameraPunkt>& dreiecke) {
    std::vector<std::array<float, 3>> p;
    p.reserve(ecken.size());
    for (const KameraPunkt& e : ecken) { p.push_back({e.pos[0], e.pos[1], e.pos[2]}); }
    bool mitMitte = false;
    std::array<float, 3> m{};
    const std::vector<int> idx = teiler.streifen(p, {ecken[0].normale[0], ecken[0].normale[1], ecken[0].normale[2]}, mitMitte, m);
    std::vector<KameraPunkt> punkte;
    if (mitMitte) {
        KameraPunkt mitte = ecken[0];
        mitte.pos = Vektor3f(m[0], m[1], m[2]);
        double s0 = 0;
        double s1 = 0;
        for (const KameraPunkt& e : ecken) {
            s0 += static_cast<double>(e.st[0]);
            s1 += static_cast<double>(e.st[1]);
        }
        mitte.st = Vektor2f(static_cast<float>(s0 / static_cast<double>(ecken.size())), static_cast<float>(s1 / static_cast<double>(ecken.size())));
        punkte.push_back(mitte);
    }
    punkte.insert(punkte.end(), ecken.begin(), ecken.end());
    bool gut = idx.size() >= 3 && idx.size() % 3 == 0;
    for (const int i : idx) { gut = gut && i >= 0 && static_cast<std::size_t>(i) < punkte.size(); }
    if (!gut) {   // nichts Brauchbares: der Faecher des Editors
        polygonFuellung(ecken, dreiecke, nullptr);
        return;
    }
    const auto kreuz = [](const Vektor3f& a, const Vektor3f& b, const Vektor3f& c) {
        const Vektor3f x(b[0] - a[0], b[1] - a[1], b[2] - a[2]);
        const Vektor3f y(c[0] - a[0], c[1] - a[1], c[2] - a[2]);
        return Vektor3f(x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]);
    };
    const Vektor3f soll = kreuz(ecken[0].pos, ecken[1].pos, ecken[2].pos);   // der Umlauf der Flaeche
    for (std::size_t i = 0; i + 2 < idx.size(); i += 3) {
        const KameraPunkt& a = punkte[static_cast<std::size_t>(idx[i])];
        KameraPunkt b = punkte[static_cast<std::size_t>(idx[i + 1])];
        KameraPunkt c = punkte[static_cast<std::size_t>(idx[i + 2])];
        const Vektor3f k = kreuz(a.pos, b.pos, c.pos);
        if (k[0] * soll[0] + k[1] * soll[1] + k[2] * soll[2] < 0) { std::swap(b, c); }
        dreiecke.push_back(a);
        dreiecke.push_back(b);
        dreiecke.push_back(c);
    }
}

// Eine Pinselflaeche fuellen: ohne Nebel wie immer (Faecher), sonst die Stuecke - die im Nebel wie q3map2 - und der Umriss der
// ganzen Flaeche
void flaecheFuellen(const std::vector<KameraPunkt>& ecken, const Flaeche& fl, const KameraSzenenOptionen& o, std::vector<KameraPunkt>& dreiecke,
                    std::vector<KameraKante>* kanten) {
    if (o.nebelSeiteVerdeckt && o.nebelSeiteVerdeckt(fl)) {   // eine Seite eines Nebels, die q3map2 nicht anlegt: nur der Umriss
        if (kanten != nullptr) {
            std::vector<KameraPunkt> leer;
            polygonFuellung(ecken, leer, kanten);
        }
        return;
    }
    if (o.nebel == nullptr || o.nebel->zahl() == 0 || ecken.size() < 3 || (o.keinNebel && o.keinNebel(fl.shader()))) {
        polygonFuellung(ecken, dreiecke, kanten);
        return;
    }
    const Vektor3d& n = fl.ebene().normal();
    const std::array<float, 4> ebene{static_cast<float>(n[0]), static_cast<float>(n[1]), static_cast<float>(n[2]), static_cast<float>(fl.ebene().dist())};
    const std::vector<NebelStueck> stuecke = nebelStuecke(ecken, ebene, *o.nebel);
    if (stuecke.size() == 1 && !stuecke[0].imNebel) {
        polygonFuellung(stuecke[0].ecken, dreiecke, kanten);
        return;
    }
    for (const NebelStueck& st : stuecke) {
        if (st.imNebel && st.ecken.size() > 3) {
            streifenFuellung(st.ecken, *o.nebel, dreiecke);
        } else {
            polygonFuellung(st.ecken, dreiecke, nullptr);
        }
    }
    if (kanten != nullptr) {
        std::vector<KameraPunkt> leer;
        polygonFuellung(ecken, leer, kanten);
    }
}

}  // namespace

// --- Die Szene ----------------------------------------------------------------

namespace {

// TEMPO Teil 3: Aenderungsstaende fuer den Plan (KameraPlan) - Pinsel samt Flaechen (und ihrem Filter), Patch; die Klasse der Entity
// (worldspawn, func_group, misc_model entscheiden ueber eigene Stapel)
std::uint64_t standMisch(std::uint64_t h, std::uint64_t w) { return h ^ (w + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2)); }

std::uint64_t primitivStand(const Primitiv& p, const Entitaet& ent) {
    std::uint64_t h = standMisch(p.aenderungsStand(), static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(ent.klasse())));
    if (p.art() == Primitiv::Art::Pinsel) {
        for (const auto& fl : static_cast<const Pinsel&>(p).flaechen()) { h = standMisch(h, fl->aenderungsStand() * 2U + (fl->gefiltert ? 1U : 0U)); }
    }
    return h;
}

std::uint64_t entitaetStand(const Entitaet& ent) {
    return standMisch(ent.aenderungsStand(), static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(ent.klasse())));
}

// NEBEL2 Punkt E: der Nebel einer Flaeche mit diesem Kasten wie FogDrawSurfaces (MinMax::test gegen den Kasten des Nebelpinsels, die
// Nebel in ihrer Reihenfolge, der letzte gewinnt) - die Nummer im Bild (NebelPinsel::index) oder -1
int nebelFuerKasten(const NebelTeiler& teiler, const std::array<float, 3>& mn, const std::array<float, 3>& mx) {
    int nr = -1;
    for (std::size_t n = 0; n < teiler.zahl(); ++n) {
        const NebelPinsel& b = teiler.pinsel(n);
        bool schneidet = true;
        for (std::size_t a = 0; a < 3; ++a) { schneidet = schneidet && b.maxs[a] >= mn[a] && b.mins[a] <= mx[a]; }
        if (schneidet && b.index >= 0) { nr = b.index; }
    }
    return nr;
}

// NEBEL2 Punkt E: FogDrawSurfaces fuer einen Patch - je Nebel (in ihrer Reihenfolge) ChopPatchSurfaceByBrush an allen Stuecken, die es
// vor diesem Nebel gab; das Stueck drinnen bekommt den Nebel. false: kein Nebel beruehrt den Patch (er bleibt, wie er ist).
bool spielPatchesImNebel(const Patch& patch, const KameraSzenenOptionen& o, std::vector<KameraSpielPatch>& aus) {
    if (o.nebel == nullptr || o.nebel->zahl() == 0 || (o.keinNebel && o.keinNebel(patch.shader()))) { return false; }
    struct Stueck {
        NebelPatchNetz netz;
        int nebel = -1;
    };
    std::vector<Stueck> stuecke(1);
    stuecke[0].netz.breite = static_cast<int>(patch.breite());
    stuecke[0].netz.hoehe = static_cast<int>(patch.hoehe());
    for (const PatchPunkt& p : patch.punkte()) {
        NebelPatchPunkt q;
        q.xyz = {p.vertex[0], p.vertex[1], p.vertex[2]};
        q.st = {p.texcoord[0], p.texcoord[1]};
        stuecke[0].netz.v.push_back(q);
    }
    bool beruehrt = false;
    for (std::size_t n = 0; n < o.nebel->zahl(); ++n) {
        const NebelPinsel& b = o.nebel->pinsel(n);
        const std::size_t basis = stuecke.size();
        for (std::size_t i = 0; i < basis; ++i) {
            std::array<float, 3> mn{1.0e30F, 1.0e30F, 1.0e30F};
            std::array<float, 3> mx{-1.0e30F, -1.0e30F, -1.0e30F};
            for (const NebelPatchPunkt& p : stuecke[i].netz.v) {
                for (std::size_t a = 0; a < 3; ++a) {
                    mn[a] = std::min(mn[a], p.xyz[a]);
                    mx[a] = std::max(mx[a], p.xyz[a]);
                }
            }
            bool schneidet = true;
            for (std::size_t a = 0; a < 3; ++a) { schneidet = schneidet && b.maxs[a] >= mn[a] && b.mins[a] <= mx[a]; }
            if (!schneidet) { continue; }
            NebelPatchNetz drinnen;
            std::vector<NebelPatchNetz> draussen;
            if (!o.nebel->patchTeilen(n, stuecke[i].netz, drinnen, draussen)) { continue; }
            beruehrt = true;
            const int alt = stuecke[i].nebel;
            for (NebelPatchNetz& d : draussen) { stuecke.push_back({std::move(d), alt}); }   // AllocDrawSurface( ds ): dieselben Werte
            stuecke[i].netz = std::move(drinnen);
            stuecke[i].nebel = b.index;
        }
    }
    if (!beruehrt) { return false; }
    for (const Stueck& st : stuecke) {
        KameraSpielPatch sp;
        sp.shader = patch.shader();
        sp.breite = st.netz.breite;
        sp.hoehe = st.netz.hoehe;
        sp.nebel = st.nebel;
        for (const NebelPatchPunkt& p : st.netz.v) {
            sp.kontrolle.push_back(KameraPunkt{Vektor3f(p.xyz[0], p.xyz[1], p.xyz[2]), Vektor3f(0, 0, 1), Vektor2f(p.st[0], p.st[1]), 0xFFFFFFFFU});
        }
        aus.push_back(std::move(sp));
    }
    return true;
}

}  // namespace

KameraSzene kameraSzeneBauen(const Karte& karte, const KameraSzenenOptionen& o) {
    KameraSzene s;
    const Kontext& k = karte.kontext;
    std::map<std::string, std::size_t> shaderStapel;
    std::map<Farbe, std::size_t> fuellStapel;
    std::map<Farbe, std::size_t> additivStapel;
    // Der Shader der letzten Flaeche (meist dieselbe wie davor): ohne Kleinschreiben und Suchen.
    // Als Kopie, nicht als Zeiger: die Shader der misc_model stehen in der
    // ModellAnsicht, die nach jeder Entitaet freigegeben wird (Stufe 4 Punkt 0a,
    // ASan: der Zeiger las freigegebenen Speicher, und lag die naechste Ansicht an
    // derselben Stelle, landete das naechste Modell im Stapel des vorigen).
    std::string letzterShader;
    bool letzterGueltig = false;
    std::size_t letzterStapel = 0;
    std::size_t stapelNr = 0;   // TEMPO Teil 3: der Index des Stapels, den stapel() zuletzt gab (Plan)
    // ECHTGLOW: laufzeit - die Flaeche einer Entity, die das Spiel zur Laufzeit zeichnet, mit einem Shader, der auf der Welt anders
    // zeichnet (KameraSzenenOptionen::weltEigen): eigener Stapel wie je Nebel
    const auto stapel = [&](StapelArt art, const std::string& shader, Farbe farbe, int nebelZwang = -1, bool laufzeit = false) -> KameraStapel& {
        const bool eigen = nebelZwang >= 0 || laufzeit;
        if (art == StapelArt::Shader && !eigen && letzterGueltig && letzterShader == shader) {
            stapelNr = letzterStapel;
            return s.stapel[letzterStapel];
        }
        std::map<std::string, std::size_t>* sm = nullptr;
        std::map<Farbe, std::size_t>* fm = nullptr;
        std::string schluessel;
        if (art == StapelArt::Shader) {
            sm = &shaderStapel;
            schluessel = klein(shader);
            if (nebelZwang >= 0) { schluessel += "\n" + std::to_string(nebelZwang); }   // NEBEL2: eigener Stapel je Nebel
            if (laufzeit) { schluessel += "\nL"; }                                        // ECHTGLOW
            const auto it = sm->find(schluessel);
            if (it != sm->end()) {
                if (!eigen) {
                    letzterShader = shader;
                    letzterGueltig = true;
                    letzterStapel = it->second;
                }
                stapelNr = it->second;
                return s.stapel[it->second];
            }
        } else {
            fm = art == StapelArt::Fuellung ? &fuellStapel : &additivStapel;
            const auto it = fm->find(farbe);
            if (it != fm->end()) {
                stapelNr = it->second;
                return s.stapel[it->second];
            }
        }
        KameraStapel neu;
        neu.art = art;
        neu.shader = shader;
        neu.farbe = farbe;
        neu.nebelZwang = nebelZwang;
        neu.laufzeit = laufzeit;
        s.stapel.push_back(std::move(neu));
        if (sm != nullptr) {
            (*sm)[schluessel] = s.stapel.size() - 1;
            if (!eigen) {
                letzterShader = shader;
                letzterGueltig = true;
                letzterStapel = s.stapel.size() - 1;
            }
        } else {
            (*fm)[farbe] = s.stapel.size() - 1;
        }
        stapelNr = s.stapel.size() - 1;
        return s.stapel.back();
    };
    // TEMPO Teil 3: der Plan (KameraPlan) - je Primitiv bzw. Entity ein Eintrag, der Eintrag davor endet mit dem naechsten
    KameraPlan* const plan = (o.plan != nullptr && o.teil == KameraTeil::Geometrie && !o.kanten) ? o.plan : nullptr;
    if (plan != nullptr) {
        plan->gueltig = false;
        plan->eintraege.clear();
        plan->beitraege.clear();
        plan->stapelIndex.clear();
    }
    // TEMPO3: der Stand nur mit Plan (sonst lief jeder Bau ohne Plan einmal ueber alle Flaechen), aus dem gemeinsamen Lauf, wenn es ihn gibt
    const auto planStand = [&](const Primitiv& p, const Entitaet& ent) -> std::uint64_t {
        if (plan == nullptr) { return 0; }
        return o.primitivStand ? o.primitivStand(p, ent) : primitivStand(p, ent);
    };
    const auto planBeginn = [&](const void* ent, const void* prim, std::uint64_t stand, bool teilbar, bool nebelPinsel) {
        if (plan == nullptr) { return; }
        if (!plan->eintraege.empty()) { plan->eintraege.back().bis = static_cast<std::uint32_t>(plan->beitraege.size()); }
        KameraPlanEintrag e;
        e.entitaet = ent;
        e.primitiv = prim;
        e.stand = stand;
        e.von = static_cast<std::uint32_t>(plan->beitraege.size());
        e.bis = e.von;
        e.teilbar = teilbar;
        e.nebelPinsel = nebelPinsel;
        plan->eintraege.push_back(e);
    };
    const auto planBeitrag = [&](std::size_t nr, std::size_t vorher, std::size_t nachher) {
        if (plan == nullptr) { return; }
        plan->beitraege.push_back({static_cast<std::uint32_t>(nr), vorher, nachher - vorher});
    };
    // Objekte und Matrix-Wechsel je Zustand (OpenGLStateBucket::render: der
    // erste zaehlt immer, dann jeder Wechsel); 0 = Einheitsmatrix, sonst die
    // Entitaet (localToWorld = Ursprung).
    const void* tintLetzte = nullptr;
    const void* overlayLetzte = nullptr;
    const auto zaehlen = [](std::size_t& objekte, std::size_t& transforms, const void*& letzt, const void* matrix) {
        if (objekte == 0 || letzt != matrix) { ++transforms; }
        letzt = matrix;
        ++objekte;
    };
    const auto objekt = [&](KameraStapel& st, const void* matrix) { zaehlen(st.objekte, st.transforms, st.letzteMatrix, matrix); };
    const bool geometrie = o.teil != KameraTeil::Rest;   // Shader-Stapel der Pinsel und Patches
    const bool rest = o.teil != KameraTeil::Geometrie;   // Punktentitaeten, Gruppen, Namen, Auswahl
    const auto tintObjekt = [&](const void* matrix) { zaehlen(s.tintObjekte, s.tintTransforms, tintLetzte, matrix); };
    const auto overlayObjekt = [&](const void* matrix) { zaehlen(s.overlayObjekte, s.overlayTransforms, overlayLetzte, matrix); };
    const auto wahlDazu = [&](std::size_t dreieckeVorher, const std::vector<KameraPunkt>& dreiecke, bool tint) {
        if (tint) { s.wahlDreiecke.insert(s.wahlDreiecke.end(), dreiecke.begin() + static_cast<std::ptrdiff_t>(dreieckeVorher), dreiecke.end()); }
    };
    std::vector<KameraPunkt> ecken;
    std::vector<KameraKante> umriss;
    std::vector<KameraPunkt> modellWelt;   // ECHTGLOW (Tempo): die Ecken einer Modellflaeche in der Welt (wiederverwendet)
    for (const auto& ent : karte.entitaeten()) {
        if (!ent->sichtbar()) { continue; }   // Node::visible (mit den Kindern)
        if (o.entitaetWahl && !o.entitaetWahl(*ent)) { continue; }   // TESTER1811: bewegte Entities in eigenen Szenen
        const EntitaetsKlasse* kl = ent->klasse();
        const bool welt = ent->klassenname() == "worldspawn";
        const bool entGew = rest && karte.auswahl.gewaehlt(ent.get());
        // ECHTGLOW: das Spiel zeichnet die Flaechen dieser Entity zur Laufzeit (nicht worldspawn, func_group, misc_model) - mit einem
        // Shader, der auf der Welt anders zeichnet, in einen eigenen Stapel
        const bool entLaufzeit = o.weltEigen && !welt && klein(ent->klassenname()) != "func_group" && klein(ent->klassenname()) != "misc_model";
        const auto lz = [&](const std::string& sh) { return entLaufzeit && o.weltEigen(sh); };
        bool kindGew = false;
        Kasten kinderBox;
        for (const auto& p : ent->kinder()) {
            if (!p->sichtbar()) { continue; }
            const bool selbstGew = rest && karte.auswahl.gewaehlt(ent.get(), p.get());
            const bool gew = entGew || selbstGew;   // RenderHighlighted: Zustand der Eltern gilt fuer die Kinder
            // Nur der Rest: unausgewaehlte Pinsel und Patches tragen nur ihre Grenzen bei.
            if (!geometrie && !gew) {
                const Kasten g = p->art() == Primitiv::Art::Pinsel ? static_cast<const Pinsel&>(*p).grenzen(k)
                                                                    : static_cast<const Patch&>(*p).grenzen();
                s.etagen.push_back({g, false});
                kastenErweiternSicher(kinderBox, g);
                continue;
            }
            kindGew = kindGew || selbstGew;
            if (p->art() == Primitiv::Art::Pinsel) {
                const auto& pinsel = static_cast<const Pinsel&>(*p);
                pinsel.bRep(k);
                planBeginn(ent.get(), p.get(), planStand(*p, *ent), true, o.nebelPinsel && o.nebelSeiteVerdeckt && o.nebelPinsel(pinsel));
                const Kasten g = pinsel.grenzen(k);
                if (rest) {
                    s.etagen.push_back({g, selbstGew});
                    kastenErweiternSicher(kinderBox, g);
                }
                for (const auto& fl : pinsel.flaechen()) {
                    if (!fl->traegtBei() || fl->gefiltert) { continue; }   // FaceInstance::render: !m_face->isFiltered()
                    const Wicklung& w = fl->wicklung();
                    const Vektor3d& nd = fl->ebene().normal();
                    const Vektor3f n(static_cast<float>(nd[0]), static_cast<float>(nd[1]), static_cast<float>(nd[2]));
                    ecken.clear();
                    for (std::size_t i = 0; i < w.numpoints; ++i) {
                        const Vektor3d& v = w[i].vertex;
                        ecken.push_back({Vektor3f(static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2])), n,
                                         w[i].texcoord, 0xFFFFFFFFU});
                    }
                    if (!rest) {
                        // Nur Geometrie: alle Umrisse in kanten (die Auswahl zeichnet der Rest)
                        KameraStapel& st = stapel(StapelArt::Shader, fl->shader(), 0xFFFFFFFFU, -1, lz(fl->shader()));
                        const std::size_t nr = stapelNr;
                        const std::size_t vorher = st.dreiecke.size();
                        flaecheFuellen(ecken, *fl, o, st.dreiecke, o.kanten ? &st.kanten : nullptr);   // NEBEL613
                        objekt(st, nullptr);
                        planBeitrag(nr, vorher, st.dreiecke.size());   // TEMPO Teil 3
                        continue;
                    }
                    std::vector<KameraPunkt> nurWahl;
                    KameraStapel* stp = geometrie ? &stapel(StapelArt::Shader, fl->shader(), 0xFFFFFFFFU, -1, lz(fl->shader())) : nullptr;
                    std::vector<KameraPunkt>& dreieckZiel = stp != nullptr ? stp->dreiecke : nurWahl;
                    const std::size_t vorher = dreieckZiel.size();
                    flaecheFuellen(ecken, *fl, o, dreieckZiel, (o.kanten && stp != nullptr) ? (gew ? &stp->kantenGewaehlt : &stp->kanten) : nullptr);
                    if (stp != nullptr) { objekt(*stp, nullptr); }
                    if (gew) {
                        tintObjekt(nullptr);
                        overlayObjekt(nullptr);
                        ++s.wahlPrimitive;
                        wahlDazu(vorher, dreieckZiel, true);
                        umriss.clear();
                        std::vector<KameraPunkt> leer;
                        polygonFuellung(ecken, leer, &umriss);
                        s.wahlKanten.insert(s.wahlKanten.end(), umriss.begin(), umriss.end());
                    }
                }
            } else {
                const auto& patch = static_cast<const Patch&>(*p);
                if (rest) {
                    s.etagen.push_back({patch.grenzen(), selbstGew});
                    kastenErweiternSicher(kinderBox, patch.grenzen());
                }
                const PatchTesselierung& t = patch.tesselierung();
                std::vector<KameraPunkt> nurWahl;
                KameraStapel* stp = geometrie ? &stapel(StapelArt::Shader, patch.shader(), 0xFFFFFFFFU, -1, lz(patch.shader())) : nullptr;
                const std::size_t patchNr = stapelNr;   // TEMPO Teil 3
                // NEBEL2 Punkt E: beruehrt der Patch einen Nebel, zeichnet die Echtzeit-Ansicht ihn wie das Spiel (Spiel-Gitter, geteilt wie
                // q3map2); hier dann nur Umriss und Auswahl aus der Tessellierung des Editors
                const std::size_t spielVorher = s.spielPatches.size();
                const bool imNebel = geometrie && spielPatchesImNebel(patch, o, s.spielPatches);
                planBeginn(ent.get(), p.get(), planStand(*p, *ent), !imNebel, false);   // TEMPO Teil 3
                std::vector<KameraPunkt> nurUmriss;
                std::vector<KameraPunkt>& dreieckZiel = (stp != nullptr && !imNebel) ? stp->dreiecke : (imNebel ? nurUmriss : nurWahl);
                const std::size_t vorher = dreieckZiel.size();
                std::vector<KameraKante>* ziel =
                    (o.kanten && stp != nullptr) ? ((gew && rest) ? &stp->kantenGewaehlt : &stp->kanten) : nullptr;
                const auto punktAus = [&](unsigned int index) {
                    const NetzPunkt& v = t.vertices[index];
                    return KameraPunkt{v.vertex, v.normal, v.texcoord, 0xFFFFFFFFU};
                };
                for (std::size_t sIdx = 0; sIdx < t.numStrips; ++sIdx) {
                    const unsigned int* q = t.indices.data() + (sIdx * t.lenStrips);
                    // GL_QUAD_STRIP: Vierecke (2i, 2i+1, 2i+3, 2i+2)
                    for (std::size_t i = 0; i + 3 < t.lenStrips; i += 2) {
                        const KameraPunkt a = punktAus(q[i]);
                        const KameraPunkt b = punktAus(q[i + 1]);
                        const KameraPunkt c = punktAus(q[i + 3]);
                        const KameraPunkt d = punktAus(q[i + 2]);
                        dreieckZiel.push_back(a);
                        dreieckZiel.push_back(b);
                        dreieckZiel.push_back(d);
                        dreieckZiel.push_back(d);
                        dreieckZiel.push_back(b);
                        dreieckZiel.push_back(c);
                        const KameraKante kk[4] = {{a.pos, b.pos, c.pos, a.farbe, b.farbe, true},
                                                   {b.pos, c.pos, d.pos, b.farbe, c.farbe, true},
                                                   {c.pos, d.pos, a.pos, c.farbe, d.farbe, true},
                                                   {d.pos, a.pos, b.pos, d.farbe, a.farbe, true}};
                        if (ziel != nullptr) { ziel->insert(ziel->end(), std::begin(kk), std::end(kk)); }
                        if (gew) { s.wahlKanten.insert(s.wahlKanten.end(), std::begin(kk), std::end(kk)); }
                    }
                }
                if (imNebel) {
                    // NEBEL2 Punkt E: die Seite, die der Editor als Vorderseite zeichnet und beleuchtet - die mittlere Normale und der
                    // Umlauf (Dreiecksnormale zur Eckennormale) seiner Tessellierung; das Spiel-Gitter wird danach ausgerichtet
                    Vektor3f summe(0, 0, 0);
                    int umlauf = 0;
                    for (std::size_t i = 0; i + 2 < nurUmriss.size(); i += 3) {
                        const KameraPunkt& a = nurUmriss[i];
                        summe = summe + a.normale;
                        if (umlauf == 0) {
                            const Vektor3f n = kreuz(nurUmriss[i + 1].pos - a.pos, nurUmriss[i + 2].pos - a.pos);
                            const float d = n[0] * a.normale[0] + n[1] * a.normale[1] + n[2] * a.normale[2];
                            if (std::fabs(d) > 1e-6F) { umlauf = d > 0 ? 1 : -1; }
                        }
                    }
                    for (std::size_t i = spielVorher; i < s.spielPatches.size(); ++i) {
                        s.spielPatches[i].editorNormale = summe;
                        s.spielPatches[i].editorUmlauf = umlauf;
                    }
                }
                if (stp != nullptr) { objekt(*stp, nullptr); }
                if (stp != nullptr && !imNebel) { planBeitrag(patchNr, vorher, dreieckZiel.size()); }   // TEMPO Teil 3
                if (gew) {
                    tintObjekt(nullptr);
                    overlayObjekt(nullptr);
                    ++s.wahlPrimitive;
                    wahlDazu(vorher, dreieckZiel, true);
                }
            }
        }
        planBeginn(ent.get(), nullptr, entitaetStand(*ent), false, false);   // TEMPO Teil 3: die Entity (ihre Modellflaechen folgen)
        // MRESTE Teil 3: misc_model (von q3map2 eingebacken) und misc_model_* (vom Spiel aufgestellt, kartenModelleAufstellen) zeigt das
        // Spielbild selbst - ihr Modell gehoert zur Geometrie wie das model2 und die Pinsel; der Rest allein zeichnet nur die Auswahl,
        // sonst lag es im Spielbild ein zweites Mal im Editor-Licht darueber
        const bool spielbildModell = !ent->istBehaelter() && k.modelle != nullptr && kl != nullptr && kl->miscmodelIs &&
                                     klein(ent->klassenname()).rfind("misc_model", 0) == 0;
        // nur Geometrie: keine Punktentitaeten, Gruppen, Namen - ausser dem model2 einer Brush-Entity (MRESTE 4, unten) und den
        // Kartenmodellen (spielbildModell)
        if (!rest && !spielbildModell && (welt || !ent->istBehaelter() || !ent->hat("model2"))) { continue; }
        const Farbe kf = klassenFarbe(kl);
        // die Flaechen eines Modells mit Matrix m in ihre Shader-Stapel (umkehren: Wicklung umgekehrt). MRESTE Teil 3: `nurAuswahl`
        // (nur der Rest, Modell gehoert zur gebauten Karte): kein Shader-Stapel im Editor-Licht, nur die Auswahl wie bei den
        // Pinseln - das Spielbild enthaelt das Modell schon.
        const auto modellFlaechen = [&](const ModellAnsicht& a, const Matrix4& m, bool umkehren, bool nurAuswahl) {
            if (!a.modell || (nurAuswahl && !entGew)) { return; }
            for (std::size_t fi = 0; fi < a.modell->flaechen.size(); ++fi) {
                const ModellFlaeche& f = a.modell->flaechen[fi];
                const std::string& sh = fi < a.shader.size() ? a.shader[fi] : f.shader;
                if (sh.empty()) { continue; }
                if (nurAuswahl) {
                    std::vector<KameraPunkt> wahl;
                    for (std::size_t i = 0; i + 2 < f.indizes.size(); i += 3) {
                        std::vector<KameraPunkt> d(3);
                        for (std::size_t j = 0; j < 3; ++j) {
                            const ModellPunkt& p = f.punkte[f.indizes[i + (umkehren && j > 0 ? 3 - j : j)]];
                            Vektor3f n = transformierteRichtung(m, p.normale);
                            const float l = static_cast<float>(laenge(n));
                            if (l > 0) { n = n * (1.0F / l); }
                            d[j] = {transformierterPunkt(m, p.ort), n, p.st, 0xFFFFFFFFU};
                        }
                        polygonFuellung(d, wahl, &s.wahlKanten);
                    }
                    tintObjekt(ent.get());
                    overlayObjekt(ent.get());
                    wahlDazu(0, wahl, true);
                    continue;
                }
                // NEBEL2 Punkt E: q3map2 teilt eine Dreiecksflaeche nicht - beruehrt ihr Kasten einen Nebel, liegt sie ganz darin
                // (FogDrawSurfaces "fixme: split triangle surfaces", der letzte Nebel gewinnt), nur fuer misc_model (eingebacken)
                // ECHTGLOW (Tempo): jede Ecke der Flaeche einmal in die Welt - bis ECHTGLOW rechnete jedes Dreieck seine drei Ecken neu
                // (eine Ecke steht in mehreren Dreiecken), legte je Dreieck einen std::vector an und der Nebel unten alle Ecken noch
                // einmal. Dieselben Rechnungen auf denselben Werten: dieselben Ecken (Gegenprobe im Selbsttest echtglow, Teil zeit).
                const bool jeDreieck = o.modellJeDreieck;
                if (!jeDreieck) {
                    modellWelt.resize(f.punkte.size());
                    for (std::size_t pi = 0; pi < f.punkte.size(); ++pi) {
                        const ModellPunkt& p = f.punkte[pi];
                        Vektor3f n = transformierteRichtung(m, p.normale);
                        const float l = static_cast<float>(laenge(n));
                        if (l > 0) { n = n * (1.0F / l); }
                        modellWelt[pi] = {transformierterPunkt(m, p.ort), n, p.st, 0xFFFFFFFFU};
                    }
                }
                int zwang = -1;
                if (o.nebel != nullptr && klein(ent->klassenname()) == "misc_model" && !(o.keinNebel && o.keinNebel(sh))) {
                    std::array<float, 3> mn{1.0e30F, 1.0e30F, 1.0e30F};
                    std::array<float, 3> mx{-1.0e30F, -1.0e30F, -1.0e30F};
                    for (const unsigned int ix : f.indizes) {
                        const Vektor3f q = jeDreieck ? transformierterPunkt(m, f.punkte[ix].ort) : modellWelt[ix].pos;
                        for (std::size_t a2 = 0; a2 < 3; ++a2) {
                            mn[a2] = std::min(mn[a2], q[a2]);
                            mx[a2] = std::max(mx[a2], q[a2]);
                        }
                    }
                    zwang = nebelFuerKasten(*o.nebel, mn, mx);
                }
                KameraStapel& st = stapel(StapelArt::Shader, sh, 0xFFFFFFFFU, zwang, lz(sh));
                const std::size_t modellNr = stapelNr;   // TEMPO Teil 3
                const std::size_t vorher = st.dreiecke.size();
                std::vector<KameraKante>* const kantenZiel = o.kanten ? (entGew ? &st.kantenGewaehlt : &st.kanten) : nullptr;
                // wie polygonFuellung fuer ein Dreieck: die drei Ecken, je Kante (a, b) mit der dritten Ecke
                const auto dreiKanten = [](std::vector<KameraKante>& z, const KameraPunkt& e0, const KameraPunkt& e1, const KameraPunkt& e2) {
                    z.push_back({e0.pos, e1.pos, e2.pos, e0.farbe, e1.farbe, true});
                    z.push_back({e1.pos, e2.pos, e0.pos, e1.farbe, e2.farbe, true});
                    z.push_back({e2.pos, e0.pos, e1.pos, e2.farbe, e0.farbe, true});
                };
                if (!jeDreieck) {
                    for (std::size_t i = 0; i + 2 < f.indizes.size(); i += 3) {
                        const KameraPunkt& e0 = modellWelt[f.indizes[i]];
                        const KameraPunkt& e1 = modellWelt[f.indizes[i + (umkehren ? 2U : 1U)]];
                        const KameraPunkt& e2 = modellWelt[f.indizes[i + (umkehren ? 1U : 2U)]];
                        st.dreiecke.push_back(e0);
                        st.dreiecke.push_back(e1);
                        st.dreiecke.push_back(e2);
                        if (kantenZiel != nullptr) { dreiKanten(*kantenZiel, e0, e1, e2); }
                        if (entGew) { dreiKanten(s.wahlKanten, e0, e1, e2); }
                    }
                }
                for (std::size_t i = 0; jeDreieck && i + 2 < f.indizes.size(); i += 3) {
                    std::vector<KameraPunkt> d(3);
                    for (std::size_t j = 0; j < 3; ++j) {
                        const ModellPunkt& p = f.punkte[f.indizes[i + (umkehren && j > 0 ? 3 - j : j)]];
                        Vektor3f n = transformierteRichtung(m, p.normale);
                        const float l = static_cast<float>(laenge(n));
                        if (l > 0) { n = n * (1.0F / l); }
                        d[j] = {transformierterPunkt(m, p.ort), n, p.st, 0xFFFFFFFFU};
                    }
                    polygonFuellung(d, st.dreiecke, o.kanten ? (entGew ? &st.kantenGewaehlt : &st.kanten) : nullptr);
                    if (entGew) {
                        std::vector<KameraPunkt> leer;
                        polygonFuellung(d, leer, &s.wahlKanten);
                    }
                }
                objekt(st, ent.get());
                planBeitrag(modellNr, vorher, st.dreiecke.size());   // TEMPO Teil 3
                if (entGew) {
                    tintObjekt(ent.get());
                    overlayObjekt(ent.get());
                    wahlDazu(vorher, st.dreiecke, true);
                }
            }
        };
        if (!ent->istBehaelter() && k.modelle != nullptr && kl != nullptr && kl->miscmodelIs) {
            // MiscModel: das Modell (PicoModel/md3 Model::render mit den Shadern der
            // Flaechen, Skin und _remap), der Name am Ursprung
            const ModellAnsicht a = k.modelle->ansicht(*ent);
            const Matrix4 m = miscModellMatrix(*ent);
            if (rest) { s.etagen.push_back({modellWeltKasten(a, m), entGew}); }
            // rc610 R3: gespiegelt (Determinante < 0, z. B. Flip X: modelscale_vec "-1 1 1") dreht die Matrix die Wicklung um.
            // q3map2 backt misc_model mit umgekehrter Wicklung ein (model.cpp:1216 transform_lefthanded, :1430-1432 swap der
            // Indizes), NRC zeichnet es mit glFrontFace( GL_CCW ) (renderstate.cpp:1561) - beide zeigen die Vorderseite. Was das
            // Spiel zur Laufzeit laedt (misc_model_static u. a.: CG_DrawMiscEnts, cg_main.cpp:2043-2047 ScaleModelAxis), zeichnet
            // der Renderer ohne Umkehr (GL_Cull, tr_backend.cpp:126-165: nur viewParms.isMirror) - dort sieht man im Spiel die
            // Innenseite, die Kamera zeigt es ebenso (Kartenpruefung "modellgespiegelt").
            const bool umkehren = haendigkeit(m) == Haendigkeit::Links && klein(ent->klassenname()) == "misc_model";
            modellFlaechen(a, m, umkehren, !geometrie && spielbildModell);
            if (rest && (o.namen || entGew)) {
                const std::string tn = o.zielnamen ? ent->wert("targetname") : std::string();
                s.namen.push_back({ursprungVon(*ent), tn.empty() ? ent->klassenname() : tn, kf, entGew ? 1 : 0});
            }
        } else if (!ent->istBehaelter()) {
            // Punktentitaet (GenericEntity / Light)
            const Vektor3f ursprung = ursprungVon(*ent);
            const Vektor3f mins = kl != nullptr ? kl->mins : Vektor3f(-8, -8, -8);
            const Vektor3f maxs = kl != nullptr ? kl->maxs : Vektor3f(8, 8, 8);
            const Kasten box = kastenAusMinMax(ursprung + mins, ursprung + maxs);
            s.etagen.push_back({box, entGew});
            const bool licht = ent->klassenname() == "light" || ent->klassenname() == "lightJunior";
            Vektor3f namePos = ursprung;
            if (licht) {
                // Light::renderSolid: m_colour.state() - "(r g b)" der normierten _color
                const Vektor3f c = lichtFarbeNormiert(ent->wert("_color"));
                const Farbe lf = farbeAus(c[0], c[1], c[2]);
                KameraStapel& st = stapel(StapelArt::Fuellung, "", lf);
                const std::size_t vorher = st.dreiecke.size();
                lichtOktaederFuellung(box, lf, st.dreiecke, o.kanten ? (entGew ? &st.kantenGewaehlt : &st.kanten) : nullptr);
                objekt(st, ent.get());
                if (entGew) {
                    tintObjekt(ent.get());
                    overlayObjekt(ent.get());
                    wahlDazu(vorher, st.dreiecke, true);
                    std::vector<KameraPunkt> leer;
                    lichtOktaederFuellung(box, lf, leer, &s.wahlKanten);
                    if (o.lichtRadien && !ent->hat("target")) {
                        // m_colour_add = m_colour / 8, Zustand "{r g b}"
                        const Farbe af = farbeAus(c[0] / 8, c[1] / 8, c[2] / 8);
                        KameraStapel& ad = stapel(StapelArt::Additiv, "", af);
                        const LichtRadien r = lichtRadien(ent->wert("_light"), ent->wert("light"), ent->wert("scale"),
                                                          ent->wert("fade"), ent->wert("spawnflags"));
                        for (const float radius : r.gezeichnet()) {
                            kugelFuellung(box.origin, radius, af, ad.dreiecke, o.kanten ? &ad.kanten : nullptr);
                        }
                        objekt(ad, ent.get());   // m_radii_fill: ein Objekt fuer beide Kugeln
                    }
                }
                namePos = box.origin;   // m_aabb_light.origin
            } else {
                KameraStapel& st = stapel(StapelArt::Fuellung, "", kf);
                const std::size_t vorher = st.dreiecke.size();
                kastenFuellung(box, kf, st.dreiecke, o.kanten ? (entGew ? &st.kantenGewaehlt : &st.kanten) : nullptr);
                objekt(st, ent.get());
                if (entGew) {
                    tintObjekt(ent.get());
                    overlayObjekt(ent.get());
                }
                std::vector<KameraKante> pfeilL;
                if (o.winkel) {
                    const Vektor3f w = entitaetsWinkel(ent->wert("angle"), ent->wert("angles"), ent->hat("angles"), false);
                    pfeilLinien(box.origin, w, kf, kPfeilNormale, pfeilL);
                    st.linien.insert(st.linien.end(), pfeilL.begin(), pfeilL.end());
                    objekt(st, ent.get());
                    if (entGew) {
                        tintObjekt(ent.get());
                        overlayObjekt(ent.get());
                    }
                }
                if (entGew) {
                    wahlDazu(vorher, st.dreiecke, true);
                    std::vector<KameraPunkt> leer;
                    kastenFuellung(box, kf, leer, &s.wahlKanten);
                    s.wahlKanten.insert(s.wahlKanten.end(), pfeilL.begin(), pfeilL.end());
                    s.wahlTintLinien.insert(s.wahlTintLinien.end(), pfeilL.begin(), pfeilL.end());
                }
            }
            if (o.namen || entGew) {
                const std::string tn = o.zielnamen ? ent->wert("targetname") : std::string();
                s.namen.push_back({namePos, tn.empty() ? ent->klassenname() : tn, kf, entGew ? 1 : 0});
            }
        } else if (!welt) {
            // p_render: "model2" an einem Brush-Mover (NRC zeichnet es nicht). Das Spiel: InitMover bzw. InitBBrush setzen
            // s.modelindex2 (MD9 code/game/g_mover.cpp:1104-1124, g_breakable.cpp:302-307; OpenJK gleich), CG_Mover zeichnet das
            // Modell an lerpOrigin/lerpAngles der Entity, dazu modelAngles (cg_ents.cpp:1702-1718), mit den Shadern der Datei.
            // Im Ruhestand: der Ursprung wie q3map2 ihn setzt (ParseBrush: Mitte des Ursprungs-Brushes mit C_ORIGIN, sonst der
            // Schluessel origin), die Winkel nur bei func_static/func_wall (G_SetAngles) und func_pendulum (apos.trBase =
            // s.angles), sonst 0 (func_door/func_button: G_SetMovedir loescht sie; func_rotating dreht erst ab trTime).
            // MRESTE 4: ein .glm macht nur InitMover zum Ghoul2-Modell (strstr( ent->model2, ".glm" ), g_mover.cpp:1069-1080
            // OpenJK) - nicht func_breakable (InitBBrush: nur s.modelindex2, CG_Mover zeichnet dann nichts). Gezeichnet wie
            // im Spiel: Bild 0 der GLA, Wurzel, Shader der Datei (ModellQuelle::nachPfad, karte::glmLesenImSpiel).
            // MRESTE 4: das model2 gehoert zur Geometrie wie die Pinsel seiner Entity - das Spielbild (gebaute Karte) enthaelt es
            // schon (kartenModelleAufstellen) und laesst die Geometrie des Editors weg; sonst laege es ein zweites Mal im
            // Editor-Licht darueber (gemessen: dreimal so hell wie im Spiel). Gewaehlt zeichnet es auch der Rest, wie die Pinsel.
            if (k.modelle != nullptr && (geometrie || entGew)) {   // gewaehlt auch im Rest (Farbe der Auswahl) wie die Pinsel
                static const char* const kMover[] = {"func_bobbing", "func_breakable", "func_button", "func_door", "func_pendulum", "func_plat",
                                                     "func_rotating", "func_static", "func_train", "func_usable", "func_wall"};
                const std::string klasse = klein(ent->klassenname());
                std::string m2 = ent->wert("model2");
                std::replace(m2.begin(), m2.end(), '\\', '/');
                const std::string m2k = klein(m2);
                const bool md3 = m2k.size() > 4 && m2k.compare(m2k.size() - 4, 4, ".md3") == 0;
                const bool glm = !md3 && klasse != "func_breakable" && m2.find(".glm") != std::string::npos;
                if (std::find(std::begin(kMover), std::end(kMover), klasse) != std::end(kMover) && (md3 || glm)) {
                    Vektor3f ursprung(0, 0, 0);
                    if (ent->hat("origin")) { ursprung = ursprungVon(*ent); }
                    for (const auto& p : ent->kinder()) {   // C_ORIGIN: irgendeine Seite mit surfaceparm origin
                        if (p->art() != Primitiv::Art::Pinsel) { continue; }
                        const auto& pinsel = static_cast<const Pinsel&>(*p);
                        bool istUrsprung = false;
                        for (const auto& fl : pinsel.flaechen()) { istUrsprung = istUrsprung || k.modelle->ursprungsShader(fl->shader()); }
                        if (istUrsprung) { ursprung = pinsel.grenzen(k).origin; }
                    }
                    const bool mitWinkeln = klasse == "func_static" || klasse == "func_wall" || klasse == "func_pendulum";
                    float w[3] = {0, 0, 0};   // PITCH YAW ROLL wie s.angles (F_ANGLEHACK: "angle" nur die Gier)
                    if (mitWinkeln) {
                        if (ent->hat("angles")) {
                            (void)std::sscanf(ent->wert("angles").c_str(), "%f %f %f", &w[0], &w[1], &w[2]);
                        } else if (ent->hat("angle")) {
                            w[1] = static_cast<float>(std::atof(ent->wert("angle").c_str()));
                        }
                    }
                    float ma[3] = {0, 0, 0};
                    if (ent->hat("modelAngles")) { (void)std::sscanf(ent->wert("modelAngles").c_str(), "%f %f %f", &ma[0], &ma[1], &ma[2]); }
                    char winkel[96];
                    std::snprintf(winkel, sizeof(winkel), "%g %g %g", static_cast<double>(w[0] + ma[0]), static_cast<double>(w[1] + ma[1]),
                                  static_cast<double>(w[2] + ma[2]));
                    Matrix4 m = verschiebungsMatrix(ursprung);
                    multipliziere(m, drehungEulerXyzGrad(entitaetsWinkel("", winkel, true, false)));
                    // MRESTE Teil 3: Movie Duels "model2scale" fuer ein .md3 (G_SpawnModel2Scale)
                    if (const float g = md3 ? model2Groesse(ent->wert("model2scale"), regelwerkMovieDuels()) : 1.0F; g != 1.0F) {
                        skaliereUm(m, Vektor3f(g, g, g));
                    }
                    const ModellAnsicht a = k.modelle->nachPfad(m2);
                    s.etagen.push_back({modellWeltKasten(a, m), entGew});
                    modellFlaechen(a, m, false, !geometrie);
                    ++s.model2Anzahl;
                }
            }
            // Group: Name und Pfeil in der Mitte der Kinder (group.cpp:169-190)
            const Vektor3f mitte = kastenGueltig(kinderBox) && ausdehnungGueltig(kinderBox.extents.x()) ? kinderBox.origin : ursprungVon(*ent);
            if (rest && (entGew || kindGew || o.namen)) {
                const std::string tn = o.zielnamen ? ent->wert("targetname") : std::string();
                s.namen.push_back({mitte, tn.empty() ? ent->klassenname() : tn, kf, entGew ? 1 : kindGew ? 2 : 0});
            }
            const bool winkelZeigen = (kl != nullptr && kl->hasAngles) || ent->hat("angle") || ent->hat("angles");
            if (rest && winkelZeigen && o.winkel) {
                const Vektor3f w = entitaetsWinkel(ent->wert("angle"), ent->wert("angles"), ent->hat("angles"), true);
                std::vector<KameraKante> pfeilL;
                pfeilLinien(mitte, w, kf, kPfeilNormale, pfeilL);
                KameraStapel& st = stapel(StapelArt::Fuellung, "", kf);
                st.linien.insert(st.linien.end(), pfeilL.begin(), pfeilL.end());
                objekt(st, nullptr);   // g_matrix4_identity
                if (entGew || kindGew) {
                    s.wahlKanten.insert(s.wahlKanten.end(), pfeilL.begin(), pfeilL.end());
                    overlayObjekt(nullptr);
                }
                if (entGew) {
                    s.wahlTintLinien.insert(s.wahlTintLinien.end(), pfeilL.begin(), pfeilL.end());
                    tintObjekt(nullptr);
                }
            }
        }
    }
    for (const KameraStapel& st : s.stapel) { s.dreieckAnzahl += st.dreiecke.size() / 3; }
    if (plan != nullptr) {
        if (!plan->eintraege.empty()) { plan->eintraege.back().bis = static_cast<std::uint32_t>(plan->beitraege.size()); }
        plan->stapelIndex = shaderStapel;
        plan->gueltig = true;
    }
    return s;
}

// --- TEMPO Teil 3: nur die geaenderten Primitive neu -------------------------------------------------------------------------
std::uint64_t kameraPrimitivStand(const Primitiv& p, const Entitaet& ent) { return primitivStand(p, ent); }

bool kameraSzeneTeil(const Karte& karte, const KameraSzenenOptionen& o, KameraPlan& plan, std::vector<KameraTeilErsatz>& ersatz, std::size_t& neu) {
    ersatz.clear();
    neu = 0;
    if (!plan.gueltig || o.teil != KameraTeil::Geometrie || o.kanten) { return false; }
    plan.gueltig = false;   // erst am Ende wieder (ein Abbruch verlangt einen vollen Neubau)
    const Kontext& k = karte.kontext;
    std::size_t i = 0;
    std::vector<KameraPunkt> ecken;
    std::vector<KameraTeilErsatz> neuErsatz;
    // ein neu gerechneter Beitrag: derselbe Stapel und dieselbe Zahl wie im Plan, sonst Abbruch
    const auto beitrag = [&](const KameraPlanEintrag& e, std::uint32_t& b, const std::string& schluessel, std::vector<KameraPunkt>&& punkte) {
        const auto it = plan.stapelIndex.find(schluessel);
        if (it == plan.stapelIndex.end() || b >= e.bis) { return false; }
        const KameraPlanBeitrag& alt = plan.beitraege[b];
        if (alt.stapel != it->second || alt.anzahl != punkte.size()) { return false; }
        ++b;
        if (!punkte.empty()) { neuErsatz.push_back({alt.stapel, alt.erstes, std::move(punkte)}); }
        return true;
    };
    for (const auto& ent : karte.entitaeten()) {
        if (!ent->sichtbar()) { continue; }
        if (o.entitaetWahl && !o.entitaetWahl(*ent)) { continue; }
        const bool welt = ent->klassenname() == "worldspawn";
        const bool entLaufzeit = o.weltEigen && !welt && klein(ent->klassenname()) != "func_group" && klein(ent->klassenname()) != "misc_model";
        const auto schluessel = [&](const std::string& sh) {
            std::string s = klein(sh);
            if (entLaufzeit && o.weltEigen(sh)) { s += "\nL"; }
            return s;
        };
        for (const auto& p : ent->kinder()) {
            if (!p->sichtbar()) { continue; }
            if (i >= plan.eintraege.size()) { return false; }
            KameraPlanEintrag& e = plan.eintraege[i++];
            if (e.primitiv != p.get() || e.entitaet != ent.get()) { return false; }
            const std::uint64_t stand = o.primitivStand ? o.primitivStand(*p, *ent) : primitivStand(*p, *ent);   // TEMPO3: aus dem Lauf
            if (stand == e.stand && !e.nebelPinsel) { continue; }
            if (!e.teilbar) { return false; }
            std::uint32_t b = e.von;
            if (p->art() == Primitiv::Art::Pinsel) {
                const auto& pinsel = static_cast<const Pinsel&>(*p);
                pinsel.bRep(k);
                for (const auto& fl : pinsel.flaechen()) {   // wie kameraSzeneBauen, nur Geometrie
                    if (!fl->traegtBei() || fl->gefiltert) { continue; }
                    const Wicklung& w = fl->wicklung();
                    const Vektor3d& nd = fl->ebene().normal();
                    const Vektor3f n(static_cast<float>(nd[0]), static_cast<float>(nd[1]), static_cast<float>(nd[2]));
                    ecken.clear();
                    for (std::size_t j = 0; j < w.numpoints; ++j) {
                        const Vektor3d& v = w[j].vertex;
                        ecken.push_back({Vektor3f(static_cast<float>(v[0]), static_cast<float>(v[1]), static_cast<float>(v[2])), n, w[j].texcoord, 0xFFFFFFFFU});
                    }
                    std::vector<KameraPunkt> punkte;
                    flaecheFuellen(ecken, *fl, o, punkte, nullptr);
                    if (!beitrag(e, b, schluessel(fl->shader()), std::move(punkte))) { return false; }
                }
            } else {
                const auto& patch = static_cast<const Patch&>(*p);
                std::vector<KameraSpielPatch> nebelStuecke;
                if (spielPatchesImNebel(patch, o, nebelStuecke)) { return false; }
                const PatchTesselierung& t = patch.tesselierung();
                std::vector<KameraPunkt> punkte;
                const auto punktAus = [&](unsigned int index) {
                    const NetzPunkt& v = t.vertices[index];
                    return KameraPunkt{v.vertex, v.normal, v.texcoord, 0xFFFFFFFFU};
                };
                for (std::size_t sIdx = 0; sIdx < t.numStrips; ++sIdx) {   // wie kameraSzeneBauen (GL_QUAD_STRIP)
                    const unsigned int* q = t.indices.data() + (sIdx * t.lenStrips);
                    for (std::size_t j = 0; j + 3 < t.lenStrips; j += 2) {
                        const KameraPunkt a = punktAus(q[j]);
                        const KameraPunkt bb = punktAus(q[j + 1]);
                        const KameraPunkt c = punktAus(q[j + 3]);
                        const KameraPunkt d = punktAus(q[j + 2]);
                        punkte.push_back(a);
                        punkte.push_back(bb);
                        punkte.push_back(d);
                        punkte.push_back(d);
                        punkte.push_back(bb);
                        punkte.push_back(c);
                    }
                }
                if (!beitrag(e, b, schluessel(patch.shader()), std::move(punkte))) { return false; }
            }
            if (b != e.bis) { return false; }
            e.stand = stand;
            ++neu;
        }
        // die Entity selbst: ihr Modell (misc_model, model2) wird nicht allein neu gerechnet
        if (i >= plan.eintraege.size()) { return false; }
        KameraPlanEintrag& e = plan.eintraege[i++];
        if (e.primitiv != nullptr || e.entitaet != ent.get() || e.stand != entitaetStand(*ent)) { return false; }
    }
    if (i != plan.eintraege.size()) { return false; }
    ersatz = std::move(neuErsatz);
    plan.gueltig = true;
    return true;
}

}  // namespace bhed::karte
