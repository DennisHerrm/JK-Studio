// app_macht.cpp - KAMPF a (21.11.2026): Machtkraefte aus dem Skript in der Mission-Vorschau.
//
// Den Ablauf der Kraefte rechnet der Kern (bhed/kampf.h, aus der Spielquelle geschnitten): wann der Blitz einer Figur
// laeuft (KampfPlan::blitz je Denkbild), welche Klaenge und Effekte der Server ausloest, was er an den Zielen tut
// (Actor::machtFolge, machtSchock). Hier zeichnet und spielt die Vorschau es so, wie cgame es tut:
//   * der Blitz je Clientbild an den Haenden (cg_players.cpp:7826-7848 OpenJK; :18329-18386 Movie Duels, dort nur alle
//     cg_lightningFxInterval = 50 ms je Figur, CG_ContinuousFxReady :5279, cg_main.cpp:703),
//   * die Klaenge der Kraefte (G_SoundOnEnt auf ihrem Kanal, G_Sound als Ereignis am Ort) und s.loopSound,
//   * die Huelle des Schocks am Ziel (PW_SHOCKED: CG_AddRefEntityWithPowerups, cg_players.cpp:4756-4790 OpenJK).
// Die Clientbilder liegen wie beim Lichtschwert im Raster von com_maxfps 125 (8 ms, bhed/saberkontakt.h).
//
//   Copyright (C) 2026 BehavEd-Remake contributors. GPL v2 (LICENSE).
#include "app_internal.h"

#include "bhed/kampf.h"
#include "bhed/md3.h"
#include "bhed/wave.h"
#include "gpumap.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <tuple>
#include <string>
#include <vector>

namespace bhed::gui {

namespace {

constexpr double kClientMs = 8.0;      // com_maxfps 125
constexpr double kFensterMs = 600.0;   // so lange zeigt ein Blitz samt Einschlag (lightning_impact) noch etwas
constexpr double kMdBlitzTakt = 50.0;  // cg_lightningFxInterval "50" (cg_main.cpp:703 MD)

// Die Figur zu s.number (0: der Spieler, sonst Index + 1, kampfszene.cpp).
const Actor* figurZuNummer(int nummer) {
    if (nummer == 0) {
        for (const Actor& a : g_app->scene.actors) {
            if (a.echterSpieler) { return &a; }
        }
        return nullptr;
    }
    const auto i = static_cast<std::size_t>(nummer - 1);
    return (nummer > 0 && i < g_app->scene.actors.size()) ? &g_app->scene.actors[i] : nullptr;
}

int blitzBei(const KampfPlan& p, double ms) {
    if (ms < p.abMs || p.blitz.empty()) { return 0; }
    const auto i = static_cast<std::size_t>((ms - p.abMs) / static_cast<double>(kKampfDenkMs));
    return i < p.blitz.size() ? p.blitz[i] : 0;
}
// KAMPF a4: KampfTaktAusgabe::griff des Serverbilds, das zur Zeit ms gilt (2: FP_GRIP aktiv)
int griffBei(const KampfPlan& p, double ms) {
    if (ms < p.abMs || p.griff.empty()) { return 0; }
    const auto i = static_cast<std::size_t>((ms - p.abMs) / static_cast<double>(kKampfDenkMs));
    return i < p.griff.size() ? p.griff[i] : 0;
}

// Die Haende je Figur und Clientbild (das Skelett ist teuer; ein Bild fragt dieselben Zeiten oft).
struct Haende {
    bool ok = false;
    float l[3]{};
    float r[3]{};
};
std::map<std::size_t, std::map<long long, Haende>>& haendeSpeicher() {
    static auto* m = new std::map<std::size_t, std::map<long long, Haende>>;
    return *m;
}
// Der Stand der Szene: ein neuer Aufbau (oder ein neuer Plan nach einem Klingenkontakt) legt neue Plaene an.
// KAMPF a5 (B27, PRUEF7): der Merker haelt die Plaene je Figur als weak_ptr. Vorher stand hier ein Hash der rohen Zeiger
// a.kampf / a.machtFolge - ein neuer Plan an der Adresse eines freigegebenen (make_shared nimmt oft denselben Speicher) traf die
// alten Eintraege der Haende, Koepfe und Schlieren. Solange der Merker einen weak_ptr haelt, kann kein neuer Plan im Speicher des
// alten liegen (make_shared: der Block lebt bis zum letzten weak_ptr), und ein abgelaufener zaehlt immer als neu.
// Rot: BHED_KAMPF_B27_VORHER=1 vergleicht wieder die rohen Zeiger (der Stand vor der Behebung).
bool b27Vorher() {
    static const bool v = [] {
        const char* e = std::getenv("BHED_KAMPF_B27_VORHER");
        return e != nullptr && e[0] == '1';
    }();
    return v;
}
struct SzenenMerker {
    bool gesetzt = false;
    std::vector<std::weak_ptr<const KampfPlan>> plaene;   // je Figur kampf, machtFolge
    std::vector<const KampfPlan*> roh;                     // nur fuer den Rot-Lauf
};
// true: seit dem letzten Aufruf mit diesem Merker gibt es neue Plaene (oder andere Figuren) - die Speicher sind veraltet.
bool szeneNeu(SzenenMerker& m) {
    const std::vector<Actor>& as = g_app->scene.actors;
    bool neu = !m.gesetzt || m.plaene.size() != as.size() * 2;
    for (std::size_t i = 0; i < as.size() && !neu; ++i) {
        const std::shared_ptr<const KampfPlan>* jetzt[2] = {&as[i].kampf, &as[i].machtFolge};
        for (std::size_t k = 0; k < 2 && !neu; ++k) {
            neu = b27Vorher() ? m.roh[i * 2 + k] != jetzt[k]->get() : m.plaene[i * 2 + k].lock() != *jetzt[k];
        }
    }
    if (!neu) { return false; }
    m.gesetzt = true;
    m.plaene.clear();
    m.roh.clear();
    for (const Actor& a : as) {
        m.plaene.emplace_back(a.kampf);
        m.plaene.emplace_back(a.machtFolge);
        m.roh.push_back(a.kampf.get());
        m.roh.push_back(a.machtFolge.get());
    }
    return true;
}
SzenenMerker g_haendeMerker;

Haende haendeBei(std::size_t ai, double ms) {
    auto& alle = haendeSpeicher();
    auto& je = alle[ai];
    const auto k = static_cast<long long>(std::llround(ms / kClientMs));
    if (const auto it = je.find(k); it != je.end()) { return it->second; }
    Haende h;
    const Actor& a = g_app->scene.actors[ai];
    if (ai < g_app->actorAssets.size() && g_app->actorAssets[ai]) {
        h.ok = figurHaende(a, *g_app->actorAssets[ai], ms, h.l, h.r);
    }
    if (!h.ok) {
        const ActorState st = a.at(ms);
        for (int i = 0; i < 3; ++i) { h.l[i] = h.r[i] = st.pos[i]; }
    }
    if (je.size() > 4096) { je.erase(je.begin(), std::next(je.begin(), 2048)); }
    je.emplace(k, h);
    return h;
}

// AnglesToAxis (q_math.c): axis[0] vorn, axis[1] links, axis[2] oben.
// KAMPF a4: der Knochen "cervical" (force/grip_neck) und renderInfo.headPoint (die roten Schlieren) je Figur und Clientbild
struct KopfOrte {
    bool halsDa = false;
    float hals[3]{};
    bool kopfDa = false;
    float kopf[3]{};
};
std::map<std::size_t, std::map<long long, KopfOrte>>& kopfSpeicher() {
    static auto* m = new std::map<std::size_t, std::map<long long, KopfOrte>>;
    return *m;
}
const KopfOrte& kopfOrteBei(std::size_t ai, double ms) {
    auto& je = kopfSpeicher()[ai];
    const auto k = static_cast<long long>(std::llround(ms / kClientMs));
    if (const auto it = je.find(k); it != je.end()) { return it->second; }
    KopfOrte o;
    if (ai < g_app->scene.actors.size() && ai < g_app->actorAssets.size() && g_app->actorAssets[ai]) {
        const Actor& a = g_app->scene.actors[ai];
        o.halsDa = figurKnochenPunkt(a, *g_app->actorAssets[ai], ms, "cervical", o.hals);
        o.kopfDa = figurKopfPunkt(a, *g_app->actorAssets[ai], ms, o.kopf);
    }
    if (je.size() > 4096) { je.erase(je.begin(), std::next(je.begin(), 2048)); }
    return je.emplace(k, o).first->second;
}
// KAMPF a5: ein Bolzen bzw. Knochen beim Namen (force/rage2 und force/heal2 an "thoracic", misc/breath an "*head_eyes")
struct BolzenOrt {
    bool da = false;
    float p[3]{};
};
std::map<std::size_t, std::map<std::pair<std::string, long long>, BolzenOrt>>& bolzenSpeicher() {
    static auto* m = new std::map<std::size_t, std::map<std::pair<std::string, long long>, BolzenOrt>>;
    return *m;
}
bool bolzenBei(std::size_t ai, double ms, const std::string& name, float org[3]) {
    auto& je = bolzenSpeicher()[ai];
    const auto k = std::make_pair(name, static_cast<long long>(std::llround(ms / kClientMs)));
    auto it = je.find(k);
    if (it == je.end()) {
        BolzenOrt o;
        if (ai < g_app->scene.actors.size() && ai < g_app->actorAssets.size() && g_app->actorAssets[ai]) {
            o.da = figurKnochenPunkt(g_app->scene.actors[ai], *g_app->actorAssets[ai], ms, name, o.p);
        }
        if (je.size() > 4096) { je.erase(je.begin(), std::next(je.begin(), 2048)); }
        it = je.emplace(k, o).first;
    }
    for (int i = 0; i < 3; ++i) { org[i] = it->second.p[i]; }
    return it->second.da;
}
bool halsBei(std::size_t ai, double ms, float org[3]) {
    const KopfOrte& o = kopfOrteBei(ai, ms);
    for (int k = 0; k < 3; ++k) { org[k] = o.hals[k]; }
    return o.halsDa;
}

void winkelAchsen(const float w[3], float vorn[3], float links[3], float oben[3]) {
    constexpr float kGrad = 3.14159265358979323846F / 180.0F;
    const float sy = std::sin(w[1] * kGrad);
    const float cy = std::cos(w[1] * kGrad);
    const float sp = std::sin(w[0] * kGrad);
    const float cp = std::cos(w[0] * kGrad);
    const float sr = std::sin(w[2] * kGrad);
    const float cr = std::cos(w[2] * kGrad);
    vorn[0] = cp * cy;
    vorn[1] = cp * sy;
    vorn[2] = -sp;
    const float rechts[3] = {-1 * sr * sp * cy + -1 * cr * -sy, -1 * sr * sp * sy + -1 * cr * cy, -1 * sr * cp};
    for (int i = 0; i < 3; ++i) { links[i] = -rechts[i]; }
    oben[0] = cr * sp * cy + -sr * -sy;
    oben[1] = cr * sp * sy + -sr * cy;
    oben[2] = cr * cp;
}

unsigned saatVon(std::size_t ai, long long bild, int hand) {
    std::uint64_t h = 0x9E3779B97F4A7C15ULL ^ (static_cast<std::uint64_t>(ai) * 0xBF58476D1CE4E5B9ULL);
    h ^= static_cast<std::uint64_t>(bild) * 0x94D049BB133111EBULL + static_cast<std::uint64_t>(hand);
    h ^= h >> 31;
    return static_cast<unsigned>(h) | 1U;
}

}  // namespace

// Die Effekte des Servers (G_PlayEffect: EV_PLAY_EFFECT_ID) - Movie Duels beim Abwehren des Blitzes, am Hals des Gegriffenen
// (force/grip_neck bei cg_outcastpusheffect "1", wp_saber.cpp:47577 MD). An einem Bolzen mit iLoopTime haelt cgame eine
// Schleife (CFxScheduler::PlayEffect -> ScheduleLoopedEffect, FxScheduler.cpp:1159-1163 und :225-272 MD): jeder Aufruf spielt den
// Effekt und setzt die Schleife auf "naechstes Mal in repeatDelay, Schluss in iLoopTime"; AddLoopedEffects (:313-338) spielt ihn
// dann alle repeatDelay ms, bis die Zeit um ist - nach dem letzten Aufruf also noch iLoopTime lang.
static void machtServerEffekte(std::size_t ai, const KampfPlan& p, double nowMs, std::vector<EffectInstance>& out) {
    constexpr double kAlterMs = kFensterMs * 4.0;   // so lange zeigt ein Effekt des Servers noch etwas
    // je Effekt, Figur und Bolzen die Zeiten der Aufrufe (fuer die Schleife)
    std::map<std::tuple<std::string, int, std::string>, std::vector<double>> aufrufe;
    // KAMPF a5: G_StopEffect (EV_STOP_EFFECT -> CFxScheduler::StopEffect, FxScheduler.cpp): die Schleife dieses Effekts an diesem
    // Bolzen endet; was schon gespielt ist, laeuft aus.
    std::map<std::tuple<std::string, int, std::string>, std::vector<double>> stopps;
    for (const KampfPlan::MachtEffekt& m : p.machtEffekte) {
        if (m.effekt.stopp) {
            stopps[{m.effekt.datei, m.effekt.figur, m.effekt.bolzen}].push_back(m.ms);
            continue;
        }
        if (m.effekt.dauer > 0 && !m.effekt.bolzen.empty()) { aufrufe[{m.effekt.datei, m.effekt.figur, m.effekt.bolzen}].push_back(m.ms); }
    }
    for (const KampfPlan::MachtEffekt& m : p.machtEffekte) {
        if (m.ms > nowMs || m.effekt.stopp) { continue; }
        const double schleifeMs = (m.effekt.dauer > 1 && !m.effekt.bolzen.empty()) ? static_cast<double>(m.effekt.dauer) : 0.0;
        if (m.ms < nowMs - kAlterMs - schleifeMs) { continue; }
        std::string pfad = m.effekt.datei;
        if (pfad.size() > 4 && pfad.compare(pfad.size() - 4, 4, ".efx") == 0) { pfad.resize(pfad.size() - 4); }
        const efx::Effect* fx = effectByName(pfad);
        if (fx == nullptr) { continue; }
        // die Zeiten, zu denen cgame ihn spielt: der Aufruf selbst und die Schleife bis zum naechsten Aufruf bzw. ihrem Ende
        std::vector<double> zeiten{m.ms};
        if (schleifeMs > 0.0 && fx->repeatDelay > 0) {
            const std::vector<double>& alle = aufrufe[{m.effekt.datei, m.effekt.figur, m.effekt.bolzen}];
            const auto it = std::upper_bound(alle.begin(), alle.end(), m.ms);
            double naechster = it == alle.end() ? 1.0e300 : *it;
            if (const auto st = stopps.find({m.effekt.datei, m.effekt.figur, m.effekt.bolzen}); st != stopps.end()) {
                const auto si = std::lower_bound(st->second.begin(), st->second.end(), m.ms);
                if (si != st->second.end()) { naechster = std::min(naechster, *si); }
            }
            const auto takt = static_cast<double>(fx->repeatDelay);
            // "mNextTime < theFxHelper.mTime" im ersten Clientbild danach; Schluss, wenn mLoopStopTime < mTime nach dem Spielen
            for (double t = m.ms + takt; t < naechster && t <= nowMs; t += takt) {
                const double bild = std::floor(t / kClientMs) * kClientMs + kClientMs;
                if (bild >= naechster) { break; }
                zeiten.push_back(bild);
                if (m.ms + schleifeMs < bild) { break; }
            }
        }
        for (const double t0 : zeiten) {
            if (t0 > nowMs || t0 < nowMs - kAlterMs) { continue; }
            EffectInstance e;
            e.effect = fx;
            for (int k = 0; k < 3; ++k) {
                e.origin[k] = m.effekt.ort[k];
                e.normal[k] = m.effekt.richtung[k];
            }
            if (!m.effekt.bolzen.empty()) {
                // an einem Bolzen: dort, wo er an der Figur im Bild steht (EV_PLAY_EFFECT_ID mit boltIndex)
                if (const Actor* f = figurZuNummer(m.effekt.figur)) {
                    const auto fi = static_cast<std::size_t>(f - g_app->scene.actors.data());
                    const std::string bolzen = m.effekt.bolzen;
                    e.anker = [fi, bolzen](double ms, float org[3], float fwd[3]) {
                        fwd[0] = 0.0F;
                        fwd[1] = 0.0F;
                        fwd[2] = 1.0F;
                        const double tc = std::floor(ms / kClientMs) * kClientMs;
                        if (bolzen == "cervical") { return halsBei(fi, tc, org); }
                        if (bolzen != "*l_hand" && bolzen != "*r_hand") { return bolzenBei(fi, tc, bolzen, org); }   // KAMPF a5
                        const Haende h = haendeBei(fi, tc);
                        for (int k = 0; k < 3; ++k) { org[k] = bolzen == "*r_hand" ? h.r[k] : h.l[k]; }
                        return true;
                    };
                }
            }
            e.startMs = t0;
            e.seed = saatVon(ai, static_cast<long long>(t0), 7);
            out.push_back(std::move(e));
        }
    }
}

std::vector<EffectInstance> machtEffekteBei(double nowMs) {
    std::vector<EffectInstance> out;
    if (!g_app->showEffects) { return out; }
    if (szeneNeu(g_haendeMerker)) {
        haendeSpeicher().clear();
        kopfSpeicher().clear();
        bolzenSpeicher().clear();
    }
    // cg_SerenityJediEngineMode "0" (cg_main.cpp:753 MD): Movie Duels spielt dieselben Dateien wie OpenJK
    // (cgs.effects.forceLightning / forceLightningWide, nicht die _md-Fassungen).
    const efx::Effect* linie = nullptr;
    const efx::Effect* breit = nullptr;
    const bool md = regelwerkMovieDuels();
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const Actor& a = g_app->scene.actors[ai];
        if (!a.kampf) { continue; }
        const KampfPlan& p = *a.kampf;
        machtServerEffekte(ai, p, nowMs, out);   // KAMPF a4: auch ohne Blitz (der Griff: force/grip_neck)
        if (p.blitz.empty()) { continue; }
        if (std::find_if(p.blitz.begin(), p.blitz.end(), [](std::uint8_t b) { return b != 0; }) == p.blitz.end()) { continue; }
        if (linie == nullptr) {
            linie = effectByName("force/lightning");
            breit = effectByName("force/lightningwide");
        }
        // Die Clientbilder, in denen cgame den Blitz neu spielt.
        std::vector<double> bilder;
        const double von = std::max(p.abMs, nowMs - kFensterMs);
        if (!md) {
            // OpenJK: in jedem Bild, solange FP_LIGHTNING aktiv ist (cg_players.cpp:7826)
            for (double t = std::ceil(von / kClientMs) * kClientMs; t <= nowMs; t += kClientMs) {
                if (blitzBei(p, t) != 0) { bilder.push_back(t); }
            }
        } else {
            // Movie Duels: CG_ContinuousFxReady(..., CFX_LIGHTNING) - hoechstens alle 50 ms je Figur; der Takt laeuft vom
            // ersten Bild des Blitzes an (next_time bleibt ueber Pausen stehen).
            double naechste = -1.0e300;
            for (double t = std::ceil(p.abMs / kClientMs) * kClientMs; t <= nowMs; t += kClientMs) {
                if (blitzBei(p, t) == 0) { continue; }
                if (t >= naechste || naechste - t > kMdBlitzTakt) {
                    naechste = t + kMdBlitzTakt;
                    if (t >= von) { bilder.push_back(t); }
                }
            }
        }
        for (const double t : bilder) {
            const int art = blitzBei(p, t);
            const efx::Effect* fx = art == 1 ? linie : breit;
            if (fx == nullptr) { continue; }
            const ActorState st = a.at(t);
            if (!st.visible || st.removed) { continue; }
            const Haende h = haendeBei(ai, t);
            float vorn[3];
            float links[3];
            float oben[3];
            winkelAchsen(st.angles, vorn, links, oben);
            const auto bild = static_cast<long long>(std::llround(t / kClientMs));
            for (int hand = 0; hand < (art == 3 ? 2 : 1); ++hand) {
                EffectInstance e;
                e.effect = fx;
                for (int k = 0; k < 3; ++k) {
                    e.origin[k] = hand == 0 ? h.l[k] : h.r[k];
                    e.normal[k] = vorn[k];
                }
                if (art >= 2) {
                    e.achseGesetzt = true;
                    for (int k = 0; k < 3; ++k) {
                        e.achse1[k] = links[k];
                        e.achse2[k] = oben[k];
                    }
                }
                e.startMs = t;
                e.loops = false;
                e.seed = saatVon(ai, bild, hand);
                out.push_back(e);
            }
        }
    }
    return out;
}

void machtKnisternStarten(double vonMs, double bisMs);
void machtKlaengeStarten(double vonMs, double bisMs) {
    for (const Actor& a : g_app->scene.actors) {
        if (!a.kampf) { continue; }
        for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) {
            if (k.ms <= vonMs || k.ms > bisMs) { continue; }
            if (k.klang.kanal < 0 || k.klang.datei.empty()) { continue; }   // Stimmen (G_AddVoiceEvent): offen
            const Actor* f = figurZuNummer(k.klang.figur);
            if (f == nullptr) { continue; }
            std::string datei = k.klang.datei;
            if (!datei.empty() && datei[0] == '*') {   // KAMPF a4: CG_CustomSound (EV_WATER_CLEAR: "*gasp.wav")
                datei = eigenerKlangDatei(f->name, datei);
                if (datei.empty()) { continue; }
            }
            const ActorState st = f->at(k.ms);
            const auto kanal = static_cast<sound::Kanal>(std::clamp(k.klang.kanal, 0, static_cast<int>(sound::Kanal::Music)));
            if (kanal == sound::Kanal::Auto) {
                // G_Sound: EV_GENERAL_SOUND am Ort der Entity - nur im Snapshot (wp_saber.cpp:11126 OJ)
                (void)spieleRaumKlang(datei, st.pos, sound::Kanal::Auto, k.ms, true);
                continue;
            }
            // G_SoundOnEnt( ent, kanal, ... ): auf der Figur, ein neuer Klang schneidet den vorigen ihres Kanals ab
            KlangWunsch w;
            w.datei = datei;
            w.quelle = "macht";
            w.figur = f->name;
            w.kanal = kanal;
            for (int i = 0; i < 3; ++i) { w.ort[i] = st.pos[i]; }
            w.schluessel = tonKanalSchluessel(f->name, kanal);
            w.abMs = (k.ms < g_app->audioUpTo) ? std::max(0.0, g_app->playMs - k.ms) : 0.0;
            (void)tonStarte(w);
        }
    }
    machtKnisternStarten(vonMs, bisMs);
}

void machtKnisternStarten(double vonMs, double bisMs) {
    // CG_AddRefEntityWithPowerups (cg_players.cpp:4786-4787 OJ, :6646-6648 MD): zeigt das Bild die Huelle, knistert es mit
    // Q_flrand(0, 1) > 0.9 - cgi_S_StartSound am Ort der Figur auf CHAN_AUTO.
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const Actor& a = g_app->scene.actors[ai];
        if (a.machtSchock.empty()) { continue; }
        for (double t = std::floor(vonMs / kClientMs) * kClientMs + kClientMs; t <= bisMs; t += kClientMs) {
            std::string shader;
            float hell = 0.0F;
            if (!machtSchockHuelle(a, ai, t, shader, hell)) { continue; }
            const unsigned z = saatVon(ai, static_cast<long long>(t / kClientMs), 13);
            if (static_cast<float>((z >> 8) & 0x7FFFU) / 32768.0F <= 0.9F) { continue; }
            const ActorState st = a.at(t);
            (void)spieleRaumKlang("sound/effects/energy_crackle.wav", st.pos, sound::Kanal::Auto, t, false);
        }
    }
}

std::string machtSchleifeBei(const Actor& a, double ms) {
    if (!a.kampf || a.kampf->schleife.empty()) { return std::string(); }
    std::string s;
    for (const auto& [ab, name] : a.kampf->schleife) {
        if (ab > ms) { break; }
        s = name;
    }
    return s;
}

// KAMPF a5 (B27, PRUEF7): der Eintrag gilt nur, solange sein Besitzer (die ActorAssets mit dem Modell) lebt - ein neues Modell an
// derselben Adresse (modelCache gibt ein Modell frei, ein anderes entsteht dort) traf vorher die Bilder des alten. Rot:
// BHED_KAMPF_B27_VORHER=1 (nur der rohe Zeiger zaehlt).
const ModelTextures* machtHuellenTexturen(const std::shared_ptr<const App::ActorAssets>& besitzer, const GlmModel& model,
                                          const std::string& shader) {
    struct Eintrag {
        std::weak_ptr<const App::ActorAssets> besitzer;
        ModelTextures bilder;
    };
    static auto* speicher = new std::map<std::pair<const GlmModel*, std::string>, Eintrag>;
    auto it = speicher->find({&model, shader});
    if (it != speicher->end() && !b27Vorher() && it->second.besitzer.lock() != besitzer) {
        speicher->erase(it);
        it = speicher->end();
    }
    if (it == speicher->end()) {
        // abgelaufene Besitzer zuerst aufraeumen (ihre Bilder braucht niemand mehr)
        for (auto a = speicher->begin(); a != speicher->end();) { a = a->second.besitzer.expired() ? speicher->erase(a) : std::next(a); }
        it = speicher->emplace(std::make_pair(&model, shader), Eintrag{besitzer, texturenMitShader(model, shader, FigurFarbe::Entity)}).first;
        if (it->second.bilder.stufen.empty()) { diag::info("Machtkraefte: Huelle " + shader + " nicht zeichenbar"); }
    }
    return it->second.bilder.stufen.empty() ? nullptr : &it->second.bilder;
}

namespace {
int g_huellenGezeichnet = 0;
}  // namespace
void machtHuelleGezeichnet() { ++g_huellenGezeichnet; }
int machtHuellenGezeichnet() { return g_huellenGezeichnet; }
// KAMPF a5: die rote Huelle der Rage (fuer den Selbsttest)
namespace {
int g_wutGezeichnet = 0;
}  // namespace
void machtWutGezeichnet() { ++g_wutGezeichnet; }
int machtWutHuellenGezeichnet() { return g_wutGezeichnet; }
// KAMPF a5 (B27), fuer den Selbsttest: der Speicher der Orte an Bolzen (force/rage2, force/heal2, misc/breath)
bool machtOrtFuerTest(std::size_t ai, double ms, const std::string& name, float org[3]) { return bolzenBei(ai, ms, name, org); }
bool machtOrtGemerkt(std::size_t ai, double ms, const std::string& name) {
    const auto& alle = bolzenSpeicher();
    const auto it = alle.find(ai);
    return it != alle.end() && it->second.count(std::make_pair(name, static_cast<long long>(std::llround(ms / kClientMs)))) != 0;
}

bool machtSchockHuelle(const Actor& a, std::size_t ai, double ms, std::string& shader, float& hell) {
    if (a.machtSchock.empty()) { return false; }
    // cg.time: das Clientbild
    const double cgZeit = std::floor(ms / kClientMs) * kClientMs;
    double bis = -1.0;
    for (const auto& [ab, ende] : a.machtSchock) {
        if (ab <= cgZeit && ende > cgZeit) { bis = std::max(bis, ende); }
    }
    if (bis < 0.0) { return false; }
    const int dif = static_cast<int>(bis - cgZeit);
    // Q_flrand(0, 1) > 0.4 je Bild und rand() & 1 fuer den Shader (cg_players.cpp:4760, :4776 OJ) - hier aus dem Bild und der
    // Figur gezogen, damit dasselbe Bild nach einem Sprung dasselbe zeigt.
    const unsigned z = saatVon(ai, static_cast<long long>(cgZeit / kClientMs), 11);
    const float wurf = static_cast<float>((z >> 8) & 0x7FFFU) / 32768.0F;
    if (dif <= 0 || wurf <= 0.4F) { return false; }
    // "fade out over the last 500 ms": brightness = floor( (dif - 500) / 500 * 255 ) - woertlich, auch das Vorzeichen;
    // shaderRGBA ist ein byte (cg_players.cpp:4764-4771 OJ).
    int helligkeit = 255;
    if (dif < 500) { helligkeit = static_cast<int>(std::floor((static_cast<float>(dif) - 500.0F) / 500.0F * 255.0F)); }
    hell = static_cast<float>(static_cast<unsigned char>(helligkeit)) / 255.0F;
    shader = ((z >> 3) & 1U) != 0U ? "gfx/misc/electric" : "gfx/misc/fullbodyelectric2";
    return true;
}

// KAMPF a5: die Rage (cg_players.cpp:4916-4936 OJ, :6941-6958 MD): solange FP_RAGE aktiv ist, zeichnet cgame die Figur in jedem Bild
// noch einmal mit RF_RGB_TINT (255, 0, 0, 255) und gfx/misc/electric bzw. fullbodyelectric2 (rand() & 1). cgame liest dabei
// cent->gent->client->ps.forcePowersActive - den Stand des Servers, also des letzten Denkbilds.
static int wutBei(const KampfPlan& p, double ms) {
    if (ms < p.abMs || p.wut.empty()) { return 0; }
    const auto i = static_cast<std::size_t>((ms - p.abMs) / static_cast<double>(kKampfDenkMs));
    return i < p.wut.size() ? p.wut[i] : 0;
}
bool machtWutHuelle(const Actor& a, std::size_t ai, double ms, std::string& shader) {
    if (!a.kampf || (wutBei(*a.kampf, ms) & 1) == 0) { return false; }
    const double cgZeit = std::floor(ms / kClientMs) * kClientMs;
    const unsigned z = saatVon(ai, static_cast<long long>(cgZeit / kClientMs), 13);
    shader = ((z >> 3) & 1U) != 0U ? "gfx/misc/electric" : "gfx/misc/fullbodyelectric2";
    return true;
}

// --- KAMPF a3b: das Bild des Stosses ---------------------------------------------------------------------------------------------
//
// OpenJK (cg_renderToTextureFX "1", cg_main.cpp:358): CG_ForcePushRefraction (cg_players.cpp:4040-4157), solange
// ps.powerups[PW_FORCE_PUSH] > cg.time (Aufruf :7899) - die Halbkugel testboom.md3 mit einem Ausschnitt des Bildes
// (gpu::zeichneBrechung). Movie Duels ruft sie mit seiner Vorgabe cg_outcastpusheffect "1" (cg_jkoeffects = JKO, cg_main.cpp:806)
// nicht: dort CG_ForcePushBlur an der linken Hand, ohne Waffe bzw. mit ausgeschaltetem Schwert auch an der rechten
// (cg_players.cpp:18478-18560). Bei beiden die Schlieren am gestossenen oder widerstehenden Ziel: forcePushTime > cg.time ->
// CG_ForcePushBodyBlur (cg_players.cpp:7796 und :4215-4290 OJ, :18258 MD). Alles ohne Gedaechtnis aus dem Plan, die Clientbilder
// im Raster von com_maxfps 125 wie der Blitz.

namespace {

constexpr int kRefractDauer = 500;   // REFRACT_EFFECT_DURATION (cg_players.cpp OJ)
std::vector<int> g_brechRechtecke;   // je Kugel des letzten Bildes x0, y0, x1, y1 (Selbsttest: Bildvergleich)

// Die Halbkugel models/weaphits/testboom.md3 (cgs.media.halfShieldModel, cg_main.cpp:1356 OJ): Bild 0, Dreiecke.
struct Halbkugel {
    bool geladen = false;
    bool ok = false;
    std::vector<Md3Vertex> ecken;   // je Dreieck drei, schon nach den Indizes ausgerollt
    float grenzen[2][3]{};          // md3Frame_t bounds von Bild 0 (R_CullModel)
};
const Halbkugel& halbkugel() {
    static Halbkugel h;
    if (h.geladen) { return h; }
    h.geladen = true;
    std::string daten;
    Md3Model m;
    if (!readFromArchives("models/weaphits/testboom.md3", daten) || !readMd3(daten, m) || m.surfaces.empty()) {
        diag::detail("Machtstoss: models/weaphits/testboom.md3 nicht gefunden");
        return h;
    }
    for (const Md3Surface& s : m.surfaces) {
        const Md3Vertex* bild = s.frame(0);
        if (bild == nullptr) { continue; }
        for (const std::uint32_t i : s.indexes) {
            if (i < static_cast<std::uint32_t>(s.numVerts)) { h.ecken.push_back(bild[i]); }
        }
    }
    if (m.kopfGrenzen) {
        for (int k = 0; k < 3; ++k) {
            h.grenzen[0][k] = m.grenzen[0][k];
            h.grenzen[1][k] = m.grenzen[1][k];
        }
    } else {
        for (int k = 0; k < 3; ++k) {
            h.grenzen[0][k] = 1.0e9F;
            h.grenzen[1][k] = -1.0e9F;
        }
        for (const Md3Vertex& e : h.ecken) {
            for (int k = 0; k < 3; ++k) {
                h.grenzen[0][k] = std::min(h.grenzen[0][k], e.xyz[k]);
                h.grenzen[1][k] = std::max(h.grenzen[1][k], e.xyz[k]);
            }
        }
    }
    h.ok = !h.ecken.empty();
    return h;
}

// vectoangles (q_math.c)
void vektorWinkel(const float v[3], float w[3]) {
    float gier = 0.0F;
    float nick = 0.0F;
    if (v[1] == 0.0F && v[0] == 0.0F) {
        gier = 0.0F;
        nick = v[2] > 0.0F ? 90.0F : 270.0F;
    } else {
        if (v[0] != 0.0F) {
            gier = static_cast<float>(std::atan2(v[1], v[0]) * 180.0 / 3.14159265358979323846);
        } else if (v[1] > 0.0F) {
            gier = 90.0F;
        } else {
            gier = 270.0F;
        }
        if (gier < 0.0F) { gier += 360.0F; }
        const float vorwaerts = std::sqrt(v[0] * v[0] + v[1] * v[1]);
        nick = static_cast<float>(std::atan2(v[2], vorwaerts) * 180.0 / 3.14159265358979323846);
        if (nick < 0.0F) { nick += 360.0F; }
    }
    w[0] = -nick;
    w[1] = gier;
    w[2] = 0.0F;
}

// Das Clientbild, in dem cgame den Stoss zuerst sieht: das erste im Raster ab dem Denkbild, das ps.powerups setzte.
double ersterClient(double ab) { return std::ceil(ab / kClientMs - 1.0e-9) * kClientMs; }

}  // namespace

void machtBrechungenBei(double nowMs, const Camera& cam, int breite, int hoehe, const float* viewProj, std::vector<gpu::BrechungsKugel>& aus) {
    aus.clear();
    if (viewProj != nullptr) { g_brechRechtecke.clear(); }
    // Movie Duels: cg_outcastpusheffect "1" - die Schlieren statt der Brechung (machtSchlierenBei)
    if (!kampfStossBildAn() || regelwerkMovieDuels() || breite <= 0 || hoehe <= 0 || g_app->scene.actors.empty()) { return; }
    if (szeneNeu(g_haendeMerker)) {
        haendeSpeicher().clear();
        kopfSpeicher().clear();
        bolzenSpeicher().clear();
    }
    const int cgZeit = static_cast<int>(std::floor(nowMs));   // cg.time (ganze ms)
    float vorn[3];
    float rechts[3];
    float oben[3];
    Camera c = cam;
    c.forward(vorn);
    c.right(rechts);
    c.up(oben);
    const float links[3] = {-rechts[0], -rechts[1], -rechts[2]};   // viewaxis[1]
    const float aspekt = static_cast<float>(breite) / static_cast<float>(hoehe);
    const float fovY = cam.fovY;
    const float fovX = static_cast<float>(2.0 * std::atan(std::tan(static_cast<double>(fovY) * 3.14159265358979323846 / 360.0) * aspekt) *
                                          180.0 / 3.14159265358979323846);
    // Reihenfolge wie die Entity-Nummern (der Spieler zuerst): RF_ALPHA_FADE sortiert alle zuletzt, untereinander nach der Nummer
    std::vector<std::size_t> folge;
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        if (g_app->scene.actors[ai].echterSpieler) { folge.insert(folge.begin(), ai); } else { folge.push_back(ai); }
    }
    for (const std::size_t ai : folge) {
        const Actor& a = g_app->scene.actors[ai];
        if (!a.kampf || a.kampf->stossBild.empty()) { continue; }
        // ForceThrow setzt pushEffectFadeTime auf 0 (wp_saber.cpp:9073 OJ) - es gilt der letzte Stoss bis jetzt
        const std::pair<double, double>* stoss = nullptr;
        for (const auto& sb : a.kampf->stossBild) {
            if (sb.first <= nowMs) { stoss = &sb; }
        }
        if (stoss == nullptr || !(stoss->second > static_cast<double>(cgZeit))) { continue; }
        const double t0 = ersterClient(stoss->first);
        if (nowMs < t0) { continue; }
        const Halbkugel& hk = halbkugel();
        if (!hk.ok) { break; }
        const int fade = static_cast<int>(t0) + kRefractDauer;   // pushEffectFadeTime
        const int tDif = fade - cgZeit;
        // die ersten 200 ms folgt der Ort der linken Hand (renderInfo.handLPoint), danach steht er
        double ortBild = std::floor(nowMs / kClientMs) * kClientMs;
        while (ortBild > t0 && static_cast<double>(kRefractDauer) - (static_cast<double>(fade) - ortBild) >= 200.0) { ortBild -= kClientMs; }
        const Haende hand = haendeBei(ai, ortBild);
        float skala = static_cast<float>(tDif) * 0.003F;   // FP_PULL laeuft beim Stoss nicht
        skala = std::clamp(skala, 0.2F, 1.0F);
        float alpha = static_cast<float>(tDif) * 0.488F;
        alpha = std::clamp(alpha, 10.0F, 244.0F);
        const auto alphaByte = static_cast<unsigned char>(alpha);   // shaderRGBA[3] = alpha
        float achse[3][3];
        for (int k = 0; k < 3; ++k) { achse[0][k] = hand.l[k] - cam.pos[k]; }
        const float vLen = std::sqrt(achse[0][0] * achse[0][0] + achse[0][1] * achse[0][1] + achse[0][2] * achse[0][2]);
        if (vLen <= 0.1F) { continue; }
        float w[3];
        vektorWinkel(achse[0], w);
        w[2] += 180.0F;
        winkelAchsen(w, achse[0], achse[1], achse[2]);
        gpu::BrechungsKugel kugel;
        kugel.rad = vLen < 128.0F ? 256 : vLen < 256.0F ? 128 : vLen < 512.0F ? 64 : 32;
        for (auto& ax : achse) {
            for (float& v : ax) { v *= skala; }
        }
        // R_CullModel mit nonNormalizedAxes: nur der Kasten (R_CullLocalBox gegen die vier Seiten des Sichtkegels); ohne viewProj
        // (Selbsttest) nicht
        if (viewProj != nullptr) {
            int aussen[4] = {0, 0, 0, 0};
            for (int e = 0; e < 8; ++e) {
                const float lok[3] = {hk.grenzen[e & 1][0], hk.grenzen[(e >> 1) & 1][1], hk.grenzen[(e >> 2) & 1][2]};
                float p[3];
                for (int k = 0; k < 3; ++k) { p[k] = hand.l[k] + achse[0][k] * lok[0] + achse[1][k] * lok[1] + achse[2][k] * lok[2]; }
                float cl[4];
                for (int r = 0; r < 4; ++r) {
                    cl[r] = viewProj[r * 4 + 0] * p[0] + viewProj[r * 4 + 1] * p[1] + viewProj[r * 4 + 2] * p[2] + viewProj[r * 4 + 3];
                }
                aussen[0] += cl[0] < -cl[3] ? 1 : 0;
                aussen[1] += cl[0] > cl[3] ? 1 : 0;
                aussen[2] += cl[1] < -cl[3] ? 1 : 0;
                aussen[3] += cl[1] > cl[3] ? 1 : 0;
            }
            if (aussen[0] == 8 || aussen[1] == 8 || aussen[2] == 8 || aussen[3] == 8) { continue; }
        }
        // R_WorldCoordToScreenCoordFloat (tr_backend.cpp:572-608 OJ) mit der Naeherung xcenter / z * (90 / fov_x), dann der Ausschnitt
        // (:891-925): cX = vidWidth - x - rad / 2, cY = vidHeight - y - rad / 2 im Bildpuffer (von unten), an den Raendern begrenzt
        {
            const float lok[3] = {hand.l[0] - cam.pos[0], hand.l[1] - cam.pos[1], hand.l[2] - cam.pos[2]};
            const float tx = lok[0] * links[0] + lok[1] * links[1] + lok[2] * links[2];
            const float ty = lok[0] * oben[0] + lok[1] * oben[1] + lok[2] * oben[2];
            const float tz = lok[0] * vorn[0] + lok[1] * vorn[1] + lok[2] * vorn[2];
            if (!(tz < 0.01F)) {
                const int xMitte = breite / 2;
                const int yMitte = hoehe / 2;
                const float xzi = static_cast<float>(static_cast<double>(xMitte) / tz * (90.0 / static_cast<double>(fovX)));
                const float yzi = static_cast<float>(static_cast<double>(yMitte) / tz * (90.0 / static_cast<double>(fovY)));
                const int x = static_cast<int>(static_cast<float>(xMitte) + xzi * tx);
                const int y = static_cast<int>(static_cast<float>(yMitte) - yzi * ty);
                int cX = breite - x - (kugel.rad / 2);
                int cY = hoehe - y - (kugel.rad / 2);
                if (cX + kugel.rad > breite) {
                    cX = breite - kugel.rad;
                } else if (cX < 0) {
                    cX = 0;
                }
                if (cY + kugel.rad > hoehe) {
                    cY = hoehe - kugel.rad;
                } else if (cY < 0) {
                    cY = 0;
                }
                kugel.kopieren = true;
                kugel.x = cX;
                kugel.y = hoehe - kugel.rad - cY;   // von oben (Direct3D)
            }
        }
        // die Stufe von effects/refraction: tcMod rotate 15, tcMod turb 0 0.03 0 2 mit backEnd.refdef.floatTime
        // (RB_CalcRotateTexCoords, RB_CalcTurbulentTexCoords, tr_shade_calc.cpp:936-1035 OJ); rgbGen/alphaGen entity
        const float zeit = static_cast<float>(cgZeit) * 0.001F;   // refdef.floatTime = time * 0.001f
        const float grad = -15.0F * zeit;
        const int index = static_cast<int>(grad * (1024.0F / 360.0F));
        const float sinW = funcTafel(WaveFunc::Sin, index & 1023);
        const float cosW = funcTafel(WaveFunc::Sin, (index + 256) & 1023);
        const float tr0 = 0.5F - 0.5F * cosW + 0.5F * sinW;
        const float tr1 = 0.5F - 0.5F * sinW - 0.5F * cosW;
        const float jetzt = 0.0F + zeit * 2.0F;
        kugel.farbe[0] = 1.0F;
        kugel.farbe[1] = 1.0F;
        kugel.farbe[2] = 1.0F;
        kugel.farbe[3] = static_cast<float>(alphaByte) / 255.0F;
        kugel.ecken.reserve(hk.ecken.size() * 5U);
        for (const Md3Vertex& e : hk.ecken) {
            for (int k = 0; k < 3; ++k) {
                kugel.ecken.push_back(hand.l[k] + achse[0][k] * e.xyz[0] + achse[1][k] * e.xyz[1] + achse[2][k] * e.xyz[2]);
            }
            float s = e.st[0];
            float t = e.st[1];
            const float s1 = s * cosW + t * -sinW + tr0;
            const float t1 = s * sinW + t * cosW + tr1;
            s = s1 + funcTafel(WaveFunc::Sin, static_cast<int>((static_cast<double>(e.xyz[0] + e.xyz[2]) * 1.0 / 128 * 0.125 + jetzt) * 1024) & 1023) * 0.03F;
            t = t1 + funcTafel(WaveFunc::Sin, static_cast<int>((static_cast<double>(e.xyz[1]) * 1.0 / 128 * 0.125 + jetzt) * 1024) & 1023) * 0.03F;
            kugel.ecken.push_back(s);
            // Zeile 0 der Kopie ist im Spiel die UNTERE Zeile des Ausschnitts (glCopyTexImage2D), in Direct3D die obere
            kugel.ecken.push_back(1.0F - t);
        }
        if (viewProj != nullptr) {   // das Rechteck der Kugel im Bild (Selbsttest)
            float x0 = 1.0e9F;
            float y0 = 1.0e9F;
            float x1 = -1.0e9F;
            float y1 = -1.0e9F;
            for (std::size_t i = 0; i + 4 < kugel.ecken.size(); i += 5) {
                const float* p = &kugel.ecken[i];
                float cl[4];
                for (int r = 0; r < 4; ++r) {
                    cl[r] = viewProj[r * 4 + 0] * p[0] + viewProj[r * 4 + 1] * p[1] + viewProj[r * 4 + 2] * p[2] + viewProj[r * 4 + 3];
                }
                if (cl[3] <= 0.0001F) {
                    x0 = 0.0F;
                    y0 = 0.0F;
                    x1 = static_cast<float>(breite);
                    y1 = static_cast<float>(hoehe);
                    break;
                }
                const float px = (cl[0] / cl[3] * 0.5F + 0.5F) * static_cast<float>(breite);
                const float py = (0.5F - cl[1] / cl[3] * 0.5F) * static_cast<float>(hoehe);
                x0 = std::min(x0, px);
                y0 = std::min(y0, py);
                x1 = std::max(x1, px);
                y1 = std::max(y1, py);
            }
            g_brechRechtecke.push_back(std::clamp(static_cast<int>(x0), 0, breite));
            g_brechRechtecke.push_back(std::clamp(static_cast<int>(y0), 0, hoehe));
            g_brechRechtecke.push_back(std::clamp(static_cast<int>(x1) + 1, 0, breite));
            g_brechRechtecke.push_back(std::clamp(static_cast<int>(y1) + 1, 0, hoehe));
        }
        aus.push_back(std::move(kugel));
    }
}

const std::vector<int>& machtBrechungRechtecke() { return g_brechRechtecke; }

namespace {

// CG_ForcePushBlur (cg_players.cpp:4159-4213 OJ, :4984-5048 MD): zwei LE_PUFF-Sprites, 120 ms, quer zur Blickrichtung +-55 u/s,
// das zweite um 180 Grad gedreht; CG_AddPuff (cg_localents.cpp:331 OJ, :347 MD) blendet die Farbe aus und waechst von 8 auf 10.
void schliereDazu(const float ort[3], double spawn, double nowMs, const Camera& cam, const float vorn[3], const float links[3],
                  const float oben[3], const TextureSet::Tex* bild, bool dunkel, std::vector<gpu::KlingenQuad>& aus) {
    const double ende = spawn + 120.0;
    if (!(nowMs < ende)) { return; }   // CG_AddLocalEntities gibt sie mit cg.time >= endTime frei
    (void)vorn;
    const float c = static_cast<float>((ende - nowMs) / 120.0);
    const float farbe[3] = {dunkel ? 60.0F : 24.0F, dunkel ? 8.0F : 32.0F, dunkel ? 8.0F : 40.0F};
    const float radius = 2.0F * (1.0F - c) + 8.0F;
    const float dt = static_cast<float>((nowMs - spawn) * 0.001);
    for (int zwei = 0; zwei < 2; ++zwei) {
        const float quer = zwei == 0 ? 55.0F : -55.0F;
        float o[3];
        for (int k = 0; k < 3; ++k) { o[k] = ort[k] + links[k] * quer * dt; }
        const float d[3] = {o[0] - cam.pos[0], o[1] - cam.pos[1], o[2] - cam.pos[2]};
        if (std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) < 2.0F) { continue; }   // le->radius
        float l[3];
        float u[3];
        if (zwei == 0) {
            for (int k = 0; k < 3; ++k) {
                l[k] = links[k] * radius;
                u[k] = oben[k] * radius;
            }
        } else {
            // RB_SurfaceSprite mit rotation 180 (tr_surface.cpp:161-185)
            const float ang = static_cast<float>(3.14159265358979323846) * 180.0F / 180.0F;
            const float s = std::sin(ang);
            const float co = std::cos(ang);
            for (int k = 0; k < 3; ++k) {
                l[k] = links[k] * (co * radius) + oben[k] * (-s * radius);
                u[k] = oben[k] * (co * radius) + links[k] * (s * radius);
            }
        }
        gpu::KlingenQuad q;
        for (int k = 0; k < 3; ++k) {
            // RB_AddQuadStamp: links oben, rechts oben, rechts unten, links unten
            q.ecke[0][k] = o[k] + l[k] + u[k];
            q.ecke[1][k] = o[k] - l[k] + u[k];
            q.ecke[2][k] = o[k] - l[k] - u[k];
            q.ecke[3][k] = o[k] + l[k] - u[k];
            q.farbe[k] = static_cast<float>(static_cast<unsigned char>(farbe[k] * c));   // shaderRGBA = color * c
        }
        q.tex = bild;
        q.spur = true;   // gfx/effects/forcePush: blendFunc GL_ONE GL_ONE, rgbGen vertex - Bild mal Farbe, additiv
        q.staerke = 1.0F;
        aus.push_back(q);
    }
}

// Die Orte von CG_ForcePushBodyBlur je Figur und Clientbild (das Skelett ist teuer; ein Bild fragt 15 Clientbilder)
struct SchlierenOrte {
    int n = 0;
    float p[8][3]{};
};
SzenenMerker g_schlierenMerker;
std::map<std::size_t, std::map<long long, SchlierenOrte>>& schlierenSpeicher() {
    static auto* m = new std::map<std::size_t, std::map<long long, SchlierenOrte>>;
    return *m;
}
const SchlierenOrte& schlierenOrteBei(std::size_t ai, double ms) {
    auto& je = schlierenSpeicher()[ai];
    const auto k = static_cast<long long>(std::llround(ms / kClientMs));
    if (const auto it = je.find(k); it != je.end()) { return it->second; }
    SchlierenOrte o;
    o.n = figurSchlierenPunkte(g_app->scene.actors[ai], *g_app->actorAssets[ai], ms, o.p);
    if (je.size() > 4096) { je.erase(je.begin(), std::next(je.begin(), 2048)); }
    return je.emplace(k, o).first->second;
}

const TextureSet::Tex* schlierenBild() {
    // gfx/effects/forcePush (shaders/effects.shader): map gfx/effects/force_push (Movie Duels: MD_Assets.pk3 hat ein eigenes)
    return effektShaderBild("gfx/effects/forcePush");
}

}  // namespace

bool g_kampfStossBildAus = false;
// Rot fuer a3b: BHED_KAMPF_STOSSBILD=0 - das Bild des Stosses fehlt (der Stand von a3)
bool kampfStossBildAn() {
    static const bool aus = [] {
        const char* v = std::getenv("BHED_KAMPF_STOSSBILD");
        return v != nullptr && v[0] == '0';
    }();
    return !aus && !g_kampfStossBildAus;
}

namespace {

}  // namespace

void machtSchlierenBei(double nowMs, const Camera& cam, std::vector<gpu::KlingenQuad>& aus, int nurFigur) {
    if (!kampfStossBildAn() || g_app->scene.actors.empty()) { return; }
    if (szeneNeu(g_haendeMerker)) {
        haendeSpeicher().clear();
        kopfSpeicher().clear();
        bolzenSpeicher().clear();
    }
    if (szeneNeu(g_schlierenMerker)) {
        schlierenSpeicher().clear();
        kopfSpeicher().clear();
    }
    const bool md = regelwerkMovieDuels();
    float vorn[3];
    float rechts[3];
    float oben[3];
    Camera c = cam;
    c.forward(vorn);
    c.right(rechts);
    c.up(oben);
    const float links[3] = {-rechts[0], -rechts[1], -rechts[2]};
    const TextureSet::Tex* bild = nullptr;
    bool bildGeholt = false;
    const double erstes = std::floor((nowMs - 120.0) / kClientMs + 1.0) * kClientMs;   // aelteste noch lebende Schliere
    const double letztes = std::floor(nowMs / kClientMs) * kClientMs;
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        if (nurFigur >= 0 && static_cast<std::size_t>(nurFigur) != ai) { continue; }
        const Actor& a = g_app->scene.actors[ai];
        // der Werfer (nur Movie Duels, cg_outcastpusheffect "1"): solange ps.powerups[PW_FORCE_PUSH] > cg.time
        if (md && a.kampf && !a.kampf->stossBild.empty()) {
            for (double tc = erstes; tc <= letztes; tc += kClientMs) {
                bool an = false;
                for (const auto& sb : a.kampf->stossBild) { an = an || (sb.first <= tc && sb.second > tc); }
                if (!an) { continue; }
                if (!bildGeholt) {
                    bild = schlierenBild();
                    bildGeholt = true;
                }
                const Haende h = haendeBei(ai, tc);
                schliereDazu(h.l, tc, nowMs, cam, vorn, links, oben, bild, false, aus);
                const ActorState st = a.at(tc);
                // ps.weapon == WP_NONE || WP_MELEE || (WP_SABER && !ps.SaberActive())
                // (leer: ohne .npc - die Vorschau fuehrt die Figur dann wie mit einem Schwert, scene.h ActorState::waffe)
                const std::string waffe = st.waffe.empty() ? std::string("WP_SABER") : st.waffe;
                if (waffe == "WP_NONE" || waffe == "WP_MELEE" || (waffe == "WP_SABER" && !st.saberActive)) {
                    schliereDazu(h.r, tc, nowMs, cam, vorn, links, oben, bild, false, aus);
                }
            }
        }
        // KAMPF a4: der Griff - wer greift (forcePowersActive & FP_GRIP), zeigt rote Schlieren an handLPoint, wer gegriffen wird
        // (EF_FORCE_GRIPPED), am headPoint (CG_ForcePushBlur( ..., qtrue ), cg_players.cpp:7802-7812 OJ; Movie Duels :18285-18295 mit
        // cg_outcastpusheffect != 2, Vorgabe 1)
        if (a.kampf && !a.kampf->griff.empty()) {
            for (double tc = erstes; tc <= letztes; tc += kClientMs) {
                if (griffBei(*a.kampf, tc) != 2) { continue; }
                if (!bildGeholt) {
                    bild = schlierenBild();
                    bildGeholt = true;
                }
                const Haende h = haendeBei(ai, tc);
                schliereDazu(h.l, tc, nowMs, cam, vorn, links, oben, bild, true, aus);
            }
        }
        if (!a.machtGegriffen.empty()) {
            for (double tc = erstes; tc <= letztes; tc += kClientMs) {
                bool an = false;
                for (const auto& g : a.machtGegriffen) { an = an || (g.first <= tc && g.second > tc); }
                if (!an) { continue; }
                const KopfOrte& o = kopfOrteBei(ai, tc);
                if (!o.kopfDa) { continue; }
                if (!bildGeholt) {
                    bild = schlierenBild();
                    bildGeholt = true;
                }
                schliereDazu(o.kopf, tc, nowMs, cam, vorn, links, oben, bild, true, aus);
            }
        }
        // das Ziel: forcePushTime > cg.time -> CG_ForcePushBodyBlur (Auge, lower_lumbar, Haende, Knie, Ellbogen)
        if (!a.machtSchliere.empty() && ai < g_app->actorAssets.size() && g_app->actorAssets[ai]) {
            for (double tc = erstes; tc <= letztes; tc += kClientMs) {
                bool an = false;
                for (const auto& sb : a.machtSchliere) { an = an || (sb.first <= tc && sb.second > tc); }
                if (!an) { continue; }
                if (!bildGeholt) {
                    bild = schlierenBild();
                    bildGeholt = true;
                }
                const SchlierenOrte& o = schlierenOrteBei(ai, tc);
                for (int i = 0; i < o.n; ++i) { schliereDazu(o.p[i], tc, nowMs, cam, vorn, links, oben, bild, false, aus); }
            }
        }
    }
}

}  // namespace bhed::gui
