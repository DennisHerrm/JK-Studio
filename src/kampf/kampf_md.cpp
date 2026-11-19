// kampf_md.cpp - Paket kampf: die Zugwahl des Lichtschwerts nach Movie Duels 9.
//
// Der Quelltext der Engine steht woertlich in kampf_md_scheibe.inc (geschnitten
// von tools/kampf_scheibe.py nach kampf_md_liste.txt). Diese Datei stellt die
// Umgebung (kampf_md_umgebung.inc), beantwortet, was die Scheibe von der Welt
// wissen will, und treibt sie je Denkbild an (KampfFigur::takt).
//
// Jede Antwort der Umgebung nennt die Stelle der Quelle, die sie begruendet. Wo
// eine Funktion fuer einen NPC in BS_CINEMATIC nicht erreichbar ist, meldet ihr
// Ersatz den Aufruf (`unerwartet`) - die Tests pruefen, dass das nie geschieht.
//
// Stand der Quelle: Movie Duels 9, 03e8c88d137e (17.11.2026). Zeilenangaben ohne
// Datei meinen code/game dieser Fassung. Lizenz und Urheberrecht: Kopf von
// kampf_md_scheibe.inc und THIRD-PARTY.md (GPL v2).
#include "kampf_intern.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(_MSC_VER)
// C4702 (unerreichbarer Code) meldet erst der Optimierer am Ende der Uebersetzung - deshalb fuer die ganze Datei aus.
#pragma warning(disable : 4702)
#pragma warning(push, 0)
#endif
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#endif
// Die Scheibe wird wie das ausgelieferte Spiel uebersetzt: FINAL_BUILD, kein _DEBUG
// (sonst kaemen die Protokollzeilen der Entwicklerfassung dazu).
#pragma push_macro("_DEBUG")
#pragma push_macro("FINAL_BUILD")
#undef _DEBUG
#undef FINAL_BUILD
#define FINAL_BUILD 1

namespace bhed::kampf_md {

using qboolean = bool;
constexpr bool qtrue = true;
constexpr bool qfalse = false;

#define KAMPF_SCHEIBE_TEIL_A
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_TEIL_A

#include "kampf_md_umgebung.inc"

// --- Der Lauf dieses Denkbilds --------------------------------------------------
namespace {
struct Lauf {
    KampfTaktAusgabe* aus = nullptr;
    std::uint64_t saat = 0;
    int zeit = 0;
    int wurf = 0;
    std::map<std::string, int>* timer = nullptr;   // TIMER_Set / TIMER_Done der Figur
};
thread_local Lauf t_lauf;
void unerwartet(const char* name) {
    if (t_lauf.aus != nullptr) { t_lauf.aus->unerwartet.emplace_back(name); }
}
}  // namespace

// Q_irand (q_math.c): der Wurf haengt an Saat, Denkbild und laufender Nummer.
static int Q_irand(int value1, int value2) {
    const int w = kampfWurf(t_lauf.saat, t_lauf.zeit, t_lauf.wurf, value1, value2);
    ++t_lauf.wurf;
    if (t_lauf.aus != nullptr) { ++t_lauf.aus->wuerfe; }
    return w;
}

// --- Die Zeiger der Engine -------------------------------------------------------
static thread_local pmove_t* pm = nullptr;
static thread_local gentity_t* NPC = nullptr;            // die Figur, die gerade denkt (NPC.cpp)
static thread_local gNPC_t* NPCInfo = nullptr;
static thread_local gclient_t* client = nullptr;
static thread_local usercmd_t ucmd;
static thread_local pml_t pml;
static thread_local level_locals_t level;
static thread_local cg_t cg;
static thread_local bool in_camera = true;
static thread_local qboolean player_locked = qfalse;
static thread_local qboolean MatrixMode = qfalse;       // Zeitlupe des Spielers (g_combat.cpp) - nicht in der Vorschau
// g_entities[]: die Scheibe greift ueber ps.clientNum auf die Figur selbst zu (PM_SetAnim reicht
// &g_entities[pm->ps->clientNum] an PM_SetAnimFinal). Nummer 1 ist die Figur dieses Denkbilds, jede andere ein leeres
// Entity (ohne client) - andere Figuren kennt Stufe 1 nicht.
namespace {
// Stufe 2: mehrere Figuren. Im takt steht nur die Figur selbst im Feld, im Kontakt (Figur::kontakt) beide und die
// Schwert-Entity des Getroffenen (Nummer kSchwertAb + Nummer der Figur, owner = die Figur).
constexpr int kFigurenMax = 512;
constexpr int kSchwertAb = 512;
constexpr int kEntities = 1024;   // MAX_GENTITIES
thread_local gentity_t* t_feld[kEntities] = {};
thread_local gentity_t t_leeresEntity;
thread_local bool t_spurErlaubt = false;   // im Kontakt: die Spur "push enemies away" antwortet frei, ohne Meldung
struct EntityFeld {
    gentity_t& operator[](int nummer) const {
        return (nummer >= 0 && nummer < kEntities && t_feld[nummer] != nullptr) ? *t_feld[nummer] : t_leeresEntity;
    }
};
}  // namespace
static const EntityFeld g_entities;
static thread_local int Next_Kill_Attack_Move_Check[kFigurenMax]; // bg_pmove.cpp:24426, je Figur gefuehrt (Zustand::killZeit)
static weaponData_t weaponData[WP_NUM_WEAPONS];

// --- cvars mit ihren Vorgaben (g_main.cpp, cg_main.cpp) ----------------------------
// Je Denkbild neu gesetzt, wo die Vorschau einen Wert hat (g_spskill, g_ActivateAnimationStyle).
namespace {
thread_local cvar_t t_sjeMode{"0", 0.0F, 0};            // g_SerenityJediEngineMode: im Kameramodus und in BS_CINEMATIC 0
                                                        // (G_SetSJEModeScope, g_active.cpp:12154; Vorgabe "0", g_main.cpp:929)
thread_local cvar_t t_animStil{"0", 0.0F, 0};           // g_ActivateAnimationStyle (g_main.cpp:1077, Vorgabe "0", CVAR_ROM)
thread_local cvar_t t_spskill{"2", 2.0F, 2};            // g_spskill (g_main.cpp:794)
cvar_t c_npcAnimStil{"1", 1.0F, 1};                     // g_npcanimationstyle (g_main.cpp:1087)
cvar_t c_null{"0", 0.0F, 0};
cvar_t c_eins{"1", 1.0F, 1};
cvar_t c_attackskill{"3", 3.0F, 3};                     // g_attackskill (g_main.cpp)
}  // namespace
#define g_SerenityJediEngineMode (&t_sjeMode)
// g_cinematicblocking "1" (g_main.cpp:833): NPCs in einer Zwischensequenz bzw. in BS_CINEMATIC blocken nicht von selbst
// (G_NPCCinematicNoBlock, g_active.cpp:12135). Der Wert kommt aus KampfRegeln::kinoOhneParade.
namespace {
thread_local cvar_t t_kinoBlock{"1", 1.0F, 1};
}  // namespace
#define g_cinematicblocking (&t_kinoBlock)
#define g_ActivateAnimationStyle (&t_animStil)
#define g_spskill (&t_spskill)
static cvar_t* const g_NPCAnimationStyle = &c_npcAnimStil;
static cvar_t* const g_saberNewControlScheme = &c_null;   // "0" (g_main.cpp:847)
static cvar_t* const g_saberPerfectParry = &c_eins;       // "1"
static cvar_t* const g_saberAutoAim = &c_eins;            // "1"
static cvar_t* const g_saberAIDFA = &c_eins;              // "1"
static cvar_t* const g_saberAIStabDown = &c_eins;         // "1"
static cvar_t* const g_npc_is_smart = &c_eins;            // "1"
static cvar_t* const g_attackskill = &c_attackskill;
static cvar_t* const g_noFootSlide = &c_eins;             // "1"
static cvar_t* const g_synchSplitAnims = &c_eins;         // "1"
static cvar_t* const g_timescale = &c_eins;               // "timescale" "1" (g_main.cpp:825)
static cvar_t* const g_saberAnimSpeed = &c_eins;          // "1" (g_main.cpp:844)
static cvar_t* const g_saberAIDefend = &c_eins;           // "1" (g_main.cpp:1045) - Jedi_ReCalcParryTime, wirkt nur im Modus 2
static cvar_t* const g_SaberAttackSpeedMD = &c_null;      // "0" (g_main.cpp:943)
static cvar_t* const g_HitTracking = &c_null;             // "0"
static cvar_t* const g_aiReload = &c_eins;                // "1" (g_main.cpp:967)
static cvar_t* const com_outcast = &c_null;               // Jedi-Outcast-Modus von Movie Duels: aus
static cvar_t* const g_noIgniteTwirl = &c_eins;           // "1" in der ausgelieferten DLL (bhed/pmanim.h)
static cvar_t* const g_RealisticBlockingMode = &c_null;   // "0"
static cvar_t* const g_AnimWarning = &c_null;             // nur Meldungen
static cvar_t* const d_attackinfo = &c_null;              // nur Meldungen
static const vmCvar_t cg_debugAnim{};                     // "0"
static const vmCvar_t cg_debugAnimTarget{};
static const vmCvar_t cg_debugSaber{};
static const vmCvar_t cg_saberinfo{};
static const vmCvar_t cg_trueguns{1.0F, 1};               // "1" (cg_main.cpp)

// --- gi: was die Scheibe vom Rest der Engine aufruft -------------------------------
namespace {
// Eine neue Knochenanimation aus PM_SetAnimFinal (gi.G2API_SetBoneAnimIndex).
struct KnochenStart {
    int knochen = 0;
    int anfang = 0;
    int ende = 0;
    int flags = 0;
    float tempo = 1.0F;
    float setzBild = 0.0F;
    int blend = 0;
    const CGhoul2Info* info = nullptr;   // wessen Skelett (Stufe 2: zwei Figuren in einem Aufruf)
};
thread_local std::vector<KnochenStart>* t_starts = nullptr;
void freieSpur(trace_t* results, const vec3_t, const vec3_t, const vec3_t, const vec3_t end, int, int, int, int) {
    // Spuren laufen in der Scheibe nur gegen einen Gegner (PM_CheckStabDown, PM_CheckEnemyInBack ...),
    // den ein NPC ohne Feind nicht hat. Kommt doch eine: frei, und gemeldet.
    unerwartet("trace");
    *results = trace_t{};
    VectorCopy(end, results->endpos);
}
struct GameImport {
    static qboolean G2API_HaveWeGhoul2Models(const CGhoul2Info_v&) { return qtrue; }
    // G2_Get_Bone_Anim_Index (G2_bones.cpp): das Bild zur Zeit currentTime - 20 Bilder je Sekunde mal animSpeed.
    static qboolean G2API_GetBoneAnimIndex(const CGhoul2Info* g, int knochen, int currentTime, float* currentFrame, int* startFrame,
                                           int* endFrame, int* flags, float* animSpeed, int*) {
        if (knochen < 0 || knochen > 2 || !g->knochen[knochen].gesetzt) { return qfalse; }
        const KnochenAnim& k = g->knochen[knochen];
        const float groesse = static_cast<float>(k.ende - k.anfang);
        float bild = (k.setzBild >= 0.0F ? k.setzBild : static_cast<float>(k.anfang)) +
                     static_cast<float>(currentTime - k.zeit) / 50.0F * k.tempo;
        if (groesse > 0.0F && k.tempo > 0.0F && bild >= static_cast<float>(k.ende)) {
            if ((k.flags & BONE_ANIM_OVERRIDE_LOOP) != 0) {
                bild = static_cast<float>(k.anfang) + std::fmod(bild - static_cast<float>(k.anfang), groesse);
            } else {
                bild = static_cast<float>(k.ende - 1);
            }
        }
        *currentFrame = bild;
        *startFrame = k.anfang;
        *endFrame = k.ende;
        *flags = k.flags;
        *animSpeed = k.tempo;
        return qtrue;
    }
    static void G2API_SetAnimIndex(CGhoul2Info*, int) {}
    static qboolean G2API_SetBoneAnimIndex(CGhoul2Info* g, int knochen, int startFrame, int endFrame, int flags, float animSpeed,
                                           int currentTime, float setFrame, int blendTime) {
        if (knochen < 0 || knochen > 2) { return qfalse; }
        KnochenAnim& k = g->knochen[knochen];
        k.gesetzt = true;
        k.anfang = startFrame;
        k.ende = endFrame;
        k.flags = flags;
        k.tempo = animSpeed;
        k.zeit = currentTime;
        k.setzBild = setFrame;
        if (t_starts != nullptr) { t_starts->push_back({knochen, startFrame, endFrame, flags, animSpeed, setFrame, blendTime, g}); }
        return qtrue;
    }
    static void Printf(const char*, ...) {}
    // nur "g_saberAnimSpeed" wird so gelesen (bg_panimate.cpp:6461): Vorgabe "1".
    static void Cvar_VariableStringBuffer(const char*, char* buffer, int bufsize) {
        if (bufsize > 1) {
            buffer[0] = '1';
            buffer[1] = 0;
        }
    }
    // gi.trace ruft in der Scheibe nur PM_EnemyInFrontCloseRange (bg_pmove.cpp:17662-17742): drei Strahlen nach vorn
    // (0 und +-45 Grad, 300 Einheiten, MASK_SHOT) - trifft einer eine lebende Figur eines anderen Teams, nimmt
    // PM_ReadyPoseForSaberAnimLevelNPC die Haltung "Gegner nah" (g_npcanimationstyle 1). Stufe 1 kennt die Orte der
    // anderen Figuren nicht: niemand getroffen. In der Beispielszene stimmt das (beide SET_SOLID false: kein
    // CONTENTS_BODY); OFFEN fuer Stufe 2 (NOTIZEN_kampf_1911.md). Die Haltung zwischen den Zuegen zeichnet die
    // Vorschau ohnehin aus ihrem eigenen Zustand.
    static void trace(trace_t* results, const vec3_t, const vec3_t, const vec3_t, const vec3_t end, int, int, int = 0, int = 0) {
        *results = trace_t{};
        VectorCopy(end, results->endpos);
    }
};
}  // namespace
static GameImport gi;

// --- Stufe 2: was WP_SaberDamageTrace in Dateivariablen fuehrt (wp_saber.cpp, Kopf der Datei) -----
// Der Aufrufer setzt sie vor kontaktEntscheiden aus dem Ergebnis der Spuren der Vorschau.
static thread_local vec3_t saberHitLocation;
static thread_local vec3_t saberHitNormal;
static thread_local float saberHitFraction = 1.0F;
static thread_local float sabersCrossed = -1.0F;
static thread_local int saberHitEntity = ENTITYNUM_NONE;
static thread_local qboolean g_saberNoEffects = qfalse;
static thread_local qboolean g_noClashFlare = qfalse;
static thread_local int g_saberFlashTime = 0;
static thread_local vec3_t g_saberFlashPos;
static cvar_t* const g_debugSaberLock = &c_null;          // "0" (g_main.cpp:849)
static cvar_t* const g_saberAutoBlocking = &c_eins;       // "1" (g_main.cpp:832)
static cvar_t* const g_saberLockRandomNess = &c_eins;     // "1" (g_main.cpp:851)
static cvar_t* const g_saberRealisticCombat = &c_eins;    // "g_saberMoreRealistic" "1" (g_main.cpp:836)

#define KAMPF_SCHEIBE_TEIL_B
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_TEIL_B

// --- Die Antworten der Umgebung (Ruempfe zu den "kopf"-Zeilen der Liste) -----------

// G_ControlledByPlayer (g_active.cpp:447): die Figur ist ein NPC, den niemand steuert
// (player->client->ps.viewEntity); die Vorschau kennt keine uebernommenen Figuren.
qboolean G_ControlledByPlayer(const gentity_t*) { return qfalse; }
// G_IsRidingVehicle: fuer Reiter wird kein Kampfplan gerechnet (kampf.cpp).
static Vehicle_t* PM_RidingVehicle() { return nullptr; }
// AddEventToPlayerstate: EV_FIRE_WEAPON/EV_ALT_FIRE am Ende von PM_WeaponLightsaber (ohne Wirkung beim Schwert),
// EV_JUMP bei Sprungzuegen.
void PM_AddEvent(const int) {}
// wp_saber.cpp:43274: Stasis des Spielers (g_entities[0]) - Machtkraefte gibt es in Stufe 1 nicht.
qboolean PlayerAffectedByStasis() { return qfalse; }
// bg_pmove.cpp:28365 und :26451: nur aus PM_InKnockDown/PM_InRoll erreichbar (bg_pmove.cpp:29571) - ein Kino-NPC
// wird in Stufe 1 nicht umgeworfen.
static qboolean PM_NPCCheckAttackRoll() {
    unerwartet("PM_NPCCheckAttackRoll");
    return qfalse;
}
static qboolean PM_CanDoRollStab() {
    unerwartet("PM_CanDoRollStab");
    return qfalse;
}
// bg_panimate.cpp:4828: PM_SmartDFAOn verlangt g_SerenityJediEngineMode 2 (bg_panimate.cpp:4808) - im Kinomodus 0.
saberMoveName_t PM_NPCSmartDFAMove() { return LS_NONE; }
qboolean Jedi_DFAWanted(gentity_t*) {
    unerwartet("Jedi_DFAWanted");
    return qfalse;
}
// bg_pmove.cpp:22262: Sprung aus einem Zug (Luft-Tritte, Radschlag) - braucht cmd.upmove > 0 bzw. einen Tritt.
void PM_SetJumped(const float, const qboolean) { unerwartet("PM_SetJumped"); }
// bg_pmove.cpp:26406: G_TryingKataAttack (wp_saber.cpp:7622) verlangt BUTTON_ALT_ATTACK oder BUTTON_FORCE_FOCUS;
// NPC_BSCinematic setzt nur BUTTON_ATTACK (WeaponThink).
static qboolean PM_CanDoKata() { return qfalse; }
// bg_pmove.cpp:26328-26347: fuer einen NPC immer qfalse (:26343).
static qboolean PM_CheckUpsideDownAttack() { return qfalse; }
// bg_pmove.cpp:26486: CLASS_SABER_DROID und CLASS_SBD haben eine eigene Zugwahl - fuer sie rechnet kampf.cpp keinen Plan.
static void PM_SaberDroidWeapon() { unerwartet("PM_SaberDroidWeapon"); }
// bg_pmove.cpp:28617 (nur g_SerenityJediEngineMode 2, :30345) und :28502 (nur Spieler, :30367).
saberMoveName_t PM_DoAI_Fake(const int) {
    unerwartet("PM_DoAI_Fake");
    return LS_NONE;
}
static saberMoveName_t PM_DoFake(const int) {
    unerwartet("PM_DoFake");
    return LS_NONE;
}
// Blockhaltungen: nur mit MBF_HOLDINGBLOCK (bg_pmove.cpp:29368-29370, :30041). Ein NPC im Kinomodus blockt nicht
// (G_NPCCinematicNoBlock, g_active.cpp:12135).
int PM_BlockingPoseForSaberAnimLevelDualMD() {
    unerwartet("PM_BlockingPoseForSaberAnimLevelDualMD");
    return -1;
}
int PM_BlockingPoseForSaberAnimLevelStaffMD(void) {
    unerwartet("PM_BlockingPoseForSaberAnimLevelStaffMD");
    return -1;
}
int PM_BlockingPoseForSaberAnimLevelSingleMD(void) {
    unerwartet("PM_BlockingPoseForSaberAnimLevelSingleMD");
    return -1;
}
int PM_BlockingPoseForSaberAnimLevelStaffAMD(void) {
    unerwartet("PM_BlockingPoseForSaberAnimLevelStaffAMD");
    return -1;
}
int PM_BlockingPoseForSaberAnimLevelDualAMD() {
    unerwartet("PM_BlockingPoseForSaberAnimLevelDualAMD");
    return -1;
}
int PM_BlockingPoseForSaberAnimLevelSingleAMD(void) {
    unerwartet("PM_BlockingPoseForSaberAnimLevelSingleAMD");
    return -1;
}
// bg_panimate.cpp:5150: G_TryingPullAttack (wp_saber.cpp:7651) verlangt, dass die Figur gerade mit der Macht zieht
// (FP_PULL aktiv oder forcePowerDebounce) - Machtkraefte der Figur gibt es in Stufe 1 nicht.
saberMoveName_t PM_CheckPullAttack() { return LS_NONE; }
// Tritte: nur mit BUTTON_KICK bzw. BUTTON_ALT_ATTACK (bg_pmove.cpp:29479, :26316).
static void PM_MeleeMoveForConditions() { unerwartet("PM_MeleeMoveForConditions"); }
static void PM_CheckKick() { unerwartet("PM_CheckKick"); }
// bg_pmove.cpp:25549-25558: ohne Gegner in der Sperre (saberLockEnemy == ENTITYNUM_NONE) qfalse; die Sperre selbst
// ist Stufe 2 (und im Kameramodus von Movie Duels aus: WP_SabersCheckLock, wp_saber.cpp:6807).
static qboolean PM_SaberLocked() {
    if (pm->ps->saberLockEnemy != ENTITYNUM_NONE) { unerwartet("PM_SaberLocked"); }
    return qfalse;
}
static void PM_KataAnimationStyle(void) { unerwartet("PM_KataAnimationStyle"); }
// Waffenwechsel: cmd.weapon ist immer ps.weapon (WeaponThink: ucmd.weapon = client->ps.weapon).
static void PM_FinishWeaponChange() { unerwartet("PM_FinishWeaponChange"); }
static void PM_BeginWeaponChange(const int) { unerwartet("PM_BeginWeaponChange"); }
// bg_panimate.cpp:6286: numFrames der animation.cfg der Figur.
qboolean PM_HasAnimation(const gentity_t* ent, const int animation) {
    if (ent == nullptr || ent->client == nullptr || animation < 0 || animation >= MAX_ANIMATIONS) { return qfalse; }
    return level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations[animation].numFrames != 0 ? qtrue : qfalse;
}
// Halfter und Schwertmodelle (nur die Zeichnung; die Vorschau zeichnet sie aus ihrem eigenen Zustand).
qboolean SaberStaffWeapon(const gentity_t*) { return qfalse; }
qboolean DarthMaulHolster(const gentity_t*) { return qfalse; }
void G_RemoveHolsterModels(gentity_t*) {}
void WP_SaberAddG2SaberModels(gentity_t*, const int) {}
// wp_saber.cpp:45709: Machtpunkte fuer Sonderzuege - nur aus dem Rollstich (bg_pmove.cpp:29584).
void WP_ForcePowerDrain(const gentity_t*, const forcePowers_t, const int) { unerwartet("WP_ForcePowerDrain"); }
// wp_saber.cpp:2008-2040: der Klang des Schwungs. Dieselben Wuerfe wie dort.
void WP_SaberSwingSound(const gentity_t* ent, const int saberNum, const swingType_t swing_type) {
    int index = 1;
    if (!ent || !ent->client) { return; }
    if (swing_type == SWING_FAST) {
        index = Q_irand(1, 3);
    } else if (swing_type == SWING_MEDIUM) {
        index = Q_irand(4, 6);
    } else if (swing_type == SWING_STRONG) {
        index = Q_irand(7, 9);
    }
    std::string name;
    if (ent->client->ps.saber[saberNum].swingSound[0]) {
        name = ent->client->ps.saber[saberNum].swingSound[Q_irand(0, 2)];
    } else if (ent->client->ps.saber[saberNum].type == SABER_SITH_SWORD) {
        name = "sound/weapons/sword/swing" + std::to_string(Q_irand(1, 4)) + ".wav";
    } else {
        name = "sound/weapons/saber/saberhup" + std::to_string(index) + ".wav";
    }
    if (t_lauf.aus != nullptr) { t_lauf.aus->klang = name; }
}
// wp_saberblocking.cpp:949 und :1401, bg_pmove.cpp:22358 und :22413: nur mit g_SerenityJediEngineMode != 0.
qboolean WP_SaberAIFeintWanted(gentity_t*) {
    unerwartet("WP_SaberAIFeintWanted");
    return qfalse;
}
void WP_SaberAIAdaptRecord(const gentity_t*, const int) { unerwartet("WP_SaberAIAdaptRecord"); }
static void PM_SaberFatigue(playerState_t*, const int) { unerwartet("PM_SaberFatigue"); }
static void PM_NPCFatigue(playerState_t*, const int) { unerwartet("PM_NPCFatigue"); }
// wp_saber.cpp:25744: steht ein Gegner in dieser Richtung (fuer die Doppelangriffe mit zwei Schwertern, LS_DUAL_LR
// und LS_DUAL_FB, bg_pmove.cpp:23789-23812)? Stufe 1 kennt die Orte der anderen Figuren nicht: nein. OFFEN fuer Stufe 2
// (NOTIZEN_kampf_1911.md).
qboolean G_CheckEnemyPresence(const gentity_t*, int, float, float) { return qfalse; }
// G_Timer.cpp: benannte Zeitmarken der Figur.
qboolean TIMER_Done(const gentity_t*, const char* identifier) {
    if (t_lauf.timer == nullptr) { return qtrue; }
    const auto it = t_lauf.timer->find(identifier);
    return (it == t_lauf.timer->end() || it->second < level.time) ? qtrue : qfalse;
}
void TIMER_Set(const gentity_t*, const char* identifier, const int duration) {
    if (t_lauf.timer != nullptr) { (*t_lauf.timer)[identifier] = level.time + duration; }
}
// Q3_Interface.cpp:812 und :837: wartet ein Skript auf diese Animation? Das Warten rechnet der Ablauf der Vorschau.
qboolean Q3_TaskIDPending(const gentity_t*, const taskID_t) { return qfalse; }
void Q3_TaskIDComplete(gentity_t*, const taskID_t) {}
void Q3_TaskIDClear(int*) {}
// g_utils.cpp:297: Klaenge der Sonderzuege (Ausfall, Sprung) - in Stufe 1 nur der Schwung (WP_SaberSwingSound).
void G_SoundOnEnt(const gentity_t*, const soundChannel_t, const char*) {}

// g_items.cpp:247: Munition - WeaponThink fuellt sie nur fuer Schusswaffen sinnvoll; beim Schwert ohne Wirkung.
void Add_Ammo(const gentity_t*, const int, const int) {}
// AI_AssassinDroid.cpp:45: der Schild der Droidekas (WeaponThink, NPC_combat.cpp:1925) - nur CLASS_DROIDEKA.
void BubbleShield_TurnOn() { unerwartet("BubbleShield_TurnOn"); }
// g_vehicles.cpp:117: fuer Reiter wird kein Kampfplan gerechnet.
Vehicle_t* G_IsRidingVehicle(const gentity_t*) { return nullptr; }
// bg_panimate.cpp:7411: Wind am Oberkoerper - im Kameramodus nie (:7415), sonst nur in Windzonen, die die Vorschau
// nicht nachbildet.
static bool TorsoAgainstWindTest(gentity_t*) { return false; }

// --- Stufe 2: Antworten der Umgebung fuer die Entscheidung nach einem Klingenkontakt ---
namespace {
// Was die Entscheidung nach aussen meldet (Klang und Effekt spielt die Vorschau selbst, saberkontakt.cpp).
struct KontaktMeldung {
    int klang = 0;             // 0 keiner, 1 WP_SaberBlockSound, 2 WP_SaberBounceSound
    bool effekt = false;       // WP_SaberBlockEffect
    int schwertWegVon = -1;    // WP_SaberLose: s.number der Figur, der das Schwert aus der Hand flog
    bool feindGesetzt = false; // G_SetEnemy nach einer Parade
};
thread_local KontaktMeldung* t_kontakt = nullptr;
}  // namespace
// wp_saber.cpp:6798: die Saber-Sperre. Im Kameramodus gibt es keine (:6807, "no saber locks during a cutscene") - das
// ist der Fall der Vorschau (KampfRegeln::kinoOhneSperre). Ausserhalb der Kamera: Teilschritt 2.5.
qboolean WP_SabersCheckLock(gentity_t*, gentity_t*) {
    if (!in_camera) { unerwartet("WP_SabersCheckLock"); }
    return qfalse;
}
// Nur fuer ein geworfenes Schwert (in_flight_saber_blocked, wp_saber.cpp:8969-8976) - Kino-NPCs werfen nicht.
void jedi_play_deflect_sound(const gentity_t*) { unerwartet("jedi_play_deflect_sound"); }
void WP_SaberReturn(const gentity_t*, gentity_t*) { unerwartet("WP_SaberReturn"); }
void WP_SaberDrop(const gentity_t*, gentity_t*) { unerwartet("WP_SaberDrop"); }
void G_ReflectMissile_JKA(gentity_t*, gentity_t*, vec3_t) { unerwartet("G_ReflectMissile_JKA"); }
static void G_PlayEffect(int, const vec3_t, const vec3_t) { unerwartet("G_PlayEffect"); }
static void G_PlayEffect(const char*, const vec3_t, const vec3_t) { unerwartet("G_PlayEffect"); }
// wp_saber.cpp:2191 und :2265: der Klang des Kontakts - hier nur, welcher es ist.
static void WP_SaberBlockSound(const gentity_t*, const int, const int) {
    if (t_kontakt != nullptr) { t_kontakt->klang = 1; }
}
static void WP_SaberBounceSound(const gentity_t*, const gentity_t*, const int, const int) {
    if (t_kontakt != nullptr) { t_kontakt->klang = 2; }
}
// wp_saber.cpp:5028: der Effekt am Ort des Kontakts.
static void WP_SaberBlockEffect(const gentity_t*, const int, const int, vec3_t, vec3_t, const qboolean) {
    if (t_kontakt != nullptr) { t_kontakt->effekt = true; }
}
// wp_saber.cpp:15083: das Schwert fliegt aus der Hand (nur mit Abwehr unter 2 und ohne SFL_NOT_DISARMABLE). OFFEN:
// gemeldet; die Vorschau laesst das Schwert in der Hand.
qboolean WP_SaberLose(gentity_t* self, vec3_t) {
    if (t_kontakt != nullptr && self != nullptr) { t_kontakt->schwertWegVon = self->s.number; }
    return qfalse;
}
// wp_saber.cpp:2735: nimmt dem Angreifer den Schaden an diesem Gegner aus der Liste dieses Bilds - die Treffer am
// Koerper sind Teilschritt 2.6.
void wp_saber_clear_damage_for_ent_num(gentity_t*, const int, const int, const int) {}
// g_utils.cpp:1448: EV_PAIN beim Niederwurf (WP_BrokenParryKnockDown, wp_saber.cpp:7443) - die Stimme dazu spielt die
// Vorschau nicht.
void G_AddEvent(gentity_t*, int, int) {}
// NPC_combat.cpp:66 und :580: nach einer Parade wird der Angreifer zum Feind, wenn er nicht zum eigenen Team gehoert
// (WP_SaberParry, wp_saber.cpp:6925 ff.). In BS_CINEMATIC fuehrt die Vorschau keinen Feind (Feindwahl ist Stufe 4): gemeldet.
void G_ClearEnemy(gentity_t*) {}
void G_SetEnemy(gentity_t*, gentity_t*) {
    if (t_kontakt != nullptr) { t_kontakt->feindGesetzt = true; }
}

// --- Stufe 2: die Entscheidung des Servers nach einem Klingenkontakt -----------------
// Der klassische WP_SaberDamageTrace (wp_saber.cpp:8312; im Kameramodus und mit g_SerenityJediEngineMode 0 laeuft
// dieser, :12933 ff.) ohne seine Spuren - die rechnet saberkontakt.cpp (klingenSpur, schadensSpur) und reicht das
// Ergebnis herein (saberHitFraction, saberHitEntity, sabersCrossed, saberHitLocation, saberHitNormal). Zwei Stuecke
// der Funktion sind woertlich eingebunden: "schaden" (:8394-8778) bestimmt ent_power_level und base_damage wie vor
// den Spuren, "mano" (:8945 ff.) entscheidet Abpraller, Ablenkung, Parade, Knockaway, gebrochene Parade und Sperre.
// Die oertlichen Variablen heissen wie in der Quelle (:8314-8318).
static void kontaktEntscheiden(gentity_t* ent, int saberNum, int bladeNum) {
    vec3_t mp1, mp2, md1, md2;
    float base_damage = 0.0F;
    int base_d_flags = 0;
    qboolean saber_hit_wall = qfalse;
    qboolean broken_parry = qfalse;
#define KAMPF_SCHEIBE_ABSCHNITT_schaden
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_schaden
#define KAMPF_SCHEIBE_ABSCHNITT_mano
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_mano
    (void)mp1;
    (void)mp2;
    (void)md1;
    (void)md2;
    (void)base_d_flags;
    (void)saber_hit_wall;
    (void)broken_parry;
}

// --- Die Figur ---------------------------------------------------------------------
namespace {

constexpr int kBildBereich = 4096;   // jede Animation bekommt firstFrame = Nummer * kBildBereich

template <typename Tafel>
std::unordered_map<std::string, int> tafelVon(const Tafel& t) {
    std::unordered_map<std::string, int> m;
    for (const auto& e : t) { m.emplace(e.name, e.wert); }
    return m;
}
int nummerVon(const std::unordered_map<std::string, int>& m, const std::string& name, int sonst) {
    const auto it = m.find(name);
    return it == m.end() ? sonst : it->second;
}
const std::unordered_map<std::string, int>& animTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kAnimNamen);
    return m;
}
const std::unordered_map<std::string, int>& zugTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kZugNamen);
    return m;
}
const std::unordered_map<std::string, int>& klassenTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kKlassenNamen);
    return m;
}
const std::unordered_map<std::string, int>& animStilTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kAnimStilNamen);
    return m;
}
const std::unordered_map<std::string, int>& saberTypTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kSaberTypNamen);
    return m;
}
// Der Name zu einer Animationsnummer (der erste, wenn zwei Namen denselben Wert haben).
const char* animName(int nummer) {
    static const std::vector<const char*> tafel = [] {
        std::vector<const char*> v(static_cast<std::size_t>(MAX_ANIMATIONS), nullptr);
        for (const auto& e : kAnimNamen) {
            if (e.wert >= 0 && e.wert < MAX_ANIMATIONS && v[static_cast<std::size_t>(e.wert)] == nullptr) {
                v[static_cast<std::size_t>(e.wert)] = e.name;
            }
        }
        return v;
    }();
    if (nummer < 0 || nummer >= MAX_ANIMATIONS || tafel[static_cast<std::size_t>(nummer)] == nullptr) { return ""; }
    return tafel[static_cast<std::size_t>(nummer)];
}
// TranslateRankName (NPC_stats.cpp)
int rangVon(const std::string& r) {
    if (r == "civilian") { return RANK_CIVILIAN; }
    if (r == "crewman") { return RANK_CREWMAN; }
    if (r == "ensign") { return RANK_ENSIGN; }
    if (r == "ltjg") { return RANK_LT_JG; }
    if (r == "lt") { return RANK_LT; }
    if (r == "ltcomm") { return RANK_LT_COMM; }
    if (r == "commander") { return RANK_COMMANDER; }
    if (r == "captain") { return RANK_CAPTAIN; }
    return RANK_CREWMAN;
}

thread_local animFileSet_t t_animSatz[2];   // [0] die Figur, [1] der Gegner im Kontakt

class Figur final : public KampfFigur {
public:
    Figur(const KampfRegeln& r, const KampfFigurWerte& w)
        : regeln_(r), saat_(w.saat), animStilAn_(w.animStilAn), nummer_(std::clamp(w.nummer, 1, kFigurenMax - 1)) {
        auto tafel = std::make_shared<std::vector<animation_t>>(static_cast<std::size_t>(MAX_ANIMATIONS));
        if (w.anim) {
            for (const auto& e : kAnimNamen) {
                if (e.wert < 0 || e.wert >= MAX_ANIMATIONS) { continue; }
                animation_t& a = (*tafel)[static_cast<std::size_t>(e.wert)];
                if (a.numFrames != 0) { continue; }
                const KampfAnimMass m = w.anim(e.name);
                a.firstFrame = e.wert * kBildBereich;
                a.numFrames = std::min(m.bilder, kBildBereich - 1);
                a.frameLerp = static_cast<short>(m.bildMs == 0 ? 50 : m.bildMs);
            }
        }
        anims_ = std::move(tafel);
        playerState_t& ps = client_.ps;
        ps.clientNum = nummer_;
        ps.weapon = WP_SABER;
        ps.weaponstate = WEAPON_READY;
        ps.saberMove = LS_READY;
        ps.saberAnimLevel = w.stil;
        ps.forcePowerLevel[FP_SABER_OFFENSE] = w.saberAngriff;
        ps.forcePowerLevel[FP_SABER_DEFENSE] = w.saberAbwehr;
        ps.forcePower = w.machtPunkte;
        ps.stats[STAT_HEALTH] = 100;
        ps.groundEntityNum = ENTITYNUM_WORLD;
        ps.dualSabers = w.zweiSchwerter ? qtrue : qfalse;
        for (int s = 0; s < 2; ++s) {
            const KampfSchwert& k = w.schwert[static_cast<std::size_t>(s)];
            saberInfo_t& si = ps.saber[s];
            si.type = static_cast<saberType_t>(
                nummerVon(saberTypTafel(), k.typ.empty() ? std::string("SABER_SINGLE") : k.typ, SABER_SINGLE));
            si.numBlades = std::clamp(k.klingen, 1, 8);
            si.singleBladeStyle = k.stilEineKlinge;
            si.stylesLearned = k.stilGelernt;
            si.stylesForbidden = k.stilVerboten;
            si.maxChain = k.maxKette;
            if (k.zweihaendig) { si.saberFlags |= SFL_TWO_HANDED; }
            if (k.keinZugAngriff) { si.saberFlags |= SFL_NO_PULL_ATTACK; }
            if (k.keineSpiegel) { si.saberFlags |= SFL_NO_MIRROR_ATTACKS; }
            si.animSpeedScale = k.tempoSkala;
            if (!k.ausfallZug.empty()) { si.lungeAtkMove = nummerVon(zugTafel(), k.ausfallZug, LS_INVALID); }
            for (int i = 0; i < 3; ++i) {
                schwung_[static_cast<std::size_t>(s * 3 + i)] = k.schwungKlang[static_cast<std::size_t>(i)];
            }
            for (int b = 0; b < si.numBlades; ++b) {
                si.blade[b].active = k.an ? qtrue : qfalse;
                si.blade[b].length = k.an ? 40.0F : 0.0F;
                si.blade[b].lengthMax = 40.0F;
            }
        }
        client_.NPC_class = nummerVon(klassenTafel(), w.klasse, CLASS_NONE);
        client_.animationstyle =
            nummerVon(animStilTafel(), w.animStil.empty() ? std::string("CS_DEFAULT") : w.animStil, CS_DEFAULT);
        npc_.rank = rangVon(w.rang);
        npc_.behaviorState = BS_CINEMATIC;
        gent_.s.number = nummer_;
        gent_.health = 100;
    }
    // Kopie fuer Zwischenstaende (der zweite Parameter unterscheidet sie vom geloeschten Kopierkonstruktor der Basis).
    Figur(const Figur& o, int)
        : regeln_(o.regeln_), saat_(o.saat_), animStilAn_(o.animStilAn_), nummer_(o.nummer_), anims_(o.anims_), client_(o.client_), npc_(o.npc_),
          gent_(o.gent_), timer_(o.timer_), schwung_(o.schwung_), killZeit_(o.killZeit_), erster_(o.erster_),
          beineVomZug_(o.beineVomZug_), beineEin_(o.beineEin_) {}

    [[nodiscard]] std::unique_ptr<KampfFigur> kopie() const override { return std::make_unique<Figur>(*this, 0); }

    // Stufe 2: die Folge eines Klingenkontakts in ps.saberBlocked / ps.saberBounceMove (bis die Entscheidung des
    // Servers selbst geschnitten ist, setzt sie der Aufrufer).
    bool kontaktFolge(const std::string& geblockt, const std::string& prallZug) override {
        static const std::unordered_map<std::string, int> block = tafelVon(kBlockNamen);
        const auto b = block.find(geblockt);
        if (b == block.end()) { return false; }
        int zug = client_.ps.saberBounceMove;
        if (!prallZug.empty()) {
            const auto z = zugTafel().find(prallZug);
            if (z == zugTafel().end()) { return false; }
            zug = z->second;
        }
        client_.ps.saberBlocked = b->second;
        client_.ps.saberBounceMove = zug;
        return true;
    }
    [[nodiscard]] std::string geblockt() const override {
        for (const auto& e : kBlockNamen) {
            if (e.wert == client_.ps.saberBlocked) { return e.name; }
        }
        return "BLOCKED_NONE";
    }

    // Stufe 2: was der Server von der Figur sieht (ClientThink: currentOrigin, viewangles; CG_AddSaberBlade schreibt
    // die Lage der Klingen, WP_SaberUpdateOldBladeData die des vorigen Serverbilds).
    void lageSetzen(const KampfLage& l) override {
        playerState_t& ps = client_.ps;
        for (int i = 0; i < 3; ++i) {
            gent_.currentOrigin[i] = l.ort[i];
            gent_.currentAngles[i] = l.winkel[i];
            ps.viewangles[i] = l.winkel[i];
        }
        gent_.health = l.gesundheit;
        ps.stats[STAT_HEALTH] = l.gesundheit;
        for (int s = 0; s < 2; ++s) {
            for (int b = 0; b < 8; ++b) {
                const KampfKlinge& k = l.klinge[s][b];
                bladeInfo_t& bl = ps.saber[s].blade[b];
                bl.active = k.aktiv ? qtrue : qfalse;
                bl.length = k.laenge;
                bl.lengthOld = k.laengeAlt;
                bl.radius = k.radius;
                for (int i = 0; i < 3; ++i) {
                    bl.muzzlePoint[i] = k.mp[i];
                    bl.muzzleDir[i] = k.md[i];
                    bl.muzzlePointOld[i] = k.mpAlt[i];
                    bl.muzzleDirOld[i] = k.mdAlt[i];
                }
            }
        }
        // renderInfo traegt die erste Klinge des ersten Schwerts
        for (int i = 0; i < 3; ++i) {
            client_.renderInfo.muzzlePoint[i] = l.klinge[0][0].mp[i];
            client_.renderInfo.muzzleDir[i] = l.klinge[0][0].md[i];
            client_.renderInfo.muzzlePointOld[i] = l.klinge[0][0].mpAlt[i];
            client_.renderInfo.muzzleDirOld[i] = l.klinge[0][0].mdAlt[i];
        }
    }

    // Stufe 2: die Entscheidung des Servers nach einem Klingenkontakt (kontaktEntscheiden: zwei Stuecke aus
    // WP_SaberDamageTrace). Die Wuerfe liegen in einem eigenen Nummernbereich des Denkbilds (der takt zaehlt ab 0).
    void kontakt(KampfFigur& gegnerBasis, const KampfKontaktEingabe& e, KampfKontaktAusgabe& a) override {
        a = KampfKontaktAusgabe{};
        Figur* g = dynamic_cast<Figur*>(&gegnerBasis);
        if (g == nullptr || g == this || g->nummer_ == nummer_) { return; }
        KampfTaktAusgabe hilf;
        std::vector<KnochenStart> starts;
        t_lauf = Lauf{&hilf, saat_, e.zeit, 1000 + 100 * e.schwert + 10 * e.klinge, &timer_};
        t_starts = &starts;
        gent_.client = &client_;
        gent_.NPC = &npc_;
        g->gent_.client = &g->client_;
        g->gent_.NPC = &g->npc_;
        gentity_t schwert;   // saberent des Getroffenen: g_entities[saberHitEntity].owner ist die Figur
        schwert.s.number = kSchwertAb + g->nummer_;
        schwert.owner = &g->gent_;
        t_feld[nummer_] = &gent_;
        t_feld[g->nummer_] = &g->gent_;
        t_feld[kSchwertAb + g->nummer_] = &schwert;
        t_leeresEntity = gentity_t{};
        NPC = &gent_;
        NPCInfo = &npc_;
        client = &client_;
        level.time = e.zeit;
        cg = cg_t{};
        cg.time = e.zeit;
        in_camera = e.kamera;
        t_animSatz[0].animations = const_cast<animation_t*>(anims_->data());
        t_animSatz[1].animations = const_cast<animation_t*>(g->anims_->data());
        level.knownAnimFileSets = t_animSatz;
        client_.clientInfo.animFileIndex = 0;
        g->client_.clientInfo.animFileIndex = 1;
        t_spskill.integer = e.schwierigkeit;
        t_spskill.value = static_cast<float>(e.schwierigkeit);
        t_sjeMode.integer = 0;   // G_SetSJEModeScope: im Kameramodus und in BS_CINEMATIC (g_active.cpp:12154)
        t_sjeMode.value = 0.0F;
        t_kinoBlock.integer = regeln_.kinoOhneParade ? 1 : 0;   // g_cinematicblocking (g_main.cpp:833)
        t_kinoBlock.value = static_cast<float>(t_kinoBlock.integer);
        saberHitFraction = e.hitFraction;
        sabersCrossed = e.gekreuzt;
        saberHitEntity = kSchwertAb + g->nummer_;
        for (int i = 0; i < 3; ++i) {
            saberHitLocation[i] = e.ort[i];
            saberHitNormal[i] = e.normale[i];
        }
        g_saberNoEffects = e.keineEffekte ? qtrue : qfalse;
        g_noClashFlare = e.keinBlitz ? qtrue : qfalse;
        KontaktMeldung m;
        t_kontakt = &m;
        t_spurErlaubt = true;
        kontaktEntscheiden(&gent_, e.schwert, e.klinge);
        t_spurErlaubt = false;
        t_kontakt = nullptr;
        a.klang = m.klang == 1 ? KampfKontaktAusgabe::Klang::Block
                               : (m.klang == 2 ? KampfKontaktAusgabe::Klang::Prall : KampfKontaktAusgabe::Klang::Keiner);
        a.effekt = m.effekt;
        a.schwertWeg = m.schwertWegVon >= 0;
        a.feindGesetzt = m.feindGesetzt;
        startsMelden(starts, a.startsFigur);
        g->startsMelden(starts, a.startsGegner);
        a.unerwartet = hilf.unerwartet;
        a.wuerfe = hilf.wuerfe;
        g->client_.clientInfo.animFileIndex = 0;
        t_feld[nummer_] = nullptr;
        t_feld[g->nummer_] = nullptr;
        t_feld[kSchwertAb + g->nummer_] = nullptr;
        NPC = nullptr;
        NPCInfo = nullptr;
        client = nullptr;
        t_starts = nullptr;
        t_lauf = Lauf{};
    }

    void takt(const KampfTaktEingabe& e, KampfTaktAusgabe& a) override {
        a = KampfTaktAusgabe{};
        std::vector<KnochenStart> starts;
        t_lauf = Lauf{&a, saat_, e.zeit, 0, &timer_};
        t_starts = &starts;
        // --- die Zeiger der Engine auf diese Figur ---
        playerState_t& ps = client_.ps;
        gent_.client = &client_;
        gent_.NPC = &npc_;
        gent_.enemy = nullptr;   // kein Feind: SET_IGNOREENEMIES bzw. keine Feindwahl in BS_CINEMATIC
        for (int s = 0; s < 2; ++s) {
            for (int i = 0; i < 3; ++i) {
                const std::string& n = schwung_[static_cast<std::size_t>(s * 3 + i)];
                ps.saber[s].swingSound[i] = n.empty() ? nullptr : n.c_str();
            }
        }
        NPC = &gent_;
        NPCInfo = &npc_;
        client = &client_;
        level.time = e.zeit;
        cg = cg_t{};
        cg.time = e.zeit;
        in_camera = e.kamera;
        t_animSatz[0].animations = const_cast<animation_t*>(anims_->data());
        level.knownAnimFileSets = t_animSatz;
        client_.clientInfo.animFileIndex = 0;
        t_sjeMode.integer = 0;   // G_SetSJEModeScope: BS_CINEMATIC ist ein "scripted event" (g_active.cpp:12111)
        t_animStil.integer = (regeln_.movieDuels && animStilAn_) ? 1 : 0;
        t_spskill.integer = e.schwierigkeit;
        t_spskill.value = static_cast<float>(e.schwierigkeit);
        Next_Kill_Attack_Move_Check[nummer_] = killZeit_;
        t_feld[nummer_] = &gent_;
        t_leeresEntity = gentity_t{};
        // --- was die Vorschau in diesem Denkbild von der Figur weiss ---
        ps.groundEntityNum = e.amBoden ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
        if (e.amBoden) { ps.lastOnGround = e.zeit; }
        ps.speed = e.tempo;
        gent_.resultspeed = static_cast<float>(e.tempo);
        if (e.geduckt) {
            ps.pm_flags |= PMF_DUCKED;
        } else {
            ps.pm_flags &= ~PMF_DUCKED;
        }
        for (int s = 0; s < 2; ++s) {
            for (int b = 0; b < ps.saber[s].numBlades; ++b) {
                if (!e.klingeAn) {
                    ps.saber[s].blade[b].active = qfalse;
                    ps.saber[s].blade[b].length = 0.0F;
                } else if (s == 0 || ps.dualSabers) {
                    ps.saber[s].blade[b].active = qtrue;
                    ps.saber[s].blade[b].length = ps.saber[s].blade[b].lengthMax;
                }
            }
        }
        const int beine = nummerVon(animTafel(), e.beine, -1);
        if (beineVomZug_ && ps.legsAnimTimer <= 0) { beineVomZug_ = false; }
        if (beine >= 0 && !beineVomZug_) {
            if (ps.legsAnim != beine || erster_ || e.beine != beineEin_) {
                ps.legsAnim = beine;
                knochenSetzen(0, beine, e.zeit);
            }
            ps.legsAnimTimer = e.beineTimer;
            beineEin_ = e.beine;
        }
        if (erster_) {
            // nach dem Spawn folgt der Oberkoerper den Beinen (PM_TorsoAnimation)
            ps.torsoAnim = ps.legsAnim;
            knochenSetzen(1, ps.torsoAnim, e.zeit);
            erster_ = false;
        }
        if (!e.torsoSkript.empty()) {
            const int torso = nummerVon(animTafel(), e.torsoSkript, -1);
            if (torso >= 0) {
                ps.torsoAnim = torso;
                ps.torsoAnimTimer = e.torsoSkriptTimer;
                knochenSetzen(1, torso, e.zeit);
            }
        }
        // --- NPC_Think: ucmd, NPC_BSCinematic (NPC_behavior.cpp:281-296), NPC_ExecuteBState (NPC.cpp:2550 ff.) ---
        ucmd = usercmd_t{};
        ucmd.forwardmove = static_cast<signed char>(std::clamp(e.vor, -127, 127));
        ucmd.rightmove = static_cast<signed char>(std::clamp(e.seit, -127, 127));
        ucmd.upmove = static_cast<signed char>(std::clamp(e.hoch, -127, 127));
        ucmd.weapon = static_cast<byte>(ps.weapon);
        // ChangeWeapon WP_SABER: burstSpacing 0 (NPC_combat.cpp:960-963); SET_SHOT_SPACING ueberschreibt (Q3_Interface.cpp)
        npc_.burstSpacing = e.schussAbstand >= 0 ? e.schussAbstand : 0;
        if (e.feuer) {
            npc_.scriptFlags |= SCF_FIRE_WEAPON;
            WeaponThink();
        } else {
            npc_.scriptFlags &= ~SCF_FIRE_WEAPON;
        }
        a.taste = (ucmd.buttons & BUTTON_ATTACK) != 0;
        // NPC.cpp:2581-2594: ohne Feind WEAPON_READY -> WEAPON_IDLE
        if (ps.weaponstate == WEAPON_READY) { ps.weaponstate = WEAPON_IDLE; }
        // NPC.cpp:2596-2616: Waffe bereit halten, solange attackDebounceTime laeuft (beim Schwert 0, NPC_combat.cpp:2165-2172)
        if (!(ucmd.buttons & BUTTON_ATTACK) && gent_.attackDebounceTime > level.time && ps.weapon == WP_SABER) {
            NPC_SetAnim(&gent_, SETANIM_TORSO, TORSO_WEAPONREADY1, SETANIM_FLAG_NORMAL);
        }
        // NPC_ApplyScriptFlags (NPC.cpp:913 ff.): SCF_WALKING -> BUTTON_WALKING
        if (e.gehTaste) { ucmd.buttons |= BUTTON_WALKING; }
        ucmd.serverTime = level.time - 50;   // NPC.cpp:2626
        // --- ClientThink -> Pmove (bg_pmove.cpp:34279 ff.): Timer, Waffe, Oberkoerper ---
        pmove_t pmove;
        pmove.ps = &ps;
        pmove.cmd = ucmd;
        pmove.gent = &gent_;
        pmove.trace = freieSpur;
        pm = &pmove;
        pml = pml_t{};
        pml.msec = std::clamp(e.msec, 1, 200);
        pml.frametime = static_cast<float>(pml.msec) * 0.001F;
        PM_DropTimers();
        PM_WeaponLightsaber();   // PM_Weapon: beim Schwert nur das (bg_pmove.cpp:31858-31877)
        PM_TorsoAnimation();
        pm = nullptr;
        t_feld[nummer_] = nullptr;
        NPC = nullptr;
        NPCInfo = nullptr;
        client = nullptr;
        killZeit_ = Next_Kill_Attack_Move_Check[nummer_];
        // --- was dabei neu begann ---
        for (const KnochenStart& s : starts) {
            if (s.knochen > 1) { continue; }   // Motion laeuft mit dem Oberkoerper
            const int nummer = s.anfang / kBildBereich;
            const animation_t& an =
                (*anims_)[static_cast<std::size_t>(std::clamp(nummer, 0, static_cast<int>(MAX_ANIMATIONS) - 1))];
            KampfAnimStart st;
            st.torso = s.knochen == 1;
            st.anim = animName(nummer);
            // PM_SetAnimFinal: animSpeed = 50 / frameLerp mal Faktoren (bg_panimate.cpp:6906 ff.) - hier der Faktor allein
            st.tempo = s.tempo * static_cast<float>(an.frameLerp) / 50.0F;
            st.blendMs = (s.flags & BONE_ANIM_BLEND) != 0 ? s.blend : 0;
            st.timerMs = st.torso ? ps.torsoAnimTimer : ps.legsAnimTimer;
            st.versatzMs = s.setzBild >= 0.0F ? (s.setzBild - static_cast<float>(s.anfang)) * std::fabs(static_cast<float>(an.frameLerp)) : 0.0F;
            st.schleife = (s.flags & BONE_ANIM_OVERRIDE_LOOP) != 0;
            if (!st.torso) { beineVomZug_ = true; }
            a.starts.push_back(std::move(st));
        }
        a.zug = saberMoveData[std::clamp(ps.saberMove, 0, static_cast<int>(LS_MOVE_MAX) - 1)].name;
        a.torso = animName(ps.torsoAnim);
        a.zugLaeuft = ps.saberMove != LS_READY && ps.saberMove != LS_NONE;
        a.angriff = PM_SaberInAttack(ps.saberMove) || PM_SaberInStart(ps.saberMove) || PM_SaberInTransition(ps.saberMove) ||
                    PM_SaberInSpecialAttack(ps.torsoAnim);
        a.schlag = PM_SaberInAttack(ps.saberMove);
        a.feuert = ps.weaponstate == WEAPON_FIRING;
        t_starts = nullptr;
        t_lauf = Lauf{};
    }

private:
    // Was fuer DIESE Figur an Animationen begann (im Kontakt stehen die Starts beider Figuren in einer Liste).
    void startsMelden(const std::vector<KnochenStart>& starts, std::vector<KampfAnimStart>& aus) {
        const playerState_t& ps = client_.ps;
        for (const KnochenStart& s : starts) {
            if (s.knochen > 1 || s.info != &gent_.ghoul2.info) { continue; }
            const int nummer = s.anfang / kBildBereich;
            const animation_t& an =
                (*anims_)[static_cast<std::size_t>(std::clamp(nummer, 0, static_cast<int>(MAX_ANIMATIONS) - 1))];
            KampfAnimStart st;
            st.torso = s.knochen == 1;
            st.anim = animName(nummer);
            st.tempo = s.tempo * static_cast<float>(an.frameLerp) / 50.0F;
            st.blendMs = (s.flags & BONE_ANIM_BLEND) != 0 ? s.blend : 0;
            st.timerMs = st.torso ? ps.torsoAnimTimer : ps.legsAnimTimer;
            st.versatzMs = s.setzBild >= 0.0F ? (s.setzBild - static_cast<float>(s.anfang)) * std::fabs(static_cast<float>(an.frameLerp)) : 0.0F;
            st.schleife = (s.flags & BONE_ANIM_OVERRIDE_LOOP) != 0;
            if (!st.torso) { beineVomZug_ = true; }
            aus.push_back(std::move(st));
        }
    }

    void knochenSetzen(int knochen, int anim, int zeit) {
        const animation_t& an =
            (*anims_)[static_cast<std::size_t>(std::clamp(anim, 0, static_cast<int>(MAX_ANIMATIONS) - 1))];
        KnochenAnim& k = gent_.ghoul2.info.knochen[knochen];
        k.gesetzt = true;
        k.anfang = an.firstFrame;
        k.ende = an.firstFrame + an.numFrames;
        k.flags = BONE_ANIM_OVERRIDE_LOOP;
        k.tempo = 50.0F / static_cast<float>(an.frameLerp == 0 ? 50 : an.frameLerp);
        k.zeit = zeit;
        k.setzBild = -1.0F;
    }

    KampfRegeln regeln_;
    std::uint64_t saat_ = 0;
    bool animStilAn_ = false;
    int nummer_ = 1;   // s.number und ps.clientNum
    std::shared_ptr<const std::vector<animation_t>> anims_;
    gclient_t client_;
    gNPC_t npc_;
    gentity_t gent_;
    std::map<std::string, int> timer_;
    std::array<std::string, 6> schwung_{};
    int killZeit_ = 0;
    bool erster_ = true;
    bool beineVomZug_ = false;
    std::string beineEin_;
};

}  // namespace

std::unique_ptr<KampfFigur> figur(const KampfRegeln& r, const KampfFigurWerte& w) { return std::make_unique<Figur>(r, w); }

}  // namespace bhed::kampf_md

#pragma pop_macro("FINAL_BUILD")
#pragma pop_macro("_DEBUG")
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
