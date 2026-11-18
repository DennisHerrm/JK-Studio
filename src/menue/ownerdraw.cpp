// ownerdraw.cpp - Menue-Editor M7 Punkt 14: UI_OwnerDraw je Nummer (Portiert aus OpenJK, Einzelheiten und
// Lizenz im Kopf von include/bhed/menue/ownerdraw.h).
//
//   Copyright (C) 1999 - 2005, Id Software, Inc.
//   Copyright (C) 2000 - 2013, Raven Software, Inc.
//   Copyright (C) 2001 - 2013, Activision, Inc.
//   Copyright (C) 2013 - 2015, OpenJK contributors
//
//   OpenJK is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License version 2 as published by the
//   Free Software Foundation. This program is distributed in the hope that it
//   will be useful, but WITHOUT ANY WARRANTY; without even the implied
//   warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
//   GNU General Public License for more details (LICENSE).
#include "bhed/menue/ownerdraw.h"

#include "bhed/menue/feeder.h"
#include "bhed/menue/pazaak.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>

namespace bhed::menue {

namespace {

constexpr int kNumForcePowers = 18;    // NUM_FORCE_POWERS
constexpr int kMaxForceRank = 7;       // MAX_FORCE_RANK
constexpr int kForceLevels = 4;        // NUM_FORCE_POWER_LEVELS
constexpr int FP_LEVITATION = 1, FP_SABER_OFFENSE = 15, FP_SABER_DEFENSE = 16, FP_SABERTHROW = 17;
constexpr int kPulseDivisor = 75;   // PULSE_DIVISOR

// bg_misc.c
constexpr const char* kForceMasteryLevels[kMaxForceRank + 1] = {"MASTERY0", "MASTERY1", "MASTERY2", "MASTERY3",
                                                                "MASTERY4", "MASTERY5", "MASTERY6", "MASTERY7"};
constexpr int kForceMasteryPoints[kMaxForceRank + 1] = {0, 5, 10, 20, 30, 50, 75, 100};
constexpr int kForcePowerCost[kNumForcePowers][kForceLevels] = {
    {0, 2, 4, 6}, {0, 0, 2, 6}, {0, 2, 4, 6}, {0, 1, 3, 6}, {0, 1, 3, 6}, {0, 4, 6, 8}, {0, 1, 3, 6}, {0, 2, 5, 8}, {0, 4, 6, 8},
    {0, 2, 5, 8}, {0, 1, 3, 6}, {0, 1, 3, 6}, {0, 1, 3, 6}, {0, 2, 4, 6}, {0, 2, 5, 8}, {0, 1, 5, 8}, {0, 1, 5, 8}, {0, 4, 6, 8}};
// ui_force.c uiForcePowerDarkLight (1 hell, 2 dunkel)
constexpr int kForceDarkLight[kNumForcePowers] = {1, 0, 0, 0, 0, 1, 2, 2, 2, 1, 1, 1, 2, 2, 0, 0, 0, 0};
// codemp/ui/ui_main.c skillLevels
constexpr const char* kSkillLevels[5] = {"SKILL1", "SKILL2", "SKILL3", "SKILL4", "SKILL5"};

// MD9OD: Movie Duels MP (md9 = Jacesolaris/MovieDuels-SJE-SP-MP-master 03e8c88, 17.11.2026).
// codemp/qcommon/q_shared.h:402-438: nach FP_SABERTHROW (17) die aus dem SP portierten Kraefte FP_STASIS (18),
// FP_DESTRUCTION, FP_GRASP, FP_REPULSE, FP_LIGHTNING_STRIKE, FP_FEAR, FP_DEADLYSIGHT, FP_BLAST, FP_INSANITY,
// FP_BLINDING, FP_DARK_STASIS, FP_PROJECTION (29); NUM_FORCE_POWERS = 30.
constexpr int kMdNumForcePowers = kMpKraefteMd;
constexpr int kMdFpStasis = 18;   // FP_STASIS
// codemp/game/bg_misc.c:195-229 bgForcePowerCost: Sprung 2/4/6 (OpenJK 0/2/6), Saebelwurf 2/6/8 (OpenJK 4/6/8), dazu die
// zwoelf portierten Kraefte
constexpr int kMdForcePowerCost[kMdNumForcePowers][kForceLevels] = {
    {0, 2, 4, 6}, {0, 2, 4, 6}, {0, 2, 4, 6}, {0, 1, 3, 6}, {0, 1, 3, 6}, {0, 4, 6, 8}, {0, 1, 3, 6}, {0, 2, 5, 8}, {0, 4, 6, 8}, {0, 2, 5, 8},
    {0, 1, 3, 6}, {0, 1, 3, 6}, {0, 1, 3, 6}, {0, 2, 4, 6}, {0, 2, 5, 8}, {0, 1, 5, 8}, {0, 1, 5, 8}, {0, 2, 6, 8},
    {0, 2, 4, 6},   // FP_STASIS
    {0, 2, 5, 8},   // FP_DESTRUCTION
    {0, 1, 3, 6},   // FP_GRASP
    {0, 1, 3, 6},   // FP_REPULSE
    {0, 2, 5, 8},   // FP_LIGHTNING_STRIKE
    {0, 2, 4, 6},   // FP_FEAR
    {0, 2, 5, 8},   // FP_DEADLYSIGHT
    {0, 1, 3, 6},   // FP_BLAST
    {0, 2, 5, 8},   // FP_INSANITY
    {0, 2, 4, 6},   // FP_BLINDING
    {0, 2, 5, 8},   // FP_DARK_STASIS
    {0, 2, 4, 6}};  // FP_PROJECTION
// codemp/ui/menudef.h:349-361: UI_FORCE_RANK_STASIS .. UI_FORCE_RANK_PROJECTION
constexpr int kMdRankStasis = 340, kMdRankProjection = 351;

// codemp/ui/menudef.h
enum MpOd {
    UI_HANDICAP = 200, UI_EFFECTS = 201, UI_CLANNAME = 203, UI_GAMETYPE = 205, UI_SKILL = 207, UI_BLUETEAM1 = 210, UI_BLUETEAM5 = 214,
    UI_REDTEAM1 = 215, UI_REDTEAM5 = 219, UI_BLUETEAM6 = 280, UI_BLUETEAM8 = 282, UI_REDTEAM6 = 283, UI_REDTEAM8 = 285, UI_NETSOURCE = 220, UI_NETFILTER = 222, UI_ALLMAPS_SELECTION = 236,
    UI_BOTNAME = 239, UI_BOTSKILL = 240, UI_REDBLUE = 241, UI_SELECTEDPLAYER = 243, UI_MAPCINEMATIC = 244,
    UI_NETGAMETYPE = 245, UI_SERVERREFRESHDATE = 247, UI_SERVERMOTD = 248, UI_GLINFO = 249, UI_KEYBINDSTATUS = 250,
    UI_JOINGAMETYPE = 253, UI_STARTMAPCINEMATIC = 255, UI_FORCE_SIDE = 257, UI_FORCE_RANK = 258, UI_FORCE_RANK_SABERTHROW = 276,
    UI_FORCE_MASTERY_SET = 286, UI_SKIN_COLOR = 287, UI_FORCE_POINTS = 288, UI_JEDI_NONJEDI = 289,
    UI_CHAT_MAIN = 291, UI_CHAT_TACTICAL = 297
};
// code/ui/menudef.h (Einzelspieler)
enum SpOd { SP_EFFECTS = 201, SP_ALLMAPS_SELECTION = 236, SP_GLINFO = 249, SP_KEYBINDSTATUS = 250 };

int zahl(const OdKontext& k, const std::string& cv) { return k.cvar ? std::atoi(k.cvar(cv).c_str()) : 0; }
std::string se(const OdKontext& k, const std::string& key) { return k.se ? k.se(key) : key; }

struct Zeichner {
    const OdAufruf& a;
    const OdKontext& k;
    OdErgebnis& r;

    // Text_Paint(x, y, scale, color, text, limit, style, font)
    void text(float x, float y, const Farbe& c, const std::string& t, int limit = 0, int stil = -1) {
        OdTeil p;
        p.art = OdTeil::Art::Text;
        p.x = x;
        p.y = y;
        p.inhalt = t;
        p.farbe = c;
        p.scale = a.scale;
        p.stil = stil < 0 ? a.stil : stil;
        p.maxPixel = limit;
        p.font = a.font;
        r.teile.push_back(std::move(p));
    }
    // UI_DrawHandlePic
    void bild(float x, float y, float w, float h, const std::string& shader, const Farbe& c = Farbe{1, 1, 1, 1}) {
        OdTeil p;
        p.art = OdTeil::Art::Bild;
        p.x = x;
        p.y = y;
        p.w = w;
        p.h = h;
        p.inhalt = shader;
        p.farbe = c;
        r.teile.push_back(std::move(p));
    }
};

// UI_DrawGLInfo (codemp: zwei Spalten ab y + 45, Zeilen 11; code/ui: eine Spalte, 16, und die
// Zeilenzahl bis rect->h vorher gezaehlt)
void glInfo(Zeichner& z, float x, float y, float w, float h) {
    const GlDaten g = (z.k.gl != nullptr && z.k.gl->echt) ? *z.k.gl : glBeispiel();
    z.r.beispiel = !g.echt;
    // Q_strncpyz(buff, extensions_string, 4096); MP kuerzt vorher auf 128 Erweiterungen
    std::string ext = g.extensions;
    if (z.k.dialekt == Dialekt::MP) {   // TruncateGLExtensionsString(..., 128)
        std::size_t p = 0;
        int n = 0;
        std::size_t q = 0;
        while ((q = ext.find(' ', p)) != std::string::npos && n < 128) {
            p = q + 1;
            ++n;
        }
        if (q != std::string::npos) { ext.resize(p - 1); }
    }
    if (ext.size() > 4095) { ext.resize(4095); }
    std::vector<std::string> namen;
    {
        std::size_t p = 0;
        while (p < ext.size()) {
            while (p < ext.size() && ext[p] == ' ') { ++p; }
            const std::size_t e = ext.find(' ', p);
            if (p < ext.size()) { namen.push_back(ext.substr(p, e == std::string::npos ? std::string::npos : e - p)); }
            p = e == std::string::npos ? ext.size() : e;
        }
    }
    const Farbe c = z.a.farbe;
    if (z.k.dialekt == Dialekt::MP) {
        const int lw = static_cast<int>(w);
        z.text(x + 2, y, c, "GL_VENDOR: " + g.vendor, lw);
        z.text(x + 2, y + 15, c, "GL_VERSION: " + g.version + ": " + g.renderer, lw);
        z.text(x + 2, y + 30, c,
               "GL_PIXELFORMAT: color(" + std::to_string(g.colorBits) + "-bits) Z(" + std::to_string(g.depthBits) + "-bits) stencil(" +
                   std::to_string(g.stencilBits) + "-bits)",
               lw);
        int yy = static_cast<int>(y) + 45;
        const int halb = static_cast<int>(w) / 2;   // rect->w / 2 (float -> int beim Aufruf)
        for (std::size_t i = 0; i < namen.size() && static_cast<float>(yy) < y + h; ++i) {
            if (i % 2 == 0) {
                z.text(x + 2, static_cast<float>(yy), c, namen[i], halb);
            } else {
                z.text(x + w / 2, static_cast<float>(yy), c, namen[i], halb);
                yy += 11;
            }
        }
        return;
    }
    const int lw = static_cast<int>(w);
    int yy = static_cast<int>(y);
    z.text(x, static_cast<float>(yy), c, "GL_VENDOR: " + g.vendor, lw);
    yy += 15;
    z.text(x, static_cast<float>(yy), c, "GL_VERSION: " + g.version + ": " + g.renderer, lw);
    yy += 15;
    z.text(x, static_cast<float>(yy), c, "GL_PIXELFORMAT:", lw);
    yy += 15;
    z.text(x, static_cast<float>(yy),
           c, "Color(" + std::to_string(g.colorBits) + "-bits) Z(" + std::to_string(g.depthBits) + "-bits) stencil(" +
                  std::to_string(g.stencilBits) + "-bits)",
           lw);
    yy += 15;
    // testy = y - 16; while (testy <= rect->y + rect->h && *eptr && numLines < MAX_LINES) ... numLines--
    int testy = yy - 16;
    int numLines = 0;
    for (std::size_t i = 0; i < namen.size() && static_cast<float>(testy) <= y + h && numLines < 64; ++i) {
        ++numLines;
        testy += 16;
    }
    --numLines;
    for (int i = 0; i < numLines; ++i) {
        z.text(x, static_cast<float>(yy), c, namen[static_cast<std::size_t>(i)], lw);
        yy += 16;
    }
}

// UI_GetGameTypeName (codemp/ui/ui_main.c)
// MD9OD: Movie Duels MP (md9 codemp/ui/ui_main.c:2496-2522) nennt GT_JEDIMASTER (2) und GT_SINGLE_PLAYER (5) aus
// MD_MENU_MP ("Saber Hunt", "SinglePlayer Missions"); OpenJK nimmt fuer beide MENUS_SAGA
std::string spieltypName(int gt, bool md = false) {
    if (md && gt == 2) { return "MD_MENU_MP_JEDIMASTER"; }
    if (md && gt == 5) { return "MD_MENU_MP_COOP"; }
    switch (gt) {
        case 0: return "MENUS_FREE_FOR_ALL";
        case 1: return "MENUS_HOLOCRON_FFA";
        case 3: return "MENUS_DUEL";
        case 4: return "MENUS_POWERDUEL";
        case 6: return "MENUS_TEAM_FFA";
        case 7: return "MENUS_SIEGE";
        case 8: return "MENUS_CAPTURE_THE_FLAG";
        case 9: return "MENUS_CAPTURE_THE_YSALIMARI";
        default: return "MENUS_SAGA";   // GT_JEDIMASTER, GT_SINGLE_PLAYER und sonst
    }
}

// GetCRDelineatedString: Zeile iIndex eines StringEd-Texts (NULL ausserhalb)
bool zeileAus(const std::string& liste, int index, std::string& out) {
    std::size_t p = 0;
    while (index-- > 0) {
        p = liste.find('\n', p);
        if (p == std::string::npos) { return false; }
        ++p;
    }
    out = liste.substr(p, std::min<std::size_t>(255, liste.size() - p));
    const std::size_t n = out.find('\n');
    if (n != std::string::npos) { out.resize(n); }
    return true;
}

// UI_DrawNetSource: "%s %s", MENUS_SOURCE und GetNetSourceString (auch UI_OwnerDrawWidth)
std::string netQuelleText(const OdKontext& k) {
    int src = zahl(k, "ui_netSource");
    if (src < 0 || src >= 7) { src = 0; }   // numNetSources = 7
    const int lan = src == 0 ? 0 : src <= 5 ? 1 : 2;   // UI_SourceForLAN
    std::string name;
    // MD9OD: Movie Duels MP liest die Liste aus MD_MP_INGAME (md9 codemp/ui/ui_main.c:1362 GetNetSourceString)
    if (!zeileAus(se(k, k.spiel == Spiel::MD ? "MD_MP_INGAME_NET_SOURCES" : "MP_INGAME_NET_SOURCES"), lan, name)) { name.clear(); }
    if (src >= 1 && src <= 5) { name += " " + std::to_string(src); }
    return se(k, "MENUS_SOURCE") + " " + name;
}

// UI_DrawNetFilter: "%s %s", MENUS_GAME und UI_FilterDescription (auch UI_OwnerDrawWidth)
// MD9OD: Movie Duels MP zeigt fest "MovieDuels" ("Only show MovieDuels as the filter option", md9 codemp/ui/ui_main.c
// :3386-3414 UI_DrawNetFilter, :3869-3875 UI_OwnerDrawWidth) - in einem Wort; die Breite rechnete vorher mit "Movie Duels"
std::string netFilterText(const OdKontext& k) {
    if (k.spiel == Spiel::MD) { return se(k, "MENUS_GAME") + " MovieDuels"; }
    const FeederDaten* fd = k.daten;
    const int v = zahl(k, "ui_serverFilterType");
    const int n = fd != nullptr ? static_cast<int>(fd->mods.size()) : 0;
    std::string d = se(k, "MENUS_ALL");
    if (d.size() > 14) { d.resize(14); }   // char sAll[15]
    if (v > 0 && v <= n) { d = fd->mods[static_cast<std::size_t>(v - 1)].second; }
    return se(k, "MENUS_GAME") + " " + d;
}

// UI_TrueJediEnabled mit leerem bzw. Beispiel-CS_SERVERINFO
bool trueJedi(const Spielbeispiel& b) { return b.jediVmerc; }

// MD9OD: Movie Duels MP UI_GetCurrentLevelshot (md9 codemp/ui/ui_main.c:3028-3068), das Bild einer Karte ohne levelshot:
// "menu/art/unknownmap%i" - die Engine zaehlt einmal, wie viele es ab 0 gibt (SCREENSHOT_TOTAL = Anzahl - 1), und geht
// alle 2500 ms eins weiter (SCREENSHOT_CHOICE++, hinter dem letzten wieder 0; der erste Aufruf zaehlt schon weiter, das
// erste gezeigte Bild ist also Nummer 1). Die Vorschau rechnet die Schritte aus ihrer Zeit.
std::string mdLevelshot(const OdKontext& k) {
    int total = 0;
    while (total < 1000 && k.bildDa && k.bildDa("menu/art/unknownmap" + std::to_string(total))) { ++total; }
    --total;
    int wahl = 1 + (k.zeitMs > 0 ? k.zeitMs / 2500 : 0);
    wahl = total > 0 ? wahl % (total + 1) : 0;   // "if (SCREENSHOT_CHOICE > SCREENSHOT_TOTAL) SCREENSHOT_CHOICE = 0"
    return "menu/art/unknownmap" + std::to_string(wahl);
}

void mp(Zeichner& z, OdErgebnis& r) {
    const OdAufruf& a = z.a;
    const OdKontext& k = z.k;
    const FeederDaten* fd = k.daten;
    const Spielbeispiel bsp = k.beispiel != nullptr ? *k.beispiel : Spielbeispiel{};
    const float x = a.x + a.textX;
    const float y = a.y + a.textY;
    const Farbe c = a.farbe;
    // uiInfo.gameTypes[i].gtEnum
    auto gtEnum = [&](const std::vector<std::pair<std::string, int>>& liste, const char* cv, bool joinGrenze) {
        int i = zahl(k, cv);
        const int n = static_cast<int>(liste.size());
        // UI_DrawJoinGameType: "> num"; Movie Duels MP ">= uiInfo.numJoinGameTypes" (md9 codemp/ui/ui_main.c:2587-2597)
        if (joinGrenze && k.spiel != Spiel::MD ? (i < 0 || i > n) : (i < 0 || i >= n)) { i = 0; }
        return (i >= 0 && i < n) ? liste[static_cast<std::size_t>(i)].second : 0;
    };
    // MD9OD: Movie Duels MP (md9 codemp/ui/ui_main.c) - eigene Kraftregeln und -kosten (ui_force.c, bg_misc.c), die Texte aus
    // MD_MP_INGAME statt MP_INGAME (UI_DrawForceMastery :2741, UI_DrawSkill :2709, UI_DrawBotSkill :3926,
    // UI_DrawServerRefreshDate :3976-4000)
    const bool md = k.spiel == Spiel::MD;
    const std::string ingame = md ? "MD_MP_INGAME_" : "MP_INGAME_";
    const MpKraft kraft = mpKraft(k.cvar ? k.cvar("forcepowers") : std::string(), zahl(k, "ui_freeSaber") != 0, bsp, k.spiel);
    const int id = a.id;
    const int findex = mpKraftIndex(id, k.spiel);
    r.bekannt = true;
    if (id == UI_SKIN_COLOR) {   // uiSkinColor = TEAM_FREE
        z.text(x, y, c, se(k, "MENUS_DEFAULT"));
    } else if (id == UI_FORCE_SIDE) {   // UI_DrawForceSide
        Farbe f = c;
        if (bsp.forceBasedTeams) {
            const int team = zahl(k, "ui_myteam");
            if (team == 1 || team == 2) { f = Farbe{0.2F, 0.2F, 0.2F, c.a}; }
        }
        const bool hell = kraft.seite == 1;
        // Movie Duels MP: UI_ForceMenusShowItem (ui_force.c:345-357) - "forcealloc", dann "ingame_playerforce" und
        // "ingame_charforce" (md9 codemp/ui/ui_main.c:2801-2836)
        static constexpr const char* kMenuesJa[] = {"forcealloc", "ingame_playerforce"};
        static constexpr const char* kMenuesMd[] = {"forcealloc", "ingame_playerforce", "ingame_charforce"};
        const char* const* menues = md ? kMenuesMd : kMenuesJa;
        const std::size_t menueZahl = md ? std::size(kMenuesMd) : std::size(kMenuesJa);
        for (std::size_t mi = 0; mi < menueZahl; ++mi) {
            const char* m = menues[mi];
            if (hell) {
                r.zeigen.push_back({m, "lightpowers", true});
                r.zeigen.push_back({m, "darkpowers", false});
                r.zeigen.push_back({m, "darkpowers_team", false});
                r.zeigen.push_back({m, "lightpowers_team", true});
            } else {
                r.zeigen.push_back({m, "lightpowers", false});
                r.zeigen.push_back({m, "lightpowers_team", false});
                r.zeigen.push_back({m, "darkpowers", true});
                r.zeigen.push_back({m, "darkpowers_team", true});
            }
        }
        z.text(x, y, f, se(k, hell ? "MENUS_FORCEDESC_LIGHT" : "MENUS_FORCEDESC_DARK"));
        r.beispiel = true;
    } else if (id == UI_JEDI_NONJEDI) {   // UI_DrawJediNonJedi: ohne g_jediVmerc nichts
        if (trueJedi(bsp)) { z.text(x, y, c, se(k, kraft.jediNonJedi == 0 ? "MENUS_NO" : "MENUS_YES")); }
        r.beispiel = true;
    } else if (id == UI_FORCE_POINTS) {   // UI_DrawGenericNum(uiForceAvailable): druckt val
        z.text(x, y, c, std::to_string(kraft.verfuegbar));
        r.beispiel = true;
    } else if (id == UI_FORCE_MASTERY_SET || id == UI_FORCE_RANK) {   // UI_DrawForceMastery
        // rc608: im Spiel steht beim Server g_maxForceRank (jk2mp: Jedi Knight), nicht der Rang des Spielers (Jedi Master)
        const std::string serverRang = id == UI_FORCE_MASTERY_SET && k.cvar ? k.cvar("g_maxForceRank") : std::string();
        const int i = std::clamp(serverRang.empty() ? kraft.rang : std::atoi(serverRang.c_str()), 0, kMaxForceRank);
        z.text(x, y, c, se(k, ingame + kForceMasteryLevels[i]));
        r.beispiel = id == UI_FORCE_RANK;
    } else if (findex >= 0) {   // UI_DrawForceStars
        // MD9OD: 259-276 und in Movie Duels MP 340-351 (md9 codemp/ui/ui_main.c:4194-4235: findex =
        // UI_FORCE_RANK_INDEX(ownerDraw), UI_DrawForceStars ui_force.c:184-224), Sternfarbe aus bgForcePowerCost der Fassung
        int val = kraft.raenge[static_cast<std::size_t>(findex)];
        if (val < 0 || val > kForceLevels - 1) { val = 0; }
        float xPos = x;
        for (int i = 1; i <= kForceLevels - 1; ++i) {
            int stern = md ? kMdForcePowerCost[findex][i] : kForcePowerCost[findex][i];
            // Movie Duels MP: UpdateForceUsed schreibt die erste Stufe von Saebelangriff und -abwehr in die Tabelle selbst
            // (ui_force.c:447-475: 0 mit ui_freeSaber, sonst 1)
            if (md && i == 1 && (findex == FP_SABER_OFFENSE || findex == FP_SABER_DEFENSE)) { stern = zahl(k, "ui_freeSaber") != 0 ? 0 : 1; }
            // uiForceStarShaders[0][*] = forcestar0, sonst forcecircle<n> / forcestar<n>
            const std::string bild = stern == 0 ? std::string("forcestar0") : (val >= i ? "forcestar" : "forcecircle") + std::to_string(stern);
            z.bild(xPos, y + 6, 16, 16, bild);
            xPos += 16 + 4;
        }
        r.beispiel = true;
    } else if (id == UI_GAMETYPE || id == UI_NETGAMETYPE) {
        const std::vector<std::pair<std::string, int>> leer;
        z.text(x, y, c, se(k, spieltypName(gtEnum(fd != nullptr ? fd->spieltypen : leer, id == UI_GAMETYPE ? "ui_gametype" : "ui_netGametype", false), md)));
    } else if (id == UI_JOINGAMETYPE) {
        const std::vector<std::pair<std::string, int>> leer;
        z.text(x, y, c, se(k, spieltypName(gtEnum(fd != nullptr ? fd->joinSpieltypen : leer, "ui_joinGametype", true), md)));
    } else if (id == UI_SKILL) {   // UI_DrawSkill: g_spSkill 1..5
        int i = zahl(k, "g_spSkill");
        if (i < 1 || i > 5) { i = 1; }
        z.text(x, y, c, se(k, ingame + "SKILL" + std::to_string(i)));
    } else if ((id >= 210 && id <= 219) || (id >= 280 && id <= 285)) {   // UI_DrawTeamMember
        const bool blau = (id >= 210 && id <= 214) || (id >= 280 && id <= 282);
        const int num = id <= 214 ? id - 209 : id <= 219 ? id - 214 : id <= 282 ? id - 274 : id - 277;
        int value = zahl(k, std::string(blau ? "ui_blueteam" : "ui_redteam") + std::to_string(num));
        const int maxcl = zahl(k, "sv_maxClients");
        const int numval = num * 2 - (blau ? 1 : 0);
        Farbe f = c;
        if (numval > maxcl) {
            // rc608 Teil 3b: JK2 MP im Spiel gemessen: rot 255 wird 51, also 0,2; JKA und Movie Duels 0,5 (UI_DrawTeamMember)
            const float dunkel = k.spiel == Spiel::JK2 ? 0.2F : 0.5F;
            f = Farbe{c.r * dunkel, c.g * dunkel, c.b * dunkel, c.a};
            value = -1;
        }
        const std::vector<std::pair<std::string, int>> leer;
        if (gtEnum(fd != nullptr ? fd->spieltypen : leer, "ui_netGametype", false) == 7 && value > 1) { value = 1; }   // GT_SIEGE
        std::string t;
        if (value <= 1) {
            t = se(k, value == -1 ? "MENUS_CLOSED" : "MENUS_HUMAN");
        } else {
            value -= 2;
            const int nb = fd != nullptr ? static_cast<int>(fd->bots.size()) : 0;
            if (value >= nb) { value = 1; }
            t = (value >= 0 && value < nb) ? fd->bots[static_cast<std::size_t>(value)] : std::string("Kyle");
        }
        z.text(x, y, f, t);
    } else if (id == UI_MAPCINEMATIC || id == UI_STARTMAPCINEMATIC) {   // UI_DrawMapCinematic -> UI_DrawMapPreview
        const std::size_t anzahl = fd != nullptr ? fd->kartenDatei.size() : 0;
        int map = zahl(k, id == UI_STARTMAPCINEMATIC ? "ui_currentNetMap" : "ui_currentMap");
        if (map < 0 || static_cast<std::size_t>(map) > anzahl) { map = 0; }
        std::string bild = static_cast<std::size_t>(map) < anzahl ? "levelshots/" + fd->kartenDatei[static_cast<std::size_t>(map)] : std::string();
        if (bild.empty() || !k.bildDa || !k.bildDa(bild)) { bild = md ? mdLevelshot(k) : std::string("menu/art/unknownmap_mp"); }
        z.bild(a.x + a.textX, a.y + a.textY, a.w, a.h, bild);
    } else if (id == UI_ALLMAPS_SELECTION) {   // UI_DrawAllMapsSelection(net = qtrue)
        const int map = zahl(k, "ui_currentNetMap");
        if (fd != nullptr && map >= 0 && static_cast<std::size_t>(map) < fd->karten.size()) {
            z.text(x, y, c, fd->karten[static_cast<std::size_t>(map)].first);
        }
    } else if (id == UI_NETSOURCE) {   // UI_DrawNetSource
        z.text(x, y, c, netQuelleText(k));
    } else if (id == UI_NETFILTER) {   // UI_DrawNetFilter / UI_FilterDescription
        z.text(x, y, c, netFilterText(k));
    } else if (id == UI_BOTNAME) {   // UI_DrawBotName: uiInfo.botIndex = 0
        z.text(x, y, c, fd != nullptr && !fd->bots.empty() ? fd->bots.front() : std::string());
    } else if (id == UI_BOTSKILL) {   // uiInfo.skillIndex = 0
        z.text(x, y, c, se(k, ingame + kSkillLevels[0]));
    } else if (id == UI_REDBLUE) {   // uiInfo.redBlue = 0
        if (md) {
            // Movie Duels MP UI_DrawRedBlue (md9 codemp/ui/ui_main.c:3931-3950): redBlue 0 = "Auto (faction)" (1 RED, 2 BLUE aus
            // MD_MP_INGAME); mit g_gametype GT_SINGLE_PLAYER (5) redBlue 2 = MD_MENU_MP_PLAYERTEAM, sonst MD_MENU_MP_ENEMYTEAM
            z.text(x, y, c, zahl(k, "g_gametype") == 5 ? se(k, "MD_MENU_MP_ENEMYTEAM") : std::string("Auto (faction)"));
        } else {
            z.text(x, y, c, se(k, "MP_INGAME_RED"));
        }
    } else if (id == UI_SELECTEDPLAYER) {
        z.text(x, y, c, k.cvar ? k.cvar("cg_selectedPlayerName") : std::string());
    } else if (id == UI_SERVERREFRESHDATE) {
        if (bsp.serverRefresh) {
            const Farbe tief{0.8F * c.r, 0.8F * c.g, 0.8F * c.b, 0.8F * c.a};
            // sin((float)(realTime / PULSE_DIVISOR)) ganzzahlig (ui_main.c:2857 OpenJK), Movie Duels in float (ui_main.c:3982)
            const float w = k.spiel == Spiel::MD ? static_cast<float>(k.zeitMs) / static_cast<float>(kPulseDivisor) : static_cast<float>(k.zeitMs / kPulseDivisor);
            const float t = 0.5F + 0.5F * std::sin(w);
            const Farbe f{c.r + t * (tief.r - c.r), c.g + t * (tief.g - c.g), c.b + t * (tief.b - c.b), c.a + t * (tief.a - c.a)};
            std::string s = se(k, ingame + "GETTINGINFOFORSERVERS");
            const std::size_t p = s.find("%d");
            if (p != std::string::npos) { s.replace(p, 2, std::to_string(bsp.serverAnzahl)); }
            z.text(x, y, f, s);
            r.beispiel = true;
        } else {
            std::string buff = k.cvar ? k.cvar("ui_lastServerRefresh_" + std::to_string(zahl(k, "ui_netSource"))) : std::string();
            if (buff.size() > 63) { buff.resize(63); }
            z.text(x, y, c, se(k, ingame + "SERVER_REFRESHTIME") + ": " + buff);
        }
    } else if (id == UI_SERVERMOTD) {   // motdLen 0: nichts; mit Beispieltext der erste Schritt (motdPaintX = x + 1)
        if (!bsp.motd.empty()) { z.text(a.x + 1, a.y + a.h - 3, c, bsp.motd, static_cast<int>(a.w - 3), 0); }
        r.beispiel = true;
    } else if (id == UI_GLINFO) {
        glInfo(z, x, y, a.w, a.h);
    } else if (id == UI_KEYBINDSTATUS) {
        // Display_KeyBindPending: ohne wartende Taste nichts
    } else if (id == UI_EFFECTS) {
        // JKA MP: "case UI_EFFECTS: break;". Jedi Outcast MP: das Saebelbild ueber das ganze Feld, color1 ist die Nummer
        // (im Spiel nachgesehen, rc608: 0 rot ... 5 lila; die Q3-Bilder fx_* laedt ui.qvm zwar, zeichnet sie aber nicht).
        if (k.spiel == Spiel::JK2) {
            static constexpr const char* kSaebel[6] = {"menu/art/saber_red", "menu/art/saber_orange", "menu/art/saber_yellow",
                                                       "menu/art/saber_green", "menu/art/saber_blue", "menu/art/saber_purple"};
            const int c1 = zahl(k, "color1");
            if (c1 >= 0 && c1 < 6) { z.bild(a.x, a.y, a.w, a.h, kSaebel[c1]); }
        }
    } else if (id >= UI_CHAT_MAIN && id <= UI_CHAT_TACTICAL) {
        // UI_OwnerDraw hat keinen Fall: nichts (nur UI_OwnerDrawHandleKey)
    } else {
        r.bekannt = false;
    }
}

void sp(Zeichner& z, OdErgebnis& r) {
    const OdAufruf& a = z.a;
    const OdKontext& k = z.k;
    const float x = a.x + a.textX;
    const float y = a.y + a.textY;
    r.bekannt = true;
    switch (a.id) {
        case SP_EFFECTS:   // UI_DrawEffects: beide Bilder mit Griff 0 = "<default>"
            z.bild(x, y - 14, 128, 8, "*default");
            z.bild(x + 8, y - 16, 16, 12, "*default");   // uiInfo.effectsColor = 0
            break;
        case SP_KEYBINDSTATUS:   // ohne wartende Taste nichts
            break;
        case SP_ALLMAPS_SELECTION: {
            // Spielstand-Vorschau: levelshots/<karte> des gewaehlten Spielstands; ohne Spielstand
            // uis.menuBackShader ("menu/art/unknownmap"), der Kartenname ist dann leer
            z.bild(a.x, a.y, a.w, a.h, "menu/art/unknownmap");
            break;
        }
        case SP_GLINFO: glInfo(z, x, y, a.w, a.h); break;
        case 257:   // Movie Duels UI_DUELMAPS_SELECTION: duelMaps[duelMapIndex = 1].duelMapImage, sonst menuBackShader
            if (k.spiel != Spiel::MD) {
                r.bekannt = false;
                break;
            }
            {
                const std::string b = mdDuellKarteBild(1);
                z.bild(a.x, a.y, a.w, a.h, !b.empty() && k.bildDa && k.bildDa(b) ? b : std::string("menu/art/unknownmap"));
            }
            break;
        case 203:   // UI_DATAPAD_MISSION .. UI_DATAPAD_FORCEPOWERS: cgame (Beispielwerte)
        case 204:
        case 205:
        case 206:
            r.bekannt = k.datapad && k.datapad(a.id, r.teile);
            r.beispiel = true;
            break;
        default: r.bekannt = false; break;
    }
}

}  // namespace

GlDaten glBeispiel() {
    GlDaten g;
    g.vendor = "(example) NVIDIA Corporation";
    g.renderer = "NVIDIA GeForce RTX/PCIe/SSE2";
    g.version = "4.6.0";
    g.extensions = "GL_ARB_multitexture GL_ARB_texture_compression GL_EXT_texture_compression_s3tc GL_EXT_texture_env_add "
                   "GL_EXT_texture_filter_anisotropic GL_ARB_vertex_buffer_object GL_EXT_compiled_vertex_array GL_ARB_texture_env_combine";
    return g;
}

namespace {

// MD9OD: Movie Duels MP - UI_UpdateForcePowers (md9 codemp/ui/ui_force.c:700-825) und UpdateForceUsed (:359-540).
// Gegen OpenJK: alle 30 Kraefte beginnen mit 0 (:93-114), der Sprung hat keine freie Stufe mehr (weder beim Lesen noch
// im validitycheck noch in UpdateForceUsed), eine Zeichenkette mit den 18 Kraeften von Jedi Academy gilt (i_f < FP_STASIS
// ist der Fehler, die portierten Kraefte sind dann 0), nach dem ersten Satz ist Schluss ("break"); im Modus Jedi gegen
// Soeldner zaehlt nur der Saebelangriff als Jedi-Merkmal; Kosten aus bgForcePowerCost von Movie Duels.
MpKraft mpKraftMd(const std::string& forcePowers, bool freeSaber, const Spielbeispiel& b) {
    MpKraft k;
    k.anzahl = kMdNumForcePowers;
    k.raenge.fill(0);   // uiForcePowersRank
    int seite = 0;      // uiForceSide = 0
    int rang = 6;       // uiForceRank = FORCE_MASTERY_JEDI_KNIGHT (:47), bis die Zeichenkette oder der validitycheck ihn setzt
    std::size_t i = 0;
    auto feld = [&](int& out) {   // bis zum '-' lesen: i_r >= 255 || !forcePowers[i] || forcePowers[i] != '-' ist der Fehler
        std::string buf;
        while (i < forcePowers.size() && forcePowers[i] != '-' && buf.size() < 255) { buf += forcePowers[i++]; }
        if (buf.size() >= 255 || i >= forcePowers.size() || forcePowers[i] != '-') { return false; }
        out = std::atoi(buf.c_str());
        ++i;
        return true;
    };
    if (!forcePowers.empty()) {   // while (forcePowers[i]) { ... break; }
        do {
            if (!feld(rang)) { seite = 0; break; }
            if (rang > b.maxRank) { rang = b.maxRank; }
            if (!feld(seite)) { seite = 0; break; }
            int f = 0;
            while (i < forcePowers.size() && f < kMdNumForcePowers) {
                const char ch[2] = {forcePowers[i], 0};
                int& v = k.raenge[static_cast<std::size_t>(f)];
                v = std::atoi(ch);
                if ((f == FP_SABER_OFFENSE || f == FP_SABER_DEFENSE) && v < 1 && freeSaber) { v = 1; }
                ++f;
                ++i;
            }
            if (f < kMdFpStasis) { seite = 0; break; }   // "info for all the powers wasn't there.."
            while (f < kMdNumForcePowers) { k.raenge[static_cast<std::size_t>(f++)] = 0; }   // "a JKA string (18 powers)"
        } while (false);
    }
    if (seite == 0) {   // validitycheck: "Everything else starts at 0, including FP_LEVITATION"
        seite = 1;
        rang = 1;
        for (int p = 0; p < kMdNumForcePowers; ++p) {
            k.raenge[static_cast<std::size_t>(p)] = ((p == FP_SABER_OFFENSE || p == FP_SABER_DEFENSE) && freeSaber) ? 1 : 0;
        }
    }
    k.seite = seite;
    // UpdateForceUsed: "Always use max rank for point calculations"
    rang = b.maxRank;
    k.rang = rang;
    int verfuegbar = kForceMasteryPoints[std::clamp(rang, 0, kMaxForceRank)];
    if (b.jediVmerc && k.jediNonJedi == -1) {   // UI_TrueJediEnabled: "Saber Offense is the ONLY Jedi indicator"
        k.jediNonJedi = 0;
        bool leeren = false;
        for (int p = 0; p < kMdNumForcePowers; ++p) {
            const int v = k.raenge[static_cast<std::size_t>(p)];
            if (p == FP_SABER_OFFENSE) {
                if (v > 1) { k.jediNonJedi = 1; break; }
                if (v > 0) { leeren = true; }
            } else if (v > 0) {
                k.jediNonJedi = 1;
                break;
            }
        }
        if (k.jediNonJedi == 1) {
            if (k.raenge[FP_SABER_OFFENSE] < 1) { k.raenge[FP_SABER_OFFENSE] = 1; }
        } else if (leeren) {
            k.raenge.fill(0);
        }
    }
    int kosten[kMdNumForcePowers][kForceLevels];
    std::copy(&kMdForcePowerCost[0][0], &kMdForcePowerCost[0][0] + kMdNumForcePowers * kForceLevels, &kosten[0][0]);
    kosten[FP_SABER_OFFENSE][1] = freeSaber ? 0 : 1;
    kosten[FP_SABER_DEFENSE][1] = freeSaber ? 0 : 1;
    if (freeSaber) {
        if (k.raenge[FP_SABER_OFFENSE] < 1) { k.raenge[FP_SABER_OFFENSE] = 1; }
        if (k.raenge[FP_SABER_DEFENSE] < 1) { k.raenge[FP_SABER_DEFENSE] = 1; }
    } else if (k.raenge[FP_SABER_OFFENSE] < 1) {
        k.raenge[FP_SABER_DEFENSE] = 0;
        k.raenge[FP_SABERTHROW] = 0;
    }
    for (int p = 0; p < kMdNumForcePowers; ++p) {   // COST ACCRUAL: frei sind nur Saebelangriff und -abwehr Stufe 1 mit ui_freeSaber
        int& v = k.raenge[static_cast<std::size_t>(p)];
        if (v < 0) { v = 0; }
        else if (v >= kForceLevels) { v = kForceLevels - 1; }
        for (int r = 1; r <= v; ++r) {
            if ((p == FP_SABER_OFFENSE || p == FP_SABER_DEFENSE) && r == 1 && freeSaber) { continue; }
            if (kosten[p][r] > verfuegbar) {
                v = r - 1;
                break;
            }
            verfuegbar -= kosten[p][r];
        }
    }
    k.verfuegbar = verfuegbar;
    return k;
}

}  // namespace

int mpKraftIndex(int ownerDraw, Spiel spiel) {
    if (ownerDraw > UI_FORCE_RANK && ownerDraw <= UI_FORCE_RANK_SABERTHROW) { return ownerDraw - UI_FORCE_RANK - 1; }
    if (spiel == Spiel::MD && ownerDraw >= kMdRankStasis && ownerDraw <= kMdRankProjection) { return kMdFpStasis + ownerDraw - kMdRankStasis; }
    return -1;
}

MpKraft mpKraft(const std::string& forcePowers, bool freeSaber, const Spielbeispiel& b, Spiel spiel) {
    if (spiel == Spiel::MD) { return mpKraftMd(forcePowers, freeSaber, b); }
    MpKraft k;
    // UI_UpdateForcePowers
    k.raenge = {0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0};   // uiForcePowersRank (Vorbelegung)
    int seite = 0;
    int rang = kMaxForceRank;
    std::size_t i = 0;
    bool ok = !forcePowers.empty();
    auto feld = [&](int& out) {
        std::string buf;
        while (i < forcePowers.size() && forcePowers[i] != '-' && buf.size() < 255) { buf += forcePowers[i++]; }
        if (buf.size() >= 255 || i >= forcePowers.size() || forcePowers[i] != '-') { return false; }
        out = std::atoi(buf.c_str());
        ++i;
        return true;
    };
    while (ok && i < forcePowers.size()) {
        if (!feld(rang)) { seite = 0; break; }
        if (rang > b.maxRank) { rang = b.maxRank; }
        if (!feld(seite)) { seite = 0; break; }
        int f = 0;
        while (i < forcePowers.size() && f < kNumForcePowers) {
            const char ch[2] = {forcePowers[i], 0};
            k.raenge[static_cast<std::size_t>(f)] = std::atoi(ch);
            if (f == FP_LEVITATION && k.raenge[static_cast<std::size_t>(f)] < 1) { k.raenge[static_cast<std::size_t>(f)] = 1; }
            if ((f == FP_SABER_OFFENSE || f == FP_SABER_DEFENSE) && k.raenge[static_cast<std::size_t>(f)] < 1 && freeSaber) {
                k.raenge[static_cast<std::size_t>(f)] = 1;
            }
            ++f;
            ++i;
        }
        if (f < kNumForcePowers) { seite = 0; break; }
        ++i;
    }
    if (seite == 0) {   // validitycheck
        seite = 1;
        rang = 1;
        for (int p = 0; p < kNumForcePowers; ++p) {
            k.raenge[static_cast<std::size_t>(p)] =
                (p == FP_LEVITATION || ((p == FP_SABER_OFFENSE || p == FP_SABER_DEFENSE) && freeSaber)) ? 1 : 0;
        }
    }
    k.seite = seite;
    // UpdateForceUsed
    rang = b.maxRank;
    k.rang = rang;
    int verfuegbar = kForceMasteryPoints[std::clamp(rang, 0, kMaxForceRank)];
    if (k.raenge[FP_LEVITATION] < 1) { k.raenge[FP_LEVITATION] = 1; }
    if (b.jediVmerc && k.jediNonJedi == -1) {   // UI_TrueJediEnabled
        k.jediNonJedi = 0;
        bool leeren = false;
        for (int p = 0; p < kNumForcePowers; ++p) {
            const int v = k.raenge[static_cast<std::size_t>(p)];
            if (p == FP_LEVITATION || p == FP_SABER_OFFENSE) {
                if (v > 1) { k.jediNonJedi = 1; break; }
                if (v > 0) { leeren = true; }
            } else if (v > 0) {
                k.jediNonJedi = 1;
                break;
            }
        }
        if (k.jediNonJedi == 1) {
            if (k.raenge[FP_SABER_OFFENSE] < 1) { k.raenge[FP_SABER_OFFENSE] = 1; }
        } else if (leeren) {
            k.raenge.fill(0);
        }
    }
    int kosten[kNumForcePowers][kForceLevels];
    std::copy(&kForcePowerCost[0][0], &kForcePowerCost[0][0] + kNumForcePowers * kForceLevels, &kosten[0][0]);
    kosten[FP_SABER_OFFENSE][1] = freeSaber ? 0 : 1;
    kosten[FP_SABER_DEFENSE][1] = freeSaber ? 0 : 1;
    if (freeSaber) {
        if (k.raenge[FP_SABER_OFFENSE] < 1) { k.raenge[FP_SABER_OFFENSE] = 1; }
        if (k.raenge[FP_SABER_DEFENSE] < 1) { k.raenge[FP_SABER_DEFENSE] = 1; }
    } else if (k.raenge[FP_SABER_OFFENSE] < 1) {
        k.raenge[FP_SABER_DEFENSE] = 0;
        k.raenge[FP_SABERTHROW] = 0;
    }
    for (int p = 0; p < kNumForcePowers; ++p) {
        int& v = k.raenge[static_cast<std::size_t>(p)];
        if (v < 0) { v = 0; }
        else if (v >= kForceLevels) { v = kForceLevels - 1; }
        for (int r = 1; r <= v; ++r) {
            const bool frei = (p == FP_LEVITATION && r == 1) || ((p == FP_SABER_OFFENSE || p == FP_SABER_DEFENSE) && r == 1 && freeSaber);
            if (frei) { continue; }
            if (kosten[p][r] > verfuegbar) {
                v = r - 1;
                break;
            }
            verfuegbar -= kosten[p][r];
        }
    }
    k.verfuegbar = verfuegbar;
    return k;
}

// rc610 F46 B6-3: UI_OwnerDrawWidth - der Text, dessen Breite Item_SetTextExtents bei ITEM_ALIGN_CENTER und RIGHT
// dazurechnet: Text_Width(s, scale, 0). MP: codemp/ui/ui_main.c:2578-2797 (OpenJK), md9 :3646-3908 (Movie Duels: Schluessel
// MD_MP_INGAME, UI_NETFILTER "MovieDuels", die Kraefte 340-351). uiInfo.teamCount und aliasCount bleiben 0 (nie gefuellt): Teamnamen ohne
// Text, Teammitglieder (Bot) mit aliasList[1].name = NULL ("%s" -> "(null)" im MSVC-printf). SP (code/ui/ui_main.cpp:
// 3946): nur UI_KEYBINDSTATUS mit wartender Taste (Display_KeyBindPending) - die Vorschau wartet nie.
int ownerDrawBreite(int id, float scale, const OdKontext& k) {
    if (k.dialekt != Dialekt::MP || !k.breite) { return 0; }
    const bool md = k.spiel == Spiel::MD;
    const std::string ingame = md ? "MD_MP_INGAME_" : "MP_INGAME_";
    std::string s;
    bool da = true;   // if (s): ein Text (auch ein leerer) oder keiner
    if (id == UI_HANDICAP) {   // handicap: Cvar_Get("handicap", "100") (codemp/client/cl_main.cpp:2848)
        static constexpr const char* kHandicap[20] = {"None", "95", "90", "85", "80", "75", "70", "65", "60", "55",
                                                      "50", "45", "40", "35", "30", "25", "20", "15", "10", "5"};
        const std::string w = k.cvar ? k.cvar("handicap") : std::string();
        const int h = static_cast<int>(std::clamp(static_cast<float>(std::atof(w.empty() ? "100" : w.c_str())), 5.0F, 100.0F));
        s = kHandicap[20 - h / 5];
    } else if (id == UI_SKIN_COLOR) {   // uiSkinColor = TEAM_FREE: default
        s = se(k, "MENUS_DEFAULT");
    } else if (id == UI_FORCE_SIDE || id == UI_JEDI_NONJEDI || id == UI_FORCE_RANK || mpKraftIndex(id, k.spiel) >= 0) {
        // MD9OD: Movie Duels MP zaehlt 340-351 dazu (md9 codemp/ui/ui_main.c:3725-3765: findex = UI_FORCE_RANK_INDEX(ownerDraw),
        // s = va("%i", uiForcePowersRank[findex])) und rechnet die Raenge nach seinen Regeln (mpKraftMd)
        const Spielbeispiel bsp = k.beispiel != nullptr ? *k.beispiel : Spielbeispiel{};
        const MpKraft kraft = mpKraft(k.cvar ? k.cvar("forcepowers") : std::string(), zahl(k, "ui_freeSaber") != 0, bsp, k.spiel);
        if (id == UI_FORCE_SIDE) {
            s = se(k, kraft.seite == 2 ? "MENUS_FORCEDESC_DARK" : "MENUS_FORCEDESC_LIGHT");   // i < 1 || i > 2: 1
        } else if (id == UI_JEDI_NONJEDI) {
            const int i = kraft.jediNonJedi < 0 || kraft.jediNonJedi > 1 ? 0 : kraft.jediNonJedi;
            s = se(k, i == 0 ? "MENUS_NO" : "MENUS_YES");   // FORCE_NONJEDI 0 (ui_force.h)
        } else if (id == UI_FORCE_RANK) {
            const int i = kraft.rang < 1 || kraft.rang > kMaxForceRank ? 1 : kraft.rang;
            s = se(k, ingame + kForceMasteryLevels[i]);
        } else {
            s = std::to_string(kraft.raenge[static_cast<std::size_t>(mpKraftIndex(id, k.spiel))]);   // va("%i", ...) ungekuerzt
        }
    } else if (id == UI_CLANNAME) {
        s = k.cvar ? k.cvar("ui_teamName") : std::string();
    } else if (id == UI_GAMETYPE) {   // uiInfo.gameTypes[ui_gametype.integer].gameType
        const int i = zahl(k, "ui_gametype");
        da = k.daten != nullptr && i >= 0 && static_cast<std::size_t>(i) < k.daten->spieltypen.size();
        if (da) { s = k.daten->spieltypen[static_cast<std::size_t>(i)].first; }
    } else if (id == UI_SKILL) {
        int i = zahl(k, "g_spSkill");
        if (i < 1 || i > 5) { i = 1; }
        s = se(k, ingame + kSkillLevels[i - 1]);
    } else if ((id >= UI_BLUETEAM1 && id <= UI_REDTEAM5) || (id >= UI_BLUETEAM6 && id <= UI_REDTEAM8)) {
        const bool blau = id <= UI_BLUETEAM5 || (id >= UI_BLUETEAM6 && id <= UI_BLUETEAM8);
        const int nutzen = blau ? (id <= UI_BLUETEAM5 ? id - UI_BLUETEAM1 + 1 : id - 274) : (id <= UI_REDTEAM5 ? id - UI_REDTEAM1 + 1 : id - 277);
        const int value = zahl(k, std::string(blau ? "ui_blueteam" : "ui_redteam") + std::to_string(nutzen));
        s = std::to_string(nutzen) + ". " + (value <= 1 ? "Human" : "(null)");
    } else if (id == UI_NETSOURCE) {
        s = netQuelleText(k);
    } else if (id == UI_NETFILTER) {
        s = netFilterText(k);   // Movie Duels MP: MENUS_GAME und "MovieDuels" (md9 codemp/ui/ui_main.c:3869-3875)
    } else if (id == UI_SERVERREFRESHDATE) {
        s = k.cvar ? k.cvar("ui_lastServerRefresh_" + std::to_string(zahl(k, "ui_netSource"))) : std::string();
    } else {
        da = false;   // UI_BLUETEAMNAME, UI_REDTEAMNAME (teamCount 0), UI_KEYBINDSTATUS ohne wartende Taste, alle anderen
    }
    return da ? k.breite(s, scale, 0, std::string()) : 0;
}

OdErgebnis ownerDraw(const OdAufruf& a, const OdKontext& k) {
    OdErgebnis r;
    if (k.spiel == Spiel::MD && a.id >= 2000 && a.id < 4000) {   // Movie Duels: erst UI_Pazaak_OwnerDraw (mit dem Laden, MD 9)
        PazaakKontext pk;
        pk.breite = [&k](const std::string& t, float sc) { return k.breite ? k.breite(t, sc, 0, "ergoec") : 0; };
        pk.zeitMs = k.zeitMs;
        if (k.pazaak != nullptr) { pk.zustand = *k.pazaak; }
        pk.mp = k.dialekt == Dialekt::MP;
        const int font = pk.mp ? 1 : 0;   // PZK_DefaultFont: MP MenuFontToHandle(1), SP qhMediumFont (Nummer 0)
        pk.breiteMenue = [&k, font](const std::string& t, float sc) { return k.breite ? k.breite(t, sc, font, "") : 0; };
        pk.bildDa = k.bildDa;
        pk.shopDatei = k.daten != nullptr && k.daten->mdShopDa ? &k.daten->mdShop : nullptr;
        r.bekannt = pazaakOwnerDraw(a.id, a.x, a.y, a.w, a.h, a.shader, pk, r.teile);
        r.beispiel = true;
        return r;
    }
    Zeichner z{a, k, r};
    if (k.dialekt == Dialekt::MP) {
        mp(z, r);
    } else {
        sp(z, r);
    }
    return r;
}

}  // namespace bhed::menue
