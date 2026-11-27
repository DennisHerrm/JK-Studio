// kampf.cpp - Paket kampf: der gemeinsame Teil beider Regelwerke (Zufall, Plan).
// Die Zugwahl selbst steht in kampf_md.cpp und kampf_oj.cpp.
#include "kampf_intern.h"

#include <algorithm>
#include <cmath>

namespace bhed {

KampfRegeln kampfRegeln(bool movieDuels) noexcept {
    KampfRegeln r;
    r.movieDuels = movieDuels;
    // OpenJK kennt g_cinematicblocking nicht: Paraden und Sperren auch in der Zwischensequenz
    // (WP_SaberParry wp_saber.cpp:4029, WP_SabersCheckLock :3571), kein eigenes Blocksystem.
    r.kinoOhneParade = movieDuels;
    r.kinoOhneSperre = movieDuels;
    r.kinoKlassisch = true;
    return r;
}

int kampfWurf(std::uint64_t saat, int zeit, int nummer, int lo, int hi) noexcept {
    if (hi <= lo) { return lo; }
    // splitmix64 ueber Saat, Denkbild und laufende Nummer
    std::uint64_t x = saat;
    x ^= (static_cast<std::uint64_t>(static_cast<std::uint32_t>(zeit)) << 32) ^
         (static_cast<std::uint64_t>(static_cast<std::uint32_t>(nummer)) * 0x9E3779B97F4A7C15ULL);
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x ^= x >> 31;
    const auto stufen = static_cast<std::uint64_t>(static_cast<std::int64_t>(hi) - static_cast<std::int64_t>(lo) + 1);
    const std::uint64_t oben = x >> 32;
    return lo + static_cast<int>((oben * stufen) >> 32);
}

std::unique_ptr<KampfFigur> kampfFigur(const KampfRegeln& r, const KampfFigurWerte& w) {
    return r.movieDuels ? kampf_md::figur(r, w) : kampf_oj::figur(r, w);
}

const KampfStueck* kampfStueckBei(const std::vector<KampfStueck>& stuecke, double ms) noexcept {
    const KampfStueck* treffer = nullptr;
    for (const KampfStueck& s : stuecke) {
        if (s.abMs > ms) { break; }
        treffer = &s;
    }
    return treffer;
}

bool kampfFeuertBei(const KampfPlan& p, double ms) noexcept {
    if (ms < p.abMs || p.feuert.empty()) { return false; }
    const auto i = static_cast<std::size_t>((ms - p.abMs) / static_cast<double>(kKampfDenkMs));
    return i < p.feuert.size() && p.feuert[i] != 0;
}

namespace {
// Was der Plan zwischen zwei Denkbildern behaelt.
struct PlanStand {
    bool zugVorher = false;
    bool schlagVorher = false;
    std::string zugName;
    bool machtVorher = false;    // KAMPF a: die Machtphase im Denkbild davor
    std::string schleife;        // KAMPF a: s.loopSound im Denkbild davor
    bool schussVorher = false;   // KAMPF b1: die Schussphase im Denkbild davor
};
// Ein Stueck aus einem Animationsstart zur Zeit t.
KampfStueck stueckAus(const KampfAnimStart& s, int t, bool angriff, bool schlag, const std::string& zug) {
    KampfStueck k;
    k.abMs = static_cast<double>(t);
    k.anim = s.anim;
    k.tempo = s.tempo;
    k.blendMs = static_cast<double>(s.blendMs);
    k.bisMs = static_cast<double>(t + std::max(s.timerMs, 0));
    k.versatzMs = static_cast<double>(s.versatzMs);
    k.angriff = angriff;
    k.schlag = schlag;
    k.zug = zug;
    // KAMPF a: nur eine Animation der Kraefte laeuft im Kreis (die Zuege der Stufe 1 halten wie bisher)
    k.schleife = zug == "Macht" && s.schleife;
    return k;
}
// KAMPF a: was die Kraefte in diesem Denkbild meldeten.
void planMacht(KampfPlan& p, PlanStand& z, int t, KampfTaktAusgabe& a) {
    p.blitz.push_back(static_cast<std::uint8_t>(a.blitz));
    p.stoss.push_back(a.stossBis > 0 ? 1 : 0);   // KAMPF a3
    p.griff.push_back(static_cast<std::uint8_t>(a.griff));   // KAMPF a4
    p.wut.push_back(static_cast<std::uint8_t>((a.wut ? 1 : 0) | (a.heilen ? 2 : 0)));   // KAMPF a5
    if (a.stossBis > 0) { p.stossBild.emplace_back(static_cast<double>(t), static_cast<double>(a.stossBis)); }
    for (KampfMachtKlang& k : a.machtKlaenge) { p.machtKlaenge.push_back({static_cast<double>(t), std::move(k)}); }
    if (a.schleife != z.schleife) {
        p.schleife.emplace_back(static_cast<double>(t), a.schleife);
        z.schleife = a.schleife;
    }
    for (KampfZielFolge& f : a.ziele) { p.zielFolgen.push_back({static_cast<double>(t), std::move(f)}); }
    for (const KampfMachtSchaden& d : a.schaden) { p.schaden.push_back(d); }
    for (KampfMachtEffekt& f : a.machtEffekte) { p.machtEffekte.push_back({static_cast<double>(t), std::move(f)}); }
}
// Das Ergebnis eines Denkbilds (takt zur Zeit t) in den Plan schreiben.
void planBild(KampfPlan& p, PlanStand& z, int t, KampfTaktAusgabe& a) {
    p.bisMs = static_cast<double>(t);
    p.feuert.push_back(a.feuert ? 1 : 0);
    p.wuerfe += a.wuerfe;
    for (std::string& u : a.unerwartet) {
        if (std::find(p.unerwartet.begin(), p.unerwartet.end(), u) == p.unerwartet.end()) { p.unerwartet.push_back(std::move(u)); }
    }
    if (!a.klang.empty()) { p.klaenge.push_back({static_cast<double>(t), a.klang}); }
    // Der letzte Start je Koerperteil in diesem Denkbild zaehlt (ein frueherer wurde im selben Bild ersetzt).
    const KampfAnimStart* torso = nullptr;
    const KampfAnimStart* beine = nullptr;
    for (const KampfAnimStart& s : a.starts) { (s.torso ? torso : beine) = &s; }
    planMacht(p, z, t, a);
    // KAMPF b1: EV_FIRE_WEAPON / EV_ALT_FIRE und die Geschosse aus FireWeapon
    if (a.feuerEreignis != 0) { p.abschuesse.push_back({static_cast<double>(t), a.feuerEreignis == 2, std::move(a.schuesse)}); }
    if (a.machtPhase || z.machtVorher || a.schussPhase || z.schussVorher) {
        // KAMPF b1: die Schussphase wie die Machtphase - der Oberkoerper gehoert dem Plan, solange die Animation des Schusses haelt
        const bool phase = a.machtPhase || a.schussPhase;
        const char* art = a.schussPhase ? "Schuss" : "Macht";
        // KAMPF a: die Machtphase - Oberkoerper (und Beine) gehoeren dem Plan, solange eine Kraft laeuft oder ihre
        // Animation (PM_TorsoAnimation haelt sie, bg_panimate.cpp:5724 OJ); danach wieder der Vorschau.
        const bool letzteDa = !p.torso.empty() && !p.torso.back().anim.empty();
        if (phase && torso != nullptr && !torso->anim.empty() && torso->anim == a.torso) {
            p.torso.push_back(stueckAus(*torso, t, false, false, art));
        } else if (letzteDa && (!phase || a.torso != p.torso.back().anim)) {
            KampfStueck k;
            k.abMs = static_cast<double>(t);
            k.blendMs = torso != nullptr ? static_cast<double>(torso->blendMs) : 100.0;
            p.torso.push_back(std::move(k));
        }
        if (phase && beine != nullptr && !beine->anim.empty()) { p.beine.push_back(stueckAus(*beine, t, false, false, art)); }
        z.machtVorher = a.machtPhase;
        z.schussVorher = a.schussPhase;
        z.schlagVorher = a.schlag;
        z.zugName = a.zug;
        z.zugVorher = a.zugLaeuft;
        return;
    }
    const bool torsoIstZug = a.zugLaeuft && torso != nullptr && torso->anim == a.torso && !torso->anim.empty();
    if (torsoIstZug) {
        p.torso.push_back(stueckAus(*torso, t, a.angriff, a.schlag, a.zug));
    } else if (!p.torso.empty() && !p.torso.back().anim.empty() && (torso != nullptr || (!a.zugLaeuft && a.torso != p.torso.back().anim))) {
        // der Oberkoerper gehoert wieder der Vorschau
        KampfStueck k;
        k.abMs = static_cast<double>(t);
        k.blendMs = torso != nullptr ? static_cast<double>(torso->blendMs) : 100.0;
        p.torso.push_back(std::move(k));
    }
    if (beine != nullptr && a.zugLaeuft && !beine->anim.empty()) { p.beine.push_back(stueckAus(*beine, t, a.angriff, a.schlag, a.zug)); }
    if (a.schlag && (!z.schlagVorher || a.zug != z.zugName)) { ++p.zuege; }
    z.schlagVorher = a.schlag;
    z.zugName = a.zug;
    z.zugVorher = a.zugLaeuft;
}
}  // namespace

KampfPlan kampfPlanRechnen(KampfFigur& f, int abZeit, const std::function<bool(int zeit, KampfTaktEingabe& e)>& eingabe,
                           int nachlaufMs) {
    KampfPlan p;
    p.abMs = static_cast<double>(abZeit);
    p.bisMs = p.abMs;
    KampfTaktEingabe letzte;
    bool eingabeDa = true;
    int ohneEingabeSeit = 0;
    PlanStand z;
    for (int t = abZeit;; t += kKampfDenkMs) {
        KampfTaktEingabe e = letzte;
        e.zeit = t;
        e.torsoSkript.clear();
        e.torsoSkriptTimer = 0;
        if (eingabeDa) {
            eingabeDa = eingabe(t, e);
            if (!eingabeDa) {
                e = letzte;
                e.zeit = t;
                e.torsoSkript.clear();
                e.torsoSkriptTimer = 0;
            }
        }
        if (!eingabeDa) {
            // Auslauf: das Skript hat das Feuern beendet (oder die Figur ist weg) - der laufende Zug spielt zu Ende.
            e.feuer = false;
            e.macht.clear();
            e.machtSofort.clear();   // KAMPF a3
            ohneEingabeSeit += kKampfDenkMs;
            if ((!z.zugVorher && !z.machtVorher) || ohneEingabeSeit > nachlaufMs) { break; }
        }
        e.zeit = t;
        letzte = e;
        KampfTaktAusgabe a;
        f.takt(e, a);
        planBild(p, z, t, a);
    }
    return p;
}

// --- Stufe 2: der Kampf einer Figur zum Weiterrechnen ---------------------------
struct KampfLauf::Stand {
    PlanStand plan;
    KampfTaktEingabe letzte;
    std::size_t naechste = 0;      // Index der naechsten Eingabe der Quelle
    int ohneEingabeSeit = 0;
    bool zuEnde = false;
};

KampfLauf::KampfLauf(std::shared_ptr<const KampfQuelle> q) : q_(std::move(q)), z_(std::make_unique<Stand>()) {
    if (q_ && q_->anfang) { f_ = q_->anfang->kopie(); }
    p_.abMs = q_ ? static_cast<double>(q_->abZeit) : 0.0;
    p_.bisMs = p_.abMs;
    zeit_ = q_ ? q_->abZeit : 0;
    if (!f_) { z_->zuEnde = true; }
}
KampfLauf::KampfLauf(const KampfLauf& o)
    : q_(o.q_), f_(o.f_ ? o.f_->kopie() : nullptr), p_(o.p_), z_(std::make_unique<Stand>(*o.z_)), zeit_(o.zeit_) {}
KampfLauf::~KampfLauf() = default;

bool KampfLauf::fertig() const noexcept { return z_->zuEnde; }

bool KampfLauf::schritt() {
    if (z_->zuEnde) { return false; }
    const int t = zeit_;
    // KAMPF c2: nach dem Tod kein Denkbild mehr (die Quelle hat dann auch keine Eingaben mehr)
    if (q_->todMs >= 0.0 && static_cast<double>(t) > q_->todMs + 1e-6) {
        z_->zuEnde = true;
        return false;
    }
    KampfTaktEingabe e = z_->letzte;
    const bool eingabeDa = z_->naechste < q_->eingaben.size();
    if (eingabeDa) {
        e = q_->eingaben[z_->naechste];
        ++z_->naechste;
    } else {
        // Auslauf wie in kampfPlanRechnen: der laufende Zug spielt zu Ende.
        e.torsoSkript.clear();
        e.torsoSkriptTimer = 0;
        e.feuer = false;
        e.macht.clear();
        e.machtSofort.clear();   // KAMPF a3
        z_->ohneEingabeSeit += kKampfDenkMs;
        if ((!z_->plan.zugVorher && !z_->plan.machtVorher) || z_->ohneEingabeSeit > q_->nachlaufMs) {
            z_->zuEnde = true;
            return false;
        }
    }
    e.zeit = t;
    z_->letzte = e;
    KampfTaktAusgabe a;
    f_->takt(e, a);
    planBild(p_, z_->plan, t, a);
    zeit_ = t + kKampfDenkMs;
    return true;
}

void KampfLauf::startsEintragen(const std::vector<KampfAnimStart>& starts, int zeit) {
    // Animationen, die der Server ausserhalb des Pmove startet (NPC_SetAnim in der Entscheidung nach einem Kontakt:
    // die Parade von Movie Duels, der Niederwurf). Sie sind kein Zug der Zugtabelle; im Plan stehen sie als Stueck mit
    // dem Namen "Kontakt", bis ihr Timer ablaeuft oder der naechste Zug beginnt.
    for (const KampfAnimStart& s : starts) {
        if (s.anim.empty()) { continue; }
        KampfStueck k = stueckAus(s, zeit, false, false, "Kontakt");
        std::vector<KampfStueck>& liste = s.torso ? p_.torso : p_.beine;
        // ein Stueck desselben Denkbilds wird ersetzt
        while (!liste.empty() && liste.back().abMs >= static_cast<double>(zeit)) { liste.pop_back(); }
        liste.push_back(std::move(k));
    }
}

}  // namespace bhed
