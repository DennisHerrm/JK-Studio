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
#include <cctype>
#include <cmath>
#include <cstddef>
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

void kampfPlaeneRechnen(Scene& sc, const SzenenHilfe* hilfe) {
    sc.kampfSaat = hilfe != nullptr ? hilfe->kampfSaat : 0;
    sc.kampfFiguren = 0;
    for (Actor& a : sc.actors) {
        a.kampf.reset();
        a.kampfQuelle.reset();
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
        if (ersteAn < 0.0) { continue; }
        // PM_SaberDroidWeapon (bg_pmove.cpp:26486 MD, :11256 OJ): Saber-Droiden waehlen ihre Zuege anders - kein Plan.
        const std::string klasse = gross(a.klasse);
        if (klasse == "CLASS_SABER_DROID" || klasse == "CLASS_SBD") { continue; }
        const double feuerEnde = (an || letzteAus < ersteAn) ? szenenEnde : letzteAus;
        // Das Skript laeuft am Ende von NPC_Think: das Flag gilt ab dem naechsten Denkbild.
        const int abZeit = (static_cast<int>(std::floor(ersteAn / kKampfDenkMs)) + 1) * kKampfDenkMs;
        int t0 = -1;
        for (int t = abZeit; static_cast<double>(t) <= feuerEnde + kKampfDenkMs; t += kKampfDenkMs) {
            if (kaempft(a, a.at(static_cast<double>(t) - 0.5))) {
                t0 = t;
                break;
            }
        }
        if (t0 < 0) { continue; }
        const std::vector<AnimEntry>* satz = hilfe->animSatz(a.name);
        if (satz == nullptr || satz->empty()) { continue; }
        std::shared_ptr<const AnimTafel>& tafel = tafeln[satz];
        if (!tafel) { tafel = animTafelAus(*satz); }
        const ActorState anfang = a.at(static_cast<double>(t0) - 0.5);
        KampfFigurWerte w;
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
            }
        }
        w.animStil = gross(a.animStil);
        w.animStilAn = animStilAktiv();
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
        const auto eingabe = [&](int zeit, KampfTaktEingabe& e) {
            const double t = static_cast<double>(zeit);
            if (t > feuerEnde + kKampfDenkMs) { return false; }
            const ActorState st = a.at(t - 0.5);
            if (st.removed) { return false; }
            e = KampfTaktEingabe{};
            e.zeit = zeit;
            e.feuer = kaempft(a, st);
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
                if (seit > t - kKampfDenkMs - 0.5) {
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
        quelle->abZeit = t0;
        for (int zeit = t0;; zeit += kKampfDenkMs) {
            KampfTaktEingabe e;
            if (!eingabe(zeit, e)) { break; }
            quelle->eingaben.push_back(std::move(e));
        }
        KampfLauf lauf(quelle);
        while (lauf.schritt()) {}
        KampfPlan plan = lauf.plan();
        if (plan.torso.empty() && plan.beine.empty() && plan.klaenge.empty()) { continue; }
        if (plan.wuerfe > 0) { ++sc.kampfFiguren; }
        a.kampf = std::make_shared<const KampfPlan>(std::move(plan));
        a.kampfQuelle = std::move(quelle);
    }
}

void kampfEinrechnen(const Actor& a, ActorState& st, double ms) {
    if (!a.kampf) { return; }
    const KampfPlan& p = *a.kampf;
    if (ms < p.abMs) { return; }
    st.kampfFeuert = kampfFeuertBei(p, ms);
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
            st.torsoHold = true;
            st.kampfZug = s->zug;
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
            st.holdAnim = true;
        } else if (ms < s->bisMs + kFussBlendMs) {
            st.prevAnimation = s->anim;
            st.prevAnimSinceMs = (s->bisMs - s->abMs) * static_cast<double>(s->tempo) + s->versatzMs;
            st.prevHoldAnim = false;
            st.blendStartMs = s->bisMs;
            st.blendMs = kFussBlendMs;
        }
    }
}

}  // namespace bhed
