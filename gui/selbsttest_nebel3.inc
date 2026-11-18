// selbsttest_nebel3.inc - NEBEL3: Nebel-Reste und Licht unter Movie Duels (Fortsetzung von selbsttest_nebel2.inc).
//
// Laeuft mit BHED_KARTE_NUR=nebel2 (Modus karteneditor) nach den Punkten A bis E von NEBEL2; BHED_NEBEL_NUR=<Liste mit Kommas>
// (a, b, c, d, e fuer NEBEL2; 1 ... fuer NEBEL3) faehrt nur die genannten Punkte. Eingebunden in gui/selbsttest.cpp nach
// selbsttest_nebel2.inc (braucht dessen Raum, Regelwerk-Schritte und Sollwerte). Notizen: docs/intern/NOTIZEN_nebel3_1811.md.
namespace nebel3 {

namespace ke = karteneditor;

std::array<double, 3> mittel(const std::vector<std::array<int, 3>>& p) { return nebel2::fensterMittel(p); }

// --- Punkt 1: r_gammaShaders von Movie Duels in allen drei Ansichten -----------------------------------------------------------------
// Movie Duels 9 (code/rd-vanilla): r_gammaShaders "1" (tr_init.cpp:1720); RB_GammaCorrectRender (tr_backend.cpp:1650-1727) laeuft am
// Ende jedes Bilds (RB_SwapBuffers :1749-1753): der Bildpuffer als Textur, jede Farbe ist die Koordinate in die Tabelle
// R_SetGammaCorrectionLUT (tr_image.cpp:1534-1578; selbsttest_spielgamma.inc). OpenJK kennt das nicht. Spielbild und Mission-Vorschau hatten
// den Durchgang seit rc608 (gpu::spielGammaAnwenden), das Echtzeit-Licht des Karten-Editors nicht: die Wand des Raums war dort
// 12,5 statt 10,4 hell.
//
// Gemessen an der Wand x -512 frontal aus 512 Einheiten (wie NEBEL2 B), ohne Nebel, je Regelwerk:
//   - Echtzeit-Licht: das fertige Bild gegen das Bild VOR der Tabelle (die Kopie, aus der der Durchgang liest) - Punkt fuer Punkt
//     Tabelle(vorher) unter Movie Duels; unter OpenJK gibt es keinen Durchgang
//   - Echtzeit-Licht gegen das Spielbild (dieselbe Kamera, dasselbe Fenster)
//   - Mission-Vorschau gegen das Spielbild: derselbe Wandausschnitt (die freie Kamera der Vorschau hat einen anderen Bildwinkel und
//     ein anderes Bildformat - 32 x 32 Bildpunkte um die Mitte zeigen dort ein groesseres Stueck Wand)
struct Mess1 {
    std::vector<std::array<int, 3>> echt;     // Echtzeit-Licht, fertiges Bild
    std::vector<std::array<int, 3>> vorher;   // ... vor der Tabelle; leer: kein Durchgang in diesem Bild
    std::vector<std::array<int, 3>> spiel;    // Spielbild
    std::array<double, 3> vorschau32{-1.0, -1.0, -1.0};      // Mission-Vorschau: 32 x 32 Bildpunkte um die Mitte
    std::array<double, 3> vorschauGleich{-1.0, -1.0, -1.0};  // ... derselbe Wandausschnitt wie das Fenster des Spielbilds
    int vorschauHalb = 0;
    int vorschauW = 0;
    int vorschauH = 0;
    std::shared_ptr<std::string> bsp = std::make_shared<std::string>();
};

std::vector<Schritt> punkt1() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    auto vorher = std::make_shared<int>(-1);
    const karte::Vektor3f auge(0, 0, 200);
    const karte::Vektor3f winkel(0, 180, 0);
    for (const int r : {kRegelwerkMovieDuels, kRegelwerkOpenJK}) {
        const bool md = r == kRegelwerkMovieDuels;
        const std::string rn = md ? "Movie Duels" : "OpenJK";
        const std::string kurz = md ? "md" : "oj";
        auto m = std::make_shared<Mess1>();
        add2(nebel2::regelwerk(r, vorher));
        add2(nebel2::echt("Wand ohne Nebel, Echtzeit-Licht (NEBEL3 1, " + rn + ")", {}, auge, winkel));
        add(tu("NEBEL3 1: Wand im Echtzeit-Licht messen, dazu das Bild vor der Tabelle (" + rn + ")", [m, kurz] {
            (void)nebel2::mitte("nebel3_1_echt_" + kurz);
            m->echt = nebel2::fenster();
            m->vorher.clear();
            if (void* v = kartegpu::spielGammaVorher(200)) {
                std::vector<unsigned char> px;
                int w = 0;
                int h = 0;
                int stufen = 0;
                if (kartegpu::texturLesen(v, 0, px, w, h, stufen)) { m->vorher = nebel2::fensterAus(px, w, h, 16); }
            }
        }));
        add2(nebel2::gebaut("Wand ohne Nebel (NEBEL3 1, " + rn + ")", {}, auge, winkel));
        add(tu("NEBEL3 1: Wand im Spielbild messen (" + rn + ")", [m, kurz] {
            (void)nebel2::mitte("nebel3_1_spiel_" + kurz);
            m->spiel = nebel2::fenster();
            *m->bsp = nebel2::schnellBsp();
        }));
        add2(nebel2::vorschauBild("Wand ohne Nebel, NEBEL3 1, " + rn, m->bsp, auge, winkel, [m](const std::vector<std::uint8_t>& px, int w, int h) {
            // Das Fenster des Spielbilds: 32 Bildpunkte bei 1920 Breite und 90 Grad ueber die laengere Seite (alsSpielKamera) - Brennweite
            // 960 Bildpunkte. Die Vorschau: Brennweite (h / 2) / tan(fovY / 2) (app_view3d.cpp, project).
            const double brennweite = static_cast<double>(h) * 0.5 / std::tan(static_cast<double>(g_app->cam.fovY) * 3.14159265358979 / 360.0);
            m->vorschauHalb = std::max(1, static_cast<int>(std::lround(16.0 * brennweite / 960.0)));
            m->vorschauW = w;
            m->vorschauH = h;
            m->vorschau32 = mittel(nebel2::fensterAus(px, w, h, 16));
            m->vorschauGleich = mittel(nebel2::fensterAus(px, w, h, m->vorschauHalb));
        }, "nebel3_1_vorschau_" + kurz));
        add(tu("NEBEL3 1: zurueck in den Karten-Editor (" + rn + ")", [] { g_app->leftMode = 3; }));
        if (md) {
            add(pruefe("NEBEL3 1: Echtzeit-Licht unter Movie Duels - das Bild geht durch die Tabelle von r_gammaShaders (RB_GammaCorrectRender), Punkt fuer Punkt",
                       [m] {
                const bool lief = !m->vorher.empty() && m->vorher.size() == m->echt.size();
                const std::vector<std::array<int, 3>>& roh = lief ? m->vorher : m->echt;   // ohne Durchgang ist das Bild das rohe
                std::vector<std::array<int, 3>> soll = roh;
                double summe = 0.0;
                int groesste = 0;
                for (std::size_t i = 0; i < roh.size(); ++i) {
                    for (std::size_t c = 0; c < 3; ++c) {
                        soll[i][c] = spielgamma::byte(roh[i][c]);
                        const int d = std::abs(m->echt[i][c] - soll[i][c]);
                        summe += d;
                        groesste = std::max(groesste, d);
                    }
                }
                const double mittelAbw = roh.empty() ? -1.0 : summe / static_cast<double>(roh.size() * 3U);
                diag::detail("Knopftest: NEBEL3 1 Echtzeit-Licht Movie Duels - Durchgang " + std::string(lief ? "ja" : "NEIN") + ", vor der Tabelle " +
                             stufe9d::farbText(mittel(roh)) + ", Tabelle davon " + stufe9d::farbText(mittel(soll)) + ", fertiges Bild " +
                             stufe9d::farbText(mittel(m->echt)) + ", Abweichung je Bildpunkt im Mittel " + std::to_string(mittelAbw) + ", groesste " +
                             std::to_string(groesste));
                return lief && mittelAbw >= 0.0 && mittelAbw <= 0.25 && groesste <= 1;
            }));
        } else {
            add(pruefe("NEBEL3 1: Echtzeit-Licht unter OpenJK - kein Durchgang (r_gammaShaders gibt es nur in Movie Duels)", [m] {
                diag::detail("Knopftest: NEBEL3 1 Echtzeit-Licht OpenJK - Durchgang " + std::string(m->vorher.empty() ? "nein" : "JA") + ", Bild " +
                             stufe9d::farbText(mittel(m->echt)));
                return !m->echt.empty() && m->vorher.empty();
            }));
        }
        add(pruefe("NEBEL3 1: Wand ohne Nebel unter " + rn + " - Echtzeit-Licht so hell wie das Spielbild", [m, rn] {
            const std::array<double, 3> e = mittel(m->echt);
            const std::array<double, 3> g = mittel(m->spiel);
            const double a = nebel2::abweichung(e, g);
            diag::detail("Knopftest: NEBEL3 1 " + rn + " - Echtzeit-Licht " + stufe9d::farbText(e) + ", Spielbild " + stufe9d::farbText(g) + ", Abweichung " +
                         std::to_string(a));
            return e[0] >= 0.0 && g[0] >= 0.0 && a <= 1.0;
        }));
        add(pruefe("NEBEL3 1: Wand ohne Nebel unter " + rn + " - Mission-Vorschau im selben Wandausschnitt so hell wie das Spielbild", [m, rn] {
            const std::array<double, 3> g = mittel(m->spiel);
            const double a = nebel2::abweichung(m->vorschauGleich, g);
            diag::detail("Knopftest: NEBEL3 1 " + rn + " - Mission-Vorschau " + std::to_string(m->vorschauW) + " x " + std::to_string(m->vorschauH) +
                         ": derselbe Wandausschnitt (" + std::to_string(2 * m->vorschauHalb) + " Bildpunkte) " + stufe9d::farbText(m->vorschauGleich) +
                         ", 32 Bildpunkte " + stufe9d::farbText(m->vorschau32) + ", Spielbild " + stufe9d::farbText(g) + ", Abweichung " + std::to_string(a));
            return m->vorschauGleich[0] >= 0.0 && g[0] >= 0.0 && a <= 1.0;
        }));
    }
    add2(nebel2::regelwerkZurueck(vorher, "NEBEL3 1"));
    return s;
}

// Die Punkte von NEBEL3 (will: der Filter BHED_NEBEL_NUR)
std::vector<Schritt> punkte(const std::function<bool(const char*)>& will) {
    std::vector<Schritt> s;
    if (will("1")) {
        for (Schritt& x : punkt1()) { s.push_back(std::move(x)); }
    }
    return s;
}

}  // namespace nebel3
