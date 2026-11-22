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
//   * das Geschoss: CG_Missile wertet die Bahn in jedem Bild aus (BG_EvaluateTrajectory, TR_LINEAR: trBase + trDelta * (cg.time -
//     trTime) / 1000) und spielt dort den Schuss-Effekt entlang trDelta (FX_BlasterProjectileThink, FX_Blaster.cpp:35 OJ).
//     OFFEN bis Teil b2: wo es einschlaegt (G_RunMissile, G_MissileImpact), der Effekt je missileFuncName und die kuerzere Spur der
//     ersten 75 ms - bis dahin die Spur gegen die Welt der Vorschau wie vor b1 (wall_impact am ersten Treffer).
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
constexpr double kEinschlagFensterMs = 400.0;   // wie vor b1 (Teil b2)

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

}  // namespace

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
            const KampfSchuss& k = ab.geschosse[g];
            if (nowMs > static_cast<double>(k.lebtBis) + kEinschlagFensterMs) { continue; }
            const float len = std::sqrt(k.geschw[0] * k.geschw[0] + k.geschw[1] * k.geschw[1] + k.geschw[2] * k.geschw[2]);
            if (len <= 0.0F) { continue; }
            const WeaponFx fx = weaponFxFor(k.waffe);
            if (fx.shot == nullptr && fx.impact == nullptr) { continue; }
            const float vorn[3] = {k.geschw[0] / len, k.geschw[1] / len, k.geschw[2] / len};
            const double lebMs = static_cast<double>(k.lebtBis - k.bahnZeit);
            // Teil b2: G_RunMissile - bis dahin die Spur gegen die Welt der Vorschau entlang der Bahn bis nextthink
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
            if (seit < 0.0) { continue; }
            if (trifft && seit >= flugMs) {
                if (fx.impact != nullptr && seit < flugMs + kEinschlagFensterMs) {
                    EffectInstance ei;
                    ei.effect = fx.impact;
                    for (int i = 0; i < 3; ++i) { ei.origin[i] = treffer[i]; }
                    ei.startMs = static_cast<double>(k.bahnZeit) + flugMs;
                    ei.seed = saatVon(ai, n, g);
                    out.push_back(std::move(ei));
                }
                continue;
            }
            if (seit > lebMs || fx.shot == nullptr) { continue; }
            EffectInstance e;
            e.effect = fx.shot;
            for (int i = 0; i < 3; ++i) {
                e.origin[i] = k.ort[i] + k.geschw[i] * static_cast<float>(seit / 1000.0);   // BG_EvaluateTrajectory, TR_LINEAR
                e.normal[i] = vorn[i];
            }
            e.startMs = nowMs;   // der Effekt wird je Bild neu an der Stelle des Geschosses gespielt (FX_Blaster.cpp:37 ff.)
            e.seed = saatVon(ai, n, g);
            out.push_back(std::move(e));
        }
    }
    return true;
}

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
    }
}

}  // namespace bhed::gui
