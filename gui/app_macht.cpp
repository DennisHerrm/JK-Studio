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

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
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
std::uint64_t g_haendeStand = 0;
// Der Stand der Szene: ein neuer Aufbau (oder ein neuer Plan nach einem Klingenkontakt) legt neue Plaene an.
std::uint64_t szenenStand() {
    std::uint64_t h = 0xCBF29CE484222325ULL ^ static_cast<std::uint64_t>(g_app->scene.actors.size());
    for (const Actor& a : g_app->scene.actors) {
        h ^= static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(a.kampf.get()));
        h *= 0x100000001B3ULL;
        h ^= static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(a.machtFolge.get()));
        h *= 0x100000001B3ULL;
    }
    return h;
}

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

std::vector<EffectInstance> machtEffekteBei(double nowMs) {
    std::vector<EffectInstance> out;
    if (!g_app->showEffects) { return out; }
    if (const std::uint64_t stand = szenenStand(); stand != g_haendeStand) {
        haendeSpeicher().clear();
        g_haendeStand = stand;
    }
    // cg_SerenityJediEngineMode "0" (cg_main.cpp:753 MD): Movie Duels spielt dieselben Dateien wie OpenJK
    // (cgs.effects.forceLightning / forceLightningWide, nicht die _md-Fassungen).
    const efx::Effect* linie = nullptr;
    const efx::Effect* breit = nullptr;
    const bool md = regelwerkMovieDuels();
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const Actor& a = g_app->scene.actors[ai];
        if (!a.kampf || a.kampf->blitz.empty()) { continue; }
        const KampfPlan& p = *a.kampf;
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
        // Die Effekte des Servers (G_PlayEffect: EV_PLAY_EFFECT) - Movie Duels beim Abwehren des Blitzes.
        for (const KampfPlan::MachtEffekt& m : p.machtEffekte) {
            if (m.ms > nowMs || m.ms < nowMs - kFensterMs * 4.0) { continue; }
            std::string pfad = m.effekt.datei;
            if (pfad.size() > 4 && pfad.compare(pfad.size() - 4, 4, ".efx") == 0) { pfad.resize(pfad.size() - 4); }
            const efx::Effect* fx = effectByName(pfad);
            if (fx == nullptr) { continue; }
            EffectInstance e;
            e.effect = fx;
            for (int k = 0; k < 3; ++k) {
                e.origin[k] = m.effekt.ort[k];
                e.normal[k] = m.effekt.richtung[k];
            }
            if (!m.effekt.bolzen.empty()) {
                // an einem Bolzen: dort, wo die Hand der Figur im Bild steht (EV_PLAY_EFFECT_ID mit boltIndex)
                if (const Actor* f = figurZuNummer(m.effekt.figur)) {
                    const auto fi = static_cast<std::size_t>(f - g_app->scene.actors.data());
                    const bool rechts = m.effekt.bolzen == "*r_hand";
                    e.anker = [fi, rechts](double ms, float org[3], float fwd[3]) {
                        const Haende h = haendeBei(fi, std::floor(ms / kClientMs) * kClientMs);
                        for (int k = 0; k < 3; ++k) { org[k] = rechts ? h.r[k] : h.l[k]; }
                        fwd[0] = 0.0F;
                        fwd[1] = 0.0F;
                        fwd[2] = 1.0F;
                        return true;
                    };
                }
            }
            e.startMs = m.ms;
            e.seed = saatVon(ai, static_cast<long long>(m.ms), 7);
            out.push_back(std::move(e));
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
            const ActorState st = f->at(k.ms);
            const auto kanal = static_cast<sound::Kanal>(std::clamp(k.klang.kanal, 0, static_cast<int>(sound::Kanal::Music)));
            if (kanal == sound::Kanal::Auto) {
                // G_Sound: EV_GENERAL_SOUND am Ort der Entity - nur im Snapshot (wp_saber.cpp:11126 OJ)
                (void)spieleRaumKlang(k.klang.datei, st.pos, sound::Kanal::Auto, k.ms, true);
                continue;
            }
            // G_SoundOnEnt( ent, kanal, ... ): auf der Figur, ein neuer Klang schneidet den vorigen ihres Kanals ab
            KlangWunsch w;
            w.datei = k.klang.datei;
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

const ModelTextures* machtHuellenTexturen(const GlmModel& model, const std::string& shader) {
    static auto* speicher = new std::map<std::pair<const GlmModel*, std::string>, ModelTextures>;
    auto it = speicher->find({&model, shader});
    if (it == speicher->end()) {
        it = speicher->emplace(std::make_pair(&model, shader), texturenMitShader(model, shader, FigurFarbe::Entity)).first;
        if (it->second.stufen.empty()) { diag::info("Machtkraefte: Huelle " + shader + " nicht zeichenbar"); }
    }
    return it->second.stufen.empty() ? nullptr : &it->second;
}

namespace {
int g_huellenGezeichnet = 0;
}  // namespace
void machtHuelleGezeichnet() { ++g_huellenGezeichnet; }
int machtHuellenGezeichnet() { return g_huellenGezeichnet; }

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

}  // namespace bhed::gui
