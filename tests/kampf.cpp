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
