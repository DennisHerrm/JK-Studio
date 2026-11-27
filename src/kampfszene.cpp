// kampfszene.cpp - Paket kampf (19.11.2026): haengt bhed/kampf.h in die Szene ein.
//
// Gemeldet: "die Cutscenes stimmen nicht, wenn es fight scenes gibt ... Laufen die nur entlang
// statt zu kaempfen."
//
// Wer kaempft: eine Figur (NPC), die
//   - in BS_CINEMATIC ist (NPC_spawner mit spawnflags 32 oder SET_BEHAVIOR_STATE) - nur dort
//     wertet die Engine SCF_FIRE_WEAPON fuer einen Schwerttraeger aus (NPC_RunBehavior prueft
//     BS_CINEMATIC vor der Jedi-Auswahl: NPC.cpp:1850 MD, :1859 OJ; die Jedi-KI selbst liest das
//     Flag nicht),
//   - das Lichtschwert als Waffe hat und
//   - SET_FIRE_WEAPON "true" bekommen hat.
// Fuer sie wird je Denkbild (50 ms) die Zugwahl der Engine gerechnet (bhed/kampf.h) und als
// Plan abgelegt (Actor::kampf). Actor::at legt die Zuege dann ueber Oberkoerper und Beine.
//
// Ohne solche Figur geschieht hier nichts: kein Plan, kein Zugriff in Actor::at.
#include "bhed/scene.h"

#include "bhed/gla.h"
#include "bhed/kampf.h"
#include "bhed/regelwerk.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace bhed {

namespace {

std::string gross(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
    return s;
}
std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

bool hatSchwert(const Actor& a, const ActorState& st) { return kampfHatSchwert(a, st); }

// Kaempft die Figur in diesem Zustand? (siehe Kopf der Datei)
bool kaempft(const Actor& a, const ActorState& st) {
    return st.firing && !st.removed && st.verhalten == "BS_CINEMATIC" && hatSchwert(a, st);
}

// Das Denkbild des Wegs zur Zeit t (ucmd, Tempo), nullptr: die Figur hat dort keinen Weg.
const LaufTakt* laufTaktBei(const Actor& a, double t) {
    for (auto it = a.steps.rbegin(); it != a.steps.rend(); ++it) {
        const ActorStep& s = *it;
        if (s.kind != ActorStep::Kind::WalkTo || !s.lauf || s.nurOrt) { continue; }
        if (t < s.startMs - 0.5 || t > s.endMs + 0.5) { continue; }
        const std::vector<LaufTakt>& tk = s.lauf->takte;
        const auto p = std::lower_bound(tk.begin(), tk.end(), t - 0.5, [](const LaufTakt& x, double m) { return x.t < m; });
        if (p != tk.end() && std::fabs(p->t - t) < 0.5) { return &*p; }
    }
    return nullptr;
}

// in_camera zur Zeit t (Ablauf::kameraZeiten). Ohne Angabe: die Vorschau zeigt eine Zwischensequenz.
bool kameraBei(const SzenenHilfe* hilfe, double t) {
    if (hilfe == nullptr || hilfe->kameraZeiten == nullptr || hilfe->kameraZeiten->empty()) { return true; }
    bool an = false;
    for (const auto& [ab, wert] : *hilfe->kameraZeiten) {
        if (ab > t) { break; }
        an = wert;
    }
    return an;
}

// Die Saat einer Figur: Saat der Szene und ihr Name (klein) - unabhaengig von der Reihenfolge der Figuren.
std::uint64_t figurSaat(std::uint64_t saat, const std::string& name) {
    std::uint64_t h = 0xCBF29CE484222325ULL ^ saat;
    for (const char c : name) {
        h ^= static_cast<std::uint64_t>(static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(c))));
        h *= 0x100000001B3ULL;
    }
    return h ^ (saat << 1);
}

// KAMPF a: die Befehle der Kraefte, die dieser Teil rechnet - der Blitz (SET_FORCE_LIGHTNING, SET_FORCE_LIGHTNING_LEVEL) und
// der Stoss (a3: SET_FORCE_PUSH, SET_FORCE_PUSH_LEVEL, SET_FORCE_PUSH_FAKE). Griff und die uebrigen Kraefte folgen
// (NOTIZEN_kampf_1911.md, Abschnitte 10 und 11).
// KAMPF a4: BHED_KAMPF_GRIFF=0 laesst SET_FORCE_GRIP aus (der Stand vor a4, Rot-Lauf).
bool kampfGriffAn() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_GRIFF");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}
// KAMPF a5: BHED_KAMPF_A5=0 laesst SET_FORCE_RAGE, SET_FORCE_HEAL und SET_FORCE_PULL aus (der Stand vor a5, Rot-Lauf).
bool kampfA5An() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_A5");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}
// KAMPF b1: die Waffen dieses Teils - die Blaster-Familie der Skripte (Movie Duels WP_BLASTER, WP_BATTLEDROID, WP_CLONECARBINE;
// OpenJK kennt nur WP_BLASTER - die beiden anderen hat sein weapon_t nicht). Die uebrigen Waffen folgen in Teil b4.
bool schussWaffeImTeil(const std::string& w) {
    if (w == "WP_BLASTER") { return true; }
    return regelwerkMovieDuels() && (w == "WP_BATTLEDROID" || w == "WP_CLONECARBINE");
}
std::string waffeJetzt(const Actor& a, const ActorState& st) { return gross(st.waffe.empty() ? a.startWaffe : st.waffe); }
// KAMPF b1: SET_ALT_FIRE / SET_SHOT_SPACING - die Befehle, die die Waffe stellen (KampfWaffenBefehl)
bool waffeBefehl(const ActorStep& s) { return s.kind == ActorStep::Kind::AltFeuer || s.kind == ActorStep::Kind::ShotSpacing; }
bool machtImTeil(const ActorStep& s) {
    if (s.kind != ActorStep::Kind::Macht && s.kind != ActorStep::Kind::MachtStufe) { return false; }
    if (s.text == "FP_GRIP") { return kampfGriffAn(); }   // KAMPF a4
    // KAMPF a5: Rage (ForceRage, der Fall FP_RAGE), Heilen (ForceHeal, der Fall FP_HEAL), Ziehen (ForceThrow mit pull)
    if (s.text == "FP_RAGE" || s.text == "FP_HEAL" || s.text == "FP_PULL") { return kampfA5An(); }
    return s.text == "FP_LIGHTNING" || s.text == "FP_PUSH" || s.text == "PUSH_FAKE";
}
// KAMPF a3: SET_FORCE_PUSH_FAKE ruft ForceThrow sofort, im Denkbild des Befehls nach ClientThink (ICARUS am Ende von
// NPC_Think); alle anderen Befehle setzen nur Bits, die der naechste ClientThink liest.
bool machtSofort(const ActorStep& s) { return s.kind == ActorStep::Kind::Macht && s.text == "PUSH_FAKE"; }
// Das Denkbild, in dem ein Befehl wirkt (das Skript laeuft am Ende von NPC_Think).
int machtDenkbild(const ActorStep& s) {
    return (static_cast<int>(std::floor(s.startMs / kKampfDenkMs)) + (machtSofort(s) ? 0 : 1)) * kKampfDenkMs;
}
// KAMPF a3: ps.velocity zur Zeit t - nach dem letzten Denkbild des Wegs (LaufZustand::tempoVek), ohne Weg 0.
void geschwBei(const Actor& a, double t, float aus[3]) {
    aus[0] = aus[1] = aus[2] = 0.0F;
    for (auto it = a.steps.rbegin(); it != a.steps.rend(); ++it) {
        const ActorStep& s = *it;
        if (s.kind != ActorStep::Kind::WalkTo || !s.lauf || s.lauf->takte.empty()) { continue; }
        if (t < s.startMs - 0.5 || t > s.endMs + 0.5) { continue; }
        const LaufZustand z = zustandBei(*s.lauf, t);
        for (int k = 0; k < 3; ++k) { aus[k] = z.tempoVek[static_cast<std::size_t>(k)]; }
        return;
    }
}

// KAMPF a: client->playerTeam zur Zeit t - die .npc ("playerTeam") und SET_PLAYER_TEAM aus dem Skript (Actor::teamGesetzt).
std::string teamDerFigur(const Actor& a, const SzenenHilfe* hilfe, double t) {
    std::string team;
    if (hilfe != nullptr && hilfe->npcs != nullptr) {
        if (const auto it = hilfe->npcs->find(klein(a.npcType)); it != hilfe->npcs->end()) { team = gross(it->second.team); }
    }
    for (const auto& [ab, neu] : a.teamGesetzt) {
        if (ab < t) { team = gross(neu); }
    }
    return team;
}

using AnimTafel = std::unordered_map<std::string, KampfAnimMass>;
std::shared_ptr<const AnimTafel> animTafelAus(const std::vector<AnimEntry>& satz) {
    auto t = std::make_shared<AnimTafel>();
    t->reserve(satz.size());
    for (const AnimEntry& e : satz) {
        KampfAnimMass m;
        m.bilder = std::max(e.numFrames, 0);
        // frameLerp wie die Engine: ceil(1000 / fps), rueckwaerts negativ (animBildMs gibt den Betrag)
        const double b = animBildMs(e);
        m.bildMs = static_cast<int>(e.fps < 0 ? -b : b);
        m.schleife = e.loopFrame;
        t->emplace(e.name, m);   // der erste Eintrag eines Namens gilt (wie frameForAnimationIn)
    }
    return t;
}

}  // namespace

// ps.weapon == WP_SABER: die Waffe aus SET_WEAPON, sonst die der .npc.
bool kampfHatSchwert(const Actor& a, const ActorState& st) {
    std::string w = st.waffe.empty() ? a.startWaffe : st.waffe;
    for (char& c : w) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
    return w == "WP_SABER";
}

bool kampfAn() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}

bool kampfSchussAn() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_SCHUSS");
        return v == nullptr || std::string(v) != "0";
    }();
    return an;
}

namespace {
std::atomic<int> g_kampfEndeAlt{-1};   // -1: noch nicht gelesen (BHED_KAMPF_ENDE_ALT), 0 nein, 1 ja
}  // namespace

void kampfEndeAltSetzen(bool alt) noexcept { g_kampfEndeAlt.store(alt ? 1 : 0); }

bool kampfEndeAlt() noexcept {
    int v = g_kampfEndeAlt.load();
    if (v < 0) {
        const char* e = std::getenv("BHED_KAMPF_ENDE_ALT");
        v = (e != nullptr && std::string(e) == "1") ? 1 : 0;
        g_kampfEndeAlt.store(v);
    }
    return v == 1;
}

bool kampfSchiesst(const Actor& a, const ActorState& st) {
    return kampfAn() && kampfSchussAn() && st.firing && !st.removed && st.verhalten == "BS_CINEMATIC" && !a.npcType.empty() &&
           !a.echterSpieler && a.brushModel <= 0 && !a.fahrzeug.da && schussWaffeImTeil(waffeJetzt(a, st));
}

bool kampfMachtAn() noexcept {
    static const bool an = [] {
        const char* v = std::getenv("BHED_KAMPF_MACHT");
        return v == nullptr || std::strcmp(v, "0") != 0;
    }();
    return an;
}

void kampfPlaeneRechnen(Scene& sc, const SzenenHilfe* hilfe) {
    sc.kampfSaat = hilfe != nullptr ? hilfe->kampfSaat : 0;
    sc.kampfFiguren = 0;
    for (Actor& a : sc.actors) {
        a.kampf.reset();
        a.kampfQuelle.reset();
        a.machtQuelle.reset();
        a.schussQuelle.reset();   // KAMPF b1
        a.machtFolge.reset();
        a.machtSchock.clear();
        a.machtSchliere.clear();
        a.machtWurf.clear();
    }
    if (hilfe == nullptr || !hilfe->animSatz || !kampfAn()) { return; }
    const KampfRegeln regeln = kampfRegeln(regelwerkMovieDuels());
    std::map<const std::vector<AnimEntry>*, std::shared_ptr<const AnimTafel>> tafeln;
    double szenenEnde = sc.durationMs;
    for (const Actor& a : sc.actors) {
        for (const ActorStep& s : a.steps) {
            if (s.endMs < 600000.0) { szenenEnde = std::max(szenenEnde, s.endMs); }
        }
    }
    for (Actor& a : sc.actors) {
        if (a.npcType.empty() || a.echterSpieler || a.brushModel > 0 || a.fahrzeug.da) { continue; }
        // Bekommt die Figur ueberhaupt SET_FIRE_WEAPON "true"?
        double ersteAn = -1.0;
        double letzteAus = -1.0;
        bool an = false;
        for (const ActorStep& s : a.steps) {
            if (s.kind != ActorStep::Kind::Fire) { continue; }
            if (s.value > 0.5F) {
                if (ersteAn < 0.0 || s.startMs < ersteAn) { ersteAn = s.startMs; }
                an = true;
            } else {
                letzteAus = std::max(letzteAus, s.startMs);
                an = false;
            }
        }
        // KAMPF a: setzt das Skript Kraefte dieser Figur (SET_FORCE_<Kraft>, SET_FORCE_<Kraft>_LEVEL)?
        int tMacht = -1;   // das erste Denkbild, in dem ein Befehl der Kraefte wirkt
        if (kampfMachtAn()) {
            for (const ActorStep& s : a.steps) {
                if (!machtImTeil(s)) { continue; }
                const int d = machtDenkbild(s);
                if (tMacht < 0 || d < tMacht) { tMacht = d; }
            }
        }
        const bool macht = tMacht >= 0;
        if (ersteAn < 0.0 && !macht) { continue; }
        // KAMPF b1/b1b: im Spiel laeuft der Kampf weiter, solange die Karte laeuft - bis zum Ende der Zeitleiste (SzenenHilfe::ablaufEndeMs),
        // nicht nur bis zum letzten Schritt der Figuren (md_gb/cin1_jedi: der letzte Schritt steht bei 3000 ms, die Szene laeuft bis
        // 13100, bd1 feuert nach SET_SHOT_SPACING 9000 wieder). Schuetzen seit b1, Schwertkaempfer und Kraefte seit b1b
        // (kampfEndeAlt: wie vorher).
        const double ablaufEnde = std::max(szenenEnde, hilfe->ablaufEndeMs);
        const double ende = kampfEndeAlt() ? szenenEnde : ablaufEnde;
        const double feuerEnde = (an || letzteAus < ersteAn) ? ende : letzteAus;
        const double schussEnde = (an || letzteAus < ersteAn) ? ablaufEnde : letzteAus;
        // KAMPF b1: feuert sie mit einer Schusswaffe (BS_CINEMATIC: NPC_BSCinematic ruft WeaponThink, NPC_behavior.cpp:237 OJ)?
        int t0s = -1;
        if (ersteAn >= 0.0) {
            const int abZeit = (static_cast<int>(std::floor(ersteAn / kKampfDenkMs)) + 1) * kKampfDenkMs;
            for (int t = abZeit; static_cast<double>(t) <= schussEnde + kKampfDenkMs; t += kKampfDenkMs) {
                if (kampfSchiesst(a, a.at(static_cast<double>(t) - 0.5))) {
                    t0s = t;
                    break;
                }
            }
        }
        const bool schiesstJe = t0s >= 0;
        // PM_SaberDroidWeapon (bg_pmove.cpp:26486 MD, :11256 OJ): Saber-Droiden waehlen ihre Zuege anders - kein Plan.
        const std::string klasse = gross(a.klasse);
        const bool droide = klasse == "CLASS_SABER_DROID" || klasse == "CLASS_SBD";
        if (droide && !macht && !schiesstJe) { continue; }
        int t0 = -1;
        if (ersteAn >= 0.0 && !droide) {
            // Das Skript laeuft am Ende von NPC_Think: das Flag gilt ab dem naechsten Denkbild.
            const int abZeit = (static_cast<int>(std::floor(ersteAn / kKampfDenkMs)) + 1) * kKampfDenkMs;
            for (int t = abZeit; static_cast<double>(t) <= feuerEnde + kKampfDenkMs; t += kKampfDenkMs) {
                if (kaempft(a, a.at(static_cast<double>(t) - 0.5))) {
                    t0 = t;
                    break;
                }
            }
        }
        const bool kaempftJe = t0 >= 0 && !schiesstJe;
        if (!kaempftJe && !macht && !schiesstJe) { continue; }
        // KAMPF a: auch die Kraefte gelten ab dem Denkbild nach dem Befehl (ICARUS am Ende von NPC_Think); der Stoss aus
        // SET_FORCE_PUSH_FAKE im Denkbild des Befehls (machtDenkbild). KAMPF b1: die Schusswaffe ab dem ersten Denkbild mit Feuern.
        int tStart = -1;
        for (const int t : {kaempftJe ? t0 : -1, schiesstJe ? t0s : -1, macht ? tMacht : -1}) {
            if (t >= 0 && (tStart < 0 || t < tStart)) { tStart = t; }
        }
        const std::vector<AnimEntry>* satz = hilfe->animSatz(a.name);
        if (satz == nullptr || satz->empty()) { continue; }
        std::shared_ptr<const AnimTafel>& tafel = tafeln[satz];
        if (!tafel) { tafel = animTafelAus(*satz); }
        const ActorState anfang = a.at(static_cast<double>(tStart) - 0.5);
        KampfFigurWerte w;
        w.macht = macht;
        w.kaempft = kaempftJe;
        w.schiesst = schiesstJe;
        w.standHoehe = a.hoeheOben;   // KAMPF b1: client->standheight / crouchheight (ViewHeightFix)
        w.hockHoehe = a.hockHoehe;
        {
            std::string waffe = anfang.waffe.empty() ? a.startWaffe : anfang.waffe;
            w.waffe = gross(waffe);
        }
        // KAMPF b1: der Block der Waffe aus der weapons.dat (WP_LoadWeaponParms)
        if (schiesstJe && hilfe->waffen != nullptr) {
            if (const auto it = hilfe->waffen->find(w.waffe); it != hilfe->waffen->end()) { w.waffenDaten = it->second.werte; }
        }
        w.klasse = klasse;
        w.rang = klein(a.rang);
        w.stil = saberStilJetzt(a, anfang);
        if (w.stil <= 0) { w.stil = a.startStil > 0 ? a.startStil : 2; }
        if (hilfe->npcs != nullptr) {
            if (const auto it = hilfe->npcs->find(klein(a.npcType)); it != hilfe->npcs->end()) {
                const auto kraft = [&](const char* k) {
                    const auto f = it->second.kraefte.find(k);
                    return f == it->second.kraefte.end() ? 0 : f->second;
                };
                w.saberAngriff = kraft("fp_saber_offense");
                w.saberAbwehr = kraft("fp_saber_defense");
                // KAMPF a: alle Kraefte der .npc (die Namen der FPTable gross: "fp_lightning" -> "FP_LIGHTNING")
                if (macht) {
                    for (const auto& [k, v] : it->second.kraefte) { w.kraefte[gross(k)] = v; }
                }
            }
        }
        w.animStil = gross(a.animStil);
        w.animStilAn = animStilAktiv();
        // KAMPF a5: health und stats[STAT_MAX_HEALTH] wie NPC_Begin (Karte, .npc, Schwierigkeit: Actor::gesundheitStart) - fuer
        // Figuren mit Kraeften (ForceRage braucht 10, ForceHeal heilt nur darunter); die Kaempfer der Stufe 1 und 2 rechnen wie bisher.
        if (macht && a.gesundheitStart > 0) {
            w.gesundheit = a.gesundheitStart;
            w.maxGesundheit = a.gesundheitStart;
        }
        w.zweiSchwerter = anfang.dualSabers;
        for (std::size_t n = 0; n < 2; ++n) {
            const int art = anfang.saber[n].art;
            KampfSchwert& k = w.schwert[n];
            if (art < 0 || static_cast<std::size_t>(art) >= a.saberArten.size()) { continue; }
            const SaberArt& sa = a.saberArten[static_cast<std::size_t>(art)];
            k.typ = sa.typ;
            k.klingen = std::max(sa.numBlades, 1);
            k.stilEineKlinge = sa.stilEineKlinge;
            k.stilGelernt = sa.stilGelernt;
            k.stilVerboten = sa.stilVerboten;
            k.maxKette = sa.maxKette;
            k.zweihaendig = sa.zweihaendig;
            k.tempoSkala = sa.tempoSkala;
            k.ausfallZug = sa.ausfallZug;
            k.schwungKlang = sa.schwungKlang;
            k.kontakt = sa.kontakt;   // KAMPF c2: was der Schaden am Koerper vom Schwert liest
        }
        const std::shared_ptr<const AnimTafel> anims = tafel;
        w.anim = [anims](const std::string& n) {
            const auto it = anims->find(n);
            return it == anims->end() ? KampfAnimMass{0, 50} : it->second;
        };
        w.saat = figurSaat(sc.kampfSaat, a.name);
        // jede Figur ihre eigene Nummer (s.number): beim Klingenkontakt stehen zwei Figuren in der Umgebung (Stufe 2)
        w.nummer = 1 + static_cast<int>(&a - sc.actors.data());
        const std::unique_ptr<KampfFigur> figur = kampfFigur(regeln, w);
        if (!figur) { continue; }
        const int schwierigkeit = hilfe->schwierigkeit;
        // KAMPF a: eine Kraft laeuft ueber das Skript hinaus (der Blitz haelt 500 ms nach, die Animation laeuft aus) - die
        // Eingaben einer Figur mit Kraeften gehen bis zum Ende der Szene.
        const double eingabeEnde = std::max({kaempftJe ? feuerEnde : -1.0, schiesstJe ? schussEnde : -1.0, macht ? ende : -1.0});
        const auto eingabe = [&](int zeit, KampfTaktEingabe& e) {
            const double t = static_cast<double>(zeit);
            if (t > eingabeEnde + kKampfDenkMs) { return false; }
            const ActorState st = a.at(t - 0.5);
            if (st.removed) { return false; }
            // KAMPF c1: "if ( self->health <= 0 ) { DeadThink(); ... return; }" - ein Toter denkt nicht mehr ueber NPC_Think, kein
            // WeaponThink, kein Kampf (NPC.cpp:2392-2403 OJ, :2853-2864 MD). Stirbt er im Serverbild T (G_Damage aus einem Geschoss, das
            // nach ihm denkt), denkt er in T noch, ab T + 50 nicht mehr.
            if (kampfC1An() && a.getoetetMs >= 0.0 && t > a.getoetetMs + 1e-6) { return false; }
            e = KampfTaktEingabe{};
            e.zeit = zeit;
            e.feuer = (kaempftJe && kaempft(a, st)) || (schiesstJe && kampfSchiesst(a, st));
            if (schiesstJe) {
                // KAMPF b1: SET_ALT_FIRE / SET_SHOT_SPACING wirken im Denkbild nach dem Befehl (ICARUS am Ende von NPC_Think); was vor dem
                // ersten Denkbild stand, gilt in diesem (in der Reihenfolge des Skripts)
                for (const ActorStep& s : a.steps) {
                    if (!waffeBefehl(s)) { continue; }
                    const int d = machtDenkbild(s);
                    if (d != zeit && !(zeit == tStart && d < tStart)) { continue; }
                    KampfWaffenBefehl b;
                    b.befehl = s.kind == ActorStep::Kind::AltFeuer ? "ALT_FIRE" : "SHOT_SPACING";
                    b.wert = static_cast<int>(s.value);
                    e.waffeBefehle.push_back(std::move(b));
                }
                // Ort und Gier wie die Szene (der Nickwinkel und die Muendung folgen in kampfSchussLage)
                e.lageDa = true;
                for (int k = 0; k < 3; ++k) {
                    e.ort[k] = st.pos[k];
                    e.winkel[k] = k == 1 ? st.angles[1] : 0.0F;
                    e.auge[k] = st.pos[k];
                }
                e.auge[2] += kStandAugenhoehe;
            }
            if (macht) {
                e.team = teamDerFigur(a, hilfe, t);
                // die Befehle, die das Skript im Denkbild davor setzte (am Ende von NPC_Think), in ihrer Reihenfolge
                for (const ActorStep& s : a.steps) {
                    if (!machtImTeil(s) || machtDenkbild(s) != zeit) { continue; }
                    KampfMachtBefehl b;
                    b.kraft = s.text;
                    b.stufe = s.kind == ActorStep::Kind::MachtStufe;
                    b.wert = static_cast<int>(s.value);
                    (machtSofort(s) ? e.machtSofort : e.macht).push_back(std::move(b));
                }
            }
            e.schussAbstand = -1;   // SET_SHOT_SPACING gilt fuer Schusswaffen; ChangeWeapon setzt beim Schwert 0
            e.kamera = kameraBei(hilfe, t);
            e.schwierigkeit = schwierigkeit;
            e.klingeAn = st.saberActive;
            e.geduckt = st.crouched;
            if (const LaufTakt* lt = laufTaktBei(a, t)) {
                e.vor = lt->vor;
                e.seit = lt->seit;
                e.gehTaste = lt->gehTaste;
                e.tempo = lt->tempo;
                e.msec = lt->msec;
                e.geduckt = e.geduckt || lt->geduckt;
            }
            e.beine = st.animation;
            if (st.beineTimerBisMs > t) { e.beineTimer = static_cast<int>(std::min(st.beineTimerBisMs - t, 1.0e9)); }
            // Eine Animation, die das Skript seit dem letzten Denkbild auf den Oberkoerper gesetzt hat (mit Timer).
            if (st.torsoTimerBisMs > t) {
                const bool eigen = !st.torsoAnimation.empty();
                const double seit = eigen ? st.torsoStartMs : st.animStartMs;
                // KAMPF c1: im ersten Denkbild des Plans auch eine Animation, die schon vorher lief (ps.torsoAnim und torsoAnimTimer stehen
                // dann schon) - so der Schmerz eines Schuetzen, der getroffen wurde, bevor er zu feuern begann
                if (seit > t - kKampfDenkMs - 0.5 || (kampfC1An() && zeit == tStart)) {
                    e.torsoSkript = eigen ? st.torsoAnimation : st.animation;
                    e.torsoSkriptTimer = static_cast<int>(std::min(st.torsoTimerBisMs - t, 1.0e9));
                }
            }
            return true;
        };
        // Die Eingaben stehen mit der Szene fest - gemerkt, damit die Vorschau den Kampf mit den Folgen der
        // Klingenkontakte neu rechnen kann (Stufe 2). Hier laeuft er einmal ohne Kontakt durch.
        auto quelle = std::make_shared<KampfQuelle>();
        quelle->anfang = figur->kopie();
        quelle->abZeit = tStart;
        if (kampfC2An()) { quelle->todMs = a.getoetetMs; }   // KAMPF c2
        for (int zeit = tStart;; zeit += kKampfDenkMs) {
            KampfTaktEingabe e;
            if (!eingabe(zeit, e)) { break; }
            quelle->eingaben.push_back(std::move(e));
        }
        KampfLauf lauf(quelle);
        while (lauf.schritt()) {}
        KampfPlan plan = lauf.plan();
        if (plan.torso.empty() && plan.beine.empty() && plan.klaenge.empty() && !plan.hatMacht()) { continue; }
        if (plan.wuerfe > 0 && kaempftJe) { ++sc.kampfFiguren; }
        a.kampf = std::make_shared<const KampfPlan>(std::move(plan));
        // Nur Kaempfer rechnet die Kopplung der Klingen nach (gui/app_saber.cpp, Stufe 2); eine Figur nur mit Kraeften
        // fuehrt ihre Quelle fuer die Ziele (kampfMachtZiele).
        if (kaempftJe) {
            a.kampfQuelle = std::move(quelle);
        } else if (macht) {
            a.machtQuelle = std::move(quelle);
        } else {
            a.schussQuelle = std::move(quelle);   // KAMPF b1
        }
    }
}

// --- KAMPF a: die Ziele der Kraefte --------------------------------------------------------------------------------
namespace {
constexpr double kClientMs = 8.0;   // com_maxfps 125: cgame schreibt renderInfo je Clientbild (wie saberkontakt.h)
constexpr int kEntityWelt = 1022;   // ENTITYNUM_WORLD
// NPC_SetMiscDefaultData (NPC_spawn.cpp:343-346 und :400-410 OJ, :491-503, :540-545 und :619-630 MD): wem keine Kraft
// etwas tut (SCF_NO_FORCE) und wer ein Boss ist (NPCAI_BOSS_CHARACTER: widersteht dem Blitz, ForceLightningDamage).
bool npcKeineMachtVorgabe(const Actor& b, const SzenenHilfe& hilfe, bool md) {
    const auto gleich = [&](const char* n) { return engineNamenGleich(b.npcType, n); };
    if (gleich("Yoda")) { return true; }
    if (!md) { return false; }
    if (gleich("Ep1_Yoda") || gleich("Ep2_Yoda") || gleich("Ep3_Yoda") || gleich("md_yoda") || gleich("md_yoda_ep2") ||
        gleich("md_yoda_ot") || gleich("md_yoda_hr") || gleich("Ep7_Snoke") || gleich("Ep8_Snoke") || gleich("Emperor_Palpatine")) {
        return true;
    }
    if (hilfe.npcs != nullptr) {
        if (const auto it = hilfe.npcs->find(klein(b.npcType)); it != hilfe.npcs->end() && it->second.kraftNutzer) { return true; }
    }
    return false;
}
bool npcBoss(const Actor& b, bool md) {
    const auto gleich = [&](const char* n) { return engineNamenGleich(b.npcType, n); };
    const std::string k = gross(b.klasse);
    if (gleich("Yoda") || gleich("tavion_scepter") || gleich("alora_dual")) { return true; }
    if (k == "CLASS_DESANN" || k == "CLASS_TAVION" || k == "CLASS_LUKE" || k == "CLASS_KYLE") { return true; }
    if (md) {
        if (k == "CLASS_YODA" || gleich("Ep1_Yoda") || gleich("Ep2_Yoda") || gleich("Ep3_Yoda") || gleich("md_yoda") ||
            gleich("md_yoda_ep2") || gleich("md_yoda_ot") || gleich("md_yoda_hr")) {
            return true;
        }
    }
    return false;
}
// Schnitt eines Strahls mit einem Kasten (Platten): der Bruchteil des Eintritts in [0, 1), sonst < 0.
float strahlKasten(const float von[3], const float bis[3], const float lo[3], const float hi[3]) {
    float t0 = 0.0F;
    float t1 = 1.0F;
    for (int i = 0; i < 3; ++i) {
        const float d = bis[i] - von[i];
        if (std::fabs(d) < 1.0e-9F) {
            if (von[i] < lo[i] || von[i] > hi[i]) { return -1.0F; }
            continue;
        }
        float a = (lo[i] - von[i]) / d;
        float b = (hi[i] - von[i]) / d;
        if (a > b) { std::swap(a, b); }
        t0 = std::max(t0, a);
        t1 = std::min(t1, b);
        if (t0 > t1) { return -1.0F; }
    }
    return t0 < 1.0F ? t0 : -1.0F;
}
}  // namespace

namespace {
void planEinrechnen(const KampfPlan& p, ActorState& st, double ms);
// KAMPF a4: Animationen, die eine Kraft an einem Ziel startete (NPC_SetAnim), als Stuecke seines Plans.
void folgeStarts(KampfPlan& folge, double ms, const std::vector<KampfAnimStart>& starts) {
    for (const KampfAnimStart& s : starts) {
        if (s.anim.empty()) { continue; }
        KampfStueck k;
        k.abMs = ms;
        k.anim = s.anim;
        k.tempo = s.tempo;
        k.blendMs = static_cast<double>(s.blendMs);
        k.bisMs = ms + static_cast<double>(std::max(s.timerMs, 0));
        k.versatzMs = static_cast<double>(s.versatzMs);
        k.zug = "Macht";
        k.schleife = s.schleife;
        std::vector<KampfStueck>& l = s.torso ? folge.torso : folge.beine;
        while (!l.empty() && l.back().abMs >= ms) { l.pop_back(); }
        l.push_back(std::move(k));
    }
}
// KAMPF a4: der Timer, den der Griff an einem Ziel stehen liess (ps.torsoAnimTimer / legsAnimTimer nach dem Denkbild; beim
// Loslassen kappt WP_ForcePowerStop den Oberkoerper auf holdTime und gibt die Beine frei, wp_saber.cpp:13077-13090 OJ).
void folgeTimer(std::vector<KampfStueck>& l, const std::string& anim, double ms, int timer) {
    if (!l.empty() && l.back().anim == anim) { l.back().bisMs = ms + static_cast<double>(std::max(timer, 0)); }
}
// KAMPF a4: ein Ziel, das ein Griff haelt - sein Zustand zwischen den Denkbildern des Werfers. Der Griff setzt ps.velocity, das
// Ziel bewegt sich in seinem eigenen Pmove (ohne Schwerkraft, solange EF_FORCE_GRIPPED) - gerechnet mit stossSchritt wie der Weg,
// den die App spaeter daraus baut (stossWege, planeStosslauf); der Ort fliesst ins naechste Denkbild des Werfers zurueck (der
// Griff zieht den Kopf zu gripOrg).
struct GriffZiel {
    bool an = false;
    bool los = false;            // WP_ForcePowerStop hat losgelassen
    LaufZustand z;
    LaufWerte w;
    NavVec vorher{};             // Ort nach dem Denkbild davor (cgame mittelt dazwischen)
    double zeit = 0.0;           // bis zu diesem Denkbild gerechnet
    KampfPlan folge;             // die Animationen, die der Griff am Ziel startete
    std::string torso;
    double torsoBis = 0.0;
    std::string beine;
    double beineBis = 0.0;
    bool gierDa = false;
    float gier = 0.0F;
    bool schwertAus = false;
};
}  // namespace

void kampfMachtZiele(Scene& sc, const SzenenHilfe& hilfe, const std::shared_ptr<const NavWelt>& weltHalt) {
    const NavWelt* welt = weltHalt.get();
    if (!kampfMachtAn()) { return; }
    // Die Folgen an den Zielen entstehen hier neu (der Aufruf kommt nach jedem Durchgang der Schwerkraft).
    for (Actor& b : sc.actors) {
        b.machtFolge.reset();
        b.machtSchock.clear();
        b.machtSchliere.clear();
        b.machtWurf.clear();
        b.machtGegriffen.clear();   // KAMPF a4
        b.machtSchwertAusMs = -1.0;
    }
    const bool md = regelwerkMovieDuels();
    std::map<const std::vector<AnimEntry>*, std::shared_ptr<const AnimTafel>> tafeln;
    struct Folge {
        double ms = 0.0;
        KampfZielFolge f;
    };
    std::map<int, std::vector<Folge>> proZiel;
    const auto nummerVon = [&](const Actor& b) { return b.echterSpieler ? 0 : 1 + static_cast<int>(&b - sc.actors.data()); };
    for (Actor& a : sc.actors) {
        const std::shared_ptr<const KampfQuelle> q = a.machtQuelle ? a.machtQuelle : a.kampfQuelle;
        if (!q || !a.kampf) { continue; }
        const KampfPlan& alt = *a.kampf;
        // KAMPF a4: ForceGrip sucht in jedem Denkbild, in dem das Skript BUTTON_FORCEGRIP haelt; der Fall FP_GRIP laeuft, bis die
        // Kraft endet (beim Halten forcePowerDuration = level.time + 100, wp_saber.cpp:10539 OJ / :35978 MD; WP_ForcePowerStop in
        // WP_ForcePowersUpdate eines spaeteren Denkbilds) - Ziele bis vier Denkbilder nach dem letzten mit griff.
        const auto griffNoetig = [&alt](std::size_t i) {
            for (std::size_t j = i >= 4 ? i - 4 : 0; j <= i; ++j) {
                if (j < alt.griff.size() && alt.griff[j] != 0) { return true; }
            }
            return false;
        };
        const auto zieleNoetig = [&alt, &griffNoetig](std::size_t i) {
            return (i < alt.blitz.size() && alt.blitz[i] != 0) || (i < alt.stoss.size() && alt.stoss[i] != 0) ||   // KAMPF a3
                   griffNoetig(i);
        };
        bool irgendwo = false;
        const std::size_t denkbilder = std::max({alt.blitz.size(), alt.stoss.size(), alt.griff.size()});
        for (std::size_t i = 0; i < denkbilder && !irgendwo; ++i) { irgendwo = zieleNoetig(i); }
        if (!irgendwo) { continue; }
        auto neu = std::make_shared<KampfQuelle>(*q);
        // die Ziele eines frueheren Durchgangs (kampfMachtZiele laeuft nach jeder Schwerkraft, die Quelle traegt sie schon) - sonst
        // stuenden sie doppelt in der Liste (KAMPF a3: obi2 zweimal geworfen)
        for (KampfTaktEingabe& e : neu->eingaben) { e.ziele.clear(); }
        std::map<int, GriffZiel> griffe;   // KAMPF a4: die Gegriffenen dieser Figur (nach s.number)
        const auto baue = [&](KampfTaktEingabe& e) {
            const double i = (static_cast<double>(e.zeit) - alt.abMs) / static_cast<double>(kKampfDenkMs);
            const auto bi = static_cast<std::size_t>(std::max(i, 0.0));
            // ForceShootLightning lief in diesem Denkbild nur, wenn der Blitz danach aktiv ist (WP_ForcePowersUpdate
            // stoppt eine abgelaufene Kraft VOR WP_ForcePowerRun, wp_saber.cpp:14336-14352 OJ); ForceThrow sucht Ziele erst,
            // wenn es bis zum Bild des Stosses kam (KAMPF a3, KampfTaktAusgabe::stossBis).
            if (!zieleNoetig(bi)) { return; }
            const bool griffDa = griffNoetig(bi);   // KAMPF a4
            const double t = static_cast<double>(e.zeit);
            const ActorState st = a.at(t - 0.5);
            const double tc = std::floor((t - 0.5) / kClientMs) * kClientMs;   // das letzte Clientbild vor dem Serverbild
            e.lageDa = true;
            for (int k = 0; k < 3; ++k) {
                e.ort[k] = st.pos[k];
                e.winkel[k] = st.angles[k];
                e.handL[k] = st.pos[k];
                e.handR[k] = st.pos[k];
                e.auge[k] = st.pos[k];
            }
            e.auge[2] += kStandAugenhoehe;
            if (hilfe.haende) { (void)hilfe.haende(a, tc, e.handL, e.handR); }
            if (hilfe.augenPunkt) { (void)hilfe.augenPunkt(a, tc, e.auge); }
            // KAMPF a3: ps.velocity und die Welt fuer die Spuren des Stosses (eyePoint nach vorn, zu den Zielen, G_CheckForLedge)
            geschwBei(a, t, e.geschw);
            if (welt != nullptr && welt->spur) {
                e.weltSpur = [weltHalt](const float* von, const float* lo, const float* hi, const float* bis, int maske) {
                    const NavSpur r = weltHalt->spur(NavVec{von[0], von[1], von[2]}, NavVec{lo[0], lo[1], lo[2]}, NavVec{hi[0], hi[1], hi[2]},
                                                 NavVec{bis[0], bis[1], bis[2]}, kNavKeineEntity, static_cast<std::uint32_t>(maske));
                    KampfSpur k;
                    k.fraction = r.fraction;
                    k.startsolid = r.startsolid;
                    k.allsolid = r.allsolid;
                    k.endpos[0] = r.endpos[0];
                    k.endpos[1] = r.endpos[1];
                    k.endpos[2] = r.endpos[2];
                    return k;
                };
            }
            if (welt != nullptr && welt->pvs) {
                e.weltSicht = [weltHalt](const float* x, const float* y) {
                    return weltHalt->pvs(NavVec{x[0], x[1], x[2]}, NavVec{y[0], y[1], y[2]});
                };
            }
            for (const Actor& b : sc.actors) {
                if (&b == &a || b.brushModel > 0 || (b.npcType.empty() && !b.echterSpieler) || b.fahrzeug.da) { continue; }
                if (b.erscheintMs >= 0.0 && t < b.erscheintMs) { continue; }
                const ActorState sb = b.at(t - 0.5);
                if (sb.removed) { continue; }
                KampfZiel z;
                z.nummer = nummerVon(b);
                for (int k = 0; k < 3; ++k) {
                    z.ort[k] = sb.pos[k];
                    z.winkel[k] = sb.angles[k];
                }
                z.mins[0] = z.mins[1] = -b.halbBreite;
                z.maxs[0] = z.maxs[1] = b.halbBreite;
                z.mins[2] = -24.0F;   // DEFAULT_MINS_2
                z.maxs[2] = sb.crouched ? b.hockHoehe : b.hoeheOben;
                z.gesundheit = (b.getoetetMs >= 0.0 && t >= b.getoetetMs) ? 0 : (b.gesundheitStart > 0 ? b.gesundheitStart : 100);
                z.klasse = gross(b.klasse);
                z.rang = klein(b.rang);
                if (hilfe.npcs != nullptr) {
                    if (const auto it = hilfe.npcs->find(klein(b.npcType)); it != hilfe.npcs->end()) {
                        for (const auto& [k, v] : it->second.kraefte) { z.kraefte[gross(k)] = v; }
                    }
                }
                z.team = teamDerFigur(b, &hilfe, t);
                if (b.echterSpieler && z.team.empty()) { z.team = "TEAM_PLAYER"; }   // ClientSpawn: playerTeam TEAM_PLAYER
                z.waffe = gross(sb.waffe.empty() ? b.startWaffe : sb.waffe);
                z.schwertAn = z.waffe == "WP_SABER" && sb.saberActive;
                z.keineMacht = npcKeineMachtVorgabe(b, hilfe, md);
                for (const ActorStep& s : b.steps) {
                    if (s.kind == ActorStep::Kind::KeineMacht && s.startMs < t) { z.keineMacht = s.value > 0.5F; }
                }
                z.boss = !b.echterSpieler && npcBoss(b, md);
                z.unsichtbar = !sb.visible;
                geschwBei(b, t, z.geschw);   // KAMPF a3
                if (hilfe.npcs != nullptr) {
                    if (const auto it = hilfe.npcs->find(klein(b.npcType)); it != hilfe.npcs->end()) { z.keinRueckstoss = it->second.keinRueckstoss; }
                }
                z.beine = sb.animation;
                if (sb.beineTimerBisMs > t) { z.beineTimer = static_cast<int>(std::min(sb.beineTimerBisMs - t, 1.0e9)); }
                z.torso = sb.torsoAnimation.empty() ? sb.animation : sb.torsoAnimation;
                if (sb.torsoTimerBisMs > t) { z.torsoTimer = static_cast<int>(std::min(sb.torsoTimerBisMs - t, 1.0e9)); }
                if (hilfe.animSatz) {
                    if (const std::vector<AnimEntry>* satz = hilfe.animSatz(b.name); satz != nullptr && !satz->empty()) {
                        std::shared_ptr<const AnimTafel>& tafel = tafeln[satz];
                        if (!tafel) { tafel = animTafelAus(*satz); }
                        const std::shared_ptr<const AnimTafel> anims = tafel;
                        z.anim = [anims](const std::string& n) {
                            const auto it = anims->find(n);
                            return it == anims->end() ? KampfAnimMass{0, 50} : it->second;
                        };
                    }
                }
                // KAMPF a4: was der Griff liest - NPC_type und das Drehtempo (yawSpeed der .npc bzw. SET_YAWSPEED)
                z.npcTyp = b.npcType;
                {
                    float rate = b.startDrehrate;
                    for (const ActorStep& s : b.steps) {
                        if (s.kind == ActorStep::Kind::TurnRate && s.startMs < t) { rate = s.value; }
                    }
                    z.gierTempo = (rate - 60.0F) / 3.0F;   // turnRateFor rueckwaerts: Grad je Sekunde = 60 + yawSpeed * 3
                }
                if (griffDa) {
                    // Ein Ziel, das der Griff dieser Figur haelt, steht dort, wohin er es bewegt hat, und spielt, was er ihm gab.
                    ActorState sk = b.at(tc);
                    const auto gi = griffe.find(z.nummer);
                    if (gi != griffe.end() && gi->second.an && !gi->second.los) {
                        const GriffZiel& g = gi->second;
                        for (std::size_t k = 0; k < 3; ++k) {
                            z.ort[k] = g.z.ort[k];
                            z.geschw[k] = g.z.tempoVek[k];
                        }
                        z.amBoden = g.z.amBoden;
                        z.gegriffen = g.z.gegriffen;
                        z.pmZeit = g.z.pmZeit;
                        z.torso = g.torso;
                        z.torsoTimer = static_cast<int>(std::max(0.0, g.torsoBis - t));
                        z.beine = g.beine;
                        z.beineTimer = static_cast<int>(std::max(0.0, g.beineBis - t));
                        if (g.gierDa) { z.winkel[1] = g.gier; }
                        if (g.schwertAus) { z.schwertAn = false; }
                        planEinrechnen(g.folge, sk, tc);
                        const double anteil = std::clamp((tc - (t - kKampfDenkMs)) / kKampfDenkMs, 0.0, 1.0);
                        for (std::size_t k = 0; k < 3; ++k) {
                            sk.pos[k] = static_cast<float>(g.vorher[k] + (g.z.ort[k] - g.vorher[k]) * anteil);
                        }
                        if (g.gierDa) { sk.angles[1] = g.gier; }
                    }
                    if (hilfe.kopfPunkt) { z.kopfDa = hilfe.kopfPunkt(b, sk, tc, z.kopf, z.hals); }
                }
                // Sicht und Spur, wie ForceShootLightning sie fragt (wp_saber.cpp:11226-11251 OJ): die Mitte des Kastens
                float lo[3];
                float hi[3];
                float mitte[3];
                for (int k = 0; k < 3; ++k) {
                    lo[k] = z.ort[k] + z.mins[k];
                    hi[k] = z.ort[k] + z.maxs[k];
                    mitte[k] = lo[k] + (hi[k] - lo[k]) * 0.5F;
                }
                const NavVec hand{e.handL[0], e.handL[1], e.handL[2]};
                const NavVec ziel{mitte[0], mitte[1], mitte[2]};
                z.sichtHand = welt == nullptr || !welt->pvs || welt->pvs(ziel, hand);
                if (welt != nullptr && welt->spur) {
                    const NavSpur r = welt->spur(hand, NavVec{0.0F, 0.0F, 0.0F}, NavVec{0.0F, 0.0F, 0.0F}, ziel, kNavKeineEntity, kNavSolid);
                    if (r.fraction < 1.0F || r.startsolid || r.allsolid) { z.spurHand = kEntityWelt; }
                }
                e.ziele.push_back(std::move(z));
            }
            if (bi < alt.blitz.size() && alt.blitz[bi] == 1) {
                // die Linie (Stufe 1 und 2): gi.trace( handLPoint, handLPoint + 2048 * vorn ) (wp_saber.cpp:11265-11272 OJ)
                const float r = e.winkel[0] * 3.14159265358979F / 180.0F;
                const float y = e.winkel[1] * 3.14159265358979F / 180.0F;
                const float vorn[3] = {std::cos(r) * std::cos(y), std::cos(r) * std::sin(y), -std::sin(r)};
                float ende[3];
                for (int k = 0; k < 3; ++k) { ende[k] = e.handL[k] + 2048.0F * vorn[k]; }
                float bruch = 1.0F;
                if (welt != nullptr && welt->spur) {
                    const NavSpur w2 = welt->spur(NavVec{e.handL[0], e.handL[1], e.handL[2]}, NavVec{0.0F, 0.0F, 0.0F},
                                                  NavVec{0.0F, 0.0F, 0.0F}, NavVec{ende[0], ende[1], ende[2]}, kNavKeineEntity, kNavSolid);
                    bruch = w2.fraction;
                }
                int wer = bruch < 1.0F ? kEntityWelt : -1;
                for (const KampfZiel& z : e.ziele) {
                    float lo[3];
                    float hi[3];
                    for (int k = 0; k < 3; ++k) {
                        lo[k] = z.ort[k] + z.mins[k];
                        hi[k] = z.ort[k] + z.maxs[k];
                    }
                    const float f = strahlKasten(e.handL, ende, lo, hi);
                    if (f >= 0.0F && f < bruch) {
                        bruch = f;
                        wer = z.nummer;
                    }
                }
                e.linieEntity = wer;
                for (int k = 0; k < 3; ++k) { e.linieEnde[k] = e.handL[k] + (ende[k] - e.handL[k]) * bruch; }
            }
        };
        // Denkbild fuer Denkbild: die Eingabe wird vor ihrem Schritt ergaenzt - der Ort eines Gegriffenen haengt vom Griff davor ab.
        KampfLauf lauf(neu);
        std::size_t folgenGelesen = 0;
        for (std::size_t ei = 0;; ++ei) {
            if (ei < neu->eingaben.size()) {
                KampfTaktEingabe& e = neu->eingaben[ei];
                // KAMPF a4: die Gegriffenen bewegen sich in ihrem Pmove bis zu diesem Denkbild (das Ziel denkt vor dem Werfer)
                for (auto& [nr, g] : griffe) {
                    if (!g.an || g.los || welt == nullptr) { continue; }
                    while (g.zeit + kKampfDenkMs <= static_cast<double>(e.zeit)) {
                        g.vorher = g.z.ort;
                        g.zeit += kKampfDenkMs;
                        stossSchritt(*welt, g.w, g.z, g.zeit);
                    }
                }
                baue(e);
            }
            if (!lauf.schritt()) { break; }
            const KampfPlan& pl = lauf.plan();
            for (; folgenGelesen < pl.zielFolgen.size(); ++folgenGelesen) {
                const KampfPlan::ZielFolge& zf = pl.zielFolgen[folgenGelesen];
                const KampfZielFolge& f = zf.folge;
                if (!f.griff) { continue; }
                const Actor* b = nullptr;
                for (const Actor& x : sc.actors) {
                    if (nummerVon(x) == f.nummer) { b = &x; }
                }
                if (b == nullptr) { continue; }
                GriffZiel& g = griffe[f.nummer];
                if (!g.an) {
                    // der Anfang wie in stossWegeBauen (gui/app_view3d.cpp): der Zustand der Szene zur Zeit des ersten Denkbilds
                    g.an = true;
                    // ohne die Stosswege eines frueheren Aufbaus (wie stossWegeBauen): wo die Figur ohne Griff stuende
                    const std::vector<std::shared_ptr<const LaufPlan>>* alteWege = nullptr;
                    if (hilfe.stossWege) {
                        if (const auto it = hilfe.stossWege->find(klein(b->name)); it != hilfe.stossWege->end()) { alteWege = &it->second; }
                    }
                    const Actor ohne = actorOhneStossWege(*b, alteWege);
                    g.z = laufZustandBei(ohne, zf.ms);
                    const ActorState sb = ohne.at(zf.ms);
                    for (int k = 0; k < 3; ++k) { g.z.ort[static_cast<std::size_t>(k)] = sb.pos[k]; }
                    g.vorher = g.z.ort;
                    g.zeit = zf.ms;
                    g.w.halbBreite = b->halbBreite;
                    g.w.hoeheOben = b->hoeheOben;
                    g.w.hockHoehe = b->hockHoehe;
                    g.w.stufe = b->stufe;
                    g.w.schwerkraft = sc.schwerkraft;
                    g.w.weltSchwerkraft = sc.schwerkraft;
                    g.w.fallen = true;
                }
                LaufStoss ls;
                ls.ms = zf.ms;
                for (std::size_t k = 0; k < 3; ++k) { ls.tempo[k] = f.geschw[k]; }
                ls.pmZeit = f.pmZeit;
                ls.setzen = true;
                ls.gegriffen = f.gegriffen;
                stossAnwenden(g.z, ls);
                folgeStarts(g.folge, zf.ms, f.starts);
                g.torso = f.torso;
                g.torsoBis = zf.ms + static_cast<double>(f.torsoTimer);
                g.beine = f.beine;
                g.beineBis = zf.ms + static_cast<double>(f.beineTimer);
                if (f.gierGesetzt) {
                    g.gierDa = true;
                    g.gier = f.gier;
                }
                g.schwertAus = g.schwertAus || f.schwertAus;
                if (!f.gegriffen) { g.los = true; }
            }
        }
        KampfPlan plan = lauf.plan();
        for (const KampfPlan::ZielFolge& zf : plan.zielFolgen) { proZiel[zf.folge.nummer].push_back({zf.ms, zf.folge}); }
        a.kampf = std::make_shared<const KampfPlan>(std::move(plan));
        if (a.machtQuelle) {
            a.machtQuelle = std::move(neu);
        } else {
            a.kampfQuelle = std::move(neu);
        }
    }
    // --- die Folgen an den Zielen: Widerstand, Parade (NPC_SetAnim am Ziel) und der Schock (PW_SHOCKED) ---
    for (auto& [nr, liste] : proZiel) {
        Actor* b = nullptr;
        if (nr == 0) {
            for (Actor& x : sc.actors) {
                if (x.echterSpieler) { b = &x; }
            }
        } else if (static_cast<std::size_t>(nr - 1) < sc.actors.size()) {
            b = &sc.actors[static_cast<std::size_t>(nr - 1)];
        }
        if (b == nullptr) { continue; }
        std::stable_sort(liste.begin(), liste.end(), [](const Folge& x, const Folge& y) { return x.ms < y.ms; });
        KampfPlan folge;
        folge.abMs = liste.front().ms;
        for (const Folge& f : liste) {
            if (f.f.griff) {   // KAMPF a4: der Zustand nach dem Denkbild des Werfers - der Weg dazu in stossWege
                LaufStoss ls;
                ls.ms = f.ms;
                for (std::size_t k = 0; k < 3; ++k) { ls.tempo[k] = f.f.geschw[k]; }
                ls.pmZeit = f.f.pmZeit;
                ls.setzen = true;
                ls.gegriffen = f.f.gegriffen;
                b->machtWurf.push_back(ls);
            }
            if (f.f.gegriffen) {   // KAMPF a4: EF_FORCE_GRIPPED bis zum naechsten Denkbild
                if (!b->machtGegriffen.empty() && b->machtGegriffen.back().second >= f.ms) {
                    b->machtGegriffen.back().second = std::max(b->machtGegriffen.back().second, f.ms + kKampfDenkMs);
                } else {
                    b->machtGegriffen.emplace_back(f.ms, f.ms + kKampfDenkMs);
                }
            }
            if (f.f.schwertAus && (b->machtSchwertAusMs < 0.0 || f.ms < b->machtSchwertAusMs)) { b->machtSchwertAusMs = f.ms; }
            if (f.f.geworfen) {   // KAMPF a3
                LaufStoss ls;
                ls.ms = f.ms;
                for (std::size_t k = 0; k < 3; ++k) { ls.tempo[k] = f.f.wurf[k]; }
                ls.pmZeit = f.f.wurfZeit;
                b->machtWurf.push_back(ls);
            }
            if (static_cast<double>(f.f.schliereBis) > f.ms) {   // KAMPF a3b
                const double bis = static_cast<double>(f.f.schliereBis);
                if (!b->machtSchliere.empty() && b->machtSchliere.back().second >= f.ms) {
                    b->machtSchliere.back().second = std::max(b->machtSchliere.back().second, bis);
                } else {
                    b->machtSchliere.emplace_back(f.ms, bis);
                }
            }
            if (f.f.schockBis > 0) {
                const double bis = static_cast<double>(f.f.schockBis);
                if (!b->machtSchock.empty() && b->machtSchock.back().second >= f.ms) {
                    b->machtSchock.back().second = std::max(b->machtSchock.back().second, bis);
                } else {
                    b->machtSchock.emplace_back(f.ms, bis);
                }
            }
            folgeStarts(folge, f.ms, f.f.starts);
            if (f.f.griff) {   // KAMPF a4: die Timer nach dem Denkbild (beim Loslassen gekappt bzw. frei)
                folgeTimer(folge.torso, f.f.torso, f.ms, f.f.torsoTimer);
                folgeTimer(folge.beine, f.f.beine, f.ms, f.f.beineTimer);
            }
        }
        // Der Oberkoerper gehoert der Vorschau wieder, wenn der Timer einer Folge ablaeuft (PM_TorsoAnimation) und keine
        // neue kam.
        std::vector<KampfStueck> torso;
        for (std::size_t i = 0; i < folge.torso.size(); ++i) {
            const KampfStueck& k = folge.torso[i];
            torso.push_back(k);
            const double naechste = i + 1 < folge.torso.size() ? folge.torso[i + 1].abMs : 1.0e300;
            if (k.bisMs > k.abMs && k.bisMs < naechste) {
                KampfStueck ende;
                ende.abMs = k.bisMs;
                ende.blendMs = 100.0;   // SETANIM_BLEND_DEFAULT
                torso.push_back(std::move(ende));
            }
        }
        folge.torso = std::move(torso);
        if (!folge.torso.empty() || !folge.beine.empty()) { b->machtFolge = std::make_shared<const KampfPlan>(std::move(folge)); }
    }
}

// --- KAMPF b1: die Lage der Schuesse ------------------------------------------------------------------------------------------
namespace {
// Die Figur, die ein Blickziel (SET_WATCHTARGET) nennt - nach ihrem Namen (NPC_targetname), ohne Gross/klein.
const Actor* figurNamens(const Scene& sc, const std::string& name) {
    const std::string n = klein(name);
    for (const Actor& b : sc.actors) {
        if (!b.name.empty() && klein(b.name) == n) { return &b; }
    }
    return nullptr;
}
// CalcEntitySpot( ent, SPOT_HEAD_LEAN ) einer Figur zur Zeit t (NPC_utils.cpp:96-122 OJ): der Ursprung in x/y, die Hoehe aus
// renderInfo.eyePoint (cgame, das letzte Clientbild); ohne Auge der Ursprung plus viewheight.
void kopfLean(const Actor& b, const SzenenHilfe& hilfe, double t, float aus[3]) {
    const ActorState sb = b.at(t - 0.5);
    for (int k = 0; k < 3; ++k) { aus[k] = sb.pos[k]; }
    float auge[3];
    const double tc = std::floor((t - 0.5) / kClientMs) * kClientMs;
    if (hilfe.augenPunkt && hilfe.augenPunkt(b, tc, auge)) {
        aus[2] = auge[2];
    } else {
        aus[2] += kStandAugenhoehe;
    }
}
// ANGLE2SHORT / SHORT2ANGLE (q_shared.h): die Winkel des usercmd sind 16 Bit
float kurzWinkel(float w) {
    const int s = static_cast<int>(w * 65536.0F / 360.0F) & 65535;
    return static_cast<float>(s) * (360.0F / 65536.0F);
}
float winkelDelta(float a, float b) {   // AngleDelta: AngleNormalize180( a - b )
    float d = std::fmod(a - b, 360.0F);
    if (d < 0.0F) { d += 360.0F; }
    return d > 180.0F ? d - 360.0F : d;
}
}  // namespace

void kampfSchussLage(Scene& sc, const SzenenHilfe& hilfe, const std::shared_ptr<const NavWelt>& weltHalt) {
    const NavWelt* welt = weltHalt.get();
    if (!kampfSchussAn()) { return; }
    for (Actor& a : sc.actors) {
        if (!a.schussQuelle || !a.kampf || a.kampf->abschuesse.empty()) { continue; }
        auto neu = std::make_shared<KampfQuelle>(*a.schussQuelle);
        // Der Nickwinkel (ps.viewangles[PITCH]): NPC_BSCinematic setzt mit Blickziel desiredPitch = vectoangles( Kopf des Ziels - eigener
        // Kopf )[PITCH] (NPC_behavior.cpp:256-268 OJ), NPC_UpdateAngles dreht je Denkbild hoechstens (60 + yawSpeed*3) * 50/1000 Grad
        // dorthin (NPC_utils.cpp:323-355), PM_UpdateViewAngles uebernimmt ihn als 16 Bit (ANGLE2SHORT) und begrenzt ihn fuer NPCs auf
        // -(headPitchRangeUp + torsoPitchRangeUp) .. headPitchRangeDown + torsoPitchRangeDown (bg_pangles.cpp:1402-1419, :1496-1512 OJ) -
        // mit den Vorgaben NPC_stats.cpp:2021-2026 -75 bis 95 Grad (OFFEN: die .npc-Werte headPitchRangeUp ... liest die Szene nicht).
        // Ohne Blickziel bleibt er. Gerechnet vom ersten Blickziel an, Denkbild fuer Denkbild.
        double nickAb = -1.0;
        for (const ActorStep& s : a.steps) {
            if (s.kind == ActorStep::Kind::Watch && s.value > 0.5F && (nickAb < 0.0 || s.startMs < nickAb)) { nickAb = s.startMs; }
        }
        float nick = 0.0F;
        int nickZeit = nickAb < 0.0 ? 1 << 30 : (static_cast<int>(std::floor(nickAb / kKampfDenkMs)) + 1) * kKampfDenkMs;
        float wunschNick = 0.0F;
        const auto nickBis = [&](int zeit) {
            for (; nickZeit <= zeit; nickZeit += kKampfDenkMs) {
                const double t = static_cast<double>(nickZeit);
                const ActorState st = a.at(t - 0.5);
                if (st.removed) { continue; }
                if (st.hasWatchTarget) {
                    float von[3];
                    float zu[3];
                    kopfLean(a, hilfe, t, von);
                    const Actor* ziel = nullptr;
                    for (const ActorStep& s : a.steps) {
                        if (s.kind == ActorStep::Kind::Watch && s.value > 0.5F && s.startMs < t - 0.5 && !s.text.empty()) {
                            ziel = figurNamens(sc, s.text);
                        }
                    }
                    if (ziel != nullptr && ziel != &a) {
                        kopfLean(*ziel, hilfe, t, zu);
                    } else {
                        for (int k = 0; k < 3; ++k) { zu[k] = st.watchAt[k]; }   // keine Figur: currentOrigin (SPOT_HEAD_LEAN ohne client)
                    }
                    const float dz = zu[2] - von[2];
                    const float waag = std::hypot(zu[0] - von[0], zu[1] - von[1]);
                    // vectoangles (q_math.c): pitch = atan2( z, forward ) in Grad, negativ, auf 0..360 gebracht
                    float p = (waag == 0.0F && dz == 0.0F) ? 0.0F : std::atan2(dz, waag) * 180.0F / 3.14159265358979F;
                    if (p < 0.0F) { p += 360.0F; }
                    wunschNick = -p;
                }
                const float gierTempo = (st.turnDegPerSec - 60.0F) / 3.0F;   // stats.yawSpeed (turnDegPerSec = 60 + yawSpeed * 3)
                float fehler = winkelDelta(nick, wunschNick);
                if (std::fabs(fehler) > 0.01F) {   // MIN_ANGLE_ERROR (b_local.h:50)
                    const float abbau = (60.0F + gierTempo * 3.0F) * (50.0F / 1000.0F);
                    fehler = fehler < 0.0F ? std::min(fehler + abbau, 0.0F) : std::max(fehler - abbau, 0.0F);
                }
                float n = kurzWinkel(wunschNick + fehler);
                if (n > 180.0F) { n -= 360.0F; }
                nick = std::clamp(n, -75.0F, 95.0F);
            }
        };
        for (KampfTaktEingabe& e : neu->eingaben) {
            const double t = static_cast<double>(e.zeit);
            const ActorState st = a.at(t - 0.5);
            const double tc = std::floor((t - 0.5) / kClientMs) * kClientMs;   // das letzte Clientbild vor dem Serverbild
            nickBis(e.zeit);
            e.lageDa = true;
            for (int k = 0; k < 3; ++k) {
                e.ort[k] = st.pos[k];
                e.auge[k] = st.pos[k];
            }
            e.winkel[0] = nick;
            e.winkel[1] = st.angles[1];
            e.winkel[2] = 0.0F;
            e.auge[2] += kStandAugenhoehe;
            if (hilfe.augenPunkt) { (void)hilfe.augenPunkt(a, tc, e.auge); }
            e.muendungDa = hilfe.muendung && hilfe.muendung(a, tc, e.muendung, e.muendungRichtung);
            if (welt != nullptr && welt->spur) {
                e.weltSpur = [weltHalt](const float* von, const float* lo, const float* hi, const float* bis, int maske) {
                    const NavSpur r = weltHalt->spur(NavVec{von[0], von[1], von[2]}, NavVec{lo[0], lo[1], lo[2]}, NavVec{hi[0], hi[1], hi[2]},
                                                 NavVec{bis[0], bis[1], bis[2]}, kNavKeineEntity, static_cast<std::uint32_t>(maske));
                    KampfSpur k;
                    k.fraction = r.fraction;
                    k.startsolid = r.startsolid;
                    k.allsolid = r.allsolid;
                    k.endpos[0] = r.endpos[0];
                    k.endpos[1] = r.endpos[1];
                    k.endpos[2] = r.endpos[2];
                    return k;
                };
            }
        }
        KampfLauf lauf(neu);
        while (lauf.schritt()) {}
        a.kampf = std::make_shared<const KampfPlan>(lauf.plan());
    }
}

namespace {
// Den Plan zur Zeit ms ueber den Zustand legen (der Kampfplan der Figur, KAMPF a auch die Folgen fremder Kraefte).
void planEinrechnen(const KampfPlan& p, ActorState& st, double ms) {
    if (ms < p.abMs) { return; }
    // --- der Oberkoerper ---
    if (const KampfStueck* s = kampfStueckBei(p.torso, ms)) {
        const KampfStueck* davor = s != p.torso.data() ? s - 1 : nullptr;
        const bool blende = s->blendMs > 0.0 && ms < s->abMs + s->blendMs;
        if (!s->anim.empty()) {
            if (blende) {
                if (davor != nullptr && !davor->anim.empty()) {
                    st.torsoPrevAnimation = davor->anim;
                    st.torsoPrevSinceMs = (s->abMs - davor->abMs) * static_cast<double>(davor->tempo) + davor->versatzMs;
                } else if (!st.torsoAnimation.empty()) {
                    st.torsoPrevAnimation = st.torsoAnimation;
                    st.torsoPrevSinceMs = (s->abMs - st.torsoStartMs) * static_cast<double>(st.torsoTempo);
                } else {
                    st.torsoPrevAnimation = st.animation;
                    st.torsoPrevSinceMs = (s->abMs - st.animStartMs) * static_cast<double>(st.animSpeed);
                }
                st.torsoBlendStartMs = s->abMs;
                st.torsoBlendMs = s->blendMs;
            } else {
                st.torsoPrevAnimation.clear();
                st.torsoBlendMs = 0.0;
            }
            st.torsoAnimation = s->anim;
            st.torsoTempo = s->tempo > 0.0F ? s->tempo : 1.0F;
            st.torsoStartMs = s->abMs - s->versatzMs / static_cast<double>(st.torsoTempo);
            st.torsoHold = !s->schleife;   // KAMPF a: die Haltung des Blitzes laeuft im Kreis (loopFrames), ein Zug haelt
            // KAMPF a: eine Animation der Kraefte ist kein Zug des Schwerts (der Kasten der Klingen, app_saber.cpp, bleibt wie bisher)
            if (s->zug != "Macht") { st.kampfZug = s->zug; }
        } else if (blende && davor != nullptr && !davor->anim.empty()) {
            // Der Zug ist vorbei: zurueck in den Oberkoerper der Vorschau, vom letzten Bild des Zugs.
            if (st.torsoAnimation.empty()) {
                st.torsoAnimation = st.animation;
                st.torsoStartMs = st.animStartMs;
                st.torsoHold = st.holdAnim;
                st.torsoTempo = st.animSpeed;
            }
            st.torsoPrevAnimation = davor->anim;
            st.torsoPrevSinceMs = (s->abMs - davor->abMs) * static_cast<double>(davor->tempo) + davor->versatzMs;
            st.torsoBlendStartMs = s->abMs;
            st.torsoBlendMs = s->blendMs;
        }
    }
    // --- die Beine: ein Zug im Stand haelt sie (SETANIM_BOTH), danach setzt PM_Footsteps sie wieder (Blende 100 ms) ---
    if (const KampfStueck* s = kampfStueckBei(p.beine, ms)) {
        constexpr double kFussBlendMs = 100.0;   // SETANIM_BLEND_DEFAULT (bg_public.h:339 MD)
        if (ms < s->bisMs) {
            const KampfStueck* davor = s != p.beine.data() ? s - 1 : nullptr;
            if (s->blendMs > 0.0 && ms < s->abMs + s->blendMs) {
                if (davor != nullptr && davor->bisMs >= s->abMs) {
                    st.prevAnimation = davor->anim;
                    st.prevAnimSinceMs = (s->abMs - davor->abMs) * static_cast<double>(davor->tempo) + davor->versatzMs;
                } else {
                    st.prevAnimation = st.animation;
                    st.prevAnimSinceMs = (s->abMs - st.animStartMs) * static_cast<double>(st.animSpeed);
                }
                st.prevHoldAnim = false;
                st.blendStartMs = s->abMs;
                st.blendMs = s->blendMs;
            } else {
                st.prevAnimation.clear();
                st.blendMs = 0.0;
            }
            if (st.torsoAnimation.empty()) {
                // der Oberkoerper folgte den Beinen: er behaelt, was er hatte
                st.torsoAnimation = st.animation;
                st.torsoStartMs = st.animStartMs;
                st.torsoHold = st.holdAnim;
                st.torsoTempo = st.animSpeed;
            }
            st.animation = s->anim;
            st.animSpeed = s->tempo > 0.0F ? s->tempo : 1.0F;
            st.animStartMs = s->abMs - s->versatzMs / static_cast<double>(st.animSpeed);
            st.holdAnim = !s->schleife;
        } else if (ms < s->bisMs + kFussBlendMs) {
            st.prevAnimation = s->anim;
            st.prevAnimSinceMs = (s->bisMs - s->abMs) * static_cast<double>(s->tempo) + s->versatzMs;
            st.prevHoldAnim = false;
            st.blendStartMs = s->bisMs;
            st.blendMs = kFussBlendMs;
        }
    }
}
}  // namespace

void kampfEinrechnen(const Actor& a, ActorState& st, double ms) {
    // KAMPF c2: ab dem Tod gilt die Todesanimation (player_die: SETANIM_BOTH mit OVERRIDE | HOLD, PM_DEAD) - nicht mehr der Plan
    const bool tot = kampfC2An() && a.getoetetMs >= 0.0 && ms >= a.getoetetMs;
    if (a.kampf && !tot) {
        st.kampfFeuert = a.kampf->abMs <= ms && kampfFeuertBei(*a.kampf, ms);
        planEinrechnen(*a.kampf, st, ms);
    }
    // KAMPF a: was die Kraefte einer anderen Figur an dieser taten (Widerstand, Parade ...)
    if (a.machtFolge) { planEinrechnen(*a.machtFolge, st, ms); }
}

}  // namespace bhed
