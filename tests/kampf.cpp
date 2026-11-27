// Probe fuer bhed/kampf.h (Paket kampf, 19.11.2026): Kaempfe in Zwischensequenzen wie im Spiel.
//
// Gemeldet: "Laufen die nur entlang statt zu kaempfen." Im Spiel drueckt NPC_BSCinematic mit
// SET_FIRE_WEAPON die Angriffstaste (WeaponThink), und PM_WeaponLightsaber waehlt die Zuege.
// Die Proben halten fest, was die geschnittene Engine-Scheibe daraus macht - und dass keine
// Stelle erreicht wird, die die Umgebung als unerreichbar beantwortet.
#include "bhed/kampf.h"
#include "bhed/scene.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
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
    // --- Stufe 2: KampfLauf (der Kampf zum Weiterrechnen) gibt ohne Kontakt denselben Plan wie kampfPlanRechnen ---
    {
        const auto planText = [](const KampfPlan& p) {
            std::string t = std::to_string(p.zuege) + "|" + std::to_string(static_cast<int>(p.bisMs)) + "|";
            for (const KampfStueck& st : p.torso) { t += std::to_string(static_cast<int>(st.abMs)) + ":" + st.anim + ";"; }
            t += "|";
            for (const KampfStueck& st : p.beine) { t += std::to_string(static_cast<int>(st.abMs)) + ":" + st.anim + ";"; }
            t += "|" + std::to_string(p.klaenge.size()) + "|" + std::to_string(p.feuert.size());
            return t;
        };
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(5));
        auto quelle = std::make_shared<KampfQuelle>();
        quelle->anfang = f->kopie();
        quelle->abZeit = 1000;
        for (int zeit = 1000; zeit < 6000; zeit += kKampfDenkMs) {
            KampfTaktEingabe e = gehend(127);
            e.zeit = zeit;
            quelle->eingaben.push_back(e);
        }
        const KampfPlan alt = kampfPlanRechnen(*f, 1000, [](int zeit, KampfTaktEingabe& e) {
            if (zeit >= 6000) { return false; }
            e = gehend(127);
            e.zeit = zeit;
            return true;
        });
        KampfLauf lauf(quelle);
        int schritte = 0;
        while (lauf.schritt()) { ++schritte; }
        pruefe(schritte >= 100 && lauf.fertig() && planText(lauf.plan()) == planText(alt),
               r + "KampfLauf rechnet ohne Kontakt denselben Plan wie kampfPlanRechnen (" + std::to_string(schritte) + " Denkbilder)");
        // ein Zwischenstand (Kopie nach 30 Denkbildern) setzt gleich fort
        KampfLauf eins(quelle);
        for (int n = 0; n < 30; ++n) { (void)eins.schritt(); }
        KampfLauf zwei(eins);
        while (eins.schritt()) {}
        while (zwei.schritt()) {}
        pruefe(planText(eins.plan()) == planText(alt) && planText(zwei.plan()) == planText(alt) && eins.naechsteZeit() == zwei.naechsteZeit(),
               r + "eine Kopie des KampfLaufs mitten im Kampf endet im selben Plan");
        // ein Start von aussen (Parade von Movie Duels, Niederwurf) steht als Stueck im Plan
        KampfLauf drei(quelle);
        for (int n = 0; n < 10; ++n) { (void)drei.schritt(); }
        KampfAnimStart st;
        st.torso = true;
        st.anim = "BOTH_P1_S1_T_";
        st.timerMs = 300;
        drei.startsEintragen({st}, drei.naechsteZeit() - kKampfDenkMs);
        const KampfStueck* da = kampfStueckBei(drei.plan().torso, static_cast<double>(drei.naechsteZeit() - kKampfDenkMs) + 1.0);
        pruefe(da != nullptr && da->anim == "BOTH_P1_S1_T_" && da->zug == "Kontakt", r + "startsEintragen legt das Stueck in den Plan");
    }
    // --- Stufe 2: was nach einem Klingenkontakt geschieht (PM_SaberBlocking, geschnitten) ---
    // Der Server schreibt die Folge in ps.saberBlocked / ps.saberBounceMove (kontaktFolge); der naechste Pmove spielt
    // den Abpraller, die Parade oder die gebrochene Parade und setzt saberBlocked zurueck.
    const auto bisZumSchlag = [](KampfFigur& f, int& i, KampfTaktAusgabe& aus) {
        for (; i < 400; ++i) {
            KampfTaktEingabe e = gehend(127);
            e.zeit = 1000 + i * kKampfDenkMs;
            f.takt(e, aus);
            if (aus.schlag) {
                ++i;
                return true;
            }
        }
        return false;
    };
    const auto animGruppe = [](const std::string& torso, char art) {
        // BOTH_<art><Stufe>_...: B Abpraller (bounce), P Parade, H gebrochene Parade, K Knockaway, D Ablenkung, V/R/T Uebergaenge
        return torso.size() > 7 && torso.compare(0, 5, "BOTH_") == 0 && torso[5] == art && torso[6] >= '1' && torso[6] <= '9' &&
               torso[7] == '_';
    };
    {
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(0x1234));
        KampfTaktAusgabe aus;
        int i = 0;
        const bool imSchlag = bisZumSchlag(*f, i, aus);
        const std::string schlag = aus.torso;
        const bool gesetzt = f->kontaktFolge("BLOCKED_ATK_BOUNCE", "");
        KampfTaktEingabe e = gehend(127);
        e.zeit = 1000 + i * kKampfDenkMs;
        f->takt(e, aus);
        ++i;
        bool start = false;
        for (const KampfAnimStart& s : aus.starts) { start = start || (s.torso && s.anim == aus.torso); }
        pruefe(imSchlag && gesetzt && animGruppe(aus.torso, 'B') && start && aus.unerwartet.empty(),
               r + "nach BLOCKED_ATK_BOUNCE mitten im Schlag (" + schlag + ") spielt der naechste Pmove den Abpraller (" + aus.torso +
                   (aus.unerwartet.empty() ? std::string(")") : "), unerwartet " + aus.unerwartet.front()));
        pruefe(f->geblockt() == "BLOCKED_NONE", r + "der Pmove setzt saberBlocked zurueck (" + f->geblockt() + ")");
        // danach geht der Kampf weiter: neue Schlaege, nichts Unerreichbares
        int schlaege = 0;
        bool vorher = true;
        std::string unerwartet;
        for (int k = 0; k < 200; ++k, ++i) {
            e = gehend(127);
            e.zeit = 1000 + i * kKampfDenkMs;
            f->takt(e, aus);
            if (aus.schlag && !vorher) { ++schlaege; }
            vorher = aus.schlag;
            if (!aus.unerwartet.empty() && unerwartet.empty()) { unerwartet = aus.unerwartet.front(); }
        }
        pruefe(schlaege >= 3 && unerwartet.empty(), r + "nach dem Abpraller greift die Figur weiter an (" + std::to_string(schlaege) +
                                                        " Schlaege in 10 s)" + (unerwartet.empty() ? "" : ", unerwartet " + unerwartet));
    }
    {
        // die gebrochene Parade: der Server gibt den Zug mit (PM_BrokenParryForAttack) oder PM_SaberBlocking waehlt ihn
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(0x1234));
        KampfTaktAusgabe aus;
        int i = 0;
        const bool imSchlag = bisZumSchlag(*f, i, aus);
        const bool gesetzt = f->kontaktFolge("BLOCKED_PARRY_BROKEN", "LS_H1_T_");
        KampfTaktEingabe e = gehend(127);
        e.zeit = 1000 + i * kKampfDenkMs;
        f->takt(e, aus);
        pruefe(imSchlag && gesetzt && animGruppe(aus.torso, 'H') && aus.unerwartet.empty(),
               r + "nach BLOCKED_PARRY_BROKEN mit LS_H1_T_ spielt der naechste Pmove die gebrochene Parade (" + aus.torso + ")");
        pruefe(!f->kontaktFolge("BLOCKED_GIBT_ES_NICHT", "") && !f->kontaktFolge("BLOCKED_TOP", "LS_GIBT_ES_NICHT"),
               r + "kontaktFolge weist unbekannte Namen ab");
    }
    {
        // die Parade: eine Figur, die nicht angreift, bekommt BLOCKED_TOP - der Pmove spielt die Parade oben
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), figurWerte(0x1234));
        KampfTaktAusgabe aus;
        KampfTaktEingabe e = gehend(0);
        e.feuer = false;
        for (int i = 0; i < 4; ++i) {
            e.zeit = 1000 + i * kKampfDenkMs;
            f->takt(e, aus);
        }
        const bool gesetzt = f->kontaktFolge("BLOCKED_TOP", "");
        e.zeit = 1000 + 4 * kKampfDenkMs;
        f->takt(e, aus);
        pruefe(gesetzt && animGruppe(aus.torso, 'P') && aus.unerwartet.empty() && f->geblockt() == "BLOCKED_NONE",
               r + "nach BLOCKED_TOP ohne eigenen Angriff spielt der naechste Pmove die Parade (" + aus.torso + ")" +
                   (aus.unerwartet.empty() ? std::string() : ", unerwartet " + aus.unerwartet.front()));
    }
    // --- Stufe 2: die Entscheidung des Servers nach einem Klingenkontakt (kontakt: zwei Stuecke aus WP_SaberDamageTrace) ---
    // Zwei Figuren stehen sich gegenueber (64 Einheiten), die Klinge von A trifft die von B auf halbem Weg des Schwungs.
    const auto lageVon = [](float x, float gier, float richtungY) {
        KampfLage l;
        l.ort[0] = x;
        l.winkel[1] = gier;
        KampfKlinge& k = l.klinge[0][0];
        k.aktiv = true;
        k.laenge = 40.0F;
        k.laengeAlt = 40.0F;
        const float vor = gier < 90.0F ? 1.0F : -1.0F;   // Blick nach +x oder nach -x
        k.mp[0] = x + vor * 12.0F;
        k.mp[2] = 30.0F;
        k.mpAlt[0] = x + vor * 12.0F;
        k.mpAlt[2] = 32.0F;
        k.md[0] = vor * 0.8F;
        k.md[1] = richtungY;
        k.md[2] = 0.2F;
        k.mdAlt[0] = vor * 0.6F;
        k.mdAlt[1] = richtungY * 1.3F;
        k.mdAlt[2] = 0.5F;
        return l;
    };
    const auto parade = [](const std::string& wert) {
        return wert == "BLOCKED_UPPER_RIGHT" || wert == "BLOCKED_UPPER_LEFT" || wert == "BLOCKED_LOWER_RIGHT" ||
               wert == "BLOCKED_LOWER_LEFT" || wert == "BLOCKED_TOP";
    };
    const auto treffer = [](int zeit) {
        KampfKontaktEingabe k;
        k.zeit = zeit;
        k.hitFraction = 0.5F;
        k.ort[0] = 32.0F;
        k.ort[2] = 34.0F;
        k.normale[2] = 1.0F;
        return k;
    };
    {
        // beide mitten im Schlag: der Treffende prallt ab, der Getroffene schlaegt weiter
        KampfFigurWerte wa = figurWerte(0x1234);
        KampfFigurWerte wb = figurWerte(0x4321);
        wb.nummer = 2;
        const std::unique_ptr<KampfFigur> fa = kampfFigur(kampfRegeln(md), wa);
        const std::unique_ptr<KampfFigur> fb = kampfFigur(kampfRegeln(md), wb);
        KampfTaktAusgabe ta;
        KampfTaktAusgabe tb;
        int i = 0;
        bool beide = false;
        for (; i < 800 && !beide; ++i) {
            KampfTaktEingabe e = gehend(127);
            e.zeit = 1000 + i * kKampfDenkMs;
            fa->takt(e, ta);
            fb->takt(e, tb);
            beide = ta.schlag && tb.schlag;
        }
        const int zeit = 1000 + (i - 1) * kKampfDenkMs;
        fa->lageSetzen(lageVon(0.0F, 0.0F, 0.4F));
        fb->lageSetzen(lageVon(64.0F, 180.0F, -0.4F));
        KampfKontaktAusgabe k;
        fa->kontakt(*fb, treffer(zeit), k);
        const std::string nachA = fa->geblockt();
        const std::string nachB = fb->geblockt();
        pruefe(beide && nachA == "BLOCKED_ATK_BOUNCE" && nachB == "BLOCKED_NONE" && k.unerwartet.empty(),
               r + "Kontakt, beide im Schlag: der Treffende bekommt BLOCKED_ATK_BOUNCE (" + nachA + "), der Getroffene nichts (" + nachB +
                   ")" + (k.unerwartet.empty() ? std::string() : ", unerwartet " + k.unerwartet.front()));
        pruefe(k.klang == KampfKontaktAusgabe::Klang::Block && k.effekt, r + "Kontakt, beide im Schlag: Klang des Blocks und Effekt am Ort");
        KampfTaktEingabe e = gehend(127);
        e.zeit = zeit + kKampfDenkMs;
        fa->takt(e, ta);
        fb->takt(e, tb);
        pruefe((animGruppe(ta.torso, 'B') || animGruppe(ta.torso, 'D')) && ta.unerwartet.empty() && tb.schlag,
               r + "danach spielt der Treffende den Abpraller oder die Ablenkung (" + ta.torso + "), der Getroffene schlaegt weiter (" +
                   tb.torso + ")");
    }
    const auto gegenStehenden = [&](const KampfRegeln& regeln, std::string& nachB, std::string& animB, std::string& unerwartet) {
        KampfFigurWerte wa = figurWerte(0x1234);
        KampfFigurWerte wb = figurWerte(0x4321);
        wb.nummer = 2;
        const std::unique_ptr<KampfFigur> fa = kampfFigur(regeln, wa);
        const std::unique_ptr<KampfFigur> fb = kampfFigur(regeln, wb);
        KampfTaktAusgabe ta;
        KampfTaktAusgabe tb;
        KampfTaktEingabe still = gehend(0);
        still.feuer = false;
        int i = 0;
        bool schlag = false;
        for (; i < 800 && !schlag; ++i) {
            KampfTaktEingabe e = gehend(127);
            e.zeit = 1000 + i * kKampfDenkMs;
            still.zeit = e.zeit;
            fa->takt(e, ta);
            fb->takt(still, tb);
            schlag = ta.schlag;
        }
        const int zeit = 1000 + (i - 1) * kKampfDenkMs;
        fa->lageSetzen(lageVon(0.0F, 0.0F, 0.4F));
        fb->lageSetzen(lageVon(64.0F, 180.0F, -0.4F));
        KampfKontaktAusgabe k;
        fa->kontakt(*fb, treffer(zeit), k);
        nachB = fb->geblockt();
        if (!k.unerwartet.empty()) { unerwartet = k.unerwartet.front(); }
        still.zeit = zeit + kKampfDenkMs;
        fb->takt(still, tb);
        animB = tb.torso;
        if (!tb.unerwartet.empty() && unerwartet.empty()) { unerwartet = tb.unerwartet.front(); }
        return schlag;
    };
    {
        // der Getroffene steht mit brennender Klinge und greift nicht an: OpenJK pariert, Movie Duels im Kinomodus nicht
        std::string nachB;
        std::string animB;
        std::string unerwartet;
        const bool schlag = gegenStehenden(kampfRegeln(md), nachB, animB, unerwartet);
        if (md) {
            pruefe(schlag && !parade(nachB) && !animGruppe(animB, 'P') && unerwartet.empty(),
                   r + "Kontakt gegen einen Stehenden im Kinomodus: keine Parade (g_cinematicblocking 1) - saberBlocked " + nachB +
                       ", danach " + animB + (unerwartet.empty() ? std::string() : ", unerwartet " + unerwartet));
            KampfRegeln mitParade = kampfRegeln(true);
            mitParade.kinoOhneParade = false;
            std::string nachB2;
            std::string animB2;
            std::string unerwartet2;
            const bool schlag2 = gegenStehenden(mitParade, nachB2, animB2, unerwartet2);
            // Movie Duels: WP_SaberBlockNonRandom spielt die Parade sofort ueber NPC_SetAnim (wp_saber.cpp:18571 ff.), nicht
            // ueber ps.saberBlocked wie OpenJK - zu sehen ist sie an der Animation.
            pruefe(schlag2 && (animGruppe(animB2, 'P') || animGruppe(animB2, 'K') || animGruppe(animB2, 'H')) && animB2 != animB &&
                       unerwartet2.empty(),
                   r + "derselbe Kontakt mit g_cinematicblocking 0 (Schalter des Regelwerks): der Getroffene wehrt ab - danach " +
                       animB2 + " (saberBlocked " + nachB2 + ")" +
                       (unerwartet2.empty() ? std::string() : ", unerwartet " + unerwartet2));
        } else {
            pruefe(schlag && nachB != "BLOCKED_NONE" && (animGruppe(animB, 'P') || animGruppe(animB, 'H') || animGruppe(animB, 'K')) &&
                       unerwartet.empty(),
                   r + "Kontakt gegen einen Stehenden: er wehrt ab (Parade, Knockaway oder gebrochene Parade) - saberBlocked " + nachB +
                       ", danach " + animB + (unerwartet.empty() ? std::string() : ", unerwartet " + unerwartet));
        }
    }
}

// --- KAMPF a: Machtkraefte aus dem Skript (SET_FORCE_LIGHTNING ...) ------------------------------------------------
// Eine Figur wie emp1 (md_fas): ohne Waffe, FP_LIGHTNING der .npc, nur Kraefte (kein SET_FIRE_WEAPON). BHED_KAMPF_MACHT=0
// nimmt ihr die Kraefte wie in der Vorschau (Rot-Lauf).
KampfFigurWerte werferWerte(int stufe, const std::string& waffe = "WP_NONE", int haltungBilder = 16) {
    KampfFigurWerte w = figurWerte(5);
    // die Haltungen des Blitzes laufen im Kreis (loopFrames 0 in der animation.cfg), alle anderen nicht
    w.anim = [haltungBilder](const std::string& n) {
        const bool haltung = n.find("LIGHTNING_HOLD") != std::string::npos;
        KampfAnimMass m{haltung ? haltungBilder : 16, 50};
        m.schleife = haltung ? 0 : -1;
        return m;
    };
    w.nummer = 3;
    w.klasse = "CLASS_REBORN";
    w.waffe = waffe;
    if (stufe > 0) { w.kraefte["FP_LIGHTNING"] = stufe; }
    w.macht = kampfMachtAn();
    w.kaempft = false;
    w.schwert[0].an = waffe == "WP_SABER";
    return w;
}
KampfTaktEingabe stehend(int zeit) {
    KampfTaktEingabe e;
    e.zeit = zeit;
    e.beine = "BOTH_STAND1";
    e.klingeAn = false;
    e.lageDa = true;
    e.winkel[1] = 0.0F;   // Blick nach +x
    e.handL[0] = 10.0F;
    e.handL[2] = 40.0F;
    e.handR[0] = 10.0F;
    e.handR[1] = -8.0F;
    e.handR[2] = 40.0F;
    e.auge[2] = 36.0F;
    return e;
}
KampfZiel zielVor(int nummer, float x, float y) {
    KampfZiel z;
    z.nummer = nummer;
    z.ort[0] = x;
    z.ort[1] = y;
    z.klasse = "CLASS_REBEL";
    z.team = "TEAM_PLAYER";
    z.waffe = "WP_BLASTER";
    z.beine = "BOTH_STAND1";
    z.torso = "BOTH_STAND1";
    z.anim = [](const std::string&) { return KampfAnimMass{16, 50}; };
    return z;
}
struct MachtLauf {
    std::vector<KampfTaktAusgabe> takte;
    std::vector<std::string> unerwartet;
};
// Denkbilder ab 1000 ms; `an` und `aus`: in welchem Denkbild das Skript den Blitz an- bzw. abschaltet; `ziele` je Denkbild.
MachtLauf machtLauf(bool md, const KampfFigurWerte& w, int denkbilder, int an, int aus, const std::vector<KampfZiel>& ziele = {},
                    int stufeSetzen = -1) {
    MachtLauf l;
    const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), w);
    if (!f) { return l; }
    for (int i = 0; i < denkbilder; ++i) {
        KampfTaktEingabe e = stehend(1000 + i * kKampfDenkMs);
        if (i == an && stufeSetzen >= 0) { e.macht.push_back({"FP_LIGHTNING", true, stufeSetzen}); }
        if (i == an) { e.macht.push_back({"FP_LIGHTNING", false, 1}); }
        if (i == aus) { e.macht.push_back({"FP_LIGHTNING", false, 0}); }
        e.ziele = ziele;
        KampfTaktAusgabe a;
        f->takt(e, a);
        for (const std::string& u : a.unerwartet) { l.unerwartet.push_back(u); }
        l.takte.push_back(std::move(a));
    }
    return l;
}
std::string startsText(const KampfTaktAusgabe& a) {
    std::string s;
    for (const KampfAnimStart& st : a.starts) { s += (st.torso ? "T:" : "B:") + st.anim + (st.macht ? "*" : "") + " "; }
    return s;
}
bool hatStart(const MachtLauf& l, const std::string& anim, int ab = 0) {
    for (std::size_t i = static_cast<std::size_t>(std::max(ab, 0)); i < l.takte.size(); ++i) {
        for (const KampfAnimStart& st : l.takte[i].starts) {
            if (st.anim == anim && st.torso) { return true; }
        }
    }
    return false;
}

void machtProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    // --- der Blitz am Werfer: Stufe 3 ohne Waffe = mit beiden Haenden; die Haltung laenger als der Blitz ---
    {
        const MachtLauf l = machtLauf(md, werferWerte(3, "WP_NONE", 200), 60, 0, 30);
        if (l.takte.empty()) {
            pruefe(false, r + "keine Figur");
            return;
        }
        const KampfTaktAusgabe& erst = l.takte.front();
        int an = 0;
        int letzteAn = -1;
        std::string folge;
        for (std::size_t i = 0; i < l.takte.size(); ++i) {
            if (l.takte[i].blitz != 0) {
                ++an;
                letzteAn = static_cast<int>(i);
            }
            folge += std::to_string(l.takte[i].blitz);
            for (const KampfAnimStart& st : l.takte[i].starts) {
                if (st.torso) { folge += "[" + st.anim + "]"; }
            }
        }
        std::string klaenge;
        for (const KampfMachtKlang& k : erst.machtKlaenge) { klaenge += k.datei + "@" + std::to_string(k.kanal) + " "; }
        const std::string klang = md ? "sound/weapons/force/lightning3.mp3" : "sound/weapons/force/lightning.wav";
        // ForceLightningAnim (wp_saber.cpp:10874 OJ): ist der Oberkoerper nicht schon in der Anfangsanimation, gleich die Haltung
        pruefe(erst.blitz == 3 && hatStart(l, "BOTH_FORCE_2HANDEDLIGHTNING_HOLD") && erst.machtPhase,
               r + "SET_FORCE_LIGHTNING true: im naechsten Denkbild ForceLightning - der Blitz mit beiden Haenden (Stufe 3, keine "
                   "Waffe), Oberkoerper " + startsText(erst));
        pruefe(klaenge.find(klang + "@7") != std::string::npos,
               r + "ForceLightning spielt " + klang + " auf CHAN_BODY - gemeldet: " + klaenge);
        bool schleife = false;
        for (const KampfTaktAusgabe& a : l.takte) { schleife = schleife || !a.schleife.empty(); }
        pruefe(schleife, r + "der Blitz haelt eine Schleife auf s.loopSound (" + l.takte[5].schleife + ")");
        // Das Skript schaltet in Denkbild 30 ab (wirkt in 30): der Blitz laeuft noch bis forcePowerDuration (500 ms nach dem
        // letzten Halten in Denkbild 29, wp_saber.cpp:13853 OJ / :47686 MD) und endet dann mit der Loslass-Animation. Movie
        // Duels kostet der Blitz Punkte (WP_LightningDrain, 25 je Sekunde, mit beiden Haenden doppelt, :40916) - nach 1,5 s
        // reichen sie nicht mehr (WP_ForcePowerAvailable).
        pruefe(letzteAn >= 38 && letzteAn <= 41 && an == letzteAn + 1,
               r + "nach SET_FORCE_LIGHTNING false (Denkbild 30) endet der Blitz um Denkbild 40 (bis " + std::to_string(letzteAn) +
                   ", " + std::to_string(an) + " Denkbilder an; je Denkbild: " + folge + ")");
        // Ohne "false": OpenJK haelt ihn, solange das Skript ihn haelt (NPCs zahlen keine Punkte, WP_ForcePowerDrain
        // wp_saber.cpp:12639); Movie Duels zieht je Sekunde 25 Punkte ab, mit beiden Haenden 50 (WP_LightningDrain :40916,
        // WP_ForcePowerDrain :45709 auch fuer NPCs) - von 99 Punkten nach dem Start reicht es bis Denkbild 40
        // (WP_ForcePowerAvailable braucht 1, forcePowerNeeded[FP_LIGHTNING]).
        const MachtLauf ohneAus = machtLauf(md, werferWerte(3, "WP_NONE", 200), 80, 0, -1);
        int dauer = 0;
        for (const KampfTaktAusgabe& a : ohneAus.takte) { dauer += a.blitz != 0 ? 1 : 0; }
        if (md) {
            pruefe(dauer >= 38 && dauer <= 42,
                   r + "ohne SET_FORCE_LIGHTNING false: die Punkte reichen fuer " + std::to_string(dauer) + " Denkbilder (WP_LightningDrain)");
        } else {
            pruefe(dauer == 80, r + "ohne SET_FORCE_LIGHTNING false: der Blitz haelt alle " + std::to_string(dauer) + " von 80 Denkbildern");
        }
        pruefe(hatStart(l, "BOTH_FORCE_2HANDEDLIGHTNING_RELEASE"),
               r + "WP_ForcePowerStop: die Loslass-Animation BOTH_FORCE_2HANDEDLIGHTNING_RELEASE");
        const bool spaeterLeer = l.takte.back().schleife.empty() && l.takte.back().blitz == 0;
        pruefe(spaeterLeer, r + "danach kein Blitz und keine Schleife mehr");
        pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim Blitz" +
                                         (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    }
    // --- eine kurze Haltung: nach ihrem Timer setzt PM_TorsoAnimation den Oberkoerper zurueck (bg_panimate.cpp:5724 OJ),
    //     im naechsten Denkbild startet ForceLightningAnim sie neu ---
    if (!md) {
        const MachtLauf l = machtLauf(md, werferWerte(3, "WP_NONE", 8), 30, 0, -1);
        int neu = 0;
        int zurueck = 0;
        for (const KampfTaktAusgabe& a : l.takte) {
            for (const KampfAnimStart& st : a.starts) {
                if (!st.torso) { continue; }
                if (st.anim == "BOTH_FORCE_2HANDEDLIGHTNING_HOLD") { ++neu; }
                if (st.anim == "BOTH_STAND1") { ++zurueck; }
            }
        }
        pruefe(neu >= 3 && zurueck >= 2,
               r + "eine kurze Haltung (8 Bilder) beginnt immer wieder neu: " + std::to_string(neu) + " mal die Haltung, " +
                   std::to_string(zurueck) + " mal dazwischen der Oberkoerper der Beine");
    }
    // --- Stufe 2 mit brennendem Schwert: eine Hand, die Linie ---
    {
        KampfFigurWerte w = werferWerte(2, "WP_SABER");
        const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), w);
        KampfTaktEingabe e = stehend(1000);
        e.klingeAn = true;
        e.macht.push_back({"FP_LIGHTNING", false, 1});
        KampfTaktAusgabe a;
        f->takt(e, a);
        pruefe(a.blitz == 1, r + "Stufe 2 mit Schwert: die Linie an der linken Hand (blitz " + std::to_string(a.blitz) + ", " + startsText(a) + ")");
    }
    // --- SET_FORCE_LIGHTNING_LEVEL setzt die Stufe zur Laufzeit (Q3_SetForcePowerLevel) ---
    {
        const MachtLauf l = machtLauf(md, werferWerte(0), 4, 0, -1, {}, 3);
        pruefe(!l.takte.empty() && l.takte.front().blitz == 3,
               r + "ohne Kraft in der .npc, aber SET_FORCE_LIGHTNING_LEVEL 3 davor: der Blitz kommt (forcePowersKnown)");
        const MachtLauf ohne = machtLauf(md, werferWerte(0), 4, 0, -1);
        pruefe(!ohne.takte.empty() && ohne.takte.front().blitz == 0 && ohne.takte.front().starts.empty(),
               r + "ohne FP_LIGHTNING bleibt SET_FORCE_LIGHTNING wirkungslos (WP_ForcePowerUsable)");
    }
    // --- das Ziel: vor dem Werfer geschockt, hinter ihm nicht, SCF_NO_FORCE nie ---
    {
        std::vector<KampfZiel> ziele = {zielVor(7, 120.0F, 0.0F), zielVor(8, -120.0F, 0.0F), zielVor(9, 100.0F, 30.0F)};
        ziele[2].keineMacht = true;
        const MachtLauf l = machtLauf(md, werferWerte(3), 12, 0, -1, ziele);
        int vorn = 0;
        int hinten = 0;
        int ohne = 0;
        int schockBis = 0;
        int klang = 0;
        for (std::size_t i = 0; i < l.takte.size(); ++i) {
            for (const KampfZielFolge& z : l.takte[i].ziele) {
                if (z.nummer == 7 && z.schockBis > 0) {
                    ++vorn;
                    schockBis = z.schockBis - (1000 + static_cast<int>(i) * kKampfDenkMs);
                }
                if (z.nummer == 8) { ++hinten; }
                if (z.nummer == 9) { ++ohne; }
            }
            for (const KampfMachtKlang& k : l.takte[i].machtKlaenge) {
                if (k.figur == 7 && k.datei.find("lightninghit") != std::string::npos) { ++klang; }
            }
        }
        pruefe(vorn >= 10 && hinten == 0 && ohne == 0,
               r + "ForceShootLightning (Bogen, 512 Einheiten, Kegel dot >= 0.5): das Ziel vorn wird geschockt (" +
                   std::to_string(vorn) + " von 12 Denkbildern), das dahinter nicht (" + std::to_string(hinten) +
                   "), das mit SET_NO_FORCE nicht (" + std::to_string(ohne) + ")");
        // PW_SHOCKED: OpenJK 500 ms (wp_saber.cpp:11149), Movie Duels 1500 ms (wp_saber.cpp:39011 MD)
        const int schockSoll = md ? 1500 : 500;
        pruefe(schockBis == schockSoll, r + "PW_SHOCKED nach dem Treffer: " + std::to_string(schockSoll) + " ms (gemessen " +
                                            std::to_string(schockBis) + ")");
        pruefe(klang >= 1, r + "lightninghit<1-3>.wav am Ziel in etwa jedem dritten Denkbild (" + std::to_string(klang) + ")");
        pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares mit Zielen" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    }
    // --- ein Boss widersteht (OpenJK: BOTH_RESISTPUSH, wp_saber.cpp:11033-11048) ---
    if (!md) {
        std::vector<KampfZiel> ziele = {zielVor(7, 120.0F, 0.0F)};
        ziele[0].boss = true;
        const MachtLauf l = machtLauf(md, werferWerte(3), 6, 0, -1, ziele);
        bool widersteht = false;
        for (const KampfTaktAusgabe& a : l.takte) {
            for (const KampfZielFolge& z : a.ziele) {
                for (const KampfAnimStart& s : z.starts) { widersteht = widersteht || s.anim == "BOTH_RESISTPUSH"; }
            }
        }
        pruefe(widersteht, r + "ein Boss (NPCAI_BOSS_CHARACTER) widersteht dem Blitz mit BOTH_RESISTPUSH");
    }
}

// --- KAMPF a3: der Stoss (SET_FORCE_PUSH_FAKE, SET_FORCE_PUSH) ------------------------------------------------------
// Ein Werfer mit FP_PUSH der .npc (Stufe), ohne Waffe, nur Kraefte.
KampfFigurWerte stosserWerte(int stufe) {
    KampfFigurWerte w = werferWerte(0);
    w.kraefte.clear();
    if (stufe > 0) { w.kraefte["FP_PUSH"] = stufe; }
    return w;
}
struct StossBefehl {
    int denkbild = 0;
    bool sofort = true;   // SET_FORCE_PUSH_FAKE (sonst SET_FORCE_PUSH)
    int wert = 1;
};
MachtLauf stossLauf(bool md, const KampfFigurWerte& w, int denkbilder, const std::vector<StossBefehl>& befehle,
                    const std::vector<KampfZiel>& ziele) {
    MachtLauf l;
    const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), w);
    if (!f) { return l; }
    for (int i = 0; i < denkbilder; ++i) {
        KampfTaktEingabe e = stehend(1000 + i * kKampfDenkMs);
        for (const StossBefehl& b : befehle) {
            if (b.denkbild != i) { continue; }
            if (b.sofort) {
                e.machtSofort.push_back({"PUSH_FAKE", false, b.wert});
            } else {
                e.macht.push_back({"FP_PUSH", false, b.wert});
            }
        }
        e.ziele = ziele;
        KampfTaktAusgabe a;
        f->takt(e, a);
        for (const std::string& u : a.unerwartet) { l.unerwartet.push_back(u); }
        l.takte.push_back(std::move(a));
    }
    return l;
}
std::string zielText(const MachtLauf& l, int nummer) {
    std::string s;
    for (std::size_t i = 0; i < l.takte.size(); ++i) {
        for (const KampfZielFolge& f : l.takte[i].ziele) {
            if (f.nummer != nummer) { continue; }
            s += std::to_string(i) + ":";
            for (const KampfAnimStart& st : f.starts) { s += (st.torso ? "T:" : "B:") + st.anim + " "; }
            if (f.schliereBis > 0) { s += "Schliere(" + std::to_string(f.schliereBis) + ") "; }   // KAMPF a3b
            if (f.geworfen) {
                s += "Wurf(" + std::to_string(static_cast<int>(f.wurf[0])) + "," + std::to_string(static_cast<int>(f.wurf[1])) + "," +
                     std::to_string(static_cast<int>(f.wurf[2])) + ";" + std::to_string(f.wurfZeit) + ") ";
            }
        }
    }
    return s;
}

void stossProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    // ForceThrow (wp_saber.cpp:9053 OJ) bzw. ForceThrow_JKA (Movie Duels: push.mp3)
    const std::string klang = md ? "sound/weapons/force/push.mp3" : "sound/weapons/force/push.wav";
    // --- SET_FORCE_PUSH_FAKE: sofort im Denkbild des Befehls (Q3_Interface.cpp:9502 OJ, :10210 MD -> ForceThrow(_JKA) fake) ---
    {
        const std::vector<KampfZiel> ziele{zielVor(7, 100.0F, 0.0F), zielVor(8, -100.0F, 0.0F)};
        const MachtLauf l = stossLauf(md, stosserWerte(3), 30, {{2, true, 1}}, ziele);
        if (l.takte.size() < 30) {
            pruefe(false, r + "keine Figur fuer den Stoss");
            return;
        }
        const KampfTaktAusgabe& s = l.takte[2];
        std::string klaenge;
        for (const KampfMachtKlang& k : s.machtKlaenge) { klaenge += k.datei + "@" + std::to_string(k.kanal) + " "; }
        bool beine = false;
        for (const KampfAnimStart& st : s.starts) { beine = beine || (!st.torso && st.anim == "BOTH_FORCEPUSH"); }
        pruefe(l.takte[1].stossBis == 0 && s.stossBis > 1100 && hatStart(l, "BOTH_FORCEPUSH", 2) && beine &&
                   s.machtPhase,
               r + "SET_FORCE_PUSH_FAKE: ForceThrow im Denkbild des Befehls - BOTH_FORCEPUSH im Stand mit den Beinen (SETANIM_BOTH), "
                   "das Bild bis " + std::to_string(s.stossBis) + " (level.time + torsoAnimTimer + 500); " + startsText(s));
        pruefe(klaenge.find(klang + "@0") != std::string::npos, r + "G_Sound " + klang + " - gemeldet: " + klaenge);
        // fake: jedes Ziel im Kegel widersteht (WP_ResistForcePush), keins wird geworfen; das Ziel dahinter merkt nichts
        const std::string vorn = zielText(l, 7);
        const std::string hinten = zielText(l, 8);
        pruefe(vorn.find("BOTH_RESISTPUSH") != std::string::npos && vorn.find("Wurf") == std::string::npos && hinten.empty(),
               r + "fake: das Ziel vor dem Werfer widersteht (" + vorn + "), das dahinter nicht (" + hinten + ")");
        // KAMPF a3b: wer widersteht, bekommt forcePushTime = level.time + 600 (WP_ResistForcePush, wp_saber.cpp:8469 OJ, :26088 MD)
        pruefe(vorn.find("Schliere(" + std::to_string(1000 + 2 * kKampfDenkMs + 600) + ")") != std::string::npos,
               r + "fake: das widerstehende Ziel zeigt 600 ms die Schlieren am Koerper (forcePushTime): " + vorn);
        int stoesse = 0;
        for (const KampfTaktAusgabe& a : l.takte) { stoesse += a.stossBis > 0 ? 1 : 0; }
        pruefe(stoesse == 1, r + "ein Befehl, ein Stoss (" + std::to_string(stoesse) + ")");
        pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim Stoss" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    }
    // --- jede Zeile ein Stoss, auch "false" (der Wert wird nicht gelesen); zwei Zeilen im Abstand von 2 s ---
    {
        const MachtLauf l = stossLauf(md, stosserWerte(3), 70, {{2, true, 1}, {42, true, 0}}, {});
        int stoesse = 0;
        for (const KampfTaktAusgabe& a : l.takte) { stoesse += a.stossBis > 0 ? 1 : 0; }
        pruefe(stoesse == 2, r + "SET_FORCE_PUSH_FAKE \"false\" stoesst auch (" + std::to_string(stoesse) + " Stoesse)");
        // md_tfu/cin1: "true", 100 ms spaeter "false" - der zweite kommt in die Sperre des ersten: ForceThrow setzt einem NPC
        // forcePowerDebounce[FP_PUSH] = level.time + torsoAnimTimer + 500 (wp_saber.cpp:10022 OJ, :28474 MD) und kehrt solange
        // zurueck (:8972 OJ)
        const MachtLauf k = stossLauf(md, stosserWerte(3), 30, {{2, true, 1}, {4, true, 0}}, {});
        int kurz = 0;
        for (const KampfTaktAusgabe& a : k.takte) { kurz += a.stossBis > 0 ? 1 : 0; }
        pruefe(kurz == 1, r + "zwei Zeilen im Abstand von 100 ms: der zweite Stoss faellt in forcePowerDebounce[FP_PUSH] des ersten (" +
                              std::to_string(kurz) + " Stoss)");
    }
    // --- ohne FP_PUSH der .npc: forcePushPullRadius[0] == 0 - kein Stoss ---
    {
        const MachtLauf l = stossLauf(md, stosserWerte(0), 10, {{2, true, 1}}, {});
        bool etwas = false;
        for (const KampfTaktAusgabe& a : l.takte) { etwas = etwas || a.stossBis > 0 || !a.starts.empty(); }
        pruefe(!etwas, r + "ohne FP_PUSH kein Stoss (forcePushPullRadius[0] == 0)");
    }
    // --- SET_FORCE_PUSH "true": WP_CheckForcedPowers -> ForceThrow im naechsten Denkbild, einmal; das Ziel faellt und fliegt ---
    {
        std::vector<KampfZiel> ziele{zielVor(7, 80.0F, 0.0F)};
        ziele[0].rang = "crewman";
        const MachtLauf l = stossLauf(md, stosserWerte(3), 30, {{2, false, 1}}, ziele);
        int stoesse = 0;
        int erster = -1;
        for (std::size_t i = 0; i < l.takte.size(); ++i) {
            if (l.takte[i].stossBis > 0) {
                ++stoesse;
                if (erster < 0) { erster = static_cast<int>(i); }
            }
        }
        pruefe(stoesse == 1 && erster == 2, r + "SET_FORCE_PUSH true: ein Stoss im Denkbild nach dem Befehl (" + std::to_string(stoesse) +
                                                ", in " + std::to_string(erster) + ")");
        const std::string vorn = zielText(l, 7);
        pruefe(vorn.find("Wurf(") != std::string::npos, r + "das Ziel wird geworfen (G_Throw): " + vorn);
        // KAMPF a3b: ForceThrow setzt dem gestossenen Ziel forcePushTime = level.time + 600 (wp_saber.cpp OJ/MD) - die Schlieren
        pruefe(vorn.find("Schliere(" + std::to_string(1000 + erster * kKampfDenkMs + 600) + ")") != std::string::npos,
               r + "das geworfene Ziel zeigt 600 ms die Schlieren am Koerper (forcePushTime): " + vorn);
        pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim echten Stoss" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    }
}

// --- KAMPF a4: der Griff (SET_FORCE_GRIP) --------------------------------------------------------------------------------
// Ein Werfer mit FP_GRIP der .npc (md_dok_roc: 3), ohne Waffe; das Ziel steht 70 Einheiten vor ihm mit brennendem Schwert. Die
// Vorschau gibt das Ziel je Denkbild neu - hier behaelt es zwischen den Denkbildern EF_FORCE_GRIPPED und die Animationen, die der
// Griff ihm gab, wie kampfMachtZiele es tut (der Ort bleibt hier stehen).
MachtLauf griffLauf(bool md, int stufe, int denkbilder, int an, int aus, float zielX, std::vector<KampfTaktAusgabe>* alle = nullptr) {
    MachtLauf l;
    KampfFigurWerte w = werferWerte(0);
    w.kraefte.clear();
    if (stufe > 0) { w.kraefte["FP_GRIP"] = stufe; }
    const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), w);
    if (!f) { return l; }
    KampfZiel z = zielVor(7, zielX, 0.0F);
    z.waffe = "WP_SABER";
    z.schwertAn = true;
    z.kopfDa = true;
    z.kopf[0] = zielX;
    z.kopf[2] = 56.0F;
    for (int i = 0; i < denkbilder; ++i) {
        KampfTaktEingabe e = stehend(1000 + i * kKampfDenkMs);
        e.handL[2] = 30.0F;
        if (i == an) { e.macht.push_back({"FP_GRIP", false, 1}); }
        if (i == aus) { e.macht.push_back({"FP_GRIP", false, 0}); }
        e.ziele = {z};
        KampfTaktAusgabe a;
        f->takt(e, a);
        for (const std::string& u : a.unerwartet) { l.unerwartet.push_back(u); }
        for (const KampfZielFolge& g : a.ziele) {
            if (g.nummer != 7 || !g.griff) { continue; }
            z.gegriffen = g.gegriffen;
            z.pmZeit = std::max(0, g.pmZeit - kKampfDenkMs);
            z.torso = g.torso;
            z.torsoTimer = std::max(0, g.torsoTimer - kKampfDenkMs);
            z.beine = g.beine;
            z.beineTimer = std::max(0, g.beineTimer - kKampfDenkMs);
            if (g.schwertAus) { z.schwertAn = false; }
        }
        l.takte.push_back(std::move(a));
    }
    (void)alle;
    return l;
}
const KampfZielFolge* griffFolge(const KampfTaktAusgabe& a, int nummer) {
    for (const KampfZielFolge& g : a.ziele) {
        if (g.nummer == nummer) { return &g; }
    }
    return nullptr;
}

void griffProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    const MachtLauf l = griffLauf(md, 3, 50, 2, 30, 80.0F);
    if (l.takte.size() < 50) {
        pruefe(false, r + "keine Figur fuer den Griff");
        return;
    }
    // SET_FORCE_GRIP true: WP_CheckForcedPowers haelt BUTTON_FORCEGRIP, WP_ForcePowersUpdate ruft ForceGrip - die Spur von handLPoint
    // nach vorn (FORCE_GRIP_DIST 512) trifft das Ziel; FP_GRIP aktiv, BOTH_FORCEGRIP_HOLD am Werfer
    const KampfTaktAusgabe& g = l.takte[2];
    pruefe(l.takte[1].griff == 0 && g.griff == 2 && g.griffZiel == 7 && hatStart(l, "BOTH_FORCEGRIP_HOLD", 2) && g.machtPhase,
           r + "SET_FORCE_GRIP: ForceGrip im Denkbild des Befehls greift das Ziel vorn (griff " + std::to_string(g.griff) + ", Ziel " +
               std::to_string(g.griffZiel) + "); " + startsText(g));
    std::string klaenge;
    for (const KampfMachtKlang& k : g.machtKlaenge) { klaenge += std::to_string(k.figur) + ":" + k.datei + "@" + std::to_string(k.kanal) + " "; }
    // Stufe 3 und ein Schwert: das Ziel laesst es fallen bzw. schaltet es aus (SaberDeactivate + saberoffquick.wav, wp_saber.cpp:10812 OJ)
    const KampfZielFolge* z = griffFolge(g, 7);
    pruefe(z != nullptr && z->griff && z->gegriffen && z->schwertAus && klaenge.find("7:sound/weapons/saber/saberoffquick.wav") != std::string::npos,
           r + "das gegriffene Schwert geht aus (saberoffquick.wav auf dem Ziel): " + klaenge);
    // Klang: Movie Duels G_SoundOnEnt( self, CHAN_BODY, grip.wav ) (wp_saber.cpp:36463), Schleife griploop.wav (:47640); OpenJK nur
    // s.loopSound grip.mp3 (wp_saber.cpp:10856)
    if (md) {
        pruefe(klaenge.find(":sound/weapons/force/grip.wav@7") != std::string::npos && l.takte[3].schleife == "sound/weapons/force/griploop.wav",
               r + "grip.wav auf CHAN_BODY, Schleife griploop.wav (" + klaenge + "; " + l.takte[3].schleife + ")");
    } else {
        pruefe(l.takte[3].schleife == "sound/weapons/force/grip.mp3", r + "Schleife grip.mp3 (" + l.takte[3].schleife + ")");
    }
    // das Ziel: BOTH_CHOKE3 am ganzen Koerper (Stufe > 1, mit Schwert die einhaendige Fassung; Movie Duels im Kameramodus ebenso)
    bool torso = false;
    bool beine = false;
    for (const KampfAnimStart& s : z != nullptr ? z->starts : std::vector<KampfAnimStart>{}) {
        torso = torso || (s.torso && s.anim == "BOTH_CHOKE3");
        beine = beine || (!s.torso && s.anim == "BOTH_CHOKE3");
    }
    pruefe(torso && beine, r + "das Ziel wuergt: BOTH_CHOKE3 mit SETANIM_BOTH");
    // die Bewegung: Stufe 3 traegt - gripOrg = handLPoint + dist * Blick (10 Grad nach oben), dist auf 128..256 gekappt; ps.velocity =
    // gripOrg - headPoint, bei einem NPC mit (|v|/3)^2 skaliert (wp_saber.cpp:13650-13670 OJ). Hier: Kopf (80, 0, 56), Hand (10, 0, 30)
    // -> dist 128, gripOrg (136.1, 0, 52.2), v (56.1, 0, -3.8): |v| 56.2, (56.2/3)^2 = 351.
    const float vx = z != nullptr ? z->geschw[0] : 0.0F;
    const float vz = z != nullptr ? z->geschw[2] : 0.0F;
    pruefe(z != nullptr && std::fabs(vx - 350.2F) < 3.0F && std::fabs(vz + 23.7F) < 3.0F && z->pmZeit == 2000,
           r + "der Griff setzt ps.velocity (" + std::to_string(vx) + ", " + std::to_string(vz) + ") und pm_time " +
               std::to_string(z != nullptr ? z->pmZeit : -1));
    if (md) {
        // cg_outcastpusheffect "1" (JKO): force/grip_neck am Knochen "cervical", 3000 ms Schleife - in jedem Denkbild des Griffs
        int hals = 0;
        for (const KampfTaktAusgabe& a : l.takte) {
            for (const KampfMachtEffekt& e : a.machtEffekte) { hals += (e.datei == "force/grip_neck" && e.figur == 7 && e.bolzen == "cervical" && e.dauer == 3000) ? 1 : 0; }
        }
        pruefe(hals >= 25, r + "force/grip_neck am Hals des Ziels, in jedem Denkbild des Griffs (" + std::to_string(hals) + ")");
    }
    // G_Damage am Ziel (MOD_CRUSH) - nur gemeldet (Teil c)
    int schaden = 0;
    for (const KampfTaktAusgabe& a : l.takte) {
        for (const KampfMachtSchaden& s : a.schaden) { schaden += s.figur == 7 ? 1 : 0; }
    }
    pruefe(schaden >= 2, r + "der Griff meldet Schaden am Ziel (" + std::to_string(schaden) + " mal G_Damage)");
    // "false" in Denkbild 30: ForceGrip haelt nicht mehr (forcePowerDuration = level.time + 100), die Kraft endet; WP_ForcePowerStop
    // laesst los - Geschwindigkeit hoechstens 500, Oberkoerper auf holdTime (Stufe 3, Schwert: 600), Beine frei, EV_WATER_CLEAR
    int letzte = -1;
    for (std::size_t i = 0; i < l.takte.size(); ++i) {
        if (l.takte[i].griff == 2) { letzte = static_cast<int>(i); }
    }
    const KampfZielFolge* los = letzte >= 0 && letzte + 1 < static_cast<int>(l.takte.size()) ? griffFolge(l.takte[static_cast<std::size_t>(letzte) + 1], 7) : nullptr;
    std::string losKlang;
    if (letzte >= 0 && letzte + 1 < static_cast<int>(l.takte.size())) {
        for (const KampfMachtKlang& k : l.takte[static_cast<std::size_t>(letzte) + 1].machtKlaenge) { losKlang += std::to_string(k.figur) + ":" + k.datei + " "; }
    }
    pruefe(letzte >= 30 && letzte <= 32 && los != nullptr && los->griff && !los->gegriffen && los->torsoTimer <= 600 && los->beineTimer == 0 &&
               std::sqrt(los->geschw[0] * los->geschw[0] + los->geschw[1] * los->geschw[1] + los->geschw[2] * los->geschw[2]) <= 500.5F &&
               losKlang.find("7:*gasp.wav") != std::string::npos,
           r + "nach \"false\" in Denkbild 30 endet der Griff in Denkbild " + std::to_string(letzte + 1) + " und laesst los (" + losKlang + ")");
    pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim Griff" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    // ohne FP_GRIP der .npc kein Griff; ein Ziel hinter dem Werfer trifft die Spur nicht
    {
        const MachtLauf o = griffLauf(md, 0, 10, 2, -1, 80.0F);
        bool aktiv = false;
        for (const KampfTaktAusgabe& a : o.takte) { aktiv = aktiv || a.griff == 2; }
        const MachtLauf h = griffLauf(md, 3, 10, 2, -1, -80.0F);
        bool hinten = false;
        for (const KampfTaktAusgabe& a : h.takte) { hinten = hinten || a.griff == 2; }
        pruefe(!aktiv && !hinten && h.takte.size() == 10 && h.takte[5].griff == 1,
               r + "ohne FP_GRIP kein Griff; das Ziel hinter dem Werfer wird nicht gegriffen (die Taste bleibt gehalten)");
    }
}
// --- KAMPF a5: Rage, Heilen, Ziehen ---------------------------------------------------------------------------------------------
// Eine Figur mit der Kraft `kraft` der Stufe `stufe`; in Denkbild `an` setzt das Skript SET_FORCE_<Kraft> "true".
MachtLauf kraftLauf(bool md, const std::string& kraft, int stufe, int denkbilder, int an, int gesundheit, int maxGesundheit,
                    const std::string& waffe = "WP_NONE", const std::vector<KampfZiel>& ziele = {}) {
    MachtLauf l;
    KampfFigurWerte w = werferWerte(0, waffe);
    w.kraefte.clear();
    if (stufe > 0) { w.kraefte[kraft] = stufe; }
    w.gesundheit = gesundheit;
    w.maxGesundheit = maxGesundheit;
    const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), w);
    if (!f) { return l; }
    for (int i = 0; i < denkbilder; ++i) {
        KampfTaktEingabe e = stehend(1000 + i * kKampfDenkMs);
        if (i == an) { e.macht.push_back({kraft, false, 1}); }
        e.ziele = ziele;
        KampfTaktAusgabe a;
        f->takt(e, a);
        for (const std::string& u : a.unerwartet) { l.unerwartet.push_back(u); }
        l.takte.push_back(std::move(a));
    }
    return l;
}
std::string klangText(const KampfTaktAusgabe& a) {
    std::string s;
    for (const KampfMachtKlang& k : a.machtKlaenge) { s += std::to_string(k.figur) + ":" + k.datei + "@" + std::to_string(k.kanal) + " "; }
    return s;
}
int effektZahl(const MachtLauf& l, const std::string& datei, const std::string& bolzen, bool stopp, int* dauer = nullptr, int* ab = nullptr) {
    int n = 0;
    for (std::size_t i = 0; i < l.takte.size(); ++i) {
        for (const KampfMachtEffekt& e : l.takte[i].machtEffekte) {
            if (e.datei != datei || e.bolzen != bolzen || e.stopp != stopp || e.figur != 3) { continue; }
            if (n == 0 && dauer != nullptr) { *dauer = e.dauer; }
            if (n == 0 && ab != nullptr) { *ab = static_cast<int>(i); }
            ++n;
        }
    }
    return n;
}

void wutProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    // Stufe 3 (md_wote/cin3: SET_FORCE_RAGE_LEVEL 3), Schwert in der Hand, Gesundheit 100
    const MachtLauf l = kraftLauf(md, "FP_RAGE", 3, 115, 2, 100, 100, "WP_SABER");
    if (l.takte.size() < 115) {
        pruefe(false, r + "keine Figur fuer die Rage");
        return;
    }
    // SET_FORCE_RAGE "true": WP_CheckForcedPowers ruft im Denkbild des Befehls einmal ForceRage (wp_saber.cpp:14218 OJ, :48755 MD)
    // -> WP_ForcePowerStart: FP_RAGE aktiv, rage.mp3 auf CHAN_ITEM, s.loopSound rageloop.wav (:12708-12717 OJ, :45844-45856 MD)
    const KampfTaktAusgabe& a = l.takte[2];
    pruefe(!l.takte[1].wut && a.wut && a.machtPhase && klangText(a).find("3:sound/weapons/force/rage.mp3") != std::string::npos &&
               a.schleife == "sound/weapons/force/rageloop.wav",
           r + "SET_FORCE_RAGE: ForceRage im Denkbild des Befehls, rage.mp3, Schleife rageloop.wav (" + klangText(a) + "; " + a.schleife + ")");
    // Stufe 3: keine Animation (ForceRage animiert nur unter FORCE_LEVEL_3, :12280 OJ)
    pruefe(!hatStart(l, "BOTH_FORCE_RAGE"), r + "Stufe 3 setzt keine Animation (" + startsText(a) + ")");
    // force/rage2 an chestBolt ("thoracic") mit iLoopTime = FORCE_RAGE_DURATION * forceSpeedValue[2] = 5000
    int dauer = -1;
    int ab = -1;
    const int rage2 = effektZahl(l, "force/rage2", "thoracic", false, &dauer, &ab);
    pruefe(rage2 == 1 && dauer == 5000 && ab == 2, r + "force/rage2 an der Brust, 5000 ms Schleife (" + std::to_string(rage2) + " mal, " +
                                                       std::to_string(dauer) + " ms, Denkbild " + std::to_string(ab) + ")");
    if (md) {
        // Movie Duels: CG_PlayEffectBolted("misc/breath.efx", headBolt) am Ende von ForceRage (wp_saber.cpp:42542)
        pruefe(effektZahl(l, "misc/breath.efx", "*head_eyes", false) == 1, r + "misc/breath am Kopf (CG_PlayEffectBolted)");
    }
    // die Dauer: 5000 ms nach dem Start (forcePowerDuration) stoppt WP_ForcePowersUpdate die Kraft - WP_ForcePowerStop:
    // s.loopSound 0, G_StopEffect force/rage2 (:13175-13202 OJ, :46540-46570 MD)
    int letzte = -1;
    for (std::size_t i = 0; i < l.takte.size(); ++i) {
        if (l.takte[i].wut) { letzte = static_cast<int>(i); }
    }
    int stoppAb = -1;
    const int stopp = effektZahl(l, "force/rage2", "thoracic", true, nullptr, &stoppAb);
    const std::string schleifeDanach = letzte >= 0 && letzte + 1 < static_cast<int>(l.takte.size()) ? l.takte[static_cast<std::size_t>(letzte) + 1].schleife : "?";
    pruefe(letzte >= 100 && letzte <= 102 && stopp == 1 && stoppAb == letzte + 1 && schleifeDanach.empty(),
           r + "die Rage endet nach 5000 ms (letztes Denkbild " + std::to_string(letzte) + ", G_StopEffect in " + std::to_string(stoppAb) +
               ", Schleife danach \"" + schleifeDanach + "\")");
    pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares bei der Rage" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    // Stufe 1: die ganze Figur steht fuer die Animation (BOTH_FORCE_RAGE mit SETANIM_BOTH, :12283 OJ); unter 10 Gesundheit keine Rage
    {
        const MachtLauf s1 = kraftLauf(md, "FP_RAGE", 1, 6, 2, 100, 100);
        bool beine = false;
        for (const KampfAnimStart& s : s1.takte.size() > 2 ? s1.takte[2].starts : std::vector<KampfAnimStart>{}) {
            beine = beine || (!s.torso && s.anim == "BOTH_FORCE_RAGE");
        }
        const MachtLauf schwach = kraftLauf(md, "FP_RAGE", 3, 6, 2, 9, 100);
        bool wutSchwach = false;
        for (const KampfTaktAusgabe& t : schwach.takte) { wutSchwach = wutSchwach || t.wut; }
        const MachtLauf ohne = kraftLauf(md, "FP_RAGE", 0, 6, 2, 100, 100);
        bool wutOhne = false;
        for (const KampfTaktAusgabe& t : ohne.takte) { wutOhne = wutOhne || t.wut; }
        pruefe(s1.takte.size() == 6 && hatStart(s1, "BOTH_FORCE_RAGE", 2) && beine && !wutSchwach && !wutOhne,
               r + "Stufe 1: BOTH_FORCE_RAGE am ganzen Koerper; mit 9 Gesundheit und ohne FP_RAGE der .npc keine Rage");
    }
}

void heilProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    // volle Gesundheit: ForceHeal kehrt sofort zurueck (stats[STAT_MAX_HEALTH] <= health, wp_saber.cpp:10198 OJ, :35141 MD) - so in
    // der Vorschau, solange niemand Schaden nimmt (Teil c)
    {
        const MachtLauf v = kraftLauf(md, "FP_HEAL", 2, 6, 2, 100, 100);
        bool heilt = false;
        for (const KampfTaktAusgabe& t : v.takte) { heilt = heilt || t.heilen || !t.machtKlaenge.empty(); }
        pruefe(v.takte.size() == 6 && !heilt && v.unerwartet.empty(), r + "SET_FORCE_HEAL bei voller Gesundheit: nichts geschieht");
    }
    // Stufe 2, 60 von 100: WP_ForcePowerStart (FP_HEAL aktiv, force/heal2 an der Brust, 3000 ms), heal.mp3 auf CHAN_ITEM; der Fall FP_HEAL
    // heilt alle FORCE_HEAL_INTERVAL ms, bis die Gesundheit voll ist, dann WP_ForcePowerStop mit G_StopEffect force/heal2
    const MachtLauf l = kraftLauf(md, "FP_HEAL", 2, 260, 2, 60, 100);
    if (l.takte.size() < 260) {
        pruefe(false, r + "keine Figur zum Heilen");
        return;
    }
    const KampfTaktAusgabe& a = l.takte[2];
    int dauer = -1;
    pruefe(a.heilen && klangText(a).find("3:sound/weapons/force/heal.mp3") != std::string::npos &&
               effektZahl(l, "force/heal2", "thoracic", false, &dauer) == 1 && dauer == 3000,
           r + "ForceHeal bei 60 von 100: FP_HEAL aktiv, heal.mp3, force/heal2 an der Brust (" + klangText(a) + ")");
    int letzte = -1;
    for (std::size_t i = 0; i < l.takte.size(); ++i) {
        if (l.takte[i].heilen) { letzte = static_cast<int>(i); }
    }
    pruefe(letzte > 2 && letzte + 1 < static_cast<int>(l.takte.size()) && effektZahl(l, "force/heal2", "thoracic", true) == 1,
           r + "das Heilen endet (Denkbild " + std::to_string(letzte) + ") mit G_StopEffect force/heal2");
    // Stufe 1: meditieren - BOTH_FORCEHEAL_START am ganzen Koerper (:10235-10242 OJ, :35170 ff. MD)
    {
        const MachtLauf s1 = kraftLauf(md, "FP_HEAL", 1, 6, 2, 60, 100);
        pruefe(s1.takte.size() == 6 && hatStart(s1, "BOTH_FORCEHEAL_START", 2),
               r + "Stufe 1: BOTH_FORCEHEAL_START (" + (s1.takte.size() > 2 ? startsText(s1.takte[2]) : std::string()) + ")");
    }
    pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim Heilen" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
}

void zugProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    // SET_FORCE_PULL "true": WP_CheckForcedPowers ruft einmal ForceThrow( self, qtrue ) (wp_saber.cpp:14186 OJ; Movie Duels im Kameramodus
    // ForceThrow_JKA, :48703 ff.) - BOTH_FORCEPULL, pull.wav bzw. pull.mp3, das Ziel vorn wird zum Werfer gezogen
    const KampfZiel z = zielVor(7, 120.0F, 0.0F);
    const MachtLauf l = kraftLauf(md, "FP_PULL", 3, 20, 2, 100, 100, "WP_NONE", {z});
    if (l.takte.size() < 20) {
        pruefe(false, r + "keine Figur zum Ziehen");
        return;
    }
    const KampfTaktAusgabe& a = l.takte[2];
    // beide Regelwerke: pull.wav (wp_saber.cpp:9031 OJ; ForceThrow_JKA :26969 ff. MD - nur der Stoss hat .mp3)
    const std::string datei = "sound/weapons/force/pull.wav";
    bool gezogen = false;
    float wx = 0.0F;
    for (const KampfZielFolge& f : a.ziele) {
        if (f.nummer == 7 && f.geworfen) {
            gezogen = true;
            wx = f.wurf[0];
        }
    }
    pruefe(a.stossBis > 0 && hatStart(l, "BOTH_FORCEPULL", 2) && klangText(a).find(datei) != std::string::npos,
           r + "SET_FORCE_PULL: ForceThrow mit pull im Denkbild des Befehls, BOTH_FORCEPULL, " + datei + " (" + klangText(a) + ")");
    pruefe(gezogen && wx < 0.0F, r + "das Ziel vorn wird zum Werfer gezogen (ps.velocity x " + std::to_string(wx) + ")");
    pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim Ziehen" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
}
}  // namespace

// --- KAMPF b1: Schuesse - SET_FIRE_WEAPON mit einer Schusswaffe (WeaponThink, PM_Weapon, ClientEvents -> FireWeapon) ---
// Eine Sturmtruppe mit WP_BLASTER (ext_data/weapons.dat aus assets1: ammotype 2, energypershot 1, firetime 350, altenergypershot 2,
// altfiretime 150), die ab Denkbild 0 feuert; die Muendung schreibt cgame (renderInfo.muzzlePoint).
KampfFigurWerte schuetzeWerte(std::uint64_t saat) {
    KampfFigurWerte w = figurWerte(saat);
    w.nummer = 2;
    w.klasse = "CLASS_STORMTROOPER";
    w.rang = "crewman";
    w.waffe = "WP_BLASTER";
    w.schiesst = true;
    w.kaempft = false;
    w.waffenDaten = {{"weapontype", "WP_BLASTER"}, {"ammotype", "2"}, {"energypershot", "1"}, {"firetime", "350"},
                     {"altenergypershot", "2"}, {"altfiretime", "150"}, {"muzzleeffect", "blaster/muzzle_flash"}};
    return w;
}
struct SchussLauf {
    std::vector<KampfTaktAusgabe> takte;
    std::vector<int> schuesse;   // Denkbilder mit EV_FIRE_WEAPON / EV_ALT_FIRE
    std::vector<std::string> unerwartet;
};
SchussLauf schussLauf(bool md, const KampfFigurWerte& w, int denkbilder, const std::map<int, std::vector<KampfWaffenBefehl>>& befehle = {},
                      int feuerBis = 1 << 30) {
    SchussLauf l;
    const std::unique_ptr<KampfFigur> f = kampfFigur(kampfRegeln(md), w);
    if (!f) { return l; }
    for (int i = 0; i < denkbilder; ++i) {
        KampfTaktEingabe e;
        e.zeit = 1000 + i * kKampfDenkMs;
        e.feuer = i < feuerBis;
        e.beine = "BOTH_STAND1";
        e.klingeAn = false;
        e.lageDa = true;
        e.auge[2] = 36.0F;
        e.muendungDa = true;
        e.muendung[0] = 20.0F;
        e.muendung[1] = 5.0F;
        e.muendung[2] = 40.0F;
        e.muendungRichtung[0] = 1.0F;
        if (const auto it = befehle.find(i); it != befehle.end()) { e.waffeBefehle = it->second; }
        KampfTaktAusgabe a;
        f->takt(e, a);
        for (const std::string& u : a.unerwartet) { l.unerwartet.push_back(u); }
        if (a.feuerEreignis != 0) { l.schuesse.push_back(i); }
        l.takte.push_back(std::move(a));
    }
    return l;
}
std::string abstaende(const std::vector<int>& s, std::size_t von, std::size_t bis) {
    std::string t;
    for (std::size_t i = von + 1; i < s.size() && i < bis; ++i) { t += std::to_string((s[i] - s[i - 1]) * kKampfDenkMs) + " "; }
    return t;
}
std::string denkbilder(const std::vector<int>& s, std::size_t n) {
    std::string t;
    for (std::size_t i = 0; i < s.size() && i < n; ++i) { t += std::to_string(s[i]) + " "; }
    return t;
}
void schussProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    // ChangeWeapon WP_BLASTER mit g_spskill 2: burstSpacing 500 (NPC_combat.cpp:683 ff. OJ) bzw. 800 (:887 ff. MD), kein Feuerstoss
    const int abstand = md ? 800 : 500;
    const SchussLauf l = schussLauf(md, schuetzeWerte(11), 200);
    if (l.takte.size() < 200 || l.schuesse.empty()) {
        pruefe(false, r + "keine Schuesse" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
        return;
    }
    const KampfTaktAusgabe& a = l.takte[static_cast<std::size_t>(l.schuesse.front())];
    // der erste Schuss im ersten Denkbild (shotTime 0 nach ChangeWeapon), ein Geschoss; PM_Weapon setzt den Oberkoerper: OpenJK
    // BOTH_ATTACK3 (bg_pmove.cpp:13809-13810 OJ), Movie Duels in der dritten Person (cg.renderingThirdPerson - der Spieler mit dem Schwert)
    // BOTH_ATTACK4 "from shoulder" (bg_pmove.cpp:32846-32880 MD)
    const std::string anim = md ? "T:BOTH_ATTACK4" : "T:BOTH_ATTACK3";
    pruefe(l.schuesse.front() == 0 && a.feuerEreignis == 1 && startsText(a).find(anim) != std::string::npos && a.schussPhase,
           r + "der erste Schuss im ersten Denkbild, " + anim.substr(2) + " auf dem Oberkoerper (Denkbild " + std::to_string(l.schuesse.front()) +
               ": " + startsText(a) + ")");
    if (a.schuesse.size() != 1) {
        pruefe(false, r + "FireWeapon schuf " + std::to_string(a.schuesse.size()) + " Geschosse statt 1");
    } else {
        const KampfSchuss& k = a.schuesse.front();
        const float v = std::sqrt(k.geschw[0] * k.geschw[0] + k.geschw[1] * k.geschw[1] + k.geschw[2] * k.geschw[2]);
        char t[300];
        std::snprintf(t, sizeof(t), "%s %s am Ort %.1f/%.1f/%.1f, %.0f je Sekunde, Richtung x %.3f, Bahn %d ab %d, lebt bis %d, Schaden %d, %d Abpraller",
                      k.waffe.c_str(), k.klasse.c_str(), static_cast<double>(k.ort[0]), static_cast<double>(k.ort[1]),
                      static_cast<double>(k.ort[2]), static_cast<double>(v), static_cast<double>(v > 0.0F ? k.geschw[0] / v : 0.0F),
                      k.bahn, k.bahnZeit, k.lebtBis, k.schaden, k.abpraller);
        // WP_FireBlasterMissile: BLASTER_VELOCITY 2300 mal BLASTER_NPC_HARD_VEL_CUT, Lebensdauer 10000, bounceCount 8; die Streuung um
        // die Blickrichtung (WP_FireBlaster)
        pruefe(k.waffe == "WP_BLASTER" && k.klasse == "blaster_proj" && !k.alt && k.ort[0] == 20.0F && k.ort[2] == 40.0F && v > 1000.0F &&
                   v < 2300.0F && k.geschw[0] / v > 0.97F && k.lebtBis == 1000 + 10000 && k.abpraller == 8 && k.bahnZeit == 1000 && k.bahn == 2,
               r + "das Geschoss: " + t);
        // KAMPF b2a: G_Spawn gibt einen genullten Platz - keine mins/maxs der Figur an der Spur von G_RunMissile; owner ist der Schuetze
        pruefe(k.mins[0] == 0.0F && k.mins[2] == 0.0F && k.maxs[0] == 0.0F && k.maxs[2] == 0.0F && k.besitzer == 2 && k.splashSchaden == 0 &&
                   k.splashWeite == 0 && (k.dflags & 0x00001000) == 0,
               r + "b2a: das Geschoss ohne Kasten (mins " + std::to_string(k.mins[0]) + ", maxs " + std::to_string(k.maxs[2]) + "), Besitzer " +
                   std::to_string(k.besitzer));
    }
    // der Takt: shotTime = level.time + burstSpacing + Q_irand(-150, 150) (ShootThink), gefeuert im ersten Denkbild danach
    bool takt = l.schuesse.size() >= 8;
    for (std::size_t i = 1; i < l.schuesse.size(); ++i) {
        const int d = (l.schuesse[i] - l.schuesse[i - 1]) * kKampfDenkMs;
        takt = takt && d >= abstand - 150 && d <= abstand + 150 + kKampfDenkMs;
    }
    pruefe(takt, r + std::to_string(l.schuesse.size()) + " Schuesse in 10 s, Abstand " + std::to_string(abstand) + " +-150 ms (" +
                     abstaende(l.schuesse, 0, 12) + ")");
    // gleiche Saat, gleiche Zeiten; eine andere Saat andere
    {
        const SchussLauf b = schussLauf(md, schuetzeWerte(11), 200);
        const SchussLauf c = schussLauf(md, schuetzeWerte(12), 200);
        pruefe(b.schuesse == l.schuesse && c.schuesse != l.schuesse, r + "der Takt haengt an der Saat (gleich wiederholbar)");
    }
    // nach dem "false" endet das Feuern
    {
        const SchussLauf aus = schussLauf(md, schuetzeWerte(11), 60, {}, 30);
        bool spaet = false;
        for (const int s : aus.schuesse) { spaet = spaet || s >= 30; }
        pruefe(!aus.schuesse.empty() && !spaet, r + "SET_FIRE_WEAPON false: danach kein Schuss mehr");
    }
    // SET_ALT_FIRE "true" (Q3_SetAltFire: SCF_ALT_FIRE, ChangeWeapon): EV_ALT_FIRE, Feuerstoss von 3 (burstMin = burstMax = 3), dann
    // burstSpacing 500 (OJ) bzw. 1000 (MD) +-150
    {
        std::map<int, std::vector<KampfWaffenBefehl>> b;
        b[40].push_back({"ALT_FIRE", 1});
        const SchussLauf alt = schussLauf(md, schuetzeWerte(11), 160, b);
        std::vector<int> nach;
        bool altGeschosse = true;
        for (const int s : alt.schuesse) {
            if (s < 40) { continue; }
            nach.push_back(s);
            const KampfTaktAusgabe& t = alt.takte[static_cast<std::size_t>(s)];
            altGeschosse = altGeschosse && t.feuerEreignis == 2 && !t.schuesse.empty() && t.schuesse.front().alt;
        }
        // im Denkbild des Befehls: shotTime 0 (ChangeWeapon); ShootThink: burstCount = Q_irand(3, 3), dann je Schuss eins weniger ohne
        // Pause - vier Schuesse in Folge (je 50 ms), dann die Pause
        const bool stoss = nach.size() >= 6 && nach[0] == 40 && nach[1] == 41 && nach[2] == 42 && nach[3] == 43 &&
                           nach[4] >= 43 + ((md ? 1000 : 500) - 150) / kKampfDenkMs;
        pruefe(altGeschosse && stoss, r + "SET_ALT_FIRE: EV_ALT_FIRE im Feuerstoss (burstCount 3), Geschosse mit alt_fire (Denkbilder " + denkbilder(nach, 8) + ")");
    }
    // SET_SHOT_SPACING 2000 (Q3_SetShotSpacing): burstSpacing, kein Feuerstoss
    {
        std::map<int, std::vector<KampfWaffenBefehl>> b;
        b[0].push_back({"SHOT_SPACING", 2000});
        const SchussLauf lang = schussLauf(md, schuetzeWerte(11), 200, b);
        bool ok = lang.schuesse.size() >= 4;
        for (std::size_t i = 1; i < lang.schuesse.size(); ++i) {
            const int d = (lang.schuesse[i] - lang.schuesse[i - 1]) * kKampfDenkMs;
            ok = ok && d >= 1850 && d <= 2200;
        }
        pruefe(ok, r + "SET_SHOT_SPACING 2000: Abstand 2000 +-150 ms (" + abstaende(lang.schuesse, 0, 8) + ")");
    }
    if (md) {
        // MD9 (02.11.2026): g_aiReload "1" - nach 30 Schuessen laedt der NPC nach (G_AIClipShot -> G_AIStartReload: BOTH_RELOAD,
        // reload.mp3 auf CHAN_WEAPON, shotTime = level.time + Nachladezeit)
        const SchussLauf lang = schussLauf(md, schuetzeWerte(11), 700);
        int laden = -1;
        bool klang = false;
        for (std::size_t i = 0; i < lang.takte.size(); ++i) {
            if (laden < 0 && startsText(lang.takte[i]).find("T:BOTH_RELOAD") != std::string::npos) { laden = static_cast<int>(i); }
            for (const KampfMachtKlang& k : lang.takte[i].machtKlaenge) { klang = klang || k.datei == "sound/weapons/reload.mp3"; }
        }
        const bool dreissig = lang.schuesse.size() > 31 && laden == lang.schuesse[29];
        const int pause = lang.schuesse.size() > 31 ? (lang.schuesse[30] - lang.schuesse[29]) * kKampfDenkMs : -1;
        pruefe(dreissig && klang && pause > abstand + 150,
               r + "nach 30 Schuessen BOTH_RELOAD und reload.mp3, die Pause bis zum 31. " + std::to_string(pause) + " ms (Denkbild " +
                   std::to_string(laden) + ", " + std::to_string(lang.schuesse.size()) + " Schuesse)" +
                   (lang.unerwartet.empty() ? std::string() : " - " + lang.unerwartet.front()));
    }
    pruefe(l.unerwartet.empty(), r + "nichts Unerreichbares beim Schiessen" + (l.unerwartet.empty() ? std::string() : " - " + l.unerwartet.front()));
    // ohne Schusswaffe (schiesst false) kein Ereignis und kein Geschoss - die Kaempfer der Stufen 1-2 rechnen wie bisher
    {
        KampfFigurWerte w = schuetzeWerte(11);
        w.schiesst = false;
        const SchussLauf ohne = schussLauf(md, w, 40);
        pruefe(ohne.schuesse.empty(), r + "ohne KampfFigurWerte::schiesst kein Schuss");
    }
}

// --- KAMPF b2a: das Geschoss im Flug (kampfGeschossFlug, kampfGeschossBild) ---------------------------------------------------------
// Eine Welt aus einer Ebene x = wandX (Normale -x) mit den Flaechen `flaechen`: die Spur einer Punktbahn von `von` nach `bis`.
KampfFlugSpur ebenenSpur(float wandX, std::uint32_t flaechen, bool ohneNormale = false, bool festStart = false) {
    return [=](int, const float* von, const float*, const float*, const float* bis, int, int) {
        KampfSpur t;
        for (int q = 0; q < 3; ++q) { t.endpos[q] = bis[q]; }
        if (festStart) {
            t.startsolid = true;
            t.fraction = 0.0F;
            for (int q = 0; q < 3; ++q) { t.endpos[q] = von[q]; }
            t.entity = kKampfSpurWelt;
            t.normale[0] = -1.0F;
            return t;
        }
        const bool hin = von[0] < wandX && bis[0] >= wandX;
        const bool her = von[0] > wandX && bis[0] <= wandX;
        if (!hin && !her) { return t; }
        t.fraction = (wandX - von[0]) / (bis[0] - von[0]);
        for (int q = 0; q < 3; ++q) { t.endpos[q] = von[q] + t.fraction * (bis[q] - von[q]); }
        t.normale[0] = ohneNormale ? 0.0F : (hin ? -1.0F : 1.0F);
        t.flaechen = flaechen;
        t.entity = kKampfSpurWelt;
        return t;
    };
}
KampfSchuss bolzen() {
    KampfSchuss k;
    k.waffe = "WP_BATTLEDROID";
    k.bahn = 2;
    k.bahnZeit = 1000;
    k.lebtBis = 11000;
    k.geschw[0] = 1610.0F;
    k.besitzer = 2;
    k.abpraller = 8;
    return k;
}
bool nah(float a, float b, float d = 0.01F) { return std::fabs(a - b) <= d; }
std::string bildText(const KampfFlugBild& b) {
    char t[160];
    std::snprintf(t, sizeof(t), "%s ort %.2f/%.2f/%.2f vorn %.4f/%.4f/%.4f", b.sichtbar ? "sichtbar" : "nicht sichtbar", static_cast<double>(b.ort[0]),
                  static_cast<double>(b.ort[1]), static_cast<double>(b.ort[2]), static_cast<double>(b.vorn[0]), static_cast<double>(b.vorn[1]),
                  static_cast<double>(b.vorn[2]));
    return t;
}
void flugProbe() {
    constexpr std::uint32_t kKraftfeld = 0x00010000U;   // SURF_FORCEFIELD (surfaceflags.h:84)
    constexpr std::uint32_t kKeinEinschlag = 0x00080000U;   // SURF_NOIMPACT
    // Die Wand bei x = 500: 1610 je Sekunde ab 1000 ms erreichen sie nach 310,6 ms - G_RunMissile sieht es im Serverbild 1350 (die Spur
    // von 483,0 nach 563,5), nicht im genauen Durchgang; EV_MISSILE_MISS sieht cgame im ersten Clientbild ab 1350 (1352).
    {
        const KampfFlug f = kampfGeschossFlug(bolzen(), ebenenSpur(500.0F, 0U));
        pruefe(f.ende == KampfFlugEnde::Einschlag && f.endeZeit == 1350 && nah(f.endeOrt[0], 500.0F) && f.normale[0] == -1.0F && f.spuren == 7 &&
                   f.bahnen.size() == 1 && f.abpraller.empty() && f.getroffen == kKampfSpurWelt,
               "b2a: G_RunMissile alle 50 ms - der Einschlag im Serverbild 1350 an x = 500 (Ende " + std::to_string(static_cast<int>(f.ende)) +
                   " bei " + std::to_string(f.endeZeit) + ", " + std::to_string(f.spuren) + " Spuren)");
        pruefe(kampfEreignisBild(1350) == 1352 && kampfEreignisBild(1352) == 1352 && kampfEreignisBild(1000) == 1000 && kampfEreignisBild(1001) == 1008,
               "b2a: cgame sieht das Ereignis im ersten Clientbild ab dem Serverbild (8 ms)");
        // cgame: der lebende Zustand nach dem naechsten Serverbild, die kurze Spur der ersten 75 ms
        const KampfFlugBild b0 = kampfGeschossBild(f, 1000);
        const KampfFlugBild b40 = kampfGeschossBild(f, 1040);
        const KampfFlugBild b80 = kampfGeschossBild(f, 1080);
        pruefe(b0.sichtbar && nah(b0.ort[0], 0.0F) && nah(b0.vorn[0], 0.05F, 1e-6F) && b40.sichtbar && nah(b40.ort[0], 64.4F) &&
                   nah(b40.vorn[0], 40.0F / 75.0F * 0.95F + 0.05F, 1e-6F) && nah(b80.vorn[0], 1.0F, 1e-6F),
               "b2a: FX_BlasterProjectileThink - forward * (dif / 75 * 0,95 + 0,05) in den ersten 75 ms (" + bildText(b0) + " | " + bildText(b40) +
                   " | " + bildText(b80) + ")");
        const KampfFlugBild vor = kampfGeschossBild(f, 992);
        const KampfFlugBild b1296 = kampfGeschossBild(f, 1296);
        const KampfFlugBild b1304 = kampfGeschossBild(f, 1304);
        const KampfFlugBild b1352 = kampfGeschossBild(f, 1352);
        pruefe(!vor.sichtbar && b1296.sichtbar && nah(b1296.ort[0], 476.56F) && b1304.sichtbar && nah(b1304.ort[0], 500.0F) &&
                   nah(b1304.vorn[0], 1.0F, 1e-6F) && !b1352.sichtbar,
               "b2a: cg.snap - erst ab dem Bild des Abschusses, im letzten Serverbild vor dem Einschlag am Einschlag (G_SetOrigin, TR_STATIONARY), "
               "danach nicht mehr (" + bildText(b1296) + " | " + bildText(b1304) + " | " + bildText(b1352) + ")");
    }
    // G_RunThink: nextthink -> G_FreeEntity, vor dem Einschlag; im letzten Serverbild davor zeigt CG_Missile nichts (gent->inuse)
    {
        KampfSchuss k = bolzen();
        k.lebtBis = 1400;
        const KampfFlug f = kampfGeschossFlug(k, ebenenSpur(100000.0F, 0U));
        const KampfFlug g = kampfGeschossFlug(k, ebenenSpur(600.0F, 0U));   // erreicht die Wand im selben Bild 1400 (644,0)
        pruefe(f.ende == KampfFlugEnde::Lebenszeit && f.endeZeit == 1400 && kampfGeschossBild(f, 1344).sichtbar && !kampfGeschossBild(f, 1352).sichtbar &&
                   g.ende == KampfFlugEnde::Lebenszeit && g.endeZeit == 1400,
               "b2a: nextthink 1400 - G_FreeEntity in diesem Bild, auch wenn die Spur dort trifft; das Bild davor zeigt nichts mehr");
    }
    // SURF_NOIMPACT: "never explode or bounce on sky" - fort, ohne Einschlag
    {
        const KampfFlug f = kampfGeschossFlug(bolzen(), ebenenSpur(500.0F, kKeinEinschlag));
        pruefe(f.ende == KampfFlugEnde::OhneEinschlag && f.endeZeit == 1350 && !kampfGeschossBild(f, 1304).sichtbar,
               "b2a: SURF_NOIMPACT - G_FreeEntity im Serverbild 1350, kein Einschlag");
    }
    // SURF_FORCEFIELD: G_BounceMissile - hitTime = 1300 + 50 * 0,2112 = 1310 (int), trTime = hitTime - 10, trBase = endpos + normal,
    // trDelta gespiegelt; owner danach NULL; G_MissileBounceEffect im selben Bild
    {
        const KampfFlug f = kampfGeschossFlug(bolzen(), ebenenSpur(500.0F, kKraftfeld));
        const bool bahn = f.bahnen.size() == 2 && f.bahnen[1].abZeit == 1350 && f.bahnen[1].bahnZeit == 1300 && nah(f.bahnen[1].ort[0], 499.0F) &&
                          nah(f.bahnen[1].geschw[0], -1610.0F);
        const KampfFlugBild b = kampfGeschossBild(f, 1344);   // nach dem Bild 1350 gilt schon die neue Bahn, bei cg.time 1344 zurueckgerechnet
        pruefe(bahn && f.abpraller.size() == 1 && f.abpraller[0].zeit == 1350 && nah(f.abpraller[0].ort[0], 499.0F) && nah(f.abpraller[0].ende[0], 500.0F) &&
                   f.ende == KampfFlugEnde::Lebenszeit && f.endeZeit == 11000 && nah(b.ort[0], 499.0F - 1.61F * 44.0F) &&
                   nah(b.vorn[0], -(44.0F / 75.0F * 0.95F + 0.05F), 1e-6F),
               "b2a: SURF_FORCEFIELD - G_BounceMissile (trTime 1300, ab 499 zurueck), danach fliegt es bis nextthink (" +
                   std::to_string(f.bahnen.size()) + " Bahnen, " + bildText(b) + ")");
        KampfSchuss mitSplash = bolzen();
        mitSplash.splashSchaden = 10;
        KampfSchuss schwer = bolzen();
        schwer.dflags = 0x00001000;   // DAMAGE_HEAVY_WEAP_CLASS: nicht im ersten Zweig, aber im zweiten (SURF_FORCEFIELD ohne Splash)
        const KampfFlug s1 = kampfGeschossFlug(mitSplash, ebenenSpur(500.0F, kKraftfeld));
        const KampfFlug s2 = kampfGeschossFlug(schwer, ebenenSpur(500.0F, kKraftfeld));
        pruefe(s1.ende == KampfFlugEnde::Einschlag && s1.endeZeit == 1350 && s2.abpraller.size() == 1,
               "b2a: mit Splash kein Abprall, eine schwere Waffe prallt im zweiten Zweig ab");
    }
    // ohne Ebene (plane.normal 0): -trDelta normiert; startsolid: fraction 0, der Einschlag im ersten Bild
    {
        const KampfFlug f = kampfGeschossFlug(bolzen(), ebenenSpur(500.0F, 0U, true));
        const KampfFlug g = kampfGeschossFlug(bolzen(), ebenenSpur(500.0F, 0U, false, true));
        pruefe(f.ende == KampfFlugEnde::Einschlag && f.normale[0] == -1.0F && g.ende == KampfFlugEnde::Einschlag && g.endeZeit == 1050 && nah(g.endeOrt[0], 0.0F),
               "b2a: ohne Ebene die Gegenrichtung, startsolid trifft sofort");
    }
    // ohne Spur (keine Kollisionskarte): fliegt bis nextthink
    {
        const KampfFlug f = kampfGeschossFlug(bolzen(), KampfFlugSpur{});
        pruefe(f.ende == KampfFlugEnde::Lebenszeit && f.endeZeit == 11000 && f.spuren == 0, "b2a: ohne Welt fliegt es bis nextthink");
    }
    // funcs[] -> Effekt, CG_MissileHitWall, G_MissileBounceEffect
    pruefe(kampfFlugEffekt("blaster_func", true, true) == "blaster/NPCshot" && kampfFlugEffekt("BLASTER_ALT_FUNC", false, false) == "blaster/shot" &&
               kampfFlugEffekt("clone_func", true, true) == "clone/projectile" && kampfFlugEffekt("clone_alt_func", false, true) == "clone/projectile" &&
               kampfFlugEffekt("clone_func", true, false).empty() && kampfFlugEffekt("bryar_func", true, true).empty(),
           "b2a: der Flugeffekt je missileFuncName (blaster_func: NPCs blaster/NPCshot, OpenJK kennt clone_func nicht)");
    pruefe(kampfWandEffekt("WP_BLASTER", false, false) == "blaster/wall_impact" && kampfWandEffekt("WP_BATTLEDROID", false, true) == "blaster/wall_impact" &&
               kampfWandEffekt("WP_CLONECARBINE", true, true) == "clone/wall_impact" && kampfWandEffekt("WP_BATTLEDROID", false, false).empty() &&
               kampfWandEffekt("WP_CLONEPISTOL", true, true).empty(),
           "b2a: CG_MissileHitWall je Waffe und Regelwerk");
    pruefe(kampfAbprallEffekt("WP_BLASTER", false) == "blaster/deflect" && kampfAbprallEffekt("WP_DROIDEKA", true) == "blaster/deflect" &&
               kampfAbprallEffekt("WP_DROIDEKA", false).empty() && kampfAbprallEffekt("WP_BATTLEDROID", true).empty(),
           "b2a: G_MissileBounceEffect (sonst EV_GRENADE_BOUNCE)");
}

// --- KAMPF b2b1: das Geschoss endet am Koerper (G_MissileImpact fuer Figuren, CG_MissileHitPlayer) ------------------------------------
// Eine Figur als Ebene x = 500 (Entity 5); die Spur meldet, welche Entity sie ausnimmt (passEntityNum).
KampfFlugSpur figurSpur(int entity, std::uint32_t flaechen, std::vector<int>* ohne = nullptr) {
    const KampfFlugSpur welt = ebenenSpur(500.0F, flaechen);
    return [=](int zeit, const float* von, const float* mins, const float* maxs, const float* bis, int o, int maske) {
        if (ohne != nullptr) { ohne->push_back(o); }
        KampfSpur t = welt(zeit, von, mins, maxs, bis, o, maske);
        if (t.fraction < 1.0F) { t.entity = entity; }
        return t;
    };
}
// KAMPF c1: was G_Damage vom Team des Schuetzen liest, G_LocationDamage (Movie Duels) und die Sperren der Universal directional pain.
void schadenProbe() {
    const auto regel = [](int ziel, int angreifer, bool zielSpieler, bool angreiferSpieler, bool md, int dflags = 0, bool feind = false) {
        KampfTeamLage l;
        l.zielTeam = ziel;
        l.angreiferTeam = angreifer;
        l.zielSpieler = zielSpieler;
        l.angreiferSpieler = angreiferSpieler;
        l.angreiferFeindIstZiel = feind;
        l.dflags = dflags;
        return kampfTeamRegel(l, md);
    };
    for (const bool md : {false, true}) {
        const std::string r = md ? "c1 MD: " : "c1 OJ: ";
        // TEAM_ENEMY trifft TEAM_ENEMY (zwei NPCs): der leere else-Zweig, knockback 0
        const KampfTeamRegel a = regel(2, 2, false, false, md);
        pruefe(a.folge == KampfTeamFolge::Nichts && a.knockbackNull, r + "zwei Sturmtruppler (TEAM_ENEMY): health bleibt, knockback 0");
        // TEAM_PLAYER trifft TEAM_ENEMY: "on opposite team"
        const KampfTeamRegel b = regel(2, 1, false, false, md);
        pruefe(b.folge == KampfTeamFolge::Gegner && !b.knockbackNull, r + "Klon trifft Droiden: Gegner, mit Rueckstoss");
        // ein NPC trifft den Spieler im selben Team aus Versehen: kein Schaden (attacker->enemy != targ)
        const KampfTeamRegel c = regel(1, 1, true, false, md);
        const KampfTeamRegel d = regel(1, 1, true, false, md, 0, true);
        pruefe(c.folge == KampfTeamFolge::Verbuendet && !c.nimmtSchaden && d.nimmtSchaden,
               r + "ein Verbuendeter trifft den Spieler aus Versehen: kein Schaden, mit ihm als Feind schon");
        // der Spieler in TEAM_FREE: "evil player hit"
        pruefe(regel(0, 0, true, false, md).folge == KampfTeamFolge::Gegner, r + "der Spieler in TEAM_FREE nimmt Schaden (evil player hit)");
    }
    // zwei NPCs in TEAM_PLAYER: OpenJK "else if ( targTeam == TEAM_PLAYER )" - Schaden; Movie Duels nur mit dem Spieler - nichts
    pruefe(regel(1, 1, false, false, false).folge == KampfTeamFolge::Verbuendet && regel(1, 1, false, false, false).nimmtSchaden &&
               regel(1, 1, false, false, true).folge == KampfTeamFolge::Nichts,
           "c1: zwei verbuendete NPCs - OpenJK zieht ab (g_combat.cpp:6588 OJ), Movie Duels nicht (:10305-10306 MD)");
    pruefe(regel(1, 1, false, false, false, 0x1).nimmtSchaden == false, "c1 OJ: Splash unter verbuendeten NPCs nimmt nichts");
    pruefe(regel(kKampfTeamSolo, kKampfTeamSolo, false, false, true).folge == KampfTeamFolge::Gegner, "c1 MD: TEAM_SOLO ist immer Gegner");
    // G_LocationDamage: Kopf 1.8, Beine 0.8, Fuss 0.7 (Figur auf z = 0, mins -24, maxs 40: Hoehe 64, Fuesse bei -24)
    const float figur[3] = {0.0F, 0.0F, 0.0F};
    const float kopf[3] = {-10.0F, 0.0F, 39.0F};   // gier 180: die Figur schaut zum Schuetzen bei -x (FRONT)
    const float bein[3] = {-10.0F, 0.0F, -14.0F};
    const float fuss[3] = {-10.0F, 0.0F, -22.0F};
    const float brust[3] = {-10.0F, 0.0F, 28.0F};
    pruefe(kampfOrtSchaden(kopf, figur, -24.0F, 40.0F, 180.0F, 10) == 18 && kampfOrtSchaden(bein, figur, -24.0F, 40.0F, 180.0F, 10) == 8 &&
               kampfOrtSchaden(fuss, figur, -24.0F, 40.0F, 180.0F, 10) == 7 && kampfOrtSchaden(brust, figur, -24.0F, 40.0F, 180.0F, 10) == 12 &&
               kampfOrtSchaden(kopf, figur, -24.0F, 40.0F, 180.0F, 0) == 0,
           "c1 MD: G_LocationDamage - Kopf 1.8, Bein 0.8, Fuss 0.7, Brust von vorn 1.2 (g_combat.cpp:7903-8035 MD)");
    pruefe(kampfNichtZerlegbar("CLASS_SBD") && kampfNichtZerlegbar("class_droideka") && !kampfNichtZerlegbar("CLASS_STORMTROOPER"),
           "c1 MD: NPC_IsNotDismemberable - Superkampfdroide und Droideka ja, Sturmtruppler nein");
    // die Sperren der Universal directional pain (woertlich aus der Scheibe)
    pruefe(kampfMdTrefferSchmerzGesperrt("BOTH_STAND1", 0, "BOTH_PAIN1") && kampfMdTrefferSchmerzGesperrt("BOTH_KNOCKDOWN1", 500, "") &&
               kampfMdTrefferSchmerzGesperrt("BOTH_STAND1", 0, "BOTH_FORCE_RAGE") && kampfMdTrefferSchmerzGesperrt("BOTH_DEATH1", 0, "") &&
               !kampfMdTrefferSchmerzGesperrt("BOTH_STAND1", 0, "") && !kampfMdTrefferSchmerzGesperrt("BOTH_STAND3", 0, "TORSO_WEAPONREADY3"),
           "c1 MD: die Universal directional pain sperren Schmerz am Oberkoerper, Niederwurf, Rage, Tod - nicht die Grundhaltung");
    pruefe(kampfMdHockAnim("BOTH_CROUCH1IDLE") && !kampfMdHockAnim("BOTH_STAND1") && kampfMdRadAnim("BOTH_ARIAL_LEFT") && !kampfMdRadAnim("BOTH_STAND1"),
           "c1 MD: PM_CrouchAnim und PM_InCartwheel der Beine");
    // der Flug merkt die erste G2-Kollision (der Trefferort)
    {
        const KampfGetroffen fig{true, true, true, false, false, false};
        const KampfFlugSpur welt = figurSpur(5, 0U);
        const KampfFlugSpur mitNetz = [welt](int zeit, const float* von, const float* mins, const float* maxs, const float* bis, int o, int maske) {
            KampfSpur t = welt(zeit, von, mins, maxs, bis, o, maske);
            if (t.fraction < 1.0F) {
                t.flaeche = "torso";
                t.g2Punkt[0] = 500.0F;
                t.g2Punkt[2] = 30.0F;
            }
            return t;
        };
        const KampfFlug f = kampfGeschossFlug(bolzen(), mitNetz, [&](int e, int) { return e == 5 ? fig : KampfGetroffen{}; });
        pruefe(f.ende == KampfFlugEnde::Treffer && f.flaeche == "torso" && nah(f.g2Punkt[2], 30.0F), "c1: der Flug merkt die erste G2-Kollision am Treffer");
    }
}
void koerperProbe() {
    constexpr std::uint32_t kKraftfeld = 0x00010000U;   // SURF_FORCEFIELD (surfaceflags.h:84)
    const KampfGetroffen figur{true, true, true, false, false, false};
    const auto zielFigur = [&](int e, int) { return e == 5 ? figur : KampfGetroffen{}; };
    {
        // EV_MISSILE_HIT: other->takedamage && other->client (g_missile.cpp:565-574 OJ, :2231-2241 MD) - im Serverbild der Spur, an endpos
        std::vector<int> ohne;
        const KampfFlug f = kampfGeschossFlug(bolzen(), figurSpur(5, 0U, &ohne), zielFigur);
        bool pass = !ohne.empty();
        for (const int o : ohne) { pass = pass && o == 2; }
        pruefe(f.ende == KampfFlugEnde::Treffer && f.endeZeit == 1350 && f.getroffen == 5 && nah(f.endeOrt[0], 500.0F) && f.normale[0] == -1.0F &&
                   f.offen.empty() && pass && !kampfGeschossBild(f, 1352).sichtbar && kampfGeschossBild(f, 1304).sichtbar &&
                   nah(kampfGeschossBild(f, 1304).ort[0], 500.0F),
               "b2b1: ein Bolzen an einer Figur endet im Serverbild 1350 an ihr (EV_MISSILE_HIT), die Spur nimmt den Schuetzen (2) aus");
    }
    {
        // ohne Antwort ist die Entity wie die Welt (b2a), ein Entity mit takedamage ohne client: EV_MISSILE_MISS
        const KampfFlug f = kampfGeschossFlug(bolzen(), figurSpur(5, 0U));
        const KampfFlug g = kampfGeschossFlug(bolzen(), figurSpur(5, 0U), [](int, int) { return KampfGetroffen{false, true, false, false, false, false}; });
        pruefe(f.ende == KampfFlugEnde::Einschlag && g.ende == KampfFlugEnde::Einschlag && g.endeZeit == 1350,
               "b2b1: ohne client (func_breakable) bleibt es EV_MISSILE_MISS");
    }
    {
        // FL_SHIELDED prallt ab wie SURF_FORCEFIELD (g_missile.cpp:676 OJ, :2864-2866 MD), dann ohne passEntityNum - mit Splash nicht
        std::vector<int> ohne;
        const KampfFlug f = kampfGeschossFlug(bolzen(), figurSpur(5, 0U, &ohne), [](int e, int) {
            return e == 5 ? KampfGetroffen{true, true, true, true, false, false} : KampfGetroffen{};
        });
        KampfSchuss mitSplash = bolzen();
        mitSplash.splashSchaden = 10;
        mitSplash.splashWeite = 64;
        const KampfFlug g = kampfGeschossFlug(mitSplash, figurSpur(5, 0U), [](int e, int) {
            return e == 5 ? KampfGetroffen{true, true, true, true, false, false} : KampfGetroffen{};
        });
        const bool danachKeiner = ohne.size() > 8 && ohne[7] == kKampfSpurKeine && ohne[6] == 2;
        pruefe(f.abpraller.size() == 1 && f.abpraller.front().zeit == 1350 && f.ende == KampfFlugEnde::Lebenszeit && danachKeiner &&
                   g.ende == KampfFlugEnde::Treffer,
               "b2b1: FL_SHIELDED prallt ab, danach nimmt die Spur niemanden mehr aus (owner = NULL); mit Splash ein Treffer");
    }
    {
        // eine Figur an SURF_FORCEFIELD: der zweite Zweig prallt ab (other->contents ist kein CONTENTS_LIGHTSABER)
        const KampfFlug f = kampfGeschossFlug(bolzen(), figurSpur(5, kKraftfeld), zielFigur);
        pruefe(f.abpraller.size() == 1 && f.ende != KampfFlugEnde::Treffer, "b2b1: an SURF_FORCEFIELD prallt es auch an einer Figur ab");
    }
    {
        // was erst Teil b3 kann: das Schwert in der Hand, die Ruestung - der Treffer steht, KampfFlug::offen sagt es
        const KampfFlug f = kampfGeschossFlug(bolzen(), figurSpur(5, 0U), [](int e, int) {
            return e == 5 ? KampfGetroffen{true, true, true, false, true, false} : KampfGetroffen{};
        });
        const KampfFlug g = kampfGeschossFlug(bolzen(), figurSpur(5, 0U), [](int e, int) {
            return e == 5 ? KampfGetroffen{true, true, true, false, false, true} : KampfGetroffen{};
        });
        pruefe(f.ende == KampfFlugEnde::Treffer && f.offen.find("Schwert") != std::string::npos && g.ende == KampfFlugEnde::Treffer &&
                   g.offen.find("Ruestung") != std::string::npos,
               "b2b1: Schwert und Ruestung (Teil b3) - offen");
    }
    // CG_MissileHitPlayer je Waffe und Regelwerk
    pruefe(kampfKoerperEffekt("WP_BLASTER", false, false) == "blaster/flesh_impact" &&
               kampfKoerperEffekt("WP_BATTLEDROID", false, true) == "blaster/flesh_impact" &&
               kampfKoerperEffekt("WP_CLONECARBINE", true, true) == "clone/flesh_impact" && kampfKoerperEffekt("WP_BATTLEDROID", false, false).empty() &&
               kampfKoerperEffekt("WP_CLONEPISTOL", true, true).empty() && kampfKoerperEffekt("WP_CLONEPISTOL", false, true) == "clone/flesh_impact",
           "b2b1: CG_MissileHitPlayer je Waffe und Regelwerk (blaster/flesh_impact, clone/flesh_impact)");
}

// --- KAMPF c2: Schwerttreffer am Koerper (KampfFigur::klinge) -------------------------------------------------------------------
// Die Spuren rechnet saberkontakt.cpp; hier steht eine Spur fest: die Klinge von A tritt bei 15 in den Rumpf eines Sturmtrupplers (kein
// Schwert, TEAM_ENEMY) ein und bei 25 wieder aus (G2_FRONTFACE, dann G2_BACKFACE). Die Scheibe rechnet daraus wie WP_SaberDamageTrace.
void schwertProbe(bool md) {
    const std::string r = md ? "Movie Duels: " : "OpenJK: ";
    const KampfFigurWerte wa = figurWerte(0x1234);
    const std::unique_ptr<KampfFigur> fa = kampfFigur(kampfRegeln(md), wa);
    KampfTaktAusgabe ta;
    int i = 0;
    bool schlag = false;
    for (; i < 800 && !schlag; ++i) {
        KampfTaktEingabe e = gehend(127);
        e.zeit = 1000 + i * kKampfDenkMs;
        fa->takt(e, ta);
        schlag = ta.schlag && ta.feuert;
    }
    const int zeit = 1000 + (i - 1) * kKampfDenkMs;
    KampfLage l;
    KampfKlinge& kl = l.klinge[0][0];
    kl.aktiv = true;
    kl.laenge = 40.0F;
    kl.laengeAlt = 40.0F;
    kl.mp[0] = 12.0F;
    kl.mp[2] = 30.0F;
    kl.md[0] = 1.0F;
    kl.mpAlt[0] = 12.0F;
    kl.mpAlt[2] = 30.0F;
    kl.mdAlt[1] = 1.0F;
    fa->lageSetzen(l);
    KampfOpfer b;
    b.figur = 7;
    b.nummer = 8;
    b.klasse = "CLASS_STORMTROOPER";
    b.team = "TEAM_ENEMY";
    b.waffe = "WP_BLASTER";
    b.gesundheit = 50;
    b.ort[0] = 30.0F;
    SaberKoerperTreffer t;
    t.ms = zeit;
    t.figur = 0;
    t.opfer = 7;
    t.start[0] = 20.0F;
    t.start[1] = -20.0F;
    t.start[2] = 30.0F;
    t.ende[0] = 20.0F;
    t.ende[1] = 20.0F;
    t.ende[2] = 30.0F;
    t.laenge = 40.0F;
    t.richtung[1] = 1.0F;
    t.klingenRichtung[0] = 1.0F;
    t.fraction = 0.375F;
    for (int k = 0; k < 2; ++k) {
        SaberKoerperKollision c;
        c.figur = 7;
        c.abstand = k == 0 ? 15.0F : 25.0F;
        c.punkt[0] = 20.0F;
        c.punkt[1] = k == 0 ? -5.0F : 5.0F;
        c.punkt[2] = 30.0F;
        c.normale[1] = k == 0 ? -1.0F : 1.0F;
        c.flaeche = 3;
        c.vorn = k == 0;
        c.flaechenName = "torso";
        t.kollisionen.push_back(c);
    }
    const auto eingabe = [&](float hitFraction) {
        KampfKlingeEingabe e;
        e.zeit = zeit;
        e.schwierigkeit = md ? 2 : 0;
        e.hitFraction = hitFraction;
        e.spuren.push_back(t);
        e.opfer.push_back(b);
        return e;
    };
    // vor den Spuren: das Stueck "schaden" laesst sie laufen
    KampfKlingeAusgabe vor;
    fa->klinge(KampfKlingeEingabe{zeit, 0, 0}, vor);
    pruefe(schlag && vor.spuren && vor.baseDamage > 0.1F && vor.schaden.empty() && vor.unerwartet.empty(),
           r + "vor den Spuren: im Schlag mit WEAPON_FIRING laufen sie, baseDamage " + std::to_string(vor.baseDamage) +
               (vor.unerwartet.empty() ? std::string() : ", unerwartet " + vor.unerwartet.front()));
    KampfKlingeAusgabe a;
    fa->klinge(eingabe(1.0F), a);
    const bool einer = a.schaden.size() == 1;
    const KampfSchwertSchaden s = einer ? a.schaden.front() : KampfSchwertSchaden{};
    constexpr int kOhneRueckstoss = 0x00000008;   // DAMAGE_NO_KNOCKBACK
    constexpr int kOhneOrt = 0x00000010;          // DAMAGE_NO_HIT_LOC
    constexpr int kZerlegen = 0x00000400;         // DAMAGE_DISMEMBER
    pruefe(einer && s.opfer == 7 && s.schaden >= 25 && s.schaden <= 100 && (s.dflags & kOhneRueckstoss) != 0 && (s.dflags & kOhneOrt) != 0 &&
               ((s.dflags & kZerlegen) != 0) == md && a.unerwartet.empty(),
           r + "ein G_Damage an den Sturmtruppler: Schaden " + std::to_string(s.schaden) + " (zwischen 25 und 100 geklemmt), dflags " +
               std::to_string(s.dflags) + " (DAMAGE_NO_KNOCKBACK, DAMAGE_NO_HIT_LOC" + (md ? ", DAMAGE_DISMEMBER: g_saberRealisticCombat 1)" : ")") +
               (a.unerwartet.empty() ? std::string() : ", unerwartet " + a.unerwartet.front()));
    const std::string blut = md ? "sparks/blood_sparks" : "sparks/blood_sparks2";
    pruefe(a.effekte.size() == 1 && a.effekte.front().datei == blut && a.effekte.front().ort[1] == -5.0F,
           r + "der Treffereffekt am Eintritt: " + (a.effekte.empty() ? std::string("keiner") : a.effekte.front().datei) + " (erwartet " + blut + ")");
    pruefe(a.klaenge.size() == 1 && a.klaenge.front().rfind("sound/weapons/saber/", 0) == 0 && a.marken == 1,
           r + "der Trefferklang (WP_SaberHitSound): " + (a.klaenge.empty() ? std::string("keiner") : a.klaenge.front()) +
               ", eine Wunde (CG_SaberDoWeaponHitMarks)");
    // traf die Klinge vorher ein Schwert (saberHitFraction 0.2 vor dem Eintritt bei 15/40), richtet sie dahinter nichts an
    KampfKlingeAusgabe c;
    fa->klinge(eingabe(0.2F), c);
    pruefe(c.schaden.empty() && c.klaenge.empty() && c.effekte.size() == 1,
           r + "hinter einem Schwert (saberHitFraction 0.2): kein G_Damage, kein Trefferklang - der Effekt am Eintritt bleibt");
    // eine stehende Klinge (LS_READY): baseDamage 0, DAMAGE_NO_KILL - an einem Gegner ohne Schwert kein Schaden (enemyTeam der Figur ist
    // TEAM_FREE: doDmg bleibt 0)
    const std::unique_ptr<KampfFigur> fs = kampfFigur(kampfRegeln(md), figurWerte(0x99));
    KampfTaktEingabe still = gehend(0);
    still.feuer = false;
    still.zeit = 1000;
    KampfTaktAusgabe ts;
    fs->takt(still, ts);
    fs->lageSetzen(l);
    KampfKlingeAusgabe d;
    KampfKlingeEingabe ed = eingabe(1.0F);
    ed.zeit = 1000;
    fs->klinge(ed, d);
    constexpr int kKeinTod = 0x00000800;   // DAMAGE_NO_KILL
    pruefe(d.spuren && d.baseDamage == 0.0F && (d.baseDFlags & kKeinTod) != 0 && d.schaden.empty() && d.effekte.size() == 1,
           r + "eine stehende Klinge: baseDamage 0 mit DAMAGE_NO_KILL, kein G_Damage, der Effekt am Eintritt kommt (baseDFlags " +
               std::to_string(d.baseDFlags) + ")");
    // Der Griff eines zerbrechlichen Schwerts (.sab brokenSaber1, Flaeche "w_saber"): Movie Duels WP_SaberWearHiltHit -> WP_SaberBreakable
    // (g_saberBreaking 2, kein Boss) -> WP_SaberWearAdd (gemeldet); ein Boss (CLASS_VADER) verschleisst nicht. OpenJK WP_BreakSaber: nicht,
    // solange das Opfer selbst schlaegt (PM_SaberInAttack seines Zugs) - dann auch kein Wurf.
    KampfOpfer jedi = b;
    jedi.klasse = "CLASS_REBORN";
    jedi.waffe = "WP_SABER";
    jedi.schwertBrechbar = true;
    jedi.saberZug = fa->saberZug();
    const auto griff = [&](const KampfOpfer& o) {
        KampfKlingeEingabe e = eingabe(1.0F);
        e.opfer = {o};
        for (SaberKoerperKollision& c : e.spuren.front().kollisionen) { c.flaechenName = "w_saber"; }
        KampfKlingeAusgabe x;
        fa->klinge(e, x);
        return x;
    };
    const auto gemeldet = [](const KampfKlingeAusgabe& x, const char* was) {
        return std::find(x.unerwartet.begin(), x.unerwartet.end(), std::string(was)) != x.unerwartet.end();
    };
    const KampfKlingeAusgabe g1 = griff(jedi);
    KampfOpfer vader = jedi;
    vader.klasse = "CLASS_VADER";
    const KampfKlingeAusgabe g2 = griff(vader);
    if (md) {
        pruefe(gemeldet(g1, "WP_SaberWearAdd") && !gemeldet(g2, "WP_SaberWearAdd") && g1.schaden.size() == 1,
               r + "der Griff eines zerbrechlichen Schwerts verschleisst (WP_SaberWearAdd gemeldet), der eines Bosses nicht");
    } else {
        pruefe(fa->imSchlag() && g1.unerwartet.empty() && g1.schaden.size() == 1,
               r + "WP_BreakSaber: ein Opfer im Schlag bricht nicht (PM_SaberInAttack seines Zugs " + std::to_string(jedi.saberZug) + ")");
    }
}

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
    machtProbe(true);
    machtProbe(false);
    stossProbe(true);
    stossProbe(false);
    griffProbe(true);    // KAMPF a4
    griffProbe(false);
    wutProbe(true);     // KAMPF a5
    wutProbe(false);
    heilProbe(true);
    heilProbe(false);
    zugProbe(true);
    zugProbe(false);
    schussProbe(true);   // KAMPF b1
    schussProbe(false);
    flugProbe();         // KAMPF b2a
    koerperProbe();      // KAMPF b2b1
    schadenProbe();      // KAMPF c1
    schwertProbe(true);  // KAMPF c2
    schwertProbe(false);
    std::printf(g_fehler == 0 ? "\nkampf: alles in Ordnung\n" : "\nkampf: %d FEHLER\n", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
