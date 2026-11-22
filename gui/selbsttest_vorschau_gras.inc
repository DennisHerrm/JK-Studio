// selbsttest_vorschau_gras.inc - GRAS (21.11.2026): das Gras der Mission-Vorschau bewegt sich wie im Spiel.
//
// Teil 1 (OpenJK und Movie Duels): der Wind der Halme Bild fuer Bild wie R_SurfaceSpriteFrameUpdate
// (tr_surfacesprites.cpp:109-298 MD9) - curWindSpeed zieht nur nach, wenn |Ziel - cur| > ratio, ab Wind 50 Boeen.
// Teil 2 (Movie Duels): RB_GrassBend (:820-913) - Wiegen (r_grassWind) und Wegdruecken durch Figuren (r_grassPush).
// Rot mit BHED_GRAS_BIEGEN=0 (der eingeschwungene Wind von vorher, kein RB_GrassBend).
// Eingebunden von gui/selbsttest.cpp (Modus "gras", nach grasSchritte).

namespace {

// Ecken zweier Halmnetze: wie viele liegen anders (gleiche Zahl vorausgesetzt, sonst -1).
long long grasEckenAnders(const BspMesh& a, const BspMesh& b) {
    if (a.verts.size() != b.verts.size()) { return -1; }
    long long n = 0;
    for (std::size_t i = 0; i < a.verts.size(); ++i) {
        for (int k = 0; k < 3; ++k) {
            if (a.verts[i].xyz[k] != b.verts[i].xyz[k]) {
                ++n;
                break;
            }
        }
    }
    return n;
}

// Der Wind und die Wellen zur Zeit des Zeigers: ein Bau wie die Vorschau (ein Filmbild der Zeitleiste baut zu seiner Zeit).
void grasWindJetzt() {
    BspMesh netz;
    (void)grasNetzProbe(g_app->cam, true, nullptr, netz);
}

// Kosten je Bau (nur Protokoll, keine Pruefung - unter Last nur als Verhaeltnis brauchbar): weiter Blick ueber das Gras,
// je 20 Baue mit und ohne RB_GrassBend, abwechselnd.
Schritt grasKostenSchritt(const std::string& was) {
    return tu("GRAS Kosten " + was + ": weiter Blick, je 20 Baue mit und ohne Biegen", [was] {
        Camera cam = g_app->cam;
        cam.pos[2] += 250.0F;
        cam.angles[0] = 35.0F;
        const auto ms = [&](bool biegen) {
            BspMesh netz;
            const auto t0 = std::chrono::steady_clock::now();
            const int n = grasNetzProbe(cam, biegen, nullptr, netz);
            const double d = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            return std::make_pair(d, n);
        };
        std::vector<double> mit;
        std::vector<double> ohne;
        int vierecke = 0;
        for (int i = 0; i < 20; ++i) {
            const auto a1 = ms(true);
            const auto a2 = ms(false);
            mit.push_back(a1.first);
            ohne.push_back(a2.first);
            vierecke = a1.second;
        }
        std::sort(mit.begin(), mit.end());
        std::sort(ohne.begin(), ohne.end());
        diag::detail("Knopftest: GRAS Kosten - " + was + ": " + std::to_string(vierecke) + " Vierecke, Median je Bau mit Biegen " +
                     std::to_string(mit[10]) + " ms, ohne " + std::to_string(ohne[10]) + " ms");
    });
}

}  // namespace

std::vector<Schritt> grasBiegenSchritte() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto regelVorher = std::make_shared<int>(0);
    auto wetterVorher = std::make_shared<bool>(true);
    auto entitaeten = std::make_shared<std::size_t>(0);
    auto ziel = std::make_shared<std::array<float, 3>>(std::array<float, 3>{0, 0, 0});
    auto tempo4 = std::make_shared<float>(-1.0F);
    auto stelle = [=](double ms) {
        g_app->leftMode = 1;
        g_app->throughCamera = false;
        g_app->cameraSelected = false;
        g_app->draufsicht = false;
        g_app->playing = false;
        g_app->playMs = ms;
        g_app->showEffects = false;
        g_app->showActors = false;
        g_app->zeigeGras = true;
        for (int k = 0; k < 3; ++k) { g_app->cam.pos[k] = (*ziel)[static_cast<std::size_t>(k)]; }
        g_app->cam.pos[2] += 72.0F;
        g_app->cam.angles[0] = 30.0F;
        g_app->cam.angles[1] = 45.0F;
        g_app->cam.angles[2] = 0.0F;
        g_app->mapDirty = true;
    };
    // Wind des Wetters: fx_rain (Wolken) und fx_wind spawnflags 2 (constantwind, SP_CreateWind) mit `speed` nach +x.
    auto windSetzen = [=](const char* tempo) {
        g_app->map.entities.resize(*entitaeten);
        MapEntity regen;
        regen.classname = "fx_rain";
        regen.keys.emplace_back("classname", "fx_rain");
        regen.keys.emplace_back("spawnflags", "2");   // "rain" ohne den "wind" von lightrain (SP_CreateRain)
        g_app->map.entities.push_back(regen);
        MapEntity wind;
        wind.classname = "fx_wind";
        wind.keys.emplace_back("classname", "fx_wind");
        wind.keys.emplace_back("spawnflags", "2");
        wind.keys.emplace_back("angle", "0");
        wind.keys.emplace_back("speed", tempo);
        g_app->map.entities.push_back(wind);
        ++g_app->entStand;
    };
    add(tu("GRAS: yavin1b laden, Regelwerk OpenJK", [=] {
        g_app->leftMode = 1;
        if (!loadMapFromArchive("maps/yavin1b.bsp")) { diag::detail("Knopftest: GRAS - yavin1b nicht geladen"); }
        *regelVorher = g_app->settings.regelwerk;
        *wetterVorher = g_app->zeigeWetter;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("GRAS: Karte bereit", [] { return g_app->mapBereit; }, 900));
    add(warteBis("GRAS: Szene unter OpenJK", [] { return g_app->camTrackValid; }, 900));
    add(tu("GRAS Teil 1: Regen mit Wind 30 nach +x, Zeit 5 s", [=] {
        float m[3] = {0, 0, 0};
        (void)grasTestZiel(m);
        for (int k = 0; k < 3; ++k) { (*ziel)[static_cast<std::size_t>(k)] = m[k]; }
        *entitaeten = g_app->map.entities.size();
        g_app->zeigeWetter = true;
        windSetzen("30");
        stelle(5000.0);
    }));
    add(gezeichnet("GRAS Wind 30"));
    add(pruefe("GRAS Teil 1: Wind 30 - curWindSpeed bleibt 0 wie im Spiel (|0,6 - 0| < ratio 0,983, tr_surfacesprites.cpp:282 MD9)", [] {
        grasWindJetzt();
        diag::detail("Knopftest: GRAS - Wind 30 bei 5 s: windTempo " + std::to_string(grasWindTempo()) + ", Vierecke " +
                     std::to_string(g_app->grasVierecke));
        return grasWindTempo() == 0.0F && g_app->grasVierecke > 50;
    }));
    add(tu("GRAS Teil 1: Wind 120, Zeit 10 s", [=] {
        windSetzen("120");
        stelle(10000.0);
    }));
    add(gezeichnet("GRAS Wind 120"));
    add(pruefe("GRAS Teil 1: Wind 120 nach 10 s - nach der ersten Boee bleibt curWindSpeed bei 3,378 haengen (Ziel 2,4)", [] {
        grasWindJetzt();
        diag::detail("Knopftest: GRAS - Wind 120 bei 10 s: windTempo " + std::to_string(grasWindTempo()));
        return std::fabs(grasWindTempo() - 3.37785F) < 1e-3F;
    }));
    add(tu("GRAS Teil 1: Spulen auf 4 s", [=] { stelle(4000.0); }));
    add(gezeichnet("GRAS Wind 120 bei 4 s"));
    add(tu("GRAS Teil 1: Wind bei 4 s merken, dann 1 s", [=] {
        grasWindJetzt();
        *tempo4 = grasWindTempo();
        stelle(1000.0);
    }));
    add(gezeichnet("GRAS Wind 120 bei 1 s"));
    add(pruefe("GRAS Teil 1: bei 1 s mitten in der ersten Boee (3,41)", [] {
        grasWindJetzt();
        diag::detail("Knopftest: GRAS - Wind 120 bei 1 s: windTempo " + std::to_string(grasWindTempo()));
        return std::fabs(grasWindTempo() - 3.410836F) < 1e-3F;
    }));
    add(tu("GRAS Teil 1: wieder 4 s", [=] { stelle(4000.0); }));
    add(gezeichnet("GRAS Wind 120 wieder bei 4 s"));
    add(pruefe("GRAS Teil 1: Spulen - 4 s gibt nach 10 s und nach 1 s denselben Wind", [tempo4] {
        grasWindJetzt();
        diag::detail("Knopftest: GRAS - 4 s: " + std::to_string(*tempo4) + " / " + std::to_string(grasWindTempo()));
        return *tempo4 == grasWindTempo() && *tempo4 > 0.0F;
    }));
    add(tu("GRAS Teil 2: ohne Wetter, Regelwerk Movie Duels", [=] {
        g_app->map.entities.resize(*entitaeten);
        ++g_app->entStand;
        g_app->settings.regelwerk = kRegelwerkMovieDuels;
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("GRAS: Szene unter Movie Duels", [] { return g_app->camTrackValid; }, 900));
    add(tu("GRAS Teil 2: ueber dem Gras, Zeit 1,234 s", [=] { stelle(1234.0); }));
    add(gezeichnet("GRAS Movie Duels"));
    add(tu("GRAS: noch ein Bild", [] { g_app->mapDirty = true; }));
    add(gezeichnet("GRAS Movie Duels (zweites Bild)"));
    add(foto("gras_md_wiegen"));
    add(pruefe("GRAS Teil 2: Movie Duels - die Halme wiegen sich (r_grassWind 1, RB_GrassBend :828-844)", [] {
        BspMesh mit;
        BspMesh ohne;
        const int n = grasNetzProbe(g_app->cam, true, nullptr, mit);
        (void)grasNetzProbe(g_app->cam, false, nullptr, ohne);
        const long long anders = grasEckenAnders(mit, ohne);
        diag::detail("Knopftest: GRAS - Wiegen: Vierecke " + std::to_string(n) + ", Ecken anders " + std::to_string(anders) +
                     " von " + std::to_string(mit.verts.size()));
        // je Halm wandern die beiden oberen Ecken, die unteren bleiben
        return n > 50 && anders > static_cast<long long>(mit.verts.size()) / 4;
    }));
    add(pruefe("GRAS Teil 2: Movie Duels - eine Figur drueckt das Gras weg (r_grassPush 1, RB_GrassBend :856-913)", [=] {
        ActorDraw fig;
        fig.figur = -1;
        for (int k = 0; k < 3; ++k) { fig.pos[k] = (*ziel)[static_cast<std::size_t>(k)]; }
        fig.pos[2] += 24.0F;   // der Ursprung steht 24 ueber den Fuessen (DEFAULT_MINS_2)
        const std::vector<ActorDraw> figuren{fig};
        BspMesh mit;
        BspMesh ohne;
        int druecker = 0;
        const int n = grasNetzProbe(g_app->cam, true, &figuren, mit, &druecker);
        (void)grasNetzProbe(g_app->cam, true, nullptr, ohne);
        long long anders = 0;
        long long weg = 0;
        if (mit.verts.size() == ohne.verts.size()) {
            for (std::size_t q = 0; q + 3 < mit.verts.size(); q += 4) {
                const BspVertex& o1 = ohne.verts[q + 1];
                const BspVertex& m1 = mit.verts[q + 1];
                if (o1.xyz[0] == m1.xyz[0] && o1.xyz[1] == m1.xyz[1] && o1.xyz[2] == m1.xyz[2]) { continue; }
                ++anders;
                // Fuss des Halms (Mitte der unteren Ecken) gegen die Figur; die Spitze wandert von ihr weg
                const float fx = (ohne.verts[q].xyz[0] + ohne.verts[q + 3].xyz[0]) * 0.5F - fig.pos[0];
                const float fy = (ohne.verts[q].xyz[1] + ohne.verts[q + 3].xyz[1]) * 0.5F - fig.pos[1];
                const float dx = m1.xyz[0] - o1.xyz[0];
                const float dy = m1.xyz[1] - o1.xyz[1];
                if (fx * dx + fy * dy > 0.0F || m1.xyz[2] < o1.xyz[2]) { ++weg; }
            }
        }
        diag::detail("Knopftest: GRAS - Figur: Druecker " + std::to_string(druecker) + ", Vierecke " + std::to_string(n) +
                     ", Halme anders " + std::to_string(anders) + ", davon weg/flacher " + std::to_string(weg));
        return druecker == 1 && anders > 0 && weg == anders;
    }));
    add(pruefe("GRAS Teil 2: Movie Duels - weit weg (ueber 2048 von der Kamera) drueckt keine Figur", [=] {
        ActorDraw fig;
        fig.figur = -1;
        for (int k = 0; k < 3; ++k) { fig.pos[k] = g_app->cam.pos[k]; }
        fig.pos[0] += 3000.0F;
        const std::vector<ActorDraw> figuren{fig};
        BspMesh netz;
        int druecker = -1;
        (void)grasNetzProbe(g_app->cam, true, &figuren, netz, &druecker);
        return druecker == 0;
    }));
    // Teil 3: eine Welle (grass_wave Typ 0, Machtstoss nach +x) 300 hinter dem Gras, gesehen im Clientbild 1000 ms
    auto wellenNetz = std::make_shared<BspMesh>();
    add(tu("GRAS Teil 3: Machtstoss-Welle bei 1 s, 300 vor dem Gras, Zeit 1,4 s", [=] {
        const float ort[3] = {(*ziel)[0] - 300.0F, (*ziel)[1], (*ziel)[2] + 24.0F};
        const float blick[3] = {1.0F, 0.0F, 0.0F};
        grasWelleTest(-1, ort, blick, -1, 0.0F);
        grasWelleTest(1000, ort, blick, 0, 640.0F);
        stelle(1400.0);
    }));
    add(gezeichnet("GRAS Welle"));
    add(foto("gras_md_welle"));
    add(pruefe("GRAS Teil 3: die Welle laeuft durchs Gras (RB_GrassWaveBend :590-686) - Halme anders als ohne Welle", [=] {
        (void)grasNetzProbe(g_app->cam, true, nullptr, *wellenNetz);
        const int wellen = grasWellenZahl();
        const float ort[3] = {0.0F, 0.0F, 0.0F};
        grasWelleTest(-1, ort, ort, -1, 0.0F);
        BspMesh ohne;
        (void)grasNetzProbe(g_app->cam, true, nullptr, ohne);
        const long long anders = grasEckenAnders(*wellenNetz, ohne);
        diag::detail("Knopftest: GRAS - Welle: Wellen " + std::to_string(wellen) + ", Ecken anders " + std::to_string(anders) +
                     " von " + std::to_string(ohne.verts.size()));
        return wellen == 1 && anders > 20;
    }));
    add(tu("GRAS Teil 3: Welle wieder dazu, Spulen auf 5 s", [=] {
        const float ort[3] = {(*ziel)[0] - 300.0F, (*ziel)[1], (*ziel)[2] + 24.0F};
        const float blick[3] = {1.0F, 0.0F, 0.0F};
        grasWelleTest(1000, ort, blick, 0, 640.0F);
        stelle(5000.0);
    }));
    add(gezeichnet("GRAS Welle vorbei"));
    add(pruefe("GRAS Teil 3: nach 5 s ist die Welle vorbei (640/1400 + 1,6 s)", [] {
        BspMesh netz;
        (void)grasNetzProbe(g_app->cam, true, nullptr, netz);
        return grasWellenZahl() == 0;
    }));
    add(tu("GRAS Teil 3: zurueck auf 1,4 s", [=] { stelle(1400.0); }));
    add(gezeichnet("GRAS Welle wieder"));
    add(pruefe("GRAS Teil 3: Spulen - bei 1,4 s wieder dieselbe Welle, dieselben Halme", [=] {
        BspMesh netz;
        (void)grasNetzProbe(g_app->cam, true, nullptr, netz);
        const int wellen = grasWellenZahl();
        const float ort[3] = {0.0F, 0.0F, 0.0F};
        grasWelleTest(-1, ort, ort, -1, 0.0F);
        return wellen == 1 && grasEckenAnders(netz, *wellenNetz) == 0 && !netz.verts.empty();
    }));
    // Kosten je Bau (nur Protokoll, keine Pruefung - unter Last nur als Verhaeltnis brauchbar): weiter Blick ueber das Gras,
    // je 20 Baue mit und ohne RB_GrassBend, abwechselnd.
    add(grasKostenSchritt("yavin1b"));
    add(tu("GRAS Teil 2: Regelwerk OpenJK, gleiche Stelle und Zeit", [] {
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("GRAS: Szene unter OpenJK", [] { return g_app->camTrackValid; }, 900));
    add(tu("GRAS: Stelle", [=] { stelle(1234.0); }));
    add(gezeichnet("GRAS OpenJK"));
    add(tu("GRAS: noch ein Bild", [] { g_app->mapDirty = true; }));
    add(gezeichnet("GRAS OpenJK (zweites Bild)"));
    add(foto("gras_oj_still"));
    add(pruefe("GRAS Teil 2: OpenJK kennt kein RB_GrassBend - die Halme unter OpenJK wie ohne Biegen", [] {
        BspMesh mit;
        BspMesh ohne;
        (void)grasNetzProbe(g_app->cam, true, nullptr, mit);
        (void)grasNetzProbe(g_app->cam, false, nullptr, ohne);
        return grasEckenAnders(mit, ohne) == 0 && !mit.verts.empty();
    }));
    // Bilder fuer den Nutzer (BHED_GRAS_FILM=<Breite>x<Hoehe>, mit BHED_FOTOS): Bildfolgen unter Movie Duels und OpenJK.
    if (const char* film = std::getenv("BHED_GRAS_FILM"); film != nullptr) {
        int breite = 0;
        int hoehe = 0;
        (void)std::sscanf(film, "%dx%d", &breite, &hoehe);
        const auto nahStelle = [=](double ms) {
            stelle(ms);
            g_app->cam.pos[0] -= 70.0F;
            g_app->cam.pos[1] -= 70.0F;
            g_app->cam.pos[2] -= 40.0F;
            g_app->cam.angles[0] = 22.0F;
        };
        const auto folge = [&](const std::string& name, int von, int schritt, int zahl) {
            for (int i = 0; i < zahl; ++i) {
                const double ms = von + static_cast<double>(i) * schritt;
                add(tu("GRAS Film " + name + " " + std::to_string(i), [=] { nahStelle(ms); }));
                add(gezeichnet("GRAS Film " + name));
                char n[16];
                std::snprintf(n, sizeof(n), "%03d", i);
                add(foto("film_" + name + "_" + n));
            }
        };
        const auto regel = [&](int r, const std::string& was) {
            add(tu("GRAS Film: Regelwerk " + was, [=] {
                g_app->settings.regelwerk = r;
                g_app->camTrackValid = false;
                g_app->mapDirty = true;
            }));
            add(warteBis("GRAS Film: Szene", [] { return g_app->camTrackValid; }, 900));
        };
        add(tu("GRAS Film: Fenster", [=] {
            if (breite > 0 && hoehe > 0) { (void)platform::hauptfensterGroesse(breite, hoehe); }
        }));
        regel(kRegelwerkOpenJK, "OpenJK");
        folge("oj", 1000, 50, 40);
        regel(kRegelwerkMovieDuels, "Movie Duels");
        folge("md", 1000, 50, 40);
        add(tu("GRAS Film: Machtstoss-Welle bei 1 s", [=] {
            const float ort[3] = {(*ziel)[0] - 300.0F, (*ziel)[1] - 300.0F, (*ziel)[2] + 24.0F};
            const float blick[3] = {0.70711F, 0.70711F, 0.0F};
            grasWelleTest(-1, ort, blick, -1, 0.0F);
            grasWelleTest(1000, ort, blick, 0, 640.0F);
        }));
        folge("welle", 1000, 40, 60);
        add(tu("GRAS Film: Welle weg", [] {
            const float o[3] = {0.0F, 0.0F, 0.0F};
            grasWelleTest(-1, o, o, -1, 0.0F);
        }));
    }
    // Teil 3 mit der Szene: der Machtstoss von KAMPF a3 (md_tfu_jedi, md_tfu/cin1_jedi - Movie Duels) gibt eine Welle.
    auto stossDa = std::make_shared<bool>(true);
    add(tu("GRAS Teil 3: md_tfu_jedi mit md_tfu/cin1_jedi (Machtstoss), Movie Duels", [=] {
        g_app->settings.regelwerk = kRegelwerkMovieDuels;
        *stossDa = loadMapFromArchive("maps/md_tfu_jedi.bsp");
        g_app->mapDirty = true;
    }));
    add(warteBis("GRAS: Karte bereit", [=] { return !*stossDa || g_app->mapBereit; }, 2400));
    add(tu("GRAS: Skript oeffnen", [=] {
        if (*stossDa) { *stossDa = kampftest::skriptOeffnen("md_tfu/cin1_jedi"); }
    }));
    add(warteBis("GRAS: Szene aufgebaut", [=] { return !*stossDa || g_app->camTrackValid; }, 2400));
    add(pruefe("GRAS Teil 3: der Machtstoss der Szene schickt eine Welle (CG_GrassForceWave, Typ 0, Reichweite 640)", [=] {
        if (!*stossDa) {
            diag::detail("Knopftest: GRAS - md_tfu_jedi oder md_tfu/cin1_jedi fehlt (Movie Duels), uebersprungen");
            return true;
        }
        int erste = -1;
        const int n = grasSzenenWellen(&erste);
        int wellen = 0;
        if (erste >= 0) {
            g_app->playMs = erste + 200.0;
            BspMesh netz;
            (void)grasNetzProbe(g_app->cam, true, nullptr, netz);
            wellen = grasWellenZahl();
        }
        diag::detail("Knopftest: GRAS - Szene: Wellen-Ereignisse " + std::to_string(n) + ", erstes bei " + std::to_string(erste) +
                     " ms, 200 ms danach laufen " + std::to_string(wellen));
        return n >= 1 && wellen >= 1;
    }));
    add(tu("GRAS Kosten: duel_yavin (dichtes Gras), Movie Duels", [=] {
        g_app->settings.regelwerk = kRegelwerkMovieDuels;
        (void)loadMapFromArchive("maps/duel_yavin.bsp");
        g_app->mapDirty = true;
    }));
    add(warteBis("GRAS: Karte bereit", [] { return g_app->mapBereit; }, 2400));
    add(tu("GRAS: ueber das groesste Gras", [=] {
        float m[3] = {0, 0, 0};
        (void)grasTestZiel(m);
        for (int k = 0; k < 3; ++k) { (*ziel)[static_cast<std::size_t>(k)] = m[k]; }
        stelle(1234.0);
    }));
    add(gezeichnet("GRAS duel_yavin"));
    add(grasKostenSchritt("duel_yavin"));
    add(tu("GRAS: Regelwerk und Wetter zurueck", [=] {
        g_app->settings.regelwerk = *regelVorher;
        g_app->zeigeWetter = *wetterVorher;
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("GRAS: Szene zurueck", [] { return g_app->camTrackValid; }, 900));
    return s;
}
