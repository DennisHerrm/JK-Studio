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
#include <mutex>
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
// KAMPF b1: die Richtungen und die Muendungen des Schusses (g_weapon.cpp:36-38 MD)
static thread_local vec3_t forward_vec, vright_vec, up;
static thread_local vec3_t muzzle;
static thread_local vec3_t muzzle2;
static weaponInfo_t cg_weapons[WP_NUM_WEAPONS];   // KAMPF b1: keine Ladeklaenge registriert (cg_weapons.cpp: aus weapons.dat)
// g_weapon.cpp:1609 MD: "per team, so a whole squad doesn't shout at once" - je Figur gefuehrt (OFFEN: die Vorschau rechnet jede Figur
// fuer sich; der Ruf ist nur eine Stimme, G_AddVoiceEvent ist gemeldet)
static thread_local int aiReloadCalloutTime[TEAM_NUM_TEAMS];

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
static cvar_t* const g_aiClipScale = &c_eins;             // KAMPF b1: "g_aiClipScale" "1" (g_main.cpp:968)
static cvar_t* const com_kotor = &c_null;                 // KAMPF b1: "com_kotor" "0" (g_main.cpp:1024) - PM_Weapon beim Thermaldetonator
static cvar_t* const g_saberAnimSpeed = &c_eins;          // "1" (g_main.cpp:844)
static cvar_t* const g_jkoeffects = &c_eins;              // KAMPF a4: "cg_outcastpusheffect" "1" (g_main.cpp:1070)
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
// KAMPF a: die Welt der Machtkraefte (Ziele, Sicht, Spuren) - Ruempfe nach den Zielen (unten).
bool machtSpur(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int pass, int maske);
int machtImKasten(const vec3_t mins, const vec3_t maxs, gentity_t** liste, int max);
bool machtSicht(const vec3_t a, const vec3_t b);
void freieSpur(trace_t* results, const vec3_t, const vec3_t, const vec3_t, const vec3_t end, int, int, int, int) {
    // Spuren laufen in der Scheibe nur gegen einen Gegner (PM_CheckStabDown, PM_CheckEnemyInBack ...),
    // den ein NPC ohne Feind nicht hat. Kommt doch eine: frei, und gemeldet.
    unerwartet("trace");
    *results = trace_t{};
    VectorCopy(end, results->endpos);
}
// KAMPF c2: die Opfer einer Klinge als Entities der Engine und was die Treffer nach aussen melden.
struct OpferEntity {
    gentity_t gent;
    gclient_t client;
    gNPC_t npc;
    const KampfOpfer* opfer = nullptr;
    std::string typ;
};
thread_local std::vector<OpferEntity>* t_opfer = nullptr;
thread_local KampfKlingeAusgabe* t_schwert = nullptr;
// G2API_GetSurfaceName: die Namen der Flaechen aus den Kollisionen der Spur (Entity, mModelIndex, mSurfaceIndex)
thread_local std::map<std::tuple<int, int, int>, std::string>* t_flaechen = nullptr;
// G2API_AddBolt: die Namen der Bolzen der Opfer (Nummer = kBolzenAb + Stelle)
constexpr int kBolzenAb = 5000;
thread_local std::vector<std::string> t_bolzen;
const KampfOpfer* opferVon(const CGhoul2Info* g, int* nummer = nullptr) {
    if (t_opfer == nullptr || g == nullptr) { return nullptr; }
    for (OpferEntity& o : *t_opfer) {
        const CGhoul2Info_v& v = o.gent.ghoul2;
        if (g == &v.info || (g >= &v.anbau[0] && g <= &v.anbau[3])) {
            if (nummer != nullptr) { *nummer = o.gent.s.number; }
            return o.opfer;
        }
    }
    return nullptr;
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
    static void trace(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int pass, int maske,
                      int = 0, int = 0) {
        // KAMPF a: die Spuren von ForceShootLightning beantwortet die Vorschau (KampfZiel::spurHand, KampfTaktEingabe::linie*);
        // KAMPF a3: die des Stosses die Welt der Vorschau (KampfTaktEingabe::weltSpur) und die Kaesten der Figuren.
        if (machtSpur(results, start, mins, maxs, end, pass, maske)) { return; }
        *results = trace_t{};
        VectorCopy(end, results->endpos);
    }
    // KAMPF a: SV_AreaEntities - die Entities, deren absmin/absmax den Kasten beruehren (ForceShootLightning).
    static int EntitiesInBox(const vec3_t mins, const vec3_t maxs, gentity_t** liste, int max) { return machtImKasten(mins, maxs, liste, max); }
    static qboolean inPVS(const vec3_t a, const vec3_t b) { return machtSicht(a, b) ? qtrue : qfalse; }
    // KAMPF a5: WP_ForcePowerStop, Fall FP_HEAL - geheilt ueber ein Drittel, die Wunden am Modell verschwinden (Gore). Wunden zeichnet
    // die Vorschau nicht (Treffer am Koerper sind Teil c): ohne Wunden aendert der Aufruf nichts.
    static void G2API_ClearSkinGore(CGhoul2Info_v&) {}
    // KAMPF b1: Bolzen am Modell fragt FireWeapon/CalcMuzzlePoint nur fuer AT-ST und Fahrzeuge (nicht erreichbar); die Muendung
    // eines NPCs schreibt cgame (renderInfo.muzzlePoint, KampfTaktEingabe::muendung). linkentity: kein Gitter der Welt.
    // KAMPF c2: die Bolzen eines Opfers (G_GetHitLocFromSurfName: Knie, Haende, Fuesse, die Kappen fuer das Abtrennen) - zur Zeit des
    // Serverbilds aus dem Skelett der Vorschau (KampfOpfer::bolzen): ORIGIN in Spalte 3, NEGATIVE_Y als -Spalte 1. Sonst (AT-ST,
    // Fahrzeuge) nicht erreichbar.
    template <typename L>
    static qboolean G2API_GetBoltMatrix(CGhoul2Info_v& g, int, int bolzen, mdxaBone_t* m, const vec3_t, const vec3_t, int, L, const vec3_t) {
        const KampfOpfer* o = opferVon(&g.info);
        const int i = bolzen - kBolzenAb;
        if (o == nullptr || !o->bolzen || i < 0 || i >= static_cast<int>(t_bolzen.size())) {
            unerwartet("G2API_GetBoltMatrix");
            return qfalse;
        }
        float ort[3];
        float negY[3];
        if (!o->bolzen(t_bolzen[static_cast<std::size_t>(i)], ort, negY)) {
            unerwartet("G2API_GetBoltMatrix");
            return qfalse;
        }
        *m = mdxaBone_t{};
        for (int r = 0; r < 3; ++r) {
            m->matrix[r][3] = ort[r];
            m->matrix[r][1] = -negY[r];
        }
        return qtrue;
    }
    // G2_API.cpp: ORIGIN und NEGATIVE_Y (die anderen Achsen liest G_GetHitLocFromSurfName nicht)
    static void G2API_GiveMeVectorFromMatrix(mdxaBone_t& m, int flags, vec3_t& v) {
        if (flags == ORIGIN) {
            for (int r = 0; r < 3; ++r) { v[r] = m.matrix[r][3]; }
        } else if (flags == NEGATIVE_Y) {
            for (int r = 0; r < 3; ++r) { v[r] = -m.matrix[r][1]; }
        } else {
            unerwartet("G2API_GiveMeVectorFromMatrix");
        }
    }
    // KAMPF c2: G2API_AddBolt - die Nummer eines Bolzens des Opfers, -1 wenn sein Modell ihn nicht hat
    static int G2API_AddBolt(CGhoul2Info* g, const char* name) {
        const KampfOpfer* o = opferVon(g);
        if (o == nullptr || !o->bolzen || name == nullptr) { return -1; }
        float ort[3];
        float negY[3];
        if (!o->bolzen(name, ort, negY)) { return -1; }
        for (std::size_t i = 0; i < t_bolzen.size(); ++i) {
            if (t_bolzen[i] == name) { return kBolzenAb + static_cast<int>(i); }
        }
        t_bolzen.emplace_back(name);
        return kBolzenAb + static_cast<int>(t_bolzen.size()) - 1;
    }
    // KAMPF c2: G2API_GetSurfaceName - der Name aus der Kollision der Spur (die Vorschau kennt die Flaechen der gezeichneten Modelle)
    static const char* G2API_GetSurfaceName(CGhoul2Info* g, int flaeche) {
        int nummer = -1;
        if (opferVon(g, &nummer) == nullptr || t_flaechen == nullptr) { return ""; }
        const auto it = t_flaechen->find({nummer, g->modell, flaeche});
        return it == t_flaechen->end() ? "" : it->second.c_str();
    }
    template <typename... T>
    static qboolean G2API_GetSurfaceRenderStatus(T&&...) { unerwartet("G2API_GetSurfaceRenderStatus"); return qfalse; }
    static void linkentity(gentity_t*) {}
    // timescale fuer den Spieler (FP_SPEED, FP_RAGE mit s.number 0) - eine Figur der Vorschau ist nie der Spieler.
    static void cvar_set(const char*, const char*) { unerwartet("cvar_set"); }
    // KAMPF a: gi.cvar mit Vorgabe (WP_LightningDrain liest g_lightningDrainRate "25", wp_saber.cpp:40916 ff.) - die
    // Vorschau kennt keine Einstellungen des Spielers: es gilt die Vorgabe.
    static cvar_t* cvar(const char* name, const char* wert, int) {
        static std::mutex sperre;
        static std::map<std::string, std::unique_ptr<cvar_t>> tafel;
        static std::map<std::string, std::string> texte;
        const std::lock_guard<std::mutex> l(sperre);
        auto& c = tafel[name];
        if (!c) {
            texte[name] = wert;
            c = std::make_unique<cvar_t>();
            c->string = texte[name].c_str();
            c->value = static_cast<float>(std::atof(wert));
            c->integer = std::atoi(wert);
        }
        return c.get();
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

// --- KAMPF c2: was WP_SaberDamageTrace fuer die Treffer am Koerper in Dateivariablen fuehrt (wp_saber.cpp:68-83 MD) -----
// Gesetzt von WP_SaberDamageAdd, gelesen von WP_SaberApplyDamageJKA; am Anfang jeder Klinge geleert. MAX_SABER_VICTIMS (8192)
// schneidet die Scheibe; Movie Duels fuehrt hit_loc, hitDismember und hitDismemberLoc teils je Entity-Nummer.
static thread_local int victimEntityNum[MAX_SABER_VICTIMS];
static thread_local float totalDmg[MAX_SABER_VICTIMS];
static thread_local vec3_t dmgDir[MAX_SABER_VICTIMS];
static thread_local vec3_t dmgNormal[MAX_SABER_VICTIMS];
static thread_local vec3_t dmgBladeVec[MAX_SABER_VICTIMS];
static thread_local vec3_t dmgSpot[MAX_SABER_VICTIMS];
static thread_local float dmgFraction[MAX_SABER_VICTIMS];
static thread_local int hit_loc[MAX_SABER_VICTIMS];
static thread_local qboolean hitDismember[MAX_SABER_VICTIMS];
static thread_local int hitDismemberLoc[MAX_SABER_VICTIMS];
static thread_local int numVictims = 0;
static const char* hit_blood_sparks = "sparks/blood_sparks";          // wp_saber.cpp:4616 MD
static const char* hit_blood_sparks_MD = "sparks/blood_sparks_MD";    // :4617
static const char* hit_blood_sparks_AMD = "sparks/blood_sparks_AMD";  // :4618
static const char* hit_saber_cut = "saber/saber_cut";                 // :4620
static const char* hit_saber_cut_MD = "saber/saber_cut_MD";           // :4621
static const char* hit_saber_cut_AMD = "saber/saber_cut_AMD";         // :4622
static const char* hit_saber_cut_droid = "saber/saber_cut_droid";     // :4623
static const char* hit_saber_touch_droid = "saber/saber_touch_droid"; // :4624
static cvar_t* const debug_subdivision = &c_null;               // "0" (g_main.cpp:838)
static cvar_t* const g_dismemberProbabilities = &c_eins;        // "1" (g_main.cpp:839)
static cvar_t* const g_saberDamageCapping = &c_eins;            // "1" (g_main.cpp:841)
static cvar_t c_zwei{"2", 2.0F, 2};
static cvar_t* const g_saberBreaking = &c_zwei;                 // "2" (g_main.cpp:834): NPCs mit brokenSaber1, nicht die Bosse
static cvar_t* const com_rend2 = &c_null;                       // "0" (g_main.cpp:1052) - waehlt nur die Art der Wunde am Modell
static cvar_t* const d_SaberactionInfo = &c_null;               // "0" (NPC.cpp:3025) - nur Meldungen

// --- KAMPF a (21.11.2026): Machtkraefte aus dem Skript ----------------------------------
// Was die Kraefte nach aussen melden (Klaenge, Effekte, Treffer am Ziel); die Vorschau spielt Klang und Effekt selbst.
namespace {
struct MachtMeldung {
    std::vector<KampfMachtKlang> klaenge;   // G_SoundOnEnt / G_Sound: Figur (s.number), Kanal, Datei
    std::vector<KampfMachtSchaden> schaden; // G_Damage: gemeldet (Treffer am Koerper sind Teil c, 2.6)
    std::vector<KampfMachtEffekt> effekte;  // G_PlayEffect
};
thread_local MachtMeldung* t_macht = nullptr;
// G_SoundIndex / G_EffectIndex: die Engine fuehrt Tafeln der Namen (CS_SOUNDS, CS_EFFECTS); hier je eine fuer alle
// Figuren, damit s.loopSound als Zahl im Zustand der Figur stehen kann (Kopien bleiben gueltig).
std::mutex g_tafelSperre;
std::vector<std::string> g_klangTafel{""};    // Nummer 0: kein Klang
std::vector<std::string> g_effektTafel{""};
int tafelNummer(std::vector<std::string>& t, const char* name) {
    if (name == nullptr || name[0] == 0) { return 0; }
    const std::lock_guard<std::mutex> sperre(g_tafelSperre);
    for (std::size_t i = 1; i < t.size(); ++i) {
        if (t[i] == name) { return static_cast<int>(i); }
    }
    t.emplace_back(name);
    return static_cast<int>(t.size() - 1);
}
std::string tafelName(const std::vector<std::string>& t, int nummer) {
    const std::lock_guard<std::mutex> sperre(g_tafelSperre);
    return (nummer > 0 && static_cast<std::size_t>(nummer) < t.size()) ? t[static_cast<std::size_t>(nummer)] : std::string();
}
// Die Ziele dieses Denkbilds (die anderen Figuren, KampfTaktEingabe::ziele) als Entities der Engine.
struct ZielEntity {
    gentity_t gent;
    gclient_t client;
    gNPC_t npc;
    const KampfZiel* ziel = nullptr;
    std::string typ;              // KAMPF a4: NPC_type (traegt den Text fuer gentity_t::NPC_type)
    bool schwertVorher = false;   // KAMPF a4: die Klinge brannte vor dem Denkbild
};
// KAMPF a4: die Nummer des Bolzens "cervical" an einem Ziel (G2API_AddBolt; nur zum Wiedererkennen in G_PlayEffect) und eine
// Marke fuer "NPC_UpdateAngles hat last_ucmd nicht beschrieben".
constexpr int kHalsBolzen = 4001;
// KAMPF a5: chestBolt "thoracic" und headBolt "*head_eyes" der Figur (G_SetG2PlayerModelInfo fuer ein Standard-Skelett,
// g_client.cpp:1681-1691 MD) - force/rage2 und force/heal2 an der Brust, misc/breath am Kopf.
constexpr int kBrustBolzen = 4002;
constexpr int kKopfBolzen = 4003;
constexpr int kKeinWinkel = 0x7fffffff;
thread_local std::vector<ZielEntity>* t_ziele = nullptr;
// WP_LightningDrain (wp_saber.cpp:40916-40955) fuehrt je Entity einen Rest und die Zeit der letzten Zahlung in
// funktionsstatischen Feldern - in der Vorschau gehoeren sie zur Figur (sonst haengt ein Plan an den vorher gerechneten).
struct BlitzZahlung {
    float rest = 0.0F;   // drain_acc[num]
    int zuletzt = 0;     // drain_last[num]
};
thread_local BlitzZahlung* t_blitzZahlung = nullptr;
thread_local const KampfTaktEingabe* t_eingabe = nullptr;
// KAMPF a4: welche Kraft gerade in WP_ForcePowerRun laeuft (-1: keine). Die Spuren von handLPoint beantwortet die Vorschau
// vorab nur fuer den Blitz (ForceShootLightning); ForceGrip und der Fall FP_GRIP fragen die Welt und die Kaesten der Figuren.
thread_local int t_kraftLauf = -1;
struct KraftLauf {
    int vorher;
    explicit KraftLauf(int kraft) : vorher(t_kraftLauf) { t_kraftLauf = kraft; }
    ~KraftLauf() { t_kraftLauf = vorher; }
    KraftLauf(const KraftLauf&) = delete;
    KraftLauf& operator=(const KraftLauf&) = delete;
};
std::string bolzenName(const gentity_t* g, int bolzen) {
    if (g == nullptr) { return std::string(); }
    if (bolzen == g->handLBolt) { return "*l_hand"; }
    if (bolzen == g->handRBolt) { return "*r_hand"; }
    if (bolzen == kHalsBolzen && g->cervicalBolt == kHalsBolzen) { return "cervical"; }   // KAMPF a4
    if (bolzen == kBrustBolzen && g->chestBolt == kBrustBolzen) { return "thoracic"; }    // KAMPF a5
    if (bolzen == kKopfBolzen && g->headBolt == kKopfBolzen) { return "*head_eyes"; }
    return std::string();
}
// Die Meldungen von ICARUS (Quake3Game()->DebugPrint) - hier still.
struct IGameInterface {
    enum { WL_ERROR = 1, WL_WARNING, WL_VERBOSE, WL_DEBUG };
    void DebugPrint(int, const char*, ...) {}
};
IGameInterface g_icarusMeldung;
}  // namespace
static IGameInterface* Quake3Game() { return &g_icarusMeldung; }
// g_utils.cpp: G_PlayEffect am Ort (EV_PLAY_EFFECT) - Movie Duels spielt beim Abwehren des Blitzes "saber/fizz" an der
// Klinge (wp_saber.cpp:38278 ff.). Im Klingenkontakt (Stufe 2) nicht erreichbar.
static void G_PlayEffect(int fx, const vec3_t org, const vec3_t dir) {
    // KAMPF c2: der Treffereffekt am Koerper (WP_SaberDamageEffects :4947, der Zweig takedamage :5981 MD)
    if (t_schwert != nullptr) {
        KampfSchwertEffekt e;
        e.datei = tafelName(g_effektTafel, fx);
        for (int i = 0; i < 3; ++i) {
            e.ort[i] = org[i];
            e.richtung[i] = dir[i];
        }
        t_schwert->effekte.push_back(std::move(e));
        return;
    }
    if (t_macht == nullptr) {
        unerwartet("G_PlayEffect");
        return;
    }
    KampfMachtEffekt e;
    e.datei = tafelName(g_effektTafel, fx);
    for (int i = 0; i < 3; ++i) {
        e.ort[i] = org[i];
        e.richtung[i] = dir[i];
    }
    t_macht->effekte.push_back(std::move(e));
}
static void G_PlayEffect(const char* name, const vec3_t org, const vec3_t dir) {
    if (t_macht == nullptr) {
        unerwartet("G_PlayEffect");
        return;
    }
    G_PlayEffect(tafelNummer(g_effektTafel, name), org, dir);
}
// cvars der Kraefte (g_main.cpp MD)
static cvar_t* const g_saberRestrictForce = &c_null;      // "0" (g_main.cpp:853)
// KAMPF a3 (G_Throw, ForceThrow_JKA): g_gravity "800" (g_main.cpp:791; gelesen wird nur, ob sie groesser 0 ist), g_knockback
// "1000" (g_main.cpp:795), g_sabermustreturn "0" (g_main.cpp:1050)
cvar_t c_achthundert{"800", 800.0F, 800};
cvar_t c_tausend{"1000", 1000.0F, 1000};
static cvar_t* const g_gravity = &c_achthundert;
static cvar_t* const g_knockback = &c_tausend;
static cvar_t* const g_SaberMustReturn = &c_null;
// cg_view.cpp: die Entity unter dem Fadenkreuz des Spielers - in der Zwischensequenz zielt niemand (ENTITYNUM_NONE). player
// (g_entities[0]) liest ForceThrow_JKA nur in Zweigen fuer Gegenstaende und den Spieler als Werfer.
static thread_local int g_crosshairEntNum = ENTITYNUM_NONE;
static thread_local gentity_t* player = nullptr;
static cvar_t* const g_DebugSaberCombat = &c_null;        // "0" (g_main.cpp:998)
static cvar_t* const g_lightningdamage = &c_null;         // "0" (g_main.cpp:1000)
static cvar_t* const d_combatinfo = &c_null;              // nur Meldungen
// wp_saber.cpp:33337-33343: der Stoss "Repulse" (Movie Duels) - je Entity; in diesem Teil nie ausgeloest.
static thread_local int repulseBlastTime[kEntities];
static thread_local int repulseRelightTime[kEntities];
static thread_local qboolean repulseHeld[kEntities];
static thread_local int repulseBlastCharge[kEntities];
static thread_local qboolean repulseSaberWasOn[kEntities];
static thread_local int repulseHoverEnd[kEntities];
// wp_saber.cpp:35595: die Opfer des Bogens der Kraefte je Entity - in diesem Teil nie gesetzt.
static thread_local int forceArcVictim[kEntities][FORCE_ARC_EXTRA];
// wp_saber.cpp:35596-35600 (KAMPF a4): Orte des Bogens - WP_ForceArcGrab/Hold kehren fuer NPCs vorher zurueck (WP_ForceArcUser).
static thread_local vec3_t forceArcHold[kEntities][FORCE_ARC_EXTRA];
static thread_local float forceArcYaw[kEntities][FORCE_ARC_EXTRA], forceArcPitch[kEntities][FORCE_ARC_EXTRA];
static thread_local float forceArcDist[kEntities][FORCE_ARC_EXTRA];
// NPC.cpp:851-854 (KAMPF a4): SaveNPCGlobals/RestoreNPCGlobals - der Griff dreht das Ziel mit NPC_UpdateAngles.
static thread_local gentity_t* saved_npc = nullptr;
static thread_local gNPC_t* saved_npc_info = nullptr;
static thread_local gclient_t* saved_client = nullptr;
static thread_local usercmd_t saved_ucmd;
// g_utils.cpp:259-285 (KAMPF a5): EV_STOP_EFFECT an einem Bolzen - WP_ForcePowerStop beendet force/rage2 (FP_RAGE) und
// WP_StopForceHealEffects force/heal2. Gemeldet als Effekt mit `stopp`; die Vorschau beendet damit die Schleife (cgame:
// CG_StopEffect -> theFxScheduler.StopEffect, die Schleifen dieses Effekts an diesem Bolzen enden).
static void G_StopEffect(int fx_id, int, int bolt_index, int entNum) {
    if (t_macht == nullptr) {
        unerwartet("G_StopEffect");
        return;
    }
    KampfMachtEffekt e;
    e.datei = tafelName(g_effektTafel, fx_id);
    e.figur = entNum;
    gentity_t* g = (entNum >= 0 && entNum < kEntities) ? t_feld[entNum] : nullptr;
    e.bolzen = bolzenName(g, bolt_index);
    e.stopp = true;
    t_macht->effekte.push_back(std::move(e));
}
static void G_StopEffect(const char* name, int model_index, int bolt_index, int entNum) {
    G_StopEffect(tafelNummer(g_effektTafel, name), model_index, bolt_index, entNum);
}
// cg_effects.cpp:980-1000 (KAMPF a5): ForceRage ruft cgame direkt (misc/breath.efx am headBolt, wp_saber.cpp:42542 MD) - fuer die
// Vorschau ein Effekt an diesem Bolzen wie G_PlayEffect, ohne Schleife (iLoopTime 0).
static void CG_PlayEffectBolted(const char* fx_name, const int, const int bolt_index, const int entNum, vec3_t origin,
                                const int i_loop_time = 0, const bool = false) {
    if (t_macht == nullptr) {
        unerwartet("CG_PlayEffectBolted");
        return;
    }
    KampfMachtEffekt e;
    e.datei = fx_name != nullptr ? fx_name : "";
    e.figur = entNum;
    gentity_t* g = (entNum >= 0 && entNum < kEntities) ? t_feld[entNum] : nullptr;
    e.bolzen = bolzenName(g, bolt_index);
    for (int i = 0; i < 3; ++i) { e.ort[i] = origin[i]; }
    e.dauer = i_loop_time;
    e.client = true;
    t_macht->effekte.push_back(std::move(e));
}
// q_math.c (flrand): min + (holdrand >> 17) * (max - min) / 32768 - der Wurf haengt wie Q_irand an Saat, Denkbild und Nummer.
static float Q_flrand(float min, float max) {
    const int w = Q_irand(0, 32767);
    return static_cast<float>(w) * (max - min) / 32768.0F + min;
}
static struct {
    int num_entities = kEntities;
} globals;
// q_shared.cpp (va): eine Zeichenkette nach Format, in einem von zwei Puffern.
static const char* va(const char* format, ...) {
    static thread_local char puffer[2][1024];
    static thread_local int welcher = 0;
    char* p = puffer[welcher];
    welcher = (welcher + 1) & 1;
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(p, sizeof(puffer[0]), format, ap);
    va_end(ap);
    return p;
}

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
// KAMPF b1: fuer eine Figur mit Schusswaffe gemerkt - ClientEvents ruft danach FireWeapon (g_active.cpp), cgame setzt
// muzzleFlashTime (CG_FireWeapon).
namespace {
thread_local int* t_feuerEreignis = nullptr;
}  // namespace
void PM_AddEvent(const int event) {
    if (t_feuerEreignis != nullptr && (event == EV_FIRE_WEAPON || event == EV_ALT_FIRE)) { *t_feuerEreignis = event; }
}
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
// KAMPF a: die Klaenge der Kraefte (ForceLightning: lightning2.wav bzw. lightning3.mp3 auf CHAN_BODY, wp_saber.cpp:38229 ff.)
void G_SoundOnEnt(const gentity_t* ent, const soundChannel_t channel, const char* sound_path) {
    if (t_macht != nullptr && ent != nullptr && sound_path != nullptr) {
        t_macht->klaenge.push_back({ent->s.number, static_cast<int>(channel), sound_path});
    }
}

// g_items.cpp:247 (Add_Ammo): Munition dazu, hoechstens ammoData[].max. KAMPF b1: WeaponThink fuellt nach, sobald weniger da ist als ein
// Schuss kostet (energyPerShot*10 bzw. altEnergyPerShot*5) - weit unter jedem Hoechstwert der weapons.dat.
void Add_Ammo(const gentity_t* ent, const int weapon, const int count) {
    if (ent == nullptr || ent->client == nullptr || weapon < 0 || weapon >= WP_NUM_WEAPONS) { return; }
    const int art = weaponData[weapon].ammoIndex;
    if (art >= 0 && art < 16) { ent->client->ps.ammo[art] += count; }
}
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
void WP_SaberReturn(const gentity_t*, gentity_t*) { unerwartet("WP_SaberReturn"); }
void WP_SaberDrop(const gentity_t*, gentity_t*) { unerwartet("WP_SaberDrop"); }
void G_ReflectMissile_JKA(gentity_t*, gentity_t*, vec3_t) { unerwartet("G_ReflectMissile_JKA"); }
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
// KAMPF a4: EV_WATER_CLEAR am Ziel, wenn der Griff es loslaesst (WP_ForcePowerStop, wp_saber.cpp:46349 MD): cgame spielt
// "*gasp.wav" aus dem Klangsatz der Figur auf CHAN_AUTO (cg_event.cpp, EV_WATER_CLEAR) - gemeldet wie ein Klang.
void G_AddEvent(gentity_t* ent, int event, int) {
    if (t_macht != nullptr && ent != nullptr && event == EV_WATER_CLEAR) { t_macht->klaenge.push_back({ent->s.number, CHAN_AUTO, "*gasp.wav"}); }
}
// NPC_combat.cpp:66 und :580: nach einer Parade wird der Angreifer zum Feind, wenn er nicht zum eigenen Team gehoert
// (WP_SaberParry, wp_saber.cpp:6925 ff.). In BS_CINEMATIC fuehrt die Vorschau keinen Feind (Feindwahl ist Stufe 4): gemeldet.
void G_ClearEnemy(gentity_t*) {}
void G_SetEnemy(gentity_t*, gentity_t*) {
    if (t_kontakt != nullptr) { t_kontakt->feindGesetzt = true; }
}

// --- KAMPF a: die Antworten der Umgebung fuer die Kraefte ------------------------------------
// g_utils.cpp:135 (G_FindConfigstringIndex mit CS_SOUNDS): die Nummer eines Klangs.
int G_SoundIndex(const char* name) { return tafelNummer(g_klangTafel, name); }
int G_EffectIndex(const char* name) { return tafelNummer(g_effektTafel, name); }
// g_utils.cpp (G_Sound): EV_GENERAL_SOUND am Ort der Entity - gemeldet (Treffer am Ziel).
void G_Sound(const gentity_t* ent, const int sound_index) {
    // KAMPF c2: WP_SaberHitSound am Angreifer
    if (t_schwert != nullptr) {
        t_schwert->klaenge.push_back(tafelName(g_klangTafel, sound_index));
        return;
    }
    if (t_macht != nullptr && ent != nullptr) { t_macht->klaenge.push_back({ent->s.number, 0, tafelName(g_klangTafel, sound_index)}); }
}
// g_combat.cpp:8845: der Schaden. Treffer am Koerper (Schmerz, Tod) sind Teil c (2.6) - hier nur gemeldet.
// KAMPF c2: der Schaden einer Klinge (WP_SaberApplyDamageJKA :3235) - als Auftrag gemeldet; G_Damage rechnet die Vorschau im Fixpunkt
// (hurtTodeBerechnen), wie bei den Geschossen.
void G_Damage(gentity_t* targ, gentity_t*, gentity_t*, const vec3_t dir, const vec3_t point, int damage, int dflags, int mod, int hitLoc) {
    if (t_schwert != nullptr && targ != nullptr && t_opfer != nullptr) {
        for (const OpferEntity& o : *t_opfer) {
            if (&o.gent != targ || o.opfer == nullptr) { continue; }
            KampfSchwertSchaden s;
            s.opfer = o.opfer->figur;
            for (int i = 0; i < 3; ++i) {
                s.richtung[i] = dir != nullptr ? dir[i] : 0.0F;
                s.punkt[i] = point != nullptr ? point[i] : 0.0F;
            }
            s.schaden = damage;
            s.dflags = dflags;
            s.trefferOrt = hitLoc;
            s.zerlegen = (dflags & DAMAGE_DISMEMBER) != 0;
            t_schwert->schaden.push_back(s);
            return;
        }
        unerwartet("G_Damage");
        return;
    }
    if (t_macht != nullptr && targ != nullptr) { t_macht->schaden.push_back({targ->s.number, damage, mod}); }
}
// KAMPF c2: die Wunde am Modell (cg_players.cpp:7934 / :8116 MD, Gore). Wunden zeichnet die Vorschau nicht: gezaehlt.
void CG_SaberDoWeaponHitMarks(const gclient_t*, const gentity_t*, gentity_t*, int, int, vec3_t, vec3_t, vec3_t, float) {
    if (t_schwert != nullptr) { ++t_schwert->marken; }
}
void CG_SaberDoWeaponHitMarks_Rend2(gclient_t*, gentity_t*, gentity_t*, int, int, vec3_t, vec3_t, vec3_t, vec3_t, float) {
    if (t_schwert != nullptr) { ++t_schwert->marken; }
}
// KAMPF c2: was nur ein geworfenes Schwert erreicht (thrown_saber ist im Kino nie gesetzt) - nicht erreichbar.
static void WP_SaberBodyNoCutThisHit(const gentity_t*) { unerwartet("WP_SaberBodyNoCutThisHit"); }
static qboolean WP_SaberThrowerIsYoda(const gentity_t*) {
    unerwartet("WP_SaberThrowerIsYoda");
    return qfalse;
}
static qboolean WP_SaberBodyCanStick(gentity_t*, gentity_t*) {
    unerwartet("WP_SaberBodyCanStick");
    return qfalse;
}
static void WP_SaberTryStickInBody(gentity_t*, gentity_t*, const vec3_t, const int) { unerwartet("WP_SaberTryStickInBody"); }
// KAMPF c2: wp_saber.cpp:49495 - Beskar (FL_SABERDAMAGE_RESIST): der Abpraller am Panzer ist Teil b3 (offen) - gemeldet.
void G_Beskar_Attack_Bounce(const gentity_t*, gentity_t*) { unerwartet("G_Beskar_Attack_Bounce"); }
// KAMPF c2: g_combat.cpp:2635 MD - merkt die Schnittlinie fuer das Abtrennen (saber slice); das Abtrennen bildet die Vorschau nicht nach.
void G_SaberSliceSetHit(const gentity_t*, const vec3_t, const vec3_t, const vec3_t) {}
// KAMPF c2: wp_saberLoad.cpp:3195 MD - ein Schwert, das am Griff getroffen zerbricht (.sab brokenSaber1). Nicht nachgebildet: gemeldet.
qboolean WP_BreakSaber(gentity_t* ent, const char*, const saberType_t) {
    if (ent != nullptr && ent->client != nullptr && ent->client->ps.saber[0].brokenSaber1 != nullptr) { unerwartet("WP_BreakSaber"); }
    return qfalse;
}
// KAMPF c2: wp_saberblocking.cpp:2361 MD - der Verschleiss der Schwerter (Movie Duels; WP_SaberBreakable woertlich aus der Scheibe):
// gemeldet, nicht nachgebildet (das Zerbrechen, WP_SaberWearBreak, STAT_SABER_BREAK_SAFE).
static void WP_SaberWearAdd(gentity_t*, const gentity_t*, float, const qboolean) { unerwartet("WP_SaberWearAdd"); }
// g_utils.cpp: G_PlayEffect an einem Bolzen (force/HBlockLightning an der Hand, wp_saber.cpp:38351 ff.).
void G_PlayEffect(int fx_id, int, int bolt_index, int entNum, const vec3_t origin, int i_loop_time, qboolean) {
    if (t_macht == nullptr) {
        unerwartet("G_PlayEffect");
        return;
    }
    KampfMachtEffekt e;
    e.datei = tafelName(g_effektTafel, fx_id);
    e.figur = entNum;
    gentity_t* g = (entNum >= 0 && entNum < kEntities) ? t_feld[entNum] : nullptr;
    e.bolzen = bolzenName(g, bolt_index);
    for (int i = 0; i < 3; ++i) { e.ort[i] = origin[i]; }
    e.dauer = i_loop_time;
    t_macht->effekte.push_back(std::move(e));
}
// wp_saber.cpp:40916-40955 (WP_LightningDrain): der Blitz kostet g_lightningDrainRate (Vorgabe "25") Punkte je Sekunde, mal
// `mult` (2 mit beiden Haenden) - woertlich bis auf die Felder drain_acc/drain_last, die hier zur Figur gehoeren.
static void WP_LightningDrain(const gentity_t* self, const forcePowers_t force_power, const int mult) {
    static cvar_t* g_lightningDrainRate = nullptr;
    if (!g_lightningDrainRate) { g_lightningDrainRate = gi.cvar("g_lightningDrainRate", "25", CVAR_ARCHIVE); }
    const int num = self->s.number;
    if (g_lightningDrainRate->value <= 0.0f || num < 0 || num >= MAX_GENTITIES || t_blitzZahlung == nullptr) {
        for (int i = 0; i < mult; i++) { WP_ForcePowerDrain(self, force_power, 0); }
        return;
    }
    BlitzZahlung& z = *t_blitzZahlung;
    int dt = level.time - z.zuletzt;
    if (dt == 0) { return; }   // already paid this frame
    if (dt < 0 || dt > 250) {
        dt = 50;   // first frame of a new lightning, or after a load: one game frame
    }
    z.zuletzt = level.time;
    z.rest += g_lightningDrainRate->value * static_cast<float>(mult) * static_cast<float>(dt) / 1000.0f;
    const int drain = static_cast<int>(z.rest);
    if (drain > 0) {
        z.rest -= static_cast<float>(drain);
        WP_ForcePowerDrain(self, force_power, drain);
    }
}
// AI_Jedi.cpp:4570: weicht ein Jedi der Linie des Blitzes aus (Stufe 1 und 2)? OFFEN: noch nicht geschnitten - gemeldet,
// und wie "weicht nicht aus".
qboolean jedi_dodge_evasion(gentity_t*, gentity_t*, trace_t*, int) {
    unerwartet("jedi_dodge_evasion");
    return qtrue;
}
// NPC_sounds.cpp:32: eine Stimme des Ziels (EV_ANGER1-3 nach dem Blitz, wp_saber.cpp:38978) - OFFEN: gemeldet, die Vorschau
// spielt die Stimmen der Figuren nicht aus dem Kampf.
void G_AddVoiceEvent(const gentity_t* self, const int event, const int) {
    if (t_macht != nullptr && self != nullptr) { t_macht->klaenge.push_back({self->s.number, -1, "voice:" + std::to_string(event)}); }
}
// g_combat.cpp:7483: nur ausserhalb der Kamera (wp_saber.cpp:38693 in_camera == qfalse).
void G_KnockOver(gentity_t*, gentity_t*, const vec3_t, const float, const qboolean) { unerwartet("G_KnockOver"); }
// AI_Jedi.cpp:1201: Tarnung des Ziels aufheben (wp_saber.cpp:38977) - die Vorschau kennt keine Tarnung der Figuren.
void player_Decloak(gentity_t*) {}
// Kraefte und Faelle, die in diesem Teil nicht aus dem Skript kommen (nur FP_LIGHTNING wird durchgereicht, kampfszene.cpp):
// NPC_reactions.cpp (KAMPF a4): ein NPC, den der Griff losliess, weckt die anderen (WP_ForcePowerStop) - die Feindwahl der KI
// ist Stufe 4; in BS_CINEMATIC reagiert keine Figur der Vorschau darauf.
void G_AngerAlert(const gentity_t*) {}
// KAMPF a4: was der Griff nur in Faellen tut, die eine Figur der Vorschau nicht erreicht.
// KAMPF b1: ChangeWeapon (NPC_combat.cpp:887 MD) ist geschnitten - NPC_Begin und Q3_SetAltFire rufen es (Boba Fett, Mandalorianer
// und Jango im Griff ebenso).
// --- KAMPF b1: was PM_Weapon und FireWeapon nur fuer andere Waffen (Teil b4), Nahkampf, den Spieler, Fahrzeuge oder AT-ST erreichen ---
static int PM_DoChargingAmmoUsage(int* amount) { unerwartet("PM_DoChargingAmmoUsage"); return 1; }
static void PM_WeaponWampa() { unerwartet("PM_WeaponWampa"); }
static void PM_TryGrab() { unerwartet("PM_TryGrab"); }
void PM_SetMeleeBlock() { unerwartet("PM_SetMeleeBlock"); }
static void PM_MeleeKickForConditions() { unerwartet("PM_MeleeKickForConditions"); }
void G_RemoveWeaponModels(gentity_t* ent) { unerwartet("G_RemoveWeaponModels"); }
void CG_OutOfAmmoChange() { unerwartet("CG_OutOfAmmoChange"); }
qboolean W_AccuracyLoggableWeapon(const int weapon, const qboolean alt_fire, const int mod) { unerwartet("W_AccuracyLoggableWeapon"); return qfalse; }
static void FireVehicleWeapon(gentity_t* ent, const qboolean alt_fire) { unerwartet("FireVehicleWeapon"); }
void WP_Concussion(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_Concussion"); }
void WP_FireBowcaster(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireBowcaster"); }
void WP_FireDEMP2(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireDEMP2"); }
void WP_FireFlechette(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireFlechette"); }
void WP_BotLaser(gentity_t* ent) { unerwartet("WP_BotLaser"); }
void WP_FireDisruptor(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireDisruptor"); }
void WP_ATSTMainFire(gentity_t* ent) { unerwartet("WP_ATSTMainFire"); }
void WP_FireDroidekaDualPistol(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireDroidekaDualPistol"); }
void WP_PlaceLaserTrap(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_PlaceLaserTrap"); }
void WP_EmplacedFire(gentity_t* ent) { unerwartet("WP_EmplacedFire"); }
void WP_ATSTSideFire(gentity_t* ent) { unerwartet("WP_ATSTSideFire"); }
void WP_FireDetPack(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireDetPack"); }
void WP_FireDroidekaFPPistolDuals(gentity_t* ent, const qboolean alt_fire, const qboolean second_pistol) { unerwartet("WP_FireDroidekaFPPistolDuals"); }
static void WP_FireScepter(gentity_t* ent) { unerwartet("WP_FireScepter"); }
void WP_FireZ6RotaryCannon(gentity_t* ent) { unerwartet("WP_FireZ6RotaryCannon"); }
void WP_ATSTSideAltFire(gentity_t* ent) { unerwartet("WP_ATSTSideAltFire"); }
void WP_FireRepeater(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireRepeater"); }
void WP_FireNoghriStick(gentity_t* ent) { unerwartet("WP_FireNoghriStick"); }
void WP_FireCloneCommando(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireCloneCommando"); }
void WP_FireCloneRifle(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireCloneRifle"); }
void WP_FireStunBaton(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireStunBaton"); }
void WP_FireBobaRifle(gentity_t* ent, qboolean alt_fire) { unerwartet("WP_FireBobaRifle"); }
void WP_FireFirstOrder(gentity_t* ent, qboolean alt_fire) { unerwartet("WP_FireFirstOrder"); }
void WP_FireRebelBlaster(gentity_t* ent, qboolean alt_fire) { unerwartet("WP_FireRebelBlaster"); }
void WP_FireRebelRifle(gentity_t* ent, qboolean alt_fire) { unerwartet("WP_FireRebelRifle"); }
void WP_FireJangoDualPistol(gentity_t* ent, qboolean alt_fire) { unerwartet("WP_FireJangoDualPistol"); }
void WP_FireWristPistol(gentity_t* ent, qboolean alt_fire) { unerwartet("WP_FireWristPistol"); }
void WP_Melee(gentity_t* ent) { unerwartet("WP_Melee"); }
void WP_FireRebelBlasterDuals(gentity_t* ent, qboolean alt_fire, qboolean second_pistol) { unerwartet("WP_FireRebelBlasterDuals"); }
void WP_FireJangoFPPistolDuals(gentity_t* ent, qboolean alt_fire, qboolean second_pistol) { unerwartet("WP_FireJangoFPPistolDuals"); }
void WP_FireJangoPistol(gentity_t* ent, qboolean alt_fire, qboolean second_pistol) { unerwartet("WP_FireJangoPistol"); }
void WP_FireTuskenRifle(gentity_t* ent) { unerwartet("WP_FireTuskenRifle"); }
void WP_FireRocket(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireRocket"); }
void WP_FireSBDPistol(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireSBDPistol"); }
void WP_FireClonePistol(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireClonePistol"); }
void WP_FireBryarPistol(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireBryarPistol"); }
void WP_FireReyPistol(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireReyPistol"); }
void WP_FireClonePistolDuals(gentity_t* ent, const qboolean alt_fire, const qboolean second_pistol) { unerwartet("WP_FireClonePistolDuals"); }
void WP_FireMandoClonePistolDuals(gentity_t* ent, const qboolean alt_fire, const qboolean second_pistol) { unerwartet("WP_FireMandoClonePistolDuals"); }
void WP_FireBryarPistolDuals(gentity_t* ent, const qboolean alt_fire, const qboolean second_pistol) { unerwartet("WP_FireBryarPistolDuals"); }
void WP_FireReyPistolDuals(gentity_t* ent, const qboolean alt_fire, const qboolean second_pistol) { unerwartet("WP_FireReyPistolDuals"); }
void WP_FireJawaPistol(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireJawaPistol"); }
gentity_t* WP_FireThermalDetonator(gentity_t* ent, const qboolean alt_fire) { unerwartet("WP_FireThermalDetonator"); return nullptr; }
// KAMPF b1: G_AIStartReload sucht Deckung nur mit Feind (ent->enemy, g_weapon.cpp:1745 MD) - in BS_CINEMATIC hat keine Figur einen.
int NPC_FindCombatPoint(const vec3_t, const vec3_t, vec3_t, int, float, int) { unerwartet("NPC_FindCombatPoint"); return -1; }
qboolean NPC_SetCombatPoint(const int) { unerwartet("NPC_SetCombatPoint"); return qfalse; }
void NPC_SetMoveGoal(const gentity_t*, vec3_t, int, qboolean, int, gentity_t*) { unerwartet("NPC_SetMoveGoal"); }
// AddSoundEvent (NPC_senses.cpp:806): FireWeapon meldet den Schuss nur fuer den Spieler (s.number == 0)
void AddSoundEvent(gentity_t*, vec3_t, float, alertEventLevel_e, qboolean, qboolean) { unerwartet("AddSoundEvent"); }
// G_CreateG2AttachedWeaponModel (wp_saber.cpp:758): PM_Weapon nur beim Thermaldetonator
void G_CreateG2AttachedWeaponModel(gentity_t*, const char*, const int, const int) { unerwartet("G_CreateG2AttachedWeaponModel"); }
// G_Spawn (g_utils.cpp:1084): ein freies Entity fuer das Geschoss (CreateMissile) - die Geschosse dieses Denkbilds stehen in
// t_geschosse; KampfSchuss traegt sie hinaus (G_RunMissile ist Teil b2).
namespace {
thread_local std::vector<gentity_t>* t_geschosse = nullptr;
}  // namespace
gentity_t* G_Spawn(void) {
    static thread_local gentity_t ersatz;
    if (t_geschosse == nullptr || t_geschosse->size() >= 16) {
        unerwartet("G_Spawn");
        ersatz = gentity_t{};
        return &ersatz;
    }
    t_geschosse->emplace_back();
    gentity_t& g = t_geschosse->back();
    g.s.number = kSchwertAb + 256 + static_cast<int>(t_geschosse->size());   // irgendeine Nummer ohne Figur
    g.classname = "noclass";
    g.inuse = qtrue;
    // KAMPF b2a: G_Spawn gibt einen genullten Platz (G_FreeEntity: memset, G_InitGentity) - die Vorgaben der Figur gelten nicht
    VectorClear(g.mins);
    VectorClear(g.maxs);
    g.health = 0;
    g.max_health = 0;
    g.takedamage = qfalse;
    g.clipmask = 0;
    return &g;
}
// wp_saber.cpp: ein gegriffener Jedi stoesst sich frei (wp_force_power_run, :47268) - nur wer Kraefte kennt (forcePowersKnown)
// und FP_PUSH hat; dann stoesst das Ziel selbst (ForceThrow mit dem Ziel als Werfer) - das braucht das Ziel als eigene Figur.
void WP_ForceForceThrow(gentity_t*) { unerwartet("WP_ForceForceThrow"); }
// NPC_utils.cpp: der Spieler als Ziel schaut zum Werfer (wp_saber.cpp:47408) - den Blick des Spielers zeigt eine Zwischensequenz nicht.
void NPC_SetLookTarget(const gentity_t*, int, int) {}
// g_combat.cpp: nur "Boss" Kyle wirft den Gegriffenen weg (wp_saber.cpp:47505-47535).
void G_Knockdown(gentity_t*, gentity_t*, const vec3_t, float, qboolean) { unerwartet("G_Knockdown"); }
void Boba_StopFlameThrower(const gentity_t*) { unerwartet("Boba_StopFlameThrower"); }
void Boba_EndWristMissile(const gentity_t*, const int) { unerwartet("Boba_EndWristMissile"); }
void Boba_FireWristMissile(gentity_t*, const int) { unerwartet("Boba_FireWristMissile"); }
void Mando_DoFlameThrower(gentity_t*) { unerwartet("Mando_DoFlameThrower"); }
qboolean rosh_twin_near_by(const gentity_t*) {
    unerwartet("rosh_twin_near_by");
    return qfalse;
}
void Cmd_UseProjection_f(gentity_t*) { unerwartet("Cmd_UseProjection_f"); }
void CG_PlayerLockedWeaponSpeech(const int) { unerwartet("CG_PlayerLockedWeaponSpeech"); }
void BG_ReduceSaberMishapLevel(playerState_t*) { unerwartet("BG_ReduceSaberMishapLevel"); }
// Im Kameramodus und in BS_CINEMATIC ist g_SerenityJediEngineMode 0 (G_SetSJEModeScope): die Fassungen _MD und _AMD
// laufen nicht.
static void ForceLightningDamage_MD(gentity_t*, gentity_t*, vec3_t, const float, const float, vec3_t) { unerwartet("ForceLightningDamage_MD"); }
static void ForceLightningDamage_AMD(gentity_t*, gentity_t*, vec3_t, const float, const float, vec3_t) { unerwartet("ForceLightningDamage_AMD"); }
void ForceSpeed(gentity_t*, int) { unerwartet("ForceSpeed"); }
static void ForceSpeedDash(gentity_t*) { unerwartet("ForceSpeedDash"); }
static void ForceSpeedHop(gentity_t*) { unerwartet("ForceSpeedHop"); }
static void ForceDrain(gentity_t*, const qboolean) { unerwartet("ForceDrain"); }
qboolean ForceDrain2(gentity_t*) {
    unerwartet("ForceDrain2");
    return qtrue;
}
void ForceProtect(gentity_t*) { unerwartet("ForceProtect"); }
void ForceAbsorb(gentity_t*) { unerwartet("ForceAbsorb"); }
void ForceTelepathy(gentity_t*) { unerwartet("ForceTelepathy"); }
// --- KAMPF a3: was der Stoss (ForceThrow_JKA, WP_ForceKnockdown) an Stellen ruft, die keine Figur betreffen ---
// Geschuetze, Gegenstaende, Tueren, Geschosse und Hazard Trooper sind keine Ziele der Vorschau (sie gibt die Figuren der
// Szene): gemeldet.
void WP_KnockdownTurret(gentity_t*) { unerwartet("WP_KnockdownTurret"); }
void WP_DropWeapon(gentity_t*, vec3_t) { unerwartet("WP_DropWeapon"); }
static void WP_ForceThrowHazardTrooper(gentity_t*, gentity_t*, const qboolean) { unerwartet("WP_ForceThrowHazardTrooper"); }
void GEntity_UseFunc(gentity_t*, gentity_t*, gentity_t*) { unerwartet("GEntity_UseFunc"); }
void JET_FlyStart(gentity_t*) { unerwartet("JET_FlyStart"); }   // ForceJump mit Raketenrucksack (NPC_utils.cpp)
// NPC_senses.cpp (KAMPF a4): ein Sichtereignis fuer die KI anderer NPCs (der Griff, wp_saber.cpp:47427 MD) - in BS_CINEMATIC
// reagiert keine Figur der Vorschau darauf (Feindwahl ist Stufe 4).
void AddSightEvent(gentity_t*, vec3_t, float, alertEventLevel_e, float) {}
void G_ReflectMissileAuto(gentity_t*, gentity_t*, vec3_t) { unerwartet("G_ReflectMissileAuto"); }
void G_ReflectMissileNPC(gentity_t*, gentity_t*, vec3_t) { unerwartet("G_ReflectMissileNPC"); }
void G_MissileBouncedoffSaber(gentity_t*, gentity_t*, vec3_t) { unerwartet("G_MissileBouncedoffSaber"); }
// g_vehicles.cpp:309-317: ohne Fahrzeug (G_IsRidingVehicle gibt nullptr) kehrt sie sofort zurueck - Reiter rechnet die
// Vorschau nicht (kampfszene.cpp).
void G_KnockOffVehicle(gentity_t*, const gentity_t*, const qboolean) {}
// AI_BobaFett.cpp:309 ff.: nur CLASS_BOBAFETT rettet sich aus dem Niederwurf - fuer ihn gemeldet.
qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t*, const vec3_t, qboolean) {
    if (self->client->NPC_class != CLASS_BOBAFETT) { return qfalse; }
    unerwartet("Boba_StopKnockdown");
    return qfalse;
}
// g_functions.cpp:355 (die Schmerzfunktion des Ziels, NPC_Pain): WP_ForceKnockdown ruft sie mit Schaden 0 und MOD_MELEE -
// gemeldet wie G_Damage (Treffer am Koerper sind Teil c); den Schmerz ersetzt im selben Aufruf die Animation des Niederwurfs.
void GEntity_PainFunc(gentity_t* self, gentity_t*, gentity_t*, const vec3_t, int damage, int mod, int) {
    if (t_macht != nullptr) { t_macht->schaden.push_back({self->s.number, damage, mod}); }
}
void ForceGrasp(gentity_t*) { unerwartet("ForceGrasp"); }
void ForceThrow_MD(gentity_t*, qboolean, qboolean) { unerwartet("ForceThrow_MD"); }
void ForceRepulse(gentity_t*, qboolean, qboolean) { unerwartet("ForceRepulse"); }
void ForceJediRepulse(gentity_t*) { unerwartet("ForceJediRepulse"); }
void ForceDeadlySight(gentity_t*) { unerwartet("ForceDeadlySight"); }
void ForceLightningStrike(gentity_t*) { unerwartet("ForceLightningStrike"); }
void ForceProjection(gentity_t*) { unerwartet("ForceProjection"); }
void ForceDarkStasis(gentity_t*) { unerwartet("ForceDarkStasis"); }
void ForceDestruction(gentity_t*) { unerwartet("ForceDestruction"); }
void ForceBlast(gentity_t*) { unerwartet("ForceBlast"); }
void ForceStasis(gentity_t*) { unerwartet("ForceStasis"); }
static void ForceRepulseThrow(gentity_t*, int, qboolean) { unerwartet("ForceRepulseThrow"); }
void G_SoundIndexOnEnt(const gentity_t*, const soundChannel_t, const int) { unerwartet("G_SoundIndexOnEnt"); }
// wp_saber.cpp:47020 (wp_force_power_run): je laufender Kraft ein Fall. Woertlich eingebunden sind die Faelle der Kraefte,
// die das Skript in diesem Teil ausloest; ein anderer Fall meldet sich.
// KAMPF b1: ClientEvents nach dem Pmove (g_active.cpp:2424-2479 MD) - die Faelle EV_FIRE_WEAPON / EV_ALT_FIRE woertlich (die oertliche
// Variable `fired` zaehlt nur ausserhalb von FINAL_BUILD).
static void clientEventsFeuer(gentity_t* ent, int event) {
    qboolean fired = qfalse;
    (void)fired;
    switch (event) {
#define KAMPF_SCHEIBE_ABSCHNITT_feuerFall
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_feuerFall
    default:
        break;
    }
}
static void wp_force_power_run(gentity_t* self, forcePowers_t force_power, usercmd_t* cmd) {
    // KAMPF a4: die oertlichen Variablen der Quelle (wp_saber.cpp:47022-47026), die der Fall FP_GRIP braucht (a5: FP_RAGE speed)
    float speed = 0.0f, new_speed = 0.0f;
    gentity_t* grip_ent = nullptr;
    vec3_t angles, dir, grip_org, grip_ent_org;
    float dist = 0.0f;
    const KraftLauf lauf(static_cast<int>(force_power));
    switch ((int)force_power) {
#define KAMPF_SCHEIBE_ABSCHNITT_blitzLauf
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_blitzLauf
#define KAMPF_SCHEIBE_ABSCHNITT_griffLauf
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_griffLauf
#define KAMPF_SCHEIBE_ABSCHNITT_rageLauf
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_rageLauf
#define KAMPF_SCHEIBE_ABSCHNITT_heilLauf
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_heilLauf
#define KAMPF_SCHEIBE_ABSCHNITT_zugLauf
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_zugLauf
    default:
        unerwartet("wp_force_power_run");
        break;
    }
}
// --- die Welt der Kraefte (die Antworten liegen in KampfTaktEingabe::ziele und linie*) ----------
namespace {
bool fastGleich(const vec3_t a, const float* b) {
    return std::fabs(a[0] - b[0]) < 0.01F && std::fabs(a[1] - b[1]) < 0.01F && std::fabs(a[2] - b[2]) < 0.01F;
}
void zielMitte(const gentity_t& g, vec3_t mitte) {
    vec3_t groesse;
    VectorSubtract(g.absmax, g.absmin, groesse);
    VectorMA(g.absmin, 0.5F, groesse, mitte);
}
const ZielEntity* zielMitMitte(const vec3_t p) {
    if (t_ziele == nullptr) { return nullptr; }
    for (const ZielEntity& z : *t_ziele) {
        vec3_t m;
        zielMitte(z.gent, m);
        if (fastGleich(m, p)) { return &z; }
    }
    return nullptr;
}
// (die Ruempfe zu den Vorausdeklarationen vor GameImport - im selben namenlosen Namensraum)
// KAMPF a3: ein Kasten (mins/maxs) von start nach end gegen den Kasten einer Figur (absmin/absmax): der Bruchteil des
// Eintritts, innen: der Anfang liegt schon darin (dann gilt 0; endInnen: auch das Ende).
float kastenSchnitt(const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, const gentity_t& g, bool& innen,
                    bool& endInnen) {
    float t0 = 0.0F;
    float t1 = 1.0F;
    innen = true;
    endInnen = true;
    for (int i = 0; i < 3; ++i) {
        const float lo = g.absmin[i] - maxs[i];
        const float hi = g.absmax[i] - mins[i];
        if (start[i] < lo || start[i] > hi) { innen = false; }
        if (end[i] < lo || end[i] > hi) { endInnen = false; }
        const float d = end[i] - start[i];
        if (std::fabs(d) < 1.0e-9F) {
            if (start[i] < lo || start[i] > hi) { return -1.0F; }
            continue;
        }
        float a = (lo - start[i]) / d;
        float b = (hi - start[i]) / d;
        if (a > b) { std::swap(a, b); }
        t0 = std::max(t0, a);
        t1 = std::min(t1, b);
        if (t0 > t1) { return -1.0F; }
    }
    return t0 <= 1.0F ? t0 : -1.0F;
}
// KAMPF a3: jede andere Spur in der Machtphase (ForceThrow_JKA, G_CheckForLedge) - die Welt fragt die Vorschau
// (KampfTaktEingabe::weltSpur), die Figuren (Werfer und Ziele, CONTENTS_BODY bzw. CONTENTS_CORPSE) stehen hier.
void weltSpurMitFiguren(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int pass,
                        int maske) {
    static const vec3_t kNull{0.0F, 0.0F, 0.0F};
    const float* lo = mins != nullptr ? mins : kNull;
    const float* hi = maxs != nullptr ? maxs : kNull;
    *results = trace_t{};
    float bruch = 1.0F;
    if (t_eingabe->weltSpur) {
        const KampfSpur w = t_eingabe->weltSpur(start, lo, hi, end, maske);
        bruch = w.fraction;
        results->startsolid = w.startsolid ? qtrue : qfalse;
        results->allsolid = w.allsolid ? qtrue : qfalse;
        if (w.fraction < 1.0F || w.startsolid) { results->entityNum = ENTITYNUM_WORLD; }
    }
    const auto figur = [&](const gentity_t* g) {
        if (g == nullptr || g->s.number == pass || (g->contents & maske) == 0) { return; }
        bool innen = false;
        bool endInnen = false;
        const float f = kastenSchnitt(start, end, lo, hi, *g, innen, endInnen);
        if (innen) {
            results->startsolid = qtrue;
            if (endInnen) {
                results->allsolid = qtrue;
                bruch = 0.0F;
                results->entityNum = g->s.number;
            }
            return;
        }
        if (f >= 0.0F && f < bruch) {
            bruch = f;
            results->entityNum = g->s.number;
        }
    };
    figur(NPC);
    if (t_ziele != nullptr) {
        for (const ZielEntity& z : *t_ziele) { figur(&z.gent); }
    }
    results->fraction = bruch;
    for (int i = 0; i < 3; ++i) { results->endpos[i] = start[i] + bruch * (end[i] - start[i]); }
}
bool machtSpur(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int pass, int maske) {
    if (t_eingabe == nullptr) { return false; }
    if (!t_eingabe->lageDa || !fastGleich(start, t_eingabe->handL) || t_kraftLauf != FP_LIGHTNING) {
        weltSpurMitFiguren(results, start, mins, maxs, end, pass, maske);
        return true;
    }
    *results = trace_t{};
    if (const ZielEntity* z = zielMitMitte(end)) {
        VectorCopy(end, results->endpos);
        if (z->ziel->spurHand >= 0) {
            results->fraction = 0.5F;
            results->entityNum = z->ziel->spurHand;
        }
        return true;
    }
    if (t_eingabe->linieEntity >= 0) {
        results->fraction = 0.5F;
        results->entityNum = t_eingabe->linieEntity;
        VectorCopy(t_eingabe->linieEnde, results->endpos);
    } else {
        VectorCopy(end, results->endpos);
    }
    return true;
}
int machtImKasten(const vec3_t mins, const vec3_t maxs, gentity_t** liste, int max) {
    int n = 0;
    const auto dazu = [&](gentity_t* g) {
        if (g == nullptr || n >= max) { return; }
        for (int i = 0; i < 3; ++i) {
            if (g->absmin[i] > maxs[i] || g->absmax[i] < mins[i]) { return; }
        }
        liste[n++] = g;
    };
    if (t_eingabe != nullptr && t_ziele != nullptr) {
        if (NPC != nullptr) { dazu(NPC); }
        for (ZielEntity& z : *t_ziele) { dazu(&z.gent); }
    } else {
        unerwartet("EntitiesInBox");
    }
    return n;
}
bool machtSicht(const vec3_t a, const vec3_t b) {
    // ForceShootLightning: inPVS( Mitte des Ziels, handLPoint ) - vorab beantwortet (KampfZiel::sichtHand)
    if (t_eingabe != nullptr && fastGleich(b, t_eingabe->handL)) {
        if (const ZielEntity* z = zielMitMitte(a)) { return z->ziel->sichtHand; }
    }
    // KAMPF a3: ForceThrow_JKA fragt inPVS( Mitte des Ziels, eyePoint ) - die Welt der Vorschau
    if (t_eingabe != nullptr) { return !t_eingabe->weltSicht || t_eingabe->weltSicht(a, b); }
    unerwartet("inPVS");
    return true;
}
// KAMPF a3: CQuake3GameInterface::Set, Fall SET_FORCE_PUSH_FAKE (Q3_Interface.cpp:10210-10228) woertlich - im Kameramodus
// ist g_SerenityJediEngineMode 0 (G_SetSJEModeScope), dann ForceThrow_JKA.
void skriptStossFake(int entID) {
    enum { SET_FORCE_PUSH_FAKE = 1 };
    gentity_t* ent = &g_entities[entID];
    switch (SET_FORCE_PUSH_FAKE) {
#define KAMPF_SCHEIBE_ABSCHNITT_stossFake
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_stossFake
    default:
        break;
    }
    (void)ent;
}
}  // namespace

// --- Stufe 2: die Entscheidung des Servers nach einem Klingenkontakt -----------------
// Der klassische WP_SaberDamageTrace (wp_saber.cpp:8312; im Kameramodus und mit g_SerenityJediEngineMode 0 laeuft
// dieser, :12933 ff.) ohne seine Spuren - die rechnet saberkontakt.cpp (klingenSpur, schadensSpur) und reicht das
// Ergebnis herein (saberHitFraction, saberHitEntity, sabersCrossed, saberHitLocation, saberHitNormal). Zwei Stuecke
// der Funktion sind woertlich eingebunden: "schaden" (:8394-8778) bestimmt ent_power_level und base_damage wie vor
// den Spuren, "mano" (:8945 ff.) entscheidet Abpraller, Ablenkung, Parade, Knockaway, gebrochene Parade und Sperre.
// Die oertlichen Variablen heissen wie in der Quelle (:8314-8318).
// KAMPF c2: broken_parry geht danach an WP_SaberApplyDamageJKA derselben Klinge (KampfFigur::klinge) - gemerkt auch bei einem return
// mitten im Stueck.
namespace {
struct BruchMerken {
    const qboolean& gebrochen;
    qboolean* aus;
    ~BruchMerken() {
        if (aus != nullptr) { *aus = gebrochen; }
    }
};
}  // namespace
static void kontaktEntscheiden(gentity_t* ent, int saberNum, int bladeNum, qboolean* gebrochenAus = nullptr) {
    vec3_t mp1, mp2, md1, md2;
    float base_damage = 0.0F;
    int base_d_flags = 0;
    qboolean saber_hit_wall = qfalse;
    qboolean broken_parry = qfalse;
    const BruchMerken merken{broken_parry, gebrochenAus};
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

// --- KAMPF c2: eine Klinge in ihrer Runde - der Schaden an den Koerpern ---------------
// Der klassische WP_SaberDamageTrace (wp_saber.cpp:8312 MD) ohne die Spuren (saberkontakt.cpp) und ohne die Entscheidung
// (kontaktEntscheiden): die Dateivariablen leeren (:8319-8335), das Stueck "schaden" (:8394-8778: base_damage, base_d_flags - es kehrt
// vor den Spuren zurueck, wenn die Klinge nichts tut), je Spur, die einen Koerper nahm, der Zweig "if (hitEnt->takedamage)" von
// WP_SaberDamageForTrace (:5791-6007: WP_SaberDamageEffects bzw. ohne Netz WP_SaberDamageAdd) und am Ende "anwenden" (:9697-9708:
// WP_SaberApplyDamageJKA, WP_SaberHitSound). Die oertlichen Variablen heissen wie in der Quelle (:5410-5424, :8314-8318).
// mitSpuren false: nur bis zum Ende des Stuecks "schaden" (erreicht: die Spuren laufen).
static void klingeRechnen(gentity_t* ent, int saberNum, int bladeNum, const KampfKlingeEingabe& e, bool mitSpuren, bool& erreicht,
                          float& baseDamageAus, int& baseDFlagsAus) {
    erreicht = false;
    vec3_t mp1, mp2, md1, md2;
    float base_damage = 0.0F;
    int base_d_flags = 0;
    qboolean saber_hit_wall = qfalse;
    qboolean broken_parry = e.gebrochen ? qtrue : qfalse;
    for (int& ven : victimEntityNum) { ven = ENTITYNUM_NONE; }
    std::memset(totalDmg, 0, sizeof totalDmg);
    std::memset(dmgDir, 0, sizeof dmgDir);
    std::memset(dmgNormal, 0, sizeof dmgNormal);
    std::memset(dmgSpot, 0, sizeof dmgSpot);
    std::memset(dmgFraction, 0, sizeof dmgFraction);
    std::memset(hit_loc, HL_NONE, sizeof hit_loc);
    std::memset(hitDismemberLoc, HL_NONE, sizeof hitDismemberLoc);
    std::memset(hitDismember, qfalse, sizeof hitDismember);
    std::memset(dmgBladeVec, 0, sizeof dmgBladeVec);   // nicht in der Quelle geleert: WP_SaberDamageAdd setzt es nur, wenn es leer ist
    numVictims = 0;
    // Was die Spuren ergaben (saberkontakt.cpp) - WP_SaberApplyDamageJKA liest saberHitFraction
    saberHitFraction = e.hitFraction;
    g_saberNoEffects = e.keineEffekte ? qtrue : qfalse;
    g_noClashFlare = e.keinBlitz ? qtrue : qfalse;
#define KAMPF_SCHEIBE_ABSCHNITT_schaden
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_schaden
    erreicht = true;
    baseDamageAus = base_damage;
    baseDFlagsAus = base_d_flags;
    (void)mp1;
    (void)mp2;
    (void)md1;
    (void)md2;
    (void)saber_hit_wall;
    if (!mitSpuren) { return; }
    const auto nummerVonFigur = [&e](int figur) {
        for (const KampfOpfer& o : e.opfer) {
            if (o.figur == figur) { return o.nummer; }
        }
        return static_cast<int>(ENTITYNUM_NONE);
    };
    for (const SaberKoerperTreffer& spur : e.spuren) {
        trace_t tr;
        tr.allsolid = spur.allsolid ? qtrue : qfalse;
        tr.startsolid = spur.startsolid ? qtrue : qfalse;
        tr.fraction = spur.fraction;
        tr.entityNum = nummerVonFigur(spur.opfer);
        for (int i = 0; i < 3; ++i) { tr.endpos[i] = spur.endpos[i]; }
        int z = 0;
        for (const SaberKoerperKollision& k : spur.kollisionen) {
            if (z >= MAX_G2_COLLISIONS) { break; }
            CCollisionRecord& c = tr.G2CollisionMap[z++];
            c.mDistance = k.abstand;
            c.mEntityNum = nummerVonFigur(k.figur);
            c.mModelIndex = k.modell;
            c.mSurfaceIndex = k.flaeche;
            c.mFlags = k.vorn ? G2_FRONTFACE : G2_BACKFACE;
            for (int i = 0; i < 3; ++i) {
                c.mCollisionPosition[i] = k.punkt[i];
                c.mCollisionNormal[i] = k.normale[i];
            }
            if (t_flaechen != nullptr) { (*t_flaechen)[{c.mEntityNum, k.modell, k.flaeche}] = k.flaechenName; }
        }
        gentity_t* attacker = ent;
        gentity_t* hitEnt = &g_entities[tr.entityNum];
        vec3_t start;
        vec3_t end2;
        vec3_t blade_dir;
        for (int i = 0; i < 3; ++i) {
            start[i] = spur.start[i];
            end2[i] = spur.ende[i];
            blade_dir[i] = spur.klingenRichtung[i];
        }
        // dmg dieses Aufrufs: base_damage * 4 (die Klinge stand), base_damage, tip_dmg_mod * base_damage (:8789, :8799, :8884, :8937)
        float dmg = spur.dmgFaktor == 1.0F ? base_damage : (spur.dmgFaktor == 4.0F ? base_damage * 4 : spur.dmgFaktor * base_damage);
        // no_ghoul ist in allen vier Aufrufen qfalse; ohne Netz gilt "hitEnt->ghoul2.size() == 0 || hitEnt->ghoul2[0].mModel == 0"
        const qboolean no_ghoul = qfalse;
        const saberType_t saber_type = ent->client->ps.saber[saberNum].type;
        (void)no_ghoul;
#define KAMPF_SCHEIBE_ABSCHNITT_koerper
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_koerper
        (void)dmg;
    }
#define KAMPF_SCHEIBE_ABSCHNITT_anwenden
#include "kampf_md_scheibe.inc"
#undef KAMPF_SCHEIBE_ABSCHNITT_anwenden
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
const std::unordered_map<std::string, int>& kraftTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kKraftNamen);
    return m;
}
const std::unordered_map<std::string, int>& waffenTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kWaffenNamen);
    return m;
}
// KAMPF b1: der Name einer Waffe (wp_* aus kWaffenNamen), leer wenn unbekannt
std::string waffenName(int nummer) {
    for (const auto& e : kWaffenNamen) {
        if (e.wert == nummer) { return e.name; }
    }
    return "";
}
// KAMPF b1: weaponData[waffe] aus dem Block der weapons.dat (WP_ParseParms, g_weaponLoad.cpp MD): die Schaeden beginnen bei
// defaultDamage/defaultAltDamage; was gelesen wird, pruefen WPN_AmmoType (AMMO_NONE..AMMO_MAX-1), WPN_FireTime/WPN_AltFireTime
// (0..10000), WPN_EnergyPerShot/WPN_AltEnergyPerShot (0..1000) - ein Wert ausserhalb bleibt ungelesen. Schluessel klein.
void waffenDatenSetzen(int waffe, const std::map<std::string, std::string>& d, weaponData_t& w) {
    w = weaponData_t{};
    if (waffe >= 0 && waffe < static_cast<int>(sizeof(defaultDamage) / sizeof(defaultDamage[0]))) { w.damage = defaultDamage[waffe]; }
    if (waffe >= 0 && waffe < static_cast<int>(sizeof(defaultAltDamage) / sizeof(defaultAltDamage[0]))) { w.altDamage = defaultAltDamage[waffe]; }
    const auto zahl = [&d](const char* k, int lo, int hi, int& ziel) {
        const auto it = d.find(k);
        if (it == d.end()) { return; }
        const int v = std::atoi(it->second.c_str());
        if (v >= lo && v <= hi) { ziel = v; }
    };
    zahl("ammotype", AMMO_NONE, AMMO_MAX - 1, w.ammoIndex);
    zahl("firetime", 0, 10000, w.fireTime);
    zahl("altfiretime", 0, 10000, w.altFireTime);
    zahl("energypershot", 0, 1000, w.energyPerShot);
    zahl("altenergypershot", 0, 1000, w.altEnergyPerShot);
    zahl("damage", -1000000, 1000000, w.damage);
    zahl("altdamage", -1000000, 1000000, w.altDamage);
    const auto text = [&d](const char* k, char* ziel, std::size_t n) {
        const auto it = d.find(k);
        if (it == d.end() || n == 0) { return; }
        std::snprintf(ziel, n, "%s", it->second.c_str());
    };
    text("weaponmodel", w.weaponMdl, sizeof(w.weaponMdl));
    text("altweaponmodel", w.altweaponMdl, sizeof(w.altweaponMdl));
    text("chargesound", w.chargeSnd, sizeof(w.chargeSnd));
    text("altchargesound", w.altChargeSnd, sizeof(w.altChargeSnd));
}
const std::unordered_map<std::string, int>& teamTafel() {
    static const std::unordered_map<std::string, int> m = tafelVon(kTeamNamen);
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

thread_local animFileSet_t t_animSatz[64];   // [0] die Figur, [1] der Gegner im Kontakt, ab [2] die Ziele einer Kraft (KAMPF a)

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
                // KAMPF a: loopFrames nur fuer Figuren mit Kraeften - der Saber-Kampf (Stufe 1, 2) rechnet wie bisher ohne
                if (w.macht) { a.loopFrames = static_cast<signed char>(std::clamp(m.schleife, -1, 127)); }
            }
        }
        anims_ = std::move(tafel);
        playerState_t& ps = client_.ps;
        ps.clientNum = nummer_;
        ps.weapon = w.waffe.empty() ? WP_SABER : nummerVon(waffenTafel(), w.waffe, WP_SABER);
        ps.weaponstate = WEAPON_READY;
        ps.saberMove = LS_READY;
        ps.saberAnimLevel = w.stil;
        ps.forcePowerLevel[FP_SABER_OFFENSE] = w.saberAngriff;
        ps.forcePowerLevel[FP_SABER_DEFENSE] = w.saberAbwehr;
        ps.forcePower = w.machtPunkte;
        ps.stats[STAT_HEALTH] = w.gesundheit;
        ps.stats[STAT_MAX_HEALTH] = w.maxGesundheit;   // KAMPF a5: NPC_ParseParms "health" (NPC_stats.cpp) - ForceHeal liest sie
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
            // KAMPF c2: WP_SaberParseParms (wp_saberLoad.cpp) - hitSound1..3 / hit2Sound1..3 (G_SoundIndex), hitPersonEffect(2) und
            // hitOtherEffect(2) (G_EffectIndex), damageScale(2), knockbackScale(2), noIdleEffect(2), noDismemberment(2), noClashFlare(2)
            const SaberKontaktWerte& kw = k.kontakt;
            for (int i = 0; i < 3; ++i) {
                const std::string& h1 = kw.trefferKlang[static_cast<std::size_t>(i)];
                const std::string& h2 = kw.trefferKlang2[static_cast<std::size_t>(i)];
                if (!h1.empty()) { si.hitSound[i] = G_SoundIndex(h1.c_str()); }
                if (!h2.empty()) { si.hit2Sound[i] = G_SoundIndex(h2.c_str()); }
            }
            if (!kw.personEffekt.empty()) { si.hitPersonEffect = G_EffectIndex(kw.personEffekt.c_str()); }
            if (!kw.personEffekt2.empty()) { si.hitPersonEffect2 = G_EffectIndex(kw.personEffekt2.c_str()); }
            if (!kw.andereEffekt.empty()) { si.hitOtherEffect = G_EffectIndex(kw.andereEffekt.c_str()); }
            if (!kw.andereEffekt2.empty()) { si.hitOtherEffect2 = G_EffectIndex(kw.andereEffekt2.c_str()); }
            si.damageScale = kw.schadenSkala;
            si.damageScale2 = kw.schadenSkala2;
            si.knockbackScale = kw.rueckstossSkala;
            si.knockbackScale2 = kw.rueckstossSkala2;
            if (kw.keinLeerlauf) { si.saberFlags2 |= SFL2_NO_IDLE_EFFECT; }
            if (kw.keinLeerlauf2) { si.saberFlags2 |= SFL2_NO_IDLE_EFFECT2; }
            if (kw.keinZerlegen) { si.saberFlags2 |= SFL2_NO_DISMEMBERMENT; }
            if (kw.keinZerlegen2) { si.saberFlags2 |= SFL2_NO_DISMEMBERMENT2; }
            if (kw.keinBlitz) { si.saberFlags2 |= SFL2_NO_CLASH_FLARE; }
            if (kw.keinBlitz2) { si.saberFlags2 |= SFL2_NO_CLASH_FLARE2; }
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
        client_.NPC_class = static_cast<class_t>(nummerVon(klassenTafel(), w.klasse, CLASS_NONE));
        client_.animationstyle =
            nummerVon(animStilTafel(), w.animStil.empty() ? std::string("CS_DEFAULT") : w.animStil, CS_DEFAULT);
        npc_.rank = rangVon(w.rang);
        npc_.behaviorState = BS_CINEMATIC;
        gent_.s.number = nummer_;
        gent_.s.weapon = ps.weapon;
        gent_.health = w.gesundheit;
        // KAMPF a5: die Bolzen eines Standard-Skeletts (G_SetG2PlayerModelInfo, g_client.cpp:1681-1691 MD)
        gent_.chestBolt = kBrustBolzen;
        gent_.headBolt = kKopfBolzen;
        // KAMPF a: die Kraefte der .npc (NPC_ParseParms, NPC_stats.cpp:4040-4065 MD) und WP_InitForcePowers (NPC_spawn.cpp:591)
        for (const auto& [name, stufe] : w.kraefte) {
            const int fp = nummerVon(kraftTafel(), name, -1);
            if (fp < 0 || fp >= NUM_FORCE_POWERS) { continue; }
            const int n = std::clamp(stufe, 0, 5);
            if (n != 0) {
                ps.forcePowersKnown |= 1 << fp;
            } else {
                ps.forcePowersKnown &= ~(1 << fp);
            }
            ps.forcePowerLevel[fp] = n;
        }
        if (w.kraefte.find("FP_SABER_OFFENSE") == w.kraefte.end()) { ps.forcePowerLevel[FP_SABER_OFFENSE] = w.saberAngriff; }
        if (w.kraefte.find("FP_SABER_DEFENSE") == w.kraefte.end()) { ps.forcePowerLevel[FP_SABER_DEFENSE] = w.saberAbwehr; }
        macht_ = w.macht;
        kaempft_ = w.kaempft;
        // KAMPF b1: eine Schusswaffe - weaponData[] wie WP_LoadWeaponParms sie aus der weapons.dat setzt, die Munition wie
        // NPC_SetWeapons (100), die Hoehen wie NPC_ParseParms (ViewHeightFix)
        schiesst_ = w.schiesst && ps.weapon != WP_SABER && ps.weapon != WP_NONE;
        if (schiesst_) {
            waffenDatenSetzen(ps.weapon, w.waffenDaten, waffe_);
            client_.standheight = static_cast<int>(w.standHoehe);
            client_.crouchheight = static_cast<int>(w.hockHoehe);
            if (waffe_.ammoIndex >= 0 && waffe_.ammoIndex < 16) { ps.ammo[waffe_.ammoIndex] = 100; }
            gent_.contents = CONTENTS_BODY;   // NPC_Begin
        }
        if (macht_ && ps.forcePowersKnown != 0) {
            ps.forcePowerMax = 100;   // FORCE_POWER_MAX
            ps.forcePowerRegenRate = 100;
            ps.forcePower = ps.forcePowerMax;
        }
    }
    // Kopie fuer Zwischenstaende (der zweite Parameter unterscheidet sie vom geloeschten Kopierkonstruktor der Basis).
    Figur(const Figur& o, int)
        : regeln_(o.regeln_), saat_(o.saat_), animStilAn_(o.animStilAn_), nummer_(o.nummer_), anims_(o.anims_), client_(o.client_), npc_(o.npc_),
          gent_(o.gent_), timer_(o.timer_), schwung_(o.schwung_), killZeit_(o.killZeit_), erster_(o.erster_),
          beineVomZug_(o.beineVomZug_), beineEin_(o.beineEin_), macht_(o.macht_), blitzZahlung_(o.blitzZahlung_), kaempft_(o.kaempft_), zielAnims_(o.zielAnims_),
          schiesst_(o.schiesst_), waffe_(o.waffe_), waffeBegonnen_(o.waffeBegonnen_), schussAnim_(o.schussAnim_), gebrochen_(o.gebrochen_) {}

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
    // KAMPF c2: PM_SaberInAttack( ps.saberMove ) (wp_saber.cpp:8823 MD)
    [[nodiscard]] bool imSchlag() const override { return PM_SaberInAttack(client_.ps.saberMove) != qfalse; }
    [[nodiscard]] int saberZug() const override { return client_.ps.saberMove; }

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
        qboolean gebrochen = qfalse;
        kontaktEntscheiden(&gent_, e.schwert, e.klinge, &gebrochen);
        gebrochen_ = gebrochen;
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

    [[nodiscard]] bool letzteParadeGebrochen() const override { return gebrochen_ != qfalse; }

    // KAMPF c2: eine Klinge in der Runde dieser Figur (klingeRechnen). Die Opfer werden Entities der Engine mit ihren Nummern; die Wuerfe
    // (Q_irand in WP_SaberApplyDamageJKA und WP_SaberHitSound, Q_flrand in G_Dismemberable) liegen in einem eigenen Nummernbereich des
    // Serverbilds.
    void klinge(const KampfKlingeEingabe& e, KampfKlingeAusgabe& a) override {
        a = KampfKlingeAusgabe{};
        KampfTaktAusgabe hilf;
        std::vector<KnochenStart> starts;
        t_lauf = Lauf{&hilf, saat_, e.zeit, 2000 + 100 * e.schwert + 10 * e.klinge, &timer_};
        t_starts = &starts;
        gent_.client = &client_;
        gent_.NPC = &npc_;
        t_feld[nummer_] = &gent_;
        t_leeresEntity = gentity_t{};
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
        t_spskill.integer = e.schwierigkeit;
        t_spskill.value = static_cast<float>(e.schwierigkeit);
        t_sjeMode.integer = 0;   // G_SetSJEModeScope: im Kameramodus und in BS_CINEMATIC (g_active.cpp:12154)
        t_sjeMode.value = 0.0F;
        std::vector<OpferEntity> opfer(std::min<std::size_t>(e.opfer.size(), 60));
        std::map<std::tuple<int, int, int>, std::string> flaechen;
        t_opfer = &opfer;
        t_flaechen = &flaechen;
        t_schwert = &a;
        t_bolzen.clear();
        for (std::size_t i = 0; i < opfer.size(); ++i) {
            const KampfOpfer& k = e.opfer[i];
            OpferEntity& o = opfer[i];
            o.opfer = &k;
            gentity_t& g = o.gent;
            gclient_t& c = o.client;
            const int nr = std::clamp(k.nummer, 0, kFigurenMax - 1);
            if (nr == nummer_) { continue; }
            g.s.number = nr;
            c.ps.clientNum = nr;
            g.client = &c;
            g.NPC = nr != 0 ? &o.npc : nullptr;
            g.health = k.gesundheit;
            c.ps.stats[STAT_HEALTH] = k.gesundheit;
            g.takedamage = qtrue;   // NPC_Begin bzw. ClientSpawn
            for (int j = 0; j < 3; ++j) {
                g.currentOrigin[j] = k.ort[j];
                g.currentAngles[j] = k.winkel[j];
                c.ps.viewangles[j] = k.winkel[j];
                c.renderInfo.torsoPoint[j] = k.rumpfOrt[j];
                c.renderInfo.torsoAngles[j] = k.rumpfWinkel[j];
            }
            VectorAdd(g.currentOrigin, g.mins, g.absmin);
            VectorAdd(g.currentOrigin, g.maxs, g.absmax);
            c.ps.weapon = k.waffe.empty() ? WP_NONE : nummerVon(waffenTafel(), k.waffe, WP_NONE);
            g.s.weapon = c.ps.weapon;
            c.ps.dualSabers = k.zweiSchwerter ? qtrue : qfalse;
            c.ps.saber[0].brokenSaber1 = k.schwertBrechbar ? "brokenSaber1" : nullptr;
            if (k.saberZug >= 0) { c.ps.saberMove = k.saberZug; }
            c.NPC_class = static_cast<class_t>(nummerVon(klassenTafel(), k.klasse, CLASS_NONE));
            c.playerTeam = nummerVon(teamTafel(), k.team, TEAM_FREE);
            if (k.boss) { o.npc.aiFlags |= NPCAI_BOSS_CHARACTER; }
            if (k.schadenFest) { g.flags |= FL_SABERDAMAGE_RESIST; }
            o.typ = k.npcTyp;
            g.NPC_type = o.typ.empty() ? nullptr : o.typ.data();
            c.dismemberProbHead = k.zerlegen[0];
            c.dismemberProbArms = k.zerlegen[1];
            c.dismemberProbHands = k.zerlegen[2];
            c.dismemberProbWaist = k.zerlegen[3];
            c.dismemberProbLegs = k.zerlegen[4];
            g.ghoul2.leer = !k.netz;
            g.ghoul2.info.mModel = k.netz ? 1 : 0;
            t_feld[nr] = &g;
        }
        // G_SetG2PlayerModelInfo (g_client.cpp MD): die Bolzen, die G_GetHitLocFromSurfName liest
        for (OpferEntity& o : opfer) {
            if (o.gent.client == nullptr) { continue; }
            o.gent.kneeLBolt = GameImport::G2API_AddBolt(&o.gent.ghoul2[0], "*hips_l_knee");
            o.gent.kneeRBolt = GameImport::G2API_AddBolt(&o.gent.ghoul2[0], "*hips_r_knee");
            o.gent.handLBolt = GameImport::G2API_AddBolt(&o.gent.ghoul2[0], "*l_hand");
            o.gent.handRBolt = GameImport::G2API_AddBolt(&o.gent.ghoul2[0], "*r_hand");
            o.gent.footLBolt = GameImport::G2API_AddBolt(&o.gent.ghoul2[0], "*l_leg_foot");
            o.gent.footRBolt = GameImport::G2API_AddBolt(&o.gent.ghoul2[0], "*r_leg_foot");
        }
        t_spurErlaubt = true;   // die Spur "push enemies away" im Stueck "schaden" antwortet frei (wie im Kontakt)
        bool erreicht = false;
        klingeRechnen(&gent_, e.schwert, e.klinge, e, !e.spuren.empty(), erreicht, a.baseDamage, a.baseDFlags);
        a.spuren = erreicht;
        t_spurErlaubt = false;
        a.unerwartet = hilf.unerwartet;
        a.wuerfe = hilf.wuerfe;
        for (const OpferEntity& o : opfer) {
            if (o.gent.client != nullptr) { t_feld[o.gent.s.number] = nullptr; }
        }
        t_feld[nummer_] = nullptr;
        t_opfer = nullptr;
        t_flaechen = nullptr;
        t_schwert = nullptr;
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
        // KAMPF a: ein Feld ohne Figur ist fuer die Kraefte die Welt (g_entities[ENTITYNUM_WORLD]: kein client, takedamage
        // qfalse) - die Linie des Blitzes kann sie treffen (ForceShootLightning, ForceLightningDamage prueft takedamage).
        if (macht_) {
            t_leeresEntity.takedamage = qfalse;
            t_leeresEntity.s.number = ENTITYNUM_WORLD;
        }
        // --- KAMPF a: was das Skript seit dem letzten Denkbild an Kraeften setzte (am Ende von NPC_Think, ICARUS) ---
        if (macht_) {
            for (const KampfMachtBefehl& b : e.macht) {
                const int fp = nummerVon(kraftTafel(), b.kraft, -1);
                if (fp < 0) { continue; }
                if (b.stufe) {
                    Q3_SetForcePowerLevel(nummer_, fp, b.wert);                     // Q3_Interface.cpp:3930
                } else {
                    Q3_SetForcePower(nummer_, fp, b.wert != 0 ? qtrue : qfalse);   // Q3_Interface.cpp:5986
                }
            }
            if (e.lageDa) {
                for (int i = 0; i < 3; ++i) {
                    gent_.currentOrigin[i] = e.ort[i];
                    gent_.currentAngles[i] = e.winkel[i];
                    ps.viewangles[i] = e.winkel[i];
                    client_.renderInfo.handLPoint[i] = e.handL[i];
                    client_.renderInfo.handRPoint[i] = e.handR[i];
                    client_.renderInfo.eyePoint[i] = e.auge[i];
                }
                VectorAdd(gent_.currentOrigin, gent_.mins, gent_.absmin);
                VectorAdd(gent_.currentOrigin, gent_.maxs, gent_.absmax);
                VectorCopy(e.geschw, ps.velocity);   // KAMPF a3
            }
            client_.playerTeam = e.team.empty() ? TEAM_FREE : nummerVon(teamTafel(), e.team, TEAM_FREE);
            gent_.contents = CONTENTS_BODY;   // NPC_Begin (KAMPF a3: die Spuren der Ziele treffen auch den Werfer)
        }
        // --- KAMPF b1: die Schusswaffe - weaponData[ps.weapon] dieser Figur, NPC_Begin ruft ChangeWeapon (NPC_spawn.cpp:2038), dann die
        // Befehle des Skripts aus dem Denkbild davor (ICARUS am Ende von NPC_Think), und was cgame und der Server von der Figur wissen ---
        if (schiesst_) {
            weaponData[ps.weapon] = waffe_;
            if (!waffeBegonnen_) {
                ChangeWeapon(&gent_, ps.weapon);
                waffeBegonnen_ = true;
            }
            for (const KampfWaffenBefehl& b : e.waffeBefehle) {
                if (b.befehl == "ALT_FIRE") {
                    Q3_SetAltFire(nummer_, b.wert != 0 ? qtrue : qfalse);   // Q3_Interface.cpp:5392
                } else if (b.befehl == "SHOT_SPACING") {
                    Q3_SetShotSpacing(nummer_, b.wert);                      // Q3_Interface.cpp:3839
                }
            }
            if (e.lageDa && !macht_) {
                for (int i = 0; i < 3; ++i) {
                    gent_.currentOrigin[i] = e.ort[i];
                    gent_.currentAngles[i] = e.winkel[i];
                    ps.viewangles[i] = e.winkel[i];
                    client_.renderInfo.eyePoint[i] = e.auge[i];
                }
                VectorAdd(gent_.currentOrigin, gent_.mins, gent_.absmin);
                VectorAdd(gent_.currentOrigin, gent_.maxs, gent_.absmax);
            }
            if (e.muendungDa) {
                VectorCopy(e.muendung, client_.renderInfo.muzzlePoint);
                VectorCopy(e.muendungRichtung, client_.renderInfo.muzzleDir);
                client_.renderInfo.mPCalcTime = e.zeit;   // cg.time des letzten Clientbilds vor diesem Serverbild
            }
        }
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
        // KAMPF b1: bei einer Schusswaffe setzen ChangeWeapon und SET_SHOT_SPACING burstSpacing (oben)
        if (!schiesst_) { npc_.burstSpacing = e.schussAbstand >= 0 ? e.schussAbstand : 0; }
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
        } else if (schiesst_ && !(ucmd.buttons & BUTTON_ATTACK) && gent_.attackDebounceTime > level.time &&
                   (ps.weapon == WP_BRYAR_PISTOL || ps.weapon == WP_SBD_BLASTER || ps.weapon == WP_JAWA)) {
            NPC_SetAnim(&gent_, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);   // KAMPF b1: NPC.cpp:2629-2643 MD
        }
        // KAMPF b1: NPC_ApplyScriptFlags (NPC.cpp:963-966 MD): SCF_ALT_FIRE macht aus dem Feuern das Alt-Feuer
        if (npc_.scriptFlags & SCF_ALT_FIRE && ucmd.buttons & BUTTON_ATTACK) { ucmd.buttons |= BUTTON_ALT_ATTACK; }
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
        // --- KAMPF a: ClientThink_real -> WP_ForcePowersUpdate vor dem Pmove (g_active.cpp:5238) ---
        const int stossVorher = ps.powerups[PW_FORCE_PUSH];   // KAMPF a3: vor WP_ForcePowersUpdate (ForceThrow aus SET_FORCE_PUSH)
        std::vector<ZielEntity> ziele;
        MachtMeldung meldung;
        std::size_t machtAb = starts.size();
        if (macht_) {
            zieleAufbauen(e, ziele);
            // KAMPF a3: player (g_entities[0]) - ForceThrow_JKA liest an einer Stelle player statt self
            // (PM_KnockDownAnim(player->client->ps.legsAnim), wp_saber.cpp:26969 ff.). Ist der Spieler unter den Zielen, ist er es; sonst
            // steht er, wie ClientSpawn ihn setzt (BOTH_STAND1).
            static thread_local gclient_t spielerClient;
            static thread_local gentity_t spielerVorgabe;
            spielerClient = gclient_t{};
            spielerClient.ps.legsAnim = BOTH_STAND1;
            spielerClient.ps.torsoAnim = BOTH_STAND1;
            spielerVorgabe = gentity_t{};
            spielerVorgabe.client = &spielerClient;
            player = &spielerVorgabe;
            for (ZielEntity& z : ziele) {
                if (z.gent.s.number == 0) { player = &z.gent; }
            }
            t_ziele = &ziele;
            t_eingabe = &e;
            t_macht = &meldung;
            t_blitzZahlung = &blitzZahlung_;
            WP_ForcePowersUpdate(&gent_, &ucmd);
            pmove.cmd = ucmd;
        }
        const bool phase = macht_ && machtPhase();
        PM_DropTimers();
        int feuerEreignis = 0;   // KAMPF b1
        MachtMeldung schussMeldung;
        if (schiesst_) {
            // KAMPF b1: PM_Weapon, Zweig der Schusswaffen (bg_pmove.cpp:31836 ff. MD); ein NPC hat seinen eigenen Takt (ShootThink).
            // PM_TorsoAnimation laeuft nicht: den Oberkoerper ohne Schuss zeichnet die Vorschau. Klaenge (Nachladen) und Effekte meldet
            // die Umgebung wie bei den Kraeften.
            if (!macht_) { t_macht = &schussMeldung; }
            t_feuerEreignis = &feuerEreignis;
            PM_Weapon();
            t_feuerEreignis = nullptr;
            if (feuerEreignis != 0) { schussAnim_ = ps.torsoAnim; }
        } else if (kaempft_) {
            PM_WeaponLightsaber();   // PM_Weapon: beim Schwert nur das (bg_pmove.cpp:31858-31877)
            PM_TorsoAnimation();
        } else if (phase) {
            // Ohne Kampf gehoert der Oberkoerper der Vorschau (pmanim) - nur in der Machtphase rechnet ihn die Scheibe
            // (PM_TorsoAnimation haelt die Machtanimationen: bg_panimate.cpp:5639, :5724).
            if (ps.weapon == WP_SABER) { PM_WeaponLightsaber(); }
            PM_TorsoAnimation();
        }
        // --- KAMPF b1: ClientEvents nach dem Pmove (g_active.cpp:2424-2479): EV_FIRE_WEAPON / EV_ALT_FIRE -> FireWeapon ---
        if (feuerEreignis != 0) {
            std::vector<gentity_t> geschosse;
            geschosse.reserve(16);
            t_geschosse = &geschosse;
            const KampfTaktEingabe* eingabeVorher = t_eingabe;
            t_eingabe = &e;   // die Spuren (WP_TraceSetStart) gegen die Welt der Vorschau
            clientEventsFeuer(&gent_, feuerEreignis);
            t_eingabe = eingabeVorher;
            t_geschosse = nullptr;
            for (const gentity_t& g : geschosse) {
                KampfSchuss k;
                k.waffe = waffenName(g.s.weapon);
                k.klasse = g.classname != nullptr ? g.classname : "";
                k.alt = g.alt_fire != qfalse;
                k.bahn = g.s.pos.trType;
                k.bahnZeit = g.s.pos.trTime;
                VectorCopy(g.s.pos.trBase, k.ort);
                VectorCopy(g.s.pos.trDelta, k.geschw);
                k.lebtBis = g.nextthink;
                k.schaden = g.damage;
                k.art = g.methodOfDeath;
                k.abpraller = g.bounceCount;
                k.maske = g.clipmask;
                VectorCopy(g.mins, k.mins);   // KAMPF b2a: was G_RunMissile und G_MissileImpact noch lesen
                VectorCopy(g.maxs, k.maxs);
                k.dflags = g.dflags;
                k.splashSchaden = g.splashDamage;
                k.splashWeite = g.splashRadius;
                k.flags = g.s.eFlags;
                k.besitzer = g.owner != nullptr ? g.owner->s.number : g.s.number;
                a.schuesse.push_back(std::move(k));
            }
            a.feuerEreignis = feuerEreignis == EV_ALT_FIRE ? 2 : 1;
        }
        if (schiesst_ && !macht_) {
            a.machtKlaenge = std::move(schussMeldung.klaenge);
            a.schaden = std::move(schussMeldung.schaden);
            a.machtEffekte = std::move(schussMeldung.effekte);
            t_macht = nullptr;
        }
        a.schussPhase = schiesst_ && schussAnim_ >= 0 && ps.torsoAnim == schussAnim_ && ps.torsoAnimTimer > 0;
        // --- KAMPF a3: ICARUS am Ende von NPC_Think, nach ClientThink (NPC.cpp): Befehle, die sofort wirken ---
        if (macht_) {
            for (const KampfMachtBefehl& b : e.machtSofort) {
                if (b.kraft == "PUSH_FAKE") { skriptStossFake(nummer_); }
            }
            a.stossBis = ps.powerups[PW_FORCE_PUSH] != stossVorher ? ps.powerups[PW_FORCE_PUSH] : 0;
        }
        if (macht_) {
            zieleMelden(ziele, starts, a);
            a.machtKlaenge = std::move(meldung.klaenge);
            a.schaden = std::move(meldung.schaden);
            a.machtEffekte = std::move(meldung.effekte);
            a.schleife = tafelName(g_klangTafel, gent_.s.loopSound);
            a.machtPhase = machtPhase();
            a.blitz = blitzArt();
            // KAMPF a4: der Griff (WP_CheckForcedPowers haelt BUTTON_FORCEGRIP; FP_GRIP aktiv mit forceGripEntityNum)
            a.griff = (client_.ps.forcePowersActive & (1 << FP_GRIP)) != 0 ? 2 : (client_.ps.forcePowersForced & (1 << FP_GRIP)) != 0 ? 1 : 0;
            a.griffZiel = a.griff == 2 ? client_.ps.forceGripEntityNum : -1;
            a.wut = (client_.ps.forcePowersActive & (1 << FP_RAGE)) != 0;      // KAMPF a5
            a.heilen = (client_.ps.forcePowersActive & (1 << FP_HEAL)) != 0;
            t_ziele = nullptr;
            t_eingabe = nullptr;
            t_macht = nullptr;
            player = nullptr;
            t_blitzZahlung = nullptr;
            for (const ZielEntity& z : ziele) {
                if (z.gent.s.number != nummer_) { t_feld[z.gent.s.number] = nullptr; }
            }
            if (!a.machtPhase && !phase) { machtAb = starts.size(); }
        } else {
            machtAb = starts.size();
        }
        pm = nullptr;
        t_feld[nummer_] = nullptr;
        NPC = nullptr;
        NPCInfo = nullptr;
        client = nullptr;
        killZeit_ = Next_Kill_Attack_Move_Check[nummer_];
        // --- was dabei neu begann (die Ziele melden ihre Starts in zieleMelden) ---
        for (std::size_t si = 0; si < starts.size(); ++si) {
            const KnochenStart& s = starts[si];
            if (s.knochen > 1 || s.info != &gent_.ghoul2.info) { continue; }   // Motion laeuft mit dem Oberkoerper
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
            st.macht = si >= machtAb;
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
    // KAMPF a: die Machtphase (KampfTaktAusgabe::machtPhase) - eine Kraft laeuft, das Skript haelt eine, oder eine
    // Machtanimation laeuft noch mit Timer (PM_TorsoAnimation kehrt dann zurueck, bg_panimate.cpp:5724-5728).
    [[nodiscard]] bool machtPhase() const {
        const playerState_t& ps = client_.ps;
        return ps.forcePowersActive != 0 || ps.forcePowersForced != 0 || (ps.torsoAnimTimer > 0 && PM_ForceAnim(ps.torsoAnim));
    }
    // cg_players.cpp:18329-18386 MD: wie cgame den Blitz zeichnet (KampfTaktAusgabe::blitz) - mit den Fassungen der
    // Animationsstile (_GALEN, _PAL).
    [[nodiscard]] int blitzArt() const {
        const playerState_t& ps = client_.ps;
        if (!(ps.forcePowersActive & 1 << FP_LIGHTNING)) { return 0; }
        if (ps.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2) {
            const int t = ps.torsoAnim;
            if ((t == BOTH_FORCE_2HANDEDLIGHTNING || t == BOTH_FORCE_2HANDEDLIGHTNING_GALEN || t == BOTH_FORCE_2HANDEDLIGHTNING_PAL) ||
                (t == BOTH_FORCE_2HANDEDLIGHTNING_START || t == BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN ||
                 t == BOTH_FORCE_2HANDEDLIGHTNING_START_PAL) ||
                (t == BOTH_FORCE_2HANDEDLIGHTNING_HOLD || t == BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN ||
                 t == BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL) ||
                (t == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE || t == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN ||
                 t == BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL)) {
                return 3;
            }
            return 2;
        }
        return 1;
    }
    // KAMPF a: die anderen Figuren dieses Denkbilds als Entities der Engine (Ziele einer Kraft).
    void zieleAufbauen(const KampfTaktEingabe& e, std::vector<ZielEntity>& ziele) {
        ziele.clear();
        ziele.resize(std::min<std::size_t>(e.ziele.size(), 60));
        for (std::size_t i = 0; i < ziele.size(); ++i) {
            const KampfZiel& k = e.ziele[i];
            ZielEntity& z = ziele[i];
            z.ziel = &k;
            gentity_t& g = z.gent;
            gclient_t& c = z.client;
            playerState_t& zps = c.ps;
            const int nr = std::clamp(k.nummer, 0, kFigurenMax - 1);
            g.s.number = nr;
            zps.clientNum = nr;
            g.client = &c;
            g.NPC = nr != 0 ? &z.npc : nullptr;
            g.health = k.gesundheit;
            zps.stats[STAT_HEALTH] = k.gesundheit;
            g.takedamage = qtrue;   // NPC_Begin bzw. der Spieler (ClientSpawn)
            g.contents = k.gesundheit > 0 ? CONTENTS_BODY : CONTENTS_CORPSE;   // KAMPF a3 (die Spuren des Stosses)
            VectorCopy(k.geschw, zps.velocity);
            c.charNoKnockback = k.keinRueckstoss ? 1 : 0;
            for (int j = 0; j < 3; ++j) {
                g.currentOrigin[j] = k.ort[j];
                g.currentAngles[j] = k.winkel[j];
                zps.viewangles[j] = k.winkel[j];
                g.mins[j] = k.mins[j];
                g.maxs[j] = k.maxs[j];
            }
            VectorAdd(g.currentOrigin, g.mins, g.absmin);
            VectorAdd(g.currentOrigin, g.maxs, g.absmax);
            zps.weapon = k.waffe.empty() ? WP_NONE : nummerVon(waffenTafel(), k.waffe, WP_NONE);
            g.s.weapon = zps.weapon;
            zps.saber[0].numBlades = 1;
            zps.saber[0].blade[0].active = k.schwertAn ? qtrue : qfalse;
            zps.saber[0].blade[0].length = k.schwertAn ? 40.0F : 0.0F;
            zps.saber[0].blade[0].lengthMax = 40.0F;
            zps.groundEntityNum = k.amBoden ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
            g.s.groundEntityNum = zps.groundEntityNum;   // KAMPF a3: BG_PlayerStateToEntityState (ForceJump liest s.groundEntityNum)
            c.NPC_class = static_cast<class_t>(nummerVon(klassenTafel(), k.klasse, CLASS_NONE));
            c.playerTeam = nummerVon(teamTafel(), k.team, TEAM_FREE);
            z.npc.rank = rangVon(k.rang);
            if (k.keineMacht) { z.npc.scriptFlags |= SCF_NO_FORCE; }
            if (k.boss) { z.npc.aiFlags |= NPCAI_BOSS_CHARACTER; }
            if (k.unsichtbar) { g.s.eFlags |= EF_NODRAW; }
            // KAMPF a4: was der Griff am Ziel liest (ForceGrip, der Fall FP_GRIP, WP_ForcePowerStop)
            z.typ = k.npcTyp;
            g.NPC_type = z.typ.empty() ? nullptr : z.typ.data();
            for (int j = 0; j < 3; ++j) { c.renderInfo.headPoint[j] = k.kopfDa ? k.kopf[j] : k.ort[j]; }
            g.cervicalBolt = k.hals ? kHalsBolzen : -1;
            if (k.gegriffen) { zps.eFlags |= EF_FORCE_GRIPPED; }
            zps.pm_time = k.pmZeit;
            if (k.pmZeit > 0) { zps.pm_flags |= PMF_TIME_KNOCKBACK; }
            if (k.flKeinRueckstoss) { g.flags |= FL_NO_KNOCKBACK; }
            z.npc.stats.evasion = k.ausweichen;
            z.npc.stats.yawSpeed = k.gierTempo;
            z.npc.last_ucmd.angles[YAW] = kKeinWinkel;
            z.schwertVorher = k.schwertAn;
            for (const auto& [name, stufe] : k.kraefte) {
                const int fp = nummerVon(kraftTafel(), name, -1);
                if (fp < 0 || fp >= NUM_FORCE_POWERS) { continue; }
                zps.forcePowerLevel[fp] = std::clamp(stufe, 0, 5);
                if (stufe > 0) { zps.forcePowersKnown |= (1 << fp); }
            }
            // die Animationen des Ziels (fuer NPC_SetAnim am Ziel), einmal je Figur gebaut
            std::shared_ptr<const std::vector<animation_t>>& tafel = zielAnims_[nr];
            if (!tafel) {
                auto t = std::make_shared<std::vector<animation_t>>(static_cast<std::size_t>(MAX_ANIMATIONS));
                if (k.anim) {
                    for (const auto& n : kAnimNamen) {
                        if (n.wert < 0 || n.wert >= MAX_ANIMATIONS) { continue; }
                        animation_t& an = (*t)[static_cast<std::size_t>(n.wert)];
                        if (an.numFrames != 0) { continue; }
                        const KampfAnimMass m = k.anim(n.name);
                        an.firstFrame = n.wert * kBildBereich;
                        an.numFrames = std::min(m.bilder, kBildBereich - 1);
                        an.frameLerp = static_cast<short>(m.bildMs == 0 ? 50 : m.bildMs);
                        an.loopFrames = static_cast<signed char>(std::clamp(m.schleife, -1, 127));
                    }
                }
                tafel = std::move(t);
            }
            const int satz = 2 + static_cast<int>(i);
            t_animSatz[satz].animations = const_cast<animation_t*>(tafel->data());
            c.clientInfo.animFileIndex = satz;
            const int beine = nummerVon(animTafel(), k.beine, BOTH_STAND1);
            const int torso = nummerVon(animTafel(), k.torso, beine);
            zps.legsAnim = beine;
            zps.torsoAnim = torso;
            zps.legsAnimTimer = k.beineTimer;
            zps.torsoAnimTimer = k.torsoTimer;
            const auto knochen = [&](int welcher, int anim) {
                const animation_t& an = (*tafel)[static_cast<std::size_t>(std::clamp(anim, 0, static_cast<int>(MAX_ANIMATIONS) - 1))];
                KnochenAnim& kn = g.ghoul2.info.knochen[welcher];
                kn.gesetzt = true;
                kn.anfang = an.firstFrame;
                kn.ende = an.firstFrame + an.numFrames;
                kn.flags = BONE_ANIM_OVERRIDE_LOOP;
                kn.tempo = 50.0F / static_cast<float>(an.frameLerp == 0 ? 50 : an.frameLerp);
                kn.zeit = e.zeit;
                kn.setzBild = -1.0F;
            };
            knochen(0, beine);
            knochen(1, torso);
            if (nr != nummer_) { t_feld[nr] = &g; }
        }
    }
    // KAMPF a: was die Kraefte an den Zielen taten (KampfTaktAusgabe::ziele).
    void zieleMelden(std::vector<ZielEntity>& ziele, const std::vector<KnochenStart>& starts, KampfTaktAusgabe& a) {
        for (ZielEntity& z : ziele) {
            KampfZielFolge f;
            f.nummer = z.gent.s.number;
            f.schockBis = z.client.ps.powerups[PW_SHOCKED];
            f.schliereBis = z.gent.forcePushTime;   // KAMPF a3b
            const animation_t* tafel = t_animSatz[z.client.clientInfo.animFileIndex].animations;
            for (const KnochenStart& s : starts) {
                if (s.knochen > 1 || s.info != &z.gent.ghoul2.info || tafel == nullptr) { continue; }
                const int nummer = s.anfang / kBildBereich;
                const animation_t& an = tafel[std::clamp(nummer, 0, static_cast<int>(MAX_ANIMATIONS) - 1)];
                KampfAnimStart st;
                st.torso = s.knochen == 1;
                st.anim = animName(nummer);
                st.tempo = s.tempo * static_cast<float>(an.frameLerp) / 50.0F;
                st.blendMs = (s.flags & BONE_ANIM_BLEND) != 0 ? s.blend : 0;
                st.timerMs = st.torso ? z.client.ps.torsoAnimTimer : z.client.ps.legsAnimTimer;
                st.versatzMs = s.setzBild >= 0.0F ? (s.setzBild - static_cast<float>(s.anfang)) * std::fabs(static_cast<float>(an.frameLerp)) : 0.0F;
                st.schleife = (s.flags & BONE_ANIM_OVERRIDE_LOOP) != 0;
                st.macht = true;
                f.starts.push_back(std::move(st));
            }
            if (z.client.ps.saberBlocked != BLOCKED_NONE) {
                for (const auto& b : kBlockNamen) {
                    if (b.wert == z.client.ps.saberBlocked) { f.geblockt = b.name; }
                }
            }
            // KAMPF a3: G_Throw (wp_saber.cpp:1678) addiert auf ps.velocity und setzt pm_time
            // KAMPF a4: der Griff setzt ps.velocity in jedem Denkbild (wp_saber.cpp:13650 OJ / :47347 MD) - dann gilt der Zustand
            // danach, kein Wurf
            f.gegriffen = (z.client.ps.eFlags & EF_FORCE_GRIPPED) != 0;
            f.griff = f.gegriffen || z.ziel->gegriffen;
            if (f.griff) {
                VectorCopy(z.client.ps.velocity, f.geschw);
                f.pmZeit = z.client.ps.pm_time;
                f.torso = animName(z.client.ps.torsoAnim);
                f.torsoTimer = z.client.ps.torsoAnimTimer;
                f.beine = animName(z.client.ps.legsAnim);
                f.beineTimer = z.client.ps.legsAnimTimer;
            }
            if (z.npc.last_ucmd.angles[YAW] != kKeinWinkel) {   // NPC_UpdateAngles am Ziel: last_ucmd.angles (wp_saber.cpp:13693 OJ)
                f.gierGesetzt = true;
                f.gier = AngleNormalize360(SHORT2ANGLE(z.npc.last_ucmd.angles[YAW] + z.client.ps.delta_angles[YAW]));
            }
            f.schwertAus = z.schwertVorher && !z.client.ps.saber[0].blade[0].active;
            if (!f.griff && !VectorCompare(z.client.ps.velocity, z.ziel->geschw)) {
                f.geworfen = true;
                VectorSubtract(z.client.ps.velocity, z.ziel->geschw, f.wurf);
                f.wurfZeit = z.client.ps.pm_time;
            }
            if (f.schockBis > 0 || !f.starts.empty() || !f.geblockt.empty() || f.geworfen || f.schliereBis > 0 || f.griff ||
                f.gierGesetzt || f.schwertAus) {
                a.ziele.push_back(std::move(f));
            }
        }
    }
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
    bool macht_ = false;     // KAMPF a: das Skript loest Kraefte aus (KampfFigurWerte::macht)
    BlitzZahlung blitzZahlung_;
    bool kaempft_ = true;    // SET_FIRE_WEAPON mit dem Schwert (Stufe 1)
    // KAMPF a: die Animationstafeln der Ziele (je s.number), einmal gebaut
    std::map<int, std::shared_ptr<const std::vector<animation_t>>> zielAnims_;
    // KAMPF b1: SET_FIRE_WEAPON mit einer Schusswaffe (KampfFigurWerte::schiesst), weaponData[ps.weapon] aus der weapons.dat, ob
    // NPC_Begin schon ChangeWeapon rief, und die Animation des letzten Schusses (PM_Weapon) - solange sie mit Timer laeuft, gehoert der
    // Oberkoerper dem Plan (KampfTaktAusgabe::schussPhase)
    bool schiesst_ = false;
    weaponData_t waffe_{};
    bool waffeBegonnen_ = false;
    int schussAnim_ = -1;
    // KAMPF c2: broken_parry der letzten Entscheidung (kontakt) fuer WP_SaberApplyDamageJKA derselben Klinge
    qboolean gebrochen_ = qfalse;
};

}  // namespace

std::unique_ptr<KampfFigur> figur(const KampfRegeln& r, const KampfFigurWerte& w) { return std::make_unique<Figur>(r, w); }

// KAMPF c1: die Bedingung der "Universal directional pain animation" in G_MissileImpacted (g_missile.cpp:2121-2134 MD) an den
// Animationen des Getroffenen; die Pruefungen selbst stehen woertlich in der Scheibe. Was daneben steht (other->client, beskar, boba_fett,
// other->health > 0), fragt der Aufrufer (gui/app_view3d.cpp hurtTodeBerechnen). Ohne eigene Oberkoerperanimation spielt der Torso die der
// Beine (NPC_SetAnim mit SETANIM_BOTH setzt beide).
bool trefferSchmerzGesperrt(const std::string& beine, int beineTimer, const std::string& torso) {
    static thread_local gclient_t c;
    static thread_local gentity_t e;
    c = gclient_t{};
    e = gentity_t{};
    e.client = &c;
    c.ps.legsAnim = nummerVon(animTafel(), beine.empty() ? std::string("BOTH_STAND1") : beine, BOTH_STAND1);
    c.ps.legsAnimTimer = beineTimer;
    c.ps.torsoAnim = torso.empty() ? c.ps.legsAnim : nummerVon(animTafel(), torso, c.ps.legsAnim);
    const gentity_t* other = &e;
    return PM_PainAnim(other->client->ps.torsoAnim) || BG_InDeathAnim(other->client->ps.torsoAnim) ||
           PM_InKataAnim(other->client->ps.legsAnim) || PM_InKataAnim(other->client->ps.torsoAnim) || PM_InKnockDown(&other->client->ps) ||
           PM_SaberInMassiveBounce(other->client->ps.torsoAnim) || WP_DoingForcedAnimationForForcePowers(other);
}
// PM_CrouchAnim( other->client->ps.legsAnim ) (g_missile.cpp:2146 MD: G_Knockdown) bzw. PM_InCartwheel (:2159-2160: SETANIM_LEGS)
bool hockAnim(const std::string& beine) { return PM_CrouchAnim(nummerVon(animTafel(), beine, BOTH_STAND1)) != qfalse; }
bool radAnim(const std::string& beine) { return PM_InCartwheel(nummerVon(animTafel(), beine, BOTH_STAND1)) != qfalse; }

}  // namespace bhed::kampf_md

#pragma pop_macro("FINAL_BUILD")
#pragma pop_macro("_DEBUG")
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
