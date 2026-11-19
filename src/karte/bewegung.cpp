// bewegung.cpp - Karten-Editor: was sich in der offenen Karte im Spiel von selbst bewegt (siehe bhed/karte/bewegung.h).
// Portiert aus OpenJK / Movie Duels (code/game/g_mover.cpp ueber bhed/mover.h; code/qcommon/q_math.cpp AnglesToAxis) und aus
// q3map2 (NetRadiant-Custom 20260114: tools/quake3/q3map2/map.cpp, Ursprung einer Brush-Entity).
//
//   Copyright (C) 1999-2005 Id Software, Inc.; 2000-2013 Raven Software; 2013-2026 OpenJK contributors.
//   Copyright (C) 2026 BehavEd-Remake contributors.
//   This program is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free Software
//   Foundation; either version 2 of the License, or (at your option) any later
//   version (LICENSE).
#include "bhed/karte/bewegung.h"

#include "bhed/bsp.h"
#include "bhed/bspgeo.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/patch.h"
#include "bhed/karte/pinsel.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace bhed::karte {

namespace {

std::string kleinText(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

// Die Klassen, die das Spiel beim Start der Karte ohne Ausloeser bewegen kann (g_mover.cpp OpenJK, Movie Duels gleich):
// SP_func_bobbing (TR_SINE ohne START_OFF), SP_func_rotating (START_ON), SP_func_pendulum (immer), SP_func_train
// (Think_SetupTrainTargets: ohne targetname oder mit START_ON faehrt er los).
bool selbstBewegteKlasse(const std::string& klasse) {
    return klasse == "func_bobbing" || klasse == "func_rotating" || klasse == "func_pendulum" || klasse == "func_train";
}

bool verschieden(const float a[3], const float b[3]) {
    return std::fabs(a[0] - b[0]) > 1e-4F || std::fabs(a[1] - b[1]) > 1e-4F || std::fabs(a[2] - b[2]) > 1e-4F;
}

bool nichtNull(const float a[3]) { return std::fabs(a[0]) > 1e-6F || std::fabs(a[1]) > 1e-6F || std::fabs(a[2]) > 1e-6F; }

}  // namespace

Matrix4 winkelMatrix(const float winkel[3]) {
    // AngleVectors (q_math.cpp): PITCH 0, YAW 1, ROLL 2
    const double kGrad = 3.14159265358979323846 / 180.0;
    const double sy = std::sin(winkel[1] * kGrad);
    const double cy = std::cos(winkel[1] * kGrad);
    const double sp = std::sin(winkel[0] * kGrad);
    const double cp = std::cos(winkel[0] * kGrad);
    const double sr = std::sin(winkel[2] * kGrad);
    const double cr = std::cos(winkel[2] * kGrad);
    const double vorn[3] = {cp * cy, cp * sy, -sp};
    const double rechts[3] = {-sr * sp * cy + cr * sy, -sr * sp * sy - cr * cy, -sr * cp};
    const double hoch[3] = {cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp};
    // AnglesToAxis: axis[0] = forward, axis[1] = -right, axis[2] = up
    return Matrix4(static_cast<float>(vorn[0]), static_cast<float>(vorn[1]), static_cast<float>(vorn[2]), 0, static_cast<float>(-rechts[0]),
                   static_cast<float>(-rechts[1]), static_cast<float>(-rechts[2]), 0, static_cast<float>(hoch[0]), static_cast<float>(hoch[1]),
                   static_cast<float>(hoch[2]), 0, 0, 0, 0, 1);
}

bool KartenBewegung::bahnen() const {
    return std::any_of(teile.begin(), teile.end(), [](const Teil& t) { return t.bewegt && t.bahn; });
}

Matrix4 KartenBewegung::lage(const Teil& t, double ms) const {
    const MoverSim::Stand st = sim.at(t.modell, ms);
    if (!st.bekannt) { return kEinheitsMatrix; }
    Matrix4 m = verschiebungsMatrix(Vektor3f(st.origin[0], st.origin[1], st.origin[2]));
    multipliziere(m, winkelMatrix(st.angles));
    multipliziere(m, verschiebungsMatrix(Vektor3f(-t.ursprung[0], -t.ursprung[1], -t.ursprung[2])));
    return m;
}

bool kartenBewegungMoeglich(const Karte& k) {
    for (const auto& e : k.entitaeten()) {
        if (selbstBewegteKlasse(kleinText(e->klassenname())) && !e->kinder().empty()) { return true; }
    }
    return false;
}

void kartenBewegungBauen(const Karte& k, const std::function<bool(const std::string&)>& ursprungsShader, double endeMs, KartenBewegung& aus) {
    aus.teile.clear();
    aus.bewegte = 0;
    aus.endeMs = endeMs;
    MapData map;
    BspGeometry geo;
    geo.models.emplace_back();   // *0: die Welt
    // worldspawn zuerst (wie im Entity-Lump), dann die Entities in der Reihenfolge der Karte
    std::vector<const Entitaet*> folge;
    for (const auto& e : k.entitaeten()) {
        if (e->klassenname() == "worldspawn") {
            folge.insert(folge.begin(), e.get());
        } else {
            folge.push_back(e.get());
        }
    }
    std::vector<KartenBewegung::Teil> kandidaten;
    for (const Entitaet* e : folge) {
        MapEntity m;
        m.classname = e->wert("classname");
        m.targetname = e->wert("targetname");
        m.origin = e->wert("origin");
        m.keys = e->schluessel();
        const std::string klasse = kleinText(m.classname);
        // q3map2 legt func_group in die Welt (map.cpp: "group entities are just for editor convenience"); ein misc_model
        // traegt keine Pinsel
        const bool brushEntity = klasse != "worldspawn" && klasse != "func_group" && !e->kinder().empty();
        if (brushEntity) {
            bool erst = true;
            Vektor3f mn(0, 0, 0);
            Vektor3f mx(0, 0, 0);
            bool hatUrsprungsPinsel = false;
            Vektor3f ursprungsPinsel(0, 0, 0);
            for (const auto& p : e->kinder()) {
                Kasten g(Vektor3f(0, 0, 0), Vektor3f(0, 0, 0));
                if (p->art() == Primitiv::Art::Pinsel) {
                    const auto& pinsel = static_cast<const Pinsel&>(*p);
                    g = pinsel.grenzen(k.kontext);
                    bool istUrsprung = false;
                    if (ursprungsShader) {
                        for (const auto& fl : pinsel.flaechen()) { istUrsprung = istUrsprung || ursprungsShader(fl->shader()); }
                    }
                    if (istUrsprung) {   // FinishBrush: der Pinsel selbst bleibt nicht in der Karte
                        hatUrsprungsPinsel = true;
                        ursprungsPinsel = g.origin;
                        continue;
                    }
                } else {
                    g = static_cast<const Patch&>(*p).grenzen();
                }
                const Vektor3f a = g.origin - g.extents;
                const Vektor3f z = g.origin + g.extents;
                for (int i = 0; i < 3; ++i) {
                    mn[i] = erst ? a[i] : std::min(mn[i], a[i]);
                    mx[i] = erst ? z[i] : std::max(mx[i], z[i]);
                }
                erst = false;
            }
            KartenBewegung::Teil t;
            t.entitaet = e;
            t.modell = static_cast<int>(geo.models.size());
            Vektor3f versatz(0, 0, 0);   // um so viel ruecken die Pinsel ins Modell zurueck (AdjustBrushesForOrigin)
            if (hatUrsprungsPinsel) {
                versatz = ursprungsPinsel;
                t.ursprung = ursprungsPinsel;
                char z[96];
                std::snprintf(z, sizeof(z), "%g %g %g", static_cast<double>(ursprungsPinsel[0]), static_cast<double>(ursprungsPinsel[1]),
                              static_cast<double>(ursprungsPinsel[2]));
                m.origin = z;
                bool gesetzt = false;
                for (auto& [s, w] : m.keys) {
                    if (kleinText(s) == "origin") {
                        w = z;
                        gesetzt = true;
                    }
                }
                if (!gesetzt) { m.keys.emplace_back("origin", z); }
            } else if (!m.origin.empty()) {
                // ohne Ursprungs-Pinsel: die Pinsel stehen in der Welt, das Spiel legt den Schluessel origin obendrauf - die
                // Lage im Editor entspricht currentOrigin = (0 0 0)
                t.ursprung = Vektor3f(0, 0, 0);
            }
            BspGeometry::SubModel sm;
            for (int i = 0; i < 3; ++i) {
                sm.mins[i] = erst ? 0.0F : mn[i] - versatz[i];
                sm.maxs[i] = erst ? 0.0F : mx[i] - versatz[i];
            }
            geo.models.push_back(sm);
            const std::string modellText = "*" + std::to_string(t.modell);
            bool gesetzt = false;
            for (auto& [s, w] : m.keys) {
                if (kleinText(s) == "model") {
                    w = modellText;
                    gesetzt = true;
                }
            }
            if (!gesetzt) { m.keys.emplace_back("model", modellText); }
            kandidaten.push_back(t);
        }
        map.entities.push_back(std::move(m));
    }
    aus.sim = MoverSim{};
    aus.sim.baue(map, geo, {}, [](double, const float*, const float*) { return false; }, endeMs);
    // Was bewegt sich von selbst? Aus den Bahnen der Simulation (ohne use und ohne Figur).
    for (KartenBewegung::Teil& t : kandidaten) {
        if (!aus.sim.at(t.modell, 0.0).bekannt) { continue; }
        for (const MoverSim::Mover& m : aus.sim.mover()) {
            if (m.modell != t.modell) { continue; }
            for (const MoverSim::Stueck& st : m.bahn) {
                if (st.dauerMs > 0.0 && verschieden(st.von, st.nach)) { t.bahn = true; }
            }
            for (const MoverSim::Stueck& st : m.drehBahn) {
                if (st.dauerMs > 0.0 && verschieden(st.von, st.nach)) { t.bahn = true; }
            }
            const bool dreht = m.drehAnfang && nichtNull(m.drehung);
            const bool wippt = m.bobPeriodeMs > 0.0 && m.bobAnfang && nichtNull(m.bobDelta);
            const bool pendelt = m.pendelPeriodeMs > 0.0 && m.pendelGrad != 0.0F;
            t.bewegt = t.bahn || dreht || wippt || pendelt;
        }
        if (t.bewegt) { ++aus.bewegte; }
        aus.teile.push_back(t);
    }
}

}  // namespace bhed::karte
