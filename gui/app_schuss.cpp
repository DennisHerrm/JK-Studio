// app_schuss.cpp - KAMPF b1 (22.11.2026): Schuesse in Zwischensequenzen wie im Spiel - was cgame aus einem Abschuss macht.
//
// Den Abschuss rechnet der Plan der Figur (bhed/kampf.h): WeaponThink/ShootThink, PM_Weapon und ClientEvents -> FireWeapon ->
// WP_Fire<Waffe> -> CreateMissile, aus der Spielquelle geschnitten. Je EV_FIRE_WEAPON / EV_ALT_FIRE steht ein KampfPlan::Abschuss mit den
// Geschossen, die FireWeapon schuf. cgame macht daraus:
//
//   * den Muendungsblitz: CG_FireWeapon setzt muzzleFlashTime und altFire (cg_weapons.cpp:2743 OJ, :5685 MD), CG_Player spielt im
//     naechsten Bild mMuzzleEffect bzw. mAltMuzzleEffect der weapons.dat (cg_players.cpp:7740-7783 OJ, :18080-18141 MD).
//       OpenJK: fuer einen NPC fest an renderInfo.muzzlePoint / muzzleDir dieses Bilds; die Klangprimitive des Effekts spielt
//               FxScheduler am Ort (CHAN_AUTO bzw. CHAN_LESS_ATTEN).
//       Movie Duels: fest an der Muendung nur fuer die Pistolen und die Droideka; jede andere Waffe ueber PlayEffect( effect, clientNum )
//               (FxScheduler.cpp:844 MD) - FX_RELATIVE: jedes Teilchen haengt in jedem Bild an der AKTUELLEN Muendung
//               (FxPrimitives.cpp:166-215, GetOrigin/GetDir :61-85), der Klang laeuft auf der Figur in CHAN_WEAPON (:1047-1058).
//     Der Klang des Schusses ist die Klangprimitive dieses Effekts (blaster/muzzle_flash.efx: sound/weapons/blaster/fire.wav).
//   * das Geschoss (KAMPF b2a): der Server laesst es in jedem Serverbild fliegen (G_RunMissile gegen die Welt und die Entities ohne
//     Figuren, Einschlag, Abprall an SURF_FORCEFIELD - bhed/kampf.h kampfGeschossFlug); cgame zeichnet es in JEDEM Clientbild
//     (CG_Missile -> die Denkfunktion aus funcs[] nach missileFuncName der weapons.dat, z. B. FX_BlasterProjectileThink: "blaster/NPCshot"
//     fuer NPCs) am lebenden Zustand (kampfGeschossBild), in den ersten 75 ms nach trTime mit kuerzerer Richtung. Jede dieser Kopien lebt
//     ihre Lebensdauer (Line ohne life: 50 ms) - im Spiel stehen also bis zu sieben Kopien hintereinander.
//   * der Einschlag (KAMPF b2a): EV_MISSILE_MISS im Serverbild des Treffers, cgame sieht es im ersten Clientbild ab dort
//     (kampfEreignisBild) und spielt CG_MissileHitWall (blaster/wall_impact, clone/wall_impact) an impact_pos entlang pos1 - samt
//     Klang (cullrange) und Brandmarke (MARK_TOTAL_TIME). BHED_KAMPF_B2=0: wie b1 (Spur gegen die gezeichnete Welt, Effekt ueber den
//     Vorsatz des Muendungsblitzes - die E5 flog unsichtbar).
#include "app_internal.h"

#include "bhed/kampf.h"
#include "bhed/regelwerk.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bhed::gui {

namespace {

constexpr double kClientMs = 8.0;               // com_maxfps 125 (wie app_macht.cpp)
constexpr double kBlitzFensterMs = 300.0;       // so lange zeigt ein Muendungsblitz noch Teilchen (muzzle_flash.efx: life bis 100)
constexpr double kEinschlagFensterMs = 400.0;   // nur noch BHED_KAMPF_B2=0 (wie b1)

std::string gross(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
    return s;
}

// ps.weapon der Figur zur Zeit ms (SET_WEAPON, sonst die der .npc) - CG_FireWeapon nimmt cent->currentState.weapon.
std::string waffeBei(const Actor& a, double ms) {
    const ActorState st = a.at(ms);
    return gross(st.waffe.empty() ? a.startWaffe : st.waffe);
}

// cg_players.cpp:7743-7756 OJ / :18083-18098 MD: mMuzzleEffect, bei altFire mAltMuzzleEffect, wenn die weapons.dat einen nennt.
std::string muendungsName(const std::string& waffe, bool alt) {
    const auto it = g_app->weaponMap.find(waffe);
    if (it == g_app->weaponMap.end()) { return ""; }
    if (alt && !it->second.altMuzzleEffect.empty()) { return it->second.altMuzzleEffect; }
    return it->second.muzzleEffect;
}

// Movie Duels spielt den Blitz fest an der Muendung nur fuer diese Waffen (cg_players.cpp:18099-18137 MD); die Doppelpistole nur mit
// den Flags der Doppelwaffen, die die Vorschau nicht fuehrt (OFFEN, Teil b4).
bool mdFesteMuendung(const std::string& w) {
    return w == "WP_BLASTER_PISTOL" || w == "WP_REBELBLASTER" || w == "WP_REY" || w == "WP_JANGO" || w == "WP_CLONEPISTOL" ||
           w == "WP_DUAL_CLONEPISTOL" || w == "WP_DROIDEKA";
}

// Der Stand der Szene (wie app_macht.cpp, B27): die Plaene je Figur als weak_ptr - ein neuer Plan verwirft die gemerkten Muendungen.
struct Merker {
    std::vector<std::weak_ptr<const KampfPlan>> plaene;
    bool gesetzt = false;
};
bool szeneNeu(Merker& m) {
    const std::vector<Actor>& as = g_app->scene.actors;
    bool neu = !m.gesetzt || m.plaene.size() != as.size();
    for (std::size_t i = 0; i < as.size() && !neu; ++i) { neu = m.plaene[i].lock() != as[i].kampf; }
    if (!neu) { return false; }
    m.gesetzt = true;
    m.plaene.clear();
    for (const Actor& a : as) { m.plaene.emplace_back(a.kampf); }
    return true;
}
Merker g_merker;

// renderInfo.muzzlePoint / muzzleDir je Figur und Clientbild (das Skelett ist teuer; ein Teilchen fragt in jedem Bild).
struct Muendung {
    bool ok = false;
    float ort[3]{};
    float richtung[3]{1.0F, 0.0F, 0.0F};
};
std::map<std::size_t, std::map<long long, Muendung>>& speicher() {
    static auto* m = new std::map<std::size_t, std::map<long long, Muendung>>;
    return *m;
}
Muendung muendungBei(std::size_t ai, double ms) {
    auto& je = speicher()[ai];
    const auto k = static_cast<long long>(std::floor(ms / kClientMs));
    if (const auto it = je.find(k); it != je.end()) { return it->second; }
    Muendung m;
    if (ai < g_app->scene.actors.size() && ai < g_app->actorAssets.size() && g_app->actorAssets[ai]) {
        m.ok = figurMuendungLage(g_app->scene.actors[ai], *g_app->actorAssets[ai], static_cast<double>(k) * kClientMs, m.ort, m.richtung);
    }
    if (je.size() > 4096) { je.erase(je.begin(), std::next(je.begin(), 2048)); }
    je.emplace(k, m);
    return m;
}

unsigned saatVon(std::size_t ai, std::size_t n, std::size_t g) {
    std::uint64_t h = 0xD1B54A32D192ED03ULL ^ (static_cast<std::uint64_t>(ai) * 0x9E3779B97F4A7C15ULL);
    h ^= (static_cast<std::uint64_t>(n) << 8) * 0xBF58476D1CE4E5B9ULL + static_cast<std::uint64_t>(g);
    h ^= h >> 29;
    return static_cast<unsigned>(h) | 1U;
}

const KampfPlan* schussPlan(std::size_t ai) {
    if (!kampfSchussAn() || ai >= g_app->scene.actors.size()) { return nullptr; }
    const Actor& a = g_app->scene.actors[ai];
    return (a.kampf && !a.kampf->abschuesse.empty()) ? a.kampf.get() : nullptr;
}

// --- KAMPF b2a: die Fluege ----------------------------------------------------------------------------------------------------------
// gi.trace von G_RunMissile (gui/app_view3d_spiel.inc schussSpurBei) als KampfSpur.
KampfSpur ausSchussSpur(const SchussSpur& t) {
    KampfSpur k;
    k.fraction = t.fraction;
    k.startsolid = t.startsolid;
    k.allsolid = t.allsolid;
    for (int q = 0; q < 3; ++q) {
        k.endpos[q] = t.endpos[q];
        k.normale[q] = t.normale[q];
    }
    k.flaechen = t.flaechenFlags;
    k.entity = t.entity == kSchussWelt ? kKampfSpurWelt : t.entity == kSchussKeine ? kKampfSpurKeine : t.entity;
    // KAMPF c1: G2CollisionMap[0] (der Trefferort)
    k.flaeche = t.flaeche;
    for (int q = 0; q < 3; ++q) { k.g2Punkt[q] = t.g2Punkt[q]; }
    return k;
}
// b2a (und BHED_KAMPF_B2B=0): ohne die Figuren
KampfSpur geschossSpur(int zeit, const float* von, const float* mins, const float* maxs, const float* bis, int, int) {
    return ausSchussSpur(geschossSpurOhneFiguren(static_cast<double>(zeit), von, mins, maxs, bis));
}
// KAMPF b2b1: was G_MissileImpact an einer getroffenen Figur liest (bhed/kampf.h KampfGetroffen). Brush-Entities, Fallen, Modelle und
// Geschuetze nehmen hier keinen Schaden an (func_breakable und andere: Teil c1) - fuer ein Geschoss ohne EF_BOUNCE aendert takedamage dort
// nichts (EV_MISSILE_MISS, weil kein client).
KampfGetroffen geschossZiel(int entity, int zeit) {
    KampfGetroffen z;
    if (entity < kSchussFigur) { return z; }
    const auto ai = static_cast<std::size_t>(entity - kSchussFigur);
    if (ai >= g_app->scene.actors.size()) { return z; }
    const Actor& a = g_app->scene.actors[ai];
    const ActorState st = a.at(static_cast<double>(zeit));
    z.client = true;
    // NPC_Begin: takedamage = qtrue (NPC_spawn.cpp:1134 OJ, :1889 MD), ClientSpawn ebenso (g_client.cpp:2226 OJ, :3674 MD); kein Skriptbefehl
    // aendert es (SET_INVINCIBLE ist FL_GODMODE), und player_die laesst es stehen (g_combat.cpp:4111-4113 OJ: "no gibbing" auskommentiert)
    z.takedamage = true;
    z.npc = !a.echterSpieler;
    // Movie Duels: CLASS_OBJECT bekommt FL_SHIELDED ("reflect normal shots", NPC_SetMiscDefaultData NPC_spawn.cpp:364-370 MD); die KI
    // setzt es fuer weitere Klassen (AI_Sentry, AI_Mark2, AI_AssassinDroid, AI_GalakMech - offen, nicht im Kinomodus)
    const std::string klasse = gross(a.klasse);
    z.geschirmt = regelwerkMovieDuels() && klasse == "CLASS_OBJECT";
    // Die Abwehr mit dem Schwert (Teil b3): ps.weapon WP_SABER mit brennender Klinge
    z.schwertAn = st.saberActive && waffeBei(a, static_cast<double>(zeit)) == "WP_SABER";
    // Movie Duels: FL_BOBAFETT (CLASS_BOBAFETT mit NPC_type boba_fett, NPC_spawn.cpp:351-363 MD) - die Ruestung ist Teil b3 (FL_DINDJARIN
    // haengt an charBeskar aus der .npc, NPC_stats.cpp:4178 MD, das die Vorschau nicht liest - offen)
    std::string typ = a.npcType;
    for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    z.ruestung = regelwerkMovieDuels() && klasse == "CLASS_BOBAFETT" && typ == "boba_fett";
    return z;
}
// Die Fluege je Figur, gerechnet, wenn sie zum ersten Mal gebraucht werden; ein neuer Plan der Figur oder neue Hindernisse
// (fallenWeltBauen) verwerfen sie. Rein aus der Zeit: dasselbe Geschoss fliegt beim Spulen und Springen gleich.
struct FlugSpeicher {
    std::weak_ptr<const KampfPlan> plan;
    std::uint64_t stand = 0;
    std::map<std::pair<std::size_t, std::size_t>, KampfFlug> fluege;
};
// KAMPF b2b1: die Spur sieht die Figuren in ihrer Haltung (Netz) - ein neuer Plan IRGENDEINER Figur (auch die Kopplung der Schwertkaempfer
// in gui/app_saber.cpp veroeffentlicht so) verwirft alle Fluege.
Merker g_flugMerker;
}  // namespace

KampfFlug schussFlugRechnen(std::size_t ai, const KampfSchuss& k, bool immer) {
    if (!kampfB2bAn() && !immer) { return kampfGeschossFlug(k, geschossSpur); }
    // gi.trace( ..., ent->owner ? ent->owner->s.number : ent->s.number, ... ): der Schuetze, nach G_BounceMissile keiner
    const int selbst = static_cast<int>(ai);
    return kampfGeschossFlug(
        k,
        [selbst](int zeit, const float* von, const float* mins, const float* maxs, const float* bis, int ohne, int) {
            return ausSchussSpur(geschossSpurMitFiguren(static_cast<double>(zeit), von, mins, maxs, bis, ohne == kKampfSpurKeine ? -1 : selbst, true));
        },
        geschossZiel);
}

namespace {

std::vector<FlugSpeicher>& flugSpeicher() {
    static auto* v = new std::vector<FlugSpeicher>;
    return *v;
}
const KampfFlug& flugBei(std::size_t ai, std::size_t n, std::size_t g) {
    const Actor& a = g_app->scene.actors[ai];
    std::vector<FlugSpeicher>& alle = flugSpeicher();
    if (alle.size() < g_app->scene.actors.size()) { alle.resize(g_app->scene.actors.size()); }
    if (kampfB2bAn() && szeneNeu(g_flugMerker)) {
        for (FlugSpeicher& x : alle) { x.fluege.clear(); }
    }
    FlugSpeicher& fs = alle[ai];
    const std::uint64_t stand = geschossSpurStand();
    if (fs.plan.lock() != a.kampf || fs.stand != stand) {
        fs.fluege.clear();
        fs.plan = a.kampf;
        fs.stand = stand;
    }
    const auto [it, neu] = fs.fluege.try_emplace(std::make_pair(n, g));
    if (neu) { it->second = schussFlugRechnen(ai, a.kampf->abschuesse[n].geschosse[g]); }
    return it->second;
}
// Wie lange ein Effekt samt seinen Folgeeffekten hoechstens etwas zeigt - so lange muss seine Instanz in der Liste stehen, denn
// effectFollowUpsAt rechnet die Folgen aus ihr: effektLaengsteMs (Decal: MARK_TOTAL_TIME), dazu je Primitiv Verzoegerung und Leben
// plus die Folgen (playFx, deathFx, impactFx, emitFx).
double gesamtMs(const efx::Effect& e, int tiefe = 0) {
    static auto* merk = new std::map<const efx::Effect*, double>;
    if (const auto it = merk->find(&e); it != merk->end()) { return it->second; }
    double l = effektLaengsteMs(e);
    if (tiefe < kMaxFolgeTiefe) {
        for (const efx::Primitive& pr : e.primitives) {
            const double vor = static_cast<double>(std::max(pr.delay.min, pr.delay.max)) +
                               static_cast<double>(pr.life.set ? std::max(pr.life.min, pr.life.max) : 50.0F);
            for (const std::vector<std::string>* namen : {&pr.playFx, &pr.deathFx, &pr.impactFx, &pr.emitFx}) {
                for (const std::string& name : *namen) {
                    if (const efx::Effect* k = effectByName(name)) { l = std::max(l, vor + gesamtMs(*k, tiefe + 1)); }
                }
            }
        }
    }
    (*merk)[&e] = l;
    return l;
}
const efx::Effect* wandEffekt(const KampfSchuss& k) { return effectByName(kampfWandEffekt(k.waffe, k.alt, regelwerkMovieDuels())); }
const efx::Effect* koerperEffekt(const KampfSchuss& k) { return effectByName(kampfKoerperEffekt(k.waffe, k.alt, regelwerkMovieDuels())); }
// Der Effekt des Endes: EV_MISSILE_MISS -> CG_MissileHitWall, EV_MISSILE_HIT -> CG_MissileHitPlayer (KAMPF b2b1); sonst keiner.
const efx::Effect* endeEffekt(const KampfFlug& f, const KampfSchuss& k) {
    if (f.ende == KampfFlugEnde::Einschlag) { return wandEffekt(k); }
    if (f.ende == KampfFlugEnde::Treffer) { return koerperEffekt(k); }
    return nullptr;
}
const efx::Effect* abprallEffekt(const KampfSchuss& k) { return effectByName(kampfAbprallEffekt(k.waffe, regelwerkMovieDuels())); }
// MakeNormalVectors (q_math.c:1292-1305): right, VectorNormalize( right ), CrossProduct( right, forward, up ).
void normalVektoren(const float vorn[3], float rechts[3]) {
    rechts[1] = -vorn[0];
    rechts[2] = vorn[1];
    rechts[0] = vorn[2];
    const float d = rechts[0] * vorn[0] + rechts[1] * vorn[1] + rechts[2] * vorn[2];
    for (int q = 0; q < 3; ++q) { rechts[q] -= d * vorn[q]; }
    const float l = std::sqrt(rechts[0] * rechts[0] + rechts[1] * rechts[1] + rechts[2] * rechts[2]);
    if (l != 0.0F) {
        const float il = 1.0F / l;
        for (int q = 0; q < 3; ++q) { rechts[q] *= il; }
    }
}

// Ein Geschoss wie in b1 (BHED_KAMPF_B2=0, Rot): die Spur gegen die gezeichnete Welt, Effekte ueber den Vorsatz des Muendungsblitzes.
void geschossWieB1(std::size_t ai, std::size_t n, std::size_t g, const KampfSchuss& k, double nowMs, std::vector<EffectInstance>& out) {
    if (nowMs > static_cast<double>(k.lebtBis) + kEinschlagFensterMs) { return; }
    const float len = std::sqrt(k.geschw[0] * k.geschw[0] + k.geschw[1] * k.geschw[1] + k.geschw[2] * k.geschw[2]);
    if (len <= 0.0F) { return; }
    const WeaponFx fx = weaponFxFor(k.waffe);
    if (fx.shot == nullptr && fx.impact == nullptr) { return; }
    const float vorn[3] = {k.geschw[0] / len, k.geschw[1] / len, k.geschw[2] / len};
    const double lebMs = static_cast<double>(k.lebtBis - k.bahnZeit);
    float ende[3];
    for (int i = 0; i < 3; ++i) { ende[i] = k.ort[i] + k.geschw[i] * static_cast<float>(lebMs / 1000.0); }
    double flugMs = lebMs;
    bool trifft = false;
    float treffer[3] = {ende[0], ende[1], ende[2]};
    if (!g_app->geo.empty()) {
        const TraceTreffer t = traceRay(g_app->geo, k.ort, ende);
        if (t.hit) {
            trifft = true;
            flugMs = lebMs * static_cast<double>(t.fraction);
            for (int i = 0; i < 3; ++i) { treffer[i] = t.point[i] + t.normal[i] * 2.0F; }
        }
    }
    const double seit = nowMs - static_cast<double>(k.bahnZeit);
    if (seit < 0.0) { return; }
    if (trifft && seit >= flugMs) {
        if (fx.impact != nullptr && seit < flugMs + kEinschlagFensterMs) {
            EffectInstance ei;
            ei.effect = fx.impact;
            for (int i = 0; i < 3; ++i) { ei.origin[i] = treffer[i]; }
            ei.startMs = static_cast<double>(k.bahnZeit) + flugMs;
            ei.seed = saatVon(ai, n, g);
            out.push_back(std::move(ei));
        }
        return;
    }
    if (seit > lebMs || fx.shot == nullptr) { return; }
    EffectInstance e;
    e.effect = fx.shot;
    for (int i = 0; i < 3; ++i) {
        e.origin[i] = k.ort[i] + k.geschw[i] * static_cast<float>(seit / 1000.0);   // BG_EvaluateTrajectory, TR_LINEAR
        e.normal[i] = vorn[i];
    }
    e.startMs = nowMs;
    e.seed = saatVon(ai, n, g);
    out.push_back(std::move(e));
}

// KAMPF b2a: ein Geschoss wie im Spiel - die Kopien des Flugeffekts der letzten Clientbilder, der Einschlag, die Abpraller.
void geschossZeichnen(const Actor& a, std::size_t ai, std::size_t n, std::size_t g, const KampfSchuss& k, double nowMs,
                      std::vector<EffectInstance>& out) {
    if (nowMs < static_cast<double>(k.bahnZeit)) { return; }
    const efx::Effect* wand = wandEffekt(k);
    const efx::Effect* koerper = kampfB2bAn() ? koerperEffekt(k) : nullptr;
    const efx::Effect* prall = abprallEffekt(k);
    const double nachlauf = std::max({wand != nullptr ? gesamtMs(*wand) : 0.0, koerper != nullptr ? gesamtMs(*koerper) : 0.0,
                                      prall != nullptr ? gesamtMs(*prall) : 0.0});
    // Spaetestens im ersten Serverbild ab nextthink ist es fort (G_FreeEntity) - danach zeigt nur noch der Einschlag etwas.
    if (nowMs > static_cast<double>(k.lebtBis + kKampfDenkMs + kKampfClientMs) + nachlauf) { return; }
    const KampfFlug& f = flugBei(ai, n, g);
    const unsigned saat = saatVon(ai, n, g);
    // --- CG_Missile je Clientbild: FX_BlasterProjectileThink spielt den Effekt neu, jede Kopie lebt ihre Lebensdauer ---
    if (const efx::Effect* fx = schussFlugEffekt(a, k)) {
        const double leben = gesamtMs(*fx);
        const int ab = f.bahnen.front().abZeit;
        for (int c = static_cast<int>(std::floor(nowMs / kClientMs)) * kKampfClientMs; c >= ab && nowMs - static_cast<double>(c) < leben;
             c -= kKampfClientMs) {
            const KampfFlugBild b = kampfGeschossBild(f, c);
            if (!b.sichtbar) { continue; }
            EffectInstance e;
            e.effect = fx;
            for (int q = 0; q < 3; ++q) {
                e.origin[q] = b.ort[q];
                e.normal[q] = b.vorn[q];   // ungekuerzt nach ax[0], MakeNormalVectors daraus (PlayEffect, FxScheduler.cpp:770-778 OJ)
            }
            e.startMs = static_cast<double>(c);
            e.seed = (saat ^ (static_cast<unsigned>(c) * 2654435761U)) | 1U;
            out.push_back(std::move(e));
        }
    }
    // --- EV_MISSILE_MISS -> CG_MissileHitWall( cent, weapon, position, cent->gent->pos1, alt_fire ); KAMPF b2b1: EV_MISSILE_HIT ->
    // CG_MissileHitPlayer( cent, weapon, position, cent->gent->pos1, alt_fire ) (cg_event.cpp:702-711 OJ, :1006-1016 MD) ---
    if (const efx::Effect* ende = endeEffekt(f, k)) {
        const double t = static_cast<double>(kampfEreignisBild(f.endeZeit));
        if (nowMs >= t && nowMs < t + gesamtMs(*ende)) {
            EffectInstance e;
            e.effect = ende;
            for (int q = 0; q < 3; ++q) {
                e.origin[q] = f.endeOrt[q];
                e.normal[q] = f.normale[q];
            }
            e.startMs = t;
            e.seed = saat ^ 0x5bd1e995U;
            out.push_back(std::move(e));
        }
    }
    // --- G_MissileBounceEffect: G_PlayEffect( "blaster/deflect", ent->currentOrigin, dir ) -> EV_PLAY_EFFECT: axis[0] = pos3 (dir),
    // axis[1] = pos4 (MakeNormalVectors), axis[2] = CrossProduct( axis[0], axis[1] ) (g_utils.cpp:172-187, cg_event.cpp:1165-1167 MD) ---
    if (prall != nullptr) {
        for (std::size_t i = 0; i < f.abpraller.size(); ++i) {
            const KampfAbprall& ap = f.abpraller[i];
            const double t = static_cast<double>(kampfEreignisBild(ap.zeit));
            if (nowMs < t || nowMs >= t + gesamtMs(*prall)) { continue; }
            EffectInstance e;
            e.effect = prall;
            for (int q = 0; q < 3; ++q) {
                e.origin[q] = ap.ort[q];
                e.normal[q] = ap.normale[q];
            }
            normalVektoren(e.normal, e.achse1);
            e.achse2[0] = e.normal[1] * e.achse1[2] - e.normal[2] * e.achse1[1];
            e.achse2[1] = e.normal[2] * e.achse1[0] - e.normal[0] * e.achse1[2];
            e.achse2[2] = e.normal[0] * e.achse1[1] - e.normal[1] * e.achse1[0];
            e.achseGesetzt = true;
            e.startMs = t;
            e.seed = (saat ^ (static_cast<unsigned>(i + 1U) * 0x9E3779B9U)) | 1U;
            out.push_back(std::move(e));
        }
    }
}

}  // namespace

const efx::Effect* schussFlugEffekt(const Actor& a, const KampfSchuss& k) {
    const auto it = g_app->weaponMap.find(k.waffe);
    if (it == g_app->weaponMap.end()) { return nullptr; }
    // CG_Missile: bei cent->gent->alt_fire alt_missileTrailFunc (altmissileFuncName), sonst missileTrailFunc (cg_ents.cpp:1413-1447 MD)
    const auto f = it->second.werte.find(k.alt ? "altmissilefuncname" : "missilefuncname");
    if (f == it->second.werte.end()) { return nullptr; }
    // owner->s.number > 0: ein NPC - der Spieler ist Nummer 0
    return effectByName(kampfFlugEffekt(f->second, !a.echterSpieler, regelwerkMovieDuels()));
}

const KampfFlug* schussFlugVon(std::size_t ai, std::size_t n, std::size_t g) {
    const KampfPlan* p = schussPlan(ai);
    if (p == nullptr || !kampfB2An() || n >= p->abschuesse.size() || g >= p->abschuesse[n].geschosse.size()) { return nullptr; }
    return &flugBei(ai, n, g);
}

std::vector<KampfTreffer> kampfTrefferSammeln() {
    std::vector<KampfTreffer> aus;
    if (!kampfC1An() || !kampfB2An() || !kampfB2bAn()) { return aus; }
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const KampfPlan* p = schussPlan(ai);
        if (p == nullptr) { continue; }
        for (std::size_t n = 0; n < p->abschuesse.size(); ++n) {
            for (std::size_t g = 0; g < p->abschuesse[n].geschosse.size(); ++g) {
                const KampfSchuss& k = p->abschuesse[n].geschosse[g];
                const KampfFlug& f = flugBei(ai, n, g);
                const bool figur = f.ende == KampfFlugEnde::Treffer;
                // EV_MISSILE_MISS an einer Entity (nicht Welt, nicht keine): G_Damage, wenn sie takedamage hat (das entscheidet
                // hurtTodeBerechnen ueber entitySchaden: Geschuetze, func_breakable, misc_model_breakable, Fallen)
                const bool entity = f.ende == KampfFlugEnde::Einschlag && f.getroffen != kKampfSpurWelt && f.getroffen != kKampfSpurKeine &&
                                    f.getroffen >= 0 && f.getroffen < kSchussFigur;
                if (!figur && !entity) { continue; }
                KampfTreffer t;
                t.ms = f.endeZeit;
                t.schuetze = ai;
                t.abschuss = n;
                t.geschoss = g;
                t.ziel = f.getroffen;
                t.figur = figur;
                t.schaden = k.schaden;
                t.dflags = k.dflags;
                t.art = k.art;
                const KampfFlugBahn& b = f.bahnen.back();   // die Bahn nach dem letzten Abprall
                for (int q = 0; q < 3; ++q) {
                    t.punkt[q] = f.endeOrt[q];
                    t.richtung[q] = b.geschw[q];
                    t.g2Punkt[q] = f.g2Punkt[q];
                }
                // "if ( VectorLength( velocity ) == 0 ) velocity[2] = 1; // stepped on a grenade" (g_missile.cpp:512-515 OJ, :2088-2091 MD)
                if (t.richtung[0] == 0.0F && t.richtung[1] == 0.0F && t.richtung[2] == 0.0F) { t.richtung[2] = 1.0F; }
                t.flaeche = f.flaeche;
                t.offen = f.offen;
                aus.push_back(std::move(t));
            }
        }
    }
    std::stable_sort(aus.begin(), aus.end(), [](const KampfTreffer& x, const KampfTreffer& y) { return x.ms < y.ms; });
    return aus;
}

// KAMPF b1 (gui/app_view3d.cpp figurBilderSetzen): rechnet der Plan den Abschuss dieser Figur (KampfPlan::abschuesse)? Dann setzt
// PM_Weapon die Schussanimation (das Stueck "Schuss" des Plans), nicht die Naeherung BOTH_ATTACK3.
bool schussPlanHat(const Actor& a) { return a.kampf && !a.kampf->abschuesse.empty(); }

bool schussPlanZeichnen(std::size_t ai, double nowMs, std::vector<EffectInstance>& out) {
    const KampfPlan* p = schussPlan(ai);
    if (p == nullptr) { return false; }
    if (!g_app->showEffects) { return true; }
    if (szeneNeu(g_merker)) { speicher().clear(); }
    const Actor& a = g_app->scene.actors[ai];
    const bool md = regelwerkMovieDuels();
    for (std::size_t n = 0; n < p->abschuesse.size(); ++n) {
        const KampfPlan::Abschuss& ab = p->abschuesse[n];
        if (ab.ms > nowMs) { break; }
        const double alter = nowMs - ab.ms;
        // --- der Muendungsblitz (im Clientbild des Ereignisses) ---
        if (alter <= kBlitzFensterMs) {
            const std::string waffe = waffeBei(a, ab.ms);
            if (const efx::Effect* fx = effectByName(muendungsName(waffe, ab.alt))) {
                EffectInstance e;
                e.effect = fx;
                const Muendung m = muendungBei(ai, ab.ms);
                for (int k = 0; k < 3; ++k) {
                    e.origin[k] = m.ort[k];
                    e.normal[k] = m.richtung[k];
                }
                if (!m.ok && !ab.geschosse.empty()) {
                    for (int k = 0; k < 3; ++k) { e.origin[k] = ab.geschosse.front().ort[k]; }
                }
                if (md && !mdFesteMuendung(waffe)) {
                    // FX_RELATIVE an der Muendung der Figur (PlayEffect( effect, clientNum ))
                    e.anker = [ai](double ms, float org[3], float fwd[3]) {
                        const Muendung mm = muendungBei(ai, ms);
                        for (int k = 0; k < 3; ++k) {
                            org[k] = mm.ort[k];
                            fwd[k] = mm.richtung[k];
                        }
                        return mm.ok;
                    };
                    e.relativ = true;
                }
                e.startMs = ab.ms;
                e.seed = saatVon(ai, n, 99);
                out.push_back(std::move(e));
            }
        }
        // --- die Geschosse ---
        for (std::size_t g = 0; g < ab.geschosse.size(); ++g) {
            if (kampfB2An()) {
                geschossZeichnen(a, ai, n, g, ab.geschosse[g], nowMs, out);
            } else {
                geschossWieB1(ai, n, g, ab.geschosse[g], nowMs, out);
            }
        }
    }
    return true;
}

namespace {

// Die Klangprimitive eines Effekts, den cgame im Clientbild t an `ort` spielt (PlayEffect fest am Ort): "is too far away" - cullrange
// vom Auge cg.refdef.vieworg (FxScheduler.cpp:1166-1173 OJ, beim Lesen quadriert), dann FX_SND_LESS_ATTENUATION auf CHAN_LESS_ATTEN,
// sonst CHAN_AUTO. Das Ereignis sieht cgame nur, wenn die Entity im Schnappschuss ist (tonImSnapshot). Verzoegerung und count der
// Klangprimitive wie beim Muendungsblitz (b1): einmal, sofort.
void effektKlang(const efx::Effect& fx, const float ort[3], double t, unsigned saat) {
    float auge[3] = {0.0F, 0.0F, 0.0F};
    effektVorratAuge(t, auge, nullptr);
    double ab2 = 0.0;
    for (int q = 0; q < 3; ++q) {
        const double d = static_cast<double>(ort[q]) - static_cast<double>(auge[q]);
        ab2 += d * d;
    }
    for (const efx::Primitive& pr : fx.primitives) {
        if (pr.type != efx::PrimitiveType::Sound || pr.sounds.empty()) { continue; }
        if (pr.cullRange != 0 && ab2 > static_cast<double>(pr.cullRange) * static_cast<double>(pr.cullRange)) { continue; }
        const sound::Kanal kanal =
            ((pr.spawnFlags & efx::kSpawnSoundLessAttenuation) != 0U) ? sound::Kanal::LessAtten : sound::Kanal::Auto;
        (void)spieleRaumKlang(pr.sounds[saat % pr.sounds.size()], ort, kanal, t, true);
    }
}

void einschlagKlaenge(std::size_t ai, const KampfPlan& p, double vonMs, double bisMs) {
    for (std::size_t n = 0; n < p.abschuesse.size(); ++n) {
        const KampfPlan::Abschuss& ab = p.abschuesse[n];
        if (ab.ms > bisMs) { break; }
        for (std::size_t g = 0; g < ab.geschosse.size(); ++g) {
            const KampfSchuss& k = ab.geschosse[g];
            // spaetestens im ersten Serverbild ab nextthink ist es fort
            if (vonMs > static_cast<double>(k.lebtBis + kKampfDenkMs + kKampfClientMs)) { continue; }
            const KampfFlug& f = flugBei(ai, n, g);
            const unsigned saat = saatVon(ai, n, g);
            if (const efx::Effect* ende = endeEffekt(f, k)) {
                const double t = static_cast<double>(kampfEreignisBild(f.endeZeit));
                if (t > vonMs && t <= bisMs) { effektKlang(*ende, f.endeOrt, t, saat ^ 0x5bd1e995U); }
            }
            const efx::Effect* prall = abprallEffekt(k);
            for (std::size_t i = 0; i < f.abpraller.size(); ++i) {
                const KampfAbprall& ap = f.abpraller[i];
                const double t = static_cast<double>(kampfEreignisBild(ap.zeit));
                if (t <= vonMs || t > bisMs) { continue; }
                const unsigned s2 = (saat ^ (static_cast<unsigned>(i + 1U) * 0x9E3779B9U)) | 1U;
                if (prall != nullptr) {
                    effektKlang(*prall, ap.ort, t, s2);
                    continue;
                }
                // G_TempEntity( org, EV_GRENADE_BOUNCE ) -> CG_BounceEffect, default: rand() & 1 ? grenadeBounce1 : grenadeBounce2 an
                // org, CHAN_AUTO (cg_weapons.cpp:5788-5797 MD, :2862-2868 OJ). Beide registriert CG_RegisterWeapon mit dem
                // Thermaldetonator (cg_weapons.cpp:1104-1106 MD) - den der Spieler in der Regel bei sich hat.
                (void)spieleRaumKlang((s2 & 2U) != 0U ? "sound/weapons/thermal/bounce1.wav" : "sound/weapons/thermal/bounce2.wav", ap.ende,
                                      sound::Kanal::Auto, t, true);
            }
        }
    }
}

}  // namespace

void schussKlaengeStarten(double vonMs, double bisMs) {
    if (!kampfSchussAn()) { return; }
    const bool md = regelwerkMovieDuels();
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const KampfPlan* p = schussPlan(ai);
        if (p == nullptr) { continue; }
        if (szeneNeu(g_merker)) { speicher().clear(); }
        const Actor& a = g_app->scene.actors[ai];
        for (std::size_t n = 0; n < p->abschuesse.size(); ++n) {
            const KampfPlan::Abschuss& ab = p->abschuesse[n];
            if (ab.ms <= vonMs || ab.ms > bisMs) { continue; }
            const std::string waffe = waffeBei(a, ab.ms);
            const efx::Effect* fx = effectByName(muendungsName(waffe, ab.alt));
            if (fx == nullptr) { continue; }
            const Muendung m = muendungBei(ai, ab.ms);
            float ort[3] = {m.ort[0], m.ort[1], m.ort[2]};
            if (!m.ok) {
                const ActorState st = a.at(ab.ms);
                for (int k = 0; k < 3; ++k) { ort[k] = st.pos[k]; }
            }
            const unsigned saat = saatVon(ai, n, 7);
            for (const efx::Primitive& pr : fx->primitives) {
                if (pr.type != efx::PrimitiveType::Sound || pr.sounds.empty()) { continue; }
                const std::string& datei = pr.sounds[saat % pr.sounds.size()];
                if (md && !mdFesteMuendung(waffe)) {
                    // "bolted sounds actually play on the client" - auf der Figur in CHAN_WEAPON (FxScheduler.cpp:1055-1058 MD)
                    KlangWunsch w;
                    w.datei = datei;
                    w.quelle = "schuss";
                    w.figur = a.name;
                    w.kanal = sound::Kanal::Weapon;
                    for (int k = 0; k < 3; ++k) { w.ort[k] = ort[k]; }
                    w.schluessel = tonKanalSchluessel(a.name, sound::Kanal::Weapon);
                    w.abMs = (ab.ms < g_app->audioUpTo) ? std::max(0.0, g_app->playMs - ab.ms) : 0.0;
                    (void)tonStarte(w);
                    continue;
                }
                // fest am Ort (FxScheduler, CreateEffect mit Ort): FX_SND_LESS_ATTENUATION auf CHAN_LESS_ATTEN, sonst CHAN_AUTO
                const sound::Kanal kanal =
                    ((pr.spawnFlags & efx::kSpawnSoundLessAttenuation) != 0U) ? sound::Kanal::LessAtten : sound::Kanal::Auto;
                (void)spieleRaumKlang(datei, ort, kanal, ab.ms, false);
            }
        }
        // --- KAMPF b2a: die Klaenge der Einschlaege und Abpraller ---
        if (kampfB2An()) { einschlagKlaenge(ai, *p, vonMs, bisMs); }
    }
}

}  // namespace bhed::gui
