// app_karte_xy.cpp - Karten-Editor: die 2D-Ansichten XY / XZ / YZ.
//
// Portiert aus NetRadiant-Custom 20260114: radiant/xywindow.cpp (XYWnd:
// XY_Draw, overlayDraw, XY_MouseDown/Moved/Up, Move_Begin/End, Zoom_Begin,
// wheelEvent, XY_Focus, XY_Centralize, XY_SetViewType, XY_Zoom100, die
// Show-Schalter), radiant/map.cpp (FocusViews, Map_StartPosition),
// plugins/entity (Farben, Kaesten, Pfeile, Namen, Lichter, Verbindungen),
// libs/gtkutil/cursor.h (FreezePointer). Die Rechnung steht in
// bhed/karte/xyansicht.h; hier das Bild (Direct3D 11, karte_gpu.h), die
// Texte (ImGui) und die Maus.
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
#include "karteneditor.h"

#include "app_internal.h"
#include "bhed/karte/kameraszene.h"
#include "bhed/karte/patch.h"
#include "bhed/karte/pinsel.h"
#include "karte_gpu.h"
#include "karte_echtlicht.h"   // TEMPO3: aenderungsLauf
#include "karte_tempo5.h"
#include "karte_tempo6.h"

#include <imgui_internal.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <set>

namespace bhed::gui::karteneditor {

namespace {

using karte::Farbe;
using karte::Kasten;
using karte::Linie;
using karte::Sicht;
using karte::Vektor3f;

// RAD_* (xywindow.cpp:103-110)
constexpr unsigned kShift = 0x01;
constexpr unsigned kAlt = 0x02;
constexpr unsigned kControl = 0x04;
constexpr unsigned kLinks = 0x10;
constexpr unsigned kMitte = 0x20;
constexpr unsigned kRechts = 0x40;

Editor& e() { return editor(); }

// Was eine Ansicht vom Szenenbild behaelt: die Linien je Blickrichtung
// (sichtbare Kanten haengen nur von der Richtung ab), auf der Grafikkarte und
// fuer den ImGui-Weg.
struct Name {
    Vektor3f anker;
    Kasten box;
    std::string text;
    Farbe farbe = 0;
    bool gewaehlt = false;
};
struct Szene {
    // Punkt 12: die Kanten aller Pinsel und Patches in ihrer Farbe haengen nicht
    // an der Auswahl - nur bei einer Aenderung der Karte neu (geo); das
    // Ausgewaehlte liegt in wahl darueber.
    std::size_t geoStand = static_cast<std::size_t>(-1);
    Sicht geoSicht = Sicht::XY;
    std::vector<Linie> geo;
    // TEMPO3 (21.11.): der Plan von geo - je sichtbarer Entity ihr Aenderungsstand (mit Klasse: die Farbe), je sichtbarem Primitiv sein
    // Stand und sein Bereich in geo. Nach einer Aenderung nur die geaenderten Primitive neu (geoTeil), sonst alles.
    struct GeoPlanEintrag {
        const karte::Primitiv* primitiv = nullptr;
        std::uint64_t stand = 0;
        std::uint32_t von = 0;
        std::uint32_t bis = 0;
    };
    bool planGueltig = false;
    std::uint64_t planGlobal = 0;
    std::vector<std::pair<const karte::Entitaet*, std::uint64_t>> planEntitaeten;
    std::vector<GeoPlanEintrag> plan;
    kartegpu::Puffer gpuGeo;
    bool geoGpuAktuell = false;
    std::size_t stand = static_cast<std::size_t>(-1);
    Sicht sicht = Sicht::XY;
    std::vector<Linie> welt;    // Breite 1
    std::vector<Linie> wahl;    // Auswahl: Breite 2 ($XY_OVERLAY)
    std::vector<Name> namen;
    kartegpu::Puffer gpuWelt;
    kartegpu::Puffer gpuWahl;
    bool gpuAktuell = false;
    // TEMPO5: der Grund des Rests (alle sichtbaren Entities, als waere nichts ausgewaehlt) mit dem Bereich jeder Entity, und je Auswahl die
    // Linien der betroffenen Entities (extra), die ihren Bereich beim Zeichnen ersetzen. weltAmStueck: s.welt gilt (viele Betroffene,
    // BHED_TEMPO5_VORHER=z, Zeichnen ohne Grafikkarte).
    struct GrundBereich {
        const karte::Entitaet* ent = nullptr;
        std::uint32_t von = 0;
        std::uint32_t bis = 0;
    };
    struct Extra {
        std::size_t index = 0;   // in grundBereich
        std::vector<Linie> linien;
    };
    std::vector<Linie> grund;
    std::vector<GrundBereich> grundBereich;
    std::size_t grundStand = static_cast<std::size_t>(-1);
    Sicht grundSicht = Sicht::XY;
    std::map<std::string, Vektor3f> ziele;   // targetname -> Mitte (Verbindungen), mit dem Grund
    kartegpu::Puffer gpuGrund;
    bool grundGpuAktuell = false;
    std::vector<Extra> extra;
    bool weltAmStueck = true;
    std::size_t weltAnzahl = 0;   // Linien in s.welt bzw. Grund mit den Ersetzungen
    unsigned geraet = ~0U;   // Geraetestand der Puffer: nach einem Geraeteverlust neu fuellen (Codepruefung seit rc611, R1)
};
std::array<Szene, 3> g_szene;

Farbe farbe3(const Farben::F3& c, float a = 1.0F) { return karte::farbeAus(c[0], c[1], c[2], a); }

}  // namespace

std::string xySzeneMass() {
    std::string t;
    for (std::size_t i = 0; i < g_szene.size(); ++i) {
        const Szene& s = g_szene[i];
        char z[160];
        std::snprintf(z, sizeof(z), "%s2D %zu: Geometrie %zu Linien (%zu MB), Rest %zu, Auswahl %zu, %zu Namen", i == 0 ? "" : "; ", i,
                      s.geo.size(), s.geo.capacity() * sizeof(Linie) / (1024 * 1024), s.weltAnzahl, s.wahl.size(), s.namen.size());
        t += z;
    }
    return t;
}

// Der Stand der Geometrie (ohne Auswahl und Anzeige): Befehle, Rueckgaengig,
// Wiederholen, neue Karte, Verstecken/Zeigen, die Farbe der Pinsel.
std::size_t geometrieStand() {
    const Editor& ed = e();
    std::size_t h = ed.karte.undo.aenderungen() * 1315423911U;
    h ^= ed.karte.undo.undoAnzahl() * 2654435761U + (h << 6) + (h >> 2);
    h ^= ed.karte.undo.redoAnzahl() * 40503U + (h << 6) + (h >> 2);
    h ^= ed.ladeZaehler * 97U + (h << 6) + (h >> 2);
    h ^= ed.sichtStand * 2246822519U + (h << 6) + (h >> 2);
    h ^= static_cast<std::size_t>(farbe3(ed.farben.pinsel)) * 7U + (h << 6) + (h >> 2);
    return h;
}

// Ein Stand der Szene: aendert sich mit jedem Befehl, Rueckgaengig,
// Wiederholen, neuer Karte und neuer Auswahl.
std::size_t szeneStand() {
    const Editor& ed = e();
    std::size_t h = ed.karte.undo.aenderungen() * 1315423911U;
    h ^= ed.karte.undo.undoAnzahl() * 2654435761U + (h << 6) + (h >> 2);
    h ^= ed.karte.undo.redoAnzahl() * 40503U + (h << 6) + (h >> 2);
    h ^= ed.ladeZaehler * 97U + (h << 6) + (h >> 2);
    h ^= ed.karte.auswahl.anzahl() * 31U + (h << 6) + (h >> 2);
    for (const auto& w : ed.karte.auswahl.elemente()) {
        h ^= reinterpret_cast<std::uintptr_t>(w.entitaet.lock().get()) + (h << 6) + (h >> 2);
        h ^= reinterpret_cast<std::uintptr_t>(w.primitiv.lock().get()) + (h << 6) + (h >> 2);
    }
    const Anzeige& a = ed.anzeige;
    h ^= (a.winkel ? 1U : 0U) | (a.verbindungen ? 2U : 0U) | (a.namen ? 4U : 0U) | (ed.ent.zielnamen ? 16U : 0U);
    h ^= ed.karte.undo.aenderungen() * 2654435789U + (h << 6) + (h >> 2);   // jede Aenderung (auch bei vollem Undo-Stapel)
    h ^= static_cast<std::size_t>(farbe3(ed.farben.pinsel)) * 7U + static_cast<std::size_t>(farbe3(ed.farben.auswahl)) * 13U;
    h ^= static_cast<std::size_t>(farbe3(ed.farben.rasterHinten));
    h ^= (a.lichtRadien ? 8U : 0U) + (h << 6) + (h >> 2);
    h ^= ed.sichtStand * 2246822519U + (h << 6) + (h >> 2);   // Verstecken/Zeigen
    h ^= ed.karte.auswahl.flaechen().size() * 3266489917U + (h << 6) + (h >> 2);
    return h;
}

// TEMPO5: der Stand des Grunds im Rest der 2D-Szene - szeneStand ohne die Auswahl
std::size_t xyGrundStand() {
    const Editor& ed = e();
    std::size_t h = ed.karte.undo.aenderungen() * 1315423911U;
    h ^= ed.karte.undo.undoAnzahl() * 2654435761U + (h << 6) + (h >> 2);
    h ^= ed.karte.undo.redoAnzahl() * 40503U + (h << 6) + (h >> 2);
    h ^= ed.ladeZaehler * 97U + (h << 6) + (h >> 2);
    const Anzeige& a = ed.anzeige;
    h ^= (a.winkel ? 1U : 0U) | (a.verbindungen ? 2U : 0U) | (a.namen ? 4U : 0U) | (ed.ent.zielnamen ? 16U : 0U);
    h ^= ed.karte.undo.aenderungen() * 2654435789U + (h << 6) + (h >> 2);   // jede Aenderung (auch bei vollem Undo-Stapel)
    h ^= static_cast<std::size_t>(farbe3(ed.farben.pinsel)) * 7U + static_cast<std::size_t>(farbe3(ed.farben.auswahl)) * 13U;
    h ^= static_cast<std::size_t>(farbe3(ed.farben.rasterHinten));
    h ^= (a.lichtRadien ? 8U : 0U) + (h << 6) + (h >> 2);
    h ^= ed.sichtStand * 2246822519U + (h << 6) + (h >> 2);   // Verstecken/Zeigen
    return h;
}

namespace {

constexpr std::size_t kExtraHoechstens = 64;   // TEMPO5: mehr Betroffene - s.welt am Stueck statt Bereiche

// Die Grenzen der Kinder einer Entitaet (Gruppen: Name in der Mitte).
Kasten kinderGrenzen(const karte::Entitaet& ent, const karte::Kontext& k) {
    Kasten b;
    for (const auto& p : ent.kinder()) {
        if (p->art() == karte::Primitiv::Art::Pinsel) {
            const auto& pinsel = static_cast<const karte::Pinsel&>(*p);
            karte::kastenErweiternSicher(b, pinsel.grenzen(k));
        } else {
            karte::kastenErweiternSicher(b, static_cast<const karte::Patch&>(*p).grenzen());
        }
    }
    return b;
}

Vektor3f ursprungVon(const karte::Entitaet& ent) {
    Vektor3f o(0, 0, 0);
    (void)std::sscanf(ent.wert("origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]);
    return o;
}

// Die Farbe einer Entitaet im Drahtgitter (SetWorldspawnColour, Klassenfarbe).
Farbe entitaetsFarbe(const karte::Entitaet& ent) {
    const Editor& ed = e();
    const karte::EntitaetsKlasse* kl = ent.klasse();
    if (ent.klassenname() == "worldspawn") { return farbe3(ed.farben.pinsel); }
    return kl != nullptr ? karte::farbeAus(kl->farbe[0], kl->farbe[1], kl->farbe[2]) : karte::farbeAus(0, 0.5F, 0);
}

// Die Kanten eines Primitivs in seiner Farbe
void primitivKanten(const karte::Primitiv& p, Sicht sicht, Farbe farbe, std::vector<Linie>& aus) {
    const karte::Kontext& k = e().karte.kontext;
    if (p.art() == karte::Primitiv::Art::Pinsel) {
        karte::pinselKanten(static_cast<const karte::Pinsel&>(p), k, sicht, farbe, aus);
    } else {
        karte::patchGitter(static_cast<const karte::Patch&>(p), farbe, aus);
    }
}

// TEMPO3: was ausser den Primitiven an geo haengt - Sicht und Filter, Laden, die Farbe der Pinsel (worldspawn), die Karte
std::uint64_t geoPlanGlobal(Sicht sicht) {
    const Editor& ed = e();
    std::uint64_t h = 1469598103934665603ULL;
    for (const std::uint64_t w : {static_cast<std::uint64_t>(ed.sichtStand), static_cast<std::uint64_t>(ed.ladeZaehler),
                                  static_cast<std::uint64_t>(farbe3(ed.farben.pinsel)), static_cast<std::uint64_t>(sicht),
                                  static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(&ed.karte))}) {
        h = (h ^ w) * 1099511628211ULL;
    }
    return h;
}

bool g_xyTeilAus = false;   // Selbsttest (BHED_TEMPO_VORHER): immer alles neu wie bis TEMPO3

// TEMPO3: nur die geaenderten Primitive neu - dieselben sichtbaren Entities (unveraendert) und Primitive in derselben Folge, sonst false
bool geoTeil(Szene& s, Sicht sicht) {
    Editor& ed = e();
    if (!s.planGueltig || g_xyTeilAus || sicht != s.geoSicht || s.planGlobal != geoPlanGlobal(sicht)) { return false; }
    s.planGueltig = false;   // erst am Ende wieder
    const AenderungsLauf& lauf = aenderungsLauf();
    std::vector<std::uint32_t> neu;
    std::vector<std::uint64_t> neuStand;
    std::vector<Farbe> neuFarbe;
    std::size_t ei = 0;
    std::size_t pi = 0;
    std::size_t se = 0;
    std::size_t sp = 0;
    for (const auto& ent : ed.karte.entitaeten()) {
        if (!ent->sichtbar()) {
            pi += ent->kinder().size();
            ++ei;
            continue;
        }
        if (se >= s.planEntitaeten.size() || s.planEntitaeten[se].first != ent.get() || s.planEntitaeten[se].second != lauf.entStandVon(ei, *ent)) {
            return false;
        }
        ++se;
        ++ei;
        bool farbeDa = false;
        Farbe farbe = 0;
        for (const auto& p : ent->kinder()) {
            if (p->sichtbar()) {
                if (sp >= s.plan.size() || s.plan[sp].primitiv != p.get()) { return false; }
                const std::uint64_t st = lauf.standVon(pi, *p);
                if (st != s.plan[sp].stand) {
                    if (!farbeDa) {
                        farbe = entitaetsFarbe(*ent);
                        farbeDa = true;
                    }
                    neu.push_back(static_cast<std::uint32_t>(sp));
                    neuStand.push_back(st);
                    neuFarbe.push_back(farbe);
                }
                ++sp;
            }
            ++pi;
        }
    }
    if (se != s.planEntitaeten.size() || sp != s.plan.size()) { return false; }
    // die Kanten der geaenderten; gleich viele wie vorher: an ihre Stelle, sonst geo neu in Folge
    std::vector<std::vector<Linie>> kanten(neu.size());
    bool gleichViele = true;
    for (std::size_t k = 0; k < neu.size(); ++k) {
        const Szene::GeoPlanEintrag& pe = s.plan[neu[k]];
        primitivKanten(*pe.primitiv, sicht, neuFarbe[k], kanten[k]);
        gleichViele = gleichViele && kanten[k].size() == pe.bis - pe.von;
    }
    if (gleichViele) {
        for (std::size_t k = 0; k < neu.size(); ++k) { std::copy(kanten[k].begin(), kanten[k].end(), s.geo.begin() + s.plan[neu[k]].von); }
    } else {
        std::vector<Linie> geo;
        geo.reserve(s.geo.size());
        std::size_t k = 0;
        for (std::size_t i = 0; i < s.plan.size(); ++i) {
            Szene::GeoPlanEintrag& pe = s.plan[i];
            const auto von = static_cast<std::uint32_t>(geo.size());
            if (k < neu.size() && neu[k] == i) {
                geo.insert(geo.end(), kanten[k].begin(), kanten[k].end());
                ++k;
            } else {
                geo.insert(geo.end(), s.geo.begin() + pe.von, s.geo.begin() + pe.bis);
            }
            pe.von = von;
            pe.bis = static_cast<std::uint32_t>(geo.size());
        }
        s.geo = std::move(geo);
    }
    for (std::size_t k = 0; k < neu.size(); ++k) { s.plan[neu[k]].stand = neuStand[k]; }
    // Probe (BHED_TEMPO_PROBE=1): alles neu und verglichen - die Linien Byte fuer Byte und der Plan
    static const bool probe = [] {
        const char* v = std::getenv("BHED_TEMPO_PROBE");
        return v != nullptr && v[0] == '1';
    }();
    if (probe) {
        std::vector<Linie> voll;
        std::vector<Szene::GeoPlanEintrag> plan;
        std::size_t qi = 0;
        for (const auto& ent : ed.karte.entitaeten()) {
            if (!ent->sichtbar()) {
                qi += ent->kinder().size();
                continue;
            }
            const Farbe farbe = entitaetsFarbe(*ent);
            for (const auto& p : ent->kinder()) {
                if (p->sichtbar()) {
                    Szene::GeoPlanEintrag pe;
                    pe.primitiv = p.get();
                    pe.stand = lauf.standVon(qi, *p);
                    pe.von = static_cast<std::uint32_t>(voll.size());
                    primitivKanten(*p, sicht, farbe, voll);
                    pe.bis = static_cast<std::uint32_t>(voll.size());
                    plan.push_back(pe);
                }
                ++qi;
            }
        }
        bool gleich = voll.size() == s.geo.size() && (voll.empty() || std::memcmp(voll.data(), s.geo.data(), voll.size() * sizeof(Linie)) == 0) &&
                      plan.size() == s.plan.size();
        for (std::size_t i = 0; gleich && i < plan.size(); ++i) {
            gleich = plan[i].primitiv == s.plan[i].primitiv && plan[i].stand == s.plan[i].stand && plan[i].von == s.plan[i].von && plan[i].bis == s.plan[i].bis;
        }
        ++ed.tempo.xyProbeVergleiche;
        if (!gleich) { ++ed.tempo.xyProbeAbweichungen; }
        diag::detail("TEMPO Probe 2D-Kanten: Vergleich " + std::to_string(ed.tempo.xyProbeVergleiche) + ", " + std::to_string(neu.size()) + " Primitive neu, " +
                     std::to_string(s.geo.size()) + " Linien, " + (gleich ? std::string("gleich") : std::string("ABWEICHUNG")) + " (bisher " +
                     std::to_string(ed.tempo.xyProbeAbweichungen) + " Abweichungen)");
        if (!gleich) { return false; }   // dann alles neu
    }
    ++ed.tempo.xyTeilNeubauten;
    ed.tempo.xyTeilPrimitive += neu.size();
    s.geoGpuAktuell = false;
    s.planGueltig = true;
    return true;
}

// Die Kanten aller sichtbaren Pinsel und Patches in ihrer Farbe (der Teil der
// Szene, der nicht an der Auswahl haengt). TEMPO3: dabei der Plan; nach einer Aenderung nur das Geaenderte (geoTeil)
void geoBauen(Szene& s, Sicht sicht) {
    Editor& ed = e();
    if (geoTeil(s, sicht)) { return; }
    s.geo.clear();
    s.geoSicht = sicht;
    s.plan.clear();
    s.planEntitaeten.clear();
    const AenderungsLauf& lauf = aenderungsLauf();
    std::size_t ei = 0;
    std::size_t pi = 0;
    for (const auto& ent : ed.karte.entitaeten()) {
        if (!ent->sichtbar()) {
            pi += ent->kinder().size();
            ++ei;
            continue;
        }
        s.planEntitaeten.emplace_back(ent.get(), lauf.entStandVon(ei, *ent));
        ++ei;
        const Farbe farbe = entitaetsFarbe(*ent);
        for (const auto& p : ent->kinder()) {
            if (p->sichtbar()) {
                Szene::GeoPlanEintrag pe;
                pe.primitiv = p.get();
                pe.stand = lauf.standVon(pi, *p);
                pe.von = static_cast<std::uint32_t>(s.geo.size());
                primitivKanten(*p, sicht, farbe, s.geo);
                pe.bis = static_cast<std::uint32_t>(s.geo.size());
                s.plan.push_back(pe);
                ++ed.tempo.xyVollPrimitive;
            }
            ++pi;
        }
    }
    s.planGlobal = geoPlanGlobal(sicht);
    s.planGueltig = true;
    s.geoGpuAktuell = false;
}

// TEMPO5: s.welt aus dem Grund und den Ersetzungen (dieselben Linien in derselben Folge wie das Zeichnen in Bereichen)
void weltZusammensetzen(Szene& s) {
    s.welt.clear();
    s.welt.reserve(s.weltAnzahl);
    std::size_t ab = 0;
    for (const Szene::Extra& x : s.extra) {
        const Szene::GrundBereich& b = s.grundBereich[x.index];
        s.welt.insert(s.welt.end(), s.grund.begin() + static_cast<std::ptrdiff_t>(ab), s.grund.begin() + b.von);
        s.welt.insert(s.welt.end(), x.linien.begin(), x.linien.end());
        ab = b.bis;
    }
    s.welt.insert(s.welt.end(), s.grund.begin() + static_cast<std::ptrdiff_t>(ab), s.grund.end());
    s.weltAmStueck = true;
}

// TEMPO5: die Linien der Breite 1 zeichnen - am Stueck (s.welt) oder der Grund in Bereichen mit den Ersetzungen dazwischen
void weltZeichnen(const Szene& s, const float* mvp) {
    if (s.weltAmStueck) {
        kartegpu::zeichnen(s.gpuWelt, mvp, 1.0F);
        return;
    }
    std::size_t ab = 0;
    for (const Szene::Extra& x : s.extra) {
        const Szene::GrundBereich& b = s.grundBereich[x.index];
        if (b.von > ab) { kartegpu::zeichnenBereich(s.gpuGrund, ab, b.von - ab, mvp, 1.0F); }
        kartegpu::zeichnen(x.linien, mvp, 1.0F);
        ab = b.bis;
    }
    if (s.grund.size() > ab) { kartegpu::zeichnenBereich(s.gpuGrund, ab, s.grund.size() - ab, mvp, 1.0F); }
}

// TEMPO5: die Drahtgitter der Kartenmodelle je Entity gemerkt (die Ecken je Dreieck in der Welt), solange Modell, sichtbare Flaechen
// und Matrix dieselben sind - bis TEMPO5 rechnete jeder Neubau des Rests jede Ecke jedes Modells neu (Testerkarte mit Ersatzmodellen:
// 294 000 Dreiecke je Neubau und Ansicht).
// TEMPO6 (B23, PRUEF6): das Modell am weak_ptr erkannt - am rohen Zeiger haette ein nach RefreshReferences / modellVergessen neu geladenes
// Modell an derselben Adresse das alte Drahtgitter behalten (BHED_TEMPO6_VORHER=p: wie bisher am Zeiger).
struct ModellLinien {
    std::weak_ptr<const karte::Modell> modell;
    const karte::Modell* roh = nullptr;
    std::vector<bool> flaechen;   // sichtbare Flaechen (Shader nicht leer)
    std::array<float, 16> matrix{};
    std::vector<Vektor3f> ecken;  // je Dreieck p0, p1, p2
    bool gesehen = false;
};
std::map<const karte::Entitaet*, ModellLinien> g_modellLinien;

// Die Linien und der Name einer Entity im Rest der Szene (ein Schritt von szeneBauen, Scene_Render mit dem XYRenderer). mitAuswahl = false:
// als waere nichts ausgewaehlt (der Grund); linien = false: nur der Name (die Linien liegen im Grund). welt: Breite 1, wahl: Auswahl.
struct RestZiel {
    std::vector<Linie>* welt = nullptr;
    std::vector<Linie>* wahl = nullptr;
    std::vector<Name>* namen = nullptr;
};
void entitaetRest(const karte::Entitaet& ent, Sicht sicht, bool mitAuswahl, bool linien, const RestZiel& z, const std::map<std::string, Vektor3f>& ziele) {
    Editor& ed = e();
    const karte::Kontext& k = ed.karte.kontext;
    const Farbe auswahl = farbe3(ed.farben.auswahl);
    // XY_Draw: setLightColorize( vector3_min_component( color_gridback ) < .9f )
    const auto& hg = ed.farben.rasterHinten;
    const bool lichtFarbe = std::min({hg[0], hg[1], hg[2]}) < .9F;
    const auto mitte = [&](const karte::Entitaet& x) {
        const karte::EntitaetsKlasse* kx = x.klasse();
        if (kx != nullptr && kx->fixedsize) { return ursprungVon(x) + (kx->mins + kx->maxs) * 0.5F; }
        return kinderGrenzen(x, k).origin;
    };
    std::vector<Linie> leer;
    std::vector<Linie>& welt = z.welt != nullptr ? *z.welt : leer;
    std::vector<Linie>& wahlZiel = z.wahl != nullptr ? *z.wahl : leer;
    const karte::EntitaetsKlasse* kl = ent.klasse();
    const bool weltEnt = ent.klassenname() == "worldspawn";
    // SetWorldspawnColour: worldspawn in color_brushes
    Farbe farbe = weltEnt ? farbe3(ed.farben.pinsel)
                          : (kl != nullptr ? karte::farbeAus(kl->farbe[0], kl->farbe[1], kl->farbe[2]) : karte::farbeAus(0, 0.5F, 0));
    const bool entGewaehlt = mitAuswahl && ed.karte.auswahl.gewaehlt(&ent);
    if (linien && mitAuswahl) {
        for (const auto& p : ent.kinder()) {
            if (!p->sichtbar()) { continue; }
            const bool gew = entGewaehlt || ed.karte.auswahl.gewaehlt(&ent, p.get());
            if (!gew) { continue; }   // in geo (geoBauen)
            if (p->art() == karte::Primitiv::Art::Pinsel) {
                karte::pinselKanten(static_cast<const karte::Pinsel&>(*p), k, sicht, auswahl, wahlZiel);
            } else {
                karte::patchGitter(static_cast<const karte::Patch&>(*p), auswahl, wahlZiel);
            }
        }
    }
    std::vector<Linie>& ziel = entGewaehlt ? wahlZiel : welt;
    const Farbe f = entGewaehlt ? auswahl : farbe;
    const bool punkt = kl != nullptr && kl->fixedsize;
    const bool licht = ent.klassenname() == "light" || ent.klassenname() == "lightJunior";
    Kasten box;
    if (!ent.istBehaelter() && k.modelle != nullptr && kl != nullptr && kl->miscmodelIs) {
        // MiscModel: das Modell als Drahtgitter (die Dreiecke), der Name am
        // Ursprung mit aabb_fits_view( AABB( 0, 32 ) ) (miscmodel.cpp:293-303)
        if (linien) {
            const karte::ModellAnsicht a = k.modelle->ansicht(ent);
            const karte::Matrix4 m = karte::miscModellMatrix(ent);
            if (a.modell) {
                ModellLinien& ml = g_modellLinien[&ent];
                ml.gesehen = true;
                std::vector<bool> sichtbar(a.modell->flaechen.size());
                for (std::size_t fi = 0; fi < sichtbar.size(); ++fi) { sichtbar[fi] = !(fi < a.shader.size() && a.shader[fi].empty()); }
                std::array<float, 16> mf{};
                for (std::size_t i = 0; i < 16; ++i) { mf[i] = m[i]; }
                const bool anderesModell = tempo6::vorher('p') ? ml.roh != a.modell.get() : ml.modell.lock() != a.modell;
                if (tempo5::vorher('z') || anderesModell || ml.flaechen != sichtbar || ml.matrix != mf) {
                    ml.modell = a.modell;
                    ml.roh = a.modell.get();
                    ml.flaechen = sichtbar;
                    ml.matrix = mf;
                    ml.ecken.clear();
                    for (std::size_t fi = 0; fi < a.modell->flaechen.size(); ++fi) {
                        if (!sichtbar[fi]) { continue; }
                        const karte::ModellFlaeche& fl = a.modell->flaechen[fi];
                        for (std::size_t i = 0; i + 2 < fl.indizes.size(); i += 3) {
                            ml.ecken.push_back(karte::transformierterPunkt(m, fl.punkte[fl.indizes[i]].ort));
                            ml.ecken.push_back(karte::transformierterPunkt(m, fl.punkte[fl.indizes[i + 1]].ort));
                            ml.ecken.push_back(karte::transformierterPunkt(m, fl.punkte[fl.indizes[i + 2]].ort));
                            ++tempo5::zahlen().xyModellDreieckeGerechnet;
                        }
                    }
                } else {
                    tempo5::zahlen().xyModellDreieckeGemerkt += ml.ecken.size() / 3;
                }
                ziel.reserve(ziel.size() + ml.ecken.size());
                for (std::size_t i = 0; i + 2 < ml.ecken.size(); i += 3) {
                    ziel.push_back(Linie{ml.ecken[i], ml.ecken[i + 1], f});
                    ziel.push_back(Linie{ml.ecken[i + 1], ml.ecken[i + 2], f});
                    ziel.push_back(Linie{ml.ecken[i + 2], ml.ecken[i], f});
                }
            }
        }
        if (z.namen != nullptr) {
            const Vektor3f o = ursprungVon(ent);
            const std::string tn = ed.ent.zielnamen ? ent.wert("targetname") : std::string();
            z.namen->push_back({o, Kasten(o, Vektor3f(32, 32, 32)), tn.empty() ? ent.klassenname() : tn, farbe, entGewaehlt});
        }
    } else if (punkt) {
        const Vektor3f o = ursprungVon(ent);
        box = karte::kastenAusMinMax(o + kl->mins, o + kl->maxs);
        if (linien && licht) {
            // renderSolid: g_lightColorize ? Lichtfarbe : Klassenfarbe
            Farbe lf = farbe;
            if (lichtFarbe) {
                karte::Vektor3f c(1, 1, 1);
                if (std::sscanf(ent.wert("_color").c_str(), "%f %f %f", &c[0], &c[1], &c[2]) == 3) {
                    const float m = std::max({c[0], c[1], c[2]});
                    c = m == 0 ? Vektor3f(1, 1, 1) : c * (1.0F / m);
                } else {
                    c = Vektor3f(1, 1, 1);
                }
                lf = karte::farbeAus(c[0], c[1], c[2]);
            }
            karte::lichtOktaeder(box, entGewaehlt ? auswahl : lf, ziel);
            // Light::renderSolid, ausgewaehlt und g_lightRadii ohne "target":
            // zwei Radien als Drahtkugeln (renderWireframe, Highlight
            // ePrimitive aus - in der Farbe des Lichts).
            if (entGewaehlt && ed.anzeige.lichtRadien && !ent.hat("target")) {
                const karte::LichtRadien r = karte::lichtRadien(ent.wert("_light"), ent.wert("light"), ent.wert("scale"), ent.wert("fade"),
                                                                ent.wert("spawnflags"));
                for (const float radius : r.gezeichnet()) { karte::kugelDraht(box.origin, radius, lf, welt); }
            }
        } else if (linien) {
            karte::kastenDraht(box, f, ziel);
            if (ed.anzeige.winkel) {
                const Vektor3f w = karte::entitaetsWinkel(ent.wert("angle"), ent.wert("angles"), ent.hat("angles"), false);
                karte::pfeil(box.origin, w, f, ziel);
            }
        }
        if (!weltEnt && z.namen != nullptr) {
            // NamedEntity::name(): der Wert von KeyIsName::m_nameKey - "classname",
            // mit "Entity Names = Targetnames" "targetname" (leer: der Klassenname)
            const std::string tn = ed.ent.zielnamen ? ent.wert("targetname") : std::string();
            z.namen->push_back({o, box, tn.empty() ? ent.klassenname() : tn, farbe, entGewaehlt});
        }
    } else if (!weltEnt) {
        box = kinderGrenzen(ent, k);
        // Name in der Mitte der Kinder, sonst am Ursprung (group.cpp:198-201)
        const Vektor3f nameMitte = karte::kastenGueltig(box) ? box.origin : ursprungVon(ent);
        if (z.namen != nullptr) {
            const std::string tn = ed.ent.zielnamen ? ent.wert("targetname") : std::string();
            z.namen->push_back({nameMitte, box, tn.empty() ? ent.klassenname() : tn, farbe, entGewaehlt});
        }
        // Pfeil der Gruppe (group.cpp:204-214: m_anglesDraw), ausgewaehlt
        // oder mit ausgewaehltem Kind hervorgehoben.
        const bool winkelZeigen = (kl != nullptr && kl->hasAngles) || ent.hat("angle") || ent.hat("angles");
        if (linien && winkelZeigen && ed.anzeige.winkel) {
            bool kindGewaehlt = false;
            for (const auto& p : ent.kinder()) { kindGewaehlt = kindGewaehlt || (mitAuswahl && ed.karte.auswahl.gewaehlt(&ent, p.get())); }
            const Vektor3f w = karte::entitaetsWinkel(ent.wert("angle"), ent.wert("angles"), ent.hat("angles"), true);
            const bool hell = entGewaehlt || kindGewaehlt;
            karte::pfeil(nameMitte, w, hell ? auswahl : farbe, hell ? wahlZiel : welt);
        }
    }
    // Verbindungen (targetable.h): Linie zur Mitte jedes Ziels, in der
    // Klassenfarbe der Quelle.
    if (linien && ed.anzeige.verbindungen) {
        for (const auto& [schl, wert] : ent.schluessel()) {
            if (schl.rfind("target", 0) != 0 || schl == "targetname") { continue; }
            const std::string rest = schl.substr(6);
            if (!rest.empty() && rest.find_first_not_of("0123456789") != std::string::npos) { continue; }
            const auto it = ziele.find(wert);
            if (it != ziele.end()) { karte::verbindung(mitte(ent), it->second, farbe, welt); }
        }
    }
}

// Ziele der Verbindungen: targetname -> Mitte
std::map<std::string, Vektor3f> verbindungsZiele() {
    const Editor& ed = e();
    const karte::Kontext& k = ed.karte.kontext;
    std::map<std::string, Vektor3f> ziele;
    for (const auto& ent : ed.karte.entitaeten()) {
        const std::string tn = ent->wert("targetname");
        if (tn.empty()) { continue; }
        const karte::EntitaetsKlasse* kl = ent->klasse();
        ziele.emplace(tn, kl != nullptr && kl->fixedsize ? ursprungVon(*ent) + (kl->mins + kl->maxs) * 0.5F : kinderGrenzen(*ent, k).origin);
    }
    return ziele;
}

// Scene_Render mit dem XYRenderer (xywindow.cpp:1647-1704): Drahtgitter in
// der Klassenfarbe, Ausgewaehltes (auch Kinder ausgewaehlter Entities) in der
// Auswahlfarbe und Breite 2 - hier der Rest ohne die Geometrie (geoBauen):
// ausgewaehlte Pinsel und Patches, Punktentitaeten, Gruppen, Namen, Verbindungen.
// TEMPO5: der Rest in zwei Teilen - der Grund (alle Entities, als waere nichts ausgewaehlt; neu nur, wenn sich ausser der Auswahl etwas
// aendert, szeneStand ohne Auswahl) mit dem Bereich jeder Entity, und je Auswahl nur die betroffenen Entities (selbst oder ein Kind
// ausgewaehlt): ihre Linien der Breite 1 (s.extra) ersetzen beim Zeichnen ihren Bereich im Grund - dieselben Linien in derselben Folge
// wie bis TEMPO5 in s.welt, ohne alle Modelle neu zu rechnen und hochzuladen (BHED_TEMPO5_VORHER=z: alles je Auswahl neu, s.welt).
void szeneBauen(Szene& s, Sicht sicht, std::size_t grundStand) {
    Editor& ed = e();
    s.welt.clear();
    s.wahl.clear();
    s.namen.clear();
    s.extra.clear();
    s.weltAmStueck = false;
    s.sicht = sicht;
    const bool vorher = tempo5::vorher('z');
    if (vorher || s.grundStand != grundStand || s.grundSicht != sicht) {
        s.ziele = verbindungsZiele();
        s.grund.clear();
        s.grundBereich.clear();
        for (auto& [p, ml] : g_modellLinien) {
            (void)p;
            ml.gesehen = false;
        }
        if (!vorher) {
            for (const auto& ent : ed.karte.entitaeten()) {
                if (!ent->sichtbar()) { continue; }   // Node::visible: nicht sichtbar (auch die Kinder)
                const auto von = static_cast<std::uint32_t>(s.grund.size());
                entitaetRest(*ent, sicht, false, true, RestZiel{&s.grund, nullptr, nullptr}, s.ziele);
                s.grundBereich.push_back({ent.get(), von, static_cast<std::uint32_t>(s.grund.size())});
            }
            ++tempo5::zahlen().xyGrundNeu;
        }
        // Gemerkte Modelle, die es nicht mehr gibt, vergessen (im Grund nicht mehr gesehen)
        if (!vorher) {
            for (auto it = g_modellLinien.begin(); it != g_modellLinien.end();) { it = it->second.gesehen ? std::next(it) : g_modellLinien.erase(it); }
        }
        s.grundStand = vorher ? static_cast<std::size_t>(-1) : grundStand;
        s.grundSicht = sicht;
        s.grundGpuAktuell = false;
    }
    if (vorher) {
        for (const auto& ent : ed.karte.entitaeten()) {
            if (!ent->sichtbar()) { continue; }
            entitaetRest(*ent, sicht, true, true, RestZiel{&s.welt, &s.wahl, &s.namen}, s.ziele);
        }
        s.weltAnzahl = s.welt.size();
        s.weltAmStueck = true;
        s.gpuAktuell = false;
        return;
    }
    // Die betroffenen Entities: selbst ausgewaehlt oder ein Kind ausgewaehlt
    std::set<const karte::Entitaet*> betroffen;
    for (const auto& w : ed.karte.auswahl.elemente()) {
        if (const auto ent = w.entitaet.lock()) { betroffen.insert(ent.get()); }
    }
    std::size_t bi = 0;
    s.weltAnzahl = s.grund.size();
    for (const auto& ent : ed.karte.entitaeten()) {
        if (!ent->sichtbar()) { continue; }
        const std::size_t index = bi++;
        if (betroffen.count(ent.get()) == 0U) {
            entitaetRest(*ent, sicht, true, false, RestZiel{nullptr, nullptr, &s.namen}, s.ziele);
            continue;
        }
        Szene::Extra x;
        x.index = index;
        entitaetRest(*ent, sicht, true, true, RestZiel{&x.linien, &s.wahl, &s.namen}, s.ziele);
        if (index < s.grundBereich.size()) { s.weltAnzahl = s.weltAnzahl - (s.grundBereich[index].bis - s.grundBereich[index].von) + x.linien.size(); }
        s.extra.push_back(std::move(x));
    }
    ++tempo5::zahlen().xyAuswahlGaenge;
    // Viele Betroffene: s.welt am Stueck (ein Zeichenaufruf statt je Bereich zwei)
    if (s.extra.size() > kExtraHoechstens) { weltZusammensetzen(s); }
    s.gpuAktuell = false;
    // Probe (BHED_TEMPO5_PROBE=1): derselbe Rest voll wie bis TEMPO5 (alle Entities mit Auswahl am Stueck) - Linien der Breite 1, Auswahl
    // und Namen muessen gleich sein
    static const bool probe = [] {
        const char* v = std::getenv("BHED_TEMPO5_PROBE");
        return v != nullptr && v[0] == '1';
    }();
    if (probe) {
        std::vector<Linie> welt;
        std::vector<Linie> wahl;
        std::vector<Name> namen;
        for (const auto& ent : ed.karte.entitaeten()) {
            if (!ent->sichtbar()) { continue; }
            entitaetRest(*ent, sicht, true, true, RestZiel{&welt, &wahl, &namen}, verbindungsZiele());
        }
        std::vector<Linie> logisch;
        if (s.weltAmStueck) {
            logisch = s.welt;
        } else {
            Szene kopie;
            kopie.grund = s.grund;
            kopie.grundBereich = s.grundBereich;
            kopie.extra = s.extra;
            kopie.weltAnzahl = s.weltAnzahl;
            weltZusammensetzen(kopie);
            logisch = std::move(kopie.welt);
        }
        const auto gleich = [](const std::vector<Linie>& x, const std::vector<Linie>& y) {
            if (x.size() != y.size()) { return false; }
            for (std::size_t i = 0; i < x.size(); ++i) {
                if (x[i].farbe != y[i].farbe || std::memcmp(&x[i].a, &y[i].a, sizeof(Vektor3f)) != 0 || std::memcmp(&x[i].b, &y[i].b, sizeof(Vektor3f)) != 0) {
                    return false;
                }
            }
            return true;
        };
        bool namenGleich = namen.size() == s.namen.size();
        for (std::size_t i = 0; namenGleich && i < namen.size(); ++i) {
            namenGleich = namen[i].text == s.namen[i].text && namen[i].farbe == s.namen[i].farbe && namen[i].gewaehlt == s.namen[i].gewaehlt &&
                          std::memcmp(&namen[i].anker, &s.namen[i].anker, sizeof(Vektor3f)) == 0;
        }
        ++tempo5::zahlen().xyProbeVergleiche;
        if (!gleich(welt, logisch) || !gleich(wahl, s.wahl) || !namenGleich || logisch.size() != s.weltAnzahl) { ++tempo5::zahlen().xyProbeAbweichungen; }
    }
}

// Die Einstellungen fuer XY_DrawGrid aus Editor und Farbschema.
karte::RasterEinstellungen rasterEinstellungen(int index, int schriftHoehe, int unterlaenge) {
    Editor& ed = e();
    karte::RasterEinstellungen r;
    r.raster = ed.raster.groesse();
    r.fang = ed.raster.einrastGroesse();
    r.potenz = ed.raster.potenz();
    r.zeigeRaster = ed.anzeige.raster;
    r.zeigeKoordinaten = ed.anzeige.koordinaten;
    r.zeigeAchsen = ed.anzeige.achsen;
    r.zeigeWorkzone = ed.anzeige.workzone2d;
    r.zeigeBloecke = ed.anzeige.bloecke;
    r.aktiv = ed.aktivXy == index;
    r.workMin = ed.workzone.origin - ed.workzone.extents;   // Select_getWorkZone
    r.workMax = ed.workzone.origin + ed.workzone.extents;
    // g_region_mins/maxs: ohne Region +-GetMaxGridCoord() (Region_defaultMinMax)
    r.regionAktiv = ed.region.aktiv;
    r.regionMin = ed.region.aktiv ? ed.region.min : Vektor3f(-ed.raster.maxKoord(), -ed.raster.maxKoord(), -ed.raster.maxKoord());
    r.regionMax = ed.region.aktiv ? ed.region.max : Vektor3f(ed.raster.maxKoord(), ed.raster.maxKoord(), ed.raster.maxKoord());
    const auto f3 = [](const Farben::F3& c) { return std::array<float, 3>{c[0], c[1], c[2]}; };
    r.hinten = f3(ed.farben.rasterHinten);
    r.klein = f3(ed.farben.rasterKlein);
    r.gross = f3(ed.farben.rasterGross);
    r.block = f3(ed.farben.rasterBlock);
    r.text = f3(ed.farben.rasterText);
    r.name = f3(ed.farben.ansichtName);
    r.achseX = farbe3(ed.farben.achseX);
    r.achseY = farbe3(ed.farben.achseY);
    r.achseZ = farbe3(ed.farben.achseZ);
    r.schriftHoehe = schriftHoehe;
    r.schriftUnterlaenge = unterlaenge;
    if (const auto w = ed.karte.welt()) {
        const std::string bs = w->wert("_blocksize");
        if (!bs.empty()) {
            int b[3] = {1024, 1024, 1024};
            const int n = std::sscanf(bs.c_str(), "%i %i %i", b, b + 1, b + 2);
            if (n == 1 || n == 2) { b[1] = b[2] = b[0]; }   // handle legacy case
            r.blockGroesse = {b[0], b[1], b[2]};
        }
    } else {
        r.weltDa = false;
    }
    return r;
}

}  // namespace

// Die Auswahlgrenzen (getBoundsSelected).
bool auswahlGrenzen(Kasten& b) {
    Editor& ed = e();
    b = Kasten();
    for (const auto& w : ed.karte.auswahl.elemente()) {
        if (const auto p = w.primitiv.lock()) {
            if (p->art() == karte::Primitiv::Art::Pinsel) {
                karte::kastenErweiternSicher(b, static_cast<const karte::Pinsel&>(*p).grenzen(ed.karte.kontext));
            } else {
                karte::kastenErweiternSicher(b, static_cast<const karte::Patch&>(*p).grenzen());
            }
        } else if (const auto ent = w.entitaet.lock()) {
            const karte::EntitaetsKlasse* kl = ent->klasse();
            if (kl != nullptr && kl->fixedsize) {
                const Vektor3f o = ursprungVon(*ent);
                karte::kastenErweiternSicher(b, karte::kastenAusMinMax(o + kl->mins, o + kl->maxs));
            } else {
                karte::kastenErweiternSicher(b, kinderGrenzen(*ent, ed.karte.kontext));
            }
        }
    }
    return karte::kastenGueltig(b);
}

std::vector<int> radEreignisse() {
    // ImGui fasst das Rad je Bild zusammen; Qt liefert ein wheelEvent je
    // Ereignis - die Ereignisse dieses Bilds stehen in InputEventsTrail.
    std::vector<int> v;
    for (const ImGuiInputEvent& ev : ImGui::GetCurrentContext()->InputEventsTrail) {
        if (ev.Type != ImGuiInputEventType_MouseWheel) { continue; }
        const float d = std::fabs(ev.MouseWheel.WheelY) > std::fabs(ev.MouseWheel.WheelX) ? ev.MouseWheel.WheelY : ev.MouseWheel.WheelX;
        if (d > 0) {
            v.push_back(1);
        } else if (d < 0) {
            v.push_back(-1);
        }
    }
    return v;
}

namespace {

// GetCenterBbox (xywindow.cpp:1938-1942): Auswahl, sonst die Kamera +-128.
Kasten mittelKasten() {
    Kasten b;
    if (e().karte.auswahl.anzahl() != 0 && auswahlGrenzen(b)) { return b; }
    return Kasten(e().kamera.ursprung, Vektor3f(128, 128, 128));
}

// Linien ohne Direct3D: mit ImGui (glLineWidth ueber die Dicke).
void imguiLinien(ImDrawList* dl, const karte::XyAnsicht& v, ImVec2 o, const std::vector<Linie>& l, float breite, unsigned muster = 0,
                 int faktor = 1) {
    for (const Linie& x : l) {
        const auto a = v.zuBild(x.a);
        const auto b = v.zuBild(x.b);
        if (muster == 0) {
            dl->AddLine(ImVec2{o.x + a[0], o.y + a[1]}, ImVec2{o.x + b[0], o.y + b[1]}, x.farbe, breite);
            continue;
        }
        // glLineStipple wie im GPU-Weg: Bit (Bildpunkt entlang der Hauptachse / Faktor) mod 16
        const float dx = b[0] - a[0];
        const float dy = b[1] - a[1];
        const int n = static_cast<int>(std::ceil(std::max(std::fabs(dx), std::fabs(dy))));
        for (int c = 0; c < n; ++c) {
            if (((muster >> ((static_cast<unsigned>(c) / static_cast<unsigned>(faktor)) & 15U)) & 1U) == 0U) { continue; }
            const float t0 = static_cast<float>(c) / static_cast<float>(n);
            const float t1 = static_cast<float>(c + 1) / static_cast<float>(n);
            dl->AddLine(ImVec2{o.x + a[0] + dx * t0, o.y + a[1] + dy * t0}, ImVec2{o.x + a[0] + dx * t1, o.y + a[1] + dy * t1}, x.farbe, breite);
        }
    }
}

// XYWnd::XY_Draw (xywindow.cpp:1840-1843): ohne "Solid selection boxes" kommt
// RENDER_LINESTIPPLE in den globalstate - $XY_OVERLAY (die Auswahl) zeichnet dann
// mit glLineStipple( 3, 0xaaaa ) (renderstate.cpp:517-518, 1868-1874).
constexpr unsigned kXyOverlayMuster = 0xAAAAU;
constexpr int kXyOverlayFaktor = 3;

}  // namespace

std::vector<int> xyFenster() {
    // forEachXYWnd: Regular/RegularLeft nur XY, sonst alle drei
    if (e().anordnung == befehle::Anordnung::Regular || e().anordnung == befehle::Anordnung::RegularLeft) { return {0}; }
    return {0, 1, 2};
}

void startPosition() {
    Editor& ed = e();
    // Scene_FindPlayerStart (map.cpp:430-454)
    const char* const klassen[] = {"info_player_start",   "info_player_deathmatch", "team_CTF_redplayer",
                                   "team_CTF_blueplayer", "team_CTF_redspawn",      "team_CTF_bluespawn"};
    std::shared_ptr<karte::Entitaet> start;
    for (const char* name : klassen) {
        for (const auto& ent : ed.karte.entitaeten()) {
            if (ent->klassenname() == name) {
                start = ent;
                break;
            }
        }
        if (start) { break; }
    }
    Vektor3f o(0, 0, 0);
    float winkel = 0;
    if (start && std::sscanf(start->wert("origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]) == 3) {
        winkel = static_cast<float>(std::atof(start->wert("angle").c_str()));   // string_read_float
    } else {
        o = Vektor3f(0, 0, 0);
    }
    // FocusViews (map.cpp:456-467)
    ed.kamera.setzeUrsprung(o);
    karte::Vektor3f w = ed.kamera.winkel;
    w[0] = 0;        // CAMERA_PITCH
    w[1] = winkel;   // CAMERA_YAW
    ed.kamera.setzeWinkel(w);
    for (auto& x : ed.xy) { x.ansicht.setzeUrsprung(o); }
}

namespace {

// NDIM1NDIM2( viewtype )
void dimensionen(Sicht s, int& d1, int& d2) {
    d1 = s == Sicht::YZ ? 1 : 0;
    d2 = s == Sicht::XY ? 1 : 2;
}

}  // namespace

void xyZeichnen(int index) {
    assetAblageZiel();   // Stufe 9 Punkt 11: aus dem Asset-Browser ablegen
    Editor& ed = e();
    XyFenster& f = ed.xy[static_cast<std::size_t>(index)];
    karte::XyAnsicht& v = f.ansicht;
    const ImVec2 o = ImGui::GetWindowPos();
    const ImVec2 groesse = ImGui::GetWindowSize();
    f.bildX = o.x;
    f.bildY = o.y;
    v.breite = std::max(1, static_cast<int>(groesse.x));
    v.hoehe = std::max(1, static_cast<int>(groesse.y));
    v.maxRaster = ed.raster.maxKoord();
    v.zumZeiger = ed.anzeige.zumZeiger;
    if (v.massstab < 1e-6F) { v.massstab = 1; }

    // --- Schrift der Ansichten: NRC zeichnet Text mit "Myriad Pro" 8 pt in
    // Geraetepunkten bei 96 dpi (glfont, ohne Hochskalierung) - hier Segoe UI
    // in derselben Groesse (Myriad Pro darf nicht mitgeliefert werden).
    ImFont* ansichtSchrift = glSchrift();   // GlobalOpenGL().m_font (OpenGL Font...)
    const float schriftPx = glSchriftPx();   // 8 pt: Geviert 10,67 -> ImGui-Hoehe
    ImGui::PushFont(ansichtSchrift, schriftPx / std::max(0.01F, g_app->dpiScale * g_app->uiScale));
    const int schriftHoehe = static_cast<int>(std::lround(ImGui::GetFontSize()));
    const int unterlaenge = static_cast<int>(std::lround(ImGui::GetFontSize() * 514.0F / 2724.0F));

    // m_view.Construct( m_projection, m_modelview, m_nWidth, m_nHeight ) / onSizeChanged
    ed.blicke[static_cast<std::size_t>(index)].bauen(v.projektion(), v.modelview(), static_cast<std::size_t>(v.breite),
                                                     static_cast<std::size_t>(v.hoehe));
    beobachterGroesse(index, v.breite, v.hoehe);

    // --- Szene (nur neu bauen, wenn sich etwas geaendert hat)
    Szene& s = g_szene[static_cast<std::size_t>(index)];
    const std::size_t stand = szeneStand();
    const std::size_t geoStand = geometrieStand();
    const auto t0 = std::chrono::steady_clock::now();
    bool neu = false;
    if (s.geoStand != geoStand || s.geoSicht != v.typ) {
        geoBauen(s, v.typ);
        s.geoStand = geoStand;
        ++ed.geoNeubauten;
        neu = true;
    }
    if (s.stand != stand || s.sicht != v.typ) {
        szeneBauen(s, v.typ, xyGrundStand());
        s.stand = stand;
        ++ed.restNeubauten;
        neu = true;
    }
    if (neu) { ed.xyNeubauMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); }
    const karte::RasterEinstellungen re = rasterEinstellungen(index, schriftHoehe, unterlaenge);
    const karte::RasterZeichnung raster = karte::rasterZeichnen(v, re);
    const karte::Matrix4 mvp = karte::multipliziert(v.projektion(), v.modelview());

    // Overlay-Linien: Groessenanzeige, Kamera-Symbol, Fadenkreuz
    std::vector<Linie> overlay;
    std::vector<karte::Text> overlayTexte;
    if (ed.anzeige.groesse2d && ed.karte.auswahl.anzahl() != 0) {
        Kasten b;
        if (auswahlGrenzen(b)) {
            const auto& c = ed.farben.auswahl;
            const auto g = karte::groessenAnzeige(v, b, karte::farbeAus(c[0] * .65F, c[1] * .65F, c[2] * .65F), schriftHoehe);
            overlay.insert(overlay.end(), g.linien.begin(), g.linien.end());
            overlayTexte = g.texte;
        }
    }
    const std::vector<Linie> kam = karte::kameraSymbol(v, ed.kamera.ursprung, ed.kamera.winkel, farbe3(ed.farben.kamera));
    std::vector<Linie> kreuz;
    if (ed.anzeige.fadenkreuz) { kreuz = karte::fadenkreuz(v, f.maus); }
    // GlobalSelectionSystem().renderSolid mit dem XYRenderer: globalstate
    // RENDER_COLOURARRAY | RENDER_COLOURWRITE - kein Tiefentest, keine
    // Fuellung (Pfeilspitzen als Dreieckskanten), $PLANE_WIRE_OVERLAY gelb und 2 breit.
    const karte::ManipZeichnung mz = manipulatorZeichnung(index);
    std::vector<Linie> manip1;
    std::vector<Linie> manip2;
    std::vector<Linie> manipPunkte;
    {
        const auto farbe = [](const karte::ManipFarbe& c) {
            return karte::farbeAus(static_cast<float>(c.r) / 255.0F, static_cast<float>(c.g) / 255.0F, static_cast<float>(c.b) / 255.0F,
                                   static_cast<float>(c.a) / 255.0F);
        };
        for (const auto& l : mz.ohneTiefe) { manip1.push_back(Linie{l.a, l.b, farbe(l.farbe)}); }   // $POINT (eSortControlFirst)
        for (const auto& l : mz.draht) { manip1.push_back(Linie{l.a, l.b, farbe(l.farbe)}); }       // $WIRE_OVERLAY
        for (const auto& d : mz.flach) {                                                          // $FLATSHADE_OVERLAY
            for (std::size_t i = 0; i < 3; ++i) { manip1.push_back(Linie{d.p[i], d.p[(i + 1) % 3], farbe(d.farbe)}); }
        }
        const Farbe gelb = karte::farbeAus(1, 1, 0);   // $PLANE_WIRE_OVERLAY: m_colour( 1, 1, 0, 1 )
        for (const auto& poly : mz.ebenen) {
            for (std::size_t i = 0; i < poly.size(); ++i) { manip2.push_back(Linie{poly[i], poly[(i + 1) % poly.size()], gelb}); }
        }
        for (const auto& l : mz.ebenenLinien) { manip2.push_back(Linie{l.a, l.b, gelb}); }
        for (const auto& pk : mz.grossePunkte) { manipPunkte.push_back(Linie{pk.p, pk.p, farbe(pk.farbe)}); }   // $BIGPOINT
    }
    // MiscModel::renderSolid: ausgewaehlt der RenderablePivot (16 Bildpunkte,
    // Weltachsen x rot, y gruen, z blau; $PIVOT mit Breite 2)
    if (ed.karte.kontext.modelle != nullptr) {
        const float l = 16.0F / v.massstab;
        for (const auto& w : ed.karte.auswahl.elemente()) {
            const auto ent = w.entitaet.lock();
            if (!ent || !w.primitiv.expired() || ent->istBehaelter() || ent->klasse() == nullptr || !ent->klasse()->miscmodelIs || !ent->sichtbar()) {
                continue;
            }
            const Vektor3f pivot = ursprungVon(*ent);
            manip2.push_back(Linie{pivot, pivot + Vektor3f(l, 0, 0), karte::farbeAus(1, 0, 0)});
            manip2.push_back(Linie{pivot, pivot + Vektor3f(0, l, 0), karte::farbeAus(0, 1, 0)});
            manip2.push_back(Linie{pivot, pivot + Vektor3f(0, 0, l), karte::farbeAus(0, 0, 1)});
        }
    }
    const karte::AuswahlRechteck& rechteck = ed.beobachter[static_cast<std::size_t>(index)].rechteck;
    // BrushInstance::renderComponents / renderComponentsSelected, PatchInstance
    // ebenso: $LATTICE, $POINT (6), $SELPOINT (4, colour_selected)
    const KomponentenZeichnung komp = komponentenZeichnung(ed.blicke[static_cast<std::size_t>(index)]);
    // BrushClipPlane::render ohne RENDER_FILL: Umriss und ein Strich in Richtung
    // der Normalen (Winding_Centroid + Normale * m_maxWorldCoord * 4), $CLIPPER_OVERLAY
    std::vector<Linie> clipLinien;
    {
        const Farbe fc = farbe3(ed.farben.clipper);
        for (const ClipperFlaeche& cf : clipperFlaechen()) {
            for (std::size_t i = 0; i < cf.punkte.size(); ++i) { clipLinien.push_back(Linie{cf.punkte[i], cf.punkte[(i + 1) % cf.punkte.size()], fc}); }
            clipLinien.push_back(Linie{cf.mitte, cf.mitte + cf.normale * static_cast<float>(karte::kMaxWeltKoordinate * 4), fc});
        }
    }

    // Stufe 3 Punkt 5: CPointfile ($POINTFILE: rot, 4 breit; eSortFullbright),
    // CPortalsRender::renderWireframe (width_2d, color_2d; eSortOverlayFirst) und
    // Feedback_draw2D (nach der Groessenanzeige)
    const std::vector<Linie> leckLinien = punktdateiLinien();
    // CW-IMPORT Punkt 1: die Testfigur (Kasten der Engine, Hoehenmarken, Tuer und Gang), 2 breit wie die Auswahl
    std::vector<std::pair<Vektor3f, std::string>> figurTexte;
    std::vector<Farbe> figurTextFarben;
    const std::vector<Linie> figurLinien = testfigurLinien2d(&figurTexte, &figurTextFarben);
    float portalBreite = 1.0F;
    const std::vector<Linie> portalLinien = portalLinien2d(portalBreite);
    const RueckmeldungZeichnung rueck = rueckmeldungZeichnung2d(v.typ);
    const std::vector<PluginLinien> pluginLinien = pluginLinien2d();   // Stufe 4 Punkt 3: bobToolz (renderWireframe)
    const Farbe wicklungFarbe = karte::farbeAus(0.133F, 0.4F, 1.0F, 0.5F);   // glColor4f( 0.133f, 0.4f, 1.0f, 0.5f )

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float hinten[4] = {ed.farben.rasterHinten[0], ed.farben.rasterHinten[1], ed.farben.rasterHinten[2], 1.0F};
    // rc610 R1: nur neu zeichnen, wenn sich etwas geaendert hat (ZeichenAnlass, NRC XYWnd::queueDraw): dazu Lage und
    // Blickrichtung der Kamera (ihr Symbol), der Zeiger (Fadenkreuz) und ein laufender Bau (seine Rueckmeldung).
    std::vector<float> lage(&mvp[0], &mvp[0] + 16);
    for (const float x : {static_cast<float>(v.breite), static_cast<float>(v.hoehe), static_cast<float>(ed.anzeige.msaa), hinten[0], hinten[1], hinten[2],
                          ed.kamera.ursprung[0], ed.kamera.ursprung[1], ed.kamera.ursprung[2], ed.kamera.winkel[0], ed.kamera.winkel[1],
                          ed.kamera.winkel[2], f.maus[0], f.maus[1], f.maus[2], ed.farben.auswahl[0], ed.farben.auswahl[1], ed.farben.auswahl[2]}) {
        lage.push_back(x);
    }
    for (const float x : testfigurLage()) { lage.push_back(x); }   // CW-IMPORT Punkt 1
    const bool zeichnen = !kartegpu::verfuegbar() || ansichtZeichnen(f.anlass, std::move(lage), (f.jagen ? 2U : 0U) | (bauLaeuft() ? 128U : 0U),
                                                                kartegpu::textur(100 + index));
    if (!zeichnen) {
        // Das zuletzt gezeichnete Bild bleibt stehen.
        dl->AddImage(reinterpret_cast<ImTextureID>(kartegpu::textur(100 + index)), o, ImVec2{o.x + groesse.x, o.y + groesse.y});
    } else if (kartegpu::verfuegbar() && kartegpu::beginnen(100 + index, v.breite, v.hoehe, ed.anzeige.msaa, hinten)) {
        if (s.geraet != kartegpu::geraetStand()) {   // neues Geraet: die Puffer des alten sind leer
            s.geoGpuAktuell = false;
            s.gpuAktuell = false;
            s.grundGpuAktuell = false;
            s.geraet = kartegpu::geraetStand();
        }
        if (!s.geoGpuAktuell) {
            s.gpuGeo.setzen(s.geo);
            s.geoGpuAktuell = true;
        }
        if (!s.gpuAktuell) {
            if (s.weltAmStueck) { s.gpuWelt.setzen(s.welt); }
            s.gpuWahl.setzen(s.wahl);
            s.gpuAktuell = true;
        }
        if (!s.weltAmStueck && !s.grundGpuAktuell) {   // TEMPO5: der Grund nur, wenn er neu ist
            s.gpuGrund.setzen(s.grund);
            s.grundGpuAktuell = true;
        }
        if (f.hintergrund.bild != nullptr && f.hintergrund.sicht == v.typ) {   // m_backgroundImage.render( m_viewType )
            // GL_QUADS mit glColor4f( 1, 1, 1, _alpha ), GL_MODULATE, Mischen, ohne Tiefe
            int d1 = 0;
            int d2 = 0;
            dimensionen(v.typ, d1, d2);
            const XyFenster::Hintergrund& hb = f.hintergrund;
            const auto ecke = [&](float x, float y, float s, float t) {
                kartegpu::Punkt3 p{};
                p.pos[d1] = x;
                p.pos[d2] = y;
                p.normale[2] = 1;
                p.st[0] = s;
                p.st[1] = t;
                p.farbe = 0xFFFFFFFFU;
                return p;
            };
            const kartegpu::Punkt3 a = ecke(hb.xmin, hb.ymin, 0, 1);
            const kartegpu::Punkt3 b2 = ecke(hb.xmax, hb.ymin, 1, 1);
            const kartegpu::Punkt3 c = ecke(hb.xmax, hb.ymax, 1, 0);
            const kartegpu::Punkt3 d = ecke(hb.xmin, hb.ymax, 0, 0);
            kartegpu::Zustand3 z;
            z.matrix = &mvp[0];
            z.bild = hb.bild;
            z.tiefe = kartegpu::TiefenTest::Aus;
            z.tiefeSchreiben = false;
            z.wegschneiden = false;
            z.mischen = kartegpu::Mischen::Alpha;
            kartegpu::dreiecke(std::vector<kartegpu::Punkt3>{a, b2, c, a, c, d}, z);
        }
        kartegpu::zeichnen(raster.linien, &mvp[0], 1.0F);
        kartegpu::zeichnen(raster.linien2, &mvp[0], 2.0F);
        // Stufe 8a Punkt 5c: die Kanten der Vorlage (eine fertige .bsp) unter der Karte
        {
            static kartegpu::Puffer vorlagePuffer;
            static std::size_t vorlageGesetzt = static_cast<std::size_t>(-1);
            static unsigned vorlageGeraet = ~0U;
            if (vorlageGesetzt != vorlageStand() || vorlageGeraet != kartegpu::geraetStand()) {
                vorlagePuffer.setzen(vorlageLinien());
                vorlageGesetzt = vorlageStand();
                vorlageGeraet = kartegpu::geraetStand();
            }
            if (vorlageAktiv()) { kartegpu::zeichnen(vorlagePuffer, &mvp[0], 1.0F); }
        }
        kartegpu::zeichnen(s.gpuGeo, &mvp[0], 1.0F);
        weltZeichnen(s, &mvp[0]);
        kartegpu::zeichnen(leckLinien, &mvp[0], 4.0F);
        kartegpu::zeichnen(figurLinien, &mvp[0], 2.0F);   // CW-IMPORT Punkt 1
        kartegpu::zeichnen(portalLinien, &mvp[0], portalBreite);
        for (const PluginLinien& pl : pluginLinien) { kartegpu::zeichnen(pl.linien, &mvp[0], pl.breite); }
        if (ed.anzeige.keineStrichelung) {
            kartegpu::zeichnen(s.gpuWahl, &mvp[0], 2.0F);
        } else {
            kartegpu::zeichnen(s.gpuWahl, &mvp[0], 2.0F, kXyOverlayMuster, kXyOverlayFaktor);
        }
        kartegpu::zeichnen(komp.gitter, &mvp[0], 1.0F);
        kartegpu::punkte(komp.punkte, &mvp[0], 6.0F);
        kartegpu::punkte(komp.gewaehlt, &mvp[0], 4.0F);
        kartegpu::zeichnen(clipLinien, &mvp[0], 1.0F);
        kartegpu::zeichnen(manip1, &mvp[0], 1.0F);
        kartegpu::zeichnen(manip2, &mvp[0], 2.0F);
        kartegpu::punkte(manipPunkte, &mvp[0], 6.0F);
        kartegpu::zeichnen(overlay, &mvp[0], 1.0F);
        {   // Feedback_draw2D: Punkte (4), Umriss, die Flaeche gemischt
            kartegpu::punkte(rueck.punkte, &mvp[0], 4.0F);
            kartegpu::zeichnen(rueck.linien, &mvp[0], 1.0F);
            std::vector<kartegpu::Punkt3> flaeche;
            for (const auto& poly : rueck.flaechen) {
                for (std::size_t i = 1; i + 1 < poly.size(); ++i) {   // GL_POLYGON
                    for (const Vektor3f& q : {poly[0], poly[i], poly[i + 1]}) {
                        kartegpu::Punkt3 pt{};
                        pt.pos[0] = q[0];
                        pt.pos[1] = q[1];
                        pt.pos[2] = q[2];
                        pt.normale[2] = 1;
                        pt.farbe = wicklungFarbe;
                        flaeche.push_back(pt);
                    }
                }
            }
            if (!flaeche.empty()) {
                kartegpu::Zustand3 z;
                z.matrix = &mvp[0];
                z.tiefe = kartegpu::TiefenTest::Aus;
                z.tiefeSchreiben = false;
                z.wegschneiden = false;
                z.mischen = kartegpu::Mischen::Alpha;
                kartegpu::dreiecke(flaeche, z);
            }
        }
        kartegpu::zeichnen(kam, &mvp[0], 1.0F);
        kartegpu::zeichnen(kreuz, &mvp[0], 1.0F);
        kartegpu::auswahlRechteck(rechteck.min[0], rechteck.min[1], rechteck.max[0], rechteck.max[1], static_cast<int>(rechteck.art));
        kartegpu::beenden();
        dl->AddImage(reinterpret_cast<ImTextureID>(kartegpu::textur(100 + index)), o, ImVec2{o.x + groesse.x, o.y + groesse.y});
    } else {
        dl->AddRectFilled(o, ImVec2{o.x + groesse.x, o.y + groesse.y}, farbe3(ed.farben.rasterHinten));
        imguiLinien(dl, v, o, raster.linien, 1.0F);
        imguiLinien(dl, v, o, raster.linien2, 2.0F);
        imguiLinien(dl, v, o, s.geo, 1.0F);
        if (!s.weltAmStueck) { weltZusammensetzen(s); }   // TEMPO5: ohne Grafikkarte die Linien am Stueck
        imguiLinien(dl, v, o, s.welt, 1.0F);
        imguiLinien(dl, v, o, leckLinien, 4.0F);
        imguiLinien(dl, v, o, figurLinien, 2.0F);   // CW-IMPORT Punkt 1
        imguiLinien(dl, v, o, portalLinien, portalBreite);
        for (const PluginLinien& pl : pluginLinien) { imguiLinien(dl, v, o, pl.linien, pl.breite); }
        imguiLinien(dl, v, o, s.wahl, 2.0F, ed.anzeige.keineStrichelung ? 0U : kXyOverlayMuster, kXyOverlayFaktor);
        imguiLinien(dl, v, o, clipLinien, 1.0F);
        imguiLinien(dl, v, o, manip1, 1.0F);
        imguiLinien(dl, v, o, manip2, 2.0F);
        imguiLinien(dl, v, o, overlay, 1.0F);
        for (const auto& poly : rueck.flaechen) {   // Feedback_draw2D ohne Direct3D
            std::vector<ImVec2> ecken;
            for (const Vektor3f& q : poly) {
                const auto b = v.zuBild(q);
                ecken.push_back(ImVec2{o.x + b[0], o.y + b[1]});
            }
            dl->AddConvexPolyFilled(ecken.data(), static_cast<int>(ecken.size()), wicklungFarbe);
        }
        imguiLinien(dl, v, o, rueck.linien, 1.0F);
        for (const Linie& pk : rueck.punkte) {
            const auto b = v.zuBild(pk.a);
            dl->AddRectFilled(ImVec2{o.x + b[0] - 2.0F, o.y + b[1] - 2.0F}, ImVec2{o.x + b[0] + 2.0F, o.y + b[1] + 2.0F}, pk.farbe);
        }
        imguiLinien(dl, v, o, kam, 1.0F);
        imguiLinien(dl, v, o, kreuz, 1.0F);
    }
    // --- Texte (glRasterPos: linke Unterkante)
    dl->PushClipRect(o, ImVec2{o.x + groesse.x, o.y + groesse.y}, true);
    const auto text = [&](const karte::Text& t) {
        dl->AddText(ImVec2{o.x + t.x, o.y + t.y - static_cast<float>(schriftHoehe)}, t.farbe, t.text.c_str());
    };
    for (const karte::Text& t : raster.texte) { text(t); }
    for (const karte::Text& t : overlayTexte) { text(t); }
    for (std::size_t i = 0; i < figurTexte.size(); ++i) {   // CW-IMPORT Punkt 1: Masse der Testfigur, mit Schatten
        const auto p = v.zuBild(figurTexte[i].first);
        const ImVec2 at{o.x + p[0] + 3.0F, o.y + p[1] - static_cast<float>(schriftHoehe)};
        dl->AddText(ImVec2{at.x + 1, at.y + 1}, IM_COL32(0, 0, 0, 255), figurTexte[i].second.c_str());
        dl->AddText(at, i < figurTextFarben.size() ? figurTextFarben[i] : IM_COL32(255, 255, 255, 255), figurTexte[i].second.c_str());
    }
    for (const auto& t : mz.texte) {   // ClipperPoint::render: drawChar am Rasterpunkt
        const auto p = v.zuBild(t.p);
        dl->AddText(ImVec2{o.x + p[0], o.y + p[1] - static_cast<float>(schriftHoehe)}, IM_COL32(t.farbe.r, t.farbe.g, t.farbe.b, t.farbe.a), t.text.c_str());
    }
    // Namen (RenderableNamedEntity): ausgewaehlt immer, sonst wenn ShowNames
    // und aabb_fits_view; normal in der Klassenfarbe, ausgewaehlt gelb, mit
    // schwarzem Schatten.
    for (const Name& n : s.namen) {
        if (!(n.gewaehlt || (ed.anzeige.namen && karte::kastenPasst(n.box, v, ed.anzeige.namenVerhaeltnis)))) { continue; }
        const auto p = v.zuBild(n.anker);
        if (p[0] < -200 || p[1] < 0 || p[0] > groesse.x || p[1] > groesse.y + static_cast<float>(schriftHoehe)) { continue; }
        const ImVec2 at{o.x + p[0], o.y + p[1] - static_cast<float>(schriftHoehe)};
        dl->AddText(ImVec2{at.x + 1, at.y + 1}, IM_COL32(0, 0, 0, 255), n.text.c_str());
        dl->AddText(at, n.gewaehlt ? IM_COL32(255, 255, 0, 255) : n.farbe, n.text.c_str());
    }
    dl->PopClipRect();
    // Fensterumriss der aktiven Ansicht (overlayDraw, 1 Bildpunkt): seit
    // Stufe 3 Punkt 0b der Rahmen des Feldes (app_karte.cpp feldRahmen) in der
    // Akzentfarbe des Farbschemas statt der Farbe je Ansicht.
    ImGui::PopFont();

    // --- Maus (XYGLWidget -> XY_MouseDown / Moved / Up)
    const ImGuiIO& io = ImGui::GetIO();
    const bool ueber = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                       !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    const int mx = static_cast<int>(std::lround(io.MousePos.x - o.x));
    const int my = static_cast<int>(std::lround(io.MousePos.y - o.y));
    const auto fx = static_cast<float>(mx);
    const auto fy = static_cast<float>(my);
    const unsigned mods = (io.KeyShift ? kShift : 0U) | (io.KeyAlt ? kAlt : 0U) | (io.KeyCtrl ? kControl : 0U);
    // modifiers_for_flags
    karte::Zusatz zusatz;
    zusatz.shift = (mods & kShift) != 0U;
    zusatz.strg = (mods & kControl) != 0U;
    zusatz.alt = (mods & kAlt) != 0U;
    const bool bewegt = io.MouseDelta.x != 0.0F || io.MouseDelta.y != 0.0F;   // mouseMoveEvent
    // Qt liefert die Pan-Deltas in logischen Punkten (cursor.h), Klicks in
    // Geraetepunkten.
    const float qt = qtFaktor();
    // Mausrad: ein Zoomschritt je Ereignis, macht die Ansicht aktiv.
    if (ueber) {
        for (const int r : radEreignisse()) {
            ed.aktivXy = index;
            if (r > 0) {
                v.hineinMaus(mx, my);
            } else {
                v.hinausMaus(mx, my);
            }
        }
    }
    // XYWnd::SetCustomPivotOrigin: die Blickachse bleibt
    const auto eigenerUrsprung = [&]() {
        bool gesetzt[3] = {true, true, true};
        gesetzt[karte::blickachse(v.typ)] = false;
        ed.bearbeitung.eigenenUrsprungSetzen(v.zuPunkt(mx, my), gesetzt);
    };
    const int knopf[3] = {ImGuiMouseButton_Left, ImGuiMouseButton_Right, ImGuiMouseButton_Middle};
    const unsigned flag[3] = {kLinks, kRechts, kMitte};
    for (int b = 0; b < 3; ++b) {
        if (ueber && ImGui::IsMouseClicked(knopf[b]) && !f.gedrueckt) {
            ed.aktivXy = index;
            f.gedrueckt = true;
            f.tasten = flag[b] | mods;   // buttons_for_event_button
            const unsigned t = f.tasten;
            // Stufe 4 Punkt 3: onMouseDown der Plugins zuerst (XYWindowMouseDown_connect,
            // connectFirst; DTreePlanter::mouseDown gibt SIGNAL_STOP_EMISSION zurueck)
            if (pluginXyDruck(index, b, v.zuPunkt(mx, my))) {
                f.pluginDruck = true;
                continue;
            }
            if (t == kRechts) {   // Move_Begin: FreezePointer
                f.verschieben = true;
                f.ankerX = std::floor(io.MousePos.x);
                f.ankerY = std::floor(io.MousePos.y);
                f.restX = 0.0F;
                f.restY = 0.0F;
                zeigerSetzen(ImVec2{f.ankerX, f.ankerY});
                f.entitaetErzeugen = true;   // EntityCreate_MouseDown
                f.erzeugX = mx;
                f.erzeugY = my;
            } else if (t == (kRechts | kAlt)) {   // Zoom_Begin
                f.zoomen = true;
                f.dragZoom = 0;
                f.zoomX = mx;
                f.zoomY = my;
                f.ankerX = std::floor(io.MousePos.x);
                f.ankerY = std::floor(io.MousePos.y);
                f.restX = 0.0F;
                f.restY = 0.0F;
                zeigerSetzen(ImVec2{f.ankerX, f.ankerY});
            } else if (t == kLinks && ed.bearbeitung.neuerPinselMoeglich()) {   // NewBrushDrag_Begin
                ed.bearbeitung.neuerPinselBeginnen(v, mx, my);
            } else if (t == (kControl | kMitte)) {   // XYWnd_PositionCamera
                ed.kamera.setzeUrsprung(karte::kameraVersetzen(v, mx, my, ed.raster.einrastGroesse(), ed.kamera.ursprung));
            } else if (t == kMitte) {   // XYWnd_OrientCamera
                ed.kamera.setzeWinkel(karte::kameraDrehen(v, mx, my, ed.kamera.ursprung, ed.kamera.winkel));
            } else if (t == (kMitte | kShift)) {   // SetCustomPivotOrigin
                eigenerUrsprung();
            } else {   // m_window_observer->onMouseDown
                beobachterDruck(index, fx, fy, b, zusatz);
            }
        }
    }
    if (f.gedrueckt) {
        // Bewegung waehrend des Drucks
        if (f.verschieben || f.zoomen) {
            // FreezePointer wie im Kamera-Freelook (zeigerDelta, Stufe 7 Punkt 6c):
            // sofort gelesen und zum Anker zurueck, der Rest bleibt
            int ix = 0;
            int iy = 0;
            if (zeigerDelta(ImVec2{f.ankerX, f.ankerY}, qt, f.restX, f.restY, ix, iy)) {
                if (f.verschieben) {
                    // EntityCreate_MouseMove( x, y ) mit den Deltas des FreezePointer
                    if (f.entitaetErzeugen && (f.erzeugX != ix || f.erzeugY != iy)) { f.entitaetErzeugen = false; }
                    v.rollen(-ix, iy);   // Scroll( -x, y )
                } else if (iy != 0) {
                    f.dragZoom += iy;
                    const int schwelle = 16;
                    while (std::abs(f.dragZoom) > schwelle) {
                        if (f.dragZoom > 0) {
                            v.hinausMaus(f.zoomX, f.zoomY);
                            f.dragZoom -= schwelle;
                        } else {
                            v.hineinMaus(f.zoomX, f.zoomY);
                            f.dragZoom += schwelle;
                        }
                    }
                }
            }
            ImGui::SetMouseCursor(ImGuiMouseCursor_None);   // BlankCursor
        } else {
            // XY_MouseMoved( x, y, buttons )
            const auto mausBewegt = [&](int x, int y) {
                const unsigned gehalten = (ImGui::IsMouseDown(ImGuiMouseButton_Left) ? kLinks : 0U) |
                                          (ImGui::IsMouseDown(ImGuiMouseButton_Right) ? kRechts : 0U) |
                                          (ImGui::IsMouseDown(ImGuiMouseButton_Middle) ? kMitte : 0U) | mods;
                if (ed.bearbeitung.neuerPinselAktiv()) {   // NewBrushDrag( x, y, shift, ctrl )
                    ed.bearbeitung.neuerPinselZiehen(v, x, y, (mods & kShift) != 0U, (mods & kControl) != 0U);
                } else if (gehalten == (kControl | kMitte)) {
                    ed.kamera.setzeUrsprung(karte::kameraVersetzen(v, x, y, ed.raster.einrastGroesse(), ed.kamera.ursprung));
                } else if (gehalten == kMitte) {
                    ed.kamera.setzeWinkel(karte::kameraDrehen(v, x, y, ed.kamera.ursprung, ed.kamera.winkel));
                } else if (gehalten == (kMitte | kShift)) {
                    eigenerUrsprung();
                } else {
                    beobachterBewegung(index, static_cast<float>(x), static_cast<float>(y));
                }
            };
            // XYWnd::chaseMouseMotion (xywindow.cpp:302-345): mit M1 (ohne Zusatztaste
            // beim Druck) naeher als 16 Punkte am Rand rollt die Ansicht, die Bewegung
            // selbst geht dann nicht an XY_MouseMoved.
            const auto jagdBewegung = [&](int x, int y) {
                f.jagdDx = 0;
                f.jagdDy = 0;
                if (ed.anzeige.jagen && f.tasten == kLinks) {
                    const int epsilon = 16;
                    if (x < epsilon) {
                        f.jagdDx = std::max(x, 0) - epsilon;
                    } else if ((x - v.breite) > -epsilon) {
                        f.jagdDx = std::min(x - v.breite, 0) + epsilon;
                    }
                    if (y < epsilon) {
                        f.jagdDy = std::max(y, 0) - epsilon;
                    } else if ((y - v.hoehe) > -epsilon) {
                        f.jagdDy = std::min(y - v.hoehe, 0) + epsilon;
                    }
                    if (f.jagdDx != 0 || f.jagdDy != 0) {
                        f.jagdX = x;
                        f.jagdY = y;
                        if (!f.jagen) {   // g_chasemouse_timer.start(); g_chasemouse_caller.start( 4 )
                            f.jagdUhr = ImGui::GetTime();
                            f.jagen = true;
                        }
                        return true;
                    }
                }
                f.jagen = false;   // g_chasemouse_caller.stop()
                return false;
            };
            if (bewegt && !jagdBewegung(mx, my)) {   // m_deferred_motion
                mausBewegt(mx, my);
            } else if (f.jagen && ImGui::GetTime() > f.jagdUhr) {
                // XYWnd::ChaseMouse (xywindow.cpp:293-300): Faktor = Millisekunden seit dem
                // letzten Mal / 10; Scroll( float_to_integer( m * dx ), float_to_integer( m * -dy ) )
                const double jetzt = ImGui::GetTime();
                const float faktor = static_cast<float>((jetzt - f.jagdUhr) * 1000.0) / 10.0F;
                f.jagdUhr = jetzt;
                v.rollen(static_cast<int>(std::lrint(faktor * static_cast<float>(f.jagdDx))),
                         static_cast<int>(std::lrint(faktor * static_cast<float>(-f.jagdDy))));
                mausBewegt(f.jagdX, f.jagdY);
            }
        }
        // Loslassen (jede Taste beendet: m_buttonstate = 0)
        int losKnopf = -1;
        for (int b = 0; b < 3; ++b) {
            if (ImGui::IsMouseReleased(knopf[b])) { losKnopf = b; }
        }
        if (losKnopf >= 0) {
            if (f.pluginDruck) {   // XY_MouseDown lief nicht: auch kein onMouseUp fuer den Beobachter
                f.pluginDruck = false;
            } else if (f.verschieben) {
                f.verschieben = false;
                zeigerSetzen(ImVec2{f.ankerX, f.ankerY});   // unfreeze_pointer( false )
                if (f.entitaetErzeugen) {   // EntityCreate_MouseUp: OnContextMenu
                    f.entitaetErzeugen = false;
                    entitaetenMenueOeffnen(false);
                }
            } else if (f.zoomen) {
                f.zoomen = false;
            } else if (ed.bearbeitung.neuerPinselAktiv()) {   // NewBrushDrag_End
                // M1 ohne neuen Pinsel: Tunnel-Auswahl
                if (!ed.bearbeitung.neuerPinselBeenden()) { beobachterLoslassen(index, fx, fy, losKnopf, zusatz); }
            } else {
                beobachterLoslassen(index, fx, fy, losKnopf, zusatz);
            }
            f.gedrueckt = false;
            f.tasten = 0;
            f.jagen = false;   // mouseReleaseEvent: chaseMouseMotion beendet die Uhr
        }
    } else if (ueber && bewegt) {   // XY_MouseMoved ohne Taste: Manipulator hervorheben
        beobachterBewegung(index, fx, fy);
    }
    // XY_MouseMoved ohne gefangene Bewegung: Position in der Statuszeile
    if (ueber && !f.verschieben && !f.zoomen) {
        f.maus = v.zuPunkt(mx, my, ed.raster.einrastGroesse());
        char z[96];
        std::snprintf(z, sizeof(z), "x: %6.1f  y: %6.1f  z: %6.1f", static_cast<double>(f.maus[0]),
                      static_cast<double>(f.maus[1]), static_cast<double>(f.maus[2]));
        ed.statusPosition = z;
    }
}

bool xyPixel(int index, int x, int y, unsigned char rgba[4]) { return kartegpu::pixel(100 + index, x, y, rgba); }

namespace {

bool hintergrundKasten(Sicht s, Kasten& b) {   // getBoundsSelected, extents in beiden Achsen > 0
    if (!auswahlGrenzen(b)) { return false; }
    int d1 = 0;
    int d2 = 0;
    dimensionen(s, d1, d2);
    return b.extents[static_cast<std::size_t>(d1)] > 0 && b.extents[static_cast<std::size_t>(d2)] > 0;
}

void keineAuswahlMelden() {
    qtMeldung("No selection", "Select some objects to get the bounding box for image.\n", MeldungArt::Fehler, false, nullptr);
}

void hintergrundFrei(XyFenster& f) {   // BackgroundImage::free_tex
    if (f.hintergrund.bild != nullptr) {
        kartegpu::bildFreigeben(f.hintergrund.bild);
        f.hintergrund.bild = nullptr;
    }
    f.hintergrund.datei.clear();
}

}  // namespace

void hintergrundBildFrei(int index) { hintergrundFrei(e().xy[static_cast<std::size_t>(index)]); }

// BackgroundImage::set (xywindow.cpp:1178-1212), der Dateiname schon relativ zum Spiel
void hintergrundBildSetzen(int index, const std::string& relativ) {
    Editor& ed = e();
    XyFenster& f = ed.xy[static_cast<std::size_t>(index)];
    Kasten b;
    if (!hintergrundKasten(f.ansicht.typ, b)) {
        keineAuswahlMelden();
        return;
    }
    hintergrundFrei(f);
    // PathExtensionless( filename ), QERApp_LoadImage
    const std::size_t punkt = relativ.find_last_of('.');
    const std::size_t strich = relativ.find_last_of("/\\");
    const std::string ohne = punkt != std::string::npos && (strich == std::string::npos || punkt > strich) ? relativ.substr(0, punkt) : relativ;
    std::vector<unsigned char> rgba;
    int w = 0;
    int h = 0;
    if (!kartenBildRgba(ohne, rgba, w, h)) {
        fehler("Could not load texture " + ohne);
        return;
    }
    void* bild = kartegpu::bildAnlegen(rgba.data(), w, h, 0);   // LoadTextureRGBA
    if (bild == nullptr) { return; }
    ausgabe("Loaded background texture " + relativ);
    int d1 = 0;
    int d2 = 0;
    dimensionen(f.ansicht.typ, d1, d2);
    f.hintergrund.bild = bild;
    f.hintergrund.sicht = f.ansicht.typ;
    f.hintergrund.xmin = b.origin[static_cast<std::size_t>(d1)] - b.extents[static_cast<std::size_t>(d1)];
    f.hintergrund.ymin = b.origin[static_cast<std::size_t>(d2)] - b.extents[static_cast<std::size_t>(d2)];
    f.hintergrund.xmax = b.origin[static_cast<std::size_t>(d1)] + b.extents[static_cast<std::size_t>(d1)];
    f.hintergrund.ymax = b.origin[static_cast<std::size_t>(d2)] + b.extents[static_cast<std::size_t>(d2)];
    f.hintergrund.datei = relativ;
}

// WXY_SetBackgroundImage -> ActiveXY()->setBackgroundImage(): erst die Auswahl,
// dann der Dateidialog (background_image_dialog: m_userGamePath + "textures/"),
// der Pfad relativ zum Ordner des Spiels (path_make_relative( findRoot )).
void hintergrundBildDialog() {
    Editor& ed = e();
    const int index = ed.aktivXy;
    XyFenster& f = ed.xy[static_cast<std::size_t>(index)];
    Kasten b;
    if (!hintergrundKasten(f.ansicht.typ, b)) {
        keineAuswahlMelden();
        return;
    }
    hintergrundFrei(f);
    std::string start = kartenBenutzerOrdner();
    if (start.size() > 5 && start.compare(start.size() - 5, 5, "maps/") == 0) { start.erase(start.size() - 5); }   // m_userGamePath
    const std::string mitTexturen = start + "textures/";
    std::error_code ec;
    const std::string pfad = kartenDateiDialog(true, "Background Image", "*.*|*.*",
                                                      std::filesystem::is_directory(std::filesystem::path(mitTexturen), ec) ? mitTexturen : start);
    if (pfad.empty()) { return; }
    std::string datei = pfad;
    std::replace(datei.begin(), datei.end(), '\\', '/');
    std::string relativ = datei;
    if (ed.karteSpiel) {
        for (const std::string& o : ed.karteSpiel->ordner) {   // GlobalFileSystem().findRoot
            std::string wurzel = karte::ordnerBereinigt(o);
            if (datei.size() > wurzel.size() && _strnicmp(datei.c_str(), wurzel.c_str(), wurzel.size()) == 0) {
                relativ = datei.substr(wurzel.size());
                break;
            }
        }
    }
    if (relativ == datei) { warnung("WARNING: could not extract the relative path, using full path instead"); }
    hintergrundBildSetzen(index, relativ);
}
int xyAbtastungen(int index) { return kartegpu::abtastungen(100 + index); }

// --- Befehle der 2D-Ansichten (xywindow.cpp:1938-2003, 2096-2177) ------------

Vektor3f xyMittelpunkt() { return mittelKasten().origin; }

void xyBefehl(const std::string& name) {
    Editor& ed = e();
    XyFenster& aktiv = ed.xy[static_cast<std::size_t>(ed.aktivXy)];
    if (name == "NextView" || name == "ViewTop" || name == "ViewFront" || name == "ViewSide") {
        // XY_SetViewType: im 4er-Layout nur zentrieren - ausser mit "Split-Fenster
        // frei belegen" (Stufe 8b Punkt 2, nicht in NRC): dann wie ausserhalb von Split
        if (ed.anordnung != befehle::Anordnung::Split || ed.splitFrei) {
            const Sicht neu = name == "NextView"  ? karte::naechsteSicht(aktiv.ansicht.typ)
                              : name == "ViewTop" ? Sicht::XY
                              : name == "ViewFront" ? Sicht::XZ
                                                    : Sicht::YZ;
            aktiv.ansicht.typ = neu;
            aktiv.ansicht.setzeUrsprung(mittelKasten().origin);   // XYWnd_Centralize
            if (ed.splitFrei) { einstellungenSpeichern(); }        // Stufe 8b Punkt 2: der Typ bleibt nach dem Neustart
        } else {
            const Vektor3f p = mittelKasten().origin;
            for (const int i : xyFenster()) { ed.xy[static_cast<std::size_t>(i)].ansicht.setzeUrsprung(p); }
        }
    } else if (name == "ZoomIn") {
        aktiv.ansicht.hinein();
    } else if (name == "ZoomOut") {
        aktiv.ansicht.hinaus();
    } else if (name == "Zoom100") {
        for (const int i : xyFenster()) { ed.xy[static_cast<std::size_t>(i)].ansicht.setzeMassstab(1); }
    } else if (name == "CenterXYView") {
        const Vektor3f p = mittelKasten().origin;
        for (const int i : xyFenster()) { ed.xy[static_cast<std::size_t>(i)].ansicht.setzeUrsprung(p); }
    } else if (name == "XYFocusOnSelected") {
        const Kasten b = mittelKasten();
        for (const int i : xyFenster()) { ed.xy[static_cast<std::size_t>(i)].ansicht.aufGrenzen(b); }
    }
}

void xyGeoTeilAus(bool aus) { g_xyTeilAus = aus; }   // TEMPO3 Schritt 4

// TEMPO6 (Selbsttest B23): die gemerkten Ecken des Drahtgitters einer Entity (je Dreieck drei), 0 ohne Eintrag
std::size_t xyModellLinienEcken(const karte::Entitaet* ent) {
    const auto it = g_modellLinien.find(ent);
    return it == g_modellLinien.end() ? 0U : it->second.ecken.size();
}

}  // namespace bhed::gui::karteneditor
