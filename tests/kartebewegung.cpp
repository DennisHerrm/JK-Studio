// kartebewegung.cpp - TESTER1811 Punkt 3: was sich in der Karte des Editors im Spiel von selbst bewegt (bhed/karte/bewegung.h).
//
// Sollwerte aus g_mover.cpp (OpenJK, Movie Duels gleich) und bg_misc.cpp:
//   func_bobbing   SP_func_bobbing :2406-2450: TR_SINE um s.origin, trDelta = height (32) auf z (spawnflags 1 x, 2 y),
//                  trDuration = speed * 1000 (4 s), trTime = trDuration * phase; START_OFF (4) steht
//   func_rotating  SP_func_rotating :2314-2350: apos TR_LINEAR nur mit START_ON (1), trDelta = speed (100) um YAW (4: ROLL,
//                  8: PITCH) - Grad je Sekunde, um den Ursprung (Mitte des Ursprungs-Pinsels)
//   func_pendulum  SP_func_pendulum :2477-2511: apos TR_SINE um ROLL, trDelta = speed (30), trDuration = 1000 / freq mit
//                  freq = 1 / (2 pi) * sqrt(g_gravity (800) / (3 * length)), length = |mins[2]| des Modells (mindestens 8)
//   func_train     Think_SetupTrainTargets :2008-2016: faehrt ohne targetname (oder mit START_ON) von selbst los
//   EvaluateTrajectory TR_SINE (bg_misc.cpp:483-487): trBase + sin((t - trTime) / trDuration * 2 pi) * trDelta
//   AnglesToAxis (q_math.cpp): axis[0] forward, axis[1] left, axis[2] up
#include "bhed/karte/bewegung.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/texdef.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

using namespace bhed::karte;

namespace {

int g_fehler = 0;
void pruefe(bool ok, const std::string& was) {
    if (!ok) {
        ++g_fehler;
        std::printf("FEHL  %s\n", was.c_str());
    } else {
        std::printf("ok    %s\n", was.c_str());
    }
}
bool nah(float a, float b, float eps = 0.02F) { return std::fabs(a - b) <= eps; }
bool nahP(const Vektor3f& a, const Vektor3f& b, float eps = 0.05F) { return nah(a[0], b[0], eps) && nah(a[1], b[1], eps) && nah(a[2], b[2], eps); }

constexpr const char* kUrsprung = "textures/system/origin";
constexpr const char* kStein = "textures/yavin/temple_stone2";

std::shared_ptr<Entitaet> brushEntity(Karte& k, const char* klasse, const Vektor3f& mitte, const Vektor3f& halb, const Vektor3f* ursprung) {
    TexturProjektion proj;
    texdefStandard(TexdefArt::Quake, proj);
    auto e = k.neueEntitaet(klasse, true);
    auto p = std::make_shared<Pinsel>();
    p->quaderBauen(Kasten(mitte, halb), kStein, proj, k.kontext);
    e->kindEinfuegen(p);
    if (ursprung != nullptr) {
        auto o = std::make_shared<Pinsel>();
        o->quaderBauen(Kasten(*ursprung, Vektor3f(8, 8, 8)), kUrsprung, proj, k.kontext);
        e->kindEinfuegen(o);
    }
    k.entitaetEinfuegen(e);
    return e;
}

const KartenBewegung::Teil* teilVon(const KartenBewegung& b, const Entitaet* e) {
    for (const KartenBewegung::Teil& t : b.teile) {
        if (t.entitaet == e) { return &t; }
    }
    return nullptr;
}

}  // namespace

int main() {
    std::printf("kartebewegung\n");
    const auto istUrsprung = [](const std::string& s) { return s == kUrsprung; };
    {
        const float w[3] = {0.0F, 90.0F, 0.0F};
        const Matrix4 m = winkelMatrix(w);
        pruefe(nahP(transformierterPunkt(m, Vektor3f(1, 0, 0)), Vektor3f(0, 1, 0)) && nahP(transformierterPunkt(m, Vektor3f(0, 1, 0)), Vektor3f(-1, 0, 0)) &&
                   nahP(transformierterPunkt(m, Vektor3f(0, 0, 1)), Vektor3f(0, 0, 1)),
               "AnglesToAxis: Gier 90 dreht x nach y, y nach -x");
        const float r[3] = {0.0F, 0.0F, 90.0F};
        const Matrix4 mr = winkelMatrix(r);
        // ROLL 90: right = (0, 0, -1) -> left = (0, 0, 1), up = (0, -1, 0)
        pruefe(nahP(transformierterPunkt(mr, Vektor3f(0, 1, 0)), Vektor3f(0, 0, 1)) && nahP(transformierterPunkt(mr, Vektor3f(0, 0, 1)), Vektor3f(0, -1, 0)),
               "AnglesToAxis: Rollen 90 dreht y nach z, z nach -y");
        const float p[3] = {90.0F, 0.0F, 0.0F};
        const Matrix4 mp = winkelMatrix(p);
        // PITCH 90: forward = (0, 0, -1), up = (1, 0, 0)
        pruefe(nahP(transformierterPunkt(mp, Vektor3f(1, 0, 0)), Vektor3f(0, 0, -1)) && nahP(transformierterPunkt(mp, Vektor3f(0, 0, 1)), Vektor3f(1, 0, 0)),
               "AnglesToAxis: Nicken 90 dreht x nach -z, z nach x");
    }
    {
        Karte k;
        (void)k.weltHolenOderAnlegen();
        pruefe(!kartenBewegungMoeglich(k), "leere Karte: nichts, das sich bewegen kann");
        const Vektor3f o1(100, 0, 64);
        auto wippe = brushEntity(k, "func_bobbing", Vektor3f(100, 0, 64), Vektor3f(32, 32, 8), &o1);
        auto wippeX = brushEntity(k, "func_bobbing", Vektor3f(300, 0, 64), Vektor3f(32, 32, 8), nullptr);   // ohne Ursprungs-Pinsel
        wippeX->setzen("spawnflags", "1");
        wippeX->setzen("height", "48");
        wippeX->setzen("speed", "2");
        wippeX->setzen("phase", "0.25");
        auto wippeAus = brushEntity(k, "func_bobbing", Vektor3f(500, 0, 64), Vektor3f(32, 32, 8), nullptr);
        wippeAus->setzen("spawnflags", "4");   // START_OFF
        wippeAus->setzen("targetname", "w3");
        const Vektor3f o2(0, 400, 100);
        auto rad = brushEntity(k, "func_rotating", Vektor3f(64, 400, 100), Vektor3f(64, 8, 8), &o2);
        rad->setzen("spawnflags", "1");   // START_ON
        auto radAus = brushEntity(k, "func_rotating", Vektor3f(64, 800, 100), Vektor3f(64, 8, 8), &o2);
        const Vektor3f o3(0, -400, 300);
        auto pendel = brushEntity(k, "func_pendulum", Vektor3f(0, -400, 200), Vektor3f(8, 8, 100), &o3);
        auto tuer = brushEntity(k, "func_door", Vektor3f(-300, 0, 64), Vektor3f(8, 64, 64), nullptr);
        tuer->setzen("angle", "90");
        const Vektor3f o4(-600, 0, 32);
        auto zug = brushEntity(k, "func_train", Vektor3f(-600, 0, 32), Vektor3f(32, 32, 16), &o4);
        zug->setzen("target", "p1");
        zug->setzen("speed", "100");
        const Vektor3f o5(-900, 0, 32);
        auto zugWartet = brushEntity(k, "func_train", Vektor3f(-900, 0, 32), Vektor3f(32, 32, 16), &o5);
        zugWartet->setzen("target", "p1");
        zugWartet->setzen("targetname", "zug2");
        const auto ecke = [&k](const char* name, const char* ziel, const char* ort) {
            auto e = k.neueEntitaet("path_corner", false);
            e->setzen("targetname", name);
            e->setzen("target", ziel);
            e->setzen("origin", ort);
            k.entitaetEinfuegen(e);
        };
        ecke("p1", "p2", "-600 0 32");
        ecke("p2", "p1", "-600 400 32");
        pruefe(kartenBewegungMoeglich(k), "Karte mit func_bobbing: Bewegung moeglich");
        KartenBewegung b;
        kartenBewegungBauen(k, istUrsprung, 60000.0, b);
        const KartenBewegung::Teil* tw = teilVon(b, wippe.get());
        const KartenBewegung::Teil* twx = teilVon(b, wippeX.get());
        const KartenBewegung::Teil* twa = teilVon(b, wippeAus.get());
        const KartenBewegung::Teil* tr = teilVon(b, rad.get());
        const KartenBewegung::Teil* tra = teilVon(b, radAus.get());
        const KartenBewegung::Teil* tp = teilVon(b, pendel.get());
        const KartenBewegung::Teil* tt = teilVon(b, tuer.get());
        const KartenBewegung::Teil* tz = teilVon(b, zug.get());
        const KartenBewegung::Teil* tzw = teilVon(b, zugWartet.get());
        pruefe(tw != nullptr && twx != nullptr && twa != nullptr && tr != nullptr && tra != nullptr && tp != nullptr && tt != nullptr && tz != nullptr &&
                   tzw != nullptr,
               "jede Brush-Entity ist ein Teil der Simulation");
        if (tw == nullptr || twx == nullptr || twa == nullptr || tr == nullptr || tra == nullptr || tp == nullptr || tt == nullptr || tz == nullptr ||
            tzw == nullptr) {
            std::printf("%d Fehler\n", g_fehler);
            return 1;
        }
        pruefe(tw->bewegt && twx->bewegt && tr->bewegt && tp->bewegt && tz->bewegt,
               "func_bobbing, func_rotating START_ON, func_pendulum und func_train ohne targetname bewegen sich von selbst");
        pruefe(!twa->bewegt && !tra->bewegt && !tt->bewegt && !tzw->bewegt,
               "func_bobbing START_OFF, func_rotating ohne START_ON, func_door und func_train mit targetname bleiben in Ruhe");
        pruefe(b.bewegte == 5U, "fuenf bewegte Teile");
        pruefe(tz->bahn && b.bahnen() && !tw->bahn && !tr->bahn, "nur der Zug hat eine vorausgerechnete Bahn");
        // func_bobbing: 32 auf z, 4 s; nach 1 s oben, nach 3 s unten, nach 2 s in der Mitte
        const Vektor3f ecke1(132, 32, 72);
        pruefe(nahP(transformierterPunkt(b.lage(*tw, 1000.0), ecke1), ecke1 + Vektor3f(0, 0, 32)), "func_bobbing: nach einem Viertel 32 hoeher");
        pruefe(nahP(transformierterPunkt(b.lage(*tw, 3000.0), ecke1), ecke1 + Vektor3f(0, 0, -32)), "func_bobbing: nach drei Vierteln 32 tiefer");
        pruefe(nahP(transformierterPunkt(b.lage(*tw, 2000.0), ecke1), ecke1) && nahP(transformierterPunkt(b.lage(*tw, 0.0), ecke1), ecke1),
               "func_bobbing: bei 0 und nach der Haelfte in der Lage des Editors");
        // X_AXIS, height 48, speed 2 s, phase 0.25: sin((t - 500) / 2000 * 2 pi) * 48 auf x
        const Vektor3f e2(300, 0, 64);
        pruefe(nahP(transformierterPunkt(b.lage(*twx, 0.0), e2), e2 + Vektor3f(-48, 0, 0)) &&
                   nahP(transformierterPunkt(b.lage(*twx, 500.0), e2), e2) && nahP(transformierterPunkt(b.lage(*twx, 1000.0), e2), e2 + Vektor3f(48, 0, 0)),
               "func_bobbing X_AXIS mit height, speed und phase (ohne Ursprungs-Pinsel)");
        pruefe(nahP(transformierterPunkt(b.lage(*twa, 1000.0), e2), e2), "func_bobbing START_OFF: steht");
        // func_rotating: 100 Grad je Sekunde um z durch (0 400 100)
        const Vektor3f arm(128, 400, 100);
        const float g = 100.0F * 3.14159265F / 180.0F;
        pruefe(nahP(transformierterPunkt(b.lage(*tr, 1000.0), arm), Vektor3f(128.0F * std::cos(g), 400.0F + 128.0F * std::sin(g), 100)),
               "func_rotating START_ON: nach 1 s um 100 Grad um den Ursprungs-Pinsel");
        pruefe(nahP(transformierterPunkt(b.lage(*tr, 0.0), arm), arm), "func_rotating: bei 0 in der Lage des Editors");
        pruefe(nahP(transformierterPunkt(b.lage(*tra, 1000.0), Vektor3f(128, 800, 100)), Vektor3f(128, 800, 100)), "func_rotating ohne START_ON: steht");
        // func_pendulum: das Modell reicht 200 unter den Ursprung -> length 200, freq = sqrt(800 / 600) / (2 pi), Periode int(1000 / freq)
        const double freq = 1.0 / (3.14159265358979 * 2.0) * std::sqrt(800.0 / (3.0 * 200.0));
        const int periode = static_cast<int>(1000.0 / freq);
        const float aus = 30.0F * 3.14159265F / 180.0F;   // Ausschlag nach einem Viertel
        const Vektor3f spitze(0, -400, 100);              // 200 unter dem Ursprung
        const Vektor3f sp = transformierterPunkt(b.lage(*tp, periode / 4.0), spitze);
        // ROLL +30 Grad: up = (0, -sin, cos) -> der Punkt 200 unter dem Ursprung geht nach +y
        pruefe(nahP(sp, Vektor3f(0, -400.0F + 200.0F * std::sin(aus), 300.0F - 200.0F * std::cos(aus)), 0.5F),
               "func_pendulum: nach einem Viertel der Periode 30 Grad um ROLL ausgelenkt");
        pruefe(nahP(transformierterPunkt(b.lage(*tp, 0.0), spitze), spitze) && nahP(transformierterPunkt(b.lage(*tp, periode / 2.0), spitze), spitze, 0.5F),
               "func_pendulum: bei 0 und nach der halben Periode senkrecht");
        // func_train: von p1 nach p2 (400 in +y, speed 100), irgendwann unterwegs und nie in x oder z daneben
        bool unterwegs = false;
        bool aufDerBahn = true;
        for (double t = 0.0; t <= 20000.0; t += 250.0) {
            const Vektor3f q = transformierterPunkt(b.lage(*tz, t), Vektor3f(-600, 0, 32));
            unterwegs = unterwegs || (q[1] > 50.0F && q[1] < 350.0F);
            aufDerBahn = aufDerBahn && nah(q[0], -600.0F, 0.1F) && nah(q[2], 32.0F, 0.1F) && q[1] > -0.5F && q[1] < 400.5F;
        }
        pruefe(unterwegs && aufDerBahn, "func_train ohne targetname: faehrt zwischen seinen path_corner");
        pruefe(nahP(transformierterPunkt(b.lage(*tzw, 5000.0), Vektor3f(-900, 0, 32)), Vektor3f(-900, 0, 32)), "func_train mit targetname: wartet");
        pruefe(nahP(transformierterPunkt(b.lage(*tt, 5000.0), Vektor3f(-300, 0, 64)), Vektor3f(-300, 0, 64)), "func_door: bleibt zu (niemand loest aus)");
    }
    std::printf("%d Fehler\n", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
