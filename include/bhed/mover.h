// mover.h - Tueren, Plattformen und alles, was die Karte selbst bewegt.
//
// Nachgebaut nach OpenJK SP, code/game/g_mover.cpp (func_door, func_plat,
// func_wall, func_rotating, func_bobbing), g_usable.cpp (func_usable),
// g_target.cpp (target_relay, target_delay), g_fx.cpp (fx_runner) und
// bg_misc.cpp (EvaluateTrajectory).
//
// Was das Skript mit `move`/`rotate` bewegt, rechnet weiterhin die Szene
// (scene.cpp). Hier steht, was die KARTE tut: auf ein `use` hin, oder weil
// eine Figur in das Ausloesefeld einer Tuer tritt.
//
// Gemeldet: "kannst du nun nachpruefen ... auch map animationen wie tueren
// und so gehen". Vorher bewegte sich keine Tuer: `use` spielte nur Klaenge,
// ein fx_runner mit START_OFF/ONESHOT startete nie, und ein func_wall mit
// START_OFF (das Palpatine-Hologramm in md_am_sith) blieb unsichtbar.
//
// Dazu, was ein `use` sonst an der Karte bewirkt (gemeldet: Explosionen und
// zerbrechende Dinge sollen in der Zwischensequenz aussehen wie im Spiel):
//   func_breakable, misc_model_breakable  g_breakable.cpp, cg_effects.cpp
//   func_train + path_corner              g_mover.cpp:1850 ff.
//   target_print                          g_target.cpp:139, cg_text.cpp:658
//   target_speaker                        g_target.cpp:171
//   light mit targetname                  g_misc.cpp:165 (Lichtstile)
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "bhed/bsp.h"
#include "bhed/bspgeo.h"

namespace bhed {

// Ein `use` aus dem Skript: wann, und welcher targetname.
struct MoverUse {
    double ms = 0.0;
    std::string target;
    // Die Kette ueber target_relay/target_delay ist schon aufgeloest (der
    // ICARUS-Nachbau, bhed/ablauf.h, liefert auch die Ziele einzeln). Dann
    // leitet MoverSim sie nicht noch einmal weiter - sonst schaltete eine
    // Tuer hinter einem Relay zweimal.
    //
    // Das gilt auch fuer die EIGENEN Ziele eines func_breakable und eines
    // misc_model_breakable: die feuert der Nachbau (ablauf.cpp), denn dort
    // kann ein Ziel ein Skript starten. Kommt ein use NICHT aufgeloest (Proben
    // ohne Nachbau), feuert MoverSim sie selbst.
    bool aufgeloest = false;
    // Wer benutzt hat (der "activator" der Engine), als targetname - leer
    // heisst unbekannt. Ein `use` im Skript benutzt mit der Entity, auf der
    // das Skript laeuft (Q3_Use -> G_UseTargets2(ent, ent, target)).
    //
    // Gebraucht fuer target_print: Use_Target_Print schickt den Text nur,
    // wenn activator->client gesetzt ist, und SV_GameSendServerCommand
    // (sv_game.cpp:111) laesst nur Client 0 durch - also nur den Spieler.
    std::string ausloeser;
    // Pruefung 4b: der Platz des Benutzers im Bild - G_RunFrame laeuft die
    // Entities nach ihrer Nummer ab (Karten-Entity i hat i + 1); -1 = vor
    // allen, int-max = nach allen (Vorgabe). Ist das think eines func_breakable
    // (funcBBrushDieGo, G_FreeEntity) in diesem Bild faellig, laeuft es vor
    // einem use mit gleichem oder groesserem Platz (g_main.cpp:1062-1088).
    int reihe = std::numeric_limits<int>::max();
    // F4b: >= 0 - genau diese Entity (Index in MapData::entities), nicht jede mit dem targetname.
    // G_PickTarget (target_relay RANDOM, g_target.cpp:404-421 OpenJK) und target_random_use
    // (g_target.cpp:649-713) rufen GEntity_UseFunc auf EINER Entity.
    int entity = -1;
    // F4b (B4b-7, B4b-13): kein use, sondern SVF_INACTIVE der Entity `entity` wird gesetzt (1)
    // oder geloescht (0) - target_(de)activate (G_SetActiveState, g_utils.cpp:1744-1751 MD),
    // SET_INACTIVE (Q3_SetInactive, Q3_Interface.cpp:4690-4700 OpenJK), target_counter 128.
    // -1: ein use.
    int inaktiv = -1;
};

// F4b (B4b-7, B4b-13): Hat die Entity nach dem Spawnen SVF_INACTIVE? Spawnflag 128 (INACTIVE) setzt
// es bei allem, was InitMover ruft (g_mover.cpp:1117-1121 OpenJK, :1160-1164 MD: func_door, func_plat,
// func_button, func_train, func_static, func_rotating, func_bobbing, func_pendulum, func_wall), bei
// InitTrigger (g_trigger.cpp:40-53: trigger_multiple, trigger_once, trigger_bidirectional, trigger_space,
// trigger_shipboundary; Movie Duels auch trigger_push/teleport/hurt/hyperspace), bei target_relay
// (g_target.cpp:470-477), target_scriptrunner (:835-839), trigger_visible (g_trigger.cpp:1694-1698),
// misc_security_panel (g_mover.cpp:2673-2677) und den Geschuetzen emplaced_gun/emplaced_eweb
// (g_emplaced.cpp:423-426, 793-796). target_counter 128 wirkt erst nach dem Feuern, target_delay kennt
// es nicht. GEntity_UseFunc (g_functions.cpp:243-248 OpenJK, :258-263 MD) blockt dann jedes use.
[[nodiscard]] bool startetInaktiv(const MapEntity& e);

// F6b: G_FindTeams (g_main.cpp:551-603 OpenJK, :685-735 MD) nach dem Spawnen. Jede Entity mit "team" zaehlt, gleich
// welcher Klasse: die erste mit dem Namen (strcmp) ist Meister, jede spaetere wird Slave; der targetname jedes Slaves,
// der einen hat, geht an den Meister (der letzte gewinnt), der Slave hat danach keinen. G_UseTargets/G_Find finden
// die Entities unter `zielname`.
struct KartenTeams {
    std::vector<int> meister;            // je Entity: Index des Meisters (bei ihm selbst er), -1 ohne "team"
    std::vector<std::string> zielname;   // je Entity: der targetname nach G_FindTeams
};
[[nodiscard]] KartenTeams findeTeams(const std::vector<MapEntity>& ents);

// --- Was beim Zerbrechen entsteht ------------------------------------------
//
// func_breakable (funcBBrushDieGo, g_breakable.cpp:79) und
// misc_model_breakable (misc_model_breakable_die, g_breakable.cpp:489)
// rufen dieselben beiden Stellen im cgame auf:
//
//   CG_MiscModelExplosion (cg_effects.cpp:180) - Effekte je Material,
//       13/5/2/8/20 Stueck plus 7 je Groessenstufe, verteilt im Kasten
//   CG_Chunks (cg_effects.cpp:288) - Bruchstuecke als .md3, die unter der
//       Schwerkraft fliegen, abprallen und nach 1,3 bis 2,2 s verblassen,
//       dazu der Klang des Materials
//
// Der Zufall der Engine (Q_flrand, rand) wird hier aus der Entitynummer
// gewuerfelt: dasselbe Bild zeigt beim Zurueckspulen dasselbe.

// Ein Effekt aus CG_MiscModelExplosion (theFxScheduler.PlayEffect).
struct BruchEffekt {
    std::size_t entity = 0;
    std::string effekt;          // "chunks/metalexplode" - ohne effects/ und .efx
    double ms = 0.0;
    float ort[3]{};
    float richtung[3]{0.0F, 0.0F, 1.0F};   // weg von der Mitte des Kastens
};

// Ein Bruchstueck (LE_FRAGMENT aus CG_Chunks).
struct Truemmer {
    std::size_t entity = 0;
    std::string modell;          // "models/chunks/metal/metal2_1.md3" oder das _c1-Modell
    double abMs = 0.0;
    double bisMs = 0.0;          // endTime: 1300 + Zufall * 900 ms
    float radius = 1.0F;         // le->radius: skaliert alle drei Achsen
    float winkel[3]{};           // angles.trBase
    float drehung[3]{};          // angles.trDelta, Grad je Sekunde (TR_LINEAR)
    // Die Flugbahn in Stuecken: jedes ist ein TR_GRAVITY-Wurf ab abMs, das
    // naechste beginnt am Aufprall (CG_ReflectVelocity, cg_localents.cpp:190).
    struct Flug {
        double abMs = 0.0;
        float ort[3]{};
        float vel[3]{};
        bool liegt = false;      // TR_STATIONARY: liegengeblieben
    };
    std::vector<Flug> flug;
    double liegtAbMs = -1.0;     // ab hier dreht es sich nicht mehr
};

// Wo ein Bruchstueck zum Zeitpunkt ms ist (CG_AddFragment).
struct TruemmerStand {
    bool sichtbar = false;
    float ort[3]{};
    float winkel[3]{};
    float radius = 1.0F;
    float deckkraft = 1.0F;      // die letzten FRAG_FADE_TIME = 1000 ms blasst es aus
};
[[nodiscard]] TruemmerStand truemmerAt(const Truemmer& t, double ms);

// Ein Klang der Karte, der KEIN soundSet ist: der Bruch (Material, "noise",
// cargoexplode) und target_speaker.
struct KartenKlang {
    std::size_t entity = 0;
    std::string datei;           // "sound/weapons/explosions/cargoexplode.wav"
    double ms = 0.0;
    double bisMs = -1.0;         // Schleife: laeuft bis hier, -1 = bis zum Ende
    bool schleife = false;       // s.loopSound: an der Entity, bis zum Abschalten
    bool global = false;         // EV_GLOBAL_SOUND: ueberall in voller Lautstaerke
    // target_speaker "activator" (spawnflags 8): der Klang sitzt am
    // Ausloeser, nicht am Lautsprecher. `ort` ist dann nur der Ersatz.
    bool amAusloeser = false;
    std::string ausloeser;
    float ort[3]{};
    // rc601 ton: der Klang kommt als Temp-Entity bzw. G_Sound ueber den
    // Snapshot (cargoexplode, TIEexplode - g_breakable.cpp:187 f., 647 ff. MD)
    // und ist damit nur im PVS zu hoeren. Die Materialklaenge aus CG_Chunks
    // ruft der Spielcode direkt (false).
    bool tempEntity = false;
};

// Ein Text von target_print: Use_Target_Print -> "cp" -> CG_CenterPrint
// (cg_text.cpp:658). CG_DrawCenterString zeigt ihn 3000 ms, die letzten
// FADE_TIME = 200 ms blendet er aus (CG_FadeColor, cg_drawtools.cpp:372);
// ein neuer Text ersetzt den alten. Waehrend einer Skriptkamera zeichnet
// CG_Draw2D ihn NICHT (in_camera: frueher Ausstieg, cg_draw.cpp:9451) -
// die Zeit laeuft trotzdem weiter.
struct Bildschirmtext {
    std::size_t entity = 0;
    double ms = 0.0;
    double bisMs = 0.0;
    std::string text;            // "message", \n schon als Zeilenumbruch
    bool gezeigt = true;         // false: der Ausloeser war nicht der Spieler
};
// Deckkraft 0..1 zum Zeitpunkt ms (0 ausserhalb).
[[nodiscard]] float bildschirmtextDeckkraft(const Bildschirmtext& b, double ms);

// Ein Lichtschalter: misc_dlight_use -> misc_lightstyle_set (g_misc.cpp).
// Die Engine schaltet KEIN dynamisches Licht, sondern schreibt den
// Lichtstil "style" um: an = "z" oder das Muster von "switch_style", aus =
// "a" oder das Muster von "style_off". Sichtbar wird das nur ueber die
// Lightmaps dieses Stils.
struct LichtSchaltung {
    std::size_t entity = 0;
    int stil = 0;                // "style": dieser Stil wird umgeschrieben
    double ms = 0.0;
    bool an = true;
    int musterVon = 0;           // 0: fest "z"/"a", sonst das Muster dieses Stils
};

// Die Helligkeit jedes Lichtstils zur Zeit `ms` (rc593): die ls_-Muster des
// worldspawn laufen mit 50 ms je Buchstabe (CG_RunLightStyles: cg.time / 50),
// ein light mit targetname steht, wie die letzte Schaltung bis dahin es sagt
// (misc_lightstyle_set: an "z" oder das Muster von switch_style, aus "a" oder
// das von style_off). Vor der ersten Schaltung gilt der Zustand der Karte.
[[nodiscard]] std::array<std::array<float, 3>, 256> lichtStilGewichteZuZeit(
    const std::vector<MapEntity>& ents, const std::vector<LichtSchaltung>& schaltungen, double ms);

// Ein Bruch, fuer Proben und Protokoll.
struct Bruch {
    std::size_t entity = 0;
    std::string klasse;
    double ms = 0.0;
    int material = 0;
    int groesse = 0;             // 0/1/2 wie in funcBBrushDieGo
    int stuecke = 0;             // num_chunks (schon mit "radius")
};

// Ein Start eines fx_runner, der auf ein `use` wartet (START_OFF/ONESHOT).
struct FxRunnerStart {
    std::size_t entity = 0;   // Nummer in MapData::entities
    double ms = 0.0;
    bool oneShot = false;     // ONESHOT: genau ein Durchgang
    double bisMs = -1.0;      // START_OFF: laeuft bis hier (-1 = offen)
};

// Ein Klang eines Movers (G_PlayDoorSound, G_PlayDoorLoopSound).
//
// Die Karte nennt am Mover ein "soundSet"; sound/sound.txt ordnet jedem
// bmodelSet fuenf Klaenge zu, davon zaehlen die ersten drei: BMS_START,
// BMS_MID (die Schleife waehrend der Fahrt) und BMS_END (g_mover.cpp:33).
struct MoverKlang {
    std::size_t entity = 0;
    int modell = 0;
    std::string soundSet;
    int stufe = 0;          // 0 BMS_START, 1 BMS_MID (Schleife), 2 BMS_END
    double ms = 0.0;
    double bisMs = 0.0;     // nur die Schleife: laeuft bis hier
};

// Die bmodelSets aus sound/sound.txt (AS_GetBModelSet, snd_ambient.cpp):
//     bmodelSet impdoor1
//     subWaves movers/doors door1start door1move door1stop ...
// Name (klein) -> Dateien "sound/<ordner>/<name>.wav"; "null" bleibt leer,
// denn die Engine findet dazu keinen Klang und spielt nichts.
[[nodiscard]] std::map<std::string, std::vector<std::string>>
leseBmodelSets(const std::string& text);

// --- rc604: misc_trip_mine - laserTrapThink in jedem FRAMETIME --------------
//
// laserTrapThink (code/game/wp_trip_mine.cpp:130-175 OpenJK): beim ersten
// Durchgang "arm me" (warning.wav, s.loopSound hum_loop.wav, EF_FIRING), dann
// alle FRAMETIME (100 ms) eine Kastenspur (+-4) MASK_SHOT von s.origin2 bis
// trBase + 2048 * movedir; pos4 = tr.endpos (das Ende des Strahls). Trifft sie
// einen Client oder beginnt im Festen: WP_Explode (g_weapon.cpp:185-230 OpenJK)
// - Schleife aus, G_PlayEffect(fxID "tripMine/explosion", currentOrigin,
// AngleVectors(s.angles)), G_UseTargets, EF_FIRING weg, nach 50 ms
// G_FreeEntity. misc_trip_mine_activate (g_misc.cpp:1799-1817 OpenJK) ist die
// use-Funktion: denkt die Falle (thinkF_laserTrapThink), schaltet sie aus
// (EF_FIRING, loopSound, think weg); sonst denkt sie ein FRAMETIME spaeter
// wieder und EF_NODRAW faellt weg.
struct LaserfalleSpur {
    float endpos[3]{};
    float normale[3]{};   // trace.plane.normal (rc604: fuer fx_target_beam)
    bool startsolid = false;
    bool figur = false;   // tr.entityNum ist ein Client
    int figurNr = -1;     // Pruefung 4b: welche (Index in Scene::actors)
    int entity = -1;      // tr.entityNum (bhed/geschuetz.h: kSchuss*)
};
// Die Spur zur Zeit ms (die Mover und Figuren dann an ihrem Platz).
using LaserfalleSpurFn = std::function<LaserfalleSpur(double ms, const float start[3], const float mins[3],
                                                      const float maxs[3], const float ende[3])>;
struct LaserfalleEingabe {
    float ort[3]{};        // s.pos.trBase = currentOrigin (WP_Stick)
    float richtung[3]{};   // movedir = trace.plane.normal (touchLaserTrap)
    float origin2[3]{};    // s.origin2 (Kastenspur von endpos + 32 * Normale zurueck)
    bool anAbSpawn = false;        // !targetname || START_ON: misc_trip_mine_activate im Spawn
    bool sichtbarAbSpawn = true;   // !(targetname && START_OFF): sonst EF_NODRAW
    bool hatUse = false;           // targetname: e_UseFunc = misc_trip_mine_activate
    double spawnMs = 0.0;
    std::vector<double> uses;      // nach Zeit
    double endeMs = 0.0;
    // rc605 (Ende): G_RadiusDamage einer anderen Falle bringt health unter 1 ->
    // WP_ExplosiveDie -> WP_Explode zu dieser Zeit (1e300: nie).
    double zwangMs = 1.0e300;
};
struct LaserfalleStrahl {
    double abMs = 0.0;
    double bisMs = -1.0;   // -1: offen
    float ende[3]{};       // pos4
};
struct LaserfalleErgebnis {
    std::vector<LaserfalleStrahl> strahlen;
    std::vector<double> scharfMs;                          // warning.wav (Temp-Entity)
    std::vector<std::pair<double, double>> summen;         // hum_loop.wav ab .. bis (-1 offen)
    std::vector<double> explosionen;                       // WP_Explode
    double sichtbarAbMs = 1.0e300;                         // 1e300: nie gezeichnet (EF_NODRAW)
    double wegMs = -1.0;                                   // G_FreeEntity (< 0: bleibt)
    bool gezwungen = false;                                // rc605 (Ende): die Explosion kam von zwangMs
};
[[nodiscard]] LaserfalleErgebnis laserfalleLauf(const LaserfalleEingabe& e, const LaserfalleSpurFn& spur);

// CM_TransformedBoxTrace gegen einen Kasten ohne Drehung (CM_TempBoxModel,
// cm_test.cpp/cm_trace.cpp: CM_TraceThroughBrush mit SURFACE_CLIP_EPSILON
// 0.125) - der Kasten einer Figur fuer die Spuren der anderen.
struct KastenSpur {
    float fraction = 1.0F;
    bool startsolid = false;
    bool allsolid = false;
    float normale[3]{};   // clipplane->normal der getroffenen Seite
};
[[nodiscard]] KastenSpur figurKastenSpur(const float start[3], const float ende[3], const float mins[3], const float maxs[3],
                                    const float kastenMin[3], const float kastenMax[3]);

// G2_RadiusTracePolys (code/rd-vanilla/G2_misc.cpp:1254-1460 OpenJK): trifft
// der Strahl start..ende mit dem Radius (G2_RETURNONHIT, fRadius = halbe
// Kastenbreite der Spur) ein Dreieck einer Flaeche? `ecken` xyz je Ecke im
// selben Raum wie start/ende, `idx` je drei eine Dreiecksfolge.
[[nodiscard]] bool g2RadiusTreffer(const std::vector<float>& ecken, const std::vector<std::uint32_t>& idx,
                                   const float start[3], const float ende[3], float radius);
// Pruefung 4b: dasselbe mit G2_COLLIDE (G2_RadiusTracePolys ohne
// G2_RETURNONHIT): JEDES getroffene Dreieck wird ein Eintrag mit hitPoint (der
// Schnitt des Strahls mit der Ebene des Dreiecks) und mDistance, solange Platz
// ist (MAX_G2_COLLISIONS). Zurueck: wie viele dazukamen.
struct G2Kollision {
    float abstand = 0.0F;   // mDistance
    float punkt[3]{};       // mCollisionPosition
    int flaeche = -1;       // mSurfaceIndex
    int modell = 0;         // mModelIndex (im ghoul2-Feld)
    int entity = -1;        // mEntityNum
    float normale[3]{};     // mCollisionNormal (kommt in plane.normal der Spur)
    // KAMPF c2: mFlags - G2_FRONTFACE (1), G2_TracePolys bei face <= 0 G2_BACKFACE (0) (G2_misc.cpp:1155-1162 OJ, :1154-1161 MD);
    // G2_RadiusTracePolys setzt immer G2_FRONTFACE (:1388 OJ). WP_SaberDamageEffects liest daraus, ob die Klinge ein- oder austrat.
    bool vorn = true;
};
inline constexpr std::size_t kG2KollisionenMax = 16;   // MAX_G2_COLLISIONS (ghoul2_shared.h)
int g2RadiusKollisionen(const std::vector<float>& ecken, const std::vector<std::uint32_t>& idx, const float start[3],
                        const float ende[3], float radius, const G2Kollision& vorlage, std::vector<G2Kollision>& aus);
// G2_TracePolys mit G2_SegmentTriangleTest (G2_misc.cpp:725-790, 1125-1175
// OpenJK) - die Spur ohne Kasten (radius 0, die Geschosse des Turbolasers).
int g2StrahlKollisionen(const std::vector<float>& ecken, const std::vector<std::uint32_t>& idx, const float start[3],
                        const float ende[3], const G2Kollision& vorlage, std::vector<G2Kollision>& aus);

// --- rc604: Geschuetze mit Knochenanimation ------------------------------
// G2API_SetBoneAnimIndex(rootBone, startFrame, endFrame, BONE_ANIM_OVERRIDE_FREEZE,
// speed, cg.time) - ab startMs.
struct KnochenAnim {
    double startMs = 0.0;
    int startFrame = 0;
    int endFrame = 0;
    float speed = 1.0F;
};
// G2_TimingModel (code/rd-vanilla/tr_ghoul2.cpp:951-1150 OpenJK) ohne Schleife:
// das Bild, das naechste und der Anteil dazwischen zur Zeit ms.
void g2Bild(const KnochenAnim& a, double ms, int& bild, int& naechstes, float& lerp);
// misc_ion_cannon: SP_misc_ion_cannon / ion_cannon_use / ion_cannon_think
// (code/game/g_turret.cpp:1930-2130 OpenJK). Q_flrand/Q_irand stabil aus `saat`.
struct IonenkanoneEingabe {
    bool startOff = false;   // spawnflags 1
    bool bursts = false;     // spawnflags 2
    float wait = 0.0F;
    float random = 0.0F;
    float delay = 0.0F;
    double spawnMs = 0.0;
    std::vector<double> uses;
    double endeMs = 0.0;
    std::uint64_t saat = 1;
};
struct IonenkanoneErgebnis {
    std::vector<double> schuesse;   // je Schuss: Effekt am Bolzen, Animation 0..8 mit 0.6
};
[[nodiscard]] IonenkanoneErgebnis ionenkanoneLauf(const IonenkanoneEingabe& e);
// misc_sentry_turret: wann das erste pas_think aufklappt (-1: nie bis endeMs).
[[nodiscard]] double pasAufklappenMs(bool startOff, double spawnMs, const std::vector<double>& uses, double endeMs);
// rc605 FU4: misc_sentry_turret ohne Feind - der Schwenk aus pas_think
// (g_turret.cpp:2041-2140 MD, 1580-1700 OpenJK): nach jedem pas_think ab dem
// zweiten (das erste klappt auf, dann nextthink + 1200, danach FRAMETIME 100)
// die Gier von bone_hinge, speed - s.angles[YAW]. pas_use schaltet aus (kein
// think mehr) und an (think in 50 ms). level.time = Szene - spawnMs + 1000
// (G_InitGame mit sv.time 1000, sv_init.cpp:288 OpenJK). count ist die
// Munition (SP_PAS: 0 -> 150); ohne Feind wird nie geschossen.
struct PasSchwenk {
    double ms = 0.0;
    float gier = 0.0F;
};
[[nodiscard]] std::vector<PasSchwenk> pasSchwenkLauf(bool startOff, double spawnMs, const std::vector<double>& uses, double endeMs,
                                                     float gier, int count);

// --- rc604: fx_target_beam - wann der Strahl feuert ------------------------
// fx_target_beam_link / _use / _think / _fire_start / _set_debounce
// (code/game/g_fx.cpp:994-1225 OpenJK). Q_irand(-random, random) stabil aus `saat`.
struct ZielStrahlEingabe {
    bool startOff = false;   // spawnflags 1
    bool oneShot = false;    // spawnflags 8
    bool zielDa = true;      // G_Find(target) - sonst G_FreeEntity im link
    float waitMs = 0.0F;     // "wait" * 1000
    float randomMs = 0.0F;   // "random" * 1000
    double spawnMs = 0.0;
    std::vector<double> uses;
    double endeMs = 0.0;
    std::uint64_t saat = 1;
};
// Die Zeiten von fx_target_beam_fire (je ein EV_TARGET_BEAM_DRAW).
[[nodiscard]] std::vector<double> zielStrahlFeuer(const ZielStrahlEingabe& e);

class MoverSim {
public:
    // Steht eine Figur zum Zeitpunkt ms im Kasten mins..maxs? Fuer die
    // Ausloesefelder der Tueren (Touch_DoorTrigger).
    using FigurImKasten =
        std::function<bool(double ms, const float mins[3], const float maxs[3])>;

    // Alles einmal durchrechnen, von 0 bis endeMs in Schritten von 50 ms -
    // dem Takt der Spiellogik (FRAMETIME).
    void baue(const MapData& map, const BspGeometry& geo,
              std::vector<MoverUse> uses, const FigurImKasten& figur,
              double endeMs);

    struct Stand {
        bool bekannt = false;     // ein Mover dieser Simulation
        bool sichtbar = true;
        float origin[3]{};        // currentOrigin der Engine
        float angles[3]{};        // currentAngles, absolut
    };
    // Der Stand des Brush-Modells `modell` (die Zahl aus "*N").
    [[nodiscard]] Stand at(int modell, double ms) const;

    [[nodiscard]] const std::vector<FxRunnerStart>& fxStarts() const { return fx_; }
    // rc604: fx_target_beam - wann ein Strahl feuert (fx_target_beam_use,
    // code/game/g_fx.cpp:1091-1109 OpenJK). ms < 0: laeuft ab dem Laden
    // (fx_target_beam_link ohne STARTOFF/ONE_SHOT); oneShot: ein Schuss.
    [[nodiscard]] const std::vector<FxRunnerStart>& strahlStarts() const { return strahl_; }
    // rc604: die uses von misc_trip_mine (misc_trip_mine_activate), misc_ion_cannon
    // (ion_cannon_use) und misc_sentry_turret (pas_use) - je Entity nach Zeit.
    [[nodiscard]] const std::vector<std::pair<std::size_t, double>>& entityUses() const { return entityUse_; }

    // Fuer Proben und Protokoll: wann welche Tuer aufging.
    struct Oeffnung {
        int modell = 0;
        double abMs = 0.0;    // beginnt zu oeffnen
        double offenMs = 0.0; // ganz offen
    };
    [[nodiscard]] const std::vector<Oeffnung>& oeffnungen() const { return auf_; }

    // --- Zerbrechen, Zuege, Texte, Lautsprecher, Licht -------------------
    //
    // Gibt es diese Datei in den Archiven? Vor baue() setzen; ohne gilt
    // "nein". Gebraucht fuer das Bruchstueckmodell "<modell>_c1.md3": die
    // Engine nimmt es nur, wenn cgs.model_draw dafuer etwas geladen hat
    // (CG_Chunks), sonst die Stuecke des Materials.
    std::function<bool(const std::string&)> dateiDa;
    // rc604: g_spskill (0 leicht, 1 mittel, 2 schwer) - vor baue() setzen.
    // Entities mit "notsingle" oder dem Bit spawnflags & (1 << (8 + g_spskill))
    // gibt G_SpawnGEntityFromSpawnVars frei (code/game/g_spawn.cpp:1064-1075,
    // 1096-1101 OpenJK; :1260-1265 MD): fuer die Simulation gibt es sie dann
    // nicht. -1: nichts entfernen.
    int spielstufe = -1;
    // rc605 (Ende): G_MoverPush - der Brush `modell` faehrt im Bild ms von `von`
    // nach `nach`: haelt ihn eine Figur auf (ein Mitfahrer oder einer in seinem Weg,
    // den G_TryPushingEntity nicht schieben kann - G_TestEntityPosition)? Die Nummer
    // der Figur (die Oberflaeche zaehlt sie), sonst -1. Leer: nichts blockiert.
    std::function<int(int modell, double ms, const float von[3], const float nach[3])> blockiert;
    // rc605 (Ende): blockierte Fahrten - Schaden an der Figur (G_TryPushingEntity und
    // Blocked_Door, MOD_CRUSH; schaden 0: TRAIN_BLOCK_STOPS / dmg < 0).
    struct Quetschung {
        double ms = 0.0;
        int modell = 0;
        std::size_t entity = 0;
        int figur = -1;
        int schaden = 0;
        bool umgekehrt = false;   // Blocked_Door: Use_BinaryMover
    };
    [[nodiscard]] const std::vector<Quetschung>& quetschungen() const { return quetsch_; }

    [[nodiscard]] const std::vector<Bruch>& brueche() const { return bruch_; }
    // Pruefung 4b: misc_model_breakable mit gravity + throwtarget - jedes use
    // wirft (misc_model_use -> misc_model_throw_at_target4, g_breakable.cpp:697-702).
    struct ObjektWurf {
        std::size_t entity = 0;
        double ms = 0.0;
    };
    [[nodiscard]] const std::vector<ObjektWurf>& wuerfe() const { return wuerfe_; }
    [[nodiscard]] const std::vector<BruchEffekt>& bruchEffekte() const { return bruchFx_; }
    [[nodiscard]] const std::vector<Truemmer>& truemmer() const { return truemmer_; }
    // Klaenge beim Zerbrechen, nach Zeit geordnet.
    [[nodiscard]] const std::vector<KartenKlang>& bruchKlaenge() const { return bruchKlang_; }
    // target_speaker: Einmalklaenge und Schleifen (auch die, die schon beim
    // Start laufen - looped-on), nach Zeit geordnet. Nur Daten: das
    // Abspielen am Ort macht spaeter die Ansicht.
    [[nodiscard]] const std::vector<KartenKlang>& lautsprecher() const { return lautsprecher_; }
    [[nodiscard]] const std::vector<Bildschirmtext>& bildschirmtexte() const { return texte_; }
    // Der Text, den CG_DrawCenterString zum Zeitpunkt ms zeigt (ohne die
    // Frage nach der Skriptkamera), oder nullptr.
    [[nodiscard]] const Bildschirmtext* bildschirmtextAt(double ms) const;
    [[nodiscard]] const std::vector<LichtSchaltung>& lichtSchaltungen() const { return licht_; }

    // Welches .md3 zeigt ein misc_model_breakable zum Zeitpunkt ms?
    struct ModellStand {
        bool bekannt = false;     // false: nicht von dieser Simulation - wie gehabt zeichnen
        bool sichtbar = true;
        std::string modell;       // Pfad klein, "models/.../kiste_d1.md3"
        bool angehalten = false;  // nach dem Bruch: s.frame = 0, keine Animation
    };
    [[nodiscard]] ModellStand modellAt(std::size_t entity, double ms) const;
    // Alle .md3, die ueber die Karte hinaus gebraucht werden: Schadens- und
    // Benutzmodelle (_d1/_u1) und die Bruchstuecke. Zum Vorladen.
    [[nodiscard]] std::vector<std::string> nebenModelle() const;

    // Alle Klaenge der Mover mit soundSet bis endeMs, nach Zeit geordnet.
    [[nodiscard]] std::vector<MoverKlang> klaenge(double endeMs) const;
    // Wo der Klang eines Modells zu hoeren ist: die Mitte des Modells am
    // aktuellen Ort (CalcTeamDoorCenter).
    void klangOrt(int modell, double ms, float out[3]) const;

    // Die Bahn eines Movers: Stuecke von Ort zu Ort (TR_*_STOP) oder ruhend.
    struct Stueck {
        double abMs = 0.0;
        double dauerMs = 0.0;     // 0: ruhend auf `von`
        float von[3]{};
        float nach[3]{};
        bool linear = false;      // TR_LINEAR_STOP statt TR_NONLINEAR_STOP
        // rc605 (Ende): blockiert - G_MoverTeam schiebt trTime um ein Bild weiter
        // ("Push up time so it doesn't wiggle when blocked"): dieselbe Fahrt, ab abMs
        // um versatzMs spaeter auf der Bahn (fortsetzung: kein neuer Start).
        double versatzMs = 0.0;
        bool fortsetzung = false;
    };
    struct Mover {
        int modell = 0;
        std::size_t entity = 0;
        std::string klasse;
        std::string soundSet;                     // leer: stumm
        float mitte[3]{};                         // Mitte des Modells, bei Ursprung 0
        std::vector<Stueck> bahn;                 // leer: steht auf origin0
        float origin0[3]{};
        float angles0[3]{};
        // func_rotating: Winkelgeschwindigkeit (Grad je Sekunde) je Achse
        float drehung[3]{};
        bool drehAnfang = false;                  // START_ON
        std::vector<double> drehUm;               // jedes use schaltet um
        // func_bobbing: TR_SINE
        float bobDelta[3]{};
        float bobBasis[3]{};                      // s.origin, ohne Phasenversatz
        double bobPeriodeMs = 0.0;                // 0: kein func_bobbing
        double bobPhase = 0.0;                    // "phase", Anteil der Periode
        bool bobAnfang = false;
        std::vector<double> bobUm;                // jedes use schaltet um
        // F4b (B4b-3): func_bobbing ohne START_OFF - ab hier steht es auf pos1 = (0,0,0) (Use_BinaryMover). < 0: nie.
        double binaerAb = -1.0;
        // TESTER1811: func_pendulum - apos TR_SINE um ROLL (SP_func_pendulum, g_mover.cpp:2477-2511 OpenJK, :2681-2715 MD9)
        float pendelGrad = 0.0F;                  // trDelta[2]: "speed" (Vorgabe 30), der Ausschlag in Grad
        double pendelPeriodeMs = 0.0;             // trDuration = 1000 / freq (int); 0: kein func_pendulum
        double pendelStartMs = 0.0;               // trTime = trDuration * "phase" (int)
        // Sichtbarkeit: Umschaltzeiten (func_wall/func_usable START_OFF)
        bool sichtbarAnfang = true;
        std::vector<double> umschalten;
        // ... oder feste Zustaende ab einer Zeit (func_breakable: weg ab
        // dem Bruch; func_train: EF_NODRAW an einem INVISIBLE-path_corner).
        // Gibt es welche, gelten sie statt `umschalten`.
        std::vector<std::pair<double, bool>> sichtAb;
        // func_train: die Winkel in Stuecken (TURN_TRAIN/YAW_TRAIN, 2000 ms,
        // Reached_Train). von/nach sind hier Winkel. Leer: angles0.
        std::vector<Stueck> drehBahn;
    };
    [[nodiscard]] const std::vector<Mover>& mover() const { return mover_; }

    // rc601 (bewegung, teil 3): der moverState einer func_door zur Zeit ms
    // (0 MOVER_POS1, 1 MOVER_POS2, 2 MOVER_1TO2, 3 MOVER_2TO1) und ob sie
    // verriegelt ist (MOVER_LOCKED) - die Wegsuche der NPCs fragt beides
    // (is_valid, g_navigator.cpp:584-622 MD). -1 fuer andere Modelle.
    [[nodiscard]] int tuerZustand(int modell, double ms, bool* verriegelt = nullptr) const;

private:
    struct TuerWechsel {
        double ms = 0.0;
        int zustand = 0;
        bool verriegelt = false;
    };
    std::map<int, std::vector<TuerWechsel>> tuerWechsel_;   // Modell -> Wechsel (rc601 bewegung)
    std::vector<Mover> mover_;
    std::vector<int> nachModell_;   // Modell -> Index in mover_, -1
    std::vector<FxRunnerStart> fx_;
    std::vector<FxRunnerStart> strahl_;   // rc604: fx_target_beam
    std::vector<std::pair<std::size_t, double>> entityUse_;   // rc604: Fallen, Ionenkanonen, Wachgeschuetze
    std::vector<Oeffnung> auf_;
    std::vector<Bruch> bruch_;
    std::vector<ObjektWurf> wuerfe_;   // Pruefung 4b
    std::vector<BruchEffekt> bruchFx_;
    std::vector<Truemmer> truemmer_;
    std::vector<KartenKlang> bruchKlang_;
    std::vector<KartenKlang> lautsprecher_;
    std::vector<Bildschirmtext> texte_;
    std::vector<Quetschung> quetsch_;   // rc605 (Ende)
    std::vector<LichtSchaltung> licht_;
    // misc_model_breakable: Entity -> Anfangszustand und Wechsel (ms, Modell;
    // leer = unsichtbar). Das erste Element gilt ab -unendlich.
    struct ModellWechsel {
        double ms = 0.0;
        std::string modell;
        bool angehalten = false;
    };
    std::map<std::size_t, std::vector<ModellWechsel>> modellWechsel_;
};

// rc601 (bewegung, teil 3): pos1/pos2 einer func_door wie SP_func_door
// (g_mover.cpp:1553-1566 MD, START_OPEN schon vertauscht). false: keine Tuer.
[[nodiscard]] bool tuerStellungen(const MapEntity& e, const BspGeometry& geo, float pos1[3], float pos2[3]);

// EvaluateTrajectory fuer TR_LINEAR_STOP und TR_NONLINEAR_STOP
// (bg_misc.cpp:501): nichtlinear ist sin(90 Grad * Anteil) - schnell los,
// weich aus. Fuer Proben offen.
[[nodiscard]] float moverAnteil(double seitMs, double dauerMs, bool linear);

}  // namespace bhed
