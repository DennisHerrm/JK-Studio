// selbsttest_teil13c.inc - rc608 Teil 13c (Modus "teil13c"): Brush-Modelle und Gebietsportale im Spielbild des
// Karten-Editors, Patch-LOD an Movern. Karten aus den Spieldaten als Vorlage, Kameras wie die Spielbilder aus Teil 8
// (cg_fov 80, 1920 x 1440, Movie Duels); die Sollwerte sind im Spiel gemessen (SP/g8/fotos/e_stern_0.png,
// SP/g8/fotos/e_must_0.png).
namespace teil13c {
namespace ke = karteneditor;

// duel_yavin im Spielbild, ueber der groessten Flaeche mit surfaceSprites (grasTestZiel der Vorschau), 72 Einheiten hoch,
// 30 Grad nach unten, Gier 45; `vorschauHalme`: die Halme, die die Vorschau fuer dieselbe Kamera baut. Auch fuer leistung.
inline std::vector<Schritt> yavinSzene(const std::shared_ptr<int>& vorschauHalme) {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto ziel = std::make_shared<std::array<float, 3>>();
    add(tu("Teil 13c: duel_yavin in der Vorschau", [] {
        if (!loadMapFromArchive("maps/duel_yavin.bsp")) { meldeFehler("Teil 13c: maps/duel_yavin.bsp nicht geladen"); }
    }));
    add(warteBis("Teil 13c: Vorschau bereit", [] { return g_app->mapBereit; }, 900));
    add(tu("Teil 13c: Vorschau ueber der Grasflaeche", [ziel] {
        float m[3] = {0.0F, 0.0F, 0.0F};
        (void)grasTestZiel(m, true, false);
        for (int k = 0; k < 3; ++k) { (*ziel)[static_cast<std::size_t>(k)] = m[k]; }
        g_app->playMs = 0.0;
        g_app->zeigeGras = true;
        for (int k = 0; k < 3; ++k) { g_app->cam.pos[k] = m[k]; }
        g_app->cam.pos[2] += 72.0F;
        g_app->cam.angles[0] = 30.0F;
        g_app->cam.angles[1] = 45.0F;
        g_app->cam.angles[2] = 0.0F;
    }));
    // Die Halme der Vorschau fuer diese Kamera (baueGrasNetz wie in jedem Bild der Vorschau, rangescalefactor 1).
    add(tu("Teil 13c: Halme der Vorschau", [vorschauHalme] {
        baueGrasNetz(g_app->cam, 1.0F, nullptr);
        *vorschauHalme = g_app->grasVierecke;
    }));
    add(tu("Teil 13c: duel_yavin als Vorlage", [ziel] {
        const std::array<float, 5> kam = {(*ziel)[0], (*ziel)[1], (*ziel)[2] + 72.0F, 30.0F, 45.0F};
        (void)teil13b::vorlage("duel_yavin", kam).tun(0);
    }));
    add(warteBis("Teil 13c: Texturen duel_yavin", [] { return ke::kameraBilderFertig(); }, 20000));
    add(pause(1.5));
    add(stufe9c::langeWarten("Teil 13c: Spielbild duel_yavin", [] { return ke::editor().echtLicht.spielbildGezeigt; }, 20000));
    return s;
}

// md_am_sith im Spielbild, die Kamera 300 Einheiten seitlich eines waagerechten Dampfstrahls (fx_runner mit target, ohne
// use); `vorschauEcken`: das Effektnetz der Vorschau fuer dieselbe Kamera zur Zeit 10 s. Auch fuer leistung.
inline std::vector<Schritt> amSithSzene(const std::shared_ptr<std::size_t>& vorschauEcken) {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto kam = std::make_shared<std::array<float, 5>>();
    add(tu("Teil 13c: md_am_sith in der Vorschau", [] {
        if (!loadMapFromArchive("maps/md_am_sith.bsp")) { meldeFehler("Teil 13c: maps/md_am_sith.bsp nicht geladen"); }
    }));
    add(warteBis("Teil 13c: Vorschau md_am_sith bereit", [] { return g_app->mapBereit; }, 900));
    add(tu("Teil 13c: Effektnetz der Vorschau", [kam, vorschauEcken] {
        std::vector<EffectInstance> laeufer;
        bool kamDa = false;
        for (const MapEntity& e : g_app->map.entities) {
            EffectInstance inst;
            if (e.classname != "fx_runner" || !gespawntImSpiel(e) || !fxRunnerAus(e, g_app->map.entities, {}, inst) || inst.startMs < 0.0) { continue; }
            laeufer.push_back(inst);
            // Die Kamera seitlich vor einen waagerecht gerichteten Laeufer (Dampfstrahl mit target), an einen Ort im Freien
            // (Blatt mit Cluster), Blick auf die Mitte des Strahls.
            if (kamDa || std::fabs(inst.normal[2]) > 0.5F) { continue; }
            const float seite[3] = {-inst.normal[1], inst.normal[0], 0.0F};
            const float mitte[3] = {inst.origin[0] + inst.normal[0] * 150.0F, inst.origin[1] + inst.normal[1] * 150.0F, inst.origin[2]};
            for (const float s : {300.0F, -300.0F}) {
                const float ort[3] = {mitte[0] + seite[0] * s, mitte[1] + seite[1] * s, mitte[2] + 16.0F};
                const int blatt = g_app->geo.leafAt(ort);
                if (blatt < 0 || static_cast<std::size_t>(blatt) >= g_app->geo.leafs.size() || g_app->geo.leafs[static_cast<std::size_t>(blatt)].cluster < 0) { continue; }
                const float d[3] = {mitte[0] - ort[0], mitte[1] - ort[1], mitte[2] - ort[2]};
                const float gier = std::atan2(d[1], d[0]) * 180.0F / 3.14159265F;
                const float nick = -std::atan2(d[2], std::sqrt(d[0] * d[0] + d[1] * d[1])) * 180.0F / 3.14159265F;
                *kam = {ort[0], ort[1], ort[2], nick, gier};
                kamDa = true;
                break;
            }
        }
        if (!kamDa) { meldeFehler("Teil 13c: kein Platz fuer die Kamera an einem Dampfstrahl"); }
        Camera c;
        for (int k = 0; k < 3; ++k) { c.pos[k] = (*kam)[static_cast<std::size_t>(k)]; }
        c.angles[0] = (*kam)[3];
        c.angles[1] = (*kam)[4];
        c.angles[2] = 0.0F;
        float vorn[3];
        float rechts[3];
        float hoch[3];
        c.forward(vorn);
        c.right(rechts);
        c.up(hoch);
        constexpr double kMs = 10000.0;
        std::vector<EffectInstance> alle = laeufer;
        const std::vector<EffectInstance> folgen = effectFollowUpsAt(alle, kMs, &g_app->geo, [](const std::string& n) { return effectByName(n); });
        alle.insert(alle.end(), folgen.begin(), folgen.end());
        EffectCull auge;
        for (int k = 0; k < 3; ++k) { auge.viewer[k] = c.pos[k]; }
        auge.haveViewer = true;
        auge.sichtTabelle = false;
        const BspMesh netz = buildEffectMesh(alle, kMs, rechts, hoch, &g_app->effectShaders, &g_app->geo, &auge);
        *vorschauEcken = netz.verts.size();
        diag::detail("Knopftest: Teil 13c Vorschau " + std::to_string(laeufer.size()) + " Laeufer, " + std::to_string(*vorschauEcken) + " Ecken");
    }));
    add(tu("Teil 13c: md_am_sith als Vorlage", [kam] { (void)teil13b::vorlage("md_am_sith", *kam).tun(0); }));
    add(warteBis("Teil 13c: Texturen md_am_sith", [] { return ke::kameraBilderFertig(); }, 20000));
    add(pause(1.5));
    add(stufe9c::langeWarten("Teil 13c: Spielbild md_am_sith", [] { return ke::editor().echtLicht.spielbildGezeigt; }, 20000));
    return s;
}

// ECHTFX (nur auf Wunsch: BHED_TEIL13C_NUR=fxvorschau): das Effektnetz der Mission-Vorschau auf md_am_sith zu festen Zeiten -
// alle fx_runner wie die Vorschau (fxRunnerAus, effectFollowUpsAt mit der Welt, buildEffectMesh mit Spurtests), Kamera vor dem
// ersten Laeufer. Je Zeit: Teilchen, Stapel, die Pruefsumme dessen, was das Netz zeichnet (jede Ecke in Zeichenreihenfolge mit
// dem Zustand ihres Stapels - wie gui/app_karte_echtfx.inc netzPruefsumme), die Zeit des ersten Aufrufs und der Median aus 20
// weiteren.
inline std::uint64_t fxNetzPruefsumme(const BspMesh& netz) {
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const void* p, std::size_t n) {
        const auto* b = static_cast<const unsigned char*>(p);
        for (std::size_t i = 0; i < n; ++i) {
            h ^= b[i];
            h *= 1099511628211ULL;
        }
    };
    for (const BspMesh::Batch& b : netz.batches) {
        for (std::uint32_t i = b.firstIndex; i < b.firstIndex + b.numIndexes && i < netz.indexes.size(); ++i) {
            const std::uint32_t ix = netz.indexes[i];
            if (ix >= netz.verts.size()) { continue; }
            const BspVertex& v = netz.verts[ix];
            dazu(v.xyz, sizeof(v.xyz));
            dazu(v.st, sizeof(v.st));
            dazu(v.colour, sizeof(v.colour));
            dazu(&b.shader, sizeof(b.shader));
            dazu(&b.depthScale, sizeof(b.depthScale));
            dazu(&b.shaderTime, sizeof(b.shaderTime));
        }
    }
    return h;
}

inline std::vector<Schritt> fxVorschau() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("ECHTFX Vorschau: md_am_sith", [] {
        g_app->leftMode = 1;
        if (!loadMapFromArchive("maps/md_am_sith.bsp")) { meldeFehler("ECHTFX Vorschau: maps/md_am_sith.bsp nicht geladen"); }
    }));
    add(warteBis("ECHTFX Vorschau: Vorschau bereit", [] { return g_app->mapBereit; }, 900));
    add(tu("ECHTFX Vorschau: Effektnetze zu festen Zeiten", [] {
        std::vector<EffectInstance> laeufer;
        for (const MapEntity& e : g_app->map.entities) {
            EffectInstance inst;
            if (e.classname != "fx_runner" || !gespawntImSpiel(e) || !fxRunnerAus(e, g_app->map.entities, {}, inst) || inst.startMs < 0.0) { continue; }
            laeufer.push_back(inst);
        }
        if (laeufer.empty()) {
            meldeFehler("ECHTFX Vorschau: keine fx_runner");
            return;
        }
        Camera c;
        for (int k = 0; k < 3; ++k) { c.pos[k] = laeufer.front().origin[k]; }
        c.pos[0] -= 300.0F;
        c.pos[2] += 64.0F;
        c.angles[0] = 10.0F;
        c.angles[1] = 0.0F;
        c.angles[2] = 0.0F;
        float rechts[3];
        float hoch[3];
        c.right(rechts);
        c.up(hoch);
        EffectCull auge;
        for (int k = 0; k < 3; ++k) { auge.viewer[k] = c.pos[k]; }
        auge.haveViewer = true;
        auge.sichtTabelle = false;
        for (const double ms : {5000.0, 10000.0, 20000.0, 40000.0}) {
            const auto bauen = [&](BspMesh& netz) {
                std::vector<EffectInstance> alle = laeufer;
                const std::vector<EffectInstance> folgen = effectFollowUpsAt(alle, ms, &g_app->geo, [](const std::string& n) { return effectByName(n); });
                alle.insert(alle.end(), folgen.begin(), folgen.end());
                netz = buildEffectMesh(alle, ms, rechts, hoch, &g_app->effectShaders, &g_app->geo, &auge);
                return folgen.size();
            };
            BspMesh netz;
            const auto t0 = std::chrono::steady_clock::now();
            const std::size_t folgen = bauen(netz);
            const double erstes = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            const EffektNetzZahlen z = letzteEffektNetzZahlen();
            std::vector<double> mal;
            for (int i = 0; i < 20; ++i) {
                BspMesh n2;
                const auto t1 = std::chrono::steady_clock::now();
                (void)bauen(n2);
                mal.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count());
                if (fxNetzPruefsumme(n2) != fxNetzPruefsumme(netz)) { meldeFehler("ECHTFX Vorschau: dasselbe Netz zweimal verschieden"); }
            }
            std::sort(mal.begin(), mal.end());
            char t[420];
            std::snprintf(t, sizeof(t),
                          "Knopftest: ECHTFX Vorschau t=%.0f: %zu Laeufer, %zu Folgeeffekte, %zu Ecken, %zu Indizes, %zu Stapel, gezogen %zu, Teilchen %zu, "
                          "Pruefsumme %016llx; erster Aufruf %.2f ms, Median aus 20 %.3f ms",
                          ms, laeufer.size(), folgen, netz.verts.size(), netz.indexes.size(), netz.batches.size(), z.gezogen, z.gezeichnet,
                          static_cast<unsigned long long>(fxNetzPruefsumme(netz)), erstes, mal[mal.size() / 2]);
            diag::detail(t);
        }
    }));
    // Die Vorschau zeichnet dieselben Effekte: 240 Bilder vor dem ersten Laeufer, die Zeitleiste je Bild 16 ms weiter. Mittel und p99
    // des Bildabstands, unter Direct3D 12 die vom Abgeber angelegten Ressourcen je Bild.
    add(tu("ECHTFX Vorschau: Kamera vor den ersten Laeufer", [] {
        for (const MapEntity& e : g_app->map.entities) {
            EffectInstance inst;
            if (e.classname != "fx_runner" || !gespawntImSpiel(e) || !fxRunnerAus(e, g_app->map.entities, {}, inst) || inst.startMs < 0.0) { continue; }
            for (int k = 0; k < 3; ++k) { g_app->cam.pos[k] = inst.origin[k]; }
            g_app->cam.pos[0] -= 300.0F;
            g_app->cam.pos[2] += 64.0F;
            g_app->cam.angles[0] = 10.0F;
            g_app->cam.angles[1] = 0.0F;
            g_app->cam.angles[2] = 0.0F;
            break;
        }
        g_app->playMs = 5000.0;
    }));
    add(pause(1.0));
    auto bilder = std::make_shared<std::vector<double>>();
    auto a0 = std::make_shared<render::AbgeberZahlen>();
    add({"ECHTFX Vorschau: 240 Bilder, die Zeit laeuft", [bilder, a0](int b) {
             if (b == 5) { *a0 = render::abgeberZahlen(); }
             if (b > 5) { bilder->push_back(static_cast<double>(ImGui::GetIO().DeltaTime) * 1000.0); }
             g_app->playMs = 5000.0 + 16.0 * b;
             if (b < 245) { return false; }
             const render::AbgeberZahlen a1 = render::abgeberZahlen();
             std::vector<double> v = *bilder;
             std::sort(v.begin(), v.end());
             double summe = 0;
             for (const double x : v) { summe += x; }
             char t[300];
             std::snprintf(t, sizeof(t), "Knopftest: ECHTFX Vorschau zeichnet - Bildabstand Mittel %.2f ms, p99 %.2f ms; Abgeber je Bild %.2f Ressourcen angelegt, %.1f frische Bloecke",
                           v.empty() ? 0.0 : summe / static_cast<double>(v.size()), v.empty() ? 0.0 : v[std::min(v.size() - 1, v.size() * 99 / 100)],
                           static_cast<double>(a1.angelegt - a0->angelegt) / 240.0, static_cast<double>(a1.frischeBloecke - a0->frischeBloecke) / 240.0);
             diag::detail(t);
             return true;
         }});
    return s;
}

// EFXGRENZE (nur auf Wunsch: BHED_TEIL13C_NUR=efxbahn), Messwerkzeug: die Kamera einer Zwischensequenz und die Effekte der
// Mission-Vorschau als Textdatei fuer Y:/werkzeuge/efxgrenze (efxvorrat --szene), dort wird der Vorrat MAX_EFFECTS des Spiels
// nachgespielt. Karte BHED_EFXBAHN_KARTE (Vorgabe maps/md_am_sith.bsp), Skript BHED_EFXBAHN_SKRIPT (ohne Endung, Vorgabe
// scripts/md_am/intro2_sith), Datei BHED_EFXBAHN_AUS. Je 8 ms (com_maxfps 125) eine Zeile "B ms aktiv x y z" (camStateAt, das
// Auge des Schnappschusses im Kameramodus, CG_CAMERA_POS), dazu je Effekt "I art pfad ox oy oz nx ny nz start schleife abstand
// ende samen" (die Laeufer der Vorschau samt der per use gestarteten, Schuesse und Schwerteffekte der Zeitleiste).
inline std::vector<Schritt> efxBahn() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    const auto umgebung = [](const char* n, const char* vorgabe) {
        const char* v = std::getenv(n);
        return std::string(v != nullptr && v[0] != '\0' ? v : vorgabe);
    };
    const std::string karte = umgebung("BHED_EFXBAHN_KARTE", "maps/md_am_sith.bsp");
    const std::string skript = umgebung("BHED_EFXBAHN_SKRIPT", "scripts/md_am/intro2_sith");
    const std::string aus = umgebung("BHED_EFXBAHN_AUS", "");
    add(tu("EFXGRENZE Bahn: Karte " + karte, [karte] {
        g_app->leftMode = 1;
        if (!loadMapFromArchive(karte)) { meldeFehler("EFXGRENZE Bahn: " + karte + " nicht geladen"); }
    }));
    add(warteBis("EFXGRENZE Bahn: Karte bereit", [] { return g_app->mapBereit; }, 900));
    add(tu("EFXGRENZE Bahn: Skript " + skript, [skript] {
        std::string data;
        std::string gefunden;
        for (const char* ext : {".txt", ".icarus", ".ibi", ".IBI"}) {
            if (readFromArchives(skript + ext, data)) {
                gefunden = ext;
                break;
            }
        }
        if (gefunden.empty()) {
            meldeFehler("EFXGRENZE Bahn: " + skript + " nicht im Archiv");
            return;
        }
        const std::size_t strich = skript.find_last_of('/');
        openScriptFromMemory(data, (strich == std::string::npos ? skript : skript.substr(strich + 1)) + gefunden);
        g_app->camTrackValid = false;
        g_app->throughCamera = true;
        g_app->playing = false;
        g_app->playMs = 0.0;
        g_app->audioUpTo = -1.0;
    }));
    add(stufe9c::langeWarten("EFXGRENZE Bahn: Szene aufgebaut", [] { return g_app->camTrackValid && !g_app->mapDirty; }, 20000));
    add(pause(1.0));
    add(tu("EFXGRENZE Bahn: schreiben", [aus] {
        const double dauer = std::max(g_app->camTrack.durationMs, std::min(g_app->timeline.practicalEndMs, 600000.0));
        FILE* f = aus.empty() ? nullptr : std::fopen(aus.c_str(), "w");
        if (f == nullptr) {
            meldeFehler("EFXGRENZE Bahn: Ausgabe nicht beschreibbar (BHED_EFXBAHN_AUS)");
            return;
        }
        std::fprintf(f, "# EFXGRENZE Bahn: Karte %s, Dauer %.0f ms\n", g_app->map.path.c_str(), dauer);
        std::size_t aktiv = 0;
        std::size_t zeilen = 0;
        for (double ms = 0.0; ms <= dauer; ms += 8.0) {
            const CameraState st = camStateAt(ms);
            std::fprintf(f, "B %.0f %d %.2f %.2f %.2f\n", ms, st.enabled ? 1 : 0, st.pos[0], st.pos[1], st.pos[2]);
            aktiv += st.enabled ? 1U : 0U;
            ++zeilen;
        }
        const auto pfadVon = [](const efx::Effect* eff) {
            for (const auto& [p, e] : g_app->effects) {
                if (&e == eff) { return p; }
            }
            return std::string("?");
        };
        const auto schreibe = [&](const char* art, const EffectInstance& i) {
            std::fprintf(f, "I %s %s %.3f %.3f %.3f %.5f %.5f %.5f %.3f %d %.3f %.3f %u\n", art, pfadVon(i.effect).c_str(), i.origin[0], i.origin[1],
                         i.origin[2], i.normal[0], i.normal[1], i.normal[2], i.startMs, i.loops ? 1 : 0, static_cast<double>(i.intervalMs), i.endMs, i.seed);
        };
        for (const EffectInstance& i : g_app->effectRunners) { schreibe("laeufer", i); }
        std::set<std::string> gesehen;
        std::size_t einmal = 0;
        for (double ms = 0.0; ms <= dauer; ms += 50.0) {
            std::vector<EffectInstance> neu = shotEffectsAt(ms);
            const std::vector<EffectInstance> schwert = saberEffekteBei(ms);
            neu.insert(neu.end(), schwert.begin(), schwert.end());
            for (const EffectInstance& i : neu) {
                char k[160];
                std::snprintf(k, sizeof(k), "%p %.1f %.1f %.1f %.1f", static_cast<const void*>(i.effect), i.startMs, static_cast<double>(i.origin[0]),
                              static_cast<double>(i.origin[1]), static_cast<double>(i.origin[2]));
                if (!gesehen.insert(k).second) { continue; }
                schreibe("einmal", i);
                ++einmal;
            }
        }
        std::fclose(f);
        char t[300];
        std::snprintf(t, sizeof(t), "Knopftest: EFXGRENZE Bahn %s: %zu Zeilen (Kamera aktiv in %zu), %zu Laeufer, %zu Schuss-/Schwerteffekte -> %s",
                      g_app->map.path.c_str(), zeilen, aktiv, g_app->effectRunners.size(), einmal, aus.c_str());
        diag::detail(t);
    }));
    return s;
}

// EFXGRENZE Teil 2: Effekte wie im Spiel in der Mission-Vorschau (gui/app_effektvorrat.cpp: Vorrat MAX_EFFECTS 1200, ein fx_runner
// nur im Schnappschuss, cullrange). Je Fall dasselbe Netz der Effekte mit dem Schalter an und aus (aus = wie bis rc613): Teilchen im
// Netz (gezogen), Ecken, Pruefsumme, der Vorrat, wie viele Laeufer gerade spielen. Rot ist "aus" (das alte Verhalten), gruen "an".
struct VorratZaehlung {
    std::size_t gezogen = 0;
    std::size_t ecken = 0;
    std::uint64_t pruef = 0;
    int aktiv = -1;
    std::size_t geraeumt = 0;
    std::size_t laeufer = 0;
    std::size_t spielen = 0;
};
inline VorratZaehlung vorratZaehlen(double ms, bool an) {
    VorratZaehlung z;
    g_app->effekteWieImSpiel = an;
    effektVorratVorschau(ms);
    std::vector<EffectInstance> alle = g_app->effectRunners;
    const std::vector<EffectInstance> schuesse = shotEffectsAt(ms);
    alle.insert(alle.end(), schuesse.begin(), schuesse.end());
    const std::vector<EffectInstance> schwert = saberEffekteBei(ms);
    alle.insert(alle.end(), schwert.begin(), schwert.end());
    effektVorratAnhaengen(alle);
    const std::vector<EffectInstance> folgen = effectFollowUpsAt(alle, ms, &g_app->geo, [](const std::string& n) { return effectByName(n); });
    alle.insert(alle.end(), folgen.begin(), folgen.end());
    float rechts[3];
    float hoch[3];
    g_app->cam.right(rechts);
    g_app->cam.up(hoch);
    EffectCull auge;
    for (int k = 0; k < 3; ++k) { auge.viewer[k] = g_app->cam.pos[k]; }
    auge.haveViewer = true;
    auge.sichtTabelle = false;
    const BspMesh netz = buildEffectMesh(alle, ms, rechts, hoch, &g_app->effectShaders, &g_app->geo, &auge);
    z.gezogen = letzteEffektNetzZahlen().gezogen;
    z.ecken = netz.verts.size();
    z.pruef = fxNetzPruefsumme(netz);
    const EffektVorrat* v = effektVorratDerVorschau();
    if (v != nullptr) {
        z.aktiv = v->zahlen().aktiv;
        z.geraeumt = v->zahlen().geraeumt;
    }
    for (const EffectInstance& i : g_app->effectRunners) {
        if (i.effect == nullptr || !i.loops || i.intervalMs <= 1.0F || ms < i.startMs) { continue; }
        ++z.laeufer;
        const double began = i.startMs + std::floor((ms - i.startMs) / static_cast<double>(i.intervalMs)) * static_cast<double>(i.intervalMs);
        if (v == nullptr || i.vorratQuelle < 0 || !v->durchgangGestrichen(i.vorratQuelle, began)) { ++z.spielen; }
    }
    return z;
}
inline std::string vorratText(const VorratZaehlung& z) {
    char t[220];
    std::snprintf(t, sizeof(t), "%zu Teilchen, %zu Ecken, Pruefsumme %016llx, Vorrat %d (%zu geraeumt), %zu von %zu Laeufern spielen", z.gezogen, z.ecken,
                  static_cast<unsigned long long>(z.pruef), z.aktiv, z.geraeumt, z.spielen, z.laeufer);
    return t;
}
// Karte in die Mission-Vorschau, optional ein Skript dazu (wie der Messteil efxbahn)
inline void vorratKarte(std::vector<Schritt>& s, const std::string& karte, const std::string& skript) {
    s.push_back(tu("EFXGRENZE: Karte " + karte, [karte] {
        g_app->leftMode = 1;
        g_app->throughCamera = false;
        g_app->playing = false;
        if (!loadMapFromArchive(karte)) { meldeFehler("EFXGRENZE: " + karte + " nicht geladen"); }
    }));
    s.push_back(warteBis("EFXGRENZE: Karte bereit " + karte, [] { return g_app->mapBereit; }, 900));
    if (!skript.empty()) {
        s.push_back(tu("EFXGRENZE: Skript " + skript, [skript] {
            std::string data;
            std::string gefunden;
            for (const char* ext : {".txt", ".icarus", ".ibi", ".IBI"}) {
                if (readFromArchives(skript + ext, data)) {
                    gefunden = ext;
                    break;
                }
            }
            if (gefunden.empty()) {
                meldeFehler("EFXGRENZE: " + skript + " nicht im Archiv");
                return;
            }
            const std::size_t strich = skript.find_last_of('/');
            openScriptFromMemory(data, (strich == std::string::npos ? skript : skript.substr(strich + 1)) + gefunden);
            g_app->camTrackValid = false;
            g_app->playing = false;
            g_app->playMs = 0.0;
        }));
    }
    const bool mitSkript = !skript.empty();
    s.push_back(stufe9c::langeWarten("EFXGRENZE: Szene aufgebaut " + karte, [mitSkript] {
        return g_app->mapBereit && !g_app->mapDirty && (!mitSkript || g_app->camTrackValid);
    }, 20000));
    s.push_back(pause(1.0));
}

inline std::vector<Schritt> efxVorrat() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    const bool vorher = g_app->effekteWieImSpiel;
    auto an = std::make_shared<VorratZaehlung>();
    auto aus = std::make_shared<VorratZaehlung>();
    const auto paar = [an, aus](const std::string& was, double ms) {
        *aus = vorratZaehlen(ms, false);
        *an = vorratZaehlen(ms, true);
        diag::detail("Knopftest: EFXGRENZE " + was + " aus: " + vorratText(*aus));
        diag::detail("Knopftest: EFXGRENZE " + was + " an:  " + vorratText(*an));
        float a[3];
        char welche = '?';
        effektVorratAuge(ms, a, &welche);
        char t[160];
        std::snprintf(t, sizeof(t), "Knopftest: EFXGRENZE %s Auge %c %.0f %.0f %.0f", was.c_str(), welche, a[0], a[1], a[2]);
        diag::detail(t);
    };
    // 1. md_extra: 42 black_smoke2, vom Spielerstart alle im PVS - der Vorrat laeuft ueber (Messung: das Spiel will ~5080)
    vorratKarte(s, "maps/md_extra.bsp", "");
    add(tu("EFXGRENZE: md_extra zu 20 s, Schalter aus und an", [paar] { paar("md_extra 20 s", 20000.0); }));
    add(pruefe("EFXGRENZE: md_extra - wie im Spiel hoechstens 1200 Primitive im Vorrat und im Bild (aus: alle, ueber 4000)", [an, aus] {
        return an->aktiv >= 1100 && an->aktiv <= kEffektVorratSp && an->gezogen <= kEffektVorratSp + kEffektVorratSp / 20 && an->geraeumt > 0U &&
               aus->gezogen > 4000U && aus->aktiv < 0;
    }));
    // 2. md_am_sith: vom Spielerstart sind ein Teil der Laeufer ausserhalb des PVS (Messung: 30 % der Ereignisse)
    vorratKarte(s, "maps/md_am_sith.bsp", "");
    add(tu("EFXGRENZE: md_am_sith zu 20 s, Schalter aus und an", [paar] { paar("md_am_sith 20 s", 20000.0); }));
    add(pruefe("EFXGRENZE: md_am_sith - die Laeufer ausserhalb des PVS spielen nicht, ihre Teilchen fehlen (aus: alle spielen)", [an, aus] {
        return an->laeufer > 0U && an->spielen < an->laeufer && aus->spielen == aus->laeufer && an->gezogen < aus->gezogen;
    }));
    // 3. md_afif/cutscene2_jedi: alle Laeufer im PVS der Kamera, nie ueber 1200, kein cullrange - nichts gestrichen, dasselbe Netz
    vorratKarte(s, "maps/md_afif_jedi.bsp", "scripts/md_afif/cutscene2_jedi");
    auto gleich = std::make_shared<int>(0);
    add(tu("EFXGRENZE: md_afif cutscene2 zu 4, 8, 12 s, Schalter aus und an", [paar, an, aus, gleich] {
        *gleich = 0;
        for (const double ms : {4000.0, 8000.0, 12000.0}) {
            paar("md_afif cutscene2 " + std::to_string(static_cast<int>(ms / 1000.0)) + " s", ms);
            if (an->pruef == aus->pruef && an->ecken == aus->ecken && an->gezogen == aus->gezogen && an->geraeumt == 0U) { ++*gleich; }
        }
    }));
    add(pruefe("EFXGRENZE: md_afif cutscene2 - wo nichts gestrichen wird, ist das Netz mit und ohne Schalter dasselbe (3 von 3)", [gleich] { return *gleich == 3; }));
    // 4. md_ga/intro_jedi: das Gefecht am Ende (Messung: ab 49,5 s will das Spiel bis 4131)
    vorratKarte(s, "maps/md_ga_jedi.bsp", "scripts/md_ga/intro_jedi");
    auto erst = std::make_shared<VorratZaehlung>();
    add(tu("EFXGRENZE: md_ga intro zu 52 s, Schalter aus und an", [paar, an, erst] {
        paar("md_ga intro 52 s", 52000.0);
        *erst = *an;
    }));
    add(pruefe("EFXGRENZE: md_ga intro im Gefecht - hoechstens 1200 im Vorrat, die Einschlaege werden geraeumt (aus: ein Vielfaches)", [an, aus] {
        return an->aktiv <= kEffektVorratSp && an->gezogen <= kEffektVorratSp + kEffektVorratSp / 20 && an->geraeumt > 0U && aus->gezogen > 2U * an->gezogen;
    }));
    // Springen und Zurueckspulen: 52 s -> 20 s -> 52 s gibt dasselbe Netz; eine frische Buchhaltung (Schalter aus und an) ebenso
    auto spring = std::make_shared<std::array<std::uint64_t, 2>>();
    add(tu("EFXGRENZE: md_ga intro springen 52 -> 20 -> 52 s und frisch", [spring] {
        (void)vorratZaehlen(20000.0, true);
        (*spring)[0] = vorratZaehlen(52000.0, true).pruef;
        g_app->effekteWieImSpiel = false;
        effektVorratVorschau(52000.0);
        (*spring)[1] = vorratZaehlen(52000.0, true).pruef;
    }));
    add(pruefe("EFXGRENZE: Springen und frisch rechnen ergeben dasselbe Netz", [spring, erst] { return (*spring)[0] == erst->pruef && (*spring)[1] == erst->pruef; }));
    // Tempo (nur gemessen): die Buchhaltung je Bild beim Abspielen (16 ms je Bild) und ein Sprung ueber die ganze Szene
    add(tu("EFXGRENZE: md_ga intro Tempo der Buchhaltung", [] {
        g_app->effekteWieImSpiel = true;
        effektVorratVorschau(0.0);
        std::vector<double> mal;
        for (double ms = 0.0; ms <= 54000.0; ms += 16.0) {
            const auto t0 = std::chrono::steady_clock::now();
            effektVorratVorschau(ms);
            mal.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count());
        }
        std::sort(mal.begin(), mal.end());
        double summe = 0;
        for (const double x : mal) { summe += x; }
        const auto t1 = std::chrono::steady_clock::now();
        effektVorratVorschau(1000.0);
        const double zurueck = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
        const auto t2 = std::chrono::steady_clock::now();
        effektVorratVorschau(54000.0);
        const double vor = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t2).count();
        char t[260];
        std::snprintf(t, sizeof(t), "Knopftest: EFXGRENZE Tempo md_ga intro: je Bild (16 ms) Mittel %.1f us, Median %.1f us, p99 %.1f us; Sprung auf 1 s %.2f ms, "
                      "zurueck auf 54 s %.2f ms",
                      summe / static_cast<double>(mal.size()), mal[mal.size() / 2], mal[mal.size() * 99 / 100], zurueck, vor);
        diag::detail(t);
    }));
    add(tu("EFXGRENZE: Schalter wie vorher", [vorher] {
        g_app->effekteWieImSpiel = vorher;
        g_app->mapDirty = true;
    }));
    return s;
}

// EFXGRENZE (nur auf Wunsch: BHED_TEIL13C_NUR=efxspeicher), Messteil: der Arbeitsspeicher nach jedem Laden der Karten des Blocks
// efxVorrat, je mit 60 gezeichneten Bildern zur Zeit 20 s (bzw. 52 s in md_ga) - ob das Programm Speicher von Karte zu Karte haelt.
inline void efxSpeicherZeile(const std::string& wann) {
    const platform::ProzessStand p = platform::prozessStand();
    char z[200];
    std::snprintf(z, sizeof(z), "Knopftest: EFXGRENZE Speicher %s | Arbeitssatz %lld MB, privat %lld MB, Spitze %lld MB", wann.c_str(),
                  static_cast<long long>(p.arbeitBytes / 1048576), static_cast<long long>(p.privatBytes / 1048576), static_cast<long long>(p.spitzeBytes / 1048576));
    diag::detail(z);
}
inline std::vector<Schritt> efxSpeicher() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("EFXGRENZE Speicher: Anfang", [] {
        if (const char* v = std::getenv("BHED_EFX_SCHALTER"); v != nullptr && v[0] != '\0') { g_app->effekteWieImSpiel = v[0] == '1'; }
        efxSpeicherZeile("am Anfang");
    }));
    const std::vector<std::array<std::string, 3>> faelle = {{"maps/md_extra.bsp", "", "20000"},
                                                            {"maps/md_am_sith.bsp", "", "20000"},
                                                            {"maps/md_afif_jedi.bsp", "scripts/md_afif/cutscene2_jedi", "8000"},
                                                            {"maps/md_ga_jedi.bsp", "scripts/md_ga/intro_jedi", "52000"},
                                                            {"maps/md_extra.bsp", "", "20000"}};
    for (const auto& f : faelle) {
        const std::string karte = f[0];
        const std::string skript = f[1];
        const double ms = std::atof(f[2].c_str());
        add(tu("EFXGRENZE Speicher: Karte " + karte, [karte] {
            g_app->leftMode = 1;
            g_app->throughCamera = false;
            g_app->playing = false;
            if (!loadMapFromArchive(karte)) { meldeFehler("EFXGRENZE Speicher: " + karte + " nicht geladen"); }
        }));
        add(warteBis("EFXGRENZE Speicher: Karte bereit " + karte, [] { return g_app->mapBereit; }, 900));
        if (!skript.empty()) {
            add(tu("EFXGRENZE Speicher: Skript " + skript, [skript] {
                std::string data;
                std::string gefunden;
                for (const char* ext : {".txt", ".icarus", ".ibi", ".IBI"}) {
                    if (readFromArchives(skript + ext, data)) {
                        gefunden = ext;
                        break;
                    }
                }
                if (gefunden.empty()) { return; }
                const std::size_t strich = skript.find_last_of('/');
                openScriptFromMemory(data, (strich == std::string::npos ? skript : skript.substr(strich + 1)) + gefunden);
                g_app->camTrackValid = false;
                g_app->playing = false;
            }));
        }
        const bool mitSkript = !skript.empty();
        add(stufe9c::langeWarten("EFXGRENZE Speicher: Szene " + karte, [mitSkript] {
            return g_app->mapBereit && !g_app->mapDirty && (!mitSkript || g_app->camTrackValid);
        }, 20000));
        add({"EFXGRENZE Speicher: 60 Bilder " + karte, [ms](int b) {
                 g_app->throughCamera = true;
                 g_app->playMs = ms + 16.0 * b;
                 g_app->mapDirty = true;
                 return b >= 60;
             }});
        add(pause(0.5));
        add(tu("EFXGRENZE Speicher: nach " + karte, [karte] { efxSpeicherZeile("nach " + karte); }));
    }
    return s;
}

inline std::vector<Schritt> schritte() {
    if (const char* nur = std::getenv("BHED_TEIL13C_NUR"); nur != nullptr && std::strcmp(nur, "fxvorschau") == 0) { return fxVorschau(); }
    if (const char* nur = std::getenv("BHED_TEIL13C_NUR"); nur != nullptr && std::strcmp(nur, "efxspeicher") == 0) { return efxSpeicher(); }
    if (const char* nur = std::getenv("BHED_TEIL13C_NUR"); nur != nullptr && std::strcmp(nur, "efxvorrat") == 0) { return efxVorrat(); }
    if (const char* nur = std::getenv("BHED_TEIL13C_NUR"); nur != nullptr && std::strcmp(nur, "efxbahn") == 0) { return efxBahn(); }
    std::vector<Schritt> s = stufe9c::einrichten();
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto bild = std::make_shared<stufe9c::Bild>();
    auto warten = [&add](const std::string& was) {
        add(warteBis("Teil 13c: Texturen " + was, [] { return ke::kameraBilderFertig(); }, 20000));
        add(pause(1.5));
        add(stufe9c::langeWarten("Teil 13c: Spielbild " + was, [] { return ke::editor().echtLicht.spielbildGezeigt; }, 20000));
        add(tu("Teil 13c: feste Zeit " + was, [] { ke::spielbildZeitFest(10.0); }));
        add(pause(0.3));
    };

    // 1. duel_deathstar, hinten die Druckschotten *6/*7 (func_door ohne START_OPEN, targetname blastdoorclose_door): das
    // Spiel zeichnet sie an ihrer Entity in der Anfangsstellung pos1, also zu (InitMover). Ihre Flaechen stehen in der .bsp
    // in einem eigenen Blatt ausserhalb des Baums der Welt; das Spielbild nahm sie mit der Welt und verdeckte sie ueber das
    // PVS jenes Blatts - ein offener heller Durchgang. Spiel 16,5 18,3 21,0.
    add(teil13b::vorlage("duel_deathstar", {32.0F, -5112.0F, 84.25F, 0.0F, 90.0F}));
    warten("duel_deathstar");
    add(tu("Teil 13c: Bild duel_deathstar", [bild] { teil13b::bildLesen(*bild, "k13c_deathstar"); }));
    add(pruefe("Teil 13c: Brush-Modelle an ihrer Entity - die geschlossenen Schotten von duel_deathstar wie im Spiel (16,5 18,3 21,0, hoechstens 5 % daneben)",
               [bild] {
                   const auto b = teil11::mittel(*bild, 900, 680, 1015, 765);
                   diag::detail("Knopftest: Teil 13c Schotten " + teil11::text3(b));
                   return bild->breite == 1920 && teil11::nahAm(b, {16.5, 18.3, 21.0}, 0.05);
               }));

    // 2. duel_mustafar, die Doppeltuer *35..*38 (func_door ohne targetname, lip 24): im Spiel zu, im Spielbild fehlte sie
    // (derselbe Grund). Spiel 53,8 39,5 30,7.
    add(teil13b::vorlage("duel_mustafar", {688.0F, 2256.0F, 76.25F, 0.0F, 270.0F}));
    warten("duel_mustafar");
    add(tu("Teil 13c: Bild duel_mustafar", [bild] { teil13b::bildLesen(*bild, "k13c_mustafar"); }));
    add(pruefe("Teil 13c: Brush-Modelle an ihrer Entity - die Tuer von duel_mustafar wie im Spiel (53,8 39,5 30,7, hoechstens 5 % daneben)", [bild] {
        const auto b = teil11::mittel(*bild, 520, 450, 780, 900);
        diag::detail("Knopftest: Teil 13c Tuer " + teil11::text3(b));
        return teil11::nahAm(b, {53.8, 39.5, 30.7}, 0.05);
    }));

    // 3. Patch-LOD an Movern: duel_jeditemple (Kamera aus dem Selbsttest leistung) hat Tueren mit Patches (*55: 73).
    // RB_SurfaceGrid waehlt ihre Spalten und Zeilen nach dem Abstand von lodOrigin, den LodErrorForVolume mit der
    // Stellung der Entity in die Welt rechnet - vorher nahmen Mover das volle Gitter.
    auto lodVorher = std::make_shared<std::uint64_t>(0);
    add(tu("Teil 13c: Patch-LOD der Mover zaehlen", [lodVorher] { *lodVorher = gpu::moverPatchLodAenderungen(); }));
    add(teil13b::vorlage("duel_jeditemple", {-1250.0F, -20.0F, -1113.75F, 0.0F, 90.0F}));
    warten("duel_jeditemple");
    add(pruefe("Teil 13c: Patches an Movern - Gitter nach Abstand wie die Welt (RB_SurfaceGrid mit der Stellung der Entity)", [lodVorher] {
        const std::uint64_t lod = gpu::moverPatchLodAenderungen() - *lodVorher;
        diag::detail("Knopftest: Teil 13c Mover-Patches nach Abstand neu " + std::to_string(lod) + ", Modelle im Bild " +
                     std::to_string(ke::spielbildStand().modelle));
        // Endrunde rc608: gemessen 166 (sieben Laeufe gleich); verlangt die Haelfte.
        return lod >= 166U / 2U;
    }));

    // 4. surfaceSprites im Spielbild ueber denselben Code wie die Vorschau (grasNetzFuer, RB_DrawSurfaceSprites):
    // duel_yavin, ueber der groessten Flaeche mit surfaceSprites (grasTestZiel), 72 Einheiten hoch, 30 Grad nach unten,
    // Gier 45, Zeit 0. Die Vorschau rechnet fuer dieselbe Kamera ihre Halme; das Spielbild muss gleich viele bauen (die
    // Zahl haengt nicht am Bildwinkel: RB_DrawSurfaceSprites laesst nur Flaechen hinter dem Auge und ausser Reichweite weg)
    // und sie zeichnen (Bild mit gegen ohne Halme).
    auto vorschauHalme = std::make_shared<int>(0);
    for (Schritt& x : yavinSzene(vorschauHalme)) { s.push_back(std::move(x)); }
    add(tu("Teil 13c: Zeit 0, ohne Halme", [] {
        ke::spielbildZeitFest(0.0);
        g_app->zeigeGras = false;
    }));
    add(pause(0.3));
    auto ohneHalme = std::make_shared<stufe9c::Bild>();
    add(tu("Teil 13c: Bild duel_yavin ohne Halme", [ohneHalme] { teil13b::bildLesen(*ohneHalme, "k13c_yavin_ohne"); }));
    add(tu("Teil 13c: Halme an", [] { g_app->zeigeGras = true; }));
    add(pause(0.3));
    add(tu("Teil 13c: Bild duel_yavin", [bild] { teil13b::bildLesen(*bild, "k13c_yavin"); }));
    add(pruefe("Teil 13c: surfaceSprites im Spielbild - so viele Halme wie die Vorschau fuer dieselbe Kamera, sichtbar", [bild, ohneHalme, vorschauHalme] {
        const int editor = ke::spielbildStand().grasVierecke;
        long anders = 0;
        const std::size_t n = std::min(bild->rgba.size(), ohneHalme->rgba.size()) / 4U;
        for (std::size_t i = 0; i < n; ++i) {
            const int d = std::abs(int(bild->rgba[i * 4]) - int(ohneHalme->rgba[i * 4])) + std::abs(int(bild->rgba[i * 4 + 1]) - int(ohneHalme->rgba[i * 4 + 1])) +
                          std::abs(int(bild->rgba[i * 4 + 2]) - int(ohneHalme->rgba[i * 4 + 2]));
            if (d > 24) { ++anders; }
        }
        const double anteil = n > 0U ? static_cast<double>(anders) / static_cast<double>(n) : 0.0;
        diag::detail("Knopftest: Teil 13c Halme Spielbild " + std::to_string(editor) + ", Vorschau " + std::to_string(*vorschauHalme) +
                     ", Bildpunkte anders " + std::to_string(anteil * 100.0) + " %");
        return editor > 50 && editor == *vorschauHalme && anteil > 0.02;
    }));

    // 5. fx_runner im Spielbild ueber denselben Code wie die Vorschau (fxRunnerAus, effectFollowUpsAt, buildEffectMesh):
    // md_am_sith, die Kamera 300 Einheiten seitlich eines waagerechten Dampfstrahls (fx_runner mit target, ohne use), Zeit 10 s. Die
    // Rechnung der Vorschau (Laeufer aus der Karte der Vorschau, ihre Dateien und Shaderplaetze) ergibt fuer dieselbe
    // Kamera dasselbe Netz; das Spielbild zeichnet es (Bild mit gegen ohne Effekte).
    auto vorschauEcken = std::make_shared<std::size_t>(0);
    for (Schritt& x : amSithSzene(vorschauEcken)) { s.push_back(std::move(x)); }
    // EFXGRENZE: hier wird der Weg des Netzes verglichen (die Vorschau rechnet ohne Buchhaltung des Vorrats) - der Schalter Effects as
    // in game ist dafuer aus; was er im Spielbild aendert, prueft stufe9d (efxSpielbild)
    auto wieImSpiel = std::make_shared<bool>(true);
    add(tu("Teil 13c: Zeit 10 s, ohne Effekte", [wieImSpiel] {
        ke::spielbildZeitFest(10.0);
        g_app->showEffects = false;
        *wieImSpiel = g_app->effekteWieImSpiel;
        g_app->effekteWieImSpiel = false;
    }));
    add(pause(0.3));
    auto ohneFx = std::make_shared<stufe9c::Bild>();
    add(tu("Teil 13c: Bild md_am_sith ohne Effekte", [ohneFx] { teil13b::bildLesen(*ohneFx, "k13c_amsith_ohne"); }));
    add(tu("Teil 13c: Effekte an", [] { g_app->showEffects = true; }));
    add(pause(0.3));
    add(tu("Teil 13c: Bild md_am_sith", [bild] { teil13b::bildLesen(*bild, "k13c_amsith"); }));
    add(pruefe("Teil 13c: fx_runner im Spielbild - dasselbe Effektnetz wie die Vorschau fuer dieselbe Kamera, sichtbar", [bild, ohneFx, vorschauEcken] {
        const ke::SpielbildStand st = ke::spielbildStand();
        long anders = 0;
        for (std::size_t i = 0; i + 3 < bild->rgba.size() && i + 3 < ohneFx->rgba.size(); i += 4) {
            if (bild->rgba[i] != ohneFx->rgba[i] || bild->rgba[i + 1] != ohneFx->rgba[i + 1] || bild->rgba[i + 2] != ohneFx->rgba[i + 2]) { ++anders; }
        }
        diag::detail("Knopftest: Teil 13c Effekte Spielbild " + std::to_string(st.effektLaeufer) + " Laeufer, " + std::to_string(st.effektEcken) +
                     " Ecken, Vorschau " + std::to_string(*vorschauEcken) + " Ecken, Bildpunkte anders " + std::to_string(anders));
        return st.effektEcken > 0 && static_cast<std::size_t>(st.effektEcken) == *vorschauEcken && anders > 0;
    }));
    add(tu("Teil 13c: Effects as in game wie vorher", [wieImSpiel] { g_app->effekteWieImSpiel = *wieImSpiel; }));

    // 6. Himmelsportal, ein Blick, in dem das Portal etwas anderes zeigt als die Himmelsbox: duel_invisible_hand vom
    // Spielerstart der Duelle aus (Spiel SP/g13c/erg/spiel_ih_1.png, viewpos 8620 560 -6899, Blick 0): hinter den Scheiben
    // die Schiffe der Portalszene (CG_DrawSkyBoxPortal). Spiel: Schiff links 65,7 69,9 70,7, Sternzerstoerer rechts
    // 51,2 46,9 53,5, Streifen oben rechts 60,6 47,4 33,9. Ohne Portal stuende dort die Himmelsbox.
    add(teil13b::vorlage("duel_invisible_hand", {8620.0F, 560.0F, -6899.0F, 0.0F, 0.0F}));
    warten("duel_invisible_hand");
    add(tu("Teil 13c: Bild duel_invisible_hand", [bild] { teil13b::bildLesen(*bild, "k13c_ih"); }));
    add(pruefe("Teil 13c: misc_skyportal - die Schiffe der Portalszene hinter den Scheiben wie im Spiel (je hoechstens 5 % daneben)", [bild] {
        const auto links = teil11::mittel(*bild, 120, 560, 600, 800);
        const auto rechts = teil11::mittel(*bild, 1060, 620, 1500, 780);
        const auto streifen = teil11::mittel(*bild, 1440, 120, 1700, 420);
        diag::detail("Knopftest: Teil 13c Portal Schiff " + teil11::text3(links) + ", Zerstoerer " + teil11::text3(rechts) + ", Streifen " +
                     teil11::text3(streifen) + ", Effekte im Portal " + std::to_string(ke::spielbildStand().portalEffektEcken) + " Ecken");
        return ke::spielbildStand().himmelPortal && teil11::nahAm(links, {65.7, 69.9, 70.7}, 0.05) && teil11::nahAm(rechts, {51.2, 46.9, 53.5}, 0.05) &&
               teil11::nahAm(streifen, {60.6, 47.4, 33.9}, 0.05);
    }));

    add(tu("Teil 13c: aufraeumen", [] {
        ke::spielbildZeitFest(-1.0);
        ke::vorlageEntfernen();
        ke::Editor& ed = ke::editor();
        ed.kamFenster.messBreite = 0;
        ed.kamFenster.messHoehe = 0;
        ed.filterMaske = 0;
    }));
    return s;
}

}  // namespace teil13c
