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

KampfPlan kampfPlanRechnen(KampfFigur& f, int abZeit, const std::function<bool(int zeit, KampfTaktEingabe& e)>& eingabe,
                           int nachlaufMs) {
    KampfPlan p;
    p.abMs = static_cast<double>(abZeit);
    p.bisMs = p.abMs;
    KampfTaktEingabe letzte;
    bool eingabeDa = true;
    int ohneEingabeSeit = 0;
    bool zugVorher = false;
    bool schlagVorher = false;
    std::string zugName;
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
            ohneEingabeSeit += kKampfDenkMs;
            if (!zugVorher || ohneEingabeSeit > nachlaufMs) { break; }
        }
        e.zeit = t;
        letzte = e;
        KampfTaktAusgabe a;
        f.takt(e, a);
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
        const auto stueckAus = [&](const KampfAnimStart& s) {
            KampfStueck k;
            k.abMs = static_cast<double>(t);
            k.anim = s.anim;
            k.tempo = s.tempo;
            k.blendMs = static_cast<double>(s.blendMs);
            k.bisMs = static_cast<double>(t + std::max(s.timerMs, 0));
            k.versatzMs = static_cast<double>(s.versatzMs);
            k.angriff = a.angriff;
            k.schlag = a.schlag;
            k.zug = a.zug;
            return k;
        };
        const bool torsoIstZug = a.zugLaeuft && torso != nullptr && torso->anim == a.torso && !torso->anim.empty();
        if (torsoIstZug) {
            p.torso.push_back(stueckAus(*torso));
        } else if (!p.torso.empty() && !p.torso.back().anim.empty() && (torso != nullptr || (!a.zugLaeuft && a.torso != p.torso.back().anim))) {
            // der Oberkoerper gehoert wieder der Vorschau
            KampfStueck k;
            k.abMs = static_cast<double>(t);
            k.blendMs = torso != nullptr ? static_cast<double>(torso->blendMs) : 100.0;
            p.torso.push_back(std::move(k));
        }
        if (beine != nullptr && a.zugLaeuft && !beine->anim.empty()) { p.beine.push_back(stueckAus(*beine)); }
        if (a.schlag && (!schlagVorher || a.zug != zugName)) { ++p.zuege; }
        schlagVorher = a.schlag;
        zugName = a.zug;
        zugVorher = a.zugLaeuft;
    }
    return p;
}

}  // namespace bhed
