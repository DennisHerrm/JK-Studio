// bewegung.h - Karten-Editor: was sich in der offenen Karte im Spiel von selbst bewegt (TESTER1811, eigene Funktion, nicht
// in NetRadiant-Custom).
//
// Die Bewegung rechnet derselbe Kern wie die Mission-Vorschau (bhed/mover.h, MoverSim: func_bobbing, func_rotating,
// func_pendulum, func_train ... nach g_mover.cpp von OpenJK bzw. Movie Duels). Hier steht nur die Bruecke von der Karte des
// Editors zu den Daten, die MoverSim sonst aus einer .bsp bekommt:
//   - jede Brush-Entity bekommt ein Modell "*N" mit dem Kasten ihrer Pinsel und Patches im Raum des Modells,
//   - der Ursprung des Modells wie q3map2 ihn setzt (map.cpp ParseBrush / FinishBrush: die Mitte des Pinsels mit
//     surfaceparm origin wird der Schluessel "origin", die Pinsel der Entity ruecken um ihn zurueck - AdjustBrushesForOrigin;
//     ohne solchen Pinsel bleiben die Pinsel in der Welt, der Schluessel "origin" gilt wie geschrieben),
//   - niemand loest etwas aus (kein use, keine Figur im Feld einer Tuer): es bewegt sich, was das Spiel beim Start der Karte
//     von selbst bewegt. Tueren, Knoepfe und Zuege, die erst ein Ausloeser startet, bleiben in Ruhe.
//
// Portiert aus OpenJK / Movie Duels (code/game/g_mover.cpp ueber bhed/mover.h; code/qcommon/q_math.cpp AnglesToAxis) und aus
// q3map2 (NetRadiant-Custom 20260114: tools/quake3/q3map2/map.cpp, Ursprung einer Brush-Entity).
//
//   Copyright (C) 1999-2005 Id Software, Inc.; 2000-2013 Raven Software; 2013-2026 OpenJK contributors.
//   Copyright (C) 2026 BehavEd-Remake contributors.
//   This program is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free Software
//   Foundation; either version 2 of the License, or (at your option) any later
//   version (LICENSE).
#ifndef BHED_KARTE_BEWEGUNG_H
#define BHED_KARTE_BEWEGUNG_H

#include "bhed/karte/mathe.h"
#include "bhed/mover.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace bhed::karte {

class Karte;
class Entitaet;

struct KartenBewegung {
    struct Teil {
        const Entitaet* entitaet = nullptr;
        int modell = 0;                  // "*N" in der Simulation
        Vektor3f ursprung{0, 0, 0};      // der Ursprung des Modells in der Karte des Editors (siehe oben)
        bool bewegt = false;             // bewegt sich ohne Ausloeser
        bool bahn = false;               // ... auf einer vorausgerechneten Bahn (func_train): nur bis endeMs bekannt
    };
    std::vector<Teil> teile;             // die Brush-Entities, die die Simulation als Mover kennt
    MoverSim sim;
    double endeMs = 0.0;                 // bis hierhin sind die Bahnen gerechnet
    std::size_t bewegte = 0;             // wie viele Teile sich von selbst bewegen
    [[nodiscard]] bool bahnen() const;   // gibt es vorausgerechnete Bahnen (dann vor endeMs neu bauen)?
    // Die Lage des Teils zur Zeit ms (level.time ab 0) als Matrix, die seine Pinsel aus der Lage im Editor an den Ort im
    // Spiel bringt: T(currentOrigin) * R(currentAngles) * T(-Ursprung), R wie AnglesToAxis (q_math.cpp).
    [[nodiscard]] Matrix4 lage(const Teil& t, double ms) const;
};

// Kennt die Karte ueberhaupt etwas, das sich von selbst bewegen kann (eine der Klassen, die das Spiel beim Start bewegt)?
// Billig - ohne Simulation; false: kartenBewegungBauen braucht nicht zu laufen.
[[nodiscard]] bool kartenBewegungMoeglich(const Karte& k);

// Die Simulation fuer die Karte bauen. ursprungsShader: traegt der Shader surfaceparm origin (C_ORIGIN)?
void kartenBewegungBauen(const Karte& k, const std::function<bool(const std::string&)>& ursprungsShader, double endeMs, KartenBewegung& aus);

// AnglesToAxis (q_math.cpp) als Matrix: die Spalten sind forward, left, up.
[[nodiscard]] Matrix4 winkelMatrix(const float winkel[3]);

}  // namespace bhed::karte

#endif
