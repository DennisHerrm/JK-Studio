// menuemd9od.cpp - MD9OD: die Menue-Vorschau unter dem Regelwerk Movie Duels 9 wie das Spiel
// (Jacesolaris/MovieDuels-SJE-SP-MP-master 03e8c88 vom 17.11.2026, codemp/ui und code/ui; Sollwerte von Hand nach der Quelle):
//   A  UI_OwnerDraw / UI_OwnerDrawWidth von Movie Duels MP: die Kraefte 340-351 (UI_FORCE_RANK_STASIS .. _PROJECTION),
//      eigene Kraftregeln und -kosten (ui_force.c, bg_misc.c), Texte aus MD_MP_INGAME / MD_MENU_MP
//   B  item->disabled: Item_ApplyHacks (Movie Duels, 64 Bit), Script "disable" (MP), UI_ViewWeaponWheel (Movie Duels MP)
//   C  Listbox und Textscroll unter der Maus (Item_ListBox_MouseEnter/OverLB/HandleKey, Item_TextScroll_*), das Raster der
//      Figurenwahl von Movie Duels (FEEDER_MD_MODELS / FEEDER_MD_VARIANTS)
//   D  die Listen von Movie Duels MP: FEEDER_HOLOCRON_LIST, FEEDER_MD_FACTION, FEEDER_SINGLE/STAFF_SABER_HILTS
//   D2 die Figurenwahl des MP: charMDAll gefiltert wie MD_BG_FilterCharacters (spielbare Modelle ueber model.glm und .gla)
// Unter Jedi Academy (OpenJK) und Jedi Outcast bleibt alles wie vorher - je Punkt eine Gegenprobe.
#include "bhed/menue/feeder.h"
#include "bhed/menue/menue.h"
#include "bhed/menue/ownerdraw.h"
#include "bhed/menue/skript.h"
#include "bhed/menue/spieldaten.h"
#include "bhed/menue/vorschau.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

using namespace bhed::menue;

namespace {
int g_fehler = 0;
void pruefe(bool ok, const std::string& was) {
    if (!ok) {
        ++g_fehler;
        std::printf("FEHL  %s\n", was.c_str());
    }
}
bool nah(float a, float b) { return std::fabs(a - b) < 0.01F; }

// Dieselben Pruefungen laufen auch gegen den Stand vor MD9OD (dort rot): was es dort noch nicht gibt, wird hier erkannt
// statt vorausgesetzt - der Test laesst sich gegen beide Staende bauen.
template <class S>
MpKraft kraft(const std::string& s, bool frei, const Spielbeispiel& b, S sp) {
    if constexpr (requires { mpKraft(s, frei, b, sp); }) {
        return mpKraft(s, frei, b, sp);
    } else {
        return mpKraft(s, frei, b);
    }
}
template <class K>
int anzahl(const K& k) {
    if constexpr (requires { k.anzahl; }) {
        return k.anzahl;
    } else {
        return static_cast<int>(k.raenge.size());
    }
}
template <class K>
int rang(const K& k, std::size_t i) {
    return i < k.raenge.size() ? k.raenge[i] : -1;
}
template <class S>
int kraftIndex(int od, S sp) {
    if constexpr (requires { mpKraftIndex(od, sp); }) {
        return mpKraftIndex(od, sp);
    } else {
        return -2;
    }
}
template <class T>
bool gesperrt(const T& x) {
    if constexpr (requires { x.disabled; }) {
        return x.disabled;
    } else {
        return false;
    }
}
template <class T>
bool verborgen(const T& x) {
    if constexpr (requires { x.disabledHidden; }) {
        return x.disabledHidden;
    } else {
        return false;
    }
}
template <class T>
int listCursor(const T& z) {
    if constexpr (requires { z.listCursor; }) {
        return z.listCursor;
    } else {
        return -1;
    }
}
template <class T>
int cursorPos(const T& z) {
    if constexpr (requires { z.cursorPos; }) {
        return z.cursorPos;
    } else {
        return -1;
    }
}
// Item_ListBox_MaxScroll, Item_ListBox_ThumbPosition, endPos und drawPadding nach Item_ListBox_Paint
template <class I>
bool listenMasse(const I& it, int flags, int zeilen, int start, Dialekt dl, int endPos, float padding, int maxScroll, int daumen) {
    if constexpr (requires { listenMass(it, flags, zeilen, start, dl, Spiel::JA); }) {
        const auto lm = listenMass(it, flags, zeilen, 0, dl, Spiel::JA);
        return lm.endPos == endPos && nah(lm.drawPadding, padding) && (maxScroll < 0 || listenMaxScroll(it, flags, zeilen, Spiel::JA) == maxScroll) &&
               (daumen < 0 || listenDaumen(it, flags, zeilen, start, Spiel::JA) == daumen);
    } else {
        return false;
    }
}
template <class V>
bool mdMpSaebel(const std::string& parms, V& en, V& ee, V& sn, V& se) {
    if constexpr (requires { saberListenMdMp(parms, en, ee, sn, se); }) {
        saberListenMdMp(parms, en, ee, sn, se);
        return true;
    } else {
        return false;
    }
}
template <class F>
void setzeSaebelNamen(F& fd, const std::vector<std::string>& einhand, const std::vector<std::string>& stab) {
    if constexpr (requires { fd.saberEinhandNamen; }) {
        fd.saberEinhandNamen = einhand;
        fd.saberStabNamen = stab;
    }
}

struct Welt {
    std::map<std::string, std::string> cvars;
    std::map<std::string, std::string> texte;
    FeederDaten fd;
    OdKontext k;
    Welt(Dialekt d, Spiel s) {
        fd.gebaut = true;
        fd.dialekt = d;
        fd.spiel = s;
        k.dialekt = d;
        k.spiel = s;
        k.daten = &fd;
        k.cvar = [this](const std::string& n) {
            const auto it = cvars.find(n);
            return it == cvars.end() ? std::string() : it->second;
        };
        k.se = [this](const std::string& key) {
            const auto it = texte.find(key);
            return it == texte.end() ? "@" + key : it->second;
        };
        k.breite = [](const std::string& t, float, int, const std::string&) { return static_cast<int>(t.size()) * 10; };
    }
    OdErgebnis od(int id, float x = 100, float y = 50, float w = 200, float h = 100) const {
        OdAufruf a;
        a.id = id;
        a.x = x;
        a.y = y;
        a.w = w;
        a.h = h;
        return ownerDraw(a, k);
    }
    std::string text(int id) const {
        const OdErgebnis r = od(id);
        return r.teile.empty() ? std::string() : r.teile.front().inhalt;
    }
    // die drei Bilder von UI_DrawForceStars hintereinander
    std::string sterne(int id) const {
        std::string s;
        for (const OdTeil& t : od(id).teile) { s += (s.empty() ? "" : " ") + t.inhalt; }
        return s;
    }
};

// --- A: Kraefte von Movie Duels MP -----------------------------------------------------------------------
void teilA() {
    const Spielbeispiel b;
    // CL_Init: forcepowers "7-1-032330000000001333" (codemp/client/cl_main.cpp:2981) - 18 Kraefte wie Jedi Academy:
    // Sprung 3, Tempo 2, Schub 3, Zug 3, Sicht 1, Saebelangriff 3, Abwehr 3, Wurf 3.
    // Movie Duels: Sprung 2+4+6 (bg_misc.c:198), Tempo 2+4, Schub und Zug je 1+3+6, Sicht 2, Angriff und Abwehr je 1+5+8,
    // Wurf 2+6+8 = 84 von 100. OpenJK: Sprung 0+2+6, Wurf 4+6+8 = 82.
    const MpKraft md = kraft("7-1-032330000000001333", false, b, Spiel::MD);
    const MpKraft ja = kraft("7-1-032330000000001333", false, b, Spiel::JA);
    pruefe(anzahl(md) == 30 && md.seite == 1 && md.verfuegbar == 16 && rang(md, 1) == 3 && rang(md, 18) == 0 && rang(md, 29) == 0,
           "A Movie Duels MP: Vorgabe-Zeichenkette mit 18 Kraeften gilt, 16 Punkte frei (" + std::to_string(md.verfuegbar) + "), portierte Kraefte 0");
    pruefe(anzahl(ja) == 18 && ja.verfuegbar == 18, "A Gegenprobe Jedi Academy: dieselbe Zeichenkette laesst 18 Punkte (" + std::to_string(ja.verfuegbar) + ")");
    // 30 Stellen: Stasis 3 (2+4+6), Destruction 2 (2+5), Grasp 1 (1), Projection 1 (2) = 22
    const MpKraft m30 = kraft("7-2-000000000000000000321000000001", false, b, Spiel::MD);
    pruefe(m30.seite == 2 && rang(m30, 18) == 3 && rang(m30, 19) == 2 && rang(m30, 20) == 1 && rang(m30, 29) == 1 && m30.verfuegbar == 78,
           "A Movie Duels MP: 30 Stellen, FP_STASIS .. FP_PROJECTION gelesen, 22 Punkte verbraucht (" + std::to_string(m30.verfuegbar) + " frei)");
    // der Sprung hat in Movie Duels keine freie Stufe: 0 bleibt 0 (OpenJK hebt ihn auf 1)
    const MpKraft m0 = kraft("7-1-000000000000000000", false, b, Spiel::MD);
    const MpKraft j0 = kraft("7-1-000000000000000000", false, b, Spiel::JA);
    pruefe(rang(m0, 1) == 0 && m0.verfuegbar == 100 && rang(j0, 1) == 1, "A Movie Duels MP: Sprung 0 bleibt 0 (OpenJK: 1)");
    // 17 Stellen: "info for all the powers wasn't there" -> validitycheck: Seite 1, alles 0 (auch der Sprung)
    const MpKraft kurz = kraft("7-2-33333333333333333", false, b, Spiel::MD);
    pruefe(kurz.seite == 1 && rang(kurz, 0) == 0 && rang(kurz, 1) == 0 && kurz.verfuegbar == 100, "A Movie Duels MP: 17 Stellen ungueltig, alles 0");
    // leer mit ui_freeSaber: Saebelangriff und -abwehr 1, kostenlos
    const MpKraft frei = kraft("", true, b, Spiel::MD);
    pruefe(frei.seite == 1 && rang(frei, 15) == 1 && rang(frei, 16) == 1 && rang(frei, 1) == 0 && frei.verfuegbar == 100,
           "A Movie Duels MP: leer + ui_freeSaber - Saebel 1/1 frei, Sprung 0");
    // Jedi gegen Soeldner: in Movie Duels macht jede andere Kraft > 0 zum Jedi (nur der Saebelangriff ist das Merkmal), in
    // OpenJK zaehlt der Sprung mit dem Saebelangriff zusammen - Sprung 1 allein ist dort kein Jedi
    Spielbeispiel jv;
    jv.jediVmerc = true;
    const MpKraft mj = kraft("7-1-010000000000000000", false, jv, Spiel::MD);
    const MpKraft jj = kraft("7-1-010000000000000000", false, jv, Spiel::JA);
    pruefe(mj.jediNonJedi == 1 && rang(mj, 15) == 1 && jj.jediNonJedi == 0, "A Movie Duels MP: Sprung 1 allein ist ein Jedi (OpenJK: nicht)");
    pruefe(kraftIndex(340, Spiel::MD) == 18 && kraftIndex(351, Spiel::MD) == 29 && kraftIndex(259, Spiel::MD) == 0 &&
               kraftIndex(276, Spiel::JA) == 17 && kraftIndex(340, Spiel::JA) == -1 && kraftIndex(352, Spiel::MD) == -1 &&
               kraftIndex(339, Spiel::MD) == -1,
           "A UI_FORCE_RANK_INDEX: 340-351 = FP_STASIS .. FP_PROJECTION nur in Movie Duels");

    Welt w(Dialekt::MP, Spiel::MD);
    w.cvars["forcepowers"] = "7-2-000000000000000000321000000001";
    // UI_DrawForceStars: je Stufe 16x16 ab x, Abstand 20, y + 6; Stern bis zum Rang, sonst Kreis; die Zahl ist bgForcePowerCost
    const OdErgebnis st = w.od(340);
    pruefe(st.bekannt && st.beispiel && st.teile.size() == 3 && nah(st.teile[0].x, 100) && nah(st.teile[1].x, 120) && nah(st.teile[2].x, 140) &&
               nah(st.teile[0].y, 56) && nah(st.teile[0].w, 16) && nah(st.teile[0].h, 16),
           "A 340 UI_FORCE_RANK_STASIS: drei Bilder 16x16 bei x, x+20, x+40, y+6");
    pruefe(w.sterne(340) == "forcestar2 forcestar4 forcestar6", "A 340 Stasis Rang 3, Kosten 2/4/6 (" + w.sterne(340) + ")");
    pruefe(w.sterne(341) == "forcestar2 forcestar5 forcecircle8", "A 341 Destruction Rang 2, Kosten 2/5/8 (" + w.sterne(341) + ")");
    pruefe(w.sterne(342) == "forcestar1 forcecircle3 forcecircle6", "A 342 Grasp Rang 1, Kosten 1/3/6 (" + w.sterne(342) + ")");
    pruefe(w.sterne(343) == "forcecircle1 forcecircle3 forcecircle6", "A 343 Repulse Rang 0 (" + w.sterne(343) + ")");
    pruefe(w.sterne(344) == "forcecircle2 forcecircle5 forcecircle8", "A 344 Lightning Strike (" + w.sterne(344) + ")");
    pruefe(w.sterne(345) == "forcecircle2 forcecircle4 forcecircle6", "A 345 Fear (" + w.sterne(345) + ")");
    pruefe(w.sterne(346) == "forcecircle2 forcecircle5 forcecircle8", "A 346 Deadly Sight (" + w.sterne(346) + ")");
    pruefe(w.sterne(347) == "forcecircle1 forcecircle3 forcecircle6", "A 347 Blast (" + w.sterne(347) + ")");
    pruefe(w.sterne(348) == "forcecircle2 forcecircle5 forcecircle8", "A 348 Insanity (" + w.sterne(348) + ")");
    pruefe(w.sterne(349) == "forcecircle2 forcecircle4 forcecircle6", "A 349 Blinding (" + w.sterne(349) + ")");
    pruefe(w.sterne(350) == "forcecircle2 forcecircle5 forcecircle8", "A 350 Dark Stasis (" + w.sterne(350) + ")");
    pruefe(w.sterne(351) == "forcestar2 forcecircle4 forcecircle6", "A 351 Projection Rang 1, Kosten 2/4/6 (" + w.sterne(351) + ")");
    pruefe(!w.od(352).bekannt && !w.od(339).bekannt, "A 339 und 352 bleiben ohne Darstellung");
    // 259-276 mit den Kosten von Movie Duels: Sprung 2/4/6 ohne freie Stufe, Saebelwurf 2/6/8
    pruefe(w.sterne(260) == "forcecircle2 forcecircle4 forcecircle6", "A 260 Sprung in Movie Duels: Rang 0, Kosten 2/4/6 (" + w.sterne(260) + ")");
    pruefe(w.sterne(276) == "forcecircle2 forcecircle6 forcecircle8", "A 276 Saebelwurf in Movie Duels: Kosten 2/6/8 (" + w.sterne(276) + ")");
    pruefe(w.text(288) == "78", "A UI_FORCE_POINTS: 100 - 22 (" + w.text(288) + ")");
    pruefe(w.text(258) == "@MD_MP_INGAME_MASTERY7" && w.text(286) == "@MD_MP_INGAME_MASTERY7", "A UI_FORCE_RANK/MASTERY_SET aus MD_MP_INGAME (" + w.text(258) + ")");
    // ui_freeSaber: UpdateForceUsed schreibt die erste Stufe von Saebelangriff und -abwehr als 0 in die Kostentabelle -> forcestar0
    w.cvars["ui_freeSaber"] = "1";
    pruefe(w.sterne(274) == "forcestar0 forcecircle5 forcecircle8" && w.sterne(275) == "forcestar0 forcecircle5 forcecircle8",
           "A 274/275 mit ui_freeSaber: erste Stufe kostet 0 (" + w.sterne(274) + ")");
    w.cvars.erase("ui_freeSaber");
    // UI_OwnerDrawWidth: va("%i", uiForcePowersRank[findex]) -> Text_Width
    pruefe(ownerDrawBreite(340, 1.0F, w.k) == 10 && ownerDrawBreite(351, 1.0F, w.k) == 10 && ownerDrawBreite(352, 1.0F, w.k) == 0,
           "A UI_OwnerDrawWidth 340-351: Breite der Rangzahl (" + std::to_string(ownerDrawBreite(340, 1.0F, w.k)) + ")");
    pruefe(ownerDrawBreite(222, 1.0F, w.k) == 220, "A UI_OwnerDrawWidth UI_NETFILTER: \"MovieDuels\" in einem Wort (" + std::to_string(ownerDrawBreite(222, 1.0F, w.k)) + ")");
    // UI_DrawForceSide: UI_ForceMenusShowItem wirkt auf ingame_playerforce und ingame_charforce
    bool charforce = false, playerforce = false;
    for (const auto& z : w.od(257).zeigen) {
        charforce = charforce || (z.menue == "ingame_charforce" && z.item == "darkpowers" && z.zeigen);
        playerforce = playerforce || (z.menue == "ingame_playerforce" && z.item == "lightpowers" && !z.zeigen);
    }
    pruefe(charforce && playerforce, "A UI_FORCE_SIDE dunkel: zeigt darkpowers auch in ingame_charforce");

    // Gegenprobe Jedi Academy: 340-351 ohne Darstellung und ohne Breite, 259-276 mit den Kosten von OpenJK
    Welt j(Dialekt::MP, Spiel::JA);
    j.cvars["forcepowers"] = "7-2-000000000000000000";
    bool keine = true;
    for (int id = 340; id <= 351; ++id) { keine = keine && !j.od(id).bekannt && ownerDrawBreite(id, 1.0F, j.k) == 0; }
    pruefe(keine, "A Gegenprobe Jedi Academy: 340-351 unbekannt");
    pruefe(j.sterne(260) == "forcestar0 forcecircle2 forcecircle6" && j.sterne(276) == "forcecircle4 forcecircle6 forcecircle8" &&
               j.text(258) == "@MP_INGAME_MASTERY7",
           "A Gegenprobe Jedi Academy: Sprung 0/2/6 mit freier Stufe, Wurf 4/6/8, MP_INGAME");
    bool jaChar = false;
    for (const auto& z : j.od(257).zeigen) { jaChar = jaChar || z.menue == "ingame_charforce"; }
    pruefe(!jaChar, "A Gegenprobe Jedi Academy: UI_FORCE_SIDE ohne ingame_charforce");
    Welt o(Dialekt::MP, Spiel::JK2);
    pruefe(!o.od(340).bekannt, "A Gegenprobe Jedi Outcast: 340 unbekannt");
}

// --- A: die anderen ownerdraws von Movie Duels MP ----------------------------------------------------------
void teilATexte() {
    Welt w(Dialekt::MP, Spiel::MD);
    Welt j(Dialekt::MP, Spiel::JA);
    for (Welt* x : {&w, &j}) {
        x->fd.spieltypen = {{"Saber Hunt", 2}, {"Missions", 5}, {"Duel", 3}};
        x->fd.joinSpieltypen = {{"All", -1}, {"Duel", 3}};
        x->fd.bots = {"Alora"};
        x->texte["MP_INGAME_NET_SOURCES"] = "Local\nInternet\nFavorites";
        x->texte["MD_MP_INGAME_NET_SOURCES"] = "Lokal\nNetz\nFavoriten";
    }
    // UI_DrawSkill, UI_DrawBotSkill (MD_MP_INGAME), UI_DrawRedBlue (redBlue 0 = "Auto (faction)")
    pruefe(w.text(207) == "@MD_MP_INGAME_SKILL1" && w.text(240) == "@MD_MP_INGAME_SKILL1", "A UI_SKILL/UI_BOTSKILL aus MD_MP_INGAME (" + w.text(207) + ")");
    pruefe(w.text(241) == "Auto (faction)", "A UI_REDBLUE in Movie Duels: Auto (faction) (" + w.text(241) + ")");
    w.cvars["g_gametype"] = "5";
    pruefe(w.text(241) == "@MD_MENU_MP_ENEMYTEAM", "A UI_REDBLUE mit g_gametype GT_SINGLE_PLAYER: MD_MENU_MP_ENEMYTEAM (" + w.text(241) + ")");
    w.cvars.erase("g_gametype");
    pruefe(j.text(207) == "@MP_INGAME_SKILL1" && j.text(240) == "@MP_INGAME_SKILL1" && j.text(241) == "@MP_INGAME_RED", "A Gegenprobe Jedi Academy: SKILL1, RED aus MP_INGAME");
    // UI_GetGameTypeName: GT_JEDIMASTER und GT_SINGLE_PLAYER aus MD_MENU_MP
    pruefe(w.text(245) == "@MD_MENU_MP_JEDIMASTER", "A UI_NETGAMETYPE GT_JEDIMASTER: MD_MENU_MP_JEDIMASTER (" + w.text(245) + ")");
    w.cvars["ui_netGametype"] = "1";
    pruefe(w.text(245) == "@MD_MENU_MP_COOP", "A UI_NETGAMETYPE GT_SINGLE_PLAYER: MD_MENU_MP_COOP (" + w.text(245) + ")");
    w.cvars["ui_netGametype"] = "2";
    pruefe(w.text(245) == "@MENUS_DUEL", "A UI_NETGAMETYPE GT_DUEL: MENUS_DUEL");
    j.cvars["ui_netGametype"] = "1";
    pruefe(j.text(245) == "@MENUS_SAGA", "A Gegenprobe Jedi Academy: GT_SINGLE_PLAYER = MENUS_SAGA");
    // UI_DrawJoinGameType: Movie Duels "gt >= numJoinGameTypes" -> 0 (All = -1 -> MENUS_SAGA); OpenJK "> num" liest hinter das Ende (0 = FFA)
    w.cvars["ui_joinGametype"] = "2";
    j.cvars["ui_joinGametype"] = "2";
    pruefe(w.text(253) == "@MENUS_SAGA" && j.text(253) == "@MENUS_FREE_FOR_ALL", "A UI_JOINGAMETYPE am Ende der Liste: Movie Duels nimmt 0 (" + w.text(253) + ")");
    // UI_DrawNetSource (NET_SOURCES aus MD_MP_INGAME), UI_DrawNetFilter fest "MovieDuels"
    w.cvars["ui_netSource"] = "2";
    j.cvars["ui_netSource"] = "2";
    pruefe(w.text(220) == "@MENUS_SOURCE Netz 2" && j.text(220) == "@MENUS_SOURCE Internet 2", "A UI_NETSOURCE: NET_SOURCES aus MD_MP_INGAME (" + w.text(220) + ")");
    pruefe(w.text(222) == "@MENUS_GAME MovieDuels" && j.text(222) == "@MENUS_GAME @MENUS_ALL", "A UI_NETFILTER fest MovieDuels (" + w.text(222) + ")");
    pruefe(w.text(247) == "@MD_MP_INGAME_SERVER_REFRESHTIME: " && j.text(247) == "@MP_INGAME_SERVER_REFRESHTIME: ", "A UI_SERVERREFRESHDATE aus MD_MP_INGAME (" + w.text(247) + ")");
    Spielbeispiel sb;
    sb.serverRefresh = true;
    w.k.beispiel = &sb;
    pruefe(w.text(247) == "@MD_MP_INGAME_GETTINGINFOFORSERVERS", "A UI_SERVERREFRESHDATE beim Abfragen aus MD_MP_INGAME (" + w.text(247) + ")");
    w.k.beispiel = nullptr;
    // UI_DrawMapPreview ohne levelshot: UI_GetCurrentLevelshot - menu/art/unknownmap<n>, alle 2500 ms eins weiter, zuerst Nummer 1
    const auto vier = [](const std::string& b) { return b == "menu/art/unknownmap0" || b == "menu/art/unknownmap1" || b == "menu/art/unknownmap2" || b == "menu/art/unknownmap3"; };
    w.k.bildDa = vier;
    j.k.bildDa = vier;
    pruefe(w.text(255) == "menu/art/unknownmap1", "A UI_STARTMAPCINEMATIC ohne levelshot: unknownmap1 zuerst (" + w.text(255) + ")");
    w.k.zeitMs = 5200;
    pruefe(w.text(255) == "menu/art/unknownmap3", "A nach 5,2 s: unknownmap3 (" + w.text(255) + ")");
    w.k.zeitMs = 7600;
    pruefe(w.text(255) == "menu/art/unknownmap0", "A nach 7,6 s: hinter dem letzten wieder unknownmap0 (" + w.text(255) + ")");
    w.k.bildDa = [](const std::string&) { return false; };
    pruefe(w.text(255) == "menu/art/unknownmap0", "A ohne unknownmap-Bilder: unknownmap0 (" + w.text(255) + ")");
    pruefe(j.text(255) == "menu/art/unknownmap_mp", "A Gegenprobe Jedi Academy: menu/art/unknownmap_mp");
}

// Kuenstliche Schrift wie in menuef46.cpp: jedes Zeichen 10 breit, Bild 8x16, horizOffset 1, pointSize 20
std::string fontdat() {
    std::string d;
    auto put = [&](const void* p, std::size_t n) { d.append(static_cast<const char*>(p), n); };
    for (int i = 0; i < 256; ++i) {
        const short w = 8, h = 16, adv = 10, off = 1;
        const int base = 14;
        const float s = static_cast<float>(i) / 256.0F, t = 0, s2 = s + 1.0F / 256.0F, t2 = 0.5F;
        put(&w, 2); put(&h, 2); put(&adv, 2); put(&off, 2); put(&base, 4);
        put(&s, 4); put(&t, 4); put(&s2, 4); put(&t2, 4);
    }
    const short ps = 20, hh = 20, asc = 16, desc = 4, kor = 0;
    put(&ps, 2); put(&hh, 2); put(&asc, 2); put(&desc, 2); put(&kor, 2);
    d.append(2, '\0');
    return d;
}
const Schrift& probeSchrift() {
    static Schrift f;
    if (!f.ok) { (void)ladeFontdat("probe", fontdat(), f); }
    return f;
}
Umgebung probeUmgebung(Dialekt dl) {
    Umgebung u;
    u.dialekt = dl;
    u.schrift = [](int) -> const Schrift* { return &probeSchrift(); };
    return u;
}
// Das erste Zeichen (Bild der Schrift) eines Items
const Prim* erstesZeichen(const std::vector<Prim>& p, int item) {
    for (const Prim& x : p) {
        if (x.item == item && x.art == PrimArt::Bild && x.shader == "fonts/probe") { return &x; }
    }
    return nullptr;
}
bool gemalt(const std::vector<Prim>& p, int item) {
    for (const Prim& x : p) {
        if (x.item == item) { return true; }
    }
    return false;
}
// SP liest Typen beim Namen, MP (ohne menudef.h) als Zahl
Datei lesen(std::string t, Dialekt dl, Spiel sp) {
    if (dl == Dialekt::MP) {
        const std::vector<std::pair<std::string, std::string>> zahlen = {{"ITEM_TYPE_TEXTSCROLL", "14"}, {"ITEM_TYPE_TEXT", "0"},     {"ITEM_TYPE_BUTTON", "1"},
                                                                         {"ITEM_TYPE_EDITFIELD", "4"},   {"ITEM_TYPE_LISTBOX", "6"}, {"ITEM_TYPE_MULTI", "12"}};
        for (const auto& [n, z] : zahlen) {
            for (std::size_t p = t.find(n); p != std::string::npos; p = t.find(n, p)) { t.replace(p, n.size(), z); }
        }
    }
    LeseOptionen o;
    o.dialekt = dl;
    o.spiel = sp;
    return lies(dl == Dialekt::MP ? "ui/jamp/md9od.menu" : "ui/md9od.menu", t, o);
}
bool farbeIst(const Farbe& c, float r, float g, float b, float a) { return nah(c.r, r) && nah(c.g, g) && nah(c.b, b) && nah(c.a, a); }
const char* name(Dialekt dl, Spiel sp) {
    if (sp == Spiel::MD) { return dl == Dialekt::MP ? "Movie Duels MP: " : "Movie Duels SP: "; }
    if (sp == Spiel::JK2) { return dl == Dialekt::MP ? "Jedi Outcast MP: " : "Jedi Outcast SP: "; }
    return dl == Dialekt::MP ? "Jedi Academy MP: " : "Jedi Academy SP: ";
}

// --- B: item->disabled --------------------------------------------------------------------------------------
// Item_ApplyHacks (md9 code/ui/ui_shared.cpp:1031-1100, codemp/ui/ui_shared.c:9781-9860): nur Movie Duels (64 Bit)
void teilBHacks() {
    const std::string t =
        "{ menuDef { name m rect 0 0 640 480 visible 1 disablecolor 0.1 0.2 0.3 1\n"
        "  itemDef { name eax type ITEM_TYPE_MULTI rect 10 10 300 20 text \"EAX\" cvar \"s_UseOpenAL\" cvarFloatList { \"Off\" 0 \"On\" 1 } forecolor 1 1 1 1 visible 1 }\n"
        "  itemDef { name eax_icon type ITEM_TYPE_TEXT rect 10 40 100 20 text \"Icon\" cvarTest \"s_UseOpenAL\" hideCvar { \"0\" } forecolor 1 1 1 1 visible 1 }\n"
        "  itemDef { name sound_quality type ITEM_TYPE_MULTI rect 10 70 300 20 text \"Q\" cvar \"s_khz\" cvarFloatList { \"Low\" 11 \"High\" 22 } visible 1 }\n"
        "  itemDef { name voice type ITEM_TYPE_MULTI rect 10 100 300 20 text \"V\" cvar \"g_subtitles\" cvarFloatList { \"None\" 0 \"Cine\" 2 } visible 1 }\n"
        "  itemDef { name fav type ITEM_TYPE_EDITFIELD rect 10 130 300 20 text \"F\" cvar \"ui_favoriteAddress\" maxChars 20 visible 1 }\n"
        "  itemDef { name spieler type ITEM_TYPE_EDITFIELD rect 10 160 300 20 text \"S\" cvar \"ui_Name\" maxChars 16 maxPaintChars 30 visible 1 }\n"
        "  itemDef { name normal type ITEM_TYPE_BUTTON rect 10 190 100 20 text \"N\" forecolor 1 1 1 1 visible 1 }\n"
        "} }\n";
    for (const Spiel sp : {Spiel::MD, Spiel::JA, Spiel::JK2}) {
        for (const Dialekt dl : {Dialekt::SP, Dialekt::MP}) {
            const std::string w = name(dl, sp);
            const Datei d = lesen(t, dl, sp);
            if (d.menus.size() != 1 || d.menus[0].items.size() != 7) {
                pruefe(false, w + "B Probemenue gelesen");
                continue;
            }
            const Menu& m = d.menus[0];
            const bool md = sp == Spiel::MD;
            const bool mp = dl == Dialekt::MP;
            pruefe(gesperrt(m.items[0]) == md && !verborgen(m.items[0]), w + "B Item_ApplyHacks: die Mehrfachwahl von s_UseOpenAL ist " + (md ? "gesperrt" : "frei"));
            pruefe(gesperrt(m.items[1]) == md && verborgen(m.items[1]) == md, w + "B Item_ApplyHacks: eax_icon " + (md ? "gesperrt und verborgen" : "frei"));
            pruefe(md ? farbeIst(m.disableColor, 0.5F, 0.5F, 0.5F, 1) : farbeIst(m.disableColor, 0.1F, 0.2F, 0.3F, 1),
                   w + "B disableColor " + (md ? "grau 0,5 (parent->disableColor aus dem Hack)" : "wie im Menue"));
            pruefe(m.items[2].cvarList.size() == (md ? 3U : 2U) && (!md || (m.items[2].cvarList[2] == "@MENUS_VERY_HIGH" && nah(m.items[2].cvarValue[2], 44))),
                   w + "B sound_quality " + (md ? "mit @MENUS_VERY_HIGH = 44" : "unveraendert"));
            pruefe(m.items[3].cvarList.size() == (md && !mp ? 3U : 2U) &&
                       (!(md && !mp) || (m.items[3].cvarList[2] == "@MENUS_ALL_VOICEOVERS" && nah(m.items[3].cvarValue[2], 1))),
                   w + "B voice/g_subtitles " + (md && !mp ? "mit @MENUS_ALL_VOICEOVERS = 1" : "unveraendert"));
            pruefe(m.items[4].maxChars == (md && mp ? 48 : 20), w + "B ui_favoriteAddress maxChars " + std::to_string(m.items[4].maxChars));
            pruefe(m.items[5].maxChars == (md && mp ? 64 : 16) && m.items[5].maxPaintChars == (md && mp ? 16 : 30),
                   w + "B ui_Name maxChars " + std::to_string(m.items[5].maxChars) + ", maxPaintChars " + std::to_string(m.items[5].maxPaintChars));
            // gemalt: die gesperrte Mehrfachwahl in disableColor, eax_icon gar nicht; der Knopf daneben wie immer
            Umgebung u = probeUmgebung(dl);
            if (sp == Spiel::JK2) { u.jk2 = dl == Dialekt::MP ? Jk2Schrift::Mp : Jk2Schrift::Sp; }
            std::vector<Prim> p;
            zeichneMenu(d, 0, u, p);
            const Prim* eax = erstesZeichen(p, 0);
            const Prim* knopf = erstesZeichen(p, 6);
            pruefe(eax != nullptr && (md ? farbeIst(eax->farbe, 0.5F, 0.5F, 0.5F, 1) : farbeIst(eax->farbe, 1, 1, 1, 1)),
                   w + "B gemalt: EAX " + (md ? "in disableColor" : "in forecolor"));
            pruefe(gemalt(p, 1) == !md, w + "B gemalt: eax_icon " + (md ? "nicht (disabledHidden)" : "ja"));
            pruefe(knopf != nullptr && farbeIst(knopf->farbe, 1, 1, 1, 1), w + "B gemalt: der freie Knopf in forecolor");
        }
    }
    // ein "disablecolor" nach dem Element ueberschreibt die Farbe des Hacks wieder (Reihenfolge des Lesens)
    const Datei spaeter = lesen("{ menuDef { name m rect 0 0 640 480 visible 1\n"
                                "  itemDef { name eax type ITEM_TYPE_MULTI rect 10 10 300 20 text \"EAX\" cvar \"s_UseOpenAL\" cvarFloatList { \"Off\" 0 } visible 1 }\n"
                                "  disablecolor 0.9 0.8 0.7 1\n} }\n",
                                Dialekt::SP, Spiel::MD);
    pruefe(spaeter.menus.size() == 1 && farbeIst(spaeter.menus[0].disableColor, 0.9F, 0.8F, 0.7F, 1), "B disablecolor nach dem Element gewinnt");
    // MAX_MULTI_CVARS: 32 in OpenJK, 128 in Movie Duels (md9 code/ui/ui_shared.h:103, codemp/ui/ui_shared.h:215)
    std::string viele = "{ menuDef { name m rect 0 0 640 480 visible 1\n  itemDef { name v type ITEM_TYPE_MULTI rect 10 10 300 20 cvar \"x\" cvarFloatList {";
    for (int i = 0; i < 40; ++i) { viele += " \"w" + std::to_string(i) + "\" " + std::to_string(i); }
    viele += " } visible 1 }\n} }\n";
    for (const Dialekt dl : {Dialekt::SP, Dialekt::MP}) {
        const Datei dm = lesen(viele, dl, Spiel::MD);
        const Datei dj = lesen(viele, dl, Spiel::JA);
        pruefe(dm.menus.size() == 1 && dm.menus[0].items.size() == 1 && dm.menus[0].items[0].cvarList.size() == 40 && dm.meldungen.empty(),
               std::string(name(dl, Spiel::MD)) + "B cvarFloatList mit 40 Werten gelesen (MAX_MULTI_CVARS 128)");
        pruefe(!dj.meldungen.empty(), std::string(name(dl, Spiel::JA)) + "B cvarFloatList mit 40 Werten scheitert (MAX_MULTI_CVARS 32)");
    }
}

// Script "disable" (Script_Disable, Menu_ItemDisable) und was item->disabled danach bewirkt
void teilBSkript() {
    const std::string t =
        "{ menuDef { name m rect 0 0 640 480 visible 1 disablecolor 0.2 0.2 0.2 1 focuscolor 1 1 0 1\n"
        "  itemDef { name a group g type ITEM_TYPE_BUTTON rect 10 10 100 40 text \"A\" forecolor 1 1 1 1 visible 1 mouseEnter { setcvar inA 1 } action { setcvar klickA 1 } }\n"
        "  itemDef { name b type ITEM_TYPE_BUTTON rect 200 10 100 40 text \"B\" forecolor 1 1 1 1 visible 1 action { disable g 1 ; setcvar klickB 1 } }\n"
        "  itemDef { name c type ITEM_TYPE_BUTTON rect 400 10 100 40 text \"C\" forecolor 1 1 1 1 visible 1 action { disable \"*zielname\" 0 } }\n"
        "  itemDef { name d type ITEM_TYPE_BUTTON rect 10 100 100 40 text \"D\" forecolor 1 1 1 1 visible 1 action { disable d 1 ; setcvar nachD 1 } }\n"
        "} }\n";
    struct Fall {
        Dialekt dl;
        Spiel sp;
        bool wirkt;
    };
    for (const Fall& f : {Fall{Dialekt::MP, Spiel::JA, true}, Fall{Dialekt::MP, Spiel::MD, true}, Fall{Dialekt::MP, Spiel::JK2, false},
                          Fall{Dialekt::SP, Spiel::JA, false}, Fall{Dialekt::SP, Spiel::MD, false}}) {
        const std::string w = name(f.dl, f.sp);
        const Datei d = lesen(t, f.dl, f.sp);
        if (d.menus.size() != 1 || d.menus[0].items.size() != 4) {
            pruefe(false, w + "B Probemenue disable gelesen");
            continue;
        }
        Laufzeit l;
        l.basis = probeUmgebung(f.dl);
        l.start(d);
        l.oeffne("m");
        l.setzeCvar("zielname", "g");
        const auto z = [&](int i) -> const ItemZustand& { return l.items[0][static_cast<std::size_t>(i)]; };
        l.maus(0, 250, 20);   // ueber b
        l.klick(0, 250, 20);
        pruefe(l.cvar("klickB") == (f.dl == Dialekt::MP ? "1" : "") || f.dl == Dialekt::SP, w + "B der Klick auf b fuehrt seine Aktion aus");
        pruefe(gesperrt(z(0)) == f.wirkt, w + "B \"disable g 1\" " + (f.wirkt ? "sperrt a (Gruppe g)" : "sperrt nichts (nicht in der commandList bzw. ohne Quelle nur gemeldet)"));
        if (!f.wirkt) { continue; }
        l.maus(0, 50, 20);   // ueber dem gesperrten a
        pruefe(l.cvar("inA").empty() && (z(0).flags & (WINDOW_MOUSEOVER | WINDOW_HASFOCUS)) == 0 && (z(1).flags & WINDOW_HASFOCUS) != 0,
               w + "B gesperrt: kein mouseEnter, kein WINDOW_MOUSEOVER, kein Fokus (b behaelt ihn)");
        l.klick(0, 50, 20);
        pruefe(l.cvar("klickA").empty(), w + "B gesperrt: der Klick tut nichts");
        Umgebung u;
        l.fuelle(0, u);
        std::vector<Prim> p;
        zeichneMenu(d, 0, u, p);
        const Prim* a = erstesZeichen(p, 0);
        const Prim* dd = erstesZeichen(p, 3);
        pruefe(a != nullptr && farbeIst(a->farbe, 0.2F, 0.2F, 0.2F, 1), w + "B gesperrt: Text in disableColor");
        pruefe(dd != nullptr && farbeIst(dd->farbe, 1, 1, 1, 1), w + "B frei daneben: Text in forecolor");
        pruefe(l.tabReihenfolge(0) == std::vector<int>({1, 2, 3}), w + "B gesperrt: Tab laesst a aus");
        l.maus(0, 450, 20);   // c: disable *zielname 0 (der Name aus der cvar)
        l.klick(0, 450, 20);
        pruefe(!gesperrt(z(0)), w + "B \"disable *zielname 0\" gibt a wieder frei");
        l.maus(0, 50, 20);
        l.klick(0, 50, 20);
        pruefe(l.cvar("inA") == "1" && l.cvar("klickA") == "1", w + "B wieder frei: mouseEnter und Klick");
        // d sperrt sich in der eigenen Aktion: das Skript laeuft zu Ende, der naechste Klick wird uebergangen
        l.maus(0, 50, 120);
        l.klick(0, 50, 120);
        pruefe(gesperrt(z(3)) && l.cvar("nachD") == "1", w + "B d sperrt sich selbst, das Skript laeuft zu Ende");
        l.setzeCvar("nachD", "0");
        l.klick(0, 50, 120);
        pruefe(l.cvar("nachD") == "0", w + "B gesperrtes Element mit Fokus: Menu_HandleKey uebergeht den Klick");
    }
}

// Movie Duels MP: uiScript md_viewweaponwheel (UI_ViewWeaponWheel, md9 codemp/ui/ui_main.c:7775-7830)
void teilBRad() {
    const std::string t =
        "{ menuDef { name ingameWeaponWheelMenu rect 0 0 640 480 visible 1 onOpen { uiScript md_viewweaponwheel }\n"
        "  itemDef { name saber_icon type ITEM_TYPE_BUTTON rect 10 10 50 50 text \"S\" forecolor 0.5 0.5 0.5 0.9 visible 1 action { uiScript md_wheelpick 3 ; setcvar nach 1 } }\n"
        "  itemDef { name blaster_icon type ITEM_TYPE_BUTTON rect 70 10 50 50 text \"B\" forecolor 1 1 1 1 visible 1 }\n"
        "  itemDef { name briar_icon type ITEM_TYPE_BUTTON rect 130 10 50 50 text \"O\" forecolor 0.3 0.3 0.3 1 visible 1 }\n"
        "} }\n";
    for (const Spiel sp : {Spiel::MD, Spiel::JA}) {
        const std::string w = name(Dialekt::MP, sp);
        const Datei d = lesen(t, Dialekt::MP, sp);
        if (d.menus.size() != 1 || d.menus[0].items.size() != 3) {
            pruefe(false, w + "B Probemenue Waffenrad gelesen");
            continue;
        }
        Laufzeit l;
        l.basis = probeUmgebung(Dialekt::MP);
        l.start(d);
        l.setzeCvar("ui_wheelweapons", "8");    // Bit 3 = WP_SABER
        l.setzeCvar("ui_wheelweapons2", "1");   // Bit 0 = Waffe 32 = WP_BRYAR_OLD
        l.setzeCvar("cg_holsterHide", "8");     // hex: der Saebel wird nicht am Koerper getragen
        l.oeffne("ingameWeaponWheelMenu");
        const auto z = [&](int i) -> const ItemZustand& { return l.items[0][static_cast<std::size_t>(i)]; };
        if (sp != Spiel::MD) {
            pruefe(!gesperrt(z(0)) && !gesperrt(z(1)) && !l.vorderGesetzt[0][1], w + "B Gegenprobe: md_viewweaponwheel gibt es nicht, nichts gesperrt");
            continue;
        }
        pruefe(!gesperrt(z(0)) && l.vorderGesetzt[0][0] && farbeIst(l.vorder[0][0], 1, 0.4F, 0.4F, 1), w + "B Waffenrad: Saebel vorhanden, nicht am Koerper: 1 0,4 0,4 1");
        pruefe(gesperrt(z(1)) && l.vorderGesetzt[0][1] && farbeIst(l.vorder[0][1], 1, 1, 1, 0.4F), w + "B Waffenrad: Blaster fehlt: gesperrt, Deckung 0,4");
        pruefe(!gesperrt(z(2)) && farbeIst(l.vorder[0][2], 1, 1, 1, 1), w + "B Waffenrad: Waffe 32 aus ui_wheelweapons2: frei, weiss");
        // md_wheelpick liest ein Wort (die Waffe): der Rest des Skripts laeuft weiter
        l.maus(0, 30, 30);
        l.klick(0, 30, 30);
        pruefe(l.cvar("nach") == "1", w + "B md_wheelpick nimmt sein Wort, das Skript laeuft weiter");
    }
}

// --- C: Listbox und Textscroll unter der Maus ----------------------------------------------------------------
void teilC() {
    const std::string t =
        "{ menuDef { name m rect 0 0 640 480 visible 1 focuscolor 1 1 0 1\n"
        "  itemDef { name liste type ITEM_TYPE_LISTBOX rect 100 100 200 100 elementwidth 100 elementheight 20 elementtype 0 feeder 99 forecolor 1 1 1 1 "
        "outlinecolor 0 0 1 1 visible 1 doubleclick { setcvar dk 1 } action { setcvar akt 1 } }\n"
        "  itemDef { name ts type ITEM_TYPE_TEXTSCROLL rect 350 100 200 100 lineHeight 20 textscale 1 forecolor 1 1 1 1 visible 1 action { setcvar tsAkt 1 } "
        "text \"aa bb cc dd ee ff gg hh ii jj kk ll mm nn oo pp qq rr ss tt uu vv ww xx yy zz aa bb cc dd ee ff gg hh ii jj kk ll mm nn oo pp qq rr ss tt uu vv ww xx yy zz "
        "aa bb cc dd ee ff gg hh ii jj kk ll mm nn oo pp qq rr ss tt uu vv ww xx yy zz\" }\n"
        "} }\n";
    for (const Dialekt dl : {Dialekt::MP, Dialekt::SP}) {
        for (const Spiel sp : {Spiel::JA, Spiel::MD}) {
            const std::string w = name(dl, sp);
            const Datei d = lesen(t, dl, sp);
            if (d.menus.size() != 1 || d.menus[0].items.size() != 2) {
                pruefe(false, w + "C Probemenue gelesen");
                continue;
            }
            Laufzeit l;
            l.basis = probeUmgebung(dl);
            l.basis.feeder = [](float f) {
                std::vector<FeederEintrag> r;
                if (f == 99.0F) {
                    for (char c = 'A'; c <= 'J'; ++c) {
                        FeederEintrag e;
                        e.spalten.push_back(std::string(1, c));
                        r.push_back(e);
                    }
                }
                return r;
            };
            l.start(d);
            l.oeffne("m");
            const auto z = [&](int i) -> const ItemZustand& { return l.items[0][static_cast<std::size_t>(i)]; };
            constexpr int kLb = WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW | WINDOW_LB_THUMB | WINDOW_LB_PGUP | WINDOW_LB_PGDN;
            // Zeile unter dem Zeiger: r = (100, 100, 200 - 16, 100 - drawPadding 2); (145 - 2 - 100) / 20 = 2
            l.maus(0, 150, 145);
            pruefe((z(0).flags & kLb) == 0 && listCursor(z(0)) == 2 && cursorPos(z(0)) == 0, w + "C Listbox: der Zeiger steht auf Zeile 2 (listCursor " + std::to_string(listCursor(z(0))) + ")");
            l.klick(0, 150, 145);
            pruefe(cursorPos(z(0)) == 2 && l.cvar("akt") == "1" && l.cvar("dk").empty(), w + "C Listbox: der Klick waehlt die Zeile, Item_Action laeuft, kein doubleClick");
            l.klick(0, 150, 145);
            pruefe(l.cvar("dk") == "1", w + "C Listbox: zweiter Klick binnen 300 ms fuehrt doubleClick aus");
            // die Leiste: Pfeil oben (284..300, 100..116), unten (.., 184..200), Daumen bei 117 (16 hoch), dazwischen die Seiten
            l.maus(0, 290, 190);
            pruefe((z(0).flags & kLb) == WINDOW_LB_RIGHTARROW, w + "C Listbox: Pfeil unten = WINDOW_LB_RIGHTARROW");
            l.klick(0, 290, 190);
            l.klick(0, 290, 190);
            pruefe(z(0).startPos == 2 && cursorPos(z(0)) == 2, w + "C Listbox: zwei Klicks auf den Pfeil unten: startPos 2 (" + std::to_string(z(0).startPos) + ")");
            // startPos 2: Daumen bei int(100 + 1 + 16 + 2 * (66 - 16) / 6) = 133; darunter (ab 149) die Seite weiter
            l.maus(0, 290, 140);
            pruefe((z(0).flags & kLb) == WINDOW_LB_THUMB, w + "C Listbox: der Daumen liegt mit startPos 2 bei 133 = WINDOW_LB_THUMB");
            l.klick(0, 290, 140);
            pruefe(z(0).startPos == 2, w + "C Listbox: der Klick auf den Daumen rollt nicht");
            l.maus(0, 290, 160);
            pruefe((z(0).flags & kLb) == WINDOW_LB_PGDN, w + "C Listbox: unter dem Daumen = WINDOW_LB_PGDN");
            l.klick(0, 290, 160);
            pruefe(z(0).startPos == 6, w + "C Listbox: eine Seite weiter, begrenzt auf Item_ListBox_MaxScroll 6 (" + std::to_string(z(0).startPos) + ")");
            l.maus(0, 290, 110);
            pruefe((z(0).flags & kLb) == WINDOW_LB_LEFTARROW, w + "C Listbox: Pfeil oben = WINDOW_LB_LEFTARROW");
            l.klick(0, 290, 110);
            pruefe(z(0).startPos == 5, w + "C Listbox: Pfeil oben: startPos 5");
            l.maus(0, 290, 116.5F);
            pruefe((z(0).flags & kLb) == WINDOW_LB_PGUP, w + "C Listbox: zwischen Pfeil und Daumen = WINDOW_LB_PGUP");
            // gemalt wird ab startPos: die erste Zeile ist "F" (Zeichen 70), der Daumen bei int(117 + 5 * 50 / 6) = 158
            Umgebung u;
            l.fuelle(0, u);
            std::vector<Prim> p;
            zeichneMenu(d, 0, u, p);
            const Prim* erste = erstesZeichen(p, 0);
            pruefe(erste != nullptr && nah(erste->s0, 70.0F / 256.0F), w + "C Listbox: gemalt ab startPos 5 (erste Zeile F)");
            bool daumen = false, auswahl = false;
            for (const Prim& x : p) {
                daumen = daumen || (x.item == 0 && x.shader == "gfx/menus/scrollbar_thumb.tga" && nah(x.y, 158));
                auswahl = auswahl || (x.item == 0 && x.art == PrimArt::Fuellen);
            }
            pruefe(daumen, w + "C Listbox: der Daumen bei 158 (Item_ListBox_ThumbPosition)");
            pruefe(!auswahl, w + "C Listbox: die gewaehlte Zeile 2 liegt ausserhalb, kein Auswahlbalken");
            // Textscroll: Pfeil unten, dann die Seite - der zweite Klick ohne Mausbewegung blaettert weiter (das Flag bleibt)
            Item ri = d.menus[0].items[1];
            const int zeilen = static_cast<int>(textScrollZeilen(ri, u).zeilen.size());
            const int max = textScrollMaxScroll(ri, zeilen);
            pruefe(max >= 8, w + "C Textscroll: die Probe hat genug Zeilen (" + std::to_string(zeilen) + ")");
            l.maus(0, 540, 190);
            pruefe((z(1).flags & kLb) == WINDOW_LB_RIGHTARROW, w + "C Textscroll: Pfeil unten = WINDOW_LB_RIGHTARROW");
            l.klick(0, 540, 190);
            pruefe(z(1).startPos == 1 && l.cvar("tsAkt") == "1", w + "C Textscroll: eine Zeile weiter, danach Item_Action");
            l.maus(0, 540, 170);
            pruefe((z(1).flags & kLb) == WINDOW_LB_PGDN, w + "C Textscroll: unter dem Daumen = WINDOW_LB_PGDN");
            l.klick(0, 540, 170);
            l.klick(0, 540, 170);
            pruefe(z(1).startPos == std::min(max, 11), w + "C Textscroll: zwei Seiten ohne Mausbewegung: startPos " + std::to_string(z(1).startPos));
            // Gegenprobe: ohne Laufzeit malt die Vorschau wie bisher ab Zeile 0 mit dem Daumen bei 117
            std::vector<Prim> q;
            Umgebung us = l.basis;
            zeichneMenu(d, 0, us, q);
            const Prim* a = erstesZeichen(q, 0);
            bool daumen0 = false;
            for (const Prim& x : q) { daumen0 = daumen0 || (x.item == 0 && x.shader == "gfx/menus/scrollbar_thumb.tga" && nah(x.y, 117)); }
            pruefe(a != nullptr && nah(a->s0, 65.0F / 256.0F) && daumen0, w + "C ohne Laufzeit: ab Zeile A, Daumen bei 117");
        }
    }
    // die Masse, die Item_ListBox_Paint hinterlaesst
    Item it;
    it.type = ITEM_TYPE_LISTBOX;
    it.window.rect = Rechteck{100, 100, 200, 100};
    it.elementWidth = 100;
    it.elementHeight = 20;
    pruefe(listenMasse(it, 0, 10, 2, Dialekt::MP, 3, 2, 6, 133), "C Textliste 200x100 mit 20 hohen Zeilen: endPos 3, drawPadding 2, MaxScroll 6, Daumen 133 bei startPos 2");
    // Bilder waagrecht: Bilder zu 50 in 220: size 218 -> 168, 118, 68, 18 < 50: endPos 3, drawPadding 18
    it.elementWidth = 50;
    it.elementHeight = 50;
    it.elementStyle = 1;
    it.window.rect = Rechteck{0, 0, 220, 70};
    pruefe(listenMasse(it, WINDOW_HORIZONTAL, 10, 0, Dialekt::SP, 3, 18, -1, -1), "C Bilder waagrecht: endPos 3, drawPadding 18");
}

// Die Figurenwahl von Movie Duels: FEEDER_MD_MODELS / FEEDER_MD_VARIANTS als Raster (NEW_FEEDER_V5, Item_ListBox_PaintMDGrid)
void teilCRaster() {
    const std::string t =
        "{ menuDef { name ingamecharacter rect 0 0 640 480 visible 1\n"
        "  itemDef { name modellist type ITEM_TYPE_LISTBOX rect 20 100 380 162 elementwidth 51 elementheight 80 elementtype 1 feeder 85 "
        "border 0 bordersize 0 forecolor 1 1 1 1 visible 1 action { setcvar akt 1 } }\n"
        "} }\n";
    for (const Dialekt dl : {Dialekt::SP, Dialekt::MP}) {
        for (const Spiel sp : {Spiel::MD, Spiel::JA}) {
            const std::string w = name(dl, sp);
            const Datei d = lesen(t, dl, sp);
            if (d.menus.size() != 1 || d.menus[0].items.size() != 1) {
                pruefe(false, w + "C Probemenue Raster gelesen");
                continue;
            }
            Laufzeit l;
            l.basis = probeUmgebung(dl);
            l.basis.feeder = [](float f) {
                std::vector<FeederEintrag> r;
                if (f == 85.0F) {
                    for (int i = 0; i < 20; ++i) {
                        FeederEintrag e;
                        e.spalten.emplace_back("");
                        e.bild = "bild" + std::to_string(i);
                        r.push_back(e);
                    }
                }
                return r;
            };
            l.start(d);
            l.oeffne("ingamecharacter");
            Umgebung u;
            l.fuelle(0, u);
            std::vector<Prim> p;
            zeichneMenu(d, 0, u, p);
            int hintergrund = 0, rahmen = 0, gold = 0, bilder = 0, leiste = 0;
            float letztesX = 0, letztesY = 0;
            for (const Prim& x : p) {
                hintergrund += x.shader == "gfx/menus/charactermenuicons/icon_background.tga" ? 1 : 0;
                rahmen += x.shader == "gfx/menus/charactermenuicons/icon_border.tga" ? 1 : 0;
                gold += x.shader == "gfx/menus/charactermenuicons/icon_border_gold.tga" ? 1 : 0;
                leiste += x.shader.rfind("gfx/menus/scrollbar", 0) == 0 ? 1 : 0;
                if (x.shader.rfind("bild", 0) == 0) {
                    ++bilder;
                    letztesX = x.x;
                    letztesY = x.y;
                }
            }
            if (sp == Spiel::MD) {
                // availW = 380 - 2 - 16 = 362 -> 7 Spalten zu 51; availH = 160 -> 2 Zeilen zu 80: eine Seite mit 14 Bildern;
                // das letzte bei (20 + 1 + 6 * 51 + 1, 100 + 1 + 80 + 1); MaxScroll = 20 - 380 / 51 = 12 > 0: mit Leiste
                pruefe(bilder == 14 && hintergrund == 14 && rahmen == 13 && gold == 1 && leiste == 4,
                       w + "C Raster: 7 x 2 Bilder auf icon_background, 13 x icon_border, das gewaehlte icon_border_gold, Leiste (" + std::to_string(bilder) + ", " +
                           std::to_string(hintergrund) + ", " + std::to_string(rahmen) + ", " + std::to_string(gold) + ", " + std::to_string(leiste) + ")");
                pruefe(nah(letztesX, 328) && nah(letztesY, 182), w + "C Raster: das 14. Bild bei 328, 182");
                // Zeile 1, Spalte 3: (y - 100) / 80 = 1, (x - 20) / 51 = 3, rowLength = int(364 / 51) = 7: 10
                l.maus(0, 20 + 3 * 51 + 10, 100 + 80 + 10);
                pruefe(listCursor(l.items[0][0]) == 10, w + "C Raster: der Zeiger steht auf Bild 10 (" + std::to_string(listCursor(l.items[0][0])) + ")");
                l.klick(0, 20 + 3 * 51 + 10, 100 + 80 + 10);
                pruefe(cursorPos(l.items[0][0]) == 10 && l.cvar("akt") == "1", w + "C Raster: der Klick waehlt Bild 10");
            } else if (dl == Dialekt::MP) {
                // Gegenprobe OpenJK MP: Zeilen und Spalten ohne die Bilder von Movie Duels (breite 378: 7 je Zeile, 2 Zeilen)
                pruefe(hintergrund == 0 && rahmen == 0 && gold == 0 && bilder == 14 && leiste == 4, w + "C Gegenprobe: Bilder ohne icon_background/icon_border (" + std::to_string(bilder) + ")");
            } else {
                // Gegenprobe OpenJK SP: eine Spalte, 162 hoch: zwei Bilder
                pruefe(hintergrund == 0 && rahmen == 0 && gold == 0 && bilder == 2 && leiste == 4, w + "C Gegenprobe: eine Spalte mit 2 Bildern (" + std::to_string(bilder) + ")");
            }
        }
    }
}

// --- D: die Listen von Movie Duels MP ------------------------------------------------------------------------
void teilD() {
    FeederDaten fd;
    fd.gebaut = true;
    fd.dialekt = Dialekt::MP;
    fd.spiel = Spiel::MD;
    fd.se = [](const std::string& k) { return "<" + k + ">"; };
    const std::vector<FeederEintrag> holo = fd.eintraege(45);
    pruefe(holo.size() == 10 && holo[0].spalten[0] == "Push" && holo[4].spalten[0] == "Lightning" && holo[9].spalten[0] == "Sight" && fd.art(45) == 1,
           "D FEEDER_HOLOCRON_LIST: zehn feste Namen, Push .. Sight");
    pruefe(fd.eintraege(84).size() == 8 && fd.eintraege(84)[0].spalten[0] == "Old Republic" && fd.art(84) == 1, "D FEEDER_MD_FACTION im MP: acht Epochen");
    // WP_SaberGetHiltInfo von Movie Duels MP: nur mit notInMP 0, Stab = twoHanded oder saberType SABER_STAFF*
    std::vector<std::string> en, ee, sn, se;
    const bool mdMpDa = mdMpSaebel("saber_1\n{\nname \"@MENUS_SINGLE_HILT1\"\nnotInMP 0\n}\n"
                    "ohneangabe\n{\nname Ohne\n}\n"
                    "versteckt\n{\nname V\nnotInMP 2\n}\n"
                    "dual_x\n{\nname \"Stab X\"\nnotInMP 0\ntwoHanded 1\n}\n"
                    "typ_stab\n{\nname Typ\nnotInMP 0\nsaberType SABER_STAFF_UNSTABLE\n}\n"
                    "eigen_mp\n{\nname Eigener\nnotInMP 0\n}\n",
                    en, ee, sn, se);
    pruefe(mdMpDa, "D saberListenMdMp (WP_SaberGetHiltInfo von Movie Duels MP) vorhanden");
    pruefe(en == std::vector<std::string>({"saber_1", "eigen_mp"}) && ee == std::vector<std::string>({"@MENUS_SINGLE_HILT1", "Eigener"}),
           "D WP_SaberGetHiltInfo (Movie Duels MP): nur Saebel mit notInMP 0 (" + std::to_string(en.size()) + ")");
    pruefe(sn == std::vector<std::string>({"dual_x", "typ_stab"}) && se == std::vector<std::string>({"Stab X", "Typ"}),
           "D WP_SaberGetHiltInfo (Movie Duels MP): Stab = twoHanded oder saberType SABER_STAFF* (" + std::to_string(sn.size()) + ")");
    // MD_BuildSaberHiltList: erst die Tabelle (mdSingleSaberHilts) in ihrer Reihenfolge, soweit geladen (ohne Gross/Klein), mit
    // dem Text der Tabelle; dann die geladenen Saebel, die nicht in der Tabelle stehen, mit ihrem Namen
    setzeSaebelNamen(fd, {"eigen_mp", "SABER_2", "ohnename_mp", "saber_1"}, {"staff_1"});
    fd.saberEinhand = {"Eigener", "@X", "", "@Y"};
    const std::vector<FeederEintrag> g = fd.eintraege(88);
    pruefe(g.size() == 4 && g[0].spalten[0] == "<MENUS_SINGLE_HILT1>" && g[1].spalten[0] == "<MENUS_SINGLE_HILT2>" && g[2].spalten[0] == "Eigener" &&
               g[3].spalten[0] == "ohnename_mp" && fd.art(88) == 1,
           "D FEEDER_SINGLE_SABER_HILTS: Tabelle zuerst, dann die uebrigen geladenen (" + std::to_string(g.size()) + ")");
    fd.saberStab = {"@Z"};
    const std::vector<FeederEintrag> s = fd.eintraege(89);
    pruefe(s.size() == 1 && s[0].spalten[0] == "<MENUS_STAFF_HILT1>" && fd.art(89) == 1, "D FEEDER_STAFF_SABER_HILTS: staff_1 aus der Tabelle (" + (s.empty() ? std::string("-") : s[0].spalten[0]) + ")");
    // Gegenprobe: unter Jedi Academy MP gibt es diese Listen nicht (Platzhalter wie bisher)
    fd.spiel = Spiel::JA;
    pruefe(fd.eintraege(45).empty() && fd.art(45) == 0 && fd.eintraege(88).empty() && fd.art(88) == 0 && fd.art(84) == 0,
           "D Gegenprobe Jedi Academy MP: 45, 84, 88 ohne Darstellung");
    // Klick in die Holocron-Liste setzt ui_selectedHolocron (UI_FeederSelection)
    const Datei d = lesen("{ menuDef { name m rect 0 0 640 480 visible 1\n"
                          "  itemDef { name holo type ITEM_TYPE_LISTBOX rect 100 100 200 100 elementwidth 100 elementheight 20 elementtype 0 feeder 45 visible 1 }\n} }\n",
                          Dialekt::MP, Spiel::MD);
    fd.spiel = Spiel::MD;
    if (d.menus.size() == 1 && d.menus[0].items.size() == 1) {
        Laufzeit l;
        l.basis = probeUmgebung(Dialekt::MP);
        l.basis.feeder = [&fd](float f) { return fd.eintraege(f); };
        l.start(d);
        l.oeffne("m");
        l.maus(0, 150, 145);
        l.klick(0, 150, 145);
        pruefe(l.cvar("ui_selectedHolocron") == "Speed", "D Klick auf Zeile 2 der Holocron-Liste: ui_selectedHolocron = Speed (" + l.cvar("ui_selectedHolocron") + ")");
    } else {
        pruefe(false, "D Probemenue Holocron gelesen");
    }
}

// --- D2: die Figurenwahl von Movie Duels MP (FEEDER_MD_MODELS / FEEDER_MD_VARIANTS) ---------------------------------
// Movie Duels MP zeigt nur, was der Server spielen laesst: MD_BG_FilterCharacters mit MD_CharModelSupported (md9
// codemp/ui/ui_main.c:95-179) ueber die Koepfe von model.glm und der .gla (codemp/game/bg_skeleton.c, bg_misc.c:4202-4258)
// und die Klassentabelle (bg_classmodel.c, g_classmodels.h).
template <class D>
int spielbar(const D& d, const std::string& m) {
    if constexpr (requires { mdMpModellSpielbar(d, m); }) {
        return mdMpModellSpielbar(d, m) ? 1 : 0;
    } else {
        return -1;
    }
}
template <class D>
int skelett(const D& d, const std::string& m) {
    if constexpr (requires { mdMpSkelettFlags(d, m); }) {
        return mdMpSkelettFlags(d, m);
    } else {
        return -1;
    }
}
template <class D>
std::string klasse(const D& d, const std::string& m) {
    if constexpr (requires { mdMpKlasse(d, m); }) {
        return mdMpKlasse(d, m);
    } else {
        return "(fehlt)";
    }
}
template <class D>
int anfang(const D& d, const std::string& p, std::size_t n, std::string& out) {
    if constexpr (requires { d.liesAnfang(p, n, out); }) {
        return d.liesAnfang(p, n, out) ? 1 : 0;
    } else {
        return -1;
    }
}

void i32(std::string& s, std::size_t ofs, int v) { std::memcpy(s.data() + ofs, &v, 4); }
void name64(std::string& s, std::size_t ofs, const std::string& n) { std::memcpy(s.data() + ofs, n.data(), std::min<std::size_t>(n.size(), 63)); }
// mdxmHeader_t (164 Bytes): "2LGM", animName bei 72, numBones bei 140, numSurfaces bei 152, ofsSurfHierarchy bei 156; je
// mdxmSurfHierarchy_t name[64] flags shader[64] shaderIndex parentIndex numChildren
std::string glm(const std::string& animName, int bones, const std::vector<std::string>& flaechen) {
    std::string s(164 + flaechen.size() * 144, '\0');
    std::memcpy(s.data(), "2LGM", 4);
    name64(s, 72, animName);
    i32(s, 140, bones);
    i32(s, 152, static_cast<int>(flaechen.size()));
    i32(s, 156, 164);
    for (std::size_t i = 0; i < flaechen.size(); ++i) { name64(s, 164 + i * 144, flaechen[i]); }
    return s;
}
// mdxaHeader_t (100 Bytes): "2LGA", numBones bei 84; danach die Versatztabelle, jeder Knochen beginnt mit name[64]
std::string gla(const std::vector<std::string>& knochen, int bonesImKopf = -1) {
    const std::size_t n = knochen.size();
    std::string s(100 + n * 4 + n * 64, '\0');
    std::memcpy(s.data(), "2LGA", 4);
    i32(s, 84, bonesImKopf >= 0 ? bonesImKopf : static_cast<int>(n));
    for (std::size_t i = 0; i < n; ++i) {
        i32(s, 100 + i * 4, static_cast<int>(n * 4 + i * 64));
        name64(s, 100 + n * 4 + i * 64, knochen[i]);
    }
    return s;
}

void teilD2() {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path t = fs::temp_directory_path(ec) / "bhed_menuemd9od";
    fs::remove_all(t, ec);
    const fs::path md = t / "GameData" / "MD";
    const auto lose = [&](const std::string& pfad, const std::string& inhalt) {
        const fs::path p = md / fs::path(pfad);
        fs::create_directories(p.parent_path());
        std::ofstream(p, std::ios::binary) << inhalt;
    };
    const std::string humanoid = "models/players/_humanoid/_humanoid";
    lose("models/players/_humanoid/_humanoid.gla", gla({"model_root"}, 53));   // BG_MasterBoneCount liest nur den Kopf
    // gewoehnliche Figuren: die glm bleibt auf dem Meisterskelett (53) bzw. hat die alten 72 Knochen
    for (const char* f : {"hum", "atris", "bao_dur", "bastila", "canderous_mando", "atst", "wampa"}) {
        lose(std::string("models/players/") + f + "/model.glm", glm(humanoid, 53, {}));
    }
    lose("models/players/alt/model.glm", glm(humanoid, 72, {}));
    // eigenes Skelett = GLA ausserhalb der Humanoid-Ordner (oder andere Knochenzahl) und animation.cfg im Ordner der GLA
    const auto eigen = [&](const std::string& f, int bones, const std::vector<std::string>& flaechen, const std::vector<std::string>& knochen, bool cfg = true) {
        lose("models/players/" + f + "/model.glm", glm("models/players/" + f + "/" + f, bones, flaechen));
        lose("models/players/" + f + "/" + f + ".gla", gla(knochen));
        if (cfg) { lose("models/players/" + f + "/animation.cfg", "0 1 0 20\n"); }
    };
    eigen("fremd53", 53, {"*r_hand", "*l_hand", "*head_top"}, {"model_root", "Motion", "lower_lumbar", "upper_lumbar", "cranium"});
    eigen("qq1", 30, {"*r_hand"}, {"model_root"});
    eigen("rancor", 40, {}, {"model_root"});
    eigen("hazardtrooper", 60, {"*l_hand"}, {"model_root"});
    eigen("assassin_droid", 60, {"*r_hand"}, {"model_root"});
    eigen("jabba", 25, {"*r_hand", "*l_hand", "*head_eyes"}, {"model_root"});
    eigen("prop", 10, {}, {"model_root"}, false);
    eigen("ohneroot", 30, {"*r_hand"}, {"andere"});
    eigen("kopie", 40, {}, {"model_root"});
    lose("models/players/kopie/charvariant.txt", "  rancor/default  Kopie des Rancors\n");
    Spieldaten d;
    (void)d.ordnerDazu(md.string());

    // Dateianfang lesen (BG_ReadFileStart / BG_ReadFileHead): hoechstens n Bytes, weniger wenn die Datei kuerzer ist
    std::string a;
    pruefe(anfang(d, "models/players/hum/model.glm", 8, a) == 1 && a.size() == 8 && a.compare(0, 4, "2LGM") == 0, "D2 liesAnfang: die ersten 8 Bytes von model.glm");
    pruefe(anfang(d, "models/players/hum/model.glm", 100000, a) == 1 && a.size() == 164, "D2 liesAnfang: hoechstens die ganze Datei (164)");
    pruefe(anfang(d, "models/players/fehlt/model.glm", 8, a) == 0, "D2 liesAnfang: fehlende Datei");

    const int OWN = 1, RHAND = 2, LHAND = 4, HEAD = 8, MOTION = 0x10, LLUMBAR = 0x20, ULUMBAR = 0x40, CRANIUM = 0x80, FULL = 0x100;   // SKELF_*
    pruefe(skelett(d, "hum") == 0 && skelett(d, "alt/skin") == 0, "D2 BG_ModelSkeletonFlags: Meisterskelett (53) und die alten 72 Knochen = 0");
    pruefe(skelett(d, "fremd53") == (OWN | RHAND | LHAND | HEAD | MOTION | LLUMBAR | ULUMBAR | CRANIUM | FULL),
           "D2 BG_ModelSkeletonFlags: eigenes Skelett mit allen Bolzen und Knochen = SKELF_FULL (" + std::to_string(skelett(d, "fremd53")) + ")");
    pruefe(skelett(d, "qq1|kopf|rumpf|beine") == (OWN | RHAND), "D2 BG_ModelSkeletonFlags: nur *r_hand (" + std::to_string(skelett(d, "qq1")) + ")");
    pruefe(skelett(d, "jabba") == (OWN | RHAND | LHAND | HEAD), "D2 BG_ModelSkeletonFlags: Haende und *head_eyes (" + std::to_string(skelett(d, "jabba")) + ")");
    pruefe(skelett(d, "prop") == 0, "D2 BG_IsOwnSkeletonModel: ohne animation.cfg kein eigenes Skelett");
    pruefe(skelett(d, "ohneroot") == 0, "D2 BG_ModelSkeletonCheck: ohne den Knochen model_root unbrauchbar (0)");

    // BG_ClassModelBotclass: genaue Zeile Modell/Skin, dann genaue Zeile des Ordners, dann das erste Muster im Namen
    pruefe(klasse(d, "hazardtrooper/red") == "BCLASS_HAZARDTROOPER" && klasse(d, "r2d2") == "BCLASS_R2D2" && klasse(d, "rancor") == "BCLASS_RANCOR",
           "D2 BG_ClassModelBotclass: Zeilen der Tabelle (" + klasse(d, "hazardtrooper/red") + ", " + klasse(d, "r2d2") + ")");
    pruefe(klasse(d, "qqq") == "BCLASS_SABERNOFP", "D2 BG_ClassModelBotclass: ohne Zeile BCLASS_SABERNOFP (" + klasse(d, "qqq") + ")");
    pruefe(klasse(d, "kopie") == "BCLASS_RANCOR", "D2 BG_CharVariantOrigin: charvariant.txt nennt das Ursprungsmodell (" + klasse(d, "kopie") + ")");

    // MD_CharModelSupported
    pruefe(spielbar(d, "hum") == 1 && spielbar(d, "alt") == 1 && spielbar(d, "bastila/robe") == 1, "D2 spielbar: Figuren auf dem Humanoid-Skelett");
    pruefe(spielbar(d, "") == 1, "D2 spielbar: leerer Name (Abschlusszeile)");
    pruefe(spielbar(d, "fehlt") == 0, "D2 nicht spielbar: keine model.glm");
    pruefe(spielbar(d, "atst") == 0 && spielbar(d, "wampa") == 0, "D2 nicht spielbar: gesperrte Modelle (BG_ModelBlocked) und der Wampa");
    pruefe(spielbar(d, "fremd53") == 1, "D2 spielbar: eigenes Skelett mit SKELF_FULL, jede Klasse");
    pruefe(spielbar(d, "qq1") == 0, "D2 nicht spielbar: eigenes Skelett ohne alle Bolzen, keine Kreaturklasse");
    pruefe(spielbar(d, "rancor") == 1, "D2 spielbar: Rancor als Kreatur braucht keine Hand");
    pruefe(spielbar(d, "hazardtrooper") == 0 && spielbar(d, "assassin_droid") == 1, "D2 Hazardtrooper und Assassin Droid brauchen *r_hand");
    pruefe(spielbar(d, "jabba") == 1, "D2 spielbar: BCLASS_ELDER mit beiden Haenden und Kopf");
    pruefe(spielbar(d, "prop") == 0 && spielbar(d, "ohneroot") == 0, "D2 nicht spielbar: weder Humanoid noch brauchbares eigenes Skelett");
    pruefe(spielbar(d, "kopie") == 1, "D2 spielbar: die Kopie mit charvariant.txt bekommt die Klasse des Rancors");

    // die Liste: charMDAll gefiltert. Von der ersten Epoche sind atris, bao_dur, bastila und canderous_mando da:
    // Atris, Bao Dur, Bastila (mit Robe und Einzelsaebel; die dunkle Fassung braucht jedi_kotor_fem), und von Canderous faellt
    // die Hauptzeile weg (Modell canderous fehlt) - seine erste spielbare Variante nimmt ihren Platz ein.
    FeederDaten fd;
    fd.daten = &d;
    fd.gebaut = true;
    fd.dialekt = Dialekt::MP;
    fd.spiel = Spiel::MD;
    const std::vector<FeederEintrag> bilder = fd.eintraege(85);
    std::string namen;
    for (const FeederEintrag& e : bilder) { namen += (namen.empty() ? "" : " ") + e.bild.substr(e.bild.rfind('/') + 1); }
    pruefe(namen == "md_atris md_baodur md_bastila md_canderous_armor" && fd.art(85) == 1,
           "D2 FEEDER_MD_MODELS im MP: die spielbaren Figuren der ersten Epoche (" + namen + ")");
    const std::vector<FeederEintrag> varianten = fd.eintraege(86);
    pruefe(varianten.size() == 1 && varianten[0].bild == "gfx/menus/charactermenuicons/md_atris" && fd.art(86) == 1,
           "D2 FEEDER_MD_VARIANTS im MP: die gewaehlte Figur allein (" + std::to_string(varianten.size()) + ")");
    // Andere Spieldaten: der Editor baut die Listen dann neu (FeederDaten::baue) - die Figurenwahl muss folgen. Mit dem
    // Modell canderous bleibt die Hauptzeile von Canderous.
    lose("models/players/canderous/model.glm", glm(humanoid, 53, {}));
    fd.baue();
    std::string danach;
    for (const FeederEintrag& e : fd.eintraege(85)) { danach += (danach.empty() ? "" : " ") + e.bild.substr(e.bild.rfind('/') + 1); }
    pruefe(danach == "md_atris md_baodur md_bastila md_canderous", "D2 nach FeederDaten::baue mit anderen Spieldaten: die Liste neu bestimmt (" + danach + ")");
    // Gegenprobe: unter Jedi Academy MP gibt es die Listen nicht; der SP von Movie Duels nimmt weiter seine eigene Tabelle
    fd.spiel = Spiel::JA;
    pruefe(fd.eintraege(85).empty() && fd.art(85) == 0, "D2 Gegenprobe Jedi Academy MP: 85 ohne Darstellung");
    FeederDaten sp;
    sp.gebaut = true;
    sp.dialekt = Dialekt::SP;
    sp.spiel = Spiel::MD;
    pruefe(!sp.eintraege(85).empty() && sp.eintraege(85)[0].bild == "gfx/menus/charactermenuicons/md_atris", "D2 Gegenprobe Movie Duels SP: die Tabelle des SP ungefiltert");
    fs::remove_all(t, ec);
}
}  // namespace

int main() {
    teilA();
    teilATexte();
    teilBHacks();
    teilBSkript();
    teilBRad();
    teilC();
    teilCRaster();
    teilD();
    teilD2();
    std::printf("menuemd9od: %s (%d Fehler)\n", g_fehler == 0 ? "OK" : "FEHLER", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
