// efxvorrat.cpp - EFXGRENZE: die Buchhaltung des Vorrats der Effekt-Primitive (bhed/efxvorrat.h) gegen das, was das Spiel tut:
// FX_GetValidEffect und FX_FreeMember genau (OpenJK code/cgame/FxUtil.cpp:136-186), die Reihenfolge je Bild (Ereignisse, Zeitplan
// von vorn, dann FX_Add), PVS ueber den Schnappschuss, cullrange vom Auge, Zwischenstaende beim Springen.
#include "bhed/efxvorrat.h"

#include "bhed/bspgeo.h"
#include "bhed/efx/effect.h"
#include "bhed/efx/io.h"
#include "bhed/efxdraw.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

int g_fails = 0;

void expect(const char* what, bool ok) {
    if (!ok) { ++g_fails; }
    std::printf("  %-4s %s\n", ok ? "ok" : "FEHL", what);
}

std::unique_ptr<bhed::efx::Effect> effekt(const char* text) {
    return std::make_unique<bhed::efx::Effect>(bhed::efx::read(text).effect);
}

bhed::VorratQuelle einmal(const bhed::efx::Effect* e, double startMs, std::uint64_t schluessel, bool laeufer = false) {
    bhed::VorratQuelle q;
    q.inst.effect = e;
    q.inst.startMs = startMs;
    q.inst.loops = false;
    q.inst.seed = static_cast<unsigned>(schluessel * 2654435761U);
    q.schluessel = schluessel;
    q.laeufer = laeufer;
    return q;
}

bhed::VorratQuelle wiederholt(const bhed::efx::Effect* e, float abstand, std::uint64_t schluessel, float x = 0.0F) {
    bhed::VorratQuelle q = einmal(e, 0.0, schluessel, true);
    q.inst.loops = true;
    q.inst.intervalMs = abstand;
    q.inst.origin[0] = x;
    return q;
}

bhed::VorratWelt welt(float x = 0.0F) {
    bhed::VorratWelt w;
    w.auge = [x](double, float a[3]) {
        a[0] = x;
        a[1] = 0.0F;
        a[2] = 0.0F;
    };
    return w;
}

bhed::VorratEinstellung plaetze(int n) {
    bhed::VorratEinstellung e;
    e.plaetze = n;
    return e;
}

// Alle Gestrichen-Antworten der Quelle q fuer die Durchgaenge 0..n-1 (Abstand abstand) und Nummern 0..m-1
std::vector<char> gestrichen(const bhed::EffektVorrat& v, int q, int n, float abstand, int m) {
    std::vector<char> aus;
    for (int d = 0; d < n; ++d) {
        for (int s = 0; s < m; ++s) { aus.push_back(v.teilchenGestrichen(q, static_cast<double>(d) * abstand, static_cast<std::size_t>(s)) ? 1 : 0); }
    }
    return aus;
}

}  // namespace

int main() {
    using namespace bhed;
    std::printf("Vorrat der Effekt-Primitive (EFXGRENZE)\n");

    expect("MAX_EFFECTS 1200 im Einzelspieler, 1800 im Mehrspieler, Bild 8 ms",
           kEffektVorratSp == 1200 && kEffektVorratMp == 1800 && kEffektBildMs == 8 && VorratEinstellung{}.plaetze == 1200 &&
               VorratEinstellung{}.bildMs == 8 && VorratEinstellung{}.zwischenMs == 1000);
    expect("im Vorrat: Particle, Line, Tail, Electricity, Cylinder, Emitter, OrientedParticle, Light, Flash - nicht Sound, Decal, "
           "FxRunner, CameraShake",
           kommtInVorrat(efx::PrimitiveType::Particle) && kommtInVorrat(efx::PrimitiveType::Line) && kommtInVorrat(efx::PrimitiveType::Tail) &&
               kommtInVorrat(efx::PrimitiveType::Electricity) && kommtInVorrat(efx::PrimitiveType::Cylinder) &&
               kommtInVorrat(efx::PrimitiveType::Emitter) && kommtInVorrat(efx::PrimitiveType::OrientedParticle) &&
               kommtInVorrat(efx::PrimitiveType::Light) && kommtInVorrat(efx::PrimitiveType::ScreenFlash) &&
               !kommtInVorrat(efx::PrimitiveType::Sound) && !kommtInVorrat(efx::PrimitiveType::Decal) &&
               !kommtInVorrat(efx::PrimitiveType::FxRunner) && !kommtInVorrat(efx::PrimitiveType::CameraShake));

    // --- FX_GetValidEffect: voll -> Platz 0 raeumen, das naechste neue raeumt das vorige neue ---------------------------------
    {
        const auto e = effekt("Particle\n{\n  count 6\n  life 100\n}\n");
        EffektVorrat v;
        v.einrichten({einmal(e.get(), 0.0, 1)}, welt(), plaetze(4));
        v.bis(0.0);
        const int q = v.quelle(1);
        expect("6 Teilchen, 4 Plaetze: 4 im Vorrat, 2 geraeumt", v.zahlen().aktiv == 4 && v.zahlen().geraeumt == 2 && v.lebendVon(q) == 4);
        expect("geraeumt sind das erste (Platz 0) und das fuenfte (es stand auf Platz 0, als das sechste kam)",
               v.teilchenGestrichen(q, 0.0, 0) && v.teilchenGestrichen(q, 0.0, 4) && !v.teilchenGestrichen(q, 0.0, 1) &&
                   !v.teilchenGestrichen(q, 0.0, 2) && !v.teilchenGestrichen(q, 0.0, 3) && !v.teilchenGestrichen(q, 0.0, 5));
        expect("Plaetze: das sechste auf 0, das zweite bis vierte auf 1 bis 3",
               v.platzVon(q, 0.0, 5) == 0 && v.platzVon(q, 0.0, 1) == 1 && v.platzVon(q, 0.0, 2) == 2 && v.platzVon(q, 0.0, 3) == 3 &&
                   v.platzVon(q, 0.0, 0) == -1 && v.platzVon(q, 0.0, 4) == -1);
        expect("das Bild zaehlt als voll", v.zahlen().vollImLetztenBild && v.zahlen().bilderVoll == 1);
    }

    // --- geraeumt wird Platz 0, nicht der aelteste: steht dort das juengste, trifft es das juengste ------------------------------
    {
        const auto a = effekt("Particle\n{\n  count 1\n  life 10\n}\nParticle\n{\n  count 2\n  life 1000\n}\n");
        const auto b = effekt("Particle\n{\n  count 1\n  life 1000\n}\n");
        const auto c = effekt("Particle\n{\n  count 1\n  life 1000\n}\n");
        EffektVorrat v;
        v.einrichten({einmal(a.get(), 0.0, 1), einmal(b.get(), 24.0, 2), einmal(c.get(), 32.0, 3)}, welt(), plaetze(3));
        v.bis(24.0);
        const bool bAufNull = v.platzVon(v.quelle(2), 24.0, 0) == 0;
        v.bis(32.0);
        expect("das kurzlebige auf Platz 0 stirbt bei 16 ms, das naechste neue (24 ms) kommt dorthin; das bei 32 ms raeumt es - "
               "die beiden aelteren (life 1000 seit 0 ms) bleiben",
               bAufNull && v.teilchenGestrichen(v.quelle(2), 24.0, 0) && !v.teilchenGestrichen(v.quelle(1), 0.0, 1) &&
                   !v.teilchenGestrichen(v.quelle(1), 0.0, 2) && v.platzVon(v.quelle(3), 32.0, 0) == 0);
    }

    // --- FX_Add: frei, wenn mTime > mKillTime; nextValidEffect = der zuletzt freigegebene Platz --------------------------------
    {
        const auto a = effekt("Particle\n{\n  count 3\n  life 100\n}\n");
        const auto b = effekt("Particle\n{\n  count 1\n}\n");
        EffektVorrat v;
        v.einrichten({einmal(a.get(), 0.0, 1), einmal(b.get(), 200.0, 2)}, welt(), plaetze(3));
        v.bis(96.0);
        const int n96 = v.zahlen().aktiv;
        v.bis(104.0);
        expect("life 100: bei 96 ms noch alle drei, bei 104 ms (erstes Bild mit mTime > mKillTime) frei", n96 == 3 && v.zahlen().aktiv == 0);
        v.bis(200.0);
        expect("das naechste neue kommt auf den zuletzt freigegebenen Platz 2, nicht auf Platz 0", v.platzVon(v.quelle(2), 200.0, 0) == 2);
        expect("ohne vollen Vorrat ist nichts gestrichen", v.zahlen().geraeumt == 0 && !v.teilchenGestrichen(v.quelle(1), 0.0, 0));
    }

    // --- Reihenfolge: neue Primitive entstehen VOR dem Freigeben desselben Bilds ------------------------------------------------
    {
        const auto a = effekt("Particle\n{\n  count 2\n  life 1\n}\n");
        const auto b = effekt("Particle\n{\n  count 1\n}\n");
        EffektVorrat v;
        v.einrichten({einmal(a.get(), 0.0, 1), einmal(b.get(), 8.0, 2)}, welt(), plaetze(2));
        v.bis(8.0);
        expect("life 1 ist bei 8 ms abgelaufen, aber das neue Teilchen kommt vor FX_Add: Platz 0 wird geraeumt",
               v.teilchenGestrichen(v.quelle(1), 0.0, 0) && !v.teilchenGestrichen(v.quelle(1), 0.0, 1) && v.zahlen().geraeumt == 1 &&
                   v.platzVon(v.quelle(2), 8.0, 0) == 0 && v.zahlen().aktiv == 1);
    }

    // --- Zeitplan: verzoegerte vorn eingereiht (push_front), von vorn angelegt ------------------------------------------------
    {
        const auto a = effekt("Particle\n{\n  count 3\n  life 1000\n  delay 50\n}\n");
        EffektVorrat v;
        v.einrichten({einmal(a.get(), 0.0, 1)}, welt(), plaetze(2));
        v.bis(48.0);
        const int vorher = v.zahlen().aktiv;
        v.bis(56.0);
        const int q = v.quelle(1);
        expect("delay 50: bei 48 ms nichts, im Bild 56 ms angelegt (mStartTime <= mTime)", vorher == 0 && v.zahlen().angelegt == 3);
        expect("zuletzt geplant zuerst: das dritte auf Platz 0, das zweite auf 1, das erste raeumt das dritte",
               v.teilchenGestrichen(q, 0.0, 2) && v.platzVon(q, 0.0, 0) == 0 && v.platzVon(q, 0.0, 1) == 1);
    }

    // --- PVS: ein Laeufer spielt nur im Schnappschuss ---------------------------------------------------------------------------
    // (life 1000: die Teilchen der Durchgaenge leben bei 1000 ms noch - was zur Zeit nicht mehr lebt, vergisst der Zwischenstand)
    {
        const auto e = effekt("Particle\n{\n  count 1\n  life 1000\n}\n");
        VorratWelt w;
        w.auge = [](double ms, float a[3]) {
            a[0] = ms < 500.0 ? -1.0F : 1.0F;
            a[1] = 0.0F;
            a[2] = 0.0F;
        };
        w.imSchnappschuss = [](const float auge[3], const float*, const float*, double) { return auge[0] < 0.0F; };
        EffektVorrat v;
        VorratQuelle schuss = wiederholt(e.get(), 200.0F, 2);
        schuss.laeufer = false;
        v.einrichten({wiederholt(e.get(), 200.0F, 1), schuss}, w, plaetze(100));
        v.bis(1000.0);
        const int q = v.quelle(1);
        expect("Durchgaenge 0/200/400 ms spielen, 600/800/1000 ms nicht (Auge ausserhalb)",
               !v.durchgangGestrichen(q, 0.0) && !v.durchgangGestrichen(q, 400.0) && v.durchgangGestrichen(q, 600.0) &&
                   v.durchgangGestrichen(q, 1000.0) && v.teilchenGestrichen(q, 800.0, 0) && v.zahlen().ausserhalb == 3);
        expect("was kein fx_runner ist, spielt immer", !v.durchgangGestrichen(v.quelle(2), 800.0) && !v.teilchenGestrichen(v.quelle(2), 800.0, 0));
        VorratEinstellung ohne = plaetze(100);
        ohne.pvs = false;
        EffektVorrat v2;
        v2.einrichten({wiederholt(e.get(), 200.0F, 1)}, w, ohne);
        v2.bis(1000.0);
        expect("pvs aus: alle Durchgaenge spielen", !v2.durchgangGestrichen(v2.quelle(1), 800.0) && v2.zahlen().ausserhalb == 0);
        // Ausduennen an den Zwischenstaenden: ein Durchgang, dessen Teilchen alle tot sind, wird vergessen - ausser im Nachlauf
        const auto kurz = effekt("Particle\n{\n  count 1\n  life 100\n}\n");
        EffektVorrat v3;
        v3.einrichten({wiederholt(kurz.get(), 200.0F, 1)}, w, plaetze(100));
        v3.bis(2000.0);
        VorratEinstellung lang = plaetze(100);
        lang.nachlaufMs = 5000.0;
        EffektVorrat v4;
        v4.einrichten({wiederholt(kurz.get(), 200.0F, 1)}, w, lang);
        v4.bis(2000.0);
        expect("tot und vorbei: vergessen (die Vorschau zeichnet es ohnehin nicht); mit Nachlauf 5 s noch gemerkt",
               !v3.durchgangGestrichen(v3.quelle(1), 600.0) && v3.durchgangGestrichen(v3.quelle(1), 2000.0) &&
                   v4.durchgangGestrichen(v4.quelle(1), 600.0));
    }

    // --- PVS ueber die Sichttabelle der Karte (kastenImSnapshot): zwei Raeume, keiner sieht den anderen ---------------------
    {
        BspGeometry g;
        BspGeometry::Plane ebene;
        ebene.normal[0] = 1.0F;
        g.planes.push_back(ebene);
        BspGeometry::Node knoten;
        knoten.plane = 0;
        knoten.children[0] = -1;   // vorn (x > 0): Blatt 0
        knoten.children[1] = -2;   // hinten: Blatt 1
        for (int k = 0; k < 3; ++k) {
            knoten.mins[k] = -4096.0F;
            knoten.maxs[k] = 4096.0F;
        }
        g.nodes.push_back(knoten);
        BspGeometry::Leaf vorn;
        vorn.cluster = 0;
        vorn.area = 0;
        BspGeometry::Leaf hinten;
        hinten.cluster = 1;
        hinten.area = 0;
        g.leafs = {vorn, hinten};
        g.numClusters = 2;
        g.clusterBytes = 1;
        g.vis = {0x01, 0x02};   // Cluster 0 sieht nur 0, Cluster 1 nur 1
        const auto e = effekt("Particle\n{\n  count 1\n  life 1000\n}\n");
        VorratWelt w = welt(100.0F);
        w.imSchnappschuss = vorratSichtDerKarte(g, nullptr);
        EffektVorrat v;
        v.einrichten({wiederholt(e.get(), 200.0F, 1, 300.0F), wiederholt(e.get(), 200.0F, 2, -300.0F)}, w, plaetze(100));
        v.bis(400.0);
        expect("Sichttabelle: der Laeufer im Raum des Auges spielt, der im anderen Raum nicht",
               !v.durchgangGestrichen(v.quelle(1), 400.0) && v.durchgangGestrichen(v.quelle(2), 400.0) && v.lebendVon(v.quelle(1)) == 3 &&
                   v.lebendVon(v.quelle(2)) == 0 && v.zahlen().ausserhalb == 3);
    }

    // --- cullrange: eine Gruppe entsteht nicht, wenn der Effekt weiter vom Auge startet --------------------------------------
    {
        const auto e = effekt("Particle\n{\n  life 500\n  cullrange 100\n}\nParticle\n{\n  life 500\n}\n");
        for (const float x : {150.0F, 50.0F}) {
            EffektVorrat v;
            v.einrichten({einmal(e.get(), 0.0, 1)}, welt(x), plaetze(10));
            v.bis(0.0);
            const int q = v.quelle(1);
            if (x > 100.0F) {
                expect("Auge 150 weg: die Gruppe mit cullrange 100 fehlt, die andere nicht",
                       v.teilchenGestrichen(q, 0.0, 0) && !v.teilchenGestrichen(q, 0.0, 1) && v.zahlen().weggeschnitten == 1 && v.zahlen().aktiv == 1);
            } else {
                expect("Auge 50 weg: beide", !v.teilchenGestrichen(q, 0.0, 0) && !v.teilchenGestrichen(q, 0.0, 1) && v.zahlen().aktiv == 2);
            }
        }
        VorratEinstellung ohne = plaetze(10);
        ohne.cullrange = false;
        EffektVorrat v;
        v.einrichten({einmal(e.get(), 0.0, 1)}, welt(150.0F), ohne);
        v.bis(0.0);
        expect("cullrange aus: beide", v.zahlen().aktiv == 2 && v.zahlen().weggeschnitten == 0);
        // auch was nicht in den Vorrat kommt (hier ein Klang), laesst PlayEffect nach cullrange weg
        const auto k = effekt("Sound\n{\n  cullrange 100\n  sounds\n  [\n    sound/x.wav\n  ]\n}\nParticle\n{\n  life 500\n}\n");
        EffektVorrat vk;
        vk.einrichten({einmal(k.get(), 0.0, 1)}, welt(150.0F), plaetze(10));
        vk.bis(0.0);
        expect("ein Klang mit cullrange 100, Auge 150 weg: gestrichen, aber nicht im Vorrat gezaehlt",
               vk.teilchenGestrichen(vk.quelle(1), 0.0, 0) && !vk.teilchenGestrichen(vk.quelle(1), 0.0, 1) && vk.zahlen().aktiv == 1 &&
                   vk.zahlen().weggeschnitten == 1);
    }

    // --- Zwischenstaende: zurueckspringen ergibt dasselbe wie frisch gerechnet ------------------------------------------------
    {
        const auto e = effekt("Particle\n{\n  count 6\n  life 1000\n  delay 0 150\n}\n");
        const auto lauf = [&](EffektVorrat& v) { v.einrichten({wiederholt(e.get(), 200.0F, 1), wiederholt(e.get(), 200.0F, 2, 10.0F)}, welt(), plaetze(10)); };
        EffektVorrat v;
        lauf(v);
        v.bis(5000.0);
        const std::vector<char> a5 = gestrichen(v, v.quelle(1), 26, 200.0F, 6);
        const VorratZahlen z5 = v.zahlen();
        const std::size_t vorZurueck = v.nachgerechnet();
        v.bis(2300.0);
        const std::size_t zurueck = v.nachgerechnet() - vorZurueck;
        EffektVorrat frisch;
        lauf(frisch);
        frisch.bis(2300.0);
        expect("es gibt Zwischenstaende je Sekunde", v.zwischenstaende() >= 5U);
        expect("zurueck auf 2300 ms: hoechstens 300 ms nachgerechnet (Zwischenstand 2000 ms)", zurueck <= 300U / 8U + 1U);
        expect("zurueck auf 2300 ms = frisch bis 2300 ms (gestrichen, im Vorrat, geraeumt)",
               gestrichen(v, v.quelle(1), 26, 200.0F, 6) == gestrichen(frisch, frisch.quelle(1), 26, 200.0F, 6) &&
                   v.zahlen().aktiv == frisch.zahlen().aktiv && v.zahlen().geraeumt == frisch.zahlen().geraeumt && v.zahlen().geraeumt > 0U);
        v.bis(5000.0);
        expect("wieder vor auf 5000 ms = wie beim ersten Mal", gestrichen(v, v.quelle(1), 26, 200.0F, 6) == a5 && v.zahlen().aktiv == z5.aktiv &&
                                                                   v.zahlen().geraeumt == z5.geraeumt && v.zahlen().angelegt == z5.angelegt);
        v.bis(-1.0);
        expect("vor den Anfang: leer", v.zahlen().aktiv == 0 && v.zahlen().angelegt == 0);
    }

    // --- anfangMs: Ansichten mit Wanduhr spielen erst ab einer spaeten Zeit nach ------------------------------------------------
    {
        const auto e = effekt("Particle\n{\n  count 6\n  life 100\n}\n");
        VorratEinstellung spaet = plaetze(4);
        spaet.anfangMs = 5000.0;
        EffektVorrat v;
        v.einrichten({wiederholt(e.get(), 200.0F, 1)}, welt(), spaet);
        v.bis(5000.0);
        const int q = v.quelle(1);
        expect("anfangMs 5000: ein Bild gerechnet, die Durchgaenge davor unbekannt (nicht gestrichen), der bei 5000 ms wie im Spiel",
               v.nachgerechnet() == 1U && !v.teilchenGestrichen(q, 4800.0, 0) && v.teilchenGestrichen(q, 5000.0, 0) &&
                   v.teilchenGestrichen(q, 5000.0, 4) && !v.teilchenGestrichen(q, 5000.0, 5) && v.zahlen().aktiv == 4);
        v.bis(100.0);
        expect("vor anfangMs: leer", v.zahlen().aktiv == 0 && v.zahlen().angelegt == 0);
    }

    // --- Quellen, die unterwegs entstehen (Schuesse) ---------------------------------------------------------------------------
    {
        const auto e = effekt("Particle\n{\n  count 4\n  life 300\n}\n");
        VorratWelt w = welt();
        w.neueQuellen = [&e](double von, double bis, std::vector<VorratQuelle>& neu) {
            for (int k = 0; k < 20; ++k) {
                const double s = 100.0 * k;
                if (s >= von && s < bis) { neu.push_back(einmal(e.get(), s, 1000U + static_cast<std::uint64_t>(k))); }
            }
            // doppelt gemeldet zaehlt einmal
            if (von <= 0.0 && bis > 0.0) { neu.push_back(einmal(e.get(), 0.0, 1000U)); }
        };
        EffektVorrat v;
        v.einrichten({}, w, plaetze(6));
        v.bis(1000.0);
        const std::size_t bei1000 = v.quellen();
        const VorratZahlen z = v.zahlen();
        v.bis(150.0);
        const std::size_t bei150 = v.quellen();
        v.bis(1000.0);
        expect("Schuesse 0, 100 .. 1000 ms: 11 Quellen (eine doppelt gemeldet); zurueck auf 150 ms: 2; wieder vor: 11 und dieselben Zahlen",
               bei1000 == 11U && bei150 == 2U && v.quellen() == 11U && v.zahlen().geraeumt == z.geraeumt && v.zahlen().angelegt == z.angelegt);
        expect("jeder Schuss legt seine 4 Teilchen an, 6 Plaetze: es wird geraeumt", v.quelle(1005U) >= 0 && v.zahlen().angelegt == 44U && v.zahlen().geraeumt > 0U);
    }

    // --- Gleiches Bild: streicht die Buchhaltung nichts, ist kein Teilchen gestrichen --------------------------------------------
    {
        const auto e = effekt(
            "Particle\n{\n  count 3 5\n  life 500 900\n  delay 0 150\n}\nTail\n{\n  count 1 2\n  life 300 400\n  delay 0 200\n}\n"
            "Sound\n{\n  sounds\n  [\n    sound/x.wav\n  ]\n}\n");
        std::vector<VorratQuelle> ls;
        for (int i = 0; i < 20; ++i) { ls.push_back(wiederholt(e.get(), 200.0F, 1U + static_cast<std::uint64_t>(i), static_cast<float>(i) * 40.0F)); }
        EffektVorrat v;
        v.einrichten(ls, welt(), plaetze(kEffektVorratSp));
        v.bis(10000.0);
        bool irgendeins = false;
        for (int i = 0; i < 20; ++i) {
            for (const char g : gestrichen(v, v.quelle(1U + static_cast<std::uint64_t>(i)), 51, 200.0F, 9)) { irgendeins = irgendeins || g != 0; }
        }
        expect("20 Laeufer weit unter 1200, ohne PVS und cullrange: nichts gestrichen, nichts geraeumt",
               !irgendeins && v.zahlen().geraeumt == 0 && v.zahlen().aktiv > 0 && v.zahlen().aktiv < kEffektVorratSp);
        EffektVorrat eng;
        eng.einrichten(ls, welt(), plaetze(50));
        eng.bis(10000.0);
        expect("dieselben mit 50 Plaetzen: der Vorrat ist voll, es wird geraeumt", eng.zahlen().aktiv == 50 && eng.zahlen().geraeumt > 0U);
        const auto nah = [](std::size_t a, std::size_t b) { return (a > b ? a - b : b - a) * 20U <= b; };
        int jeQuelle = 0;
        for (int i = 0; i < 20; ++i) { jeQuelle += eng.gewolltVon(eng.quelle(1U + static_cast<std::uint64_t>(i))); }
        expect("gewollt: ohne Vorrat wie mit grossem (bis 5 %), mit 50 Plaetzen ebenso viele gewollt, die Summe je Quelle stimmt",
               nah(v.zahlen().gewollt, static_cast<std::size_t>(v.zahlen().aktiv)) && nah(eng.zahlen().gewollt, v.zahlen().gewollt) &&
                   static_cast<std::size_t>(jeQuelle) == eng.zahlen().gewollt && eng.zahlen().gewollt > 50U);
        // dieselbe Lebensdauer wie die Vorschau: ein Teilchen, das die Buchhaltung angelegt hat, lebt bis Geburt + (int)life
        const VorratQuelle& q0 = v.quelleBei(v.quelle(1));
        const float life0 = effektLebensdauer(e->primitives[0], effektTeilchenSamen(q0.inst, 0.0, 0));
        expect("Lebensdauer aus effektLebensdauer (dieselbe wie buildEffectMesh)", life0 >= 500.0F && life0 <= 900.0F);
    }

    std::printf("%s (%d)\n", g_fails == 0 ? "alles gut" : "FEHLER", g_fails);
    return g_fails == 0 ? 0 : 1;
}
