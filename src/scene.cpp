#include "bhed/scene.h"
#include "bhed/schmerz.h"
#include "bhed/npcklasse.h"
#include "bhed/gegenstaende.h"   // rc604: spawntBeiSchwierigkeit
#include "bhed/regelwerk.h"
#include "bhed/camtrack.h"

#include "bhed/num.h"

#include "bhed/clock.h"
#include "bhed/todesanim.h"
#include "bhed/pmanim.h"   // Zeitleiste 5: die Grundhaltung wie PM_Footsteps
#include "bhed/kampf.h"    // KAMPF c1: kampfC1An
#include <map>
#include <set>
#include <memory>
#include <functional>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <numbers>
#include <cstddef>
#include <cctype>
#include <cstdint>
#include <initializer_list>   // rc601 bewegung
#include <sstream>
#include <string>
#include <vector>

namespace bhed {
namespace {
// rc605 FU4: ein Code der Sprungkette (LaufTakt::beinAnim/torsoAnim) als Name;
// kSaSprung ist die Animation aus NPC_JumpAnimation (npcSprungAnim).
std::string ketteAnimName(int code, const std::string& sprungAnim) {
    if (code == kSaSprung) { return sprungAnim.empty() ? std::string("BOTH_FLIP_F") : sprungAnim; }
    const char* n = sprungAnimName(code);   // rc605 (Rest): alle Codes
    return n != nullptr ? std::string(n) : std::string();
}
// Der kuerzere Weg zwischen zwei Winkeln, in Grad.
//
// Nachgebaut nach AngleDelta() der Engine (shared/qcommon/q_math.c): das
// Ergebnis liegt immer in (-180, 180].
float angleDelta(float to, float from) {
    float d = std::fmod(to - from, 360.0F);
    if (d > 180.0F) {
        d -= 360.0F;
    } else if (d < -180.0F) {
        d += 360.0F;
    }
    return d;
}


void readVec(const std::string& text, float out[3]) {
    std::istringstream is(text);
    is >> out[0] >> out[1] >> out[2];
}

// readMs kommt aus bhed/clock.h - dieselbe Rechnung wie in camtrack.cpp
// und timeline.cpp. Hier stand eine eigene Kopie, und die war die einzige
// der drei, die $random$ kannte.

float distance(const float a[3], const float b[3]) {
    float sum = 0.0F;
    for (int k = 0; k < 3; ++k) {
        const float d = a[k] - b[k];
        sum += d * d;
    }
    return std::sqrt(sum);
}

bool sameName(const std::string& a, const std::string& b);

// Den Ort eines Wegpunkts in der Karte nachschlagen.
bool findEntity(const MapData& map, const std::string& targetname, float out[3]) {
    for (const MapEntity& e : map.entities) {
        if (e.origin.empty()) {
            continue;
        }
        if (sameName(e.targetname, targetname)) {   // G_Find: Q_stricmp
            readVec(e.origin, out);
            return true;
        }
        // --- Eine FIGUR heisst im Spiel wie ihr Spawner -------------------
        //
        // Gemeldet: "die Kopfbewegungen gehen immer noch nicht."
        //
        // Hier stand nur der Vergleich mit targetname. Ein NPC_spawner
        // traegt seinen Namen aber unter NPC_targetname - und damit fand
        // ein SET_LOOK_TARGET oder SET_WATCHTARGET NIE eine andere Figur.
        // Der Schritt wurde als "Ziel loeschen" abgelegt, und die Figur
        // schaute geradeaus.
        //
        // Genau das ist bei fet1 in intro_jedi passiert:
        //
        //     set ( "SET_LOOK_TARGET", "win2" );
        //
        // win2 ist ein NPC_spawner mit NPC_targetname "win2". Der Schritt
        // kam mit value 0 und Ziel 0/0/0 an.
        //
        // Im Spiel geht das anders. NPC_spawn.cpp:1688 f., beim Erzeugen
        // der Figur aus dem Spawner:
        //
        //     newent->script_targetname = G_NewString(ent->NPC_targetname);
        //     newent->targetname        = G_NewString(ent->NPC_targetname);
        //
        // Die erzeugte Figur bekommt den NPC_targetname ihres Spawners als
        // ihren EIGENEN targetname. Ein G_Find ueber targetname findet sie
        // also - und deshalb muessen wir hier beides ansehen.
        //
        // Der eigene targetname geht VOR: er ist der direktere Treffer, und
        // in einer Karte koennen beide Namen nebeneinander vorkommen.
        if (const std::string* npcName = e.find("NPC_targetname")) {
            if (*npcName == targetname) {
                readVec(e.origin, out);
                return true;
            }
        }
    }
    return false;
}

// Den Spawner einer Figur suchen. Er heisst nicht targetname, sondern
// NPC_targetname - das ist der Name, den affect anspricht.
//
// Vorher stand hier nur `classname == "NPC_spawner"`. Die Engine kennt
// aber DEUTLICH mehr: code/game/g_spawn.cpp fuehrt in seiner Tabelle 88
// Klassennamen, die eine Figur erzeugen - NPC_spawner, NPC_Kyle, NPC_Jedi,
// NPC_Reborn, NPC_Stormtrooper, NPC_Droid_R2D2 und so weiter. Alle
// beginnen mit "NPC_", und genau daran erkennen wir sie.
//
// Das war der Grund fuer "0 von 64 Figuren mit Modell": eine Karte, die
// ihre Figuren mit NPC_Kyle statt NPC_spawner setzt, hatte hier keinen
// einzigen Treffer - und ohne Spawner kein NPC_type, ohne NPC_type kein
// Modell.
bool isNpcSpawner(const MapEntity& e) {
    // Die Engine vergleicht Klassennamen mit strcmp, also GENAU
    // (g_spawn.cpp, G_CallSpawn). Deshalb hier kein tolower.
    return e.classname.starts_with("NPC_");
}

// Namen vergleichen, wie die Engine es tut: OHNE Ruecksicht auf Gross- und
// Kleinschreibung.
//
// code/game/Q3_Interface.cpp, CQuake3GameInterface::GetByName():
//
//     ei = m_EntityList.find( Q_strupr( (char *) temp ) );
//
// Die Liste ist nach Grossbuchstaben aufgebaut. Ein Skript, das
// affect ( "Kanan1" ) schreibt, waehrend die Karte "kanan1" nennt, findet
// die Figur im Spiel - hier fand es sie vorher nicht.
bool sameName(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

const MapEntity* findSpawner(const MapData& map, const std::string& name) {
    for (const MapEntity& e : map.entities) {
        if (!isNpcSpawner(e)) {
            continue;
        }
        // rc604: einen Spawner, den G_SpawnGEntityFromSpawnVars wegen "notsingle"
        // oder der Schwierigkeit freigibt (code/game/g_spawn.cpp:1064-1075
        // OpenJK), gibt es nicht - also auch keinen NPC mit seinem Namen.
        if (!spawntBeiSchwierigkeit(e, regelwerkSpielstufe())) {
            continue;
        }
        const std::string* t = e.find("NPC_targetname");
        if (t != nullptr && sameName(*t, name)) {
            return &e;
        }
        if (sameName(e.targetname, name)) {
            return &e;
        }
    }
    return nullptr;
}

// Und die allgemeine Suche: JEDE Entity mit diesem Namen.
//
// affect spricht nicht nur Figuren an. Nachgezaehlt an den 23 Karten aus
// MD_Maps_Ep1/2/4/6: von den 25 aufloesbaren affect-Zielen in den
// mitgelieferten Skripten ist KEIN EINZIGES ein NPC. Es sind func_usable,
// func_static, trigger_multiple, func_breakable, func_door - Tueren,
// Plattformen, und die fliegenden Schiffe der Zwischensequenzen.
//
// Die Engine unterscheidet dabei gar nicht: GetByName() sucht in einer
// Liste ueber ALLE benannten Entities. Vorher fand diese Stelle nur
// NPC-Spawner, und alles andere stand ohne Ort da - also unsichtbar, ohne
// Bahn auf der Karte.
const MapEntity* findNamed(const MapData& map, const std::string& name) {
    for (const MapEntity& e : map.entities) {
        // rc604: eine Entity, die G_SpawnGEntityFromSpawnVars wegen
        // "notsingle" oder der Schwierigkeit freigegeben hat, findet ICARUS
        // nicht (g_spawn.cpp:1096-1101 OpenJK) - affect auf sie bewegt nichts.
        if (e.classname != "worldspawn" && !spawntBeiSchwierigkeit(e, regelwerkSpielstufe())) {
            continue;
        }
        const std::string* t = e.find("NPC_targetname");
        if (t != nullptr && sameName(*t, name)) {
            return &e;
        }
        // script_targetname: der Name, unter dem ICARUS eine Entity kennt
        // (ValidEntity, Q3_Interface.cpp:8096). md_dd_jedi "falcon2" ist ein
        // func_static NUR mit script_targetname - ohne diese Zeile blieb das
        // Raumschiff der Zwischensequenz stehen.
        const std::string* st = e.find("script_targetname");
        if (st != nullptr && sameName(*st, name)) {
            return &e;
        }
        if (sameName(e.targetname, name)) {
            return &e;
        }
    }
    return nullptr;
}

// KAMPF a: SET_FORCE_<Kraft> bzw. SET_FORCE_<Kraft>_LEVEL -> die Kraft (forcePowers_t). Die Stufen gehen in der Engine
// ueber die Reihenfolge der Aufzaehlung (Q3_SetForcePowerLevel( entID, toSet - SET_FORCE_HEAL_LEVEL, ... ),
// Q3_Interface.cpp:9428-9445 OJ): JUMP ist FP_LEVITATION, MINDTRICK FP_TELEPATHY, SIGHT FP_SEE. Movie Duels nennt die
// neuen Kraefte gleich (Q3_Interface.cpp:10201-10282 MD).
bool machtKraftName(const std::string& befehl, std::string& kraft, bool& stufe) {
    static const std::pair<const char*, const char*> kSchalter[] = {
        {"SET_FORCE_HEAL", "FP_HEAL"}, {"SET_FORCE_SPEED", "FP_SPEED"}, {"SET_FORCE_PUSH", "FP_PUSH"},
        {"SET_FORCE_PULL", "FP_PULL"}, {"SET_FORCE_MIND_TRICK", "FP_TELEPATHY"}, {"SET_FORCE_GRIP", "FP_GRIP"},
        {"SET_FORCE_LIGHTNING", "FP_LIGHTNING"}, {"SET_FORCE_SABERTHROW", "FP_SABERTHROW"}, {"SET_FORCE_RAGE", "FP_RAGE"},
        {"SET_FORCE_PROTECT", "FP_PROTECT"}, {"SET_FORCE_ABSORB", "FP_ABSORB"}, {"SET_FORCE_DRAIN", "FP_DRAIN"},
        {"SET_FORCE_DESTRUCTION", "FP_DESTRUCTION"}, {"SET_FORCE_STASIS", "FP_STASIS"}, {"SET_FORCE_GRASP", "FP_GRASP"},
        {"SET_FORCE_REPULSE", "FP_REPULSE"}, {"SET_FORCE_LIGHTNING_STRIKE", "FP_LIGHTNING_STRIKE"},
        {"SET_FORCE_FEAR", "FP_FEAR"}, {"SET_FORCE_DEADLYSIGHT", "FP_DEADLYSIGHT"},
        {"SET_FORCE_PROJECTION", "FP_PROJECTION"}, {"SET_FORCE_BLAST", "FP_BLAST"}};
    static const std::pair<const char*, const char*> kStufen[] = {
        {"SET_FORCE_HEAL_LEVEL", "FP_HEAL"}, {"SET_FORCE_JUMP_LEVEL", "FP_LEVITATION"},
        {"SET_FORCE_SPEED_LEVEL", "FP_SPEED"}, {"SET_FORCE_PUSH_LEVEL", "FP_PUSH"}, {"SET_FORCE_PULL_LEVEL", "FP_PULL"},
        {"SET_FORCE_MINDTRICK_LEVEL", "FP_TELEPATHY"}, {"SET_FORCE_GRIP_LEVEL", "FP_GRIP"},
        {"SET_FORCE_LIGHTNING_LEVEL", "FP_LIGHTNING"}, {"SET_FORCE_RAGE_LEVEL", "FP_RAGE"},
        {"SET_FORCE_PROTECT_LEVEL", "FP_PROTECT"}, {"SET_FORCE_ABSORB_LEVEL", "FP_ABSORB"},
        {"SET_FORCE_DRAIN_LEVEL", "FP_DRAIN"}, {"SET_FORCE_SIGHT_LEVEL", "FP_SEE"}};
    for (const auto& [b, k] : kSchalter) {
        if (befehl == b) {
            kraft = k;
            stufe = false;
            return true;
        }
    }
    for (const auto& [b, k] : kStufen) {
        if (befehl == b) {
            kraft = k;
            stufe = true;
            return true;
        }
    }
    return false;
}

// Der Wert eines set-Befehls: set ( "SET_X", wert )
const std::string* setValue(const Node& n, const char* type) {
    if (n.name != "set" || n.args.size() < 2) {
        return nullptr;
    }
    if (n.args[0].text != type) {
        return nullptr;
    }
    return &n.args[1].text;
}

// --- Paket bewegung (rc601): Namen so suchen, wie die Engine sie findet ----
//
// Diese Klassen gibt das Spiel gleich beim Laden wieder frei, und G_Find
// ueberspringt freie Entities (g_utils.cpp:516, PInUse). Ein SET_NAVGOAL,
// SET_WATCHTARGET oder SET_VIEWTARGET auf sie findet im Spiel NICHTS:
//
//   waypoint, waypoint_small   G_FreeEntity in SP_waypoint/_small (g_nav.cpp:197, 238)
//   waypoint_navgoal           G_FreeEntity nach TAG_Add (g_nav.cpp:283) - als
//                              TAG fuer SET_NAVGOAL aber da
//   ref_tag                    G_FreeEntity nach TAG_Add (g_ref.cpp:400) - ebenso
//   info_null                  nach START_TIME_REMOVE_ENTS = 300 ms (g_misc.cpp:50-62)
bool imSpielFreigegeben(const MapEntity& e) {
    const std::string& k = e.classname;
    return k == "waypoint" || k == "waypoint_small" || k.rfind("waypoint_navgoal", 0) == 0 || k == "ref_tag" ||
           k == "info_null";
}

// G_Find( NULL, FOFS(targetname), name ): die erste Entity im Spiel mit diesem
// targetname, ohne Gross/klein (Q_stricmp), ein leerer Name findet nichts.
// Eine Figur traegt den NPC_targetname ihres Spawners als targetname
// (NPC_spawn.cpp, newent->targetname), der Spieler heisst "player"
// (g_client.cpp). istFigur: das Ziel ist ein NPC oder der Spieler.
bool findeImSpiel(const MapData& map, const std::string& name, float out[3], bool* istFigur) {
    if (istFigur != nullptr) { *istFigur = false; }
    if (name.empty()) {
        return false;
    }
    // rc604 jk2: in Jedi Outcast heisst der Spieler "kyle" (targetname und
    // script_targetname, codeJK2/game/g_client.cpp:1620) - und er ist
    // Entity 0, G_Find findet ihn vor jeder anderen.
    if (regelwerkJediOutcast() && sameName(name, "kyle")) {
        for (const MapEntity& e : map.entities) {
            if (e.classname == "info_player_start" && !e.origin.empty()) {
                readVec(e.origin, out);
                if (istFigur != nullptr) { *istFigur = true; }
                return true;
            }
        }
    }
    for (const MapEntity& e : map.entities) {
        if (e.origin.empty() || imSpielFreigegeben(e) || e.targetname.empty() || !sameName(e.targetname, name)) {
            continue;
        }
        readVec(e.origin, out);
        return true;
    }
    for (const MapEntity& e : map.entities) {
        if (e.origin.empty() || !isNpcSpawner(e)) {
            continue;
        }
        const std::string* n = e.find("NPC_targetname");
        if (n != nullptr && sameName(*n, name)) {
            readVec(e.origin, out);
            if (istFigur != nullptr) { *istFigur = true; }
            return true;
        }
    }
    if (sameName(name, "player")) {
        for (const MapEntity& e : map.entities) {
            if (e.classname == "info_player_start" && !e.origin.empty()) {
                readVec(e.origin, out);
                if (istFigur != nullptr) { *istFigur = true; }
                return true;
            }
        }
    }
    return false;
}

}  // namespace

const Actor* Scene::find(const std::string& name) const {
    for (const Actor& a : actors) {
        if (a.name == name) {
            return &a;
        }
    }
    return nullptr;
}

// --- rc601 (bewegung, Wege): Ort auf einem WalkTo-Stueck --------------------
// --- rc605 (Ende): PM_TorsoAnimation fuer NPCs mit Waffe -------------------
//
// Ein NPC ohne Feind steht in WEAPON_IDLE: NPC_Think setzt READY -> IDLE, solange
// er keinen Feind hat (NPC.cpp:2239-2249 OpenJK, NPC.cpp:2101-2111 MD,
// codeJK2/game/NPC.cpp:1860-1870); Q3_SetWeapon setzt READY, das naechste
// Denkbild wieder IDLE. Den Oberkoerper waehlt dann der Zweig WEAPON_IDLE von
// PM_TorsoAnimation (code/game/bg_panimate.cpp:6116-6416 OpenJK; bg_panimate.cpp:
// 11340-13205 MD mit g_ActivateAnimationStyle 0 und cg.renderingThirdPerson -
// cg_thirdPerson ist "1", cg_view.cpp:3080-3175 MD; codeJK2/game/bg_panimate.cpp:
// 3430-3694), ohne weaponBusy (kein Schuss, kein weaponTime, nicht geduckt) und
// ohne BUTTON_BLOCK. Rueckgabe: der Name der Oberkoerperanimation, leer = der
// Oberkoerper folgt den Beinen (auch, wo die Engine ihn unveraendert laesst:
// PM_InSpecialJump, CLASS_RANCOR mit WP_MELEE). Steht der Name nicht in der .cfg
// der Figur, tut PM_SetAnim nichts - die Ansicht folgt dann ebenfalls den Beinen.
namespace {
// Q_stricmp gegen ein Literal, ohne ein std::string anzulegen: Actor::at laeuft
// je Figur viele Male im Bild, und sameName(a, "...") baute fuer jeden der rund
// 80 Namen eine Zeichenkette (meist laenger als der SSO-Puffer, also je eine
// Speicheranforderung) - das kostete im zweiten Durchgang von md_am/intro2_sith
// rund 3 ms je Bild.
bool torsoGleich(const std::string& a, const char* n) {
    const std::size_t len = std::strlen(n);
    if (a.size() != len) { return false; }
    for (std::size_t i = 0; i < len; ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(n[i]))) { return false; }
    }
    return true;
}
bool torsoIn(const std::string& a, std::initializer_list<const char*> namen) {
    for (const char* n : namen) {
        if (torsoGleich(a, n)) { return true; }
    }
    return false;
}
// PM_WalkingAnim / PM_RunningAnim / PM_JumpingAnim (code/game/bg_pmove.cpp:6927-6965,
// 6828-6850 OpenJK; bg_pmove.cpp:10330-10530, 10189-10230 MD). PM_SwimmingAnim:
// Schwimmen gibt es in der Vorschau nicht.
bool torsoGehAnim(const std::string& a, bool md) {
    if (torsoIn(a, {"BOTH_WALK1", "BOTH_WALK2", "BOTH_WALK_STAFF", "BOTH_WALK_DUAL", "BOTH_WALK5", "BOTH_WALK6", "BOTH_WALK7",
                    "BOTH_WALKBACK1", "BOTH_WALKBACK2", "BOTH_WALKBACK_STAFF", "BOTH_WALKBACK_DUAL"})) {
        return true;
    }
    if (!md) { return false; }
    // Movie Duels: dieselben mit Figuren-Endungen und die Waffen-Gehanimationen.
    return a.size() > 9 && (a.rfind("BOTH_WALK", 0) == 0 || a == "BOTH_MENUIDLE1");
}
bool torsoLaufAnim(const std::string& a, bool md) {
    if (torsoIn(a, {"BOTH_RUN1", "BOTH_RUN2", "BOTH_RUN4", "BOTH_RUN_STAFF", "BOTH_RUN_DUAL", "BOTH_RUNBACK1", "BOTH_RUNBACK2",
                    "BOTH_RUNBACK_STAFF", "BOTH_RUN1START", "BOTH_RUN1STOP", "BOTH_RUNSTRAFE_LEFT1", "BOTH_RUNSTRAFE_RIGHT1"})) {
        return true;
    }
    if (!md) { return false; }
    return a.rfind("BOTH_RUN", 0) == 0 || a.rfind("BOTH_SPRINT", 0) == 0 || a.rfind("BOTH_JOG_", 0) == 0;
}
bool torsoSprungAnim(const std::string& a, bool md) {
    if (torsoIn(a, {"BOTH_JUMP1", "BOTH_INAIR1", "BOTH_LAND1", "BOTH_LAND2", "BOTH_JUMPBACK1", "BOTH_INAIRBACK1", "BOTH_LANDBACK1",
                    "BOTH_JUMPLEFT1", "BOTH_INAIRLEFT1", "BOTH_LANDLEFT1", "BOTH_JUMPRIGHT1", "BOTH_INAIRRIGHT1", "BOTH_LANDRIGHT1"})) {
        return true;
    }
    if (!md) { return false; }
    return a.rfind("BOTH_JUMP1_", 0) == 0 || a.rfind("BOTH_INAIR1_", 0) == 0 || a.rfind("BOTH_LAND1_", 0) == 0 ||
           a == "BOTH_INAIRLEFT1_GALEN" || a == "BOTH_INAIRRIGHT1_GALEN";
}
}  // namespace

std::string npcWaffenTorso(const std::string& waffe, const std::string& beine, const std::string& klasse, bool zweiPistolen,
                           bool gehTaste, bool geduckt, bool spieler) {
    const bool md = navMovieDuelsRegeln();
    const bool jk2 = regelwerkJediOutcast();
    if (waffe.empty() || torsoIn(waffe, {"WP_NONE", "WP_SABER"})) { return {}; }
    const auto ist = [&waffe](std::initializer_list<const char*> namen) { return torsoIn(waffe, namen); };
    const bool bewegt = torsoGehAnim(beine, md) || torsoLaufAnim(beine, md) || torsoSprungAnim(beine, md);
    // Die Beinanimationen, denen der Oberkoerper in WEAPON_IDLE immer folgt.
    if (torsoIn(beine, {"BOTH_GUARD_LOOKAROUND1", "BOTH_GUARD_IDLE1", "BOTH_STAND1IDLE1", "BOTH_STAND2IDLE1", "BOTH_STAND2IDLE2",
                        "BOTH_STAND3IDLE1", "BOTH_STAND5IDLE1", "BOTH_STAND2TO4", "BOTH_STAND4TO2", "BOTH_STAND4"}) ||
        (jk2 && torsoGleich(beine, "BOTH_STAND4IDLE1"))) {
        return {};
    }
    if (md && (torsoIn(beine, {"BOTH_GUARD_IDLE1_BDROID", "BOTH_GUARD_IDLE1_JANGO"}))) { return "BOTH_GUARD_IDLE1"; }
    if (md && torsoIn(beine, {"BOTH_STAND1IDLE1_YODA", "BOTH_STAND1IDLE1_VADER", "BOTH_STAND1IDLE1_GALEN", "BOTH_STAND1IDLE1_JANGO",
                              "BOTH_STAND1IDLE1_BDROID", "BOTH_STAND1IDLE1_CAL", "BOTH_STAND1IDLE1_GRIEV", "BOTH_STAND1IDLE1_PAL",
                              "BOTH_STAND1IDLE1_MAUL", "BOTH_STAND9IDLE1", "BOTH_STAND9IDLE1_ANI", "BOTH_STAND9IDLE1_MD",
                              "BOTH_STAND_SABER_ON_IDLE", "BOTH_STAND_SABER_ON_IDLE_GRIEV", "BOTH_STAND_SABER_ON_IDLE_MD",
                              "BOTH_STAND_SABER_ON_IDLE_DUELS", "BOTH_STAND_SABER_ON_IDLE_STAFF", "BOTH_STAND2IDLE1_ANI",
                              "BOTH_STAND2IDLE1_VADER", "BOTH_STAND2IDLE1_GALEN", "BOTH_STAND2IDLE1_MD", "BOTH_STAND2IDLE1_LUKE",
                              "BOTH_STAND2IDLE1_GON", "BOTH_STAND2IDLE1_MACE", "BOTH_STAND2IDLE1_OBI", "BOTH_STAND2IDLE1_KOTOR",
                              "BOTH_STAND2IDLE1_DF2", "BOTH_STAND2IDLE1_OBI3", "BOTH_STAND2IDLE1_REN", "BOTH_STAND2IDLE1_REY",
                              "BOTH_STAND2IDLE1_CAL", "BOTH_STAND2IDLE1_PAL", "BOTH_STAND2IDLE1_BEN", "BOTH_STAND3IDLE1_BDROID",
                              "BOTH_STAND3IDLE1_JANGO", "BOTH_MENUIDLE1", "BOTH_STANDYODAIDLE_STICK", "BOTH_STANDYODAIDLE_STICK_YODA",
                              "TORSO_WEAPONIDLE2", "TORSO_WEAPONIDLE2_JANGO", "TORSO_WEAPONIDLE2_REB", "TORSO_WEAPONIDLE2_CLO",
                              "TORSO_WEAPONIDLE2P", "TORSO_WEAPONIDLE2P_JANGO", "TORSO_WEAPONIDLE3", "TORSO_WEAPONIDLE3_BDROID",
                              "TORSO_WEAPONIDLE4", "TORSO_WEAPONIDLE4_BDROID", "BOTH_STANCE_MINIGUN", "BOTH_STANCE_READY_MINIGUN_IDLE"})) {
        return {};
    }
    if (md) {
        // !weaponBusy && (PM_RunningAnim && Spieler) || PM_JumpingAnim || PM_SwimmingAnim
        if (torsoSprungAnim(beine, true) || (spieler && torsoLaufAnim(beine, true))) { return {}; }
        if (ist({"WP_BRYAR_PISTOL", "WP_SBD_BLASTER", "WP_JAWA", "WP_BLASTER_PISTOL", "WP_REY", "WP_JANGO", "WP_CLONEPISTOL",
                 "WP_DUAL_PISTOL", "WP_DUAL_CLONEPISTOL", "WP_REBELBLASTER"})) {
            if (zweiPistolen) { return gehTaste ? "TORSO_WEAPONIDLE2P" : "TORSO_WEAPONIDLE2"; }
            return "TORSO_WEAPONREST2";
        }
        if (ist({"WP_DROIDEKA"})) {
            if (bewegt) { return {}; }
            return zweiPistolen ? "BOTH_READY_DUAL" : "TORSO_WEAPONIDLE2";
        }
        if (ist({"WP_MELEE"})) {
            if (bewegt) { return {}; }
            if (torsoGleich(klasse, "CLASS_RANCOR")) { return {}; }
            const bool droide = torsoIn(klasse, {"CLASS_PROBE", "CLASS_SEEKER", "CLASS_INTERROGATOR", "CLASS_SENTRY", "CLASS_REMOTE"});
            if (torsoGleich(klasse, "CLASS_YODA")) { return "BOTH_STANDYODA_STICK"; }
            if (droide) { return "BOTH_STAND1"; }
            return geduckt ? "BOTH_STAND6" : "BOTH_MD_CIN_1";
        }
        if (ist({"WP_TUSKEN_STAFF"})) { return bewegt ? std::string{} : std::string("BOTH_STAND3"); }
        if (ist({"WP_BLASTER", "WP_THEFIRSTORDER", "WP_BOBA", "WP_REBELRIFLE", "WP_CLONECARBINE", "WP_BATTLEDROID", "WP_CLONECOMMANDO"})) {
            return gehTaste ? "TORSO_WEAPONIDLE3" : "TORSO_WEAPONREST3";
        }
        if (ist({"WP_REPEATER"}) && torsoGleich(klasse, "CLASS_GALAKMECH")) { return "TORSO_WEAPONIDLE1"; }   // ohne alt_fire
        if (ist({"WP_TUSKEN_RIFLE"})) { return "TORSO_WEAPONREADY4"; }
        if (ist({"WP_BOT_LASER"})) { return "TORSO_WEAPONIDLE2"; }
        if (ist({"WP_THERMAL", "WP_TRIP_MINE", "WP_DET_PACK"})) { return bewegt ? std::string{} : std::string("BOTH_STAND9"); }
        // WP_NOGHRI_STICK, WP_STUN_BATON, WP_BOWCASTER, WP_CLONERIFLE, WP_ROCKET_LAUNCHER,
        // WP_CONCUSSION, WP_DEMP2, WP_Z6_ROTARY_CANNON, WP_FLECHETTE, WP_REPEATER,
        // WP_DISRUPTOR und default (ein NPC geht nie in die Beine-Regel des Spielers).
        return "TORSO_WEAPONIDLE3";
    }
    // OpenJK und Jedi Outcast: "running w/1-handed or light 2-handed weapon uses
    // full-body anim" - fuer einen NPC Laufen, Springen, Schwimmen (Gehen nur
    // der Spieler), ausser mit den schweren Waffen.
    const bool schwer = jk2 ? ist({"WP_BOWCASTER", "WP_REPEATER", "WP_FLECHETTE", "WP_ROCKET_LAUNCHER"})
                            : ist({"WP_BOWCASTER", "WP_REPEATER", "WP_FLECHETTE", "WP_ROCKET_LAUNCHER", "WP_CONCUSSION"});
    if (!schwer && (torsoLaufAnim(beine, false) || torsoSprungAnim(beine, false) || (spieler && torsoGehAnim(beine, false)))) { return {}; }
    if (ist({"WP_BRYAR_PISTOL"})) { return bewegt ? std::string{} : std::string("TORSO_WEAPONIDLE2"); }
    if (ist({"WP_BLASTER_PISTOL"})) {
        if (bewegt) { return {}; }
        return (!jk2 && zweiPistolen) ? "BOTH_STAND1" : "TORSO_WEAPONIDLE2";
    }
    if (ist({"WP_MELEE"})) {
        if (bewegt) { return {}; }
        if (!jk2 && torsoGleich(klasse, "CLASS_RANCOR")) { return {}; }
        const bool droide = torsoIn(klasse, {"CLASS_PROBE", "CLASS_SEEKER", "CLASS_INTERROGATOR", "CLASS_SENTRY", "CLASS_REMOTE"});
        return droide ? "BOTH_STAND1" : "BOTH_STAND6";
    }
    if (!jk2 && ist({"WP_TUSKEN_STAFF"})) { return bewegt ? std::string{} : std::string("BOTH_STAND3"); }
    if (ist({"WP_DISRUPTOR"}) || (!jk2 && ist({"WP_TUSKEN_RIFLE"}))) { return "TORSO_WEAPONREADY3"; }
    if (ist({"WP_BOT_LASER"})) { return "TORSO_WEAPONIDLE2"; }
    if (ist({"WP_THERMAL", "WP_TRIP_MINE", "WP_DET_PACK"})) { return bewegt ? std::string{} : std::string("BOTH_STAND1"); }
    if (ist({"WP_REPEATER"}) && torsoGleich(klasse, "CLASS_GALAKMECH")) { return "TORSO_WEAPONIDLE1"; }   // ohne alt_fire
    // WP_BLASTER, WP_NOGHRI_STICK, WP_REPEATER und default.
    return "TORSO_WEAPONIDLE3";
}

void szeneEndetBei(Scene& s, double ms) {
    for (Actor& a : s.actors) {
        a.steps.erase(std::remove_if(a.steps.begin(), a.steps.end(), [ms](const ActorStep& st) { return st.startMs > ms + 1e-6; }),
                      a.steps.end());
        for (ActorStep& w : a.steps) {
            if (w.kind != ActorStep::Kind::WalkTo || !(w.endMs > ms)) { continue; }
            wegOrtBei(w, ms, w.to);
            w.endMs = ms;
            w.teilweg = true;
            if (w.ankunftMs > ms) { w.ankunftMs = -1.0; }
        }
    }
    s.durationMs = std::min(s.durationMs, ms);
}

void wegOrtBei(const ActorStep& st, double t, float out[3]) {
    if (st.lauf) {
        const double tt = std::clamp(t, st.startMs, std::max(st.startMs, st.endMs));
        const NavVec p = ortBei(*st.lauf, tt);
        for (int k = 0; k < 3; ++k) { out[k] = p[static_cast<std::size_t>(k)]; }
        return;
    }
    const double span = st.endMs - st.startMs;
    const double f = (span <= 0.0) ? 1.0 : std::min(1.0, (t - st.startMs) / span);
    const auto ff = static_cast<float>(f);
    for (int k = 0; k < 3; ++k) {
        out[k] = st.from[k] + (st.to[k] - st.from[k]) * ff;
    }
}

bool wegBewegtBei(const ActorStep& st, double t) {
    if (!(t < st.endMs)) { return false; }
    if (!st.lauf) { return t >= st.startMs; }
    // Das Denkbild, dessen Pmove die Figur nach t bringt.
    for (const LaufTakt& k : st.lauf->takte) {
        if (k.t >= t) { return k.bewegt; }
    }
    return false;
}

// G_TouchTriggersLerped (g_active.cpp:1358-1453 OpenJK, :1706 MD; gerufen aus ClientThink_real, :5467 OpenJK) prueft nur
// noclip und STAT_HEALTH: ein toter Client beruehrt nur trigger_teleport mit TTSF_DEAD_OK, ein toter NPC gar nichts.
// SET_INVISIBLE (Q3_SetInvisible, Q3_Interface.cpp:2901: EF_NODRAW, contents 0) und der Spieler in der Skriptkamera
// (nur das cgame verbirgt ihn, kameraVerborgen) beruehren Felder weiter. Was es (noch) nicht gibt, beruehrt nichts:
// vor NPC_Begin (erscheintMs), nach G_FreeEntity (removed) und ein NPC_type ohne .npc (nieGespawnt).
bool beruehrtFelder(const Actor& a, const ActorState& st, double ms) {
    if (st.removed || a.nieGespawnt) {
        return false;
    }
    if (a.erscheintMs >= 0.0 && ms < a.erscheintMs) {
        return false;
    }
    return !(a.getoetetMs >= 0.0 && ms >= a.getoetetMs);
}

void rittePlanen(std::vector<Actor>& figuren, std::vector<RittBenutzung> benutzt) {
    for (Actor& f : figuren) { f.ritte.clear(); }
    std::stable_sort(benutzt.begin(), benutzt.end(), [](const RittBenutzung& x, const RittBenutzung& y) { return x.ms < y.ms; });
    const auto suche = [&figuren](const std::string& n) {
        for (std::size_t i = 0; i < figuren.size(); ++i) {
            if (sameName(figuren[i].name, n)) { return i; }
        }
        return figuren.size();
    };
    const auto offen = [&figuren](std::size_t reiter) -> Actor::Ritt* {
        Actor& r = figuren[reiter];
        return !r.ritte.empty() && r.ritte.back().bisMs < 0.0 ? &r.ritte.back() : nullptr;
    };
    for (const RittBenutzung& b : benutzt) {
        const std::size_t v = suche(b.ziel);
        if (v >= figuren.size() || !figuren[v].fahrzeug.da) { continue; }
        const std::size_t r = suche(b.wer);
        if (r >= figuren.size()) { continue; }
        if (r == v) {   // "if I used myself, eject everyone on me"
            for (std::size_t i = 0; i < figuren.size(); ++i) {
                Actor::Ritt* o = offen(i);
                if (o != nullptr && o->fahrzeug == v) { o->bisMs = b.ms; }
            }
            continue;
        }
        if (Actor::Ritt* o = offen(r); o != nullptr) {
            if (o->fahrzeug == v) { o->bisMs = b.ms; }   // "already riding this vehicle, eject him"
            continue;                                    // "already in a vehicle": Board lehnt ab
        }
        if (figuren[v].getoetetMs >= 0.0 && b.ms >= figuren[v].getoetetMs) { continue; }   // parent->health <= 0
        std::size_t fahrer = figuren.size();
        for (std::size_t i = 0; i < figuren.size(); ++i) {
            const Actor::Ritt* o = offen(i);
            if (o != nullptr && o->fahrzeug == v) { fahrer = i; }
        }
        if (fahrer < figuren.size()) {
            if (!figuren[r].echterSpieler) { continue; }    // "We're full, sorry..."
            offen(fahrer)->bisMs = b.ms;
        }
        Actor::Ritt neu;
        neu.fahrzeug = v;
        neu.abMs = b.ms;
        const ActorState sv = figuren[v].at(b.ms);
        const ActorState sr = figuren[r].at(b.ms);
        neu.boarding = boardingSeite(sv.angles[1], sv.pos, sr.pos);
        figuren[r].ritte.push_back(neu);
    }
}

int boardingSeite(float fahrzeugGier, const float fahrzeugOrt[3], const float figurOrt[3]) noexcept {
    float d[2] = {figurOrt[0] - fahrzeugOrt[0], figurOrt[1] - fahrzeugOrt[1]};
    const float l = std::sqrt(d[0] * d[0] + d[1] * d[1]);
    if (l > 0.0F) {
        d[0] /= l;
        d[1] /= l;
    }
    // AngleVectors(0 gier 0, NULL, right, NULL): right = (sin gier, -cos gier, 0)
    const float w = fahrzeugGier * 3.14159265F / 180.0F;
    const float punkt = d[0] * std::sin(w) - d[1] * std::cos(w);
    if (punkt >= 0.5F) { return -2; }
    if (punkt <= -0.5F) { return -1; }
    return -3;
}

std::string reiterAufsteigen(const std::string& fahrzeugTyp, int boarding) {
    if (fahrzeugTyp == "VH_SPEEDER") {
        return boarding == -1 ? "BOTH_VS_MOUNT_L" : boarding == -2 ? "BOTH_VS_MOUNT_R" : "BOTH_VS_MOUNTJUMP_L";
    }
    if (fahrzeugTyp == "VH_ANIMAL") {
        return boarding == -1 ? "BOTH_VT_MOUNT_L" : boarding == -2 ? "BOTH_VT_MOUNT_R" : "BOTH_VT_MOUNT_B";
    }
    return {};
}

namespace {
// "Compute The Weapon Pose": OpenJK nur WP_BLASTER (SpeederNPC.cpp OJ 900, AnimalNPC.cpp OJ 853), Movie Duels die
// Liste von PM_WeaponOkOnVehicle mit seinen eigenen Gewehren (SpeederNPC.cpp MD 976-998, AnimalNPC.cpp MD 750-774).
bool reiterGewehr(const std::string& waffe, bool movieDuels) {
    if (!movieDuels) { return waffe == "WP_BLASTER"; }
    static const char* const kListe[] = {"WP_BLASTER_PISTOL", "WP_BLASTER",       "WP_BRYAR_PISTOL", "WP_BOWCASTER",
                                         "WP_REPEATER",       "WP_DEMP2",         "WP_FLECHETTE",    "WP_BATTLEDROID",
                                         "WP_THEFIRSTORDER",  "WP_CLONECARBINE",  "WP_REBELBLASTER", "WP_CLONERIFLE",
                                         "WP_CLONECOMMANDO",  "WP_Z6_ROTARY_CANNON", "WP_REBELRIFLE", "WP_REY",
                                         "WP_JANGO",          "WP_BOBA",          "WP_CLONEPISTOL",  "WP_DUAL_CLONEPISTOL",
                                         "WP_DUAL_PISTOL"};
    for (const char* w : kListe) {
        if (waffe == w) { return true; }
    }
    return false;
}
}  // namespace

std::string reiterLeerlauf(const std::string& fahrzeugTyp, const std::string& waffe, bool movieDuels) {
    const bool tier = fahrzeugTyp == "VH_ANIMAL";
    const std::string w = fahrzeugTyp == "VH_SPEEDER" ? "BOTH_VS_IDLE" : tier ? "BOTH_VT_IDLE" : "";
    if (w.empty()) { return w; }
    if (reiterGewehr(waffe, movieDuels)) { return w + "_G"; }   // WPOSE_BLASTER
    if (waffe == "WP_SABER") { return w + "_SR"; }              // WPOSE_SABERRIGHT: VEH_SABERINLEFTHAND ist aus
    // WPOSE_NONE: das Tier im Stand BOTH_VT_IDLE1 (AnimalNPC.cpp OJ 972, MD 903), der Speeder BOTH_VS_IDLE.
    return tier ? w + "1" : w;
}

std::string reiterWaffe(const std::string& fahrzeugTyp, int haende, const std::string& waffe, bool saberAn, bool spieler,
                        bool aufgestiegen, bool movieDuels) {
    const bool reittier = fahrzeugTyp == "VH_ANIMAL" || fahrzeugTyp == "VH_SPEEDER";
    std::string w = waffe;
    if (haende == 2) {
        if (movieDuels && spieler) { w = "WP_NONE"; }   // "Riding means you get WP_NONE"
        const bool erlaubt = w == "WP_SABER" || w == "WP_BLASTER" ||
                             (movieDuels && (w == "WP_BLASTER_PISTOL" || w == "WP_BRYAR_PISTOL" || w == "WP_BOWCASTER" ||
                                             w == "WP_REPEATER" || w == "WP_DEMP2" || w == "WP_FLECHETTE"));
        if (!erlaubt || !reittier) { w = "WP_NONE"; }
    }
    if (aufgestiegen && reittier && w == "WP_SABER" && !saberAn) { w = "WP_NONE"; }
    return w;
}

bool Actor::inVorschauVerborgen(double ms) const {
    for (const auto& [von, bis] : vorschauVerborgen) {
        if (ms >= von && (bis < 0.0 || ms < bis)) { return true; }
    }
    return false;
}

std::vector<std::pair<double, double>> spielerVorschauSpannen(const std::vector<std::pair<double, double>>& kamera,
                                                              const std::vector<ActorStep>& schritte) {
    std::vector<std::pair<double, double>> aus;
    const auto abschnitt = [&](double von, double bis) {
        if (bis >= 0.0 && bis <= von) { return; }
        for (const ActorStep& st : schritte) {
            if (st.path.empty() && st.fremd.empty()) { continue; }   // nicht aus dem Skript
            const bool beginntDavor = bis >= 0.0 && st.startMs >= bis;
            const bool endetDavor = st.startMs < von && std::max(st.endMs, st.startMs) <= von;
            if (!beginntDavor && !endetDavor) { return; }
        }
        aus.emplace_back(von, bis);
    };
    double ab = 0.0;
    for (const auto& [von, bis] : kamera) {
        abschnitt(ab, von);
        if (bis < 0.0) { return aus; }
        ab = bis;
    }
    abschnitt(ab, -1.0);
    return aus;
}

ActorState Actor::at(double ms) const {
    ActorState st;
    for (int k = 0; k < 3; ++k) {
        st.pos[k] = start[k];
        st.angles[k] = startAngles[k];
    }
    // Ohne Angaben steht die Figur.
    st.animation = "BOTH_STAND1";
    // Die Ausstattung beim Spawnen - siehe ausstattungBeimSpawnen.
    st.waffe = startWaffe;
    st.hatSaber = startHatSaber;
    st.dualSabers = startDual;
    st.saber = startSaber;
    st.hand = startHand;

    // --- Die Anim-Timer der Engine -----------------------------------------
    //
    // ICARUS setzt Animationen mit SETANIM_FLAG_RESTART|HOLD|OVERRIDE
    // (Q3_Interface.cpp:1957). HOLD stellt den Timer auf die Laenge der
    // Animation (bg_panimate.cpp:4721); SET_ANIM_HOLDTIME stellt ihn neu,
    // -1 heisst nie (Q3_Interface.cpp:2060). Laeuft der Timer der Beine ab,
    // setzt PM_Footsteps die Grundhaltung (bg_pmove.cpp:8165, 100 ms
    // Blende); der Oberkoerper folgt dann den Beinen.
    //
    // Vorher gab es diese Timer nicht: eine Geste ohne HOLDTIME fror in
    // ihrer Endstellung ein, statt zurueck in den Stand zu blenden.
    constexpr double kNie = 1e300;
    double beineBis = -1.0;   // -1: keine Skriptanimation auf den Beinen
    double torsoBis = -1.0;
    double gehEnde = 0.0;
    // Ist der Timer der Beine BEKANNT (Laenge aus der .cfg oder HOLDTIME)?
    // Ohne Skelett gibt es keine Laenge; dann bleibt es beim alten
    // Verhalten: ein Weg loest eine vorher gesetzte Animation ab.
    bool beineFest = false;
    double beineAbMs = -1.0;             // Start der letzten Beinanimation
    double waffeSeit = 0.0;              // rc605 (Ende): die letzte Waffe kam hier (npcWaffenTorso)
    // rc601 (bewegung, Durchsicht 2): seit wann BS_NOCLIP gilt (-1: nicht).
    double noclipAb = -1.0;
    // Pruefung 2: seit wann SET_CROUCHED gilt (SCF_CROUCHED), -1: nicht.
    double hockAb = -1.0;
    const ActorStep* weg = nullptr;      // der Weg, auf dem die Figur gerade ist
    // Reihenfolge im Skript: bei gleicher Zeit gewinnt, was spaeter steht.
    std::ptrdiff_t beineNr = -1;
    std::ptrdiff_t wegNr = -1;
    const auto dauer = [this](const std::string& n) {
        const auto it = animDauerMs.find(n);
        return (it == animDauerMs.end()) ? kNie : it->second;
    };
    // Laeuft gerade eine ROFF-Bahn auf dieser Figur? Dann dreht sie sich
    // nicht zum Watchtarget: NPC_UpdateAngles steht nur im Zweig OHNE
    // Bahn (NPC.cpp:2380 ff.) - die Winkel kommen allein aus G_Roff.
    bool roffFigurLaeuft = false;
    // --- rc601 (bewegung): Drehen wie NPC_UpdateAngles --------------------
    //
    // Fuer einen NPC (nicht den Spieler selbst, keine Tuer) wird der
    // Gierwinkel nicht mehr je Schritt geraten, sondern nach der Schleife
    // aus den Ereignissen gerechnet - siehe dort. Die Schleife sammelt sie
    // nur, dazu die Schritte, die den Ort aendern.
    const bool npcFigur = !npcType.empty() && !echterSpieler && brushModel <= 0;
    enum class GierArt : std::uint8_t { Sprung, Wunsch, Rate, Weg, WatchAn, WatchAus, Verhalten, Ort, RoffEnde, Waffe };
    struct GierEreignis {
        double t = 0.0;
        GierArt art = GierArt::Sprung;
        float wert = 0.0F;
        const ActorStep* step = nullptr;
    };
    std::vector<GierEreignis> gierEreignisse;
    std::vector<const ActorStep*> ortsSchritte;

    for (const ActorStep& step : steps) {
        if (step.startMs > ms) {
            break;   // die Schritte stehen in Reihenfolge
        }
        switch (step.kind) {
            case ActorStep::Kind::Teleport:
                for (int k = 0; k < 3; ++k) {
                    st.pos[k] = step.to[k];
                }
                // rc601 (bewegung): ein Sprung beendet das Gehen auf dem alten
                // Weg. Vorher blieben moving und weg stehen, und die Figur
                // lief am neuen Ort auf der Stelle weiter ("Laufband"), bis
                // der alte Weg zu Ende gewesen waere. Laeuft sie vom neuen Ort
                // weiter, folgt ein eigener WalkTo zur selben Zeit.
                st.moving = false;
                weg = nullptr;
                gehEnde = std::min(gehEnde, step.startMs);
                if (npcFigur) {
                    ortsSchritte.push_back(&step);
                    gierEreignisse.push_back({step.startMs, GierArt::Ort, 0.0F, &step});
                }
                break;
            case ActorStep::Kind::WalkTo: {
                // rc601 (bewegung, Wege): aus der Bahn je Denkbild, sonst linear.
                wegOrtBei(step, ms, st.pos);
                if (step.nurOrt) { break; }   // rc608 Teil 5: die Leiche
                // Beim Gehen schaut die Figur in Laufrichtung - so macht es
                // die Engine auch, solange kein SET_LOOK_TARGET gesetzt ist.
                gehEnde = step.endMs;
                wegNr = &step - steps.data();
                // Gedreht wird nach der Schleife (rc601): desiredYaw wird die
                // Laufrichtung (STEER::DeActivate, g_navigator.cpp:4152), und
                // NPC_UpdateAngles dreht mit der Drehrate dorthin.
                if (npcFigur) {
                    ortsSchritte.push_back(&step);
                    gierEreignisse.push_back({step.startMs, GierArt::Weg, 0.0F, &step});
                }
                // rc601 (bewegung, Wege): die Beine gehen, solange STEER
                // eine Bewegung befiehlt (ucmd.forwardmove/rightmove) - nicht
                // beim Ausrollen nach der Ankunft und nicht in einem
                // Stop-Denkbild.
                st.moving = wegBewegtBei(step, ms);
                // Die Laufanimation waehlt erst der Abschnitt nach der
                // Schleife - sie haengt am Anim-Timer (siehe dort).
                weg = st.moving ? &step : nullptr;
                break;
            }
            case ActorStep::Kind::Face:
                for (int k = 0; k < 3; ++k) {
                    st.angles[k] = step.to[k];
                }
                // rc601 (bewegung): bei einem NPC ein Sprung des Gierwinkels
                // (SetClientViewAngle) und zugleich desiredYaw (Q3_SetDYaw,
                // Q3_Interface.cpp:1286-1291) - weiter nach der Schleife.
                if (npcFigur) {
                    gierEreignisse.push_back({step.startMs, GierArt::Sprung, step.to[1], &step});
                }
                break;
            case ActorStep::Kind::Glide:
            case ActorStep::Kind::Turn: {
                // rc601 (bewegung): Lerp2Pos/Lerp2Angles lehnen jeden client
                // ab ("NOT a mover") - auf einer Figur tut move/rotate nichts.
                if (npcFigur || echterSpieler) {
                    break;
                }
                const double span = step.endMs - step.startMs;
                const double t = (span <= 0.0)
                                     ? 1.0
                                     : std::min(1.0, (ms - step.startMs) / span);
                // Der Verlauf der Engine, nicht der gleichmaessige.
                //
                // Gemeldet: "wenn er sich laut Skript drehen soll, passiert
                // das bei uns instant statt wie in der Engine mit
                // Transition."
                //
                // Q3_Interface.cpp setzt bei rotate TR_NONLINEAR_STOP, und
                // bg_misc.cpp rechnet dafuer sin(90 Grad * Fortschritt):
                // schnell los, langsam aus. Wir sind gleichmaessig
                // gefahren - bei kurzen Dauern sieht das aus, als spraenge
                // es.
                // ZWEI Verlaeufe, und das ist kein Versehen.
                //
                // Im Quelltext gefunden: TR_NONLINEAR_STOP wird durchweg auf
                // `apos` gesetzt - die WINKEL. Fuer `pos`, den Ort, habe ich
                // keinen solchen Beleg gefunden.
                //
                // Mein erster Anlauf nahm die Kurve fuer beides. Die Probe
                // "move bewegt: nach 500 ms halbe Strecke" hat es sofort
                // gemeldet - zu Recht: eine Vermutung auf die Strecke
                // auszudehnen, fuer die der Beleg fehlt, waere geraten und
                // nicht nachgesehen.
                //
                // Nachtrag: der Beleg fuer `pos` steht in g_mover.cpp:648
                // (SetMoverState, von Q3_Lerp2Pos ueber MatchTeam gerufen):
                //     if ( ent->alt_fire ) trType = TR_LINEAR_STOP;
                //     else                 trType = TR_NONLINEAR_STOP;
                // Der Ort laeuft also GENAUSO weich aus - ausser die Karte
                // setzt "linear" "1". Bei halber Zeit sind 70,7 % der
                // Strecke geschafft, nicht 50.
                const auto fLinear = static_cast<float>(t);
                const float f = step.linear ? fLinear : nonlinearStop(fLinear);
                if (step.kind == ActorStep::Kind::Glide) {
                    for (int k = 0; k < 3; ++k) {
                        st.pos[k] = step.from[k] + (step.to[k] - step.from[k]) * f;
                    }
                }
                // Turn aendert nur die Winkel, Glide sie nur mit Winkeln -
                // sonst ueberschreibt ein gleichzeitiger move ein rotate
                // (und umgekehrt), und die Drehung springt ans Ende.
                if (step.kind == ActorStep::Kind::Glide && !step.mitWinkel) {
                    st.moving = (t < 1.0);
                    break;
                }
                // Winkel ueber den KUERZEREN Weg.
                //
                // Genau so macht es die Engine, Q3_Interface.cpp:
                //     ang[i] = AngleDelta( angles[i], ent->currentAngles[i] );
                //     ent->s.apos.trDelta[i] = ang[i] / (duration * 0.001f);
                //
                // Ohne AngleDelta dreht ein Schiff von 350 nach 10 Grad
                // einmal fast ganz herum, statt die zwanzig Grad zu gehen.
                for (int k = 0; k < 3; ++k) {
                    float w = step.fromAng[k] +
                              angleDelta(step.toAng[k], step.fromAng[k]) * f;
                    // Auf 0..360 bringen: vom aktuellen Stand aus gerechnet
                    // stuende sonst 370 statt 10 da (gleichwertig, aber
                    // nicht eindeutig lesbar).
                    w = std::fmod(w, 360.0F);
                    if (w < 0.0F) { w += 360.0F; }
                    st.angles[k] = w;
                }
                st.moving = (t < 1.0) && step.kind == ActorStep::Kind::Glide;
                break;
            }
            case ActorStep::Kind::Roff: {
                // Die Bahn aus der Datei, ab dem Stand beim play-Befehl -
                // wie G_Roff sie Bild fuer Bild anwendet (bhed/roff.h).
                // Ohne gelesene Datei steht die Entity, wie in der Engine
                // (G_LoadRoff scheitert, Play tut nichts).
                if (!step.roff || !step.roffBahn) {
                    break;
                }
                const RoffStand r = roffStand(*step.roff, *step.roffBahn, ms - step.startMs, step.roffFigur);
                for (int k = 0; k < 3; ++k) {
                    st.pos[k] = r.ort[k];
                    // Auf 0..360 wie bei rotate; die Engine selbst laesst
                    // die Winkel frei auflaufen, gezeichnet wird dasselbe.
                    float w = std::fmod(r.winkel[k], 360.0F);
                    if (w < 0.0F) { w += 360.0F; }
                    st.angles[k] = w;
                }
                // Eine Figur geht dabei nicht: NPC_Think ruft statt
                // ClientThink nur NPC_ApplyRoff (NPC.cpp:2157), es gibt
                // keinen Bewegungsschritt und damit keine Laufanimation.
                // Ein Mover faehrt - wie bei move.
                st.moving = !step.roffFigur && ms < step.endMs;
                if (step.roffFigur && ms < step.endMs) {
                    roffFigurLaeuft = true;
                }
                // rc601 (bewegung): nach der Bahn behaelt die Figur den
                // letzten Winkel - G_Roff setzt desiredYaw = trBase[YAW]
                // (g_roff.cpp, Zweig mit client).
                if (npcFigur) {
                    ortsSchritte.push_back(&step);
                    if (step.roffFigur && step.endMs <= ms) {
                        gierEreignisse.push_back({step.endMs, GierArt::RoffEnde, step.toAng[1], &step});
                    }
                }
                break;
            }
            case ActorStep::Kind::Anim:
                // --- UPPER laesst die Beine in Ruhe ---------------------
                //
                // SETANIM_TORSO setzt die Animation auf "lower_lumbar",
                // SETANIM_LEGS auf "model_root" (bg_panimate.cpp:4848,
                // 4864). Ein UPPER fasst die Beinspur also nicht an.
                if (step.part == AnimPart::Upper) {
                    // Der Oberkoerper blendet von dem, was er gerade
                    // zeigte: seiner eigenen Animation, oder - folgte er den
                    // Beinen - der Animation der Beine.
                    if (!st.torsoAnimation.empty()) {
                        st.torsoPrevAnimation = st.torsoAnimation;
                        st.torsoPrevSinceMs = step.startMs - st.torsoStartMs;
                    } else {
                        st.torsoPrevAnimation = st.animation;
                        st.torsoPrevSinceMs = step.startMs - st.animStartMs;
                    }
                    st.torsoBlendStartMs = step.startMs;
                    st.torsoBlendMs = kSetAnimBlendDefault;
                    st.torsoAnimation = step.text;
                    st.torsoStartMs = step.startMs;
                    st.torsoHold = false;
                    torsoBis = step.startMs + dauer(step.text);
                    // KAMPF c1: die Universal directional pain setzt torsoAnimTimer = 400 (g_missile.cpp:2168 MD) - der Timer endet mit endMs
                    if (step.schmerz) { torsoBis = std::min(torsoBis, step.endMs); }
                    break;
                }
                beineBis = step.startMs + dauer(step.text);
                beineFest = animDauerMs.count(step.text) != 0;
                beineAbMs = step.startMs;
                beineNr = &step - steps.data();
                if (step.part == AnimPart::Both) {
                    torsoBis = -1.0;   // der Oberkoerper folgt den Beinen
                    // KAMPF c1: NPC_SetAnim( SETANIM_BOTH, pain, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD ) setzt auch torsoAnimTimer
                    // (PM_SetAnimFinal) - der Oberkoerper folgt den Beinen, mit demselben Timer
                    if (step.schmerz) { torsoBis = beineBis; }
                }
                // BOTH belegt BEIDE Knochen neu - danach gibt es keine
                // getrennte Oberkoerperspur mehr. LOWER laesst eine
                // bestehende stehen.
                if (step.part == AnimPart::Both) {
                    // Hatte der Oberkoerper eine eigene Animation, blendet
                    // er von DER - nicht von der alten Beinanimation, die
                    // der Uebergang der ganzen Figur zeigt.
                    if (!st.torsoAnimation.empty()) {
                        st.torsoPrevAnimation = st.torsoAnimation;
                        st.torsoPrevSinceMs = step.startMs - st.torsoStartMs;
                        st.torsoBlendStartMs = step.startMs;
                        st.torsoBlendMs = kSetAnimBlendDefault;
                    } else {
                        st.torsoPrevAnimation.clear();
                    }
                    st.torsoAnimation.clear();
                }
                // Den Uebergang aufzeichnen, BEVOR die alte Angabe
                // ueberschrieben wird.
                //
                // Geblendet wird auch, wenn DIESELBE Animation neu gesetzt
                // wird. Das ist kein Versehen: Skripte setzen
                // SETANIM_FLAG_RESTART, und in PM_SetAnimFinal steht
                //
                //     (torsOnAnimNow && !animRestart) ? (animFlags & ~BONE_ANIM_BLEND)
                //                                     : animFlags
                //
                // Mit gesetztem RESTART ist !animRestart falsch, also
                // bleibt BONE_ANIM_BLEND stehen.
                if (!st.animation.empty()) {
                    st.prevAnimation = st.animation;
                    // EINGEFROREN: wie weit die alte Animation im Moment
                    // des Umschaltens war. Dieser Wert bleibt stehen,
                    // waehrend der Uebergang laeuft - die alte Seite ist
                    // ein Standbild, kein zweiter Abspieler.
                    st.prevAnimSinceMs = step.startMs - st.animStartMs;
                    st.prevHoldAnim = st.holdAnim;
                    st.blendStartMs = step.startMs;
                    st.blendMs = kSetAnimBlendDefault;
                }
                st.animation = step.text;
                st.animStartMs = step.startMs;
                st.holdAnim = false;
                break;
            case ActorStep::Kind::Hold: {
                // SET_ANIM_HOLDTIME_UPPER haelt den OBERkoerper, nicht die
                // Beine - Q3_SetAnimHoldTime bekommt dafuer den Parameter
                // `lower` (Q3_Interface.cpp:2060) und ruft entsprechend
                // PM_SetTorsoAnimTimer oder PM_SetLegsAnimTimer.
                bool halt = false;
                if (step.value < 0.0F) {
                    halt = true;              // unbegrenzt einfrieren
                } else if (step.value > 0.0F) {
                    halt = (ms <= step.endMs);
                }
                if (step.part == AnimPart::Upper) {
                    st.torsoHold = halt;
                } else {
                    st.holdAnim = halt;
                    if (step.part == AnimPart::Both) {
                        st.torsoHold = halt;
                    }
                }
                // Der Timer: -1 nie, sonst ab JETZT so viele ms
                // (PM_SetLegsAnimTimer/PM_SetTorsoAnimTimer).
                {
                    const double bis = (step.value < 0.0F)
                                           ? kNie
                                           : step.startMs + static_cast<double>(step.value);
                    if (step.part != AnimPart::Upper && beineBis >= 0.0) {
                        beineBis = bis;
                        beineFest = true;
                    }
                    if (step.part != AnimPart::Lower && torsoBis >= 0.0) { torsoBis = bis; }
                }
                break;
            }
            case ActorStep::Kind::Look:
                st.hasLookTarget = (step.value > 0.5F);
                for (int k = 0; k < 3; ++k) {
                    st.lookAt[k] = step.to[k];
                }
                break;
            case ActorStep::Kind::TurnRate:
                st.turnDegPerSec = step.value;
                if (npcFigur) {
                    gierEreignisse.push_back({step.startMs, GierArt::Rate, step.value, &step});
                }
                break;
            case ActorStep::Kind::Watch:
                if (step.value > 0.5F) {
                    // Nur beim EINSCHALTEN merken, wo sie stand.
                    //
                    // Steht dasselbe Ziel zweimal hintereinander im Skript,
                    // faengt die Drehung sonst jedes Mal von vorn an - und
                    // die Figur bliebe stehen, solange nachgesetzt wird.
                    if (!st.hasWatchTarget) {
                        st.watchFromYaw = st.angles[1];
                        st.watchStartMs = step.startMs;
                    }
                    st.hasWatchTarget = true;
                    for (int k = 0; k < 3; ++k) {
                        st.watchAt[k] = step.to[k];
                    }
                    st.watchStep = step.spur.empty() ? nullptr : &step;
                    if (npcFigur) {
                        gierEreignisse.push_back({step.startMs, GierArt::WatchAn, 0.0F, &step});
                    }
                } else {
                    st.hasWatchTarget = false;
                    st.watchStep = nullptr;
                    if (npcFigur) {
                        gierEreignisse.push_back({step.startMs, GierArt::WatchAus, 0.0F, &step});
                    }
                }
                break;
            case ActorStep::Kind::MehrLicht:
                st.mehrLicht = step.value > 0.5F;
                break;
            case ActorStep::Kind::Crouch:
                if (step.value > 0.5F && !st.crouched) { hockAb = step.startMs; }
                st.crouched = (step.value > 0.5F);
                break;
            case ActorStep::Kind::Show:
                // Ist die Entity fort, macht sie kein Befehl wieder
                // sichtbar - es gibt sie nicht mehr.
                if (!st.removed) {
                    st.visible = true;
                }
                break;
            case ActorStep::Kind::Saber:
            case ActorStep::Kind::Waffe:
            case ActorStep::Kind::SaberWahl:
            case ActorStep::Kind::SaberFarbe:
            case ActorStep::Kind::KlingeSchalter:
            case ActorStep::Kind::HandModell:
                // Waffe und Schwerter: src/ausruestung.cpp. Dort setzt auch
                // SET_SABERACTIVE saberActive und saberSinceMs - nur bei
                // einer AENDERUNG, damit zweimal "an" die Klinge nicht
                // wieder einfahren laesst.
                ausruestungSchritt(*this, st, step);
                if (step.kind == ActorStep::Kind::Waffe) { waffeSeit = step.startMs; }   // rc605 (Ende)
                // rc601 (bewegung, Durchsicht 2): die Waffe aendert die
                // Drehrate (npcDrehrate) - ab dem naechsten Denkbild.
                if (npcFigur && step.kind == ActorStep::Kind::Waffe) {
                    gierEreignisse.push_back({step.startMs, GierArt::Waffe, 0.0F, &step});
                }
                break;
            case ActorStep::Kind::Fire: {
                const bool an = (step.value > 0.5F);
                // Nur beim EINschalten neu setzen. Ein zweites
                // SET_FIRE_WEAPON "true" waehrend des Feuerns soll den Takt
                // nicht zuruecksetzen - die Engine tut das auch nicht, sie
                // setzt bloss dasselbe Flag noch einmal.
                if (an && !st.firing) {
                    st.firingSinceMs = step.startMs;
                }
                st.firing = an;
                break;
            }
            case ActorStep::Kind::ShotSpacing:
                // Null waere eine Animation, die in jedem Bild neu
                // anfaengt - also ein Standbild auf dem ersten Bild.
                if (step.value > 1.0F) {
                    st.shotSpacingMs = step.value;
                }
                break;
            case ActorStep::Kind::Gone:
                st.visible = false;
                if (step.nurUnsichtbar) {
                    st.nurUnsichtbar = true;
                } else {
                    st.removed = true;
                }
                break;
            case ActorStep::Kind::Hide:
                st.visible = false;
                break;
            case ActorStep::Kind::Verhalten:
                // rc601 (bewegung, gemeinsam mit saber): der letzte gilt.
                // rc601 (bewegung, Durchsicht 2): Beginn von BS_NOCLIP merken.
                if (step.text == "BS_NOCLIP") {
                    if (st.verhalten != "BS_NOCLIP") { noclipAb = step.startMs; }
                } else {
                    noclipAb = -1.0;
                }
                st.verhalten = step.text;
                if (npcFigur) {
                    gierEreignisse.push_back({step.startMs, GierArt::Verhalten, 0.0F, &step});
                }
                break;
            case ActorStep::Kind::Wunschgier:
                // rc601 (bewegung): SET_DYAW / SET_VIEWTARGET - desiredYaw.
                if (npcFigur) {
                    gierEreignisse.push_back({step.startMs, GierArt::Wunsch, step.value, &step});
                }
                break;
            case ActorStep::Kind::SaberKollision:
                // rc601 (saber)
                st.saberKollisionen = step.value > 0.5F;
                break;
            case ActorStep::Kind::Macht:
            case ActorStep::Kind::MachtStufe:
            case ActorStep::Kind::KeineMacht:
            case ActorStep::Kind::AltFeuer:
                // KAMPF a: die Kraefte rechnet kampfPlaeneRechnen (bhed/kampf.h) - am Zustand aendert sich hier nichts.
                // KAMPF b1: SET_ALT_FIRE ebenso (die Schuesse rechnet der Plan).
                break;
        }
    }
    // Ein Blickziel dreht NICHT den Koerper.
    //
    // Hier stand bis rc248 eine Drehung des ganzen Koerpers, und die war
    // falsch. cg_players.cpp setzt aus dem lookTarget die renderInfo.head-
    // Angles, und die wirken ueber CG_UpdateAngleClamp (ebenda:3319 f.)
    // nur auf den KOPF, mit Anschlaegen bei 64 Grad.
    //
    // Die Drehung selbst passiert deshalb im Zeichner, an einem Knochen -
    // hier bleibt nur das ZIEL stehen (st.hasLookTarget, st.lookAt). Wer
    // den Koerper drehen will, nimmt SET_WATCHTARGET; das steht direkt
    // darunter und gewinnt gegen alles.
    //
    // Was dabei absichtlich verlorengeht: solange behaved den Oberkoerper
    // nicht mitdreht (in der Engine folgt er mit halbem Ausschlag,
    // LOOK_SWING_SCALE 0.5), wirkt ein Blick nach hinten steifer als im
    // Spiel. Steif und richtig ist besser als beweglich und falsch.
    // --- Das Watchtarget gewinnt gegen ALLES davor -----------------------
    //
    // NPC_behavior.cpp:257 sagt es ausdruecklich: "NOTE: this will override
    // any angles set by NPC_MoveToGoal". Der Block steht deshalb NACH dem
    // Blickziel und ohne die !st.moving-Bedingung - eine Figur, die zu
    // einem Wegpunkt geht und dabei jemanden ansieht, dreht den Koerper
    // zum Angesehenen, nicht in die Laufrichtung.
    //
    // Nur der Gierwinkel. Die Engine setzt daneben desiredPitch, aber der
    // wirkt auf die Blickrichtung und nicht auf die Beine; gezeichnet wird
    // hier angles[1]. Einen Nickwinkel zu setzen, den niemand zeichnet,
    // waere eine Zeile, die nichts tut und beim naechsten Lesen Fragen
    // aufwirft.
    if (st.hasWatchTarget && st.watchStep != nullptr && !st.watchStep->spur.empty()) {
        // Ein bewegtes Ziel: wo es JETZT ist.
        const ActorStep& w = *st.watchStep;
        const double f = std::max(0.0, ms - w.startMs) / w.spurSchrittMs;
        const auto i = std::min(static_cast<std::size_t>(f), w.spur.size() - 1U);
        const std::size_t j = std::min(i + 1U, w.spur.size() - 1U);
        const auto r = static_cast<float>(std::min(1.0, f - static_cast<double>(i)));
        for (int k = 0; k < 3; ++k) {
            st.watchAt[k] = w.spur[i][static_cast<std::size_t>(k)] +
                            (w.spur[j][static_cast<std::size_t>(k)] - w.spur[i][static_cast<std::size_t>(k)]) * r;
        }
    }
    // =====================================================================
    // rc601 (bewegung): der Gierwinkel eines NPC - EIN Regler wie
    // NPC_UpdateAngles
    // =====================================================================
    //
    // Gemeldet: "NPCs don't rotate with their YAW_SPEED. They just instantly
    // turn."
    //
    // Bis rc600 rechneten zwei getrennte Formeln (Laufrichtung, Watchtarget)
    // mit je eigenem Anfangswert und ohne Gedaechtnis zwischen den
    // Schritten. Darum sprang die Figur beim Wechsel des Watchtargets (Start
    // und Zeit des ersten blieben stehen), bei NULL zurueck auf ihren alten
    // Winkel und bei SET_ANGLES im Gehen; ein spaeteres SET_YAWSPEED wirkte
    // rueckwirkend, SET_DYAW und SET_VIEWTARGET kannte behaved nicht.
    //
    // Die Engine hat EINEN Regler (GierLauf, scene.h). desiredYaw schreiben
    // STEER (Laufrichtung), NPC_BSCinematic (Watchtarget, jedes Denkbild neu
    // - und NUR in BS_CINEMATIC, NPC_behavior.cpp:304; NPC_BSDefault kennt
    // kein Watchtarget), Q3_SetDYaw (SET_DYAW, SET_VIEWTARGET, SET_ANGLES)
    // und G_Roff. NPC_UpdateAngles dreht in jedem Denkbild um
    // (60 + 3*yawSpeed) * 0.05 Grad darauf zu.
    //
    // Hier laufen die gesammelten Ereignisse in ihrer Zeitfolge durch diesen
    // Regler. Zwischen zwei Ereignissen steht desiredYaw fest (geschlossen
    // gerechnet, genau an jedem Denkbild) - ausser bei einem Watchtarget,
    // wenn Figur oder Ziel sich bewegen: dann wie NPC_BSCinematic Denkbild
    // fuer Denkbild, ueber hoechstens die letzten kVerfolgFensterMs. Davor
    // gilt die Figur als eingeschwungen - genau, solange das Ziel langsamer
    // um sie wandert, als sie sich dreht.
    if (npcFigur && !roffFigurLaeuft) {
        constexpr double kVerfolgFensterMs = 3000.0;
        // rc601 (bewegung, R5): eine feste Drehrate (Rocket Trooper,
        // WP_EMPLACED_GUN) ueberstimmt .npc und SET_YAWSPEED.
        const bool festeRate = festeDrehrate > 0.0F;
        constexpr float kGrad = 180.0F / std::numbers::pi_v<float>;
        std::stable_sort(gierEreignisse.begin(), gierEreignisse.end(),
                         [](const GierEreignis& a, const GierEreignis& b) { return a.t < b.t; });
        // Wo die Figur zur Zeit tt steht - dieselben Ortsschritte wie in der
        // Schleife oben (Teleport, WalkTo, Roff).
        const auto ortBei = [&](double tt, float o[3]) {
            for (int k = 0; k < 3; ++k) { o[k] = start[k]; }
            for (const ActorStep* ps : ortsSchritte) {
                if (ps->startMs > tt) { break; }
                if (ps->kind == ActorStep::Kind::Teleport) {
                    for (int k = 0; k < 3; ++k) { o[k] = ps->to[k]; }
                } else if (ps->kind == ActorStep::Kind::WalkTo) {
                    wegOrtBei(*ps, tt, o);   // rc601 (bewegung, Wege)
                } else if (ps->kind == ActorStep::Kind::Roff && ps->roff && ps->roffBahn) {
                    const RoffStand r = roffStand(*ps->roff, *ps->roffBahn, tt - ps->startMs, ps->roffFigur);
                    for (int k = 0; k < 3; ++k) { o[k] = r.ort[k]; }
                }
            }
        };
        // Der Ort des Watchtargets zur Zeit tt (mit Spur: das Ziel geht).
        const auto zielBei = [](const ActorStep& w, double tt, float o[3]) {
            if (w.spur.empty()) {
                for (int k = 0; k < 3; ++k) { o[k] = w.to[k]; }
                return;
            }
            const double f = std::max(0.0, tt - w.startMs) / w.spurSchrittMs;
            const auto i = std::min(static_cast<std::size_t>(f), w.spur.size() - 1U);
            const std::size_t j = std::min(i + 1U, w.spur.size() - 1U);
            const auto r = static_cast<float>(std::min(1.0, f - static_cast<double>(i)));
            for (int k = 0; k < 3; ++k) {
                const auto kk = static_cast<std::size_t>(k);
                o[k] = w.spur[i][kk] + (w.spur[j][kk] - w.spur[i][kk]) * r;
            }
        };
        // desiredYaw aus NPC_BSCinematic: vectoangles( Ziel - Auge ). Auf sich
        // selbst ein Nullvektor - vectoangles gibt dann Gier 0 (q_math.c).
        const auto watchGier = [&](const ActorStep& w, double tt) {
            if (w.index == 1) { return 0.0F; }
            float ich[3];
            float da[3];
            ortBei(tt, ich);
            zielBei(w, tt, da);
            const float dx = da[0] - ich[0];
            const float dy = da[1] - ich[1];
            return (dx == 0.0F && dy == 0.0F) ? 0.0F : std::atan2(dy, dx) * kGrad;
        };
        const auto laufGier = [&](const ActorStep& w) {
            return std::atan2(w.to[1] - w.from[1], w.to[0] - w.from[0]) * kGrad;
        };
        // Bewegt sich die Figur zwischen a und b?
        const auto bewegtSich = [&](double a, double b) {
            for (const ActorStep* ps : ortsSchritte) {
                if (ps->startMs >= b) { break; }
                if (ps->endMs <= a) { continue; }
                if (ps->kind == ActorStep::Kind::Roff) { return true; }
                if (ps->kind == ActorStep::Kind::WalkTo &&
                    std::fabs(ps->to[0] - ps->from[0]) + std::fabs(ps->to[1] - ps->from[1]) > 0.01F) {
                    return true;
                }
            }
            return false;
        };
        GierLauf g;
        g.setzen(0.0, startAngles[1]);
        // rc601 (bewegung, Durchsicht 2): je Waffe in der Hand (npcDrehrate);
        // yawRate ist stats.yawSpeed als Grad/s (.npc, SET_YAWSPEED).
        float yawRate = startDrehrate;
        std::string waffeJetzt;
        (void)festeRate;
        g.rate = npcDrehrate(*this, waffeJetzt, yawRate);
        g.taktMs = npcDrehTaktMs(*this, waffeJetzt);   // rc604 fix604b (A1)
        g.denkNullMs = laufZustand.denkNullMs;
        bool kino = false;
        const ActorStep* watch = nullptr;
        const ActorStep* lauf = nullptr;
        double tc = 0.0;
        const auto laeuft = [&](double tt) { return lauf != nullptr && tt >= lauf->startMs && tt < lauf->endMs; };
        // rc601 (bewegung, Durchsicht 2): auf einem Stueck mit Plan (planeLauf)
        // IST die Gier die des Plans je Denkbild - NPC_UpdateAngles nach
        // STEER::DeActivate mit desiredYaw aus der Geschwindigkeit, nicht die
        // Richtung des Stuecks. Gemeldet in Abschnitt 8.7: "an Ecken weicht das leicht
        // ab". Am Ende des Stuecks uebernimmt der Regler den Zustand des Plans
        // (viewangles und desiredYaw) und dreht von dort weiter.
        const ActorStep* planWeg = nullptr;
        const auto planAbgeben = [&](double tt) {
            if (planWeg == nullptr || tt < planWeg->endMs) { return; }
            const double te = planWeg->endMs;
            g.setzen(te, gierBei(*planWeg->lauf, te));
            g.zielAb(te, zustandBei(*planWeg->lauf, te).wunschGier);
            if (tc < te) { tc = te; }
            planWeg = nullptr;
        };
        // Den Regler bis tt fuehren. Nur ein Watchtarget mit Bewegung braucht
        // die Denkbilder einzeln - sonst steht desiredYaw fest und g ist genau.
        const auto weiter = [&](double tt) {
            if (tt <= tc) { return; }
            if (kino && watch != nullptr && watch->index != 1 && (!watch->spur.empty() || bewegtSich(tc, tt))) {
                double t = tc;
                float y = g.bei(tc);
                if (tt - tc > kVerfolgFensterMs) {
                    t = tt - kVerfolgFensterMs;
                    y = watchGier(*watch, t);
                }
                const float schritt = g.rate * static_cast<float>(kNpcDenktaktMs / 1000.0);
                while (t + kNpcDenktaktMs <= tt) {
                    t += kNpcDenktaktMs;
                    const float wunsch = watchGier(*watch, t);
                    float fehler = winkel180(y - wunsch);
                    if (std::fabs(fehler) > kMinAngleError) {
                        fehler = (fehler < 0.0F) ? std::min(0.0F, fehler + schritt) : std::max(0.0F, fehler - schritt);
                    }
                    y = wunsch + fehler;
                }
                g.yaw0 = y;
                g.t0 = t;
                g.ziel = watchGier(*watch, tt);
            }
            tc = tt;
        };
        for (const GierEreignis& e : gierEreignisse) {
            if (e.t > ms) { break; }
            planAbgeben(e.t);   // rc601 (bewegung, Durchsicht 2)
            weiter(e.t);
            const bool imWatch = kino && watch != nullptr;
            switch (e.art) {
                case GierArt::Sprung:
                    g.setzen(e.t, e.wert);
                    if (imWatch) {
                        g.zielAb(e.t, watchGier(*watch, e.t));
                    } else if (laeuft(e.t)) {
                        g.zielAb(e.t, laufGier(*lauf));
                    }
                    break;
                case GierArt::Wunsch:
                    // Beim Gehen und mit Watchtarget ueberschreiben STEER bzw.
                    // NPC_BSCinematic desiredYaw im naechsten Denkbild.
                    if (!imWatch && !laeuft(e.t)) {
                        g.zielAb(e.t, e.wert);
                    }
                    break;
                case GierArt::Rate:
                    yawRate = e.wert;
                    g.rateAb(e.t, npcDrehrate(*this, waffeJetzt, yawRate));
                    break;
                case GierArt::Waffe:
                    waffeJetzt = e.step->text;
                    g.rateAb(e.t, npcDrehrate(*this, waffeJetzt, yawRate));
                    g.taktAb(e.t, npcDrehTaktMs(*this, waffeJetzt));   // rc604 fix604b (A1)
                    break;
                case GierArt::Weg:
                    lauf = e.step;
                    if (e.step->lauf) { planWeg = e.step; }   // rc601 (bewegung, Durchsicht 2)
                    if (!imWatch && std::fabs(lauf->to[0] - lauf->from[0]) + std::fabs(lauf->to[1] - lauf->from[1]) > 1.0F) {
                        g.zielAb(e.t, laufGier(*lauf));
                    }
                    break;
                case GierArt::WatchAn:
                    watch = e.step;
                    if (kino) {
                        g.zielAb(e.t, watchGier(*watch, e.t));
                    }
                    break;
                case GierArt::WatchAus:
                    // Q3_SetWatchTarget loescht nur den Zeiger: desiredYaw
                    // bleibt (g.ziel); beim Gehen nimmt STEER wieder die
                    // Laufrichtung.
                    watch = nullptr;
                    if (imWatch && laeuft(e.t)) {
                        g.zielAb(e.t, laufGier(*lauf));
                    }
                    break;
                case GierArt::Verhalten: {
                    const bool neu = e.step->text == "BS_CINEMATIC";
                    if (neu != kino) {
                        kino = neu;
                        if (kino && watch != nullptr) {
                            g.zielAb(e.t, watchGier(*watch, e.t));
                        } else if (!kino && watch != nullptr && laeuft(e.t)) {
                            g.zielAb(e.t, laufGier(*lauf));
                        }
                    }
                    break;
                }
                case GierArt::Ort:
                    if (imWatch) {
                        g.zielAb(e.t, watchGier(*watch, e.t));
                    }
                    break;
                case GierArt::RoffEnde:
                    g.setzen(e.t, e.wert);
                    break;
            }
        }
        planAbgeben(ms);   // rc601 (bewegung, Durchsicht 2)
        weiter(ms);
        st.angles[1] = (planWeg != nullptr && ms >= planWeg->startMs) ? gierBei(*planWeg->lauf, ms) : g.bei(ms);
        st.turnDegPerSec = g.rate;
    }
    // --- Gehen und Laufen: nur, wenn der Timer der Beine es zulaesst ------
    //
    // PM_Footsteps setzt BOTH_WALK1/BOTH_RUN1 ohne SETANIM_FLAG_OVERRIDE,
    // und PM_SetAnimFinal spielt eine Beinanimation nur, wenn der Timer
    // abgelaufen ist (bg_panimate.cpp: bodyPlay = animOverride ||
    // !bodyTimerOn). Eine Skriptanimation mit laufendem Timer bleibt also
    // stehen, und die Figur gleitet mit ihr zum Ziel. Erst wenn der Timer
    // ablaeuft, beginnt die Laufanimation.
    //
    // Vorher loeste jeder Weg die Skriptanimation sofort ab.
    const auto timerHaelt = [&]() {
        return beineBis >= 0.0 && ms < beineBis &&
               (beineFest || beineNr > wegNr);
    };
    if (st.moving && weg != nullptr && !weg->text.empty()) {
        if (!timerHaelt()) {
            double ab = weg->startMs;
            if (beineBis >= 0.0 && beineBis < kNie && beineBis > ab) {
                ab = beineBis;   // die Laufanimation beginnt mit dem Ablauf
            }
            // Kein Uebergang fuer die LAUFanimation - die waehlt im Spiel
            // die Engine aus dem Bewegungszustand; hier wird sie aus
            // SET_WALKING abgeleitet. Ein laufender Uebergang zeigte auf
            // ein anderes Paar und faellt weg.
            // --- Rueckwaerts (rc597) ------------------------------------
            //
            // Schaut die Figur gegen ihre Laufrichtung (ein SET_WATCHTARGET
            // hinter ihr), laeuft sie rueckwaerts: STEER::DeActivate macht
            // aus der Bewegung eine Eingabe relativ zum Blick, eine negative
            // Vorwaertseingabe setzt PMF_BACKWARDS_RUN (bg_pmove.cpp), und
            // PM_Footsteps waehlt BOTH_WALKBACK1 (mit Klinge WALKBACK2) bzw.
            // BOTH_RUNBACK1/2. Genau so machen es die Skripte - Vader in
            // md_dd/cin1_jedi ("vader_walkback").
            std::string lauf = weg->text;
            // rc601 (bewegung, R7): mit der Bahn je Denkbild waehlt PM_Footsteps
            // nach BUTTON_WALKING DIESES Denkbilds (STEER::DeActivate: mSpeed <
            // walkSpeed + 5, dann NPC_ApplyScriptFlags), und die Animation
            // laeuft mit dem wirklichen Tempo (resultspeed, bg_pmove.cpp:34277;
            // bg_panimate.cpp:6860-6925: animSpeed *= resultspeed / 50 bzw. 150).
            float animTempo = -1.0F;
            // rc605 FU4: die Sprungkette aus dem Plan (planeLauf): Beine und
            // eigener Oberkoerper nach NPC_JumpAnimation, PM_JumpForDir,
            // NPC_BSJump und PM_CrashLand - siehe LaufTakt::beinAnim.
            int beinCode = kSaKeine;
            double beinAb = 0.0;
            int torsoCode = kSaKeine;
            double torsoAb = 0.0;
            if (weg->lauf) {
                const std::vector<LaufTakt>& tk = weg->lauf->takte;
                for (std::size_t i = 0; i < tk.size(); ++i) {
                    if (tk[i].t < ms) { continue; }
                    // Das Denkbild, dessen Pmove gerade laeuft: sein Ergebnis gilt
                    // ab seinem Beginn (wie die Bahn), also der Takt bei ms.
                    const std::size_t j = (tk[i].t <= ms + 0.5 || i == 0) ? i : i - 1;
                    beinCode = tk[j].beinAnim;
                    beinAb = tk[j].beinAnimAb;
                    torsoCode = tk[j].torsoAnim;
                    torsoAb = tk[j].torsoAnimAb;
                    lauf = tk[i].gehAnim ? "BOTH_WALK1" : "BOTH_RUN1";
                    // Pruefung 3: PMF_DUCKED - PM_Footsteps waehlt BOTH_CROUCH1WALK
                    // (bg_pmove.cpp:8381-8404 OJ), moveSpeedOfAnim 75 (bg_panimate.cpp:4778-4781)
                    float bezug = tk[i].gehAnim ? kAnimSpeedWalk : kAnimSpeedRun;
                    if (tk[i].geduckt) {
                        lauf = "BOTH_CROUCH1WALK";
                        bezug = kAnimSpeedHocke;
                    }
                    const NavVec& vor = i == 0 ? weg->lauf->anfang.ort : tk[i - 1].ort;
                    const float dx = tk[i].ort[0] - vor[0];
                    const float dy = tk[i].ort[1] - vor[1];
                    const float dz = tk[i].ort[2] - vor[2];
                    const float result = std::sqrt(dx * dx + dy * dy + dz * dz) / static_cast<float>(kNavDenkMs / 1000.0);
                    animTempo = std::clamp(result / bezug, kAnimSpeedMin, kAnimSpeedMax);
                    break;
                }
            }
            {
                const float mx = weg->to[0] - weg->from[0];
                const float my = weg->to[1] - weg->from[1];
                const float g = st.angles[1] * std::numbers::pi_v<float> / 180.0F;
                if (mx * mx + my * my > 1.0F && std::cos(g) * mx + std::sin(g) * my < 0.0F) {
                    const bool rennt = lauf == "BOTH_RUN1";
                    if (lauf == "BOTH_CROUCH1WALK") {
                        lauf = "BOTH_CROUCH1WALKBACK";   // Pruefung 3: PMF_BACKWARDS_RUN geduckt
                    } else {
                        lauf = rennt ? (st.saberActive ? "BOTH_RUNBACK2" : "BOTH_RUNBACK1")
                                     : (st.saberActive ? "BOTH_WALKBACK2" : "BOTH_WALKBACK1");
                    }
                }
            }
            if (beinCode != kSaKeine) {   // rc605 FU4
                lauf = ketteAnimName(beinCode, sprungAnim);
                animTempo = 1.0F;
                ab = beinAb;
            }
            st.animation = lauf;
            st.prevAnimation.clear();
            // Die Animation laeuft MIT dem Tempo - siehe kAnimSpeedWalk in
            // scene.h. Ohne das rutschen die Fuesse ueber den Boden.
            st.animSpeed = (weg->value > 0.0F) ? weg->value : 1.0F;
            if (animTempo > 0.0F) { st.animSpeed = animTempo; }   // rc601 (bewegung, R7)
            // Die Grenze der Engine gilt fuer das ABSOLUTE Tempo gegenueber
            // 20 Bildern je Sekunde (bg_panimate.cpp:4834: animSpeed =
            // 50/frameLerp * Verhaeltnis, hoechstens 1,5). BOTH_RUN1 hat
            // 30 fps - vorher lief es mit 45 fps, also 50 % zu schnell.
            const auto lerp = bildDauerMs.find(lauf);
            if (lerp != bildDauerMs.end() && lerp->second > 0.0) {
                st.animSpeed = std::min(
                    st.animSpeed, static_cast<float>(1.5 * lerp->second / 50.0));
            }
            st.animStartMs = ab;
            beineBis = -1.0;
            // rc605 FU4: ein eigener Oberkoerper der Kette (BOTH_FORCEJUMP1, solange
            // PM_JumpForDir die Beine auf BOTH_JUMP1 setzt und sein HOLD-Timer
            // laeuft). Eine Skriptanimation auf dem Oberkoerper, die spaeter
            // begann, bleibt (das juengere PM_SetAnim mit OVERRIDE gilt).
            if (torsoCode != kSaKeine && torsoCode != beinCode) {
                const bool skriptTorso = torsoBis >= 0.0 && ms <= torsoBis && !st.torsoAnimation.empty() && st.torsoStartMs > torsoAb;
                if (!skriptTorso) {
                    st.torsoAnimation = ketteAnimName(torsoCode, sprungAnim);
                    st.torsoStartMs = torsoAb;
                    st.torsoHold = false;
                    st.torsoPrevAnimation.clear();
                }
            }
        }
    } else if (!st.moving && wegNr >= 0 && beineAbMs < gehEnde &&
               !timerHaelt() && !(beineBis > gehEnde && beineBis < kNie)) {
        // Nach dem Weg: die Grundhaltung ab dem Wegende. Das gilt auch,
        // wenn vor dem Weg eine Skriptanimation gesetzt war - der Weg hat
        // sie abgeloest, sie kommt danach nicht wieder.
        // rc605 FU4: laeuft am Wegende eine Animation der Sprungkette mit
        // ihrem HOLD-Timer (BOTH_LAND1 nach PM_CrashLand), kann PM_Footsteps sie
        // nicht abloesen - sie bleibt, bis ihr Timer abgelaufen ist (der Plan
        // laeuft so lange weiter, LaufWerte/ketteHaelt in navlauf.cpp).
        double standAb = gehEnde;
        bool ketteZeigt = false;
        const ActorStep& ws = steps[static_cast<std::size_t>(wegNr)];
        if (ws.lauf) {
            const std::vector<LaufTakt>& tk = ws.lauf->takte;
            std::size_t j = 0;
            while (j < tk.size() && tk[j].t < gehEnde - 0.5) { ++j; }
            if (j > 0) { --j; }   // das Denkbild, dessen Ergebnis am Wegende gilt
            for (; j < tk.size(); ++j) {
                const int c = tk[j].beinAnim;
                if (c == kSaKeine || c == kSaStand1) {
                    standAb = std::max(gehEnde, tk[j].t);
                    break;
                }
                if (tk[j].t > ms + 0.5) { break; }
                st.animation = ketteAnimName(c, sprungAnim);
                st.animStartMs = tk[j].beinAnimAb;
                st.prevAnimation.clear();
                ketteZeigt = true;
            }
            if (ketteZeigt && j < tk.size() && (tk[j].beinAnim == kSaKeine || tk[j].beinAnim == kSaStand1) && tk[j].t <= ms + 0.5) {
                ketteZeigt = false;
            }
        }
        if (!ketteZeigt && st.animation != "BOTH_STAND1") {
            st.animation = "BOTH_STAND1";
            st.animStartMs = standAb;
            st.prevAnimation.clear();
        }
        st.animSpeed = 1.0F;
        beineBis = -1.0;
    }
    // --- Abgelaufene Timer: zurueck in den Stand -------------------------
    if (beineBis >= 0.0 && beineBis < kNie && !st.moving && ms > beineBis &&
        st.animation != "BOTH_STAND1") {
        st.prevAnimation = st.animation;
        st.prevAnimSinceMs = beineBis - st.animStartMs;
        st.prevHoldAnim = true;
        st.blendStartMs = beineBis;
        st.blendMs = kSetAnimBlendDefault;
        st.animation = "BOTH_STAND1";
        st.animStartMs = beineBis;
        st.animSpeed = 1.0F;
    }
    // --- rc605 (Rest): Fall und Landung ausserhalb eines Wegs --------------
    //
    // schwerkraft.cpp (Actor::fallAnims): PM_GroundTraceMissed setzt BOTH_INAIR1
    // auf die Beine (OVERRIDE, ohne HOLD), PM_CrashLand BOTH_LAND1 (OVERRIDE |
    // HOLD) - beides ersetzt eine fruehere Skriptanimation; eine spaetere gilt.
    // Nur ohne Weg dazwischen (im Weg rechnet planeLauf selbst).
    if (!st.moving && !fallAnims.empty()) {
        const FallAnim* f = nullptr;
        for (const FallAnim& e : fallAnims) {
            if (e.t > ms) { break; }
            f = &e;
        }
        const bool wegDanach = wegNr >= 0 && steps[static_cast<std::size_t>(wegNr)].startMs > (f != nullptr ? f->t : 0.0);
        if (f != nullptr && !wegDanach && (beineNr < 0 || beineAbMs < f->t)) {
            const char* animName = sprungAnimName(f->code);
            const double halten = f->code == kSaInAir1 ? kNie : dauer(animName != nullptr ? animName : "");
            if (animName != nullptr && ms < f->t + halten) {
                st.animation = animName;
                st.animStartMs = f->t;
                st.animSpeed = 1.0F;
                st.prevAnimation.clear();
                if (f->beide && !st.torsoAnimation.empty() && st.torsoStartMs < f->t) { st.torsoAnimation.clear(); }
            }
        }
    }
    // --- rc601 (bewegung, Durchsicht 2): BS_NOCLIP behaelt die Beine -------
    //
    // PmoveSingle nimmt in BS_NOCLIP (client->noclip) PM_NoclipMove und kehrt
    // danach zurueck - ohne PM_Footsteps (bg_pmove.cpp:4860-4939 MD). Die
    // Beine behalten also die Animation, die PM_Footsteps im letzten
    // Denkbild davor gesetzt hat: kam BS_NOCLIP mitten im Rennen, laeuft
    // BOTH_RUN1 weiter, auch ueber die Ankunft hinaus. Eine Skriptanimation
    // danach (PM_SetAnim aus ICARUS) gilt trotzdem. Bis zur Durchsicht 2 stand
    // hier die Standanimation (Abschnitt 8.7).
    if (noclipAb >= 0.0 && ms >= noclipAb && beineAbMs < noclipAb && npcFigur) {
        // Das Denkbild, in dem BS_NOCLIP gesetzt wurde, lief noch mit
        // PM_Footsteps (das Skript laeuft am Ende von NPC_Think).
        const ActorState vor = at(noclipAb - 0.01);
        const bool laufAnim = vor.animation == "BOTH_WALK1" || vor.animation == "BOTH_RUN1" ||
                              vor.animation == "BOTH_WALKBACK1" || vor.animation == "BOTH_WALKBACK2" ||
                              vor.animation == "BOTH_RUNBACK1" || vor.animation == "BOTH_RUNBACK2";
        if (vor.moving && laufAnim) {
            st.animation = vor.animation;
            st.animSpeed = vor.animSpeed;
            st.animStartMs = vor.animStartMs;
            st.prevAnimation.clear();
            beineBis = -1.0;
        }
    }
    // --- rc605 (Rest): die Sprungkette ersetzt eine Skriptanimation oben ---
    //
    // NPC_JumpAnimation (SETANIM_BOTH, OVERRIDE | HOLD, NPC_move.cpp:506-511 MD),
    // BOTH_INAIR1/BOTH_LAND1 aus NPC_BSJump und PM_CrashLand mit SETANIM_BOTH
    // setzen den Oberkoerper neu; eine Skriptanimation darauf, die vorher
    // begann, kommt danach nicht wieder - laeuft der Timer der Kette ab, waehlt
    // PM_TorsoAnimation (die Vorschau: der Oberkoerper folgt den Beinen).
    if (!st.torsoAnimation.empty()) {
        const ActorStep* ks = (weg != nullptr && weg->lauf) ? weg : nullptr;
        if (ks == nullptr && wegNr >= 0 && steps[static_cast<std::size_t>(wegNr)].lauf) {
            ks = &steps[static_cast<std::size_t>(wegNr)];
        }
        if (ks != nullptr) {
            double ersetzt = -1.0;
            for (const LaufTakt& k : ks->lauf->takte) {
                if (k.t > ms + 0.5) { break; }
                ersetzt = std::max(ersetzt, k.torsoGesetztAb);
            }
            if (ersetzt >= 0.0 && ersetzt <= ms && st.torsoStartMs < ersetzt - 0.5) {
                st.torsoPrevAnimation = st.torsoAnimation;
                st.torsoPrevSinceMs = ersetzt - st.torsoStartMs;
                st.torsoBlendStartMs = ersetzt;
                st.torsoBlendMs = kSetAnimBlendDefault;
                st.torsoAnimation.clear();
            }
        }
    }
    if (torsoBis >= 0.0 && torsoBis < kNie && ms > torsoBis && !st.torsoAnimation.empty()) {
        // Der Oberkoerper folgt wieder den Beinen - mit Uebergang von
        // seinem letzten Bild, wie jeder Knochenwechsel.
        st.torsoPrevAnimation = st.torsoAnimation;
        st.torsoPrevSinceMs = torsoBis - st.torsoStartMs;
        st.torsoBlendStartMs = torsoBis;
        st.torsoBlendMs = kSetAnimBlendDefault;
        st.torsoAnimation.clear();
    }
    // Im Hocken ein anderer Grundzustand (Pruefung 2, wie die Engine):
    // SET_CROUCHED setzt SCF_CROUCHED, NPC_ApplyScriptFlags im naechsten
    // Denkbild ucmd.upmove = -127, PM_CheckDuck PMF_DUCKED, und PM_Footsteps
    // setzt ohne Bewegung BOTH_CROUCH1 mit SETANIM_FLAG_NORMAL (bg_pmove.cpp:
    // 8174-8183 OJ, :14267-14275 MD, JK2 :5047-5055) - die Uebergangs-
    // animation, die an ihrem Ende stehen bleibt, nicht BOTH_CROUCH1IDLE.
    // (PM_AdjustStandAnimForSlope waehlt nur am Hang etwas anderes.)
    const double hockWirkt = navDenkbildAb(hockAb) + kNavDenkMs;
    if (!st.moving && st.crouched && ms >= hockWirkt &&
        (st.animation == "BOTH_STAND1" || st.animation.empty())) {
        st.animation = "BOTH_CROUCH1";
        st.animStartMs = std::max(st.animStartMs, hockWirkt);
        st.prevAnimation.clear();
    }
    // Hier stand eine Nachbesserung: jede BOTH_WALK*/BOTH_RUN*-Animation
    // einer stehenden Figur wurde zu BOTH_STAND1. Sie fing die Laufanimation
    // ab, die nach einem Weg stehen blieb - das tut jetzt der Abschnitt
    // "Gehen und Laufen" oben, am Wegende und mit Timer. Die Nachbesserung
    // traf aber auch eine GESKRIPTETE Geh-Animation (SET_ANIM_BOTH
    // BOTH_WALK1 auf der Stelle), und die spielt die Engine sehr wohl.
    // --- Mit brennender Klinge: die Kampfhaltung -------------------------
    //
    // Nur in der Grundhaltung - eine Skriptanimation mit laufendem Timer
    // (auch ein geskriptetes BOTH_STAND1) bleibt, wie sie ist.
    if (!st.moving && !st.crouched && st.animation == "BOTH_STAND1" &&
        (beineBis < 0.0 || (beineBis < kNie && ms > beineBis))) {
        saberGrundhaltung(*this, st, ms);
    }
    // Zeitleiste 5: die Grundhaltung waehlt PM_Footsteps nach Waffe und Klasse -
    // dieselbe Wahl wie beim Aufnehmen (pmFootstepsBeine, bhed/pmanim.h): ein NPC
    // mit Gewehr steht in BOTH_STAND3 ("Squadmates use BOTH_STAND3"),
    // CLASS_IMPERIAL in BOTH_STAND4 ... Nur in der Grundhaltung (wie oben), nur
    // fuer einen NPC (validNPC) und nur, wenn das Modell die Animation hat
    // (PM_SetAnimFinal: numFrames 0 setzt nichts).
    if (!st.moving && !st.crouched && st.animation == "BOTH_STAND1" && !npcType.empty() && !echterSpieler &&
        (beineBis < 0.0 || (beineBis < kNie && ms > beineBis))) {
        PmBeinStand z;
        z.beine = st.animation;
        z.torso = st.torsoAnimation.empty() ? st.animation : st.torsoAnimation;
        const PmBeinWahl w = pmFootstepsBeine(pmFigurVon(*this, st, ms), 0, 0, false, false, z);
        if (!w.anim.empty() && w.anim != st.animation && (animDauerMs.empty() || animDauerMs.count(w.anim) != 0)) {
            st.animation = w.anim;
        }
    }
    ausruestungAbschluss(*this, st);
    if (leicheAbMs >= 0.0 && ms >= leicheAbMs) {
        st.leicheNick = leicheNick;
        st.leicheRoll = leicheRoll;
        st.pos[2] -= leichenSenkung(leicheNick);
    }
    // rc605 (Ende): PM_TorsoAnimation in WEAPON_IDLE - eine Figur mit Waffe (nicht
    // Schwert) haelt sie mit dem Oberkoerper, wo die Engine es tut. Auch der Spieler:
    // G_SetWeapon wechselt bei ihm ueber CG_ChangeWeapon, nach WEAPON_RAISING ist er in
    // WEAPON_IDLE (bg_pmove.cpp, Q3_Interface.cpp; nur ein NPC bekommt WEAPON_READY). Nur ohne
    // Skriptanimation (ein HOLD-Timer laesst SETANIM_FLAG_NORMAL nicht durch),
    // nicht beim Schiessen (WEAPON_FIRING: weaponBusy). BUTTON_WALKING: beim
    // Gehen aus dem Weg (STEER setzt es unter walkSpeed + 5), sonst aus
    // SET_WALKING/SET_RUNNING. Der Takt der Schleife beginnt mit der Waffe.
    if ((npcFigur || echterSpieler) && brushModel <= 0 && st.torsoAnimation.empty() && !st.firing &&
        (beineBis < 0.0 || (beineBis < kNie && ms > beineBis))) {
        bool gehTaste = false;
        if (st.moving) {
            gehTaste = torsoGehAnim(st.animation, navMovieDuelsRegeln());
        } else {
            for (const auto& [ab, an] : gehTasteZeit) {
                if (ab > ms) { break; }
                gehTaste = an;
            }
        }
        const bool zwei = st.hand[1].modell >= 0 && !st.hand[1].istSaber;
        std::string torso = npcWaffenTorso(st.waffe, st.animation, klasse, zwei, gehTaste, st.crouched, echterSpieler);
        if (!torso.empty()) {
            st.torsoAnimation = std::move(torso);
            st.torsoStartMs = waffeSeit;
            st.torsoHold = false;
        }
    }
    for (const auto& [von, bis] : kameraVerborgen) {
        if (ms >= von && (bis < 0.0 || ms < bis)) {
            st.visible = false;
        }
    }
    // --- rc601 (bewegung): die Hoehe aus der Schwerkraft ------------------
    //
    // schwerkraftEinrechnen (src/schwerkraft.cpp) hat Z je Pmove-Takt
    // abgelegt. Dazwischen linear, wie cgame zwischen zwei Bildern eines NPC
    // mittelt - nur nicht ueber ein SET_ORIGIN hinweg: dort springt der Ort,
    // und die Vorschau zeigt bis zum Sprung die alte Hoehe, ab dem Sprung die
    // neue.
    if (!hoehe.empty()) {
        const double f = std::max(0.0, ms) / kPmoveTaktMs;
        const std::size_t letzte = hoehe.size() - 1U;
        const std::size_t i = std::min(static_cast<std::size_t>(f), letzte);
        const std::size_t j = std::min(i + 1U, letzte);
        const double ti = static_cast<double>(i) * kPmoveTaktMs;
        const double tj = static_cast<double>(j) * kPmoveTaktMs;
        bool sprung = false;
        bool schonGesprungen = false;
        for (const ActorStep& s : steps) {
            if (s.kind == ActorStep::Kind::Teleport && s.echterSprung && s.startMs > ti + 1e-6 &&
                s.startMs <= tj + 1e-6) {
                sprung = true;
                schonGesprungen = schonGesprungen || s.startMs <= ms;
            }
        }
        if (sprung) {
            st.pos[2] = schonGesprungen ? hoehe[j] : hoehe[i];
        } else {
            const auto r = static_cast<float>(std::min(1.0, f - static_cast<double>(i)));
            st.pos[2] = hoehe[i] + (hoehe[j] - hoehe[i]) * r;
        }
    }
    // Zeitleiste 4: die Timer fuer die Aufnahme und die Todesanimation (ohne
    // bekannte Laenge keiner - dann loest ein Weg die Animation ab, siehe beineFest).
    st.beineTimerBisMs = beineFest ? beineBis : -1.0;
    st.torsoTimerBisMs = torsoBis;
    // Pruefung 3: PM_AdjustStandAnimForSlope - PM_SetAnim(SETANIM_LEGS, ...,
    // SETANIM_FLAG_NORMAL): nur die Beine; der Oberkoerper bleibt in der Haltung.
    if (!hangBeine.empty() && hangStandErlaubt(st, st.beineTimerBisMs, ms)) {
        const auto it = std::upper_bound(hangBeine.begin(), hangBeine.end(), ms,
                                         [](double m, const std::pair<double, std::string>& e) { return m < e.first; });
        if (it != hangBeine.begin() && !std::prev(it)->second.empty()) {
            const auto& [ab, beine] = *std::prev(it);
            if (st.torsoAnimation.empty()) {
                st.torsoAnimation = st.animation;
                st.torsoStartMs = st.animStartMs;
            }
            st.animation = beine;
            st.animStartMs = ab;
            st.prevAnimation.clear();
        }
    }
    // KAMPF a4: der Griff einer anderen Figur schaltet das Schwert aus (ForceGrip: SaberDeactivate, wp_saber.cpp:10812 OJ /
    // :36398 MD; solange der Griff haelt, WP_DeactivateSaber) - wie SET_SABERACTIVE false zu dieser Zeit, bis das Skript es danach
    // wieder einschaltet.
    if (machtSchwertAusMs >= 0.0 && ms >= machtSchwertAusMs) {
        bool wiederAn = false;
        for (const ActorStep& s : steps) {
            wiederAn = wiederAn || (s.kind == ActorStep::Kind::Saber && s.startMs > machtSchwertAusMs && s.startMs <= ms && s.value > 0.5F);
        }
        if (!wiederAn) {
            ActorStep aus;
            aus.kind = ActorStep::Kind::Saber;
            aus.startMs = machtSchwertAusMs;
            aus.value = 0.0F;
            ausruestungSchritt(*this, st, aus);
        }
    }
    kampfEinrechnen(*this, st, ms);   // KAMPF: die Zuege des Kampfplans ueber Oberkoerper und Beine
    return st;
}

float blendFraction(const ActorState& st, double ms) noexcept {
    if (st.prevAnimation.empty() || st.blendMs <= 0.0) {
        return 1.0F;
    }
    const double seit = ms - st.blendStartMs;
    // Die Grenzen der Engine, tr_ghoul2.cpp:1357:
    //
    //     if (currentTime > bone.blendStart &&
    //         currentTime < bone.blendStart + bone.blendTime)
    //
    // Davor und danach zaehlt allein die neue Animation. Ohne diese
    // Klammer liefe der Uebergang bei negativer Zeit rueckwaerts und nach
    // dem Ende ueber die neue Stellung hinaus.
    if (seit < 0.0 || seit >= st.blendMs) {
        return 1.0F;
    }
    return static_cast<float>(seit / st.blendMs);
}

float torsoBlendFraction(const ActorState& st, double ms) noexcept {
    if (st.torsoPrevAnimation.empty() || st.torsoBlendMs <= 0.0) {
        return 1.0F;
    }
    const double seit = ms - st.torsoBlendStartMs;
    if (seit < 0.0 || seit >= st.torsoBlendMs) {
        return 1.0F;   // dieselben Grenzen wie blendFraction
    }
    return static_cast<float>(seit / st.torsoBlendMs);
}

namespace {
// ClassNames[] (codeJK2/game/NPC_stats.cpp:42-94), in der Reihenfolge von
// class_t (codeJK2/game/teams.h) - also je Eintrag der Name des Enums dazu.
struct Jk2Klasse {
    const char* datei;
    const char* klasse;
};
constexpr Jk2Klasse kJk2Klassen[] = {
    {"atst", "CLASS_ATST"}, {"bartender", "CLASS_BARTENDER"}, {"bespin_cop", "CLASS_BESPIN_COP"},
    {"claw", "CLASS_CLAW"}, {"commando", "CLASS_COMMANDO"}, {"desann", "CLASS_DESANN"}, {"fish", "CLASS_FISH"},
    {"flier2", "CLASS_FLIER2"}, {"galak", "CLASS_GALAK"}, {"glider", "CLASS_GLIDER"}, {"gonk", "CLASS_GONK"},
    {"gran", "CLASS_GRAN"}, {"howler", "CLASS_HOWLER"}, {"imperial", "CLASS_IMPERIAL"},
    {"impworker", "CLASS_IMPWORKER"}, {"interrogator", "CLASS_INTERROGATOR"}, {"jan", "CLASS_JAN"},
    {"jedi", "CLASS_JEDI"}, {"kyle", "CLASS_KYLE"}, {"lando", "CLASS_LANDO"}, {"lizard", "CLASS_LIZARD"},
    {"luke", "CLASS_LUKE"}, {"mark1", "CLASS_MARK1"}, {"mark2", "CLASS_MARK2"}, {"galak_mech", "CLASS_GALAKMECH"},
    {"minemonster", "CLASS_MINEMONSTER"}, {"monmotha", "CLASS_MONMOTHA"}, {"morgankatarn", "CLASS_MORGANKATARN"},
    {"mouse", "CLASS_MOUSE"}, {"murjj", "CLASS_MURJJ"}, {"prisoner", "CLASS_PRISONER"}, {"probe", "CLASS_PROBE"},
    {"protocol", "CLASS_PROTOCOL"}, {"r2d2", "CLASS_R2D2"}, {"r5d2", "CLASS_R5D2"}, {"rebel", "CLASS_REBEL"},
    {"reborn", "CLASS_REBORN"}, {"reelo", "CLASS_REELO"}, {"remote", "CLASS_REMOTE"}, {"rodian", "CLASS_RODIAN"},
    {"seeker", "CLASS_SEEKER"}, {"sentry", "CLASS_SENTRY"}, {"shadowtrooper", "CLASS_SHADOWTROOPER"},
    {"stormtrooper", "CLASS_STORMTROOPER"}, {"swamp", "CLASS_SWAMP"}, {"swamptrooper", "CLASS_SWAMPTROOPER"},
    {"tavion", "CLASS_TAVION"}, {"trandoshan", "CLASS_TRANDOSHAN"}, {"ugnaught", "CLASS_UGNAUGHT"},
    {"weequay", "CLASS_WEEQUAY"},
};
bool gleichOhneFallNpc(const std::string& a, const char* b) {
    std::size_t i = 0;
    for (; i < a.size() && b[i] != '\0'; ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return i == a.size() && b[i] == '\0';
}
}  // namespace

std::string jk2KlassenName(const std::string& wert) {
    // Q_stricmp gegen ClassNames[1..] (NPC_stats.cpp:153-163).
    for (const Jk2Klasse& k : kJk2Klassen) {
        if (gleichOhneFallNpc(wert, k.datei)) { return k.klasse; }
    }
    return "CLASS_NONE";
}

std::string jk2TeamName(const std::string& wert) {
    // TeamNames[] = {"", "player", "enemy", "neutral"} (NPC_stats.cpp:34-40).
    if (gleichOhneFallNpc(wert, "player")) { return "TEAM_PLAYER"; }
    if (gleichOhneFallNpc(wert, "enemy")) { return "TEAM_ENEMY"; }
    if (gleichOhneFallNpc(wert, "neutral")) { return "TEAM_NEUTRAL"; }
    return "TEAM_FREE";
}

float npcGroessteSkala(const NpcDef& d) noexcept {
    return std::max({d.skalaSpiel[0], d.skalaSpiel[1], d.skalaSpiel[2]});
}

void parseNpcFile(const std::string& text, NpcMap& out, bool jk2) {
    // Aufbau wie bei den Shaderskripten: Name, geschweifte Klammer, Zeilen
    // mit Schluessel und Wert.
    std::string name;
    int depth = 0;
    // Was der gerade gelesene Block sagt. customSkin bleibt LEER, bis ein
    // Schluessel kommt - die Vorgabe "default" wird erst beim Ablegen
    // eingesetzt, damit "der erste gewinnt" weiter gilt.
    NpcDef cur;
    cur.customSkin.clear();
    const float skalaVorgabe = jk2 ? 0.0F : 1.0F;   // FIX6 P51: s.modelScale vor dem Lesen (siehe NpcDef::skalaSpiel)
    for (float& s : cur.skalaSpiel) { s = skalaVorgabe; }
    std::size_t at = 0;

    auto trim = [](std::string v) {
        std::size_t a = 0;
        std::size_t e = v.size();
        auto sp = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
        while (a < e && sp(v[a])) { ++a; }
        while (e > a && sp(v[e - 1])) { --e; }
        return v.substr(a, e - a);
    };
    const auto neu = [&cur, skalaVorgabe]() {
        cur = NpcDef{};
        cur.customSkin.clear();
        for (float& s : cur.skalaSpiel) { s = skalaVorgabe; }
    };

    while (at < text.size()) {
        std::size_t eol = text.find('\n', at);
        if (eol == std::string::npos) {
            eol = text.size();
        }
        std::string line = trim(text.substr(at, eol - at));
        at = eol + 1;
        const std::size_t slash = line.find("//");
        if (slash != std::string::npos) {
            line = trim(line.substr(0, slash));
        }
        if (line.empty()) {
            continue;
        }
        if (line == "{") {
            ++depth;
            continue;
        }
        if (line == "}") {
            --depth;
            // Fahrzeuge (CLASS_VEHICLE) nennen kein Modell - es kommt aus der
            // .veh (NPC_stats.cpp:4562); sie bleiben trotzdem stehen.
            std::string kl = cur.klasse;
            for (char& c : kl) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
            if (depth == 0 && !name.empty() &&
                (!cur.playerModel.empty() || !cur.legsModel.empty() || kl == "CLASS_VEHICLE")) {
                std::string key = name;
                for (char& c : key) {
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                }
                if (cur.customSkin.empty()) {
                    cur.customSkin = "default";
                }
                // rc604 jk2: der erste Eintrag gewinnt (NPC_ParseParms sucht
                // von vorn im Puffer aus NPCs.cfg und *.npc). p_render: in Jedi Academy und Movie Duels ebenso - NPC_LoadParms
                // haengt die .npc-Dateien in der Reihenfolge von FS_GetFileList hintereinander (MD9 code/game/NPC_stats.cpp:
                // 4740-4800, OpenJK gleich), NPC_ParseParms sucht den Namen von vorn (:2407-2425). StOfficerAlt: Movie Duels nimmt
                // den Block aus MD_Assets.pk3 z_JO_NPCs.npc (customSkin officer), JKA den aus stofficer.npc - nicht stofficeralt.npc.
                if (out.find(key) == out.end()) {
                    out[key] = cur;
                }
            }
            name.clear();
            neu();
            continue;
        }
        if (depth == 0) {
            name = line;
            neu();
            continue;
        }
        // playerModel <name>, saber <name>
        const std::size_t sp = line.find_first_of(" \t");
        if (sp == std::string::npos) {
            continue;
        }
        std::string key = line.substr(0, sp);
        for (char& c : key) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        const std::string wert = trim(line.substr(sp + 1));
        // Wie in NPC_ParseParms (Q_strncpyz bei jeder Zeile): die letzte gilt.
        if (key == "playermodel") {
            cur.playerModel = wert;
        }
        if (key == "legsmodel") {
            cur.legsModel = wert;
        }
        // --- saber und saber2 ------------------------------------------
        //
        // Wie die Engine: JEDER saber-Schluessel ruft WP_SaberParseParms
        // und setzt das Schwert neu auf (NPC_stats.cpp:4073 ff.) - der
        // LETZTE gewinnt, und Farben, Laengen und Radien, die VORHER
        // standen, sind danach fort. `saber1` kennt NPC_ParseParms nicht.
        //
        // Bis hierher gewann der erste und `saber1` galt als Synonym. Ueber
        // die .npc-Dateien der Mod nachgezaehlt: kein Block nennt zwei
        // saber-Schluessel, keiner `saber1`, keiner eine Farbe vor dem
        // Schwert. Am Ergebnis aendert sich dort also nichts.
        const auto schwertNeu = [&cur](int fach) {
            const auto f = static_cast<std::size_t>(fach);
            cur.saberFarbe[f] = {};
            cur.saberLaenge[f] = {};
            cur.saberRadius[f] = {};
        };
        // Pruefung 2: COM_ParseInt muss eine Zahl lesen, dann charNoKnockback = 1
        // (NPC_stats.cpp:4115-4123 MD).
        if (key == "noknockback" && !wert.empty() &&
            (std::isdigit(static_cast<unsigned char>(wert[0])) != 0 || wert[0] == '-' || wert[0] == '+')) {
            cur.keinRueckstoss = true;
        }
        // KAMPF c2: dismemberProb* (NPC_stats.cpp:3136-3226 OJ): COM_ParseInt, "n < 0" verworfen.
        static const char* const kZerlegen[5] = {"dismemberprobhead", "dismemberprobarms", "dismemberprobhands", "dismemberprobwaist",
                                                 "dismemberproblegs"};
        for (int z = 0; z < 5; ++z) {
            if (key != kZerlegen[z] || wert.empty() ||
                !(std::isdigit(static_cast<unsigned char>(wert[0])) != 0 || wert[0] == '-' || wert[0] == '+')) {
                continue;
            }
            const int n = std::atoi(wert.c_str());
            if (n >= 0) { cur.zerlegen[z] = static_cast<float>(n); }
        }
        if (key == "saber") {
            cur.saber = wert;
            schwertNeu(0);
        }
        if (key == "saber2") {
            cur.saber2 = wert;
            schwertNeu(1);
        }
        // saberColor, saberColor2..8, saber2Color, saber2Color2..8
        // (NPC_stats.cpp:3680-3760 OpenJK, 4216-4307 MD). Ohne Ziffer: alle
        // acht Klingen. Mit Ziffer N: Klinge N-1, und nur 2..8 gelten -
        // "atoi - 1" muss zwischen 1 und 7 liegen, saberColor1 wird mit
        // einer Warnung verworfen.
        //
        // Pruefung 4b, forced_rgb_saber_colours (nur Movie Duels,
        // NPC_stats.cpp:2229, 4309-4392): die Zweige fuer saberColorRGB und
        // saber2ColorRGB stehen HINTER denen fuer "saberColor" (Vergleich der
        // ersten 10 Zeichen) und "saber2Color" (11) - die fangen die
        // RGB-Schreibweise ab, die Laenge (13/14 bzw. 14/15) passt zu keinem
        // Fall: "WARNING: bad saberColor", nichts gesetzt. Die Schutzmerker
        // werden nie gesetzt; OpenJK kennt die Schreibweise gar nicht. Beides
        // heisst: eine RGB-Zeile aendert nichts.
        const auto jeKlinge = [&key](const char* vorsatz, int& klinge) {
            const std::string v = vorsatz;
            if (key.compare(0, v.size(), v) != 0) {
                return false;
            }
            const std::string rest = key.substr(v.size());
            if (rest.empty()) {
                klinge = -1;
                return true;
            }
            if (rest.size() != 1 || rest[0] < '2' || rest[0] > '8') {
                klinge = -2;   // falsche Ziffer: die Engine verwirft es
                return true;
            }
            klinge = rest[0] - '1';
            return true;
        };
        const auto setze = [](auto& feld, int klinge, const auto& v) {
            if (klinge == -1) {
                for (auto& x : feld) { x = v; }
            } else if (klinge >= 0 && klinge < kMaxKlingen) {
                feld[static_cast<std::size_t>(klinge)] = v;
            }
        };
        int klinge = -2;
        if (jk2) {
            // Pruefung 4b: Jedi Outcast kennt nur "saberColor" - eine Farbe
            // fuer die eine Klinge (codeJK2/game/NPC_stats.cpp:1707-1716,
            // Q_stricmp); jede andere Schreibweise ist ein unbekanntes Wort.
            if (key == "sabercolor") {
                setze(cur.saberFarbe[0], -1, wert);
            }
        } else if (jeKlinge("saber2color", klinge)) {
            setze(cur.saberFarbe[1], klinge, wert);
        } else if (jeKlinge("sabercolor", klinge)) {
            setze(cur.saberFarbe[0], klinge, wert);
        } else if (jeKlinge("saber2length", klinge)) {
            // "cap": unter 4 wird 4 (ebenda:4337).
            setze(cur.saberLaenge[1], klinge,
                  std::max(4.0F, static_cast<float>(std::atof(wert.c_str()))));
        } else if (jeKlinge("saberlength", klinge)) {
            setze(cur.saberLaenge[0], klinge,
                  std::max(4.0F, static_cast<float>(std::atof(wert.c_str()))));
        } else if (jeKlinge("saber2radius", klinge)) {
            // "cap": unter 0.25 wird 0.25 (ebenda:4424).
            setze(cur.saberRadius[1], klinge,
                  std::max(0.25F, static_cast<float>(std::atof(wert.c_str()))));
        } else if (jeKlinge("saberradius", klinge)) {
            setze(cur.saberRadius[0], klinge,
                  std::max(0.25F, static_cast<float>(std::atof(wert.c_str()))));
        }
        // Jede weapon-Zeile setzt ps.weapon neu und traegt die Waffe in
        // ps.weapons ein (NPC_stats.cpp:3860 ff.) - die LETZTE ist die in
        // der Hand. md_ben_hooded nennt "WP_MELEE", dann "WP_SABER"; vorher
        // galt die erste, und Ben stand ohne Schwert da.
        if (key == "weapon") {
            cur.weapon = wert;
            std::string w = wert;
            for (char& c : w) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
            if (w == "WP_SABER") {
                cur.saberImInventar = true;
            }
        }
        if (key == "playerteam") {
            cur.team = jk2 ? jk2TeamName(wert) : wert;
        }
        if (key == "snd") {   // Pruefung 3
            cur.snd = wert.substr(0, wert.find('/'));
        }
        // saberStyle, gekappt wie NPC_ParseParms (NPC_stats.cpp:4506).
        if (key == "saberstyle") {
            const long n = std::strtol(wert.c_str(), nullptr, 10);
            cur.saberStil = static_cast<int>(std::clamp(n, 1L, 7L));
        }
        if (key == "class") {
            cur.klasse = jk2 ? jk2KlassenName(wert) : wert;
        }
        if (key == "scale" || key == "scalex" || key == "scaley" || key == "scalez") {
            const long n = std::strtol(wert.c_str(), nullptr, 10);
            // 0 setzt das Spiel zwar (NPC_stats.cpp), der Renderer nimmt eine
            // 0 aber je Achse als 1 (G2_misc.cpp "check for scales of 0").
            if (n >= 0 && n != 100) {
                const float f = n == 0 ? 1.0F : static_cast<float>(n) / 100.0F;
                const float roh = static_cast<float>(n) / 100.0F;   // FIX6 P51: s.modelScale = n / 100.0f
                if (key == "scale") {
                    cur.skala[0] = cur.skala[1] = cur.skala[2] = f;
                    cur.skalaSpiel[0] = cur.skalaSpiel[1] = cur.skalaSpiel[2] = roh;
                } else {
                    cur.skala[key[5] - 'x'] = f;
                    cur.skalaSpiel[key[5] - 'x'] = roh;
                }
            }
        }
        if (key == "rank") {
            cur.rang = wert;
        }
        // Zeitleiste 6: Movie Duels "animationstyle" (NPC_stats.cpp:3493,
        // GetIDForString(AnimationstylesTable) - Kurzname oder CS_-Name).
        if (key == "animationstyle") {
            static const char* const kStile[][2] = {
                {"default", "CS_DEFAULT"}, {"anakin", "CS_ANAKIN"}, {"battle_droid", "CS_BATTLEDROID"},
                {"ben_kenobi", "CS_BENKENOBI"}, {"cal_kestis", "CS_CAL_KESTIS"}, {"clone_trooper", "CS_CLONETROOPER"},
                {"darkforces2", "CS_DARKFORCES2"}, {"count_dooku", "CS_COUNT_DOOKU"}, {"galen_marek", "CS_GALEN_MAREK"},
                {"qui_gon_jinn", "CS_QUI_GON_JINN"}, {"grievous", "CS_GRIEVOUS"}, {"jango", "CS_JANGO"}, {"kotor", "CS_KOTOR"},
                {"luke_skywalker", "CS_LUKE_SKYWALKER"}, {"mace_windu", "CS_MACE_WINDU"}, {"maul", "CS_MAUL"},
                {"movie_duels", "CS_MOVIEDUELS"}, {"obiwan", "CS_OBIWAN"}, {"obiwan_ep3", "CS_OBIWAN_EP3"},
                {"palpatine", "CS_PALPATINE"}, {"rebels", "CS_REBELS"}, {"kylo_ren", "CS_KYLO_REN"}, {"rey", "CS_REY"},
                {"vader", "CS_VADER"}, {"yoda", "CS_YODA"}};
            cur.animStil.clear();
            for (const auto& s : kStile) {
                if (sameName(wert, s[0]) || sameName(wert, s[1])) { cur.animStil = s[1]; }
            }
        }
        // rc605: "FP_LEVITATION <n>" (NPC_ParseParms: GetIDForString(FPTable),
        // forcePowerLevel[fp] = n, hoechstens FORCE_LEVEL_5).
        if (key == "fp_levitation") {
            cur.levitation = std::clamp(std::atoi(wert.c_str()), 0, 5);
        }
        if (key.rfind("fp_", 0) == 0) { cur.kraefte[key] = std::clamp(std::atoi(wert.c_str()), 0, 5); }
        // rc605 (Ende, trigger_hurt): "health" n (NPC_ParseParms: COM_ParseInt,
        // stats->health = n).
        if (key == "health") {
            cur.gesundheit = std::atoi(wert.c_str());
        }
        // kotorWeapons und dualPistols: JEDE Zahl schaltet an - auch 0
        // (NPC_stats.cpp:4059 ff. setzt 1, sobald eine Zahl dasteht).
        if (key == "kotorweapons") {
            cur.kotorWeapons = true;
        }
        if (key == "forceuser") {   // KAMPF a
            cur.kraftNutzer = true;
        }
        if (key == "dualpistols") {
            cur.dualPistols = true;
        }
        if (key == "customskin") {
            cur.customSkin = wert;
        }
        if (key == "surfoff" || key == "surfon") {   // mb1a2: NPC_GetSurfaceParms
            std::string wort;
            if (!wert.empty() && wert[0] == '"') {
                const std::size_t e = wert.find('"', 1);
                wort = wert.substr(1, e == std::string::npos ? std::string::npos : e - 1);
            } else {
                std::size_t e = 0;
                while (e < wert.size() && static_cast<unsigned char>(wert[e]) > 32U) { ++e; }
                wort = wert.substr(0, e);
            }
            std::string& liste = key == "surfoff" ? cur.surfOff : cur.surfOn;
            if (!liste.empty()) { liste += ","; }
            liste += wort;
        }
        // walkSpeed / runSpeed (NPC_ParseParms, dl_NPC_stats.cpp:3293 ff.).
        // Ohne sie gingen alle Figuren mit 90 und liefen mit 300 - die
        // Wege dauerten dadurch anders lange als im Spiel.
        // rc601 (bewegung): wie NPC_ParseParms (NPC_stats.cpp:3720-3757, MD):
        // COM_ParseInt, also atoi ("55.9" ist 55); n < 0 wird mit "bad
        // walkSpeed" verworfen, 0 gilt.
        if (key == "walkspeed" || key == "runspeed") {
            const int n = std::atoi(wert.c_str());
            if (n >= 0) {
                (key == "walkspeed" ? cur.walkSpeed : cur.runSpeed) = static_cast<float>(n);
            }
        }
        // rc601 (bewegung): yawSpeed (NPC_stats.cpp:3700-3716, MD) -
        // COM_ParseInt, n <= 0 wird mit "bad yawSpeed" verworfen.
        if (key == "yawspeed") {
            const int n = std::atoi(wert.c_str());
            if (n > 0) {
                cur.yawSpeed = static_cast<float>(n);
            }
        }
        // rc601 (bewegung): fuer die Schwerkraft. "width" setzt mins/maxs
        // [0] und [1] auf -n/n (COM_ParseInt, NPC_stats.cpp:3633-3643);
        // "movetype flyswim" macht einen Flieger (MoveTypeNameToEnum,
        // NPC_stats.cpp:468-487, 3688-3696; Q_stricmp) - PM_FlyMove, keine
        // Schwerkraft.
        if (key == "width") {
            const int n = std::atoi(wert.c_str());
            cur.breite = static_cast<float>(n);
        }
        // rc601 (bewegung, Wege): "height" n -> maxs[2] = n + DEFAULT_MINS_2
        // (NPC_stats.cpp:3645-3672, ausser fliegenden Fahrzeugen) - fuer den
        // Kasten, mit dem STEER::Reached die Ankunft sieht.
        if (key == "height") {
            cur.hoehe = static_cast<float>(std::atoi(wert.c_str()));
        }
        if (key == "crouchheight") {   // Pruefung 3
            cur.hockHoehe = static_cast<float>(std::atoi(wert.c_str()));
        }
        if (key == "movetype") {
            cur.fliegt = sameName(wert, "flyswim");
        }
    }
}

void parseWeaponsDat(const std::string& text, WeaponMap& out) {
    // Aufbau: Kommentare mit //, dann Bloecke in geschweiften Klammern.
    // Anders als bei .npc und .sab steht der NAME nicht vor der Klammer,
    // sondern als Schluessel `weapontype` DARIN.
    WeaponDef def;
    std::string typ;
    int depth = 0;
    std::size_t at = 0;

    auto trim = [](std::string v) {
        std::size_t a = 0;
        std::size_t e = v.size();
        auto sp = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
        while (a < e && sp(v[a])) { ++a; }
        while (e > a && sp(v[e - 1])) { --e; }
        return v.substr(a, e - a);
    };

    while (at < text.size()) {
        std::size_t eol = text.find('\n', at);
        if (eol == std::string::npos) {
            eol = text.size();
        }
        std::string line = trim(text.substr(at, eol - at));
        at = eol + 1;
        const std::size_t slash = line.find("//");
        if (slash != std::string::npos) {
            line = trim(line.substr(0, slash));
        }
        if (line.empty()) {
            continue;
        }
        if (line == "{") {
            ++depth;
            typ.clear();
            def = WeaponDef{};
            continue;
        }
        if (line == "}") {
            --depth;
            if (depth == 0 && !typ.empty()) {
                out[typ] = def;
            }
            typ.clear();
            def = WeaponDef{};
            continue;
        }
        if (depth == 0) {
            continue;
        }
        const std::size_t sp2 = line.find_first_of(" \t");
        if (sp2 == std::string::npos) {
            continue;
        }
        std::string key = line.substr(0, sp2);
        for (char& c : key) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        const std::string val = trim(line.substr(sp2 + 1));
        def.werte[key] = val;   // KAMPF b1
        if (key == "weapontype") { typ = val; }
        else if (key == "weaponmodel") { def.model = val; }
        else if (key == "altweaponmodel") { def.altModel = val; }
        else if (key == "muzzleeffect") { def.muzzleEffect = val; }
        else if (key == "altmuzzleeffect") { def.altMuzzleEffect = val; }
        else if (key == "firetime") {
            def.fireTimeMs = std::atoi(val.c_str());
        }
    }
}

void parseSaberFile(const std::string& text, SaberMap& out) {
    // Derselbe Aufbau wie .npc: Name, geschweifte Klammer, Zeilen mit
    // Schluessel und Wert. Die Schluesselnamen stehen in
    // wp_saberLoad.cpp:1827 ff.
    std::string name;
    int depth = 0;
    SaberDef def;
    std::size_t at = 0;

    auto trim = [](std::string v) {
        std::size_t a = 0;
        std::size_t e = v.size();
        auto sp = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
        while (a < e && sp(v[a])) { ++a; }
        while (e > a && sp(v[e - 1])) { --e; }
        // Werte stehen oft in Anfuehrungszeichen, oft aber auch nicht -
        // saberColor und saberLength kommen nackt. Beides mitnehmen.
        std::string r = v.substr(a, e - a);
        if (r.size() >= 2 && r.front() == '"' && r.back() == '"') {
            r = r.substr(1, r.size() - 2);
        }
        return r;
    };

    while (at < text.size()) {
        std::size_t eol = text.find('\n', at);
        if (eol == std::string::npos) {
            eol = text.size();
        }
        std::string line = trim(text.substr(at, eol - at));
        at = eol + 1;
        const std::size_t slash = line.find("//");
        if (slash != std::string::npos) {
            line = trim(line.substr(0, slash));
        }
        if (line.empty()) {
            continue;
        }
        if (line == "{") {
            ++depth;
            continue;
        }
        if (line == "}") {
            --depth;
            if (depth == 0 && !name.empty()) {
                std::string key = name;
                for (char& c : key) {
                    c = static_cast<char>(
                        std::tolower(static_cast<unsigned char>(c)));
                }
                out[key] = def;
            }
            name.clear();
            def = SaberDef{};
            continue;
        }
        if (depth == 0) {
            name = line;
            def = SaberDef{};
            continue;
        }
        const std::size_t sp2 = line.find_first_of(" \t");
        if (sp2 == std::string::npos) {
            continue;
        }
        std::string key = line.substr(0, sp2);
        for (char& c : key) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        const std::string val = trim(line.substr(sp2 + 1));
        if (key == "name") { def.name = val; }
        else if (key == "sabermodel") { def.model = val; }
        else if (key == "soundon") { def.soundOn = val; }
        else if (key == "soundloop") { def.soundLoop = val; }
        else if (key == "soundoff") { def.soundOff = val; }
        else if (key == "disarmable") { def.nichtEntwaffnbar = std::atoi(val.c_str()) == 0; }   // Pruefung 3
        else if (key == "fallsound1") { def.fallKlang[0] = val; }
        else if (key == "fallsound2") { def.fallKlang[1] = val; }
        else if (key == "fallsound3") { def.fallKlang[2] = val; }
        // rc601 (saber): die Schluessel zum Beruehren (wp_saberLoad.cpp:2794 ff. MD).
        else if (saberKontaktSchluessel(def.kontakt, key, val)) {}
        // Die Kampfstile (Saber_ParseSaberStyle und Verwandte,
        // wp_saberLoad.cpp:1320 ff.; die Namen aus TranslateSaberStyle).
        else if (key == "saberstyle" || key == "saberstylelearned" ||
                 key == "saberstyleforbidden" || key == "singlebladestyle") {
            std::string n = val;
            for (char& c : n) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            static const char* const kStile[] = {"", "fast", "medium", "strong", "desann",
                                                 "tavion", "dual", "staff"};
            int stil = 0;
            for (int s = 1; s < 8; ++s) {
                if (n == kStile[s]) {
                    stil = s;
                }
            }
            if (key == "saberstyle") {
                def.stylesLearned = 1 << stil;
                def.stylesForbidden = 0;
                for (int s = 1; s < 8; ++s) {
                    if (s != stil) {
                        def.stylesForbidden |= 1 << s;
                    }
                }
            } else if (key == "saberstylelearned") {
                def.stylesLearned |= 1 << stil;
            } else if (key == "saberstyleforbidden") {
                def.stylesForbidden |= 1 << stil;
            } else {
                def.singleBladeStyle = stil;
            }
        }
        else if (key == "sabercolor") { def.color = val; }
        // KAMPF: was die Zugwahl liest (wp_saberLoad.cpp: Saber_ParseSwingSound1..3, Saber_ParseAnimSpeedScale,
        // Saber_ParseMaxChain, Saber_ParseLungeAtkMove).
        else if (key == "swingsound1") { def.swingSound[0] = val; }
        else if (key == "swingsound2") { def.swingSound[1] = val; }
        else if (key == "swingsound3") { def.swingSound[2] = val; }
        else if (key == "animspeedscale") {
            try { def.animSpeedScale = std::stof(val); } catch (...) {}
        }
        else if (key == "maxchain") {
            try { def.maxChain = std::stoi(val); } catch (...) {}
        }
        else if (key == "lungeatkmove") {
            def.lungeAtkMove = val;
            for (char& ch : def.lungeAtkMove) { ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch))); }
        }
        // Zeitleiste 6: Saber_ParseReadyAnim (wp_saberLoad.cpp) - GetIDForString(animTable), gross
        else if (key == "readyanim") {
            def.readyAnim = val;
            for (char& ch : def.readyAnim) { ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch))); }
        }
        else if (key == "saberlength") {
            try { def.length = std::stof(val); } catch (...) {}
        }
        else if (key == "saberradius") {
            try { def.radius = std::stof(val); } catch (...) {}
        }
        // --- Je Klinge (wp_saberLoad.cpp:860 ff.) ------------------------
        //
        // saberColor/saberLength/saberRadius ohne Ziffer setzen ALLE acht
        // Klingen, mit Ziffer N (2..7 - mehr kennt die Schluesseltabelle
        // ebenda:2718 ff. nicht) nur Klinge N-1. Laenge unter 4 wird 4,
        // Radius unter 0.25 wird 0.25 - wie Saber_ParseSaberLength und
        // Saber_ParseSaberRadius. Die Felder oben (color, length, radius)
        // bleiben daneben, wie sie waren: roh und nur aus dem Schluessel
        // ohne Ziffer.
        const auto zahl = [&val]() {
            return std::strtof(val.c_str(), nullptr);
        };
        const auto jeKlinge = [&key](const char* vorsatz, int& klinge) {
            const std::string v = vorsatz;
            if (key.compare(0, v.size(), v) != 0) {
                return false;
            }
            std::string rest = key.substr(v.size());
            if (v == "sabercolor" && rest.compare(0, 3, "rgb") == 0) {
                rest = rest.substr(3);
            }
            if (rest.empty()) {
                klinge = -1;
                return true;
            }
            if (rest.size() != 1 || rest[0] < '2' || rest[0] > '7') {
                return false;   // kein Schluessel der Tabelle
            }
            klinge = rest[0] - '1';
            return true;
        };
        const auto setze = [](auto& feld, int klinge, const auto& v) {
            if (klinge < 0) {
                for (auto& x : feld) { x = v; }
            } else {
                feld[static_cast<std::size_t>(klinge)] = v;
            }
        };
        int klinge = -1;
        if (jeKlinge("sabercolor", klinge)) {
            setze(def.bladeColor, klinge, val);
        } else if (jeKlinge("saberlength", klinge)) {
            setze(def.bladeLength, klinge, std::max(4.0F, zahl()));
        } else if (jeKlinge("saberradius", klinge)) {
            setze(def.bladeRadius, klinge, std::max(0.25F, zahl()));
        }
        if (key == "sabertype") {
            def.type = val;
            for (char& c : def.type) {
                c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }
        } else if (key == "numblades") {
            // Ausserhalb 1..8 bricht die Engine mit Com_Error ab
            // (Saber_ParseNumBlades); hier bleibt die Angabe unbeachtet.
            const long n = std::strtol(val.c_str(), nullptr, 10);
            if (n >= 1 && n <= kMaxKlingen) {
                def.numBlades = static_cast<int>(n);
            }
        } else if (key == "bladestyle2start") {
            def.bladeStyle2Start = static_cast<int>(std::strtol(val.c_str(), nullptr, 10));
        } else if (key == "twohanded") {
            def.twoHanded = std::strtol(val.c_str(), nullptr, 10) != 0;
        } else if (key == "holsterplace") {
            // GetIDForString(HolsterTable): "HOLSTER_BACK" und "back" ohne Gross-/Kleinschreibung; Unbekanntes
            // (die .sab von Movie Duels hat "lhipl") bleibt HOLSTER_INVALID, also die Vorgabe nach dem Typ.
            std::string platz = val;
            for (char& c : platz) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
            if (platz.rfind("HOLSTER_", 0) != 0) { platz = "HOLSTER_" + platz; }
            static const char* const kPlaetze[] = {"HOLSTER_NONE", "HOLSTER_RHIP", "HOLSTER_RHIPF", "HOLSTER_RHIPB", "HOLSTER_LHIP", "HOLSTER_LHIPF", "HOLSTER_LHIPB",
                                                   "HOLSTER_BACKU", "HOLSTER_BACKL", "HOLSTER_LCHESTL", "HOLSTER_RCHESTL", "HOLSTER_LCHESTU", "HOLSTER_RCHESTU", "HOLSTER_BACK"};
            for (const char* const bekannt : kPlaetze) {
                if (platz == bekannt) { def.holsterPlatz = platz; }
            }
        } else if (key == "bolttowrist") {
            def.boltToWrist = std::strtol(val.c_str(), nullptr, 10) != 0;
        } else if (key == "noblade") {
            def.noBlade = std::strtol(val.c_str(), nullptr, 10) != 0;
        } else if (key == "noblade2") {
            def.noBlade2 = std::strtol(val.c_str(), nullptr, 10) != 0;
        } else if (key == "nodlight") {   // rc608 Teil 10b: Saber_ParseNoDLight (wp_saberLoad.cpp:2828 MD)
            def.noDlight = std::strtol(val.c_str(), nullptr, 10) != 0;
        } else if (key == "nodlight2") {
            def.noDlight2 = std::strtol(val.c_str(), nullptr, 10) != 0;
        }
    }
}

void leichenEntfernen(Scene& s, const MapData& karte, const LeichenHilfe& h, double endeMs) {
    const bool md = regelwerkMovieDuels();
    const Actor* spieler = nullptr;
    for (const Actor& a : s.actors) {
        if (a.echterSpieler) { spieler = &a; }
    }
    for (Actor& a : s.actors) {
        a.steps.erase(std::remove_if(a.steps.begin(), a.steps.end(), [](const ActorStep& w) { return w.leicheWeg; }), a.steps.end());
        if (a.getoetetMs < 0.0 || a.echterSpieler || a.brushModel > 0 || a.npcType.empty()) { continue; }
        std::string k = a.klasse;
        for (char& c : k) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
        const auto ist = [&k](std::initializer_list<const char*> l) {
            for (const char* n : l) {
                if (k == n) { return true; }
            }
            return false;
        };
        const bool padNull = ist({"CLASS_MOUSE", "CLASS_GONK", "CLASS_R2D2", "CLASS_R5D2", "CLASS_MARK1", "CLASS_MARK2", "CLASS_PROBE", "CLASS_SEEKER", "CLASS_REMOTE",
                                  "CLASS_SENTRY", "CLASS_INTERROGATOR"});
        double pad = 10000.0;
        if (padNull) {
            pad = 0.0;
        } else if (md && ist({"CLASS_SBD", "CLASS_BATTLEDROID", "CLASS_DROIDEKA"}) &&
                   (h.karte == "md_gb_jedi" || h.karte == "md_gb_sith" || h.karte == "md_ga_jedi" || h.karte == "md_ga_sith")) {
            // Die Regel des Spiels selbst: BodyRemovalPadTime (NPC.cpp:438-448 MD) vergleicht den Kartennamen
            // (mapname aus CS_SERVERINFO) mit diesen vier Namen.
            pad = 3000.0;
        }
        const double frei = a.getoetetMs + pad;
        // DeadThink: EF_NODRAW fuer Droiden (MD: groessere Liste, OpenJK/JK2 wie padNull ohne MOUSE, CLASS_INTERROGATOR).
        const bool droide = md ? ist({"CLASS_ATST", "CLASS_GONK", "CLASS_INTERROGATOR", "CLASS_MARK1", "CLASS_MARK2", "CLASS_MOUSE", "CLASS_PROBE", "CLASS_PROTOCOL", "CLASS_R2D2",
                                      "CLASS_R5D2", "CLASS_SEEKER", "CLASS_SENTRY", "CLASS_SBD", "CLASS_BATTLEDROID", "CLASS_DROIDEKA", "CLASS_OBJECT", "CLASS_ASSASSIN_DROID",
                                      "CLASS_SABER_DROID"})
                               : ist({"CLASS_SEEKER", "CLASS_REMOTE", "CLASS_PROBE", "CLASS_MOUSE", "CLASS_GONK", "CLASS_R2D2", "CLASS_R5D2", "CLASS_MARK2", "CLASS_SENTRY"});
        double weg = -1.0;
        // DeadThink (NPC.cpp:653-690 MD): bei Droiden nur EF_NODRAW; die Entity bleibt, NPC_RemoveBody (die Schleife unten)
        // gibt sie frei. Vorher fiel sie hier sofort weg - eine Falle, deren Explosion den Droiden toetet, verlor ihn
        // dadurch im selben Augenblick aus ihrer Spur.
        const double nodraw = (droide && frei <= endeMs) ? frei : -1.0;
        {
            bool schluessel = false;
            if (a.kartenEntity >= 0 && static_cast<std::size_t>(a.kartenEntity) < karte.entities.size()) {
                const std::string* m = karte.entities[static_cast<std::size_t>(a.kartenEntity)].find("message");
                schluessel = m != nullptr && !m->empty();
            }
            double skriptEnde = 0.0;
            for (const ActorStep& w : a.steps) {
                if (!w.path.empty()) { skriptEnde = std::max(skriptEnde, w.endMs); }
            }
            const bool immerWeg = ist({"CLASS_REMOTE", "CLASS_SENTRY", "CLASS_PROBE", "CLASS_INTERROGATOR", "CLASS_MARK2"});
            const bool mitPruefung = (h.team && h.team(a) == "TEAM_ENEMY") || k == "CLASS_PROTOCOL";
            double naechste = frei + 200.0;   // NPCInfo->timeOfDeath = level.time + FRAMETIME * 4
            for (double t = frei + 100.0; t <= endeMs && !schluessel && k != "CLASS_GALAKMECH"; t += 100.0) {
                if (t < skriptEnde) { continue; }
                if (immerWeg) {
                    weg = t;
                    break;
                }
                if (t < naechste) { continue; }
                naechste = t + 1000.0;
                if (mitPruefung && spieler != nullptr) {
                    const ActorState l = a.at(t);
                    const ActorState sp = spieler->at(t);
                    float d2 = 0.0F;
                    for (int q = 0; q < 3; ++q) { d2 += (l.pos[q] - sp.pos[q]) * (l.pos[q] - sp.pos[q]); }
                    if (d2 <= 128.0F * 128.0F) { continue; }   // REMOVE_DISTANCE_SQR
                    float auge[3];
                    float blick[3];
                    if (h.blick && h.blick(t, auge, blick)) {
                        const float dx = l.pos[0] - auge[0];
                        const float dy = l.pos[1] - auge[1];
                        const float dz = l.pos[2] - auge[2];
                        const float gier = std::atan2(dy, dx) * 180.0F / 3.14159265F;
                        const float nick = -std::atan2(dz, std::sqrt(dx * dx + dy * dy)) * 180.0F / 3.14159265F;
                        const auto delta = [](float x, float y) {
                            float v = std::fmod(x - y, 360.0F);
                            if (v > 180.0F) { v -= 360.0F; }
                            if (v < -180.0F) { v += 360.0F; }
                            return std::fabs(v);
                        };
                        if (delta(blick[1], gier) <= 110.0F && delta(blick[0], nick) <= 90.0F) {
                            bool frei2 = true;
                            if (h.spur) {
                                // NPC_ClearLOS(&g_entities[0], ent->currentOrigin) (NPC.cpp:375 MD) -> G_ClearLOS mit
                                // CalcEntitySpot(Spieler, SPOT_HEAD_LEAN) (NPC_senses.cpp:1033-1040, NPC_utils.cpp:135-167 MD):
                                // renderInfo.eyePoint, sonst Ursprung + ps.viewheight.
                                float spAuge[3] = {sp.pos[0], sp.pos[1], sp.pos[2] + kStandAugenhoehe};
                                if (h.augenPunkt && spieler != nullptr) { (void)h.augenPunkt(*spieler, t, spAuge); }
                                const NavVec von{spAuge[0], spAuge[1], spAuge[2]};
                                const NavVec bis{l.pos[0], l.pos[1], l.pos[2]};
                                const NavVec nichts{0.0F, 0.0F, 0.0F};
                                frei2 = h.spur(von, nichts, nichts, bis, kNavKeineEntity, kNavSolid).fraction >= 1.0F;
                            }
                            if (frei2) { continue; }
                        }
                    }
                }
                if (a.feindBeimTod) {
                    weg = t;
                    break;
                }
            }
        }
        if (nodraw >= 0.0) {
            ActorStep unsichtbar;
            unsichtbar.kind = ActorStep::Kind::Gone;
            unsichtbar.startMs = nodraw;
            unsichtbar.endMs = nodraw;
            unsichtbar.leicheWeg = true;
            unsichtbar.nurUnsichtbar = true;
            a.steps.push_back(std::move(unsichtbar));
            std::stable_sort(a.steps.begin(), a.steps.end(), [](const ActorStep& x, const ActorStep& y) { return x.startMs < y.startMs; });
        }
        if (weg >= 0.0) {
            ActorStep gone;
            gone.kind = ActorStep::Kind::Gone;
            gone.startMs = weg;
            gone.endMs = weg;
            gone.leicheWeg = true;
            a.steps.push_back(std::move(gone));
            std::stable_sort(a.steps.begin(), a.steps.end(), [](const ActorStep& x, const ActorStep& y) { return x.startMs < y.startMs; });
        }
    }
}

// rc605 (Ende, Jedi Outcast): der Weg eines Schubs ohne Plan (navKoerperLauf,
// NavSchub; NAVNEW_PushBlocker + BG_AddPushVecToUcmd) als WalkTo-Stueck bis `bis`.
// Einmal je Schub (dieselbe Bahn steht schon da: nichts).
void schubSchrittDazu(Actor& a, const std::shared_ptr<const LaufPlan>& p, double bis) {
    if (!p || p->takte.empty() || !(bis > p->abMs)) { return; }
    for (const ActorStep& st : a.steps) {
        if (st.kind == ActorStep::Kind::WalkTo && st.lauf == p) { return; }
    }
    const double ende = std::min(bis, p->takte.back().t);
    int vmax = 0;
    for (const LaufTakt& k : p->takte) {
        if (k.t <= ende + 0.5) { vmax = std::max(vmax, k.tempo); }
    }
    ActorStep step;
    step.kind = ActorStep::Kind::WalkTo;
    step.startMs = p->abMs;
    step.endMs = ende;
    const NavVec bisOrt = ortBei(*p, ende);
    for (int k = 0; k < 3; ++k) {
        step.from[k] = p->anfang.ort[static_cast<std::size_t>(k)];
        step.to[k] = bisOrt[static_cast<std::size_t>(k)];
        step.laufZiel[k] = step.to[k];
    }
    step.lauf = p;
    step.teilweg = true;
    step.text = "BOTH_WALK1";
    step.value = std::clamp(static_cast<float>(vmax) / kAnimSpeedWalk, kAnimSpeedMin, kAnimSpeedMax);
    a.steps.push_back(std::move(step));
}

// --- Pruefung 2: die Lage einer Figur im Augenblick ihres Todes ----------
namespace {

// Der Plan, der zur Zeit t laeuft: das letzte WalkTo davor oder ein Vorlauf
// (Fallen ab dem Spawn), der bis t reicht - sein Zustand nach dem letzten
// Takt bis t (zustandBei). Ohne Plan steht die Figur: Geschwindigkeit 0, am
// Boden.
}  // namespace

Actor actorOhneStossWege(const Actor& a, const std::vector<std::shared_ptr<const LaufPlan>>* wege) {
    Actor b = a;
    if (wege == nullptr || wege->empty()) { return b; }
    b.steps.erase(std::remove_if(b.steps.begin(), b.steps.end(),
                                 [wege](const ActorStep& st) {
                                     if (st.kind != ActorStep::Kind::WalkTo || !st.lauf) { return false; }
                                     return std::find(wege->begin(), wege->end(), st.lauf) != wege->end();
                                 }),
                  b.steps.end());
    return b;
}

LaufZustand laufZustandBei(const Actor& a, double t) {
    const LaufPlan* plan = nullptr;
    double ab = -1.0e300;
    for (const ActorStep& w : a.steps) {
        if (w.kind == ActorStep::Kind::WalkTo && w.lauf && w.startMs <= t + 0.5 && w.startMs >= ab) {
            plan = w.lauf.get();
            ab = w.startMs;
        }
    }
    for (const auto& [p, bis] : a.vorlaeufe) {
        if (p && p->abMs <= t + 0.5 && t < bis && p->abMs >= ab) {
            plan = p.get();
            ab = p->abMs;
        }
    }
    if (plan == nullptr) {
        LaufZustand z;
        z.amBoden = true;
        return z;
    }
    return zustandBei(*plan, t);
}

namespace {

// Pruefung 3: die Familie einer Beinanimation fuer PM_AdjustStandAnimForSlope
// ("adjust for current legs anim", bg_pmove.cpp:7509-7612 OJ): S1, "" (die
// allgemeine LEGS_LEFTUP/RIGHTUP), S3 .. S7; "?" keine (BOTH_STAND6 und alles
// andere: qfalse).
std::string hangFamilie(const std::string& a) {
    if (a == "BOTH_STAND1") { return "S1"; }
    if (a == "BOTH_STAND2" || a == "BOTH_SABERFAST_STANCE" || a == "BOTH_SABERSLOW_STANCE" || a == "BOTH_CROUCH1IDLE" ||
        a == "BOTH_CROUCH1" || a.rfind("LEGS_LEFTUP", 0) == 0 || a.rfind("LEGS_RIGHTUP", 0) == 0) {
        return "";
    }
    if (a == "BOTH_STAND3") { return "S3"; }
    if (a == "BOTH_STAND4") { return "S4"; }
    if (a == "BOTH_STAND5") { return "S5"; }
    if (a == "BOTH_SABERDUAL_STANCE") { return "S6"; }
    if (a == "BOTH_SABERSTAFF_STANCE") { return "S7"; }
    if (a.size() == 12U && a.rfind("LEGS_S", 0) == 0 && a[7] == '_') { return a.substr(5, 2); }
    return "?";
}
// Seite und Stufe einer Hanganimation (LEGS_S1_LUP3: 'L', 3), 0 sonst.
int hangStufe(const std::string& a, char& seite) {
    if (a.empty() || std::isdigit(static_cast<unsigned char>(a.back())) == 0) { return 0; }
    if (a.rfind("LEGS_LEFTUP", 0) == 0) { seite = 'L'; return a.back() - '0'; }
    if (a.rfind("LEGS_RIGHTUP", 0) == 0) { seite = 'R'; return a.back() - '0'; }
    if (a.size() == 12U && a.rfind("LEGS_S", 0) == 0 && a[7] == '_') {
        seite = a[8];
        return a.back() - '0';
    }
    return 0;
}
std::string hangName(const std::string& familie, char seite, int stufe) {
    if (familie.empty()) { return std::string(seite == 'L' ? "LEGS_LEFTUP" : "LEGS_RIGHTUP") + std::to_string(stufe); }
    return "LEGS_" + familie + (seite == 'L' ? "_LUP" : "_RUP") + std::to_string(stufe);
}

// PM_FootSlopeTrace (bg_pmove.cpp:7187-7325 OJ): die Fussbolzen auf
// currentOrigin[2] + mins[2] + 1, je ein Kasten (+-3, 0..1; ATST +-16)
// interval * 10 hinab (pm->tracemask, ohne sich selbst); diff = links - rechts.
float fussHangDiff(const NavSpurFn& spur, const float l[3], const float r[3], const NavVec& ort, float minsZ, bool atst, int ich) {
    const float interval = atst ? 10.0F : 4.0F;
    const float z0 = ort[2] + minsZ + 1.0F;
    const NavVec mi = atst ? NavVec{-16.0F, -16.0F, 0.0F} : NavVec{-3.0F, -3.0F, 0.0F};
    const NavVec ma = atst ? NavVec{16.0F, 16.0F, 1.0F} : NavVec{3.0F, 3.0F, 1.0F};
    float h[2] = {0.0F, 0.0F};
    const float* fuss[2] = {l, r};
    for (int i = 0; i < 2; ++i) {
        const NavVec a{fuss[i][0], fuss[i][1], z0};
        const NavVec b{fuss[i][0], fuss[i][1], z0 - interval * 10.0F};
        h[i] = spur ? spur(a, mi, ma, b, ich, kNavMaskNpcSolid).endpos[2] : b[2];
    }
    return h[0] - h[1];
}

// buildOnce: je Figur (NPC und Spieler, G_StandardHumanoid oder ATST - fussPunkte liefert nur
// mit den Bolzen) und Denkbild PM_AdjustStandAnimForSlope, wo PM_Footsteps die
// Standanimation setzt. Steht die Figur still auf einer Stelle, deren Boden unter
// dem Kasten eben ist, aendert sich nichts: diff ist dort 0 - das prueft eine
// Spur je Stelle, bevor die Fuesse gerechnet werden.
void hangBeineRechnen(Scene& out, const SzenenHilfe* hilfe) {
    if (hilfe == nullptr || !hilfe->fussPunkte || !hilfe->nav) { return; }
    const std::shared_ptr<const NavWelt> welt = hilfe->nav;
    for (Actor& a : out.actors) {
        // rc608 Teil 10: auch der Spieler. Die Engine laesst ihn nur in der ersten Person aus
        // ("first person doesn't do this": !cg.renderingThirdPerson || cg.zoomMode, bg_pmove.cpp:7454
        // OpenJK, :11497 MD mit BG_AllowThirdPersonSpecialMove, codeJK2 bg_pmove.cpp:4523); cg_thirdPerson
        // steht in JKA auf "1" (cg_main.cpp:414 OpenJK, :623 MD), gezoomt wird in der Vorschau nie. Jedi Outcast:
        // "0" (codeJK2 cg_main.cpp:396), der Waffenwechsel schaltet mit cg_saberAutoThird/cg_gunAutoFirst (beide "1",
        // :409-410) beim Schwert auf die dritte, bei einer Schusswaffe auf die erste Person (g_active.cpp:1708-1714).
        if (a.npcType.empty() || a.brushModel > 0) { continue; }
        const bool atst = sameName(a.klasse, "CLASS_ATST");
        double neuRechnen = -1.0e300;   // client->slopeRecalcTime
        double ende = out.durationMs;
        for (const ActorStep& s : a.steps) { ende = std::max(ende, s.endMs); }
        bool ebenBekannt = false;
        NavVec ebenOrt{};
        bool eben = false;
        // bis zum Ende der Schritte - und solange sich die Beine noch aendern
        // (hoechstens neun Stufen zu je SLOPE_RECALC_INT bis zum Ziel)
        double grenze = ende + kNavDenkMs;
        for (double t = navDenkbildAb(std::max(0.0, a.erscheintMs)); t <= grenze; t += kNavDenkMs) {
            const ActorState st = a.at(t);   // legsAnim mit den Hangbeinen bis hierher
            std::string ziel;
            const bool erstePerson = a.echterSpieler && regelwerkJediOutcast() && !haeltSaber(st);
            if (!erstePerson && hangStandErlaubt(st, st.beineTimerBisMs, t)) {
                NavSpurFn spur = welt->spur;
                if (welt->spurZeit) {
                    spur = [welt, t](const NavVec& s0, const NavVec& mi, const NavVec& ma, const NavVec& e0, int ign, std::uint32_t m) {
                        return welt->spurZeit(s0, mi, ma, e0, ign, m, t);
                    };
                }
                const NavVec ort{st.pos[0], st.pos[1], st.pos[2]};
                if (!ebenBekannt || ort != ebenOrt) {
                    // eben: ein Kasten ueber den ganzen Grundriss (+ der Fusskasten)
                    // trifft dort, wo ein Strahl in der Mitte trifft, auf eine waagrechte Flaeche
                    const float z0 = ort[2] - kFussTiefe + 1.0F;
                    const float tief = (atst ? 10.0F : 4.0F) * 10.0F;
                    const float b = a.halbBreite + (atst ? 16.0F : 3.0F);
                    const NavSpur gross = spur ? spur({ort[0], ort[1], z0}, {-b, -b, 0.0F}, {b, b, 1.0F}, {ort[0], ort[1], z0 - tief}, a.kartenEntity,
                                                     kNavMaskNpcSolid)
                                               : NavSpur{};
                    const NavSpur mitte = spur ? spur({ort[0], ort[1], z0}, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F}, {ort[0], ort[1], z0 - tief},
                                                     a.kartenEntity, kNavMaskNpcSolid)
                                               : NavSpur{};
                    eben = spur && !gross.startsolid && gross.fraction < 1.0F && gross.normal[2] >= 0.999F &&
                           std::fabs(gross.endpos[2] - mitte.endpos[2]) < 0.001F;
                    ebenBekannt = true;
                    ebenOrt = ort;
                }
                float l[3];
                float r[3];
                if (!eben && hilfe->fussPunkte(a, t, l, r)) {
                    ziel = hangStandBeine(spur, l, r, ort, atst, a.kartenEntity, st.animation, t, neuRechnen);
                }
            }
            if (a.hangBeine.empty() ? !ziel.empty() : a.hangBeine.back().second != ziel) {
                a.hangBeine.emplace_back(t, ziel);
                grenze = std::max(grenze, t + 1000.0 + kNavDenkMs);
            }
        }
    }
}

// Die Spur der Welt zur Zeit wann (die Mover stehen, wo sie dann stehen).
NavSpurFn todesSpur(const std::shared_ptr<const NavWelt>& welt, double wann) {
    if (!welt) { return {}; }
    if (welt->spurZeit) {
        return [welt, wann](const NavVec& s0, const NavVec& mi, const NavVec& ma, const NavVec& e0, int ign, std::uint32_t m) {
            return welt->spurZeit(s0, mi, ma, e0, ign, m, wann);
        };
    }
    return welt->spur;
}

// Pruefung 3: was der Tod ausser der Animation ausloest - Klaenge, DeathFX,
// die Waffe verschwindet oder faellt, das Schwert faellt aus der Hand
// (player_die, TossClientItems, WP_SaberLose; bhed/todesanim.h, abwurf.h).
void todesFolgenAnlegen(Scene& out, Actor& a, const ActorState& st, const TodLage& lage, const TodErgebnis& tod, double wann,
                        const SzenenHilfe* hilfe) {
    if (!tod.klaenge.empty() || !tod.effekte.empty()) {
        TodesFolge f;
        f.ms = wann;
        f.figur = a.name;
        f.klaenge = tod.klaenge;
        f.effekte = tod.effekte;
        f.rohZ = st.pos[2];
        out.todesFolgen.push_back(std::move(f));
    }
    // s.weapon = WP_NONE und G_RemoveWeaponModels - das Modell geht aus der Hand
    if (tod.waffe != TodWaffe::Bleibt || tod.schwertFaellt) {
        ActorStep weg;
        weg.kind = ActorStep::Kind::Waffe;
        weg.startMs = wann;
        weg.endMs = wann;
        weg.text = "WP_NONE";
        a.steps.push_back(std::move(weg));
    }
    if (hilfe == nullptr) { return; }
    const NavSpurFn spur = todesSpur(hilfe->nav, wann);
    const float schwer = out.schwerkraft;
    const NavVec ort{st.pos[0], st.pos[1], st.pos[2]};
    const auto gegenstand = [&](TodesAbwurf::Art art, const std::string& waffe, const NavVec& mi, const NavVec& ma, const float zufall[2],
                                bool drehen, std::uint32_t saat) {
        AbwurfStart s = gegenstandAbwurf(ort, st.angles[1], zufall, drehen);
        s.ms = wann;
        s.mins = mi;
        s.maxs = ma;
        // LaunchItem: ohne mins/maxs ITEM_RADIUS 15 (g_items.cpp:961-965 OJ)
        if (mi == NavVec{0.0F, 0.0F, 0.0F} && ma == NavVec{0.0F, 0.0F, 0.0F}) {
            s.mins = {-15.0F, -15.0F, -15.0F};
            s.maxs = {15.0F, 15.0F, 15.0F};
        }
        s.entity = lage.entity;
        s.regel = lage.regel;
        s.schwerkraft = schwer;
        s.saat = saat;
        TodesAbwurf ab;
        ab.figur = a.name;
        ab.art = art;
        ab.waffe = waffe;
        ab.start = s;
        ab.rohZ = st.pos[2];
        ab.bahn = wirfGegenstand(s, spur);
        out.abwuerfe.push_back(std::move(ab));
    };
    if (tod.kristall && hilfe->kraftGegenstand) {
        NavVec mi{};
        NavVec ma{};
        if (hilfe->kraftGegenstand(mi, ma)) {
            const float z[2] = {tod.abwurfZufall[2], 0.0F};
            gegenstand(TodesAbwurf::Art::Kristall, std::string(), mi, ma, z, false, todesSaat(lage.entity, wann + 1.0));
        }
    }
    if (tod.waffe == TodWaffe::Faellt && hilfe->waffenGegenstand) {
        NavVec mi{};
        NavVec ma{};
        if (hilfe->waffenGegenstand(lage.waffe, mi, ma)) {
            const std::string& w = lage.waffe;
            const bool drehen = w != "WP_BOWCASTER" && w != "WP_THERMAL" && w != "WP_TRIP_MINE" && w != "WP_DET_PACK";
            gegenstand(TodesAbwurf::Art::Waffe, w, mi, ma, tod.abwurfZufall, drehen, todesSaat(lage.entity, wann + 2.0));
        }
    }
    if (tod.schwertFaellt && hilfe->handPunkt) {
        float h[3];
        float r[3];
        if (hilfe->handPunkt(a, wann, h, r)) {
            AbwurfStart s;
            s.ms = wann;
            s.ort = {h[0], h[1], h[2]};
            float w[3];
            engineVectoangles(r, w);   // vectoangles( renderInfo.muzzleDir, saber->s.apos.trBase )
            s.winkel = {w[0], w[1], w[2]};
            s.klingeAus = tod.schwertKlingeAus;
            // forcePowerLevel[FP_SABERTHROW]: die .npc (OpenJK, Movie Duels); der
            // Spieler hat ohne Cheats keine (WP_InitForcePowers); Jedi Outcasts
            // WP_SaberLose setzt FORCE_LEVEL_1
            if (lage.regel == TodRegelwerk::JediOutcast) {
                s.wurfStufe = 1;
            } else if (!a.echterSpieler && hilfe->npcs != nullptr) {
                std::string typ = a.npcType;
                for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                if (const auto it = hilfe->npcs->find(typ); it != hilfe->npcs->end()) {
                    if (const auto k = it->second.kraefte.find("fp_saberthrow"); k != it->second.kraefte.end()) { s.wurfStufe = k->second; }
                }
            }
            // WP_SaberLaunch: "default: case FORCE_LEVEL_1" 600, FORCE_LEVEL_2 800, FORCE_LEVEL_3 1200
            s.drehTempo = {0.0F, s.wurfStufe == 2 ? 800.0F : s.wurfStufe == 3 ? 1200.0F : 600.0F, 0.0F};
            s.blick = {st.angles[0], st.angles[1], 0.0F};
            s.spieler = lage.spieler;
            // WP_SaberDrop: soundOff am Schwert (codeJK2 nach dem Team)
            s.ausKlang = lage.regel == TodRegelwerk::JediOutcast
                             ? (lage.spielerTeam ? "sound/weapons/saber/saberoff.wav" : "sound/weapons/saber/enemy_saber_off.wav")
                             : lage.schwertAusKlang;
            s.entity = lage.entity;
            s.regel = lage.regel;
            s.schwerkraft = schwer;
            s.saat = todesSaat(lage.entity, wann + 3.0);
            std::string griff;
            const SaberZustand& s0 = st.saber[0];
            if (s0.art >= 0 && static_cast<std::size_t>(s0.art) < a.saberArten.size()) {
                const SaberArt& art = a.saberArten[static_cast<std::size_t>(s0.art)];
                if (art.modell >= 0 && static_cast<std::size_t>(art.modell) < a.modelle.size()) { griff = a.modelle[static_cast<std::size_t>(art.modell)]; }
                if (hilfe->sabers != nullptr) {
                    std::string n = art.name;
                    for (char& c : n) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                    const auto it = hilfe->sabers->find(n);
                    if (it != hilfe->sabers->end()) {
                        s.fallKlang = it->second.fallKlang;
                        s.sithSchwert = sameName(it->second.type, "SABER_SITH_SWORD");
                    }
                }
            }
            TodesAbwurf ab;
            ab.figur = a.name;
            ab.art = TodesAbwurf::Art::Schwert;
            ab.waffe = griff;
            ab.start = s;
            ab.rohZ = st.pos[2];
            // player_die: self->enemy = attacker - kill (ICARUS) gibt keinen,
            // trigger_hurt sich selbst (kein client: WP_RunSaber zielt nicht)
            // (KAMPF c2: nach einem Schwerttod ist self->enemy der Angreifer - das Zielen auf ihn bildet die Vorschau nicht nach,
            // wie bei den Kampf-Geschossen aus c1: offen)
            ab.zielFrei = lage.mittel == TodMittel::Unbekannt || lage.mittel == TodMittel::Schwert;
            // die Bahn erst, wenn die Szene steht (schwertBahnRechnen)
            out.abwuerfe.push_back(std::move(ab));
        }
    }
}

// G_ClearLOS mit den Scheiben der Karte (gClearLos).
bool sichtFrei(const NavSpurFn& spur, const MapData* karte, const NavVec& von, const NavVec& bis) {
    return gClearLos(spur, karte != nullptr ? &karte->entities : nullptr, von, bis);
}
}  // namespace

// G_ClearLOS (NPC_senses.cpp:929-955 OJ, MD und JK2 gleich): ein Strahl mit
// CONTENTS_OPAQUE, durch hoechstens drei Scheiben (SVF_GLASS_BRUSH, func_glass)
// hindurch, dann mit MASK_OPAQUE weiter.
bool gClearLos(const NavSpurFn& spur, const std::vector<MapEntity>* ents, const NavVec& von, const NavVec& bis) {
    if (!spur) { return true; }
    constexpr std::uint32_t kOpak = 0x00008000U;                      // CONTENTS_OPAQUE
    constexpr std::uint32_t kMaskeOpak = kOpak | 0x00020000U | 0x2U;   // MASK_OPAQUE: OPAQUE|SLIME|LAVA
    const NavVec null{0.0F, 0.0F, 0.0F};
    NavSpur tr = spur(von, null, null, bis, kNavKeineEntity, kOpak);
    for (int scheiben = 0; tr.fraction < 1.0F && scheiben < 3; ++scheiben) {
        const MapEntity* e = ents != nullptr && tr.entity >= 0 && static_cast<std::size_t>(tr.entity) < ents->size()
                                 ? &(*ents)[static_cast<std::size_t>(tr.entity)]
                                 : nullptr;
        const std::string* kl = e != nullptr ? e->find("classname") : nullptr;
        if (kl == nullptr || !sameName(*kl, "func_glass")) { return false; }
        tr = spur(tr.endpos, null, null, bis, tr.entity, kMaskeOpak);
    }
    return tr.fraction >= 1.0F;
}

namespace {

// AngleVectors, nur forward.
NavVec vornAusWinkeln(const NavVec& w) {
    const float p = w[0] * (std::numbers::pi_v<float> / 180.0F);
    const float y = w[1] * (std::numbers::pi_v<float> / 180.0F);
    return {std::cos(p) * std::cos(y), std::cos(p) * std::sin(y), -std::sin(p)};
}

// forcePowersKnown != 0 einer Figur: die Kraefte der .npc mit einer Stufe ueber
// 0 (NPC_ParseParms, nur die Namen der FPTable des Regelwerks) und die Klassen,
// denen NPC_SetMiscDefaultData FP_LEVITATION gibt (NPC_spawn.cpp:272-285 OJ,
// :345-415 MD).
bool kraefteBekannt(const NpcDef& d, const std::string& klasse, TodRegelwerk regel) {
    static const char* const kOj[] = {"fp_heal", "fp_levitation", "fp_speed", "fp_push", "fp_pull", "fp_telepathy",
                                      "fp_grip", "fp_lightning", "fp_saberthrow", "fp_saber_defense", "fp_saber_offense",
                                      "fp_rage", "fp_protect", "fp_absorb", "fp_drain", "fp_see"};
    static const char* const kMd[] = {"fp_destruction", "fp_stasis", "fp_grasp", "fp_repulse", "fp_lightning_strike",
                                      "fp_fear", "fp_deadlysight", "fp_projection", "fp_blast"};
    const bool md = regel == TodRegelwerk::MovieDuels;
    for (const auto& [name, stufe] : d.kraefte) {
        if (stufe <= 0) { continue; }
        bool gilt = false;
        for (const char* n : kOj) { gilt = gilt || name == n; }
        if (md) {
            for (const char* n : kMd) { gilt = gilt || name == n; }
        }
        if (gilt) { return true; }
    }
    if (klasse == "CLASS_BOBAFETT" || klasse == "CLASS_ROCKETTROOPER") { return true; }
    return md && (klasse == "CLASS_MANDALORIAN" || klasse == "CLASS_JANGO" || klasse == "CLASS_JANGODUAL");
}

// WP_SaberFindEnemy (wp_saber.cpp:6317-6407 OJ, MD gleich) fuer das Schwert
// einer toten Figur: saber->enemy ist NULL (WP_SaberLaunch), self->enemy auch
// (sonst zielt WP_RunSaber nicht) - also nur gi.EntitiesInBox um das Schwert.
struct SchwertFeindSuche {
    const Scene* sc = nullptr;
    const Actor* fig = nullptr;
    NavVec blick{};
    TodRegelwerk regel = TodRegelwerk::OpenJK;
    std::function<bool(const Actor&, double, float[3])> augeFn;
    const std::map<std::string, NpcDef>* npcs = nullptr;
    NavPvsFn pvs;
    NavSpurFn spur;
    const MapData* karte = nullptr;

    [[nodiscard]] const NpcDef* defVon(const Actor& b) const {
        if (npcs == nullptr) { return nullptr; }
        std::string typ = b.npcType;
        for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        const auto it = npcs->find(typ);
        return it == npcs->end() ? nullptr : &it->second;
    }
    [[nodiscard]] std::string teamVon(const Actor& b) const {
        if (b.echterSpieler) { return "TEAM_PLAYER"; }
        const NpcDef* d = defVon(b);
        return d != nullptr ? d->team : std::string();
    }
    // G_ClearLOS(self, eyePoint, enemy): SPOT_ORIGIN, dann SPOT_HEAD_LEAN
    [[nodiscard]] bool sieht(const NavVec& auge, const Actor& b, const NavVec& bo, double t) const {
        if (sichtFrei(spur, karte, auge, bo)) { return true; }
        NavVec kopf{bo[0], bo[1], bo[2] + kStandAugenhoehe};   // ohne eyePoint: ps.viewheight
        float e[3];
        if (augeFn && augeFn(b, t, e)) {
            kopf = {e[0], e[1], e[2]};
            if (b.klasse == "CLASS_ATST") { kopf[2] += 28.0F; }
            if (!b.echterSpieler) {   // "always aim from the center of my bbox"
                kopf[0] = bo[0];
                kopf[1] = bo[1];
            }
        }
        return sichtFrei(spur, karte, auge, kopf);
    }
    bool operator()(double t, const NavVec& schwert, const NavVec& hand, const NavVec& auge, NavVec& ort, float& breite,
                    float& hoehe) const {
        const ActorState ich = fig->at(t);
        const NavVec meinOrt{ich.pos[0], ich.pos[1], ich.pos[2]};
        const std::string meinTeam = teamVon(*fig);
        // fwdangles: nur [YAW] gesetzt (PITCH/ROLL im Spiel unbelegt, hier 0)
        const NavVec vorn = vornAusWinkeln({0.0F, blick[1], 0.0F});
        constexpr float kRadius = 400.0F;
        float besteWertung = 0.0F;
        bool gefunden = false;
        for (const Actor& b : sc->actors) {
            if (&b == fig || !b.haveStart || b.brushModel >= 0) { continue; }   // inuse, client
            const ActorState bs = b.at(t);
            if (bs.removed || (b.getoetetMs >= 0.0 && t >= b.getoetetMs)) { continue; }   // health <= 0
            const NavVec bo{bs.pos[0], bs.pos[1], bs.pos[2]};
            // maxs[2]: geduckt die crouchheight
            const float oben = bs.animation.rfind("BOTH_CROUCH", 0) == 0 ? b.hockHoehe : b.hoeheOben;
            // gi.EntitiesInBox(center +- radius): absmin/absmax ueberlappen
            const bool imKasten = bo[0] + b.halbBreite >= schwert[0] - kRadius && bo[0] - b.halbBreite <= schwert[0] + kRadius &&
                                  bo[1] + b.halbBreite >= schwert[1] - kRadius && bo[1] - b.halbBreite <= schwert[1] + kRadius &&
                                  bo[2] + oben >= schwert[2] - kRadius && bo[2] - 24.0F <= schwert[2] + kRadius;
            if (!imKasten) { continue; }
            // WP_SaberValidateEnemy: "not other jedi?" nur fuer NPCs
            const NpcDef* d = defVon(b);
            if (!b.echterSpieler && d != nullptr && kraefteBekannt(*d, b.klasse, regel)) { continue; }
            const float dx = bo[0] - hand[0];
            const float dy = bo[1] - hand[1];
            const float dz = bo[2] - hand[2];
            // saberThrowDistSquared[FP_SABERTHROW]: ab Stufe 3 160000 (4 und 5 wie
            // Movie Duels mit FP_TableLevel, OpenJK liest dort ueber die Tabelle)
            if (dx * dx + dy * dy + dz * dz > 160000.0F) { continue; }
            // InFront(enemy, self, viewangles, 0): in der Ebene, ohne PITCH
            NavVec zu{bo[0] - meinOrt[0], bo[1] - meinOrt[1], 0.0F};
            const float zl = std::sqrt(zu[0] * zu[0] + zu[1] * zu[1]);
            if (zl != 0.0F) {
                zu[0] /= zl;
                zu[1] /= zl;
            }
            const NavVec vornEben = vornAusWinkeln({0.0F, blick[1], blick[2]});
            const bool vorne = zu[0] * vornEben[0] + zu[1] * vornEben[1] + zu[2] * vornEben[2] > 0.0F;
            const float hx = bo[0] - meinOrt[0];
            const float hy = bo[1] - meinOrt[1];
            if ((!vorne || !sieht(auge, b, bo, t)) && (hx * hx + hy * hy > 65536.0F || std::fabs(bo[2] - meinOrt[2]) > 384.0F)) {
                continue;
            }
            const std::string team = teamVon(b);
            if (sameName(team, meinTeam)) { continue; }
            // gi.inPVS(self->currentOrigin, ent->currentOrigin), dann G_ClearLOS
            if (pvs && !pvs(meinOrt, bo)) { continue; }
            if (!sieht(auge, b, bo, t)) { continue; }
            // WP_SaberRateEnemy
            NavVec dir{bo[0] - schwert[0], bo[1] - schwert[1], bo[2] - schwert[2]};
            const float l = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
            if (l != 0.0F) {
                for (float& x : dir) { x /= l; }
            }
            const float wertung = (1.0F - l / kRadius) * (vorn[0] * dir[0] + vorn[1] * dir[1] + vorn[2] * dir[2]);
            if (wertung > besteWertung) {
                besteWertung = wertung;
                gefunden = true;
                ort = bo;
                breite = b.halbBreite;
                hoehe = oben;
            }
        }
        return gefunden;
    }
};

// Pruefung 4a: die Bahn eines Schwerts aus der Hand der toten Figur - erst,
// wenn die Szene steht: WP_SaberThrow/WP_RunSaber fragen je Denkbild die Hand
// und das Auge der Figur, die dann ihre Todesanimation spielt.
void schwertBahnRechnen(const Scene& sc, TodesAbwurf& ab, const SzenenHilfe& hilfe, const MapData* karte) {
    const NavSpurFn spur = todesSpur(hilfe.nav, ab.start.ms);
    const Actor* fig = sc.find(ab.figur);
    SchwertUmfeld u;
    if (fig != nullptr && hilfe.handPunkt) {
        const auto handFn = hilfe.handPunkt;
        const auto augeFn = hilfe.augenPunkt;
        u.haltung = [fig, handFn, augeFn](double t, NavVec& hand, NavVec& auge) {
            float h[3];
            float r[3];
            if (handFn(*fig, t, h, r)) { hand = {h[0], h[1], h[2]}; }
            float e[3];
            if (augeFn && augeFn(*fig, t, e)) {
                auge = {e[0], e[1], e[2]};
            } else {
                const ActorState st = fig->at(t);
                auge = {st.pos[0], st.pos[1], st.pos[2]};   // ohne headBolt: ent.origin
            }
        };
    }
    // Jedi Outcast wirft mit FORCE_LEVEL_1 und fragt nie
    if (fig != nullptr && ab.zielFrei && ab.start.regel != TodRegelwerk::JediOutcast) {
        SchwertFeindSuche f;
        f.sc = &sc;
        f.fig = fig;
        f.blick = ab.start.blick;
        f.regel = ab.start.regel;
        f.augeFn = hilfe.augenPunkt;
        f.npcs = hilfe.npcs;
        if (hilfe.nav) { f.pvs = hilfe.nav->pvs; }
        f.spur = spur;
        f.karte = karte;
        u.feind = f;
    }
    ab.bahn = wirfSchwert(ab.start, spur, u);
}

}  // namespace

void todesFolgenHoehe(Scene& s, const std::shared_ptr<const NavWelt>& welt, const SzenenHilfe& hilfe, const MapData* karte) {
    for (TodesFolge& f : s.todesFolgen) {
        const Actor* a = s.find(f.figur);
        if (a == nullptr) { continue; }
        const float z = a->at(f.ms).pos[2];
        for (TodEffekt& e : f.effekte) { e.ort[2] += z - f.rohZ; }
        f.rohZ = z;
    }
    for (TodesAbwurf& ab : s.abwuerfe) {
        const Actor* a = s.find(ab.figur);
        if (a == nullptr) { continue; }
        const float z = a->at(ab.start.ms).pos[2];
        if (z == ab.rohZ) { continue; }
        ab.start.ort[2] += z - ab.rohZ;
        ab.rohZ = z;
        if (ab.art != TodesAbwurf::Art::Schwert) {
            ab.bahn = wirfGegenstand(ab.start, todesSpur(welt, ab.start.ms));
        }
    }
    // Pruefung 4a: das Schwert folgt der Hand - auch wenn die Figur nicht
    // springt, aendert die Schwerkraft ihre Haltung danach (Leiche)
    SzenenHilfe h = hilfe;
    h.nav = welt;
    for (TodesAbwurf& ab : s.abwuerfe) {
        if (ab.art == TodesAbwurf::Art::Schwert) { schwertBahnRechnen(s, ab, h, karte); }
    }
}

bool hangStandErlaubt(const ActorState& st, double beineBis, double ms) {
    if (st.moving || st.removed || !st.visible) { return false; }
    // SETANIM_FLAG_NORMAL: nur ohne laufenden Timer der Beine
    if (beineBis >= 0.0 && !(beineBis < 1.0e300 && ms > beineBis)) { return false; }
    return hangFamilie(st.animation) != "?";
}

std::string hangStandBeine(const NavSpurFn& spur, const float l[3], const float r[3], const NavVec& ort, bool atst, int ich,
                           const std::string& beine, double t, double& neuRechnen) {
    return hangBeinSchritt(beine, fussHangDiff(spur, l, r, ort, -kFussTiefe, atst, ich), atst, t, neuRechnen);
}

std::string hangBeinSchritt(const std::string& beine, float diff, bool atst, double t, double& neuRechnen) {
    constexpr double kSlopeRecalcInt = 100.0;   // SLOPE_RECALC_INT (bg_pmove.cpp:7441 OJ)
    const float interval = atst ? 10.0F : 4.0F;
    // step 4: LEGS_LEFTUP1..5 / LEGS_RIGHTUP1..5
    char seite = 0;
    int stufe = 0;
    for (int k = 5; k >= 1 && stufe == 0; --k) {
        if (diff >= interval * static_cast<float>(k)) {
            seite = 'L';
            stufe = k;
        }
    }
    for (int k = 5; k >= 1 && stufe == 0; --k) {
        if (diff <= -interval * static_cast<float>(k)) {
            seite = 'R';
            stufe = k;
        }
    }
    if (stufe == 0) { return {}; }
    // die Familie nach legsAnim (nur Menschen; der ATST bleibt bei LEFTUP/RIGHTUP)
    std::string familie;
    if (!atst) {
        familie = hangFamilie(beine);
        if (familie == "?") { return {}; }
    }
    // step 6: steht sie schon am Hang, eine Stufe je SLOPE_RECALC_INT - in der
    // Reihenfolge der Nummern (anims.h: LUP1..5, dann RUP1..5)
    char altSeite = 0;
    const int alt = hangStufe(beine, altSeite);
    if (alt != 0) {
        const int altNr = (altSeite == 'L' ? 0 : 5) + alt;
        const int zielNr = (seite == 'L' ? 0 : 5) + stufe;
        int nr = altNr;
        if (zielNr > altNr && neuRechnen < t) {
            nr = altNr + 1;
            neuRechnen = t + kSlopeRecalcInt;
        } else if (zielNr < altNr && neuRechnen < t) {
            nr = altNr - 1;
            neuRechnen = t + kSlopeRecalcInt;
        }
        return hangName(familie, nr > 5 ? 'R' : 'L', nr > 5 ? nr - 5 : nr);
    }
    // "in a stand of some sort": erst Stufe 1
    const bool stand = atst ? (beine == "BOTH_STAND1" || beine == "BOTH_STAND2" || beine == "BOTH_CROUCH1IDLE")
                            : (beine == "BOTH_STAND1" || beine == "BOTH_STAND2" || beine == "BOTH_SABERFAST_STANCE" ||
                               beine == "BOTH_SABERSLOW_STANCE" || beine == "BOTH_CROUCH1IDLE" || beine == "BOTH_STAND3" ||
                               beine == "BOTH_STAND4" || beine == "BOTH_STAND5" || beine == "BOTH_SABERDUAL_STANCE" ||
                               beine == "BOTH_SABERSTAFF_STANCE");
    if (stand) {
        neuRechnen = t + kSlopeRecalcInt;
        return hangName(familie, seite, 1);
    }
    // ohne Fall in der Liste (BOTH_CROUCH1, beim ATST jede andere): step 7 setzt das Ziel
    return hangName(familie, seite, stufe);
}

namespace {

// Was player_die von `self` liest (bhed/todesanim.h, TodLage).
TodLage todesLage(const Actor& a, const ActorState& st, const LaufZustand& lauf, double wann, bool schonTot,
                  const MapData& map, const SzenenHilfe* hilfe) {
    TodLage l;
    l.regel = regelwerkJediOutcast() ? TodRegelwerk::JediOutcast
                                     : regelwerkMovieDuels() ? TodRegelwerk::MovieDuels : TodRegelwerk::OpenJK;
    for (const char c : a.klasse) { l.klasse.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c)))); }
    l.spieler = a.echterSpieler;
    const MapEntity* spawner = (a.kartenEntity >= 0 && static_cast<std::size_t>(a.kartenEntity) < map.entities.size())
                                   ? &map.entities[static_cast<std::size_t>(a.kartenEntity)]
                                   : nullptr;
    // NPC_Spawn_Do: newent->message = ent->message (NPC_spawn.cpp:1543 OJ)
    if (spawner != nullptr) {
        const std::string* m = spawner->find("message");
        l.schluessel = m != nullptr && !m->empty();
    }
    l.schonTot = schonTot;
    l.beine = st.animation;
    l.torso = st.torsoAnimation.empty() ? st.animation : st.torsoAnimation;
    l.beineTimer = st.beineTimerBisMs < 0.0 ? 0.0 : st.beineTimerBisMs >= 1.0e300 ? -1.0 : std::max(0.0, st.beineTimerBisMs - wann);
    l.beineSeitMs = wann - st.animStartMs;
    l.gier = st.angles[1];
    l.tempo = lauf.tempoVek;
    l.amBoden = lauf.amBoden;
    l.pmZeit = lauf.pmZeit;
    for (std::size_t k = 0; k < 3; ++k) { l.ort[k] = st.pos[k]; }
    l.mins = {-a.halbBreite, -a.halbBreite, -kFussTiefe};
    l.maxs = {a.halbBreite, a.halbBreite, a.hoeheOben};
    l.entity = a.kartenEntity;
    // max_health = health beim Spawnen; damage = o_health (Q3_Interface.cpp:9698 OJ)
    l.maxGesundheit = a.gesundheitStart;
    l.schaden = a.gesundheitStart;
    for (const auto& [t, wert] : a.gesundheitGesetzt) {
        if (t <= wann) { l.schaden = wert; }
    }
    // pos1: der Ort beim Start der letzten ROFF-Bahn auf der Figur (Q3_Play,
    // Q3_Interface.cpp:9781 OJ, nur wenn G_LoadRoff sie fand); sonst nie
    // gesetzt - vec3_origin, G_GetHitLocation gibt dann HL_NONE.
    for (const ActorStep& r : a.steps) {
        if (r.kind == ActorStep::Kind::Roff && r.roffFigur && r.roff && r.roffBahn && r.startMs <= wann) {
            const ActorState vor = a.at(r.startMs);
            for (std::size_t k = 0; k < 3; ++k) { l.treffpunkt[k] = vor.pos[k]; }
        }
    }
    if (hilfe == nullptr) { return l; }
    // trigger_hurt: hurt_touch -> G_Damage mit MOD_TRIGGER_HURT, bei FALLING
    // (spawnflags 32) MOD_FALLING; SHOCK (64) setzt PW_SHOCKED; pos1 =
    // currentOrigin (g_trigger.cpp:1126-1230, g_combat.cpp:6739-6746 OJ).
    if (a.aufprallTodMs >= 0.0 && std::fabs(wann - a.aufprallTodMs) < 0.5) {
        l.mittel = TodMittel::Fallen;
        l.tempo = a.aufprallTempo;
        l.schaden = 1000;
        return l;
    }
    const int ausloeser = hilfe->hurtAusloeser ? hilfe->hurtAusloeser(a.name, wann) : -1;
    if (ausloeser >= 0 && static_cast<std::size_t>(ausloeser) < map.entities.size()) {
        const MapEntity& e = map.entities[static_cast<std::size_t>(ausloeser)];
        const std::string* sf = e.find("spawnflags");
        const int flags = sf != nullptr ? std::atoi(sf->c_str()) : 0;
        l.mittel = (flags & 32) != 0 ? TodMittel::Fallen : TodMittel::TriggerHurt;
        l.geschockt = (flags & 64) != 0;
        const std::string* dmg = e.find("dmg");
        l.schaden = dmg != nullptr ? std::atoi(dmg->c_str()) : 0;
        if (l.schaden == 0) { l.schaden = 5; }   // SP_trigger_hurt: if ( !self->damage ) self->damage = 5
        l.treffpunkt = l.ort;
    }
    // KAMPF c1: G_MissileImpacted -> G_Damage( ..., impact_pos, take, dflags, methodOfDeath, hitLoc ) -> player_die: pos1 = point,
    // o_health-Rechnung mit damage, hitLoc (g_combat.cpp:6738-6746 OJ, :10497-10505 MD)
    if (hilfe->kampfTodLage) {
        float p[3] = {0.0F, 0.0F, 0.0F};
        int ort = -1;
        int schaden = 0;
        bool schwert = false;
        if (hilfe->kampfTodLage(a.name, wann, p, ort, schaden, schwert)) {
            l.treffpunkt = {p[0], p[1], p[2]};
            l.trefferOrt = ort;
            l.schaden = schaden;
            if (schwert) { l.mittel = TodMittel::Schwert; }   // KAMPF c2: MOD_SABER
        }
    }
    if (hilfe->npcs != nullptr) {
        std::string typ = a.npcType;
        for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        const auto it = hilfe->npcs->find(typ);
        if (it != hilfe->npcs->end()) { l.keinRueckstoss = it->second.keinRueckstoss; }
    }
    const std::string figur = a.name;
    const auto hatFn = hilfe->hatAnim;
    const auto dauerFn = hilfe->animDauer;
    const auto bildFn = hilfe->bildDauer;
    l.hat = [figur, hatFn](const std::string& n) { return hatFn && hatFn(figur, n); };
    // PM_AnimLength = numFrames * frameLerp = (numFrames - 1) * frameLerp + frameLerp
    l.laenge = [figur, hatFn, dauerFn, bildFn](const std::string& n) {
        if (!hatFn || !hatFn(figur, n) || !dauerFn || !bildFn) { return 0.0; }
        return std::max(0.0, dauerFn(figur, n)) + std::max(0.0, bildFn(figur, n));
    };
    l.bild = [figur, bildFn](const std::string& n) { return bildFn ? std::max(0.0, bildFn(figur, n)) : 0.0; };
    if (hilfe->rumpfWinkel) {
        float w[3] = {0.0F, 0.0F, 0.0F};
        if (hilfe->rumpfWinkel(a, wann, w)) { l.rumpfWinkel = {w[0], w[1], w[2]}; }
    }
    // Pruefung 3: Waffe, Klinge, Schwert und Team fuer TossClientItems & Co.
    l.waffe = (st.waffe == "drop" || st.waffe.empty()) ? std::string() : st.waffe;
    l.klingeAn = st.saberActive && st.waffe == "WP_SABER";
    l.npcTyp = a.npcType;
    {
        std::string k = map.path;
        const std::size_t s = k.find_last_of('/');
        if (s != std::string::npos) { k = k.substr(s + 1); }
        if (k.size() > 4 && k.compare(k.size() - 4, 4, ".bsp") == 0) { k.resize(k.size() - 4); }
        for (char& c : k) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        l.karte = k;
    }
    const SaberZustand& s0 = st.saber[0];
    if (s0.art >= 0 && static_cast<std::size_t>(s0.art) < a.saberArten.size()) {
        const SaberArt& art = a.saberArten[static_cast<std::size_t>(s0.art)];
        l.schwertAusKlang = art.soundOff;
        if (hilfe->sabers != nullptr) {
            std::string n = art.name;
            for (char& c : n) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            const auto it = hilfe->sabers->find(n);
            if (it != hilfe->sabers->end()) { l.nichtEntwaffnbar = it->second.nichtEntwaffnbar; }
        }
    }
    if (hilfe->npcs != nullptr) {
        std::string typ = a.npcType;
        for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        if (const auto it = hilfe->npcs->find(typ); it != hilfe->npcs->end()) {
            l.spielerTeam = sameName(it->second.team, "TEAM_PLAYER");
            l.kotorWaffen = it->second.kotorWeapons;
        }
    }
    if (hilfe->handPunkt) {
        const std::function<bool(const Actor&, double, float[3], float[3])> hand = hilfe->handPunkt;
        const std::shared_ptr<const NavWelt> welt = hilfe->nav;
        const NavVec ort = l.ort;
        const int ent = l.entity;
        const Actor* fig = &a;
        l.handFrei = [hand, welt, ort, ent, fig, wann]() {
            float h[3];
            float r[3];
            if (!hand(*fig, wann, h, r) || !welt || !welt->spur) { return true; }
            // WP_SaberLaunch (wp_saber.cpp:6609-6620 OJ): die Hand mit Kasten 3
            // nicht im Festen, der Strahl vom Ursprung zur Hand frei (MASK_SOLID)
            constexpr std::uint32_t kMaske = kNavSolid | kNavTerrain;
            const NavVec hp{h[0], h[1], h[2]};
            const NavSpur a1 = welt->spur(hp, {-3.0F, -3.0F, -3.0F}, {3.0F, 3.0F, 3.0F}, hp, kNavKeineEntity, kMaske);
            if (a1.startsolid || a1.allsolid) { return false; }
            const NavSpur a2 = welt->spur(ort, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F}, hp, ent, kMaske);
            return !(a2.startsolid || a2.allsolid || a2.fraction < 1.0F);
        };
    }
    if (hilfe->nav) {
        const std::shared_ptr<const NavWelt> welt = hilfe->nav;
        if (welt->spurZeit) {
            l.spur = [welt, wann](const NavVec& s0, const NavVec& mi, const NavVec& ma, const NavVec& e0, int ign, std::uint32_t m) {
                return welt->spurZeit(s0, mi, ma, e0, ign, m, wann);
            };
        } else {
            l.spur = welt->spur;
        }
    }
    return l;
}

}  // namespace

// Der eigentliche Aufbau.
//
// signals kommt fertig von aussen (clock.cpp, collectSignals) - frueher gab
// es dafuer einen zweiten Durchgang durch DIESE Funktion, den aber nur die
// Szene kannte. Jetzt teilen sich alle drei Auswerter dieselbe Sammlung.
Scene buildOnce(const Script& s, const MapData& map,
                const std::map<std::string, double>& signals,
                const SzenenHilfe* hilfe) {
    Scene out;
    // --- rc601 (bewegung, Review): g_gravity der Karte -------------------
    //
    // SP_worldspawn: G_SpawnString( "gravity", "800", &s ) und
    // cvar_set( "g_gravity", s ) (g_spawn.cpp:1698-1704 MD) - der Wert ist
    // atof des Textes. Die worldspawn ist die erste Entity der Karte.
    for (const MapEntity& e : map.entities) {
        if (e.classname != "worldspawn") { continue; }
        if (const std::string* g = e.find("gravity")) {
            out.schwerkraft = static_cast<float>(std::atof(g->c_str()));
        }
        break;
    }

    // Jeder affect-Block gehoert zu einer Figur. Die Uhr laeuft dabei auf
    // der OBERSTEN Ebene weiter - genau wie in timeline.h: ein affect haelt
    // den Ablauf nicht an, sein Inhalt laeuft parallel.
    double now = 0.0;

    // --- Entfernte Figuren, erst am Schluss zugeordnet -------------------
    //
    // `remove ( "win1" )` nennt ein ZIEL, und das ist fast nie die Figur des
    // umgebenden affect-Blocks: in den 40 Skripten dieser Mission stehen 38
    // der 56 Entfernungen INNERHALB eines affect, und sie treffen jemand
    // anderen.
    //
    // Die Schritte darum nicht sofort setzen, sondern hier merken. Zwei
    // Gruende, und beide sind handfest:
    //
    //   1. `actor` ist ein Zeiger in out.actors. Waehrend der Schleife eine
    //      weitere Figur anzulegen, weil das Ziel noch keine hat, laesst
    //      diesen Zeiger ins Leere zeigen - der Vektor waechst um.
    //   2. Ein Skript darf jemanden entfernen, dessen eigener affect-Block
    //      erst SPAETER kommt. Zur Entfernungszeit gibt es die Figur noch
    //      nicht.
    //
    // Name und Zeitpunkt, in Reihenfolge.
    std::vector<std::pair<std::string, double>> entfernt;
    // kill ist NICHT remove: die Figur stirbt und bleibt liegen (siehe
    // unten bei der Zuordnung).
    std::vector<std::pair<std::string, double>> getoetet;
    // rc601 (bewegung, Wege): Wegnetz und Spuren der Karte, beim ersten
    // Laufziel geholt (SzenenHilfe::nav, sonst aus den Entities).
    std::shared_ptr<const NavWelt> navWelt;

    // rc602: eine Figur anlegen - fuer den Namen eines affect (der Spawner
    // wird gesucht) oder fuer eine beim Kartenstart gespawnte Figur, die ihren
    // Spawner mitbringt (festerSpawner, siehe SzenenHilfe::kartenFiguren).
    // Der Inhalt ist der bisherige Aufbau aus der affect-Schleife.
    const auto figurAnlegen = [&](const std::string& name, const MapEntity* festerSpawner) {
            Actor fresh;
            fresh.name = name;
            // Startort aus dem Spawner.
            // Erst der Spawner (der traegt den NPC_type), sonst irgendeine
            // Entity dieses Namens - Tuer, Plattform, Raumschiff.
            // rc602: eine Kartenfigur bringt ihren Spawner mit (festerSpawner).
            // rc604 jk2: "kyle" ist in Jedi Outcast der Spieler (Entity 0,
            // script_targetname "kyle", codeJK2/game/g_client.cpp:1620) -
            // ICARUS findet ihn vor jedem gleichnamigen Spawner.
            const bool jk2Spieler = festerSpawner == nullptr && regelwerkJediOutcast() && sameName(name, "kyle");
            const MapEntity* sp = jk2Spieler                ? nullptr
                                  : festerSpawner != nullptr ? festerSpawner
                                                             : findSpawner(map, name);
            if (sp == nullptr && !jk2Spieler) {
                sp = findNamed(map, name);
            }
            // Der Spieler: kein Spawner, er steht beim Laden am
            // info_player_start (SP_info_player_start / SelectSpawnPoint).
            const bool istSpieler = sp == nullptr && (sameName(name, "player") || jk2Spieler);
            if (istSpieler) {
                for (const MapEntity& e : map.entities) {
                    if (e.classname == "info_player_start") {
                        sp = &e;
                        break;
                    }
                }
                // Ohne info_player_start (Duell- und MP-Karten): wie
                // SelectSpawnPoint ein anderer Startpunkt.
                for (const MapEntity& e : map.entities) {
                    if (sp == nullptr && e.classname.rfind("info_player_", 0) == 0 && !e.origin.empty()) {
                        sp = &e;
                    }
                }
            }
            if (sp != nullptr) {
                if (!sp->origin.empty()) {
                    readVec(sp->origin, fresh.start);
                    fresh.haveStart = true;
                } else if (const std::string* mdl0 = sp->find("model")) {
                    // Ein Brush-Modell OHNE origin-Brush: currentOrigin ist
                    // dann 0 0 0, und Q3_Lerp2Pos bewegt es ganz normal von
                    // dort. Vorher blieb so eine Entity stehen - die meisten
                    // skriptgesteuerten func_door und func_static sind so
                    // gebaut.
                    if (!mdl0->empty() && (*mdl0)[0] == '*') {
                        fresh.haveStart = true;
                    }
                }
                if (const std::string* lin = sp->find("linear")) {
                    fresh.linearBewegung = (std::atoi(lin->c_str()) != 0);
                }
                // Blickrichtung: die Engine kennt ZWEI Schluessel dafuer.
                //
                // code/game/g_spawn.cpp, Feldtabelle:
                //     {"angles", FOFS(s.angles), F_VECTOR},
                //     {"angle",  FOFS(s.angles), F_ANGLEHACK},
                //
                // Beide schreiben in dasselbe Feld. "angles" nimmt alle drei
                // Werte, "angle" nur den Gierwinkel - und setzt die anderen
                // beiden ausdruecklich auf null (G_ParseField, F_ANGLEHACK:
                // [0] = 0; [1] = v;). Wer beide angibt, bei dem gewinnt der
                // SPAETERE, weil die Engine die Schluessel der Reihe nach
                // abarbeitet.
                //
                // Vorher stand hier nur "angle". Eine Karte mit
                // "angles" "0 270 0" - und das ist die haeufigere
                // Schreibweise - liess jede Figur nach Norden schauen.
                for (const auto& [k, v] : sp->keys) {
                    std::string lk = k;
                    for (char& c : lk) {
                        c = static_cast<char>(std::tolower(
                            static_cast<unsigned char>(c)));
                    }
                    if (lk == "angles") {
                        readVec(v, fresh.startAngles);
                    } else if (lk == "angle") {
                        float gier = 0.0F;
                        if (parseFloat(v, gier)) {
                            fresh.startAngles[0] = 0.0F;
                            fresh.startAngles[1] = gier;
                            fresh.startAngles[2] = 0.0F;
                        }
                    }
                }
                // func_door, func_plat und func_train LOESCHEN ihre Winkel:
                // "angle" ist dort die Bewegungsrichtung, keine Stellung
                // (G_SetMovedir, g_utils.cpp:713; g_mover.cpp:1646, 2084).
                if (sp->classname == "func_door" || sp->classname == "func_plat" ||
                    sp->classname == "func_train") {
                    for (float& w : fresh.startAngles) { w = 0.0F; }
                }
                // "model" "*12" -> Brush-Modell 12.
                if (const std::string* mdl = sp->find("model")) {
                    if (!mdl->empty() && (*mdl)[0] == '*') {
                        int nummer = -1;
                        fresh.brushModel =
                            parseInt(mdl->substr(1), nummer) ? nummer : -1;
                    }
                }
                // rc602: bei einem NPC_* entscheidet die Spawnfunktion der Klasse
                // (bhed/npcklasse.h) - SP_NPC_Droid_R2D2 setzt "r2d2", auch ohne
                // und sogar GEGEN einen NPC_type-Schluessel; SP_NPC_Reborn nur,
                // wenn keiner steht. Vorher galt immer der Schluessel und nur
                // ohne ihn eine Naeherung aus dem Namen (typeFromClassname).
                if (isNpcSpawner(*sp)) {
                    fresh.npcType = effektiverNpcTyp(*sp);
                    fresh.kartenEntity = static_cast<int>(sp - map.entities.data());
                } else if (sp->classname == "misc_atst_drivable") {
                    // rc604: SP_misc_atst_drivable (code/game/g_misc.cpp:3077-3125
                    // OpenJK, :3176 MD): models/players/atst/model.glm, NPC_type
                    // "atst" (NPC_PrecacheAnimationCFG), modelScale 1 1 1.
                    fresh.npcType = "atst";
                } else if (const std::string* t = sp->find("NPC_type")) {
                    // Andere Klassen mit dem Schluessel (misc_model_breakable ...).
                    fresh.npcType = *t;
                }
                if (istSpieler) {
                    fresh.npcType = "player";
                }
            }
            // walkSpeed/runSpeed aus der .npc (Vorgabe 90/300).
            const NpcDef* npcDef = nullptr;
            if (hilfe != nullptr && hilfe->npcs != nullptr && !fresh.npcType.empty()) {
                for (const auto& [typ, def] : *hilfe->npcs) {
                    if (typ.size() != fresh.npcType.size()) { continue; }
                    bool gleich = true;
                    for (std::size_t z = 0; z < typ.size(); ++z) {
                        if (std::tolower(static_cast<unsigned char>(typ[z])) !=
                            std::tolower(static_cast<unsigned char>(fresh.npcType[z]))) {
                            gleich = false;
                            break;
                        }
                    }
                    if (!gleich) { continue; }
                    // rc601 (bewegung): 0 gilt (siehe NpcDef::walkSpeed).
                    if (def.walkSpeed >= 0.0F) { fresh.gehTempo = def.walkSpeed; }
                    if (def.runSpeed >= 0.0F) { fresh.laufTempo = def.runSpeed; }
                    npcDef = &def;
                    break;
                }
            }
            // rc601 (bewegung): das Tempo beim Spawnen festhalten - der Ablauf
            // braucht es (ablaufTempo), und gehTempo/laufTempo aendert das
            // Skript gleich.
            // rc601 (bewegung): die Drehrate aus yawSpeed der .npc, und wer
            // der Spieler selbst ist (kein NPC).
            // rc601 (bewegung, Durchsicht 2): dazu die Schwierigkeit
            // (npcWerteBeimSpawnen) - auch auf die Vorgabe yawSpeed 90
            // (NPC_stats.cpp:2324 MD). Nur NPCs: der Spieler laeuft nicht
            // durch NPC_Begin.
            if (npcDef != nullptr && !istSpieler) {
                float yaw = npcDef->yawSpeed > 0.0F ? npcDef->yawSpeed : 90.0F;
                npcWerteBeimSpawnen(*npcDef, fresh.npcType,
                                    hilfe != nullptr ? hilfe->schwierigkeit : kSchwierigkeitVorgabe, yaw, fresh.gehTempo,
                                    fresh.laufTempo);
                fresh.startDrehrate = turnRateFor(yaw);
            }
            fresh.spawnGehTempo = fresh.gehTempo;
            fresh.spawnLaufTempo = fresh.laufTempo;
            fresh.echterSpieler = istSpieler;
            // Waffe und Schwerter beim Spawnen. spawnflags braucht es nur
            // fuer die Vorgabewaffe (SFB_RIFLEMAN, SFB_PHASER).
            int spawnflags = 0;
            if (sp != nullptr) {
                if (const std::string* sf = sp->find("spawnflags")) {
                    spawnflags = std::atoi(sf->c_str());
                }
            }
            ausstattungBeimSpawnen(fresh, npcDef, hilfe, spawnflags);
            // rc601 (bewegung, R5): NPC_UpdateAngles (NPC_utils.cpp:274-290
            // MD) - WP_EMPLACED_GUN dreht mit yawSpeed 20, ein Rocket Trooper
            // ohne Feind mit 1 ("just slowly lookin' around"). SET_ENEMY bildet
            // behaved nicht nach: der Rocket Trooper gilt als ohne Feind.
            if (fresh.startWaffe == "WP_EMPLACED_GUN") {
                fresh.festeDrehrate = turnRateFor(20.0F);
            } else if (npcDef != nullptr && sameName(npcDef->klasse, "CLASS_ROCKETTROOPER")) {
                fresh.festeDrehrate = turnRateFor(1.0F);
            }
            // rc601 (bewegung, Durchsicht 2): die Klasse fuer npcDrehrate (die
            // Waffe zaehlt je Denkbild, auch nach SET_WEAPON).
            fresh.raketenTruppler = npcDef != nullptr && sameName(npcDef->klasse, "CLASS_ROCKETTROOPER");
            fresh.rang = npcDef != nullptr ? npcDef->rang : std::string();   // rc601 integ
            fresh.animStil = npcDef != nullptr ? npcDef->animStil : std::string();   // Zeitleiste 6
            fresh.klasse = npcDef != nullptr ? npcDef->klasse : std::string();   // rc605 fix605
            // rc605: NPC-Spruenge (NPC_spawn.cpp:588-602 MD; NPC_JumpAnimation).
            if (npcDef != nullptr && !regelwerkJediOutcast()) {
                fresh.kannSpringen = npcKannSpringen(npcDef->klasse, npcDef->levitation);
                fresh.levitation = npcDef->levitation;   // rc605 (Rest)
                fresh.sprungAnim = npcSprungAnim(navMovieDuelsRegeln(), npcDef->klasse, npcDef->weapon, npcDef->rang);
            }
            // rc605 (Ende, trigger_hurt): Lebenspunkte wie NPC_Begin. Das
            // "health" des Spawners geht an den NPC (NPC_Spawn_Do: newent->health
            // = ent->health, NPC_spawn.cpp:2699 MD); steht es, gilt es (ebenda
            // :1768-1771, danach health = max_health :2019-2026). Sonst
            // stats.health der .npc nach g_spskill: Movie Duels fuer alle
            // ceil(h * 0.75 + h / 4 * skill) (:1772-1800); OpenJK ausser
            // CLASS_REBORN/SHADOWTROOPER/JEDI - die Bosse tavion_sith_sword,
            // tavion_scepter, kyle_boss, alora_dual, alora_boss mit derselben
            // Formel, die anderen h += h / 4 * skill (code/game/NPC_spawn.cpp:
            // 1038-1066 OpenJK); Jedi Outcast ausser denselben Klassen h += h / 4
            // * skill (codeJK2/game/NPC_spawn.cpp:820-837). Sonst 100.
            if (npcDef != nullptr || (sp != nullptr && isNpcSpawner(*sp))) {
                const std::string* kh = sp != nullptr ? sp->find("health") : nullptr;
                const int karte = kh != nullptr ? std::atoi(kh->c_str()) : 0;
                const int skill = hilfe != nullptr ? hilfe->schwierigkeit : kSchwierigkeitVorgabe;
                if (karte != 0) {
                    fresh.gesundheitStart = karte;
                } else if (npcDef != nullptr && npcDef->gesundheit != 0) {
                    int h = npcDef->gesundheit;
                    const auto bossFormel = [&h, skill] {
                        h = static_cast<int>(std::ceil(static_cast<float>(h) * 0.75F +
                                                       static_cast<float>(h) / 4.0F * static_cast<float>(skill)));
                    };
                    const bool jedi = sameName(npcDef->klasse, "CLASS_REBORN") || sameName(npcDef->klasse, "CLASS_SHADOWTROOPER") ||
                                      sameName(npcDef->klasse, "CLASS_JEDI");
                    if (navMovieDuelsRegeln()) {
                        bossFormel();
                    } else if (!jedi) {
                        const bool boss = !regelwerkJediOutcast() &&
                                          (sameName(fresh.npcType, "tavion_sith_sword") || sameName(fresh.npcType, "tavion_scepter") ||
                                           sameName(fresh.npcType, "kyle_boss") || sameName(fresh.npcType, "alora_dual") ||
                                           sameName(fresh.npcType, "alora_boss"));
                        if (boss) {
                            bossFormel();
                        } else {
                            h += h / 4 * skill;
                        }
                    }
                    fresh.gesundheitStart = h;
                }
                // rc605 (Ende): NPC_SetMiscDefaultData - ps.stats[STAT_ARMOR] fuer
                // CLASS_ASSASSIN_DROID (250, code/game/NPC_spawn.cpp:311-319 OpenJK; 100,
                // NPC_spawn.cpp:438-446 MD) und CLASS_DROIDEKA (100, MD :447-456).
                if (npcDef != nullptr) {
                    if (sameName(npcDef->klasse, "CLASS_ASSASSIN_DROID") && !regelwerkJediOutcast()) {
                        fresh.ruestungStart = navMovieDuelsRegeln() ? 100 : 250;
                    } else if (sameName(npcDef->klasse, "CLASS_DROIDEKA") && navMovieDuelsRegeln()) {
                        fresh.ruestungStart = 100;
                    }
                }
            }
            // rc601 (bewegung, gemeinsam mit saber): ein NPC_spawner mit
            // spawnflags 32 (SFB_CINEMATIC) beginnt in BS_CINEMATIC
            // (NPC_SetMiscDefaultData, NPC_spawn.cpp:315-319).
            if (sp != nullptr && isNpcSpawner(*sp) && (spawnflags & 32) != 0) {
                ActorStep kino;
                kino.kind = ActorStep::Kind::Verhalten;
                kino.text = "BS_CINEMATIC";
                fresh.steps.push_back(std::move(kino));
            }
            // --- rc601 (bewegung): was die Schwerkraft wissen muss ----------
            //
            // Die Breite des Kastens ("width", sonst 16), die spawnflags
            // (SFB_STARTINSOLID 128 laesst G_CheckInSolid aus), und wer gar
            // nicht faellt (NPC_SetMiscDefaultData, NPC_spawn.cpp:646-670,
            // 940-1006 in Movie Duels):
            //   * Flieger: TEAM_PLAYER CLASS_SEEKER; TEAM_ENEMY CLASS_PROBE,
            //     _REMOTE, _GLIDER, _INTERROGATOR, _SENTRY (ps.gravity = 0,
            //     MT_FLYSWIM), dazu "movetype flyswim" aus der .npc.
            //     OpenJK kennt CLASS_GLIDER hier nicht.
            //   * Fahrzeuge (CLASS_VEHICLE): kein Fallen im Wegplaner - Pruefung
            //     4b: sie fallen in schwerkraft.cpp nach ihrer .veh (Laeufer,
            //     Tiere, Jaeger ohne Pilot mit Schwerkraft; Gleiter mit
            //     hoverHeight per PM_HoverTrace).
            //   * JSF_AMBUSH (spawnflags 16, "CEILING") haengt (client->noclip)
            //     bei TEAM_PLAYER CLASS_JEDI, _KYLE, _AHSOKA, _JEDIMASTER,
            //     _LUKE und TEAM_ENEMY CLASS_TAVION, _ALORA, _GALEN, _REBORN
            //     mit WP_SABER, _DESANN, _SITHLORD, _BOC, _VADER,
            //     _SHADOWTROOPER. OpenJK: JEDI/KYLE/LUKE und TAVION/ALORA/
            //     REBORN mit Klinge/DESANN/SHADOWTROOPER.
            fresh.spawnflags = spawnflags;
            if (npcDef != nullptr) { fresh.fahrzeug = npcDef->fahrzeug; }   // Pruefung 4b
            if (npcDef != nullptr && npcDef->breite >= 0.0F) {
                fresh.halbBreite = npcDef->breite;
            }
            if (npcDef != nullptr && npcDef->hoehe >= 0.0F) {
                fresh.hoeheOben = npcDef->hoehe - 24.0F;   // rc601 (bewegung, Wege): n + DEFAULT_MINS_2
            }
            if (npcDef != nullptr && npcDef->hockHoehe >= 0.0F) {
                fresh.hockHoehe = npcDef->hockHoehe - 24.0F;   // Pruefung 3: n + DEFAULT_MINS_2
            }
            // rc601 (bewegung, R6): die Stufe je Klasse (PM_StepSlideMove,
            // bg_slidemove.cpp:384-416 MD): CLASS_ATST 70, CLASS_RANCOR 48
            // bzw. mit spawnflags 1 (Mutant) 64, sonst maxs[2] <= 0 nur 4.
            if (npcDef != nullptr && sameName(npcDef->klasse, "CLASS_ATST")) {
                // rc604 fix604 (JK2): Jedi Outcast 66 (codeJK2/game/bg_slidemove.cpp:297-301)
                fresh.stufe = regelwerkJediOutcast() ? 66.0F : 70.0F;
            } else if (npcDef != nullptr && sameName(npcDef->klasse, "CLASS_RANCOR")) {
                fresh.stufe = (spawnflags & 1) != 0 ? 64.0F : 48.0F;
            } else if (fresh.hoeheOben <= 0.0F) {
                fresh.stufe = 4.0F;
            }
            if (npcDef != nullptr) {
                const auto klasse = [npcDef](std::initializer_list<const char*> namen) {
                    for (const char* n : namen) {
                        if (sameName(npcDef->klasse, n)) { return true; }
                    }
                    return false;
                };
                const bool spielerTeam = sameName(npcDef->team, "TEAM_PLAYER");
                const bool feindTeam = sameName(npcDef->team, "TEAM_ENEMY");
                fresh.ohneSchwerkraft =
                    npcDef->fliegt || klasse({"CLASS_VEHICLE"}) || (spielerTeam && klasse({"CLASS_SEEKER"})) ||
                    (feindTeam && klasse({"CLASS_PROBE", "CLASS_REMOTE", "CLASS_GLIDER", "CLASS_INTERROGATOR",
                                          "CLASS_SENTRY"}));
                const bool lauerer =
                    (spielerTeam && klasse({"CLASS_JEDI", "CLASS_KYLE", "CLASS_AHSOKA", "CLASS_JEDIMASTER",
                                            "CLASS_LUKE"})) ||
                    (feindTeam && (klasse({"CLASS_TAVION", "CLASS_ALORA", "CLASS_GALEN", "CLASS_DESANN",
                                           "CLASS_SITHLORD", "CLASS_BOC", "CLASS_VADER", "CLASS_SHADOWTROOPER"}) ||
                                   (klasse({"CLASS_REBORN"}) && sameName(npcDef->weapon, "WP_SABER"))));
                fresh.haengtAnfangs = lauerer && (spawnflags & 16) != 0 && sp != nullptr && isNpcSpawner(*sp);
            }
            out.actors.push_back(std::move(fresh));
    };

    for (std::size_t i = 0; i < s.nodes.size(); ++i) {
        const Node& n = s.nodes[i];
        if (n.kind != Node::Kind::Command) {
            continue;
        }
        if (n.name == "wait" && !n.args.empty() &&
            n.args[0].kind != Arg::Kind::String) {
            now += readMs(n.args[0].text);
            continue;
        }
        // remove / kill auf der OBERSTEN Ebene.
        //
        // CQuake3GameInterface::Remove (Q3_Interface.cpp:9712) sucht das
        // Ziel ueber targetname und entfernt ALLE, die so heissen - eine
        // while-Schleife ueber G_Find. Danach ist die Entity fort und kommt
        // nicht wieder.
        //
        // "self" und "enemy" sind Sonderfaelle. Auf oberster Ebene gibt es
        // kein self - der Skripttraeger ist keine Figur -, also uebergehen
        // wir sie hier.
        if ((n.name == "remove" || n.name == "kill") && !n.args.empty()) {
            const std::string& ziel = n.args[0].text;
            if (ziel != "self" && ziel != "enemy" && !ziel.empty()) {
                (n.name == "kill" ? getoetet : entfernt).emplace_back(ziel, now);
            }
            continue;
        }
        if (n.name != "affect" || n.args.empty()) {
            continue;
        }

        const std::string name = n.args[0].text;
        Actor* actor = nullptr;
        // GetByName sucht ohne Gross/klein (Q_strupr, Q3_Interface.cpp).
        for (Actor& a : out.actors) {
            if (sameName(a.name, name)) {
                actor = &a;
            }
        }
        if (actor == nullptr) {
            figurAnlegen(name, nullptr);
            actor = &out.actors.back();
        }

        // Den Block durchgehen. Die Uhr der Figur beginnt beim Stand des
        // affect und laeuft in ihrem eigenen Takt weiter.
        double t = now;
        // Gehen, wenn WALKING gesetzt und RUNNING nicht (RUNNING geht vor).
        //
        // rc601 (bewegung): ohne Schalter entscheidet das Verhalten. Nur
        // NPC_BSCinematic ruft NPC_MoveToGoal ohne BUTTON_WALKING (dann gilt
        // runSpeed); NPC_BSDefault setzt es vorher (AI_Default.cpp:1066-1081,
        // ebenso jedi_patrol, AI_Jedi.cpp:10176), und STEER::Activate nimmt
        // dann walkSpeed (g_navigator.cpp:3990-3997). SCF_RUNNING geht immer
        // vor.
        const auto verhaltenBei = [actor](double tt) {
            const std::string* v = nullptr;
            double ab = -1.0e300;
            for (const ActorStep& st : actor->steps) {
                if (st.kind == ActorStep::Kind::Verhalten && st.startMs <= tt + 0.5 && st.startMs >= ab) {
                    v = &st.text;
                    ab = st.startMs;
                }
            }
            return v == nullptr ? std::string{} : *v;
        };
        double gehZeit = 0.0;   // wann gefragt wird (setzt wegPlanen)
        const auto gehend = [actor, &verhaltenBei, &gehZeit]() {
            if (actor->laufSchalter) {
                return false;
            }
            return verhaltenBei(gehZeit) == "BS_CINEMATIC" ? actor->gehSchalter : true;
        };
        // Ein NPC (nicht der Spieler selbst, keine Tuer): nur ihn treffen
        // SET_NAVGOAL, SET_WATCHTARGET, SET_DYAW, SET_BEHAVIOR_STATE.
        const bool npc = !actor->npcType.empty() && !actor->echterSpieler && actor->brushModel <= 0;
        // --- Die Geschwindigkeiten der Figur ----------------------------
        //
        // SET_WALKSPEED kommt in md_ga_jedi 34 mal vor, SET_RUNSPEED 26 mal
        // - und behaved hat beide bisher uebergangen und stur mit 90 bzw.
        // 300 gerechnet.
        //
        // Pro FIGUR, nicht pro Block - ein SET_WALKSPEED gilt weiter. Seit
        // rc601 (bewegung) gilt es auch fuer einen Weg, der schon laeuft:
        // siehe den Regler unten. Bis rc600 stand hier die Annahme, die
        // Geschwindigkeit stehe immer VOR dem Wegziel - die Skripte der Mod
        // setzen sie aber oft danach (intro_jedi.txt:147-149).
        float& walkSpeed = actor->gehTempo;
        float& runSpeed = actor->laufTempo;
        float here[3] = {actor->start[0], actor->start[1], actor->start[2]};
        // Die Blickrichtung laeuft mit: rotate dreht ab dem AKTUELLEN
        // Winkel, nicht ab null.
        float facing[3] = {actor->startAngles[0], actor->startAngles[1],
                           actor->startAngles[2]};
        // Wo steht die Figur am Anfang dieses Blocks? Der letzte bekannte
        // Ort aus den bisherigen Schritten.
        if (!actor->steps.empty()) {
            const ActorState prev = actor->at(now);
            for (int k = 0; k < 3; ++k) {
                here[k] = prev.pos[k];
                // Auch die Winkel: ein rotate in einem frueheren affect
                // gilt weiter (currentAngles der Engine).
                facing[k] = prev.angles[k];
            }
        }

        // =================================================================
        // Paket bewegung (rc601): das Laufziel als Regler
        // =================================================================
        //
        // Gemeldet: "NPCs don't walk to waypoints correctly. Looks like they
        // ignore WALK_SPEED and RUN_SPEED."
        //
        // Bis rc600 wurde ein Weg EINMAL beim SET_NAVGOAL geplant - mit
        // Gangart und Tempo dieses Augenblicks und vom VORIGEN Ziel aus. Die
        // Engine fuehrt einen Weg anders: in jedem Denkbild ruft
        // NPC_MoveToGoal STEER::Activate, und das liest SCF_RUNNING,
        // SCF_WALKING, stats.runSpeed und stats.walkSpeed NEU
        // (g_navigator.cpp:3983-3997), steuert vom AKTUELLEN Ort
        // (currentOrigin) zum goalEntity und haelt an, sobald goalEntity
        // fehlt (SET_NAVGOAL "NULL": Q3_Interface.cpp:2137-2142).
        //
        // Darum hier ein Ziel je Figur (Actor::zielGesetzt/zielOrt), und
        // jede Aenderung - ein neues Ziel, NULL, Gangart, Tempo, SET_ORIGIN -
        // schneidet den laufenden Weg am aktuellen Ort ab und plant den Rest
        // neu. Steht die Aenderung im selben Bild wie das Ziel, wird nur neu
        // geplant: die Engine bewegt die Figur erst im naechsten Denkbild.
        //
        // rc601 (bewegung, Wege wie im Spiel): Das Modell eines Weges ist
        // nicht mehr gerade und gleichfoermig (gehDauerMs), sondern die
        // Engine selbst, Denkbild fuer Denkbild: STEER::GoTo, sonst NAV::GoTo
        // ueber das Wegnetz, sonst STEER::Stop, dann ein Pmove (planeLauf,
        // bhed/navlauf.h). Ein Plan laeuft vom Ziel bis zur Ankunft und dem
        // Stillstand danach; jede Aenderung schneidet ihn zur Zeit tt ab und
        // plant ab dem ZUSTAND dort weiter (Ort, ps.velocity, Timer, Pfad) -
        // genau wie die Engine, die in jedem Denkbild neu liest. Biegt der Weg
        // um eine Ecke des Wegnetzes, wird er in Stuecke geteilt (gleicher
        // path, nahtlos, teilweg ausser dem letzten), damit Zeitleiste und
        // Missions-Tab ihn wie einen Lauf behandeln.
        enum class Halt : std::uint8_t { Keiner, Frueher, GleichesBild, Geschnitten, Angekommen };
        constexpr double kGleichzeitig = 0.5;   // ms: dasselbe Bild
        // Kam der Zustand gerade aus einem abgeschnittenen Plan? Dann gilt
        // seine Gier (NPC_UpdateAngles in der Rechnung) - sonst die der Szene.
        bool gierAusPlan = false;
        if (!actor->laufZustandDa) {
            actor->laufZustand = LaufZustand{};
            actor->laufZustandDa = true;
            // rc601 (bewegung, teil 3): der erste Plan beginnt bei NPC_Begin
            // (G_CheckInSolid, die ersten Pmoves) - die Figur faellt im Spiel
            // sofort, nicht erst mit dem ersten Laufziel. Nicht fuer den
            // Spieler, Brush-Modelle, Flieger und haengende JSF_AMBUSH-Jedi.
            if (actor->brushModel <= 0 && !actor->echterSpieler && !actor->ohneSchwerkraft && !actor->haengtAnfangs &&
                !actor->npcType.empty()) {
                double spawn = kNavKartenSpawnMs;
                if (hilfe != nullptr && hilfe->erscheint != nullptr) {
                    const auto it = hilfe->erscheint->find(actor->name);
                    if (it != hilfe->erscheint->end()) { spawn = it->second; }
                }
                actor->laufZustand.gesetztMs = spawn;
                actor->laufZustand.gesetztSpawn = true;
                // rc601 integ: das erste NPC_Think (wie der Vorlauf, 150 ms
                // nach NPC_Begin) - der Bezug fuer den Takt des Verhaltens.
                actor->laufZustand.denkNullMs = spawn + 150.0;
                actor->laufZustand.gesetztImFesten = (actor->spawnflags & 128) == 0;   // SFB_STARTINSOLID
            }
        }
        // Die Stuecke des laufenden Plans loeschen (von hinten, die Indizes
        // davor bleiben gueltig).
        const auto stueckeLoeschen = [&](double ab) {
            std::vector<std::size_t>& st = actor->laufStuecke;
            for (std::size_t k = st.size(); k-- > 0;) {
                const std::size_t i = st[k];
                if (i < actor->steps.size() && actor->steps[i].startMs >= ab - kGleichzeitig) {
                    actor->steps.erase(actor->steps.begin() + static_cast<std::ptrdiff_t>(i));
                    st.erase(st.begin() + static_cast<std::ptrdiff_t>(k));
                }
            }
        };
        // Den laufenden Plan zur Zeit tt anhalten. Danach steht in `o` der
        // Ort, und actor->laufZustand ist der Zustand der Figur zu tt.
        // `fahrt` und `neu` bleiben fuer die Aufrufer (immer false/-1).
        const auto wegAnhalten = [&](double ttBefehl, float o[3], bool& fahrt, int& neu) -> Halt {
            // rc601 (bewegung, Durchsicht 2): im Denkbild des Befehls
            // (navDenkbildAb) - der Ort und Zustand NACH diesem Denkbild.
            const double tt = navDenkbildAb(ttBefehl);
            neu = -1;
            fahrt = false;
            for (int k = 0; k < 3; ++k) { o[k] = here[k]; }
            if (!actor->laufPlan) {
                return Halt::Keiner;
            }
            const std::shared_ptr<const LaufPlan> plan = actor->laufPlan;
            if (tt < plan->abMs - kGleichzeitig) {
                // Ein frueheres affect, das erst jetzt gelesen wird (rohe
                // Skripte mit mehreren Bloecken): nicht rueckwaerts in einen
                // Weg eingreifen, der spaeter beginnt.
                return Halt::Frueher;
            }
            actor->laufPlan.reset();
            if (tt <= plan->abMs + kGleichzeitig) {
                // Im selben Bild: noch kein Denkbild, der Plan entfaellt.
                stueckeLoeschen(plan->abMs);
                actor->laufStuecke.clear();
                actor->laufZustand = plan->anfang;
                for (int k = 0; k < 3; ++k) { o[k] = plan->anfang.ort[static_cast<std::size_t>(k)]; }
                return Halt::GleichesBild;
            }
            const NavVec jetzt = ortBei(*plan, tt);
            actor->laufZustand = zustandBei(*plan, tt);
            gierAusPlan = true;
            actor->laufZustand.ort = jetzt;
            stueckeLoeschen(tt + 2.0 * kGleichzeitig);
            for (const std::size_t i : actor->laufStuecke) {
                ActorStep& w = actor->steps[i];
                if (w.startMs < tt && w.endMs > tt + kGleichzeitig) {
                    for (int k = 0; k < 3; ++k) { w.to[k] = jetzt[static_cast<std::size_t>(k)]; }
                    w.endMs = tt;
                    w.teilweg = true;
                    if (w.ankunftMs > tt) { w.ankunftMs = -1.0; }
                }
            }
            actor->laufStuecke.clear();
            for (int k = 0; k < 3; ++k) { o[k] = jetzt[static_cast<std::size_t>(k)]; }
            if (plan->ankunftMs >= 0.0 && tt >= plan->ankunftMs - kGleichzeitig) {
                // Angekommen: NPC_ReachedGoal loescht das Ziel
                // (NPC_goal.cpp:141-164, NPC_ClearGoal).
                actor->zielGesetzt = false;
                return Halt::Angekommen;
            }
            return Halt::Geschnitten;
        };
        // Die Drehrate zur Zeit tt (SET_YAWSPEED, sonst die der .npc).
        const auto drehRateBei = [&](double tt) {
            // R5, rc601 (bewegung, Durchsicht 2): je Waffe in der Hand
            // (npcDrehrate), sonst SET_YAWSPEED bzw. die .npc.
            float r = actor->startDrehrate;
            std::string waffe;
            for (const ActorStep& st : actor->steps) {
                if (st.startMs > tt + kGleichzeitig) { continue; }
                if (st.kind == ActorStep::Kind::TurnRate) { r = st.value; }
                if (st.kind == ActorStep::Kind::Waffe) { waffe = st.text; }
            }
            return npcDrehrate(*actor, waffe, r);
        };
        // desiredYaw von NPC_BSCinematic mit Watchtarget (NPC_behavior.cpp:
        // 304-315) - nur in BS_CINEMATIC, das Ziel wie in Actor::at.
        const auto watchGierFn = [&](double tt) -> std::function<bool(double, const NavVec&, float&)> {
            if (verhaltenBei(tt) != "BS_CINEMATIC") { return {}; }
            const ActorStep* w = nullptr;
            for (const ActorStep& st : actor->steps) {
                if (st.kind == ActorStep::Kind::Watch && st.startMs <= tt + kGleichzeitig) { w = &st; }
            }
            if (w == nullptr || w->value < 0.5F) { return {}; }
            const ActorStep kopie = *w;
            return [kopie](double t, const NavVec& ich, float& gier) {
                if (kopie.index == 1) {
                    gier = 0.0F;
                    return true;
                }
                float da[3] = {kopie.to[0], kopie.to[1], kopie.to[2]};
                if (!kopie.spur.empty()) {
                    const double f = std::max(0.0, t - kopie.startMs) / kopie.spurSchrittMs;
                    const auto i = std::min(static_cast<std::size_t>(f), kopie.spur.size() - 1U);
                    const std::size_t j = std::min(i + 1U, kopie.spur.size() - 1U);
                    const auto r = static_cast<float>(std::min(1.0, f - static_cast<double>(i)));
                    for (int k = 0; k < 3; ++k) {
                        const auto kk = static_cast<std::size_t>(k);
                        da[k] = kopie.spur[i][kk] + (kopie.spur[j][kk] - kopie.spur[i][kk]) * r;
                    }
                }
                const float dx = da[0] - ich[0];
                const float dy = da[1] - ich[1];
                gier = (dx == 0.0F && dy == 0.0F) ? 0.0F : std::atan2(dy, dx) * 180.0F / std::numbers::pi_v<float>;
                return true;
            };
        };
        // Einen Plan ab `von` zur Zeit tt. `neu` und `fahrt` sind ohne
        // Bedeutung (der Zustand traegt alles). `merken`: er wird der
        // laufende Plan (sonst ein eigener Weg aus einem frueheren affect).
        // rc605 (Ende, Jedi Outcast): hat ein anderer die Figur ohne Plan geschoben
        // (SzenenHilfe::schubWege), zeigt ein WalkTo-Stueck den Schub, und der
        // naechste Plan beginnt dort, wo der Schub sie zur Zeit tt hat (wie der Ablauf).
        const auto schubNehmen = [&](double tt, float o[3]) {
            if (hilfe == nullptr) { return; }
            std::string kl = actor->name;
            for (char& c : kl) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            const auto nimm = [&](const std::shared_ptr<const std::map<std::string, std::vector<std::shared_ptr<const LaufPlan>>>>& wege, bool nurOrt) {
                if (!wege) { return; }
                const auto it = wege->find(kl);
                if (it == wege->end()) { return; }
                for (const std::shared_ptr<const LaufPlan>& p : it->second) {
                    if (!p || p->takte.empty() || !(p->abMs < tt - kGleichzeitig)) { continue; }
                    bool schon = false;
                    for (const ActorStep& st : actor->steps) { schon = schon || (st.kind == ActorStep::Kind::WalkTo && st.lauf == p); }
                    if (schon) { continue; }
                    schubSchrittDazu(*actor, p, tt);
                    if (nurOrt) { actor->steps.back().nurOrt = true; }
                    const LaufZustand z = tt >= p->takte.back().t - kGleichzeitig ? p->zustaende.back() : zustandBei(*p, tt);
                    actor->laufZustand = z;
                    for (int k = 0; k < 3; ++k) { o[k] = z.ort[static_cast<std::size_t>(k)]; }
                }
            };
            nimm(hilfe->schubWege, false);
            nimm(hilfe->stossWege, true);   // Rc608 Teil 6: PM_Footsteps steht dabei, kein Gehen
        };
        const auto wegPlanen = [&](double ttBefehl, const float vonArg[3], bool fahrt, int neu, bool merken) {
            // rc601 (bewegung, Durchsicht 2): der Plan beginnt im Denkbild des
            // Befehls (navDenkbildAb), bewegt wird ab dem naechsten.
            const double tt = navDenkbildAb(ttBefehl);
            float von[3] = {vonArg[0], vonArg[1], vonArg[2]};
            if (merken) { schubNehmen(tt, von); }   // rc605 (Ende, Jedi Outcast)
            (void)fahrt;
            (void)neu;
            for (int k = 0; k < 3; ++k) { here[k] = von[k]; }
            LaufZustand z = merken ? actor->laufZustand : LaufZustand{};
            const NavVec vonV{von[0], von[1], von[2]};
            // rc601 (bewegung, teil 3): eine andere Hoehe allein ist kein Sprung
            // (sie kommt aus dem Fallen im Plan; ein SET_ORIGIN traegt gesetztMs).
            if (z.ort[0] != vonV[0] || z.ort[1] != vonV[1] || (z.ort[2] != vonV[2] && z.hatVorlauf())) {
                // Ein Sprung (SET_ORIGIN, Spawn) seit dem letzten Plan:
                // G_SetOrigin - Pfad weg, Geschwindigkeit bleibt.
                z.springen(vonV);
            }
            if (!gierAusPlan || !merken) {
                z.gier = actor->steps.empty() ? actor->startAngles[1] : actor->at(tt).angles[1];
                z.wunschGier = z.gier;
            }
            gierAusPlan = false;
            const bool bewegtSich = z.tempoVek[0] != 0.0F || z.tempoVek[1] != 0.0F || z.tempoVek[2] != 0.0F;
            if (!actor->zielGesetzt && !bewegtSich) {
                if (merken) { actor->laufZustand = z; }
                return;
            }
            // STEER::Activate (g_navigator.cpp:3983-3997): mMaxSpeed =
            // runSpeed, ausser SCF_WALKING ohne SCF_RUNNING - dann walkSpeed.
            gehZeit = tt;
            const float v = gehend() ? walkSpeed : runSpeed;
            LaufWerte werte;
            werte.zielGesetzt = actor->zielGesetzt;
            for (int k = 0; k < 3; ++k) { werte.ziel[static_cast<std::size_t>(k)] = actor->zielOrt[k]; }
            werte.zielRadius = static_cast<float>(actor->zielRadius);
            werte.zielMitRadius = actor->zielMitRadius;   // rc604 fix604 (JK2)
            werte.zielNavgoal = actor->zielMarke;
            werte.maxTempo = v;
            werte.gehTempo = walkSpeed;
            werte.drehRate = drehRateBei(tt);
            werte.halbBreite = actor->halbBreite;
            werte.hoeheOben = actor->hoeheOben;
            werte.geduckt = actor->hockSchalter;   // Pruefung 3: SCF_CROUCHED
            werte.hockHoehe = actor->hockHoehe;
            werte.stufe = actor->stufe;
            werte.gangSchalter = actor->laufSchalter ? 2 : (actor->gehSchalter ? 1 : 0);
            werte.kannSpringen = actor->kannSpringen;   // rc605
            werte.levitation = actor->levitation;   // rc605 (Rest): PM_CrashLand
            werte.landKlasse = npcLandKlasse(navMovieDuelsRegeln(), navJk2Regeln(), actor->klasse, actor->rang);
            werte.keineAkrobatik = actor->keineAkrobatik;   // rc605: SET_NO_ACROBATICS
            // rc608 Teil 5: PM_GroundTraceMissed -> PM_FallToDeath, die Lunge; dazu was das Skript sagt
            if (hilfe != nullptr && hilfe->fallTodWerte) {
                hilfe->fallTodWerte(actor->name, werte);
                // PM_SaberLungeAttackMove: "don't do this in camera mode" (in_camera, wie der Ablauf)
                if (hilfe->kameraZeiten != nullptr) {
                    bool imKino = false;
                    for (const auto& [ab, an] : *hilfe->kameraZeiten) {
                        if (ab <= tt + kGleichzeitig) { imKino = an; }
                    }
                    if (imKino) { werte.lungeBeimRollen = false; }
                }
                const auto giltBei = [tt](const std::vector<std::pair<double, bool>>& liste) {
                    bool an = false;
                    for (const auto& [ab, wert] : liste) {
                        if (ab <= tt) { an = wert; }
                    }
                    return an;
                };
                if (actor->keinFallTod || giltBei(actor->gottmodus) || giltBei(actor->unsterblich)) { werte.fallTod.pruefen = false; }
            }
            werte.fremdGier = watchGierFn(tt);
            // rc601 integ: Takt des Verhaltens (OpenJK 100 ms, Movie Duels jedes
            // Denkbild) mit der Waffe in der Hand zu Beginn des Plans.
            {
                std::string wa = actor->at(tt).waffe;
                if (wa.empty() || wa == "drop") { wa = wa.empty() ? actor->startWaffe : "WP_NONE"; }
                werte.schwert = sameName(wa, "WP_SABER");   // rc604 fix604 (JK2)
                // Pruefung 4a: PM_TryRoll - dieselbe Antwort wie im Ablauf (AblaufWelt::darfRollen)
                werte.darfRollen = hilfe != nullptr && hilfe->darfRollen && hilfe->darfRollen(actor->name, wa);
                werte.verhaltenTaktMs = npcVerhaltenTaktMs(navMovieDuelsRegeln(), wa,
                                                           hilfe != nullptr ? hilfe->schwierigkeit : kSchwierigkeitVorgabe,
                                                           actor->rang);
            }
            if (!navWelt) { navWelt = (hilfe != nullptr && hilfe->nav) ? hilfe->nav : navWeltAusEntities(map.entities); }
            // BS_NOCLIP: NPC_BSNoClip + PM_NoclipMove mit dem ps.speed, das
            // die Figur gerade hat (bhed/navlauf.h, LaufWerte::ohneKoerper).
            werte.ohneKoerper = verhaltenBei(tt) == "BS_NOCLIP";
            // rc605: BS_JUMP - NPC_BSJump (wie ablauf.cpp).
            werte.bsJump = verhaltenBei(tt) == "BS_JUMP";
            // rc605 FU4: die Landeanimationen fuer jeden Plan - ein Sprung aus
            // BS_JUMP landet oft erst im Plan nach SET_BEHAVIOR_STATE BS_DEFAULT
            // (PM_CrashLand). NPC_JumpAnimation (Art, HOLD-Laenge) nur mit
            // SCF_NAV_CAN_JUMP.
            if (hilfe != nullptr && hilfe->animDauer) {
                if (werte.bsJump) { werte.hockeMs = static_cast<int>(std::max(0.0, hilfe->animDauer(actor->name, "BOTH_CROUCH1"))); }
                werte.landMs = static_cast<int>(std::max(0.0, hilfe->animDauer(actor->name, "BOTH_LAND1")));
                werte.forceLandMs = static_cast<int>(std::max(0.0, hilfe->animDauer(actor->name, "BOTH_FORCELAND1")));
                // rc605 (Rest): die uebrigen Landeanimationen (PM_GetLandingAnim)
                for (int c = kSaLandBack1; c <= kSaForceLandRight1; ++c) {
                    werte.landeMs[static_cast<std::size_t>(c)] =
                        static_cast<int>(std::max(0.0, hilfe->animDauer(actor->name, sprungAnimName(c))));
                }
                for (int c = kSaRollF; c <= kSaRollL; ++c) {   // Pruefung 4a: G_StartRoll, HOLDLESS
                    werte.landeMs[static_cast<std::size_t>(c)] = navHoldlessMs(hilfe->animDauer(actor->name, sprungAnimName(c)));
                }
                if (werte.kannSpringen) {
                    const std::string sa = actor->sprungAnim.empty() ? std::string("BOTH_FLIP_F") : actor->sprungAnim;
                    werte.sprungAnimArt = npcSprungAnimArt(sa);
                    werte.sprungAnimMs = static_cast<int>(std::max(0.0, hilfe->animDauer(actor->name, sa)));
                }
            }
            // rc601 (bewegung, teil 3): ps.gravity (g_gravity der Karte, ab
            // SET_GRAVITY der eigene Wert) und ob sie faellt.
            werte.fallen = !actor->ohneSchwerkraft;
            werte.schwerkraft = out.schwerkraft;
            werte.weltSchwerkraft = out.schwerkraft;   // rc605: g_gravity
            for (const auto& [ms, g] : actor->eigeneSchwerkraft) {
                if (ms <= tt + kGleichzeitig) { werte.schwerkraft = g; }
            }
            // rc601 (bewegung, teil 3): Vorlauf ab Spawn/SET_ORIGIN.
            double planAb = tt;
            const bool vorlauf = merken && z.hatVorlauf() && z.gesetztMs < tt - kGleichzeitig && !werte.ohneKoerper;
            if (vorlauf) {
                planAb = z.gesetztMs;
                werte.zielAbMs = tt;
                werte.spawnVorlauf = z.gesetztSpawn;
                werte.spawnImFesten = z.gesetztImFesten;
            }
            std::shared_ptr<const LaufPlan> voll;
            // rc601 (bewegung, teil 3): der Plan aus dem gemeinsamen Takt aller
            // Figuren (navKoerperLauf ueber die Ablauf-Rechnung), wenn es fuer
            // genau diese Eingaben einen gibt - sonst ohne die anderen.
            if (hilfe != nullptr && hilfe->koerperPlaene) {
                const auto it = hilfe->koerperPlaene->find(
                    navKoerperSchluessel(actor->name, navPlanSchluessel(*navWelt, z, werte, planAb, tt + 120000.0)));
                if (it != hilfe->koerperPlaene->end()) { voll = it->second; }
            }
            if (!voll) { voll = std::make_shared<const LaufPlan>(planeLauf(*navWelt, z, werte, planAb, tt + 120000.0)); }
            // rc608 Teil 5: PM_FallToDeath ("*falling1.wav") und der Aufprall: G_Damage 1000, MOD_FALLING,
            // attacker der Spieler.
            if (voll->aufprallMs >= 0.0 && actor->aufprallTodMs < 0.0) {
                actor->aufprallTodMs = voll->aufprallMs;
                actor->aufprallTempo = voll->aufprallTempo;
                getoetet.emplace_back(actor->name, voll->aufprallMs);
                TodesFolge schrei;
                schrei.ms = voll->fallTodMs;
                schrei.figur = actor->name;
                TodKlang klang;
                klang.datei = "*falling1.wav";
                klang.kanal = TodKlang::Kanal::Voice;
                schrei.klaenge.push_back(std::move(klang));
                schrei.rohZ = z.ort[2];
                out.todesFolgen.push_back(std::move(schrei));
            }
            std::shared_ptr<const LaufPlan> planGeteilt = voll;
            if (vorlauf) {
                // Die Stuecke beginnen beim Befehl: der Plan ab tt; der
                // Vorlauf (fuer die Hoehe) in Actor::vorlaeufe.
                LaufPlan sicht;
                sicht.abMs = tt;
                sicht.anfang = zustandBei(*voll, tt);
                sicht.anfang.ort = ortBei(*voll, tt);
                for (std::size_t i = 0; i < voll->takte.size(); ++i) {
                    if (voll->takte[i].t <= tt + kGleichzeitig) { continue; }
                    sicht.takte.push_back(voll->takte[i]);
                    sicht.zustaende.push_back(voll->zustaende[i]);
                }
                sicht.ankunftMs = voll->ankunftMs;
                sicht.ruheMs = voll->ruheMs;
                sicht.nie = voll->nie;
                sicht.zielAnfangsErreicht = voll->zielAnfangsErreicht;
                sicht.hoeheGilt = voll->hoeheGilt;
                planGeteilt = std::make_shared<const LaufPlan>(std::move(sicht));
                actor->vorlaeufe.emplace_back(voll, tt);
                // rc605 (Ende, Jedi Outcast): im Vorlauf schob ein anderer die Figur
                // (navKoerperLauf: NAVNEW_PushBlocker + BG_AddPushVecToUcmd, ein ucmd
                // mit Bewegung vor dem Befehl) - diese Strecke als WalkTo-Stueck bis tt.
                for (std::size_t i = 0; navJk2Regeln() && i < voll->takte.size() && voll->takte[i].t <= tt + kGleichzeitig; ++i) {
                    if (!voll->takte[i].bewegt) { continue; }
                    ActorStep step;
                    step.kind = ActorStep::Kind::WalkTo;
                    step.startMs = i == 0 ? voll->abMs : voll->takte[i - 1].t;
                    step.endMs = tt;
                    const NavVec a0 = ortBei(*voll, step.startMs);
                    const NavVec a1 = ortBei(*voll, tt);
                    int vmax = 0;
                    for (std::size_t j = i; j < voll->takte.size() && voll->takte[j].t <= tt + kGleichzeitig; ++j) {
                        vmax = std::max(vmax, voll->takte[j].tempo);
                    }
                    for (int k = 0; k < 3; ++k) {
                        step.from[k] = a0[static_cast<std::size_t>(k)];
                        step.to[k] = a1[static_cast<std::size_t>(k)];
                        step.laufZiel[k] = actor->zielOrt[k];
                    }
                    step.lauf = voll;
                    step.teilweg = true;
                    step.text = "BOTH_WALK1";
                    step.value = std::clamp(static_cast<float>(vmax) / kAnimSpeedWalk, kAnimSpeedMin, kAnimSpeedMax);
                    step.path = actor->zielPfad;
                    actor->steps.push_back(std::move(step));
                    break;
                }
                for (int k = 0; k < 3; ++k) { here[k] = planGeteilt->anfang.ort[static_cast<std::size_t>(k)]; }
            }
            const std::shared_ptr<const LaufPlan> plan = planGeteilt;
            if (merken) {
                actor->laufZustand = plan->takte.empty() ? z : plan->zustaende.back();
            }
            const bool schonGemeldet = !actor->stehtOhneWeg.empty() && actor->stehtOhneWeg.back().pfad == actor->zielPfad &&
                                       actor->stehtOhneWeg.back().ziel[0] == actor->zielOrt[0] &&
                                       actor->stehtOhneWeg.back().ziel[1] == actor->zielOrt[1];
            if (plan->nie && werte.zielGesetzt && v > 0.0F && merken && !schonGemeldet && !werte.ohneKoerper) {
                // Kein Weg: die Figur steht (STEER::Stop in jedem Denkbild),
                // TID_MOVE_NAV wird nie fertig. Fuer den Hinweis - einmal je
                // SET_NAVGOAL, nicht je neuer Planung.
                Actor::StehtOhneWeg h;
                h.pfad = actor->zielPfad;
                h.ms = tt;
                h.abstand = distance(von, actor->zielOrt);
                for (int k = 0; k < 3; ++k) {
                    h.von[static_cast<std::size_t>(k)] = von[k];
                    h.ziel[static_cast<std::size_t>(k)] = actor->zielOrt[k];
                }
                actor->stehtOhneWeg.push_back(h);
            }
            if (plan->zielAnfangsErreicht && werte.zielGesetzt && merken) {
                // Schon im Radius oder im Kasten: STEER::Reached im ersten
                // Denkbild, NPC_ReachedGoal loescht das Ziel.
                actor->zielGesetzt = false;
            }
            // Die Stuecke: ein Wechsel des Steuerziels (Pfadpunkt des
            // Wegnetzes oder direkt), der mindestens zwei Denkbilder haelt.
            const std::vector<LaufTakt>& tk = plan->takte;
            std::size_t letzteBewegung = tk.size();
            for (std::size_t i = tk.size(); i-- > 0;) {
                const NavVec& a = tk[i].ort;
                const NavVec& b = i == 0 ? plan->anfang.ort : tk[i - 1].ort;
                if (a != b) {
                    letzteBewegung = i;
                    break;
                }
            }
            if (letzteBewegung == tk.size()) {
                // Sie bewegt sich nie (kein Weg, Tempo 0, schon da).
                if (merken) {
                    actor->laufPlan = plan;
                    actor->laufStuecke.clear();
                }
                if (werte.ohneKoerper && werte.zielGesetzt && merken && !tk.empty() && !plan->zielAnfangsErreicht) {
                    // NPC_BSNoClip setzt desiredYaw in jedem Denkbild aufs Ziel,
                    // auch wenn ps.speed 0 ist - NPC_UpdateAngles dreht dorthin.
                    ActorStep dreh;
                    dreh.kind = ActorStep::Kind::Wunschgier;
                    dreh.startMs = tt;   // wie SET_DYAW: zur Zeit des Befehls
                    dreh.endMs = dreh.startMs;
                    dreh.value = tk.front().zustandWunschGier;
                    dreh.path = actor->zielPfad;
                    actor->steps.push_back(std::move(dreh));
                    actor->laufStuecke.push_back(actor->steps.size() - 1);
                }
                return;
            }
            std::vector<std::size_t> grenzen;   // Index des Takts, an dem ein Stueck endet
            // Ein Stop-Denkbild (ps.speed 0) hat kein Steuerziel - es zaehlt
            // zum laufenden Stueck.
            int aktuell = tk.front().stueck;
            for (std::size_t i = 0; i <= letzteBewegung; ++i) {
                if (tk[i].tempo > 0) {
                    aktuell = tk[i].stueck;
                    break;
                }
            }
            // Ein Stueck dauert mindestens drei Denkbilder - ein Pfadpunkt, der
            // im ersten Denkbild schon im Radius liegt (UpdatePath nimmt ihn
            // dann sofort weg), gibt keine eigene Ecke.
            std::size_t stueckAb = 0;
            for (std::size_t i = 1; i <= letzteBewegung; ++i) {
                if (tk[i].stueck == aktuell || tk[i].tempo == 0) { continue; }
                const bool haelt = i + 1 <= letzteBewegung && (tk[i + 1].stueck == tk[i].stueck || tk[i + 1].tempo == 0);
                if (!haelt) { continue; }
                aktuell = tk[i].stueck;
                if (i - stueckAb < 3) { continue; }
                grenzen.push_back(i - 1);
                stueckAb = i;
            }
            grenzen.push_back(letzteBewegung);
            // Gehen oder Laufen waehlt BUTTON_WALKING (PM_Footsteps,
            // bg_pmove.cpp:15358). STEER::DeActivate setzt es unter
            // walkSpeed + 5 (g_navigator.cpp:4170-4177), danach
            // NPC_ApplyScriptFlags (NPC.cpp:800-813): SCF_RUNNING loescht es,
            // sonst setzt SCF_WALKING es. Ein "Lauf" mit runSpeed 60 ist also
            // ein Gang.
            const bool gehAnim = !actor->laufSchalter && (actor->gehSchalter || v < walkSpeed + 5.0F);
            double ab = tt;
            NavVec abOrt = plan->anfang.ort;
            if (merken) {
                actor->laufPlan = plan;
                actor->laufStuecke.clear();
            }
            for (std::size_t g = 0; g < grenzen.size(); ++g) {
                const LaufTakt& ende = tk[grenzen[g]];
                ActorStep step;
                step.kind = ActorStep::Kind::WalkTo;
                step.startMs = ab;
                step.endMs = ende.t;
                for (int k = 0; k < 3; ++k) {
                    step.from[k] = abOrt[static_cast<std::size_t>(k)];
                    step.to[k] = ende.ort[static_cast<std::size_t>(k)];
                    step.laufZiel[k] = actor->zielOrt[k];   // rc601 (bewegung), bleibt beim Schnitt
                }
                step.lauf = plan;
                const bool letztes = g + 1 == grenzen.size();
                step.teilweg = !(letztes && plan->ankunftMs >= 0.0);
                if (plan->ankunftMs >= 0.0 && plan->ankunftMs > ab + kGleichzeitig &&
                    plan->ankunftMs <= ende.t + kGleichzeitig) {
                    step.ankunftMs = plan->ankunftMs;
                } else if (letztes && plan->ankunftMs >= 0.0 && step.ankunftMs < 0.0 && plan->ankunftMs >= ab) {
                    step.ankunftMs = plan->ankunftMs;
                }
                step.text = gehAnim ? "BOTH_WALK1" : "BOTH_RUN1";
                // Die Animation laeuft MIT dem Tempo (siehe unten bei
                // SET_NAVGOAL und kAnimSpeedWalk in scene.h).
                step.value = std::clamp(v / (gehAnim ? kAnimSpeedWalk : kAnimSpeedRun), kAnimSpeedMin, kAnimSpeedMax);
                step.path = actor->zielPfad;
                actor->steps.push_back(std::move(step));
                if (merken) { actor->laufStuecke.push_back(actor->steps.size() - 1); }
                ab = ende.t;
                abOrt = ende.ort;
            }
            for (int k = 0; k < 3; ++k) { here[k] = abOrt[static_cast<std::size_t>(k)]; }
        };
        // Gangart oder Tempo haben sich geaendert: den Rest neu planen.
        const auto neuPlanen = [&](double tt) {
            if (!actor->laufPlan) {
                return;
            }
            float o[3];
            bool fahrt = false;
            int neu = -1;
            if (wegAnhalten(tt, o, fahrt, neu) == Halt::Frueher) {
                return;
            }
            wegPlanen(tt, o, fahrt, neu, true);
        };
        // Q3_SetWalkSpeed / Q3_SetRunSpeed (Q3_Interface.cpp:3621-3657 MD)
        // setzen auch ps.speed: den Plan zur Zeit tt schneiden, ps.speed
        // setzen, neu planen.
        const auto psTempoSetzen = [&](double tt, int wert) {
            if (!actor->laufPlan) {
                actor->laufZustand.tempo = wert;
                return;
            }
            float o[3];
            bool fahrt = false;
            int neu = -1;
            if (wegAnhalten(tt, o, fahrt, neu) == Halt::Frueher) {
                return;
            }
            actor->laufZustand.tempo = wert;
            wegPlanen(tt, o, fahrt, neu, true);
        };

        // --- In die Bloecke HINEINSTEIGEN --------------------------------
        //
        // Vorher lief diese Stelle nur ueber die unmittelbaren Kinder des
        // affect. Alles, was in einem Block steckt, war damit unsichtbar -
        // und das ist der Normalfall: in den 64 Skripten aus
        // MD_Maps_Ep1/2/4/6 stehen do 56 mal, task 42 mal, if 24 mal und
        // loop 6 mal. Der Flyby der Droidenjaeger hat GENAU EINEN Befehl
        // ausserhalb seines loop - alles andere fiel unter den Tisch.
        //
        // Wie es ausgewertet wird:
        //   loop / if / else   der Rumpf laeuft AN DIESER STELLE, also
        //                      einfach weitergehen. Ein loop wird EINMAL
        //                      gezeigt - bei loop(-1) gaebe es sonst keine
        //                      Vorschau, sondern eine Endlosschleife.
        //   task ( "name" )    der Rumpf laeuft NICHT hier, sondern erst
        //                      beim passenden do. Also nur merken.
        //   do ( "name" )      jetzt den gemerkten Rumpf durchgehen.
        //
        // Die Tiefe ist begrenzt: ein task, das sich selbst per do aufruft,
        // wuerde sonst nicht zurueckkehren.
        std::map<std::string, const Node*> tasks;
        std::function<void(const std::vector<Node>&, const Path&, int)> run;
        // base als const& - ein Path ist ein Vektor, und er wurde bei
        // jedem Aufruf kopiert, obwohl er nur gelesen wird.
        run = [&](const std::vector<Node>& kids, const Path& base, int depth) {
        if (depth > 8) {
            return;
        }
        for (std::size_t c = 0; c < kids.size(); ++c) {
            const Node& child = kids[c];
            if (child.kind != Node::Kind::Command) {
                continue;
            }
            Path p = base;
            p.push_back(c);

            if (child.name == "task" && !child.args.empty()) {
                tasks[child.args[0].text] = &child;
                continue;
            }
            if (child.name == "do" && !child.args.empty()) {
                const auto it = tasks.find(child.args[0].text);
                if (it != tasks.end()) {
                    run(it->second->children, Path{}, depth + 1);
                }
                continue;
            }
            // dowait = do, dann wait auf denselben Task (ibi.cpp schreibt
            // es genau so ins .ibi). Vorher uebergangen: alles im Task fiel
            // weg, und was danach kam, lief zu frueh. Raven benutzt dowait
            // in 508 von 1510 Skripten.
            if (child.name == "dowait" && !child.args.empty()) {
                const auto it = tasks.find(child.args[0].text);
                if (it != tasks.end()) {
                    run(it->second->children, Path{}, depth + 1);
                }
                double eigenes = t;
                for (const ActorStep& done : actor->steps) {
                    eigenes = std::max(eigenes, done.endMs);
                }
                t = std::max(t, eigenes);
                continue;
            }
            if (child.hasBlock &&
                (child.name == "loop" || child.name == "if" ||
                 child.name == "else")) {
                run(child.children, p, depth + 1);
                continue;
            }

            // --- signal und waitsignal --------------------------------
            //
            // 39 mal signal und 39 mal waitsignal in den 284 Skripten der
            // Mod. Sie steuern die ZEIT: waitsignal haelt den Ablauf an,
            // bis irgendwo signal mit demselben Namen faellt.
            //
            // Ohne sie lief alles nach einem waitsignal zu frueh - und das
            // ist bei einer Zwischensequenz genau die Stelle, an der die
            // Figuren auf den Sprecher warten.
            //
            // Der erste Durchgang merkt sich, WANN ein Signal faellt; der
            // zweite spult beim Warten dorthin vor. Deshalb zwei Durchgaenge
            // und keine Vorwaertsschau: ein Signal kann in einem spaeteren
            // affect-Block fallen als das Warten darauf.
            // signal wird nur noch eingesammelt (clock.cpp), hier also
            // uebergangen.
            if (child.name == "signal") {
                continue;
            }
            // Warten - alle Spielarten ueber die gemeinsame Uhr.
            if (child.name == "waitsignal" ||
                (child.name == "wait" && !child.args.empty() &&
                 child.args[0].kind != Arg::Kind::String)) {
                t = advance(child, t, signals);
                continue;
            }
            // wait ( "name" ) loest der Ablauf auf (clock.h) - hier haelt es nicht an.
            if (child.name == "wait") {
                continue;
            }

            // --- move ( <ziel>, <winkel>, <dauer> ) --------------------
            //
            // 85 Verwendungen in den 64 Skripten aus MD_Maps_Ep1/2/4/6 -
            // haeufiger als jeder einzelne set-Befehl. Genau damit fliegen
            // die Schiffe und fahren die Plattformen.
            // rc605 (fix605): das Ziel darf $tag( "name", ORIGIN )$ sein
            // (CTaskManager::Move -> GetVector -> GetTag, TaskManager.cpp:637-652
            // OpenJK) - vjun3 elevator_up faehrt den Aufzug zu
            // $tag( get( STRING, "SET_PARM1" ), ORIGIN )$, den der Ablauf schon
            // zu $tag( "first_tag", ORIGIN )$ aufgeloest hat. Ohne TAG scheitert
            // Get, der move geschieht nicht (tagVektor).
            float tagZiel[3] = {0.0F, 0.0F, 0.0F};
            const bool tagMove = child.name == "move" && child.args.size() >= 2 &&
                                 child.args[0].kind == Arg::Kind::Expr && tagVektor(map, child.args[0].text, tagZiel);
            if (child.name == "move" && child.args.size() >= 2 &&
                (child.args[0].kind == Arg::Kind::Vector || tagMove)) {
                // rc601 (bewegung): Lerp2Pos lehnt jeden client ab ("NOT a
                // mover", Q3_Interface.cpp:8571-8575) - eine Figur bewegt
                // move nicht, und die Aufgabe wird nie fertig.
                if (!actor->npcType.empty()) {
                    continue;
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Glide;
                step.startMs = t;
                step.linear = actor->linearBewegung;
                if (tagMove) {
                    for (int k = 0; k < 3; ++k) { step.to[k] = tagZiel[k]; }
                } else {
                    readVec(child.args[0].text, step.to);
                }
                // Von der AKTUELLEN Stelle, auch mitten in einer Bewegung
                // (Q3_Lerp2Pos: VectorCopy( ent->currentOrigin, ent->pos1 )).
                // Vorher begann ein zweiter move am Ziel des ersten - ein
                // sichtbarer Sprung.
                const ActorState jetzt = actor->at(t);
                for (int k = 0; k < 3; ++k) {
                    step.from[k] = actor->steps.empty() ? here[k] : jetzt.pos[k];
                    step.fromAng[k] = actor->steps.empty() ? facing[k] : jetzt.angles[k];
                    step.toAng[k] = step.fromAng[k];
                }
                step.mitWinkel = false;
                std::size_t durAt = 1;
                if (child.args.size() >= 3 &&
                    child.args[1].kind == Arg::Kind::Vector) {
                    readVec(child.args[1].text, step.toAng);
                    step.mitWinkel = true;
                    durAt = 2;
                }
                const double dur = readMs(child.args[durAt].text);
                step.endMs = t + dur;
                step.path = p;
                for (int k = 0; k < 3; ++k) {
                    here[k] = step.to[k];
                    facing[k] = step.toAng[k];
                }
                actor->steps.push_back(std::move(step));
                // move WARTET NICHT - der Ablauf laeuft weiter. Wer warten
                // will, schreibt wait ( "name" ) dahinter. Genau so steht
                // es in den Skripten der Missionen.
                continue;
            }

            // --- rotate ( <winkel>, <dauer> ) --------------------------
            if (child.name == "rotate" && !child.args.empty() &&
                child.args[0].kind == Arg::Kind::Vector) {
                // rc601 (bewegung): ebenso Lerp2Angles (Q3_Interface.cpp:
                // 8686-8690) - eine Figur dreht sich mit SET_DYAW.
                if (!actor->npcType.empty()) {
                    continue;
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Turn;
                step.startMs = t;
                // Vom AKTUELLEN Winkel (Q3_Lerp2Angles: currentAngles).
                const ActorState jetzt = actor->at(t);
                for (int k = 0; k < 3; ++k) {
                    step.from[k] = here[k];
                    step.to[k] = here[k];
                    step.fromAng[k] = actor->steps.empty() ? facing[k] : jetzt.angles[k];
                }
                readVec(child.args[0].text, step.toAng);
                // Auch rotate faehrt gleichfoermig, wenn alt_fire gesetzt
                // ist - durch "linear" "1" ODER durch eine fruehere
                // ROFF-Bahn (Q3_Lerp2Angles, Q3_Interface.cpp:8689).
                step.linear = actor->linearBewegung;
                const double dur =
                    child.args.size() >= 2 ? readMs(child.args[1].text) : 0.0;
                step.endMs = t + dur;
                step.path = p;
                for (int k = 0; k < 3; ++k) {
                    facing[k] = step.toAng[k];
                }
                actor->steps.push_back(std::move(step));
                continue;
            }

            // --- play ( "PLAY_ROFF", "<datei>" ) -------------------------
            //
            // CQuake3GameInterface::Play (Q3_Interface.cpp:10683) kennt nur
            // diesen einen Typ. Die Bahn beginnt am AKTUELLEN Stand, auch
            // mitten in einem move (pos1/pos2 = currentOrigin/
            // currentAngles), und endet mit dem letzten Bild - dann ist
            // auch die Aufgabe fertig (TID_MOVE_NAV, g_roff.cpp:626).
            if (child.name == "play" && child.args.size() >= 2 &&
                sameName(child.args[0].text, "PLAY_ROFF")) {
                std::shared_ptr<const Roff> datei =
                    (hilfe != nullptr && hilfe->roff) ? hilfe->roff(child.args[1].text) : nullptr;
                if (!datei) {
                    continue;   // G_LoadRoff scheitert: nichts bewegt sich
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Roff;
                step.startMs = t;
                // Zwei Wege in G_Roff: mit client (NPC) oder ohne. Eine
                // Figur hat hier einen NPC_type, alles andere nicht.
                step.roffFigur = !actor->npcType.empty();
                // rc604 (A2 Rest): unter OpenJK startet "loop rof" die Bahn
                // neu (g_roff.cpp:320-366) - die Bilder, wie G_Roff sie
                // nacheinander anwendet, hoechstens 10 Minuten (12000 Bilder
                // zu mindestens 50 ms); die Bahn endet im Spiel nie.
                if (roffNotizenOpenJk()) {
                    bool endlos = false;
                    Roff aus = roffMitSchleife(*datei, step.roffFigur, 12000, &endlos);
                    if (aus.bilder.size() != datei->bilder.size() || endlos) {
                        datei = std::make_shared<const Roff>(std::move(aus));
                    }
                }
                step.endMs = t + roffLaufzeitMs(*datei);
                step.text = child.args[1].text;
                const ActorState jetzt = actor->at(t);
                for (int k = 0; k < 3; ++k) {
                    step.from[k] = actor->steps.empty() ? here[k] : jetzt.pos[k];
                    step.fromAng[k] = actor->steps.empty() ? facing[k] : jetzt.angles[k];
                }
                auto bahn = std::make_shared<const RoffBahn>(roffBahn(*datei, step.from, step.fromAng));
                const RoffStand ende = roffEndstand(*datei, *bahn, step.roffFigur);
                for (int k = 0; k < 3; ++k) {
                    step.to[k] = ende.ort[k];
                    step.toAng[k] = ende.winkel[k];
                    here[k] = ende.ort[k];
                    facing[k] = ende.winkel[k];
                }
                // Die Notizen: was sie ausloesen, wann und wo.
                // rc604 fix604b (A2): unter OpenJK alle Notizen eines Bilds.
                const bool ojNotizen = roffNotizenOpenJk();
                for (const RoffAusloesung& a : roffAusloesungen(*datei, ojNotizen)) {
                    RoffEreignis e;
                    e.ms = t + a.ms;
                    e.figur = name;
                    e.datei = step.text;
                    e.text = datei->notizen[a.notiz];
                    e.befehl = zerlegeRoffNotiz(e.text, ojNotizen);
                    const RoffStand basis = roffStandVorBild(*datei, *bahn, a.bild, step.roffFigur);
                    if (e.befehl.art == RoffNotizBefehl::Art::Effekt) {
                        roffEffektOrt(e.befehl, basis.ort, basis.winkel, e.ort, e.winkel);
                    } else {
                        for (int k = 0; k < 3; ++k) {
                            e.ort[k] = basis.ort[k];
                            e.winkel[k] = basis.winkel[k];
                        }
                    }
                    out.roffEreignisse.push_back(std::move(e));
                }
                // "make it true linear... FIXME: sticks around after ROFF
                // is done" (g_roff.cpp:597): alt_fire bleibt an, jedes
                // spaetere move und rotate dieser Entity faehrt
                // gleichfoermig. Nur ohne client - Figuren gehen den
                // anderen Weg.
                if (!step.roffFigur) {
                    actor->linearBewegung = true;
                }
                step.roff = std::move(datei);
                step.roffBahn = std::move(bahn);
                step.path = p;
                actor->steps.push_back(std::move(step));
                // play WARTET NICHT - erst ein wait/dowait auf den Task.
                continue;
            }

            if (const std::string* v = setValue(child, "SET_ORIGIN")) {
                // rc605 (fix605): $tag( "name", ORIGIN )$ - der Ort des TAGs; ohne
                // TAG scheitert der set (tagVektor), es geschieht nichts.
                float zielOrt[3] = {0.0F, 0.0F, 0.0F};
                if (child.args[1].kind == Arg::Kind::Expr) {
                    if (!tagVektor(map, *v, zielOrt)) { continue; }
                } else {
                    readVec(*v, zielOrt);
                }
                // rc601 (bewegung): set ( SET_ORIGIN ) ruft G_SetOrigin
                // (Q3_Interface.cpp:8772 ff., auch OpenJK:8249), NICHT
                // Q3_SetOrigin: der Ort gilt genau, die Geschwindigkeit
                // bleibt, und goalEntity bleibt stehen (g_utils.cpp:1585-1613
                // loescht nur den Pfad). Die Figur laeuft also vom neuen Ort
                // weiter zu ihrem Ziel. Der laufende Weg endet hier.
                float alt[3];
                bool fahrt = false;
                int neu = -1;
                const Halt halt = wegAnhalten(t, alt, fahrt, neu);
                if (neu >= 0) {
                    // Im selben Bild geplant: der Weg kommt NACH den Sprung.
                    actor->steps.erase(actor->steps.begin() + neu);
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Teleport;
                step.startMs = t;
                step.endMs = t;
                for (int k = 0; k < 3; ++k) { step.to[k] = zielOrt[k]; }
                for (int k = 0; k < 3; ++k) {
                    step.from[k] = alt[k];
                    here[k] = step.to[k];
                }
                step.path = p;
                // Ein echtes SET_ORIGIN: die Schwerkraft nimmt seine Hoehe
                // (schwerkraftEinrechnen), eingefuegte Spruenge nicht.
                step.echterSprung = true;
                const float neuOrt[3] = {step.to[0], step.to[1], step.to[2]};
                actor->steps.push_back(std::move(step));
                // rc601 (bewegung, teil 3): G_SetOrigin am Ende dieses
                // Denkbilds - der naechste Plan beginnt hier (die Figur faellt
                // ab dem naechsten Pmove).
                if (!actor->laufZustandDa) {
                    actor->laufZustand = LaufZustand{};
                    actor->laufZustandDa = true;
                }
                if (actor->brushModel <= 0 && !actor->echterSpieler && !actor->ohneSchwerkraft) {
                    actor->laufZustand.gesetztMs = navDenkbildAb(t);
                    actor->laufZustand.gesetztSpawn = false;
                }
                if (!actor->haveStart) {
                    for (int k = 0; k < 3; ++k) {
                        actor->start[k] = here[k];
                    }
                    actor->haveStart = true;
                }
                if (halt != Halt::Frueher && (actor->zielGesetzt || halt != Halt::Keiner)) {
                    // rc601 (bewegung, Wege): auch ohne Ziel - eine Figur, die
                    // noch ausrollt, rollt vom neuen Ort weiter (ps.velocity
                    // bleibt bei G_SetOrigin).
                    wegPlanen(t, neuOrt, fahrt, -1, true);
                }
                continue;
            }

            if (const std::string* v = setValue(child, "SET_ANGLES")) {
                // rc604 fix604 (JK2 Stufe 3): Q3_SetAngles von Jedi Outcast setzt
                // bei Entities ohne client nur s.angles - nicht s.apos.trBase und
                // currentAngles (codeJK2/game/Q3_Interface.cpp:1125-1150 gegen
                // code/game/Q3_Interface.cpp:1056-1062). Gezeichnet wird nach
                // apos, und ein spaeteres rotate beginnt bei currentAngles: es
                // aendert sich nichts.
                if (regelwerkJediOutcast() && !npc && !actor->echterSpieler) { continue; }
                // rc605 (fix605): $tag( "name", ANGLES )$ - die Winkel des TAGs
                // (tagVektor); ohne TAG scheitert der set.
                float zielWinkel[3] = {0.0F, 0.0F, 0.0F};
                if (child.args[1].kind == Arg::Kind::Expr) {
                    if (!tagVektor(map, *v, zielWinkel)) { continue; }
                } else {
                    readVec(*v, zielWinkel);
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Face;
                step.startMs = t;
                step.endMs = t;
                for (int k = 0; k < 3; ++k) { step.to[k] = zielWinkel[k]; }
                step.path = p;
                // Das naechste rotate beginnt HIER (Q3_SetAngles setzt
                // currentAngles).
                for (int k = 0; k < 3; ++k) {
                    facing[k] = step.to[k];
                }
                actor->steps.push_back(std::move(step));
                // rc601 (bewegung, Wege): SetClientViewAngle + Q3_SetDYaw -
                // ab dem naechsten Denkbild mit der neuen Gier weiter.
                if (actor->laufPlan) {
                    float o[3];
                    bool fahrt = false;
                    int neu = -1;
                    if (wegAnhalten(t, o, fahrt, neu) != Halt::Frueher) {
                        gierAusPlan = false;
                        wegPlanen(t, o, fahrt, neu, true);
                    }
                }
                continue;
            }

            // rc601 (bewegung): "true" ohne Gross/klein (Q_stricmp,
            // Q3_Interface.cpp:9345 ff.), und ein laufender Weg geht sofort
            // in der neuen Gangart weiter (STEER::Activate liest die
            // Schalter in jedem Denkbild).
            if (const std::string* v = setValue(child, "SET_WALKING")) {
                actor->gehSchalter = sameName(*v, "true");
                actor->gehTasteZeit.emplace_back(t, actor->gehSchalter && !actor->laufSchalter);   // rc605 (Ende)
                neuPlanen(t);
                continue;
            }

            // SET_RUNNING ist das Gegenstueck - 304 Vorkommen in Ravens
            // Bestand, und ohne es liefe eine Figur, die ausdruecklich auf
            // Laufen gestellt wird, weiter im Gehtempo.
            if (const std::string* v = setValue(child, "SET_RUNNING")) {
                actor->laufSchalter = sameName(*v, "true");
                actor->gehTasteZeit.emplace_back(t, actor->gehSchalter && !actor->laufSchalter);   // rc605 (Ende)
                neuPlanen(t);
                continue;
            }

            // rc605: SET_NO_ACROBATICS - NPC_CanTryJump (NPC_move.cpp:330 MD)
            // verweigert danach jeden NPC-Sprung (Q3_SetNoAcrobatics,
            // Q3_Interface.cpp:5623-5647 MD).
            if (const std::string* v = setValue(child, "SET_NO_FALLTODEATH")) {
                if (npc) {
                    actor->keinFallTod = sameName(*v, "true");
                    neuPlanen(t);
                }
                continue;
            }
            if (const std::string* v = setValue(child, "SET_NO_ACROBATICS")) {
                if (npc) {
                    actor->keineAkrobatik = sameName(*v, "true");
                    neuPlanen(t);
                }
                continue;
            }

            // Pruefung 4a: Q3_Face - die Zeitgeber fuer Blinzeln und Mimik
            if (child.name == "set" && child.args.size() >= 2) {
                GesichtsBefehl b;
                if (gesichtsBefehlArt(child.args[0].text, b.art)) {
                    b.ms = t;
                    b.halten = static_cast<float>(std::atof(child.args[1].text.c_str()));
                    actor->gesicht.push_back(b);
                    continue;
                }
            }
            if (const std::string* v = setValue(child, "SET_CROUCHED")) {
                // Q3_SetCrouched: Q_stricmp("true", data) (Q3_Interface.cpp OJ)
                ActorStep step;
                step.kind = ActorStep::Kind::Crouch;
                step.startMs = t;
                step.endMs = t;
                step.value = sameName(*v, "true") ? 1.0F : 0.0F;
                step.path = p;
                actor->steps.push_back(std::move(step));
                // Pruefung 3: SCF_CROUCHED gilt auch im Gehen (NPC_ApplyScriptFlags
                // in jedem Denkbild) - ein laufender Weg geht geduckt weiter.
                if (npc) {
                    actor->hockSchalter = sameName(*v, "true");
                    neuPlanen(t);
                }
                continue;
            }

            // Wohin die Figur schaut. Das Ziel ist ein Entityname; ohne Ort
            // in der Karte laesst sich nichts damit anfangen.
            if (const std::string* v = setValue(child, "SET_LOOK_TARGET")) {
                ActorStep step;
                step.kind = ActorStep::Kind::Look;
                step.startMs = t;
                step.endMs = t;
                step.path = p;
                if (sameName(*v, "NULL") || v->empty() ||
                    !findEntity(map, *v, step.to)) {
                    step.value = 0.0F;   // Ziel loeschen
                } else {
                    step.value = 1.0F;
                    step.text = *v;
                }
                actor->steps.push_back(std::move(step));
                continue;
            }

            // Wen die Figur ansieht und sich dabei zudreht.
            //
            // Q3_SetWatchTarget (Q3_Interface.cpp:3063) loescht das Ziel bei
            // "NULL", bei "NONE" und wenn der eigene targetname genannt
            // wird - alle drei Faelle mitgenommen.
            if (const std::string* v = setValue(child, "SET_WATCHTARGET")) {
                // rc601 (bewegung): wie Q3_SetWatchTarget (Q3_Interface.cpp:
                // 3264-3296, MD = OpenJK):
                //
                //   nur ein NPC ("is not an NPC" sonst);
                //   "NULL"/"NONE" (Q_stricmp): Zeiger loeschen - desiredYaw
                //       bleibt, die Figur schaut weiter dorthin;
                //   dann G_Find( targetname ): findet es nichts, bleibt das
                //       ALTE Ziel (return vor der Zuweisung). Freigegebene
                //       Entities (waypoint_navgoal, ref_tag, info_null ...)
                //       findet es nie; "player" ist der Spieler;
                //   der eigene Name loescht erst und findet dann sich selbst:
                //       die Figur schaut auf sich - vectoangles eines
                //       Nullvektors ist Gier 0.
                //
                // Das Watchtarget dreht den Koerper nur in BS_CINEMATIC
                // (NPC_BSCinematic, NPC_behavior.cpp:304) - siehe Actor::at.
                if (!npc) {
                    continue;
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Watch;
                step.startMs = t;
                step.endMs = t;
                step.path = p;
                if (sameName(*v, "NULL") || sameName(*v, "NONE")) {
                    step.value = 0.0F;
                } else if (sameName(*v, name)) {
                    step.value = 1.0F;
                    step.text = *v;
                    step.index = 1;   // auf sich selbst
                } else if (findeImSpiel(map, *v, step.to, nullptr)) {
                    step.value = 1.0F;
                    step.text = *v;
                } else {
                    continue;   // "can't find WatchTarget": das alte bleibt
                }
                actor->steps.push_back(std::move(step));
                // rc601 (bewegung, Wege): NPC_BSCinematic ueberschreibt
                // desiredYaw ab dem naechsten Denkbild (Rueckwaerts-Bremse).
                neuPlanen(t);
                continue;
            }

            // --- rc601 (bewegung): SET_BEHAVIOR_STATE ----------------------
            //
            // Gemeinsam mit dem Paket saber: ein Schritt Kind::Verhalten mit
            // dem BS_-Namen in Grossbuchstaben (GetIDForString vergleicht ohne
            // Gross/klein). Q3_SetBState (Q3_Interface.cpp:2608 ff.) wirkt nur
            // auf NPCs. Die Gangart haengt daran (siehe gehend) - ein
            // laufender Weg geht im naechsten Denkbild anders weiter.
            if (const std::string* v = setValue(child, "SET_BEHAVIOR_STATE")) {
                if (!npc) {
                    continue;
                }
                ActorStep step;
                step.kind = ActorStep::Kind::Verhalten;
                step.startMs = t;
                step.endMs = t;
                step.text = *v;
                for (char& z : step.text) {
                    z = static_cast<char>(std::toupper(static_cast<unsigned char>(z)));
                }
                step.path = p;
                // Schwerkraft: jedes SET_BEHAVIOR_STATE ausser BS_NOCLIP setzt
                // client->noclip = false (Q3_Interface.cpp:2670-2677, auch
                // bei einem unbekannten Namen) - ein CEILING-Jedi faellt.
                if (step.text != "BS_NOCLIP" && (actor->haengtBisMs < 0.0 || t < actor->haengtBisMs)) {
                    actor->haengtBisMs = t;
                }
                actor->steps.push_back(std::move(step));
                neuPlanen(t);
                continue;
            }

            // --- rc601 (bewegung): SET_DYAW und SET_VIEWTARGET ----------------
            //
            // Gemeldet: "NPCs don't rotate with their YAW_SPEED." Diese beiden
            // SIND die Befehle, mit denen ein Skript eine Figur mit ihrer
            // Drehrate dreht - behaved kannte sie nicht. Beide setzen nur
            // desiredYaw (Q3_SetDYaw, Q3_Interface.cpp:2832 ff.: "if
            // ( !ent->enemy )"), gedreht wird in NPC_UpdateAngles. Und beide
            // halten TID_ANGLE_FACE, bis der Winkel steht (Set,
            // Q3_Interface.cpp:9030-9043; NPC_utils.cpp:388) - dowait darauf
            // wartet die Drehung ab. Gemessen wird gegen das, was desiredYaw
            // im naechsten Denkbild wirklich ist: beim Gehen ueberschreibt es
            // STEER, mit Watchtarget in BS_CINEMATIC NPC_BSCinematic.
            {
                const std::string* dyaw = setValue(child, "SET_DYAW");
                const std::string* sicht = dyaw == nullptr ? setValue(child, "SET_VIEWTARGET") : nullptr;
                if (dyaw != nullptr || sicht != nullptr) {
                    if (!npc) {
                        continue;   // Q3_SetDYaw: "is not an NPC"
                    }
                    const ActorState j = actor->at(t);
                    ActorStep step;
                    step.kind = ActorStep::Kind::Wunschgier;
                    step.startMs = t;
                    step.path = p;
                    float zielNick = 0.0F;
                    bool gefunden = true;
                    if (dyaw != nullptr) {
                        step.value = static_cast<float>(std::atof(dyaw->c_str()));   // atof (Q3_Interface.cpp:9031)
                    } else {
                        // Q3_SetViewTarget (Q3_Interface.cpp:3204 ff.): vom
                        // Auge (origin + viewheight 36) zum Ziel - bei einer
                        // Figur deren Auge, sonst ihr Ursprung.
                        float ort[3];
                        bool zielFigur = false;
                        gefunden = findeImSpiel(map, *sicht, ort, &zielFigur);
                        if (gefunden) {
                            constexpr float kAuge = 36.0F;   // standheight 40 + STANDARD_VIEWHEIGHT_OFFSET -4
                            const float dx = ort[0] - j.pos[0];
                            const float dy = ort[1] - j.pos[1];
                            const float dz = (ort[2] + (zielFigur ? kAuge : 0.0F)) - (j.pos[2] + kAuge);
                            step.value = std::atan2(dy, dx) * 180.0F / std::numbers::pi_v<float>;
                            zielNick = -std::atan2(dz, std::hypot(dx, dy)) * 180.0F / std::numbers::pi_v<float>;
                            step.text = *sicht;
                        } else {
                            // "can't find ViewTarget": desiredYaw bleibt, die
                            // Aufgabe haelt trotzdem ihr Bild.
                            step.value = j.angles[1];
                            step.index = 1;
                        }
                    }
                    // rc601 (bewegung, Durchsicht 2): laeuft oder rollt die Figur
                    // noch (ein Plan), gilt das neue desiredYaw IM Plan - ab dem
                    // naechsten Denkbild ueberschreibt es STEER, solange das Ziel
                    // steht, danach dreht NPC_UpdateAngles dorthin, waehrend sie
                    // ausrollt. Vorher verwarf die Szene ein SET_DYAW, solange das
                    // letzte Wegstueck noch rollte - nach "dowait" auf den Lauf
                    // drehte sich die Figur dann gar nicht. TID_ANGLE_FACE endet
                    // im ersten Denkbild mit "exact" (planGenauAb), sonst vom
                    // letzten Zustand des Plans aus.
                    if (actor->laufPlan && (dyaw != nullptr || gefunden)) {
                        float o[3];
                        bool fahrt = false;
                        int neu = -1;
                        if (wegAnhalten(t, o, fahrt, neu) != Halt::Frueher) {
                            actor->laufZustand.wunschGier = step.value;
                            wegPlanen(t, o, fahrt, neu, true);
                            if (actor->laufPlan) {
                                const LaufPlan& np = *actor->laufPlan;
                                double ende = planGenauAb(np, t);
                                if (ende < 0.0 && !np.takte.empty()) {
                                    const LaufZustand& zl = np.zustaende.back();
                                    const double h = drehHalteMs(
                                        zl.gier, zl.wunschGier, drehRateBei(t),
                                        DrehTakt{npcDrehTaktMs(*actor, actor->at(t).waffe), actor->laufZustand.denkNullMs,
                                                 np.takte.back().t});   // rc604 fix604b (A1)
                                    ende = h < 0.0 ? -1.0 : np.takte.back().t + h;
                                }
                                if (ende >= 0.0) {
                                    step.endMs = ende;
                                    actor->steps.push_back(std::move(step));
                                    continue;
                                }
                            }
                        }
                    }
                    // Das wirkliche desiredYaw im naechsten Denkbild.
                    float wirkt = step.value;
                    const bool kino = j.verhalten == "BS_CINEMATIC";
                    if (kino && j.hasWatchTarget) {
                        wirkt = (std::hypot(j.watchAt[0] - j.pos[0], j.watchAt[1] - j.pos[1]) > 0.5F)
                                    ? std::atan2(j.watchAt[1] - j.pos[1], j.watchAt[0] - j.pos[0]) * 180.0F /
                                          std::numbers::pi_v<float>
                                    : 0.0F;
                    } else if (j.moving && actor->wegIndex >= 0) {
                        const ActorStep& w = actor->steps[static_cast<std::size_t>(actor->wegIndex)];
                        wirkt = std::atan2(w.to[1] - w.from[1], w.to[0] - w.from[0]) * 180.0F / std::numbers::pi_v<float>;
                    }
                    // rc601 (bewegung, teil 3): die Gier Denkbild fuer Denkbild mit
                    // ANGLE2SHORT, der Nick wie bisher.
                    const float nickFehler = (sicht != nullptr && gefunden) ? std::fabs(winkel180(zielNick)) : 0.0F;
                    // rc604 fix604b (A1): OpenJK dreht nur mit Verhalten (DrehTakt).
                    const DrehTakt dt{npcDrehTaktMs(*actor, j.waffe), actor->laufZustand.denkNullMs, t};
                    const double haltGier = drehHalteMs(j.angles[1], wirkt, j.turnDegPerSec, dt);
                    const double haltNick = drehHalteMs(nickFehler, j.turnDegPerSec, dt);
                    const double halt = (haltGier < 0.0 || haltNick < 0.0) ? -1.0 : std::max(haltGier, haltNick);
                    // Drehrate 0: TID_ANGLE_FACE wird nie fertig - die Szene
                    // kennt kein "nie" und haelt nicht; der Ablauf schon.
                    step.endMs = t + std::max(0.0, halt);
                    actor->steps.push_back(std::move(step));
                    continue;
                }
            }


            // Die Haltezeit gehoert zur zuletzt gesetzten Animation.
            //
            // -1 heisst unbegrenzt: einfrieren statt wiederholen. 71 % aller
            // Vorkommen sind -1. Eine positive Zahl haelt so viele
            // Millisekunden, 0 hebt das Halten auf.
            for (const auto& [key, teil] :
                 {std::pair{"SET_ANIM_HOLDTIME_BOTH", AnimPart::Both},
                  std::pair{"SET_ANIM_HOLDTIME_UPPER", AnimPart::Upper},
                  std::pair{"SET_ANIM_HOLDTIME_LOWER", AnimPart::Lower}}) {
                if (const std::string* v = setValue(child, key)) {
                    ActorStep step;
                    step.kind = ActorStep::Kind::Hold;
                    step.startMs = t;
                    try {
                        step.value = std::stof(*v);
                    } catch (...) {
                        step.value = 0.0F;
                    }
                    step.endMs = (step.value > 0.0F) ? t + step.value : t;
                    step.part = teil;
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                    break;
                }
            }

            // --- Die Geschwindigkeiten ----------------------------------
            //
            // Q3_SetWalkSpeed / Q3_SetRunSpeed (Q3_Interface.cpp:3370,
            // 3404) haben eine Eigenheit, die man nachlesen muss:
            //
            //     if(int_data == 0)
            //     {
            //         self->NPC->stats.walkSpeed = self->client->ps.speed = 1;
            //     }
            //
            //     self->NPC->stats.walkSpeed = self->client->ps.speed = int_data;
            //
            // Es fehlt das else. Der Block laeuft, setzt 1 - und die Zeile
            // darunter ueberschreibt es sofort wieder mit der Null. Die
            // Null bleibt also eine Null.
            //
            // Und eine Null steht wirklich still: PM_CmdScale
            // (bg_pmove.cpp:784) rechnet
            //
            //     scale = ps->speed * max / (127 * total)
            //
            // Mit speed 0 ist scale 0 und die Figur bewegt sich nicht.
            //
            // Das ist kein Randfall. In dieser Mission sind 25 der 34
            // SET_WALKSPEED und 25 der 26 SET_RUNSPEED genau 0.000 - der
            // uebliche Griff, um eine Figur fuer die Zwischensequenz
            // festzunageln. behaved hat sie bisher trotzdem losmarschieren
            // lassen.
            // rc601 (bewegung): int_data = atoi( data ) (Q3_Interface.cpp:
            // 9070-9078) - "55.700" ist 55, Text ist 0. Und ein laufender Weg
            // geht ab sofort mit dem neuen Tempo weiter.
            // Ein Ausdruck ($get(...)$) ist hier nicht auszurechnen - dann
            // bleibt das Tempo, wie bisher.
            // rc601 (bewegung, BS_NOCLIP): "stats.walkSpeed = client->ps.speed
            // = int_data" - ps.speed gilt bis zum naechsten STEER::Activate;
            // in BS_NOCLIP (PM_CmdScale) ist es DAS Tempo.
            if (const std::string* v = setValue(child, "SET_WALKSPEED")) {
                if (child.args[1].kind != Arg::Kind::Expr) {
                    walkSpeed = static_cast<float>(std::atoi(v->c_str()));
                    psTempoSetzen(t, std::atoi(v->c_str()));
                }
                continue;
            }
            if (const std::string* v = setValue(child, "SET_RUNSPEED")) {
                if (child.args[1].kind != Arg::Kind::Expr) {
                    runSpeed = static_cast<float>(std::atoi(v->c_str()));
                    psTempoSetzen(t, std::atoi(v->c_str()));
                }
                continue;
            }
            // Q3_SetYawSpeed (Q3_Interface.cpp:3438) schreibt den Wert
            // ungeprueft in die Werte des NPC. Der Schritt wirkt erst zur
            // Auswertungszeit, denn gedreht wird dort - anders als beim
            // Gehen, dessen Dauer hier festgelegt wird.
            if (const std::string* v = setValue(child, "SET_YAWSPEED")) {
                if (!npc) {
                    continue;   // rc601 (bewegung): Q3_SetYawSpeed "is not an NPC"
                }
                ActorStep step;
                step.kind = ActorStep::Kind::TurnRate;
                step.startMs = t;
                step.endMs = t;
                step.path = p;
                // rc601 (bewegung, Review): float_data = atof( data )
                // (Q3_Interface.cpp:9085-9087 MD) - wie der Ablauf. std::stof
                // warf bei "fast" oder "", und dann galten 330 statt 60 Grad/s.
                step.value = turnRateFor(static_cast<float>(std::atof(v->c_str())));
                actor->steps.push_back(std::move(step));
                neuPlanen(t);   // rc601 (bewegung, Wege): NPC_UpdateAngles dreht ab jetzt so
                continue;
            }
            // --- rc601 (bewegung, Review): set ( SET_GRAVITY ) ----------------
            //
            // Q3_SetGravity (Q3_Interface.cpp:3788-3807, 9105-9107 MD): nur ein
            // client (NPC oder Spieler), float_data = atof( data ), ab dann
            // SVF_CUSTOM_GRAVITY. Gerechnet wird in schwerkraft.cpp.
            // rc605 (Ende, trigger_hurt): SET_HEALTH (atoi, Q3_SetHealth: < 0 wird
            // 0), SET_INVINCIBLE und SET_UNDYING ("true" -> FL_GODMODE /
            // FL_UNDYING, sonst aus; Q3_Interface.cpp:8989-8992, 5806-5862 MD).
            // Nur gemerkt - der Befehl geht weiter seinen Weg.
            if (const std::string* v = setValue(child, "SET_HEALTH")) {
                if (child.args[1].kind != Arg::Kind::Expr) {
                    actor->gesundheitGesetzt.emplace_back(t, std::max(0, std::atoi(v->c_str())));
                }
            } else if (const std::string* gv = setValue(child, "SET_INVINCIBLE")) {
                actor->gottmodus.emplace_back(t, sameName(*gv, "true"));
            } else if (const std::string* uv = setValue(child, "SET_UNDYING")) {
                actor->unsterblich.emplace_back(t, sameName(*uv, "true"));
            } else if (const std::string* nv = setValue(child, "SET_NOTARGET")) {
                // Q3_Set: nur "true"/"false" (Q3_Interface.cpp:8597-8602 OpenJK)
                if (sameName(*nv, "true") || sameName(*nv, "false")) { actor->keinZiel.emplace_back(t, sameName(*nv, "true")); }
            } else if (const std::string* tv = setValue(child, "SET_PLAYER_TEAM")) {
                actor->teamGesetzt.emplace_back(t, *tv);
            } else if (const std::string* av = setValue(child, "SET_ARMOR")) {
                // rc605 (Ende): Q3_SetArmor - ps.stats[STAT_ARMOR] = data (nur der
                // Spieler wird auf STAT_MAX_HEALTH begrenzt; Q3_Interface.cpp:2335-2358 OpenJK).
                if (child.args[1].kind != Arg::Kind::Expr) {
                    actor->ruestungGesetzt.emplace_back(t, std::atoi(av->c_str()));
                }
            }
            if (const std::string* v = setValue(child, "SET_GRAVITY")) {
                if ((npc || actor->echterSpieler) && child.args[1].kind != Arg::Kind::Expr) {
                    actor->eigeneSchwerkraft.emplace_back(t, static_cast<float>(std::atof(v->c_str())));
                }
                continue;
            }

            if (const std::string* v = setValue(child, "SET_NAVGOAL")) {
                // rc601 (bewegung): Q3_SetNavGoal (Q3_Interface.cpp:2106 ff.)
                //
                //   "null"/"NULL" (Q_stricmp): goalEntity = NULL, die Figur
                //       haelt an, TID_MOVE_NAV ist erledigt. Bis rc600
                //       uebergangen - sie lief weiter bis ans alte Ziel.
                //   unbekannt: "can't find NAVGOAL", return qfalse - das
                //       ALTE Ziel bleibt.
                //   sonst: neues Ziel, ab dem AKTUELLEN Ort (bis rc600 ab
                //       dem vorigen Ziel - ein sichtbarer Sprung, wenn das
                //       neue Ziel vor der Ankunft kam).
                //
                // Die Animation laeuft MIT dem Tempo (gemeldet: "statt sauber
                // ueber den Boden zu laufen slidet er dauerhaft ein
                // bisschen"): bg_panimate.cpp:4824 rechnet animSpeed *=
                // resultspeed / moveSpeedOfAnim, mit 50 beim Gehen und 150
                // beim Laufen (kAnimSpeedWalk, scene.h) - g_noFootSlide ist
                // standardmaessig an (g_main.cpp:640). Das macht wegPlanen.
                //
                // Der Ablauf der Figur laeuft WEITER, waehrend sie geht:
                // SET_NAVGOAL wartet nicht. Wer warten will, schreibt ein
                // wait dahinter - so steht es in den Skripten.
                if (!npc) {
                    continue;   // "tried to set a navgoal on a non-NPC" (Q3_Interface.cpp:2118)
                }
                const bool loeschen = sameName(*v, "NULL");
                NavZiel ziel;
                if (!loeschen) {
                    ziel = navZielAufloesen(map, *v);
                    if (!ziel.gefunden) {
                        continue;   // das alte Ziel bleibt
                    }
                }
                float jetzt[3];
                bool fahrt = false;
                int neu = -1;
                const Halt halt = wegAnhalten(t, jetzt, fahrt, neu);
                if (halt == Halt::Frueher) {
                    // Ein frueheres affect in einem rohen Skript: wie bis
                    // rc600 ein eigener Weg ab hier, der den spaeteren nicht
                    // anruehrt.
                    if (!loeschen) {
                        const bool merkZiel = actor->zielGesetzt;
                        float merkOrt[3] = {actor->zielOrt[0], actor->zielOrt[1], actor->zielOrt[2]};
                        const double merkRadius = actor->zielRadius;
                        const bool merkMitRadius = actor->zielMitRadius;
                        const bool merkMarke = actor->zielMarke;
                        const Path merkPfad = actor->zielPfad;
                        actor->zielGesetzt = true;
                        for (int k = 0; k < 3; ++k) { actor->zielOrt[k] = ziel.ort[k]; }
                        actor->zielRadius = ziel.radius;
                        actor->zielMitRadius = ziel.mitRadius;
                        actor->zielMarke = ziel.marke;
                        actor->zielPfad = p;
                        wegPlanen(t, jetzt, false, -1, false);
                        actor->zielGesetzt = merkZiel;
                        for (int k = 0; k < 3; ++k) { actor->zielOrt[k] = merkOrt[k]; }
                        actor->zielRadius = merkRadius;
                        actor->zielMitRadius = merkMitRadius;
                        actor->zielMarke = merkMarke;
                        actor->zielPfad = merkPfad;
                    }
                    continue;
                }
                if (loeschen) {
                    actor->zielGesetzt = false;
                    wegPlanen(t, jetzt, fahrt, neu, true);   // verwirft einen Weg aus demselben Bild
                    continue;
                }
                actor->zielGesetzt = true;
                for (int k = 0; k < 3; ++k) { actor->zielOrt[k] = ziel.ort[k]; }
                actor->zielRadius = ziel.radius;
                actor->zielMitRadius = ziel.mitRadius;
                actor->zielMarke = ziel.marke;
                actor->zielPfad = p;
                // rc601 (bewegung, Wege): NPC_SetMoveGoal - tempGoal->waypoint
                // = WAYPOINT_NONE, noWaypointTime = 0, lastWaypoint = NONE
                // (g_nav.cpp:43-91, Q3_Interface.cpp:2163).
                actor->laufZustand.neuesZiel();
                wegPlanen(t, jetzt, fahrt, neu, true);
                continue;
            }

            // Animationen, falls das Skript sie ausdruecklich setzt.
            // Die drei Befehle treffen VERSCHIEDENE Knochen - siehe
            // torsoAnimation in scene.h. Der Koerperteil wandert deshalb
            // mit in den Schritt.
            for (const auto& [key, teil] :
                 {std::pair{"SET_ANIM_BOTH", AnimPart::Both},
                  std::pair{"SET_ANIM_UPPER", AnimPart::Upper},
                  std::pair{"SET_ANIM_LOWER", AnimPart::Lower}}) {
                if (const std::string* v = setValue(child, key)) {
                    // Pruefung 3: Q3_SetAnimLower/Upper (Q3_Interface.cpp OJ):
                    // "if ( !PM_HasAnimation( ent, animID ) ) return qfalse;" -
                    // eine Animation, die das Modell nicht hat (numFrames 0) oder
                    // die animTable nicht kennt, setzt nichts.
                    if (hilfe != nullptr && hilfe->hatAnim && !hilfe->hatAnim(actor->name, *v)) { break; }
                    ActorStep step;
                    step.kind = ActorStep::Kind::Anim;
                    step.startMs = t;
                    step.endMs = t;
                    // Der Anim-Timer: ein wait( "task" ) endet erst, wenn
                    // er abgelaufen ist (TID_ANIM_*, bg_panimate.cpp:4399).
                    if (hilfe != nullptr && hilfe->animDauer) {
                        const double d = hilfe->animDauer(actor->name, *v);
                        if (d > 0.0) { step.endMs = t + d; }
                    }
                    step.text = *v;
                    step.part = teil;
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                    break;
                }
            }

            // remove / kill INNERHALB eines affect-Blocks.
            //
            // Das Ziel ist meist eine ANDERE Figur - 38 der 56 Entfernungen
            // in dieser Mission stehen so. "self" trifft die Figur des
            // Blocks; "enemy" koennen wir nicht aufloesen, weil behaved
            // keine Gegner kennt.
            //
            // Gesammelt statt sofort gesetzt: siehe die Begruendung bei
            // `entfernt` weiter oben.
            if ((child.name == "remove" || child.name == "kill") &&
                !child.args.empty()) {
                const std::string& ziel = child.args[0].text;
                auto& liste = (child.name == "kill") ? getoetet : entfernt;
                if (ziel == "self") {
                    liste.emplace_back(name, t);
                } else if (ziel != "enemy" && !ziel.empty()) {
                    liste.emplace_back(ziel, t);
                }
                continue;
            }

            if (const std::string* v = setValue(child, "SET_FIRE_WEAPON")) {
                ActorStep step;
                step.kind = ActorStep::Kind::Fire;
                step.startMs = t;
                step.endMs = t;
                step.value = (*v == "true") ? 1.0F : 0.0F;
                step.path = p;
                actor->steps.push_back(std::move(step));
                continue;
            }

            // --- KAMPF a (21.11.2026): Machtkraefte aus dem Skript ------------------
            //
            // SET_FORCE_<Kraft> "true"/"false" setzt oder loescht das Bit der Kraft in ps.forcePowersForced
            // (Q3_SetForcePower); WP_CheckForcedPowers loest sie im naechsten ClientThink aus. SET_FORCE_PUSH_FAKE ruft
            // den Stoss sofort (ForceThrow ..., fake). SET_FORCE_<Kraft>_LEVEL n und SET_NO_FORCE gehoeren dazu. Nur fuer
            // Entities mit client (Q3_SetForcePower: "not a client!").
            if (child.name == "set" && child.args.size() >= 2 && actor->brushModel <= 0 &&
                child.args[0].text.compare(0, 10, "SET_FORCE_") == 0) {
                const std::string& befehl = child.args[0].text;
                const std::string& wert = child.args[1].text;
                std::string kraft;
                bool stufe = false;
                if (befehl == "SET_FORCE_PUSH_FAKE") {
                    kraft = "PUSH_FAKE";
                } else if (machtKraftName(befehl, kraft, stufe)) {
                } else {
                    kraft.clear();
                }
                if (!kraft.empty()) {
                    ActorStep step;
                    step.kind = stufe ? ActorStep::Kind::MachtStufe : ActorStep::Kind::Macht;
                    step.startMs = t;
                    step.endMs = t;
                    step.text = kraft;
                    step.value = stufe ? static_cast<float>(std::atoi(wert.c_str())) : (sameName(wert, "true") ? 1.0F : 0.0F);
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                    continue;
                }
            }
            if (const std::string* v = setValue(child, "SET_NO_FORCE")) {
                if (actor->brushModel <= 0) {
                    ActorStep step;
                    step.kind = ActorStep::Kind::KeineMacht;
                    step.startMs = t;
                    step.endMs = t;
                    step.value = sameName(*v, "true") ? 1.0F : 0.0F;
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                }
                continue;
            }

            // KAMPF b1 (22.11.2026): SET_ALT_FIRE "true"/"false" (Q3_SetAltFire: nur NPCs, "is not an NPC!") - die Schuesse rechnet
            // kampfPlaeneRechnen (bhed/kampf.h).
            if (const std::string* v = setValue(child, "SET_ALT_FIRE")) {
                if (actor->brushModel <= 0) {
                    ActorStep step;
                    step.kind = ActorStep::Kind::AltFeuer;
                    step.startMs = t;
                    step.endMs = t;
                    step.value = sameName(*v, "true") ? 1.0F : 0.0F;
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                }
                continue;
            }

            if (const std::string* v = setValue(child, "SET_SHOT_SPACING")) {
                ActorStep step;
                step.kind = ActorStep::Kind::ShotSpacing;
                step.startMs = t;
                step.endMs = t;
                step.value = std::strtof(v->c_str(), nullptr);
                step.path = p;
                actor->steps.push_back(std::move(step));
                continue;
            }

            // --- rc601 (saber): SET_SABERCOLLISIONS ---------------------------
            //
            // SET_BEHAVIOR_STATE las das Paket saber hier ein zweites Mal; rc601
            // integ: es gilt allein die Fassung des Pakets bewegung weiter oben
            // (mit noclip/Gierereignissen) - beide erzeugten denselben Schritt.
            // SET_SABERCOLLISIONS (nur Movie Duels): "true" ohne Gross/klein
            // schaltet ein, alles andere aus; jede Entity mit client
            // (Q3_Interface.cpp:10307-10325 MD). Ob es wirkt, entscheidet
            // erst das Regelwerk (saberMovieDuelsRegeln).
            if (const std::string* v = setValue(child, "SET_SABERCOLLISIONS")) {
                if (actor->brushModel > 0) {
                    continue;
                }
                ActorStep step;
                step.kind = ActorStep::Kind::SaberKollision;
                step.startMs = t;
                step.endMs = t;
                step.value = sameName(*v, "true") ? 1.0F : 0.0F;
                step.path = p;
                actor->steps.push_back(std::move(step));
                continue;
            }

            if (const std::string* v = setValue(child, "SET_SABERACTIVE")) {
                ActorStep step;
                step.kind = ActorStep::Kind::Saber;
                step.startMs = t;
                step.endMs = t;
                step.value = (*v == "true") ? 1.0F : 0.0F;
                step.path = p;
                actor->steps.push_back(std::move(step));
                continue;
            }

            // --- Waffe und Schwerter ------------------------------------
            //
            // Gezaehlt ueber die Skripte der Mod (.IBI in allen .pk3):
            // SET_WEAPON 1278 mal, SET_SABERACTIVE 1185, SET_SABER2 141,
            // SET_SABER1 95, SET_SABER1BLADEON/OFF 42, SET_SABER2BLADEON/OFF
            // 21, SET_ADDLHANDBOLT_MODEL 23, SET_SABER1_COLOR1 11.
            //
            // Die Namen werden HIER aufgeloest (Modellpfad, .sab-Eintrag,
            // "random"), damit Actor::at nur noch Zahlen umlegt.
            if (const std::string* v = setValue(child, "SET_WEAPON")) {
                ActorStep step;
                step.kind = ActorStep::Kind::Waffe;
                step.startMs = t;
                step.endMs = t;
                // GetIDForString vergleicht ohne Gross/Klein; "drop" ist
                // ein eigener Fall in Q3_SetWeapon (Q3_Interface.cpp:3528).
                std::string w = *v;
                for (char& z : w) {
                    z = static_cast<char>(std::toupper(static_cast<unsigned char>(z)));
                }
                if (w == "DROP") {
                    w = "drop";
                }
                // Was nicht mit WP_ beginnt, kennt WPTable nicht: G_SetWeapon
                // bekaeme -1 und liefe ins Leere. Uebergehen.
                if (w != "drop" && w.compare(0, 3, "WP_") != 0) {
                    continue;
                }
                step.text = w;
                if (w != "drop" && w != "WP_NONE" && w != "WP_SABER") {
                    bool kotor = false;
                    if (hilfe != nullptr && hilfe->npcs != nullptr) {
                        std::string typ = actor->npcType;
                        for (char& z : typ) {
                            z = static_cast<char>(std::tolower(static_cast<unsigned char>(z)));
                        }
                        const auto it = hilfe->npcs->find(typ);
                        kotor = (it != hilfe->npcs->end()) && it->second.kotorWeapons;
                    }
                    step.index = waffenModellIndex(*actor, w, kotor, hilfe);
                }
                step.path = p;
                const float rateVorher = drehRateBei(t);
                actor->steps.push_back(std::move(step));
                // rc601 (bewegung, Durchsicht 2): die Drehrate haengt an der
                // Waffe (npcDrehrate) - ein laufender Weg dreht ab jetzt so.
                // Nur bei einer Aenderung: sonst bliebe der Plan derselbe.
                if (npc && drehRateBei(t) != rateVorher) { neuPlanen(t); }
                continue;
            }
            {
                // SET_SABER1 / SET_SABER2 (WP_SetSaber).
                int fach = -1;
                const std::string* v = setValue(child, "SET_SABER1");
                if (v != nullptr) {
                    fach = 0;
                } else if ((v = setValue(child, "SET_SABER2")) != nullptr) {
                    fach = 1;
                }
                if (v != nullptr) {
                    ActorStep step;
                    step.kind = ActorStep::Kind::SaberWahl;
                    step.startMs = t;
                    step.endMs = t;
                    step.slot = fach;
                    step.text = *v;
                    std::string k = *v;
                    for (char& z : k) {
                        z = static_cast<char>(std::tolower(static_cast<unsigned char>(z)));
                    }
                    if (k == "none" || k == "remove") {
                        // WP_RemoveSaber setzt die VORGABEN ein.
                        step.index = saberArtIndex(*actor, "", fach, hilfe);
                    } else {
                        step.index = saberArtIndex(*actor, *v, fach, hilfe);
                        // Ein Zweihaender im zweiten Fach: WP_SetSaber
                        // entfernt ihn gleich wieder (wp_saberLoad.cpp:3099).
                        if (fach == 1 &&
                            actor->saberArten[static_cast<std::size_t>(step.index)].zweihaendig) {
                            step.text = "none";
                            step.index = saberArtIndex(*actor, "", fach, hilfe);
                        }
                    }
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                    continue;
                }
            }
            {
                // SET_SABER1_COLOR1 .. SET_SABER2_COLOR2 (WP_SaberSetColor):
                // "toSet - SET_SABER1_COLOR1" ist die KLINGE, nicht das
                // Schwert (Q3_Interface.cpp:10070 ff.).
                static const char* const kFarbSchluessel[4] = {
                    "SET_SABER1_COLOR1", "SET_SABER1_COLOR2", "SET_SABER2_COLOR1",
                    "SET_SABER2_COLOR2"};
                bool gefunden = false;
                for (int f = 0; f < 4 && !gefunden; ++f) {
                    const std::string* v = setValue(child, kFarbSchluessel[f]);
                    if (v == nullptr) {
                        continue;
                    }
                    gefunden = true;
                    ActorStep step;
                    step.kind = ActorStep::Kind::SaberFarbe;
                    step.startMs = t;
                    step.endMs = t;
                    step.slot = f / 2;
                    step.index = f % 2;
                    // "random" wuerfelt TranslateSaberColor bei JEDEM Befehl
                    // neu; die Saat traegt deshalb die Zeit mit.
                    step.text = saberFarbeAufloesen(
                        *v, actor->name + "|" + kFarbSchluessel[f] + "|" +
                                std::to_string(static_cast<long long>(t)));
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                }
                if (gefunden) {
                    continue;
                }
            }
            {
                // SET_SABER1BLADEON .. SET_SABER2BLADEOFF: atoi(data) ist
                // die Klinge, von 0 an gezaehlt (Q3_Interface.cpp:9704 ff.).
                static const char* const kKlingenSchluessel[4] = {
                    "SET_SABER1BLADEON", "SET_SABER1BLADEOFF", "SET_SABER2BLADEON",
                    "SET_SABER2BLADEOFF"};
                bool gefunden = false;
                for (int f = 0; f < 4 && !gefunden; ++f) {
                    const std::string* v = setValue(child, kKlingenSchluessel[f]);
                    if (v == nullptr) {
                        continue;
                    }
                    gefunden = true;
                    ActorStep step;
                    step.kind = ActorStep::Kind::KlingeSchalter;
                    step.startMs = t;
                    step.endMs = t;
                    step.slot = f / 2;
                    // atoi: "1.000" gibt 1, wie in der Engine.
                    step.index = std::atoi(v->c_str());
                    step.value = (f % 2 == 0) ? 1.0F : 0.0F;
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                }
                if (gefunden) {
                    continue;
                }
            }
            {
                // SET_ADDRHANDBOLT_MODEL & Co. (Q3_Interface.cpp:9576 ff.).
                static const char* const kHandSchluessel[4] = {
                    "SET_ADDRHANDBOLT_MODEL", "SET_ADDLHANDBOLT_MODEL",
                    "SET_REMOVERHANDBOLT_MODEL", "SET_REMOVELHANDBOLT_MODEL"};
                bool gefunden = false;
                for (int f = 0; f < 4 && !gefunden; ++f) {
                    const std::string* v = setValue(child, kHandSchluessel[f]);
                    if (v == nullptr) {
                        continue;
                    }
                    gefunden = true;
                    ActorStep step;
                    step.kind = ActorStep::Kind::HandModell;
                    step.startMs = t;
                    step.endMs = t;
                    step.slot = f % 2;          // 0 rechts, 1 links
                    step.value = (f < 2) ? 1.0F : 0.0F;
                    step.text = *v;
                    if (f < 2) {
                        step.index = modellIndex(*actor, *v);
                    }
                    step.path = p;
                    actor->steps.push_back(std::move(step));
                }
                if (gefunden) {
                    continue;
                }
            }

            // Q3_SetMorelight: nur mit ent->NPC; SET_MORELIGHT_PLAYER gibt es nur in Movie Duels
            // (Q3_SetMoreLightnpc, FL_MORELIGHPLAYER) und gilt fuer jede Figur.
            const std::string* mehrLichtWert = sameName(actor->name, "player") ? nullptr : setValue(child, "SET_MORELIGHT");
            if (mehrLichtWert == nullptr && regelwerkMovieDuels()) { mehrLichtWert = setValue(child, "SET_MORELIGHT_PLAYER"); }
            if (mehrLichtWert != nullptr) {
                ActorStep step;
                step.kind = ActorStep::Kind::MehrLicht;
                step.startMs = t;
                step.endMs = t;
                step.value = gleichOhneFallNpc(*mehrLichtWert, "true") ? 1.0F : 0.0F;
                step.path = p;
                actor->steps.push_back(std::move(step));
                continue;
            }
            if (const std::string* v = setValue(child, "SET_INVISIBLE")) {
                ActorStep step;
                step.kind = (*v == "true") ? ActorStep::Kind::Hide
                                           : ActorStep::Kind::Show;
                step.startMs = t;
                step.endMs = t;
                step.path = p;
                actor->steps.push_back(std::move(step));
                continue;
            }
        }
        };
        run(n.children, Path{i}, 0);
    }

    // --- rc602: die Figuren, die beim Laden der Karte spawnen -------------
    //
    // SP_NPC_spawner: ohne targetname denkt der Spawner bei
    // START_TIME_REMOVE_ENTS + 50 und spawnt (NPC_spawn.cpp:2037 ff. OpenJK,
    // :3087 ff. MD) - die Figur steht da, ob ein Skript sie nennt oder nicht.
    // Gemeldet: "der NPC droid fehlt" (md_am_sith, NPC_Droid_R2D2 ohne Namen
    // neben ani1). Eine Figur ohne NPC_targetname hat im Spiel keinen Namen
    // (NPC_Spawn_Do gibt nur NPC_targetname weiter); hier heisst sie
    // "<classname>#<index>", damit die Vorschau sie fuehren kann. Vor den
    // Entfernungen, damit remove/kill auch eine benannte Kartenfigur trifft.
    if (hilfe != nullptr && hilfe->kartenFiguren) {
        for (std::size_t ei = 0; ei < map.entities.size(); ++ei) {
            const MapEntity& e = map.entities[ei];
            if (!npcSpawntBeimKartenstart(e)) {
                continue;
            }
            // rc604: "notsingle" und das Bit der Schwierigkeit entfernen jede
            // Entity (G_SpawnGEntityFromSpawnVars, g_spawn.cpp:1096-1101 OpenJK).
            if (!spawntBeiSchwierigkeit(e, regelwerkSpielstufe())) {
                continue;
            }
            const std::string* nt = e.find("NPC_targetname");
            const std::string name = nt != nullptr ? *nt : std::string();
            // rc604 fix604: die Darsteller anderer Zwischensequenzen nicht.
            if (hilfe->fremdeDarsteller != nullptr && !name.empty()) {
                std::string kl = name;
                for (char& c : kl) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                if (hilfe->fremdeDarsteller->count(kl) != 0U) { continue; }
            }
            bool schon = false;
            for (const Actor& a : out.actors) {
                schon = schon || a.kartenEntity == static_cast<int>(ei) || (!name.empty() && sameName(a.name, name));
            }
            if (schon) {
                continue;
            }
            figurAnlegen(name.empty() ? e.classname + "#" + std::to_string(ei) : name, &e);
            out.actors.back().kartenEntity = static_cast<int>(ei);
            out.actors.back().kartenFigur = true;
        }
    }
    // rc608 Teil 13d: wen ein use ( "<spawner>" ) spawnt, den gibt es im Spiel, auch wenn kein affect ihn nennt
    // (G_UseTargets2 -> NPC_Spawn bzw. NPC_VehicleSpawnUse -> G_VehicleSpawn, NPC_spawn.cpp:3142 MD; der Name ist
    // NPC_targetname, NPC_Spawn_Do :2703). Im Spiel gesehen: ein per use gespawnter Gleiter, den ein Reiter per
    // SET_VEHICLE besteigt (SP/g13d, g13d_reit). Bis hierher fehlte er der Vorschau samt Ritt.
    if (hilfe != nullptr && hilfe->erscheint != nullptr) {
        for (const auto& [name, ab] : *hilfe->erscheint) {
            (void)ab;
            if (out.find(name) != nullptr) { continue; }
            const MapEntity* sp = findSpawner(map, name);
            if (sp == nullptr || !isNpcSpawner(*sp)) { continue; }
            figurAnlegen(name, sp);
        }
    }
    // rc604: misc_atst_drivable - der AT-ST zum Einsteigen steht ab dem Laden
    // da (SP_misc_atst_drivable): misc_atst_setanim(ent, rootBone, BOTH_STAND2)
    // mit BONE_ANIM_OVERRIDE_FREEZE (g_misc.cpp:2917-2945 OpenJK) - einmal,
    // dann steht das letzte Bild -, und G2API_SetSurfaceOnOff(...,
    // "head_hatchcover", 0): Flaggen 0 = die Flaeche ist AN (G2_SetSurfaceOnOff,
    // G2SURFACEFLAG_OFF waere 2) - so wie das Modell sie ohnehin zeigt. Ein
    // Name fuer ICARUS kommt erst mit dem Einsteigen (misc_atst_use).
    if (hilfe != nullptr && hilfe->kartenFiguren) {
        for (std::size_t ei = 0; ei < map.entities.size(); ++ei) {
            const MapEntity& e = map.entities[ei];
            if (e.classname != "misc_atst_drivable" || !spawntBeiSchwierigkeit(e, regelwerkSpielstufe())) { continue; }
            bool schon = false;
            for (const Actor& a : out.actors) { schon = schon || a.kartenEntity == static_cast<int>(ei); }
            if (schon) { continue; }
            figurAnlegen(e.classname + "#" + std::to_string(ei), &e);
            Actor& at = out.actors.back();
            at.kartenEntity = static_cast<int>(ei);
            at.kartenFigur = true;
            ActorStep anim;
            anim.kind = ActorStep::Kind::Anim;
            anim.startMs = 0.0;
            anim.endMs = 0.0;
            anim.text = "BOTH_STAND2";
            anim.part = AnimPart::Both;
            if (hilfe->animDauer) {
                const double d = hilfe->animDauer(at.name, anim.text);
                if (d > 0.0) { anim.endMs = d; }
            }
            at.steps.push_back(anim);
            ActorStep frei;
            frei.kind = ActorStep::Kind::Hold;
            frei.startMs = 0.0;
            frei.endMs = 0.0;
            frei.value = -1.0F;   // BONE_ANIM_OVERRIDE_FREEZE: das letzte Bild bleibt
            frei.part = AnimPart::Both;
            at.steps.push_back(frei);
        }
    }

    // --- Die gesammelten Entfernungen zuordnen ---------------------------
    //
    // Jetzt stehen alle Figuren fest, also darf out.actors wachsen: die
    // Zeiger aus der Schleife oben werden nicht mehr gebraucht.
    //
    // Eine Figur, die nur ENTFERNT wird und sonst nirgends vorkommt, wird
    // hier NICHT angelegt. Ohne affect-Block hat sie keine Bahn, und eine
    // Figur zu erfinden, um sie im selben Atemzug verschwinden zu lassen,
    // brachte nichts als einen Eintrag in der Liste.
    // pruefung1: G_Find vergleicht ohne Gross/klein (Q_stricmp, g_utils.cpp) -
    // remove/kill "obi1" trifft auch die Figur "OBI1" der Karte.
    for (const auto& [ziel, wann] : entfernt) {
        for (Actor& a : out.actors) {
            if (!sameName(a.name, ziel)) {
                continue;
            }
            ActorStep step;
            step.kind = ActorStep::Kind::Gone;
            step.startMs = wann;
            step.endMs = wann;
            a.steps.push_back(std::move(step));
        }
    }

    // --- kill: die Figur STIRBT --------------------------------------------
    //
    // CQuake3GameInterface::Kill (Q3_Interface.cpp:9661 OpenJK) setzt health
    // auf 0 und ruft die Sterbefunktion - bei einer Figur player_die. Welche
    // Todesanimation, waehlt dort die Kette aus Haltung, Trefferort, Richtung,
    // Mittel und Klasse (bhed/todesanim.h, Pruefung 2); die Animation haelt
    // mit HOLD am letzten Bild (PM_SetLegsAnimTimer -1). Die Leiche bleibt
    // liegen; nur remove gibt die Entity frei.
    //
    // Ein Brush-Modell (func_breakable) zerbricht statt zu sterben - das
    // Zerbrechen zeichnet MoverSim; hier verschwindet es nur.
    // rc605 (Ende, Jedi Outcast): Schuebe ohne Plan, die kein spaeterer Plan
    // genommen hat - die Figur steht danach dort.
    if (hilfe != nullptr && hilfe->schubWege) {
        for (Actor& a : out.actors) {
            std::string kl = a.name;
            for (char& c : kl) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            const auto it = hilfe->schubWege->find(kl);
            if (it == hilfe->schubWege->end()) { continue; }
            for (const std::shared_ptr<const LaufPlan>& p : it->second) { schubSchrittDazu(a, p, 1.0e300); }
        }
    }
    // Rc608 Teil 6: der Rueckstoss, den kein spaeterer Plan genommen hat (nur der Ort), und der Schmerz.
    if (hilfe != nullptr) {
        for (Actor& a : out.actors) {
            std::string kl = a.name;
            for (char& c : kl) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            if (hilfe->stossWege) {
                const auto it = hilfe->stossWege->find(kl);
                if (it != hilfe->stossWege->end()) {
                    for (const std::shared_ptr<const LaufPlan>& p : it->second) {
                        bool schon = false;
                        for (const ActorStep& st : a.steps) { schon = schon || (st.kind == ActorStep::Kind::WalkTo && st.lauf == p); }
                        if (schon || !p || p->takte.empty()) { continue; }
                        schubSchrittDazu(a, p, 1.0e300);
                        a.steps.back().nurOrt = true;
                    }
                }
            }
            for (const SchmerzAufruf& sch : hilfe->schmerzen) {
                if (!sameName(a.name, sch.figur)) { continue; }
                double d = 0.0;
                if (hilfe->animDauer && !sch.anim.empty()) { d = hilfe->animDauer(a.name, sch.anim); }
                if (d > 0.0 && !sch.nurTorso) {
                    ActorStep beine;
                    beine.kind = ActorStep::Kind::Anim;
                    beine.startMs = sch.ms;
                    beine.endMs = sch.ms + d;
                    beine.text = sch.anim;
                    beine.part = (sch.torsoMs > 0.0 || sch.nurBeine) ? AnimPart::Lower : AnimPart::Both;
                    beine.schmerz = kampfC1An();
                    a.steps.push_back(std::move(beine));
                }
                if (d > 0.0 && (sch.torsoMs > 0.0 || sch.nurTorso) && !sch.nurBeine) {
                    ActorStep torso;
                    torso.kind = ActorStep::Kind::Anim;
                    torso.startMs = sch.ms;
                    torso.endMs = sch.ms + (sch.torsoMs > 0.0 ? sch.torsoMs : d);
                    torso.text = sch.anim;
                    torso.part = AnimPart::Upper;
                    torso.schmerz = kampfC1An();
                    a.steps.push_back(std::move(torso));
                }
                if (!sch.klang.empty()) {
                    TodesFolge f;
                    f.ms = sch.ms;
                    f.figur = a.name;
                    TodKlang klang;
                    klang.datei = sch.klang;
                    klang.kanal = TodKlang::Kanal::Voice;
                    f.klaenge.push_back(std::move(klang));
                    f.rohZ = a.at(sch.ms).pos[2];
                    out.todesFolgen.push_back(std::move(f));
                }
            }
        }
    }
    for (Actor& a : out.actors) {
        std::stable_sort(a.steps.begin(), a.steps.end(),
                         [](const ActorStep& x, const ActorStep& y) { return x.startMs < y.startMs; });
    }
    // Pruefung 2: der Zeit nach - ein zweites kill trifft eine Leiche
    // (ps.pm_type == PM_DEAD, player_die zuckt nur noch).
    std::stable_sort(getoetet.begin(), getoetet.end(),
                     [](const std::pair<std::string, double>& x, const std::pair<std::string, double>& y) { return x.second < y.second; });
    for (const auto& [ziel, wannKill] : getoetet) {
        // KAMPF c1: der Tod aus einem Kampf-Geschoss im Serverbild T gilt ab T + kKampfNachTrefferMs (bhed/kampf.h)
        double wann = wannKill;
        // (KAMPF c2: ebenso der Tod an einer Klinge - die Klingen des Serverbilds T sehen die Figur vor ihrem G_Damage)
        if (hilfe != nullptr && hilfe->kampfTodLage) {
            float p[3];
            int o = -1;
            int sch = 0;
            bool schwert = false;
            if (hilfe->kampfTodLage(ziel, wannKill, p, o, sch, schwert) && (kampfC1An() || schwert)) { wann = wannKill + kKampfNachTrefferMs; }
        }
        for (Actor& a : out.actors) {
            if (!sameName(a.name, ziel)) {
                continue;
            }
            const bool schonTot = a.getoetetMs >= 0.0;
            a.getoetetMs = a.getoetetMs < 0.0 ? wann : std::min(a.getoetetMs, wann);   // rc605 (Ende)
            if (a.brushModel > 0) {
                if (!schonTot) {
                    ActorStep weg;
                    weg.kind = ActorStep::Kind::Gone;
                    weg.startMs = wann;
                    weg.endMs = wann;
                    a.steps.push_back(std::move(weg));
                }
                continue;
            }
            // ps.velocity, groundEntityNum und pm_time aus dem Plan, der jetzt
            // laeuft (vor dem Abschneiden unten).
            const LaufZustand lauf = laufZustandBei(a, wann);
            if (!schonTot) {
                // Wo sie stirbt, bleibt sie: ein laufender Weg endet hier.
                //
                // rc601 (bewegung): und zwar wirklich - das WalkTo wird beim Tod
                // abgeschnitten (vorher nur ein Sprung obendrauf, und die
                // Laufanimation lief bis zum alten Wegende weiter).
                // rc601 (bewegung, Wege): ein Weg kann aus mehreren Stuecken
                // bestehen - spaetere fallen weg, das laufende endet am Ort der
                // Bahn zu dieser Zeit.
                a.steps.erase(std::remove_if(a.steps.begin(), a.steps.end(),
                                             [wann](const ActorStep& w) {
                                                 return w.kind == ActorStep::Kind::WalkTo && w.startMs >= wann;
                                             }),
                              a.steps.end());
                for (ActorStep& w : a.steps) {
                    if (w.kind != ActorStep::Kind::WalkTo || !(w.startMs < wann && w.endMs > wann)) {
                        continue;
                    }
                    wegOrtBei(w, wann, w.to);
                    w.endMs = wann;
                    w.teilweg = true;
                    if (w.ankunftMs > wann) { w.ankunftMs = -1.0; }
                }
            }
            const ActorState st = a.at(wann);
            const TodLage lage = todesLage(a, st, lauf, wann, schonTot, map, hilfe);
            EngineZufall zufall(todesSaat(a.kartenEntity, wann));
            const TodErgebnis tod = todesAnimation(lage, zufall);
            if (!schonTot) {
                // player_die: self->enemy = attacker; kill aus ICARUS hat keinen.
                a.feindBeimTod = std::fabs(wann - a.aufprallTodMs) < 0.5 ||
                                 (hilfe != nullptr && hilfe->hurtAusloeser && hilfe->hurtAusloeser(a.name, wann) >= 0);
                ActorStep halt;
                halt.kind = ActorStep::Kind::Teleport;
                halt.startMs = wann;
                halt.endMs = wann;
                for (int k = 0; k < 3; ++k) {
                    halt.to[k] = st.pos[k];
                }
                a.steps.push_back(halt);
                // holdingSaber: SaberDeactivate (g_combat.cpp:4093-4099 OJ,
                // :5150-5157 MD, JK2 :3619-3632).
                if (st.waffe == "WP_SABER") {
                    ActorStep aus;
                    aus.kind = ActorStep::Kind::Saber;
                    aus.startMs = wann;
                    aus.endMs = wann;
                    aus.value = 0.0F;
                    a.steps.push_back(aus);
                }
            }
            // Pruefung 3: Klaenge, DeathFX, Waffe und Schwert - nach dem
            // Ausschalten der Klinge (dieselbe Zeit, die Reihenfolge zaehlt)
            todesFolgenAnlegen(out, a, st, lage, tod, wann, hilfe);
            if (tod.verschwindet) {
                // Mark1 als Leiche: EF_NODRAW, G_FreeEntity im naechsten Bild
                ActorStep weg;
                weg.kind = ActorStep::Kind::Gone;
                weg.startMs = wann;
                weg.endMs = wann;
                a.steps.push_back(std::move(weg));
                continue;
            }
            if (tod.anim.empty()) {
                continue;
            }
            ActorStep anim;
            anim.kind = ActorStep::Kind::Anim;
            anim.startMs = wann;
            anim.endMs = wann;
            anim.text = tod.anim;
            anim.part = AnimPart::Both;
            if (hilfe != nullptr && hilfe->animDauer) {
                const double d = hilfe->animDauer(a.name, anim.text);
                if (d > 0.0) { anim.endMs = wann + d; }
            }
            a.steps.push_back(anim);
            ActorStep liegen;
            liegen.kind = ActorStep::Kind::Hold;
            liegen.startMs = wann;
            liegen.endMs = wann;
            liegen.value = -1.0F;   // einfrieren: HOLD am letzten Bild
            liegen.part = AnimPart::Both;
            a.steps.push_back(liegen);
            // rc608 Teil 5: der Totenlauf. ps.velocity bleibt beim Tod (der Wurf ueber die Kante setzt
            // sie neu, G_CheckLedgeDive: ps.friction 0); PM_CrashLand einer Leiche: fallsplat ab
            // delta 75, sonst bodyfall_human; BOTH_FALLDEATH1 wird BOTH_FALLDEATH1LAND.
            // pitch_roll_for_slope aus dem Ort der Leiche, trace von currentOrigin bis mins[2] + 4 - 300.
            const auto leicheNeigen = [&](const NavVec& ende) {
                if (hilfe == nullptr || !hilfe->nav || !hilfe->nav->spur) { return; }
                const NavVec unten{ende[0], ende[1], ende[2] - 24.0F + 4.0F - 300.0F};
                const NavSpur sp = hilfe->nav->spur(ende, NavVec{}, NavVec{}, unten, kNavKeineEntity, kNavSolid);
                if (sp.fraction < 1.0F) { leichenNeigung(sp.normal, st.angles[1], a.leicheNick, a.leicheRoll); }
            };
            const bool leicheLiegtSchon = lauf.amBoden && tod.tempo[0] == 0.0F && tod.tempo[1] == 0.0F && tod.tempo[2] == 0.0F;
            // Stand sie schon auf dem Boden, gibt es keinen Totenlauf, CorpsePhysics neigt sie trotzdem.
            if (!schonTot && hilfe != nullptr && hilfe->nav && a.halbBreite > 0.0F && leicheLiegtSchon && a.leicheAbMs < 0.0) {
                a.leicheAbMs = wann;
                leicheNeigen(NavVec{st.pos[0], st.pos[1], st.pos[2]});
            }
            if (!schonTot && hilfe != nullptr && hilfe->nav && a.halbBreite > 0.0F && !leicheLiegtSchon) {
                LaufZustand start = lauf;
                for (int k = 0; k < 3; ++k) { start.ort[static_cast<std::size_t>(k)] = st.pos[k]; }
                start.tempoVek = tod.tempo;
                start.pmZeit = tod.pmZeit;
                start.rueckstoss = tod.rueckstoss && tod.pmZeit > 0;
                start.reibung = leichenReibung(tod.reibung, tod.kante);   // ps.friction
                LaufWerte w;
                w.halbBreite = a.halbBreite;
                w.hoeheOben = a.hoeheOben;
                w.hockHoehe = a.hockHoehe;
                w.stufe = a.stufe;
                w.schwerkraft = out.schwerkraft;
                w.weltSchwerkraft = out.schwerkraft;
                for (const auto& [gms, g] : a.eigeneSchwerkraft) {
                    if (gms <= wann) { w.schwerkraft = g; }
                }
                auto plan = std::make_shared<const LaufPlan>(planeTotenlauf(*hilfe->nav, start, w, wann, wann + 60000.0));
                if (!plan->takte.empty()) {
                    schubSchrittDazu(a, plan, 1.0e300);
                    a.steps.back().nurOrt = true;
                    // CorpsePhysics -> pitch_roll_for_slope, sobald sie auf dem Boden liegt.
                    for (std::size_t k = 0; k < plan->takte.size(); ++k) {
                        if (plan->zustaende[k].amBoden) {
                            a.leicheAbMs = plan->takte[k].t;
                            break;
                        }
                    }
                    if (a.leicheAbMs >= 0.0) { leicheNeigen(plan->zustaende.back().ort); }
                    EngineZufall landeZufall(todesSaat(a.kartenEntity, wann) + 1U);
                    for (const LaufTakt& k : plan->takte) {
                        if (k.landung < 0.0F) { continue; }
                        TodesFolge f;
                        f.ms = k.t;
                        f.figur = a.name;
                        TodKlang klang;
                        klang.kanal = TodKlang::Kanal::Body;
                        klang.datei = k.landung >= 75.0F ? std::string("sound/player/fallsplat.wav")
                                                         : "sound/player/bodyfall_human" + std::to_string(landeZufall.irand(1, 3)) + ".wav";
                        f.klaenge.push_back(std::move(klang));
                        f.rohZ = st.pos[2];
                        out.todesFolgen.push_back(std::move(f));
                        if (tod.anim == "BOTH_FALLDEATH1" || tod.anim == "BOTH_FALLDEATH1INAIR") {
                            ActorStep landen;
                            landen.kind = ActorStep::Kind::Anim;
                            landen.startMs = k.t;
                            landen.endMs = k.t;
                            landen.text = "BOTH_FALLDEATH1LAND";
                            landen.part = AnimPart::Both;
                            if (hilfe->animDauer) {
                                const double d = hilfe->animDauer(a.name, landen.text);
                                if (d > 0.0) { landen.endMs = k.t + d; }
                            }
                            a.steps.push_back(std::move(landen));
                            ActorStep halten = liegen;
                            halten.startMs = k.t;
                            halten.endMs = k.t;
                            a.steps.push_back(std::move(halten));
                        }
                        break;
                    }
                }
            }
        }
    }

    // Die Schritte je Figur in Reihenfolge bringen: at() bricht sonst zu
    // frueh ab. Sie entstehen zwar schon geordnet, aber ein affect kann
    // dieselbe Figur mehrfach ansprechen.
    for (Actor& a : out.actors) {
        std::stable_sort(a.steps.begin(), a.steps.end(),
                         [](const ActorStep& x, const ActorStep& y) {
                             return x.startMs < y.startMs;
                         });
        for (const ActorStep& step : a.steps) {
            out.durationMs = std::max(out.durationMs, step.endMs);
        }
    }
    std::stable_sort(out.roffEreignisse.begin(), out.roffEreignisse.end(),
                     [](const RoffEreignis& x, const RoffEreignis& y) { return x.ms < y.ms; });
    std::stable_sort(out.todesFolgen.begin(), out.todesFolgen.end(),
                     [](const TodesFolge& x, const TodesFolge& y) { return x.ms < y.ms; });
    hangBeineRechnen(out, hilfe);   // Pruefung 3: die Beine am Hang
    return out;
}

Scene buildScene(const Script& s, const MapData& map, const SzenenHilfe* hilfe) {
    // Die Signale kommen jetzt aus bhed/clock.h und werden EINMAL
    // eingesammelt - dieselbe Antwort, die auch die Kamerabahn und die
    // Zeitleiste bekommen. Vorher lief dafuer hier ein eigener zweiter
    // Aufbau, den die anderen beiden nicht kannten.
    std::map<std::string, double> signals = collectSignals(s);
    Scene sc = buildOnce(s, map, signals, hilfe);
    // Die Laengen der Animationen, die jede Figur benutzt - fuer die Timer
    // in Actor::at (siehe animDauerMs).
    if (hilfe != nullptr && hilfe->animDauer) {
        for (Actor& a : sc.actors) {
            // Dazu die Kampfhaltungen (saberGrundhaltung prueft, ob es sie gibt).
            // Zeitleiste 5: dazu die Grundhaltungen von PM_Footsteps (pmFootstepsBeine).
            std::vector<std::string> namen = {"BOTH_STAND1", "BOTH_STAND2", "BOTH_STAND3", "BOTH_STAND4",
                                              "BOTH_STANDYODA_STICK", "BOTH_MD_CIN_1", "BOTH_WALK1", "BOTH_RUN1",
                                              "BOTH_CROUCH1", "BOTH_WALKBACK1", "BOTH_WALKBACK2",
                                              "BOTH_RUNBACK1", "BOTH_RUNBACK2"};
            // rc605 (Rest): die Sprungkette (Fall, Landung - auch ausserhalb eines Wegs).
            for (int c = kSaJump1; c < kSaAnzahl; ++c) {
                if (const char* n = sprungAnimName(c)) { namen.emplace_back(n); }
            }
            for (int stil = 1; stil <= 7; ++stil) {
                namen.emplace_back(saberHaltungFuerStil(stil, regelwerkMovieDuels()));
            }
            // Zeitleiste 6: was PM_SetSaberMove(LS_READY) sonst setzt (SABER_ARC, zwei
            // Schwerter, Stab) und readyAnim der .sab.
            for (const char* n : {"BOTH_SABERFAST_STANCE", "BOTH_SABERDUAL_STANCE", "BOTH_SABERSTAFF_STANCE"}) { namen.emplace_back(n); }
            for (const SaberArt& art : a.saberArten) {
                if (!art.bereitAnim.empty()) { namen.push_back(art.bereitAnim); }
            }
            for (const ActorStep& st : a.steps) {
                // Waffen- und Schwertschritte tragen Waffen-, Schwert- und
                // Modellnamen, keine Animationen.
                const bool ausruestung =
                    st.kind == ActorStep::Kind::Waffe || st.kind == ActorStep::Kind::SaberWahl ||
                    st.kind == ActorStep::Kind::SaberFarbe ||
                    st.kind == ActorStep::Kind::HandModell;
                if (!st.text.empty() && !ausruestung) { namen.push_back(st.text); }
            }
            for (const std::string& n : namen) {
                const double d = hilfe->animDauer(a.name, n);
                if (d >= 0.0) { a.animDauerMs[n] = d; }
                if (hilfe->bildDauer) {
                    const double b = hilfe->bildDauer(a.name, n);
                    if (b > 0.0) { a.bildDauerMs[n] = b; }
                }
            }
        }
    }
    // KAMPF (19.11.2026): Figuren, die im Kinomodus mit dem Lichtschwert feuern, bekommen ihren Kampfplan -
    // nach allen Schritten (er liest Wege und Animationen), vor den Blickspuren (die den Ort lesen, nicht den Zug).
    kampfPlaeneRechnen(sc, hilfe);
    // --- Blickziel ist eine andere Figur (rc597) -------------------------
    //
    // Vader in md_dd/cin1_jedi schaut auf obi2, waehrend der um ihn
    // herumgeht, und laeuft dabei rueckwaerts ("vader_walkback"). Die Engine
    // nimmt den AKTUELLEN Ort des Ziels (NPC_BSCinematic); hier stand bisher
    // sein Spawner. Die Bahn des Ziels wird einmal abgetastet - sein Ort
    // haengt nicht von seinem eigenen Blick ab, die Reihenfolge ist also egal.
    {
        double ende = sc.durationMs;
        for (const Actor& a : sc.actors) {
            for (const ActorStep& st : a.steps) { ende = std::max(ende, st.endMs); }
        }
        ende = std::min(ende + 1000.0, 600000.0);
        for (Actor& a : sc.actors) {
            for (ActorStep& st : a.steps) {
                if (st.kind != ActorStep::Kind::Watch || st.value < 0.5F || st.text.empty()) { continue; }
                const Actor* ziel = nullptr;
                for (const Actor& b : sc.actors) {
                    if (&b != &a && b.haveStart && sameName(b.name, st.text)) { ziel = &b; }   // G_Find
                }
                if (ziel == nullptr) { continue; }
                bool bewegt = false;
                for (const ActorStep& zs : ziel->steps) {
                    bewegt = bewegt || zs.kind == ActorStep::Kind::WalkTo || zs.kind == ActorStep::Kind::Glide ||
                             zs.kind == ActorStep::Kind::Teleport;
                }
                if (!bewegt) { continue; }
                for (double t = st.startMs; t <= ende; t += st.spurSchrittMs) {
                    const ActorState zs = ziel->at(t);
                    st.spur.push_back({zs.pos[0], zs.pos[1], zs.pos[2]});
                }
            }
        }
    }
    // Pruefung 4a: die Schwerter aus der Hand der Toten, jetzt, da jede Figur
    // ihre Todesanimation hat
    if (hilfe != nullptr) {
        for (TodesAbwurf& ab : sc.abwuerfe) {
            if (ab.art == TodesAbwurf::Art::Schwert) { schwertBahnRechnen(sc, ab, *hilfe, &map); }
        }
    }
    return sc;
}



void muzzlePoint(const float origin[3], float yawDeg,
                 const std::string& weapon, float out[3]) {
    // Blickhoehe eines stehenden NPC: standheight (DEFAULT_MAXS_2 = 40,
    // NPC_stats.cpp:2031) plus STANDARD_VIEWHEIGHT_OFFSET (-4).
    constexpr float kViewHeight = 36.0F;

    const float r = yawDeg * 3.14159265358979F / 180.0F;
    const float vorn[3] = {std::cos(r), std::sin(r), 0.0F};
    // In der Engine ist rechts = (sin, -cos, 0): AngleVectors legt right
    // auf die NEGATIVE Seite der Gierdrehung.
    const float rechts[3] = {std::sin(r), -std::cos(r), 0.0F};

    for (int k = 0; k < 3; ++k) {
        out[k] = origin[k];
    }

    float hoch = 0.0F;
    float nachVorn = 0.0F;
    float nachRechts = 0.0F;
    if (weapon == "WP_BRYAR_PISTOL" || weapon == "WP_BLASTER_PISTOL") {
        hoch = kViewHeight - 16.0F;
        nachVorn = 28.0F;
        nachRechts = 6.0F;
    } else if (weapon == "WP_ROCKET_LAUNCHER" || weapon == "WP_CONCUSSION" ||
               weapon == "WP_THERMAL") {
        hoch = kViewHeight - 2.0F;
    } else if (weapon == "WP_BLASTER") {
        hoch = kViewHeight - 1.0F;
        nachVorn = 2.0F;      // der NPC-Wert, nicht die 12 des Spielers
        nachRechts = 1.0F;
    } else {
        // Die uebrigen Zweige von CalcMuzzlePoint habe ich nicht
        // nachgelesen. Die Blickhoehe allein ist naeher an der Wahrheit als
        // der Ursprung am Boden - und es ist ehrlicher, das hier zu
        // schreiben, als eine Zahl zu erfinden.
        hoch = kViewHeight;
    }

    out[2] += hoch;
    for (int k = 0; k < 3; ++k) {
        out[k] += vorn[k] * nachVorn + rechts[k] * nachRechts;
    }
}

std::vector<RoffEffektStart> roffEffektStarts(const Scene& s) {
    std::vector<RoffEffektStart> aus;
    for (const RoffEreignis& e : s.roffEreignisse) {
        if (e.befehl.art != RoffNotizBefehl::Art::Effekt || e.befehl.datei.empty()) {
            continue;
        }
        RoffEffektStart r;
        r.name = e.befehl.datei;
        std::replace(r.name.begin(), r.name.end(), '\\', '/');
        if (r.name.size() > 4) {
            std::string ende = r.name.substr(r.name.size() - 4);
            for (char& c : ende) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            if (ende == ".efx") { r.name.resize(r.name.size() - 4); }
        }
        r.pfad = "effects/" + r.name + ".efx";
        r.ms = e.ms;
        // AngleVectors: vorn aus Nicken und Gieren.
        const double nick = e.winkel[0] * std::numbers::pi / 180.0;
        const double gier = e.winkel[1] * std::numbers::pi / 180.0;
        r.richtung[0] = static_cast<float>(std::cos(nick) * std::cos(gier));
        r.richtung[1] = static_cast<float>(std::cos(nick) * std::sin(gier));
        r.richtung[2] = static_cast<float>(-std::sin(nick));
        for (int k = 0; k < 3; ++k) { r.ort[k] = e.ort[k]; }
        aus.push_back(std::move(r));
    }
    return aus;
}

// =====================================================================
// Paket bewegung (rc601): Laufziel, Fahrt, Tempo fuer den Ablauf
// =====================================================================
NavZiel navZielAufloesen(const MapData& map, const std::string& name) {
    NavZiel z;
    if (name.empty()) {
        return z;   // weder TAG noch G_Find (leerer Name) - das alte Ziel bleibt
    }
    // 1. TAG_GetOrigin2( NULL, name ): ref_tag und waypoint_navgoal, ohne
    //    Gross/klein (TAG_Find, g_ref.cpp:161 Q_strlwr), der ERSTE gewinnt
    //    (TAG_Add verwirft einen doppelten Namen, g_ref.cpp:205). Ein ref_tag
    //    mit "ownername" gehoert einem anderen Besitzer - TAG_Find( NULL )
    //    sucht nur beim allgemeinen.
    for (const MapEntity& e : map.entities) {
        const bool navgoal = e.classname.rfind("waypoint_navgoal", 0) == 0;
        const bool reftag = e.classname == "ref_tag";
        if ((!navgoal && !reftag) || e.origin.empty() || e.targetname.empty() || !sameName(e.targetname, name)) {
            continue;
        }
        if (reftag) {
            const std::string* besitzer = e.find("ownername");
            if (besitzer != nullptr && !besitzer->empty()) {
                continue;
            }
        }
        readVec(e.origin, z.ort);
        // mission1: ein ref_tag hat den TAG-Radius 16 (SP_reference_tag ->
        // ref_link -> TAG_Add(..., 16, 0), g_ref.cpp:400; Q3_SetNavGoal nimmt
        // TAG_GetRadius) - nicht die 12 eines waypoint_navgoal ohne Radius.
        if (reftag) { z.radius = 16.0; }
        if (navgoal) {
            // SP_waypoint_navgoal (g_nav.cpp:260-277): origin[2] += 0.125,
            // und "int radius = ent->radius ? ent->radius : 12" - der
            // Schluessel ist ein F_FLOAT (g_spawn.cpp:368), abgeschnitten.
            z.ort[2] += 0.125F;
            float r = 0.0F;
            if (const std::string* rs = e.find("radius")) {
                r = std::strtof(rs->c_str(), nullptr);
            }
            z.radius = (r != 0.0F) ? static_cast<double>(static_cast<int>(r)) : 12.0;
            if (navJk2Regeln()) {
                // rc604 fix604 (JK2 Stufe 3): SP_waypoint_navgoal setzt mit "radius"
                // NAVGOAL_USE_RADIUS (Abstand statt Kasten); _8/_4/_2/_1 haben
                // ihren festen Radius (codeJK2/game/g_nav.cpp:1356-1515).
                const std::string k = e.classname;
                z.mitRadius = r != 0.0F && (k == "waypoint_navgoal" || k == "WAYPOINT_NAVGOAL");
                if (k.size() > 17 && (k.rfind("waypoint_navgoal_", 0) == 0 || k.rfind("WAYPOINT_NAVGOAL_", 0) == 0)) {
                    const std::string groesse = k.substr(17);
                    if (groesse == "8" || groesse == "4" || groesse == "2" || groesse == "1") {
                        z.radius = std::atof(groesse.c_str());
                        z.mitRadius = false;
                    }
                }
            }
        } else {
            z.radius = 16.0;   // SP_reference_tag: TAG_Add( ..., 16, 0 ) (g_ref.cpp:396)
        }
        z.gefunden = true;
        z.marke = true;
        return z;
    }
    // 2. G_Find( NULL, FOFS(targetname), name ): goalEntity ist dann diese
    //    Entity, die Aufgabe ist SOFORT fertig (Q3_SetNavGoal gibt qfalse),
    //    und der Radius ist sqrt(ent->maxs[0]*2) + sqrt(targ->maxs[0]*2)
    //    (Q3_Interface.cpp:2155). maxs[0] eines NPC ist 16 (playerMaxs,
    //    g_client.cpp:94), eine Punkt-Entity hat 0.
    bool figurZiel = false;
    if (findeImSpiel(map, name, z.ort, &figurZiel)) {
        z.gefunden = true;
        z.marke = false;
        z.radius = std::sqrt(16.0 + 16.0) + (figurZiel ? std::sqrt(16.0 + 16.0) : 0.0);
    }
    return z;
}

// rc605 (fix605): $tag( "name", ORIGIN|ANGLES )$ als Wert eines set.
// CTaskManager::Get (TaskManager.cpp:637-652 OpenJK) ruft
// CQuake3GameInterface::GetTag (Q3_Interface.cpp:8728-8747 MD / 8202 OpenJK):
// TAG_GetOrigin/TAG_GetAngles( ent->ownername, name ) - ohne Besitzer die
// allgemeinen TAGs, ohne Gross/klein (TAG_Find, g_ref.cpp Q_strlwr) - und
// schreibt "%f %f %f". Findet es keinen TAG, gibt Get false: der set scheitert
// (ICARUS_VALIDATE -> TASK_FAILED), Q3_Set wird nicht gerufen.
// TAGs: ref_tag (SP_reference_tag -> ref_link: TAG_Add( targetname, ownername,
// s.origin, s.angles, 16, 0 ); mit target zeigt s.angles per vectoangles zum
// Ziel) und waypoint_navgoal (SP_waypoint_navgoal: origin[2] += 0.125, TAG_Add
// mit s.angles). s.angles aus "angles" (F_VECTOR) bzw. "angle" (F_ANGLEHACK:
// 0 angle 0) in der Reihenfolge der Schluessel (G_ParseField).
// Bis rc604 las die Szene den Ausdruck als Zahlen: 0 0 0 - npc_rancor1 in
// t2_rancor (rancorPos1) fiel zwei Minuten vom Kartenursprung in die Tiefe.
bool tagVektor(const MapData& map, const std::string& ausdruck, float out[3]) {
    std::string k;
    for (const char c : ausdruck) {
        if (c != '$' && c != ' ' && c != '\t') { k.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c)))); }
    }
    if (k.rfind("tag(", 0) != 0) { return false; }
    const std::size_t a = ausdruck.find('"');
    const std::size_t b = (a == std::string::npos) ? a : ausdruck.find('"', a + 1);
    if (b == std::string::npos) { return false; }
    const std::string name = ausdruck.substr(a + 1, b - a - 1);
    const NavZiel z = navZielAufloesen(map, name);
    if (!z.gefunden || !z.marke) { return false; }
    std::string rest;
    for (std::size_t i = b + 1; i < ausdruck.size(); ++i) {
        rest.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ausdruck[i]))));
    }
    if (rest.find("angles") == std::string::npos) {
        for (int i = 0; i < 3; ++i) { out[i] = z.ort[i]; }
        return true;
    }
    // TAG_GetAngles: dieselbe Entity wie navZielAufloesen (der ERSTE TAG).
    for (const MapEntity& e : map.entities) {
        const bool navgoal = e.classname.rfind("waypoint_navgoal", 0) == 0;
        const bool reftag = e.classname == "ref_tag";
        if ((!navgoal && !reftag) || e.origin.empty() || e.targetname.empty() || !sameName(e.targetname, name)) { continue; }
        if (reftag) {
            const std::string* besitzer = e.find("ownername");
            if (besitzer != nullptr && !besitzer->empty()) { continue; }
        }
        float w[3] = {0.0F, 0.0F, 0.0F};
        for (const auto& [schl, wert] : e.keys) {
            if (sameName(schl, "angles")) {
                readVec(wert, w);
            } else if (sameName(schl, "angle")) {
                w[0] = 0.0F;
                w[1] = static_cast<float>(std::atof(wert.c_str()));
                w[2] = 0.0F;
            }
        }
        const std::string* ziel = reftag ? e.find("target") : nullptr;
        if (ziel != nullptr && !ziel->empty()) {
            // ref_link: G_Find( targetname ) - vectoangles( Ziel - Ursprung ) (q_math.cpp).
            for (const MapEntity& t : map.entities) {
                if (t.origin.empty() || t.targetname != *ziel || imSpielFreigegeben(t)) { continue; }
                float o[3];
                float p[3];
                readVec(e.origin, o);
                readVec(t.origin, p);
                const float d[3] = {p[0] - o[0], p[1] - o[1], p[2] - o[2]};
                float gier = 0.0F;
                float nick = 0.0F;
                if (d[1] == 0.0F && d[0] == 0.0F) {
                    nick = d[2] > 0.0F ? 90.0F : 270.0F;
                } else {
                    if (d[0] != 0.0F) {
                        gier = static_cast<float>(std::atan2(d[1], d[0]) * 180.0 / 3.14159265358979323846);
                    } else {
                        gier = d[1] > 0.0F ? 90.0F : 270.0F;
                    }
                    if (gier < 0.0F) { gier += 360.0F; }
                    const float vor = std::sqrt(d[0] * d[0] + d[1] * d[1]);
                    nick = static_cast<float>(std::atan2(d[2], vor) * 180.0 / 3.14159265358979323846);
                    if (nick < 0.0F) { nick += 360.0F; }
                }
                w[0] = -nick;
                w[1] = gier;
                w[2] = 0.0F;
                break;
            }
        }
        for (int i = 0; i < 3; ++i) { out[i] = w[i]; }
        return true;
    }
    return false;
}

bool engineFindet(const MapData& map, const std::string& name, float out[3], bool* istFigur) {
    return findeImSpiel(map, name, out, istFigur);
}

bool engineNamenGleich(const std::string& a, const std::string& b) { return sameName(a, b); }

float winkel180(float a) noexcept {
    // AngleNormalize180 (q_math.c): (-180, 180].
    a = std::fmod(a, 360.0F);
    if (a <= -180.0F) {
        a += 360.0F;
    } else if (a > 180.0F) {
        a -= 360.0F;
    }
    return a;
}

// rc601 (bewegung, teil 3): ein Denkbild NPC_UpdateAngles mit der
// Quantisierung der Engine (siehe bhed/scene.h).
float npcGierSchritt(float yaw, float ziel, float rate) noexcept {
    float fehler = winkel180(yaw - ziel);   // AngleDelta(viewangles[YAW], targetYaw)
    if (std::fabs(fehler) > kMinAngleError && fehler != 0.0F) {
        const float decay = rate * (static_cast<float>(kNpcDenktaktMs) / 1000.0F);
        if (fehler < 0.0F) {
            fehler += decay;
            if (fehler > 0.0F) { fehler = 0.0F; }
        } else {
            fehler -= decay;
            if (fehler < 0.0F) { fehler = 0.0F; }
        }
    }
    return navGierQuant(ziel + fehler);
}

float GierLauf::bei(double t) const noexcept {
    // NPC_UpdateAngles (NPC_utils.cpp:340-367, MD): error =
    // AngleDelta( viewangles[YAW], targetYaw ); ist |error| groesser als
    // MIN_ANGLE_ERROR, geht er um decay = rate * 50/1000 je Denkbild gegen 0,
    // ohne Ueberschiessen; viewangles[YAW] = targetYaw + error.
    //
    // rc601 (bewegung, teil 3): Denkbild fuer Denkbild mit ANGLE2SHORT/
    // SHORT2ANGLE (npcGierSchritt) - bis teil 3 geschlossen (rate * dt) und
    // ohne die Quantisierung; zwischen zwei Denkbildern linear (wie cgame).
    if (!(t > t0) || !(rate > 0.0F)) {
        return yaw0;
    }
    float y = yaw0;
    double tf = t0;
    for (int n = 0; n < 8000 && tf + kNpcDenktaktMs <= t + 1e-6; ++n) {
        tf += kNpcDenktaktMs;
        // rc604 fix604b (A1): OpenJK dreht nur in Denkbildern mit Verhalten
        // (code/game/NPC.cpp:2515-2520, siehe bhed/scene.h).
        if (!drehBild(tf)) { continue; }
        const float yn = npcGierSchritt(y, ziel, rate);
        if (yn == y) {
            return y;   // steht still: so bleibt es
        }
        y = yn;
    }
    if (t > tf + 1e-6) {
        if (!drehBild(tf + kNpcDenktaktMs)) { return y; }
        const float yn = npcGierSchritt(y, ziel, rate);
        const auto f = static_cast<float>((t - tf) / kNpcDenktaktMs);
        return y + winkel180(yn - y) * f;
    }
    return y;
}

double drehHalteMs(float yaw, float ziel, float rate) noexcept {
    // rc601 (bewegung, teil 3): wie unten, aber Denkbild fuer Denkbild mit der
    // Quantisierung - "exact" im ersten Denkbild, in dem |AngleDelta| vor dem
    // Drehen hoechstens MIN_ANGLE_ERROR ist.
    if (!(rate > 0.0F)) {
        return std::fabs(winkel180(yaw - ziel)) <= kMinAngleError ? kNpcDenktaktMs : -1.0;
    }
    float y = yaw;
    for (int n = 1; n < 4000; ++n) {
        if (std::fabs(winkel180(y - ziel)) <= kMinAngleError) {
            return kNpcDenktaktMs * n;
        }
        y = npcGierSchritt(y, ziel, rate);
    }
    return -1.0;
}

double drehHalteMs(float fehler, float rate) noexcept {
    // TID_ANGLE_FACE: NPC_UpdateAngles meldet "exact" erst im Denkbild, in
    // dem der Fehler schon vorher null war (NPC_utils.cpp:388-391) - also
    // ein Bild nach dem letzten Schritt: 50 * (ceil(fehler/decay) + 1).
    const float f = std::fabs(fehler);
    if (f <= kMinAngleError) {
        return kNpcDenktaktMs;
    }
    if (!(rate > 0.0F)) {
        return -1.0;   // decay 0: nie fertig
    }
    const double decay = static_cast<double>(rate) * kNpcDenktaktMs / 1000.0;
    const double schritte = std::ceil(static_cast<double>(f) / decay - 1e-4);
    return kNpcDenktaktMs * (schritte + 1.0);
}

// rc604 fix604b (A1): siehe bhed/scene.h (DrehTakt, GierLauf::taktMs).
// Verhalten laeuft, wenn nextBStateThink <= level.time: ab dem ersten
// NPC_Think alle taktMs (NPC.cpp:2471-2488) - das Denkbild tf liegt auf dem
// 50-ms-Raster; gerundet, damit Zeiten mit Bruchteilen dasselbe Bild treffen.
bool DrehTakt::dreht(double tf) const noexcept {
    if (ms <= static_cast<int>(kNpcDenktaktMs)) { return true; }
    const long long bilder = ms / static_cast<int>(kNpcDenktaktMs);
    const long long k = std::llround((tf - nullMs) / kNpcDenktaktMs);
    return ((k % bilder) + bilder) % bilder == 0;
}
bool GierLauf::drehBild(double tf) const noexcept { return DrehTakt{taktMs, denkNullMs, t0}.dreht(tf); }
double drehHalteMs(float yaw, float ziel, float rate, const DrehTakt& takt) noexcept {
    if (takt.ms <= static_cast<int>(kNpcDenktaktMs)) { return drehHalteMs(yaw, ziel, rate); }
    // "exact" in jedem Denkbild, in dem |AngleDelta| vor dem Drehen hoechstens
    // MIN_ANGLE_ERROR ist (auch ohne Verhalten, NPC.cpp:2518); gedreht wird
    // nur mit Verhalten.
    float y = yaw;
    for (int n = 1; n < 8000; ++n) {
        if (std::fabs(winkel180(y - ziel)) <= kMinAngleError) { return kNpcDenktaktMs * n; }
        if (!(rate > 0.0F)) { return -1.0; }
        if (takt.dreht(takt.abMs + kNpcDenktaktMs * n)) { y = npcGierSchritt(y, ziel, rate); }
    }
    return -1.0;
}
double drehHalteMs(float fehler, float rate, const DrehTakt& takt) noexcept {
    if (takt.ms <= static_cast<int>(kNpcDenktaktMs)) { return drehHalteMs(fehler, rate); }
    double f = std::fabs(fehler);
    if (f <= kMinAngleError) { return kNpcDenktaktMs; }
    if (!(rate > 0.0F)) { return -1.0; }
    const double decay = static_cast<double>(rate) * kNpcDenktaktMs / 1000.0;
    for (int n = 1; n < 8000; ++n) {
        if (f <= kMinAngleError) { return kNpcDenktaktMs * n; }
        if (takt.dreht(takt.abMs + kNpcDenktaktMs * n)) { f = std::max(0.0, f - decay); }
    }
    return -1.0;
}

// --- Paket bewegung (rc601, Durchsicht 2): die Schwierigkeit ---------------
// Warum und woher: bhed/scene.h, npcWerteBeimSpawnen.
void npcWerteBeimSpawnen(const NpcDef& def, const std::string& npcTyp, int schwierigkeit, float& yawSpeed,
                         float& gehTempo, float& laufTempo) {
    const auto klasse = [&def](std::initializer_list<const char*> namen) {
        for (const char* n : namen) {
            if (sameName(def.klasse, n)) { return true; }
        }
        return false;
    };
    // NPC_Begin (NPC_spawn.cpp:1810-1877 MD): eine else-if-Kette.
    // rc601 (bewegung, teil 3): OpenJK (NPC_spawn.cpp:1087-1130) kennt nur
    // Stormtrooper/Swamptrooper/Impworker/rodian2 und Reborn/Shadowtrooper -
    // Guard, Clonetrooper, SBD, Battledroid, BoC und Galen sind Movie Duels.
    const bool md = navMovieDuelsRegeln();
    if (sameName(npcTyp, "rodian")) {
        // nur stats.aim
    } else if ((md ? klasse({"CLASS_STORMTROOPER", "CLASS_GUARD", "CLASS_CLONETROOPER", "CLASS_SBD", "CLASS_BATTLEDROID",
                             "CLASS_SWAMPTROOPER", "CLASS_IMPWORKER"})
                   : klasse({"CLASS_STORMTROOPER", "CLASS_SWAMPTROOPER", "CLASS_IMPWORKER"})) ||
               sameName(npcTyp, "rodian2")) {
        switch (schwierigkeit) {
        case 0: yawSpeed *= 0.75F; break;
        case 2: yawSpeed *= 1.5F; break;
        default: break;
        }
    } else if (md ? klasse({"CLASS_REBORN", "CLASS_BOC", "CLASS_SHADOWTROOPER", "CLASS_GALEN"})
                  : klasse({"CLASS_REBORN", "CLASS_SHADOWTROOPER"})) {
        switch (schwierigkeit) {
        case 1: yawSpeed *= 1.25F; break;
        case 2: yawSpeed *= 1.5F; break;
        default: break;
        }
    }
    // NPC_SetMiscDefaultData (NPC_spawn.cpp:2018 MD, nach der Kette oben).
    if (klasse({"CLASS_SAND_CREATURE"}) && schwierigkeit > 1) {
        laufTempo = static_cast<float>(static_cast<int>(static_cast<float>(static_cast<int>(laufTempo)) * 1.5F));
    }
    if (klasse({"CLASS_TUSKEN"}) && schwierigkeit > 1) {
        // "on hard, tusken raiders are faster than you"
        laufTempo = 280.0F;
        gehTempo = 65.0F;
    }
}

// rc601 (bewegung, Durchsicht 2): siehe bhed/scene.h.
float npcDrehrate(const Actor& a, const std::string& waffe, float yawRate) {
    // NPC_UpdateAngles (NPC_utils.cpp:274-290 MD): "if (NPC->s.weapon ==
    // WP_EMPLACED_GUN) yawSpeed = 20; else if (CLASS_ROCKETTROOPER &&
    // !NPC->enemy) yawSpeed = 1; else yawSpeed = NPCInfo->stats.yawSpeed;"
    std::string w = waffe.empty() ? a.startWaffe : waffe;
    if (w == "drop") { w = "WP_NONE"; }
    if (sameName(w, "WP_EMPLACED_GUN")) { return turnRateFor(20.0F); }
    if (a.raketenTruppler) { return turnRateFor(1.0F); }
    return yawRate;
}

// rc604 fix604b (A1): siehe bhed/scene.h.
int npcDrehTaktMs(const std::string& waffe, const std::string& rang) {
    // rc604: auch Jedi Outcast - codeJK2/game/NPC.cpp:2111-2113 hat denselben
    // memcpy(&ucmd, &NPCInfo->last_ucmd) nach NPC_UpdateAngles im Zweig ohne
    // Verhalten, und denselben Verhaltenstakt (NPC.cpp:2084-2091). Bis rc604
    // drehte der Regler im Stand unter Jedi Outcast alle 50 ms.
    std::string w = waffe;
    if (w == "drop") { w = "WP_NONE"; }
    return npcVerhaltenTaktMs(navMovieDuelsRegeln(), w, regelwerkSpielstufe(), rang);
}
int npcDrehTaktMs(const Actor& a, const std::string& waffe) {
    return npcDrehTaktMs(waffe.empty() ? a.startWaffe : waffe, a.rang);
}

std::function<float(const std::string&, const std::string&, float)> ablaufDrehrate(const Scene& s) {
    auto figuren = std::make_shared<std::map<std::string, Actor>>();
    for (const Actor& a : s.actors) {
        Actor kopf;
        kopf.startWaffe = a.startWaffe;
        kopf.raketenTruppler = a.raketenTruppler;
        kopf.festeDrehrate = a.festeDrehrate;
        figuren->emplace(a.name, std::move(kopf));
    }
    return [figuren](const std::string& figur, const std::string& waffe, float yawRate) -> float {
        const auto it = figuren->find(figur);
        return it == figuren->end() ? yawRate : npcDrehrate(it->second, waffe, yawRate);
    };
}

std::function<float(const std::string&)> ablaufDrehrateYaw(const Scene& s) {
    auto raten = std::make_shared<std::map<std::string, float>>();
    for (const Actor& a : s.actors) { raten->emplace(a.name, a.startDrehrate); }
    return [raten](const std::string& figur) -> float {
        const auto it = raten->find(figur);
        return it == raten->end() ? -1.0F : it->second;
    };
}

// rc601 integ: siehe bhed/scene.h.
std::function<int(const std::string&, const std::string&)> ablaufVerhaltenTakt(const Scene& s, int spielstufe) {
    auto figuren = std::make_shared<std::map<std::string, std::pair<std::string, std::string>>>();
    for (const Actor& a : s.actors) { figuren->emplace(a.name, std::make_pair(a.startWaffe, a.rang)); }
    return [figuren, spielstufe](const std::string& figur, const std::string& waffe) -> int {
        const auto it = figuren->find(figur);
        std::string w = waffe;
        std::string rang;
        if (it != figuren->end()) {
            if (w.empty()) { w = it->second.first; }
            rang = it->second.second;
        }
        if (w == "drop") { w = "WP_NONE"; }
        return npcVerhaltenTaktMs(navMovieDuelsRegeln(), w, spielstufe, rang);
    };
}

// rc605 (fix605): siehe bhed/scene.h.
std::function<bool(const std::string&)> ablaufBleibtFest(const Scene& s) {
    auto feste = std::make_shared<std::set<std::string>>();
    for (const Actor& a : s.actors) {
        if (sameName(a.klasse, "CLASS_MARK1") || sameName(a.klasse, "CLASS_INTERROGATOR")) { feste->insert(a.name); }
    }
    return [feste](const std::string& f) { return feste->count(f) != 0U; };
}

// rc601 (bewegung, teil 3): siehe bhed/scene.h.
std::function<int(const std::string&)> ablaufVorlauf(const Scene& s) {
    auto arten = std::make_shared<std::map<std::string, int>>();
    for (const Actor& a : s.actors) {
        int art = 1;
        if (a.brushModel > 0 || a.ohneSchwerkraft) {
            art = -2;
        } else if (a.echterSpieler || a.haengtAnfangs || a.npcType.empty()) {
            art = -1;
        } else if ((a.spawnflags & 128) != 0) {
            art = 0;   // SFB_STARTINSOLID: kein G_CheckInSolid
        }
        (*arten)[a.name] = art;
    }
    return [arten](const std::string& f) {
        const auto it = arten->find(f);
        return it == arten->end() ? -1 : it->second;
    };
}

std::function<float(const std::string&, bool)> ablaufTempo(const Scene& s) {
    // Bis rc600 stand diese Rechnung in gui/app_view3d.cpp und gab dem
    // Ablauf gehTempo/laufTempo der fertigen Szene - also das LETZTE
    // SET_WALKSPEED/SET_RUNSPEED im Skript, oft 0 (md_ga_jedi: 25 von 34).
    // Der Ablauf fiel dann auf 90/300 zurueck, die Szene ging mit den
    // .npc-Werten (meist 55/200): Weg und dowait liefen auseinander.
    std::map<std::string, std::pair<float, float>> tempi;
    for (const Actor& a : s.actors) {
        tempi.emplace(a.name, std::make_pair(a.spawnGehTempo, a.spawnLaufTempo));
    }
    return [tempi](const std::string& figur, bool gehen) -> float {
        const auto it = tempi.find(figur);
        if (it == tempi.end()) {
            return -1.0F;
        }
        return gehen ? it->second.first : it->second.second;
    };
}

}  // namespace bhed
