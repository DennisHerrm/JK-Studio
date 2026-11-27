// kampf_oj_umgebung.inc - die Umgebung der Engine-Scheibe von OpenJK (Jedi Academy).
//
// Die Scheibe (kampf_oj_scheibe.inc) ist woertlicher Quelltext von OpenJK.
// Hier steht, was sie von der Welt braucht: die Strukturen, so weit sie gelesen
// werden (playerState_t, gentity_t ...), die cvars mit ihren Vorgaben und die
// Zeiger, ueber die sie arbeitet (pm, level, cg). Felder, die hier fehlen, liest
// die Scheibe nicht.
//
// Die Strukturen und Namen folgen den Kopfdateien der Quelle (q_shared.h,
// g_shared.h, g_local.h, bg_public.h, b_public.h, wp_saber.h; GPL v2,
// Urheberrecht und Stand im Kopf von kampf_oj_scheibe.inc).
//
// Eingebunden in namespace bhed::kampf_oj, zwischen Teil A (Aufzaehlungen) und
// Teil B (Tabellen, Funktionen) der Scheibe.

// --- Grundtypen (q_shared.h) --------------------------------------------------
using byte = unsigned char;
typedef float vec_t;
typedef vec_t vec3_t[3];

struct cvar_t {
    const char* string = "";
    float value = 0.0F;
    int integer = 0;
};
struct vmCvar_t {
    float value = 0.0F;
    int integer = 0;
};

// usercmd_t (q_shared.h): was der NPC in diesem Denkbild "drueckt".
struct usercmd_t {
    int serverTime = 0;
    int buttons = 0;
    byte weapon = 0;
    int angles[3]{};
    byte generic_cmd = 0;
    signed char forwardmove = 0;
    signed char rightmove = 0;
    signed char upmove = 0;
};

// trajectory_t (q_shared.h) - nur der Typ (TR_STATIONARY: das geworfene Schwert liegt).
struct trajectory_t {
    int trType = 0;
    int trTime = 0;
    vec3_t trBase{};
    vec3_t trDelta{};
};
struct entityState_t {
    int number = 0;
    int clientNum = 0;
    int legsAnim = 0;
    int legsAnimTimer = 0;
    int torsoAnim = 0;
    int torsoAnimTimer = 0;
    int weapon = 0;
    trajectory_t pos;
    int loopSound = 0;
    // KAMPF a: ET_* der Entity, EF_* und die Powerups, die der Client sieht (PW_SHOCKED, cg_players.cpp:4756)
    int eType = 0;
    int eFlags = 0;
    int powerups = 0;
    // KAMPF a3: apos (WP_ForceThrowable: aufgestellte Geschuetze) und origin - nur in Zweigen fuer andere Entities als Figuren
    trajectory_t apos;
    vec3_t origin{};
    int groundEntityNum = 0;   // KAMPF a3: ForceJump (s.groundEntityNum)
    // KAMPF b1: CreateMissile (Fahrzeuge: EF_USE_ANGLEDELTA mit s.angles), PM_Weapon (m_iVehicleNum), CalcMuzzlePoint (ATST: modelScale)
    vec3_t angles{};
    int m_iVehicleNum = 0;
    vec3_t modelScale{1.0F, 1.0F, 1.0F};
};

// --- saberInfo_t (q_shared.h) --------------------------------------------------
struct bladeInfo_t {
    qboolean active = qfalse;
    float length = 0.0F;
    float lengthMax = 0.0F;
    // Stufe 2: die Lage der Klinge, wie der Client sie zuletzt schrieb, und die des vorigen Serverbilds - vom
    // Aufrufer aus der Vorschau gesetzt (saberkontakt.h, SaberKlinge mp/md/mpAlt/mdAlt).
    float lengthOld = 0.0F;
    float radius = 3.0F;   // SABER_RADIUS_STANDARD
    vec3_t muzzlePoint{};
    vec3_t muzzlePointOld{};
    vec3_t muzzleDir{};
    vec3_t muzzleDirOld{};
    saber_colors_t color = SABER_RED;   // KAMPF c2: WP_BreakSaber behaelt die Farben
};
struct saberInfo_t {
    saberType_t type = SABER_SINGLE;
    int soundOff = 0;   // KAMPF a4: Klang beim Ausschalten (WP_DeactivateSaber am gegriffenen Ziel)
    int numBlades = 1;
    int singleBladeStyle = SS_NONE;
    int saberFlags = 0;
    int saberFlags2 = 0;
    float animSpeedScale = 1.0F;
    int lungeAtkMove = LS_INVALID;
    int jumpAtkUpMove = LS_INVALID;
    int jumpAtkFwdMove = LS_INVALID;
    int jumpAtkBackMove = LS_INVALID;
    int jumpAtkRightMove = LS_INVALID;
    int jumpAtkLeftMove = LS_INVALID;
    int kataMove = LS_INVALID;
    int readyAnim = -1;
    int drawAnim = -1;
    int putawayAnim = -1;
    int tauntAnim = -1;
    int bowAnim = -1;
    int meditateAnim = -1;
    int flourishAnim = -1;
    int gloatAnim = -1;
    // WP_SaberSetDefaults (wp_saberLoad.cpp): damageScale 1, knockbackScale 0, keine eigenen Effekte
    float damageScale = 1.0F;
    float damageScale2 = 1.0F;
    float knockbackScale = 0.0F;
    float knockbackScale2 = 0.0F;
    int hitOtherEffect = 0;
    int hitOtherEffect2 = 0;
    // KAMPF c2 (WP_SaberDamageEffects, WP_SaberHitSound): .sab hitPersonEffect(2), hitSound1-3, hit2Sound1-3 (G_EffectIndex /
    // G_SoundIndex; 0: nicht gesetzt, dann die Vorgaben), brokenSaber1 (WP_BreakSaber: nur ob es eines gibt)
    int hitPersonEffect = 0;
    int hitPersonEffect2 = 0;
    int hitSound[3]{};
    int hit2Sound[3]{};
    const char* brokenSaber1 = nullptr;
    const char* brokenSaber2 = nullptr;
    int parryBonus = 0;
    int breakParryBonus = 0;
    int breakParryBonus2 = 0;
    int disarmBonus = 0;
    int disarmBonus2 = 0;
    int trailStyle = 0;
    int bladeStyle2Start = 0;
    int stylesLearned = 0;
    int stylesForbidden = 0;
    int maxChain = 0;
    int holsterPlace = 0;
    int forceRestrictions = 0;   // KAMPF a: .sab "forceRestrict" (WP_ForcePowerUsable)
    const char* swingSound[3]{nullptr, nullptr, nullptr};
    bladeInfo_t blade[8];
    [[nodiscard]] qboolean Active() const {
        for (int i = 0; i < numBlades; i++) {
            if (blade[i].active) { return qtrue; }
        }
        return qfalse;
    }
    void Activate() {
        for (int i = 0; i < numBlades; i++) { blade[i].active = qtrue; }
    }
    // KAMPF a4: q_shared.h:1102-1108 OJ
    void Deactivate() {
        for (int i = 0; i < numBlades; i++) { blade[i].active = qfalse; }
    }
    [[nodiscard]] float Length() const {
        float len = 0.0F;
        for (int i = 0; i < numBlades; i++) {
            if (blade[i].length > len) { len = blade[i].length; }
        }
        return len;
    }
};

// --- playerState_t (q_shared.h): der Bewegungs- und Waffenzustand der Figur ---
// Die Felder sind groesser als in der Engine (dort STAT_MAX, WP_NUM_WEAPONS, NUM_FORCE_POWERS ...): so bleibt jeder
// Index der Scheibe in den Grenzen, auch wenn eine spaetere Fassung Eintraege dazubekommt.
struct playerState_t {
    int commandTime = 0;
    int pm_type = 0;
    int pm_flags = 0;
    int pm_time = 0;
    vec3_t origin{};
    vec3_t velocity{};
    vec3_t viewangles{};
    int speed = 0;
    int groundEntityNum = 0;
    int eFlags = 0;
    int clientNum = 1;
    int weapon = WP_SABER;
    int weaponstate = WEAPON_READY;
    int weaponTime = 0;
    int legsAnim = BOTH_STAND1;
    int legsAnimTimer = 0;
    int torsoAnim = BOTH_STAND1;
    int torsoAnimTimer = 0;
    int stats[64]{};
    int weapons[256]{};   // ps.weapons[WP_...]: nur WP_SCEPTER wird gefragt
    int damageTime = 0;
    int forcePower = 100;
    int forcePowersActive = 0;
    int forcePowerLevel[128]{};
    int forcePowerDebounce[128]{};
    float forceJumpZStart = 0.0F;
    int saberMove = LS_READY;
    int saberMoveNext = LS_NONE;
    int saberBounceMove = LS_NONE;
    int saberBlocking = BLK_NO;
    int saberBlocked = BLOCKED_NONE;
    int saberBlockingTime = 0;
    int saberAnimLevel = SS_MEDIUM;
    int saberAttackChainCount = 0;
    int saberFatigueChainCount = 0;
    int BlasterAttackChainCount = 0;
    int saberAttackSequence = 0;
    int saberRiposteTime = 0;
    int saberLockTime = 0;
    // KAMPF a3 (ForceThrow): moveDir (Ziele eines Stosses, die sich bewegen) und pullAttackTime
    vec3_t moveDir{};
    int pullAttackTime = 0;
    int saberLockEnemy = ENTITYNUM_NONE;
    int saberEventFlags = 0;
    int saberEntityNum = ENTITYNUM_NONE;   // ps.saberEntityNum: das Schwert ist da (nicht 0), aber kein eigenes Entity in der Vorschau
    int saberEntityState = 0;
    qboolean saberInFlight = qfalse;
    qboolean dualSabers = qfalse;
    saberInfo_t saber[2];
    int blockPoints = 100;
    int userInt3 = 0;
    int ManualBlockingFlags = 0;
    int communicatingflags = 0;
    int stasisTime = 0;
    int stasisJediTime = 0;
    int forceLowerAnimTimer = 0;
    int forceUpperAnimTimer = 0;
    int m_iVehicleNum = 0;
    int forceRageRecoveryTime = 0;
    int forceRageDrainTime = 0;         // KAMPF a5: der Fall FP_RAGE zieht alle 100-500 ms 2 Gesundheit ab
    int forceAllowDeactivateTime = 0;   // KAMPF a5: WP_DebounceForceDeactivateTime (ForceRage)
    float forceLowerAnimSpeed = 0.0F;
    float forceUpperAnimSpeed = 0.0F;
    int lastOnGround = 0;
    int ammo[64]{};
    int forceDrainEntityNum = ENTITYNUM_NONE;
    int lastShotTime = 0;
    int powerups[128]{};
    // KAMPF a: die Machtkraefte (q_shared.h playerState_t)
    int forcePowersKnown = 0;
    int forcePowersForced = 0;   // Q3_SetForcePower (Q3_Interface.cpp:6000 ff.): vom Skript gehaltene Kraefte
    int forcePowerDuration[128]{};
    int forcePowerRegenRate = 100;
    int forcePowerRegenAmount = 1;
    int forcePowerRegenDebounceTime = 0;
    int forcePowerMax = 100;
    int forceGripEntityNum = ENTITYNUM_NONE;
    vec3_t forceGripOrg{};   // KAMPF a4: wohin der Griff der Stufe 2 hebt (ForceGrip: headPoint + 48)
    int delta_angles[3]{};   // KAMPF a4: NPC_UpdateAngles (bei NPCs der Vorschau 0)
    int forceHealCount = 0;
    int forceJumpCharge = 0;
    int leanofs = 0;
    int viewEntity = 0;
    int taunting = 0;
    int useTime = 0;
    int lastStationary = 0;
    int legsAnimTimerDummy = 0;
    int saberDamageDebounceTime = 0;
    // q_shared.h:1759-1791, woertlich
    int SaberDisarmBonus(int bladeNum) {
        int disarmBonus = 0;
        if (saber[0].Active()) {
            if (saber[0].bladeStyle2Start > 0 && bladeNum >= saber[0].bladeStyle2Start) {
                disarmBonus += saber[0].disarmBonus2;
            } else {
                disarmBonus += saber[0].disarmBonus;
            }
        }
        if (dualSabers && saber[1].Active()) {   // bonus for having 2 sabers
            if (saber[1].bladeStyle2Start > 0 && bladeNum >= saber[1].bladeStyle2Start) {
                disarmBonus += 1 + saber[1].disarmBonus2;
            } else {
                disarmBonus += 1 + saber[1].disarmBonus;
            }
        }
        return disarmBonus;
    }
    [[nodiscard]] qboolean SaberActive() const { return (saber[0].Active() || (dualSabers && saber[1].Active())) ? qtrue : qfalse; }
    void SaberActivate() {
        saber[0].Activate();
        if (dualSabers) { saber[1].Activate(); }
    }
    // KAMPF a4: q_shared.h:1738-1742 OJ
    void SaberDeactivate() {
        saber[0].Deactivate();
        saber[1].Deactivate();
    }
    // KAMPF a4: q_shared.h:1684-1691 OJ (saberInfo_t::SetLength: jede Klinge)
    void SetSaberLength(float length) {
        for (int i = 0; i < saber[0].numBlades; i++) { saber[0].blade[i].length = length; }
        if (dualSabers) {
            for (int i = 0; i < saber[1].numBlades; i++) { saber[1].blade[i].length = length; }
        }
    }
    void SaberBladeActivate(int s, int b, qboolean an = qtrue) { saber[s].blade[b].active = an; }
    [[nodiscard]] float SaberLength() const {
        const float a = saber[0].Length();
        const float b = dualSabers ? saber[1].Length() : 0.0F;
        return a > b ? a : b;
    }
    [[nodiscard]] qboolean SaberStaff() const {
        return (saber[0].type == SABER_STAFF || (dualSabers && saber[1].type == SABER_STAFF)) ? qtrue : qfalse;
    }
    void SaberActivateTrail(float) {}
    void SaberDeactivateTrail(float) {}
    // KAMPF b1: FireWeapon (persistant[PERS_ACCURACY_SHOTS], legsYaw beim AT-ST), CalcMuzzlePoint (viewheight: DEFAULT_VIEWHEIGHT 26,
    // geduckt CROUCH_VIEWHEIGHT 12 - PM_CheckDuck, bg_pmove.cpp), PM_Weapon (weaponShotCount beim Repeater)
    float legsYaw = 0.0F;
    int persistant[16]{};
    int viewheight = 26;
    int weaponShotCount = 0;
    int weaponChargeTime = 0;
};

// --- Ghoul2: die Knochenanimationen, wie PM_SetAnimFinal sie setzt und abfragt ----------------------
// Drei Knochen: 0 model_root (Beine), 1 lower_lumbar (Oberkoerper), 2 Motion.
struct KnochenAnim {
    bool gesetzt = false;
    int anfang = 0;
    int ende = 0;
    int flags = 0;
    float tempo = 1.0F;
    int zeit = 0;            // currentTime beim Setzen
    float setzBild = -1.0F;  // setFrame (-1: ab anfang)
};
struct CGhoul2Info {
    KnochenAnim knochen[3];
    int modell = 0;   // KAMPF c2: Stelle im ghoul2-Feld (0 der Koerper, sonst ein Anbau) - G2API_GetSurfaceName
};
struct CGhoul2Info_v {
    CGhoul2Info info;
    // KAMPF c2: die Anbauten (Waffe, Griff) - nur fuer G2API_GetSurfaceName einer Kollision an mModelIndex > 0
    CGhoul2Info anbau[4];
    CGhoul2Info_v() {
        for (int i = 0; i < 4; ++i) { anbau[i].modell = i + 1; }
    }
    bool leer = false;   // KAMPF c2: ein Opfer ohne Modell (WP_SaberDamageForTrace: "!hitEnt->ghoul2.size()")
    [[nodiscard]] int size() const { return leer ? 0 : 1; }   // KAMPF a5: WP_StartForceHealEffects (die Figur hat ihr Modell)
    CGhoul2Info& operator[](int i) { return (i > 0 && i <= 4) ? anbau[i - 1] : info; }
    const CGhoul2Info& operator[](int i) const { return (i > 0 && i <= 4) ? anbau[i - 1] : info; }
};

// --- gentity_t, gclient_t, gNPC_t (g_shared.h, b_public.h) ---------------------
struct gNPC_t {
    int rank = RANK_CREWMAN;
    int behaviorState = BS_CINEMATIC;
    int scriptFlags = 0;
    int aiFlags = 0;
    int shotTime = 0;
    int burstCount = 0;
    int burstMin = 0;
    int burstMax = 0;
    int burstSpacing = 0;
    int currentAmmo = 0;
    int attackHold = 0;
    int attackHoldTime = 0;
    int rotaryCannonCooldownTime = 0;
    int rotaryCannonShotsFired = 0;
    int jumpState = 0;   // JS_WAITING
    int nextBStateThink = 0;
    // KAMPF a4: was der Griff am Ziel setzt bzw. liest (wp_saber.cpp:13683-13697 OJ, NPC_UpdateAngles NPC_utils.cpp:210)
    usercmd_t last_ucmd{};
    float desiredYaw = 0.0F;
    float desiredPitch = 0.0F;
    float lockedDesiredYaw = 0.0F;
    float lockedDesiredPitch = 0.0F;
    int aimTime = 0;
    struct {
        int evasion = 0;          // .npc "evasion" (Jedi, der sich frei stoesst)
        float yawSpeed = 90.0F;   // .npc "yawSpeed" bzw. SET_YAWSPEED (NPC_ParseParms: Vorgabe 90)
        int aggression = 3;       // KAMPF a5: Jedi_Aggression (Vorgabe NPC_ParseParms) - nur fuer die KI
        int sex = SEX_MALE;       // KAMPF a5: der Fall FP_HEAL (Klang "heal<n>_m"); Vorgabe NPC_ParseParms, .npc "sex"
    } stats;
    int blockedSpeechDebounceTime = 0;
    vec3_t shootAngles{};   // KAMPF b1: CalcEntitySpot (SPOT_WEAPON)
    int currentAim = 0;   // KAMPF b1: WP_FireBlaster (Sturmtruppen); gesetzt nur von der Kampf-KI (NPC_AimAdjust), im Kino 0
};
struct gentity_t;
struct gclient_t {
    playerState_t ps;
    int enemyTeam = 0;
    class_t NPC_class = CLASS_NONE;
    int fireDelay = 0;
    int playerTeam = 0;
    int moveType = 0;
    struct {
        int animFileIndex = 0;
    } clientInfo;
    int friendlyfaction = 0;
    qboolean saberCollisions = qfalse;
    struct {
        vec3_t eyePoint{};
        // KAMPF a: die Haende, wie cgame sie zuletzt aus dem Skelett schrieb (Bolzen *l_hand, *r_hand; cg_players.cpp)
        vec3_t handLPoint{};
        vec3_t handRPoint{};
        vec3_t headPoint{};
        // Stufe 2: die Lage der ersten Klinge, wie der Client sie schrieb (CG_AddSaberBlade), und die des vorigen Serverbilds
        vec3_t muzzlePoint{};
        vec3_t muzzlePointOld{};
        vec3_t muzzleDir{};
        vec3_t muzzleDirOld{};
        float torsoFpsMod = 1.0F;
        float legsFpsMod = 1.0F;
        int renderFlags = 0;   // KAMPF a4: RF_LOCKEDANGLE (NPC_UpdateAngles)
        int mPCalcTime = -100000;   // KAMPF b1: wann cgame muzzlePoint/muzzleDir zuletzt schrieb (CalcMuzzlePoint, g_weapon.cpp:458)
        vec3_t torsoPoint{};   // KAMPF c2: chestBolt "thoracic" (G_GetHitLocFromSurfName)
        vec3_t torsoAngles{};
    } renderInfo;
    // KAMPF c2: G_Dismemberable (.npc dismemberProbHead ... , NPC_stats.cpp) und ob schon etwas abgetrennt ist
    float dismemberProbHead = 0.0F;
    float dismemberProbArms = 0.0F;
    float dismemberProbHands = 0.0F;
    float dismemberProbWaist = 0.0F;
    float dismemberProbLegs = 0.0F;
    bool dismembered = false;
    qboolean IsAiming = qfalse;
    // KAMPF a3 (ForceThrow, Jedi_WaitingAmbush): noclip, der Zeitpunkt, ab dem das Bild des Stosses verblasst (cgame), und
    // der usercmd der Figur (G_TryingPullAttack)
    bool noclip = false;
    int pushEffectFadeTime = 0;
    usercmd_t usercmd;
    // KAMPF a: missionStats.forceUsed (nur fuer den Spieler gezaehlt, WP_ForcePowerStart)
    struct {
        struct {
            int forceUsed[128]{};
            int shotsFired = 0;   // KAMPF b1 (FireWeapon, nur der Spieler)
            int legAttacksCnt = 0;     // KAMPF c2 (WP_SaberApplyDamage, nur der Spieler)
            int torsoAttacksCnt = 0;
            int armAttacksCnt = 0;
            int otherAttacksCnt = 0;
        } missionStats;
    } sess;
    // KAMPF b1: ViewHeightFix (g_weapon.cpp:310 OJ) - NPC_ParseParms: standheight DEFAULT_MAXS_2 40, crouchheight CROUCH_MAXS_2 16
    // (NPC_stats.cpp:2030-2031), .npc "height"/"crouchheight" (:3251-3270)
    int standheight = 40;
    int crouchheight = 16;
};
struct gentity_t {
    entityState_t s;
    gclient_t* client = nullptr;
    gNPC_t* NPC = nullptr;
    gentity_t* enemy = nullptr;
    qboolean inuse = qtrue;
    const char* message = nullptr;
    int health = 100;
    int flags = 0;
    int spawnflags = 0;
    float angle = 0.0F;
    int weaponModel[2]{0, -1};
    int attackDebounceTime = 0;
    vec3_t currentOrigin{};
    vec3_t currentAngles{};
    vec3_t absmin{};
    vec3_t absmax{};
    vec3_t mins{-15.0F, -15.0F, -24.0F};
    vec3_t maxs{15.0F, 15.0F, 40.0F};
    qboolean bmodel = qfalse;
    char* targetname = nullptr;
    char* NPC_targetname = nullptr;
    char* NPC_type = nullptr;
    const char* classname = "NPC";
    CGhoul2Info_v ghoul2;
    int playerModel = 0;
    int cervicalBolt = -1;                   // KAMPF a4: G2API_AddBolt("cervical") (g_client.cpp:1172)
    struct Vehicle_t* m_pVehicle = nullptr;  // KAMPF a4: kein Fahrzeug in der Vorschau
    int rootBone = 0;
    int lowerLumbarBone = 1;
    int motionBone = 2;
    float resultspeed = 0.0F;
    int waterlevel = 0;
    int userInt3 = 0;
    int taskID[64]{};
    qboolean alt_fire = qfalse;
    int e_UseFunc = 0;
    gentity_t* owner = nullptr;
    float random = 0.0F;
    // KAMPF a
    qboolean takedamage = qtrue;   // NPC_Begin: takedamage = qtrue (NPC_spawn.cpp)
    int painDebounceTime = 0;
    int aimDebounceTime = 0;
    int chestBolt = -1;
    int headBolt = -1;             // KAMPF a5: G2API_AddBolt("*head_eyes") (g_client.cpp:1171)
    int nextthink = 0;
    int e_ThinkFunc = 0;
    // KAMPF a3: was ForceThrow an Entities liest und schreibt (g_shared.h:1034-1281 OJ); die Felder fuer Gegenstaende, Mover
    // und Geschosse bleiben fuer Figuren in ihren Vorgaben (keine Gegenstaende, keine Mover in der Liste der Ziele).
    int contents = 0;
    int damage = 0;
    int splashDamage = 0;
    int splashRadius = 0;
    int methodOfDeath = 0;
    int max_health = 100;
    int svFlags = 0;
    int moverState = 0;
    vec3_t pos1{};
    vec3_t pos2{};
    float physicsBounce = 0.0F;   // 0: G_Throw nimmt die Masse 200
    struct gitem_t* item = nullptr;
    int forcePushTime = 0;
    int forcePuller = 0;
    int clipmask = 0x00000121;   // MASK_NPCSOLID (NPC_Begin) - G_CheckForLedge
    int fly_sound_debounce_time = 0;   // KAMPF b1: PM_DoChargedWeapons (NPC mit Bryar-Pistole im Alt-Feuer laedt solange)
    // KAMPF b1: was CreateMissile und WP_FireBlasterMissile an einem Geschoss setzen und FireWeapon an der Figur liest
    int bounceCount = 0;
    int dflags = 0;
    int count = 0;
    float wait = 0.0F;
    int genericBolt1 = -1;
    int genericBolt2 = -1;
    int handLBolt = -1;
    int handRBolt = -1;
    vec3_t lastAngles{};
    // KAMPF c2: G_GetHitLocFromSurfName (Knie und Fuesse, G_SetG2PlayerModelInfo) und WP_SaberApplyDamage (Wampa, Maglock)
    int kneeLBolt = -1;
    int kneeRBolt = -1;
    int footLBolt = -1;
    int footRBolt = -1;
    gentity_t* activator = nullptr;
    int e_DieFunc = 0;
};
// gitem_t (bg_public.h): nur die Felder, die ForceThrow fuer Gegenstaende liest (nicht erreichbar: keine Gegenstaende).
struct gitem_t {
    int giType = 0;
    int giTag = 0;
};

// --- pmove_t, pml_t (bg_public.h, bg_local.h) -----------------------------------
struct trace_t;
struct pmove_t {
    playerState_t* ps = nullptr;
    usercmd_t cmd;
    gentity_t* gent = nullptr;
    int watertype = 0;
    int waterlevel = 0;
    void (*trace)(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum,
                  int contentMask, int eG2TraceType, int useLod) = nullptr;
};
struct pml_t {
    int msec = 50;
    float frametime = 0.05F;
};
struct animFileSet_t;
struct level_locals_t {
    int time = 0;
    animFileSet_t* knownAnimFileSets = nullptr;
};
struct cg_t {
    int time = 0;
    int zoomMode = 0;
    int saberAnimLevelPending = 0;
    qboolean renderingThirdPerson = qtrue;
    int zoomTime = 0;
    int blockHUDTotalFlashTime = 0;
    int forceHUDTotalFlashTime = 0;
    int mishapHUDTotalFlashTime = 0;
};

// Vehicle_t (g_vehicles.h): nur als Zeiger (PM_RidingVehicle und G_IsRidingVehicle geben nullptr).
struct vehicleInfo_t {
    int numHands = 0;
    int type = 0;   // KAMPF a4: VH_ANIMAL ... (nur hinter m_pVehicle != nullptr gelesen)
    qboolean Inhabited(Vehicle_t*) { return qfalse; }
    void Eject(Vehicle_t*, gentity_t*, qboolean) {}
};
struct Vehicle_t {
    gentity_t* m_pParentEntity = nullptr;   // KAMPF b1 (CreateMissile)
    vehicleInfo_t* m_pVehicleInfo = nullptr;
    gentity_t* m_pPilot = nullptr;   // KAMPF a4
};

// weaponData[] (weapons.h): fuer den Schluss von PM_WeaponLightsaber, den ein NPC nicht erreicht
// (bg_pmove.cpp:31126-31132 kehrt vorher zurueck).
struct weaponData_t {
    int fireTime = 0;
    int altFireTime = 0;
    int ammoIndex = 0;
    int energyPerShot = 0;
    int altEnergyPerShot = 0;
    // KAMPF b1 (weapons.h:106-160 OJ): was PM_Weapon, FireWeapon und WP_Fire<Waffe> lesen - aus ext_data/weapons.dat
    // (WP_LoadWeaponParms, g_weaponLoad.cpp), die Schaeden mit den Vorgaben defaultDamage/defaultAltDamage (:1480-1481)
    char weaponMdl[64]{};
    char chargeSnd[64]{};
    char altChargeSnd[64]{};
    int damage = 0;
    int altDamage = 0;
};
// KAMPF b1: cg_weapons[] (cg_local.h weaponInfo_t) - PM_DoChargedWeapons fragt nur, ob ein Ladeklang da ist
struct weaponInfo_t {
    int chargeSound = 0;
    int altChargeSound = 0;
};
// KAMPF b1: spot_t (b_public.h:109 OJ, eine Zeile - kampf_scheibe.py schneidet nur mehrzeilige Aufzaehlungen)
typedef enum {SPOT_ORIGIN, SPOT_CHEST, SPOT_HEAD, SPOT_HEAD_LEAN, SPOT_WEAPON, SPOT_LEGS, SPOT_GROUND} spot_t;
// KAMPF b1: mdxaBone_t (Ghoul2) - nur in den Zweigen fuer AT-ST und Fahrzeuge (nicht erreichbar)
struct mdxaBone_t {
    float matrix[3][4]{};
};

// --- Rechnen (q_math.c) ---------------------------------------------------------
inline void VectorCopy(const vec3_t a, vec3_t b) {
    b[0] = a[0];
    b[1] = a[1];
    b[2] = a[2];
}
inline void VectorScale(const vec3_t a, float s, vec3_t b) {
    b[0] = a[0] * s;
    b[1] = a[1] * s;
    b[2] = a[2] * s;
}
// AngleVectors (q_math.c:563 ff.)
inline void AngleVectors(const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up) {
    constexpr float kGrad = 3.14159265358979323846F / 180.0F;
    const float sy = std::sin(angles[YAW] * kGrad);
    const float cy = std::cos(angles[YAW] * kGrad);
    const float sp = std::sin(angles[PITCH] * kGrad);
    const float cp = std::cos(angles[PITCH] * kGrad);
    const float sr = std::sin(angles[ROLL] * kGrad);
    const float cr = std::cos(angles[ROLL] * kGrad);
    if (forward != nullptr) {
        forward[0] = cp * cy;
        forward[1] = cp * sy;
        forward[2] = -sp;
    }
    if (right != nullptr) {
        right[0] = (-1 * sr * sp * cy + -1 * cr * -sy);
        right[1] = (-1 * sr * sp * sy + -1 * cr * cy);
        right[2] = -1 * sr * cp;
    }
    if (up != nullptr) {
        up[0] = (cr * sp * cy + -sr * -sy);
        up[1] = (cr * sp * sy + -sr * cy);
        up[2] = cr * cp;
    }
}
// Com_Printf: Meldungen der Engine (nur mit Debug-cvars) - hier still.
inline void Com_Printf(const char*, ...) {}
inline void VectorSubtract(const vec3_t a, const vec3_t b, vec3_t c) {
    c[0] = a[0] - b[0];
    c[1] = a[1] - b[1];
    c[2] = a[2] - b[2];
}
inline void VectorMA(const vec3_t a, float s, const vec3_t b, vec3_t c) {
    c[0] = a[0] + b[0] * s;
    c[1] = a[1] + b[1] * s;
    c[2] = a[2] + b[2] * s;
}
inline int VectorCompare(const vec3_t a, const vec3_t b) { return (a[0] == b[0] && a[1] == b[1] && a[2] == b[2]) ? 1 : 0; }
inline float DotProduct(const vec3_t a, const vec3_t b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void VectorAdd(const vec3_t a, const vec3_t b, vec3_t c) {
    c[0] = a[0] + b[0];
    c[1] = a[1] + b[1];
    c[2] = a[2] + b[2];
}
inline void VectorSet(vec3_t v, float x, float y, float z) {
    v[0] = x;
    v[1] = y;
    v[2] = z;
}
// Distance (q_math.c): VectorSubtract(p2, p1, v); return VectorLength(v);
inline float Distance(const vec3_t p1, const vec3_t p2) {
    const float x = p2[0] - p1[0];
    const float y = p2[1] - p1[1];
    const float z = p2[2] - p1[2];
    return std::sqrt(x * x + y * y + z * z);
}
inline float VectorNormalize(vec3_t v) {
    const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l != 0.0F) {
        v[0] /= l;
        v[1] /= l;
        v[2] /= l;
    }
    return l;
}
inline float VectorLength(const vec3_t v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
inline float DistanceSquared(const vec3_t a, const vec3_t b) {
    const float x = a[0] - b[0];
    const float y = a[1] - b[1];
    const float z = a[2] - b[2];
    return x * x + y * y + z * z;
}
static const vec3_t vec3_origin = {0.0F, 0.0F, 0.0F};
// KAMPF a3: q_shared.h/q_math.c (VectorClear, VectorLengthSquared, VectorNormalize2) und Q_stricmp (q_shared.c, ohne
// Gross/klein)
inline void VectorClear(vec3_t a) { a[0] = a[1] = a[2] = 0.0F; }
inline float VectorLengthSquared(const vec3_t v) { return v[0] * v[0] + v[1] * v[1] + v[2] * v[2]; }
inline float VectorNormalize2(const vec3_t v, vec3_t out) {
    const float length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (length) {
        const float ilength = 1 / length;
        out[0] = v[0] * ilength;
        out[1] = v[1] * ilength;
        out[2] = v[2] * ilength;
    } else {
        out[0] = out[1] = out[2] = 0.0F;
    }
    return length;
}
inline int Q_stricmp(const char* s1, const char* s2) {
    if (s1 == nullptr || s2 == nullptr) { return s1 == s2 ? 0 : (s1 == nullptr ? -1 : 1); }
    for (;; ++s1, ++s2) {
        int c1 = static_cast<unsigned char>(*s1);
        int c2 = static_cast<unsigned char>(*s2);
        if (c1 >= 'A' && c1 <= 'Z') { c1 += 'a' - 'A'; }
        if (c2 >= 'A' && c2 <= 'Z') { c2 += 'a' - 'A'; }
        if (c1 != c2) { return c1 < c2 ? -1 : 1; }
        if (c1 == 0) { return 0; }
    }
}
// KAMPF c2: Q_stricmpn (q_shared.c, woertlich) - G_GetHitLocFromSurfName vergleicht die Anfaenge der Flaechennamen
inline int Q_stricmpn(const char* s1, const char* s2, int n) {
    int c1 = 0;
    int c2 = 0;
    if (s1 == nullptr) { return s2 == nullptr ? 0 : -1; }
    if (s2 == nullptr) { return 1; }
    do {
        c1 = static_cast<unsigned char>(*s1++);
        c2 = static_cast<unsigned char>(*s2++);
        if (!n--) { return 0; }   // strings are equal until end point
        if (c1 != c2) {
            if (c1 >= 'a' && c1 <= 'z') { c1 -= ('a' - 'A'); }
            if (c2 >= 'a' && c2 <= 'z') { c2 -= ('a' - 'A'); }
            if (c1 != c2) { return c1 < c2 ? -1 : 1; }
        }
    } while (c1);
    return 0;   // strings are equal
}
// KAMPF a: shared/qcommon/q_math.c:511-539 und :616-651 (woertlich bis auf die Schreibweise; InFOV, ForceLightningDamage)
inline float AngleNormalize360(float angle) { return (360.0f / 65536) * ((int)(angle * (65536 / 360.0f)) & 65535); }
inline float AngleNormalize180(float angle) {
    angle = AngleNormalize360(angle);
    if (angle > 180.0) { angle -= 360.0; }
    return angle;
}
inline float AngleDelta(float angle1, float angle2) { return AngleNormalize180(angle1 - angle2); }
// KAMPF a4: shared/qcommon/q_math.c - AngleSubtract (:509-519 MD, :479-491 OJ) und Com_Clamp (:359-367 MD); die Datei ist
// C, der Schneider liest nur .cpp/.h - woertlich uebernommen (nur der Bogen der Kraefte rechnet damit, fuer NPCs nie)
inline float AngleSubtract(const float a1, const float a2) {
    float a = a1 - a2;
    a = fmodf(a, 360);   // chop it down quickly, then level it out
    while (a > 180) { a -= 360; }
    while (a < -180) { a += 360; }
    return a;
}
inline float Com_Clamp(const float min, const float max, const float value) {
    if (value < min) { return min; }
    if (value > max) { return max; }
    return value;
}
inline void vectoangles(const vec3_t value1, vec3_t angles) {
    constexpr float kPi = 3.14159265358979323846f;   // M_PI
    float forward;
    float yaw, pitch;
    if (value1[1] == 0 && value1[0] == 0) {
        yaw = 0;
        if (value1[2] > 0) {
            pitch = 90;
        } else {
            pitch = 270;
        }
    } else {
        if (value1[0]) {
            yaw = (atan2f(value1[1], value1[0]) * 180 / kPi);
        } else if (value1[1] > 0) {
            yaw = 90;
        } else {
            yaw = 270;
        }
        if (yaw < 0) { yaw += 360; }
        forward = sqrtf(value1[0] * value1[0] + value1[1] * value1[1]);
        pitch = (atan2f(value1[2], forward) * 180 / kPi);
        if (pitch < 0) { pitch += 360; }
    }
    angles[PITCH] = -pitch;
    angles[YAW] = yaw;
    angles[ROLL] = 0;
}

// --- Spuren (q_shared.h trace_t; die Scheibe spurt nur mit einem Gegner, den ein Kino-NPC nicht hat) ----
// KAMPF b1: MakeNormalVectors (q_math.c:1292-1305 - die Scheibe schneidet nur .cpp/.h): FireWeapon mit SCF_FIRE_WEAPON_NO_ANIM
inline void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up) {
    float d;
    right[1] = -forward[0];
    right[2] = forward[1];
    right[0] = forward[2];
    d = DotProduct(right, forward);
    VectorMA(right, -d, forward, right);
    VectorNormalize(right);
    up[0] = right[1] * forward[2] - right[2] * forward[1];   // CrossProduct( right, forward, up )
    up[1] = right[2] * forward[0] - right[0] * forward[2];
    up[2] = right[0] * forward[1] - right[1] * forward[0];
}
struct cplane_t {
    vec3_t normal{};
};
// KAMPF c2: CCollisionRecord (ghoul2_shared.h:741-778 OJ) - der Konstruktor leert den Eintrag (mEntityNum -1, mDistance 100000)
// MAX_G2_COLLISIONS schneidet die Scheibe (ghoul2_shared.h)
#define G2_BACKFACE 0
#define G2_FRONTFACE 1
struct CCollisionRecord {
    float mDistance = 100000.0F;
    int mEntityNum = -1;
    int mModelIndex = 0;
    int mPolyIndex = 0;
    int mSurfaceIndex = 0;
    vec3_t mCollisionPosition{};
    vec3_t mCollisionNormal{};
    int mFlags = 0;
    int mMaterial = 0;
    int mLocation = 0;
    float mBarycentricI = 0.0F;
    float mBarycentricJ = 0.0F;
};
struct trace_t {
    qboolean allsolid = qfalse;
    qboolean startsolid = qfalse;
    float fraction = 1.0F;
    vec3_t endpos{};
    cplane_t plane;
    int contents = 0;
    int entityNum = ENTITYNUM_NONE;
    CCollisionRecord G2CollisionMap[MAX_G2_COLLISIONS];   // KAMPF c2
};

// animation_t (bg_public.h) und die Tabelle der Figur (level.knownAnimFileSets[...].animations).
struct animation_t {
    int firstFrame = 0;      // in der Engine unsigned short; hier breiter, weil jede Animation ihren eigenen Bereich bekommt
    int numFrames = 0;
    short frameLerp = 50;
    signed char loopFrames = -1;
    unsigned char glaIndex = 0;
};
struct animFileSet_t {
    animation_t* animations = nullptr;
};
inline qboolean ValidAnimFileIndex(int) { return qtrue; }   // die Figur hat ihre animation.cfg (sonst gaebe es keinen Kampfplan)
inline int G_AnimGLAOffset(int, int) { return 0; }
// animTable[anim].name: nur fuer Meldungen mit cg_debuganim (hier 0).
struct AnimTabelle {
    struct Eintrag {
        const char* name;
    };
    Eintrag operator[](int) const { return {""}; }
};
static const AnimTabelle animTable;

