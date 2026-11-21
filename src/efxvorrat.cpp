// efxvorrat.cpp - EFXGRENZE: Buchhaltung des Vorrats der Effekt-Primitive wie im Spiel. Siehe bhed/efxvorrat.h.
//
//   Copyright (C) 2026 BehavEd-Remake contributors. GPL v2 (LICENSE).
#include "bhed/efxvorrat.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "bhed/areaportal.h"
#include "bhed/bspgeo.h"
#include "bhed/efx/sim.h"

namespace bhed {

bool kommtInVorrat(efx::PrimitiveType t) noexcept {
    using T = efx::PrimitiveType;
    switch (t) {
        case T::Particle:
        case T::Line:
        case T::Tail:
        case T::Electricity:
        case T::Cylinder:
        case T::Emitter:
        case T::OrientedParticle:
        case T::Light:
        case T::ScreenFlash:
            return true;
        case T::Sound:
        case T::Decal:
        case T::FxRunner:
        case T::CameraShake:
            return false;
    }
    return false;
}

std::function<bool(const float auge[3], const float absmin[3], const float absmax[3], double ms)> vorratSichtDerKarte(
    const BspGeometry& geo, const AreaPortale* portale) {
    const BspGeometry* g = &geo;
    return [g, portale](const float auge[3], const float absmin[3], const float absmax[3], double) {
        return kastenImSnapshot(*g, auge, absmin, absmax, portale);
    };
}

namespace {

// Das Teilchen Nummer `nummer` im Durchgang `durchgang` (Zaehler der Durchgaenge einer Quelle)
std::uint64_t teilchenSchluessel(long long durchgang, std::size_t nummer) {
    return (static_cast<std::uint64_t>(durchgang) << 24U) ^ static_cast<std::uint64_t>(nummer & 0xFFFFFFU);
}

struct Platz {
    std::int32_t quelle = -1;   // -1: frei
    std::int32_t nummer = 0;
    long long durchgang = 0;
    std::int64_t tot = 0;       // mKillTime
    double ende = 0.0;          // Ende des Teilchens in der Vorschau (Geburt + life), zum Ausduennen des Gestrichenen
};

struct Geplant {
    std::int64_t faellig = 0;   // mStartTime
    std::int32_t quelle = 0;
    std::int32_t nummer = 0;
    long long durchgang = 0;
    std::int32_t leben = 0;
    double ende = 0.0;
};

struct QuelleStand {
    long long naechster = 0;                                // der naechste Durchgang
    std::unordered_map<long long, double> wegDurchgang;    // Durchgang -> Ende (Ausduennen)
    std::unordered_map<std::uint64_t, double> wegTeilchen;  // teilchenSchluessel -> Ende
    int lebend = 0;
    int gewollt = 0;
};

struct Stand {
    long long bild = -1;   // zuletzt gerechnetes Bild (Index; Zeit = bild * bildMs)
    std::vector<Platz> plaetze;
    std::vector<std::uint64_t> frei;   // je Platz ein Bit, gesetzt = frei
    int naechster = 0;                 // nextValidEffect
    std::list<Geplant> plan;           // mFxSchedule, vorn = zuletzt geplant
    std::vector<QuelleStand> qs;
    std::size_t quellenZahl = 0;
    double neueBis = 0.0;              // bis hierhin wurde nach neuen Quellen gefragt
    std::vector<std::pair<double, std::int32_t>> gewolltHaufen;   // (Ende, Quelle) aller angelegten, kleinstes Ende vorn
    VorratZahlen zahlen;
};

constexpr double kNeueSchrittMs = 50.0;   // so weit im Voraus nach neuen Quellen fragen (ein Serverbild)

std::size_t standBytes(const Stand& s) {
    std::size_t b = sizeof(Stand) + s.plaetze.size() * sizeof(Platz) + s.frei.size() * 8U + s.plan.size() * (sizeof(Geplant) + 16U) +
                    s.gewolltHaufen.size() * 16U;
    for (const QuelleStand& q : s.qs) { b += sizeof(QuelleStand) + (q.wegDurchgang.size() + q.wegTeilchen.size()) * 32U; }
    return b;
}

}  // namespace

struct EffektVorrat::Innen {
    std::vector<VorratQuelle> quellen;
    std::unordered_map<std::uint64_t, int> nachSchluessel;
    std::vector<double> laengste;      // je Quelle effektLaengsteMs
    std::size_t laeuferZahl = 0;
    VorratWelt welt;
    VorratEinstellung e;
    Stand s;
    std::map<long long, Stand> zwischen;   // Bild -> Stand (nach diesem Bild)
    std::size_t zwischenBytes = 0;
    std::size_t nachgerechnet = 0;

    void quelleDazu(VorratQuelle q) {
        if (q.inst.effect == nullptr || nachSchluessel.count(q.schluessel) != 0U) { return; }
        nachSchluessel.emplace(q.schluessel, static_cast<int>(quellen.size()));
        laengste.push_back(effektLaengsteMs(*q.inst.effect));
        quellen.push_back(std::move(q));
        s.qs.emplace_back();
        s.qs.back().naechster = ersterDurchgang(quellen.back().inst);
        s.quellenZahl = quellen.size();
    }
    void quellenAbschneiden(std::size_t n) {
        while (quellen.size() > n) {
            nachSchluessel.erase(quellen.back().schluessel);
            quellen.pop_back();
            laengste.pop_back();
        }
    }
    // Der erste Durchgang einer Quelle ab anfangMs (davor kennt die Buchhaltung nichts)
    long long ersterDurchgang(const EffectInstance& inst) const {
        if (e.anfangMs <= 0.0 || inst.startMs >= e.anfangMs) { return 0; }
        if (!(inst.loops && inst.intervalMs > 1.0F)) { return 1; }
        return static_cast<long long>(std::ceil((e.anfangMs - inst.startMs) / static_cast<double>(inst.intervalMs)));
    }
    void anfang() {
        s = Stand{};
        quellenAbschneiden(laeuferZahl);
        s.qs.assign(quellen.size(), QuelleStand{});
        for (std::size_t q = 0; q < quellen.size(); ++q) { s.qs[q].naechster = ersterDurchgang(quellen[q].inst); }
        s.bild = static_cast<long long>(std::ceil(e.anfangMs / static_cast<double>(e.bildMs))) - 1;
        s.neueBis = e.anfangMs;
        s.quellenZahl = quellen.size();
        s.plaetze.assign(static_cast<std::size_t>(e.plaetze), Platz{});
        s.frei.assign((static_cast<std::size_t>(e.plaetze) + 63U) / 64U, 0U);
        for (int i = 0; i < e.plaetze; ++i) { s.frei[static_cast<std::size_t>(i) / 64U] |= std::uint64_t{1} << (static_cast<unsigned>(i) % 64U); }
    }
    void belegen(int i, bool belegt) {
        const std::uint64_t bit = std::uint64_t{1} << (static_cast<unsigned>(i) % 64U);
        if (belegt) {
            s.frei[static_cast<std::size_t>(i) / 64U] &= ~bit;
        } else {
            s.frei[static_cast<std::size_t>(i) / 64U] |= bit;
        }
    }
    int ersterFreier() const {
        for (std::size_t w = 0; w < s.frei.size(); ++w) {
            if (s.frei[w] != 0U) {
                const int i = static_cast<int>(w * 64U) + std::countr_zero(s.frei[w]);
                return i < e.plaetze ? i : -1;
            }
        }
        return -1;
    }
    // FX_FreeMember: vorzeitig geraeumt -> gestrichen
    void raeumen(int i) {
        Platz& p = s.plaetze[static_cast<std::size_t>(i)];
        QuelleStand& q = s.qs[static_cast<std::size_t>(p.quelle)];
        q.wegTeilchen[teilchenSchluessel(p.durchgang, static_cast<std::size_t>(p.nummer))] = p.ende;
        --q.lebend;
        p.quelle = -1;
        belegen(i, false);
        s.naechster = i;
        --s.zahlen.aktiv;
        ++s.zahlen.geraeumt;
        s.zahlen.vollImLetztenBild = true;
    }
    // FX_AddPrimitive -> FX_GetValidEffect
    void anlegen(std::int64_t jetzt, int quelle, long long durchgang, int nummer, int leben, double ende) {
        int i = -1;
        if (s.plaetze[static_cast<std::size_t>(s.naechster)].quelle < 0) {
            i = s.naechster;
        } else {
            i = ersterFreier();
            if (i < 0) {
                raeumen(0);   // FX_FreeMember( &effectList[0] ), nextValidEffect = Platz 0
                i = 0;
            }
        }
        Platz& p = s.plaetze[static_cast<std::size_t>(i)];
        p.quelle = quelle;
        p.durchgang = durchgang;
        p.nummer = nummer;
        p.tot = jetzt + leben;
        p.ende = ende;
        belegen(i, true);
        ++s.qs[static_cast<std::size_t>(quelle)].lebend;
        ++s.zahlen.aktiv;
        ++s.zahlen.angelegt;
        ++s.qs[static_cast<std::size_t>(quelle)].gewollt;
        ++s.zahlen.gewollt;
        s.gewolltHaufen.emplace_back(ende, quelle);
        std::push_heap(s.gewolltHaufen.begin(), s.gewolltHaufen.end(), std::greater<>());
    }
    // PlayEffect eines Durchgangs
    void ereignis(std::int64_t jetzt, int q, long long durchgang, double began, const float auge[3]) {
        const VorratQuelle& vq = quellen[static_cast<std::size_t>(q)];
        QuelleStand& qs = s.qs[static_cast<std::size_t>(q)];
        ++s.zahlen.ereignisse;
        if (e.pvs && vq.laeufer && welt.imSchnappschuss) {
            float mn[3];
            float mx[3];
            for (int k = 0; k < 3; ++k) {
                mn[k] = vq.inst.origin[k] - kFxRunnerKasten;
                mx[k] = vq.inst.origin[k] + kFxRunnerKasten;
            }
            if (!welt.imSchnappschuss(auge, mn, mx, static_cast<double>(jetzt))) {
                qs.wegDurchgang[durchgang] = began + laengste[static_cast<std::size_t>(q)];
                ++s.zahlen.ausserhalb;
                return;
            }
        }
        const efx::Effect& ef = *vq.inst.effect;
        efx::sim::Random rnd(effektPlanSamen(vq.inst, began));
        const std::vector<efx::sim::Spawn> plan = efx::sim::schedule(ef, rnd);
        // Gruppe fuer Gruppe (PlayEffect: for i < mPrimitiveCount, dann count), darin nach dem Plan
        std::vector<std::size_t> folge(plan.size());
        for (std::size_t i = 0; i < folge.size(); ++i) { folge[i] = i; }
        std::stable_sort(folge.begin(), folge.end(), [&plan](std::size_t a, std::size_t b) { return plan[a].primitiveIndex < plan[b].primitiveIndex; });
        double ab2 = 0.0;
        for (int k = 0; k < 3; ++k) {
            const double d = static_cast<double>(vq.inst.origin[k]) - static_cast<double>(auge[k]);
            ab2 += d * d;
        }
        for (const std::size_t si : folge) {
            const efx::sim::Spawn& sp = plan[si];
            if (sp.primitiveIndex < 0 || static_cast<std::size_t>(sp.primitiveIndex) >= ef.primitives.size()) { continue; }
            const efx::Primitive& pr = ef.primitives[static_cast<std::size_t>(sp.primitiveIndex)];
            const bool imVorrat = kommtInVorrat(pr.type);
            const float lebenF = imVorrat ? effektLebensdauer(pr, effektTeilchenSamen(vq.inst, began, si)) : 0.0F;
            // Was nicht in den Vorrat kommt (Klang, Decal, FxRunner, Wackeln), merkt sich nur, ob cullrange es weglaesst - bis zum
            // Ende des Durchgangs
            const double ende = imVorrat ? began + static_cast<double>(sp.timeMs) + static_cast<double>(lebenF) : began + laengste[static_cast<std::size_t>(q)];
            // "is too far away, so don't add this primitive group" (FxScheduler.cpp:1166-1173; cullrange beim Lesen quadriert) - fuer
            // jede Art, auch Klang, Decal und FxRunner
            if (e.cullrange && pr.cullRange != 0 && ab2 > static_cast<double>(pr.cullRange) * static_cast<double>(pr.cullRange)) {
                qs.wegTeilchen[teilchenSchluessel(durchgang, si)] = ende;
                ++s.zahlen.weggeschnitten;
                continue;
            }
            if (!imVorrat) { continue; }
            const int leben = static_cast<int>(lebenF);           // FX_Add*( ..., int killTime ): mLife.GetVal() abgeschnitten
            const int verz = static_cast<int>(sp.timeMs);         // int delay = mSpawnDelay.GetVal() bzw. t * factor
            if (verz < 1) {
                anlegen(jetzt, q, durchgang, static_cast<int>(si), leben, ende);
            } else {
                s.plan.push_front({jetzt + verz, q, static_cast<std::int32_t>(si), durchgang, leben, ende});
            }
        }
    }
    void ausduennen(double jetzt) {
        const double grenze = jetzt - e.nachlaufMs;
        for (QuelleStand& q : s.qs) {
            std::erase_if(q.wegDurchgang, [grenze](const auto& kv) { return kv.second < grenze; });
            std::erase_if(q.wegTeilchen, [grenze](const auto& kv) { return kv.second < grenze; });
        }
    }
    void schritt() {
        const long long bild = s.bild + 1;
        const std::int64_t jetzt = static_cast<std::int64_t>(bild) * e.bildMs;
        const auto jetztMs = static_cast<double>(jetzt);
        s.zahlen.vollImLetztenBild = false;
        // neue Quellen bis ein Serverbild voraus
        if (welt.neueQuellen) {
            while (s.neueBis <= jetztMs) {
                std::vector<VorratQuelle> neu;
                welt.neueQuellen(s.neueBis, s.neueBis + kNeueSchrittMs, neu);
                for (VorratQuelle& q : neu) { quelleDazu(std::move(q)); }
                s.neueBis += kNeueSchrittMs;
            }
        }
        // 1. Ereignisse (CG_CheckEvents): jeder Durchgang, dessen Zeit erreicht ist
        bool augeDa = false;
        float auge[3] = {0.0F, 0.0F, 0.0F};
        for (std::size_t q = 0; q < quellen.size(); ++q) {
            const EffectInstance& inst = quellen[q].inst;
            QuelleStand& qs = s.qs[q];
            const bool schleife = inst.loops && inst.intervalMs > 1.0F;   // wie durchgaenge in efxdraw.cpp
            while (true) {
                if (!schleife && qs.naechster > 0) { break; }
                const double began = inst.startMs + (schleife ? static_cast<double>(qs.naechster) * static_cast<double>(inst.intervalMs) : 0.0);
                if (began > jetztMs) { break; }
                if (schleife && inst.endMs >= 0.0 && began >= inst.endMs) { break; }
                const long long durchgang = qs.naechster++;
                if (!augeDa) {
                    welt.auge(jetztMs, auge);
                    augeDa = true;
                }
                ereignis(jetzt, static_cast<int>(q), durchgang, began, auge);
            }
        }
        // 2. AddScheduledEffects: von vorn, was faellig ist
        for (auto it = s.plan.begin(); it != s.plan.end();) {
            if (it->faellig <= jetzt) {
                anlegen(jetzt, it->quelle, it->durchgang, it->nummer, it->leben, it->ende);
                it = s.plan.erase(it);
            } else {
                ++it;
            }
        }
        // 3. FX_Add: Platz 0..MAX, abgelaufene frei
        for (int i = 0; i < e.plaetze; ++i) {
            Platz& p = s.plaetze[static_cast<std::size_t>(i)];
            if (p.quelle >= 0 && jetzt > p.tot) {
                --s.qs[static_cast<std::size_t>(p.quelle)].lebend;
                p.quelle = -1;
                belegen(i, false);
                s.naechster = i;
                --s.zahlen.aktiv;
            }
        }
        // was auch ohne Vorrat jetzt tot waere (die Vorschau: Alter > life)
        while (!s.gewolltHaufen.empty() && s.gewolltHaufen.front().first < jetztMs) {
            --s.qs[static_cast<std::size_t>(s.gewolltHaufen.front().second)].gewollt;
            --s.zahlen.gewollt;
            std::pop_heap(s.gewolltHaufen.begin(), s.gewolltHaufen.end(), std::greater<>());
            s.gewolltHaufen.pop_back();
        }
        s.bild = bild;
        s.zahlen.ms = jetztMs;
        ++s.zahlen.bilder;
        if (s.zahlen.vollImLetztenBild) { ++s.zahlen.bilderVoll; }
        ++nachgerechnet;
        // Zwischenstand
        if (e.zwischenMs > 0 && jetzt % e.zwischenMs == 0) {
            ausduennen(jetztMs);
            if (zwischen.find(bild) == zwischen.end()) {
                const std::size_t b = standBytes(s);
                zwischen.emplace(bild, s);
                zwischenBytes += b;
                if (zwischenBytes > e.zwischenHoechstBytes && zwischen.size() > 2U) {
                    // jeden zweiten (ausser dem ersten und dem neuesten) fallen lassen
                    bool weg = false;
                    for (auto it = std::next(zwischen.begin()); it != std::prev(zwischen.end());) {
                        if (weg) {
                            zwischenBytes -= standBytes(it->second);
                            it = zwischen.erase(it);
                        } else {
                            ++it;
                        }
                        weg = !weg;
                    }
                }
            }
        }
    }
};

EffektVorrat::EffektVorrat() : d_(std::make_unique<Innen>()) {}
EffektVorrat::~EffektVorrat() = default;

void EffektVorrat::einrichten(std::vector<VorratQuelle> laeufer, VorratWelt welt, VorratEinstellung e) {
    Innen& d = *d_;
    d.quellen.clear();
    d.nachSchluessel.clear();
    d.laengste.clear();
    d.zwischen.clear();
    d.zwischenBytes = 0;
    d.nachgerechnet = 0;
    d.welt = std::move(welt);
    if (e.plaetze < 1) { e.plaetze = 1; }
    if (e.bildMs < 1) { e.bildMs = 1; }
    d.e = e;
    d.s = Stand{};
    for (VorratQuelle& q : laeufer) { d.quelleDazu(std::move(q)); }
    d.laeuferZahl = d.quellen.size();
    d.anfang();
}

void EffektVorrat::bis(double ms) {
    Innen& d = *d_;
    if (!d.welt.auge) { return; }
    const auto ziel = static_cast<long long>(std::floor(ms / static_cast<double>(d.e.bildMs)));
    if (ziel < d.s.bild) {
        // zurueck: der letzte Zwischenstand bei oder vor dem Ziel, sonst von vorn
        auto it = d.zwischen.upper_bound(ziel);
        if (it == d.zwischen.begin()) {
            d.anfang();
        } else {
            --it;
            d.quellenAbschneiden(it->second.quellenZahl);
            d.s = it->second;
        }
    }
    while (d.s.bild < ziel) { d.schritt(); }
}

int EffektVorrat::quelle(std::uint64_t schluessel) const {
    const auto it = d_->nachSchluessel.find(schluessel);
    return it == d_->nachSchluessel.end() ? -1 : it->second;
}

namespace {
long long durchgangNummer(const EffectInstance& inst, double durchgangMs) {
    if (!(inst.loops && inst.intervalMs > 1.0F)) { return 0; }
    return std::llround((durchgangMs - inst.startMs) / static_cast<double>(inst.intervalMs));
}
}  // namespace

bool EffektVorrat::durchgangGestrichen(int quelle, double durchgangMs) const {
    const Innen& d = *d_;
    if (quelle < 0 || static_cast<std::size_t>(quelle) >= d.s.qs.size()) { return false; }
    const QuelleStand& q = d.s.qs[static_cast<std::size_t>(quelle)];
    return !q.wegDurchgang.empty() && q.wegDurchgang.count(durchgangNummer(d.quellen[static_cast<std::size_t>(quelle)].inst, durchgangMs)) != 0U;
}

bool EffektVorrat::teilchenGestrichen(int quelle, double durchgangMs, std::size_t nummer) const {
    const Innen& d = *d_;
    if (quelle < 0 || static_cast<std::size_t>(quelle) >= d.s.qs.size()) { return false; }
    const QuelleStand& q = d.s.qs[static_cast<std::size_t>(quelle)];
    if (q.wegDurchgang.empty() && q.wegTeilchen.empty()) { return false; }
    const long long n = durchgangNummer(d.quellen[static_cast<std::size_t>(quelle)].inst, durchgangMs);
    if (!q.wegDurchgang.empty() && q.wegDurchgang.count(n) != 0U) { return true; }
    return !q.wegTeilchen.empty() && q.wegTeilchen.count(teilchenSchluessel(n, nummer)) != 0U;
}

const VorratZahlen& EffektVorrat::zahlen() const { return d_->s.zahlen; }
std::size_t EffektVorrat::quellen() const { return d_->quellen.size(); }
const VorratQuelle& EffektVorrat::quelleBei(int quelle) const { return d_->quellen[static_cast<std::size_t>(quelle)]; }
int EffektVorrat::lebendVon(int quelle) const {
    return quelle < 0 || static_cast<std::size_t>(quelle) >= d_->s.qs.size() ? 0 : d_->s.qs[static_cast<std::size_t>(quelle)].lebend;
}
int EffektVorrat::gewolltVon(int quelle) const {
    return quelle < 0 || static_cast<std::size_t>(quelle) >= d_->s.qs.size() ? 0 : d_->s.qs[static_cast<std::size_t>(quelle)].gewollt;
}
int EffektVorrat::platzVon(int quelle, double durchgangMs, std::size_t nummer) const {
    const Innen& d = *d_;
    if (quelle < 0 || static_cast<std::size_t>(quelle) >= d.quellen.size()) { return -1; }
    const long long n = durchgangNummer(d.quellen[static_cast<std::size_t>(quelle)].inst, durchgangMs);
    for (std::size_t i = 0; i < d.s.plaetze.size(); ++i) {
        const Platz& p = d.s.plaetze[i];
        if (p.quelle == quelle && p.durchgang == n && p.nummer == static_cast<std::int32_t>(nummer)) { return static_cast<int>(i); }
    }
    return -1;
}
std::size_t EffektVorrat::zwischenstaende() const { return d_->zwischen.size(); }
std::size_t EffektVorrat::nachgerechnet() const { return d_->nachgerechnet; }

}  // namespace bhed
