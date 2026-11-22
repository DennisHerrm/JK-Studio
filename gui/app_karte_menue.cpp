// app_karte_menue.cpp - Karten-Editor: Farben, Symbole, Menueleiste,
// Werkzeugleisten und Statuszeile wie NetRadiant-Custom.
//
// Portiert aus NetRadiant-Custom (Stand master 2026): radiant/mainframe.cpp
// (create_main_menu, create_main_toolbar, create_main_statusbar,
// MainFrame::SetGridStatus), radiant/filterbar.cpp (create_filter_toolbar,
// FilterToolbarHandler: Rechtsklick), radiant/gtkmisc.cpp (ToolbarItems:
// versteckte Knoepfe, Kontextmenue der Leisten, toolbar_action_set_tooltip),
// radiant/colors.cpp (g_ColoursMenu, Viewports-Themen als Menueeintraege),
// radiant/qe3.cpp (QE_brushCountChange),
// radiant/mru.cpp (Menueeintraege).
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
#include "fenster_dock.h"   // dock1: Menue "Fenster"
#include "hilfe.h"   // H1: der Helfer im Help-Menue
#include "karte_gpu.h"   // D3D12 Runde 2: kartegpu::mipsWieSpiel
#include "karteneditor.h"

#include "app_internal.h"
#include "bhed/karte/patchbefehle.h"   // Stufe 9d: Patch-Bruecke

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>

namespace bhed::gui::karteneditor {

using befehle::Knopf;
using befehle::MenueArt;
using befehle::MenueEintrag;

namespace {

Editor& e() { return editor(); }

// Die Farben kommen aus dem Farbschema des Programms (bhed/theme.h, Ansicht >
// Farbgebung) - Entscheidung shank: die Farben muessen nicht wie NRC sein,
// Anordnung, Menues, Knoepfe und Bedienung schon.
ImU32 stil(ImGuiCol c, float a = 1.0F) { return ImGui::GetColorU32(c, a); }

bool hellesThema() {
    const ImVec4 w = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    return 0.2126F * w.x + 0.7152F * w.y + 0.0722F * w.z > 0.5F;
}

// --- Symbole ----------------------------------------------------------------
// Eigene Vektorsymbole im Stil des Programms (karte_vektoricons.cpp) statt
// NRCs Bitmaps - shank: "moderner ... aber dieselbe Positionen". Gesperrt
// (QIcon::Disabled) in der Farbe fuer gesperrten Text.
void symbolZeichnen(ImDrawList* dl, const char* name, ImVec2 a, float g, bool aktiv) {
    const ImVec4 f = aktiv ? karteIconFarbe(name) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    (void)karteIcon(dl, name, ImVec2{std::floor(a.x), std::floor(a.y)}, g, ImGui::GetColorU32(f));
}

std::string stufeText(const std::string& befehl) {
    const befehle::Befehl* b = befehle::finden(befehl);
    char z[160];
    // Plugin-Befehle ("bobToolz::...") ohne Eintrag in der Tabelle: Stufe 4
    // (prtview kam in Stufe 3, die uebrigen Plugins kommen in Stufe 4).
    const int stufe = b != nullptr ? b->stufe : (befehl.find("::") != std::string::npos ? 4 : 2);
    std::snprintf(z, sizeof(z), tr(Str::KeStufe), stufe);
    return z;
}

// --- Menues -------------------------------------------------------------------
//
// Gezeichnet wie QMenu (app_karte_qtmenue.cpp): Zeilen, Trenner, Breite,
// Symbol, Haken und Mnemonik nach Qt 5.15 / Fusion / dark.qss.

// Das Symbol eines Befehls, wenn er einen Werkzeugknopf hat (QMenu zeigt das
// Symbol der Aktion, dasselbe QAction wie der Werkzeugknopf, z. B. Modify >
// Components).
const char* knopfBild(const std::string& befehl) {
    static std::map<std::string, const char*> bilder;
    if (bilder.empty()) {
        for (const auto* l : {&befehle::werkzeugleiste(), &befehle::filterleiste(), &befehle::pluginleiste()}) {
            for (const Knopf& k : *l) {
                if (!k.trenner && k.befehl[0] != 0 && k.bild[0] != 0) { bilder.emplace(k.befehl, k.bild); }
            }
        }
    }
    const auto it = bilder.find(befehl);
    return it != bilder.end() ? it->second : nullptr;
}

// Exklusive Aktionen (QActionGroup) zeigen einen Punkt statt des Kaestchens:
// das Raster (grid.cpp:224-227) und das GUI-Thema (theme.cpp:160).
bool exklusiv(const std::string& befehl) { return befehl.rfind("SetGrid", 0) == 0; }

void listeZeichnen(const std::string& name);

// Die Eintraege ab i bis zum passenden Ende (create_*_menu).
void eintraegeZeichnen(const std::vector<MenueEintrag>& liste, std::size_t& i) {
    Editor& ed = e();
    bool letzterTrenner = true;   // separatorsCollapsible: keine Trenner am Anfang/doppelt
    for (; i < liste.size(); ++i) {
        const MenueEintrag& m = liste[i];
        if (m.art == MenueArt::Ende) { return; }
        if (!befehle::bedingungGilt(m.bedingung, ed.anordnung, ed.gruppenDialogEingebaut)) {
            if (m.art == MenueArt::Unter) {   // ganzen Zweig ueberspringen
                int tiefe = 1;
                while (tiefe > 0 && ++i < liste.size()) {
                    if (liste[i].art == MenueArt::Unter) { ++tiefe; }
                    if (liste[i].art == MenueArt::Ende) { --tiefe; }
                }
            }
            continue;
        }
        switch (m.art) {
        case MenueArt::Trenner: {
            // Nur zeichnen, wenn danach noch etwas Sichtbares kommt.
            bool folgt = false;
            for (std::size_t k = i + 1; k < liste.size() && liste[k].art != MenueArt::Ende; ++k) {
                if (liste[k].art != MenueArt::Trenner &&
                    befehle::bedingungGilt(liste[k].bedingung, ed.anordnung, ed.gruppenDialogEingebaut)) {
                    folgt = true;
                    break;
                }
            }
            if (!letzterTrenner && folgt) {
                qtTrenner();
                letzterTrenner = true;
            }
            break;
        }
        case MenueArt::Punkt:
        case MenueArt::Haken: {
            const std::string befehl = m.befehl;
            const bool da = nachgebaut(befehl);
            const std::string taste = ed.belegung.text(befehl);   // rc612 NUMPAD: auch die Zweittaste ("1 / Num+1")
            const std::string id = std::string(trK(m.str)) + "###" + befehl + std::to_string(i);
            QtPunkt p;
            p.id = id.c_str();
            p.nrc = m.text;
            p.taste = taste.c_str();
            p.haken = m.art == MenueArt::Haken && angehakt(befehl);
            p.aktiv = da;
            p.art = m.art == MenueArt::Haken ? (exklusiv(befehl) ? QtArt::Exklusiv : QtArt::Pruefbar) : QtArt::Normal;
            p.bild = knopfBild(befehl);
            if (!da) { p.tooltip = stufeText(befehl); }
            if (qtPunkt(p)) { (void)ausfuehren(befehl); }
            letzterTrenner = false;
            break;
        }
        case MenueArt::Ruf: {
            // Eigene Rueckrufe (Set 2D Background image, Bug report, About).
            const std::string id = std::string(trK(m.str)) + "###ruf" + std::to_string(i);
            const bool da = nachgebaut(m.befehl);
            QtPunkt p;
            p.id = id.c_str();
            p.nrc = m.text;
            p.aktiv = da;
            if (!da) { p.tooltip = stufeText(m.befehl); }
            if (qtPunkt(p)) { (void)ausfuehren(m.befehl); }
            letzterTrenner = false;
            break;
        }
        case MenueArt::Unter: {
            const std::string id = std::string(trK(m.str)) + "###unter" + std::to_string(i);
            if (qtMenueAnfang(id.c_str(), true, m.text)) {
                if (qtMenueAbgerissen()) { abreissen(i + 1, id, trK(m.str), ImGui::GetWindowPos().x, ImGui::GetWindowPos().y); }
                ++i;
                eintraegeZeichnen(liste, i);
                qtMenueEnde();
            } else {
                int tiefe = 1;
                while (tiefe > 0 && ++i < liste.size()) {
                    if (liste[i].art == MenueArt::Unter) { ++tiefe; }
                    if (liste[i].art == MenueArt::Ende) { --tiefe; }
                }
            }
            letzterTrenner = false;
            break;
        }
        case MenueArt::Liste:
            listeZeichnen(m.befehl);
            letzterTrenner = false;
            break;
        case MenueArt::Menue:
        case MenueArt::Ende:
            break;
        }
    }
}

// Ein ausgegrauter Eintrag einer Liste.
void grauerPunkt(const char* text, const std::string& tooltip, QtArt art = QtArt::Normal, const float* farbe = nullptr) {
    QtPunkt p;
    p.id = text;
    p.aktiv = false;
    p.art = art;
    p.farbe = farbe;
    p.tooltip = tooltip;
    (void)qtPunkt(p);
}

// --- dynamische Listen ---------------------------------------------------------

// themes/_colors/*.json (Directory_forEach, alphabetisch)
const char* const kViewportThemen[] = {"Adwaita Dark", "Black and Green", "Blender Dark", "Blender Lighter", "Green",
                                       "Maya.Max.Lightwave Emulation", "Q3Radiant Original", "QE4 Original"};

void listeZeichnen(const std::string& name) {
    Editor& ed = e();
    if (name == "MRU") {
        // MRU_constructMenu (mru.cpp:186-236): "&1" .. "&9"
        if (!ed.zuletztGeladen) {
            ed.zuletztGeladen = true;
            ed.zuletzt.setzen(g_app->settings.karteZuletzt);
        }
        const karte::ZuletztListe& z = ed.zuletzt;
        for (std::size_t i = 0; i < karte::ZuletztListe::kMax; ++i) {
            if (i > 0 && i >= z.anzahl()) { break; }
            const std::string mitUnd = z.beschriftung(i);
            const std::string roh = karte::ohneMnemonik(mitUnd);
            const std::string text = (roh == "Recent Files" ? std::string(trK(Str::KeRecentFiles)) : roh) + "###karteMru" +
                                     std::to_string(i);
            QtPunkt p;
            p.id = text.c_str();
            p.nrc = mitUnd.c_str();
            p.aktiv = i < z.anzahl();
            if (qtPunkt(p)) { zuletztOeffnen(i); }
        }
    } else if (name == "Viewportthemen") {
        // themes/_colors/*.json (colors.cpp:218-226) - die Farben folgen hier
        // dem Farbschema des Programms (Entscheidung shank), die Eintraege
        // stehen da, ausgegraut.
        for (const char* t : kViewportThemen) { grauerPunkt(t, tr(Str::KeFarbenProgramm)); }
    } else if (name == "GuiThemen") {
        // theme_construct_menu (theme.cpp, NRC 20260114: vier Themen in einer
        // QActionGroup; die drei weiteren gibt es erst in master)
        for (const char* t : {"Default", "Fusion", "Dark", "Darker"}) { grauerPunkt(t, tr(Str::KeFarbenProgramm), QtArt::Exklusiv); }
    } else if (name == "Farben") {
        // g_ColoursMenu (colors.cpp:153-171): je Farbe ein Eintrag, das
        // Farbfeld als Symbol der Aktion.
        for (const FarbEintrag& f : farbEintraege()) {
            const Farben::F3& c = ed.farben.*(f.feld);
            grauerPunkt(f.text, tr(Str::KeFarbenProgramm), QtArt::Normal, c.data());
        }
    } else if (name == "Transforms") {
        // Modify > Repeat (mainframe.cpp:1116-1131): vier Eintraege, deren Text
        // TransformsObserved (selection.cpp:918-940) setzt - ' ' bzw. 'x' (nicht
        // die Identitaet), dann die wiederholbare Verschiebung, Drehung,
        // Skalierung, Scherung; resetTransforms() setzt sie gleich zu Beginn.
        // Ein Klick setzt nur diesen Teil zurueck (resetTransforms( mode )).
        for (int i = 0; i < 4; ++i) {
            const std::string t = ed.bearbeitung.transformText(i);
            const std::string id = t + "###karteTransform" + std::to_string(i);
            QtPunkt p;
            p.id = id.c_str();
            p.nrc = t.c_str();
            if (qtPunkt(p)) { ed.bearbeitung.transformZuruecksetzen(i); }
        }
    } else if (name == "Build") {
        bauMenueEintraegeZeichnen();   // Build_constructMenu (app_karte_bau.cpp)
    } else if (name == "Plugins") {
        // create_plugins_menu (pluginmenu.cpp:131) mit PluginsMenu_populate:
        // je Plugin ein Untermenue (Modulname), Eintraege von hinten nach
        // vorn (PlugInMenu_Add); die Plugins kommen in Stufe 3.
        const auto& liste = befehle::pluginEintraege();
        for (std::size_t i = 0; i < liste.size();) {
            const std::string menue = liste[i].menue;
            std::size_t j = i;
            while (j < liste.size() && menue == liste[j].menue) { ++j; }
            if (qtMenueAnfang((menue + "##plugin").c_str())) {
                bool letzterTrenner = true;
                for (std::size_t k = i; k < j; ++k) {
                    if (liste[k].titel[0] == 0) {
                        if (!letzterTrenner) { qtTrenner(); }
                        letzterTrenner = true;
                        continue;
                    }
                    const std::string text = karte::ohneMnemonik(liste[k].titel) + "##pl" + liste[k].befehl;
                    const std::string befehl = liste[k].befehl;
                    const bool da = nachgebaut(befehl);
                    const std::string taste = e().belegung.text(befehl);
                    QtPunkt p;
                    p.id = text.c_str();
                    p.nrc = liste[k].titel;
                    p.taste = taste.c_str();
                    p.aktiv = da;
                    p.bild = knopfBild(befehl);
                    if (!da) { p.tooltip = stufeText(befehl); }
                    if (qtPunkt(p)) { (void)ausfuehren(befehl); }
                    letzterTrenner = false;
                }
                qtMenueEnde();
            }
            i = j;
        }
    } else if (name == "ProgrammMisc") {
        // Stufe 3 Punkt 0b ("Eine Leiste, die umschaltet"): die Menueleiste des
        // Programms ist im Karten-Editor die von NRC. Was das Programm auch hier
        // braucht - Sprache, Farbschema, Skalierung - steht darum am Ende von
        // Misc (nicht in NRC; Abweichung). Dieselben Wirkungen wie im Menue
        // View des Programms (app.cpp drawMenu).
        qtTrenner();
        if (qtMenueAnfang((std::string(trK(Str::KeLLanguage)) + "###progsprache").c_str())) {
            for (const i18n::LanguageInfo& l : i18n::languages()) {
                const std::string id = std::string(l.nativeName) + "###progsprache" + std::to_string(static_cast<int>(l.language));
                QtPunkt p;
                p.id = id.c_str();
                p.art = QtArt::Exklusiv;
                p.haken = i18n::currentLanguage() == l.language;
                if (qtPunkt(p)) { i18n::setLanguage(l.language); }
            }
            qtMenueEnde();
        }
        if (qtMenueAnfang((std::string(trK(Str::KeLColorScheme)) + "###progfarben").c_str())) {
            for (const theme::Theme& th : theme::themes()) {
                const std::string id = std::string(th.name()) + "###progfarben" + th.id;
                QtPunkt p;
                p.id = id.c_str();
                p.art = QtArt::Exklusiv;
                p.haken = g_app->activeTheme != nullptr && g_app->activeTheme->id == th.id;
                if (qtPunkt(p)) {
                    g_app->activeTheme = &th;
                    g_app->themePending = true;
                }
            }
            qtMenueEnde();
        }
        if (qtMenueAnfang((std::string(trK(Str::KeLScaling)) + "###progskala").c_str())) {
            for (const int stufe : {75, 100, 125, 150, 175, 200, 250, 300}) {
                const float soll = static_cast<float>(stufe) / 100.0F;
                const std::string id = std::to_string(stufe) + " %###progskala" + std::to_string(stufe);
                QtPunkt p;
                p.id = id.c_str();
                p.art = QtArt::Exklusiv;
                p.haken = std::fabs(g_app->uiScale - soll) < 0.005F;
                if (qtPunkt(p)) { g_app->uiScale = soll; }
            }
            qtMenueEnde();
        }
    } else if (name == "ProgrammView") {
        // Stufe 8b: eigene Werkzeuge (nicht in NRC) vor den Programm-Einstellungen
        qtTrenner();
        {
            const std::string id = std::string(trK(Str::KeSpMenue)) + "###spielen";
            QtPunkt p;
            p.id = id.c_str();
            p.taste = "F6";
            p.tooltip = trK(Str::KeSpMenueTip);
            if (qtPunkt(p)) { spielenStarten(); }
        }
        {
            const std::string id = std::string(trK(Str::KeSpSpawn)) + "###spielenspawn";
            QtPunkt p;
            p.id = id.c_str();
            p.art = QtArt::Pruefbar;
            p.haken = e().spielen.startAnSpawn;
            p.tooltip = trK(Str::KeSpSpawnTip);
            if (qtPunkt(p)) {
                e().spielen.startAnSpawn = !e().spielen.startAnSpawn;
                einstellungenSpeichern();
            }
        }
        // Stufe 9 (eigene Funktionen, nicht in NRC): ein Untermenue fuer die Werkzeuge der Stufe 9 -
        // sechs eigene Untermenues direkt in View machten es hoeher als das Fenster
        {
            const std::string wz = std::string(trK(Str::KeWzMenue)) + "###werkzeuge9";
            if (qtMenueAnfang(wz.c_str())) {
                {   // Stufe 9 Punkt 11: Asset-Browser
                    const std::string ab = std::string(trK(Str::KeAbMenue)) + "###assetbrowser_an";
                    QtPunkt p;
                    p.id = ab.c_str();
                    p.art = QtArt::Pruefbar;
                    p.haken = assetBrowserOffen();
                    p.tooltip = trK(Str::KeAbTip);
                    if (qtPunkt(p)) { assetBrowserUmschalten(); }
                }
                {   // Stufe 9 Punkt 9: Texturen ueberblenden
                    const std::string ub = std::string(trK(Str::KeUbMenue)) + "###ueberblenden_an";
                    QtPunkt p;
                    p.id = ub.c_str();
                    p.art = QtArt::Pruefbar;
                    p.haken = ueberblendenOffen();
                    p.tooltip = trK(Str::KeUbTip);
                    if (qtPunkt(p)) { ueberblendenUmschalten(); }
                }
            // Stufe 9 Punkt 4 (eigene Funktion): Sprungweite und Platz pruefen
            {
                const std::string id = std::string(trK(Str::KeSjMenue)) + "###sprungpruefung";
                if (qtMenueAnfang(id.c_str())) {
                    const std::string pr = std::string(trK(Str::KeSjPruefen)) + "###sprungpruefen";
                    QtPunkt p;
                    p.id = pr.c_str();
                    p.aktiv = !e().sprungLaeuft;
                    p.tooltip = trK(Str::KeSjMenueTip);
                    if (qtPunkt(p)) { sprungPruefungStarten(); }
                    qtTrenner();
                    for (int st = 0; st <= 3; ++st) {
                        char z[160];
                        if (st == 0) {
                            std::snprintf(z, sizeof(z), "%s###sprungmacht0", trK(Str::KeSjOhneMacht));
                        } else {
                            std::snprintf(z, sizeof(z), trK(Str::KeSjMacht), st);
                            std::snprintf(z + std::strlen(z), sizeof(z) - std::strlen(z), "###sprungmacht%d", st);
                        }
                        QtPunkt m;
                        m.id = z;
                        m.art = QtArt::Exklusiv;
                        m.haken = e().sprungMacht == st;
                        m.tooltip = trK(Str::KeSjMachtTip);
                        if (qtPunkt(m)) {
                            e().sprungMacht = st;
                            einstellungenSpeichern();
                        }
                    }
                    qtTrenner();
                    const std::string le = std::string(trK(Str::KeSjLeeren)) + "###sprungleeren";
                    QtPunkt l;
                    l.id = le.c_str();
                    l.aktiv = static_cast<bool>(e().sprungBericht) || e().sprungLaeuft;
                    if (qtPunkt(l)) { sprungPruefungLeeren(); }
                    qtMenueEnde();
                }
            }
            // Stufe 9 Punkt 5 (eigene Funktion): NPC-Wege
            {
                const std::string id = std::string(trK(Str::KeNwMenue)) + "###npcwege";
                if (qtMenueAnfang(id.c_str())) {
                    const std::string ne = std::string(trK(Str::KeNwNetz)) + "###npcnetz";
                    QtPunkt p;
                    p.id = ne.c_str();
                    p.art = QtArt::Pruefbar;
                    p.haken = e().npcNetzZeigen;
                    p.tooltip = trK(Str::KeNwNetzTip);
                    if (qtPunkt(p)) { npcNetzUmschalten(); }
                    const std::string la = std::string(trK(Str::KeNwLauf)) + "###npclauf";
                    QtPunkt l;
                    l.id = la.c_str();
                    l.tooltip = trK(Str::KeNwLaufTip);
                    if (qtPunkt(l)) { (void)npcTestlaufStarten(); }
                    const std::string re = std::string(trK(Str::KeNwRennen)) + "###npcrennen";
                    QtPunkt r;
                    r.id = re.c_str();
                    r.art = QtArt::Pruefbar;
                    r.haken = e().npcRennen;
                    if (qtPunkt(r)) { e().npcRennen = !e().npcRennen; }
                    const std::string le = std::string(trK(Str::KeNwLeeren)) + "###npcleeren";
                    QtPunkt c;
                    c.id = le.c_str();
                    c.aktiv = static_cast<bool>(e().npcLauf);
                    if (qtPunkt(c)) { npcTestlaufLeeren(); }
                    qtMenueEnde();
                }
            }
            // Stufe 9 Punkt 6 (eigene Funktion): verknuepfte Prefabs
            {
                const std::string id = std::string(trK(Str::KeVbMenue)) + "###verbund";
                if (qtMenueAnfang(id.c_str())) {
                    const std::string ko = std::string(trK(Str::KeVbKopie)) + "###verbundkopie";
                    QtPunkt p;
                    p.id = ko.c_str();
                    p.tooltip = trK(Str::KeVbKopieTip);
                    if (qtPunkt(p)) { (void)verbundKopieBefehl(); }
                    const std::string lo = std::string(trK(Str::KeVbLoesen)) + "###verbundloesen";
                    QtPunkt l;
                    l.id = lo.c_str();
                    if (qtPunkt(l)) { (void)verbundLoesenBefehl(); }
                    qtMenueEnde();
                }
            }
            // Stufe 9 Punkt 7 (eigene Funktion): Kurven-Werkzeug
            {
                const std::string id = std::string(trK(Str::KeKuMenue)) + "###kurve";
                if (qtMenueAnfang(id.c_str())) {
                    const struct {
                        karte::KurvenArt art;
                        Str text;
                        const char* kennung;
                    } arten[] = {{karte::KurvenArt::Weg, Str::KeKuWeg, "###kurveweg"},
                                 {karte::KurvenArt::Rohr, Str::KeKuRohr, "###kurverohr"},
                                 {karte::KurvenArt::Gelaender, Str::KeKuGelaender, "###kurvegelaender"},
                                 {karte::KurvenArt::Bruecke, Str::KeKuBruecke, "###kurvebruecke"},
                                 {karte::KurvenArt::PfadEcken, Str::KeKuPfad, "###kurvepfad"},
                                 {karte::KurvenArt::Wegpunkte, Str::KeKuWegpunkte, "###kurvewegpunkte"}};
                    for (const auto& a : arten) {
                        const std::string t = std::string(trK(a.text)) + a.kennung;
                        QtPunkt p;
                        p.id = t.c_str();
                        p.tooltip = trK(Str::KeKuTip);
                        if (qtPunkt(p)) { (void)kurveBefehl(a.art); }
                    }
                    qtMenueEnde();
                }
            }
            // Stufe 9 Punkt 8 (eigene Funktion): Modelle verteilen
            {
                const std::string id = std::string(trK(Str::KeVtMenue)) + "###verteilen";
                if (qtMenueAnfang(id.c_str())) {
                    for (const int n : {10, 25, 50}) {
                        char z[160];
                        std::snprintf(z, sizeof(z), trKN(Str::KeVtAnzahl, n), n);
                        std::snprintf(z + std::strlen(z), sizeof(z) - std::strlen(z), "###verteilen%d", n);
                        QtPunkt p;
                        p.id = z;
                        p.tooltip = trK(Str::KeVtTip);
                        if (qtPunkt(p)) { (void)streuBefehl(n); }
                    }
                    qtMenueEnde();
                }
            }
            // Stufe 9 Punkt 9 (eigene Funktion): Gelaende formen
            {
                const std::string id = std::string(trK(Str::KeFoMenue)) + "###formen";
                if (qtMenueAnfang(id.c_str())) {
                    const std::string an = std::string(trK(Str::KeFoAn)) + "###formenan";
                    QtPunkt p;
                    p.id = an.c_str();
                    p.art = QtArt::Pruefbar;
                    p.haken = e().formen.an;
                    p.tooltip = trK(Str::KeFoTip);
                    if (qtPunkt(p)) { e().formen.an = !e().formen.an; }
                    qtTrenner();
                    const Str arten[4] = {Str::KeFoHeben, Str::KeFoSenken, Str::KeFoGlaetten, Str::KeFoEbnen};
                    for (int i = 0; i < 4; ++i) {
                        const std::string t = std::string(trK(arten[i])) + "###formenart" + std::to_string(i);
                        QtPunkt a;
                        a.id = t.c_str();
                        a.art = QtArt::Exklusiv;
                        a.haken = e().formen.art == i;
                        if (qtPunkt(a)) { e().formen.art = i; }
                    }
                    qtTrenner();
                    for (const int r : {64, 128, 256}) {
                        char z[96];
                        std::snprintf(z, sizeof(z), trK(Str::KeFoRadius), r);
                        std::snprintf(z + std::strlen(z), sizeof(z) - std::strlen(z), "###formenradius%d", r);
                        QtPunkt a;
                        a.id = z;
                        a.art = QtArt::Exklusiv;
                        a.haken = static_cast<int>(e().formen.radius) == r;
                        if (qtPunkt(a)) { e().formen.radius = static_cast<float>(r); }
                    }
                    qtMenueEnde();
                }
            }
                // CW-IMPORT Punkt 1 (eigene Funktion): die Testfigur - ein Untermenue (Zeigen F7, Geduckt, Marken, Modell, quer, Hierher).
                // PRUEF2 (Auftrag main 21.11.: das View-Menue passt ganz auf 1920 x 1080 bei 125 %): hier neben der Sprung- und
                // Platzpruefung, bis 21.11. direkt in View
                testfigurMenue();
                qtMenueEnde();
            }
        }
        // Stufe 7 Punkt 6b (shank: "settings in den Map editor auch einbauen das
        // man theme und language aendern kann"): die Einstellungen des Programms
        // als eigener Abschnitt am Ende von NRCs View-Menue (nicht in NRC;
        // Abweichung). Dieselben Wirkungen wie im Menue View des Programms
        // (app.cpp drawMenu: Zielspiel, Farbgebung, Sprache, Skalierung), dazu
        // die Knopfgroesse der Werkzeugleisten. Der Hinweis "Strg + Mausrad"
        // fehlt mit Absicht: im Karten-Editor gehoert das Rad den Ansichten
        // (NRC: XYWnd zoomt, CamWnd faehrt, der Texturbrowser rollt - auch mit Strg).
        if (qtMenueAnfang((std::string(trK(Str::KeAmMenue)) + "###ansichtsmodi").c_str())) {
            AnsichtsModiZustand& am = e().ansichtsmodi;
            const struct {
                Str text, tip;
                bool* wert;
                const char* id;
            } modi[4] = {{Str::KeAmDichte, Str::KeAmDichteTip, &am.dichte, "###amdichte"},
                         {Str::KeAmKollision, Str::KeAmKollisionTip, &am.kollision, "###amkollision"},
                         {Str::KeAmSicht, Str::KeAmSichtTip, &am.sichtbarkeit, "###amsicht"},
                         {Str::KeAmLast, Str::KeAmLastTip, &am.last, "###amlast"}};
            for (const auto& m : modi) {
                const std::string id = std::string(trK(m.text)) + m.id;
                QtPunkt p;
                p.id = id.c_str();
                p.art = QtArt::Pruefbar;
                p.haken = *m.wert;
                p.tooltip = trK(m.tip);
                if (qtPunkt(p)) {
                    *m.wert = !*m.wert;
                    ++e().sichtStand;
                }
            }
            qtMenueEnde();
        }
        {
            const std::string id = std::string(trK(Str::KeLgMenue)) + "###logikansicht";
            QtPunkt p;
            p.id = id.c_str();
            p.tooltip = trK(Str::KeLgMenueTip);
            if (qtPunkt(p)) { logikZeigen(); }
        }
        spiegelMenue();   // Stufe 8b Punkt 6
        {
            const std::string id = std::string(trK(Str::KeUlMenue)) + "###undoverlaufmenue";
            QtPunkt p;
            p.id = id.c_str();
            p.tooltip = trK(Str::KeUlMenueTip);
            if (qtPunkt(p)) { undoListeZeigen(); }
        }
        // TESTER1811, ECHTGLOW, EFXGRENZE: Show motion, Show weather, Glow, Effects as in game (Echtzeit-Ansicht der Kamera).
        // PRUEF2111 (Entscheidung main 21.11.): in einem Untermenue wie NRC - das View-Menue war mit den vier Eintraegen bei
        // Massstab 2 hoeher als die Arbeitsflaeche eines 1600 Punkte hohen Schirms (das Popup lag ueber der Menueleiste)
        if (qtMenueAnfang((std::string(trK(Str::KeEchtMenue)) + "###echtansicht").c_str())) {
            echtAnsichtSchalter("view");
            qtMenueEnde();
        }
        qtTrenner();
        // PRUEF2 (Auftrag main 21.11.: das View-Menue passt ganz auf 1920 x 1080 bei 125 %): die Programm-Einstellungen in einem
        // Untermenue wie die Echtzeit-Ansicht - bis 21.11. fuenf Untermenues direkt in View
        if (qtMenueAnfang((std::string(trK(Str::KeProgMenue)) + "###progeinst").c_str())) {
            if (qtMenueAnfang((std::string(trK(Str::ViewTarget)) + "###progziel").c_str())) {
                QtPunkt sp;
                const std::string spId = std::string(trK(Str::TargetSp)) + "###progzielsp";
                sp.id = spId.c_str();
                sp.art = QtArt::Exklusiv;
                sp.haken = !g_app->settings.mpZiel;
                if (qtPunkt(sp)) {
                    g_app->settings.mpZiel = false;
                    rebuildTree();
                }
                QtPunkt mp;
                const std::string mpId = std::string(trK(Str::TargetMp)) + "###progzielmp";
                mp.id = mpId.c_str();
                mp.art = QtArt::Exklusiv;
                mp.haken = g_app->settings.mpZiel;
                mp.tooltip = trK(Str::TargetMpHint);
                if (qtPunkt(mp)) {
                    g_app->settings.mpZiel = true;
                    rebuildTree();
                }
                qtMenueEnde();
            }
            if (qtMenueAnfang((std::string(trK(Str::ViewTheme)) + "###progviewfarben").c_str())) {
                for (const theme::Theme& th : theme::themes()) {
                    const std::string id = std::string(th.name()) + "###progviewfarben" + th.id;
                    QtPunkt p;
                    p.id = id.c_str();
                    p.art = QtArt::Exklusiv;
                    p.haken = g_app->activeTheme != nullptr && g_app->activeTheme->id == th.id;
                    if (qtPunkt(p)) {
                        g_app->activeTheme = &th;
                        g_app->themePending = true;
                    }
                }
                qtMenueEnde();
            }
            if (qtMenueAnfang((std::string(trK(Str::ViewLanguage)) + "###progviewsprache").c_str())) {
                for (const i18n::LanguageInfo& l : i18n::languages()) {
                    const std::string id = std::string(l.nativeName) + "###progviewsprache" + std::to_string(static_cast<int>(l.language));
                    QtPunkt p;
                    p.id = id.c_str();
                    p.art = QtArt::Exklusiv;
                    p.haken = i18n::currentLanguage() == l.language;
                    if (qtPunkt(p)) { i18n::setLanguage(l.language); }
                }
                qtMenueEnde();
            }
            if (qtMenueAnfang((std::string(trK(Str::ViewDpiScale)) + "###progviewskala").c_str())) {
                for (const int stufe : {75, 100, 125, 150, 175, 200, 250, 300}) {
                    const float soll = static_cast<float>(stufe) / 100.0F;
                    const std::string id = std::to_string(stufe) + " %###progviewskala" + std::to_string(stufe);
                    QtPunkt p;
                    p.id = id.c_str();
                    p.art = QtArt::Exklusiv;
                    p.haken = std::fabs(g_app->uiScale - soll) < 0.005F;
                    if (qtPunkt(p)) { g_app->uiScale = soll; }
                }
                qtMenueEnde();
            }
            if (qtMenueAnfang((std::string(trK(Str::KeKnopfGroesse)) + "###progviewknopf").c_str())) {
                const Str namen[3] = {Str::KeKnopfKlein, Str::KeKnopfNormal, Str::KeKnopfGross};
                for (int stufe = 0; stufe < 3; ++stufe) {
                    const std::string id = std::string(trK(namen[stufe])) + "###progviewknopf" + std::to_string(stufe);
                    QtPunkt p;
                    p.id = id.c_str();
                    p.art = QtArt::Exklusiv;
                    p.haken = mass::knopfStufe == stufe;
                    if (qtPunkt(p)) { knopfGroesseSetzen(stufe); }
                }
                qtMenueEnde();
            }
            qtMenueEnde();
        }
    } else if (name == "ProgrammModify") {
        // CW-IMPORT Punkte 3 bis 6 (eigene Werkzeuge, nicht in NRC): ein Untermenue am Ende von Modify
        qtTrenner();
        cwWerkzeugMenue();
    } else if (name == "ProgrammGrid") {
        // rc612 NUMPAD (eigene Einstellung, nicht in NetRadiant-Custom): der Ziffernblock setzt das Raster
        qtTrenner();
        const std::string id = std::string(trK(Str::KeZbRaster)) + "###progziffernblock";
        QtPunkt p;
        p.id = id.c_str();
        p.art = QtArt::Pruefbar;
        p.haken = e().belegung.ziffernblockRaster();
        p.tooltip = trK(Str::KeZbRasterTip);
        if (qtPunkt(p)) { ziffernblockSetzen(!e().belegung.ziffernblockRaster()); }
    } else if (name == "ProgrammTexturen") {
        // rc609 K (eigene Funktion, nicht in NetRadiant-Custom): das Fenster "Texturen der Karte"
        qtTrenner();
        const std::string id = std::string(trK(Str::TxlMenue)) + "###progtexliste";
        QtPunkt p;
        p.id = id.c_str();
        p.tooltip = trK(Str::TxlMenueTip);
        if (qtPunkt(p)) { texturListeOeffnen(); }
    } else if (name == "ProgrammCurve") {
        // Stufe 9d (eigene Funktion, nicht in NetRadiant-Custom): Patch-Bruecke zwischen zwei Patch-Kanten
        const std::string id = std::string(trK(Str::KePbMenue)) + "###progpatchbruecke";
        QtPunkt p;
        p.id = id.c_str();
        p.tooltip = trK(Str::KePbTip);
        if (qtPunkt(p)) {
            karte::Protokoll pr;
            (void)karte::patchBruecke(e().karte, pr);
            konsoleProtokoll(pr);
            auswahlGeaendert();
        }
    } else if (name == "ProgrammDatei") {
        // Stufe 4 Punkt 1: File > Open .bsp... (nach Import...)
        const std::string id = std::string(trK(Str::KeLOpenBsp)) + "###progbspoeffnen";
        QtPunkt p;
        p.id = id.c_str();
        if (qtPunkt(p)) { bspOeffnenDialog(); }
        // rc609 B2 (eigene Funktion): die Karte der offenen Mission - der Bau schreibt in ihre Datei,
        // der Mission-Tab laedt danach nach
        const std::string km = std::string(trK(Str::KmMenue)) + "###progkartemission";
        QtPunkt m;
        m.id = km.c_str();
        m.aktiv = karteDerMissionMoeglich();
        m.tooltip = m.aktiv ? std::string(trK(Str::KmMenueTip)) + "\n" + karteDerMissionName() : std::string(trK(Str::KmKeineMission));
        if (qtPunkt(m)) { (void)karteDerMissionBearbeiten(); }
        // Stufe 9 Punkt 2 (eigene Funktion): Geometrie als Brushes importieren
        const std::string gi = std::string(trK(Str::KeGiMenue)) + "###proggeoimport";
        QtPunkt g;
        g.id = gi.c_str();
        g.tooltip = trK(Str::KeGiMenueTip);
        if (qtPunkt(g)) { geoImportOeffnen(); }
        // ASEB (eigene Funktion): die gewaehlten misc_model in Brushes umwandeln (dasselbe Fenster)
        const std::string mb = std::string(trK(Str::KeMbMenue)) + "###progmodellbrushes";
        QtPunkt mp;
        mp.id = mb.c_str();
        mp.aktiv = modellZuBrushesMoeglich();
        mp.tooltip = mp.aktiv ? std::string(trK(Str::KeMbTip)) : std::string(trK(Str::KeMbTip)) + "\n" + trK(Str::KeMbKeins);
        if (qtPunkt(mp)) { modellZuBrushesOeffnen(); }
        // Stufe 9 Punkt 10 (eigene Funktion): fuer Blender exportieren (zurueck mit dem Eintrag davor)
        const std::string bl = std::string(trK(Str::KeBlMenue)) + "###progblender";
        QtPunkt b;
        b.id = bl.c_str();
        b.tooltip = trK(Str::KeBlTip);
        if (qtPunkt(b)) { (void)blenderExport(std::string()); }
    } else if (name == "ProgrammHilfeOben") {
        // "Manual" (OpenManual, F1): bei NRC registriert, der Menuepunkt aber
        // auskommentiert (mainframe.cpp:1214) - hier das Handbuch des Programms.
        const std::string id = std::string(trK(Str::KeLManual)) + "###proghandbuch";
        QtPunkt p;
        p.id = id.c_str();
        p.taste = "F1";
        if (qtPunkt(p)) { (void)ausfuehren("OpenManual"); }
        // H1: der Helfer ("Was willst du tun?") - im Hauptprogramm F1, hier
        // bleibt F1 NetRadiants OpenManual (Abweichung: nicht in NRC). Wie
        // Manual und About folgt er "Begriffe wie NetRadiant" (trK): sonst stand
        // er als einzige Zeile des Menues in der Programmsprache.
        const std::string hid = std::string(trK(Str::HlfMenu)) + "###proghelfer";
        QtPunkt h;
        h.id = hid.c_str();
        if (qtPunkt(h)) { hilfeOeffnen(); }
    } else if (name == "ProgrammHilfeUnten") {
        // About des Programms (Abweichung: nicht in NRC)
        const std::string id = std::string(trK(Str::KeLAboutBehavEd)) + "###progueber";
        QtPunkt p;
        p.id = id.c_str();
        if (qtPunkt(p)) { g_app->aboutOpen = true; }
    } else if (name == "Hilfe") {
        // create_game_help_menu (help.cpp:112): global.xlink "General" und
        // game.xlink des Spiels - Verweise auf NRCs docs/ und das JA-SDK.
        static const char* const kGeneral[] = {
            "Mouse Shortcuts", "Complete list of Q3map2 command line parameters", "Complete list of entity keys",
            "Shader Manual", "q3map2 handbook", "Additional map compiler features", "Additional map editor features",
            "Editor features presentation", "Q3Map2 - FS20 - R5 readme", "Blendmodes cheatsheet", "MBSPC documentation",
            "iD Tech 3 mapping trello"};
        if (qtMenueAnfang("General")) {
            for (const char* t : kGeneral) { grauerPunkt(t, tr(Str::KeNichtDabei)); }
            qtMenueEnde();
        }
        static const char* const kJa[] = {"Tutorial: Mapping in NRC for JKA/MBII", "About Jedi Academy editing package",
                                          "Jedi Academy Tools disclaimer", "Jedi Academy SDK readme",
                                          "Bot waypoint tutorial", "ICARUS Manual", "Using EffectsEd", "How to play Siege",
                                          "Jedi Academy forum @ Raven Software",
                                          "Jedi Academy Editing forum @ MapCenter"};
        // game.xlink des Spiels unter dessen Namen (ja.game: name="Jedi
        // Knight Jedi Academy"); jk2.game hat keine game.xlink - kein Untermenue.
        if (e().spielStand != kRegelwerkJediOutcast && qtMenueAnfang("Jedi Knight Jedi Academy")) {
            for (const char* t : kJa) { grauerPunkt(t, tr(Str::KeNichtDabei)); }
            qtMenueEnde();
        }
    }
}

}  // namespace

// --- Farben (colors.cpp:153-171) ----------------------------------------------

const std::vector<FarbEintrag>& farbEintraege() {
    static const std::vector<FarbEintrag> v = {
        {"Texture Browser Background...", "ColorTexBroBackground", &Farben::texBro},
        {"Model Browser Background...", "ColorModBroBackground", &Farben::modBro},
        {"Camera Background...", "ColorCameraBackground", &Farben::kameraHinten},
        {"Grid Background...", "ColorGridBackground", &Farben::rasterHinten},
        {"Grid Major...", "ColorGridMajor", &Farben::rasterGross},
        {"Grid Minor...", "ColorGridMinor", &Farben::rasterKlein},
        {"Grid Text...", "ColorGridText", &Farben::rasterText},
        {"Grid _blocksize Blocks...", "ColorGridBlocks", &Farben::rasterBlock},
        {"Grid Worldspawn...", "ColorGridWorldspawn", &Farben::pinsel},
        {"Grid Selection and Sizing...", "ColorGridSelection", &Farben::auswahl},
        {"Camera Selection...", "ColorCameraSelection", &Farben::auswahl3d},
        {"Clipper Split...", "ColorClipperSplit", &Farben::clipper},
        {"Active Grid Name and Outline...", "ColorGridActive", &Farben::ansichtName},
        {"Camera Icon...", "ColorCameraIcon", &Farben::kamera},
        {"Axis X...", "ColorAxisX", &Farben::achseX},
        {"Axis Y...", "ColorAxisY", &Farben::achseY},
        {"Axis Z...", "ColorAxisZ", &Farben::achseZ},
    };
    return v;
}

// --- Farben der Ansichten aus dem Farbschema des Programms ------------------
//
// NRCs Rollen (g_xywindow_globals, g_camwindow_globals, colors.cpp) mit
// Werten aus dem Farbschema: Hintergrund der 2D-Ansicht = Listenflaeche,
// Rasterlinien = Text, schwach bzw. staerker eingemischt, Auswahl und aktive
// Ansicht = Hervorhebung des Schemas. Die Achsen bleiben rot, gruen, blau
// (render.h:291), die Entities behalten die Farben ihrer Klassen.
void farbenAusThema() {
    Editor& ed = e();
    const auto f3 = [](const ImVec4& v) { return Farben::F3{v.x, v.y, v.z}; };
    const auto mische = [](const ImVec4& a, const ImVec4& b, float t) {
        return Farben::F3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
    };
    const ImVec4 hinten = ImGui::GetStyleColorVec4(ImGuiCol_ChildBg).w > 0.5F ? ImGui::GetStyleColorVec4(ImGuiCol_ChildBg)
                                                                             : ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    const ImVec4 text = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    ImVec4 akzent = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    if (const theme::Theme* t = g_app->activeTheme) { akzent = ImVec4{t->accent.r, t->accent.g, t->accent.b, 1.0F}; }
    Farben& f = ed.farben;
    f.rasterHinten = f3(hinten);
    f.rasterKlein = mische(hinten, text, 0.07F);
    f.rasterGross = mische(hinten, text, 0.16F);
    f.rasterText = f3(text);
    f.rasterBlock = f3(akzent);
    f.pinsel = mische(hinten, text, 0.8F);
    f.auswahl = f3(akzent);
    f.auswahl3d = f3(akzent);
    f.clipper = mische(akzent, text, 0.35F);
    f.ansichtName = f3(akzent);
    f.kamera = f3(akzent);
    f.kameraHinten = f3(ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
    f.texBro = f3(hinten);
    f.modBro = f3(hinten);
}

bool symbol(const char* name, float groesse, bool hell) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImVec4 f = hell ? karteIconFarbe(name) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    const bool da = karteIcon(ImGui::GetWindowDrawList(), name, ImVec2{std::floor(p.x), std::floor(p.y)}, groesse,
                              ImGui::GetColorU32(f));
    ImGui::Dummy(ImVec2{groesse, groesse});
    return da;
}

// --- Menueleiste (create_main_menu, mainframe.cpp:1225) ---------------------
//
// Lage der Eintraege wie QMenuBarPrivate::calcActionRects (qmenubar.cpp:
// 409-480): Feld = Textbreite + 8 (CT_MenuBarItem, Fusion), Abstand 6
// (PM_MenuBarItemSpacing), der erste bei 6; der Text mittig, also 4 nach dem
// Feldanfang. ImGui verlaengert die Hervorhebung eines Menuetitels um
// ItemSpacing.x nach beiden Seiten (BeginMenu verdoppelt es fuer Selectable),
// darum ItemSpacing.x = 4: Hervorhebung = Text + 8 = Qts Feld.

void zeichneMenueleiste() {
    if (!ImGui::BeginMenuBar()) { return; }
    const float s = massstab();
    if (!e().menueNrcStil) {
        // Stufe 7 Punkt 6b: die Leiste im Stil des Programms (app.cpp drawMenu) -
        // dieselben Menues, Eintraege und Wirkungen, Lage und Schrift des Programms.
        const auto& liste = befehle::menues();
        for (std::size_t i = 0; i < liste.size(); ++i) {
            if (liste[i].art != MenueArt::Menue) { continue; }
            const char* text = trK(liste[i].str);
            const ImVec2 vor = ImGui::GetCursorScreenPos();
            const float b = ImGui::CalcTextSize(text).x + ImGui::GetStyle().ItemSpacing.x * 2.0F;
            merkeFeld(std::string("Menue:") + text, static_cast<int>(std::lround((vor.x - bildpunkt(0, 0).x) / s)), 0,
                      static_cast<int>(std::lround(b / s)), static_cast<int>(std::lround(ImGui::GetFrameHeight() / s)));
            const std::string id = std::string(text) + "###menue" + std::to_string(i);
            if (e().menueOeffnen == static_cast<int>(i)) {   // Alt + Mnemonik (QMenuBar)
                ImGui::OpenPopup(id.c_str());
                e().menueOeffnen = -1;
            }
            if (qtMenueAnfang(id.c_str(), true, liste[i].text)) {
                if (qtMenueAbgerissen()) { abreissen(i + 1, id, text, ImGui::GetWindowPos().x, ImGui::GetWindowPos().y); }
                ++i;
                eintraegeZeichnen(liste, i);
                qtMenueEnde();
            }
        }
        dock::menue(3);   // dock1: Panels in eigene Fenster, Anordnungen (nicht in NRC)
        ImGui::EndMenuBar();
        return;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                        ImVec2{static_cast<float>(mass::kMenuePolster) * 0.5F * s, ImGui::GetStyle().ItemSpacing.y});
    const float halb = std::trunc(static_cast<float>(mass::kMenuePolster) * 0.5F * s * 0.5F);   // BeginMenu: += IM_TRUNC(ItemSpacing.x * 0.5)
    const float zeile = ImGui::GetCursorScreenPos().y;
    int x = mass::kMenueAbstand;
    const auto& liste = befehle::menues();
    for (std::size_t i = 0; i < liste.size(); ++i) {
        if (liste[i].art != MenueArt::Menue) { continue; }
        const char* text = trK(liste[i].str);
        // fm.size(): boundingRect(...).size() - das Rechteck auf ganze
        // logische Punkte aufgerundet (QRectF::toAlignedRect). Am Foto
        // nachgemessen: aufgerundet stehen alle zwoelf Titel auf dem Punkt.
        const int w = static_cast<int>(std::ceil(ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.0F, text).x / s - 0.001F));
        merkeFeld(std::string("Menue:") + text, x, 0, w + mass::kMenuePolster, mass::kMenueH);
        ImGui::SetCursorScreenPos(ImVec2{bildpunkt(x, 0).x + static_cast<float>(mass::kMenuePolster) * 0.5F * s - halb, zeile});
        const std::string id = std::string(text) + "###menue" + std::to_string(i);
        if (e().menueOeffnen == static_cast<int>(i)) {   // Alt + Mnemonik (QMenuBar)
            ImGui::OpenPopup(id.c_str());
            e().menueOeffnen = -1;
        }
        // CE_MenuBarItem (Fusion): Text mit Qt::TextShowMnemonic - unterstrichen
        const ImVec2 textPos{bildpunkt(x, 0).x + static_cast<float>(mass::kMenuePolster) * 0.5F * s,
                             zeile + ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset};
        qtUnterstreichen(ImGui::GetWindowDrawList(), textPos, text, qtMnemonik(liste[i].text, text), stil(ImGuiCol_Text));
        if (qtMenueAnfang(id.c_str(), true, liste[i].text)) {
            if (qtMenueAbgerissen()) { abreissen(i + 1, id, text, ImGui::GetWindowPos().x, ImGui::GetWindowPos().y); }
            ++i;
            eintraegeZeichnen(liste, i);
            qtMenueEnde();
        }
        x += w + mass::kMenuePolster + mass::kMenueAbstand;
    }
    // dock1: das Menue "Fenster" hinter NRCs Menues (nicht in NRC) - Panels in
    // eigene Fenster, Anordnungen speichern, laden, zuruecksetzen.
    ImGui::SetCursorScreenPos(ImVec2{bildpunkt(x, 0).x + static_cast<float>(mass::kMenuePolster) * 0.5F * s - halb, zeile});
    dock::menue(3);
    ImGui::PopStyleVar();
    ImGui::EndMenuBar();
}

// --- Werkzeugleisten -------------------------------------------------------------
//
// dark.qss "QToolBar": Rand 1, padding 3, spacing 0; Griff 9
// (PM_ToolBarHandleExtent); Knoepfe 31 x 31 mit Symbol 24; Trenner 8.
// Erster Knopf also 13 vom Rand, 4 von oben (gemessen: 13 und 4).

namespace {

bool g_rechtsklickBehandelt = false;

// Ein Knopf einer QToolBar an der Stelle (x, y) in logischen Punkten.
void knopf(const Knopf& k, int x, int y) {
    Editor& ed = e();
    const float s = massstab();
    const std::string befehl = k.befehl;
    const bool da = befehl.empty() ? false : nachgebaut(befehl);
    ed.knoepfeImBild.push_back(befehl);
    merkeFeld("Knopf:" + (befehl.empty() ? std::string(k.bild) : befehl), x, y, mass::knopf(), mass::knopf());
    const std::string id = std::string("##knopf") + (befehl.empty() ? k.bild : befehl);
    const ImVec2 a = bildpunkt(x, y);
    const ImVec2 b = bildpunkt(x + mass::knopf(), y + mass::knopf());
    ImGui::SetCursorScreenPos(a);
    ImGui::InvisibleButton(id.c_str(), ImVec2{b.x - a.x, b.y - a.y}, ImGuiButtonFlags_MouseButtonLeft);
    const bool hover = ImGui::IsItemHovered();
    const bool an = k.schalter && angehakt(befehl);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    // Knopfstil des Programms (iconKnopf, uiicons.cpp): ruhend ohne Flaeche,
    // eingeschaltet (QToolButton checked) in der Farbe gedrueckter Knoepfe,
    // unter der Maus hervorgehoben, abgerundet. Platz und Groesse wie NRC.
    const ImGuiStyle& st = ImGui::GetStyle();
    ImVec4 grund{0.0F, 0.0F, 0.0F, 0.0F};
    if (an) {
        grund = st.Colors[ImGuiCol_ButtonActive];
        grund.w = std::max(grund.w, 0.55F);
    }
    if (hover && da) { grund = st.Colors[ImGui::IsItemActive() ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered]; }
    if (grund.w > 0.0F) { dl->AddRectFilled(a, b, ImGui::GetColorU32(grund), st.FrameRounding + 2.0F); }
    // Das Symbol 24 x 24 mittig (QToolButton: Rand 1 + padding 1 + 1,5).
    const float g = std::round(static_cast<float>(mass::symbol()) * s);
    symbolZeichnen(dl, k.bild, ImVec2{std::floor(a.x + (b.x - a.x - g) * 0.5F), std::floor(a.y + (b.y - a.y - g) * 0.5F)}, g, da);
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && da) { (void)ausfuehren(befehl); }
    // FilterToolbarHandler (filterbar.cpp:104-118): Rechtsklick auf einen
    // Filterknopf mit eigener Handlung fuehrt sie beim Druecken (auch beim
    // Doppelklick) aus; das Kontextmenue (unter Windows beim Loslassen,
    // WM_CONTEXTMENU) wird dort geschluckt.
    if (hover && k.rechtsklick[0] != 0) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) { filterleisteRechtsklick(k); }
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) { g_rechtsklickBehandelt = true; }   // eventFilter: return true
    }
    if (hover) {
        std::vector<std::string> zeilen;
        std::stringstream ss(k.beschreibung);
        std::string zeile;
        std::size_t z = 0;
        while (std::getline(ss, zeile)) {
            const bool tab = !zeile.empty() && zeile[0] == '\t';
            std::string text = tab ? zeile.substr(1) : zeile;
            if (z < k.zeilen.size() && k.zeilen[z] != Str::Count) { text = tr(k.zeilen[z]); }
            zeilen.push_back((tab ? "    " : "") + text);
            ++z;
        }
        std::string taste = ed.belegung.text(befehl);
        if (taste.empty() && befehl == "BhedTestFigure") { taste = "F7"; }   // CW-IMPORT: eigene Taste (app_karte_befehle.cpp)
        std::string tip = befehle::knopfTooltip(zeilen, taste);
        if (!da && !befehl.empty()) { tip += "\n" + stufeText(befehl); }
        ImGui::SetTooltip("%s", tip.c_str());
    }
}

// toolbar_construct_control_menu (gtkmisc.cpp:230-258) mit den Leisten davor
// (QMainWindow::createPopupMenu).
void leistenMenue() {
    Editor& ed = e();
    // Stufe 7 Punkt 6d: obere und rechte Leisten rufen es beide - ein Popup, einmal je Bild
    // (sonst kamen alle Eintraege zweimal mit derselben Kennung).
    static int bild = -1;
    if (bild == ImGui::GetFrameCount()) { return; }
    bild = ImGui::GetFrameCount();
    if (!qtPopupAnfang("##leistenmenue")) { return; }
    // toggleViewAction der Leisten (pruefbar)
    for (auto [text, an] : {std::pair<const char*, bool*>{tr(Str::KeMainToolbar), &ed.hauptleiste},
                            {tr(Str::KeFilterToolbar), &ed.filterleiste},
                            {tr(Str::KePluginToolbar), &ed.pluginleiste}}) {
        QtPunkt p;
        p.id = text;
        p.art = QtArt::Pruefbar;
        p.haken = *an;
        if (qtPunkt(p)) { *an = !*an; }
    }
    qtTrenner();
    // je Knopf eine pruefbare Aktion mit seinem Symbol, Trenner zwischen den
    // Leisten; "prevent closing the menu on clicks": das Menue bleibt offen.
    const std::vector<Knopf>* const listen[] = {&befehle::werkzeugleiste(), &befehle::filterleiste(), &befehle::pluginleiste()};
    bool davor = false;
    for (const auto* liste : listen) {
        bool erster = true;
        for (const Knopf& k : *liste) {
            if (k.trenner || k.befehl[0] == 0) { continue; }
            if (erster && davor) { qtTrenner(); }
            erster = false;
            davor = true;
            const bool sichtbar = ed.versteckteKnoepfe.count(k.befehl) == 0U;
            const std::string id = std::string(k.befehl) + "##lm";
            QtPunkt p;
            p.id = id.c_str();
            p.nrc = k.befehl;
            p.art = QtArt::Pruefbar;
            p.haken = sichtbar;
            p.bild = k.bild;
            ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);
            const bool geklickt = qtPunkt(p);
            ImGui::PopItemFlag();
            if (geklickt) {
                if (sichtbar) { ed.versteckteKnoepfe.insert(k.befehl); } else { ed.versteckteKnoepfe.erase(k.befehl); }
                einstellungenSpeichern();
            }
        }
    }
    qtPopupEnde();
}

// Der Griff einer beweglichen QToolBar (PM_ToolBarHandleExtent 9): Punkte
// in zwei Reihen, in der Farbe fuer gesperrten Text.
void griff(ImDrawList* dl, int x, int y, int b, int h, bool waagerecht) {
    const float s = massstab();
    const ImU32 c = stil(ImGuiCol_TextDisabled);
    const float d = std::max(1.0F, std::round(s));
    const ImVec2 a = bildpunkt(x, y);
    const ImVec2 e2 = bildpunkt(x + b, y + h);
    const float mitte = waagerecht ? std::floor((a.x + e2.x) * 0.5F) : std::floor((a.y + e2.y) * 0.5F);
    const float lang0 = waagerecht ? a.y + 2.0F * d : a.x + 2.0F * d;
    const float lang1 = waagerecht ? e2.y - 2.0F * d : e2.x - 2.0F * d;
    for (float k = lang0; k + d <= lang1; k += 3.0F * d) {
        for (const float q : {mitte - 2.0F * d, mitte + d}) {
            if (waagerecht) {
                dl->AddRectFilled(ImVec2{q, k}, ImVec2{q + d, k + d}, c);
            } else {
                dl->AddRectFilled(ImVec2{k, q}, ImVec2{k + d, q + d}, c);
            }
        }
    }
}

// Die Knoepfe einer Leiste, die in dieser Anordnung erzeugt werden
// (create_main_toolbar fragt die Anordnung ab).
std::vector<const Knopf*> erzeugteKnoepfe(const std::vector<Knopf>& liste) {
    Editor& ed = e();
    std::vector<const Knopf*> v;
    for (const Knopf& k : liste) {
        if (befehle::bedingungGilt(k.bedingung, ed.anordnung, ed.gruppenDialogEingebaut)) { v.push_back(&k); }
    }
    return v;
}

// Was QToolBarLayout sieht: Knoepfe 31, Trenner 8; versteckt (leer) sind
// ausgeblendete Knoepfe und Trenner nach ToolbarItems::
// update_separators_visibility (gtkmisc.cpp:189-211): ein Trenner nur mit
// einem sichtbaren Knopf davor und einem bis zum naechsten Trenner danach.
std::vector<karte::LeistenEintrag> leistenEintraege(const std::vector<const Knopf*>& k) {
    Editor& ed = e();
    const std::size_t n = k.size();
    std::vector<bool> an(n, false);
    for (std::size_t i = 0; i < n; ++i) { an[i] = !k[i]->trenner && ed.versteckteKnoepfe.count(k[i]->befehl) == 0U; }
    for (std::size_t i = 0; i < n; ++i) {
        if (!k[i]->trenner) { continue; }
        bool danach = false;
        for (std::size_t j = i + 1; j < n && !k[j]->trenner; ++j) { danach = danach || an[j]; }
        bool davor = false;
        for (std::size_t j = 0; j < i; ++j) { davor = davor || an[j]; }
        an[i] = danach && davor;
    }
    std::vector<karte::LeistenEintrag> v;
    for (std::size_t i = 0; i < n; ++i) { v.push_back({k[i]->trenner ? mass::kTrenner : mass::knopf(), !an[i]}); }
    return v;
}

// Der Erweiterungsknopf (QToolBarExtension, PM_ToolBarExtensionExtent 12):
// zwei Winkel in Richtung der verdeckten Knoepfe; Klick zeigt sie in einem
// Menue (QToolBarLayout mit popupMenu: Symbol und Text je Aktion).
void erweiterung(const char* id, const std::vector<const Knopf*>& verdeckt, int x, int y, int b, int h, bool waagerecht) {
    Editor& ed = e();
    const float s = massstab();
    merkeFeld(std::string("Erweiterung:") + id, x, y, b, h);
    const ImVec2 a = bildpunkt(x, y);
    const ImVec2 c = bildpunkt(x + b, y + h);
    ImGui::SetCursorScreenPos(a);
    const std::string kennung = std::string("##erweiterung") + id;
    const bool geklickt = ImGui::InvisibleButton(kennung.c_str(), ImVec2{c.x - a.x, c.y - a.y});
    const bool hover = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (hover) {
        dl->AddRectFilled(a, c, ImGui::GetColorU32(ImGui::IsItemActive() ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered),
                          ImGui::GetStyle().FrameRounding);
        ImGui::SetTooltip("%s", tr(Str::KeLeisteMehr));
    }
    const ImU32 farbe = ImGui::GetColorU32(ImGuiCol_Text);
    const float m = std::max(1.0F, std::round(s));
    const ImVec2 mitte{std::floor((a.x + c.x) * 0.5F), std::floor((a.y + c.y) * 0.5F)};
    for (int k = 0; k < 2; ++k) {
        const float o = (static_cast<float>(k) * 3.0F - 1.5F) * m;
        if (waagerecht) {   // ">>"
            dl->AddLine(ImVec2{mitte.x + o - 1.5F * m, mitte.y - 2.5F * m}, ImVec2{mitte.x + o + 1.0F * m, mitte.y}, farbe, m);
            dl->AddLine(ImVec2{mitte.x + o + 1.0F * m, mitte.y}, ImVec2{mitte.x + o - 1.5F * m, mitte.y + 2.5F * m}, farbe, m);
        } else {   // nach unten
            dl->AddLine(ImVec2{mitte.x - 2.5F * m, mitte.y + o - 1.5F * m}, ImVec2{mitte.x, mitte.y + o + 1.0F * m}, farbe, m);
            dl->AddLine(ImVec2{mitte.x, mitte.y + o + 1.0F * m}, ImVec2{mitte.x + 2.5F * m, mitte.y + o - 1.5F * m}, farbe, m);
        }
    }
    const std::string popup = std::string("##erweiterungMenue") + id;
    if (geklickt) { ImGui::OpenPopup(popup.c_str()); }
    if (ImGui::BeginPopup(popup.c_str())) {
        for (const Knopf* k : verdeckt) {
            if (k->trenner) {
                ImGui::Separator();
                continue;
            }
            ed.knoepfeVerdeckt.push_back(k->befehl);
            const bool da = nachgebaut(k->befehl);
            const float g = ImGui::GetTextLineHeight();
            symbolZeichnen(ImGui::GetWindowDrawList(), k->bild, ImGui::GetCursorScreenPos(), g, da);
            ImGui::Indent(g * 1.3F);
            std::string text = k->beschreibung;
            text = text.substr(0, text.find('\n'));
            if (k->zeilen[0] != Str::Count) { text = tr(k->zeilen[0]); }
            const bool haken = k->schalter && angehakt(k->befehl);
            if (ImGui::MenuItem((text + "##em" + k->befehl).c_str(), nullptr, haken, da)) { (void)ausfuehren(k->befehl); }
            if (!da && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::SetTooltip("%s", stufeText(k->befehl).c_str()); }
            ImGui::Unindent(g * 1.3F);
        }
        ImGui::EndPopup();
    }
}

// Eine QToolBar an (x, y) mit der Laenge laenge entlang ihrer Richtung.
// Stufe 9c: links = an den linken Rand angedockt (Rahmenlinie rechts); nummer >= 0:
// der Griff verschiebt die Leiste (QToolBar::setMovable, wie in NRC).
void leisteZeichnen(const char* id, const std::vector<Knopf>& liste, bool waagerecht, int x, int y, int laenge, bool links = false, int nummer = -1) {
    const std::vector<const Knopf*> k = erzeugteKnoepfe(liste);
    const std::vector<karte::LeistenEintrag> ein = leistenEintraege(k);
    const karte::LeistenErgebnis r = karte::leisteAnordnen(ein, laenge);
    const int b = waagerecht ? laenge : mass::leisteH();
    const int h = waagerecht ? mass::leisteH() : laenge;
    merkeFeld(std::string("Leiste:") + id, x, y, b, h);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a = bildpunkt(x, y);
    const ImVec2 c = bildpunkt(x + b, y + h);
    dl->AddRectFilled(a, c, stil(ImGuiCol_MenuBarBg));
    const ImU32 linie = stil(ImGuiCol_Border);
    if (waagerecht) {   // QToolBar:horizontal: border-top/bottom-color
        dl->AddRectFilled(a, ImVec2{c.x, bildpunkt(0, y + mass::kLeisteRand).y}, linie);
        dl->AddRectFilled(ImVec2{a.x, bildpunkt(0, y + h - mass::kLeisteRand).y}, c, linie);
    } else if (links) {   // QToolBar:left: border-right-color
        dl->AddRectFilled(ImVec2{bildpunkt(x + b - mass::kLeisteRand, 0).x, a.y}, c, linie);
    } else {   // QToolBar:right: border-left-color
        dl->AddRectFilled(a, ImVec2{bildpunkt(x + mass::kLeisteRand, 0).x, c.y}, linie);
    }
    const int innen = mass::kLeisteRand + mass::kLeistePolster;
    if (waagerecht) {
        griff(dl, x + innen, y + innen, mass::kLeisteGriff, mass::knopf(), true);
    } else {
        griff(dl, x + innen, y + innen, mass::knopf(), mass::kLeisteGriff, false);
    }
    if (nummer >= 0) {
        // Stufe 9c: der Griff (QToolBarHandle) - ziehen verschiebt die Leiste an einen anderen Rand
        const ImVec2 g0 = bildpunkt(x + innen, y + innen);
        const ImVec2 g1 = waagerecht ? bildpunkt(x + innen + mass::kLeisteGriff, y + innen + mass::knopf())
                                     : bildpunkt(x + innen + mass::knopf(), y + innen + mass::kLeisteGriff);
        merkeFeld(std::string("Griff:") + id, x + innen, y + innen, waagerecht ? mass::kLeisteGriff : mass::knopf(),
                  waagerecht ? mass::knopf() : mass::kLeisteGriff);
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(g0, g1)) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if (e().leisteZiehen < 0) { ImGui::SetTooltip("%s", trK(Str::KeLeisteGriffTipp)); }
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) { e().leisteZiehen = nummer; }
        }
    }
    for (std::size_t i = 0; i < k.size(); ++i) {
        if (r.lage[i] < 0 || k[i]->trenner) { continue; }
        knopf(*k[i], waagerecht ? x + r.lage[i] : x + innen, waagerecht ? y + innen : y + r.lage[i]);
    }
    if (r.erweiterung) {
        std::vector<const Knopf*> verdeckt;
        for (std::size_t i = static_cast<std::size_t>(r.ersterVersteckter); i < k.size(); ++i) {
            if (!ein[i].leer) { verdeckt.push_back(k[i]); }
        }
        if (waagerecht) {
            erweiterung(id, verdeckt, x + r.erweiterungLage, y + innen, 12, mass::knopf(), true);
        } else {
            erweiterung(id, verdeckt, x + innen, y + r.erweiterungLage, mass::knopf(), 12, false);
        }
    }
    // Rechtsklick auf die Leiste oder einen ihrer Knoepfe ohne eigene
    // Handlung: das Kontextmenue des Hauptfensters (createPopupMenu).
    if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(a, c) &&
        ImGui::IsMouseReleased(ImGuiMouseButton_Right) && !g_rechtsklickBehandelt) {
        ImGui::OpenPopup("##leistenmenue");
    }
}

// {minimumSize, sizeHint} einer Leiste entlang ihrer Richtung.
std::pair<int, int> leistenMass(const std::vector<Knopf>& liste) {
    const karte::LeistenErgebnis r = karte::leisteAnordnen(leistenEintraege(erzeugteKnoepfe(liste)), karte::kLayoutMax);
    return {r.minimum, r.hinweis};
}

const std::vector<Knopf>& leistenListe(int i) {
    return i == 0 ? befehle::werkzeugleiste() : i == 1 ? befehle::filterleiste() : befehle::pluginleiste();
}

}  // namespace

std::pair<int, int> leistenMasse(int i) { return leistenMass(leistenListe(i)); }

// Stufe 9c: alle drei Leisten an ihren Raendern; der gezogene Griff zeigt das Ziel
// (der naechste Rand des Bereichs) und legt die Leiste beim Loslassen dort ab - in
// der Reihenfolge nach der Mauslage entlang des Rands (QMainWindowLayout::hover/drop).
void zeichneLeisten(const karte::LeistenAnordnung& an, int bereichX, int bereichY, int bereichB, int bereichH) {
    Editor& ed = e();
    g_rechtsklickBehandelt = false;
    static const char* const ids[3] = {"haupt", "filter", "plugin"};
    for (int i = 0; i < 3; ++i) {
        const karte::LeistenRahmen& r = an.leisten[static_cast<std::size_t>(i)];
        if (!r.da) { continue; }
        const bool links = ed.leistenPlaetze[static_cast<std::size_t>(i)].rand == karte::LeistenRand::Links;
        if (i == 0) { merkeFeld("Werkzeugleiste", r.x, r.y, r.b, r.h); }
        if (i == 1) {
            merkeFeld("Filterleiste", r.x, r.y, r.b, r.h);
            static bool drin = false;   // QEvent::Enter der Filterleiste: m_recentFunc = nullptr
            const bool jetzt = ImGui::IsMouseHoveringRect(bildpunkt(r.x, r.y), bildpunkt(r.x + r.b, r.y + r.h));
            if (jetzt && !drin) { filterleisteBetreten(); }
            drin = jetzt;
        }
        leisteZeichnen(ids[i], leistenListe(i), r.waagerecht, r.x, r.y, r.waagerecht ? r.b : r.h, links, i);
    }
    leistenMenue();
    if (ed.leisteZiehen < 0 || ed.leisteZiehen > 2) { return; }
    // Ziel: der naechste Rand
    const ImVec2 null = bildpunkt(0, 0);
    const float s = massstab();
    const ImVec2 m = ImGui::GetIO().MousePos;
    const float lx = (m.x - null.x) / s;
    const float ly = (m.y - null.y) / s;
    const float abst[4] = {ly - static_cast<float>(bereichY), lx - static_cast<float>(bereichX), static_cast<float>(bereichX + bereichB) - lx,
                           static_cast<float>(bereichY + bereichH) - ly};
    int ziel = 0;
    for (int k = 1; k < 4; ++k) {
        if (abst[k] < abst[ziel]) { ziel = k; }
    }
    const int d = mass::leisteH();
    const bool waag = ziel == 0 || ziel == 3;
    const int zx = ziel == 2 ? bereichX + bereichB - d : bereichX;
    const int zy = ziel == 3 ? bereichY + bereichH - d : bereichY;
    ImDrawList* fg = ImGui::GetForegroundDrawList();
    fg->AddRect(bildpunkt(zx, zy), bildpunkt(zx + (waag ? bereichB : d), zy + (waag ? d : bereichH)), stil(ImGuiCol_DragDropTarget), 0.0F, 0,
                std::max(2.0F, s * 2.0F));
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) { return; }
    // ablegen: die Reihenfolge nach der Mauslage entlang des Rands
    const int n = ed.leisteZiehen;
    ed.leisteZiehen = -1;
    const karte::LeistenRand rand = static_cast<karte::LeistenRand>(ziel);
    std::vector<std::pair<float, int>> reihe;
    for (int i = 0; i < 3; ++i) {
        if (i == n || ed.leistenPlaetze[static_cast<std::size_t>(i)].rand != rand) { continue; }
        const karte::LeistenRahmen& r = an.leisten[static_cast<std::size_t>(i)];
        const float mitte = waag ? static_cast<float>(r.x) + static_cast<float>(r.b) * 0.5F : static_cast<float>(r.y) + static_cast<float>(r.h) * 0.5F;
        reihe.emplace_back(r.da ? mitte : -1.0F, i);
    }
    reihe.emplace_back(waag ? lx : ly, n);
    std::stable_sort(reihe.begin(), reihe.end());
    for (std::size_t k = 0; k < reihe.size(); ++k) {
        karte::LeistenPlatz& p = ed.leistenPlaetze[static_cast<std::size_t>(reihe[k].second)];
        p.rand = rand;
        p.reihenfolge = static_cast<int>(k);
    }
    einstellungenSpeichern();
}

// Obere Zeile (Qt::TopToolBarArea): nur die Hauptleiste, sie reicht bis zum
// Ende (fitLayout: die letzte Leiste einer Zeile).
void zeichneHauptleiste(int y, int breite) {
    g_rechtsklickBehandelt = false;
    const std::vector<karte::Spanne> zeile = karte::leistenZeile({leistenMass(befehle::werkzeugleiste())}, breite);
    merkeFeld("Werkzeugleiste", zeile[0].pos, y, zeile[0].groesse, mass::leisteH());
    leisteZeichnen("haupt", befehle::werkzeugleiste(), true, zeile[0].pos, y, zeile[0].groesse);
    leistenMenue();
}

// Rechte Zeile (Qt::RightToolBarArea): Filterleiste und darunter die
// Plugin-Leiste (mainframe.cpp:1686-1697), verteilt mit fitLayout.
void zeichneRechteLeisten(int x, int y, int hoehe) {
    Editor& ed = e();
    g_rechtsklickBehandelt = false;
    std::vector<const std::vector<Knopf>*> leisten;
    std::vector<const char*> namen;
    if (ed.filterleiste) {
        leisten.push_back(&befehle::filterleiste());
        namen.push_back("filter");
    }
    if (ed.pluginleiste) {
        leisten.push_back(&befehle::pluginleiste());
        namen.push_back("plugin");
    }
    if (leisten.empty()) { return; }
    std::vector<std::pair<int, int>> masse;
    for (const auto* l : leisten) { masse.push_back(leistenMass(*l)); }
    const std::vector<karte::Spanne> zeile = karte::leistenZeile(masse, hoehe);
    for (std::size_t i = 0; i < leisten.size(); ++i) {
        if (i == 0 && ed.filterleiste) {
            merkeFeld("Filterleiste", x, y + zeile[i].pos, mass::leisteH(), zeile[i].groesse);
            static bool drin = false;   // QEvent::Enter der Filterleiste: m_recentFunc = nullptr
            const bool jetzt = ImGui::IsMouseHoveringRect(bildpunkt(x, y + zeile[i].pos), bildpunkt(x + mass::leisteH(), y + zeile[i].pos + zeile[i].groesse));
            if (jetzt && !drin) { filterleisteBetreten(); }
            drin = jetzt;
        }
        leisteZeichnen(namen[i], *leisten[i], false, x, y + zeile[i].pos, zeile[i].groesse);
    }
    leistenMenue();
}

// --- Statuszeile (create_main_statusbar, mainframe.cpp:1445-1490) -----------------
//
// QStatusBar::reformat: 3 oben, Schrifthoehe 16, 2 unten; Eintraege mit
// addPermanentWidget: Befehl (Dehnung 1), Position (1), die Zaehler (0),
// Textur (1), Raster (0) - verteilt wie QBoxLayout (statuszeileVerteilen).

void zeichneStatuszeile(int y, int breite) {
    Editor& ed = e();
    const float s = massstab();
    merkeFeld("Statuszeile", 0, y, breite, mass::kStatusH);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    // QE_brushCountChange (qe3.cpp:107-119): Gesamtzahlen, bei einer Auswahl
    // die ausgewaehlten; 0 steht leer.
    std::size_t zahl[3] = {0, 0, 0};
    std::size_t gewaehlt[3] = {0, 0, 0};
    for (const auto& ent : ed.karte.entitaeten()) {
        if (ent->klassenname() != "worldspawn") { ++zahl[2]; }
        for (const auto& p : ent->kinder()) { ++zahl[p->art() == karte::Primitiv::Art::Pinsel ? 0 : 1]; }
    }
    for (const auto& w : ed.karte.auswahl.elemente()) {
        const auto p = w.primitiv.lock();
        if (p) {
            ++gewaehlt[p->art() == karte::Primitiv::Art::Pinsel ? 0 : 1];
        } else if (w.entitaet.lock()) {
            ++gewaehlt[2];
        }
    }
    const bool auswahl = ed.karte.auswahl.anzahl() != 0;
    // MainFrame::SetGridStatus (mainframe.cpp:1968-1976)
    char raster[96];
    const char* format = ed.karte.kontext.format == karte::PinselFormat::Quake3BP     ? "BP"
                         : ed.karte.kontext.format == karte::PinselFormat::Quake3Valve220 ? "220"
                                                                                          : "AP";
    std::snprintf(raster, sizeof(raster), "%s%g  F:%s  C:%d  L:%s", ed.raster.einrastGroesse() > 0 ? "G:" : "g:",
                  static_cast<double>(ed.raster.groesse()), format, ed.kameraE.kubikSkala,
                  ed.karte.kontext.texturLock ? "ON   " : "OFF  ");
    // QLabel::sizeHint: fm.boundingRect, auf ganze Punkte aufgerundet.
    const auto textB = [s](const std::string& t) {
        return static_cast<int>(std::ceil(ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.0F, t.c_str()).x / s - 0.001F));
    };
    // Zahlenfelder: setMinimumWidth( fontMetrics().horizontalAdvance( "99999" ) )
    // - gemessen, solange das QLabel noch die Grundschrift von Qt unter
    // Windows hat (MS Shell Dlg 2 = Tahoma 8 pt, 10,67 Punkte; Ziffer 1118/2048
    // Geviert, auf ganze Geraetepunkte gerundet): 5 x 6 = 30 bei Massstab 2.
    const float qt = std::max(1.0F, std::round(s));
    const int zahlB = static_cast<int>(5.0F * std::round(1118.0F / 2048.0F * (8.0F * 96.0F / 72.0F) * qt) / qt);
    const int zaehlerB = 3 * mass::kStatusBild + 3 * zahlB + 5 * mass::kStatusAbstand;
    const int befehlB = textB(ed.statusBefehl);
    const int positionB = textB(ed.statusPosition);
    const int texturB = textB(ed.statusTextur);
    const int rasterB = textB(raster);
    const std::vector<karte::Spanne> sp = karte::statuszeileVerteilen(
        {{befehlB, befehlB, 1}, {positionB, positionB, 1}, {zaehlerB, zaehlerB, 0}, {texturB, texturB, 1}, {rasterB, rasterB, 0}},
        breite);
    const int ty = y + 3;   // vbox->addSpacing(3)
    const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
    const auto feld = [&](const char* name, const std::string& t, const karte::Spanne& f) {
        merkeFeld(std::string("Status:") + name, f.pos, ty, f.groesse, mass::kSchrift);
        const ImVec2 p0 = bildpunkt(f.pos, ty);
        const ImVec2 p1 = bildpunkt(f.pos + f.groesse, ty + mass::kSchrift);
        dl->PushClipRect(p0, p1, true);
        dl->AddText(p0, text, t.c_str());
        dl->PopClipRect();
    };
    feld("Befehl", ed.statusBefehl, sp[0]);
    feld("Position", ed.statusPosition, sp[1]);
    merkeFeld("Status:Zaehler", sp[2].pos, ty, sp[2].groesse, mass::kSchrift);
    static const char* const kBilder[3] = {"status_brush", "status_patch", "status_entity"};
    int x = sp[2].pos;
    for (int k = 0; k < 3; ++k) {
        const ImVec2 p = bildpunkt(x, ty);
        symbolZeichnen(dl, kBilder[k], p, std::round(static_cast<float>(mass::kStatusBild) * s), true);
        x += mass::kStatusBild + mass::kStatusAbstand;
        const std::size_t n = auswahl ? gewaehlt[k] : zahl[k];
        const std::string t = n != 0 ? std::to_string(n) : std::string();
        dl->AddText(bildpunkt(x, ty), text, t.c_str());
        x += zahlB + mass::kStatusAbstand;
    }
    feld("Textur", ed.statusTextur, sp[3]);
    feld("Raster", raster, sp[4]);
    const ImVec2 r0 = bildpunkt(sp[4].pos, y);
    const ImVec2 r1 = bildpunkt(sp[4].pos + sp[4].groesse, y + mass::kStatusH);
    if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(r0, r1)) { ImGui::SetTooltip("%s", tr(Str::KeGridStatusTip)); }
}

// --- Einstellungen ------------------------------------------------------------------

void einstellungenLaden() {
    Editor& ed = e();
    const auto& k = g_app->settings.karte;
    const auto zahl = [&](const char* n, float vorgabe) {
        const auto it = k.find(n);
        if (it == k.end()) { return vorgabe; }
        try {
            return std::stof(it->second);
        } catch (...) {
            return vorgabe;
        }
    };
    ed.anordnung = static_cast<befehle::Anordnung>(std::clamp(static_cast<int>(zahl("QE4StyleWindows", 0)), 0, 3));
    ed.gruppenDialogEingebaut = zahl("BuiltInGroupDialog", 0) != 0.0F;
    ed.bearbeitung.waehlEpsilon = std::clamp(zahl("SELECT_EPSILON", 12), 2.0F, 64.0F);
    ed.bearbeitung.einstellung.punktEntitaetenIn2d = zahl("PreferPointEntsIn2D", 1) != 0.0F;
    ed.bearbeitung.pinselIn3d = zahl("3DCreateBrushes", 1) != 0.0F;
    ed.bearbeitung.bewegStil3d = std::clamp(static_cast<int>(zahl("3DMoveStyle", 0)), 0, 1);
    // Clipper_Construct (clippertool.cpp:202-206)
    ed.bearbeitung.clipperCaulk = zahl("ClipperCaulk", 1) != 0.0F;
    ed.bearbeitung.clipperUmdrehenZuruecksetzen = zahl("ClipperResetFlip", 1) != 0.0F;
    ed.bearbeitung.clipperPunkteZuruecksetzen = zahl("ClipperResetPoints", 1) != 0.0F;
    ed.bearbeitung.clipper2Punkte2d = zahl("Clipper2PointsIn2D", 1) != 0.0F;
    ed.bearbeitung.clipperDoppelklickTeilen = std::clamp(static_cast<int>(zahl("ClipperDoubleclickedSplit", 1)), 0, 1);
    // PatchPreferences_construct (patchmanip.cpp:684-686): "Subdivisions"
    karte::setzePatchUnterteilungSchwelle(static_cast<int>(zahl("Subdivisions", karte::kPatchUnterteilungVorgabe)));
    // SurfaceInspector_Construct (surfacedialog.cpp:1765-1770)
    ed.siWerte.skalierung[0] = zahl("SI_SurfaceTexdef_Scale1", 0.5F);
    ed.siWerte.skalierung[1] = zahl("SI_SurfaceTexdef_Scale2", 0.5F);
    ed.siWerte.verschiebung[0] = zahl("SI_SurfaceTexdef_Shift1", 8.0F);
    ed.siWerte.verschiebung[1] = zahl("SI_SurfaceTexdef_Shift2", 8.0F);
    ed.siWerte.drehung = zahl("SI_SurfaceTexdef_Rotate", 45.0F);
    ed.siWerte.rasterAnpassen = zahl("SnapTToGrid", 0) != 0.0F;
    ed.tags.gui = zahl("TagsShowGui", 0) != 0.0F;   // TextureBrowser_Construct (texwindow.cpp:2133)
    // Textures_Construct (textures.cpp:848-852)
    ed.texQual.mipStufe = std::clamp(static_cast<int>(zahl("TextureMipLevel", 0)), 0, 3);
    // eigene Einstellung ohne Bedienelement: Mip-Stufen wie das Spiel statt aus dem Treiber (karte_gpu.h, mipsWieSpiel) -
    // ab Werk an (rc612)
    kartegpu::mipsWieSpiel(zahl("BhedMipsLikeGame", 1) != 0.0F);
    ed.texQual.gamma = zahl("SI_Gamma", 1.0F);
    ed.texQual.modus = std::clamp(static_cast<int>(zahl("TextureFiltering", 5)), 0, 5);
    ed.texQual.anisotropie = zahl("TextureAnisotropy", 1) != 0.0F;
    ed.texQual.kompression = 0;
    // ModelBrowser_Construct (modelwindow.cpp:1378-1380)
    ed.modBroE.zelle = static_cast<int>(zahl("ModelBrowserCellSize", 80));
    ed.modBroE.umwandeln = zahl("ModelBrowserConvertMd3", 1) != 0.0F;   // rc610 MODOBJ
    {
        const auto it = k.find("ModelBrowserFolders");
        if (it != k.end()) { ed.modBroE.ordner = it->second; }
        const auto ft = k.find("ColorModBroBackground");
        float r = 0;
        float g = 0;
        float b = 0;
        if (ft != k.end() && std::sscanf(ft->second.c_str(), "%f %f %f", &r, &g, &b) == 3) { ed.modBroE.hintergrund = {r, g, b}; }
    }
    // ConstructFilters: "SI_Exclude" (filters.cpp:206)
    ed.filterMaske = static_cast<unsigned int>(zahl("SI_Exclude", 0));
    // Autosave_Construct (autosave.cpp:184-190), RegionBoxShader (watchbsp.cpp:266)
    ed.autosave.an = zahl("Autosave", 1) != 0.0F;
    ed.autosave.minuten = std::clamp(static_cast<int>(zahl("AutosaveMinutes", 15)), 1, 60);
    ed.autosave.schnappschuesse = zahl("Snapshots", 0) != 0.0F;
    // Stufe 5: Optimierer (eigene Einstellungsseite)
    ed.optimierer.knappProzent = std::clamp(static_cast<int>(zahl("OptimizerNear", 90)), 50, 100);
    ed.optimierer.nachBau = zahl("OptimizerAfterBuild", 0) != 0.0F;
    ed.optimierer.regelwerk = std::clamp(static_cast<int>(zahl("OptimizerRules", -1)), -1, 3);
    ed.optimierer.portalSchwelle = std::clamp(static_cast<int>(zahl("OptimizerPortals", 8000)), 100, 1000000);
    ed.optimierer.dreieckSchwelle = std::clamp(static_cast<int>(zahl("OptimizerTriangles", 20000)), 1000, 10000000);
    // CW-PRUEF: die Masse der Clone-Wars-Pruefungen (Vorgaben aus der Anforderungsliste)
    ed.optimierer.masse.toleranz = std::clamp(static_cast<double>(zahl("OptimizerTolerance", 1.0F)), 0.1, 64.0);
    ed.optimierer.masse.deckung = std::clamp(static_cast<double>(zahl("OptimizerCoplanar", 2.0F)), 0.1, 64.0);
    ed.optimierer.masse.tuerHoehe = std::clamp(static_cast<double>(zahl("OptimizerDoorHeight", 110.0F)), 16.0, 4096.0);
    ed.optimierer.masse.tuerBreite = std::clamp(static_cast<double>(zahl("OptimizerDoorWidth", 64.0F)), 16.0, 4096.0);
    ed.optimierer.masse.gangHoehe = std::clamp(static_cast<double>(zahl("OptimizerCorridorHeight", 128.0F)), 16.0, 4096.0);
    ed.optimierer.masse.gangBreite = std::clamp(static_cast<double>(zahl("OptimizerCorridorWidth", 96.0F)), 16.0, 4096.0);
    ed.optimierer.masse.stufenFlaeche = std::clamp(static_cast<double>(zahl("OptimizerStepArea", 96.0F)), 0.0, 4096.0);
    ed.optimierer.masse.bildMin = std::clamp(static_cast<int>(zahl("OptimizerImageMin", 64)), 1, 8192);
    ed.optimierer.masse.bildMax = std::clamp(static_cast<int>(zahl("OptimizerImageMax", 2048)), 1, 16384);
    ed.optimierer.clonewars = zahl("OptimizerCloneWars", 0) != 0.0F;   // CW-IMPORT: Pruefprofil Clone-Wars-Kette, ab Werk aus
    // CW-IMPORT Punkt 1: die Testfigur (ab Werk aus)
    ed.testfigur.an = zahl("BhedTestFigure", 0) != 0.0F;
    ed.testfigur.geduckt = zahl("BhedTestFigureCrouch", 0) != 0.0F;
    ed.testfigur.marken = zahl("BhedTestFigureMarks", 1) != 0.0F;
    ed.testfigur.modellZeigen = zahl("BhedTestFigureModel", 1) != 0.0F;
    if (const auto it = k.find("BhedTestFigureModelPath"); it != k.end() && !it->second.empty()) { ed.testfigur.modellPfad = it->second; }
    // CW-IMPORT Punkt 2: die Vorlage des Import-Dialogs (ab Werk 0 = wie bisher), eigene Achsen, Umlauf umdrehen
    ed.geoImport.vorlage = std::clamp(static_cast<int>(zahl("BhedImportPreset", 0)), 0, karte::kAchsVorlagen - 1);
    ed.geoImport.umdrehen = zahl("BhedImportFlip", 0) != 0.0F;
    ed.geoImport.volumen = zahl("BhedImportSolid", 1) != 0.0F;   // OBJBRUSH2: Volumen fuellen
    ed.geoImport.naeherung = std::clamp(static_cast<int>(zahl("BhedImportSimplify", 0)), 0,
                                        static_cast<int>(std::size(karte::kNaeherungStufen)) - 1);   // OBJBRUSH3 T2b
    if (const auto it = k.find("BhedImportAxes"); it != k.end()) {
        int a[6] = {0, 1, 2, 1, 1, 1};
        if (std::sscanf(it->second.c_str(), "%d %d %d %d %d %d", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]) == 6) {
            for (std::size_t i = 0; i < 3; ++i) {
                ed.geoImport.achse[i] = std::clamp(a[i], 0, 2);
                ed.geoImport.vorzeichen[i] = a[i + 3] < 0 ? -1 : 1;
            }
        }
    }
    {
        const auto it = k.find("RegionBoxShader");
        ed.regionKastenShader = it != k.end() ? it->second : std::string();
    }
    ed.abtasterGesetzt = false;
    // MainFrame/m_hSplit usw. (SplitterSetting::save: die Groessen), als
    // "a,b" in logischen Punkten; anderes (alte Anteile) gilt als nicht gemerkt.
    const auto groessen = [&](const char* n) {
        std::vector<int> v;
        const auto it = k.find(n);
        if (it == k.end() || it->second.find('.') != std::string::npos) { return v; }
        std::stringstream ss(it->second);
        std::string teil;
        while (std::getline(ss, teil, ',')) {
            try {
                v.push_back(std::stoi(teil));
            } catch (...) {
                return std::vector<int>{};
            }
        }
        return v;
    };
    ed.hGroessen = groessen("hSplit");
    ed.vGroessen = groessen("vSplit");
    ed.v2Groessen = groessen("vSplit2");
    // Stufe 8b Punkt 2: Split-Fenster frei belegen (nicht in NRC). Ohne den
    // Schalter wie NRC: Belegung Kamera/YZ/XY/XZ, beim Start XY, Split gleich geteilt.
    ed.splitFrei = zahl("BhedSplitFree", 0) != 0.0F;
    ed.spielen.startAnSpawn = zahl("BhedPlayAtSpawn", 0) != 0.0F;   // Stufe 8b Punkt 3
    ed.splitBelegung = {3, 2, 0, 1};
    ed.splitHGroessen.clear();
    ed.splitVGroessen.clear();
    ed.splitV2Groessen.clear();
    if (ed.splitFrei) {
        const std::vector<int> b = groessen("BhedSplitSlots");
        std::array<int, 4> neu{};
        bool gut = b.size() == 4;
        int maske = 0;
        for (std::size_t i = 0; gut && i < 4; ++i) {
            gut = b[i] >= 0 && b[i] <= 3 && (maske & (1 << b[i])) == 0;
            if (gut) {
                maske |= 1 << b[i];
                neu[i] = b[i];
            }
        }
        if (gut) { ed.splitBelegung = neu; }
        const std::vector<int> t = groessen("BhedViewTypes");
        if (t.size() == 3) {
            for (std::size_t i = 0; i < 3; ++i) {
                if (t[i] >= 0 && t[i] <= 2) { ed.xy[i].ansicht.typ = static_cast<karte::Sicht>(t[i]); }
            }
        }
        ed.splitHGroessen = groessen("BhedSplitH");
        ed.splitVGroessen = groessen("BhedSplitV");
        ed.splitV2Groessen = groessen("BhedSplitV2");
    }
    ed.texGroessen = groessen("TextureBrowserSplitter");   // "TextureBrowser/splitter"
    // Entitaeten (Entity_Construct, EntityList_Construct, entity plugin: registerPreference)
    {
        EntitaetenOberflaeche& u = ed.ent;
        u.groessen = groessen("EntityInspectorSplitter");   // "EntityInspector/splitter"
        u.teiler = karte::Teiler{};
        u.listeVonAnfang = zahl("EntListSearchFromStart", 0) != 0.0F;
        u.lichtLetzte = static_cast<int>(zahl("LastLightIntensity", 300));
        u.namenAbstand = std::clamp(static_cast<int>(zahl("SI_ShowNamesDist", 512)), 0, 200500);
        ed.anzeige.namenVerhaeltnis = std::clamp(static_cast<int>(zahl("SI_ShowNamesRatio", 64)), 0, 100500);
        u.zielnamen = zahl("SI_ShowTargetNames", 0) != 0.0F;
        // EntitySelectedColor: Vector3 "r g b"
        if (const auto f = k.find("EntitySelectedColor"); f != k.end()) {
            float c[3] = {1, 1, 1};
            if (std::sscanf(f->second.c_str(), "%f %f %f", &c[0], &c[1], &c[2]) == 3) { u.farbe = karte::Vektor3f(c[0], c[1], c[2]); }
        }
        // QColorDialogStaticData::readSettings: QtProject "Qt/customColors/i"
        u.eigeneFarben.fill(0xFFFFFFU);
        for (std::size_t i = 0; i < u.eigeneFarben.size(); ++i) {
            const auto f = k.find("QtCustomColor" + std::to_string(i));
            if (f != k.end()) {
                try {
                    u.eigeneFarben[i] = static_cast<unsigned>(std::stoul(f->second)) & 0xFFFFFFU;
                } catch (...) {
                }
            }
        }
        u.eigeneFarbenGeladen = true;
    }
    // Texturbrowser (TextureBrowser_Construct: registerPreference, texwindow.cpp:2113-2138)
    karte::TexturBrowserEinstellungen& t = ed.texBro.e;
    const int skala = static_cast<int>(zahl("TextureScale", 50));
    t.skala = karte::texturSkalaIndex(skala) >= 0 ? skala : 50;
    if (const int g = static_cast<int>(zahl("UniformTextureSize", 160)); g >= 16) { t.einheitsGroesse = g; }   // UniformTextureSizeImport
    if (const int g = static_cast<int>(zahl("UniformTextureMinSize", 48)); g >= 16) { t.einheitsMin = g; }
    t.rollbalken = zahl("TextureScrollbar", 1) != 0.0F;
    t.shaderZeigen = zahl("ShowShaders", 1) != 0.0F;
    t.texturenZeigen = zahl("ShowTextures", 1) != 0.0F;
    t.nurShaderliste = zahl("ShowShaderlistOnly", 0) != 0.0F;
    t.festeGroesse = zahl("FixedSize", 1) != 0.0F;
    t.ohneNotex = zahl("FilterNotex", 0) != 0.0F;
    t.transparenz = zahl("EnableAlpha", 0) != 0.0F;
    t.vonAnfang = zahl("SearchFromStart", 0) != 0.0F;
    t.startShader = std::clamp(static_cast<int>(zahl("LoadShaders", 0)), 0, 1);
    t.radSchritt = std::clamp(static_cast<int>(zahl("WheelMouseInc", 64)), 0, 8192);
    t.commonOhneTexturen = zahl("HideNonShadersInCommon", 1) != 0.0F;
    ed.texBro.hoeheGeaendert();
    ed.teilerFuer = -1;
    // Grid_construct (grid.cpp:264-275): GridDefault -> g_grid_power; GridMaxCoordPower ->
    // maxGridCoordPowerImport (Region_defaultMinMax)
    ed.rasterStandard = std::clamp(static_cast<int>(zahl("GridDefault", karte::Raster::kStandard)), 0, 13);
    ed.raster.standardSetzen(ed.rasterStandard);
    ed.rasterMaxPotenz = static_cast<int>(zahl("GridMaxCoordPower", 4));
    ed.raster.setzeMaxKoordPotenz(ed.rasterMaxPotenz);
    karte::regionStandard(ed.region, ed.raster.maxKoord());
    // Selection_construct "NudgeAfterClone" (select.cpp:1925); Map_Construct
    // "LastMap", "LoadLastMap" (map.cpp:2447-2448)
    ed.nachKlonenSchubsen = zahl("NudgeAfterClone", 0) != 0.0F;
    ed.letzteKarteLaden = zahl("LoadLastMap", 1) != 0.0F;
    {
        const auto it = k.find("LastMap");
        ed.letzteKarte = it != k.end() ? it->second : std::string();
    }
    // UndoSystemAPI: "UndoLevels" (undo.cpp:422) -> setLevels
    ed.karte.undo.setzeStufen(static_cast<std::size_t>(std::max(0, static_cast<int>(zahl("UndoLevels", 512)))));
    // Brush_Construct (brushmodule.cpp:132-182): BrushType, BrushAlwaysCaulk, BrushSnapPlanes
    // (TexdefDefaultScale liest spielPruefen: nach default_scale aus der .game-Datei)
    ed.pinselTyp = std::clamp(static_cast<int>(zahl("BrushType", 1)), 0, 2);
    // die leere Karte des Starts (Map_New nach Brush_Construct) im Format der Einstellung
    if (ed.karte.entitaeten().empty()) { ed.karte.kontext.format = static_cast<karte::PinselFormat>(ed.pinselTyp); }
    ed.bearbeitung.immerCaulk = zahl("BrushAlwaysCaulk", 0) != 0.0F;
    karte::setzeEbenenPunkteGanzzahlig(zahl("BrushSnapPlanes", 0) != 0.0F);
    // XYWindow_Construct (xywindow.cpp:2280-2285): XYMSAA (Abtastungen), 2DZoomInToPointer,
    // ChaseMouse, NoStipple
    {
        const int xyMsaa = static_cast<int>(zahl("XYMSAA", 8));
        ed.anzeige.msaa = (xyMsaa == 0 || xyMsaa == 2 || xyMsaa == 4 || xyMsaa == 8 || xyMsaa == 16 || xyMsaa == 32) ? xyMsaa : 8;
    }
    ed.anzeige.zumZeiger = zahl("2DZoomInToPointer", 1) != 0.0F;
    ed.anzeige.jagen = zahl("ChaseMouse", 1) != 0.0F;
    ed.anzeige.keineStrichelung = zahl("NoStipple", 1) != 0.0F;
    // RegisterGlobalPreferences (preferences.cpp:182-183): gamefile (LatchedAssign), gamePrompt;
    // RegisterPreferences (preferences.cpp:824-828): GameName, GameMode; MainFrame_Construct
    // (mainframe.cpp:2113-2117): ExtraResourcePath0..4, EnginePath
    {
        const auto text = [&](const std::string& n) {
            const auto it = k.find(n);
            return it != k.end() ? it->second : std::string();
        };
        const std::string datei = text("gamefile");
        ed.spielDatei = (datei == "ja.game" || datei == "jk2.game") ? datei : std::string();
        ed.spielDateiNeu.clear();
        ed.spielFrage = zahl("gamePrompt", 0) != 0.0F;
        ed.spielName = text("GameName");
        ed.spielModus = text("GameMode") == "mp" ? "mp" : "sp";
        ed.enginePfad = ordnerAbsolut(text("EnginePath"));   // NRC#164: ein relativer Pfad aus der Einstellung wird absolut
        // Layout: "DetachableMenus" (mainframe.cpp:2106); "CustomShaderEditorCommand"
        // (preferences.cpp:826); "OpenGLFont", "OpenGLFontSize" (mainframe.cpp:2110-2111)
        ed.menueAbreissbar = zahl("DetachableMenus", 1) != 0.0F;
        // Stufe 7 Punkt 6b: eigene Einstellungen (Vorgaben: Menues im Stil des Programms, Knoepfe wie NRC)
        ed.menueNrcStil = text("BhedMenuStyle") == "nrc";
        mass::knopfStufe = std::clamp(static_cast<int>(zahl("BhedToolbarButtons", 1)), 0, 2);
        ed.shaderEditorBefehl = text("CustomShaderEditorCommand");
        if (k.count("OpenGLFont") != 0U) { ed.glSchriftName = text("OpenGLFont"); }
        ed.glSchriftGroesse = std::clamp(static_cast<int>(zahl("OpenGLFontSize", 8)), 1, 512);
        for (std::size_t i = 0; i < ed.zusatzPfade.size(); ++i) { ed.zusatzPfade[i] = ordnerAbsolut(text("ExtraResourcePath" + std::to_string(i))); }   // NRC#164
    }
    // BuildMonitor_Construct (watchbsp.cpp:257-268)
    {
        Editor::BauEinstellungen& b = ed.bau;
        b.ueberwachen = zahl("BuildMonitor", 1) != 0.0F;   // ja.game: kein no_bsp_monitor
        b.spielStarten = zahl("BuildRunGame", 0) != 0.0F;
        b.leckStopp = zahl("BuildLeakStop", 1) != 0.0F;
        b.logAusgeben = zahl("BuildDumpLog", 0) != 0.0F;
        const auto text = [&](const char* n, karte::VorgabeText& t) {
            const auto it = k.find(n);
            t.importieren(it != k.end() ? it->second : std::string());
        };
        text("BuildEngineExecutable", b.engine);
        text("BuildEngineExecutableMP", b.engineMp);
        text("BuildEngineArgs", b.argumente);
        text("BuildEngineArgsMP", b.argumenteMp);
        const auto ziel = k.find("BuildTargetFolder");   // Abweichung: Ziel-Ordner
        b.zielOrdner = ziel != k.end() ? ziel->second : std::string();
        b.melden = zahl("BhedBuildNotify", 1) != 0.0F;   // Stufe 8a (eigene Einstellung)
        ed.sprungMacht = std::clamp(static_cast<int>(zahl("BhedJumpCheckForce", 0)), 0, 3);   // Stufe 9 Punkt 4
        const auto test = k.find("BhedTestGameExe");   // Stufe 9 Punkt 1: Im Spiel testen
        b.testExe = test != k.end() ? test->second : std::string();
        b.editorDaten = zahl("BhedKeepEditorData", 0) != 0.0F;
        b.visWieder = zahl("BhedVisReuse", 0) != 0.0F;
        b.lichtWieder = zahl("BhedLightReuse", 0) != 0.0F;
        b.visExakt = zahl("BhedVisExact", 0) != 0.0F;   // vis1
        // Stufe 8g "BhedGpuBake" 0/1, Stufe 8d "BhedGpuBakeMode" off/on/auto. Bis 8g stand die Vorgabe
        // (0) in jeder gespeicherten Einstellung - nur ein ausdrueckliches 1 wird "on", sonst Auto.
        {
            const auto mo = k.find("BhedGpuBakeMode");
            const auto alt = k.find("BhedGpuBake");
            b.gpuBacken = mo != k.end() ? karte::gpuBackenAusName(mo->second, karte::kGpuBackenVorgabe)
                          : (alt != k.end() && alt->second == "1") ? karte::GpuBacken::Ein
                                                                    : karte::kGpuBackenVorgabe;
        }
        ed.bspRueck.modelle = zahl("BhedBspRecoverModels", 1) != 0.0F;
        ed.bspRueck.flaechen = zahl("BhedBspUnknownFaces", 1) != 0.0F;
        ed.bspRueck.lichter = zahl("BhedBspEstimateLights", 0) != 0.0F;
    }
    // Kamera (Camera_registerPreferencesPage, CamWnd_Construct: camwindow.cpp:2543-2563)
    karte::KameraEinstellungen& c = ed.kameraE;
    c.kubikSkala = std::clamp(static_cast<int>(zahl("CubicScale", 14)), 1, 23);
    c.tempo = std::clamp(static_cast<int>(zahl("CamMoveSpeed", 500)), 1, karte::kTempoMax);
    c.zeitBisMax = std::clamp(static_cast<int>(zahl("CamMoveTimeToMaxSpeed", 200)), 0, 5000);
    c.radTempo = std::clamp(static_cast<int>(zahl("ScrollMoveSpeed", 100)), 0, 999);
    c.strafeTempo = std::clamp(zahl("CamStrafeSpeed", 1.0F), 0.1F, 10.0F);
    c.winkelTempo = std::clamp(zahl("Sensitivity", 3.0F), 0.1F, 30.0F);
    c.mausUmkehren = zahl("CamInverseMouse", 0) != 0.0F;
    c.zumZeiger = zahl("3DZoomInToPointer", 1) != 0.0F;
    c.diskret = zahl("CamDiscrete", 1) != 0.0F;
    c.kubisch = zahl("CubicClipping", 0) != 0.0F;
    c.faerben = zahl("CameraFaceFill", 1) != 0.0F;
    c.flaechenDraht = zahl("CameraFaceWire", 1) != 0.0F;
    c.modus = karte::modusAusZahl(static_cast<int>(zahl("CameraRenderMode", 2)));
    if (c.modus == karte::KameraModus::Licht) { c.modus = karte::KameraModus::Textur; }   // nur doom3
    // CameraMSAA: die Zahl der Abtastungen (CamMSAAImport: 1 << Index)
    const int msaa = static_cast<int>(zahl("CameraMSAA", 8));
    c.msaa = (msaa == 0 || msaa == 2 || msaa == 4 || msaa == 8 || msaa == 16 || msaa == 32) ? msaa : 8;
    c.strafeModus = std::clamp(static_cast<int>(zahl("StrafeMode", 3)), 0, 4);
    c.sichtfeld = std::clamp(zahl("fieldOfView", 100.0F), 1.0F, 175.0F);
    c.zeigeStatistik = zahl("ShowStats", 0) != 0.0F;
    c.zeigeWorkzone = zahl("ShowWorkzone3d", 1) != 0.0F;
    c.zeigeGroesse = zahl("ShowSize3d", 1) != 0.0F;
    // Stufe 9c: Rand und Reihenfolge der Leisten
    {
        std::vector<std::pair<std::string, karte::LeistenPlatz>> l = {
            {"haupt", {karte::LeistenRand::Oben, 0, true, 0, 0}}, {"filter", {karte::LeistenRand::Rechts, 0, true, 0, 0}}, {"plugin", {karte::LeistenRand::Rechts, 1, true, 0, 0}}};
        const auto d = k.find("BhedToolbarDock");
        if (d != k.end()) { (void)karte::leistenLesen(d->second, l); }
        for (std::size_t i = 0; i < 3; ++i) { ed.leistenPlaetze[i] = l[i].second; }
        ed.echtLicht.patchSchatten = zahl("BhedPatchShadows", 0) != 0.0F;
        ed.echtLicht.effekte = zahl("BhedRealtimeEffects", 1) != 0.0F;   // Stufe 9d
        ed.echtLicht.bewegung = zahl("BhedRealtimeMotion", 1) != 0.0F;   // TESTER1811
        ed.echtLicht.wetter = zahl("BhedRealtimeWeather", 1) != 0.0F;    // TESTER1811
        ed.echtLicht.schattenStrahlen = zahl("BhedRaytracedShadows", 0) != 0.0F;   // DXR (rc612)
        ed.echtLicht.spielbild = zahl("BhedBuiltAsInGame", 1) != 0.0F;   // rc608 Teil 11
    }
    // TESTER2111 Teil 3 ("when i click on something like texture lock and vertex lock when i quit and come back it should be the same"):
    // die Schalter, die NRC mit GlobalPreferenceSystem().registerPreference dauerhaft speichert und die bis hier nur fuer die Sitzung
    // galten. Vorgaben wie in NRC (brush.cpp:38-39 false; die Felder von Anzeige und schwebendSichtbar tragen sie) - auch nach
    // "Reset Registry" (settings.karte leer)
    {
        const auto schalter = [&](const char* name, bool& wert, bool vorgabe) { wert = zahl(name, vorgabe ? 1.0F : 0.0F) != 0.0F; };
        const Anzeige v{};
        schalter("TextureLock", ed.karte.kontext.texturLock, false);              // brushmodule.cpp:179
        schalter("TextureVertexLock", ed.bearbeitung.texturEckenSperre, false);   // brushmodule.cpp:180
        Anzeige& a = ed.anzeige;                                                    // XYWindow_Construct (xywindow.cpp)
        schalter("ShowSize2d", a.groesse2d, v.groesse2d);
        schalter("ShowCrosshair", a.fadenkreuz, v.fadenkreuz);
        schalter("SI_ShowCoords", a.koordinaten, v.koordinaten);
        schalter("SI_ShowOutlines", a.umriss, v.umriss);
        schalter("SI_ShowAxis", a.achsen, v.achsen);
        schalter("ShowWorkzone2d", a.workzone2d, v.workzone2d);
        schalter("SI_ShowAngles", a.winkel, v.winkel);                              // Entity_Construct (plugins/entity/entity.cpp)
        schalter("SI_ShowNames", a.namen, v.namen);
        schalter("SI_ShowBboxes", a.kaesten, v.kaesten);
        schalter("SI_ShowConnections", a.verbindungen, v.verbindungen);
        schalter("LightRadiuses", a.lichtRadien, v.lichtRadien);
        schalter("XYVIS", ed.schwebendSichtbar[2], true);                           // xywindow.cpp:2306-2308 (CamVIS nicht: camwindow.cpp:2565)
        schalter("XZVIS", ed.schwebendSichtbar[1], true);
        schalter("YZVIS", ed.schwebendSichtbar[0], true);
    }
    // ToolbarHiddenButtons: "%Name%%Name%..." (gtkmisc.cpp:147)
    ed.versteckteKnoepfe.clear();
    const auto it = k.find("ToolbarHiddenButtons");
    if (it == k.end()) {
        for (const std::string& n : befehle::standardVersteckt()) { ed.versteckteKnoepfe.insert(n); }
    } else {
        std::size_t p = 0;
        while ((p = it->second.find('%', p)) != std::string::npos) {
            const std::size_t q = it->second.find('%', p + 1);
            if (q == std::string::npos) { break; }
            if (q > p + 1) { ed.versteckteKnoepfe.insert(it->second.substr(p + 1, q - p - 1)); }
            p = q + 1;
        }
    }
    belegungLaden();
    ed.belegungGeladen = true;
}

// Tastenbelegung (LoadCommandMap). rc612 NUMPAD: vorher stehen die Vorgaben des Ziffernblocks fest. Einstellungen von
// vor rc612 kennen den Schalter nicht - ihre Belegung gilt wie in NRC, danach kommt die Vorgabe "Raster": eine eigene
// Taste auf dem Ziffernblock behaelt so ihre Wirkung (Belegung::ziffernblockRaster).
void belegungLaden() {
    Editor& ed = e();
    const auto& k = g_app->settings.karte;
    const auto zb = k.find("BhedNumpad");
    ed.belegung.ziffernblockRaster(zb != k.end() && zb->second != "views");
    std::vector<std::pair<std::string, std::string>> eigene(g_app->settings.karteTasten.begin(),
                                                             g_app->settings.karteTasten.end());
    for (const std::string& m : ed.belegung.laden(eigene)) { warnung(m); }
    if (zb == k.end()) { ed.belegung.ziffernblockRaster(true); }
}

// Stufe 7 Punkt 6b: Knopfgroesse der Werkzeugleisten (0 klein, 1 normal wie
// NRC, 2 gross) - wirkt im naechsten Bild (die Leisten und die Teiler rechnen
// mit mass::leisteH()) und wird gleich gespeichert.
void knopfGroesseSetzen(int stufe) {
    mass::knopfStufe = std::clamp(stufe, 0, 2);
    einstellungenSpeichern();
}
void menueStilSetzen(bool nrc) {
    e().menueNrcStil = nrc;
    einstellungenSpeichern();
}
void ziffernblockSetzen(bool raster) {
    e().belegung.ziffernblockRaster(raster);
    einstellungenSpeichern();
}

void einstellungenSpeichern() {
    Editor& ed = e();
    auto& k = g_app->settings.karte;
    // Stufe 7 Punkt 6b: eigene Einstellungen (nicht in NRC)
    k["BhedMenuStyle"] = ed.menueNrcStil ? "nrc" : "program";
    k["BhedNumpad"] = ed.belegung.ziffernblockRaster() ? "grid" : "views";   // rc612 NUMPAD
    k["BhedToolbarButtons"] = std::to_string(mass::knopfStufe);
    k["QE4StyleWindows"] = std::to_string(static_cast<int>(ed.anordnung));
    k["BuiltInGroupDialog"] = ed.gruppenDialogEingebaut ? "1" : "0";
    k["ClipperCaulk"] = ed.bearbeitung.clipperCaulk ? "1" : "0";
    k["ClipperResetFlip"] = ed.bearbeitung.clipperUmdrehenZuruecksetzen ? "1" : "0";
    k["ClipperResetPoints"] = ed.bearbeitung.clipperPunkteZuruecksetzen ? "1" : "0";
    k["Clipper2PointsIn2D"] = ed.bearbeitung.clipper2Punkte2d ? "1" : "0";
    k["ClipperDoubleclickedSplit"] = std::to_string(ed.bearbeitung.clipperDoppelklickTeilen);
    k["Subdivisions"] = std::to_string(karte::patchUnterteilungSchwelle());
    k["SI_SurfaceTexdef_Scale1"] = karte::zahlText(ed.siWerte.skalierung[0]);
    k["SI_SurfaceTexdef_Scale2"] = karte::zahlText(ed.siWerte.skalierung[1]);
    k["SI_SurfaceTexdef_Shift1"] = karte::zahlText(ed.siWerte.verschiebung[0]);
    k["SI_SurfaceTexdef_Shift2"] = karte::zahlText(ed.siWerte.verschiebung[1]);
    k["SI_SurfaceTexdef_Rotate"] = karte::zahlText(ed.siWerte.drehung);
    k["SnapTToGrid"] = ed.siWerte.rasterAnpassen ? "1" : "0";
    k["TagsShowGui"] = ed.tags.gui ? "1" : "0";
    k["SI_Exclude"] = std::to_string(ed.filterMaske);
    k["ModelBrowserCellSize"] = std::to_string(ed.modBroE.zelle);
    k["ModelBrowserFolders"] = ed.modBroE.ordner;
    k["ModelBrowserConvertMd3"] = ed.modBroE.umwandeln ? "1" : "0";
    {
        char z[96];
        std::snprintf(z, sizeof(z), "%g %g %g", static_cast<double>(ed.modBroE.hintergrund[0]), static_cast<double>(ed.modBroE.hintergrund[1]),
                      static_cast<double>(ed.modBroE.hintergrund[2]));
        k["ColorModBroBackground"] = z;
    }
    k["Autosave"] = ed.autosave.an ? "1" : "0";
    k["AutosaveMinutes"] = std::to_string(ed.autosave.minuten);
    k["Snapshots"] = ed.autosave.schnappschuesse ? "1" : "0";
    k["OptimizerNear"] = std::to_string(ed.optimierer.knappProzent);
    k["OptimizerAfterBuild"] = ed.optimierer.nachBau ? "1" : "0";
    k["OptimizerRules"] = std::to_string(ed.optimierer.regelwerk);
    k["OptimizerPortals"] = std::to_string(ed.optimierer.portalSchwelle);
    k["OptimizerTriangles"] = std::to_string(ed.optimierer.dreieckSchwelle);
    {   // CW-PRUEF
        const auto z = [](double v) {
            char t[32];
            std::snprintf(t, sizeof(t), "%g", v);
            return std::string(t);
        };
        k["OptimizerTolerance"] = z(ed.optimierer.masse.toleranz);
        k["OptimizerCoplanar"] = z(ed.optimierer.masse.deckung);
        k["OptimizerDoorHeight"] = z(ed.optimierer.masse.tuerHoehe);
        k["OptimizerDoorWidth"] = z(ed.optimierer.masse.tuerBreite);
        k["OptimizerCorridorHeight"] = z(ed.optimierer.masse.gangHoehe);
        k["OptimizerCorridorWidth"] = z(ed.optimierer.masse.gangBreite);
        k["OptimizerStepArea"] = z(ed.optimierer.masse.stufenFlaeche);
        k["OptimizerImageMin"] = std::to_string(ed.optimierer.masse.bildMin);
        k["OptimizerImageMax"] = std::to_string(ed.optimierer.masse.bildMax);
        k["OptimizerCloneWars"] = ed.optimierer.clonewars ? "1" : "0";   // CW-IMPORT
        k["BhedTestFigure"] = ed.testfigur.an ? "1" : "0";                // CW-IMPORT Punkt 1
        k["BhedTestFigureCrouch"] = ed.testfigur.geduckt ? "1" : "0";
        k["BhedTestFigureMarks"] = ed.testfigur.marken ? "1" : "0";
        k["BhedTestFigureModel"] = ed.testfigur.modellZeigen ? "1" : "0";
        k["BhedTestFigureModelPath"] = ed.testfigur.modellPfad;
        k["BhedImportPreset"] = std::to_string(ed.geoImport.vorlage);   // CW-IMPORT Punkt 2
        k["BhedImportFlip"] = ed.geoImport.umdrehen ? "1" : "0";
        k["BhedImportSolid"] = ed.geoImport.volumen ? "1" : "0";   // OBJBRUSH2
        k["BhedImportSimplify"] = std::to_string(ed.geoImport.naeherung);   // OBJBRUSH3 T2b
        char achsen[64];
        std::snprintf(achsen, sizeof(achsen), "%d %d %d %d %d %d", ed.geoImport.achse[0], ed.geoImport.achse[1], ed.geoImport.achse[2],
                      ed.geoImport.vorzeichen[0], ed.geoImport.vorzeichen[1], ed.geoImport.vorzeichen[2]);
        k["BhedImportAxes"] = achsen;
    }
    k["RegionBoxShader"] = ed.regionKastenShader;
    k["GridDefault"] = std::to_string(ed.rasterStandard);
    k["GridMaxCoordPower"] = std::to_string(ed.rasterMaxPotenz);
    k["NudgeAfterClone"] = ed.nachKlonenSchubsen ? "1" : "0";
    k["LoadLastMap"] = ed.letzteKarteLaden ? "1" : "0";
    k["LastMap"] = ed.letzteKarte;
    k["UndoLevels"] = std::to_string(ed.karte.undo.stufen());
    k["BrushType"] = std::to_string(ed.pinselTyp);
    k["BrushAlwaysCaulk"] = ed.bearbeitung.immerCaulk ? "1" : "0";
    k["BrushSnapPlanes"] = karte::ebenenPunkteGanzzahlig() ? "1" : "0";
    k["TexdefDefaultScale"] = karte::zahlText(karte::standardTexturSkalierung());
    k["XYMSAA"] = std::to_string(ed.anzeige.msaa);
    k["2DZoomInToPointer"] = ed.anzeige.zumZeiger ? "1" : "0";
    k["ChaseMouse"] = ed.anzeige.jagen ? "1" : "0";
    k["NoStipple"] = ed.anzeige.keineStrichelung ? "1" : "0";
    k["BuildMonitor"] = ed.bau.ueberwachen ? "1" : "0";
    k["BuildRunGame"] = ed.bau.spielStarten ? "1" : "0";
    k["BuildLeakStop"] = ed.bau.leckStopp ? "1" : "0";
    k["BuildDumpLog"] = ed.bau.logAusgeben ? "1" : "0";
    k["BuildTargetFolder"] = ed.bau.zielOrdner;
    k["BhedBuildNotify"] = ed.bau.melden ? "1" : "0";
    k["BhedJumpCheckForce"] = std::to_string(ed.sprungMacht);
    k["BhedTestGameExe"] = ed.bau.testExe;
    k["BhedKeepEditorData"] = ed.bau.editorDaten ? "1" : "0";
    k["BhedVisReuse"] = ed.bau.visWieder ? "1" : "0";
    k["BhedLightReuse"] = ed.bau.lichtWieder ? "1" : "0";
    k["BhedVisExact"] = ed.bau.visExakt ? "1" : "0";   // vis1
    k["BhedGpuBakeMode"] = karte::gpuBackenName(ed.bau.gpuBacken);   // Stufe 8d (bis 8g "BhedGpuBake")
    k.erase("BhedGpuBake");
    k["BhedBspRecoverModels"] = ed.bspRueck.modelle ? "1" : "0";
    k["BhedBspUnknownFaces"] = ed.bspRueck.flaechen ? "1" : "0";
    k["BhedBspEstimateLights"] = ed.bspRueck.lichter ? "1" : "0";
    k["BuildEngineExecutable"] = ed.bau.engine.text;   // DefaultableString::Export: ohne Vorgabe
    k["BuildEngineExecutableMP"] = ed.bau.engineMp.text;
    k["BuildEngineArgs"] = ed.bau.argumente.text;
    k["BuildEngineArgsMP"] = ed.bau.argumenteMp.text;
    k["gamefile"] = !ed.spielDateiNeu.empty() ? ed.spielDateiNeu : ed.spielDatei;   // CopiedStringExportStringCaller( m_latched )
    k["gamePrompt"] = ed.spielFrage ? "1" : "0";
    k["GameName"] = ed.spielName;
    k["GameMode"] = ed.spielModus;
    k["EnginePath"] = ed.enginePfad;
    for (std::size_t i = 0; i < ed.zusatzPfade.size(); ++i) { k["ExtraResourcePath" + std::to_string(i)] = ed.zusatzPfade[i]; }
    k["DetachableMenus"] = ed.menueAbreissbar ? "1" : "0";
    k["CustomShaderEditorCommand"] = ed.shaderEditorBefehl;
    k["OpenGLFont"] = ed.glSchriftName;
    k["OpenGLFontSize"] = std::to_string(ed.glSchriftGroesse);
    k["TextureMipLevel"] = std::to_string(ed.texQual.mipStufe);
    k["SI_Gamma"] = karte::zahlText(ed.texQual.gamma);
    k["TextureFiltering"] = std::to_string(ed.texQual.modus);
    k["TextureAnisotropy"] = ed.texQual.anisotropie ? "1" : "0";
    k["TextureCompressionFormat"] = std::to_string(ed.texQual.kompression);
    const auto liste = [](const std::vector<int>& v) {
        std::string s;
        for (const int i : v) { s += (s.empty() ? "" : ",") + std::to_string(i); }
        return s;
    };
    k["BhedPlayAtSpawn"] = ed.spielen.startAnSpawn ? "1" : "0";   // Stufe 8b Punkt 3
    // Stufe 8b Punkt 2: Split-Fenster frei belegen (nur mit dem Schalter gemerkt)
    k["BhedSplitFree"] = ed.splitFrei ? "1" : "0";
    if (ed.splitFrei) {
        k["BhedSplitSlots"] = liste(std::vector<int>(ed.splitBelegung.begin(), ed.splitBelegung.end()));
        k["BhedViewTypes"] = liste({static_cast<int>(ed.xy[0].ansicht.typ), static_cast<int>(ed.xy[1].ansicht.typ), static_cast<int>(ed.xy[2].ansicht.typ)});
        if (!ed.splitHGroessen.empty()) { k["BhedSplitH"] = liste(ed.splitHGroessen); }
        if (!ed.splitVGroessen.empty()) { k["BhedSplitV"] = liste(ed.splitVGroessen); }
        if (!ed.splitV2Groessen.empty()) { k["BhedSplitV2"] = liste(ed.splitV2Groessen); }
    } else {
        for (const char* n : {"BhedSplitSlots", "BhedViewTypes", "BhedSplitH", "BhedSplitV", "BhedSplitV2"}) { k.erase(n); }
    }
    if (!ed.hGroessen.empty()) { k["hSplit"] = liste(ed.hGroessen); }
    if (!ed.vGroessen.empty()) { k["vSplit"] = liste(ed.vGroessen); }
    if (!ed.v2Groessen.empty()) { k["vSplit2"] = liste(ed.v2Groessen); }
    if (!ed.texGroessen.empty()) { k["TextureBrowserSplitter"] = liste(ed.texGroessen); }
    {
        const EntitaetenOberflaeche& u = ed.ent;
        if (!u.groessen.empty()) { k["EntityInspectorSplitter"] = liste(u.groessen); }
        k["EntListSearchFromStart"] = u.listeVonAnfang ? "1" : "0";
        k["LastLightIntensity"] = std::to_string(u.lichtLetzte);
        k["SI_ShowNamesDist"] = std::to_string(u.namenAbstand);
        k["SI_ShowNamesRatio"] = std::to_string(ed.anzeige.namenVerhaeltnis);
        k["SI_ShowTargetNames"] = u.zielnamen ? "1" : "0";
        char farbe[96];
        std::snprintf(farbe, sizeof(farbe), "%g %g %g", static_cast<double>(u.farbe[0]), static_cast<double>(u.farbe[1]),
                      static_cast<double>(u.farbe[2]));
        k["EntitySelectedColor"] = farbe;
        for (std::size_t i = 0; i < u.eigeneFarben.size(); ++i) {
            if (u.eigeneFarben[i] != 0xFFFFFFU) {
                k["QtCustomColor" + std::to_string(i)] = std::to_string(u.eigeneFarben[i]);
            } else {
                k.erase("QtCustomColor" + std::to_string(i));
            }
        }
    }
    const karte::TexturBrowserEinstellungen& t = ed.texBro.e;
    k["TextureScale"] = std::to_string(t.skala);
    k["UniformTextureSize"] = std::to_string(t.einheitsGroesse);
    k["UniformTextureMinSize"] = std::to_string(t.einheitsMin);
    k["TextureScrollbar"] = t.rollbalken ? "1" : "0";
    k["ShowShaders"] = t.shaderZeigen ? "1" : "0";
    k["ShowTextures"] = t.texturenZeigen ? "1" : "0";
    k["ShowShaderlistOnly"] = t.nurShaderliste ? "1" : "0";
    k["FixedSize"] = t.festeGroesse ? "1" : "0";
    k["FilterNotex"] = t.ohneNotex ? "1" : "0";
    k["EnableAlpha"] = t.transparenz ? "1" : "0";
    k["SearchFromStart"] = t.vonAnfang ? "1" : "0";
    k["LoadShaders"] = std::to_string(t.startShader);
    k["WheelMouseInc"] = std::to_string(t.radSchritt);
    k["HideNonShadersInCommon"] = t.commonOhneTexturen ? "1" : "0";
    const karte::KameraEinstellungen& c = ed.kameraE;
    const auto zahlText = [](float f) {
        char z[32];
        std::snprintf(z, sizeof(z), "%g", static_cast<double>(f));
        return std::string(z);
    };
    // SelectionSystem_Construct: registerPreference
    k["SELECT_EPSILON"] = std::to_string(static_cast<int>(ed.bearbeitung.waehlEpsilon));
    k["PreferPointEntsIn2D"] = ed.bearbeitung.einstellung.punktEntitaetenIn2d ? "1" : "0";
    k["3DCreateBrushes"] = ed.bearbeitung.pinselIn3d ? "1" : "0";
    k["3DMoveStyle"] = std::to_string(ed.bearbeitung.bewegStil3d);
    k["CubicScale"] = std::to_string(c.kubikSkala);
    k["CamMoveSpeed"] = std::to_string(c.tempo);
    k["CamMoveTimeToMaxSpeed"] = std::to_string(c.zeitBisMax);
    k["ScrollMoveSpeed"] = std::to_string(c.radTempo);
    k["CamStrafeSpeed"] = zahlText(c.strafeTempo);
    k["Sensitivity"] = zahlText(c.winkelTempo);
    k["CamInverseMouse"] = c.mausUmkehren ? "1" : "0";
    k["3DZoomInToPointer"] = c.zumZeiger ? "1" : "0";
    k["CamDiscrete"] = c.diskret ? "1" : "0";
    k["CubicClipping"] = c.kubisch ? "1" : "0";
    k["CameraFaceFill"] = c.faerben ? "1" : "0";
    k["CameraFaceWire"] = c.flaechenDraht ? "1" : "0";
    k["CameraRenderMode"] = std::to_string(static_cast<int>(c.modus));
    k["CameraMSAA"] = std::to_string(c.msaa);
    k["StrafeMode"] = std::to_string(c.strafeModus);
    k["fieldOfView"] = zahlText(c.sichtfeld);
    k["ShowStats"] = c.zeigeStatistik ? "1" : "0";
    k["ShowWorkzone3d"] = c.zeigeWorkzone ? "1" : "0";
    k["ShowSize3d"] = c.zeigeGroesse ? "1" : "0";
    std::string versteckt;
    for (const std::string& n : ed.versteckteKnoepfe) { versteckt += "%" + n + "%"; }
    k["ToolbarHiddenButtons"] = versteckt;
    k["BhedToolbarDock"] = karte::leistenText({{"haupt", ed.leistenPlaetze[0]}, {"filter", ed.leistenPlaetze[1]}, {"plugin", ed.leistenPlaetze[2]}});
    k["BhedPatchShadows"] = ed.echtLicht.patchSchatten ? "1" : "0";
    k["BhedRealtimeEffects"] = ed.echtLicht.effekte ? "1" : "0";   // Stufe 9d
    k["BhedRealtimeMotion"] = ed.echtLicht.bewegung ? "1" : "0";   // TESTER1811
    k["BhedRealtimeWeather"] = ed.echtLicht.wetter ? "1" : "0";    // TESTER1811
    k["BhedRaytracedShadows"] = ed.echtLicht.schattenStrahlen ? "1" : "0";   // DXR (rc612)
    k["BhedBuiltAsInGame"] = ed.echtLicht.spielbild ? "1" : "0";   // rc608 Teil 11
    {   // TESTER2111 Teil 3: die Schalter, die NRC dauerhaft speichert (siehe einstellungenLaden)
        const auto schalter = [&k](const char* name, bool wert) { k[name] = wert ? "1" : "0"; };
        schalter("TextureLock", ed.karte.kontext.texturLock);
        schalter("TextureVertexLock", ed.bearbeitung.texturEckenSperre);
        const Anzeige& a = ed.anzeige;
        schalter("ShowSize2d", a.groesse2d);
        schalter("ShowCrosshair", a.fadenkreuz);
        schalter("SI_ShowCoords", a.koordinaten);
        schalter("SI_ShowOutlines", a.umriss);
        schalter("SI_ShowAxis", a.achsen);
        schalter("ShowWorkzone2d", a.workzone2d);
        schalter("SI_ShowAngles", a.winkel);
        schalter("SI_ShowNames", a.namen);
        schalter("SI_ShowBboxes", a.kaesten);
        schalter("SI_ShowConnections", a.verbindungen);
        schalter("LightRadiuses", a.lichtRadien);
        schalter("XYVIS", ed.schwebendSichtbar[2]);
        schalter("XZVIS", ed.schwebendSichtbar[1]);
        schalter("YZVIS", ed.schwebendSichtbar[0]);
    }
    g_app->settings.karteTasten.clear();
    for (const auto& [name, taste] : ed.belegung.abweichende()) { g_app->settings.karteTasten[name] = taste; }
}

// QMenuPrivate::toggleTearOff: ist das Menue schon abgerissen, schliesst das
// Fenster; sonst ein QTornOffMenu an der Stelle des Menues. Danach
// hideUpToMenuBar: alle Menues zu.
void abreissen(std::size_t start, const std::string& kennung, const std::string& titel, float x, float y) {
    Editor& ed = e();
    const auto it = std::find_if(ed.abrisse.begin(), ed.abrisse.end(), [&](const Editor::Abriss& a) { return a.kennung == kennung; });
    if (it != ed.abrisse.end()) {
        ed.abrisse.erase(it);
    } else {
        Editor::Abriss a;
        a.titel = titel;   // QPlatformTheme::removeMnemonics( title ).trimmed(): die Titel tragen kein '&'
        a.start = start;
        a.kennung = kennung;
        a.x = x;
        a.y = y;
        ed.abrisse.push_back(a);
    }
    ImGui::ClosePopupsExceptModals();
}

void zeichneAbrisse() {
    Editor& ed = e();
    const auto& liste = befehle::menues();
    for (std::size_t n = 0; n < ed.abrisse.size();) {
        Editor::Abriss& a = ed.abrisse[n];
        bool offen = true;
        std::string kennung = "abriss" + a.kennung;   // ohne '#' (sonst beginnt die ImGui-Kennung mitten darin)
        std::replace(kennung.begin(), kennung.end(), '#', '_');
        if (qtAbrissFensterAnfang(a.titel.c_str(), kennung.c_str(), &offen, a.x, a.y, a.neu)) {
            std::size_t i = a.start;
            eintraegeZeichnen(liste, i);
            qtAbrissFensterEnde();
        }
        a.neu = false;
        if (!offen) {   // WA_DeleteOnClose
            ed.abrisse.erase(ed.abrisse.begin() + static_cast<std::ptrdiff_t>(n));
        } else {
            ++n;
        }
    }
}

void menueEintraege(const std::vector<MenueEintrag>& liste, std::size_t erster) {
    std::size_t i = erster;
    eintraegeZeichnen(liste, i);
}

// QMenuBar: "&File" usw. sind Alt-Kuerzel (QKeySequence::mnemonic) - nur mit
// NRCs Wortlaut (uebersetzte Titel haben keine).
bool leistenMnemonik(unsigned zeichen) {
    const auto& liste = befehle::menues();
    for (std::size_t i = 0; i < liste.size(); ++i) {
        if (liste[i].art != MenueArt::Menue) { continue; }
        const std::string text = trK(liste[i].str);
        const int l = qtMnemonik(liste[i].text, text);
        if (l >= 0 && static_cast<unsigned>(std::toupper(static_cast<unsigned char>(text[static_cast<std::size_t>(l)]))) == zeichen) {
            e().menueOeffnen = static_cast<int>(i);
            return true;
        }
    }
    return false;
}

void leistenSymbol(ImDrawList* dl, const char* name, ImVec2 a, float g, bool aktiv) { symbolZeichnen(dl, name, a, g, aktiv); }

}  // namespace bhed::gui::karteneditor
