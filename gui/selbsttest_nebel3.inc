// selbsttest_nebel3.inc - NEBEL3: Nebel-Reste und Licht unter Movie Duels (Fortsetzung von selbsttest_nebel2.inc).
//
// Laeuft mit BHED_KARTE_NUR=nebel2 (Modus karteneditor) nach den Punkten A bis E von NEBEL2; BHED_NEBEL_NUR=<Liste mit Kommas>
// (a, b, c, d, e fuer NEBEL2; 1 ... fuer NEBEL3) faehrt nur die genannten Punkte. Eingebunden in gui/selbsttest.cpp nach
// selbsttest_nebel2.inc (braucht dessen Raum, Regelwerk-Schritte und Sollwerte). Notizen: docs/intern/NOTIZEN_nebel3_1811.md.
namespace nebel3 {

namespace ke = karteneditor;

std::array<double, 3> mittel(const std::vector<std::array<int, 3>>& p) { return nebel2::fensterMittel(p); }

// Punkt 3: ein Effekt mit EINEM ruhenden Teilchen (Groesse 60, Farbe 0.25, lebt 100 s) und sein Shader (ein weisses Bild,
// GL_ONE GL_ONE, rgbGen vertex) - ins .pk3 des Tests (nebel2::quelleSchreiben)
constexpr const char* kFunke = "nebel3_funke";
void quelleDazu(std::vector<Pk3Datei>& pk3) {
    pk3.push_back({"effects/nebel3_funke.efx",
                   "Particle\n{\n\tlife\t100000\n\n\trgb\n\t{\n\t\tstart\t0.25 0.25 0.25\n\t}\n\n\tsize\n\t{\n\t\tstart\t60\n\t}\n\n"
                   "\tshaders\n\t[\n\t\tgfx/nebel3/weiss\n\t]\n}\n"});
    pk3.push_back({"shaders/nebel3.shader",
                   "gfx/nebel3/weiss\n{\n\tnopicmip\n\tnomipmaps\n\t{\n\t\tmap textures/nebel2/weiss\n\t\tblendFunc GL_ONE GL_ONE\n"
                   "\t\trgbGen vertex\n\t}\n}\n"});
    // Punkt 2: drei Figuren - das Modell stormtrooper (assets1.pk3 von Jedi Academy, auch unter Movie Duels dasselbe) mit einer
    // eigenen Haut (customSkin), die jeder Flaeche EINEN Shader des Tests gibt:
    //   a  eine deckende Stufe, rgbGen const 0.5
    //   b  dieselbe, darueber eine multiplizierende Stufe (GL_DST_COLOR GL_ZERO, rgbGen const 0.25 = 63, depthFunc equal - mit
    //      anderen Zustandsbits als die erste, sonst legt CollapseMultitexture beide zusammen, tr_shader.cpp:2567-2571 OpenJK). Kein
    //      graues Bild: mit Texturkompression wird aus 64 im Bild 66 65 66.
    //   c  eine gemischte Stufe (GL_ONE GL_ONE, rgbGen const 0.2 = 51): kein fogPass, adjustColorsForFog
    pk3.push_back({"shaders/nebel3_figur.shader",
                   "models/nebel3/figur_a\n{\n\t{\n\t\tmap textures/nebel2/weiss\n\t\trgbGen const ( 0.5 0.5 0.5 )\n\t}\n}\n\n"
                   "models/nebel3/figur_b\n{\n\t{\n\t\tmap textures/nebel2/weiss\n\t\trgbGen const ( 0.5 0.5 0.5 )\n\t}\n"
                   "\t{\n\t\tmap textures/nebel2/weiss\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t\tdepthFunc equal\n"
                   "\t\trgbGen const ( 0.25 0.25 0.25 )\n\t}\n}\n\n"
                   "models/nebel3/figur_c\n{\n\t{\n\t\tmap textures/nebel2/weiss\n\t\tblendFunc GL_ONE GL_ONE\n"
                   "\t\trgbGen const ( 0.2 0.2 0.2 )\n\t}\n}\n"});
    std::string npc;
    for (const char x : {'a', 'b', 'c'}) {
        npc += std::string("nebel3_figur_") + x + "\n{\n\tplayerModel\tstormtrooper\n\tcustomSkin\tnebel3" + x + "\n\tweapon\tWP_NONE\n}\n\n";
        // die Flaechen des Modells (model_default.skin); Kappen und der Schulterschutz aus
        std::string haut;
        for (const char* f : {"hips", "hips_body", "l_leg", "l_leg_knee", "r_leg", "r_leg_knee", "torso", "torso_armor_neck_augment", "head", "l_arm",
                              "l_arm_sleeve", "l_hand", "l_hand_plate", "l_arm_shoulder", "r_arm", "r_arm_shoulder", "r_arm_sleeve", "r_hand",
                              "r_hand_plate", "torso_body_neck_augment", "torso_body"}) {
            haut += std::string(f) + ",models/nebel3/figur_" + x + ".tga\n";
        }
        for (const char* f : {"torso_pauldron", "l_arm_cap_torso_off", "l_hand_cap_l_arm_off", "l_arm_cap_l_hand_off", "r_arm_cap_torso_off",
                              "r_hand_cap_r_arm_off", "r_arm_cap_r_hand_off", "torso_cap_hips_off", "torso_cap_head_off", "torso_cap_r_arm_off",
                              "torso_cap_l_arm_off", "hips_cap_l_leg_off", "hips_cap_r_leg_off"}) {
            haut += std::string(f) + ",*off\n";
        }
        pk3.push_back({std::string("models/players/stormtrooper/model_nebel3") + x + ".skin", haut});
    }
    pk3.push_back({"ext_data/npcs/nebel3.npc", npc});
}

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

// --- Gemeinsam fuer die Punkte 4 und 5: dieselbe Karte in den drei Ansichten ----------------------------------------------------------
// Das Fenster um die Bildmitte (32 x 32) im Echtzeit-Licht und im Spielbild, in der Mission-Vorschau derselbe Wandausschnitt nicht -
// dort zaehlt nur das Verhaeltnis ohne/mit Nebel im selben Bild.
struct Drei {
    std::vector<std::array<int, 3>> echt;
    std::vector<std::array<int, 3>> spiel;
    std::vector<std::array<int, 3>> vorschau;
    std::size_t nebelDurchgaenge = 0;   // Punkt 4: RB_FogPass als eigener Durchgang im Bild des Echtzeit-Lichts
    std::shared_ptr<std::string> bsp = std::make_shared<std::string>();
};

std::vector<Schritt> dreiMessen(const std::string& was, const std::string& foto, const std::vector<nebel2::Kasten>& kaesten, const karte::Vektor3f& auge,
                                const karte::Vektor3f& winkel, const std::string& global, const std::shared_ptr<Drei>& m, bool mitVorschau) {
    std::vector<Schritt> s;
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    add2(nebel2::echt(was + ", Echtzeit-Licht", kaesten, auge, winkel, global));
    s.push_back(tu("NEBEL3: " + was + " - Echtzeit-Licht messen", [m, foto] {
        (void)nebel2::mitte(foto + "_echt");
        m->echt = nebel2::fenster();
        m->nebelDurchgaenge = ke::editor().echtLicht.nebelDurchgaenge;
    }));
    add2(nebel2::gebaut(was, kaesten, auge, winkel, global));
    s.push_back(tu("NEBEL3: " + was + " - Spielbild messen", [m, foto] {
        (void)nebel2::mitte(foto + "_spiel");
        m->spiel = nebel2::fenster();
        *m->bsp = nebel2::schnellBsp();
    }));
    if (mitVorschau) {
        add2(nebel2::vorschauBild(was, m->bsp, auge, winkel, [m](const std::vector<std::uint8_t>& px, int w, int h) { m->vorschau = nebel2::fensterAus(px, w, h, 16); },
                                  foto + "_vorschau"));
        s.push_back(tu("NEBEL3: " + was + " - zurueck in den Karten-Editor", [] { g_app->leftMode = 3; }));
    }
    return s;
}

// Das Alpha eines Nebels aus zwei Messungen derselben Stelle: mit = ohne + (Nebelfarbe - ohne) * a, ueber den Kanal mit dem groessten
// Abstand zur Nebelfarbe; unter Movie Duels vor der Tabelle von r_gammaShaders (spielgamma::roh)
double nebelAlphaAus(const std::array<double, 3>& ohne, const std::array<double, 3>& mit, const float farbe[3]) {
    double best = 0.0;
    double a = 0.0;
    for (std::size_t c = 0; c < 3; ++c) {
        const double f = 255.0 * static_cast<double>(farbe[c]);
        const double o = spielgamma::roh(ohne[c]);
        const double d = f - o;
        if (std::fabs(d) > best) {
            best = std::fabs(d);
            a = (spielgamma::roh(mit[c]) - o) / d;
        }
    }
    return a;
}

// --- Punkt 2: Figuren im globalen Nebel ------------------------------------------------------------------------------------------------
// OpenJK (r_drawfog 2): im globalen Nebel bekommt jede Stufe eines Shaders mit fogPass den GL-Nebel (RB_IterateStagesGeneric,
// tr_shade.cpp:1798-1864), die Nebelfarbe je Stufe nach mGLFogColorOverride (:1928-1943; FinishShader tr_shader.cpp:3184-3229:
// GL_DST_COLOR GL_ZERO ohne Lightmap schwarz); einen RB_FogPass gibt es dort nicht (:2150). Bisher lag der GL-Nebel als EIN Durchgang
// ueber der fertigen Figur - richtig nur fuer eine deckende Stufe und additive weitere.
// Ein gemischter Shader (erste Stufe gemischt) hat keinen fogPass; seine Stufen rechnen adjustColorsForFog (ComputeColors
// :1628-1650): GL_ONE GL_ONE die Farbe mal 1 - R_FogFactor, als Byte abgeschnitten (RB_CalcModulateColorsByFog,
// tr_shade_calc.cpp:743-760). Bisher blieb eine solche Figur im globalen Nebel ohne Nebel.
//
// Die Figur (NPC_spawner, Ursprung -150 0 24, Blick zur Kamera) in der Mission-Vorschau, das Auge -30 0 38 auf ihre Brust; gemessen
// 16 x 16 Bildpunkte um die Bildmitte. Der Raum mit dem globalen Nebel textures/fogs/bespin (Farbe 251 147 102, 768).
//   a: C = f * 127 + (1 - f) * Nebelfarbe -> f je Bildpunkt aus dem Rot (und gegen GL_EXP2 im Abstand der Brust)
//   b: Stufe 0 wie a; Stufe 1 (63 / 255, Nebelfarbe schwarz: f * 63 / 255) multipliziert: a * f * 63 / 255 je Bildpunkt
//   c: die Flaechen der Figur liegen in Lagen uebereinander (Ruestung, Koerper; 1 bis 4 je Bildpunkt). Je Bildpunkt die Zahl der
//      Lagen aus dem Raum OHNE Nebel (Beitrag / 51), im Nebel muss der Beitrag Lagen * floor(51 * (1 - R_FogFactor)) sein - im Blau
//      (Rot und Gruen laufen vor der hellen Nebelwand ueber). R_FogFactor im Abstand 111 bis 120: 51 * (1 - f) = 31,8 bis 30,8 -> 31.
// Unter Movie Duels (r_drawfog 1) bleibt die Figur beim RB_FogPass wie bisher (nicht Teil dieses Punkts).
constexpr float kFigurAbstand = 114.0F;   // das Auge bis zur Brustplatte (Ursprung 120 entfernt, die Platte ~6 davor)

// Die gebaute Karte mit einem NPC_spawner mehr: der Entity-Text (Lump 0) neu ans Ende der Datei, das Verzeichnis zeigt darauf
std::string bspMitFigur(const std::string& bsp, const std::string& typ) {
    if (bsp.size() < 16U) { return bsp; }
    std::uint32_t ofs = 0;
    std::uint32_t len = 0;
    std::memcpy(&ofs, bsp.data() + 8, 4U);
    std::memcpy(&len, bsp.data() + 12, 4U);
    if (static_cast<std::size_t>(ofs) + len > bsp.size()) { return bsp; }
    std::string ent = bsp.substr(ofs, len);
    while (!ent.empty() && ent.back() == '\0') { ent.pop_back(); }
    ent += "{\n\"classname\" \"NPC_spawner\"\n\"origin\" \"-150 0 24\"\n\"angle\" \"0\"\n\"NPC_type\" \"" + typ + "\"\n}\n";
    ent.push_back('\0');
    std::string aus = bsp;
    while (aus.size() % 4U != 0U) { aus.push_back('\0'); }
    const std::uint32_t nofs = static_cast<std::uint32_t>(aus.size());
    const std::uint32_t nlen = static_cast<std::uint32_t>(ent.size());
    aus += ent;
    std::memcpy(aus.data() + 8, &nofs, 4U);
    std::memcpy(aus.data() + 12, &nlen, 4U);
    return aus;
}

std::vector<Schritt> punkt2() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    using Fenster = std::vector<std::array<int, 3>>;
    auto vorher = std::make_shared<int>(-1);
    const karte::Vektor3f augeBau(0, 0, 200);
    const karte::Vektor3f auge(-30, 0, 38);
    const karte::Vektor3f winkel(0, 180, 0);
    const float farbe[3] = {0.984314F, 0.576471F, 0.4F};
    auto bspOhne = std::make_shared<std::string>();
    auto bspMit = std::make_shared<std::string>();
    // 0 a im Nebel, 1 b im Nebel, 2 c im Nebel, 3 ohne Figur im Nebel, 4 c ohne Nebel, 5 ohne Figur ohne Nebel
    auto m = std::make_shared<std::array<Fenster, 6>>();
    auto stufen = std::make_shared<int>(0);
    add2(nebel2::regelwerk(kRegelwerkOpenJK, vorher));
    add2(nebel2::gebaut("Raum ohne Nebel, NEBEL3 2", {}, augeBau, winkel));
    add(tu("NEBEL3 2: gebaute Karte ohne Nebel", [bspOhne] { *bspOhne = nebel2::schnellBsp(); }));
    add2(nebel2::gebaut("Raum im globalen Nebel, NEBEL3 2", {}, augeBau, winkel, "textures/fogs/bespin"));
    add(tu("NEBEL3 2: gebaute Karte im globalen Nebel", [bspMit] { *bspMit = nebel2::schnellBsp(); }));
    const auto bild = [&](std::size_t platz, const std::string& was, const std::shared_ptr<std::string>& quelle, const std::string& typ,
                          const std::string& foto) {
        auto karte = std::make_shared<std::string>();
        add(tu("NEBEL3 2: Karte mit Figur (" + was + ")", [karte, quelle, typ] { *karte = typ.empty() ? *quelle : bspMitFigur(*quelle, typ); }));
        std::function<bool()> bereit;
        if (!typ.empty()) {
            bereit = [] {
                if (gpu::figurStufenAufrufe() > 0) { return true; }
                g_app->mapDirty = true;   // weiter zeichnen, bis die Figur geladen ist
                return false;
            };
        }
        add2(nebel2::vorschauBild(was + ", NEBEL3 2", karte, auge, winkel, [m, platz, stufen](const std::vector<std::uint8_t>& px, int w, int h) {
            (*m)[platz] = nebel2::fensterAus(px, w, h, 8);
            *stufen = std::max(*stufen, gpu::figurNebelStufen());
        }, foto, bereit));
    };
    bild(0, "Figur a im globalen Nebel", bspMit, "nebel3_figur_a", "nebel3_2_a");
    bild(1, "Figur b im globalen Nebel", bspMit, "nebel3_figur_b", "nebel3_2_b");
    bild(2, "Figur c im globalen Nebel", bspMit, "nebel3_figur_c", "nebel3_2_c");
    bild(3, "ohne Figur im globalen Nebel", bspMit, "", "nebel3_2_leer");
    bild(4, "Figur c ohne Nebel", bspOhne, "nebel3_figur_c", "nebel3_2_c_ohne");
    bild(5, "ohne Figur ohne Nebel", bspOhne, "", "nebel3_2_leer_ohne");
    add(tu("NEBEL3 2: zurueck in den Karten-Editor", [] { g_app->leftMode = 3; }));
    add(pruefe("NEBEL3 2: Figur mit EINER deckenden Stufe im globalen Nebel unter OpenJK - GL_EXP2 im Abstand der Brust", [m, farbe] {
        const std::array<double, 3> a = mittel((*m)[0]);
        const std::array<double, 3> soll = nebel2::glNebelSoll({127.0, 127.0, 127.0}, farbe, 768.0F, kFigurAbstand);
        const double ab = nebel2::abweichung(soll, a);
        diag::detail("Knopftest: NEBEL3 2 a OpenJK - Figur " + stufe9d::farbText(a) + ", erwartet " + stufe9d::farbText(soll) + " (Abstand " +
                     std::to_string(kFigurAbstand) + "), Abweichung " + std::to_string(ab));
        return a[0] >= 0.0 && ab <= 2.0;
    }));
    add(pruefe("NEBEL3 2: Figur mit multiplizierender zweiter Stufe im globalen Nebel unter OpenJK - GL-Nebel je Stufe, die zweite mit "
               "schwarzer Nebelfarbe (mGLFogColorOverride)",
               [m] {
        const Fenster& a = (*m)[0];
        const Fenster& b = (*m)[1];
        if (a.empty() || a.size() != b.size()) { return false; }
        double summe = 0.0;
        double groesste = 0.0;
        double fMittel = 0.0;
        std::array<double, 3> sollMittel{};
        for (std::size_t i = 0; i < a.size(); ++i) {
            // a = f * 127 + (1 - f) * 251 im Rot (0.984314 * 255 = 251)
            const double f = std::clamp((251.0 - a[i][0]) / (251.0 - 127.0), 0.0, 1.0);
            fMittel += f / static_cast<double>(a.size());
            for (std::size_t c = 0; c < 3; ++c) {
                const double soll = std::floor(static_cast<double>(a[i][c]) * f * 63.0 / 255.0 + 0.5);
                const double d = std::fabs(soll - b[i][c]);
                summe += d;
                groesste = std::max(groesste, d);
                sollMittel[c] += soll / static_cast<double>(a.size());
            }
        }
        const double ab = summe / (3.0 * static_cast<double>(a.size()));
        diag::detail("Knopftest: NEBEL3 2 b OpenJK - Figur " + stufe9d::farbText(mittel(b)) + ", erwartet " + stufe9d::farbText(sollMittel) + " (a " +
                     stufe9d::farbText(mittel(a)) + ", f " + std::to_string(fMittel) + "), je Bildpunkt im Mittel " + std::to_string(ab) + ", groesste " +
                     std::to_string(groesste));
        return fMittel > 0.5 && fMittel < 0.98 && ab <= 1.0 && groesste <= 2.0;
    }));
    add(pruefe("NEBEL3 2: Figur mit gemischtem Shader im globalen Nebel unter OpenJK - adjustColorsForFog: je Lage die Farbe mal 1 - R_FogFactor, "
               "als Byte abgeschnitten",
               [m] {
        const Fenster& cn = (*m)[2];
        const Fenster& ln = (*m)[3];
        const Fenster& co = (*m)[4];
        const Fenster& lo = (*m)[5];
        if (cn.empty() || cn.size() != ln.size() || cn.size() != co.size() || cn.size() != lo.size()) { return false; }
        const double farbByte = std::floor(0.2 * 255.0);   // 51
        const float f = nebel2::rFogFactor(116.0F / (768.0F * 8.0F) + 1.0F / 512.0F, 31.0F / 32.0F);
        const double soll = std::floor(farbByte * static_cast<double>(1.0F - f));
        double summe = 0.0;
        double lagenSumme = 0.0;
        double groessteJeLage = 0.0;
        double beitrag = 0.0;
        int gezaehlt = 0;
        for (std::size_t i = 0; i < cn.size(); ++i) {
            if (co[i][2] > 250 || cn[i][2] > 250) { continue; }   // uebergelaufen
            const double lagen = std::floor((co[i][2] - lo[i][2]) / farbByte + 0.5);
            if (lagen < 1.0) { continue; }
            const double mit = cn[i][2] - ln[i][2];
            const double d = std::fabs(mit - lagen * soll);
            summe += d;
            lagenSumme += lagen;
            beitrag += mit;
            groessteJeLage = std::max(groessteJeLage, d / lagen);
            ++gezaehlt;
        }
        const double jeLage = lagenSumme > 0.0 ? summe / lagenSumme : -1.0;
        diag::detail("Knopftest: NEBEL3 2 c OpenJK - " + std::to_string(gezaehlt) + " von " + std::to_string(cn.size()) + " Bildpunkten, im Mittel " +
                     std::to_string(gezaehlt > 0 ? lagenSumme / gezaehlt : 0.0) + " Lagen; Beitrag je Lage im Nebel " +
                     std::to_string(lagenSumme > 0.0 ? beitrag / lagenSumme : 0.0) + ", erwartet " + std::to_string(soll) + " (ohne Nebel " +
                     std::to_string(farbByte) + ", R_FogFactor " + std::to_string(f) + "); Abweichung je Lage im Mittel " + std::to_string(jeLage) +
                     ", groesste " + std::to_string(groessteJeLage));
        return gezaehlt * 2 >= static_cast<int>(cn.size()) && jeLage >= 0.0 && jeLage <= 1.0 && groessteJeLage <= 2.0;
    }));
    add(pruefe("NEBEL3 2: die Stufen der Figur liefen mit dem Nebel", [stufen] {
        diag::detail("Knopftest: NEBEL3 2 - Stufen mit Nebel im Bild " + std::to_string(*stufen));
        return *stufen >= 1;
    }));
    add2(nebel2::regelwerkZurueck(vorher, "NEBEL3 2"));
    return s;
}

// --- Punkt 3: Effekte im Nebel ---------------------------------------------------------------------------------------------------------
// Ein Teilchen ist im Spiel ein refEntity (RT_SPRITE) mit Ursprung und Radius: R_SpriteFogNum (tr_main.cpp:1050-1094 OpenJK) gibt
// ihm den Nebel, in dessen Kasten es liegt. Sein Shader mischt (GL_ONE GL_ONE): kein RB_FogPass (fogPass nur bis
// SS_SEE_THROUGH), aber adjustColorsForFog ACFF_MODULATE_RGB (FinishShader tr_shader.cpp:3133-3160; ComputeColors
// tr_shade.cpp:1628-1650; RB_CalcModulateColorsByFog tr_shade_calc.cpp:743-760): die Farbe der Ecken mal 1 - R_FogFactor.
// Bisher bekamen Effekte keinen Nebel - das Teilchen leuchtete im Nebel voll.
// Der Funke (Groesse 60, Farbe 64) bei -300 0 64 im Nebelpinsel bespin (z 0 .. 128; der Wuerfel 4 .. 124 liegt ganz darin), das
// Auge im Nebel (0 0 64): s = 300 / (768 * 8) + 1/512, t = 31/32 an allen vier Ecken. Gemessen wird, was das Teilchen zur
// Bildmitte beitraegt (mit Funke minus ohne), ohne und mit Nebel.
std::vector<Schritt> punkt3() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const nebel2::Kasten nebelKasten{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const karte::Vektor3f auge(0, 0, 64);
    const karte::Vektor3f winkel(0, 180, 0);
    // 0 ohne Nebel ohne Funke, 1 ohne Nebel mit Funke, 2 Nebel ohne Funke, 3 Nebel mit Funke
    auto m = std::make_shared<std::array<std::shared_ptr<Drei>, 4>>();
    for (auto& x : *m) { x = std::make_shared<Drei>(); }
    auto teile = std::make_shared<std::size_t>(0);
    const auto funke = [](bool an) {
        return tu(std::string("NEBEL3 3: fx_runner mit dem Funken ") + (an ? "in die Karte" : "weg"), [an] {
            ke::editor().echtLicht.effekte = true;
            g_app->showEffects = true;
            if (!an) {
                nebel2::raumZusatz() = nullptr;
                return;
            }
            nebel2::raumZusatz() = [](karte::Karte& k, const std::shared_ptr<karte::Entitaet>&) {
                auto r = k.neueEntitaet("fx_runner", false);
                r->setzen("origin", "-300 0 64");
                r->setzen("fxFile", kFunke);
                r->setzen("delay", "100000");
                k.entitaetEinfuegen(r);
            };
        });
    };
    add(tu("NEBEL3 3: feste Zeit 5 s (der Funke ist gestartet)", [] { nebel2::testZeit() = 5.0; }));
    add(funke(false));
    add2(dreiMessen("Wand ohne Nebel, ohne Funke", "nebel3_3_ohne", {}, auge, winkel, "", (*m)[0], false));
    add2(dreiMessen("Wand im Nebelpinsel, ohne Funke", "nebel3_3_nebel", {nebelKasten}, auge, winkel, "", (*m)[2], false));
    add(funke(true));
    add2(dreiMessen("Funke ohne Nebel", "nebel3_3_funke", {}, auge, winkel, "", (*m)[1], false));
    add2(dreiMessen("Funke im Nebelpinsel", "nebel3_3_funke_nebel", {nebelKasten}, auge, winkel, "", (*m)[3], false));
    add(tu("NEBEL3 3: Abschnitte des Effektnetzes im Nebel (Echtzeit-Licht)", [teile] { *teile = ke::editor().echtLicht.effektNebelTeile; }));
    add(funke(false));
    add(tu("NEBEL3 3: feste Zeit wieder 0", [] { nebel2::testZeit() = 0.0; }));
    for (int ansicht = 0; ansicht < 2; ++ansicht) {
        const std::string an = ansicht == 0 ? "Echtzeit-Licht" : "Spielbild";
        add(pruefe("NEBEL3 3: Effekt im Nebelpinsel, " + an + " - das Teilchen blendet mit 1 - R_FogFactor seiner Ecken aus (adjustColorsForFog)",
                   [m, ansicht, an] {
            const auto wert = [&](std::size_t i) { return mittel(ansicht == 0 ? (*m)[i]->echt : (*m)[i]->spiel); };
            const std::array<double, 3> o0 = wert(0);
            const std::array<double, 3> o1 = wert(1);
            const std::array<double, 3> n0 = wert(2);
            const std::array<double, 3> n1 = wert(3);
            const float f = nebel2::rFogFactor(300.0F / (768.0F * 8.0F) + 1.0F / 512.0F, 31.0F / 32.0F);
            // die Farbe des Teilchens als Byte (0.25 -> 63), mal 1 - f als Byte (RB_CalcModulateColorsByFog), addiert
            const double farbe = std::floor(0.25 * 255.0);
            const double soll = std::floor(farbe * static_cast<double>(1.0F - f));
            double ohne = 0.0;
            double mit = 0.0;
            for (std::size_t c = 0; c < 3; ++c) {
                ohne += (spielgamma::roh(o1[c]) - spielgamma::roh(o0[c])) / 3.0;
                mit += (spielgamma::roh(n1[c]) - spielgamma::roh(n0[c])) / 3.0;
            }
            diag::detail("Knopftest: NEBEL3 3 " + an + " - Beitrag des Teilchens ohne Nebel " + std::to_string(ohne) + " (Farbe " + std::to_string(farbe) +
                         "), im Nebel " + std::to_string(mit) + ", erwartet " + std::to_string(soll) + " (R_FogFactor " + std::to_string(f) + "); Wand " +
                         stufe9d::farbText(o0) + " / " + stufe9d::farbText(n0) + ", mit Funke " + stufe9d::farbText(o1) + " / " + stufe9d::farbText(n1));
            return o0[0] >= 0.0 && n1[0] >= 0.0 && std::fabs(ohne - farbe) <= 2.0 && f > 0.2F && std::fabs(mit - soll) <= 2.0;
        }));
    }
    add(pruefe("NEBEL3 3: das Effektnetz traegt den Nebel des Teilchens (R_SpriteFogNum) - ein Abschnitt im Nebel im Echtzeit-Licht", [teile] {
        diag::detail("Knopftest: NEBEL3 3 - Abschnitte im Nebel " + std::to_string(*teile));
        return *teile >= 1;
    }));
    return s;
}

// --- Punkt 4: RB_FogPass nach ALLEN Stufen, GL-Nebel in jeder Stufe -------------------------------------------------------------------
// RB_StageIteratorGeneric (tr_shade.cpp:2080-2154 OpenJK): erst RB_IterateStagesGeneric (alle Stufen), dann RB_FogPass ueber die
// fertige Flaeche. Im Echtzeit-Licht lag der Nebel bisher in der Grundstufe, die weiteren Stufen kamen ungenebelt darueber. Mit
// r_drawfog 2 gilt im globalen Nebel der GL-Nebel fuer jede Stufe, die Farbe nach mGLFogColorOverride (:1928-1943; GL_ONE GL_ONE
// schwarz: die Stufe blendet mit f aus).
// Shader aus Jedi Academy mit Lightmap, Bild und EINER weiteren Stufe (textures/bespin/u_light04: map u_light04glow, blendFunc GL_ONE
// GL_ONE; assets1.pk3 - unter OpenJK-Regeln liest der Editor nur die Shader aus shaderlist.txt). Eine Tafel x -200 im Nebel, das Auge
// davor (0 0 64). Gemessen wird das Alpha des Nebels aus den Bildern ohne und mit Nebel: es muss das von RB_FogPass sein
// (karte::echtNebelBild) bzw. 1 - f des GL-Nebels - die weitere Stufe darin eingeschlossen.
std::vector<Schritt> punkt4() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    constexpr const char* kZwei = "textures/bespin/u_light04";
    const nebel2::Kasten nebelKasten{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const nebel2::Kasten tafel{karte::Vektor3f(-208, 0, 64), karte::Vektor3f(8, 128, 50), kZwei};
    const karte::Vektor3f auge(0, 0, 64);
    const karte::Vektor3f winkel(0, 180, 0);
    static const float farbe[3] = {0.984314F, 0.576471F, 0.4F};
    auto vorher = std::make_shared<int>(-1);
    // (a) Nebelpinsel, r_drawfog 1 (Movie Duels) - RB_FogPass: s = 200 / (768 * 8) + 1/512, t = 31/32 (Auge im Nebel)
    {
        auto ohne = std::make_shared<Drei>();
        auto mit = std::make_shared<Drei>();
        add2(nebel2::regelwerk(kRegelwerkMovieDuels, vorher));
        add2(dreiMessen("Tafel mit weiterer Stufe ohne Nebel (Movie Duels)", "nebel3_4_ohne_md", {tafel}, auge, winkel, "", ohne, false));
        add2(dreiMessen("Tafel mit weiterer Stufe im Nebelpinsel (Movie Duels)", "nebel3_4_nebel_md", {nebelKasten, tafel}, auge, winkel, "", mit, false));
        for (int ansicht = 0; ansicht < 2; ++ansicht) {
            const std::string an = ansicht == 0 ? "Echtzeit-Licht" : "Spielbild";
            add(pruefe("NEBEL3 4: Shader mit weiterer Stufe im Nebelpinsel, " + an + " - RB_FogPass nach allen Stufen (r_drawfog 1)", [ohne, mit, ansicht, an] {
                const std::array<double, 3> o = mittel(ansicht == 0 ? ohne->echt : ohne->spiel);
                const std::array<double, 3> m = mittel(ansicht == 0 ? mit->echt : mit->spiel);
                const float alpha = karte::echtNebelBild(200.0F / (768.0F * 8.0F) + 1.0F / 512.0F, 31.0F / 32.0F);
                const std::array<double, 3> soll = nebel2::nebelGemischt(o, farbe, alpha);
                const double a = nebel2::abweichung(soll, m);
                diag::detail("Knopftest: NEBEL3 4 Nebelpinsel " + an + " - ohne " + stufe9d::farbText(o) + ", mit " + stufe9d::farbText(m) + ", erwartet " +
                             stufe9d::farbText(soll) + " (Alpha " + std::to_string(alpha) + ", gemessen " + std::to_string(nebelAlphaAus(o, m, farbe)) +
                             "), Abweichung " + std::to_string(a) + (ansicht == 0 ? ", Nebeldurchgaenge " + std::to_string(mit->nebelDurchgaenge) : std::string()));
                return o[0] >= 0.0 && m[0] >= 0.0 && a <= 1.0 && (ansicht != 0 || mit->nebelDurchgaenge > 0);
            }));
        }
    }
    // (b) globaler Nebel, r_drawfog 2 (OpenJK) - GL_EXP2 je Stufe: f = exp(-(logtestExp2 / 768 * 200)^2); die weitere Stufe
    // (GL_ONE GL_ONE) mit schwarzer Nebelfarbe: zusammen f * (Bild + Stufe) + (1 - f) * Nebelfarbe
    {
        auto ohne = std::make_shared<Drei>();
        auto mit = std::make_shared<Drei>();
        add2(nebel2::regelwerk(kRegelwerkOpenJK, vorher));
        add2(dreiMessen("Tafel mit weiterer Stufe ohne Nebel (OpenJK)", "nebel3_4_ohne_oj", {tafel}, auge, winkel, "", ohne, false));
        add2(dreiMessen("Tafel mit weiterer Stufe im globalen Nebel (OpenJK)", "nebel3_4_global_oj", {tafel}, auge, winkel, "textures/fogs/bespin", mit, false));
        for (int ansicht = 0; ansicht < 2; ++ansicht) {
            const std::string an = ansicht == 0 ? "Echtzeit-Licht" : "Spielbild";
            add(pruefe("NEBEL3 4: Shader mit weiterer Stufe im globalen Nebel, " + an + " - GL-Nebel in jeder Stufe (r_drawfog 2, GL_ONE GL_ONE schwarz)",
                       [ohne, mit, ansicht, an] {
                const std::array<double, 3> o = mittel(ansicht == 0 ? ohne->echt : ohne->spiel);
                const std::array<double, 3> m = mittel(ansicht == 0 ? mit->echt : mit->spiel);
                const std::array<double, 3> soll = nebel2::glNebelSoll(o, farbe, 768.0F, 200.0F);
                const double a = nebel2::abweichung(soll, m);
                diag::detail("Knopftest: NEBEL3 4 globaler Nebel " + an + " - ohne " + stufe9d::farbText(o) + ", mit " + stufe9d::farbText(m) + ", erwartet " +
                             stufe9d::farbText(soll) + " (1 - f gemessen " + std::to_string(nebelAlphaAus(o, m, farbe)) + "), Abweichung " + std::to_string(a));
                return o[0] >= 0.0 && m[0] >= 0.0 && a <= 1.0;
            }));
        }
    }
    add2(nebel2::regelwerkZurueck(vorher, "NEBEL3 4"));
    return s;
}

// --- Punkt 5: worldspawn "linFogStart" - der GL-Nebel des globalen Nebels als GL_LINEAR ------------------------------------------------
// R_LoadEntities (tr_bsp.cpp:1296-1300 OpenJK, Movie Duels 9 :1277-1282): tr.rangedFog = -linFogStart. RB_IterateStagesGeneric
// (tr_shade.cpp:1809-1857) nimmt im globalen Nebel mit r_drawfog 2 dann GL_LINEAR mit GL_FOG_START linFogStart und GL_FOG_END
// depthForOpaque ("special designer override"; liegt der Anfang nicht vor dem Ende, einen Schritt davor) statt GL_EXP2:
// f = (Ende - z) / (Ende - Anfang), geklemmt. Unter Movie Duels (r_drawfog 1) laeuft der Zweig nicht: RB_FogPass wie ohne den Schluessel.
// Die Wand x -512 aus 512 Einheiten, globaler Nebel textures/fogs/bespin (Tiefe 768): linFogStart 256 -> f = 0,5;
// linFogStart 1000 -> Anfang 767: bei 512 kein Nebel.
std::vector<Schritt> punkt5() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const karte::Vektor3f auge(0, 0, 200);
    const karte::Vektor3f winkel(0, 180, 0);
    static const float farbe[3] = {0.984314F, 0.576471F, 0.4F};
    auto vorher = std::make_shared<int>(-1);
    const auto schluessel = [](const char* wert) {
        const std::string w = wert;
        return tu("NEBEL3 5: worldspawn linFogStart " + (w.empty() ? std::string("weg") : w), [w] {
            if (w.empty()) {
                nebel2::raumZusatz() = nullptr;
            } else {
                nebel2::raumZusatz() = [w](karte::Karte&, const std::shared_ptr<karte::Entitaet>& welt) { welt->setzen("linFogStart", w); };
            }
        });
    };
    for (const int r : {kRegelwerkOpenJK, kRegelwerkMovieDuels}) {
        const bool oj = r == kRegelwerkOpenJK;
        const std::string rn = oj ? "OpenJK" : "Movie Duels";
        const std::string kurz = oj ? "oj" : "md";
        auto ohne = std::make_shared<Drei>();
        auto mit = std::make_shared<Drei>();
        add2(nebel2::regelwerk(r, vorher));
        add(schluessel("256"));
        add2(dreiMessen("Wand ohne Nebel, linFogStart 256 (" + rn + ")", "nebel3_5_ohne_" + kurz, {}, auge, winkel, "", ohne, true));
        add2(dreiMessen("Wand im globalen Nebel, linFogStart 256 (" + rn + ")", "nebel3_5_lin_" + kurz, {}, auge, winkel, "textures/fogs/bespin", mit, true));
        for (int ansicht = 0; ansicht < 3; ++ansicht) {
            const std::string an = ansicht == 0 ? "Echtzeit-Licht" : ansicht == 1 ? "Spielbild" : "Mission-Vorschau";
            add(pruefe("NEBEL3 5: globaler Nebel mit linFogStart 256 im " + an + " unter " + rn +
                           (oj ? " - GL_LINEAR von 256 bis 768 (r_drawfog 2)" : " - RB_FogPass wie ohne den Schluessel (r_drawfog 1)"),
                       [ohne, mit, ansicht, an, rn, oj] {
                const std::vector<std::array<int, 3>>& po = ansicht == 0 ? ohne->echt : ansicht == 1 ? ohne->spiel : ohne->vorschau;
                const std::array<double, 3> o = mittel(po);
                const std::array<double, 3> m = mittel(ansicht == 0 ? mit->echt : ansicht == 1 ? mit->spiel : mit->vorschau);
                std::array<double, 3> soll{};
                if (oj) {
                    const double f = (768.0 - 512.0) / (768.0 - 256.0);
                    for (std::size_t c = 0; c < 3; ++c) { soll[c] = f * o[c] + (1.0 - f) * 255.0 * static_cast<double>(farbe[c]); }
                } else {
                    soll = nebel2::nebelGemischtMd(po, farbe, karte::echtNebelBild(512.0F / (768.0F * 8.0F) + 1.0F / 512.0F, 31.0F / 32.0F));
                }
                const double a = nebel2::abweichung(soll, m);
                diag::detail("Knopftest: NEBEL3 5 " + an + " " + rn + " - ohne " + stufe9d::farbText(o) + ", mit " + stufe9d::farbText(m) + ", erwartet " +
                             stufe9d::farbText(soll) + ", Abweichung " + std::to_string(a));
                return o[0] >= 0.0 && m[0] >= 0.0 && soll[0] >= 0.0 && a <= (oj ? 2.0 : 1.0);
            }));
        }
        if (oj) {
            // Anfang hinter dem Ende: fStart = fEnd - 1 = 767 - die Wand bei 512 bleibt klar (nur das Echtzeit-Licht: derselbe Rechenweg
            // gpu::glNebelLinear in allen Ansichten)
            auto klar = std::make_shared<Drei>();
            add(schluessel("1000"));
            add2(nebel2::echt("Wand im globalen Nebel, linFogStart 1000 (OpenJK), Echtzeit-Licht", {}, auge, winkel, "textures/fogs/bespin"));
            add(tu("NEBEL3 5: linFogStart 1000 messen", [klar] {
                (void)nebel2::mitte("nebel3_5_lin1000_oj_echt");
                klar->echt = nebel2::fenster();
            }));
            add(pruefe("NEBEL3 5: linFogStart 1000 hinter depthForOpaque 768 unter OpenJK - der Nebel beginnt bei 767, die Wand bei 512 bleibt klar", [ohne, klar] {
                const std::array<double, 3> o = mittel(ohne->echt);
                const std::array<double, 3> m = mittel(klar->echt);
                const double a = nebel2::abweichung(o, m);
                diag::detail("Knopftest: NEBEL3 5 linFogStart 1000 - ohne Nebel " + stufe9d::farbText(o) + ", mit " + stufe9d::farbText(m) + ", Abweichung " +
                             std::to_string(a));
                return o[0] >= 0.0 && m[0] >= 0.0 && a <= 2.0;
            }));
        }
        add(schluessel(""));
    }
    add2(nebel2::regelwerkZurueck(vorher, "NEBEL3 5"));
    return s;
}

// --- K2 (Fund ZUSTAND): ein durchscheinender Patch im Nebel beim Schnell-Backen im Zeichner des Editors ---------------------------------
// "Built map as in the game" aus, Schnell-Backen an: die gebauten Flaechen ersetzen Pinsel und Patches. Im deckenden Durchgang liess
// der Zeichner dafuer g_geo und g_spielPatch (die Patchstuecke im Nebel, NEBEL2 Punkt E) aus, im durchscheinenden nur g_geo - ein
// Patch mit durchscheinendem Shader, der einen Nebelpinsel beruehrt, kam ein zweites Mal aus der Geometrie des Editors.
// Derselbe Patch (GL_ONE GL_ONE, Grau 64) einmal im Nebelpinsel, einmal neben einem Nebelpinsel, der ihn nicht beruehrt: der
// Zeichner des Editors kennt beim Backen keinen Nebel, beide Bilder muessen an der Stelle des Patches gleich sein.
std::vector<Schritt> punktK2() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    const karte::Vektor3f auge(0, -150, 100);
    const karte::Vektor3f winkel(0, 180, 0);
    auto px = std::make_shared<std::array<std::vector<std::array<int, 3>>, 2>>();
    add(tu("NEBEL3 K2: Patch mit durchscheinendem Shader (x -300, y -250 .. -50, z 0 .. 200) in der Karte", [] {
        nebel2::raumZusatz() = [](karte::Karte&, const std::shared_ptr<karte::Entitaet>& welt) {
            auto p = std::make_shared<karte::Patch>();
            p->setzeGroesse(3, 3);
            std::vector<karte::PatchPunkt> pk(9);
            for (std::size_t r = 0; r < 3; ++r) {
                for (std::size_t c = 0; c < 3; ++c) {
                    pk[r * 3 + c].vertex = karte::Vektor3f(-300.0F, -250.0F + static_cast<float>(c) * 100.0F, static_cast<float>(r) * 100.0F);
                    pk[r * 3 + c].texcoord = karte::Vektor2f(static_cast<float>(c) * 0.5F, static_cast<float>(r) * 0.5F);
                }
            }
            p->punkteSetzen(pk);
            p->setzeShader(nebel2::kGlas);
            welt->kindEinfuegen(p);
        };
    }));
    const nebel2::Kasten drin{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const nebel2::Kasten daneben{karte::Vektor3f(0, 300, 64), karte::Vektor3f(512, 100, 64), "textures/fogs/bespin"};
    for (int lauf = 0; lauf < 2; ++lauf) {
        const std::string was = lauf == 0 ? "Patch im Nebelpinsel" : "Patch neben dem Nebelpinsel";
        const nebel2::Kasten nebel = lauf == 0 ? drin : daneben;
        add(tu("NEBEL3 K2: " + was + " - Karte, Schnell-Backen im Zeichner des Editors", [nebel, auge, winkel] {
            karteDialogeZu();
            ke::Editor& e = ke::editor();
            e.echtLicht.backen = false;
            e.karte.undo.alsGespeichertMarkieren();
            nebel2::raumSchreiben({nebel});
            (void)ke::karteOeffnen(nebel2::karte());
            e.kamFenster.messBreite = 1920;
            e.kamFenster.messHoehe = 1080;
            e.kameraE.sichtfeld = 90.0F;
            e.kameraE.modus = karte::KameraModus::Textur;
            e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
            e.echtLicht.an = true;
            e.kamera.ursprung = auge;
            e.kamera.winkel = winkel;
            e.echtLicht.pauseSekunden = 0.2;
            e.echtLicht.spielbild = false;
            e.echtLicht.backen = true;
            ke::spielbildZeitFest(0.0);
            ++e.sichtStand;
        }));
        add(stufe9c::langeWarten("NEBEL3 K2: gebacken (" + was + ")", [] {
            const ke::Editor& e = ke::editor();
            if (e.echtLicht.bauStand == 5) {
                meldeFehler("NEBEL3 K2: Schnell-Backen gescheitert");
                return true;
            }
            return e.echtLicht.gebackenZeigen;
        }, 400000));
        add(warteBis("NEBEL3 K2: Texturen (" + was + ")", [] { return ke::kameraBilderFertig(); }, 20000));
        add(pause(1.0));
        add(tu("NEBEL3 K2: messen (" + was + ")", [px, lauf] {
            (void)nebel2::mitte(lauf == 0 ? "nebel3_k2_drin" : "nebel3_k2_daneben");
            (*px)[static_cast<std::size_t>(lauf)] = nebel2::fenster();
        }));
    }
    add(tu("NEBEL3 K2: Zusatz weg, Schnell-Backen aus", [] {
        nebel2::raumZusatz() = nullptr;
        ke::editor().echtLicht.backen = false;
    }));
    add(pruefe("NEBEL3 K2: durchscheinender Patch im Nebel beim Schnell-Backen im Zeichner des Editors - nicht doppelt (wie neben dem Nebel)", [px] {
        const std::array<double, 3> a = mittel((*px)[0]);
        const std::array<double, 3> b = mittel((*px)[1]);
        const double p = nebel2::punktAbweichung((*px)[0], (*px)[1]);
        diag::detail("Knopftest: NEBEL3 K2 - im Nebelpinsel " + stufe9d::farbText(a) + ", daneben " + stufe9d::farbText(b) + ", je Bildpunkt " + std::to_string(p));
        return a[0] >= 0.0 && b[0] >= 0.0 && p >= 0.0 && p <= 1.0;
    }));
    return s;
}

// Die Punkte von NEBEL3 (will: der Filter BHED_NEBEL_NUR)
std::vector<Schritt> punkte(const std::function<bool(const char*)>& will) {
    std::vector<Schritt> s;
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    if (will("1")) { dazu(punkt1()); }
    if (will("2")) { dazu(punkt2()); }
    if (will("3")) { dazu(punkt3()); }
    if (will("4")) { dazu(punkt4()); }
    if (will("5")) { dazu(punkt5()); }
    if (will("k2")) { dazu(punktK2()); }
    return s;
}

}  // namespace nebel3
