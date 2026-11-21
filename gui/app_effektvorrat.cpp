// app_effektvorrat.cpp - EFXGRENZE Teil 2: Effekte wie im Spiel in der Mission-Vorschau.
//
// Die Vorschau rechnet jedes Teilchen geschlossen zur Zeit. Das Spiel legt sie in Bildern an, hat fuer alle Effekte zusammen
// hoechstens 1200 Plaetze (MAX_EFFECTS, code/cgame/FxPrimitives.h:31), spielt einen fx_runner nur, wenn er im Schnappschuss des
// Clients ist (SV_AddEntitiesVisibleFromPoint, code/server/sv_snapshot.cpp:342-490), und laesst Primitive weg, deren Effekt weiter
// als cullrange vom Auge startet (PlayEffect, FxScheduler.cpp:1166-1173). Die Buchhaltung dafuer steht in bhed/efxvorrat.h; hier
// bekommt sie ihr Auge, ihre Sicht und ihre Effekte:
//   * Auge: die Szenenkamera, solange sie an ist (CG_CAMERA_POS, sv_snapshot.cpp:551), sonst der Spieler (origin + viewheight 36:
//     playerMaxs 40 + STANDARD_VIEWHEIGHT_OFFSET -4, bg_public.h) - eine Funktion der Zeitleiste, nicht der freien Ansichtskamera.
//     Ohne Figur "player": info_player_start.
//   * Sicht: kastenImSnapshot mit der Sichttabelle der .bsp und den Gebietsportalen zur Zeit (portalOffenImSpiel).
//   * Effekte: die Laeufer der Vorschau (g_app->effectRunners samt der per use gestarteten), dazu unterwegs Schuesse und
//     Schwerteffekte (shotEffectsAt, saberEffekteBei). Folgeeffekte zaehlen nicht im Vorrat (offen, Notizen EFXGRENZE); die eines
//     gestrichenen Teilchens entstehen nicht.
// Aendert sich, was die Buchhaltung braucht (Karte, Laeufer, Kamerabahn, Weg des Spielers, Schalter), faengt sie von vorn an.
//
//   Copyright (C) 2026 BehavEd-Remake contributors. GPL v2 (LICENSE).
#include "app_internal.h"

#include "bhed/areaportal.h"
#include "bhed/efxvorrat.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace bhed::gui {

std::vector<EffectInstance> shotEffectsAt(double nowMs);   // gui/app_view3d.cpp

namespace {

constexpr float kAugenhoehe = 36.0F;   // playerMaxs[2] 40 + STANDARD_VIEWHEIGHT_OFFSET -4

struct VorschauVorrat {
    EffektVorrat vorrat;
    std::uint64_t stand = 0;
    bool eingerichtet = false;
    // Gebietsportale je Zeit
    std::vector<PortalEntity> portalEnts;
    std::vector<char> offen;
    AreaPortale portale;
    int gebiete = 0;
    double portaleMs = -1.0e300;
};

VorschauVorrat& vv() {
    static auto* v = new VorschauVorrat;   // nie zerstoert (wie die anderen Speicher der Vorschau)
    return *v;
}

void fnv(std::uint64_t& h, const void* p, std::size_t n) {
    const auto* b = static_cast<const unsigned char*>(p);
    for (std::size_t i = 0; i < n; ++i) {
        h ^= b[i];
        h *= 1099511628211ULL;
    }
}

// Ein Effekt, gleich ueber alle Bilder: Datei (Adresse), Ort, Richtung, Start, Wiederholung, Ende, Samen
std::uint64_t schluesselVon(const EffectInstance& i) {
    std::uint64_t h = 1469598103934665603ULL;
    const void* e = i.effect;
    fnv(h, &e, sizeof(e));
    fnv(h, i.origin, sizeof(i.origin));
    fnv(h, i.normal, sizeof(i.normal));
    fnv(h, &i.startMs, sizeof(i.startMs));
    const char loops = i.loops ? 1 : 0;
    fnv(h, &loops, 1);
    fnv(h, &i.intervalMs, sizeof(i.intervalMs));
    fnv(h, &i.endMs, sizeof(i.endMs));
    fnv(h, &i.seed, sizeof(i.seed));
    return h == 0 ? 1 : h;
}

// Die Schluessel der Laeufer: zwei gleiche (dieselbe Datei am selben Ort mit demselben Samen) spielen im Spiel beide - die zweite
// bekommt ihre Nummer dazu.
std::vector<std::uint64_t> laeuferSchluessel() {
    std::vector<std::uint64_t> aus;
    aus.reserve(g_app->effectRunners.size());
    std::unordered_map<std::uint64_t, std::uint64_t> schon;
    for (const EffectInstance& i : g_app->effectRunners) {
        std::uint64_t k = schluesselVon(i);
        const std::uint64_t n = schon[k]++;
        if (n > 0) { k ^= (n * 0x9E3779B97F4A7C15ULL) | 1ULL; }
        aus.push_back(k);
    }
    return aus;
}

const Actor* spielerFigur() {
    for (const Actor& a : g_app->scene.actors) {
        std::string n = a.name;
        for (char& c : n) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        if (n == "player" || (regelwerkJediOutcast() && n == "kyle" && !a.kartenFigur)) { return &a; }
    }
    return nullptr;
}

// Das Auge des Schnappschusses zur Zeit ms (SV_BuildClientSnapshot, sv_snapshot.cpp:549-566)
void augeBei(double ms, float aus[3], char* welche = nullptr) {
    if (g_app->camTrackValid && !g_app->camTrack.segments.empty()) {
        const CameraState st = camStateAt(ms);
        if (st.enabled) {
            for (int k = 0; k < 3; ++k) { aus[k] = st.pos[k]; }
            if (welche != nullptr) { *welche = 'k'; }
            return;
        }
    }
    if (const Actor* p = spielerFigur()) {
        const ActorState st = p->at(ms);
        for (int k = 0; k < 3; ++k) { aus[k] = st.pos[k]; }
        aus[2] += kAugenhoehe;
        if (welche != nullptr) { *welche = 's'; }
        return;
    }
    for (const MapEntity& e : g_app->map.entities) {
        if (e.classname != "info_player_start" || e.origin.empty()) { continue; }
        (void)std::sscanf(e.origin.c_str(), "%f %f %f", &aus[0], &aus[1], &aus[2]);
        aus[2] += kAugenhoehe;
        if (welche != nullptr) { *welche = 'i'; }
        return;
    }
    aus[0] = aus[1] = aus[2] = 0.0F;
}

// Gebietsportale zur Zeit ms (wie areaPortaleJetzt, app_view3d.cpp, nur fuer eine beliebige Zeit)
const AreaPortale* portaleBei(double ms) {
    VorschauVorrat& v = vv();
    if (v.portalEnts.empty()) { return nullptr; }
    if (ms == v.portaleMs) { return &v.portale; }
    v.portaleMs = ms;
    bool anders = false;
    for (std::size_t i = 0; i < v.portalEnts.size(); ++i) {
        const char o = portalOffenImSpiel(v.portalEnts[i], g_app->moverSim, ms) ? 1 : 0;
        if (o != v.offen[i]) {
            v.offen[i] = o;
            anders = true;
        }
    }
    if (anders) {
        v.portale.anlegen(v.gebiete);
        for (std::size_t i = 0; i < v.portalEnts.size(); ++i) {
            if (v.offen[i] != 0) { v.portale.setze(v.portalEnts[i].gebiete.a, v.portalEnts[i].gebiete.b, true); }
        }
    }
    return &v.portale;
}

// Was die Buchhaltung braucht, in einer Zahl: aendert sie sich, faengt sie von vorn an
std::uint64_t standJetzt() {
    std::uint64_t h = 1469598103934665603ULL;
    fnv(h, g_app->map.path.data(), g_app->map.path.size());
    const std::size_t n[4] = {g_app->geo.leafs.size(), static_cast<std::size_t>(g_app->entStand), g_app->effectRunners.size(),
                              g_app->scene.actors.size()};
    fnv(h, n, sizeof(n));
    for (const std::uint64_t k : laeuferSchluessel()) { fnv(h, &k, sizeof(k)); }
    if (g_app->camTrackValid) {
        for (const CamSegment& s : g_app->camTrack.segments) {
            fnv(h, &s.kind, sizeof(s.kind));
            fnv(h, &s.startMs, sizeof(s.startMs));
            fnv(h, &s.endMs, sizeof(s.endMs));
            fnv(h, s.from, sizeof(s.from));
            fnv(h, s.to, sizeof(s.to));
        }
    }
    // der Weg des Spielers: zehn Stellen der Zeitleiste
    if (const Actor* p = spielerFigur()) {
        const double ende = std::max(g_app->camTrackValid ? g_app->camTrack.durationMs : 0.0, 10000.0);
        for (int i = 0; i <= 10; ++i) {
            const ActorState st = p->at(ende * i / 10.0);
            fnv(h, st.pos, sizeof(st.pos));
        }
    }
    return h;
}

void einrichten() {
    VorschauVorrat& v = vv();
    std::vector<VorratQuelle> laeufer;
    laeufer.reserve(g_app->effectRunners.size());
    const std::vector<std::uint64_t> schluessel = laeuferSchluessel();
    for (std::size_t n = 0; n < g_app->effectRunners.size(); ++n) {
        const EffectInstance& i = g_app->effectRunners[n];
        if (i.effect == nullptr) { continue; }
        VorratQuelle q;
        q.inst = i;
        q.inst.vorrat = nullptr;
        q.inst.vorratQuelle = -1;
        q.schluessel = schluessel[n];
        q.laeufer = !i.ausGeschuetz;
        laeufer.push_back(std::move(q));
    }
    v.gebiete = 0;
    for (const BspGeometry::Leaf& lf : g_app->geo.leafs) { v.gebiete = std::max(v.gebiete, lf.area + 1); }
    v.portalEnts = portalEntities(g_app->map, g_app->geo, !regelwerkJediOutcast(), [](const MapEntity& e) { return gespawntImSpiel(e); });
    v.offen.assign(v.portalEnts.size(), 0);
    v.portale.anlegen(v.gebiete);
    v.portaleMs = -1.0e300;
    VorratWelt w;
    w.auge = [](double ms, float aus[3]) { augeBei(ms, aus); };
    if (!g_app->geo.leafs.empty()) {
        w.imSchnappschuss = [](const float auge[3], const float mn[3], const float mx[3], double ms) {
            return kastenImSnapshot(g_app->geo, auge, mn, mx, portaleBei(ms));
        };
    }
    // Schuesse und Schwerteffekte: was im Fenster beginnt (und knapp davor, falls es zwischen zwei Fragen begann)
    w.neueQuellen = [](double von, double bis, std::vector<VorratQuelle>& neu) {
        std::vector<EffectInstance> da = shotEffectsAt(bis);
        const std::vector<EffectInstance> schwert = saberEffekteBei(bis);
        da.insert(da.end(), schwert.begin(), schwert.end());
        const std::vector<EffectInstance> macht = machtEffekteBei(bis);   // KAMPF a
        da.insert(da.end(), macht.begin(), macht.end());
        for (const EffectInstance& i : da) {
            if (i.effect == nullptr || i.startMs < von - 50.0 || i.startMs >= bis) { continue; }
            VorratQuelle q;
            q.inst = i;
            q.inst.vorrat = nullptr;
            q.inst.vorratQuelle = -1;
            q.schluessel = schluesselVon(i);
            q.laeufer = false;
            neu.push_back(std::move(q));
        }
    };
    VorratEinstellung e;
    e.nachlaufMs = 0.0;
    v.vorrat.einrichten(std::move(laeufer), std::move(w), e);
    v.eingerichtet = true;
}

}  // namespace

void effektVorratVorschau(double ms) {
    VorschauVorrat& v = vv();
    const bool an = g_app->effekteWieImSpiel && g_app->showEffects && !g_app->effectRunners.empty() && !g_app->map.entities.empty();
    if (!an) {
        for (EffectInstance& i : g_app->effectRunners) {
            i.vorrat = nullptr;
            i.vorratQuelle = -1;
        }
        if (v.eingerichtet) { v.vorrat.einrichten({}, VorratWelt{}, VorratEinstellung{}); }   // Zwischenstaende freigeben
        v.eingerichtet = false;
        v.stand = 0;
        return;
    }
    const std::uint64_t stand = standJetzt();
    if (!v.eingerichtet || stand != v.stand) {
        einrichten();
        v.stand = stand;
    }
    v.vorrat.bis(ms);
    const std::vector<std::uint64_t> schluessel = laeuferSchluessel();
    for (std::size_t n = 0; n < g_app->effectRunners.size(); ++n) {
        EffectInstance& i = g_app->effectRunners[n];
        i.vorrat = &v.vorrat;
        i.vorratQuelle = v.vorrat.quelle(schluessel[n]);
    }
}

void effektVorratAnhaengen(std::vector<EffectInstance>& alle) {
    VorschauVorrat& v = vv();
    if (!v.eingerichtet) { return; }
    for (EffectInstance& i : alle) {
        if (i.vorrat != nullptr || i.effect == nullptr) { continue; }
        const int q = v.vorrat.quelle(schluesselVon(i));
        if (q < 0) { continue; }
        i.vorrat = &v.vorrat;
        i.vorratQuelle = q;
    }
}

void effektVorratAuge(double ms, float aus[3], char* welche) { augeBei(ms, aus, welche); }

const EffektVorrat* wanduhrVorratBis(WanduhrVorrat& w, const std::vector<EffectInstance>& laeufer, const std::vector<EffectInstance>& immer,
                                     const BspGeometry* geo, const AreaPortale* portale, const float auge[3], double ms) {
    if (!g_app->effekteWieImSpiel || !g_app->showEffects || (laeufer.empty() && immer.empty())) {
        w.vorrat.reset();
        w.stand = 0;
        return nullptr;
    }
    std::uint64_t h = 1469598103934665603ULL;
    const void* zeiger[2] = {geo, portale};
    fnv(h, zeiger, sizeof(zeiger));
    for (const EffectInstance& i : laeufer) {
        const std::uint64_t k = schluesselVon(i);
        fnv(h, &k, sizeof(k));
    }
    fnv(h, "|", 1);
    for (const EffectInstance& i : immer) {
        const std::uint64_t k = schluesselVon(i);
        fnv(h, &k, sizeof(k));
    }
    for (int k = 0; k < 3; ++k) { (*w.auge)[static_cast<std::size_t>(k)] = auge[k]; }
    if (!w.vorrat || h != w.stand || ms < w.zuletztMs || ms - w.zuletztMs > 30000.0) {
        std::vector<VorratQuelle> quellen;
        for (int liste = 0; liste < 2; ++liste) {
            for (const EffectInstance& i : liste == 0 ? laeufer : immer) {
                if (i.effect == nullptr) { continue; }
                VorratQuelle q;
                q.inst = i;
                q.inst.vorrat = nullptr;
                q.inst.vorratQuelle = -1;
                q.schluessel = schluesselVon(i);
                q.laeufer = liste == 0;
                quellen.push_back(std::move(q));
            }
        }
        VorratWelt welt;
        const std::shared_ptr<std::array<float, 3>> a = w.auge;   // das Auge dieses Bilds (die Kamera der Ansicht)
        welt.auge = [a](double, float aus[3]) {
            for (int k = 0; k < 3; ++k) { aus[k] = (*a)[static_cast<std::size_t>(k)]; }
        };
        if (geo != nullptr && !geo->leafs.empty()) {
            welt.imSchnappschuss = [geo, portale](const float au[3], const float mn[3], const float mx[3], double) {
                return kastenImSnapshot(*geo, au, mn, mx, portale);
            };
        }
        VorratEinstellung e;
        e.anfangMs = std::max(0.0, ms - 30000.0);
        w.vorrat = std::make_shared<EffektVorrat>();
        w.vorrat->einrichten(std::move(quellen), std::move(welt), e);
        w.stand = h;
    }
    w.zuletztMs = ms;
    w.vorrat->bis(ms);
    return w.vorrat.get();
}

std::uint64_t wanduhrSchluessel(const EffectInstance& i) { return schluesselVon(i); }

void wanduhrVorratAnhaengen(const EffektVorrat* v, std::vector<EffectInstance>& alle) {
    if (v == nullptr) { return; }
    for (EffectInstance& i : alle) {
        if (i.vorrat != nullptr || i.effect == nullptr) { continue; }
        const int q = v->quelle(schluesselVon(i));
        if (q < 0) { continue; }
        i.vorrat = v;
        i.vorratQuelle = q;
    }
}

const EffektVorrat* effektVorratDerVorschau() {
    const VorschauVorrat& v = vv();
    return v.eingerichtet ? &v.vorrat : nullptr;
}

}  // namespace bhed::gui
