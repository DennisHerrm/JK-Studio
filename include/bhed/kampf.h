// kampf.h - Paket kampf (19.11.2026): Kaempfe in Zwischensequenzen wie im Spiel.
//
// Gemeldet: "die Cutscenes stimmen nicht, wenn es fight scenes gibt, zum Beispiel
// bei der Mission anakin vs obi wan. Laufen die nur entlang statt zu kaempfen."
//
// So bringt das Spiel zwei Figuren in einer Zwischensequenz zum Kaempfen - es ist
// fast nie die Jedi-KI (NOTIZEN_kampf_1911.md, Abschnitt 1 und 2):
//
//   NPC_spawner mit spawnflags 32 -> BS_CINEMATIC (NPC_spawn.cpp:321 MD, :247 OJ)
//   set SET_FIRE_WEAPON true      -> SCF_FIRE_WEAPON (Q3_Interface.cpp:4824 MD, :4541 OJ)
//   NPC_BSCinematic               -> WeaponThink (NPC_behavior.cpp:281 MD, :234 OJ)
//   WeaponThink / ShootThink      -> BUTTON_ATTACK, shotTime = level.time +
//                                    burstSpacing + Q_irand(-150, 150)
//                                    (NPC_combat.cpp:1861/:1746 MD, :1188/:1105 OJ)
//   PM_WeaponLightsaber           -> waehlt den Zug: zu 2/3 gewuerfelt
//                                    (PM_NPCSaberAttackFromQuad), sonst aus der
//                                    Laufrichtung (PM_SaberAttackForMovement)
//                                    (bg_pmove.cpp:29356 MD, :11916 OJ)
//
// Dieser Baustein rechnet das je Denkbild (50 ms) fuer EINE Figur. Er ist rein
// (keine App, kein Ton, kein Fenster): was er von der Figur wissen muss, kommt
// als Werte und als Eingabe je Denkbild; der Zufall ist eine Saat. Gleiche
// Eingabe gibt gleiches Ergebnis - so bleibt das Vor- und Zurueckspringen auf
// der Zeitleiste stabil.
//
// Die Zugwahl selbst ist NICHT abgeschrieben: tools/kampf_scheibe.py schneidet
// die Funktionen, Aufzaehlungen und Tabellen woertlich aus der Spielquelle
// (src/kampf/kampf_md_scheibe.inc, kampf_oj_scheibe.inc), und eine kleine
// Umgebung beantwortet, was sie von der Welt wissen wollen
// (kampf_md_umgebung.inc ...). Eine neue Fassung von Movie Duels zieht man
// nach, indem man die Scheibe neu schneidet.
//
// Regelwerk: Movie Duels (Vorgabe) und OpenJK ueber den zentralen Schalter.
#ifndef BHED_KAMPF_H
#define BHED_KAMPF_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "bhed/saberkontakt.h"   // KAMPF c2: SaberKoerperTreffer (die Spuren der Klinge mit den Koerpern)

namespace bhed {

// --- Was das Regelwerk fuer den Kampf im Kinomodus festlegt -----------------
//
// Als Werte gefuehrt, damit eine spaetere Fassung von Movie Duels an EINER
// Stelle nachgezogen wird. Stufe 1 braucht nur `movieDuels`; die anderen
// gelten ab Stufe 2 (Folgen des Klingenkontakts) und stehen schon hier, weil
// sie zum Befund gehoeren.
struct KampfRegeln {
    bool movieDuels = true;
    // Movie Duels: g_cinematicblocking, Vorgabe "1" (g_main.cpp:833). Im
    // Kameramodus und fuer NPCs in BS_CINEMATIC gilt dann
    // G_NPCCinematicNoBlock (g_active.cpp:12135): kein Blocken, keine Parade
    // (WP_SaberParry, wp_saber.cpp:6942), kein Ausweichen. OpenJK kennt das
    // nicht - dort pariert ein NPC auch in der Zwischensequenz.
    bool kinoOhneParade = true;
    // Movie Duels: keine Saber-Sperre im Kameramodus (WP_SabersCheckLock,
    // wp_saber.cpp:6807). OpenJK: Sperren moeglich (wp_saber.cpp:3571).
    bool kinoOhneSperre = true;
    // Movie Duels: im Kameramodus und in BS_CINEMATIC ist das eigene
    // Blocksystem aus (G_SetSJEModeScope, g_active.cpp:12154;
    // G_InScriptedEvent :12101) - es gilt der klassische
    // WP_SaberDamageTrace (wp_saber.cpp:12933).
    bool kinoKlassisch = true;
    // KAMPF a - die Machtkraefte aus dem Skript laufen in beiden Regelwerken durch die geschnittene Quelle; was sich dabei
    // unterscheidet, steht dort und ist kein Schalter (NOTIZEN_kampf_1911.md, 10.4):
    //   * Klang beim Start: OpenJK lightning.wav (wp_saber.cpp:10968), Movie Duels lightning3.mp3 bzw. lightning2.wav bei
    //     Stufe 1 (wp_saber.cpp:38204-38209); Schleife lightning2.wav (:10975) bzw. lightningloop.mp3 (:47714).
    //   * Kosten: OpenJK-NPCs zahlen keine Punkte (WP_ForcePowerDrain, wp_saber.cpp:12639), Movie Duels 25 je Sekunde, mit
    //     beiden Haenden 50 (WP_LightningDrain :40916, g_lightningDrainRate "25") - der Blitz endet, wenn sie nicht reichen.
    //   * Am Ziel: PW_SHOCKED 500 ms (wp_saber.cpp:11149) bzw. 1500 ms (:39011); Movie Duels laesst im Kameramodus eine
    //     Figur mit Schwert den Blitz abwehren (Parade-Animation und saber/fizz, :38721 ff.) und nimmt Ziele mit EF_NODRAW
    //     aus (WP_IsScriptInvisible :5405).
    //   * cgame: OpenJK spielt den Blitz in jedem Bild (cg_players.cpp:7826), Movie Duels hoechstens alle 50 ms je Figur
    //     (CG_ContinuousFxReady :5279, cg_lightningFxInterval "50").
};
[[nodiscard]] KampfRegeln kampfRegeln(bool movieDuels) noexcept;

// --- Eine Animation der Figur, wie die Engine sie kennt ----------------------
// animation_t (animation.cfg): numFrames und frameLerp in ms (negativ: rueckwaerts).
struct KampfAnimMass {
    int bilder = 0;         // numFrames; 0: die Figur hat die Animation nicht (PM_HasAnimation)
    int bildMs = 50;        // frameLerp
    // KAMPF a: loopFrames der animation.cfg (-1: keine Schleife; PM_SetAnimFinal waehlt danach BONE_ANIM_OVERRIDE_LOOP
    // oder _FREEZE, bg_panimate.cpp:4721). Gelesen nur fuer Figuren mit Kraeften und fuer ihre Ziele.
    int schleife = -1;
};

// --- Ein Schwert, so weit die Zugwahl es liest (saberInfo_t, .sab) -----------
struct KampfSchwert {
    std::string typ;             // saberType, gross ("SABER_SINGLE"); leer = SABER_SINGLE
    int klingen = 1;             // numBlades
    int stilEineKlinge = 0;      // singleBladeStyle (SS_...; 0 = SS_NONE)
    int stilGelernt = 0;         // stylesLearned (Bits 1 << SS_...)
    int stilVerboten = 0;        // stylesForbidden
    int maxKette = 0;            // maxChain (-1 unendlich, 0 Vorgabe)
    bool zweihaendig = false;    // SFL_TWO_HANDED
    bool keinZugAngriff = false; // SFL_NO_PULL_ATTACK
    bool keineSpiegel = false;   // SFL_NO_MIRROR_ATTACKS
    bool an = true;              // Active() beim Beginn
    float tempoSkala = 1.0F;     // animSpeedScale
    std::string ausfallZug;      // lungeAtkMove der .sab ("LS_A_LUNGE"); leer: nicht gesetzt (LS_INVALID)
    std::array<std::string, 3> schwungKlang{};   // swingSound1..3 (leer: Vorgabe)
    // KAMPF c2: hitSound, hitPersonEffect, hitOtherEffect, damageScale, knockbackScale, noIdleEffect, noDismemberment, noClashFlare (.sab)
    SaberKontaktWerte kontakt;
};

// --- Die Figur, gleichbleibend ueber den Kampf -------------------------------
struct KampfFigurWerte {
    int nummer = 1;              // s.number (> 0: kein Spieler)
    std::string klasse;          // NPC_class, gross ("CLASS_LUKE")
    std::string rang;            // .npc rank, klein ("commander"); leer = crewman
    int stil = 2;                // ps.saberAnimLevel beim Beginn (SS_FAST 1, MEDIUM 2, STRONG 3 ...)
    int saberAngriff = 0;        // forcePowerLevel[FP_SABER_OFFENSE]
    int saberAbwehr = 0;         // forcePowerLevel[FP_SABER_DEFENSE]
    int machtPunkte = 100;       // ps.forcePower
    // KAMPF a5: health und stats[STAT_MAX_HEALTH] (NPC_ParseParms "health" setzt beide; ForceHeal heilt nur darunter, ForceRage
    // braucht mindestens 10) - die Vorschau zieht keinen Schaden ab (Teil c), beide bleiben gleich.
    int gesundheit = 100;
    int maxGesundheit = 100;
    std::string animStil;        // Movie Duels: animationstyle der .npc ("CS_ANAKIN"), leer = CS_DEFAULT
    bool animStilAn = false;     // g_ActivateAnimationStyle (Vorgabe 0, g_main.cpp:1077 MD)
    bool zweiSchwerter = false;  // ps.dualSabers
    std::array<KampfSchwert, 2> schwert{};
    // KAMPF a: ps.weapon ("WP_SABER", "WP_NONE" ...; leer = WP_SABER) und die Machtkraefte der .npc (NPC_ParseParms,
    // NPC_stats.cpp:3565 ff. OJ: "FP_LIGHTNING" -> Stufe; Stufe > 0 setzt das Bit in forcePowersKnown).
    std::string waffe;
    std::map<std::string, int> kraefte;
    bool macht = false;          // das Skript loest Kraefte aus (KampfTaktEingabe::macht) - nur dann laeuft WP_ForcePowersUpdate
    bool kaempft = true;         // SET_FIRE_WEAPON mit dem Schwert (Stufe 1); false: nur Kraefte
    // KAMPF b1: SET_FIRE_WEAPON mit einer Schusswaffe - je Denkbild WeaponThink, PM_Weapon (der Zweig der Schusswaffen) und
    // ClientEvents -> FireWeapon (g_active.cpp, g_weapon.cpp:1187 OJ / :1830 MD). waffenDaten: der Block von ps.weapon aus
    // ext_data/weapons.dat (Schluessel klein, Werte wie gelesen) - WP_LoadWeaponParms (g_weaponLoad.cpp) setzt daraus weaponData[].
    bool schiesst = false;
    std::map<std::string, std::string> waffenDaten;
    // client->standheight / crouchheight (NPC_ParseParms: maxs[2] aus .npc "height", Vorgabe DEFAULT_MAXS_2 40 bzw. CROUCH_MAXS_2 16) -
    // ViewHeightFix setzt daraus ps.viewheight (CalcMuzzlePoint ohne gezeichnete Muendung, CalcEntitySpot)
    float standHoehe = 40.0F;
    float hockHoehe = 16.0F;
    // Die Animationen der Figur. Fehlt der Rueckruf, hat sie keine (dann kein Zug).
    std::function<KampfAnimMass(const std::string& anim)> anim;
    std::uint64_t saat = 0;      // Saat der Szene, schon mit der Figur verknuepft
};

// --- Ein Denkbild ------------------------------------------------------------
struct KampfTaktEingabe {
    int zeit = 0;                // level.time dieses Denkbilds in ms
    int msec = 50;               // pml.msec
    int vor = 0;                 // ucmd.forwardmove (-127..127)
    int seit = 0;                // ucmd.rightmove
    int hoch = 0;                // ucmd.upmove
    bool gehTaste = false;       // BUTTON_WALKING
    bool feuer = false;          // SCF_FIRE_WEAPON
    int schussAbstand = -1;      // SET_SHOT_SPACING in ms; -1: Vorgabe der Waffe (Saber 0)
    bool kamera = true;          // in_camera
    bool amBoden = true;         // groundEntityNum != ENTITYNUM_NONE
    int tempo = 0;               // ps.speed
    bool geduckt = false;        // PMF_DUCKED
    bool klingeAn = true;        // ps.SaberActive()
    // Die Beine, wie PM_Footsteps bzw. das Skript sie gesetzt hat, und ihr Timer
    // (legsAnimTimer in ms; 0: frei). Gilt nur, solange kein Zug die Beine haelt.
    std::string beine;
    int beineTimer = 0;
    // Eine Oberkoerperanimation, die das Skript IN diesem Denkbild neu gesetzt
    // hat (NPC_SetAnim), mit ihrem Timer; leer: keine.
    std::string torsoSkript;
    int torsoSkriptTimer = 0;
    int schwierigkeit = 2;       // g_spskill
    // --- KAMPF a: Machtkraefte aus dem Skript ---
    // Die Befehle des Skripts seit dem letzten Denkbild, in ihrer Reihenfolge (das Skript laeuft am Ende von NPC_Think;
    // was es setzt, sieht der naechste ClientThink -> WP_ForcePowersUpdate, g_active.cpp:5238 OJ).
    std::vector<struct KampfMachtBefehl> macht;
    // Was der Server von der Figur weiss: currentOrigin, viewangles und renderInfo (cgame schreibt die Haende und das
    // Auge aus dem zuletzt gezeichneten Skelett). lageDa false: unbekannt (Nullen).
    bool lageDa = false;
    float ort[3]{};
    float winkel[3]{};
    float handL[3]{};
    float handR[3]{};
    float auge[3]{};
    // client->playerTeam der Figur in diesem Denkbild ("TEAM_ENEMY"; .npc "playerTeam", SET_PLAYER_TEAM) - der Blitz trifft
    // nur, wer zu einem anderen Team gehoert (ForceLightningDamage, wp_saber.cpp:10992 OJ). Leer: TEAM_FREE.
    std::string team;
    // Die anderen Figuren in diesem Denkbild (Ziele einer Kraft) samt den Spuren, die die Vorschau fuer sie
    // beantwortet; leer: keine (ForceShootLightning findet niemanden).
    std::vector<struct KampfZiel> ziele;
    // Die Spur der Linie des Blitzes (Stufe 1 und 2: gi.trace von handLPoint 2048 nach vorn, wp_saber.cpp:11268 OJ).
    int linieEntity = -1;        // entityNum des ersten Treffers; -1: frei (ENTITYNUM_NONE)
    float linieEnde[3]{};
    // --- KAMPF a3: der Stoss ---
    // Befehle, die das Skript in DIESEM Denkbild nach ClientThink ausfuehrt und die sofort wirken (ICARUS laeuft am Ende von
    // NPC_Think, NPC.cpp:2529-2531 OJ): SET_FORCE_PUSH_FAKE ruft ForceThrow( ent, qfalse, qtrue ) ohne den Wert zu lesen
    // (Q3_Interface.cpp:9502 OJ; Movie Duels im Kameramodus ForceThrow_JKA, :10210-10228). Kraft "PUSH_FAKE".
    std::vector<struct KampfMachtBefehl> machtSofort;
    float geschw[3]{};           // ps.velocity (mit lageDa; ForceThrow: im Stand SETANIM_BOTH)
    // Die Welt fuer Spuren, die nicht vorab beantwortet sind (ForceThrow: von eyePoint nach vorn und zu den Zielen,
    // G_CheckForLedge): ein Kasten gegen die Welt ohne Figuren - die Figuren (Ziele und Werfer) rechnet die Scheibe selbst
    // gegen ihre Kaesten. Fehlt sie: frei. weltSicht: gi.inPVS (fehlt sie: sichtbar).
    std::function<struct KampfSpur(const float* start, const float* mins, const float* maxs, const float* end, int maske)> weltSpur;
    std::function<bool(const float* a, const float* b)> weltSicht;
    // --- KAMPF b1: Schuesse ---
    // Die Befehle des Skripts seit dem letzten Denkbild, die die Waffe stellen, in ihrer Reihenfolge: "ALT_FIRE" (Q3_SetAltFire:
    // SCF_ALT_FIRE, dann ChangeWeapon - Q3_Interface.cpp:5066 OJ / :5392 MD) und "SHOT_SPACING" (Q3_SetShotSpacing: burstSpacing,
    // NPCAI_BURST_WEAPON aus - :3606 OJ / :3839 MD).
    std::vector<struct KampfWaffenBefehl> waffeBefehle;
    // renderInfo.muzzlePoint/muzzleDir, wie cgame sie im letzten Clientbild aus dem Bolzen 0 des Waffenmodells schrieb
    // (cg_players.cpp:7700-7714 OJ, mPCalcTime = cg.time); muendungDa false: nicht gezeichnet (CalcMuzzlePoint rechnet dann selbst).
    bool muendungDa = false;
    float muendung[3]{};
    float muendungRichtung[3]{};
};
// KAMPF b1: ein Befehl des Skripts an die Waffe (SET_ALT_FIRE "true"/"false", SET_SHOT_SPACING n).
struct KampfWaffenBefehl {
    std::string befehl;          // "ALT_FIRE", "SHOT_SPACING"
    int wert = 0;
};
// KAMPF b1: ein Geschoss, das FireWeapon in diesem Denkbild schuf (CreateMissile, g_weapon.cpp:126 OJ / MD) - so, wie es G_RunMissile
// danach fliegen laesst (Teil b2).
struct KampfSchuss {
    std::string waffe;           // missile->s.weapon ("WP_BLASTER")
    std::string klasse;          // classname ("blaster_proj")
    bool alt = false;            // alt_fire
    int bahn = 2;                // s.pos.trType (trType_t: TR_STATIONARY 0, TR_INTERPOLATE 1, TR_LINEAR 2, ... TR_GRAVITY)
    int bahnZeit = 0;            // s.pos.trTime
    float ort[3]{};              // s.pos.trBase
    float geschw[3]{};           // s.pos.trDelta
    int lebtBis = 0;             // nextthink (G_FreeEntity), level.time-Zeit
    int schaden = 0;             // damage
    int art = 0;                 // methodOfDeath
    int abpraller = 0;           // bounceCount
    int maske = 0;               // clipmask
    // KAMPF b2a: was G_RunMissile und G_MissileImpact sonst noch am Geschoss lesen
    float mins[3]{};             // mins/maxs der Spur (die Blaster setzen keine: G_Spawn gibt einen genullten Platz)
    float maxs[3]{};
    int dflags = 0;              // DAMAGE_HEAVY_WEAP_CLASS: prallt nie ab
    int splashSchaden = 0;       // splashDamage
    int splashWeite = 0;         // splashRadius
    int flags = 0;               // s.eFlags (EF_BOUNCE, EF_BOUNCE_HALF, EF_BOUNCE_SHRAPNEL, EF_MISSILE_STICK, EF_USE_ANGLEDELTA)
    int besitzer = 0;            // owner->s.number (cgame: > 0 ist ein NPC, FX_BlasterProjectileThink)
};
inline constexpr int kKampfSpurKeine = 1023;   // ENTITYNUM_NONE (q_shared.h: MAX_GENTITIES 1024 - 1)
inline constexpr int kKampfSpurWelt = 1022;    // ENTITYNUM_WORLD
// KAMPF a3: das Ergebnis einer Spur gegen die Welt (trace_t ohne Ebene). KAMPF b2a: dazu Ebene, Flaeche und Entity fuer G_RunMissile.
struct KampfSpur {
    float fraction = 1.0F;
    float endpos[3]{};
    bool startsolid = false;
    bool allsolid = false;
    float normale[3]{};          // plane.normal
    std::uint32_t flaechen = 0;  // surfaceFlags (SURF_NOIMPACT, SURF_FORCEFIELD)
    int entity = kKampfSpurKeine;   // entityNum: kKampfSpurKeine, kKampfSpurWelt oder eine Entity
    // KAMPF c1: G2_COLLIDE - die erste Kollision am Netz (G2CollisionMap[0]): Name der Flaeche und mCollisionPosition (leer: keine)
    std::string flaeche;
    float g2Punkt[3]{};
};

// Was PM_SetAnimFinal in diesem Denkbild neu gestartet hat.
struct KampfAnimStart {
    bool torso = true;           // sonst die Beine
    std::string anim;
    float tempo = 1.0F;          // Vielfaches des Tempos der animation.cfg (PM_SaberStartTransAnim)
    int blendMs = 100;
    int timerMs = 0;             // der Anim-Timer danach (HOLD), 0: keiner
    // Beginnt die Animation nicht bei ihrem ersten Bild (PM_SetAnimFinal gleicht Oberkoerper und Beine
    // an, wenn beide dieselbe Animation spielen): so weit in ihrem Ablauf.
    float versatzMs = 0.0F;      // ... in ms bei Tempo 1
    bool schleife = false;       // BONE_ANIM_OVERRIDE_LOOP
    bool macht = false;          // KAMPF a: begann in WP_ForcePowersUpdate (eine Kraft) bzw. in der Machtphase
};
// --- KAMPF a: Machtkraefte ----------------------------------------------------------
// SET_FORCE_<Kraft> "true"/"false" (Q3_SetForcePower, Q3_Interface.cpp:6654 MD / :5986 OJ: Bit in
// ps.forcePowersForced) bzw. SET_FORCE_<Kraft>_LEVEL n (Q3_SetForcePowerLevel: forcePowerLevel und forcePowersKnown).
struct KampfMachtBefehl {
    std::string kraft;           // "FP_LIGHTNING"
    bool stufe = false;          // SET_FORCE_<Kraft>_LEVEL
    int wert = 0;                // an (1) / aus (0), bzw. die Stufe
};
// Eine andere Figur, wie der Server sie sieht - als Ziel einer Kraft (ForceShootLightning: gi.EntitiesInBox).
struct KampfZiel {
    int nummer = 0;              // s.number (0: der Spieler)
    float ort[3]{};              // currentOrigin
    float mins[3]{-15.0F, -15.0F, -24.0F};
    float maxs[3]{15.0F, 15.0F, 40.0F};
    float winkel[3]{};           // viewangles
    int gesundheit = 100;
    std::string klasse;          // NPC_class ("CLASS_LUKE")
    std::string rang;            // rank, klein
    std::string team;            // playerTeam ("TEAM_PLAYER")
    std::string waffe;           // s.weapon ("WP_SABER")
    bool schwertAn = false;      // ps.SaberActive()
    bool keineMacht = false;     // SCF_NO_FORCE (SET_NO_FORCE)
    bool boss = false;           // NPCAI_BOSS_CHARACTER
    bool unsichtbar = false;     // EF_NODRAW (SET_INVISIBLE; Movie Duels: keine Wirkung, WP_IsScriptInvisible wp_saber.cpp:5405)
    bool amBoden = true;
    std::string beine;           // legsAnim und Timer
    int beineTimer = 0;
    std::string torso;           // torsoAnim und Timer
    int torsoTimer = 0;
    std::map<std::string, int> kraefte;   // forcePowerLevel ("FP_SABER_DEFENSE", "FP_ABSORB", "FP_LEVITATION" ...)
    std::function<KampfAnimMass(const std::string& anim)> anim;   // fuer NPC_SetAnim am Ziel
    // Was die Vorschau fuer dieses Ziel beantwortet (sie hat die Welt):
    bool sichtHand = true;       // gi.inPVS(Mitte des Ziels, handLPoint der Figur)
    int spurHand = -1;           // gi.trace(handLPoint -> Mitte): entityNum des ersten Treffers (-1: frei)
    float geschw[3]{};           // KAMPF a3: ps.velocity (G_Throw addiert, WP_ResistForcePush liest)
    bool keinRueckstoss = false; // KAMPF a3: Movie Duels .npc "noKnockback" (client->charNoKnockback, NPC_stats.cpp:4160-4168 MD)
    // --- KAMPF a4: der Griff ---
    std::string npcTyp;          // NPC_type (ForceGrip: "Yoda" ... stoesst zurueck, wp_saber.cpp:10620 OJ)
    bool kopfDa = false;         // renderInfo.headPoint bekannt (sonst der Ursprung)
    float kopf[3]{};             // renderInfo.headPoint: Auge (*head_eyes) + 8 nach unten im Bolzen (cg_players.cpp:7509 OJ)
    bool hals = true;            // cervicalBolt != -1 (das Skelett hat "cervical"; Movie Duels: force/grip_neck)
    bool gegriffen = false;      // ps.eFlags & EF_FORCE_GRIPPED (aus dem Denkbild davor)
    int pmZeit = 0;              // ps.pm_time (PMF_TIME_KNOCKBACK)
    bool flKeinRueckstoss = false; // FL_NO_KNOCKBACK (SET_NO_KNOCKBACK): der Griff der Stufe 3 traegt dann nicht
    int ausweichen = 0;          // NPCInfo->stats.evasion (.npc "evasion")
    float gierTempo = 90.0F;     // NPCInfo->stats.yawSpeed (.npc "yawSpeed", SET_YAWSPEED)
};
// Ein Klang, den eine Kraft ausloest (G_SoundOnEnt, G_Sound).
struct KampfMachtKlang {
    int figur = 0;               // s.number der Figur, auf der er spielt
    int kanal = 0;               // soundChannel_t (CHAN_AUTO 0, CHAN_BODY 5 ...); 0 bei G_Sound (EV_GENERAL_SOUND)
    std::string datei;
};
// Ein Effekt, den eine Kraft auf dem Server ausloest (G_PlayEffect: EV_PLAY_EFFECT) - am Ort mit Richtung oder an einem
// Bolzen einer Figur (Movie Duels: "saber/fizz", "force/HBlockLightning" beim Abwehren des Blitzes, wp_saber.cpp:38278 ff.).
struct KampfMachtEffekt {
    std::string datei;           // "saber/fizz.efx"
    int figur = -1;              // s.number der Figur mit dem Bolzen, -1: am Ort
    std::string bolzen;          // "*l_hand", "*r_hand" ... (leer: am Ort)
    float ort[3]{};
    float richtung[3]{0.0F, 0.0F, 1.0F};
    int dauer = 0;               // iLoopTime
    // KAMPF a5: G_StopEffect (EV_STOP_EFFECT) - die Schleifen dieses Effekts an diesem Bolzen enden (WP_ForcePowerStop: force/rage2,
    // WP_StopForceHealEffects: force/heal2)
    bool stopp = false;
    bool client = false;         // KAMPF a5: CG_PlayEffectBolted - cgame direkt aus dem Spielcode (Movie Duels: misc/breath bei ForceRage)
};
// Schaden aus einer Kraft (G_Damage) - nur gemeldet; Treffer am Koerper sind Teil c (2.6).
struct KampfMachtSchaden {
    int figur = 0;
    int schaden = 0;
    int art = 0;                 // meansOfDeath (MOD_FORCE_LIGHTNING ...)
};
// Was eine Kraft an einem Ziel in diesem Denkbild tat.
struct KampfZielFolge {
    int nummer = 0;
    int schockBis = 0;           // ps.powerups[PW_SHOCKED] (level.time-Zeit, cg_players.cpp:4756: die Huelle)
    std::vector<KampfAnimStart> starts;   // NPC_SetAnim am Ziel (BOTH_RESISTPUSH, Paraden ...)
    std::string geblockt;        // ps.saberBlocked danach ("BLOCKED_UPPER_LEFT"), leer: unveraendert
    // KAMPF a3: G_Throw am Ziel (ps.velocity danach minus davor) und ps.pm_time danach (PMF_TIME_KNOCKBACK) - die Vorschau
    // setzt das Ziel auf einen Weg wie beim Rueckstoss aus G_Damage (stossWege), der Skriptweg geht vom neuen Ort weiter.
    bool geworfen = false;
    float wurf[3]{};
    int wurfZeit = 0;
    // KAMPF a3b: forcePushTime des Ziels danach (level.time-Zeit; ForceThrow und WP_ResistForcePush setzen level.time + 600,
    // wp_saber.cpp:8469 OJ) - solange zeichnet cgame die Schlieren am Koerper (CG_ForcePushBodyBlur, cg_players.cpp:7796 OJ).
    int schliereBis = 0;
    // KAMPF a4: der Griff (Fall FP_GRIP aus WP_ForcePowerRun, WP_ForcePowerStop) - griff: das Ziel war vor oder ist nach dem
    // Denkbild gegriffen; dann gilt der Zustand danach (ps.velocity wird GESETZT, nicht addiert; ohne Schwerkraft, solange
    // EF_FORCE_GRIPPED; pm_time; Ober- und Unterkoerper mit Timer; Drehung zum Werfer ueber NPC_UpdateAngles).
    bool griff = false;
    bool gegriffen = false;
    float geschw[3]{};
    int pmZeit = 0;
    std::string torso;
    int torsoTimer = 0;
    std::string beine;
    int beineTimer = 0;
    bool gierGesetzt = false;
    float gier = 0.0F;
    // SaberDeactivate / WP_DeactivateSaber am Ziel (ForceGrip und der Griff; das Schwert geht aus)
    bool schwertAus = false;
};

struct KampfTaktAusgabe {
    std::vector<KampfAnimStart> starts;
    std::string zug;             // saberMoveData[ps.saberMove].name nach dem Denkbild ("Ready", "TL2BR Att" ...)
    std::string torso;           // ps.torsoAnim nach dem Denkbild
    bool zugLaeuft = false;      // der Oberkoerper spielt einen Zug (nicht LS_READY/LS_NONE)
    bool angriff = false;        // PM_SaberInAttack / Start / Uebergang / Sonderangriff
    bool schlag = false;         // PM_SaberInAttack allein: der Schlag selbst (LS_A_...)
    bool feuert = false;         // ps.weaponstate == WEAPON_FIRING
    bool taste = false;          // BUTTON_ATTACK in diesem Denkbild (WeaponThink)
    // WP_SaberSwingSound (wp_saber.cpp:2008 MD, :690 OJ): der Klang dieses Schwungs auf
    // CHAN_WEAPON, leer: keiner. "sound/weapons/saber/saberhup<1-9>.wav", die swingSound
    // der .sab oder "sound/weapons/sword/swing<1-4>.wav" (SABER_SITH_SWORD).
    std::string klang;
    int wuerfe = 0;              // Zahl der Zufallswuerfe in diesem Denkbild
    // --- KAMPF a: Machtkraefte ---
    std::vector<KampfMachtKlang> machtKlaenge;
    std::vector<KampfMachtSchaden> schaden;
    std::vector<KampfMachtEffekt> machtEffekte;
    std::vector<KampfZielFolge> ziele;
    std::string schleife;        // s.loopSound nach dem Denkbild (leer: keiner)
    // Wie cgame den Blitz zeichnet (cg_players.cpp:7826 OJ, :18329 MD): 0 keiner (FP_LIGHTNING nicht aktiv), 1 Linie
    // (Stufe <= 2, force/lightning an handLPoint), 2 Bogen (Stufe 3, force/lightningwide an handLPoint), 3 Bogen mit
    // beiden Haenden (dazu handRPoint: torsoAnim ist eine der 2HANDEDLIGHTNING-Animationen).
    int blitz = 0;
    // Die Machtphase: eine Kraft laeuft (forcePowersActive), das Skript haelt eine (forcePowersForced) oder eine
    // Machtanimation laeuft noch (PM_ForceAnim mit Timer). Solange gehoert der Oberkoerper dem Plan.
    bool machtPhase = false;
    // KAMPF a3: ForceThrow kam in diesem Denkbild bis zum Bild des Stosses (ps.powerups[PW_FORCE_PUSH] neu gesetzt: bis
    // wann, level.time-Zeit; 0 kein Stoss). Erst danach sucht er Ziele - fuer dieses Denkbild gibt die Vorschau sie.
    int stossBis = 0;
    // KAMPF a4: der Griff - 0 nichts, 1 das Skript haelt BUTTON_FORCEGRIP (WP_CheckForcedPowers: ForceGrip in jedem Denkbild),
    // 2 FP_GRIP ist aktiv (forcePowersActive) und haelt griffZiel (ps.forceGripEntityNum).
    int griff = 0;
    int griffZiel = -1;
    // KAMPF a5: FP_RAGE ist aktiv (forcePowersActive) - cgame zeichnet die Figur noch einmal rot mit gfx/misc/electric bzw.
    // fullbodyelectric2 (cg_players.cpp:4916-4936 OJ, :6941-6958 MD); FP_HEAL ist aktiv.
    bool wut = false;
    bool heilen = false;
    // KAMPF b1: PM_Weapon gab in diesem Denkbild EV_FIRE_WEAPON (1) bzw. EV_ALT_FIRE (2) - cgame setzt damit muzzleFlashTime und altFire
    // (CG_FireWeapon, cg_weapons.cpp:2743 OJ) und spielt im naechsten Bild mMuzzleEffect bzw. mAltMuzzleEffect an der Muendung;
    // ClientEvents rief FireWeapon, die Geschosse stehen in `schuesse`.
    int feuerEreignis = 0;
    std::vector<KampfSchuss> schuesse;
    // KAMPF b1: die Schussphase - die Animation des letzten Schusses (PM_Weapon: BOTH_ATTACK3 ... mit SETANIM_FLAG_HOLD) laeuft noch
    // mit Timer. Solange gehoert der Oberkoerper dem Plan; danach wieder der Vorschau.
    bool schussPhase = false;
    // Stellen der Scheibe, die fuer einen Kino-NPC nicht erreichbar sein duerfen,
    // wurden doch erreicht (Name der Funktion) - dann stimmt eine Annahme der
    // Umgebung nicht. Leer im Normalfall; die Tests pruefen das.
    std::vector<std::string> unerwartet;
};

// Eine Figur im Kampf: der Zustand der Engine (ps, NPCInfo), kopierbar fuer
// Zwischenstaende.
// --- Stufe 2: der Klingenkontakt ------------------------------------------------
// Die Lage einer Figur, wie der Server sie beim Kontakt sieht: Ort, Blick und je Klinge die Lage, die der Client
// zuletzt schrieb, und die des vorigen Serverbilds (bhed/saberkontakt.h: SaberFigur, SaberKlinge).
struct KampfKlinge {
    bool aktiv = false;        // blade[].active
    float laenge = 0.0F;       // blade[].length
    float laengeAlt = 0.0F;    // blade[].lengthOld
    float radius = 3.0F;
    float mp[3]{};             // muzzlePoint
    float md[3]{};             // muzzleDir
    float mpAlt[3]{};          // muzzlePointOld
    float mdAlt[3]{};          // muzzleDirOld
};
struct KampfLage {
    float ort[3]{};            // currentOrigin
    float winkel[3]{};         // viewangles
    int gesundheit = 100;      // health
    KampfKlinge klinge[2][8];  // ps.saber[n].blade[b]
};
// Was die Spuren der Vorschau fuer eine Klinge ergaben (WP_SaberDamageTrace ohne die Entscheidung).
struct KampfKontaktEingabe {
    int zeit = 0;               // level.time des Serverbilds
    int schwert = 0;            // saberNum
    int klinge = 0;             // bladeNum
    float hitFraction = 1.0F;   // saberHitFraction: unter 1 traf die Klinge ein Schwert
    float gekreuzt = -1.0F;     // sabersCrossed
    float ort[3]{};             // saberHitLocation
    float normale[3]{};         // saberHitNormal
    bool keineEffekte = false;  // g_saberNoEffects
    bool keinBlitz = false;     // g_noClashFlare
    bool kamera = true;         // in_camera
    int schwierigkeit = 1;      // g_spskill
};
struct KampfKontaktAusgabe {
    enum class Klang { Keiner, Block, Prall };
    Klang klang = Klang::Keiner;               // WP_SaberBlockSound bzw. WP_SaberBounceSound
    bool effekt = false;                       // WP_SaberBlockEffect
    bool schwertWeg = false;                   // WP_SaberLose (offen: nur gemeldet)
    bool feindGesetzt = false;                 // G_SetEnemy nach einer Parade (offen: nur gemeldet)
    std::vector<KampfAnimStart> startsFigur;   // was sofort begann (Niederwurf ueber NPC_SetAnim)
    std::vector<KampfAnimStart> startsGegner;
    std::vector<std::string> unerwartet;
    int wuerfe = 0;
};

// --- KAMPF c2 (23.11.2026): Schwerttreffer am Koerper -------------------------------------
// Die Spuren der Klinge (mit den Koerpern der Vorschau) rechnet saberkontakt.cpp; was daraus folgt, rechnet die Scheibe woertlich:
// das Stueck "schaden" von WP_SaberDamageTrace (baseDamage, baseDFlags), der Zweig "takedamage" von WP_SaberDamageForTrace,
// WP_SaberDamageEffects (G_GetHitLocFromSurfName, G_Dismemberable), WP_SaberDamageAdd, WP_SaberApplyDamage (Movie Duels: die
// klassische WP_SaberApplyDamageJKA) und WP_SaberHitSound. G_Damage selbst rechnet die Vorschau im Fixpunkt (hurtTodeBerechnen).
// Eine Figur, die eine Spur traf, wie der Server sie sieht:
struct KampfOpfer {
    int figur = -1;              // Index in der Szene (SaberKoerperTreffer::opfer, SaberKoerperKollision::figur)
    int nummer = 0;              // s.number
    std::string klasse;          // NPC_class ("CLASS_JEDI")
    std::string team;            // playerTeam ("TEAM_PLAYER")
    std::string waffe;           // s.weapon / ps.weapon ("WP_SABER")
    std::string npcTyp;          // NPC_type
    int gesundheit = 100;        // health (WP_SaberApplyDamage: vicWasAlive)
    bool boss = false;           // NPCAI_BOSS_CHARACTER
    bool netz = true;            // ghoul2.size(): ein Modell
    bool zweiSchwerter = false;  // ps.dualSabers (WP_BreakSaber)
    bool schwertBrechbar = false;   // ps.saber[0].brokenSaber1 gesetzt (WP_BreakSaber, Movie Duels WP_SaberBreakable; das Zerbrechen gemeldet)
    int saberZug = -1;           // ps.saberMove (ein Kaempfer: aus seinem Plan; -1: LS_READY wie nach dem Spawn)
    bool schadenFest = false;    // Movie Duels FL_SABERDAMAGE_RESIST (Beskar, Teil b3 - gemeldet)
    float ort[3]{};              // currentOrigin
    float winkel[3]{};           // currentAngles
    float rumpfOrt[3]{};         // renderInfo.torsoPoint
    float rumpfWinkel[3]{};      // renderInfo.torsoAngles
    // .npc dismemberProbHead, dismemberProbArms, dismemberProbHands, dismemberProbWaist, dismemberProbLegs (G_Dismemberable)
    float zerlegen[5]{};
    // Ein Bolzen des Modells zur Zeit des Serverbilds in der Welt: Ursprung und NEGATIVE_Y (G2API_GetBoltMatrix +
    // G2API_GiveMeVectorFromMatrix). false: das Modell hat ihn nicht (G2API_AddBolt gibt -1).
    std::function<bool(const std::string& name, float ort[3], float negY[3])> bolzen;
};
// Was der Treffer einer Klinge nach aussen gibt.
struct KampfSchwertSchaden {     // G_Damage( victim, ent, ent, dmgDir, dmgSpot, damage, dflags, MOD_SABER, hitDismemberLoc )
    int opfer = -1;              // Index in der Szene
    float richtung[3]{};
    float punkt[3]{};
    int schaden = 0;
    int dflags = 0;
    int trefferOrt = 0;          // hitDismemberLoc (HL_NONE 0, wenn nichts abzutrennen waere)
    bool zerlegen = false;       // hitDismember (DAMAGE_DISMEMBER - das Abtrennen bildet die Vorschau nicht nach)
};
struct KampfSchwertEffekt {      // G_PlayEffect( id, Ort, Richtung )
    std::string datei;
    float ort[3]{};
    float richtung[3]{};
};
struct KampfKlingeEingabe {
    int zeit = 0;                // level.time des Serverbilds
    int schwert = 0;
    int klinge = 0;
    bool kamera = true;          // in_camera
    int schwierigkeit = 1;       // g_spskill
    float hitFraction = 1.0F;    // saberHitFraction nach den Spuren (und der Entscheidung)
    bool gebrochen = false;      // brokenParry aus der Entscheidung dieses Bilds (KampfFigur::kontakt)
    bool keineEffekte = false;   // g_saberNoEffects
    bool keinBlitz = false;      // g_noClashFlare
    std::vector<SaberKoerperTreffer> spuren;
    std::vector<KampfOpfer> opfer;
};
struct KampfKlingeAusgabe {
    bool spuren = true;          // false: WP_SaberDamageTrace kehrte im Stueck "schaden" vor den Spuren zurueck
    float baseDamage = 0.0F;
    int baseDFlags = 0;
    std::vector<KampfSchwertSchaden> schaden;
    std::vector<KampfSchwertEffekt> effekte;
    std::vector<std::string> klaenge;   // G_Sound am Angreifer (WP_SaberHitSound)
    int marken = 0;              // CG_SaberDoWeaponHitMarks (Wunden zeichnet die Vorschau nicht)
    std::vector<std::string> unerwartet;
    int wuerfe = 0;
};
// Was eine Klinge in einem Serverbild an Koerpern anrichtete (der Speicher der Schwerter in der Vorschau).
struct KampfKlingeTreffer {
    double ms = 0.0;             // das Serverbild
    int figur = -1;              // der Angreifer (Index in der Szene)
    int schwert = 0;
    int klinge = 0;
    KampfKlingeAusgabe aus;
};

class KampfFigur {
public:
    KampfFigur() = default;
    KampfFigur(const KampfFigur&) = delete;
    KampfFigur& operator=(const KampfFigur&) = delete;
    virtual ~KampfFigur() = default;
    [[nodiscard]] virtual std::unique_ptr<KampfFigur> kopie() const = 0;
    virtual void takt(const KampfTaktEingabe& e, KampfTaktAusgabe& a) = 0;
    // Stufe 2: was der Klingenkontakt des Servers (WP_SaberDamageTrace, wp_saber.cpp) in den Zustand der Figur
    // schreibt - ps.saberBlocked ("BLOCKED_ATK_BOUNCE", "BLOCKED_PARRY_BROKEN", "BLOCKED_UPPER_RIGHT" ...) und
    // ps.saberBounceMove (ein Zug wie "LS_K1_T_", "LS_NONE"; leer: bleibt). Das naechste takt() macht daraus den
    // Abpraller, die Parade oder die gebrochene Parade (PM_SaberBlocking). false: einen der Namen gibt es nicht.
    virtual bool kontaktFolge(const std::string& geblockt, const std::string& prallZug) = 0;
    // ps.saberBlocked als Name ("BLOCKED_NONE", wenn nichts ansteht).
    [[nodiscard]] virtual std::string geblockt() const = 0;
    // KAMPF c2: PM_SaberInAttack( ps.saberMove ) - WP_SaberDamageTrace unterteilt dann einen Schwung ueber 33 Grad (wp_saber.cpp:4949 OJ).
    [[nodiscard]] virtual bool imSchlag() const = 0;
    // KAMPF c2: ps.saberMove (WP_BreakSaber des Opfers: nicht im Start, Uebergang oder Schlag)
    [[nodiscard]] virtual int saberZug() const = 0;
    // Stufe 2: Ort, Blick und Klingenlage, wie der Server sie in diesem Serverbild sieht - vor kontakt() zu setzen.
    virtual void lageSetzen(const KampfLage& l) = 0;
    // Stufe 2: die Klinge (e.schwert, e.klinge) dieser Figur traf in ihrer Runde das Schwert von `gegner`
    // (WP_SaberDamageTrace, Zweig "The saber (in-hand) hit another saber"). Die geschnittene Entscheidung schreibt
    // die Folgen in den Zustand beider Figuren (saberBlocked, saberBounceMove, saberEventFlags ...); das naechste
    // takt() jeder Figur spielt sie. Beide Figuren muessen vom selben Regelwerk sein und verschiedene Nummern haben
    // (KampfFigurWerte::nummer).
    virtual void kontakt(KampfFigur& gegner, const KampfKontaktEingabe& e, KampfKontaktAusgabe& a) = 0;
    // KAMPF c2: brokenParry der letzten Entscheidung (kontakt) - WP_SaberApplyDamage liest es danach in derselben Klinge.
    [[nodiscard]] virtual bool letzteParadeGebrochen() const = 0;
    // KAMPF c2: eine Klinge dieser Figur in ihrer Runde (WP_SaberDamageTrace). Ohne Spuren (e.spuren leer, e.opfer leer) nur das Stueck
    // "schaden": ob die Spuren ueberhaupt laufen (a.spuren); mit Spuren dazu der Schaden an den Koerpern. Lage vorher setzen (lageSetzen).
    virtual void klinge(const KampfKlingeEingabe& e, KampfKlingeAusgabe& a) = 0;
};
[[nodiscard]] std::unique_ptr<KampfFigur> kampfFigur(const KampfRegeln& r, const KampfFigurWerte& w);

// --- Der Zufall ---------------------------------------------------------------
// Q_irand(lo, hi) aus Saat, Denkbild und laufender Nummer des Wurfs in diesem
// Denkbild - gleich verteilt, unabhaengig von anderen Figuren. hi < lo gibt lo
// (wie irand in q_math.c, das dann 0 Stufen hat).
[[nodiscard]] int kampfWurf(std::uint64_t saat, int zeit, int nummer, int lo, int hi) noexcept;

// --- Der Plan einer Figur -----------------------------------------------------
// Ein Stueck Oberkoerper (oder Beine) aus einem Zug: von abMs an spielt `anim`.
struct KampfStueck {
    double abMs = 0.0;
    std::string anim;
    float tempo = 1.0F;
    double blendMs = 100.0;
    double bisMs = 0.0;          // Ende des Timers (danach haelt das letzte Bild, bis etwas anderes kommt)
    double versatzMs = 0.0;      // die Animation beginnt so weit in ihrem Ablauf (bei Tempo 1)
    bool angriff = false;        // Zug, in dem die Klinge schneidet
    bool schlag = false;         // der Schlag selbst (LS_A_...)
    std::string zug;             // Name des Zugs ("Macht": eine Animation der Machtkraefte, KAMPF a)
    bool schleife = false;       // BONE_ANIM_OVERRIDE_LOOP: die Animation laeuft im Kreis (die Haltung des Blitzes)
    // Leeres `anim`: hier endet der Zug - der Oberkoerper (die Beine) gehoert wieder der Vorschau,
    // mit der Blende blendMs vom letzten Bild des Zugs davor.
};
struct KampfKlang {
    double ms = 0.0;
    std::string name;            // Klangdatei (CHAN_WEAPON der Figur)
};
struct KampfPlan {
    double abMs = 0.0;           // erstes Denkbild
    double bisMs = 0.0;          // letztes gerechnetes Denkbild
    std::vector<KampfStueck> torso;
    std::vector<KampfStueck> beine;
    std::vector<KampfKlang> klaenge;
    // je Denkbild ab abMs (50 ms): WEAPON_FIRING?
    std::vector<std::uint8_t> feuert;
    int zuege = 0;               // begonnene Angriffe (Zuege mit `angriff`)
    // --- KAMPF a: Machtkraefte ---
    std::vector<std::uint8_t> blitz;   // je Denkbild ab abMs: KampfTaktAusgabe::blitz
    struct MachtKlang {
        double ms = 0.0;
        KampfMachtKlang klang;
    };
    std::vector<MachtKlang> machtKlaenge;
    std::vector<std::pair<double, std::string>> schleife;   // s.loopSound ab der Zeit (leer: aus)
    struct ZielFolge {
        double ms = 0.0;
        KampfZielFolge folge;
    };
    std::vector<ZielFolge> zielFolgen;
    std::vector<KampfMachtSchaden> schaden;
    struct MachtEffekt {
        double ms = 0.0;
        KampfMachtEffekt effekt;
    };
    std::vector<MachtEffekt> machtEffekte;
    // KAMPF a3: je Denkbild ab abMs - ForceThrow kam bis zum Bild (KampfTaktAusgabe::stossBis > 0)
    std::vector<std::uint8_t> stoss;
    std::vector<std::pair<double, double>> stossBild;   // ps.powerups[PW_FORCE_PUSH]: von (Denkbild) bis (ms)
    // KAMPF a4: je Denkbild ab abMs - KampfTaktAusgabe::griff
    std::vector<std::uint8_t> griff;
    // KAMPF a5: je Denkbild ab abMs - FP_RAGE (1) bzw. FP_HEAL (2) aktiv (Bits)
    std::vector<std::uint8_t> wut;
    // KAMPF b1: je EV_FIRE_WEAPON / EV_ALT_FIRE das Denkbild und die Geschosse, die FireWeapon dabei schuf
    struct Abschuss {
        double ms = 0.0;
        bool alt = false;
        std::vector<KampfSchuss> geschosse;
    };
    std::vector<Abschuss> abschuesse;
    int wuerfe = 0;
    std::vector<std::string> unerwartet;
    [[nodiscard]] bool leer() const noexcept { return torso.empty() && beine.empty(); }
    [[nodiscard]] bool hatMacht() const noexcept {
        return !machtKlaenge.empty() || !schleife.empty() || !zielFolgen.empty() || !machtEffekte.empty() || !stossBild.empty() ||
               std::find_if(griff.begin(), griff.end(), [](std::uint8_t g) { return g != 0; }) != griff.end() ||
               std::find_if(wut.begin(), wut.end(), [](std::uint8_t g) { return g != 0; }) != wut.end() ||
               std::find_if(blitz.begin(), blitz.end(), [](std::uint8_t b) { return b != 0; }) != blitz.end();
    }
};
// Das Stueck, das zur Zeit ms gilt (nullptr: keins - vor dem ersten oder nach
// dem Ende des letzten, wenn danach nichts mehr haelt).
[[nodiscard]] const KampfStueck* kampfStueckBei(const std::vector<KampfStueck>& stuecke, double ms) noexcept;
[[nodiscard]] bool kampfFeuertBei(const KampfPlan& p, double ms) noexcept;

// Den Plan einer Figur rechnen: je Denkbild (50 ms) ab abZeit fragt `eingabe` nach dem Stand der Figur
// (false: Ende). Gerechnet wird, bis `eingabe` endet; danach laeuft der Plan aus, bis kein Zug mehr spielt
// (hoechstens nachlaufMs).
[[nodiscard]] KampfPlan kampfPlanRechnen(KampfFigur& f, int abZeit,
                                         const std::function<bool(int zeit, KampfTaktEingabe& e)>& eingabe,
                                         int nachlaufMs = 5000);

// --- Stufe 2: der Kampf einer Figur zum Weiterrechnen ---------------------------
// Was es braucht, den Kampf einer Figur noch einmal zu rechnen - Denkbild fuer Denkbild, mit dem, was zwischen den
// Denkbildern von aussen dazukommt (die Folgen eines Klingenkontakts). Die Eingaben stehen fest, wenn die Szene
// gebaut ist (Weg, Skriptanimationen, SET_FIRE_WEAPON): eine je Denkbild ab abZeit, bis das Skript das Feuern beendet.
struct KampfQuelle {
    std::shared_ptr<const KampfFigur> anfang;   // die Figur vor dem ersten Denkbild
    int abZeit = 0;
    std::vector<KampfTaktEingabe> eingaben;
    int nachlaufMs = 5000;                      // so lange spielt ein laufender Zug nach dem Ende des Feuerns aus
    // KAMPF c2: der Tod der Figur (Actor::getoetetMs, -1: keiner) - player_die: die Todesanimation (SETANIM_BOTH, OVERRIDE | HOLD)
    // und PM_DEAD; danach kein Zug, auch kein Auslauf
    double todMs = -1.0;
};
// Die Figur samt Plan bis hierher. Kopierbar (Zwischenstaende); ohne Kontakt ergibt schritt() bis zum Ende genau
// den Plan von kampfPlanRechnen.
class KampfLauf {
public:
    explicit KampfLauf(std::shared_ptr<const KampfQuelle> q);
    KampfLauf(const KampfLauf& o);
    KampfLauf& operator=(const KampfLauf&) = delete;
    ~KampfLauf();
    // Das naechste Denkbild rechnen (takt) und den Plan fortschreiben. false: der Kampf ist zu Ende, nichts gerechnet.
    bool schritt();
    [[nodiscard]] bool fertig() const noexcept;
    // Die Zeit des Denkbilds, das schritt() als naechstes rechnet.
    [[nodiscard]] int naechsteZeit() const noexcept { return zeit_; }
    // Animationen, die ausserhalb des Pmove begannen (KampfKontaktAusgabe::startsFigur / startsGegner), zur Zeit
    // `zeit` in den Plan.
    void startsEintragen(const std::vector<KampfAnimStart>& starts, int zeit);
    [[nodiscard]] KampfFigur* figur() noexcept { return f_.get(); }
    [[nodiscard]] const KampfPlan& plan() const noexcept { return p_; }
    [[nodiscard]] const std::shared_ptr<const KampfQuelle>& quelle() const noexcept { return q_; }

private:
    struct Stand;
    std::shared_ptr<const KampfQuelle> q_;
    std::unique_ptr<KampfFigur> f_;
    KampfPlan p_;
    std::unique_ptr<Stand> z_;
    int zeit_ = 0;
};
inline constexpr int kKampfDenkMs = 50;   // NPC_Think je Spielbild (sv_fps 20)
// KAMPF b1b (src/kampfszene.cpp): Schwertkaempfer und Figuren mit Kraeften rechnen ihren Plan bis zum Ende der Zeitleiste
// (SzenenHilfe::ablaufEndeMs) - im Spiel laeuft der Kampf weiter, solange die Karte laeuft. kampfEndeAlt(): wie vor b1b nur bis zum
// letzten Schritt einer Figur (Rot-Lauf BHED_KAMPF_ENDE_ALT=1, oder vom Selbsttest gesetzt). Schuetzen rechnen seit b1 immer bis dahin.
void kampfEndeAltSetzen(bool alt) noexcept;
[[nodiscard]] bool kampfEndeAlt() noexcept;

// --- KAMPF b2a (22.11.2026): das Geschoss im Flug und sein Einschlag in der Wand -------------------------------------------------------
// Der Server (src/kampf/kampf_flug.cpp): G_RunMissile (g_missile.cpp:1285-1500 OJ, :3550-3800 MD) laeuft fuer jedes Geschoss in jedem
// Serverbild (G_RunFrame, alle 50 ms): EvaluateTrajectory(level.time), gi.trace von currentOrigin dorthin, G_RunThink (nextthink ->
// G_FreeEntity), dann bei einem Treffer SURF_NOIMPACT (G_FreeEntity) oder G_MissileImpact. Hier der Zweig ohne Figuren (Teil b2a; die
// Ghoul2-Treffer an Figuren sind Teil b2b, die Schwerter Teil b3).
struct KampfFlugBahn {
    int abZeit = 0;              // das Serverbild, nach dessen G_RunMissile die Bahn gilt (die erste: das Bild des Abschusses)
    int bahnZeit = 0;            // s.pos.trTime
    float ort[3]{};              // s.pos.trBase
    float geschw[3]{};           // s.pos.trDelta
};
// G_MissileBounceEffect (g_missile.cpp:45 OJ, :119 MD) nach einem Abprall an SURF_FORCEFIELD.
struct KampfAbprall {
    int zeit = 0;                // das Serverbild
    float ende[3]{};             // trace->endpos (EV_GRENADE_BOUNCE: G_TempEntity dort)
    float ort[3]{};              // currentOrigin nach G_BounceMissile (endpos + normal; G_PlayEffect "blaster/deflect" dort)
    float normale[3]{};          // trace->plane.normal
    bool welt = false;           // trace->entityNum == ENTITYNUM_WORLD
};
enum class KampfFlugEnde : std::uint8_t {
    Fliegt,          // nicht geendet (die Spur fehlt)
    Einschlag,       // G_MissileImpacted: EV_MISSILE_MISS (keine Figur) - cgame spielt CG_MissileHitWall
    Lebenszeit,      // G_RunThink: nextthink -> G_FreeEntity
    OhneEinschlag,   // SURF_NOIMPACT ("never explode or bounce on sky"): G_FreeEntity
    Treffer,         // KAMPF b2b1: G_MissileImpacted mit other->takedamage && other->client: EV_MISSILE_HIT - cgame spielt CG_MissileHitPlayer
};
struct KampfFlug {
    std::vector<KampfFlugBahn> bahnen;   // die erste aus CreateMissile, jede weitere nach G_BounceMissile
    std::vector<KampfAbprall> abpraller;
    KampfFlugEnde ende = KampfFlugEnde::Fliegt;
    int endeZeit = 0;                    // das Serverbild, in dem es endete
    float endeOrt[3]{};                  // impact_pos (trace->endpos) bzw. currentOrigin beim G_FreeEntity
    float normale[3]{0.0F, 0.0F, 1.0F};  // pos1 (plane.normal; ohne Ebene -trDelta normiert)
    int getroffen = kKampfSpurKeine;     // trace->entityNum
    int spuren = 0;                      // gerechnete Spuren
    // KAMPF b2b1: was das Spiel an dieser Figur noch pruefen wuerde und die Vorschau erst mit Teil b3 kann (leer: nichts) - die Abwehr mit
    // dem Schwert (WP_SaberMustBoltBlockJKAMode MD, die Kaesten CONTENTS_LIGHTSABER) und die Ruestung (G_IsBeskarDeflect, G_IsBobaDeflect MD)
    std::string offen;
    // KAMPF c1: die erste G2-Kollision der Spur des Endes (G_RunMissile: trHitLoc aus G_GetHitLocFromSurfName, wenn hitEnt->health) -
    // Name der Flaeche und mCollisionPosition; leer ohne Kollision am Netz
    std::string flaeche;
    float g2Punkt[3]{};
};
// gi.trace(start, mins, maxs, end, passEntityNum, clipmask, G2_COLLIDE, 10) im Serverbild `zeit`.
using KampfFlugSpur = std::function<KampfSpur(int zeit, const float von[3], const float mins[3], const float maxs[3], const float bis[3],
                                              int ohne, int maske)>;
// KAMPF b2b1: was G_MissileImpact an der getroffenen Entity liest (other = &g_entities[trace->entityNum], g_missile.cpp:635-863 OJ,
// G_MissileImpactJKA :2822-3157 MD). Die Welt und Entities ohne Antwort: kein client, kein takedamage.
struct KampfGetroffen {
    bool client = false;         // other->client: eine Figur (der Spieler oder ein NPC)
    bool takedamage = false;     // other->takedamage (NPC_Begin qtrue, NPC_spawn.cpp:1134 OJ; ClientSpawn g_client.cpp:2226 OJ)
    bool npc = false;            // other->NPC (im Abprall: G_Damage mit DAMAGE_NO_DAMAGE - Teil c1)
    bool geschirmt = false;      // other->flags & FL_SHIELDED: prallt ab wie an SURF_FORCEFIELD
    bool schwertAn = false;      // die Figur fuehrt ein brennendes Schwert in der Hand - die Abwehr ist Teil b3 (KampfFlug::offen)
    bool ruestung = false;       // Movie Duels: flags & (FL_DINDJARIN | FL_BOBAFETT) - der Abprall an der Ruestung ist Teil b3
};
using KampfFlugZiel = std::function<KampfGetroffen(int entity, int zeit)>;
// Den Flug Serverbild fuer Serverbild rechnen, bis er endet (spaetestens im ersten Bild ab lebtBis). Ohne Spur: Fliegt. KAMPF b2b1: mit
// `getroffen` die Zweige von G_MissileImpact fuer Figuren (EV_MISSILE_HIT); ohne ist jede getroffene Entity wie die Welt (b2a).
[[nodiscard]] KampfFlug kampfGeschossFlug(const KampfSchuss& k, const KampfFlugSpur& spur, const KampfFlugZiel& getroffen = {});
// Was CG_Missile im Clientbild cg.time zeigt. cg.time laeuft dem neuesten Serverbild nach (CL_SetCGameTime, cl_cgame.cpp:1643-1656 OJ):
// cg.snap ist das Serverbild floor(cg.time / 50) * 50, das naechste ist schon gerechnet. Das Geschoss steht in cg.snap, solange es
// ET_MISSILE ist (vom Bild des Abschusses bis vor endeZeit). CG_CalcEntityLerpPositions (cg_ents.cpp:1757-1778 OJ) liest den LEBENDEN
// Zustand (cent->gent): die Bahn nach dem naechsten Serverbild bei cg.time, nach dem Einschlag (G_SetOrigin: TR_STATIONARY) currentOrigin.
// CG_Missile kehrt ohne gent->inuse zurueck (cg_ents.cpp:1316 MD) - vor einem G_FreeEntity zeigt das letzte Serverbild nichts mehr.
// FX_BlasterProjectileThink / FX_CloneProjectileThink (FX_Blaster.cpp:37-79 OJ und MD, FX_Clone.cpp:37-72 MD): forward = trDelta des
// lebenden Zustands normiert (nach G_SetOrigin 0: die des Schnappschusses), in den ersten 75 ms nach trTime verkuerzt um
// dif / 75 * 0.95 + 0.05 (dif = cg.time - gent->s.pos.trTime; nach G_SetOrigin ist trTime 0).
struct KampfFlugBild {
    bool sichtbar = false;
    float ort[3]{};              // cent->lerpOrigin
    float vorn[3]{};             // forward fuer PlayEffect (in den ersten 75 ms kuerzer als 1)
};
[[nodiscard]] KampfFlugBild kampfGeschossBild(const KampfFlug& f, int cgZeit);
inline constexpr int kKampfClientMs = 8;   // com_maxfps 125 (shared/sys/sys_main.cpp:162 OJ)
// Das Clientbild, in dem cgame das Ereignis eines Serverbilds sieht: CG_ProcessSnapshots wechselt zum Schnappschuss, sobald cg.time >=
// serverTime (cg_snapshot.cpp OJ), CG_TransitionSnapshot -> CG_CheckEvents - das erste Clientbild (alle kKampfClientMs) ab serverZeit.
[[nodiscard]] int kampfEreignisBild(int serverZeit) noexcept;
// funcs[] (g_weaponLoad.cpp:97-126 MD, :84-107 OJ; WPN_FuncName vergleicht mit Q_stricmp): missileFuncName bzw. altmissileFuncName
// der weapons.dat -> die Denkfunktion des Geschosses in cgame (CG_Missile: missileTrailFunc, bei alt_fire alt_missileTrailFunc) und
// der Effekt, den sie je Clientbild spielt. besitzerNpc: owner->s.number > 0. OpenJK kennt clone_func nicht (WPN_FuncName: "does not
// exist", kein Effekt). Leer: keine oder eine Funktion, die die Vorschau noch nicht nachspielt (Teil b4).
[[nodiscard]] std::string kampfFlugEffekt(const std::string& funktion, bool besitzerNpc, bool movieDuels);
// CG_MissileHitWall (cg_weapons.cpp:2917 OJ, :5850 MD): der Effekt des Einschlags in der Wand. Leer: Teil b4 (oder keiner).
[[nodiscard]] std::string kampfWandEffekt(const std::string& waffe, bool alt, bool movieDuels);
// G_MissileBounceEffect (g_missile.cpp:45-73 OJ, :119-151 MD): G_PlayEffect "blaster/deflect" an currentOrigin; leer: der Fall default
// (G_TempEntity EV_GRENADE_BOUNCE -> CG_BounceEffect: grenadeBounce1/2).
[[nodiscard]] std::string kampfAbprallEffekt(const std::string& waffe, bool movieDuels);
// BHED_KAMPF_B2=0: Flug und Einschlag wie in b1 (Rot-Lauf).
[[nodiscard]] bool kampfB2An() noexcept;
// KAMPF b2b1: CG_MissileHitPlayer (cg_weapons.cpp:3043 OJ, :6086 MD) - der Effekt des Treffers an einer Figur (FX_BlasterWeaponHitPlayer:
// "blaster/flesh_impact", FX_CloneWeaponHitPlayer: "clone/flesh_impact"). Leer: Teil b4 (oder keiner).
[[nodiscard]] std::string kampfKoerperEffekt(const std::string& waffe, bool alt, bool movieDuels);
// BHED_KAMPF_B2B=0: die Spur der Kampf-Geschosse ohne Figuren wie in b2a (Rot-Lauf).
[[nodiscard]] bool kampfB2bAn() noexcept;

// --- KAMPF c1 (23.11.2026): der Schaden der Kampf-Geschosse ------------------------------------------------------------------------------
// G_MissileImpacted -> G_Damage( other, ent, ent->owner, velocity, impact_pos, damage, dflags, methodOfDeath, hitLoc ): der Angreifer ist
// der Schuetze, ein Client. Was G_Damage dann vom Team beider liest (g_combat.cpp:6522-6660 OJ, :10215-10410 MD; Knockback :6017-6023 OJ,
// :9521-9528 MD). team_t: TEAM_FREE 0, TEAM_PLAYER 1, TEAM_ENEMY 2, TEAM_NEUTRAL 3, Movie Duels dazu TEAM_SOLO 4, TEAM_PROJECTION 5.
inline constexpr int kKampfTeamSolo = 4;
struct KampfTeamLage {
    int zielTeam = 0;                     // targ->client->playerTeam
    int angreiferTeam = 0;                // attacker->client->playerTeam
    bool zielSpieler = false;             // targ->s.number == 0
    bool angreiferSpieler = false;        // attacker->s.number == 0 (MAX_CLIENTS ist im Einzelspieler 1)
    bool angreiferFeindIstZiel = false;   // attacker->enemy == targ
    int dflags = 0;                       // DAMAGE_RADIUS 0x1, DAMAGE_IGNORE_TEAM 0x400 (g_local.h)
};
enum class KampfTeamFolge : std::uint8_t {
    Gegner,       // "on opposite team": health -= take
    Verbuendet,   // "on the same team, and target is an ally": health -= take, wenn nimmtSchaden
    Nichts,       // dasselbe Team, kein Verbuendeter: der leere else-Zweig - health bleibt
};
struct KampfTeamRegel {
    KampfTeamFolge folge = KampfTeamFolge::Gegner;
    bool nimmtSchaden = true;     // Zweig Verbuendet: nein bei "an NPC shot the player by accident" und Splash unter Freunden
    bool knockbackNull = false;   // "an NPC fired ... on same team": knockback = 0
};
[[nodiscard]] KampfTeamRegel kampfTeamRegel(const KampfTeamLage& l, bool movieDuels);
// G_LocationDamage (g_combat.cpp:7903-8035 MD, nur Movie Duels): mit g_gundismemberment (Vorgabe "1", g_main.cpp:949 MD) aendern die
// Hoehe des Treffers am Kasten und die Seite den Schaden. figur: currentOrigin, minsZ/maxsZ: mins[2]/maxs[2], gier: ps.viewangles[YAW].
// G_Damage fragt es nur fuer g_standard_humanoid ohne NPC_IsNotDismemberable (g_combat.cpp:10041-10054 MD).
[[nodiscard]] int kampfOrtSchaden(const float punkt[3], const float figur[3], float minsZ, float maxsZ, float gier, int take);
// NPC_IsNotDismemberable (g_combat.cpp:8694-8727 MD).
[[nodiscard]] bool kampfNichtZerlegbar(const std::string& klasse);
// G_MissileImpacted (g_missile.cpp:2121-2134 MD): die Bedingungen der "Universal directional pain animation" an den Animationen des
// Getroffenen - woertlich aus der Scheibe (PM_PainAnim, BG_InDeathAnim, PM_InKataAnim, PM_InKnockDown, PM_SaberInMassiveBounce,
// WP_DoingForcedAnimationForForcePowers). true: gesperrt (keine Animation, kein Cooldown, kein Wurf). Leere Namen: BOTH_STAND1.
[[nodiscard]] bool kampfMdTrefferSchmerzGesperrt(const std::string& beine, int beineTimer, const std::string& torso);
// PM_CrouchAnim und PM_InCartwheel der Beine (bg_pmove.cpp:9979 MD, bg_panimate.cpp:14122 MD): in der Hocke wirft G_Knockdown um, sonst
// SETANIM_LEGS statt SETANIM_BOTH.
[[nodiscard]] bool kampfMdHockAnim(const std::string& beine);
[[nodiscard]] bool kampfMdRadAnim(const std::string& beine);
// G_RunFrame laesst die Figuren vor den Geschossen denken (die Geschosse haben die hoeheren Nummern): die Spur des Serverbilds T sieht
// die Figur so, wie sie nach ihrem Denken in T steht - VOR dem G_Damage dieses Bilds. Die Folgen eines Treffers in T (Schmerzanimation,
// Tod) stehen darum in der Szene ab T + kKampfNachTrefferMs: im Bild nicht zu sehen, aber nach der Spur von T (sonst saehe die Spur
// schon die Folgen ihres eigenen Treffers, und der Fixpunkt pendelte zwischen Treffer und Fehlschuss).
inline constexpr double kKampfNachTrefferMs = 0.01;
// BHED_KAMPF_C1=0: kein Schaden aus den Kampf-Geschossen, Tote feuern weiter, der Schmerz erreicht den Plan wie vorher (Rot-Lauf).
[[nodiscard]] bool kampfC1An() noexcept;
// KAMPF c2 (23.11.2026): BHED_KAMPF_C2=0 - die Klingen suchen keine Koerper, keine Schwerttreffer, gi.trace gibt einer Entity bei
// startsolid/allsolid die Nummer wie vorher nur ueber die kuerzere fraction (Rot-Lauf: der Stand von c1).
[[nodiscard]] bool kampfC2An() noexcept;

}  // namespace bhed

#endif
