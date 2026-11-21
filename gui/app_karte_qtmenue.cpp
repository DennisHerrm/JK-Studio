// app_karte_qtmenue.cpp - Karten-Editor: Menues wie QMenu in NetRadiant-Custom.
//
// NRC 20260114 zeichnet seine Menues mit Qt 5.15 (Stil Fusion, dazu
// themes/dark.qss). Hier dieselben Masse und Lagen in logischen Punkten
// (mal massstab() = Bildpunkte), die Farben aus dem Farbschema des
// Programms:
//   Zeile         fm.height() + 8 = 24              qcommonstyle.cpp:4960 (CT_MenuItem)
//   Trenner       1 + margin 3 oben, 3 unten = 7    dark.qss "QMenu::separator",
//                 Linie von 5 bis Breite - 7        qstylesheetstyle.cpp:5178 (size())
//   Abreisskante  10 (PM_MenuTearoffHeight), oben   qmenu.cpp:385, qcommonstyle.cpp:1487
//                 (g_Layout_enableDetachableMenus, mainframe.cpp:863: an)
//   Breite        updateActionRects (qmenu.cpp:358-470): je Eintrag
//                 QCommonStyle (qcommonstyle.cpp:4951-4977) und QFusionStyle
//                 (qfusionstyle.cpp:3198-3229) auf die Textbreite, das
//                 Groesste plus die breiteste Taste (tabWidth)
//   Eintrag       QFusionStyle CE_MenuItem (qfusionstyle.cpp:1548-1763):
//                 Haken/Punkt in (8, 5, 14, 14), Symbol 16 x 16 mittig in
//                 der Spalte (4, 0, 21, 24), Text ab 28, die Taste ab
//                 Breite - 15 - tabWidth, der Pfeil (Breite - 13, 7, 10, 10)
//   Mnemonik      unterstrichen (SH_UnderlineShortcut in Fusion immer an),
//                 Buchstabe waehlt (QMenu::keyPressEvent, qmenu.cpp:3460-3530)
// Untermenues gehen einen Punkt ueberlappend auf (PM_SubMenuOverlap -1), ihr erster
// Eintrag auf der Hoehe des oeffnenden (qmenu.cpp popup: -actionGeometry(first).top()).
//
// ImGui macht Auswahl, Hervorhebung, Tastatur und das Oeffnen; der eigene
// Text der ImGui-Eintraege bleibt unsichtbar (die Beschriftung bleibt fuer
// den Selbsttest), gezeichnet wird nach Qts Lagen.
//
// Stufe 7 Punkt 6b (Abweichung, eigene Einstellung): ohne "Menus like
// NetRadiant-Custom" (Editor::menueNrcStil, Vorgabe aus) zeichnen dieselben
// Aufrufe die Menues im Stil des Programms - wie das normale Menue in app.cpp
// drawMenu (ImGui-Menues mit der Schrift, den Abstaenden und Farben des
// Programms). Eintraege, Reihenfolge, Untermenues, Haken, Tastenkuerzel,
// Mnemoniken (die Taste, ohne Unterstrich), Abreisskante und Wirkung bleiben
// wie NRC; nur das Aussehen ist das des Programms.
//
// Portiert aus Qt 5.15 (qtbase: src/widgets/widgets/qmenu.cpp,
// src/widgets/styles/qfusionstyle.cpp, qcommonstyle.cpp, qstylesheetstyle.cpp),
// Copyright (C) The Qt Company Ltd., unter der GNU General Public License
// Version 2 oder spaeter (Wahl der qtbase-Lizenz), und NetRadiant-Custom
// 20260114 (themes/dark.qss, radiant/theme.cpp).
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
#include "fenster_dock.h"
#include "ui_menue.h"   // KLEIN2: ui::menue fuer den Stil des Programms
#include "platform.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

namespace bhed::gui::karteneditor {

namespace {

// Logische Punkte (Quellen oben)
constexpr int kZeileZusatz = 8;      // CT_MenuItem: fm.height() + 8
constexpr int kTrennerH = 7;         // dark.qss: height 1 + margin 3 + 3
constexpr int kTrennerOben = 3;
constexpr int kTrennerLinks = 5;
constexpr int kTrennerRechts = 7;
constexpr int kAbriss = 10;          // PM_MenuTearoffHeight
constexpr int kSymbol = 16;          // PM_SmallIconSize
constexpr int kSpalteX = 4;          // checkColHOffset = windowsItemHMargin 3 + windowsItemFrame 2 - 1
constexpr int kSpalteB = 21;         // checkcol = max(24 * 0.79, max(maxIconWidth, 21))
constexpr int kTextX = 28;           // xm = checkColHOffset + checkcol + windowsItemHMargin
constexpr int kRechterRand = 15;     // windowsRightBorder

struct Masse {
    float sk = 1.0F;
    float lh = 16.0F;       // Zeilenhoehe des Textes (Bildpunkte)
    float zeile = 24.0F;    // Hoehe eines Eintrags
    float abstand = 8.0F;   // ItemSpacing.y = zeile - lh
    float trenner = 7.0F;
    float abriss = 10.0F;
};

Masse masse() {
    Masse m;
    m.sk = massstab();
    m.lh = ImGui::GetTextLineHeight();
    m.zeile = std::round(static_cast<float>(mass::kSchrift + kZeileZusatz) * m.sk);
    m.abstand = std::max(0.0F, m.zeile - m.lh);
    m.trenner = std::round(static_cast<float>(kTrennerH) * m.sk);
    m.abriss = std::round(static_cast<float>(kAbriss) * m.sk);
    return m;
}

float px(const Masse& m, float logisch) { return std::round(logisch * m.sk); }

// Textbreite in logischen Punkten wie Qt 5 bei NRC (Stufe 3 Punkt 0): Qt misst
// mit High-DPI-Skalierung ueber DirectWrite in Entwurfsmassen mit
// Unterschneidung (qttext_win32.cpp), Segoe UI 9 pt = 12 Punkte. Der
// Eintragstext geht ueber fm.boundingRect (aufgerundet, qmenu.cpp:445), die
// Taste ueber fm.horizontalAdvance (gerundet, qmenu.cpp:436-442).
int qtBreite(const std::string& text, float sk) {
    static std::unordered_map<std::string, int> gemerkt;
    const auto it = gemerkt.find(text);
    if (it != gemerkt.end()) { return it->second; }
    int b = platform::qtTextBreite(text, L"Segoe UI", static_cast<float>(mass::kSchrift * 3 / 4), false);
    if (b < 0) { b = static_cast<int>(std::lround(ImGui::CalcTextSize(text.c_str()).x / sk)); }
    gemerkt.emplace(text, b);
    return b;
}
int qtVorschub(const std::string& text, float sk) {
    int b = platform::qtTextVorschub(text, L"Segoe UI", static_cast<float>(mass::kSchrift * 3 / 4), false);
    if (b < 0) { b = static_cast<int>(std::lround(ImGui::CalcTextSize(text.c_str()).x / sk)); }
    return b;
}

struct Roh {
    int text = 0;
    bool tab = false;     // mit Taste (opt.text enthaelt '\t')
    bool unter = false;   // QStyleOptionMenuItem::SubMenu
};
struct Taste {
    unsigned zeichen = 0;
    ImGuiID eintrag = 0;   // Kennung des ImGui-Eintrags (Hervorhebung)
    ImGuiID menue = 0;     // bei Untermenues: die Kennung des Popups
    bool aktiv = true;
};
struct Menue {
    ImGuiID id = 0;
    bool abriss = true;
    bool nrc = true;        // wie NRC gezeichnet (sonst Stil des Programms)
    std::vector<Roh> roh;
    int tab = 0;            // tabWidth
    bool symbole = false;   // maxIconWidth = 16 + 4
    bool pruefbar = false;  // hasCheckableItems
    int zeilen = 0;
    int trenner = 0;
    std::vector<Taste> tasten;
    // reste2 Punkt 1: die Spalten von updateActionRects (qmenu.cpp:478-489; Fusion hat keinen
    // Scroller, SH_Menu_Scrollable 0) - Bildpunkte ab der Oberkante des Fensters
    float basis = 0.0F;          // base_y (die Abreisskante)
    float y = 0.0F;              // Oberkante der naechsten Zeile
    float unten = 0.0F;          // tiefste Unterkante (sizeHint)
    float spaltenMax = 0.0F;     // column_max_y
    float spaltenB = 0.0F;       // max_column_width aus dem letzten Bild (0: noch unbekannt)
    bool mehrspaltig = false;    // im letzten Bild mehr als eine Spalte
    int spalte = 0;
    ImGuiWindow* zeilenFenster = nullptr;   // die laufende Zeile: Fenster und dessen WorkRect.Max.x
    float arbeitRechts = 0.0F;
};
struct Groesse {
    float b = 0.0F;
    float h = 0.0F;
    int tab = 0;
    float spalteB = 0.0F;   // max_column_width
};

std::vector<Menue> g_stapel;
std::map<ImGuiID, Groesse> g_groessen;   // aus dem letzten Bild (die Breite haengt an allen Eintraegen)
ImGuiID g_wahl = 0;                      // per Mnemonik ausgeloest (im naechsten Bild)
int g_wurzelStapel = 0;                  // OpenPopupStack am Ende des letzten Bildes (offene Menueebenen)
int g_wurzelBild = -1;
ImGuiID g_oeffnen = 0;                   // per Mnemonik geoeffnetes Untermenue (im naechsten Bild)
ImGuiID g_abrissKlick = 0;               // die Abreisskante dieses Menues wurde geklickt (QMenu::mouseReleaseEvent)

Menue* oben() { return g_stapel.empty() ? nullptr : &g_stapel.back(); }

// Menues wie NRCs QMenu (true) oder im Stil des Programms (false)
bool nrcStil() { return editor().menueNrcStil; }

// Programmstil: das Fenster eines Menues bekommt oben Platz fuer die
// Abreisskante (dieselbe Zeichnung wie bei NRC, abrissZeichnen).
void programmPolsterAn(const Masse& m, bool abriss) {
    const ImVec2 wp = ImGui::GetStyle().WindowPadding;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{wp.x, wp.y + (abriss ? m.abriss : 0.0F)});
}

// Programmstil: Leerzeichen so breit wie ein Symbol (die Symbolspalte von
// MenuItemEx: icon_w = CalcTextSize(icon).x), das Symbol zeichnet qtPunkt darueber.
const char* symbolPlatz() {
    static std::string platz;
    static float fuer = -1.0F;
    const float g = ImGui::GetFontSize();
    if (fuer != g) {
        fuer = g;
        platz = " ";
        while (ImGui::CalcTextSize(platz.c_str()).x < g && platz.size() < 64) { platz += ' '; }
    }
    return platz.c_str();
}

// Der sichtbare Teil einer ImGui-Beschriftung (bis "##").
std::string sichtbar(const char* id) {
    const char* ende = ImGui::FindRenderedTextEnd(id);
    return std::string(id, ende);
}

// qt_findMnemonic (qkeysequence.cpp): das Zeichen nach dem ersten '&', das
// nicht zu "&&" gehoert - als Lage im Text ohne '&'; -1 ohne.
int mnemonikLage(const char* mitUnd) {
    if (mitUnd == nullptr) { return -1; }
    int lage = 0;
    for (const char* c = mitUnd; *c != 0; ++c) {
        if (*c == '&' && c[1] != 0) {
            if (c[1] == '&') {
                ++c;
                ++lage;
                continue;
            }
            return lage;
        }
        ++lage;
    }
    return -1;
}

// Die Mnemonik gilt nur, wenn der Text NRCs Wortlaut ist (sonst uebersetzt).
int mnemonik(const char* nrc, const std::string& text) {
    if (nrc == nullptr || karte::ohneMnemonik(nrc) != text) { return -1; }
    const int l = mnemonikLage(nrc);
    return l >= 0 && l < static_cast<int>(text.size()) ? l : -1;
}

unsigned zeichenGross(char c) { return static_cast<unsigned>(std::toupper(static_cast<unsigned char>(c))); }

// Der Pfeil eines Untermenues: qt_fusion_draw_arrow (qfusionstyle.cpp:157) in
// (Breite - 13, 7, 10, 10): 8 x 14 auf 10 begrenzt, quer 4 x 8, mittig;
// WindowText mit Alpha 160 (PE_IndicatorArrowRight).
void pfeil(ImDrawList* dl, const ImRect& r, const Masse& m, bool aktiv) {
    const float x = r.Max.x - px(m, 13.0F) + px(m, 3.0F);
    const float y = r.Min.y + px(m, 7.0F) + px(m, 1.0F);
    ImVec4 f = ImGui::GetStyleColorVec4(aktiv ? ImGuiCol_Text : ImGuiCol_TextDisabled);
    f.w *= 160.0F / 255.0F;
    dl->AddTriangleFilled(ImVec2{x, y}, ImVec2{x, y + px(m, 8.0F)}, ImVec2{x + px(m, 4.0F), y + px(m, 4.0F)}, ImGui::GetColorU32(f));
}

// Ein Eintrag nach CE_MenuItem; r = Qts Rechteck des Eintrags (Bildpunkte).
void eintragZeichnen(ImDrawList* dl, const ImRect& r, const Masse& m, const std::string& text, int mn, const char* taste,
                     int tab, const QtPunkt* p, bool unter) {
    const bool aktiv = p != nullptr ? p->aktiv : true;
    const ImU32 schrift = ImGui::GetColorU32(aktiv ? ImGuiCol_Text : ImGuiCol_TextDisabled);
    const float y0 = r.Min.y;
    if (p != nullptr) {
        const bool symbol = (p->bild != nullptr && p->bild[0] != 0) || p->farbe != nullptr;
        if (symbol) {
            // Symbol 16 x 16 mittig in (4, 0, 21, 24): moveCenter -> (7, 4)
            const ImVec2 a{r.Min.x + px(m, 7.0F), y0 + px(m, 4.0F)};
            const float g = px(m, static_cast<float>(kSymbol));
            if (p->art != QtArt::Normal && p->haken) {
                // checkable und checked: PE_PanelButtonCommand eingedrueckt um die Spalte
                const ImVec2 s0{r.Min.x + px(m, static_cast<float>(kSpalteX)), y0};
                const ImVec2 s1{s0.x + px(m, static_cast<float>(kSpalteB)), r.Max.y};
                dl->AddRectFilled(s0, s1, ImGui::GetColorU32(ImGuiCol_ButtonActive), ImGui::GetStyle().FrameRounding);
                dl->AddRect(s0, s1, ImGui::GetColorU32(ImGuiCol_Border), ImGui::GetStyle().FrameRounding);
            }
            if (p->farbe != nullptr) {
                dl->AddRectFilled(a, ImVec2{a.x + g, a.y + g},
                                  ImGui::GetColorU32(ImVec4{p->farbe[0], p->farbe[1], p->farbe[2], 1.0F}));
            } else {
                const ImVec4 f = aktiv ? karteIconFarbe(p->bild) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
                (void)karteIcon(dl, p->bild, a, g, ImGui::GetColorU32(f));
            }
        } else if (p->art == QtArt::Pruefbar) {
            // PE_IndicatorCheckBox in (8, 5, 14, 14) - Kaestchen im Stil des Programms
            const ImVec2 a{r.Min.x + px(m, 8.0F), y0 + px(m, 5.0F)};
            const float g = px(m, 14.0F);
            const float rund = ImGui::GetStyle().FrameRounding;
            dl->AddRectFilled(a, ImVec2{a.x + g, a.y + g}, ImGui::GetColorU32(ImGuiCol_FrameBg), rund);
            dl->AddRect(a, ImVec2{a.x + g, a.y + g}, ImGui::GetColorU32(aktiv ? ImGuiCol_Border : ImGuiCol_TextDisabled), rund);
            if (p->haken) {
                ImGui::RenderCheckMark(dl, ImVec2{a.x + g * 0.15F, a.y + g * 0.15F},
                                       ImGui::GetColorU32(aktiv ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled), g * 0.7F);
            }
        } else if (p->art == QtArt::Exklusiv && p->haken) {
            // Radio: drawEllipse( (8, 5, 14, 14).adjusted(4, 4, -4, -4) ) -> Mitte (15, 12), Radius 3
            dl->AddCircleFilled(ImVec2{r.Min.x + px(m, 15.0F), y0 + px(m, 12.0F)}, px(m, 3.0F), schrift);
        }
    }
    // Text ab xm = 28, senkrecht mittig (AlignVCenter)
    const ImVec2 t{r.Min.x + px(m, static_cast<float>(kTextX)), std::floor(y0 + (r.GetHeight() - m.lh) * 0.5F)};
    dl->AddText(t, schrift, text.c_str());
    qtUnterstreichen(dl, t, text, mn, schrift);
    if (taste != nullptr && taste[0] != 0) {
        // vShortcutRect: ab textRect.topRight() = Breite - 15 - tabWidth, linksbuendig
        const float x = r.Max.x - px(m, static_cast<float>(kRechterRand + tab));
        dl->AddText(ImVec2{std::round(x), t.y}, schrift, taste);
    }
    if (unter) { pfeil(dl, r, m, aktiv); }
}

// Die Abreisskante (CE_MenuTearoff, qcommonstyle.cpp:1487-1499): Flaeche in
// der Knopffarbe (unter der Maus: QMenuPrivate::tearoffHighlighted, State_Selected
// in der Hervorhebungsfarbe), zwei gestrichelte Linien (dark, light) auf h/2 - 1
// und h/2 von x + 2 bis Breite - 4. Strich 4, Luecke 2 (Qt::DashLine) mit
// SquareCap: 5 an, 1 aus. Loslassen darueber reisst ab (QMenu::mouseReleaseEvent:
// d->toggleTearOff, hideUpToMenuBar).
void abrissZeichnen(const Masse& m, ImGuiID key) {
    ImGuiWindow* w = ImGui::GetCurrentWindow();
    ImDrawList* dl = w->DrawList;
    const ImVec2 a = w->Pos;
    const ImVec2 b{w->Pos.x + w->Size.x, w->Pos.y + m.abriss};
    const bool ueber = ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(a, b);
    dl->AddRectFilled(a, b, ImGui::GetColorU32(ueber ? ImGuiCol_HeaderHovered : ImGuiCol_Button));
    const float d = std::max(1.0F, std::round(m.sk));
    const float y = a.y + std::round((static_cast<float>(kAbriss) * 0.5F - 1.5F) * m.sk);
    const float x0 = a.x + std::round(1.5F * m.sk);
    const float x1 = b.x - std::round(3.5F * m.sk);
    const float an = px(m, 5.0F);
    const float aus = std::max(1.0F, px(m, 1.0F));
    const ImU32 dunkel = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 hell = ImGui::GetColorU32(ImGuiCol_Text);
    for (float x = x0; x < x1; x += an + aus) {
        const float xe = std::min(x + an, x1);
        dl->AddRectFilled(ImVec2{x, y}, ImVec2{xe, y + d}, dunkel);
        dl->AddRectFilled(ImVec2{x, y + d}, ImVec2{xe, y + 2.0F * d}, hell);
    }
    if (ueber && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) { g_abrissKlick = key; }
}

void groesseSetzen(ImGuiID key, const Masse& m, bool abriss) {
    const auto it = g_groessen.find(key);
    if (it == g_groessen.end()) { return; }
    const float rand = (abriss ? m.abriss : 0.0F) + m.abstand * 0.5F;
    ImGui::SetNextWindowSize(ImVec2{it->second.b, it->second.h});
    ImGui::SetNextWindowContentSize(ImVec2{0.0F, std::max(0.0F, it->second.h - 2.0F * rand)});
}

// QMenu::keyPressEvent Key_Escape: Escape schliesst das innerste Menue, das
// vor diesem Bild offen war (ImGui nimmt Escape teils selbst - schliesst ein
// Untermenue oder nur ClearActiveID); das Menue hat die Taste, kein Kuerzel.
void escapeAmAnfang() {
    ImGuiContext& g = *GImGui;
    if (!ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { return; }
    const int ebene = g.BeginPopupStack.Size - 1;   // die Wurzel im Stapel der offenen Popups
    const int vorher = g_wurzelBild == ImGui::GetFrameCount() - 1 ? std::max(g_wurzelStapel, ebene + 1) : ebene + 1;
    editor().tasteVerbrauchtBild = ImGui::GetFrameCount();
    if (vorher <= ebene + 1) {
        ImGui::CloseCurrentPopup();
    } else if (g.OpenPopupStack.Size > vorher - 1) {
        ImGui::ClosePopupToLevel(vorher - 1, true);
    }
}

// PRUEF4 (Entscheidung main 21.11., nach PRUEF2111 M2): im Stil von NRC wie Qt mit UseFullScreenForPopupMenu (Windows) - ein Menue
// darf den ganzen Bildschirm nutzen, auch ueber der Taskleiste. ImGui laesst ein Popup nur in der Arbeitsflaeche zu
// (GetPopupAllowedExtentRect: WorkPos/WorkSize des Bildschirms); fuer die Dauer von Begin gilt darum die Arbeitsflaeche jedes
// Bildschirms als der ganze Bildschirm - so liegt ein Menue wie bei Qt (QMenu::popup: passt es unter der Leiste nicht auf den
// Bildschirm, rueckt es hoch). Seit M2 brachen die Spalten schon bei der Arbeitsflaeche unter der Leiste um: das Build-Menue mit 91
// Eintraegen bekam auf 2560 x 1600 eine vierte Spalte rechts neben dem Bildschirm (ke_stufe8 rot).
class GanzerBildschirm {
public:
    explicit GanzerBildschirm(bool an) {
        if (!an) { return; }
        for (ImGuiPlatformMonitor& b : ImGui::GetPlatformIO().Monitors) {
            m_alt.emplace_back(b.WorkPos, b.WorkSize);
            b.WorkPos = b.MainPos;
            b.WorkSize = b.MainSize;
        }
    }
    ~GanzerBildschirm() {
        ImVector<ImGuiPlatformMonitor>& v = ImGui::GetPlatformIO().Monitors;
        for (int i = 0; i < v.Size && static_cast<std::size_t>(i) < m_alt.size(); ++i) {
            v[i].WorkPos = m_alt[static_cast<std::size_t>(i)].first;
            v[i].WorkSize = m_alt[static_cast<std::size_t>(i)].second;
        }
    }
    GanzerBildschirm(const GanzerBildschirm&) = delete;
    GanzerBildschirm& operator=(const GanzerBildschirm&) = delete;

private:
    std::vector<std::pair<ImVec2, ImVec2>> m_alt;
};

void menueBeginnen(ImGuiID key, bool abriss, const Masse& m) {
    if (g_stapel.empty()) { escapeAmAnfang(); }
    Menue neu;
    neu.id = key;
    neu.abriss = abriss;
    neu.nrc = nrcStil();
    // updateActionRects: base_y = tearoffHeight (Rand und Rahmen sind in Fusion 0); column_max_y die
    // ganze Hoehe des Bildschirms (Windows: UseFullScreenForPopupMenu - ein Menue liegt wie bei Qt auch
    // ueber der Taskleiste; GanzerBildschirm). Abweichung: abzueglich des Rands, den ImGui oben und
    // unten um Popups laesst (DisplaySafeAreaPadding) - sonst schnitte er die letzte Zeile an.
    // PRUEF4: wie vor PRUEF2111 M2 - die Begrenzung des Fensters (ui::hoeheBegrenzen(true)) nimmt dieselbe Hoehe.
    neu.basis = abriss ? m.abriss : 0.0F;
    neu.y = neu.basis;
    neu.unten = neu.basis;
    const ImGuiPlatformMonitor* bildschirm = ImGui::GetViewportPlatformMonitor(ImGui::GetWindowViewport());
    const float rand = ImGui::GetStyle().DisplaySafeAreaPadding.y * 2.0F;
    neu.spaltenMax = bildschirm != nullptr ? bildschirm->MainSize.y - rand : ImGui::GetPopupAllowedExtentRect(ImGui::GetCurrentWindow()).GetHeight();
    if (const auto it = g_groessen.find(key); it != g_groessen.end()) {
        neu.spaltenB = it->second.spalteB;
        neu.mehrspaltig = it->second.b > it->second.spalteB * 1.5F;
    }
    g_stapel.push_back(neu);
    // Waagerecht kein Abstand: die Zeile reicht genau von Rand zu Rand (Qt:
    // PM_MenuHMargin 0), senkrecht der Rest der Qt-Zeile ueber dem Text.
    if (neu.nrc) { ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{0.0F, m.abstand}); }
    if (abriss) { abrissZeichnen(m, key); }
}

// updateActionRects (qmenu.cpp:478-489): die naechste Zeile der Hoehe h. Passt sie nicht mehr in die
// Spalte (y + h > column_max_y), beginnt rechts daneben eine neue (x += max_column_width, y = base_y).
// Setzt den Cursor auf die Zeile, begrenzt die Arbeitsflaeche auf die Spalte (der Eintrag reicht bis
// WorkRect.Max.x) und liefert die Spalte waagerecht in Bildpunkten. Nur im Stil von NRC.
ImRect zeileAnfangen(float h, float abstand) {
    ImGuiWindow* w = ImGui::GetCurrentWindow();
    ImRect sp{ImVec2{w->Pos.x, 0.0F}, ImVec2{w->Pos.x + w->Size.x, 0.0F}};
    Menue* mn = oben();
    if (mn == nullptr || !mn->nrc) { return sp; }
    if (mn->spaltenMax > 0.0F && mn->y + h > mn->spaltenMax) {
        ++mn->spalte;
        mn->y = mn->basis;
    }
    mn->zeilenFenster = w;
    mn->arbeitRechts = w->WorkRect.Max.x;
    if (mn->spaltenB > 0.0F && (mn->mehrspaltig || mn->spalte > 0)) {   // eine Spalte: das ganze Fenster wie bisher
        sp.Min.x = w->Pos.x + mn->spaltenB * static_cast<float>(mn->spalte);
        sp.Max.x = sp.Min.x + mn->spaltenB;
        w->WorkRect.Max.x = sp.Max.x;
    }
    if (mn->spalte > 0) { ImGui::SetCursorScreenPos(ImVec2{sp.Min.x, w->Pos.y + mn->y + abstand * 0.5F}); }
    return sp;
}

void zeileBeenden(float h) {
    Menue* mn = oben();
    if (mn == nullptr || mn->zeilenFenster == nullptr) { return; }
    mn->zeilenFenster->WorkRect.Max.x = mn->arbeitRechts;
    mn->zeilenFenster = nullptr;
    mn->y += h;
    mn->unten = std::max(mn->unten, mn->y);
}

// QMenu::keyPressEvent (qmenu.cpp:3460-3530): ein Buchstabe ohne Strg waehlt
// den Eintrag mit dieser Mnemonik; gibt es mehrere, wandert die Hervorhebung
// zum naechsten; ein Untermenue geht auf. Sonst mit Alt die Menueleiste.
void tastenAuswerten(const Menue& mn) {
    ImGuiContext& g = *GImGui;
    if (g.OpenPopupStack.Size == 0 || g.OpenPopupStack.back().Window != g.CurrentWindow) { return; }
    const ImGuiIO& io = ImGui::GetIO();
    if (io.KeyCtrl || io.KeySuper) { return; }
    unsigned z = 0;
    for (int k = ImGuiKey_A; k <= ImGuiKey_Z; ++k) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(k), false)) { z = 'A' + static_cast<unsigned>(k - ImGuiKey_A); }
    }
    for (int k = ImGuiKey_0; k <= ImGuiKey_9; ++k) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(k), false)) { z = '0' + static_cast<unsigned>(k - ImGuiKey_0); }
    }
    if (z == 0) { return; }
    int treffer = 0;
    const Taste* erster = nullptr;
    const Taste* nachAktuell = nullptr;
    bool aktuell = false;
    for (const Taste& t : mn.tasten) {
        if (t.zeichen != z) { continue; }
        ++treffer;
        if (erster == nullptr) { erster = &t; }
        if (t.eintrag == g.NavId) {
            aktuell = true;
        } else if (nachAktuell == nullptr && aktuell) {
            nachAktuell = &t;
        }
    }
    if (treffer == 0) {
        if (io.KeyAlt) { (void)leistenMnemonik(z); }
        return;
    }
    const Taste* naechster = (treffer == 1 || !aktuell || nachAktuell == nullptr) ? erster : nachAktuell;
    ImGui::SetFocusID(naechster->eintrag, g.CurrentWindow);   // setCurrentAction
    g.NavCursorVisible = true;
    g.NavHighlightItemUnderNav = true;
    if (treffer == 1) {
        if (naechster->menue != 0) {
            g_oeffnen = naechster->menue;
        } else if (naechster->aktiv) {
            g_wahl = naechster->eintrag;   // activateAction( Trigger )
        }
    }
}

void menueAbschliessen() {
    if (g_stapel.empty()) { return; }
    const Menue mn = g_stapel.back();
    g_stapel.pop_back();
    if (mn.nrc) { ImGui::PopStyleVar(); }   // ItemSpacing
    const Masse m = masse();
    // updateActionRects: sizeFromContents(CT_MenuItem) je Eintrag
    const int maxpmw = mn.symbole ? kSymbol + 4 : 0;
    int breite = 0;
    for (const Roh& r : mn.roh) {
        int w = r.text;
        // QCommonStyle
        if (r.tab) { w += 12; }
        if (maxpmw > 0) { w += maxpmw + 6; }
        if (mn.pruefbar && maxpmw < 20) { w += 20 - maxpmw; }
        if (mn.pruefbar || maxpmw > 0) { w += 2; }
        w += 12;
        // QFusionStyle
        if (r.tab) {
            w += 20;   // tabSpacing
        } else if (r.unter) {
            w += 2 * 6;   // menuArrowHMargin
        }
        w += std::max(maxpmw, 12);   // checkcol (menuCheckMarkWidth)
        w += 15 + 10;                // menuRightBorder + 10
        w += 12;
        w = std::max(w, 120);
        breite = std::max(breite, w);
    }
    breite += mn.tab;   // max_column_width += tabWidth
    Groesse gr;
    gr.spalteB = px(m, static_cast<float>(breite));
    // sizeHint: die rechte und die untere Kante aller Zeilen
    gr.b = gr.spalteB * static_cast<float>(mn.spalte + 1);
    gr.h = mn.nrc ? mn.unten : (mn.abriss ? m.abriss : 0.0F) + static_cast<float>(mn.zeilen) * m.zeile + static_cast<float>(mn.trenner) * m.trenner;
    gr.tab = mn.tab;
    g_groessen[mn.id] = gr;
    tastenAuswerten(mn);
    if (g_stapel.empty()) {
        g_wurzelStapel = GImGui->OpenPopupStack.Size;
        g_wurzelBild = ImGui::GetFrameCount();
    }
}

int tabWidth() {
    const Menue* mn = oben();
    if (mn == nullptr) { return 0; }
    const auto it = g_groessen.find(mn->id);
    return it != g_groessen.end() ? it->second.tab : 0;
}

}  // namespace

void qtUnterstreichen(ImDrawList* dl, ImVec2 textPos, const std::string& text, int lage, unsigned int farbe) {
    if (lage < 0 || lage >= static_cast<int>(text.size())) { return; }
    const float sk = massstab();
    const float x0 = textPos.x + ImGui::CalcTextSize(text.c_str(), text.c_str() + lage).x;
    const float x1 = textPos.x + ImGui::CalcTextSize(text.c_str(), text.c_str() + lage + 1).x;
    // Unterstrich 1 unter der Grundlinie, 1 dick (am Foto: Zeilen 56-57 bei Grundlinie 54)
    const float d = std::max(1.0F, std::round(sk));
    const float y = std::round(textPos.y + ImGui::GetFontBaked()->Ascent) + d;
    dl->AddRectFilled(ImVec2{std::floor(x0), y}, ImVec2{std::floor(x1), y + d}, farbe);
}

int qtMnemonik(const char* nrc, const std::string& text) { return mnemonik(nrc, text); }

bool qtMenueAnfang(const char* id, bool aktiv, const char* nrc, bool abriss) {
    abriss = abriss && editor().menueAbreissbar;   // setTearOffEnabled( g_Layout_enableDetachableMenus )
    ImGuiWindow* fenster = ImGui::GetCurrentWindow();
    const bool leiste = fenster->DC.LayoutType == ImGuiLayoutType_Horizontal;
    const Masse m = masse();
    const ImGuiID key = fenster->GetID(id);
    if (!leiste && g_oeffnen == key) {
        ImGui::OpenPopup(id);
        g_oeffnen = 0;
    }
    if (!nrcStil()) {
        // Stil des Programms: ein ImGui-Menue wie in app.cpp drawMenu
        programmPolsterAn(m, abriss);
        if (leiste) { dock::eigenesFensterWennVerdeckt(); }
        const bool offen = ui::menue(id, aktiv);   // KLEIN2: wie die Menues des Programms - bleibt im Fenster (ui_menue.h); PRUEF2111: Hoehe begrenzt
        ImGui::PopStyleVar();
        if (!leiste) {
            if (Menue* eltern = oben()) {
                const std::string text = sichtbar(id);
                const int mn = mnemonik(nrc, text);
                ++eltern->zeilen;
                if (mn >= 0) { eltern->tasten.push_back({zeichenGross(text[static_cast<std::size_t>(mn)]), ImGui::GetItemID(), key, aktiv}); }
            }
        }
        if (offen) { menueBeginnen(key, abriss, m); }
        return offen;
    }
    groesseSetzen(key, m, abriss);
    // Die Ruecklage des Popups (BeginMenuEx: popup_pos.y = Text - WindowPadding.y)
    // ist damit die Oberkante des Eintrags minus Abreisskante.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0F, (abriss ? m.abriss : 0.0F) + m.abstand * 0.5F});
    // PM_SubMenuOverlap -1 (Fusion): subMenuPos = actionRect.right() - 1 + 1 - ein Punkt Ueberlappung
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2{px(m, 1.0F), ImGui::GetStyle().ItemInnerSpacing.y});
    ImRect spalte{ImVec2{fenster->Pos.x, 0.0F}, ImVec2{fenster->Pos.x + fenster->Size.x, 0.0F}};
    if (!leiste) {
        spalte = zeileAnfangen(m.zeile, m.abstand);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{0.0F, 0.0F, 0.0F, 0.0F});
    }
    ImDrawList* dl = fenster->DrawList;
    // Abschluss rc607: Qt oeffnet ein Untermenue neben der Spalte seines Eintrags (internalDelayedPopup:
    // actionRect.right() + subMenuOffset + 1; passt es dort nicht, links davon), ImGui neben dem ganzen
    // Elternfenster (FindBestWindowPosForPopup meidet Pos.x .. Pos.x + Size.x) - fuer BeginMenuEx steht das
    // Fenster waagerecht auf der Spalte.
    const bool spaltig = !leiste && (spalte.Min.x > fenster->Pos.x + 0.5F || spalte.Max.x < fenster->Pos.x + fenster->Size.x - 0.5F);
    const float fensterX = fenster->Pos.x;
    const float fensterB = fenster->Size.x;
    if (spaltig) {
        fenster->Pos.x = spalte.Min.x;
        fenster->Size.x = spalte.GetWidth();
    }
    if (leiste) { dock::eigenesFensterWennVerdeckt(); }
    // lint-menue: im Stil von NetRadiant wie Qt - ein QMenu darf bis zum Bildschirmrand (UseFullScreenForPopupMenu), nicht nur ins Fenster
    ui::hoeheBegrenzen(true);   // PRUEF4: der ganze Bildschirm wie die Spalten (menueBeginnen)
    bool offen = false;
    {
        const GanzerBildschirm schirm(true);   // PRUEF4: wie Qt (UseFullScreenForPopupMenu)
        offen = ImGui::BeginMenuEx(id, nullptr, aktiv);   // lint-menue: NRC/Qt (siehe Zeile davor)
    }
    if (spaltig) {
        fenster->Pos.x = fensterX;
        fenster->Size.x = fensterB;
    }
    if (!leiste) { ImGui::PopStyleColor(); }
    ImGui::PopStyleVar(2);
    if (!leiste) {
        Menue* eltern = oben();
        zeileBeenden(m.zeile);
        const std::string text = sichtbar(id);
        const int mn = mnemonik(nrc, text);
        const ImRect r{ImVec2{spalte.Min.x, ImGui::GetItemRectMin().y}, ImVec2{spalte.Max.x, ImGui::GetItemRectMax().y}};
        if (ImGui::IsItemVisible()) {
            QtPunkt p;
            p.aktiv = aktiv;
            eintragZeichnen(dl, r, m, text, mn, nullptr, 0, &p, true);
        }
        if (eltern != nullptr) {
            eltern->roh.push_back({qtBreite(text, m.sk), false, true});
            ++eltern->zeilen;
            if (mn >= 0) { eltern->tasten.push_back({zeichenGross(text[static_cast<std::size_t>(mn)]), ImGui::GetItemID(), key, aktiv}); }
        }
    }
    if (offen) { menueBeginnen(key, abriss, m); }
    return offen;
}

void qtMenueEnde() {
    menueAbschliessen();
    ImGui::EndMenu();
}

bool qtPopupAnfang(const char* id, bool abriss) {
    abriss = abriss && editor().menueAbreissbar;
    const Masse m = masse();
    const ImGuiID key = ImGui::GetCurrentWindow()->GetID(id);
    if (nrcStil()) {
        groesseSetzen(key, m, abriss);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0F, (abriss ? m.abriss : 0.0F) + m.abstand * 0.5F});
    } else {
        programmPolsterAn(m, abriss);
    }
    // PRUEF2111: begrenzt; PRUEF4: im Stil von NRC der ganze Bildschirm (wie die Spalten), sonst die Arbeitsflaeche
    const bool nrc = nrcStil();
    ui::hoeheBegrenzen(nrc);
    bool offen = false;
    {
        const GanzerBildschirm schirm(nrc);
        offen = ImGui::BeginPopup(id);   // lint-menue: NRC/Qt bzw. wie ui::popup (Hoehe oben begrenzt)
    }
    ImGui::PopStyleVar();
    if (offen) { menueBeginnen(key, abriss, m); }
    return offen;
}

void qtPopupEnde() {
    menueAbschliessen();
    ImGui::EndPopup();
}

// Wurde die Abreisskante des eben geoeffneten (obersten) Menues geklickt?
bool qtMenueAbgerissen() {
    const Menue* mn = oben();
    if (mn == nullptr || g_abrissKlick == 0 || mn->id != g_abrissKlick) { return false; }
    g_abrissKlick = 0;
    return true;
}

// QTornOffMenu: ein eigenes Fenster (Qt::Window | Qt::Tool) mit denselben
// Eintraegen, ohne Abreisskante; die Groesse wie das Menue (sizeHint).
bool qtAbrissFensterAnfang(const char* titel, const char* kennung, bool* offen, float x, float y, bool neu) {
    const Masse m = masse();
    const ImGuiID key = ImGui::GetID(kennung);
    if (neu) { ImGui::SetNextWindowPos(ImVec2{x, y}); }
    const auto it = g_groessen.find(key);
    const float titelH = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0F;
    const bool nrc = nrcStil();
    if (nrc && it != g_groessen.end()) { ImGui::SetNextWindowSize(ImVec2{it->second.b, it->second.h + titelH + m.abstand}); }
    if (nrc) { ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0F, m.abstand * 0.5F}); }
    const std::string id = std::string(titel) + "###" + kennung;
    // Programmstil: die Groesse aus dem Inhalt (wie ein ImGui-Menue)
    // PRUEF2111: hoechstens so hoch wie die Arbeitsflaeche, der Rest rollt (bis 21.11. ohne Rollen: was nicht passte, war unerreichbar,
    // und fenster_dock verkleinerte das Fenster in jedem Bild, das danach wieder wuchs). PRUEF4: im Stil von NRC der ganze Bildschirm
    ui::hoeheBegrenzen(nrc);
    const bool sichtbar = ui::fensterBegin(id.c_str(), offen, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                                               (nrc ? ImGuiWindowFlags_None : ImGuiWindowFlags_AlwaysAutoResize));
    if (nrc) { ImGui::PopStyleVar(); }
    if (!sichtbar) {
        ImGui::End();
        return false;
    }
    menueBeginnen(key, false, m);
    return true;
}

void qtAbrissFensterEnde() {
    menueAbschliessen();
    ImGui::End();
}

bool qtPunkt(const QtPunkt& p) {
    ImGuiWindow* w = ImGui::GetCurrentWindow();
    const Masse m = masse();
    const std::string text = sichtbar(p.id);
    const int mn = mnemonik(p.nrc, text);
    const bool nrc = nrcStil();
    const bool symbol = (p.bild != nullptr && p.bild[0] != 0) || p.farbe != nullptr;
    bool gewaehlt = false;
    ImRect spalte{ImVec2{w->Pos.x, 0.0F}, ImVec2{w->Pos.x + w->Size.x, 0.0F}};
    if (nrc) {
        spalte = zeileAnfangen(m.zeile, m.abstand);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{0.0F, 0.0F, 0.0F, 0.0F});
        gewaehlt = ImGui::MenuItemEx(p.id, nullptr, nullptr, false, p.aktiv);
        ImGui::PopStyleColor();
        zeileBeenden(m.zeile);
    } else {
        // Stil des Programms: MenuItem mit Taste und Haken (angehakt: Haken
        // rechts, wie im Programm), das Symbol in der Symbolspalte davor.
        const ImVec2 pos = w->DC.CursorPos;
        gewaehlt = ImGui::MenuItemEx(p.id, symbol ? symbolPlatz() : nullptr, p.taste, p.art != QtArt::Normal && p.haken, p.aktiv);
        if (symbol && ImGui::IsItemVisible()) {
            const float g = ImGui::GetFontSize();
            const ImVec2 a{std::floor(pos.x + static_cast<float>(w->DC.MenuColumns.OffsetIcon)), std::floor(pos.y + w->DC.CurrLineTextBaseOffset)};
            if (p.farbe != nullptr) {
                w->DrawList->AddRectFilled(a, ImVec2{a.x + g, a.y + g}, ImGui::GetColorU32(ImVec4{p.farbe[0], p.farbe[1], p.farbe[2], 1.0F}));
            } else {
                const ImVec4 f = p.aktiv ? karteIconFarbe(p.bild) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
                (void)karteIcon(w->DrawList, p.bild, a, g, ImGui::GetColorU32(f));
            }
        }
    }
    const ImGuiID eintrag = ImGui::GetItemID();
    if (g_wahl != 0 && eintrag == g_wahl) {
        g_wahl = 0;
        if (p.aktiv && !gewaehlt) {
            gewaehlt = true;
            ImGui::CloseCurrentPopup();
        }
    }
    const ImRect r{ImVec2{spalte.Min.x, ImGui::GetItemRectMin().y}, ImVec2{spalte.Max.x, ImGui::GetItemRectMax().y}};
    if (nrc && ImGui::IsItemVisible()) { eintragZeichnen(w->DrawList, r, m, text, mn, p.taste, tabWidth(), &p, false); }
    if (!p.tooltip.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::SetTooltip("%s", p.tooltip.c_str()); }
    if (Menue* menue = oben()) {
        const bool tab = p.taste != nullptr && p.taste[0] != 0;
        menue->roh.push_back({qtBreite(text, m.sk), tab, false});
        if (tab) { menue->tab = std::max(menue->tab, qtVorschub(p.taste, m.sk)); }
        if (symbol) { menue->symbole = true; }
        if (p.art != QtArt::Normal) { menue->pruefbar = true; }
        ++menue->zeilen;
        if (mn >= 0) { menue->tasten.push_back({zeichenGross(text[static_cast<std::size_t>(mn)]), eintrag, 0, p.aktiv}); }
    }
    return gewaehlt;
}

bool qtHaken(const char* id, bool* wert, float zeileH) {
    // QCheckBox (Fusion): Kaestchen 14 (PM_IndicatorWidth) senkrecht mittig,
    // der Text bei indicator.right() + 6 (PM_CheckBoxLabelSpacing).
    const float sk = massstab();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float g = std::round(14.0F * sk);
    ImGui::SetCursorScreenPos(ImVec2{p.x, p.y + std::floor((std::round(zeileH * sk) - g) * 0.5F)});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{0.0F, std::max(0.0F, (g - ImGui::GetTextLineHeight()) * 0.5F)});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2{std::round(5.0F * sk), ImGui::GetStyle().ItemInnerSpacing.y});
    const bool r = ImGui::Checkbox(id, wert);
    ImGui::PopStyleVar(2);
    return r;
}

void qtTrenner() {
    if (!nrcStil()) {   // Stil des Programms
        ImGui::Separator();
        if (Menue* mn = oben()) { ++mn->trenner; }
        return;
    }
    ImGuiWindow* w = ImGui::GetCurrentWindow();
    const Masse m = masse();
    const ImRect spalte = zeileAnfangen(m.trenner, m.abstand);
    // Qts Rechteck des Trenners beginnt am Ende des vorigen Eintrags.
    const float oben0 = w->DC.CursorPos.y - m.abstand * 0.5F;
    const float d = std::max(1.0F, std::round(m.sk));
    const float y = std::round(oben0 + px(m, static_cast<float>(kTrennerOben)));
    w->DrawList->AddRectFilled(ImVec2{spalte.Min.x + px(m, static_cast<float>(kTrennerLinks)), y},
                               ImVec2{spalte.Max.x - px(m, static_cast<float>(kTrennerRechts)), y + d},
                               ImGui::GetColorU32(ImGuiCol_Separator));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + m.trenner - m.abstand);
    ImGui::Dummy(ImVec2{0.0F, 0.0F});
    zeileBeenden(m.trenner);
    if (Menue* mn = oben()) { ++mn->trenner; }
}

}  // namespace bhed::gui::karteneditor
