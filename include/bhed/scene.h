// scene.h - wo jede Figur steht und was sie tut
//
// timeline.h sagt, WANN welcher Befehl laeuft. camtrack.h macht daraus die
// Kamerabahn. Diese Datei macht dasselbe fuer die FIGUREN: Ort, Blickrichtung
// und Animation zu jeder Zeit.
//
// Woher die Angaben kommen:
//
//   Startort      NPC_spawner in der Karte oder der .ent-Datei
//   Ortswechsel   set ( SET_ORIGIN, < x y z > )      - ein Sprung
//   Gehen         set ( SET_NAVGOAL, "name" )        - laeuft dorthin
//   Tempo         set ( SET_WALKING, true/false )
//   Animation     set ( SET_ANIM_BOTH, "BOTH_..." )  - wenn angegeben
//
// Die Geschwindigkeiten stehen in NPC_stats.cpp der Engine:
//     walkSpeed = 90, runSpeed = 300   (Einheiten je Sekunde)
//
// WAS DAS HIER NICHT KANN, und das ist wichtig:
//
//   * Keine Wegfindung. Die Engine schickt einen NPC ueber ein Netz aus
//     Wegpunkten um Hindernisse herum; hier geht es geradeaus zum Ziel.
//     Bei Zwischensequenzen stimmt das meistens, weil die Wegpunkte dicht
//     genug stehen - aber es ist eine Naeherung, keine Nachbildung.
//   * Keine Kollision mit Waenden. Eine Figur laeuft durch eine Wand, wenn
//     der Wegpunkt dahinterliegt. Senkrecht dagegen rechnet behaved seit
//     rc601 (Paket bewegung) wie Pmove: fallen, Stufen bis 18, am Boden
//     stehen - siehe schwerkraftEinrechnen unten.
//   * Die Animation beim Gehen waehlt im Spiel die Engine nach dem
//     Bewegungszustand. Hier wird sie aus SET_WALKING abgeleitet:
//     BOTH_WALK1 oder BOTH_RUN1, im Stehen BOTH_STAND1.
//
// Fuer das Abstimmen von Kamerafahrten gegen Sprache reicht das - man sieht,
// wo die Figuren stehen und wann sie sich bewegen. Fuer eine Vorschau, die
// dem Spiel bis auf den Zentimeter gleicht, reicht es nicht.
#ifndef BHED_SCENE_H
#define BHED_SCENE_H

#include "bhed/abwurf.h"   // Pruefung 3: was ein Tod fallen laesst
#include "bhed/pmanim.h"   // Zeitleiste 5: PmFigur (pmFigurVon)
#include "bhed/gesicht.h"   // Pruefung 4a: Blinzeln und Mimik
#include "bhed/bsp.h"
#include "bhed/navlauf.h"
#include "bhed/roff.h"
#include "bhed/saberkontakt.h"   // rc601 saber: SaberKontaktWerte
#include "bhed/script.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace bhed {

// KAMPF: der Kampfplan einer Figur (bhed/kampf.h) - hier nur der Name, damit eine Aenderung an kampf.h nicht
// alles neu uebersetzt, was scene.h einbindet. Wer den Plan liest, bindet bhed/kampf.h ein.
struct KampfPlan;
struct KampfQuelle;   // Stufe 2: was es braucht, den Kampf noch einmal zu rechnen (mit Klingenkontakt)

// Wie weit ein Kopf sich drehen kann, in Grad - und zwar ASYMMETRISCH.
//
// Gemeldet: "wenn ich Kopf und Oberkoerper aus mache, sieht es richtig aus.
// Nicht immer dreht sich der Oberkoerper mit dem Kopf mit."
//
// Beide Beobachtungen treffen zu, und beide haben denselben Grund: rc254
// hatte den FALSCHEN Weg der Engine nachgebaut.
//
// Es gibt zwei. `CG_PlayerAngles` (cg_players.cpp:3030) ist der alte Weg
// fuer MD3-Modelle - dort gibt es die Oberkoerperdrehung mit
// LOOK_SWING_SCALE, und dort habe ich sie abgeschrieben. Fuer GHOUL2-
// Modelle laeuft aber `CG_G2PlayerAngles` (ebenda:2479), und das ist ein
// eigener Zweig, der mit `return` endet, BEVOR jener Block je erreicht
// wird (ebenda:2881).
//
// Jedes Modell in Movie Duels ist ein .glm. Es gilt also der Ghoul2-Weg,
// und der dreht den Oberkoerper GAR NICHT dem Blick nach - nur die
// Brustwirbel bekommen ein Zehntel ab.
//
// Die Anschlaege stehen dort als nackte Zahlen (ebenda:2878):
//
//     vec3_t headClampMinAngles = {-25,-55,-10},
//            headClampMaxAngles = { 50, 50, 10};
//
// Also -55 bis +50 Grad im Gierwinkel, nicht symmetrisch. Davor klemmt
// CG_UpdateLookAngles noch auf +-70 (ebenda:2866), was hier nie bindet.
inline constexpr float kHeadYawClampMin = -55.0F;
inline constexpr float kHeadYawClampMax = 50.0F;

// Wie schnell sich eine Figur zu ihrem Watchtarget dreht, in Grad je
// Sekunde.
//
// Hergeleitet aus NPC_UpdateAngles (code/game/NPC_utils.cpp:288 ff.). Die
// Engine dreht nicht auf der Stelle und auch nicht exponentiell, sondern
// mit FESTEM Winkelschritt je Serverbild:
//
//     decay  = 60.0 + yawSpeed * 3;
//     decay *= 50.0f / 1000.0f;      // je 50-ms-Bild
//     error -= decay;                // gegen null, ohne zu ueberschiessen
//     viewangles[YAW] = targetYaw + error;
//
// Ein Serverbild sind 50 ms, also zwanzig je Sekunde. Der Faktor 50/1000
// und die zwanzig heben einander auf, und uebrig bleibt schlicht
//
//     Grad je Sekunde = 60 + yawSpeed * 3
//
// yawSpeed steht in den Werten des NPC; die Vorgabe ist 90
// (NPC_stats.cpp:1995), also 60 + 270 = 330. Eine Kehrtwende um 180 Grad
// dauert damit knapp 0,55 s - sichtbar, aber zuegig.
//
// SET_YAWSPEED setzt einen anderen yawSpeed; turnRateFor() rechnet ihn mit
// derselben Formel um. Ohne SET_YAWSPEED gilt diese Vorgabe.
inline constexpr float kNpcTurnDegPerSec = 60.0F + 90.0F * 3.0F;

// Dieselbe Rechnung fuer einen abweichenden yawSpeed, wie SET_YAWSPEED ihn
// setzt (Q3_Interface.cpp:3438 schreibt den Wert ungeprueft in die Werte
// des NPC).
[[nodiscard]] constexpr float turnRateFor(float yawSpeed) noexcept {
    const float rate = 60.0F + yawSpeed * 3.0F;
    // Ein negativer oder null-Wert wuerde die Figur nie ankommen lassen.
    // Die Engine kennt diesen Fall nicht - dort steht dann einfach nie
    // etwas an -, und genau das tun wir auch: der Rest bleibt stehen.
    return (rate > 0.0F) ? rate : 0.0F;
}

// --- Waffe und Lichtschwerter einer Figur ------------------------------
//
// Gemeldet: jede Zwischensequenz soll im Editor aussehen wie im Spiel -
// und dazu gehoert, was die Figuren in der Hand halten.
//
// Die Engine fuehrt das an ZWEI Stellen, und beide werden hier getrennt
// nachgebildet, weil sie auseinanderlaufen koennen:
//
//   ps.weapon / ps.saber[2]   der ZUSTAND (welche Waffe, welche Klingen an)
//   ent->weaponModel[2]       was wirklich in der Hand HAENGT (Ghoul2)
//
// Ein Beispiel, wo beides auseinanderfaellt, steht im Quelltext selbst:
// SET_WEAPON WP_NONE entfernt die Modelle (G_RemoveWeaponModels,
// g_client.cpp:2317), laesst aber ps.weapons[WP_SABER] stehen. Ein
// spaeteres SET_SABERACTIVE schaltet dann auf WP_SABER zurueck
// (Q3_SetSaberActive, Q3_Interface.cpp:6862 ff.), OHNE den Griff wieder
// anzuhaengen - und CG_AddSaberBladeGo zeichnet ohne Griffmodell keine
// Klinge (cg_players.cpp:13765: "modelIndex == -1 ... return").

// MAX_BLADES, q_shared.h - so viele Klingen kann ein Griff tragen.
inline constexpr int kMaxKlingen = 8;

// Eine Klinge. Die Laenge wird nicht gespeichert, sondern aus dem letzten
// Wechsel berechnet (klingenLaenge): die Engine laesst sie mit fester Rate
// wachsen und schrumpfen, also genuegt der Stand beim letzten Umschalten.
struct KlingenZustand {
    bool an = false;           // blade[i].active
    double seitMs = -1.0e9;    // letzter Wechsel oder Neustart der Laenge
    float laengeDann = 0.0F;   // Laenge zu seitMs
    float max = 32.0F;         // lengthMax (wp_saberLoad.cpp:630: 32)
    float radius = 3.0F;       // SABER_RADIUS_STANDARD (wp_saber.h:57)
    // Aufgeloeste Farbe, klein geschrieben: "red", "blue", "xff3f00" ...
    // NIE "random" - das wird beim Aufbau festgelegt (saberFarbeAufloesen).
    std::string farbe;
};

// Ein Schwert (ps.saber[n]).
struct SaberZustand {
    // Index in Actor::saberArten. -1 heisst: die NULLSTRUKTUR, die ein NPC
    // ohne `saber`-Schluessel hat - gi.Malloc(..., qtrue) loescht den
    // Client (NPC_spawn.cpp:2422), also numBlades 0 und kein Modell.
    int art = -1;
    int numBlades = 0;
    std::array<KlingenZustand, kMaxKlingen> klinge{};
};

// Was an einem Handbolzen haengt (ent->weaponModel[n]).
struct HandBelegung {
    int modell = -1;          // Index in Actor::modelle, -1 heisst: nichts
    bool istSaber = false;    // der Griff von saber[n] - dann haengen Klingen daran
};

// Ein Modell aus SET_ADDLHANDBOLT_MODEL / SET_ADDRHANDBOLT_MODEL.
struct KinoModell {
    int modell = -1;          // Index in Actor::modelle, -1 heisst: frei
    bool links = false;       // handLBolt statt handRBolt
    // Pruefung 4b: nach dem Entfernen von Ghoul2-Modell 0 (ActorState::
    // koerperEntfernt) scheitert G2API_AttachG2Model - das Modell steht
    // unangehaengt an der Wurzel der Figur.
    bool anWurzel = false;
};
// So viele gleichzeitig angehaengte Kinomodelle werden gefuehrt. Die Engine
// kennt keine Grenze (siehe Kind::HandModell in Actor::at), die Skripte der
// Mod haengen nie mehr als eines auf einmal an.
inline constexpr int kMaxKinoModelle = 4;

struct ActorStep;   // weiter unten - ActorState zeigt auf ein Blickziel mit Spur

struct ActorState {
    float pos[3]{};
    float angles[3]{};
    // pitch_roll_for_slope: die Leiche liegt am Hang (ps.viewangles, CG_G2PlayerAngles "Dead entity").
    float leicheNick = 0.0F;
    float leicheRoll = 0.0F;
    std::string animation;   // leer heisst: keine bekannt

    // --- Der OBERKOERPER hat seine eigene Animation ----------------------
    //
    // Gemeldet: "ich denke manche Charaktere benutzen die falschen
    // Animationen."
    //
    // Bis rc251 landeten SET_ANIM_BOTH, SET_ANIM_UPPER und SET_ANIM_LOWER
    // alle im selben Feld - der letzte gewann fuer den ganzen Koerper. In
    // der Engine sind es ZWEI Knochen (bg_panimate.cpp:4848, 4864;
    // g_client.cpp:1353, 1544):
    //
    //     SETANIM_LEGS  -> rootBone        = "model_root"    (das Skelett)
    //     SETANIM_TORSO -> lowerLumbarBone = "lower_lumbar"  (ab der Taille)
    //
    // Ein UPPER laesst die Beine also in Ruhe. In den 40 Skripten der
    // Mission stehen 50 Bloecke mit SET_ANIM_UPPER, darunter reine
    // Oberkoerperanimationen wie TORSO_WEAPONIDLE2 - die bekamen bisher
    // auch die Beine.
    //
    // Leer heisst: der Oberkoerper folgt `animation`. Ein SET_ANIM_BOTH
    // setzt beide und LEERT dieses Feld wieder - danach gibt es keine
    // getrennte Oberkoerperspur mehr, genau wie in der Engine, wo BOTH
    // beide Knochen neu belegt.
    std::string torsoAnimation;
    double torsoStartMs = 0.0;
    bool torsoHold = false;
    // KAMPF (19.11.2026): das Tempo der Oberkoerperanimation als Vielfaches der animation.cfg
    // (PM_SaberStartTransAnim: Zuege des Lichtschwerts laufen je nach Stil und Schwert schneller
    // oder langsamer). 1: wie bisher.
    float torsoTempo = 1.0F;
    // KAMPF: ein Zug aus dem Kampfplan der Figur (bhed/kampf.h, Actor::kampf) spielt gerade -
    // sein Name ("TL2BR Att"), leer: keiner; ps.weaponstate == WEAPON_FIRING (die Klinge
    // schneidet: Bedingung fuer den Klingenkontakt, wp_saber.cpp:5074 OJ).
    std::string kampfZug;
    bool kampfFeuert = false;
    bool visible = true;
    // SET_MORELIGHT: der groessere Mindestzuschlag in R_SetupEntityLighting.
    bool mehrLicht = false;
    // Endgueltig fort (remove / kill), nicht nur unsichtbar. Ein
    // spaeteres SET_INVISIBLE "false" holt sie nicht zurueck.
    bool removed = false;
    // Endrunde rc608: EF_NODRAW einer Droiden-Leiche (DeadThink) - nicht gezeichnet, fuer Spuren noch da.
    bool nurUnsichtbar = false;
    // Die Klinge brennt.
    //
    // Aus SET_SABERACTIVE. Der KLANG dazu haengt an der Zeitleiste (siehe
    // TimelineEvent::Kind::Saber) - hier steht der Zustand, den die
    // Ansicht braucht: eine Klinge zeichnet man nur, solange sie an ist.
    bool saberActive = false;
    // Wann die Klinge zuletzt an- oder ausgeschaltet wurde.
    //
    // Gemeldet: "die Animationsgeschwindigkeit, wie schnell das Saber
    // gezogen und gerendert wird - es wird naemlich momentan instant
    // gerendert."
    //
    // Stimmt: behaved sprang von 0 auf volle Laenge. Die Engine laesst sie
    // WACHSEN (cg_players.cpp:7386):
    //
    //     length += lengthMax/10 * cg.frametime/100;
    //
    // Das sind lengthMax/1000 je Millisekunde - also genau EINE SEKUNDE
    // von null bis voll, unabhaengig von der Laenge der Klinge. Beim
    // Ausschalten dasselbe mit `-=` (ebenda:7336).
    double saberSinceMs = -1.0e9;

    // --- Waffe und Schwerter, wie die Engine sie fuehrt ------------------
    //
    // saberActive oben bleibt die Kurzfassung: "irgendeine Klinge ist an"
    // (ps.SaberActive()). Die Einzelheiten stehen hier.
    //
    // ps.weapon, z.B. "WP_BLASTER". LEER heisst: unbekannt - keine .npc
    // zur Figur. Dann gilt das alte Verhalten: Schwertbefehle wirken, als
    // halte die Figur ein Schwert, und gezeichnet wird keine Waffe.
    std::string waffe;
    // ps.weapons[WP_SABER]. SET_WEAPON WP_NONE laesst es stehen
    // (G_SetWeapon, Q3_Interface.cpp:3427 ff. raeumt die Liste nicht).
    bool hatSaber = false;
    // ps.dualSabers - saber[1] zaehlt nur, wenn das gesetzt ist.
    bool dualSabers = false;
    std::array<SaberZustand, 2> saber{};
    // [0] rechte Hand (handRBolt), [1] linke (handLBolt).
    std::array<HandBelegung, 2> hand{};
    std::array<KinoModell, kMaxKinoModelle> kino{};
    int kinoLetztes = -1;     // ent->cinematicModel: das zuletzt angehaengte
    // Pruefung 4b: vor dem ersten Add steht ent->cinematicModel auf 0 (die
    // Entity ist genullt) - ein Remove davor nimmt Ghoul2-Modell 0, die Figur
    // selbst (G2API_RemoveGhoul2Model). Dann zeichnet der Renderer weder sie
    // noch, was an ihren Bolzen haengt (G2_Sort_Models nimmt nur Kinder
    // gueltiger Modelle).
    bool kinoNieGesetzt = true;
    bool koerperEntfernt = false;
    // Der Summton, der gerade laeuft - leer heisst keiner. Fuer die
    // Tonseite: sie soll ihn als Schleife an der Figur spielen.
    //
    // CG_StopWeaponSounds (cg_players.cpp:7101 ff.): EIN Ton je Figur,
    // immer der soundLoop von saber[0], solange ps.weapon WP_SABER ist und
    // irgendeine Klinge an ist - unabhaengig davon, wie lang sie gerade ist.
    std::string saberLoop;

    // --- Schiesst gerade ---------------------------------------------------
    //
    // Gemeldet: "es fehlt noch die Schussanimation der Super Battle
    // Droids."
    //
    // Sie steht nicht als Animation im Skript. Dort steht nur
    // SET_FIRE_WEAPON, und der Rest passiert in der Engine:
    // Q3_SetFireWeapon (Q3_Interface.cpp:4523) setzt SCF_FIRE_WEAPON,
    // NPC_BSDefault (AI_Default.cpp:742) ruft daraufhin je Bild
    // WeaponThink(), das ueber ShootThink() BUTTON_ATTACK setzt - und ERST
    // der Bewegungsschritt waehlt die Animation (bg_pmove.cpp:13810 ff.):
    //
    //     PM_SetAnim( pm, SETANIM_TORSO, BOTH_ATTACK3,
    //                 SETANIM_FLAG_OVERRIDE|SETANIM_FLAG_HOLD
    //                 |SETANIM_FLAG_RESTART );
    //
    // Vier Glieder zwischen Skriptzeile und Bild. Deshalb war nichts zu
    // sehen: behaved kannte nur das erste.
    bool firing = false;
    // Wann das Feuern begann. DER Bezugspunkt fuer den Takt.
    //
    // Beim Nachrechnen eines Protokolls aufgefallen: der Takt hing vorher
    // an animStartMs, dem Beginn der ANIMATION. In md_ga_jedi steht der
    // bei 0, das Feuern beginnt aber bei 47400 - die Schuesse lagen damit
    // auf Vielfachen von 750 seit dem Skriptanfang statt seit dem ersten
    // Schuss. Sichtbar wird das als bis zu einen Takt versetzter erster
    // Schuss.
    //
    // In der Engine zaehlt NPCInfo->shotTime, und das faengt an, wenn das
    // Feuern anfaengt (NPC_combat.cpp:1220).
    double firingSinceMs = 0.0;
    // SET_SHOT_SPACING, in Millisekunden. Der Abstand zwischen zwei
    // Schuessen - und damit, wie oft die Animation neu anfaengt
    // (SETANIM_FLAG_RESTART). Vorgabe: einmal je Sekunde.
    float shotSpacingMs = 1000.0F;
    bool moving = false;
    // Mit welchem Faktor die Animation laeuft. 1 heisst: wie in der .cfg.
    // Siehe kAnimSpeedWalk oben - ohne das rutschen die Fuesse.
    float animSpeed = 1.0F;
    bool crouched = false;

    // Die Animation haelt, statt zu wiederholen.
    //
    // set ( SET_ANIM_HOLDTIME_BOTH, -1 ) heisst: einfrieren. In Ravens 1510
    // Skripten steht das 510 von 721 Mal, also bei 71 % - ohne diese
    // Unterscheidung laufen Gesten und Posen in Endlosschleife, wo sie
    // stehenbleiben sollten.
    bool holdAnim = false;
    // Ab wann die Animation laeuft. Ohne diesen Bezug beginnt jede
    // Animation bei Null der Zeitleiste statt bei ihrem Einsatz.
    double animStartMs = 0.0;

    // --- Der Uebergang zur vorigen Animation -----------------------------
    //
    // Gemeldet: "es gibt manchmal keine Transition sondern es springt
    // einfach von Animation zu Animation."
    //
    // Im Quelltext nachgesehen, und es steht anders da als erwartet.
    // Ghoul2 mischt NICHT zwei laufende Animationen. Beim Umschalten wird
    // die alte Stellung EINGEFROREN - ghoul2_shared.h:97 sagt es
    // ausdruecklich: geblendet wird "zur und von der zuletzt gespielten
    // Frame desselben Knochens", Frame in der Einzahl. Der eingefrorene
    // Stand bewegt sich waehrend des Uebergangs nicht mehr.
    //
    // Deshalb genuegen vier Angaben statt eines zweiten Abspielers:
    //
    //   prevAnimation    welche Animation vorher lief
    //   prevAnimSinceMs  wie weit sie beim Umschalten war - EINGEFROREN
    //   blendStartMs     wann umgeschaltet wurde
    //   blendMs          wie lange der Uebergang dauert
    //
    // prevAnimation leer heisst: kein Uebergang.
    std::string prevAnimation;
    double prevAnimSinceMs = 0.0;
    bool prevHoldAnim = false;
    double blendStartMs = 0.0;
    double blendMs = 0.0;

    // --- Der Uebergang des OBERKOERPERS, fuer sich -----------------------
    //
    // In der Engine sind Beine und Oberkoerper zwei Knochenanimationen
    // ("model_root" und "lower_lumbar"), und JEDE blendet fuer sich von
    // ihrem letzten Bild (PM_SetAnimFinal setzt BONE_ANIM_BLEND je Knochen).
    // Bis hierher gab es nur EINEN Uebergang fuer die ganze Figur; ein
    // SET_ANIM_UPPER sprang deshalb hart, und beim Uebergang der Beine
    // blieb der Oberkoerper auf seinem neuen Bild stehen.
    //
    // Dieselben vier Angaben wie oben. Leer heisst: kein eigener Uebergang.
    std::string torsoPrevAnimation;
    double torsoPrevSinceMs = 0.0;
    double torsoBlendStartMs = 0.0;
    double torsoBlendMs = 0.0;

    // Zeitleiste 4: die Anim-Timer der Engine (legsAnimTimer, torsoAnimTimer)
    // als Endzeit - < 0 keiner, 1e300 haelt immer (SET_ANIM_HOLDTIME -1).
    // Die Aufnahme braucht sie: solange ein Timer laeuft, setzt PM_Footsteps
    // die Beine nicht neu (PM_SetAnimFinal, bodyPlay). Pruefung 2: die
    // Todesanimation fragt den der Beine ab (G_CheckSpecialDeathAnim,
    // bhed/todesanim.h; < 0 dort Timer 0, 1e300 dort -1).
    double beineTimerBisMs = -1.0;
    double torsoTimerBisMs = -1.0;
    // Zeitleiste 4: wie weit der Rumpf gegen die Beine gedreht ist (Grad) -
    // cgame dreht die Beine zur Laufrichtung (CG_PlayerLegsYawFromMovement)
    // und den Rumpf zurueck zum Blick (CG_G2ClientSpineAngles). angles[1]
    // ist dann die Gier der Beine. Bisher nur beim Aufnehmen gesetzt.
    float rumpfGier = 0.0F;

    // Wohin die Figur schaut, wenn ein SET_LOOK_TARGET gesetzt ist.
    bool hasLookTarget = false;
    float lookAt[3]{};

    // Wohin die Figur sich DREHT, wenn ein SET_WATCHTARGET gesetzt ist.
    //
    // watchFromYaw und watchStartMs halten fest, wo sie stand, als das Ziel
    // gesetzt wurde: die Engine dreht nicht auf der Stelle, sondern mit
    // fester Winkelgeschwindigkeit (siehe kNpcTurnDegPerSec).
    bool hasWatchTarget = false;
    float watchAt[3]{};
    const ActorStep* watchStep = nullptr;   // mit Spur: das Ziel bewegt sich (rc597)
    float watchFromYaw = 0.0F;
    double watchStartMs = 0.0;
    // Die geltende Drehrate in Grad je Sekunde. Vorgabe, bis ein
    // SET_YAWSPEED etwas anderes sagt.
    float turnDegPerSec = kNpcTurnDegPerSec;
    // rc601 (bewegung, gemeinsam mit saber): der Verhaltenszustand aus
    // SET_BEHAVIOR_STATE, gross geschrieben ("BS_CINEMATIC"). Leer heisst
    // BS_DEFAULT. Ein NPC_spawner mit spawnflags 32 (SFB_CINEMATIC) beginnt in
    // BS_CINEMATIC (NPC_SetMiscDefaultData, NPC_spawn.cpp:315-319).
    std::string verhalten;
    // rc601 (saber): client->saberCollisions aus SET_SABERCOLLISIONS - nur
    // Movie Duels (Q3_Interface.cpp:10307-10325 MD). Zusammen mit
    // BS_CINEMATIC laesst es die Klingen klirren (G_InCinematicSaberAnim,
    // wp_saber.cpp:5325 MD). OpenJK kennt den Befehl nicht.
    bool saberKollisionen = false;
};

// Welchen Koerperteil ein Animations- oder Haltebefehl trifft.
//
// Die Engine kennt die drei als SETANIM_TORSO, SETANIM_LEGS und ihre
// Vereinigung SETANIM_BOTH (bg_public.h:166 ff.). Sie landen auf
// verschiedenen Knochen, siehe torsoAnimation in ActorState.
enum class AnimPart : std::uint8_t { Both, Upper, Lower };

// Ein Schritt in der Bahn einer Figur.
struct ActorStep {
    enum class Kind : std::uint8_t {
        Teleport, WalkTo, Face, Anim, Show, Hide, Hold, Look, Crouch,
        // SET_MORELIGHT (value 1/0): RF_MORELIGHT in OpenJK, RF_MINLIGHT in Movie Duels.
        MehrLicht,
        // SET_WATCHTARGET - die Figur DREHT SICH zu einer Entity.
        //
        // Gemeldet: "die Rotationen fehlen von den Charakteren, wenn
        // Charaktere sich drehen und sich anschauen."
        //
        // Nicht dasselbe wie Look. SET_LOOK_TARGET dreht in der Engine nur
        // den KOPF und ein Stueck des Oberkoerpers (cg_players.cpp:3319 ff.,
        // CG_UpdateAngleClamp mit Anschlaegen). SET_WATCHTARGET dreht den
        // ganzen Koerper - NPC_behavior.cpp:256 ff.:
        //
        //     vectoangles( viewvec, viewangles );
        //     NPCInfo->lockedDesiredYaw = NPCInfo->desiredYaw
        //                               = viewangles[YAW];
        //
        // mit dem Vermerk daneben: "NOTE: this will override any angles set
        // by NPC_MoveToGoal". Deshalb gewinnt Watch hier gegen die
        // Laufrichtung.
        //
        // In den 24 Skripten von md_ga_jedi kommt SET_WATCHTARGET 39 mal
        // vor - haeufiger als SET_LOOK_TARGET (31 mal).
        Watch,
        // SET_YAWSPEED - wie schnell sich die Figur dreht.
        //
        // Eigene Schrittart statt eines Feldes im Watch-Schritt: yawSpeed
        // gehoert in der Engine zu den Werten des NPC, nicht zum Blickziel.
        // Es kann vor, zwischen oder nach mehreren SET_WATCHTARGET stehen
        // und gilt fuer alle folgenden.
        //
        // value traegt die fertige Drehrate in Grad je Sekunde, nicht den
        // rohen yawSpeed - umgerechnet mit turnRateFor(), damit die Formel
        // an EINER Stelle steht.
        TurnRate,
        // remove ( "name" ) und kill ( "name" ) - die Entity ist FORT.
        //
        // Nicht dasselbe wie Hide. SET_INVISIBLE laesst sich mit einem
        // SET_INVISIBLE "false" zuruecknehmen; remove nicht - die Engine
        // gibt die Entity frei (CQuake3GameInterface::Remove,
        // Q3_Interface.cpp:9712, ruft Q3_RemoveEnt fuer JEDE Entity dieses
        // targetname). Danach gibt es nichts mehr, was ein spaeterer Befehl
        // wieder sichtbar machen koennte.
        //
        // Deshalb eine eigene Art und kein Hide: ein Hide, auf das im Skript
        // ein SET_INVISIBLE "false" folgt, waere sonst wieder da.
        Gone,
        // SET_SABERACTIVE - die Klinge an oder aus. value 1 heisst an.
        Saber,
        // SET_FIRE_WEAPON - value 1 heisst an.
        Fire,
        // SET_SHOT_SPACING - value ist der Abstand in Millisekunden.
        ShotSpacing,
        // move ( <ziel>, <winkel>, <dauer> ) und rotate ( <winkel>, <dauer> )
        //
        // Die beiden fehlten, und sie sind nicht selten: in den 64
        // Skripten aus MD_Maps_Ep1/2/4/6 kommt move 85 mal vor und rotate
        // 86 mal - zusammen oefter als alle set-Befehle. Damit standen
        // Tueren, Plattformen und die fliegenden Schiffe still.
        Glide,   // move: Ort UND Winkel ueber eine Dauer
        Turn,    // rotate: nur der Winkel
        // play ( "PLAY_ROFF", "<datei>" ) - die Entity folgt einer
        // aufgezeichneten Bahn (bhed/roff.h). Ort UND Winkel, ab dem Stand
        // beim Befehl (Q3_Interface.cpp:10704: pos1/pos2 = currentOrigin/
        // currentAngles). text traegt den Namen aus dem Skript.
        Roff,
        // SET_WEAPON - text ist der Waffenname (WP_...) oder "drop",
        // index das Weltmodell in Actor::modelle (-1: keines).
        // Q3_SetWeapon / G_SetWeapon, Q3_Interface.cpp:3410 ff.
        Waffe,
        // SET_SABER1 / SET_SABER2 - slot 0/1, text der .sab-Name oder
        // "none"/"remove", index die Art in Actor::saberArten.
        // WP_SetSaber, wp_saberLoad.cpp:3075 ff.
        SaberWahl,
        // SET_SABER1_COLOR1/2, SET_SABER2_COLOR1/2 - slot, index die Klinge
        // (0 oder 1), text die aufgeloeste Farbe. WP_SaberSetColor,
        // wp_saberLoad.cpp:3141.
        SaberFarbe,
        // SET_SABER1BLADEON/OFF, SET_SABER2BLADEON/OFF - slot, index die
        // Klinge, value 1 an / 0 aus. Q3_SetSaberBladeActive,
        // Q3_Interface.cpp:6912 ff.
        KlingeSchalter,
        // SET_ADDRHANDBOLT_MODEL / SET_ADDLHANDBOLT_MODEL (value 1, slot 0
        // rechts / 1 links, index das Modell) und SET_REMOVE*HANDBOLT_MODEL
        // (value 0). Q3_AddRHandModel & Co., Q3_Interface.cpp:6321 ff.
        HandModell,
        // rc601 (bewegung, gemeinsam mit saber): SET_BEHAVIOR_STATE - text
        // ist der BS_-Name, gross geschrieben. Q3_SetBState,
        // Q3_Interface.cpp:2608 ff.
        Verhalten,
        // rc601 (saber): SET_SABERCOLLISIONS - value 1 bei "true", sonst 0
        // (Q_stricmp("true", data), Q3_Interface.cpp:10307 MD).
        SaberKollision,
        // rc601 (bewegung): SET_DYAW und SET_VIEWTARGET - der Wunschwinkel
        // (NPCInfo->desiredYaw), zu dem sich die Figur mit ihrer Drehrate
        // dreht (Q3_SetDYaw, Q3_Interface.cpp:2832). value ist der Winkel,
        // endMs das Ende von TID_ANGLE_FACE (NPC_UpdateAngles meldet es,
        // sobald der Winkel steht). Bei SET_VIEWTARGET traegt text das Ziel.
        Wunschgier,
        // KAMPF a (21.11.2026): SET_FORCE_<Kraft> - text die Kraft ("FP_LIGHTNING"), value 1 bei "true" (ohne
        // Gross/klein), sonst 0 (Q3_SetForcePower, Q3_Interface.cpp:6654 MD / :5986 OJ: ps.forcePowersForced). Bei
        // SET_FORCE_PUSH_FAKE ist text "PUSH_FAKE": das Spiel stoesst bei jedem Befehl, auch bei "false"
        // (Q3_Interface.cpp:10210 MD, :9502 OJ werten den Wert nicht aus). Die Wirkung rechnet bhed/kampf.h.
        Macht,
        // KAMPF a: SET_FORCE_<Kraft>_LEVEL n (Q3_SetForcePowerLevel) - text die Kraft, value die Stufe (atoi).
        MachtStufe,
        // KAMPF a: SET_NO_FORCE - value 1 bei "true" (SCF_NO_FORCE: keine Kraft wirkt auf die Figur,
        // ForceLightningDamage wp_saber.cpp:10985 OJ).
        KeineMacht,
        // KAMPF b1 (22.11.2026): SET_ALT_FIRE - value 1 bei "true" (ohne Gross/klein; Q3_SetAltFire setzt bzw. loescht SCF_ALT_FIRE
        // und ruft ChangeWeapon, Q3_Interface.cpp:5066 OJ / :5392 MD). Die Wirkung rechnet bhed/kampf.h.
        AltFeuer,
    };

    Kind kind = Kind::Teleport;
    double startMs = 0.0;
    double endMs = 0.0;
    float from[3]{};
    float to[3]{};
    std::string text;        // Animationsname oder Wegpunktname
    float value = 0.0F;      // Haltezeit in ms, oder 1/0 fuer an/aus
    // Bei Glide und Turn: Winkel von und nach. Getrennt von from/to, weil
    // move BEIDES auf einmal aendert.
    float fromAng[3]{};
    float toAng[3]{};
    // Glide: nur wenn `move` Winkel angibt, aendert es die Winkel. Die
    // Engine laesst apos sonst in Ruhe (Q3_Lerp2Pos, Q3_Interface.cpp:8098
    // "if ( angles != NULL )").
    bool mitWinkel = true;
    // Glide: TR_LINEAR_STOP statt TR_NONLINEAR_STOP - der Kartenschluessel
    // "linear" (alt_fire, g_mover.cpp:648).
    bool linear = false;
    // Bei Anim und Hold: welcher Koerperteil gemeint ist.
    //
    // Ein eigenes Feld und kein Zahlenwert in `value`: dort steht bei Hold
    // schon die Haltezeit, und zwei Bedeutungen in einem Feld sind genau
    // die Art Doppelbelegung, die spaeter niemand mehr auseinanderhaelt.
    AnimPart part = AnimPart::Both;
    // Bei den Waffen- und Schwertschritten: welches Schwert (0/1) bzw.
    // welche Hand, und ein Index (Art, Klinge oder Modell - siehe Kind).
    int slot = 0;
    int index = -1;
    // Bei Roff: die gelesene Datei und die daraus aufaddierte Bahn (ab
    // from/fromAng). Geteilt, weil Schritte oft kopiert werden und eine
    // Bahn wie skiff_roff1 3800 Bilder hat.
    std::shared_ptr<const bhed::Roff> roff;
    std::shared_ptr<const RoffBahn> roffBahn;
    // Bei Roff: laeuft sie auf einer Figur (NPC, client) oder einem Mover?
    // Die Engine hat dafuer zwei Wege, siehe roffStand().
    bool roffFigur = false;
    // rc608 Teil 5: der Totenlauf (planeTotenlauf): nur der Ort, die Figur bleibt in ihrer Todesanimation.
    bool nurOrt = false;
    // KAMPF c1: eine Schmerzanimation aus G_Damage (SzenenHilfe::schmerzen) - NPC_SetAnim mit SETANIM_FLAG_HOLD setzt den Timer des
    // Oberkoerpers auch bei SETANIM_BOTH (die Laenge), die Universal directional pain danach torsoAnimTimer = 400 (endMs). Der Plan sieht
    // so, was PM_PainAnim( ps.torsoAnim ) im Spiel sieht (ClientEvents MD: cancel_firing).
    bool schmerz = false;
    bool leicheWeg = false;   // das Gone von NPC_RemoveBody (leichenEntfernen rechnet es neu)
    // Endrunde rc608: DeadThink setzt bei Droiden nur EF_NODRAW (NPC.cpp MD/OJ); die Entity und ihr Inhalt bleiben.
    bool nurUnsichtbar = false;
    Path path;               // welche Zeile im Skript
    // SET_WATCHTARGET auf eine andere FIGUR (rc597): ihre Bahn ab startMs,
    // alle spurSchrittMs abgetastet - der Blick folgt ihr wie in der Engine,
    // die den aktuellen Ort des Ziels nimmt. Leer: das Ziel steht still.
    std::vector<std::array<float, 3>> spur;
    double spurSchrittMs = 50.0;
    std::string fremd;       // aus einem anderen Skript (dann path leer)
    Path fremdPfad;          // dann: die Zeile in jenem Skript
    // --- Paket bewegung (rc601) -------------------------------------------
    // WalkTo: dieses Stueck wurde unterwegs abgeschnitten (ein neues Ziel,
    // SET_NAVGOAL "NULL", ein anderes Tempo, SET_ORIGIN, kill). `to` ist dann
    // der Ort beim Schnitt, nicht das Laufziel. Ein Stueck mit demselben
    // `path` kann darauf folgen - die Engine steuert jedes Denkbild neu
    // (STEER::Activate, g_navigator.cpp:3942), ein Weg ist kein fester Plan.
    bool teilweg = false;
    // WalkTo: das Laufziel (NPCInfo->goalEntity), auch wenn `to` nach einem
    // Schnitt woanders liegt (Teil 4, navZieleOhneWeg).
    float laufZiel[3]{};
    // Teleport: ein SET_ORIGIN aus dem Skript. Die Schwerkraft nimmt dann
    // seine Hoehe (G_SetOrigin setzt den Ort genau). Eingefuegte Spruenge
    // (der Halt beim kill, Vorschauen der Missions-Ansicht) aendern nur X/Y.
    bool echterSprung = false;
    // --- Paket bewegung (rc601, Wege wie im Spiel) -------------------------
    // WalkTo: die Bahn Denkbild fuer Denkbild aus planeLauf (bhed/navlauf.h).
    // Der Ort kommt dann aus ihr (wegOrtBei), from/to sind nur Anfang und
    // Ende dieses Stuecks. Leer: linear von from nach to - so rechnen die
    // Vorschauen des Missions-Tabs, die from/to verschieben.
    std::shared_ptr<const LaufPlan> lauf;
    // WalkTo: in diesem Stueck sieht UpdateGoal die Ankunft (NPC_ReachedGoal,
    // TID_MOVE_NAV erledigt), sonst -1.
    double ankunftMs = -1.0;
};

// rc601 (bewegung, Wege): wo ein WalkTo-Stueck zur Zeit t die Figur hat -
// aus seiner Bahn, sonst linear. Vor startMs der Anfang, nach endMs das Ende.
void wegOrtBei(const ActorStep& st, double t, float out[3]);
// rc605 (Ende): die Szene endet bei `ms` (Kartenwechsel): Schritte danach fallen
// weg, ein laufender Weg endet am Ort zu dieser Zeit, durationMs hoechstens ms.
void szeneEndetBei(struct Scene& s, double ms);
// rc605 (Ende): der Oberkoerper eines NPC mit Waffe in WEAPON_IDLE (PM_TorsoAnimation)
// - leer: er folgt den Beinen. Siehe scene.cpp.
[[nodiscard]] std::string npcWaffenTorso(const std::string& waffe, const std::string& beine, const std::string& klasse,
                                         bool zweiPistolen, bool gehTaste, bool geduckt, bool spieler = false);
// ... und bewegt sie sich dann (ucmd.forwardmove/rightmove, also die
// Laufanimation)? Ohne Bahn: zwischen startMs und endMs.
[[nodiscard]] bool wegBewegtBei(const ActorStep& st, double t);

// Die Vorgabe fuer die Blendzeit, in Millisekunden.
//
// code/game/bg_public.h:176:  #define SETANIM_BLEND_DEFAULT 100
//
// Der Kommentar an PM_SetAnimFinal (bg_panimate.cpp:4625) sagt
// "// default blendTime=350" - der ist FALSCH und war es schon in JK2:
// codeJK2/game/bg_public.h:177 hatte 2002 ebenfalls 100, mit demselben
// veralteten Kommentar daneben. Movie Duels hat beides unveraendert
// uebernommen (code/game/bg_panimate.cpp:6023).
//
// Der Weg vom Skript bis zum Knochen, nachverfolgt:
//
//   SET_ANIM_BOTH -> Q3_SetAnimUpper/Lower -> SetUpperAnim/SetLowerAnim
//   (Q3_Interface.cpp:1955, 1985), und dort steht
//
//       NPC_SetAnim(ent, SETANIM_TORSO, animID,
//                   SETANIM_FLAG_RESTART|SETANIM_FLAG_HOLD|SETANIM_FLAG_OVERRIDE);
//
//   OHNE fuenftes Argument. Also greift die Vorgabe: 100 ms.
//
// 100 ms sind bei 20 Bildern je Sekunde ZWEI Bilder. Der Uebergang ist
// also da - er ist nur so kurz, dass er wie ein Sprung aussieht. Genau
// das war die Meldung.
inline constexpr double kSetAnimBlendDefault = 100.0;

// Wie weit ist der Uebergang? 0 heisst ganz die alte Stellung, 1 ganz die
// neue. Ohne Uebergang: 1.
//
// Die Grenzen kommen aus tr_ghoul2.cpp:1357 - geblendet wird NUR, solange
// 0 <= (jetzt - blendStart) < blendTime gilt. Davor und danach zaehlt
// allein die neue Animation.
[[nodiscard]] float blendFraction(const ActorState& st, double ms) noexcept;
// Dasselbe fuer den Uebergang des Oberkoerpers (torsoPrevAnimation).
[[nodiscard]] float torsoBlendFraction(const ActorState& st, double ms) noexcept;

// Ein aufgeloester .sab-Eintrag, so wie WP_SaberParseParms ihn in
// ps.saber[n] schreibt (wp_saberLoad.cpp:2894 ff.) - fuer EINE Figur und
// EIN Schwertfach, denn eine Farbe "random" wird je Figur und Fach
// festgelegt (saberFarbeAufloesen).
struct SaberArt {
    // Wie im Skript oder in der .npc genannt. Leer heisst: die Vorgaben
    // aus WP_SaberSetDefaults (wp_saberLoad.cpp:620 ff.) - so steht ein
    // Schwert nach SET_SABER1 "none" da, und so auch eines, dessen Name in
    // keiner .sab-Datei steht (WP_SaberParseParms kehrt dann nach den
    // Vorgaben zurueck).
    std::string name;
    int fach = 0;                // fuer saber[0] oder saber[1] aufgeloest
    bool gefunden = false;       // stand in den .sab-Dateien
    int modell = -1;             // der Griff, Index in Actor::modelle
    std::string typ;             // saberType, gross: SABER_STAFF ...
    std::string holsterPlatz;    // rc608 Teil 5: holsterPlace der .sab, leer: Vorgabe nach dem Typ
    std::string soundOn;
    std::string soundLoop;
    std::string soundOff;
    int numBlades = 1;
    int bladeStyle2Start = 0;
    bool zweihaendig = false;    // twoHanded   -> SFL_TWO_HANDED
    bool handgelenk = false;     // boltToWrist -> SFL_BOLT_TO_WRIST
    bool ohneKlinge = false;     // noBlade     -> SFL2_NO_BLADE
    bool ohneKlinge2 = false;    // noBlade2    -> SFL2_NO_BLADE2
    bool ohneLicht = false;      // noDlight    -> SFL2_NO_DLIGHT (rc608 Teil 10b)
    bool ohneLicht2 = false;     // noDlight2   -> SFL2_NO_DLIGHT2
    // Kampfstile als Bitmasken (1 << SS_*), siehe SaberDef.
    int stilGelernt = 0;
    int stilVerboten = 0;
    int stilEineKlinge = 0;
    // KAMPF: was die Zugwahl vom Schwert liest (saberInfo_t) - swingSound1..3, animSpeedScale,
    // maxChain, lungeAtkMove der .sab (wp_saberLoad.cpp).
    std::array<std::string, 3> schwungKlang{};
    float tempoSkala = 1.0F;
    int maxKette = 0;
    std::string ausfallZug;
    std::string bereitAnim;      // readyAnim (PM_SetSaberMove LS_READY)
    // Laenge, Radius und Farbe je Klinge; `an` bleibt hier immer aus.
    std::array<KlingenZustand, kMaxKlingen> klinge{};
    // rc601 (saber): was die .sab zum Beruehren sagt (blockSound, blockEffect,
    // noWallMarks, noIdleEffect, noClashFlare ...) - siehe bhed/saberkontakt.h.
    SaberKontaktWerte kontakt;
};

// Der Griff, den die Engine nimmt, wenn keiner genannt ist
// (DEFAULT_SABER_MODEL, bg_public.h:35).
inline constexpr const char* kStandardGriff = "models/weapons2/saber_1/saber_1.glm";

// Pruefung 4b: was die Schwerkraft eines Fahrzeugs (CLASS_VEHICLE) aus seiner
// .veh braucht (BG_VehicleSetDefaults/vehicleFields, bg_vehicleLoad.cpp:
// 500-830 OpenJK): type, gravity (Vorgabe 800), hoverHeight, hoverStrength,
// maxSlope (Vorgabe 0.65), friction, acceleration (Vorgabe 10, rc608 Teil 13e).
struct FahrzeugDaten {
    bool da = false;
    std::string typ;              // "VH_SPEEDER" ...
    float schwerkraft = 800.0F;   // VEH_DEFAULT_GRAVITY
    float schwebeHoehe = 0.0F;
    float schwebeKraft = 0.0F;
    float hang = 0.65F;           // VEH_DEFAULT_MAX_SLOPE
    float reibung = 0.0F;
    float beschleunigung = 10.0F;   // VEH_DEFAULT_ACCEL (g_vehicles.h:454 MD)
    bool reiterVerbergen = false;   // hideRider
    int haende = 0;                 // numHands: "if 2 hands, no weapons"
};

struct Actor {    std::string name;        // der Name aus dem affect
    // rc602: Index des Spawners in MapData::entities (-1: keiner). Eine
    // Kartenfigur ohne NPC_targetname heisst "<classname>#<index>".
    int kartenEntity = -1;
    bool kartenFigur = false;   // nur beim Kartenstart gespawnt, kein affect
    std::string npcType;     // NPC_type aus dem Spawner, falls gefunden
    std::string modelPath;   // vom Benutzer zugeordnet
    float start[3]{};
    float startAngles[3]{};
    bool haveStart = false;
    // Zeigt die Entity auf ein Brush-Modell? "model" "*12" -> 12.
    //
    // Das ist der Weg, auf dem Tueren, Plattformen und Raumschiffe zu ihrer
    // Geometrie kommen - sie haben kein .glm, sondern ein Stueck der Karte.
    // -1 heisst: keins.
    int brushModel = -1;
    // Kartenschluessel "linear" "1": gleichfoermig statt weich auslaufend.
    bool linearBewegung = false;
    std::vector<ActorStep> steps;

    // --- Was die Szene von der animation.cfg der Figur wissen muss --------
    //
    // Laenge einer Animation, wie die Engine sie fuer SETANIM_FLAG_HOLD
    // rechnet (bg_panimate.cpp:4721): (numFrames - 1) * |frameLerp|, mit
    // frameLerp = ceil(1000 / fps) in ganzen Millisekunden. Und frameLerp
    // selbst, fuer die Tempogrenze beim Gehen und Laufen.
    //
    // Leer, solange das Skelett nicht geladen ist - dann gibt es keine
    // Timer, und eine Animation laeuft wie bisher weiter.
    std::map<std::string, double> animDauerMs;
    std::map<std::string, double> bildDauerMs;

    // --- Nur fuer den Aufbau: was ueber affect-Bloecke erhalten bleibt ----
    //
    // SCF_WALKING und SCF_RUNNING sind zwei eigene Schalter am NPC
    // (Q3_Interface.cpp:4887 ff.), RUNNING geht vor (g_navigator.cpp:2909).
    // Vorher war es EIN bool, das jeder affect-Block zuruecksetzte - und
    // SET_RUNNING "false" liess die Figur gehen.
    bool gehSchalter = false;
    bool laufSchalter = false;
    // rc605 (Ende): BUTTON_WALKING aus NPC_ApplyScriptFlags je Zeit - SCF_WALKING
    // ohne SCF_RUNNING (NPC.cpp:800-813 MD), fuer PM_TorsoAnimation (npcWaffenTorso).
    std::vector<std::pair<double, bool>> gehTasteZeit;
    float gehTempo = 90.0F;
    float laufTempo = 300.0F;

    // --- Waffe und Schwerter -------------------------------------------
    //
    // Modellpfade (Waffen, Griffe, Kinomodelle), auf die ActorState und die
    // Schritte per Index zeigen - so traegt der Zustand, der je Bild neu
    // entsteht, nur Zahlen statt Pfade.
    std::vector<std::string> modelle;
    std::vector<SaberArt> saberArten;
    // Die Ausstattung beim Spawnen (NPC_ParseParms und NPC_Begin). Ohne
    // .npc bleibt startWaffe leer - siehe ActorState::waffe.
    std::string startWaffe;
    // rc601 integ: "rank" der .npc (klein wie gelesen) - fuer den Takt des
    // Verhaltens unter OpenJK (npcVerhaltenTaktMs, bhed/navlauf.h).
    std::string rang;
    std::string animStil;   // Zeitleiste 6: MD "animationstyle" als CS_-Name (NpcDef)
    // rc605 (fix605): "class" der .npc (klein wie gelesen) - Mark1 und
    // Interrogator werden nach dem Tod nie zur Leiche (ablaufBleibtFest).
    std::string klasse;
    // rc605: SCF_NAV_CAN_JUMP (npcKannSpringen, bhed/navlauf.h) und die
    // Animation von NPC_JumpAnimation (npcSprungAnim) - fuer NPC-Spruenge im Weg.
    bool kannSpringen = false;
    bool keineAkrobatik = false;   // rc605: SET_NO_ACROBATICS (zur Zeit des Plans)
    bool keinFallTod = false;      // rc608 Teil 5: SET_NO_FALLTODEATH, SCF_NO_FALLTODEATH (zur Zeit des Plans)
    // rc608 Teil 5: PM_CrashLandDamage(1000) nach PM_FallToDeath (< 0: nie) und self->enemy beim Tod
    // (kill aus ICARUS: leer, NPC_RemoveBody laesst die Leiche dann liegen).
    double aufprallTodMs = -1.0;
    NavVec aufprallTempo{};
    bool feindBeimTod = false;
    std::string sprungAnim;
    int levitation = 0;   // rc605 (Rest): FP_LEVITATION der .npc (PM_CrashLand)
    // rc605 (Ende, trigger_hurt): Lebenspunkte beim Spawnen wie NPC_Begin
    // (NPC_spawn.cpp:1768-1808 MD; health der Karte, sonst stats.health der
    // .npc nach g_spskill, sonst 100) und was Skripte daran aendern:
    // SET_HEALTH (Q3_SetHealth, Q3_Interface.cpp:2506-2535 MD: < 0 wird 0),
    // SET_INVINCIBLE (FL_GODMODE, ebenda:5833-5862) und SET_UNDYING
    // (FL_UNDYING, ebenda:5806-5824) - je Zeit und Wert.
    int gesundheitStart = 100;
    std::vector<std::pair<double, int>> gesundheitGesetzt;
    // rc605 (Ende): ps.stats[STAT_ARMOR] - NPC_SetMiscDefaultData (CLASS_ASSASSIN_DROID
    // 250 OpenJK / 100 MD, CLASS_DROIDEKA 100 MD) und SET_ARMOR (Q3_SetArmor).
    int ruestungStart = 0;
    std::vector<std::pair<double, int>> ruestungGesetzt;
    std::vector<std::pair<double, bool>> gottmodus;
    double leicheAbMs = -1.0;   // liegt auf dem Boden (CorpsePhysics)
    float leicheNick = 0.0F;
    float leicheRoll = 0.0F;
    std::vector<std::pair<double, bool>> unsterblich;
    // Rc608: SET_NOTARGET (FL_NOTARGET, Q3_SetNoTarget) und SET_PLAYER_TEAM (team_t,
    // teamAusSkript in bhed/geschuetz.h) - was ein Geschuetz von der Figur liest.
    std::vector<std::pair<double, bool>> keinZiel;
    std::vector<std::pair<double, std::string>> teamGesetzt;
    // rc605 (Ende): wann die Figur stirbt (kill im Skript oder ein trigger_hurt
    // ueber AblaufWelt::hurtTode); < 0: nie.
    double getoetetMs = -1.0;
    // Pruefung 4a: SET_FACE* aus den Skripten (Q3_Face, bhed/gesicht.h)
    std::vector<GesichtsBefehl> gesicht;
    bool startHatSaber = false;
    bool startDual = false;
    std::array<SaberZustand, 2> startSaber{};
    std::array<HandBelegung, 2> startHand{};
    // ps.saberAnimLevel nach dem Spawnen (SS_FAST 1 ... SS_STAFF 7; 0 ist
    // SS_NONE) - aus `saberStyle` der .npc oder den Vorgaben nach Klasse
    // (WP_SaberInitBladeData). Bestimmt die Kampfhaltung, siehe
    // saberGrundhaltung.
    int startStil = 0;
    // Zeitraeume, in denen die Figur nicht gezeichnet wird, unabhaengig von
    // SET_INVISIBLE: der Spieler, solange die Skriptkamera an ist
    // (CG_Player, cg_players.cpp:15602: "if (in_camera && clientNum == 0)
    // return;"). [von, bis), bis < 0 heisst: bis zum Ende.
    std::vector<std::pair<double, double>> kameraVerborgen;
    // rc608 (shank 02.11.): Wo die Vorschau den Spieler ausserhalb der Kamera nicht zeichnet
    // (spielerVorschauSpannen). Nur fuers Zeichnen: Actor::at, Ziele, Ton und Export sehen das nicht.
    std::vector<std::pair<double, double>> vorschauVerborgen;
    // rc608: G_IsRidingVehicle: Wann die Figur auf welchem Fahrzeug sitzt (Index in scene.actors). boarding: wie
    // im Spiel m_iBoarding beim Aufsteigen (-1 links, -2 rechts, -3 mit Sprung, ValidateBoard).
    struct Ritt {
        std::size_t fahrzeug = 0;
        double abMs = 0.0;
        double bisMs = -1.0;
        int boarding = -3;
    };
    std::vector<Ritt> ritte;
    // rc608 Teil 13e: Bei einem Fahrzeug die Serverbilder, in denen jemand aufsteigt ([ab, bis) in ms, m_iBoarding
    // != 0 in Update). Ein Gleiter nimmt dann m_vBoardingVelocity als Wunsch in PM_AirMove (schwerkraft.cpp).
    std::vector<std::pair<double, double>> aufsteigFenster;
    [[nodiscard]] bool inVorschauVerborgen(double ms) const;

    // --- Paket bewegung (rc601): das Laufziel, nur fuer den Aufbau --------
    //
    // Die Tempi aus der .npc BEIM SPAWNEN (NPC_ParseParms). gehTempo und
    // laufTempo oben aendert jedes SET_WALKSPEED/SET_RUNSPEED; der Ablauf
    // (bhed/ablauf.h) braucht aber den Stand vor dem Skript - siehe
    // ablaufTempo().
    float spawnGehTempo = 90.0F;
    float spawnLaufTempo = 300.0F;
    // NPCInfo->goalEntity: ein Laufziel ist gesetzt. Es bleibt ueber
    // affect-Bloecke hinweg, bis die Figur ankommt (NPC_ReachedGoal) oder
    // SET_NAVGOAL "NULL" es loescht (Q3_SetNavGoal, Q3_Interface.cpp:2140).
    bool zielGesetzt = false;
    float zielOrt[3]{};
    double zielRadius = 12.0;
    bool zielMitRadius = false; // rc604 fix604 (JK2): NAVGOAL_USE_RADIUS
    bool zielMarke = true;      // rc604 fix604 (JK2): ein TAG - SVF_NAVGOAL des tempGoal
    Path zielPfad;              // die Zeile des SET_NAVGOAL
    int wegIndex = -1;          // der laufende WalkTo in steps, -1 keiner
    bool wegInFahrt = false;    // er begann aus voller Fahrt (ohne Anlauf)
    double fahrtBis = -1.0;     // bis hierhin lief ein abgeschnittenes Stueck

    // --- Paket bewegung (rc601): Drehen -----------------------------------
    //
    // Die Drehrate beim Spawnen in Grad je Sekunde, aus yawSpeed der .npc
    // (turnRateFor). Ohne Angabe die Vorgabe der Engine (yawSpeed 90).
    float startDrehrate = kNpcTurnDegPerSec;
    // Der Spieler selbst (kein Spawner, Name "player"): er ist KEIN NPC.
    // SET_NAVGOAL, SET_WATCHTARGET, SET_DYAW, SET_YAWSPEED melden in der
    // Engine "is not an NPC" und tun nichts; SET_ANGLES setzt nur die
    // Blickrichtung (Q3_SetAngles: Q3_SetDYaw nur "if ( ent->NPC )").
    // Eine Figur aus NPC_Player oder NPC_type "player" ist dagegen ein NPC.
    bool echterSpieler = false;

    // --- Paket bewegung (rc601): Schwerkraft ------------------------------
    //
    // Der Ursprung in Z je 50-ms-Takt ab 0, wie Pmove ihn fuehrt (siehe
    // schwerkraftEinrechnen). Leer: Z kommt aus den Schritten wie bisher.
    std::vector<float> hoehe;
    // rc605 (Rest): Fall und Landung ausserhalb eines Wegs (schwerkraft.cpp):
    // PM_GroundTraceMissed (BOTH_INAIR1, wenn in 64 kein Boden ist) und
    // PM_CrashLand (BOTH_LAND1, HOLD; beide: CLASS_ROCKETTROOPER unter RANK_LT)
    // - etwa nach einem Spawn in der Luft. Nach der Zeit geordnet.
    struct FallAnim {
        double t = 0.0;
        int code = 0;        // SprungAnim (kSaInAir1 / kSaLand1)
        bool beide = false;  // SETANIM_BOTH
    };
    std::vector<FallAnim> fallAnims;
    int spawnflags = 0;
    float halbBreite = 16.0F;       // mins/maxs[0] (NPC_ParseParms "width", Vorgabe 16)
    // Flieger (MT_FLYSWIM) und Fahrzeuge: kein Fallen im Wegplaner. Pruefung
    // 4b: Fahrzeuge fallen dafuer in schwerkraft.cpp nach `fahrzeug`.
    bool ohneSchwerkraft = false;
    FahrzeugDaten fahrzeug;
    bool haengtAnfangs = false;     // JSF_AMBUSH: noclip ("hang") bis SET_BEHAVIOR_STATE
    // Spawnt erst waehrend des Ablaufs, ab hier (setzt die Oberflaeche aus
    // Ablauf::erscheint). < 0: es gibt sie schon vor dem Skript - beim
    // Laden der Karte gespawnt und laengst gelandet.
    double erscheintMs = -1.0;
    // F4b (B4b-5): der NPC_type steht in keiner .npc - NPC_Spawn_Do gibt die Entity frei (NPC_spawn.cpp:2577 OpenJK),
    // es gibt sie im Spiel nie.
    bool nieGespawnt = false;
    // JSF_AMBUSH haengt bis zum ersten SET_BEHAVIOR_STATE, das nicht
    // BS_NOCLIP ist (Q3_SetBState setzt client->noclip = false,
    // Q3_Interface.cpp:2667-2674). < 0: nie.
    double haengtBisMs = -1.0;
    // rc601 (bewegung, Review): set ( SET_GRAVITY ) - Zeit und Wert. Ab dort
    // gilt fuer diese Figur ihre eigene Schwerkraft statt g_gravity
    // (Q3_SetGravity setzt SVF_CUSTOM_GRAVITY und ps.gravity = atof,
    // Q3_Interface.cpp:3788-3807 und 9105-9107 MD; ClientThink_real
    // ueberschreibt ps.gravity dann nicht mehr, g_active.cpp:10115-10147).
    std::vector<std::pair<double, float>> eigeneSchwerkraft;

    // --- Paket bewegung (rc601, Wege wie im Spiel) ---------------------------
    // maxs[2]: NPC_ParseParms "height" n setzt maxs[2] = n + DEFAULT_MINS_2
    // (NPC_stats.cpp:3645-3672), Vorgabe DEFAULT_MAXS_2 40.
    float hoeheOben = 40.0F;
    // Pruefung 3: crouchheight (CROUCH_MAXS_2 16, .npc "crouchheight" n - 24)
    // und SCF_CROUCHED beim Planen (SET_CROUCHED in Zeitfolge).
    float hockHoehe = 16.0F;
    bool hockSchalter = false;
    // Pruefung 3: PM_AdjustStandAnimForSlope (bg_pmove.cpp:7443-7816 OJ) - die
    // Beinanimation am Hang je Denkbild ab der Zeit (leer: keine), in buildOnce
    // aus den Fussbolzen und den Spuren gerechnet. at() nimmt sie nur, wo
    // PM_Footsteps die Standanimation setzt (hangStandErlaubt).
    std::vector<std::pair<double, std::string>> hangBeine;
    // rc601 (bewegung, R5): NPC_UpdateAngles (NPC_utils.cpp:274-290 MD) dreht
    // einen Rocket Trooper ohne Feind mit yawSpeed 1, eine Figur mit
    // WP_EMPLACED_GUN mit 20 - unabhaengig von .npc und SET_YAWSPEED. In Grad
    // je Sekunde (turnRateFor); < 0: keine feste Drehrate.
    float festeDrehrate = -1.0F;
    // rc601 (bewegung, Durchsicht 2): CLASS_ROCKETTROOPER (R5: yawSpeed 1,
    // solange kein Feind - behaved bildet SET_ENEMY nicht nach). Die Waffe
    // zaehlt dagegen je Denkbild (NPC->s.weapon), auch nach SET_WEAPON -
    // siehe npcDrehrate.
    bool raketenTruppler = false;
    // rc601 (bewegung, R6): PM_StepSlideMove (bg_slidemove.cpp:368-416 MD) -
    // ATST 70, Rancor 48 (Mutant 64), maxs[2] <= 0 nur 4, sonst STEPSIZE 18.
    float stufe = 18.0F;
    // Nur fuer den Aufbau: der laufende Plan (planeLauf), die Indizes seiner
    // Stuecke in steps und der Zustand der Figur fuer NAV/STEER/Pmove, der
    // ueber die Plaene hinweg bleibt (Timer, Wegpunkte, Geschwindigkeit).
    std::shared_ptr<const LaufPlan> laufPlan;
    // KAMPF (19.11.2026): der Kampf dieser Figur im Kinomodus - SET_FIRE_WEAPON mit dem
    // Lichtschwert in BS_CINEMATIC (bhed/kampf.h, kampfPlaeneRechnen). Leer: keiner. Actor::at
    // legt seine Zuege ueber Oberkoerper und Beine.
    std::shared_ptr<const KampfPlan> kampf;
    // Stufe 2: Anfangszustand und Eingaben je Denkbild dieses Kampfs (bhed/kampf.h). Die Vorschau rechnet damit den
    // Kampf mit den Folgen der Klingenkontakte neu und ersetzt `kampf` (gui/app_saber.cpp).
    std::shared_ptr<const KampfQuelle> kampfQuelle;
    // KAMPF a (21.11.2026): Machtkraefte aus dem Skript (SET_FORCE_LIGHTNING ...). Eine Figur, die nur Kraefte einsetzt
    // und nicht kaempft, fuehrt ihren Plan in `kampf` und die Quelle hier (nicht in kampfQuelle: die Kopplung der Klingen in
    // gui/app_saber.cpp rechnet nur Kaempfer). machtFolge: was die Kraefte ANDERER Figuren an dieser taten (Widerstand,
    // Parade; Schock in machtSchock) - Actor::at legt es nach dem eigenen Plan darueber.
    std::shared_ptr<const KampfQuelle> machtQuelle;
    // KAMPF b1: die Quelle einer Figur, die mit einer Schusswaffe feuert (ohne Kraefte) - kampfSchussLage rechnet sie nach der Schwerkraft
    // noch einmal mit Muendung und Nickwinkel.
    std::shared_ptr<const KampfQuelle> schussQuelle;
    std::shared_ptr<const KampfPlan> machtFolge;
    // KAMPF a3b: forcePushTime > cg.time - die Schlieren am Koerper (CG_ForcePushBodyBlur): von ms bis ms
    std::vector<std::pair<double, double>> machtSchliere;
    std::vector<std::pair<double, double>> machtSchock;   // ps.powerups[PW_SHOCKED]: von ms bis ms (die Huelle, cg_players.cpp:4756 OJ)
    // KAMPF a3: G_Throw eines Stosses an dieser Figur (Zeit, was zu ps.velocity kam, pm_time) - die App reicht es wie den
    // Rueckstoss aus G_Damage an die Wege (stossWege): die Figur verlaesst den Skriptweg, ihr naechster Weg beginnt am neuen Ort.
    std::vector<LaufStoss> machtWurf;
    // KAMPF a4: der Griff einer anderen Figur - EF_FORCE_GRIPPED von ms bis ms (cgame: rote Schlieren am headPoint,
    // cg_players.cpp:7809 OJ / :18291 MD) und ab wann das Schwert aus ist (ForceGrip: SaberDeactivate, WP_DeactivateSaber)
    std::vector<std::pair<double, double>> machtGegriffen;
    double machtSchwertAusMs = -1.0;
    std::vector<std::size_t> laufStuecke;
    LaufZustand laufZustand;
    bool laufZustandDa = false;
    // rc601 (bewegung, teil 3): Plaene mit Vorlauf ab dem Spawn oder einem
    // SET_ORIGIN (LaufZustand::gesetztMs) - bis zum zweiten Wert (der Zeit des
    // Befehls) zaehlt fuer die Hoehe der Vorlauf, danach die Stuecke.
    std::vector<std::pair<std::shared_ptr<const LaufPlan>, double>> vorlaeufe;
    // Laeufe, bei denen die Figur nie ankommt: sie steht mit Ziel und Tempo
    // (kein Weg im Wegnetz - STEER::Stop in jedem Denkbild). Fuer den
    // Hinweis der Oberflaeche (navZieleOhneWeg).
    struct StehtOhneWeg {
        Path pfad;                  // die Zeile des SET_NAVGOAL
        double ms = 0.0;            // das SET_NAVGOAL
        float abstand = 0.0F;
        std::array<float, 3> von{};
        std::array<float, 3> ziel{};
    };
    std::vector<StehtOhneWeg> stehtOhneWeg;

    [[nodiscard]] ActorState at(double ms) const;
};

// Eine Notiz einer ROFF-Bahn, die im Spiel etwas ausloest.
//
// G_RoffNotetrackCallback (g_roff.cpp:37) kennt zwei: "effect" spielt
// einen Effekt am Ort der Entity (plus Versatz), "sound" einen Klang auf
// CHAN_BODY. Hier nur als Angabe fuer spaeter - weder Effekt noch Klang
// werden daraus schon gestartet. In den ROFFs, die PLAY_ROFF in Movie
// Duels abspielt, steht keine einzige Notiz; die Notizen, die es gibt
// ("fov", "cut", "fovzoom"), gehoeren zu Kamera-ROFFs (camera PATH).
struct RoffEreignis {
    double ms = 0.0;             // wann G_Roff das Bild anwendet
    std::string figur;           // affect-Name der Entity
    std::string datei;           // Name aus dem play-Befehl
    std::string text;            // die Notiz, roh
    RoffNotizBefehl befehl;      // zerlegt
    // Wo und wie: bei "effect" mit Versatz und ggf. eigenen Winkeln
    // (roffEffektOrt), bei "sound" der Ort der Entity (s.pos.trBase).
    float ort[3]{};
    float winkel[3]{};
};

// Pruefung 3: was ein Tod ausser der Animation ausloest (player_die,
// bhed/todesanim.h) - Klaenge in der Reihenfolge des Spiels und DeathFX.
struct TodesFolge {
    double ms = 0.0;
    std::string figur;   // affect-Name
    std::vector<TodKlang> klaenge;
    std::vector<TodEffekt> effekte;
    float rohZ = 0.0F;   // Z der Figur, von dem die Orte gerechnet sind (todesFolgenHoehe)
};
// Pruefung 3: was die Figur fallen laesst (bhed/abwurf.h).
struct TodesAbwurf {
    std::string figur;
    enum class Art : std::uint8_t { Waffe, Schwert, Kristall } art = Art::Waffe;
    std::string waffe;    // Waffe: "WP_..." (FindItemForWeapon); Schwert: das Griffmodell (.glm)
    AbwurfStart start;    // woraus die Bahn gerechnet ist
    float rohZ = 0.0F;    // Z der Figur dazu (todesFolgenHoehe)
    // Pruefung 4a, Schwert: self->enemy der Toten ist leer (kill aus ICARUS) -
    // dann darf WP_RunSaber einen Feind suchen (trigger_hurt: der Ausloeser).
    bool zielFrei = false;
    AbwurfBahn bahn;
};
// Pruefung 3: Actor::hoehe (schwerkraftEinrechnen) kommt erst nach
// buildScene - danach die Orte der Todesfolgen (DeathFX, Abwurf) vom Ort, an
// dem die Figur dann stirbt, und die Bahnen neu (die Spuren der Welt).
// Pruefung 4a: die Schwerter mit Hand und Auge aus hilfe (handPunkt,
// augenPunkt, npcs) und den Scheiben (func_glass) aus karte.
void todesFolgenHoehe(Scene& s, const std::shared_ptr<const NavWelt>& welt, const struct SzenenHilfe& hilfe,
                      const MapData* karte);
// ps.viewheight im Stand: standheight DEFAULT_MAXS_2 40 + STANDARD_VIEWHEIGHT_OFFSET -4 (bg_pmove.cpp:5717-5728,
// bg_public.h:52/62 OpenJK; JK2 und Movie Duels ebenso). CalcEntitySpot nimmt es, wenn es kein eyePoint gibt.
inline constexpr float kStandAugenhoehe = 36.0F;
// G_ClearLOS (NPC_senses.cpp:929-955 OpenJK, Movie Duels und JK2 gleich): ein Strahl mit CONTENTS_OPAQUE, durch
// hoechstens drei Scheiben (func_glass, SVF_GLASS_BRUSH) hindurch; `ents` (Index = Entity der Spur) erkennt die Scheiben.
[[nodiscard]] bool gClearLos(const NavSpurFn& spur, const std::vector<MapEntity>* ents, const NavVec& von, const NavVec& bis);

// rc608 Teil 5: DeadThink und NPC_RemoveBody (NPC.cpp OJ/MD, JK2) nach der Schwerkraft: wann eine Leiche
// verschwindet. `blick` liefert cg.refdef zur Zeit ms (Kamera der Szene, sonst der Spieler), false:
// unbekannt, dann gilt kein Blick. BodyRemovalPadTime: Droiden 0, sonst g_corpseRemovalTime 10 s, MD
// SBD/BATTLEDROID/DROIDEKA auf md_ga_* und md_gb_* 3 s, JK2 10 s. Droiden sind ab dann EF_NODRAW. Sonst:
// nicht mit Schluessel (message) und nicht, solange ihr Skript laeuft; TEAM_ENEMY und CLASS_PROTOCOL
// nicht naeher als 128 am Spieler und nicht im Blick (InFOVFromPlayerView 110/90, NPC_ClearLOS); nur
// mit self->enemy (kill aus ICARUS hat keinen). Immer weg: REMOTE, SENTRY, PROBE, INTERROGATOR, MARK2.
struct LeichenHilfe {
    std::string karte;
    std::function<bool(double ms, float ort[3], float winkel[3])> blick;
    NavSpurFn spur;
    std::function<std::string(const Actor&)> team;
    // renderInfo.eyePoint einer Figur (wie SzenenHilfe::augenPunkt); ohne: Ursprung + kStandAugenhoehe.
    std::function<bool(const struct Actor& figur, double ms, float auge[3])> augenPunkt;
};
void leichenEntfernen(Scene& s, const MapData& karte, const LeichenHilfe& h, double endeMs);

struct Scene {
    std::vector<Actor> actors;
    double durationMs = 0.0;
    std::vector<TodesFolge> todesFolgen;   // Pruefung 3, nach Zeit
    std::vector<TodesAbwurf> abwuerfe;     // Pruefung 3
    // Alle ausgeloesten ROFF-Notizen, nach Zeit.
    std::vector<RoffEreignis> roffEreignisse;
    // rc601 (bewegung, Review): g_gravity der Karte - SP_worldspawn setzt es
    // aus dem Schluessel "gravity" der worldspawn, Vorgabe "800"
    // (G_SpawnString + cvar_set, g_spawn.cpp:1698-1704 MD, OpenJK
    // g_spawn.cpp:1491-1495). Die Schwerkraft der Figuren rechnet damit.
    float schwerkraft = 800.0F;
    // rc601 (bewegung, R8): spaetere Werte von g_gravity (target_gravity_change
    // GLOBAL): ab der Zeit gilt der Wert fuer alle ohne eigene Schwerkraft.
    std::vector<std::pair<double, float>> schwerkraftAb;

    [[nodiscard]] const Actor* find(const std::string& name) const;
    // KAMPF: die Saat, mit der die Kaempfe dieser Szene gewuerfelt sind, und wie viele Figuren
    // einen gewuerfelten Kampf haben (0: der Knopf "Andere Variante" hat nichts zu tun).
    std::uint64_t kampfSaat = 0;
    int kampfFiguren = 0;
};

// Aus Skript und Karte die Bahnen aller Figuren bauen.
//
// Die Karte wird fuer zweierlei gebraucht: die Startorte der NPC_spawner und
// die Orte der waypoint_navgoal, auf die SET_NAVGOAL zeigt.
// Was der Aufbau zusaetzlich wissen kann, wenn die Oberflaeche es hat.
//
// animDauer/bildDauer: Laenge einer Animation bzw. eines Bildes fuer die
// Figur mit diesem affect-Namen, in ms; negativ heisst unbekannt. Damit
// wartet wait( "task" ) so lange, wie die Animation laeuft (TID_ANIM_*
// endet, wenn ihr Timer abgelaufen ist - bg_panimate.cpp:4399).
//
// roff: die gelesene ROFF-Datei zu einem Namen aus play ( "PLAY_ROFF", ... )
// - der Name so, wie er im Skript steht (roffPfad() macht den Archivpfad
// daraus). nullptr, wenn es sie nicht gibt; dann steht die Entity still.
// rc601 (bewegung, Durchsicht 2): die Schwierigkeit der Vorschau, g_spskill
// 0 Padawan, 1 Jedi, 2 Jedi Knight, 3 Jedi Master. Movie Duels setzt sie vor
// auf "2" (g_main.cpp:752 MD; OpenJK g_main.cpp:631: "0").
inline constexpr int kSchwierigkeitVorgabe = 2;
// Der Zustand des Plans, der zur Zeit t laeuft (ps.velocity, groundEntityNum, pm_time).
[[nodiscard]] LaufZustand laufZustandBei(const Actor& a, double t);
// KAMPF a4: die Figur ohne die Wege eines frueheren Aufbaus aus stossWege (Rueckstoss, Wurf, Griff) - wo sie zur Zeit eines Stosses
// ohne ihn waere. Der Anfang eines neuen Stosswegs kommt von dort, nicht vom Weg des Durchgangs davor (sonst haengt er an einem
// Stoss, den es nicht mehr gibt). wege: die alten Plaene der Figur (nullptr: keine) - die Kopie ohne ihre WalkTo-Schritte.
[[nodiscard]] Actor actorOhneStossWege(const Actor& a, const std::vector<std::shared_ptr<const LaufPlan>>* wege);
// Rc608 Teil 6: eine Schmerzanimation. Die Beine halten sie ganz, der Oberkoerper torsoMs (0: ganz).
struct SchmerzAufruf {
    double ms = 0.0;
    std::string figur;
    std::string anim;
    double torsoMs = 0.0;
    bool nurTorso = false;     // SETANIM_TORSO (PlayerPain: im Lauf)
    bool nurBeine = false;     // KAMPF c1: SETANIM_LEGS (Universal directional pain, PM_InCartwheel der Beine)
    std::string klang;         // EV_PAIN, leer: keiner
    bool operator==(const SchmerzAufruf&) const = default;
};
struct SzenenHilfe {
    const std::map<std::string, struct NpcDef>* npcs = nullptr;
    // rc601 (bewegung, Durchsicht 2): g_spskill fuer die Werte, die NPC_Begin
    // und NPC_SetMiscDefaultData danach richten (npcWerteBeimSpawnen).
    int schwierigkeit = kSchwierigkeitVorgabe;
    // Fuer Waffen und Schwerter: die .sab-Eintraege und weapons.dat. Fehlen
    // sie, bleibt es bei Vorgaben (Standardschwert, keine Waffenmodelle).
    const std::map<std::string, struct SaberDef>* sabers = nullptr;
    const std::map<std::string, struct WeaponDef>* waffen = nullptr;
    std::function<double(const std::string& figur, const std::string& anim)> animDauer;
    std::function<double(const std::string& figur, const std::string& anim)> bildDauer;
    std::function<std::shared_ptr<const Roff>(const std::string& name)> roff;
    // rc601 (bewegung, Wege): das Wegnetz und die Spuren der Karte fuer
    // NAV/STEER (bhed/navlauf.h). Leer: das Netz aus den Entities der Karte,
    // ohne Spuren (navWeltAusEntities).
    std::shared_ptr<const NavWelt> nav;
    // rc601 (bewegung, teil 3): wann eine Figur im Ablauf erscheint (NPC_Begin,
    // Ablauf::erscheint) - der erste Plan beginnt dort. Fehlt sie: beim Laden
    // der Karte gespawnt (kNavKartenSpawnMs).
    const std::map<std::string, double>* erscheint = nullptr;
    // rc601 (bewegung, teil 3): Plaene aus dem gemeinsamen Takt aller Figuren
    // (AblaufWelt::koerperPlaene, navKoerperSchluessel).
    std::shared_ptr<const std::map<std::uint64_t, std::shared_ptr<const LaufPlan>>> koerperPlaene;
    // rc605 (Ende, Jedi Outcast): geschobene Figuren ohne Plan (AblaufWelt::schubWege).
    std::shared_ptr<const std::map<std::string, std::vector<std::shared_ptr<const LaufPlan>>>> schubWege;
    // Rc608 Teil 6: G_ApplyKnockback und Schmerzanimationen (bhed/schmerz.h), aus hurtTodeBerechnen.
    std::shared_ptr<const std::map<std::string, std::vector<std::shared_ptr<const LaufPlan>>>> stossWege;
    std::vector<SchmerzAufruf> schmerzen;
    // in_camera (Ablauf::kameraZeiten), je Zeit an oder aus.
    const std::vector<std::pair<double, bool>>* kameraZeiten = nullptr;
    // KAMPF b1: wie lange die Vorschau die Szene spielt (das Ende der Zeitleiste bzw. der Kamerafahrt). Ein Schuetze feuert im Spiel,
    // solange die Karte laeuft - nicht nur bis zum letzten Schritt einer Figur. < 0: unbekannt.
    double ablaufEndeMs = -1.0;
    // rc602: die Figuren, die beim Laden der Karte spawnen (NPC_* ohne
    // targetname, npcSpawntBeimKartenstart), auch wenn kein affect sie nennt
    // - im Spiel stehen sie da (md_am_sith: NPC_Droid_R2D2 neben ani1).
    // Aus: nur die Figuren der Skripte (wie bis rc601; die Proben rechnen so).
    bool kartenFiguren = false;
    // rc604 fix604: diese Kartenfiguren nicht (Ablauf::fremdeDarsteller, klein).
    const std::set<std::string>* fremdeDarsteller = nullptr;
    // Pruefung 2 - fuer die Todesanimation (bhed/todesanim.h):
    // PM_HasAnimation: hat die Animationsdatei der Figur diese Animation mit
    // Bildern (numFrames != 0)? Leer: keine.
    std::function<bool(const std::string& figur, const std::string& anim)> hatAnim;
    // KAMPF: alle Animationen der Figur auf einmal (die animation.cfg ihres Skeletts) - die Zugwahl
    // der Engine fragt Hunderte davon ab. nullptr: unbekannt, dann gibt es keinen Kampfplan.
    std::function<const std::vector<struct AnimEntry>*(const std::string& figur)> animSatz;
    // KAMPF: die Saat der Kaempfe (Einstellung der Vorschau, Knopf "Andere Variante").
    std::uint64_t kampfSaat = 0;
    // renderInfo.torsoAngles zur Zeit ms - aus dem Bolzen chestBolt des
    // gezeichneten Skeletts (cg_players.cpp:7516-7527 OJ). Leer oder false:
    // VectorClear wie ohne chestBolt.
    std::function<bool(const struct Actor& figur, double ms, float winkel[3])> rumpfWinkel;
    // Toetete dieses kill ein trigger_hurt (AblaufWelt::hurtTode)? Der Index
    // des Ausloesers in MapData::entities, sonst -1 (dann kill aus ICARUS).
    std::function<int(const std::string& figur, double ms)> hurtAusloeser;
    // KAMPF c1: toetete dieses kill ein Kampf-Geschoss (hurtTodeBerechnen)? Dann pos1 = impact_pos, hitLoc und damage, mit denen
    // G_Damage player_die rief (G_PickDeathAnim nimmt hitLoc, ohne ihn den Punkt). KAMPF c2: schwert - eine Klinge (MOD_SABER).
    std::function<bool(const std::string& figur, double ms, float punkt[3], int& trefferOrt, int& schaden, bool& schwert)> kampfTodLage;
    // Pruefung 3: renderInfo.handRPoint (Bolzen "*r_hand") und muzzleDir (die
    // Richtung der ersten Klinge, CG_AddSaberBlade) des gezeichneten Skeletts
    // zur Zeit ms - fuer WP_SaberLaunch/WP_SaberDrop. false: unbekannt.
    std::function<bool(const struct Actor& figur, double ms, float hand[3], float richtung[3])> handPunkt;
    // Pruefung 4a: renderInfo.eyePoint - der headBolt (npcklasse.h, kopfBolzen)
    // des gezeichneten Skeletts zur Zeit ms (WP_RunSaber, G_ClearLOS). false:
    // keiner - dann der Ursprung der Figur (cg_players.cpp:7487 OJ).
    std::function<bool(const struct Actor& figur, double ms, float auge[3])> augenPunkt;
    // Pruefung 4a: PM_TryRoll je Figur und Waffe (npcDarfRollen) - wie
    // AblaufWelt::darfRollen, damit Ablauf und Szene dieselben Plaene rechnen.
    std::function<bool(const std::string& figur, const std::string& waffe)> darfRollen;
    std::function<void(const std::string& figur, LaufWerte& werte)> fallTodWerte;   // AblaufWelt::fallTodWerte
    // Pruefung 3: der Gegenstand einer Waffe aus items.dat (FindItemForWeapon):
    // mins/maxs fuer G_RunItem. false: die Waffe hat keinen (dann faellt nichts).
    std::function<bool(const std::string& waffe, NavVec& mins, NavVec& maxs)> waffenGegenstand;
    // Pruefung 3: der Kristall des Shadowtroopers (FindItemForAmmo(AMMO_FORCE)).
    std::function<bool(NavVec& mins, NavVec& maxs)> kraftGegenstand;
    // Pruefung 3: renderInfo.footLPoint/footRPoint - die Bolzen footLBolt
    // "*l_leg_foot" und footRBolt "*r_leg_foot" des gezeichneten Skeletts zur
    // Zeit ms (G_SetG2PlayerModelInfo legt sie fuer G_StandardHumanoid und den
    // ATST an). false: die Figur hat sie nicht - dann kein Hang.
    std::function<bool(const struct Actor& figur, double ms, float links[3], float rechts[3])> fussPunkte;
    // KAMPF a: renderInfo.handLPoint und handRPoint - die Bolzen "*l_hand" und "*r_hand" des gezeichneten Skeletts zur
    // Zeit ms (CG_Player, cg_players.cpp; der Blitz geht von dort aus). false: unbekannt.
    std::function<bool(const struct Actor& figur, double ms, float links[3], float rechts[3])> haende;
    // KAMPF a4: renderInfo.headPoint - das Auge (*head_eyes) und 8 Einheiten nach unten im Bolzen (cg_players.cpp:7509 OJ) - des
    // Skeletts im Zustand st zur Zeit ms (der Griff fragt es fuer ein Ziel, das er bewegt); hals: das Skelett hat "cervical"
    // (cervicalBolt, Movie Duels: force/grip_neck). false: unbekannt.
    std::function<bool(const struct Actor& figur, const struct ActorState& st, double ms, float kopf[3], bool& hals)> kopfPunkt;
    // KAMPF b1: renderInfo.muzzlePoint und muzzleDir - ORIGIN und NEGATIVE_Y des Bolzens 0 ("*flash") des Waffenmodells in der rechten
    // Hand zur Zeit ms (CG_Player, cg_players.cpp:7700-7714 OJ). false: kein Waffenmodell.
    std::function<bool(const struct Actor& figur, double ms, float muendung[3], float richtung[3])> muendung;
};

// KAMPF (src/kampfszene.cpp): je Figur, die im Kinomodus mit dem Lichtschwert feuert, den Kampfplan
// rechnen (nach dem Aufbau aller Schritte), und was Actor::at daraus ueber den Zustand legt.
void kampfPlaeneRechnen(Scene& sc, const SzenenHilfe* hilfe);
// Zum Vergleichen (Selbsttest "kampf" rot/gruen, Bilder vorher/nachher): BHED_KAMPF=0 schaltet den Kampf ab - die
// Figuren laufen dann wie vor KAMPF. Ohne die Variable ist er an.
[[nodiscard]] bool kampfAn() noexcept;
// ps.weapon == WP_SABER: die Waffe aus SET_WEAPON, sonst die der .npc.
[[nodiscard]] bool kampfHatSchwert(const Actor& a, const ActorState& st);
void kampfEinrechnen(const Actor& a, ActorState& st, double ms);
// KAMPF a (21.11.2026): BHED_KAMPF_MACHT=0 schaltet die Machtkraefte aus dem Skript ab (Rot-Lauf, "vorher").
[[nodiscard]] bool kampfMachtAn() noexcept;
// KAMPF a: die Ziele der Kraefte (ForceShootLightning: gi.EntitiesInBox, gi.inPVS, gi.trace) - nach der Schwerkraft
// (die Orte und Hoehen stehen dann fest) mit Haenden und Auge aus dem gezeichneten Skelett (hilfe.haende, augenPunkt) und
// den Spuren der Welt. Rechnet den Plan jeder Figur mit Kraeften neu (er bleibt derselbe) und legt die Folgen an den
// Zielen ab (Actor::machtFolge, machtSchock).
void kampfMachtZiele(Scene& sc, const SzenenHilfe& hilfe, const std::shared_ptr<const NavWelt>& weltHalt);
// KAMPF b1 (22.11.2026): BHED_KAMPF_SCHUSS=0 schaltet die Schuesse aus dem Spiel ab - die Vorschau zeichnet dann wie vor b1 (Rot-Lauf).
[[nodiscard]] bool kampfSchussAn() noexcept;
// KAMPF b1: die Figur feuert im Kinomodus (SET_FIRE_WEAPON, BS_CINEMATIC) mit einer Schusswaffe dieses Teils - ihren Abschuss rechnet
// der Plan (WeaponThink, PM_Weapon, FireWeapon), der Oberkoerper beim Schuss kommt aus dem Plan.
[[nodiscard]] bool kampfSchiesst(const Actor& a, const ActorState& st);
// KAMPF b1: nach der Schwerkraft (wie kampfMachtZiele) - rechnet den Plan jeder schiessenden Figur mit der Muendung (hilfe.muendung), dem
// Auge, dem Nickwinkel zum Blickziel (NPC_BSCinematic, NPC_UpdateAngles) und den Spuren der Welt noch einmal: die Zeiten bleiben,
// Ort und Richtung der Geschosse stehen dann fest.
void kampfSchussLage(Scene& sc, const SzenenHilfe& hilfe, const std::shared_ptr<const NavWelt>& weltHalt);
[[nodiscard]] Scene buildScene(const Script& s, const MapData& map,
                               const SzenenHilfe* hilfe = nullptr);

// Pruefung 3: PM_AdjustStandAnimForSlope, Schritte 4-7 (bg_pmove.cpp:7464-7816
// OJ): aus der Hoehendifferenz der Fuesse (links - rechts, PM_FootSlopeTrace)
// und der jetzigen Beinanimation die neue - leer: qfalse (PM_Footsteps setzt die
// gewoehnliche Standanimation). neuRechnen ist client->slopeRecalcTime.
[[nodiscard]] std::string hangBeinSchritt(const std::string& beine, float diff, bool atst, double t, double& neuRechnen);
// PM_AdjustStandAnimForSlope ab den Fusspunkten l, r (Schritt 1-7): PM_FootSlopeTrace
// unter beiden Fuessen (Kasten, pm->tracemask, ohne `ich`) ab ort[2] - 24 + 1,
// dann hangBeinSchritt. Die Szene (Denkbild fuer Denkbild) und die Aufnahme
// (PM_Footsteps der gesteuerten Figur, bhed/pmanim.h PmBeinStand::hang) rechnen
// damit. Leer: qfalse.
[[nodiscard]] std::string hangStandBeine(const NavSpurFn& spur, const float l[3], const float r[3], const NavVec& ort,
                                         bool atst, int ich, const std::string& beine, double t, double& neuRechnen);
// Pruefung 3: setzt PM_Footsteps hier eine Standanimation, die PM_AdjustStand-
// AnimForSlope kennt? (steht, kein Timer der Beine, eine bekannte Haltung)
[[nodiscard]] bool hangStandErlaubt(const struct ActorState& st, double beineBis, double ms);
// F4b (B4b-5): Beruehrt die Figur zur Zeit ms Ausloesefelder (Touch_DoorTrigger)? st = a.at(ms).
[[nodiscard]] bool beruehrtFelder(const struct Actor& a, const struct ActorState& st, double ms);

// Die Effekt-Notizen der ROFF-Bahnen als Effektstarts (rc592).
//
// G_RoffNotetrackCallback -> G_PlayEffect(G_EffectIndex(name), ort, winkel):
// der Zeitplaner sucht "effects/<name>.efx" (RegisterEffect haengt die
// Endung an, wenn sie fehlt) und richtet den Effekt nach dem Vorwaerts-
// vektor der Winkel aus. Die Oberflaeche spielt sie wie jeden anderen
// Effekt der Karte.
struct RoffEffektStart {
    std::string name;        // wie G_EffectIndex ihn bekommt, ohne .efx
    std::string pfad;        // effects/<name>.efx
    double ms = 0.0;
    float ort[3]{};
    float richtung[3]{1.0F, 0.0F, 0.0F};
};
[[nodiscard]] std::vector<RoffEffektStart> roffEffektStarts(const Scene& s);

// NPC-Beschreibungen: welcher NPC_type benutzt welches Modell?
//
// In JKA stehen sie unter ext_data/npcs/*.npc:
//
//     md_ani_tcwa
//     {
//         playerModel   anakin_tcw
//         ...
//     }
//
// Daraus wird models/players/anakin_tcw/model.glm. Ohne diese Zuordnung
// wuesste man zu "md_ani_tcwa" nicht, welche Figur gemeint ist.
// Was aus einer .npc-Datei gebraucht wird.
//
// Bis rc255 war das nur der Modellname, und NpcMap war schlicht
// map<string,string>. Fuer das Lichtschwert kommt der `saber`-Schluessel
// dazu - er nennt den Eintrag in einer .sab-Datei, und der wiederum traegt
// Modell, Klaenge, Farbe und Laenge der Klinge.
struct NpcDef {
    std::string playerModel;
    // legsmodel - eine Figur aus alten MD3-Teilen (NPC_stats.cpp:2790).
    // Ohne playerModel setzt NPC_ParseParms kein Ghoul2-Modell
    // (md3_model bleibt qtrue, ebenda:4549), und das Spiel zeichnet
    // models/players/<legsmodel>/lower.md3 (CG_RegisterClientModelname,
    // cg_main.cpp:1255). So der Schwebedroide remote_sp.
    std::string legsModel;
    std::string saber;      // leer heisst: keines genannt
    // KAMPF c2: dismemberProbHead, -Arms, -Hands, -Waist, -Legs (NPC_ParseParms: Vorgabe 100, NPC_stats.cpp:2035-2039 OJ, :2411-2415 MD;
    // COM_ParseInt, n < 0 verworfen, :3136-3226 OJ) - G_Dismemberable liest sie.
    float zerlegen[5] = {100.0F, 100.0F, 100.0F, 100.0F, 100.0F};
    // Pruefung 2 (Movie Duels): "noKnockback" mit einer Zahl setzt
    // charNoKnockback (NPC_stats.cpp:4115-4123 MD) - G_Throw stoesst dann nur
    // mit 5 statt push (jedi_is_kick_resistant, wp_saber.cpp:1666 MD).
    bool keinRueckstoss = false;
    // Der `weapon`-Schluessel, z.B. "WP_BLASTER". Ueber die 120
    // .npc-Dateien in assets1 gezaehlt: 63 mal WP_SABER, 31 mal WP_BLASTER,
    // 29 mal WP_NONE, 15 mal WP_MELEE, 7 mal WP_REPEATER.
    std::string weapon;
    // Irgendeine weapon-Zeile nannte WP_SABER (ps.weapons[WP_SABER]) - dann
    // schaltet SET_SABERACTIVE auf das Schwert, auch wenn eine andere Waffe
    // in der Hand ist.
    bool saberImInventar = false;
    // Der `customSkin`-Schluessel. Daraus wird
    // models/players/<playerModel>/model_<customSkin>.skin
    // (NPC_stats.cpp:1908). Die Vorgabe ist "default" - ebenda:1597.
    //
    // Gemeldet: "was noch fehlt, sind richtige Skinvarianten von den
    // Modellen." Genau der hier: behaved las immer model_default.skin.
    //
    // Ueber die 120 .npc-Dateien in assets1 gezaehlt: 73 NPC-Typen nennen
    // einen eigenen Skin, in 41 verschiedenen Paaren aus Modell und Skin.
    // Darunter DASSELBE Modell mit verschiedenen Skins - cultist in braun
    // und rot, reborn_new in blau und rot. Wer den Modellpuffer nur nach
    // dem Modellnamen schluesselt, zeigt dem zweiten den Skin des ersten.
    std::string customSkin = "default";
    // mb1a2: "surfOff" / "surfOn" wie NPC_GetSurfaceParms (NPC_stats.cpp MD9 2165-2220): je Zeile ein Wort
    // (COM_ParseString), mehrere Zeilen mit "," aneinander - G_SetG2PlayerModelInfo zerlegt den Text danach nur an
    // Leerraum (COM_ParseExt), "a,b" bleibt also ein Name (modell::npcFlaechenListe).
    std::string surfOff;
    std::string surfOn;
    // walkSpeed/runSpeed aus der .npc (NPC_ParseParms, NPC_stats.cpp:3720
    // ff. in Movie Duels). NEGATIV heisst: nicht angegeben, es gelten 90/300.
    // rc601 (bewegung): 0 ist ein gueltiger Wert - die Engine verwirft nur
    // n < 0, und eine Figur mit 0 bewegt sich nicht (sarlacc.npc). Bis rc600
    // galt 0 als "nicht angegeben".
    float walkSpeed = -1.0F;
    float runSpeed = -1.0F;
    // rc601 (bewegung): yawSpeed aus der .npc (NPC_stats.cpp:3700-3716, MD):
    // COM_ParseInt, n <= 0 wird verworfen ("bad yawSpeed"). 0 heisst hier:
    // nicht angegeben - es gilt die Vorgabe 90 (NPC_stats.cpp:2324).
    float yawSpeed = 0.0F;
    // rc601 (bewegung): "width" (mins/maxs[0], NPC_stats.cpp:3633) und
    // "movetype flyswim" (MT_FLYSWIM, NPC_stats.cpp:3688) - fuer die
    // Schwerkraft. breite < 0: nicht angegeben, es gilt 16 (playerMaxs).
    float breite = -1.0F;
    bool fliegt = false;
    FahrzeugDaten fahrzeug;   // Pruefung 4b: CLASS_VEHICLE
    // rc601 (bewegung, Wege): "height" (NPC_stats.cpp:3645-3672), < 0: nicht
    // angegeben - maxs[2] bleibt DEFAULT_MAXS_2 40.
    float hoehe = -1.0F;
    // Pruefung 3: "crouchheight" n -> client->crouchheight = n + DEFAULT_MINS_2
    // (NPC_stats.cpp:3268-3276 OJ), < 0: nicht angegeben - CROUCH_MAXS_2 16.
    float hockHoehe = -1.0F;
    // --- Fuer Waffe und Schwerter (NPC_ParseParms, NPC_stats.cpp) --------
    //
    // saber2 - das zweite Schwert (ebenda:4094). Leer heisst keines.
    std::string saber2;
    // saberStyle (ebenda:4498), auf SS_FAST..SS_STAFF (1..7) gekappt.
    // 0 heisst: nicht genannt - dann waehlt WP_SaberInitBladeData nach
    // Klasse und Rang.
    int saberStil = 0;
    // `class` (z.B. "CLASS_VADER") und `rank` (z.B. "lt"), klein wie gelesen.
    std::string klasse;
    std::string rang;
    std::string animStil;   // Zeitleiste 6: Movie Duels "animationstyle" als CS_-Name, leer = keiner
    // rc605: FP_LEVITATION der .npc (NPC_ParseParms: Kraefte als Schluessel,
    // COM_ParseInt, ueber FORCE_LEVEL_5 gekappt) - 0: nicht genannt.
    int levitation = 0;
    // Pruefung 4a: alle Kraefte der .npc ("fp_saberthrow" -> 3, klein, auf 0..5
    // gekappt, in der Reihenfolge des Lesens - eine spaetere Zeile gewinnt).
    // Welche Namen gelten, entscheidet das Regelwerk (FPTable) beim Benutzen.
    std::map<std::string, int> kraefte;
    // rc605 (Ende): "health" der .npc (NPC_ParseParms: stats.health =
    // COM_ParseInt) - 0: nicht genannt.
    int gesundheit = 0;
    // `scale` / `scaleX` / `scaleY` / `scaleZ` in Prozent, als Faktor
    // (NPC_ParseParms, NPC_stats.cpp: s.modelScale = n / 100, nur wenn
    // n != 100 und nicht negativ). Die Juenglinge der Mod haben 50.
    float skala[3] = {1.0F, 1.0F, 1.0F};
    // FIX6 P51: s.modelScale, wie NPC_ParseParms es hinterlaesst - fuer largestScale (npcGroessteSkala). Jedi Academy und
    // Movie Duels setzen vorher alle drei Achsen auf 1 (NPC_stats.cpp:2041 OpenJK, :2386 MD9), Jedi Outcast nicht
    // (codeJK2/game/NPC_stats.cpp: s.modelScale bleibt aus G_Spawn 0, parseNpcFile mit jk2); eine genannte 0 bleibt 0.
    float skalaSpiel[3] = {1.0F, 1.0F, 1.0F};
    // playerTeam, z.B. "TEAM_ENEMY" (ebenda:3378). Braucht es fuer die
    // Vorgabewaffe, wenn `weapon` fehlt oder WP_NONE ist (npcTeamWaffe).
    std::string team;
    // Pruefung 3: "snd" - ci->customBasicSoundDir bis zum ersten '/'
    // (NPC_stats.cpp:3430-3447 OJ): die eigenen Klaenge "*death1.wav" ...
    // liegen unter sound/chars/<snd>/misc/ (CG_RegisterCustomSounds).
    std::string snd;
    // kotorWeapons: dann haengt altweaponmodel statt weaponmodel in der
    // Hand (ebenda:4059; NPC_spawn.cpp:679 ff.).
    // KAMPF a: "forceUser" n (nur Movie Duels, NPC_stats.cpp:4149-4157 MD: client->charForceUser = 1 bei jeder Zahl) -
    // NPC_SetMiscDefaultData gibt der Figur dann SCF_NO_FORCE (NPC_spawn.cpp:499-503 MD).
    bool kraftNutzer = false;
    bool kotorWeapons = false;
    // dualPistols: WP_DUAL_PISTOL / WP_DUAL_CLONEPISTOL auch links
    // (Char_Dual_Pistols, AI_Character.cpp:173; NPC_spawn.cpp:740 ff.).
    bool dualPistols = false;
    // saberColor/saberColor2..8, saber2Color..., saberLength..., saberRadius...
    // (ebenda:4128 ff.) - JE KLINGE; leer bzw. 0 heisst: keine Angabe.
    // Ein `saber`-Schluessel NACH einer Farbangabe loescht sie wieder,
    // denn WP_SaberParseParms setzt das ganze Schwert neu auf - der Leser
    // tut dasselbe.
    std::array<std::array<std::string, kMaxKlingen>, 2> saberFarbe{};
    std::array<std::array<float, kMaxKlingen>, 2> saberLaenge{};
    std::array<std::array<float, kMaxKlingen>, 2> saberRadius{};
};

using NpcMap = std::map<std::string, NpcDef>;   // Typ -> Beschreibung

// rc604 jk2: Jedi Outcast liest ext_data/NPCs.cfg (dann ext_data/*.npc) in
// EINEN Puffer und sucht den Namen von vorn (NPC_LoadParms,
// codeJK2/game/NPC_stats.cpp:2223-2249; NPC_ParseParms) - der ERSTE Eintrag
// gewinnt. "class kyle" und "playerTeam player" stehen dort ohne Vorsatz:
// TranslateClassName/TranslateTeamName (NPC_stats.cpp:139-163) gegen die
// Tabellen ClassNames/TeamNames - hier gleich als "CLASS_KYLE"/"TEAM_PLAYER"
// abgelegt, wie es die JKA-Dateien schreiben.
void parseNpcFile(const std::string& text, NpcMap& out, bool jk2 = false);
// rc604 jk2: TranslateClassName/TranslateTeamName von JK2 - unbekannt ergibt
// "CLASS_NONE" bzw. "TEAM_FREE".
[[nodiscard]] std::string jk2KlassenName(const std::string& wert);
[[nodiscard]] std::string jk2TeamName(const std::string& wert);
// FIX6 P51: largestScale fuer G2_ComputeLOD (tr_ghoul2.cpp:874-886 MD9: das Groesste der drei s.modelScale, 0 -> 1 erst
// dort, siehe modell::lodWieImSpiel) - aus s.modelScale, wie NPC_ParseParms es fuer diesen NPC-Typ hinterlaesst.
[[nodiscard]] float npcGroessteSkala(const NpcDef& d) noexcept;

// --- Lichtschwerter ----------------------------------------------------
//
// Gemeldet: "weder die Lichtschwerter werden geladen und ordentlich
// angezeigt als auch die Sounds."
//
// Die Kette, im Quelltext nachgesehen:
//
//   NPC_type            "md_ani_ga"     aus dem NPC_spawner der Karte
//   -> saber            "anakin_ep2"    aus ext_data/npcs/*.npc
//   -> .sab-Eintrag                     aus ext_data/sabers/*.sab
//   -> soundOn / saberModel / ...
//
// Der Aufbau einer .sab-Datei ist derselbe wie bei .npc und den
// Shaderskripten: Name, geschweifte Klammer, Zeilen mit Schluessel und
// Wert. Die Schluesselnamen stehen in wp_saberLoad.cpp:1827 ff.
//
// Fehlt ein Klangschluessel, gelten die Vorgaben aus
// wp_saberLoad.cpp:368 ff.:
//
//     soundOn   sound/weapons/saber/enemy_saber_on.wav
//     soundLoop sound/weapons/saber/saberhum3.wav
//     soundOff  sound/weapons/saber/enemy_saber_off.wav
//
// Gemessen an den 28 .sab-Dateien aus MD_Hilts und assets1: 261
// Eintraege, davon 252 mit eigenem soundOn - die Vorgabe greift also
// selten, aber sie greift.
struct SaberDef {
    std::string name;        // Klartextname, nur zur Anzeige
    std::string model;       // saberModel, ein .glm
    std::string soundOn;
    std::string soundLoop;
    std::string soundOff;
    std::string color;
    float length = 0.0F;
    // saberRadius. Die Vorgabe der Engine sind 3
    // (SABER_RADIUS_STANDARD, wp_saber.h:57).
    float radius = 3.0F;
    // --- Mehr als eine Klinge ----------------------------------------
    //
    // Doppelklingen, Zweihaender und Griffe ohne Klinge (Elektrostab,
    // Gaffi-Stock). Ueber die .sab-Dateien der Mod gezaehlt: 94 mal
    // numBlades 2, 85 mal twoHanded 1, 71 mal noBlade 1.
    std::string type;          // saberType, gross geschrieben
    std::string holsterPlatz;  // holsterPlace, gross; leer: Vorgabe nach dem Typ (holsterPlatzVorgabe)
    int numBlades = 1;         // numBlades, 1..8 (Saber_ParseNumBlades)
    int bladeStyle2Start = 0;  // ab dieser Klinge gelten die *2-Schalter
    bool twoHanded = false;
    bool boltToWrist = false;
    bool noBlade = false;
    bool noBlade2 = false;
    bool noDlight = false;    // rc608 Teil 10b: noDlight  -> SFL2_NO_DLIGHT (Saber_ParseNoDLight)
    bool noDlight2 = false;   // rc608 Teil 10b: noDlight2 -> SFL2_NO_DLIGHT2
    // Kampfstile, Bitmasken aus 1 << SS_* (wp_saberLoad.cpp:1320 ff.):
    // saberStyle lernt EINEN Stil und verbietet alle anderen,
    // saberStyleLearned/-Forbidden fuegen einen hinzu. singleBladeStyle
    // gilt, solange von zwei Klingen nur die erste brennt.
    int stylesLearned = 0;
    int stylesForbidden = 0;
    int singleBladeStyle = 0;
    // KAMPF: swingSound1..3, animSpeedScale, maxChain, lungeAtkMove (wp_saberLoad.cpp)
    std::array<std::string, 3> swingSound{};
    float animSpeedScale = 1.0F;
    int maxChain = 0;
    std::string lungeAtkMove;
    std::string readyAnim;     // Zeitleiste 6: readyAnim (gross), leer = -1
    // Je Klinge, in der Reihenfolge der Datei ausgewertet: saberColor
    // setzt ALLE acht, saberColor2 nur die zweite (wp_saberLoad.cpp:878
    // ff.). Leer bzw. 0 heisst: keine Angabe - dann gilt die Vorgabe
    // (zufaellige Farbe, Laenge 32, Radius 3; ebenda:626 ff.).
    std::array<std::string, kMaxKlingen> bladeColor{};
    // Pruefung 3: "disarmable 0" -> SFL_NOT_DISARMABLE (Saber_ParseDisarmable,
    // wp_saberLoad.cpp:860 OJ); "fallSound1..3" (WP_SaberFallSound waehlt mit
    // Q_irand(0, 2) - nur, wenn die erste gesetzt ist).
    bool nichtEntwaffnbar = false;
    std::array<std::string, 3> fallKlang{};
    std::array<float, kMaxKlingen> bladeLength{};
    std::array<float, kMaxKlingen> bladeRadius{};
    // rc601 (saber): blockSound1..3, blockEffect, noWallMarks ... (WP_SaberParseParms).
    SaberKontaktWerte kontakt;
};

using SaberMap = std::map<std::string, SaberDef>;

void parseSaberFile(const std::string& text, SaberMap& out);

// --- Waffen ------------------------------------------------------------
//
// Gefragt: "wo bekommen wir das Projektil her?"
//
// Aus ext_data/weapons.dat. Die Datei nennt je Waffe das Modell und die
// Effekte, und die Effekte sind gewoehnliche .efx-Dateien - Line-Primitive,
// die behaved laengst zeichnet. Ein Beispiel aus assets1:
//
//     weapontype       WP_BLASTER
//     weaponmodel      models/weapons2/blaster_r/blaster.md3
//     muzzleEffect     blaster/muzzle_flash
//     missileFuncName  blaster_func
//
// Der Weg zum Bild ist damit: NPC_type -> .npc `weapon` -> weapons.dat
// -> `muzzleEffect` und das Modell -> dessen Tag "tag_flash" -> dort
// haengen Muendungsblitz und Startpunkt des Geschosses.
struct WeaponDef {
    std::string model;         // weaponmodel
    std::string altModel;      // altweaponmodel (kotorWeapons)
    std::string muzzleEffect;  // muzzleEffect, OHNE "effects/" und ".efx"
    std::string altMuzzleEffect;
    int fireTimeMs = 0;        // firetime
    // KAMPF b1: alle Zeilen des Blocks, Schluessel klein, Werte wie gelesen (WP_LoadWeaponParms liest daraus weaponData[] - die
    // Kampfscheibe braucht ammotype, energypershot, damage ...)
    std::map<std::string, std::string> werte;
};

// Schluessel ist der weapontype, z.B. "WP_BLASTER".
using WeaponMap = std::map<std::string, WeaponDef>;

void parseWeaponsDat(const std::string& text, WeaponMap& out);

// --- Was von einer Waffe in der Hand haengt ----------------------------
//
// weapons.dat nennt ein .md3 (das Modell der Ich-Ansicht). In die Hand
// einer Figur kommt aber ein Ghoul2-Modell, und der Name wird dafuer
// umgeschrieben (G_CreateG2AttachedWeaponModel, wp_saber.cpp:729 ff.):
//
//     ".md3" abschneiden; steht nirgends "_w" und nicht "noweap" darin,
//     "_w" anhaengen; dann ".glm" anhaengen.
//
// Aus models/weapons2/blaster_r/blaster.md3 wird also blaster_w.glm. Ein
// Pfad ohne ".md3" bleibt, wie er ist (Schwertgriffe sind schon .glm).
// Ein LEERER Name wird zum Standardgriff - so steht es dort auch.
[[nodiscard]] std::string waffenWeltmodell(const std::string& weaponMdl);

// Eine Schwertfarbe festlegen, wie TranslateSaberColor sie liest
// (NPC_stats.cpp:402 ff.), klein geschrieben.
//
// "random" waehlt die Engine mit Q_irand(SABER_ORANGE, SABER_PURPLE) -
// orange, gelb, gruen, blau oder lila, NIE rot. "prequel_random" gruen oder
// blau. Hier nicht zufaellig, sondern aus `saat` (Figurenname, Fach,
// Klinge) berechnet: eine Vorschau, die man anhaelt und zurueckspult, darf
// nicht bei jedem Aufbau eine andere Farbe zeigen - aber jede Figur soll
// ihre EIGENE bekommen statt aller dieselbe. Leer gilt wie "random": so
// belegt WP_SaberSetDefaults jede Klinge (wp_saberLoad.cpp:626).
[[nodiscard]] std::string saberFarbeAufloesen(const std::string& name,
                                              const std::string& saat);

// Eine Farbe, die TranslateSaberColor NICHT beim Namen kennt, als RGB 0..1
// (Q_parseSaberColor, q_shared.cpp:666 ff.): ein Buchstabe u..z und sechs
// Hexziffern ("xff3f00" - so steht es 36 mal in den .sab-Dateien der Mod),
// oder ein Buchstabe a..t als Farbton. Unlesbare Hexziffern ergeben weiss,
// wie dort. false fuer die benannten Farben (red, orange, yellow, green,
// blue, purple, unstable_red, black, white, rgb, custom) - die zeichnet die
// Engine mit eigenen Bildern statt mit einer Farbe.
[[nodiscard]] bool saberFarbeRgb(const std::string& farbe, float rgb[3]);

// Die Waffe, die ein NPC bekommt, wenn seine .npc keine nennt oder WP_NONE
// sagt: NPC_Begin ruft dann NPC_SetWeapons (NPC_spawn.cpp:1848), und das
// sucht nach Team und NPC_type aus (NPC_WeaponsForTeam, ebenda:1342 ff.).
// Rueckgabe z.B. "WP_BLASTER"; "WP_NONE", wenn es keine gibt.
[[nodiscard]] std::string npcTeamWaffe(const std::string& team,
                                       const std::string& npcType,
                                       int spawnflags);
// rc604 fix604 (JK2 Stufe 3): dasselbe nach Jedi Outcast (codeJK2/game/
// NPC_spawn.cpp:401-670) - dort die einzige Quelle der Waffe.
[[nodiscard]] std::string npcTeamWaffeJk2(const std::string& team, const std::string& npcType, int spawnflags);

// Haelt die Figur ein Schwert, so dass seine Klingen wachsen und gezeichnet
// werden? ps.weapon == WP_SABER - oder unbekannt (siehe ActorState::waffe).
[[nodiscard]] bool haeltSaber(const ActorState& st) noexcept;

// Wie lang ist Klinge `klinge` von Schwert `saberNr` zur Zeit ms?
//
// Die Engine laesst jede Klinge fuer sich wachsen und schrumpfen, mit
// lengthMax/10 je 100 ms (cg_players.cpp:16233 ff., cg_ignitionSpeed
// Vorgabe 1) - also eine Sekunde von null bis voll. Das geschieht NUR,
// solange die Figur das Schwert haelt (der Block steht unter "weapon ==
// WP_SABER", ebenda:16200); sonst bleibt die Laenge stehen.
//
// Nicht nachgebildet: SS_FAST waechst doppelt so schnell (lengthMax/5).
// Den Kampfstil einer Figur kennt behaved nicht.
[[nodiscard]] float klingenLaenge(const ActorState& st, int saberNr, int klinge,
                                  double ms) noexcept;

// --- Nur fuer den Aufbau (src/ausruestung.cpp) --------------------------
//
// buildScene legt damit die Ausstattung beim Spawnen fest und loest Namen in
// Indizes auf; Actor::at wendet die Schritte an. Sie stehen hier und nicht
// versteckt, damit die Proben (tests/scenetest.cpp) sie einzeln pruefen
// koennen.

// Pfad in Actor::modelle eintragen (einmal je Pfad) und den Index liefern.
// Leer liefert -1.
int modellIndex(Actor& a, const std::string& pfad);
// Die SaberArt fuer diesen .sab-Namen und dieses Fach holen oder anlegen.
// Leerer Name: die Vorgaben von WP_SaberSetDefaults.
int saberArtIndex(Actor& a, const std::string& name, int fach,
                  const SzenenHilfe* hilfe);
// rc604 jk2: das Schwert einer Figur in Jedi Outcast (keine .sab) - Griff,
// Laenge, Farbe und Klaenge nach Klasse und NPCs.cfg (codeJK2 WP_SetSaberModel,
// WP_SaberInitBladeData). def darf nullptr sein.
int saberArtJk2(Actor& a, const NpcDef* def);
// rc608 Teil 10: G_SetSabersFromCVars (g_client.cpp:2488 MD, :1850 OpenJK) fuer den Spieler und jede Figur
// mit "playerModel player" (G_InitPlayerFromCvars nach NPC_ParseParms, NPC_stats.cpp:4646 MD): das erste
// Schwert neu aus g_saber (WP_SaberParseParms setzt vorher die Vorgaben, Laenge und Radius der .npc
// sind fort), alle seine Klingen in g_saber_color. g_saber2 "" laesst das zweite, wie es ist. Vorgaben
// beider Regelwerke (g_main.cpp:829-831 MD, :693-695 OpenJK): "single_1", "", "yellow".
void spielerSchwertAusCvars(NpcDef& def);
// Das Weltmodell einer Waffe als Index in Actor::modelle; -1, wenn weapons.dat
// fehlt oder die Waffe dort nicht steht.
int waffenModellIndex(Actor& a, const std::string& waffe, bool kotor,
                      const SzenenHilfe* hilfe);
// rc605 (Rest): Jedi Outcast - G_NPCMunroMatchPlayerWeapon (codeJK2/game/
// g_active.cpp:1119-1129, aus ClientThink 2170): ein NPC "kyle" mit
// NPCAI_MATCHPLAYERWEAPON (NPC_spawn.cpp:1274-1279) uebernimmt ausserhalb der
// Skriptkamera in jedem Bild die Waffe des Spielers (G_MatchPlayerWeapon,
// 1078-1117: ueber WP_DET_PACK -> WP_BRYAR_PISTOL, WP_NONE aendert nichts),
// bis ein eigenes SET_WEAPON das Merkmal loescht (Q3_SetWeapon, Q3_Interface.cpp:
// 3311-3398). Fuegt die Waffenschritte ein; der Spieler ist "kyle" ohne
// kartenFigur (bzw. "player"), seine Kamerazeiten stehen in kameraVerborgen.
void munroWaffenAbgleich(Scene& s, const SzenenHilfe* hilfe);
// rc608: Bewusste Abweichung vom Spiel (shank 02.11.: "ich mag es nicht das man den spieler in
// der Vorschau sieht. Bei den Cutscenes"). Das Spiel verbirgt den Spieler nur in den Kameraspannen
// (kameraVerborgen). In einer Szene mit Kameraspur fehlt er in der Vorschau auch in den Abschnitten
// davor, dazwischen und danach, ausser das Skript spricht ihn dort mit einem eigenen Schritt an:
// Dieser ganze Abschnitt bleibt sichtbar. Gibt die verborgenen Abschnitte zurueck ([von, bis), bis < 0
// heisst bis zum Ende).
// rc608: NPC_Use auf ein CLASS_VEHICLE (NPC_reactions.cpp OJ 1075-1096): use durch sich selbst wirft alle ab, der
// eigene Reiter steigt ab, sonst Board (g_vehicles.cpp OJ 629): nicht auf einem toten Fahrzeug, nicht wer schon
// reitet, ein NPC nur ohne Fahrer. Der Spieler wird immer Fahrer ("ALWAYS let the player be the pilot"), ein alter
// Fahrer faellt ab. Liest die Benutzungen des Ablaufs der Zeit nach und fuellt Actor::ritte.
struct RittBenutzung {
    double ms = 0.0;
    std::string ziel;
    std::string wer;
};
void rittePlanen(std::vector<Actor>& figuren, std::vector<RittBenutzung> benutzt);
// ValidateBoard: rechter Vektor des Fahrzeugs gegen die Richtung zur Figur, bei 0,5 links oder rechts, sonst von hinten.
[[nodiscard]] int boardingSeite(float fahrzeugGier, const float fahrzeugOrt[3], const float figurOrt[3]) noexcept;
// AnimateRiders je Fahrzeugart: Aufsteigen (VS_MOUNT/VT_MOUNT, 40 Prozent der Laenge bei den Speedern), danach
// der Leerlauf mit der Waffenhaltung (WeaponPose). Name der Animation, leer: Fahrzeugart ohne Reiteranimation.
[[nodiscard]] std::string reiterAufsteigen(const std::string& fahrzeugTyp, int boarding);
[[nodiscard]] std::string reiterLeerlauf(const std::string& fahrzeugTyp, const std::string& waffe, bool movieDuels);
// rc608 Teil 13d: Die Waffe des Reiters. Board (g_vehicles.cpp OJ 804-822, MD 766-792): bei numHands 2 nur die
// Waffen, die auf Speeder und Tier erlaubt sind (OpenJK Schwert und E-11, Movie Duels dazu Pistolen, Bowcaster,
// Repeater, DEMP2, Flechette; der Spieler in Movie Duels immer WP_NONE), sonst WP_NONE. Nach dem Aufsteigen
// (`aufgestiegen`) AnimateRiders "Put Away Saber When It Is Not Active" (SpeederNPC.cpp OJ 858-873, MD 960-975;
// AnimalNPC.cpp MD 709-723): ein Schwert ohne aktive Klinge wird WP_NONE.
[[nodiscard]] std::string reiterWaffe(const std::string& fahrzeugTyp, int haende, const std::string& waffe, bool saberAn, bool spieler,
                                      bool aufgestiegen, bool movieDuels);
[[nodiscard]] std::vector<std::pair<double, double>> spielerVorschauSpannen(
    const std::vector<std::pair<double, double>>& kamera, const std::vector<ActorStep>& schritte);
// Die Ausstattung beim Spawnen. def ist die .npc der Figur oder nullptr.
void ausstattungBeimSpawnen(Actor& a, const NpcDef* def, const SzenenHilfe* hilfe,
                            int spawnflags);
// Einen Waffen- oder Schwertschritt anwenden (Kind::Waffe, SaberWahl,
// SaberFarbe, KlingeSchalter, HandModell und Saber).
void ausruestungSchritt(const Actor& a, ActorState& st, const ActorStep& step);
// Was sich erst aus dem ganzen Zustand ergibt (der Summton).
void ausruestungAbschluss(const Actor& a, ActorState& st);

// --- Die Kampfhaltung mit brennender Klinge ----------------------------
//
// Eine Figur, die mit Lichtschwert in der Hand steht, steht im Spiel
// nicht in BOTH_STAND1: PM_Footsteps waehlt, solange irgendeine Klinge
// Laenge hat, eine Kampfhaltung nach ps.saberAnimLevel.
//
// OpenJK (der switch in PM_Footsteps, bg_pmove.cpp:8249-8273):
//
//     SS_FAST, SS_TAVION  BOTH_SABERFAST_STANCE   SS_DUAL   BOTH_SABERDUAL_STANCE
//     SS_STRONG           BOTH_SABERSLOW_STANCE   SS_STAFF  BOTH_SABERSTAFF_STANCE
//     sonst               BOTH_STAND2
//
// Movie Duels: PM_ReadyPoseForSaberAnimLevel (mdgit bg_pmove.cpp:18789 ff.,
// fuer einen NPC ...NPC, :17504). Was sie waehlt, haengt an
// g_SerenityJediEngineMode. Wirksam ist 0 (Zeitleiste 5, nur gelesen): die
// installierte MovieDuels-gamex86_64.dll (27.10.2026) meldet die Cvar zwar
// mit "2" an, aber die Oberflaeche in MovieDuels-SP.x86_64.exe hat sie
// vorher mit "0" angelegt (cvarTable, CL_StartHunkUsers -> CL_InitUI vor
// SV_SpawnServer -> SV_InitGameProgs; Cvar_Get behaelt den Wert), keine
// Config setzt sie, und ui/main.menu (Update 9) schreibt beim ersten Start
// "seta g_SerenityJediEngineMode 0". mdgit hat ueberall "0". Mit 0 und
// g_ActivateAnimationStyle 0 gilt die "JKA fallback"-Tabelle:
//
//     SS_FAST   BOTH_SABERFAST_STANCE_JKA     SS_TAVION  BOTH_SABERTAVION_STANCE_JKA
//     SS_MEDIUM BOTH_STAND2                   SS_DUAL    BOTH_SABERDUAL_STANCE_JKA
//     SS_STRONG BOTH_SABERSLOW_STANCE_JKA     SS_STAFF   BOTH_SABERSTAFF_STANCE_JKA
//     SS_DESANN BOTH_SABERDESANN_STANCE_JKA   sonst      BOTH_STAND2
//
// md: Regelwerk Movie Duels. Jedi Outcast nimmt die Tabelle von OpenJK.
[[nodiscard]] const char* saberHaltungFuerStil(int stil, bool md) noexcept;
// ps.saberAnimLevel im Zustand st: der Startstil, berichtigt wie in
// PM_WeaponLightsaber (bg_pmove.cpp:22686 ff.) - singleBladeStyle,
// verbotene Stile (WP_SaberStyleValidForSaber, WP_UseFirstValidSaberStyle),
// zwei Schwerter.
[[nodiscard]] int saberStilJetzt(const Actor& a, const ActorState& st) noexcept;
// Zeitleiste 5: was PM_Footsteps von der Figur zur Zeit ms weiss (bhed/pmanim.h)
// - Klasse, Waffe, Klinge, Stil, zweite Pistole, Regelwerk. laufTempo bleibt 0
// (nur der laufende Wampa braucht es; die Aufnahme setzt es).
[[nodiscard]] PmFigur pmFigurVon(const Actor& a, const ActorState& st, double ms);
// Setzt die Kampfhaltung, wenn st gerade in der Grundhaltung steht
// (Actor::at ruft es nur dann). Mit Blende beim Zuenden und nach dem
// Einfahren der Klinge zurueck in den Stand.
void saberGrundhaltung(const Actor& a, ActorState& st, double ms);

// --- Wo ein Schuss anfaengt --------------------------------------------
//
// Berichtigt: "SBD schiesst es aus der Hand, deshalb gibt es kein eigenes
// Waffenmodell."
//
// Damit faellt der Weg ueber `tag_flash` weg - der gilt nur, wenn ein
// Waffenmodell gezeichnet wird. Ohne eines rechnet die Engine die Muendung
// aus dem ENTITYURSPRUNG, ganz ohne Bolzen (CalcMuzzlePoint,
// g_weapon.cpp:449 ff.):
//
//     VectorCopy( ent->currentOrigin, muzzlePoint );
//     switch( ent->s.weapon ) {
//     case WP_BLASTER:
//         muzzlePoint[2] += ent->client->ps.viewheight;
//         muzzlePoint[2] -= 1;
//         VectorMA( muzzlePoint, 2, forwardVec, muzzlePoint );  // NPC
//         VectorMA( muzzlePoint, 1, vrightVec, muzzlePoint );
//
// Die Blickhoehe ist standheight + STANDARD_VIEWHEIGHT_OFFSET, also
// 40 + (-4) = 36 (bg_public.h:52 und 63, NPC_stats.cpp:2031). Fuer einen
// Blaster liegt die Muendung damit 35 Einheiten ueber dem Ursprung, zwei
// nach vorn und eine nach rechts.
//
// Der Kommentar dort sagt auch, warum die zwei so klein sind: "NPC, don't
// set too far forward otherwise the projectile can go through doors".
//
// `yawDeg` ist der Gierwinkel der Figur. Rueckgabe in Weltkoordinaten.
void muzzlePoint(const float origin[3], float yawDeg,
                 const std::string& weapon, float out[3]);

// Die Geschwindigkeiten der Engine, in Einheiten je Sekunde.
// Aus NPC_stats.cpp: walkSpeed = 90, runSpeed = 300.
// --- Wie schnell die ANIMATION dabei laeuft -----------------------------
//
// Gemeldet: "statt sauber ueber den Boden zu laufen slidet er dauerhaft
// ein bisschen, und das wird auch das Stottern ausloesen."
//
// Genau das gleicht die Engine aus, und der Schalter dafuer ist
// standardmaessig AN (`g_noFootSlide`, Vorgabe "1", g_main.cpp:640).
//
// bg_panimate.cpp:4824:
//
//     animSpeed *= (gent->resultspeed / moveSpeedOfAnim);
//     if (animSpeed < 0.01f) animSpeed = 0.01f;
//     if (animSpeed > 1.5f * timeScaleMod) animSpeed = 1.5f * timeScaleMod;
//
// `moveSpeedOfAnim` ist die Geschwindigkeit, FUER DIE die Animation
// gebaut wurde. Laeuft die Figur schneller, laeuft auch die Animation
// schneller - und die Fuesse bleiben am Boden.
//
// Die Werte stehen im selben Block (ebenda:4778 ff.):
inline constexpr float kAnimSpeedWalk = 50.0F;    // gehen
inline constexpr float kAnimSpeedRun = 150.0F;    // laufen
inline constexpr float kAnimSpeedHocke = 75.0F;   // Pruefung 3: BOTH_CROUCH1WALK(BACK) (bg_panimate.cpp:4778-4781 OJ)
inline constexpr float kAnimSpeedCrouch = 75.0F;  // geduckt gehen
// Die Obergrenze aus derselben Stelle. timeScaleMod ist 1, solange die
// Zeit nicht gedehnt wird.
inline constexpr float kAnimSpeedMax = 1.5F;
inline constexpr float kAnimSpeedMin = 0.01F;

inline constexpr float kWalkSpeed = 90.0F;
inline constexpr float kRunSpeed = 300.0F;

// =====================================================================
// Paket bewegung (rc601): Laufen wie im Spiel
// =====================================================================
//
// Gemeldet: "NPCs don't walk to waypoints correctly. Looks like they ignore
// WALK_SPEED and RUN_SPEED."
//
// Ein Laufziel, so wie Q3_SetNavGoal es aufloest (MovieDuels-SJE-SP
// code/game/Q3_Interface.cpp:2106 ff., gleich in OpenJK):
//
//     if ( TAG_GetOrigin2( NULL, name, goalPos ) == false ) {
//         targ = G_Find( NULL, FOFS(targetname), name );   // ... radius
//         if ( !targ ) { "can't find NAVGOAL"; return qfalse; }  // altes Ziel bleibt
//     } else {
//         goalRadius = TAG_GetRadius( NULL, name );
//         NPC_SetMoveGoal( ent, goalPos, goalRadius, qtrue );
//         return qtrue;                                      // TID_MOVE_NAV haelt
//     }
struct NavZiel {
    bool gefunden = false;   // false: die Engine findet nichts, das alte Ziel bleibt
    bool marke = false;      // ein TAG (ref_tag, waypoint_navgoal): die Aufgabe haelt
    float ort[3]{};
    double radius = 12.0;    // NPCInfo->goalRadius
    // rc604 fix604 (JK2 Stufe 3): NAVGOAL_USE_RADIUS (codeJK2/game/g_nav.cpp:1356)
    bool mitRadius = false;
};
[[nodiscard]] NavZiel navZielAufloesen(const MapData& map, const std::string& name);
// rc605 (fix605): ein Vektor aus $tag( "name", ORIGIN|ANGLES )$ wie ICARUS
// (CTaskManager::Get -> CQuake3GameInterface::GetTag -> TAG_GetOrigin/Angles).
// false: kein tag()-Ausdruck oder kein solcher TAG - dann scheitert der set.
[[nodiscard]] bool tagVektor(const MapData& map, const std::string& ausdruck, float out[3]);

// G_Find( NULL, FOFS(targetname), name ) - so wie SET_WATCHTARGET,
// SET_VIEWTARGET und ein Laufziel ohne TAG ihr Ziel finden: ohne
// Gross/klein; Entities, die das Spiel beim Laden freigibt (waypoint,
// waypoint_small, waypoint_navgoal, ref_tag, info_null), findet es nicht;
// eine Figur heisst wie ihr NPC_targetname, der Spieler "player".
// istFigur: das Ziel ist ein NPC oder der Spieler.
[[nodiscard]] bool engineFindet(const MapData& map, const std::string& name, float out[3],
                                bool* istFigur = nullptr);
// pruefung1: zwei Entity-Namen so vergleichen, wie die Engine sie sucht -
// ohne Gross/klein (G_Find mit Q_stricmp, GetByName mit Q_strupr).
[[nodiscard]] bool engineNamenGleich(const std::string& a, const std::string& b);

// Das Geh- und Lauftempo, das der Ablauf (AblaufWelt::tempo) fuer eine Figur
// nimmt, bevor das Skript es aendert: die Werte aus der .npc beim Spawnen.
// -1 fuer eine unbekannte Figur.
[[nodiscard]] std::function<float(const std::string& figur, bool gehen)> ablaufTempo(const Scene& s);
// rc601 (bewegung, teil 3): Fallen und Vorlauf je Figur fuer den Ablauf
// (AblaufWelt::vorlauf) - dieselbe Regel wie der erste Plan in der Szene.
[[nodiscard]] std::function<int(const std::string& figur)> ablaufVorlauf(const Scene& s);
// rc605 (fix605): AblaufWelt::bleibtFest aus der Szene - Figuren der Klasse
// CLASS_MARK1 oder CLASS_INTERROGATOR (.npc "class").
[[nodiscard]] std::function<bool(const std::string& figur)> ablaufBleibtFest(const Scene& s);

// rc601 (bewegung, Durchsicht 2): was die Engine beim Spawnen nach der
// Schwierigkeit (g_spskill, SzenenHilfe::schwierigkeit) an den Werten der .npc
// aendert - in der Reihenfolge von NPC_Begin:
//   * yawSpeed (NPC_spawn.cpp:1828-1877 MD): "rodian" nichts; Stormtrooper,
//     Guard, Clonetrooper, SBD, Battledroid, Swamptrooper, Impworker und
//     "rodian2" auf 0 mal 0,75, auf 2 mal 1,5; Reborn, BoC, Shadowtrooper,
//     Galen auf 1 mal 1,25, auf 2 mal 1,5; sonst ("default:;", also auch auf
//     3 = Jedi Master) nichts. OpenJK kennt nur Stormtrooper/Swamptrooper/
//     Impworker/rodian2 bzw. Reborn/Shadowtrooper.
//   * NPC_SetMiscDefaultData (NPC_spawn.cpp:335-346, 633-641 MD = OpenJK):
//     CLASS_SAND_CREATURE ab 2 runSpeed *= 1.5f (int), CLASS_TUSKEN ab 2
//     runSpeed 280 und walkSpeed 65.
// yawSpeed ist float, walkSpeed/runSpeed int (b_public.h:193-195).
void npcWerteBeimSpawnen(const NpcDef& def, const std::string& npcTyp, int schwierigkeit, float& yawSpeed,
                         float& gehTempo, float& laufTempo);

// rc601 (bewegung, Durchsicht 2): die Drehrate, mit der NPC_UpdateAngles dreht
// (NPC_utils.cpp:274-290 MD), je Denkbild nach der Waffe IN DER HAND:
// WP_EMPLACED_GUN yawSpeed 20, sonst ein Rocket Trooper ohne Feind 1, sonst
// stats.yawSpeed (yawRate, schon als Grad/s). waffe "" heisst: die beim
// Spawnen (Actor::startWaffe); "drop" legt sie ab (WP_NONE).
[[nodiscard]] float npcDrehrate(const Actor& a, const std::string& waffe, float yawRate);
// rc604 fix604b (A1): der Takt, in dem NPC_UpdateAngles die Figur wirklich
// dreht (GierLauf::taktMs) - npcVerhaltenTaktMs mit der Waffe in der Hand
// ("" = Startwaffe), dem Rang und der Spielstufe des Regelwerks. Jedi Outcast
// bleibt bei 50 (Auftrag fix604b: JK2 unveraendert, siehe NOTIZEN_fix604b.md).
[[nodiscard]] int npcDrehTaktMs(const Actor& a, const std::string& waffe);
[[nodiscard]] int npcDrehTaktMs(const std::string& waffe, const std::string& rang);
// Fuer den Ablauf (AblaufWelt::drehrateNpc/drehrateYaw): dasselbe je Name,
// und die yawSpeed-Rate beim Spawnen (.npc, Schwierigkeit). -1: unbekannt.
[[nodiscard]] std::function<float(const std::string& figur, const std::string& waffe, float yawRate)> ablaufDrehrate(
    const Scene& s);
[[nodiscard]] std::function<float(const std::string& figur)> ablaufDrehrateYaw(const Scene& s);
// rc601 integ: der Takt des Verhaltens je Figur und Waffe in der Hand fuer den
// Ablauf (AblaufWelt::verhaltenTakt) - npcVerhaltenTaktMs mit dem Regelwerk
// zur Zeit des Aufrufs, Rang und Startwaffe aus der Szene.
std::function<int(const std::string&, const std::string&)> ablaufVerhaltenTakt(const Scene& s, int spielstufe);

// =====================================================================
// Paket bewegung (rc601): Drehen wie im Spiel
// =====================================================================
//
// Gemeldet: "NPCs don't rotate with their YAW_SPEED. They just instantly
// turn."
//
// In der Engine geht JEDE Drehung eines NPC durch einen einzigen Regler,
// NPC_UpdateAngles (NPC_utils.cpp:235 ff., MD; OpenJK NPC_utils.cpp:221):
//
//     error = AngleDelta( ps.viewangles[YAW], targetYaw );
//     if ( fabs( error ) > MIN_ANGLE_ERROR ) {
//         decay = 60.0 + yawSpeed * 3;  decay *= 50.0f / 1000.0f;
//         error naeher an 0 um decay, ohne Ueberschiessen
//     }
//     ucmd.angles[YAW] = ANGLE2SHORT( targetYaw + error ) - ...
//
// targetYaw ist desiredYaw. Den schreiben STEER beim Gehen (Laufrichtung,
// g_navigator.cpp:4152), NPC_BSCinematic mit Watchtarget (jedes Denkbild,
// NPC_behavior.cpp:304-315), Q3_SetDYaw (SET_DYAW, SET_VIEWTARGET,
// SET_ANGLES) und G_Roff.
//
// Takt: Movie Duels ruft das Verhalten - und damit NPC_UpdateAngles - in
// JEDEM Denkbild zu 50 ms (NPC_Think, NPC.cpp:2213 und 2359-2368:
// nextBStateThink = level.time + FRAMETIME/2, mit Klinge FRAMETIME/4). Also
// dreht ein NPC (60 + 3*yawSpeed) Grad je Sekunde, 330 bei yawSpeed 90.
// Im unveraenderten OpenJK laeuft das Verhalten nur alle FRAMETIME = 100 ms
// (OpenJK NPC.cpp:2487) - dort ist es die HAELFTE (ausser Jedi mit
// Schwert ab Rang lt auf g_spskill >= 2). behaved rechnet wie Movie Duels.
inline constexpr float kMinAngleError = 0.01F;   // b_local.h, MIN_ANGLE_ERROR
inline constexpr double kNpcDenktaktMs = 50.0;   // NPC_Think: nextthink = level.time + FRAMETIME/2

// AngleNormalize180 (q_math.c): das Ergebnis liegt in (-180, 180].
[[nodiscard]] float winkel180(float a) noexcept;

// Der Gierwinkel eines NPC zwischen zwei Ereignissen. Geschlossen gerechnet
// und genau an jedem Denkbild nach dem Ereignis; dazwischen linear, wie
// cgame zwischen zwei Bildern mittelt. Eine Kehre um genau 180 Grad laeuft
// wie AngleDelta sie liefert (+180: der Winkel nimmt ab).
struct GierLauf {
    float yaw0 = 0.0F;                 // viewangles[YAW] zu t0
    double t0 = 0.0;
    float ziel = 0.0F;                 // desiredYaw
    float rate = kNpcTurnDegPerSec;    // Grad je Sekunde: (60 + 3*yawSpeed)
    // rc604 fix604b (A1): OpenJK dreht nur in Denkbildern mit Verhalten - im
    // Zweig ohne Verhalten ueberschreibt memcpy(&ucmd, &NPCInfo->last_ucmd)
    // die Winkel, die NPC_UpdateAngles eben gerechnet hat (code/game/NPC.cpp:
    // 2515-2520). taktMs ist npcVerhaltenTaktMs (50: jedes Denkbild, Movie
    // Duels), denkNullMs das erste NPC_Think (LaufZustand::denkNullMs, dieselbe
    // Vorgabe: Kartenstart + 150 ms - so rechnen Szene und Ablauf dieselbe Phase).
    int taktMs = 50;
    double denkNullMs = kNavKartenSpawnMs + 150.0;
    [[nodiscard]] float bei(double t) const noexcept;
    // Dreht die Figur im Denkbild tf? (nextBStateThink <= level.time)
    [[nodiscard]] bool drehBild(double tf) const noexcept;
    // Die Waffe in der Hand wechselt den Takt (SET_WEAPON).
    void taktAb(double t, int takt) noexcept {
        yaw0 = bei(t);
        t0 = t;
        taktMs = takt;
    }
    // desiredYaw wechselt (STEER, Watchtarget, SET_DYAW).
    void zielAb(double t, float neu) noexcept {
        yaw0 = bei(t);
        t0 = t;
        ziel = neu;
    }
    // SET_YAWSPEED gilt ab seiner Zeit, nicht rueckwirkend.
    void rateAb(double t, float r) noexcept {
        yaw0 = bei(t);
        t0 = t;
        rate = r;
    }
    // SetClientViewAngle und Q3_SetDYaw zugleich (SET_ANGLES): ein Sprung.
    void setzen(double t, float y) noexcept {
        yaw0 = y;
        ziel = y;
        t0 = t;
    }
};

// Wie lange TID_ANGLE_FACE haelt, wenn der Winkel `fehler` Grad vom Ziel
// entfernt ist: NPC_UpdateAngles meldet die Aufgabe im ersten Denkbild, in
// dem der Fehler schon null ist (NPC_utils.cpp:388-391), also ein Bild nach
// dem letzten Schritt. Mindestens ein Denkbild. Negativ: nie (Drehrate 0).
[[nodiscard]] double drehHalteMs(float fehler, float rate) noexcept;
// rc604 fix604b (A1): der Takt, in dem NPC_UpdateAngles wirklich dreht
// (GierLauf::taktMs/denkNullMs) und der Zeitpunkt, ab dem gezaehlt wird. Die
// Meldung "exact" kommt in jedem Denkbild (auch ohne Verhalten ruft NPC_Think
// NPC_UpdateAngles, NPC.cpp:2518), gedreht wird nur mit Verhalten.
struct DrehTakt {
    int ms = 50;
    double nullMs = 0.0;
    double abMs = 0.0;
    [[nodiscard]] bool dreht(double tf) const noexcept;
};
[[nodiscard]] double drehHalteMs(float fehler, float rate, const DrehTakt& takt) noexcept;
// rc601 (bewegung, teil 3): ANGLE2SHORT wie im Spiel. NPC_UpdateAngles schreibt
// ucmd.angles[YAW] = ANGLE2SHORT(targetYaw + error) - delta_angles[YAW]
// (NPC_utils.cpp:366 MD), PM_UpdateViewAngles macht daraus mit "short temp"
// viewangles[YAW] = SHORT2ANGLE(temp) (bg_pangles.cpp:1982-2015 MD) - die Gier
// hat 65536 Stufen (0,0055 Grad), jedes Denkbild neu abgeschnitten.
// npcGierSchritt: ein Denkbild; drehHalteMs(yaw, ziel, rate): wann
// TID_ANGLE_FACE fertig ist, Denkbild fuer Denkbild.
[[nodiscard]] float npcGierSchritt(float yaw, float ziel, float rate) noexcept;
[[nodiscard]] double drehHalteMs(float yaw, float ziel, float rate) noexcept;
[[nodiscard]] double drehHalteMs(float yaw, float ziel, float rate, const DrehTakt& takt) noexcept;

// =====================================================================
// Paket bewegung (rc601): Schwerkraft wie Pmove
// =====================================================================
//
// Gemeldet: "NPCs aren't affected by gravity."
//
// Bis rc600 war eine Figur rein kinematisch: Z kam aus dem Spawner, aus
// SET_ORIGIN oder einer geraden 3D-Linie zum Laufziel. Sie schwebte ueber
// Senken, sank in Anstiege, glitt schraeg zwischen zwei Etagen und blieb in
// der Luft stehen, wenn sie dort platziert war.
//
// Jeder NPC ist in der Engine ein client, den Pmove in jedem NPC_Think
// bewegt (NPC.cpp:2158-2161 und 2401-2405: ClientThink alle 50 ms, das
// Skript laeuft danach, :2414): PM_GroundTrace prueft
// 0,25 Einheiten unter dem Kasten (bg_pmove.cpp:7423), PM_StepSlideMove
// steigt hoechstens STEPSIZE hoch (bg_slidemove.cpp:368), PM_WalkMove klappt
// die Bewegung auf einen begehbaren Hang (bg_pmove.cpp:4340, 4522), und in
// der Luft zieht PM_SlideMove ps.gravity ab - als Trapez, also an jedem Takt
// genau z0 - g/2 t^2 (bg_slidemove.cpp:97-99). Die Konstanten (Movie Duels
// gleich OpenJK):
inline constexpr float kSchwerkraft = 800.0F;    // g_gravity (g_main.cpp:749)
inline constexpr float kStufe = 18.0F;           // STEPSIZE (bg_public.h:92)
inline constexpr float kFussTiefe = 24.0F;       // -DEFAULT_MINS_2 (bg_public.h:75)
inline constexpr float kNpcHalbBreite = 16.0F;   // DEFAULT_MAXS_0 (g_client.cpp, playerMaxs)
inline constexpr double kPmoveTaktMs = 50.0;     // ein Pmove je NPC_Think

// Ein senkrechter Strahl von `von` nach `bis` zur Zeit ms (Brush-Entities
// stehen, wo sie dann sind). true mit dem ersten Treffer von oben.
using BodenStrahl = std::function<bool(const std::array<float, 3>& von, const std::array<float, 3>& bis, double ms,
                                       std::array<float, 3>& treffer)>;

struct SchwerkraftHilfe {
    BodenStrahl strahl;
    double endeMs = 0.0;   // so weit wird gerechnet
    // Kann sich der Boden bei (x, y) zur Zeit ms bewegen (ein Brush-Modell,
    // das gerade faehrt, sich dreht oder erscheint)? Dann wird er in jedem
    // Takt neu abgefragt - eine Figur auf einem Aufzug faehrt mit. Ohne
    // Angabe: nur, wenn die Figur sich bewegt.
    std::function<bool(float x, float y, double ms)> beweglich;
    // rc601 (bewegung, Review): nur fuer die Probe - Ort, Verhalten und
    // "fort" je Takt wie frueher ueber Actor::at statt ueber den schnellen
    // Durchlauf durch die Schritte. Beide muessen Bit fuer Bit gleich sein
    // (tests/bewegungtest.cpp, "Review P1").
    bool nachActorAt = false;
};

// Der Boden unter dem Kasten der halben Breite hb: fuenf Strahlen (Mitte und
// die vier Ecken bei +-hb), der hoechste Treffer zwischen zOben und zUnten
// zaehlt - so traegt der 32x32-Kasten von PM_GroundTrace, solange ein Teil
// ueber dem Boden steht, und liegt am Hang auf der oberen Kante auf.
[[nodiscard]] bool bodenUnter(const BodenStrahl& strahl, float x, float y, float zOben, float zUnten, float hb,
                              double ms, float& bodenZ);

// Die Hoehe jeder Figur je Pmove-Takt einrechnen (Actor::hoehe; Actor::at
// nimmt dann Z daraus). Ohne Strahl geschieht nichts. Was gilt:
//
//   * Wer schon vor dem Skript da ist (Actor::erscheintMs < 0), ist laengst
//     gelandet: beim Skriptanfang steht er auf dem Boden unter dem Spawner.
//   * Wer im Ablauf gespawnt wird, steht zuerst am Spawner (DROPTOFLOOR
//     setzt im SP nur den Spawner um, nicht die Figur: G_SetOrigin auf eine
//     Entity ohne client, NPC_spawn.cpp:2469-2483 und 2659-2662), wird von
//     G_CheckInSolid bis 24 gehoben und faellt dann - erst ein Pmove-Schritt
//     von 200 ms in NPC_Begin, dann wieder einer beim ersten NPC_Think.
//   * SET_ORIGIN (G_SetOrigin, Q3_Interface.cpp:8792) setzt genau, die
//     Geschwindigkeit bleibt; danach geht Pmove weiter. Eingefuegte
//     Spruenge (kill-Halt, Vorschauen) aendern Z nicht.
//   * Kein Pmove waehrend BS_NOCLIP und solange ein CEILING-Jedi
//     (JSF_AMBUSH) haengt - dann gilt die 3D-Linie wie bisher; keins
//     waehrend einer ROFF-Bahn der Figur (NPC_ApplyRoff, NPC.cpp:2158-2166).
//   * Flieger (MT_FLYSWIM) und Fahrzeuge fallen nicht.
void schwerkraftEinrechnen(Scene& s, const SchwerkraftHilfe& h);

// rc601 (bewegung, R8): target_gravity_change (g_target.cpp:937-965 MD). Mit
// GLOBAL (spawnflags 1) setzt der use g_gravity = "gravity" - ab dem naechsten
// ClientThink fuer jede Figur ohne eigene Schwerkraft (Scene::schwerkraftAb);
// sonst bekommt der Ausloeser ps.gravity = floor(gravity) und
// SVF_CUSTOM_GRAVITY (wie SET_GRAVITY). Die Benutzungen kommen aus dem Ablauf
// (Ablauf::benutzt), samt Relais aufgeloest.
struct SchwerkraftBenutzung {
    double ms = 0.0;
    std::string name;        // targetname
    std::string ausloeser;   // der activator (affect-Name), leer: unbekannt
};
void schwerkraftWechsel(Scene& s, const MapData& map, const std::vector<SchwerkraftBenutzung>& benutzt);

struct BspGeometry;
struct BspMesh;
// Feste Inhalte fuer eine Figur: MASK_NPCSOLID (bg_public.h:1000) ohne
// CONTENTS_BODY, das nur Entities tragen - CONTENTS_SOLID, _MONSTERCLIP,
// _TERRAIN (surfaceflags.h:32-45). Wasser, Nebel, Lava und nonsolid tragen
// keins davon (q3map2: surfaceparm loescht CONTENTS_SOLID).
inline constexpr std::uint32_t kFesteInhalte = 0x1U | 0x20U | 0x1000U;
// Je Shader-Nummer: traegt er eine Figur?
[[nodiscard]] std::vector<bool> festeShader(const BspGeometry& geo);

// Ein Strahl gegen die Welt der Karte (traceRay), der durch Flaechen ohne
// feste Inhalte geht. true mit dem Treffer.
[[nodiscard]] bool bodenTreffer(const BspGeometry& geo, const float von[3], const float bis[3], float treffer[3]);
// Derselbe Strahl gegen ein Netz (ein Brush-Modell in seinem eigenen Raum).
// `fest` sagt je Shader-Nummer, ob er fest ist; leer: alles fest.
[[nodiscard]] bool netzTreffer(const BspMesh& netz, const std::vector<bool>& fest, const float von[3],
                               const float bis[3], float treffer[3]);

// Ein Raster fuer SENKRECHTE Strahlen gegen ein Netz: die Dreiecke je Zelle
// in X/Y. Die Welt der Karte geht so gegen die UNTERTEILTEN Patches (die
// Flaeche, die man sieht) statt gegen ihr Kontrollgitter wie traceRay
// (bspgeo.cpp: "eine NAEHERUNG ... nicht um Spielmechanik"), und schnell
// genug fuer fuenf Strahlen je Figur und Takt.
struct BodenRaster {
    float x0 = 0.0F;
    float y0 = 0.0F;
    float zelle = 64.0F;
    int nx = 0;
    int ny = 0;
    std::vector<std::array<float, 9>> dreiecke;   // je drei Ecken
    std::vector<std::uint32_t> anfang;            // je Zelle, CSR (nx*ny+1)
    std::vector<std::uint32_t> liste;             // Dreiecksnummern
    [[nodiscard]] bool leer() const noexcept { return dreiecke.empty(); }
};
[[nodiscard]] BodenRaster baueBodenRaster(const BspMesh& netz, const std::vector<bool>& fest, float zelle = 64.0F);

// rc604 fix604: netzTreffer fuer SENKRECHTE Strahlen ueber ein Raster - Bit
// fuer Bit dasselbe Ergebnis, nur ohne jedes Dreieck zu fragen. Je Zelle in
// X/Y die Dreiecke, deren Kasten (X/Y, um 1 + 0,001 * Kantenlaenge weiter)
// sie beruehrt; Dreiecke, die strahlDreieck fuer einen senkrechten Strahl
// immer verwirft (det genau 0: senkrecht an einer Achse oder mit einer
// senkrechten Kante), fehlen; fast senkrechte (Flaeche in X/Y unter 0,01 *
// Kante^2) stehen in den Zellen eines schmalen Streifens um ihre Gerade, wenn
// `reichweite` sagt, wie weit ein Strahl vom Nullpunkt des Netzes kommt
// (sonst und ausserhalb fragt es sie immer). Herleitung bei baueNetzRaster.
struct NetzRaster {
    float x0 = 0.0F;
    float y0 = 0.0F;
    float zelle = 32.0F;
    int nx = 0;
    int ny = 0;
    std::vector<std::uint32_t> anfang;   // je Zelle, CSR (nx*ny+1)
    std::vector<std::uint32_t> liste;    // erster Index des Dreiecks in netz.indexes
    std::vector<std::uint32_t> immer;    // ebenso, fast senkrecht (ausserhalb des Rasters alle)
    bool streifen = false;               // die aus `immer` stehen auch in den Zellen
    bool gebaut = false;
};
[[nodiscard]] NetzRaster baueNetzRaster(const BspMesh& netz, const std::vector<bool>& fest, float zelle = 32.0F,
                                        float reichweite = 0.0F);
// Wie netzTreffer (dasselbe `fest` wie beim Bauen); nicht senkrechte Strahlen
// gehen an netzTreffer.
[[nodiscard]] bool netzTrefferRaster(const BspMesh& netz, const NetzRaster& r, const std::vector<bool>& fest,
                                     const float von[3], const float bis[3], float treffer[3]);
// Der hoechste Treffer bei (x, y) zwischen zOben und zUnten.
[[nodiscard]] bool rasterTreffer(const BodenRaster& r, float x, float y, float zOben, float zUnten, float& z);

// =====================================================================
// Paket bewegung (rc601): Laufziele ohne Weg im Wegnetz (Teil 4)
// =====================================================================
//
// Gemeldet: "NPCs don't walk to waypoints correctly."
//
// Im Spiel laeuft ein NPC nur dann gerade auf sein Ziel zu, wenn
// STEER::SafeToGoTo es erlaubt (g_navigator.cpp:4459-4515): unter 110
// Einheiten (|dz| < 50), unter 500 auf benachbarten Knoten des Wegnetzes,
// oder unter 400 nach einer freien MoveTrace. Sonst sucht NAV::GoTo einen
// Weg ueber das Netz (A*, g_navigator.cpp:939-1076); findet es keinen, ruft
// NPC_MoveToGoal STEER::Stop (NPC_move.cpp:762-822) - in JEDEM Denkbild. Die
// Figur bleibt stehen, und TID_MOVE_NAV wird nie fertig: ein dowait auf die
// Laufaufgabe haengt.
//
// behaved laeuft immer gerade (die Wege ueber das Netz fehlen noch). Damit
// das nicht still falsch aussieht, meldet prepareScene jeden Lauf, der 400
// Einheiten oder weiter von seinem Ziel beginnt und dorthin keinen Weg im
// Netz hat.
inline constexpr float kNavDirektMax = 400.0F;   // STEER::SafeToGoTo, MoveTrace-Fall
struct WegNetz;
struct NavOhneWeg {
    std::size_t figur = 0;      // Index in Scene::actors
    double ms = 0.0;            // Beginn des Laufs
    float abstand = 0.0F;       // vom Ort beim Beginn zum Ziel
    int zielKnoten = -1;        // der Knoten des Ziels im Netz, -1: keiner
    std::array<float, 3> von{};
    std::array<float, 3> ziel{};
};
// Gibt es im Netz einen Weg vom Knoten nahe `von` zum Knoten des Ziels? Ein
// waypoint_navgoal ist selbst ein Knoten (PT_GOALNODE, g_nav.cpp:51-110);
// sonst gilt der naechste. zielKnoten (optional) bekommt ihn.
[[nodiscard]] bool wegImNetz(const WegNetz& netz, const std::array<float, 3>& von, const std::array<float, 3>& ziel,
                             int* zielKnoten = nullptr);
// Jeder Lauf (WalkTo) einer NPC-Figur, der kNavDirektMax oder weiter vom
// Ziel beginnt und dorthin keinen Weg im Netz hat - einmal je Lauf, nicht
// je Stueck (ein neues Tempo teilt den Weg).
[[nodiscard]] std::vector<NavOhneWeg> navZieleOhneWeg(const Scene& s, const WegNetz& netz);

}  // namespace bhed
#endif
