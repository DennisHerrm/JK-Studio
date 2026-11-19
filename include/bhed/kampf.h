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

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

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
};
[[nodiscard]] KampfRegeln kampfRegeln(bool movieDuels) noexcept;

// --- Eine Animation der Figur, wie die Engine sie kennt ----------------------
// animation_t (animation.cfg): numFrames und frameLerp in ms (negativ: rueckwaerts).
struct KampfAnimMass {
    int bilder = 0;         // numFrames; 0: die Figur hat die Animation nicht (PM_HasAnimation)
    int bildMs = 50;        // frameLerp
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
    std::string animStil;        // Movie Duels: animationstyle der .npc ("CS_ANAKIN"), leer = CS_DEFAULT
    bool animStilAn = false;     // g_ActivateAnimationStyle (Vorgabe 0, g_main.cpp:1077 MD)
    bool zweiSchwerter = false;  // ps.dualSabers
    std::array<KampfSchwert, 2> schwert{};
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
    // Stufe 2: Ort, Blick und Klingenlage, wie der Server sie in diesem Serverbild sieht - vor kontakt() zu setzen.
    virtual void lageSetzen(const KampfLage& l) = 0;
    // Stufe 2: die Klinge (e.schwert, e.klinge) dieser Figur traf in ihrer Runde das Schwert von `gegner`
    // (WP_SaberDamageTrace, Zweig "The saber (in-hand) hit another saber"). Die geschnittene Entscheidung schreibt
    // die Folgen in den Zustand beider Figuren (saberBlocked, saberBounceMove, saberEventFlags ...); das naechste
    // takt() jeder Figur spielt sie. Beide Figuren muessen vom selben Regelwerk sein und verschiedene Nummern haben
    // (KampfFigurWerte::nummer).
    virtual void kontakt(KampfFigur& gegner, const KampfKontaktEingabe& e, KampfKontaktAusgabe& a) = 0;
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
    std::string zug;             // Name des Zugs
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
    int wuerfe = 0;
    std::vector<std::string> unerwartet;
    [[nodiscard]] bool leer() const noexcept { return torso.empty() && beine.empty(); }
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

}  // namespace bhed

#endif
