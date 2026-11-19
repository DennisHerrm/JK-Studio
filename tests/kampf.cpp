// Probe fuer bhed/kampf.h (Paket kampf, 19.11.2026): Kaempfe in Zwischensequenzen wie im Spiel.
//
// Gemeldet: "Laufen die nur entlang statt zu kaempfen." Im Spiel drueckt NPC_BSCinematic mit
// SET_FIRE_WEAPON die Angriffstaste (WeaponThink), und PM_WeaponLightsaber waehlt die Zuege.
// Die Proben halten fest, was die geschnittene Engine-Scheibe daraus macht - und dass keine
// Stelle erreicht wird, die die Umgebung als unerreichbar beantwortet.
#include "bhed/kampf.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace bhed;

namespace {
int g_fehler = 0;
void pruefe(bool ok, const std::string& was) {
    std::printf("%s %s\n", ok ? "OK    " : "FEHLER", was.c_str());
    if (!ok) { ++g_fehler; }
}

// Eine Figur wie md_ani2_mus / md_obi2_mus: Schwert, Rang commander, Saber-Angriff 3. Jede Animation
// hat 16 Bilder zu 50 ms (die echten Laengen kommen in der Anwendung aus der animation.cfg).
KampfFigurWerte figurWerte(std::uint64_t saat, int stil = 2) {
    KampfFigurWerte w;
    w.nummer = 1;
    w.klasse = "CLASS_LUKE";
    w.rang = "commander";
    w.stil = stil;
    w.saberAngriff = 3;
    w.saberAbwehr = 3;
    w.saat = saat;
    w.anim = [](const std::string&) { return KampfAnimMass{16, 50}; };
    return w;
}
KampfTaktEingabe gehend(int vor) {
    KampfTaktEingabe e;
    e.vor = vor;
    e.gehTaste = true;
    e.feuer = true;
    e.tempo = 110;
    e.beine = vor < 0 ? "BOTH_WALKBACK1" : (vor > 0 ? "BOTH_WALK1" : "BOTH_STAND1");
    return e;
}
struct Lauf {
    std::vector<KampfTaktAusgabe> takte;
    int tasten = 0;
    int schlaege = 0;
    std::set<std::string> zuege;
    std::vector<std::string> unerwartet;
    std::string folge;   // Zugnamen in Reihenfolge der Wechsel
};
Lauf lauf(bool md, std::uint64_t saat, int vor, int denkbilder, int stil = 2) {
    Lauf l;
    const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(saat, stil));
    if (!f) { return l; }
    std::string vorher;
    bool schlagVorher = false;
    for (int i = 0; i < denkbilder; ++i) {
        KampfTaktEingabe e = gehend(vor);
        e.zeit = 1000 + i * kKampfDenkMs;
        KampfTaktAusgabe a;
        f->takt(e, a);
        if (a.taste) { ++l.tasten; }
        if (a.schlag && (!schlagVorher || a.zug != vorher)) { ++l.schlaege; }
        schlagVorher = a.schlag;
        if (a.zug != vorher) {
            l.folge += a.zug + ";";
            vorher = a.zug;
        }
        l.zuege.insert(a.zug);
        for (const std::string& u : a.unerwartet) { l.unerwartet.push_back(u); }
        l.takte.push_back(std::move(a));
    }
    return l;
}

void regelwerk(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    const Lauf a = lauf(md, 0x1234, 127, 400);
    if (a.takte.empty()) {
        pruefe(false, r + "es gibt eine Figur fuer dieses Regelwerk");
        return;
    }
    if (std::getenv("BHED_KAMPF_ZEIGEN") != nullptr) {
        std::printf("   Folge: %s\n", a.folge.substr(0, 1500).c_str());
        for (std::size_t i = 0; i < a.takte.size() && i < 60; ++i) {
            const KampfTaktAusgabe& t = a.takte[i];
            std::string s;
            for (const KampfAnimStart& st : t.starts) {
                char z[160];
                std::snprintf(z, sizeof(z), " [%s %s x%.2f blend %d timer %d]", st.torso ? "T" : "B", st.anim.c_str(),
                              static_cast<double>(st.tempo), st.blendMs, st.timerMs);
                s += z;
            }
            std::printf("   %2zu %s%s%s zug=%s torso=%s%s\n", i, t.taste ? "A" : "-", t.feuert ? "F" : "-", t.schlag ? "S" : "-",
                        t.zug.c_str(), t.torso.c_str(), s.c_str());
        }
    }
    pruefe(a.unerwartet.empty(), r + "keine Stelle erreicht, die die Umgebung als unerreichbar beantwortet" +
                                     (a.unerwartet.empty() ? std::string() : " (" + a.unerwartet.front() + ")"));
    pruefe(a.schlaege >= 5, r + "in 20 s mit SET_FIRE_WEAPON gibt es Schlaege (" + std::to_string(a.schlaege) + ")");
    pruefe(a.zuege.size() >= 6, r + "verschiedene Zuege (" + std::to_string(a.zuege.size()) + ")");
    // --- gleiche Saat, gleicher Kampf; andere Saat, anderer Kampf ---
    const Lauf b = lauf(md, 0x1234, 127, 400);
    const Lauf c = lauf(md, 0x9999, 127, 400);
    pruefe(a.folge == b.folge, r + "gleiche Saat gibt denselben Kampf");
    pruefe(a.folge != c.folge, r + "eine andere Saat gibt einen anderen Kampf");
    // --- ohne SET_FIRE_WEAPON kein Zug ---
    {
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(7));
        bool zug = false;
        int starts = 0;
        for (int i = 0; i < 100; ++i) {
            KampfTaktEingabe e = gehend(127);
            e.feuer = false;
            e.zeit = 1000 + i * kKampfDenkMs;
            KampfTaktAusgabe t;
            f->takt(e, t);
            zug = zug || t.zugLaeuft || t.taste;
            if (i > 0) { starts += static_cast<int>(t.starts.size()); }
        }
        pruefe(!zug, r + "ohne SET_FIRE_WEAPON drueckt niemand die Taste, kein Zug");
        (void)starts;
    }
    // --- ShootThink: shotTime = level.time + burstSpacing + Q_irand(-150, 150), beim Schwert burstSpacing 0
    //     (NPC_combat.cpp:1746 ff. MD, :1105 ff. OJ). Die Taste kommt also nach 1, 2 oder 3 Denkbildern:
    //     -150..50 (201 von 301) im naechsten, 51..100 (50) im zweiten, 101..150 (50) im dritten. ---
    {
        const Lauf l = lauf(md, 0xABCDEF, 127, 12000);
        std::map<int, int> abstand;
        int letzte = -1;
        for (std::size_t i = 0; i < l.takte.size(); ++i) {
            if (!l.takte[i].taste) { continue; }
            if (letzte >= 0) { ++abstand[static_cast<int>(i) - letzte]; }
            letzte = static_cast<int>(i);
        }
        int summe = 0;
        for (const auto& [k, v] : abstand) { summe += v; }
        const double p1 = summe > 0 ? static_cast<double>(abstand[1]) / summe : 0.0;
        const double p2 = summe > 0 ? static_cast<double>(abstand[2]) / summe : 0.0;
        const double p3 = summe > 0 ? static_cast<double>(abstand[3]) / summe : 0.0;
        char z[200];
        std::snprintf(z, sizeof(z), "Tastenabstand 1/2/3 Denkbilder: %.3f/%.3f/%.3f (Quelle 0.668/0.166/0.166, %d Tasten)", p1, p2, p3,
                      summe);
        pruefe(abstand.size() == 3 && std::fabs(p1 - 201.0 / 301.0) < 0.02 && std::fabs(p2 - 50.0 / 301.0) < 0.02 &&
                   std::fabs(p3 - 50.0 / 301.0) < 0.02,
               r + z);
        pruefe(l.unerwartet.empty(), r + "auch in 10 Minuten keine unerreichbare Stelle" +
                                         (l.unerwartet.empty() ? std::string() : " (" + l.unerwartet.front() + ")"));
    }
    // --- eine Kopie setzt den Kampf gleich fort (Zwischenstaende fuer die Zeitleiste) ---
    {
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(42));
        KampfTaktAusgabe t;
        for (int i = 0; i < 77; ++i) {
            KampfTaktEingabe e = gehend(-127);
            e.zeit = 1000 + i * kKampfDenkMs;
            f->takt(e, t);
        }
        const std::unique_ptr<KampfFigur> g = f->kopie();
        bool gleich = true;
        for (int i = 77; i < 300; ++i) {
            KampfTaktEingabe e = gehend(-127);
            e.zeit = 1000 + i * kKampfDenkMs;
            KampfTaktAusgabe x;
            KampfTaktAusgabe y;
            f->takt(e, x);
            g->takt(e, y);
            gleich = gleich && x.zug == y.zug && x.torso == y.torso && x.taste == y.taste && x.starts.size() == y.starts.size();
        }
        pruefe(gleich, r + "eine Kopie der Figur setzt den Kampf gleich fort");
    }
    // --- der Plan ---
    {
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(5));
        const KampfPlan p = kampfPlanRechnen(*f, 1000, [](int zeit, KampfTaktEingabe& e) {
            if (zeit >= 6000) { return false; }
            e = gehend(127);
            e.zeit = zeit;
            return true;
        });
        pruefe(p.zuege >= 2 && !p.torso.empty(), r + "der Plan hat Zuege (" + std::to_string(p.zuege) + ") und Stuecke (" +
                                                     std::to_string(p.torso.size()) + ")");
        pruefe(p.bisMs >= 5950.0 && p.bisMs <= 11000.0, r + "der Plan laeuft nach dem Ende des Feuerns aus");
        pruefe(!p.torso.empty() && p.torso.back().anim.empty(), r + "am Ende gehoert der Oberkoerper wieder der Vorschau");
        bool geordnet = true;
        for (std::size_t i = 1; i < p.torso.size(); ++i) { geordnet = geordnet && p.torso[i].abMs >= p.torso[i - 1].abMs; }
        pruefe(geordnet, r + "die Stuecke sind nach der Zeit geordnet");
        const KampfStueck* s = kampfStueckBei(p.torso, 3000.0);
        pruefe(s != nullptr && s->abMs <= 3000.0, r + "kampfStueckBei findet das laufende Stueck");
        pruefe(kampfStueckBei(p.torso, 500.0) == nullptr, r + "vor dem ersten Stueck gibt es keins");
    }
}
}  // namespace

int main() {
    // --- der Zufall ---
    {
        std::map<int, int> zahl;
        for (int i = 0; i < 30100; ++i) { ++zahl[kampfWurf(77, 1000 + i * 50, i % 7, -150, 150)]; }
        bool grenzen = zahl.begin()->first >= -150 && zahl.rbegin()->first <= 150;
        int kleinste = 1 << 30;
        int groesste = 0;
        for (const auto& [k, v] : zahl) {
            kleinste = std::min(kleinste, v);
            groesste = std::max(groesste, v);
        }
        pruefe(grenzen && zahl.size() == 301, "kampfWurf(-150, 150) trifft alle 301 Werte und keinen ausserhalb");
        pruefe(kleinste >= 55 && groesste <= 150, "kampfWurf ist gleich verteilt (" + std::to_string(kleinste) + " bis " +
                                                      std::to_string(groesste) + " von 100 erwartet)");
        pruefe(kampfWurf(1, 2, 3, 0, -1) == 0 && kampfWurf(1, 2, 3, 5, 5) == 5, "kampfWurf: hi < lo gibt lo (irand, q_math.c)");
        pruefe(kampfWurf(1, 2, 3, 0, 1000) == kampfWurf(1, 2, 3, 0, 1000) && kampfWurf(1, 2, 3, 0, 1000000) != kampfWurf(2, 2, 3, 0, 1000000),
               "kampfWurf haengt nur an Saat, Denkbild und Nummer");
    }
    // --- die Regeln ---
    {
        const KampfRegeln md = kampfRegeln(true);
        const KampfRegeln oj = kampfRegeln(false);
        pruefe(md.kinoOhneParade && md.kinoOhneSperre && md.kinoKlassisch,
               "Movie Duels im Kinomodus: keine Parade, keine Sperre, klassischer WP_SaberDamageTrace (g_cinematicblocking 1)");
        pruefe(!oj.kinoOhneParade && !oj.kinoOhneSperre, "OpenJK im Kinomodus: Paraden und Sperren");
    }
    regelwerk(true);
    regelwerk(false);
    std::printf(g_fehler == 0 ? "\nkampf: alles in Ordnung\n" : "\nkampf: %d FEHLER\n", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
