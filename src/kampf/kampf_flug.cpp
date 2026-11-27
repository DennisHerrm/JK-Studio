// kampf_flug.cpp - KAMPF b2a (22.11.2026): ein Geschoss im Flug - der Server laesst es in jedem Serverbild fliegen (G_RunMissile) und
// einschlagen (G_MissileImpact, der Zweig ohne Figur), cgame zeichnet es je Clientbild (CG_Missile mit der Denkfunktion aus funcs[]).
// KAMPF b2b1: dazu die Zweige fuer Figuren - EV_MISSILE_HIT, cgame spielt CG_MissileHitPlayer. KAMPF c1: was G_Damage vom Team des
// Schuetzen liest (kampfTeamRegel) und G_LocationDamage (Movie Duels); den Schaden selbst rechnet gui/app_view3d.cpp hurtTodeBerechnen.
// Beide Regelwerke: OpenJK code/game/g_missile.cpp, Movie Duels 9 code/game/g_missile.cpp (G_MissileImpactJKA - g_SerenityJediEngineMode
// ist ab Werk "0", g_main.cpp:929 MD, in der Zwischensequenz ohnehin aus: G_SetSJEModeScope, g_active.cpp:12154 MD). Der Ablauf fuer
// TR_LINEAR ohne Figuren ist in beiden derselbe; die Unterschiede stehen bei den Effekten (kampfWandEffekt, kampfFlugEffekt).
#include "bhed/kampf.h"

#include "kampf_intern.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace bhed {

namespace {

constexpr int kTrLinear = 2;                        // TR_LINEAR (q_shared.h trType_t)
constexpr std::uint32_t kSurfForcefield = 0x00010000U;   // SURF_FORCEFIELD (surfaceflags.h:84 OJ und MD)
constexpr std::uint32_t kSurfNoImpact = 0x00080000U;     // SURF_NOIMPACT (surfaceflags.h:87)
constexpr int kEfBounce = 0x00000010;               // EF_BOUNCE (bg_public.h:212 OJ, :389 MD)
constexpr int kEfBounceHalf = 0x00000020;           // EF_BOUNCE_HALF
constexpr int kEfBounceShrapnel = 0x00001000;       // EF_BOUNCE_SHRAPNEL
constexpr int kDamageHeavyWeapClass = 0x00001000;   // DAMAGE_HEAVY_WEAP_CLASS (g_local.h:480 OJ, :518 MD)

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

// EvaluateTrajectory, TR_LINEAR (bg_misc.cpp:479-482 OJ, :282-285 MD): deltaTime = (atTime - trTime) * 0.001F; VectorMA.
void bahnBei(const KampfFlugBahn& b, int zeit, float aus[3]) {
    const float d = static_cast<float>(zeit - b.bahnZeit) * 0.001F;
    for (int k = 0; k < 3; ++k) { aus[k] = b.ort[k] + d * b.geschw[k]; }
}

// VectorNormalize2 (q_math.c:1175-1192): length = sqrtf, ilength = 1/length, sonst VectorClear.
float normiert(const float v[3], float aus[3]) {
    const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l != 0.0F) {
        const float il = 1.0F / l;
        for (int k = 0; k < 3; ++k) { aus[k] = v[k] * il; }
    } else {
        for (int k = 0; k < 3; ++k) { aus[k] = 0.0F; }
    }
    return l;
}

// Die Bahn, die nach dem Serverbild `zeit` gilt (die letzte mit abZeit <= zeit).
const KampfFlugBahn& bahnNach(const KampfFlug& f, int zeit) {
    const KampfFlugBahn* b = &f.bahnen.front();
    for (const KampfFlugBahn& x : f.bahnen) {
        if (x.abZeit > zeit) { break; }
        b = &x;
    }
    return *b;
}

int abwaertsAuf(int t, int raster) {   // floor(t / raster) * raster, auch fuer t < 0
    const int q = t / raster;
    return ((t % raster) != 0 && t < 0 ? q - 1 : q) * raster;
}

}  // namespace

KampfFlug kampfGeschossFlug(const KampfSchuss& k, const KampfFlugSpur& spur, const KampfFlugZiel& getroffen) {
    KampfFlug f;
    KampfFlugBahn b;
    b.abZeit = k.bahnZeit;
    b.bahnZeit = k.bahnZeit;
    for (int q = 0; q < 3; ++q) {
        b.ort[q] = k.ort[q];
        b.geschw[q] = k.geschw[q];
    }
    f.bahnen.push_back(b);
    if (k.bahn != kTrLinear) { return f; }   // TR_GRAVITY, rollende ... (Teil b4)
    // CreateMissile: currentOrigin = org (g_weapon.cpp:153 OJ, :173 MD)
    float cur[3] = {k.ort[0], k.ort[1], k.ort[2]};
    // gi.trace(..., ent->owner ? ent->owner->s.number : ent->s.number, ...) - nach G_BounceMissile ist owner NULL
    int ohne = k.besitzer;
    int abpraller = k.abpraller;
    int flags = k.flags;
    // G_RunFrame laeuft fuer das neue Geschoss im Bild des Abschusses noch einmal, wenn seine Nummer hinter der des Schuetzen liegt -
    // mit EvaluateTrajectory(level.time) = trBase, also einer Spur der Laenge 0, die nur trifft, wenn trBase in der Wand steckt
    // (startsolid). Das verhindert WP_TraceSetStart (g_weapon.cpp:91-122 OJ); welche Nummer G_Spawn vergibt, weiss die Vorschau nicht.
    // Die erste Bewegung ist in beiden Faellen die des naechsten Bilds.
    for (int zeit = k.bahnZeit + kKampfDenkMs;; zeit += kKampfDenkMs) {
        const KampfFlugBahn bahn = f.bahnen.back();
        float ziel[3];
        bahnBei(bahn, zeit, ziel);   // EvaluateTrajectory( &ent->s.pos, level.time, origin )
        KampfSpur tr;
        if (spur) {
            tr = spur(zeit, cur, k.mins, k.maxs, ziel, ohne, k.maske);
            ++f.spuren;
        } else {
            for (int q = 0; q < 3; ++q) { tr.endpos[q] = ziel[q]; }
        }
        for (int q = 0; q < 3; ++q) { cur[q] = tr.endpos[q]; }   // VectorCopy( tr.endpos, ent->currentOrigin )
        if (tr.startsolid) { tr.fraction = 0.0F; }
        // G_RunThink (g_missile.cpp:1431 OJ, :3715 MD): nextthink <= level.time -> thinkF_G_FreeEntity (CreateMissile), vor dem Einschlag
        if (k.lebtBis > 0 && k.lebtBis <= zeit) {
            f.ende = KampfFlugEnde::Lebenszeit;
            f.endeZeit = zeit;
            for (int q = 0; q < 3; ++q) { f.endeOrt[q] = cur[q]; }
            return f;
        }
        if (tr.fraction == 1.0F) { continue; }
        // "never explode or bounce on sky" (g_missile.cpp:1494-1498 OJ, :3773-3792 MD)
        if ((tr.flaechen & kSurfNoImpact) != 0U) {
            f.ende = KampfFlugEnde::OhneEinschlag;
            f.endeZeit = zeit;
            f.getroffen = tr.entity;
            for (int q = 0; q < 3; ++q) { f.endeOrt[q] = cur[q]; }
            return f;
        }
        // --- G_MissileImpact (g_missile.cpp:635-863 OJ, G_MissileImpactJKA :2822-3157 MD) ---
        if (tr.normale[0] == 0.0F && tr.normale[1] == 0.0F && tr.normale[2] == 0.0F) {
            // "model moved into missile in flight probably..."
            const float minus[3] = {-bahn.geschw[0], -bahn.geschw[1], -bahn.geschw[2]};
            (void)normiert(minus, tr.normale);
        }
        // other = &g_entities[trace->entityNum] - KAMPF b2b1: die Figuren (client, takedamage); die Welt und die Brush-Entities nehmen hier
        // keinen Schaden (func_breakable, misc_model_breakable ...: Teil c1). FL_SHIELDED setzen sonst nur misc_ion_cannon und die KI (offen).
        const KampfGetroffen z = (getroffen && tr.entity != kKampfSpurWelt && tr.entity != kKampfSpurKeine) ? getroffen(tr.entity, zeit) : KampfGetroffen{};
        const bool nimmtSchaden = z.takedamage;
        const bool kraftfeld = (tr.flaechen & kSurfForcefield) != 0U;
        const bool ohneSplash = k.splashSchaden == 0 && k.splashWeite == 0;
        bool abprall = (!nimmtSchaden && (flags & (kEfBounce | kEfBounceHalf)) != 0) ||
                       ((kraftfeld || z.geschirmt) && ohneSplash && k.waffe != "WP_NOGHRI_STICK");
        if ((k.dflags & kDamageHeavyWeapClass) != 0) { abprall = false; }   // "heavy class missiles generally never bounce"
        if (k.waffe == "WP_DEMP2") { abprall = false; }                       // (das Alt-Feuer der DEMP2: Teil b4)
        // Movie Duels prueft an Figuren noch G_IsBeskarDeflect / G_IsBobaDeflect (g_missile.cpp:2864-2949 MD) und vor G_MissileImpacted
        // WP_SaberMustBoltBlockJKAMode (:3046 MD, wp_saber.cpp:18206); OpenJK die Kaesten CONTENTS_LIGHTSABER in der Spur - alles Teil b3.
        if (z.client && z.ruestung && (k.dflags & kDamageHeavyWeapClass) == 0 && k.waffe != "WP_DEMP2") { f.offen = "b3: Ruestung"; }
        if (z.client && z.schwertAn && f.offen.empty()) { f.offen = "b3: Abwehr mit dem Schwert"; }
        const bool zweiter = !abprall && ((!nimmtSchaden && (flags & kEfBounceShrapnel) != 0) || (kraftfeld && ohneSplash));
        if (abprall || zweiter) {
            if (abprall) {
                if (abpraller != 0) {
                    if (--abpraller == 0) { flags &= ~(kEfBounce | kEfBounceHalf); }
                }
            } else {
                // die Welt ist kein Schwert (other->contents & CONTENTS_LIGHTSABER: Teil b3)
                if (--abpraller < 0) { flags &= ~kEfBounceShrapnel; }
            }
            // --- G_BounceMissile (g_missile.cpp:365-449 OJ, :1855-1939 MD) ---
            // hitTime = level.previousTime + ( level.time - level.previousTime ) * trace->fraction (int <- float)
            const int vorher = zeit - kKampfDenkMs;
            const int trefferZeit = static_cast<int>(static_cast<float>(vorher) + static_cast<float>(kKampfDenkMs) * tr.fraction);
            // EvaluateTrajectoryDelta, TR_LINEAR: trDelta
            const float dot = bahn.geschw[0] * tr.normale[0] + bahn.geschw[1] * tr.normale[1] + bahn.geschw[2] * tr.normale[2];
            KampfFlugBahn neu;
            neu.abZeit = zeit;
            for (int q = 0; q < 3; ++q) { neu.geschw[q] = bahn.geschw[q] + (-2.0F * dot) * tr.normale[q]; }
            // EF_BOUNCE_SHRAPNEL / EF_BOUNCE_HALF verkuerzen und halten an (Granaten, Splitter: Teil b4) - die Blaster haben sie nicht
            for (int q = 0; q < 3; ++q) {
                cur[q] = tr.endpos[q] + tr.normale[q];   // VectorAdd( trace->endpos, trace->plane.normal, ent->currentOrigin )
                neu.ort[q] = cur[q];
            }
            neu.bahnZeit = trefferZeit >= zeit ? zeit - 10 : trefferZeit - 10;
            f.bahnen.push_back(neu);
            ohne = kKampfSpurKeine;   // "now you can damage the guy you came from": owner = NULL
            // G_MissileBounceEffect
            KampfAbprall a;
            a.zeit = zeit;
            a.welt = tr.entity == kKampfSpurWelt;
            for (int q = 0; q < 3; ++q) {
                a.ende[q] = tr.endpos[q];
                a.ort[q] = cur[q];
                a.normale[q] = tr.normale[q];
            }
            f.abpraller.push_back(a);
            continue;
        }
        // G_MissileImpacted (g_missile.cpp:501-633 OJ, :2073-2297 MD): other->takedamage && other->client -> EV_MISSILE_HIT, sonst
        // EV_MISSILE_MISS (g_missile.cpp:565-574 OJ, :2231-2241 MD); pos1 = normal, G_SetOrigin(impact_pos). Den Schaden (G_Damage) rechnet
        // Teil c1.
        f.ende = z.takedamage && z.client ? KampfFlugEnde::Treffer : KampfFlugEnde::Einschlag;
        f.endeZeit = zeit;
        f.getroffen = tr.entity;
        for (int q = 0; q < 3; ++q) {
            f.endeOrt[q] = tr.endpos[q];
            f.normale[q] = tr.normale[q];
        }
        // KAMPF c1: die erste G2-Kollision dieser Spur (der Trefferort fuer G_Damage, g_missile.cpp:1392-1410 OJ)
        f.flaeche = tr.flaeche;
        for (int q = 0; q < 3; ++q) { f.g2Punkt[q] = tr.g2Punkt[q]; }
        return f;
    }
}

KampfFlugBild kampfGeschossBild(const KampfFlug& f, int cgZeit) {
    KampfFlugBild bild;
    if (f.bahnen.empty()) { return bild; }
    const int abschuss = f.bahnen.front().abZeit;
    const int schnapp = abwaertsAuf(cgZeit, kKampfDenkMs);   // cg.snap->serverTime
    if (schnapp < abschuss) { return bild; }                  // im Schnappschuss erst ab dem Bild des Abschusses
    const bool geendet = f.ende != KampfFlugEnde::Fliegt;
    if (geendet && schnapp >= f.endeZeit) { return bild; }   // ET_GENERAL (Einschlag) bzw. fort (G_FreeEntity)
    const int naechstes = schnapp + kKampfDenkMs;              // der lebende Zustand: nach diesem Serverbild
    int trZeit = 0;
    float delta[3]{};
    if (geendet && naechstes >= f.endeZeit) {
        // CG_Missile: "if (!cent->gent->inuse) return" - nach G_MissileImpacted (EV_MISSILE_MISS wie KAMPF b2b1 EV_MISSILE_HIT) lebt es noch
        if (f.ende != KampfFlugEnde::Einschlag && f.ende != KampfFlugEnde::Treffer) { return bild; }
        // G_SetOrigin: TR_STATIONARY -> lerpOrigin = currentOrigin; trTime 0, trDelta 0 -> forward aus cent->currentState (cg.snap)
        for (int q = 0; q < 3; ++q) { bild.ort[q] = f.endeOrt[q]; }
        const KampfFlugBahn& s = bahnNach(f, schnapp);
        for (int q = 0; q < 3; ++q) { delta[q] = s.geschw[q]; }
        trZeit = 0;
    } else {
        const KampfFlugBahn& b = bahnNach(f, naechstes);
        bahnBei(b, cgZeit, bild.ort);   // EvaluateTrajectory( posData, cg.time, cent->lerpOrigin )
        for (int q = 0; q < 3; ++q) { delta[q] = b.geschw[q]; }
        trZeit = b.bahnZeit;
    }
    bild.sichtbar = true;
    // FX_BlasterProjectileThink: VectorNormalize2( cent->gent->s.pos.trDelta ) bzw. ( cent->currentState.pos.trDelta ), sonst (0, 0, 1)
    if (normiert(delta, bild.vorn) == 0.0F) {
        const KampfFlugBahn& s = bahnNach(f, schnapp);
        if (normiert(s.geschw, bild.vorn) == 0.0F) {
            bild.vorn[0] = 0.0F;
            bild.vorn[1] = 0.0F;
            bild.vorn[2] = 1.0F;
        }
    }
    // "hack the scale of the forward vector if we were just fired or bounced"
    int dif = cgZeit - trZeit;
    if (dif < 75) {
        if (dif < 0) { dif = 0; }
        const float skala = static_cast<float>(dif) / 75.0F * 0.95F + 0.05F;
        for (float& v : bild.vorn) { v *= skala; }
    }
    return bild;
}

int kampfEreignisBild(int serverZeit) noexcept {
    const int unten = abwaertsAuf(serverZeit, kKampfClientMs);
    return unten == serverZeit ? unten : unten + kKampfClientMs;
}

std::string kampfFlugEffekt(const std::string& funktion, bool besitzerNpc, bool movieDuels) {
    const std::string f = klein(funktion);
    // FX_BlasterProjectileThink, FX_BlasterAltFireThink (FX_Blaster.cpp:37-90 OJ und MD): NPC -> "blaster/NPCshot", sonst
    // cgs.effects.blasterShotEffect = "blaster/shot" (cg_weapons.cpp:401 OJ, :932 MD)
    if (f == "blaster_func" || f == "blaster_alt_func") { return besitzerNpc ? "blaster/NPCshot" : "blaster/shot"; }
    // FX_CloneProjectileThink, FX_CloneAltFireThink (FX_Clone.cpp:37-122 MD): cgs.effects.cloneShotEffect = "clone/projectile"
    // (cg_weapons.cpp:971 MD), fuer jeden Besitzer
    if (movieDuels && (f == "clone_func" || f == "clone_alt_func")) { return "clone/projectile"; }
    return {};
}

std::string kampfWandEffekt(const std::string& waffe, bool alt, bool movieDuels) {
    // FX_BlasterWeaponHitWall: cgs.effects.blasterWallImpactEffect = "blaster/wall_impact" (FX_Blaster.cpp:96-99, cg_weapons.cpp:404 OJ,
    // :934 MD); FX_CloneWeaponHitWall: cgs.effects.cloneWallImpactEffect = "clone/wall_impact" (FX_Clone.cpp:131-134, cg_weapons.cpp:972 MD)
    if (waffe == "WP_BLASTER") { return "blaster/wall_impact"; }   // cg_weapons.cpp:2943-2945 OJ, :5877-5879 MD
    if (!movieDuels) { return {}; }
    // cg_weapons.cpp:6000-6038 MD
    if (waffe == "WP_BATTLEDROID" || waffe == "WP_THEFIRSTORDER" || waffe == "WP_REBELBLASTER" || waffe == "WP_REBELRIFLE" || waffe == "WP_JANGO" ||
        waffe == "WP_DUAL_PISTOL" || waffe == "WP_DROIDEKA" || waffe == "WP_BOBA") {
        return "blaster/wall_impact";
    }
    if (waffe == "WP_CLONECARBINE" || waffe == "WP_CLONERIFLE" || waffe == "WP_CLONECOMMANDO" || waffe == "WP_Z6_ROTARY_CANNON" ||
        waffe == "WP_WRIST_BLASTER") {
        return "clone/wall_impact";
    }
    // cg_weapons.cpp:6058-6074 MD: das Alt-Feuer der Klonpistolen spielt FX_CloneAltHitWall (Teil b4)
    if ((waffe == "WP_CLONEPISTOL" || waffe == "WP_DUAL_CLONEPISTOL") && !alt) { return "clone/wall_impact"; }
    return {};
}

std::string kampfAbprallEffekt(const std::string& waffe, bool movieDuels) {
    // g_missile.cpp:60-64 OJ, :133-142 MD (die Bowcaster spielt eigene Effekte: Teil b4)
    if (waffe == "WP_BLASTER" || waffe == "WP_BRYAR_PISTOL" || waffe == "WP_BLASTER_PISTOL") { return "blaster/deflect"; }
    if (movieDuels && (waffe == "WP_SBD_BLASTER" || waffe == "WP_DUAL_PISTOL" || waffe == "WP_DUAL_CLONEPISTOL" || waffe == "WP_DROIDEKA" ||
                       waffe == "WP_JAWA")) {
        return "blaster/deflect";
    }
    return {};
}

std::string kampfKoerperEffekt(const std::string& waffe, bool alt, bool movieDuels) {
    // FX_BlasterWeaponHitPlayer: PlayEffect( cgs.effects.blasterFleshImpactEffect = "blaster/flesh_impact" ) (FX_Blaster.cpp:106-116,
    // cg_weapons.cpp:405 OJ; FX_Blaster.cpp:106-127, cg_weapons.cpp:935 MD); FX_CloneWeaponHitPlayer: cgs.effects.cloneFleshImpactEffect =
    // "clone/flesh_impact" (FX_Clone.cpp:141-162, cg_weapons.cpp:973 MD). Die Brandmarke am Koerper davor (CG_AddGhoul2Mark) zeichnet die
    // Vorschau nicht (offen).
    if (waffe == "WP_BLASTER") { return "blaster/flesh_impact"; }   // cg_weapons.cpp:3080-3082 OJ, :6130-6132 MD
    if (!movieDuels) { return {}; }
    // cg_weapons.cpp:6246-6295 MD
    if (waffe == "WP_BATTLEDROID" || waffe == "WP_THEFIRSTORDER" || waffe == "WP_REBELBLASTER" || waffe == "WP_REBELRIFLE" || waffe == "WP_JANGO" ||
        waffe == "WP_DUAL_PISTOL" || waffe == "WP_DROIDEKA" || waffe == "WP_BOBA") {
        return "blaster/flesh_impact";
    }
    if (waffe == "WP_CLONECARBINE" || waffe == "WP_CLONERIFLE" || waffe == "WP_CLONECOMMANDO" || waffe == "WP_Z6_ROTARY_CANNON" ||
        waffe == "WP_WRIST_BLASTER") {
        return "clone/flesh_impact";
    }
    // cg_weapons.cpp:6297-6307 MD: das Alt-Feuer der Klonpistolen spielt FX_CloneAltHitPlayer (Teil b4)
    if ((waffe == "WP_CLONEPISTOL" || waffe == "WP_DUAL_CLONEPISTOL") && !alt) { return "clone/flesh_impact"; }
    return {};
}

bool kampfB2bAn() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_B2B");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}

// --- KAMPF c1 ----------------------------------------------------------------------------------------------------------------------
KampfTeamRegel kampfTeamRegel(const KampfTeamLage& l, bool movieDuels) {
    constexpr int kTeamFree = 0;
    constexpr int kTeamPlayer = 1;
    constexpr int kDamageRadius = 0x00000001;      // DAMAGE_RADIUS (g_local.h)
    constexpr int kDamageIgnoreTeam = 0x00000400;  // DAMAGE_IGNORE_TEAM
    KampfTeamRegel r;
    // "else if ( attacker->s.number >= MAX_CLIENTS//an NPC fired && targ->client && attacker->client && targ->client->playerTeam ==
    // attacker->client->playerTeam ) knockback = 0" (g_combat.cpp:6017-6023 OJ, :9521-9528 MD) - im Einzelspieler ist MAX_CLIENTS 1
    r.knockbackNull = !l.angreiferSpieler && l.zielTeam == l.angreiferTeam;
    // "//two clients" (g_combat.cpp:6526-6660 OJ, :10220-10410 MD); player->client->ps.viewEntity steht in der Zwischensequenz auf 0
    const bool gegner = l.zielTeam != l.angreiferTeam || (movieDuels && l.zielTeam == kKampfTeamSolo) ||
                        (l.zielSpieler && l.zielTeam == kTeamFree) || (l.angreiferSpieler && l.angreiferTeam == kTeamFree);
    if (gegner) {
        r.folge = KampfTeamFolge::Gegner;
        return r;
    }
    // OpenJK: "else if ( targTeam == TEAM_PLAYER )" (:6588); Movie Duels: "else if (targ_team == TEAM_PLAYER && targ->s.number == 0 ||
    // targ_team == TEAM_PLAYER && attacker == player || targ_team == TEAM_SOLO)" (:10305-10306)
    const bool verbuendet = movieDuels ? (l.zielTeam == kTeamPlayer && (l.zielSpieler || l.angreiferSpieler)) || l.zielTeam == kKampfTeamSolo
                                       : l.zielTeam == kTeamPlayer;
    if (!verbuendet) {
        r.folge = KampfTeamFolge::Nichts;
        return r;
    }
    r.folge = KampfTeamFolge::Verbuendet;
    if (l.zielSpieler) {
        // "if ( attacker->enemy != targ && attacker != targ ) {//an NPC shot the player by accident takeDamage = qfalse"
        r.nimmtSchaden = l.angreiferFeindIstZiel;
    } else if ((l.dflags & kDamageRadius) != 0 && (l.dflags & kDamageIgnoreTeam) == 0) {
        r.nimmtSchaden = false;   // "An NPC got hit by player and this is during combat or it was slash damage"
    }
    return r;
}

int kampfOrtSchaden(const float punkt[3], const float figur[3], float minsZ, float maxsZ, float gier, int take) {
    // G_LocationDamage (g_combat.cpp:7903-8035 MD); LOCATION_* (bg_public.h:938-953 MD)
    constexpr int kHead = 0x1;
    constexpr int kFace = 0x2;
    constexpr int kShoulder = 0x4;
    constexpr int kChest = 0x8;
    constexpr int kStomach = 0x10;
    constexpr int kGroin = 0x20;
    constexpr int kLeg = 0x40;
    constexpr int kFoot = 0x80;
    constexpr int kLeft = 0x100;
    constexpr int kRight = 0x200;
    constexpr int kFront = 0x400;
    constexpr int kBack = 0x800;
    if (take == 0) { return 0; }
    // "const int client_feet_z = targ->currentOrigin[2] + targ->mins[2];" usw. - float nach int abgeschnitten
    const int clientFeetZ = static_cast<int>(figur[2] + minsZ);
    const int clientHeight = static_cast<int>(maxsZ - minsZ);
    const int bulletHeight = static_cast<int>(punkt[2] - static_cast<float>(clientFeetZ));
    const float weg[3] = {figur[0] - punkt[0], figur[1] - punkt[1], figur[2] - punkt[2]};
    // vectoangles (q_math.c:641-676 MD): nur YAW
    float yaw = 0.0F;
    if (!(weg[1] == 0.0F && weg[0] == 0.0F)) {
        constexpr float kPi = 3.14159265358979323846F;   // M_PI (q_math.h:39)
        if (weg[0] != 0.0F) {
            yaw = std::atan2(weg[1], weg[0]) * 180.0F / kPi;
        } else if (weg[1] > 0.0F) {
            yaw = 90.0F;
        } else {
            yaw = 270.0F;
        }
        if (yaw < 0.0F) { yaw += 360.0F; }
    }
    const int clientRotation = static_cast<int>(gier);
    const int bulletRotation = static_cast<int>(yaw);
    int impactRotation = std::abs(clientRotation - bulletRotation);
    impactRotation += 45;
    impactRotation = impactRotation % 360;
    int ort = 0;
    if (impactRotation < 90) {
        ort = kBack;
    } else if (impactRotation < 180) {
        ort = kRight;
    } else if (impactRotation < 270) {
        ort = kFront;
    } else if (impactRotation < 360) {
        ort = kLeft;
    }
    if (bulletHeight > clientHeight - 2) {
        ort |= kHead;
    } else if (bulletHeight > clientHeight - 8) {
        ort |= kFace;
    } else if (bulletHeight > clientHeight - 10) {
        ort |= kShoulder;
    } else if (bulletHeight > clientHeight - 16) {
        ort |= kChest;
    } else if (bulletHeight > clientHeight - 26) {
        ort |= kStomach;
    } else if (bulletHeight > clientHeight - 29) {
        ort |= kGroin;
    } else if (bulletHeight < 4) {
        ort |= kFoot;
    } else {
        ort |= kLeg;
    }
    // "if (g_gundismemberment->integer > 0)" - Vorgabe 1; "take *= 1.8f" rechnet in float und schneidet ab
    const auto mal = [&take](float f) { take = static_cast<int>(static_cast<float>(take) * f); };
    switch (ort & ~(kBack | kLeft | kRight | kFront)) {
        case kHead: mal(1.8F); break;
        case kFace: mal((ort & kFront) != 0 ? 2.0F : 1.6F); break;
        case kShoulder: mal((ort & (kFront | kBack)) != 0 ? 1.1F : 1.0F); break;
        case kChest: mal((ort & (kFront | kBack)) != 0 ? 1.2F : 1.1F); break;
        case kStomach: mal(1.1F); break;
        case kGroin:
            if ((ort & kFront) != 0) { mal(1.1F); }
            break;
        case kLeg: mal(0.8F); break;
        case kFoot: mal(0.7F); break;
        default: break;
    }
    return take;
}

bool kampfNichtZerlegbar(const std::string& klasse) {
    // NPC_IsNotDismemberable (g_combat.cpp:8694-8727 MD)
    static const char* const liste[] = {
        "CLASS_ATST",   "CLASS_HOWLER", "CLASS_RANCOR", "CLASS_SAND_CREATURE", "CLASS_WAMPA",          "CLASS_INTERROGATOR",   "CLASS_MARK1",
        "CLASS_MARK2",  "CLASS_GALAKMECH", "CLASS_MINEMONSTER", "CLASS_MOUSE", "CLASS_PROBE",         "CLASS_R2D2",           "CLASS_R5D2",
        "CLASS_REMOTE", "CLASS_SEEKER", "CLASS_SENTRY", "CLASS_ROCKETTROOPER", "CLASS_ASSASSIN_DROID", "CLASS_HAZARD_TROOPER", "CLASS_VEHICLE",
        "CLASS_DROIDEKA", "CLASS_SBD",  "CLASS_PROJECTION"};
    std::string k = klasse;
    for (char& c : k) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
    for (const char* n : liste) {
        if (k == n) { return true; }
    }
    return false;
}

bool kampfMdTrefferSchmerzGesperrt(const std::string& beine, int beineTimer, const std::string& torso) {
    return kampf_md::trefferSchmerzGesperrt(beine, beineTimer, torso);
}
bool kampfMdHockAnim(const std::string& beine) { return kampf_md::hockAnim(beine); }
bool kampfMdRadAnim(const std::string& beine) { return kampf_md::radAnim(beine); }

bool kampfC1An() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_C1");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}

bool kampfC2An() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_C2");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}

bool kampfB2An() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_B2");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}

}  // namespace bhed
