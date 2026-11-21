// selbsttest_karte9d.inc - Stufe 9d des Karten-Editors: Echtzeit-Ansicht mit Nebel, Effekten und
// Skyportal, misc_model werfen Schatten, Shader live bearbeiten, Patch-Bruecke.
//
// Eingebunden in gui/selbsttest_handbuch.inc (nach Stufe 9c). Allein: BHED_KARTE_NUR=stufe9d.
// Die Testkarten schreibt der Lauf selbst; der Testshader (Nebel) liegt im Import-Ordner
// (<Einstellungen>/import/shaders/bhed9d_test.shader) - nie im Spielordner.
namespace stufe9d {

namespace ke = karteneditor;

// JA liest die Shader aus shaders/ (shaderpath in ja.game)
std::string importShaderPfad() { return platform::settingsDirectory() + "\\import\\shaders\\bhed9d_test.shader"; }

// tiefe: distanceToOpaque (NEBEL613: 4096 fuer den Nebel nahe am Auge)
std::string nebelShaderText(float r, float g, float b, int tiefe = 256) {
    char z[600];
    std::snprintf(z, sizeof(z),
                  "// Stufe 9d, Selbsttest: Nebel wie im Spiel\n"
                  "textures/bhed9d/nebel\n{\n\tqer_editorimage textures/system/caulk\n\tsurfaceparm nolightmap\n\tsurfaceparm nonsolid\n"
                  "\tsurfaceparm trans\n\tsurfaceparm fog\n\tfogparms ( %.2f %.2f %.2f ) %d\n}\n",
                  static_cast<double>(r), static_cast<double>(g), static_cast<double>(b), tiefe);
    return z;
}

void nebelShaderSchreiben(float r, float g, float b, int tiefe = 256) {
    std::error_code ec;
    std::filesystem::create_directories(bhed::utf8Pfad(platform::settingsDirectory() + "\\import\\shaders"), ec);
    std::ofstream f(bhed::utf8Pfad(importShaderPfad()), std::ios::binary | std::ios::trunc);
    f << nebelShaderText(r, g, b, tiefe);
}

std::string raumKarte() { return karteTestPfad("s9d_raum.map"); }

// Ein geschlossener Steinraum (1024 x 1024, 512 hoch) mit einem Punktlicht; nebel: ein Nebelpinsel
// ueber dem Boden (128 hoch); global: worldspawn "_fog"
void raumSchreiben(bool nebel, bool global, const std::string& extra = std::string()) {
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    const auto quader = [&](const karte::Vektor3f& mitte, const karte::Vektor3f& halb, const char* shader) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, halb), shader, proj, k.kontext);
        welt->kindEinfuegen(p);
        return p;
    };
    const char* stein = "textures/yavin/temple_stone2";
    quader(karte::Vektor3f(0, 0, -8), karte::Vektor3f(528, 528, 8), stein);
    quader(karte::Vektor3f(0, 0, 520), karte::Vektor3f(528, 528, 8), stein);
    quader(karte::Vektor3f(-520, 0, 256), karte::Vektor3f(8, 512, 256), stein);
    quader(karte::Vektor3f(520, 0, 256), karte::Vektor3f(8, 512, 256), stein);
    quader(karte::Vektor3f(0, -520, 256), karte::Vektor3f(512, 8, 256), stein);
    quader(karte::Vektor3f(0, 520, 256), karte::Vektor3f(512, 8, 256), stein);
    if (nebel) { quader(karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/bhed9d/nebel"); }
    if (global) { welt->setzen("_fog", "textures/bhed9d/nebel"); }
    welt->setzen("_ambient", "60");
    auto licht = k.neueEntitaet("light", false);
    licht->setzen("origin", "0 0 400");
    licht->setzen("light", "800");
    k.entitaetEinfuegen(licht);
    auto start = k.neueEntitaet("info_player_start", false);
    start->setzen("origin", "-400 -400 24");
    k.entitaetEinfuegen(start);
    std::string text;
    (void)karte::karteSpeichern(raumKarte(), k, false);
    if (!extra.empty()) {
        std::ofstream f(bhed::utf8Pfad(raumKarte()), std::ios::binary | std::ios::app);
        f << extra;
    }
}

// Mittel der Farbe (0..255) in einem Fenster um die Bildmitte
std::array<double, 3> mittelFarbe(int halb = 8, int dx = 0, int dy = 0) {
    std::array<double, 3> r{-1, -1, -1};
    std::vector<unsigned char> b;
    int w = 0;
    int h = 0;
    if (!ke::kameraBild(b, w, h) || w < 64 || h < 64) { return r; }
    double s[3] = {0, 0, 0};
    int n = 0;
    for (int y = h / 2 + dy - halb; y < h / 2 + dy + halb; ++y) {
        for (int x = w / 2 + dx - halb; x < w / 2 + dx + halb; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4U;
            for (int c = 0; c < 3; ++c) { s[c] += b[i + static_cast<std::size_t>(c)]; }
            ++n;
        }
    }
    for (int c = 0; c < 3; ++c) { r[static_cast<std::size_t>(c)] = s[c] / n; }
    return r;
}

std::string farbText(const std::array<double, 3>& f) {
    char z[96];
    std::snprintf(z, sizeof(z), "%.1f %.1f %.1f", f[0], f[1], f[2]);
    return z;
}

Schritt raumOeffnen(const std::string& was, bool nebel, bool global, const std::string& extra = std::string()) {
    return tu("Stufe 9d: " + was, [nebel, global, extra] {
        karteDialogeZu();
        raumSchreiben(nebel, global, extra);
        (void)ke::karteOeffnen(raumKarte());
        ke::Editor& e = ke::editor();
        e.kameraE.modus = karte::KameraModus::Textur;
        e.echtLicht.an = true;
        e.echtLicht.backen = false;
        e.kamera.ursprung = karte::Vektor3f(0, 0, 300);
        e.kamera.winkel = karte::Vektor3f(-89.0F, 0.0F, 0.0F);
    });
}

// NEBEL613: derselbe Raum mit eigener Kamera (winkel: Neigung, Drehung, Rollen)
Schritt raumOeffnenBei(const std::string& was, bool nebel, const karte::Vektor3f& ursprung, const karte::Vektor3f& winkel,
                       const std::string& extra = std::string()) {
    return tu("Stufe 9d: " + was, [nebel, ursprung, winkel, extra] {
        karteDialogeZu();
        raumSchreiben(nebel, false, extra);
        (void)ke::karteOeffnen(raumKarte());
        ke::Editor& e = ke::editor();
        e.kameraE.modus = karte::KameraModus::Textur;
        e.echtLicht.an = true;
        e.echtLicht.backen = false;
        e.kamera.ursprung = ursprung;
        e.kamera.winkel = winkel;
    });
}

// NEBEL613: die Nebel des Raums mit dem Testshader (fogParms 0.1 0.9 0.1, Tiefe tiefe)
std::vector<karte::EchtNebel> raumNebel(float tiefe) {
    return karte::echtNebelSammeln(ke::editor().karte, [tiefe](const std::string& sh) {
        karte::EchtNebelShader r;
        if (sh == "textures/bhed9d/nebel") {
            r.nebel = true;
            r.farbe = karte::Vektor3f(0.1F, 0.9F, 0.1F);
            r.tiefe = tiefe;
        }
        return r;
    });
}

// NEBEL613: die Farbe, die RB_FogPass aus der Farbe ohne Nebel macht (GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA, fogParms 0.1 0.9 0.1),
// und die groesste Abweichung der gemessenen davon. NEBEL3 Punkt 1: unter Movie Duels liegt die Tabelle von r_gammaShaders ueber dem
// gemischten Bild (spielgamma::gemischt: zurueck vor die Tabelle, mischen, Tabelle); unter OpenJK wie bisher.
double nebelAbweichung(const std::array<double, 3>& ohne, const std::array<double, 3>& mit, float alpha, std::array<double, 3>& soll) {
    const double farbe[3] = {25.5, 229.5, 25.5};
    double abw = 0;
    soll = spielgamma::gemischt(ohne, farbe, static_cast<double>(alpha));
    for (std::size_t c = 0; c < 3; ++c) { abw = std::max(abw, std::fabs(mit[c] - soll[c])); }
    return abw;
}

// --- Punkt 3: Nebel ------------------------------------------------------------------------
std::vector<Schritt> nebel() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto f = std::make_shared<std::array<std::array<double, 3>, 4>>();   // ohne, Nebelpinsel, global, Shader geaendert
    add(tu("Stufe 9d/3: Testshader mit fogParms in den Import-Ordner, Suchpfad neu", [] {
        nebelShaderSchreiben(0.1F, 0.9F, 0.1F);
        ke::editor().spielKennung.clear();
    }));
    add(warteBis("Stufe 9d/3: Spieldaten neu geladen", [] {
        ke::spielPruefen();
        return ke::spielBereit() && !ke::editor().spielKennung.empty();
    }, 20000));
    add(raumOeffnen("Raum ohne Nebel, Echtzeit-Licht, Blick von oben", false, false));
    add(warteBis("Stufe 9d/3: Texturen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Bodenfarbe ohne Nebel", [f] { (*f)[0] = mittelFarbe(); }));
    add(raumOeffnen("derselbe Raum mit Nebelpinsel (fogParms 0.1 0.9 0.1, 256) ueber dem Boden", true, false));
    add(warteBis("Stufe 9d/3: Texturen (Nebel)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Bodenfarbe im Nebel", [f] { (*f)[1] = mittelFarbe(); }));
    add(foto("karteneditor_s9d_nebel"));
    add(pruefe("Stufe 9d/3: Nebelpinsel wie im Spiel - der Boden hat die Farbe von RB_FogPass (Nebelfarbe mit R_FogFactor gemischt)", [f] {
        const ke::Editor& e = ke::editor();
        // erwartet: lerp(Boden, Nebelfarbe, Dichte) mit der Dichte der Bibliothek an der Bodenmitte
        std::vector<karte::EchtNebel> nb = karte::echtNebelSammeln(e.karte, [](const std::string& sh) {
            karte::EchtNebelShader r;
            if (sh == "textures/bhed9d/nebel") {
                r.nebel = true;
                r.farbe = karte::Vektor3f(0.1F, 0.9F, 0.1F);
                r.tiefe = 256;
            }
            return r;
        });
        const karte::Vektor3f vorn(0, 0, -1);
        const float d = nb.empty() ? -1.0F : karte::echtNebelDichte(nb[0], karte::Vektor3f(0, 0, 0), e.kamera.ursprung, vorn);
        const std::array<double, 3>& a = (*f)[0];
        const std::array<double, 3>& b = (*f)[1];
        const double nebelFarbe[3] = {25.5, 229.5, 25.5};
        const std::array<double, 3> soll = spielgamma::gemischt(a, nebelFarbe, static_cast<double>(d));   // NEBEL3 Punkt 1
        double abw = 0;
        for (int c = 0; c < 3; ++c) { abw = std::max(abw, std::fabs(b[static_cast<std::size_t>(c)] - soll[static_cast<std::size_t>(c)])); }
        diag::detail("Knopftest: Stufe 9d/3 - Nebel " + std::to_string(e.echtLicht.nebel) + ", Flaeche " + (nb.empty() ? "-" : (nb[0].hatFlaeche ? "ja" : "nein")) +
                     ", Dichte " + std::to_string(d) + ", Boden ohne " + farbText(a) + ", mit " + farbText(b) + ", erwartet " +
                     std::to_string(soll[0]) + " " + std::to_string(soll[1]) + " " + std::to_string(soll[2]) + ", Abweichung " + std::to_string(abw));
        return e.echtLicht.nebel == 1 && !nb.empty() && nb[0].hatFlaeche && d > 0.2F && abw <= 12.0 && b[1] > a[1] + 10.0;
    }));
    add(raumOeffnen("derselbe Raum mit globalem Nebel (worldspawn _fog)", false, true));
    add(warteBis("Stufe 9d/3: Texturen (global)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Bodenfarbe im globalen Nebel", [f] { (*f)[2] = mittelFarbe(); }));
    add(pruefe("Stufe 9d/3: globaler Nebel (worldspawn _fog) - die ganze Ansicht im Nebel", [f] {
        const ke::Editor& e = ke::editor();
        std::vector<karte::EchtNebel> nb = karte::echtNebelSammeln(e.karte, [](const std::string& sh) {
            karte::EchtNebelShader r;
            if (sh == "textures/bhed9d/nebel") {
                r.nebel = true;
                r.farbe = karte::Vektor3f(0.1F, 0.9F, 0.1F);
                r.tiefe = 256;
            }
            return r;
        });
        const float d = nb.empty() ? -1.0F : karte::echtNebelDichte(nb.back(), karte::Vektor3f(0, 0, 0), e.kamera.ursprung, karte::Vektor3f(0, 0, -1));
        const std::array<double, 3>& a = (*f)[0];
        const std::array<double, 3>& b = (*f)[2];
        const double nebelFarbe[3] = {25.5, 229.5, 25.5};
        const std::array<double, 3> soll = spielgamma::gemischt(a, nebelFarbe, static_cast<double>(d));   // NEBEL3 Punkt 1
        double abw = 0;
        for (int c = 0; c < 3; ++c) { abw = std::max(abw, std::fabs(b[static_cast<std::size_t>(c)] - soll[static_cast<std::size_t>(c)])); }
        diag::detail("Knopftest: Stufe 9d/3 - globaler Nebel: Dichte " + std::to_string(d) + ", Boden " + farbText(b) + ", Abweichung " + std::to_string(abw));
        return !nb.empty() && nb.back().global && abw <= 12.0 && b[1] > a[1] + 10.0;
    }));
    // --- NEBEL613: der Nebel gegen OpenJK nachgerechnet (Sollwerte aus karte::echtNebelSt und echtNebelBild, einer Abschrift von
    // RB_CalcFogTexCoords, R_InitFogTable, R_FogFactor und R_CreateFogImage in C++ - nicht dem Shader). Je zwei Bilder mit
    // derselben Kamera, ohne und mit Nebelpinsel; die Farbe mit Nebel muss bis auf 2 Stufen die sein, die RB_FogPass mischt.
    auto g = std::make_shared<std::array<std::array<double, 3>, 4>>();   // Wand ohne/mit (Auge im Nebel), Wand ohne/mit (Auge draussen)
    // (a) tr.fogImage: nahe am Auge ist die Wurzel steil, RB_FogPass liest dort die Texel 0 und 1 (0 und 42 von 255) linear
    // gemischt. Auge im Nebel (z 64), 48 vor der Wand x -512, Blick -x, Nebel mit Tiefe 4096: s = 48 / 32768 + 1/512,
    // t = 31/32 -> Alpha 15.75 / 255 = 0.0618 (die Wurzel ohne das Bild: 0.1083).
    add(tu("Stufe 9d/3 (NEBEL613): Nebelshader mit Tiefe 4096, Suchpfad neu", [] {
        nebelShaderSchreiben(0.1F, 0.9F, 0.1F, 4096);
        ke::editor().spielKennung.clear();
    }));
    add(warteBis("Stufe 9d/3: Spieldaten neu geladen (Tiefe 4096)", [] {
        ke::spielPruefen();
        return ke::spielBereit() && !ke::editor().spielKennung.empty();
    }, 20000));
    const karte::Vektor3f nahAuge(-464, 0, 64);
    const karte::Vektor3f nahWinkel(0, 180, 0);
    add(raumOeffnenBei("Raum ohne Nebel, Auge 48 vor der Wand x -512", false, nahAuge, nahWinkel));
    add(warteBis("Stufe 9d/3: Texturen (Wand)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Wandfarbe ohne Nebel", [g] { (*g)[0] = mittelFarbe(); }));
    add(raumOeffnenBei("derselbe Raum mit Nebelpinsel (Tiefe 4096), das Auge im Nebel", true, nahAuge, nahWinkel));
    add(warteBis("Stufe 9d/3: Texturen (Wand im Nebel)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Wandfarbe im Nebel", [g] { (*g)[1] = mittelFarbe(); }));
    add(foto("karteneditor_s9d_nebelbild"));
    add(pruefe("Stufe 9d/3: Nebel nahe am Auge wie tr.fogImage (R_CreateFogImage, GL_LINEAR) - nicht die Wurzel ohne das Bild", [g, nahAuge] {
        const std::vector<karte::EchtNebel> nb = raumNebel(4096);
        const karte::Vektor3f wand(-512, 0, 64);
        const karte::Vektor3f vorn(-1, 0, 0);
        const float alpha = nb.empty() ? -1.0F : karte::echtNebelDichte(nb[0], wand, nahAuge, vorn);
        const karte::EchtNebelSt st = nb.empty() ? karte::EchtNebelSt{} : karte::echtNebelSt(nb[0], wand, nahAuge, vorn);
        const float wurzel = std::sqrt(std::min((st.s - 1.0F / 512.0F) * 8.0F, 1.0F));
        std::array<double, 3> soll{};
        const double abw = nebelAbweichung((*g)[0], (*g)[1], alpha, soll);
        diag::detail("Knopftest: Stufe 9d/3 - Nebelbild: s " + std::to_string(st.s) + ", t " + std::to_string(st.t) + ", Alpha " + std::to_string(alpha) +
                     " (Wurzel ohne Bild " + std::to_string(wurzel) + "), Wand ohne " + farbText((*g)[0]) + ", mit " + farbText((*g)[1]) + ", erwartet " +
                     farbText(soll) + ", Abweichung " + std::to_string(abw));
        return !nb.empty() && nb[0].hatFlaeche && std::fabs(alpha - 15.75F / 255.0F) < 1e-4F && abw <= 2.0;
    }));
    add(tu("Stufe 9d/3 (NEBEL613): Nebelshader wieder mit Tiefe 256, Suchpfad neu", [] {
        nebelShaderSchreiben(0.1F, 0.9F, 0.1F);
        ke::editor().spielKennung.clear();
    }));
    add(warteBis("Stufe 9d/3: Spieldaten neu geladen (Tiefe 256)", [] {
        ke::spielPruefen();
        return ke::spielBereit() && !ke::editor().spielKennung.empty();
    }, 20000));
    // (b) s und t je Ecke: RB_CalcFogTexCoords rechnet an den Ecken der Flaeche, wie q3map2 sie an den Seiten des Nebelpinsels
    // schneidet (ChopFaceSurfaceByBrush), und GL mischt dazwischen linear. Auge draussen (z 200, ueber der Nebelflaeche z 128),
    // Blick auf die Wand x -512 bei z 64: das Stueck der Wand im Nebel hat seine Ecken bei z 0 (t = 1/32 + 30/32 * 128 / 200) und
    // z 128 (t < 1: 1/32) - in der Mitte t = 0.33125. Je Bildpunkt gerechnet waere t = 0.4724, der Nebel dort deutlich dichter.
    const karte::Vektor3f fernAuge(-200, 0, 200);
    const float fernNeigung = -std::atan2(136.0F, 312.0F) * 180.0F / 3.14159265F;
    const karte::Vektor3f fernWinkel(fernNeigung, 180, 0);
    add(raumOeffnenBei("Raum ohne Nebel, Auge ueber dem Nebel, Blick auf die Wand bei z 64", false, fernAuge, fernWinkel));
    add(warteBis("Stufe 9d/3: Texturen (Wand von oben)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Wandfarbe ohne Nebel (Auge draussen)", [g] { (*g)[2] = mittelFarbe(); }));
    add(raumOeffnenBei("derselbe Raum mit Nebelpinsel, das Auge draussen", true, fernAuge, fernWinkel));
    add(warteBis("Stufe 9d/3: Texturen (Wand im Nebel, Auge draussen)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Wandfarbe im Nebel (Auge draussen)", [g] { (*g)[3] = mittelFarbe(); }));
    add(foto("karteneditor_s9d_nebelecken"));
    add(pruefe("Stufe 9d/3: Nebel an der Wand wie im Spiel - t je Ecke des Stuecks im Nebel (z 0 und z 128), dazwischen linear", [g, fernAuge, fernNeigung] {
        const std::vector<karte::EchtNebel> nb = raumNebel(256);
        const float n = fernNeigung * 3.14159265F / 180.0F;
        const karte::Vektor3f vorn(-std::cos(n), 0, std::sin(n));
        const karte::Vektor3f mitte(-512, 0, 64);
        float alpha = -1;
        float proPunkt = -1;
        karte::EchtNebelSt st{};
        if (!nb.empty()) {
            st = karte::echtNebelSt(nb[0], mitte, fernAuge, vorn);
            const float t0 = karte::echtNebelSt(nb[0], karte::Vektor3f(-512, 0, 0), fernAuge, vorn).t;
            const float t1 = karte::echtNebelSt(nb[0], karte::Vektor3f(-512, 0, 128), fernAuge, vorn).t;
            alpha = karte::echtNebelBild(st.s, (t0 + t1) * 0.5F);
            proPunkt = karte::echtNebelBild(st.s, st.t);
        }
        std::array<double, 3> soll{};
        const double abw = nebelAbweichung((*g)[2], (*g)[3], alpha, soll);
        diag::detail("Knopftest: Stufe 9d/3 - Nebel je Ecke: s " + std::to_string(st.s) + ", Alpha " + std::to_string(alpha) + " (je Bildpunkt " +
                     std::to_string(proPunkt) + "), Wand ohne " + farbText((*g)[2]) + ", mit " + farbText((*g)[3]) + ", erwartet " + farbText(soll) +
                     ", Abweichung " + std::to_string(abw));
        return !nb.empty() && nb[0].hatFlaeche && alpha > 0.3F && abw <= 2.0;
    }));
    // --- Punkt 4: Shader live bearbeiten (am Nebelshader) ---
    add(raumOeffnen("Raum mit Nebelpinsel fuer den Shader-Editor", true, false));
    add(warteBis("Stufe 9d/4: Texturen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(0.5));
    add(tu("Stufe 9d/4: Shader-Editor oeffnen (Kontextmenue des Texturbrowsers), fogParms gruen -> rot, Save", [] {
        ke::shaderEditorOeffnen("textures/bhed9d/nebel");
        std::string& t = ke::shaderEditorText();
        const std::size_t p = t.find("( 0.10 0.90 0.10 )");
        if (p != std::string::npos) { t.replace(p, 18, "( 0.90 0.10 0.10 )"); }
        ke::shaderEditorTextGeaendert();
        (void)ke::shaderEditorSpeichern();
    }));
    add(warteBis("Stufe 9d/4: neu geladen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/4: Bodenfarbe nach dem Speichern", [f] { (*f)[3] = mittelFarbe(); }));
    // OFFEN613 Punkt 1: der Editor zeichnet - im Hauptfenster oder (ragt er ueber dessen Rand) als eigenes Windows-Fenster
    add(hb::fensterZeichnet("Stufe 9d/4: Shader-Editor (live)", "###shaderlive", 40));
    add(foto("karteneditor_s9d_shaderlive"));
    add(pruefe("Stufe 9d/4: Shader geaendert und gespeichert (Import-Ordner) - das Bild aendert sich ohne Neustart", [f] {
        const std::array<double, 3>& vor = (*f)[1];
        const std::array<double, 3>& nach = (*f)[3];
        std::string ziel = ke::shaderEditorZiel();
        std::replace(ziel.begin(), ziel.end(), '/', '\\');
        const bool imImport = ziel.find("\\import\\") != std::string::npos;
        const std::string inhalt = dateiInhalt(importShaderPfad());
        diag::detail("Knopftest: Stufe 9d/4 - Ziel " + ziel + ", vorher " + farbText(vor) + ", nachher " + farbText(nach) + ", neu geladen " +
                     std::to_string(ke::shaderNeuGeladen()));
        return imImport && inhalt.find("( 0.90 0.10 0.10 )") != std::string::npos && nach[0] > vor[0] + 20.0 && nach[1] < vor[1] - 20.0;
    }));
    // PRUEF3 (B12): scheitert beim Save das Schliessen (volles Laufwerk), meldet der Shader-Editor den Fehler und die .shader-Datei bleibt
    // die alte. Bis 21.11. schnitt shaderEditorSpeichern die Datei ab, schloss sie ungeprueft und meldete "gespeichert" - die Datei halb.
    {
        auto alt = std::make_shared<std::string>();
        auto erg = std::make_shared<int>(-1);
        add(tu("PRUEF3 B12: Shader-Editor - fogParms grau, Save mit einem Fehler beim Schliessen", [alt, erg] {
            *alt = dateiInhalt(importShaderPfad());
            ke::konsoleLeeren();
            std::string& t = ke::shaderEditorText();
            const std::size_t p = t.find("( 0.90 0.10 0.10 )");
            if (p != std::string::npos) { t.replace(p, 18, "( 0.50 0.50 0.50 )"); }
            ke::shaderEditorTextGeaendert();
            bhed::sicherSchreibenFehlerEinbauen(2);
            *erg = ke::shaderEditorSpeichern() ? 1 : 0;
            bhed::sicherSchreibenFehlerEinbauen(0);
        }));
        add(pruefe("PRUEF3 B12 Shader-Editor mit Fehler beim Schliessen: false, \"Error saving file\" in der Konsole, die Datei bleibt die alte", [alt, erg] {
            const bool gleich = !alt->empty() && dateiInhalt(importShaderPfad()) == *alt;
            const std::string k = stufe3::konsoleText();
            diag::detail("Knopftest: PRUEF3 B12 Shader-Editor mit Fehler - Ergebnis " + std::to_string(*erg) + ", Datei " + (gleich ? "die alte" : "veraendert") +
                         ", Konsole " + (k.find("Error saving file") != std::string::npos ? "Error saving file" : "-"));
            return *erg == 0 && gleich && k.find("Error saving file") != std::string::npos;
        }));
        add(tu("PRUEF3 B12: Shader-Editor - fogParms wieder rot, Save (ohne Fehler)", [] {
            std::string& t = ke::shaderEditorText();
            const std::size_t p = t.find("( 0.50 0.50 0.50 )");
            if (p != std::string::npos) { t.replace(p, 18, "( 0.90 0.10 0.10 )"); }
            ke::shaderEditorTextGeaendert();
            (void)ke::shaderEditorSpeichern();
        }));
        add(warteBis("PRUEF3 B12: Shader-Editor - wieder rot geladen", [] { return ke::kameraBilderFertig(); }, 3000));
        add(pause(1.0));
    }
    add(tu("Stufe 9d/4: die Datei von aussen aendern (blau), der Waechter laedt neu", [] { nebelShaderSchreiben(0.1F, 0.1F, 0.9F); }));
    add(warteBis("Stufe 9d/4: Waechter", [] { return dateiInhalt(importShaderPfad()).find("0.90 )") != std::string::npos; }, 100));
    add(pause(2.0));
    add(warteBis("Stufe 9d/4: Texturen (blau)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(pruefe("Stufe 9d/4: Aenderung an der .shader-Datei erkannt - Kamera zeigt den blauen Nebel", [] {
        const std::array<double, 3> c = mittelFarbe();
        diag::detail("Knopftest: Stufe 9d/4 - nach der Aenderung von aussen " + farbText(c));
        return c[2] > c[0] + 20.0 && c[2] > c[1] + 10.0;
    }));
    add(pruefe("Stufe 9d/4: ein Spiel-Shader wird nie in den Spielordner gespeichert (Ziel im Import-Ordner)", [] {
        const auto& sp = ke::editor().spiel;
        if (!sp) { return false; }
        std::string spielShader;
        for (const karte::ShaderEintrag* e : sp->inventar.shader()) {
            if (e->name.rfind("textures/", 0) == 0 && !e->istStandard() && e->name.find("bhed9d") == std::string::npos) {
                spielShader = e->name;
                break;
            }
        }
        ke::shaderEditorOeffnen(spielShader);
        std::string ziel = ke::shaderEditorZiel();
        std::replace(ziel.begin(), ziel.end(), '/', '\\');
        diag::detail("Knopftest: Stufe 9d/4 - " + spielShader + " -> " + ziel);
        return !spielShader.empty() && ziel.find("\\import\\") != std::string::npos;
    }));
    add(tu("Stufe 9d/4: Testshader zuruecksetzen (gruen), Shader-Editor zu", [] {
        nebelShaderSchreiben(0.1F, 0.9F, 0.1F);
        ke::shaderEditorSchliessen();
    }));
    add(pause(1.5));
    // PRUEF3 (B15): das Fenster Shader-Text (Texturbrowser, "Show shader" einer losen Datei) - scheitert beim Save das Schliessen, bleibt
    // die Datei die alte, der Text gilt weiter als geaendert und die Konsole meldet den Fehler. Bis 21.11. schrieb der Knopf direkt in
    // die Datei (trunc), ohne Pruefung nach dem Schreiben, und nahm die Aenderungsmarke weg - die .shader-Datei halb, "gespeichert".
    {
        const auto datei = [] { return platform::settingsDirectory() + "\\pruef3_shadertext.shader"; };
        add(tu("PRUEF3 B15: Shader-Text einer losen Datei, geaendert", [datei] {
            const std::string d = datei();
            std::ofstream(std::filesystem::path(std::u8string(d.begin(), d.end())), std::ios::binary | std::ios::trunc) << "alt\n";
            ke::Editor::ShaderText& t = ke::editor().shaderText;
            t.offen = true;
            t.datei = d;
            t.pfad = d;
            t.text = "neu\n";
            t.editierbar = true;
            t.geaendert = true;
            t.cursor = 0;
            t.auswahlEnde = 0;
            t.springen = -1;
            ke::konsoleLeeren();
        }));
        add(pause(0.3));
        add(tu("PRUEF3 B15: Shader-Text nach vorn; das naechste Schreiben scheitert beim Schliessen", [] {
            ImGui::SetWindowFocus("###shadertext");
            bhed::sicherSchreibenFehlerEinbauen(2);
        }));
        add(pause(0.3));
        add(klick(ke::trK(Str::KeSave), "###shadertext"));
        add(tu("PRUEF3 B15: Fehler aus", [] { bhed::sicherSchreibenFehlerEinbauen(0); }));
        add(pause(0.2));
        add(pruefe("PRUEF3 B15 Shader-Text mit Fehler beim Schliessen: die Datei bleibt die alte, der Text bleibt geaendert, \"Error saving file\" in der Konsole",
                   [datei] {
                       const ke::Editor::ShaderText& t = ke::editor().shaderText;
                       const bool gleich = dateiInhalt(datei()) == "alt\n";
                       const std::string k = stufe3::konsoleText();
                       diag::detail(std::string("Knopftest: PRUEF3 B15 Shader-Text mit Fehler - Datei ") + (gleich ? "die alte" : "veraendert") + ", geaendert " +
                                    (t.geaendert ? "ja" : "nein") + ", Konsole " + (k.find("Error saving file") != std::string::npos ? "Error saving file" : "-"));
                       return gleich && t.geaendert && k.find("Error saving file") != std::string::npos;
                   }));
        add(tu("PRUEF3 B15: Shader-Text zu, Datei weg", [datei] {
            ke::Editor::ShaderText& t = ke::editor().shaderText;
            t.geaendert = false;
            t.offen = false;
            const std::string d = datei();
            std::error_code ec;
            std::filesystem::remove(std::filesystem::path(std::u8string(d.begin(), d.end())), ec);
        }));
        add(pause(0.2));
    }
    return s;
}

// --- NEBEL613: eine schraege Flaeche im Nebel gegen die gebaute Karte -----------------------------------
// Eine Rampe (func_group, x -350..-150, y -100..100), oben in x und y geneigt: z = 8 + 0.15 (x + 350) + 0.3 (y + 100), die vier
// Ecken in vier Tiefen unter der Nebelflaeche (120, 90, 60, 30). Das Spiel mischt t je Ecke ueber die Dreiecke, die q3map2 aus
// der Flaeche macht (-meta), die Echtzeit-Ansicht seit NEBEL613 ueber dieselben (kameraSzeneBauen, StripFaceSurface). Gemessen
// wird je ein Bild ohne und mit Nebelpinsel an Punkten der Rampe; die Farbe mit Nebel muss die sein, die RB_FogPass aus der Farbe
// ohne mischt - mit t je Ecke ueber die Dreiecke der gebauten Karte (rampe.bsp aus bhed_q3map2). Das Spielbild ("Built map as
// in the game") taugt dafuer nicht: es zeichnet die Aussenseite des Nebelpinsels als Gitterbild (NOTIZEN_nebel613, Offen fuer NEBEL2).

// Ein Pinsel als func_group in der .map (sechs Ebenen aus je drei Punkten, Quake-Texturangaben)
std::string pinselText(const int (&p)[6][9], const char* shader) {
    std::string t = "{\n\"classname\" \"func_group\"\n{\n";
    for (const auto& e : p) {
        char z[256];
        std::snprintf(z, sizeof(z), "( %d %d %d ) ( %d %d %d ) ( %d %d %d ) %s 0 0 0 0.5 0.5 0 0 0\n", e[0], e[1], e[2], e[3], e[4], e[5], e[6], e[7],
                      e[8], shader);
        t += z;
    }
    return t + "}\n}\n";
}

std::string rampeText() {
    const int x0 = -350;
    const int x1 = -150;
    const int y0 = -100;
    const int y1 = 100;
    const auto h = [](int x, int y) { return static_cast<int>(8 + 0.15 * (x + 350) + 0.3 * (y + 100)); };
    const int z1 = 128;
    const int z0 = 0;
    const int p[6][9] = {{x1, y1, h(x1, y1), x1, y0, h(x1, y0), x0, y1, h(x0, y1)}, {x1, y1, z1, x0, y1, z1, x1, y1, z0},
                         {x1, y1, z1, x1, y1, z0, x1, y0, z1}, {x0, y0, z0, x1, y0, z0, x0, y1, z0},
                         {x0, y0, z0, x0, y0, z1, x1, y0, z0}, {x0, y0, z0, x0, y1, z0, x0, y0, z1}};
    return pinselText(p, "yavin/temple_stone2");
}

// Ein Nebelpinsel ueber dem ganzen Boden (z 0..128) mit einem Nebel aus den Spieldaten: textures/fogs/bespin (shaders/fogs.shader
// in assets1.pk3, fogparms ( 0.984314 0.576471 0.4 ) 768). Den kennt auch die gebaute Karte im Zeichner der Vorschau - den
// Testshader im Import-Ordner kennt das Spiel nicht (dort waere der Pinsel ein Bild ohne Nebel, wie im Spiel).
std::string nebelKastenText() {
    const int p[6][9] = {{512, 512, 128, 512, -512, 128, -512, 512, 128}, {512, 512, 128, -512, 512, 128, 512, 512, 0},
                         {512, 512, 128, 512, 512, 0, 512, -512, 128},   {-512, -512, 0, 512, -512, 0, -512, 512, 0},
                         {-512, -512, 0, -512, -512, 128, 512, -512, 0}, {-512, -512, 0, -512, 512, 0, -512, -512, 128}};
    return pinselText(p, "fogs/bespin");
}

std::vector<Schritt> nebelSchraeg() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    // Die Ecken der Rampe oben und die Dreiecke, die bhed_q3map2 -meta daraus macht (rampe.bsp, Flaeche 14: Ecken 8 98 38 68,
    // Indizes 0 1 2 und 3 1 0 - StripFaceSurface beginnt an der Ecke mit dem kleinsten x, dann y): a c b und d c a.
    static const float kEcke[4][3] = {{-350, -100, 8}, {-150, -100, 38}, {-150, 100, 98}, {-350, 100, 68}};   // a b c d
    static const int kDreieck[2][3] = {{0, 2, 1}, {3, 2, 0}};
    // Messpunkte auf der Rampe (x, y): die Mitte, je zwei auf beiden Diagonalen; dazu der Boden davor (t ueberall gleich)
    static const float kPunkt[6][3] = {{-250, 0, 53}, {-300, -50, 30.5F}, {-200, 50, 75.5F}, {-300, 50, 60.5F}, {-200, -50, 45.5F}, {-250, -150, 0}};
    static const char* const kName[6] = {"Mitte", "Diagonale a-c unten", "Diagonale a-c oben", "Diagonale b-d links", "Diagonale b-d rechts",
                                         "Boden"};
    using Messung = std::array<std::array<double, 3>, 6>;
    auto m = std::make_shared<std::array<Messung, 2>>();          // ohne, mit Nebel
    auto px = std::make_shared<std::array<std::array<int, 2>, 6>>();   // Versatz der Messpunkte zur Bildmitte
    const karte::Vektor3f auge(-250, -330, 250);
    const karte::Vektor3f winkel(-std::atan2(197.0F, 330.0F) * 180.0F / 3.14159265F, 90, 0);
    const auto messen = [m, px](int nr) {
        return tu("Stufe 9d/3 (NEBEL613): Rampe messen (" + std::string(nr != 0 ? "mit" : "ohne") + " Nebel)", [m, px, nr] {
            // die Punkte mit der Kameramatrix ins Bild (Camera_updateModelview ist mit dem Bild gelaufen)
            std::vector<unsigned char> b;
            int w = 0;
            int h = 0;
            const karte::Matrix4 vp = ke::editor().kamera.sicht();
            if (ke::kameraBild(b, w, h)) {
                for (std::size_t f = 0; f < 6; ++f) {
                    const karte::Vektor3f q = karte::projiziert(karte::transformierterVektor4(vp, karte::Vektor4f(kPunkt[f][0], kPunkt[f][1], kPunkt[f][2], 1)));
                    (*px)[f] = {static_cast<int>(std::lround((q[0] * 0.5F + 0.5F) * static_cast<float>(w))) - w / 2,
                                static_cast<int>(std::lround((0.5F - q[1] * 0.5F) * static_cast<float>(h))) - h / 2};
                }
            }
            for (std::size_t f = 0; f < 6; ++f) { (*m)[static_cast<std::size_t>(nr)][f] = mittelFarbe(2, (*px)[f][0], (*px)[f][1]); }
        });
    };
    for (int mitNebel = 0; mitNebel < 2; ++mitNebel) {
        const std::string wie = mitNebel != 0 ? "mit Nebelpinsel (textures/fogs/bespin)" : "ohne Nebel";
        add(raumOeffnenBei("Raum mit schraeger Rampe, " + wie, false, auge, winkel, rampeText() + (mitNebel != 0 ? nebelKastenText() : std::string())));
        add(warteBis("Stufe 9d/3: Texturen (Rampe, " + wie + ")", [] { return ke::kameraBilderFertig(); }, 3000));
        add(pause(1.0));
        add(messen(mitNebel));
        add(foto(mitNebel != 0 ? "karteneditor_s9d_rampe" : "karteneditor_s9d_rampe_ohne"));
    }
    add(pruefe("Stufe 9d/3: schraege Flaeche im Nebel wie die gebaute Karte - t je Ecke ueber die Dreiecke von q3map2 -meta (StripFaceSurface)", [m, px, auge, winkel] {
        // der Nebel wie R_LoadFogs: fogs/bespin, Tiefe 768, Flaeche oben z 128
        karte::EchtNebel n;
        n.tcScale = 1.0F / (768.0F * 8.0F);
        n.hatFlaeche = true;
        n.ebene[2] = -1.0F;
        n.ebene[3] = 128.0F;
        const float nr = winkel[0] * 3.14159265F / 180.0F;
        const karte::Vektor3f vorn(0, std::cos(nr), std::sin(nr));
        const auto tEcke = [&](int e) { return karte::echtNebelSt(n, karte::Vektor3f(kEcke[e][0], kEcke[e][1], kEcke[e][2]), auge, vorn).t; };
        double groesste = 0;
        for (std::size_t f = 0; f < 6; ++f) {
            const karte::Vektor3f p(kPunkt[f][0], kPunkt[f][1], kPunkt[f][2]);
            const karte::EchtNebelSt st = karte::echtNebelSt(n, p, auge, vorn);
            float t = st.t;   // Boden: alle Ecken gleich tief
            if (f < 5) {
                for (const auto& d : kDreieck) {   // GL: t der Ecken baryzentrisch im Dreieck (x, y)
                    const float* A = kEcke[d[0]];
                    const float* B = kEcke[d[1]];
                    const float* C = kEcke[d[2]];
                    const float det = (B[1] - C[1]) * (A[0] - C[0]) + (C[0] - B[0]) * (A[1] - C[1]);
                    const float l1 = ((B[1] - C[1]) * (p[0] - C[0]) + (C[0] - B[0]) * (p[1] - C[1])) / det;
                    const float l2 = ((C[1] - A[1]) * (p[0] - C[0]) + (A[0] - C[0]) * (p[1] - C[1])) / det;
                    const float l3 = 1.0F - l1 - l2;
                    if (l1 >= -1e-4F && l2 >= -1e-4F && l3 >= -1e-4F) {
                        t = l1 * tEcke(d[0]) + l2 * tEcke(d[1]) + l3 * tEcke(d[2]);
                        break;
                    }
                }
            }
            const float alpha = karte::echtNebelBild(st.s, t);
            const float jePunkt = karte::echtNebelBild(st.s, st.t);
            const double r0 = (*m)[0][f][0];
            // NEBEL3 Punkt 1: unter Movie Duels die Tabelle von r_gammaShaders nach dem Mischen (r0 hat sie schon)
            const double roh0 = spielgamma::roh(r0);
            const double soll = spielgamma::bild(roh0 + (251.0 - roh0) * static_cast<double>(alpha));
            const double abw = std::fabs((*m)[1][f][0] - soll);
            groesste = std::max(groesste, abw);
            diag::detail("Knopftest: Stufe 9d/3 - Rampe " + std::string(kName[f]) + " (Bildpunkt " + std::to_string((*px)[f][0]) + " " +
                         std::to_string((*px)[f][1]) + "): R ohne " + std::to_string(r0) + ", mit " + std::to_string((*m)[1][f][0]) + ", erwartet " +
                         std::to_string(soll) + " (Alpha " + std::to_string(alpha) + ", je Bildpunkt " + std::to_string(jePunkt) + "), Abweichung " +
                         std::to_string(abw));
        }
        return groesste <= 2.0;
    }));
    return s;
}

// --- Punkt 3: Effekte (fx_runner) ----------------------------------------------------------
std::vector<Schritt> effekte() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto fx = std::make_shared<std::string>();
    auto f = std::make_shared<std::array<std::array<double, 3>, 2>>();
    add(tu("Stufe 9d/3: ein Effekt aus dem Spiel (effects/env)", [fx] {
        const auto& sp = ke::editor().karteSpiel;
        if (!sp) { return; }
        for (const char* wunsch : {"env/fire", "env/small_fire", "env/med_fire", "env/torch_fire", "env/sparks"}) {
            std::string t;
            if (sp->fs.textLesen(std::string("effects/") + wunsch + ".efx", t)) {
                *fx = wunsch;
                return;
            }
        }
        for (const std::string& p : sp->fs.dateien("effects/env/", "efx", 4)) {
            *fx = "env/" + p.substr(0, p.size() - 4);
            return;
        }
    }));
    add(raumOeffnen("Raum ohne Effekt, Blick waagerecht", false, false));
    add(tu("Stufe 9d/3: Kamera waagerecht auf die Mitte", [] {
        ke::Editor& e = ke::editor();
        e.kamera.ursprung = karte::Vektor3f(-300, 0, 96);
        e.kamera.winkel = karte::Vektor3f(0, 0, 0);
    }));
    add(warteBis("Stufe 9d/3: Texturen (Effekt)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.0));
    add(tu("Stufe 9d/3: Bild ohne Effekt", [f] { (*f)[0] = mittelFarbe(24, 0, 0); }));
    add(tu("Stufe 9d/3: fx_runner in die Mitte (Echtzeit-Effekte an)", [fx] {
        ke::Editor& e = ke::editor();
        e.echtLicht.effekte = true;
        e.karte.undo.start();
        auto r = e.karte.neueEntitaet("fx_runner", false);
        r->setzen("origin", "0 0 48");
        r->setzen("fxFile", *fx);
        e.karte.entitaetEinfuegen(r);
        e.karte.undo.finish("Stufe 9d: fx_runner");
    }));
    add(pause(3.0));
    add(warteBis("Stufe 9d/3: Effektbilder", [] { return ke::kameraBilderFertig(); }, 3000));
    // Die Flamme flackert zufaellig (auf einem einzelnen Bild +0,9 bis +29): warten, bis sie im Bild steht
    add(warteBis("Stufe 9d/3: Bild mit Effekt", [f] {
        (*f)[1] = mittelFarbe(24, 0, 0);
        double d = 0;
        for (std::size_t c = 0; c < 3; ++c) { d = std::max(d, std::fabs((*f)[1][c] - (*f)[0][c])); }
        return d > 3.0;
    }, 900));
    add(foto("karteneditor_s9d_effekt"));
    add(pruefe("Stufe 9d/3: fx_runner spielt in der Echtzeit-Ansicht (Effektsystem der Vorschau)", [fx, f] {
        const ke::Editor& e = ke::editor();
        double d = 0;
        for (int c = 0; c < 3; ++c) { d = std::max(d, std::fabs((*f)[1][static_cast<std::size_t>(c)] - (*f)[0][static_cast<std::size_t>(c)])); }
        diag::detail("Knopftest: Stufe 9d/3 - Effekt " + *fx + ", Laeufer " + std::to_string(e.echtLicht.effektLaeufer) + ", Ecken " +
                     std::to_string(e.echtLicht.effektEcken) + ", ohne " + farbText((*f)[0]) + ", mit " + farbText((*f)[1]));
        return !fx->empty() && e.echtLicht.effektLaeufer == 1 && e.echtLicht.effektEcken > 0 && d > 3.0;
    }));
    add(tu("Stufe 9d/3: Echtzeit-Effekte aus (Build-Menue)", [] { ke::editor().echtLicht.effekte = false; }));
    add(pause(0.5));
    add(pruefe("Stufe 9d/3: abschaltbar - ohne Effekte keine Ecken", [] { return ke::editor().echtLicht.effektEcken == 0 || !ke::editor().echtLicht.effekte; }));
    add(tu("Stufe 9d/3: Echtzeit-Effekte wieder an", [] { ke::editor().echtLicht.effekte = true; }));
    return s;
}

// --- ECHTFX: die Zeichenaufrufe der Effekte nach einem grossen Stapel (allein: BHED_STUFE9D_NUR=fxrot) ---------------------
// echtEffekteZeichnen (gui/app_karte_echtfx.inc) zeichnet jeden Stapel des Effektnetzes mit kartegpu::dreiecke aus einem
// std::vector. Der Puffer dahinter (einmal3, gui/karte_gpu_win32.cpp dynamischFuellen) waechst mit dem groessten Stapel und wurde
// bei JEDEM Aufruf mit Map(WRITE_DISCARD) ganz verworfen; unter Direct3D 12 gibt der Abgeber dafuer jedes Mal einen frischen
// Block in voller Groesse, ueber 64 KB eine eigene Ressource (gui/abgeber12_geraet_win32.cpp blockNehmen, hoechstens drei je
// Groesse aufgehoben). Die Karte: ein Raum mit 24 Feuern (env/fire: drei Shader, je Teilchen gewuerfelt - fast jedes Teilchen ein
// eigener Stapel) vor der Kamera und 12 Dampfstoessen (volumetric/pressurized_steam, ein Shader, in der Liste hintereinander)
// hinter ihr. A: Blick auf die Feuer; B: Blick auf den Dampf (ein Stapel ueber 64 KB); C: wieder wie A. Gemessen je Abschnitt:
// Effektzeit, Zeichenaufrufe und - ohne Uhr - die beim Zeichnen verworfenen Bytes je geschriebenem Byte. Dazu der Bildbeleg: zu
// festen Zeiten der Effektuhr das Kamerabild (1920 x 1080, Pruefsumme und PNG) und die Pruefsumme der Teilchen des Netzes.
// BILDSPEICHER: das Kamerabild je Stelle ohne Mehrfachabtastung (msaa 1, "_msaa1", entscheidet) und mit 8 Proben (wie bisher, misst
// nur): NVIDIA rundet mit Mehrfachabtastung an Kanten und in schwachen Teilchen um 1 bis 6 Stufen anders, je nachdem, ob
// aufeinanderfolgende Zeichenaufrufe ihre Konstanten aus derselben Adresse lesen, und wackelt dort auch von Lauf zu Lauf mit demselben
// Programm; ohne Mehrfachabtastung und auf einer Intel UHD Graphics auch mit 8 Proben ist das Bild Byte fuer Byte gleich
// (docs/intern/NOTIZEN_bildspeicher_2011.md). Dazu im selben Lauf: jedes Bild noch einmal mit den Konstanten bei jedem Aufruf neu
// hochgeladen (kartegpu::konstantenImmerHochladen, wie bis BILDSPEICHER) - ohne Mehrfachabtastung muss es Byte fuer Byte dasselbe sein.
constexpr int kFxRotBilder = 60;   // je Abschnitt; die ersten 10 schwingen ein

// BILDSPEICHER: Bildpunkte, in denen sich zwei Kamerabilder unterscheiden (RGB), und die groesste Abweichung je Kanal
struct FxBildUnterschied {
    std::size_t punkte = 0;
    int groesste = 0;
};
FxBildUnterschied fxBildUnterschied(const std::vector<unsigned char>& a, const std::vector<unsigned char>& b) {
    FxBildUnterschied u;
    if (a.size() != b.size()) {
        u.punkte = std::max(a.size(), b.size()) / 4U;
        u.groesste = 255;
        return u;
    }
    for (std::size_t i = 0; i + 3 < a.size(); i += 4) {
        int d = 0;
        for (std::size_t c = 0; c < 3; ++c) { d = std::max(d, std::abs(static_cast<int>(a[i + c]) - static_cast<int>(b[i + c]))); }
        if (d > 0) {
            ++u.punkte;
            u.groesste = std::max(u.groesste, d);
        }
    }
    return u;
}

std::string fxRotKarteExtra() {
    std::string t;
    char z[200];
    for (int i = 0; i < 4; ++i) {   // Feuer vor der Kamera (Blick +x)
        for (int j = 0; j < 6; ++j) {
            std::snprintf(z, sizeof(z), "{\n\"classname\" \"fx_runner\"\n\"origin\" \"%d %d 16\"\n\"fxFile\" \"env/fire\"\n}\n", i * 100, -250 + j * 100);
            t += z;
        }
    }
    for (int j = 0; j < 12; ++j) {   // Dampf hinter ihr, hintereinander in der Liste (ein Stapel)
        std::snprintf(z, sizeof(z), "{\n\"classname\" \"fx_runner\"\n\"origin\" \"-480 %d 16\"\n\"fxFile\" \"volumetric/pressurized_steam\"\n}\n", -275 + j * 50);
        t += z;
    }
    return t;
}

struct FxRotAbschnitt {
    std::vector<double> ms;
    kartegpu::EinmalZahlen von;
    kartegpu::EinmalZahlen bis;
    double aufrufe = 0;
    double teilchen = 0;
    std::size_t groessterStapel = 0;
    int bilder = 0;
    [[nodiscard]] double mittel() const {
        double s = 0;
        for (const double x : ms) { s += x; }
        return ms.empty() ? 0.0 : s / static_cast<double>(ms.size());
    }
    // verworfene Bytes je geschriebenem Byte der Einmal-Puffer
    [[nodiscard]] double verworfenJeByte() const {
        const double g = static_cast<double>(bis.geschrieben - von.geschrieben);
        return g > 0 ? static_cast<double>(bis.verworfenBytes - von.verworfenBytes) / g : 0.0;
    }
    [[nodiscard]] std::string text() const {
        char z[400];
        std::snprintf(z, sizeof(z),
                      "Effekte im Mittel %.2f ms, je Bild %.0f Zeichenaufrufe und %.0f Teilchen; Einmal-Puffer: %llu Aufrufe, %llu-mal verworfen, "
                      "%.1f MB verworfen, %.2f MB geschrieben (%.1f verworfene Bytes je geschriebenem)",
                      mittel(), aufrufe / std::max(1, bilder), teilchen / std::max(1, bilder),
                      static_cast<unsigned long long>(bis.aufrufe - von.aufrufe), static_cast<unsigned long long>(bis.verworfen - von.verworfen),
                      static_cast<double>(bis.verworfenBytes - von.verworfenBytes) / 1048576.0,
                      static_cast<double>(bis.geschrieben - von.geschrieben) / 1048576.0, verworfenJeByte());
        return z;
    }
};

// n Bilder mit der Kamera in Blickrichtung gier (Grad); die ersten 10 schwingen ein, die uebrigen zaehlen
Schritt fxRotAbschnitt(const std::string& was, float gier, int n, std::shared_ptr<FxRotAbschnitt> a) {
    return {"ECHTFX Rot: " + was, [gier, n, a](int b) {
                ke::Editor& e = ke::editor();
                if (b == 0) {
                    e.kamera.ursprung = karte::Vektor3f(-300, 0, 96);
                    e.kamera.winkel = karte::Vektor3f(0.0F, gier, 0.0F);
                    ke::neuZeichnen();
                    return false;
                }
                if (b == 10) { a->von = kartegpu::einmalZahlen(); }
                if (b > 10) {
                    a->ms.push_back(e.echtLicht.effektMs);
                    a->aufrufe += static_cast<double>(e.echtLicht.effektAufrufe);
                    a->teilchen += static_cast<double>(e.echtLicht.effektTeilchen);
                    ++a->bilder;
                }
                ke::neuZeichnen();
                if (b < n) { return false; }
                a->bis = kartegpu::einmalZahlen();
                return true;
            }};
}

std::vector<Schritt> fxRot() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto da = std::make_shared<bool>(false);
    add(tu("ECHTFX Rot: env/fire und volumetric/pressurized_steam im Spiel", [da] {
        const auto& sp = ke::editor().karteSpiel;
        std::string t;
        *da = sp && sp->fs.textLesen("effects/env/fire.efx", t) && sp->fs.textLesen("effects/volumetric/pressurized_steam.efx", t);
        if (!*da) { diag::detail("Knopftest: ECHTFX Rot - env/fire oder volumetric/pressurized_steam fehlt im Spiel, Teil uebersprungen"); }
    }));
    add(tu("ECHTFX Rot: Raum mit 24 Feuern vor und 12 Dampfstoessen hinter der Kamera", [] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.karte.undo.alsGespeichertMarkieren();
        raumSchreiben(false, false, fxRotKarteExtra());
        (void)ke::karteOeffnen(raumKarte());
        e.kameraE.modus = karte::KameraModus::Textur;
        e.echtLicht.an = true;
        e.echtLicht.backen = false;
        e.echtLicht.effekte = true;
        e.kamera.ursprung = karte::Vektor3f(-300, 0, 96);
        e.kamera.winkel = karte::Vektor3f(0.0F, 0.0F, 0.0F);
    }));
    add(warteBis("ECHTFX Rot: Texturen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(2.0));   // die Effekte laufen 600 ms nach dem Start an; danach leben alle Durchgaenge
    auto a = std::make_shared<FxRotAbschnitt>();
    auto b = std::make_shared<FxRotAbschnitt>();
    auto c = std::make_shared<FxRotAbschnitt>();
    add(fxRotAbschnitt("A, Blick auf die Feuer", 0.0F, kFxRotBilder, a));
    add(fxRotAbschnitt("B, Blick auf den Dampf (ein Stapel ueber 64 KB)", 180.0F, 30, b));
    add(fxRotAbschnitt("C, wieder auf die Feuer", 0.0F, kFxRotBilder, c));
    add(pruefe("ECHTFX Rot: nach einem grossen Stapel kostet das Zeichnen der Effekte nicht mehr als vorher - hoechstens 4 verworfene Bytes je "
               "geschriebenem in den Einmal-Puffern, Effektzeit hoechstens 3-mal A + 5 ms",
               [da, a, b, c] {
                   diag::detail("Knopftest: ECHTFX Rot - A: " + a->text());
                   diag::detail("Knopftest: ECHTFX Rot - B: " + b->text());
                   diag::detail("Knopftest: ECHTFX Rot - C: " + c->text());
                   if (!*da) { return true; }
                   return a->bilder > 0 && c->bilder > 0 && a->aufrufe / a->bilder > 100.0 && c->verworfenJeByte() <= 4.0 && a->verworfenJeByte() <= 4.0 &&
                          c->mittel() <= 3.0 * a->mittel() + 5.0;
               }));
    // Bildbeleg: dieselben Teilchen und dasselbe Bild zu festen Zeiten der Effektuhr (Fassungen vergleichen ueber die Zeilen
    // "ECHTFX Bild" und die PNG im Fotoordner). BILDSPEICHER: je Stelle mit 8 Proben (wie bisher, misst nur) und ohne
    // Mehrfachabtastung ("_msaa1", entscheidet), und jedes Bild noch einmal mit den Konstanten bei jedem Aufruf neu hochgeladen.
    struct FxBildStand {
        int msaaVorher = 8;
        std::vector<unsigned char> bezug;   // das Bild mit den Konstanten nur bei Aenderung (wie das Programm zeichnet)
        std::vector<std::string> msaa1Anders;   // Stellen ohne Mehrfachabtastung, an denen beide Bilder abweichen
        kartegpu::KonstantenZahlen konstantenVon;
        std::size_t msaa8Punkte = 0;
        int msaa8Groesste = 0;
        int msaa1Vergleiche = 0;
    };
    auto bs = std::make_shared<FxBildStand>();
    add(tu("BILDSPEICHER: Mehrfachabtastung der Kamera merken, Zaehler der Konstanten", [bs] {
        bs->msaaVorher = ke::editor().kameraE.msaa;
        bs->konstantenVon = kartegpu::konstantenZahlen();
    }));
    for (const double zeit : {4000.0, 6100.0, 8250.0}) {
        for (const float gier : {0.0F, 180.0F}) {
            for (const int msaa : {8, 1}) {
                for (const bool immer : {false, true}) {
                    char name[64];
                    std::snprintf(name, sizeof(name), "echtfx_t%05.0f_%s%s", zeit, gier == 0.0F ? "feuer" : "dampf", msaa == 1 ? "_msaa1" : "");
                    const std::string n = name;
                    add(tu("ECHTFX Bild: Effektuhr fest, Kamerabild 1920 x 1080: " + n + (immer ? ", Konstanten bei jedem Aufruf hochgeladen" : ""),
                           [zeit, gier, msaa, immer] {
                               ke::Editor& e = ke::editor();
                               ke::echtEffekteZeitFest(zeit);
                               e.kamFenster.messBreite = 1920;
                               e.kamFenster.messHoehe = 1080;
                               e.kameraE.msaa = msaa;
                               kartegpu::konstantenImmerHochladen(immer);
                               e.kamera.ursprung = karte::Vektor3f(-300, 0, 96);
                               e.kamera.winkel = karte::Vektor3f(0.0F, gier, 0.0F);
                               ke::neuZeichnen();
                           }));
                    add({"ECHTFX Bild: 8 Bilder", [](int bild) {
                             ke::neuZeichnen();
                             return bild >= 8;
                         }});
                    add(warteBis("ECHTFX Bild: Bilder fertig", [] { return ke::kameraBilderFertig(); }, 3000));
                    add(tu("ECHTFX Bild: " + n + (immer ? " (Konstanten bei jedem Aufruf hochgeladen)" : ""), [n, zeit, msaa, immer, bs] {
                        std::vector<unsigned char> px;
                        int w = 0;
                        int h = 0;
                        std::uint64_t hp = 1469598103934665603ULL;
                        if (ke::kameraBild(px, w, h)) {
                            for (const unsigned char x : px) {
                                hp ^= x;
                                hp *= 1099511628211ULL;
                            }
                            if (const char* ordner = std::getenv("BHED_FOTOS"); !immer && ordner != nullptr && w > 0 && h > 0) {
                                const std::string png = modell::texmalen::pngSchreiben(px.data(), w, h, false);
                                std::ofstream(bhed::utf8Pfad(std::string(ordner) + "\\" + n + ".png"), std::ios::binary) << png;
                            }
                        }
                        const ke::Editor& e = ke::editor();
                        char z[400];
                        if (!immer) {
                            std::snprintf(z, sizeof(z), "Knopftest: ECHTFX Bild %s: Effektuhr %.0f ms, Teilchen %zu, Ecken %zu, Stapel %zu, Netz %016llx, Kamerabild %d x %d %016llx",
                                          n.c_str(), zeit, e.echtLicht.effektTeilchen, e.echtLicht.effektEcken, e.echtLicht.effektStapel,
                                          static_cast<unsigned long long>(e.echtLicht.effektPruefsumme), w, h, static_cast<unsigned long long>(hp));
                            bs->bezug = std::move(px);
                        } else {
                            const FxBildUnterschied u = fxBildUnterschied(bs->bezug, px);
                            if (msaa == 1) {
                                ++bs->msaa1Vergleiche;
                                if (u.punkte != 0U || bs->bezug.empty()) { bs->msaa1Anders.push_back(n); }
                            } else {
                                bs->msaa8Punkte += u.punkte;
                                bs->msaa8Groesste = std::max(bs->msaa8Groesste, u.groesste);
                            }
                            std::snprintf(z, sizeof(z), "Knopftest: BILDSPEICHER Bild %s mit den Konstanten bei jedem Aufruf hochgeladen: %zu Bildpunkte anders, "
                                          "groesste Abweichung %d (%s)", n.c_str(), u.punkte, u.groesste, msaa == 1 ? "entscheidet" : "misst nur");
                        }
                        diag::detail(z);
                    }));
                }
            }
        }
    }
    add(pruefe("BILDSPEICHER: dasselbe Kamerabild, ob die Konstanten nur bei Aenderung oder bei jedem Aufruf hochgeladen werden (ohne "
               "Mehrfachabtastung Byte fuer Byte; mit 8 Proben nur gemessen)",
               [da, bs] {
                   const kartegpu::KonstantenZahlen k = kartegpu::konstantenZahlen();
                   std::string anders;
                   for (const std::string& n : bs->msaa1Anders) { anders += " " + n; }
                   diag::detail("Knopftest: BILDSPEICHER - ohne Mehrfachabtastung " + std::to_string(bs->msaa1Vergleiche) + " Vergleiche, abweichend:" +
                                (anders.empty() ? std::string(" keiner") : anders) + "; mit 8 Proben zusammen " + std::to_string(bs->msaa8Punkte) +
                                " Bildpunkte anders, groesste Abweichung " + std::to_string(bs->msaa8Groesste) + "; Konstanten seit Beginn der Bilder " +
                                std::to_string(k.hochgeladen - bs->konstantenVon.hochgeladen) + "-mal hochgeladen, " +
                                std::to_string(k.gleich - bs->konstantenVon.gleich) + "-mal gleich (nicht hochgeladen)");
                   if (!*da) { return true; }
                   return bs->msaa1Vergleiche == 6 && bs->msaa1Anders.empty() && k.gleich > bs->konstantenVon.gleich;
               }));
    add(tu("ECHTFX Rot: Effektuhr wieder frei, Kamerabild in Fenstergroesse", [bs] {
        ke::Editor& e = ke::editor();
        ke::echtEffekteZeitFest(-1.0);
        e.kamFenster.messBreite = 0;
        e.kamFenster.messHoehe = 0;
        e.kameraE.msaa = bs->msaaVorher;
        kartegpu::konstantenImmerHochladen(false);
    }));
    return s;
}

// --- Punkt 3: Skyportal --------------------------------------------------------------------
std::vector<Schritt> portal() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto f = std::make_shared<std::array<std::array<double, 3>, 2>>();
    const auto oeffnen = [](bool mitPortal) {
        return tu(std::string("Stufe 9d/3: Himmelsraum ") + (mitPortal ? "mit misc_skyportal (Portalraum mit Licht)" : "ohne Skyportal"), [mitPortal] {
            karteDialogeZu();
            stufe9c::himmelKarteSchreiben();
            std::string t = dateiInhalt(stufe9c::himmelKarte());
            if (mitPortal) {
                // der Portalraum weit weg: ein Steinkasten mit hellem Licht und dem misc_skyportal in der Mitte
                karte::Karte k;
                k.klassen = &ke::editor().spiel->klassen;
                auto welt = k.weltHolenOderAnlegen();
                karte::TexturProjektion proj;
                karte::texdefStandard(karte::TexdefArt::Quake, proj);
                const auto quader = [&](const karte::Vektor3f& mitte, const karte::Vektor3f& halb) {
                    auto p = std::make_shared<karte::Pinsel>();
                    p->quaderBauen(karte::Kasten(mitte, halb), "textures/yavin/temple_stone2", proj, k.kontext);
                    welt->kindEinfuegen(p);
                };
                const karte::Vektor3f o(4096, 0, 256);
                quader(o + karte::Vektor3f(0, 0, -264), karte::Vektor3f(264, 264, 8));
                quader(o + karte::Vektor3f(0, 0, 264), karte::Vektor3f(264, 264, 8));
                quader(o + karte::Vektor3f(-264, 0, 0), karte::Vektor3f(8, 256, 256));
                quader(o + karte::Vektor3f(264, 0, 0), karte::Vektor3f(8, 256, 256));
                quader(o + karte::Vektor3f(0, -264, 0), karte::Vektor3f(256, 8, 256));
                quader(o + karte::Vektor3f(0, 264, 0), karte::Vektor3f(256, 8, 256));
                std::string pt = karte::karteSchreiben(k);
                // nur die Pinsel der Welt (ohne die worldspawn-Klammer) an die Welt der Himmelskarte haengen ist
                // umstaendlich - als eigene func_group geht es einfacher
                const std::size_t a = pt.find("// brush");
                const std::size_t e = pt.rfind('}');
                std::string pinsel = a != std::string::npos && e != std::string::npos ? pt.substr(a, e - a) : std::string();
                t += "{\n\"classname\" \"func_group\"\n" + pinsel + "}\n";
                t += "{\n\"classname\" \"misc_skyportal\"\n\"origin\" \"4096 0 256\"\n}\n";
                t += "{\n\"classname\" \"light\"\n\"origin\" \"4096 0 400\"\n\"light\" \"1500\"\n}\n";
            }
            std::ofstream fo(bhed::utf8Pfad(karteTestPfad("s9d_portal.map")), std::ios::binary);
            fo << t;
            fo.close();
            (void)ke::karteOeffnen(karteTestPfad("s9d_portal.map"));
            ke::Editor& e = ke::editor();
            e.kameraE.modus = karte::KameraModus::Textur;
            e.echtLicht.an = true;
            e.echtLicht.backen = false;
            e.kamera.ursprung = karte::Vektor3f(0, 0, 100);
            e.kamera.winkel = karte::Vektor3f(70.0F, 0.0F, 0.0F);   // schraeg nach oben in den Himmel
        });
    };
    add(oeffnen(false));
    add(warteBis("Stufe 9d/3: Texturen (Himmel)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(3.0));
    add(foto("karteneditor_s9d_himmel_ohne_portal"));
    add(tu("Stufe 9d/3: Himmel ohne Portal", [f] { (*f)[0] = mittelFarbe(); }));
    add(oeffnen(true));
    add(warteBis("Stufe 9d/3: Texturen (Portal)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(3.0));
    add(tu("Stufe 9d/3: Himmel mit Portal", [f] { (*f)[1] = mittelFarbe(); }));
    add(foto("karteneditor_s9d_skyportal"));
    add(pruefe("Stufe 9d/3: misc_skyportal - der Himmel zeigt den Portalraum (CG_DrawSkyBoxPortal)", [f] {
        const ke::Editor& e = ke::editor();
        double d = 0;
        for (int c = 0; c < 3; ++c) { d = std::max(d, std::fabs((*f)[1][static_cast<std::size_t>(c)] - (*f)[0][static_cast<std::size_t>(c)])); }
        diag::detail("Knopftest: Stufe 9d/3 - Himmel ohne Portal " + farbText((*f)[0]) + ", mit " + farbText((*f)[1]) + ", Portal " + (e.echtLicht.portal ? "ja" : "nein"));
        const double hell1 = (*f)[1][0] + (*f)[1][1] + (*f)[1][2];
        return e.echtLicht.portal && hell1 > 30.0 && d > 10.0;
    }));
    return s;
}

// --- Punkt 2: misc_model werfen Schatten -----------------------------------------------------
// Ein Modell des Spiels zwischen Punktlicht (0 0 400) und Boden. Der Messpunkt liegt nachweislich im
// Schatten: die Strecke vom Licht zu ihm (und zu acht Nachbarn im Abstand 8) trifft ein Dreieck des
// Modells (Moeller-Trumbore auf den Dreiecken von echtModellFlaechen, also denen von q3map2).
bool streckeTrifft(const karte::Vektor3f& a, const karte::Vektor3f& b, const std::vector<karte::Vektor3f>& d) {
    const karte::Vektor3f r = b - a;
    for (std::size_t i = 0; i + 2 < d.size(); i += 3) {
        const karte::Vektor3f e1 = d[i + 1] - d[i];
        const karte::Vektor3f e2 = d[i + 2] - d[i];
        const karte::Vektor3f p(r[1] * e2[2] - r[2] * e2[1], r[2] * e2[0] - r[0] * e2[2], r[0] * e2[1] - r[1] * e2[0]);
        const float det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];
        if (std::fabs(det) < 1e-6F) { continue; }
        const karte::Vektor3f s = a - d[i];
        const float u = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) / det;
        if (u < 0 || u > 1) { continue; }
        const karte::Vektor3f q(s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]);
        const float v = (r[0] * q[0] + r[1] * q[1] + r[2] * q[2]) / det;
        if (v < 0 || u + v > 1) { continue; }
        const float tt = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) / det;
        if (tt > 0.001F && tt < 0.999F) { return true; }
    }
    return false;
}

std::vector<Schritt> modellSchatten() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto modell = std::make_shared<std::string>();
    auto mitte = std::make_shared<karte::Vektor3f>(0.0F, 0.0F, 0.0F);   // Mitte seiner Grenzen (ohne Skala)
    auto punkt = std::make_shared<karte::Vektor3f>(0.0F, 0.0F, 0.0F);   // Messpunkt auf dem Boden
    auto gefunden = std::make_shared<bool>(false);
    auto f = std::make_shared<std::array<double, 2>>();
    auto schatten = std::make_shared<std::size_t>(0);   // Modelldreiecke in der Schattengeometrie
    add(tu("Stufe 9d/2: ein Modell aus dem Spiel (models/map_objects, .md3, das dickste der ersten 48)", [modell, mitte] {
        // BILDSPEICHER: die Zeit der Stufen fest - der Lichtkegel des Modells (models/map_objects/imp_mine/minelamp_on) flackert
        // mit rgbGen wave nach der Uhr; das Foto karteneditor_s9d_modellschatten wich dort sonst von Lauf zu Lauf ab
        ke::spielbildZeitFest(0.0);
        const auto& sp = ke::editor().karteSpiel;
        if (!sp) { return; }
        float bestes = 0;
        int n = 0;
        for (const std::string& p : sp->fs.dateien("models/map_objects/", "md3", 16)) {
            if (++n > 48) { break; }
            std::string bytes;
            karte::Modell m;
            if (!sp->fs.dateiLesen("models/map_objects/" + p, bytes) || !karte::md3Lesen(bytes, m)) { continue; }
            const float dicke = std::min({m.grenzen.extents[0], m.grenzen.extents[1], m.grenzen.extents[2]});
            if (dicke > bestes) {
                bestes = dicke;
                *modell = "models/map_objects/" + p;
                *mitte = m.grenzen.origin;
            }
        }
    }));
    const auto oeffnen = [modell, mitte, punkt](bool an) {
        return tu(std::string("Stufe 9d/2: Raum mit Punktlicht ") + (an ? "und misc_model darunter" : "ohne Modell"), [modell, mitte, punkt, an] {
            std::string extra;
            if (an) {
                char ort[96];
                std::snprintf(ort, sizeof(ort), "%g %g %g", static_cast<double>(-3.0F * (*mitte)[0]), static_cast<double>(-3.0F * (*mitte)[1]),
                              static_cast<double>(300.0F - 3.0F * (*mitte)[2]));
                extra = "{\n\"classname\" \"misc_model\"\n\"origin\" \"" + std::string(ort) + "\"\n\"modelscale\" \"3\"\n\"model\" \"" + *modell + "\"\n}\n";
            }
            karteDialogeZu();
            raumSchreiben(false, false, extra);
            (void)ke::karteOeffnen(raumKarte());
            ke::Editor& e = ke::editor();
            e.kameraE.modus = karte::KameraModus::Textur;
            e.echtLicht.an = true;
            e.echtLicht.backen = false;
            e.kamera.ursprung = karte::Vektor3f((*punkt)[0], (*punkt)[1], 120.0F);
            e.kamera.winkel = karte::Vektor3f(-89.0F, 0.0F, 0.0F);
        });
    };
    add(oeffnen(true));
    // Endrunde 5: Der Boden muss von der Kamera (z 120) aus frei zu sehen sein. Das Modell (light_base mal 3, z -466 bis
    // 1066) hat den Lichtkegel "beam" mit models/map_objects/imp_mine/minelamp_on (blendFunc GL_ONE GL_ONE): q3map2 leitet
    // aus blendFunc keine Durchsichtigkeit ab (shaders.cpp, nur surfaceparm trans), er wirft also Schatten; die Kamera
    // zeichnet ihn aber additiv ueber den Boden. Am alten Messpunkt (-24 -24) lag seine Kante in der Bildmitte und legte
    // gut 9 Stufen auf den Schatten (mit = Schatten 14 + Kegel 9,4 gegen ohne 22,5) - seit Teil 11 (Lightmap mal 1) mehr
    // als der halbierte Schattenabstand.
    add(tu("Stufe 9d/2: Messpunkt im Schatten des Modells suchen (Strecke Licht - Boden trifft ein Dreieck, Kamera - Boden frei)", [punkt, gefunden] {
        std::vector<karte::Vektor3f> d;
        std::vector<karte::Vektor3f> alleFlaechen;
        karte::echtModellFlaechen(ke::editor().karte, [&d, &alleFlaechen](const karte::EchtModellFlaeche& x) {
            if (x.wirft > 0) { d.insert(d.end(), x.ort.begin(), x.ort.end()); }
            alleFlaechen.insert(alleFlaechen.end(), x.ort.begin(), x.ort.end());
        });
        const karte::Vektor3f licht(0, 0, 400);
        for (int r = 0; r <= 400 && !*gefunden; r += 8) {
            for (int y = -r; y <= r && !*gefunden; y += 8) {
                for (int x = -r; x <= r && !*gefunden; x += 8) {
                    if (std::max(std::abs(x), std::abs(y)) != r) { continue; }
                    bool alle = true;
                    for (int dy = -8; dy <= 8 && alle; dy += 8) {
                        for (int dx = -8; dx <= 8 && alle; dx += 8) {
                            const karte::Vektor3f boden(static_cast<float>(x + dx), static_cast<float>(y + dy), 0.0F);
                            alle = streckeTrifft(licht, boden, d) &&
                                   !streckeTrifft(karte::Vektor3f(boden[0], boden[1], 120.0F), boden, alleFlaechen);
                        }
                    }
                    if (alle) {
                        *punkt = karte::Vektor3f(static_cast<float>(x), static_cast<float>(y), 0.0F);
                        *gefunden = true;
                    }
                }
            }
        }
        ke::Editor& e = ke::editor();
        e.kamera.ursprung = karte::Vektor3f((*punkt)[0], (*punkt)[1], 120.0F);
    }));
    add(warteBis("Stufe 9d/2: Texturen (Modell)", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.5));
    add(tu("Stufe 9d/2: Boden am Messpunkt mit Modell", [f, schatten] {
        (*f)[1] = mittelFarbe(4)[1];
        *schatten = ke::editor().echtLicht.schattenModellDreiecke;
    }));
    add(foto("karteneditor_s9d_modellschatten"));
    add(oeffnen(false));
    add(warteBis("Stufe 9d/2: Texturen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(1.5));
    add(tu("Stufe 9d/2: Boden am Messpunkt ohne Modell", [f] { (*f)[0] = mittelFarbe(4)[1]; }));
    add(pruefe("Stufe 9d/2: misc_model wirft Schatten wie in q3map2 (castShadows in der Welt 1)", [modell, punkt, gefunden, f, schatten] {
        diag::detail("Knopftest: Stufe 9d/2 - Modell " + *modell + ", Dreiecke in der Schattengeometrie " + std::to_string(*schatten) + ", Messpunkt " + (*gefunden ? "" : "(keiner) ") + std::to_string((*punkt)[0]) + " " +
                     std::to_string((*punkt)[1]) + ", Boden ohne " + std::to_string((*f)[0]) + ", mit " + std::to_string((*f)[1]));
        // Echtzeit-Licht mal gpu::kSpielLightmapFaktor (1 seit Teil 11, vorher 2): der halbe Abstand von 5
        return !modell->empty() && *gefunden && *schatten > 0 && (*f)[1] < (*f)[0] - 2.5;
    }));
    add(tu("Stufe 9d/2: Zeit der Stufen wieder frei", [] { ke::spielbildZeitFest(-1.0); }));
    return s;
}

// --- Punkt 5: Patch-Bruecke ----------------------------------------------------------------
std::vector<Schritt> bruecke() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(pruefe("Stufe 9d/5: Patch-Bruecke zwischen zwei Patches - Kanten passgenau, ein Rueckgaengig-Schritt", [] {
        ke::neueKarte();
        ke::Editor& e = ke::editor();
        karte::Karte& k = e.karte;
        auto welt = k.weltHolenOderAnlegen();
        const auto flach = [&](float x0) {
            auto p = std::make_shared<karte::Patch>();
            p->setzeGroesse(3, 3);
            std::vector<karte::PatchPunkt> pk(9);
            for (std::size_t r = 0; r < 3; ++r) {
                for (std::size_t c = 0; c < 3; ++c) {
                    pk[r * 3 + c].vertex = karte::Vektor3f(x0 + static_cast<float>(c) * 64.0F, static_cast<float>(r) * 64.0F, 0.0F);
                    pk[r * 3 + c].texcoord = karte::Vektor2f(static_cast<float>(c) * 0.5F, static_cast<float>(r) * 0.5F);
                }
            }
            p->punkteSetzen(pk);
            p->setzeShader("textures/yavin/temple_stone2");
            welt->kindEinfuegen(p);
            return p;
        };
        auto a = flach(0);
        auto b = flach(256);   // Luecke von 128 zwischen x 128 und x 256
        k.auswahl.leeren();
        k.auswahl.waehlen(welt, a);
        k.auswahl.waehlen(welt, b);
        const std::size_t vorher = welt->kinder().size();
        const std::size_t undoVorher = k.undo.undoAnzahl();
        karte::Protokoll pr;
        const bool ok = karte::patchBruecke(k, pr);
        std::shared_ptr<karte::Patch> neu;
        for (const auto& c : welt->kinder()) {
            if (c != a && c != b && c->art() == karte::Primitiv::Art::Patch) { neu = std::static_pointer_cast<karte::Patch>(c); }
        }
        bool passt = neu != nullptr && neu->breite() == 3 && neu->hoehe() == 3;
        if (passt) {
            // eine Zeile der Bruecke = die Kante x 128 von a, die andere = die Kante x 256 von b (gleiche Punkte)
            const auto zeile = [&neu](std::size_t r, float x) {
                bool g = true;
                for (std::size_t c = 0; c < 3; ++c) { g = g && neu->punkt(r, c).vertex[0] == x; }
                return g;
            };
            passt = (zeile(0, 128) && zeile(2, 256)) || (zeile(0, 256) && zeile(2, 128));
        }
        const std::size_t undoNachher = k.undo.undoAnzahl();
        (void)k.undo.undo();
        const std::size_t nachUndo = welt->kinder().size();
        (void)k.undo.redo();
        const std::size_t nachRedo = welt->kinder().size();
        diag::detail("Knopftest: Stufe 9d/5 - Bruecke " + std::string(ok ? "ja" : "nein") + ", Patches " + std::to_string(vorher) + " -> " +
                     std::to_string(nachRedo) + ", Kanten " + (passt ? "passgenau" : "falsch") + ", Undo-Schritte +" + std::to_string(undoNachher - undoVorher) +
                     ", nach Undo " + std::to_string(nachUndo));
        return ok && passt && undoNachher == undoVorher + 1 && nachUndo == vorher && nachRedo == vorher + 1;
    }));
    add(pruefe("Stufe 9d/5: Patch-Bruecke mit nur einem Patch: abgelehnt, nichts geaendert", [] {
        ke::neueKarte();
        karte::Karte& k = ke::editor().karte;
        auto welt = k.weltHolenOderAnlegen();
        auto p = std::make_shared<karte::Patch>();
        p->setzeGroesse(3, 3);
        welt->kindEinfuegen(p);
        k.auswahl.leeren();
        k.auswahl.waehlen(welt, p);
        karte::Protokoll pr;
        const std::size_t u = k.undo.undoAnzahl();
        const std::size_t vorher = welt->kinder().size();
        const bool ok = karte::patchBruecke(k, pr);
        diag::detail("Knopftest: Stufe 9d/5 - ein Patch: Bruecke " + std::string(ok ? "ja" : "nein") + ", Undo " + std::to_string(u) + " -> " +
                     std::to_string(k.undo.undoAnzahl()) + ", Kinder " + std::to_string(vorher) + " -> " + std::to_string(welt->kinder().size()));
        return !ok && k.undo.undoAnzahl() == u && welt->kinder().size() == vorher;
    }));
    return s;
}

// VIS-Fund md_rev_TarisUpper2: vor einem vollen -vis Portale, Cluster und Arbeitsspeicher aus der
// Portaldatei in der Konsole; ab der Portal-Schwelle des Optimierers die Warnung mit den Auswegen und dem
// Hinweis auf das Original (_q3map2_cmdline mit -vis -fast); vor -vis -fast nichts davon.
std::string quaderText(int x0, int y0, int z0, int x1, int y1, int z1) {
    const int p[6][9] = {{x1, y1, z1, x1, y0, z1, x0, y1, z1}, {x1, y1, z1, x0, y1, z1, x1, y1, z0}, {x1, y1, z1, x1, y1, z0, x1, y0, z1},
                         {x0, y0, z0, x1, y0, z0, x0, y1, z0}, {x0, y0, z0, x0, y0, z1, x1, y0, z0}, {x0, y0, z0, x0, y1, z0, x0, y0, z1}};
    std::string t = "{\n";
    for (const auto& e : p) {
        char z[256];
        std::snprintf(z, sizeof(z), "( %d %d %d ) ( %d %d %d ) ( %d %d %d ) yavin/temple_stone2 0 0 0 0.5 0.5 0 0 0\n", e[0], e[1], e[2], e[3], e[4], e[5],
                      e[6], e[7], e[8]);
        t += z;
    }
    return t + "}\n";
}

std::vector<Schritt> visHinweis() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto schwelle = std::make_shared<int>(0);
    add(tu("Stufe 9d/VIS: Steinraum mit Zwischenwand und Tuer, _q3map2_cmdline mit -vis -fast, Portal-Schwelle 1, Eintraege VIS voll und -fast", [schwelle] {
        karteDialogeZu();
        stufe3::q3map2Bereitstellen();
        ke::bauMenueSicherstellen();
        ke::Editor& e = ke::editor();
        e.bau = ke::Editor::BauEinstellungen{};
        *schwelle = e.optimierer.portalSchwelle;
        e.optimierer.portalSchwelle = 1;
        raumSchreiben(false, false,
                      "{\n\"classname\" \"func_group\"\n" + quaderText(-8, -512, 0, 8, -64, 512) + quaderText(-8, 64, 0, 8, 512, 512) +
                          quaderText(-8, -64, 128, 8, 64, 512) + "}\n");
        (void)ke::karteOeffnen(raumKarte());
        e.karte.welt()->setzen("_q3map2_cmdline", "-bsp -meta; -vis -fast; -light -fast -patchshadows -samples 2 -filter -bounce 2");
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test VIS voll", {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -saveprt -threads 1 \"[MapFile]\""}});
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test VIS schnell", {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -fast -threads 1 \"[MapFile]\""}});
        ke::konsoleLeeren();
    }));
    add(stufe3::bauMenuepunkt("Test VIS voll"));
    add(stufe8::warteSek("Bau mit vollem VIS fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("volles VIS: Portale, Cluster und Speicher aus der .prt in der Konsole, dazu die Warnung (Schwelle 1), das Original mit -vis -fast und die Auswege", [] {
        const std::string bsp = ke::bauVariablen().at("BspFile");
        const karte::VisBedarf v = karte::visBedarfAusPrt(dateiInhalt(bsp.substr(0, bsp.size() - 4) + ".prt"));
        char z[1024];
        std::snprintf(z, sizeof(z), ke::trKN(Str::KeVisBedarf, v.portale, v.cluster), std::to_string(v.portale).c_str(), std::to_string(v.cluster).c_str(), v.speicherMB / 1024.0,
                      static_cast<double>(bauplattform::arbeitsspeicherMB()) / 1024.0);
        char lang[512];
        std::snprintf(lang, sizeof(lang), ke::trK(Str::KeVisLang), "1");
        const std::string k = stufe3::konsoleText();
        diag::detail("Knopftest: Stufe 9d/VIS - " + std::string(z) + " (" + std::to_string(v.passagen) + " Passagen)");
        return v.ok && v.portale > 0 && v.cluster > 1 && k.find(z) != std::string::npos && k.find(lang) != std::string::npos &&
               k.find(ke::trK(Str::KeVisOriginalFast)) != std::string::npos && k.find(ke::trK(Str::KeVisAuswege)) != std::string::npos &&
               k.find(z) < k.find("-vis -saveprt -threads 1");
    }));
    add(tu("Konsole leeren", [] { ke::konsoleLeeren(); }));
    add(stufe3::bauMenuepunkt("Test VIS schnell"));
    add(stufe8::warteSek("Bau mit -vis -fast fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("-vis -fast: kein Hinweis auf das volle VIS", [] {
        const std::string k = stufe3::konsoleText();
        const std::string kopf = stufe8::vorlageAnfang(Str::KeVisBedarf);
        return k.find("-vis -fast -threads 1") != std::string::npos && k.find(kopf) == std::string::npos;
    }));
    // vis1: Build > Dasselbe VIS in jedem Bau - der Schalter im -vis-Befehl, die Einstellung gespeichert,
    // bhed_q3map2 rechnet deterministisch; wieder aus: der Befehl ohne Schalter
    add(tu("Konsole leeren", [] { ke::konsoleLeeren(); }));
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(klick(ke::trK(Str::KeVisExakt), "##Menu_", 0, false));
    add(pause(0.5));
    add(pruefe("vis1: Build > Dasselbe VIS in jedem Bau an, gespeichert", [] {
        return ke::editor().bau.visExakt && g_app->settings.karte["BhedVisExact"] == "1";
    }));
    add(stufe3::bauMenuepunkt("Test VIS voll"));
    add(stufe8::warteSek("Bau mit -bhedvisexact gestartet", [] { return stufe3::konsoleText().find("-bhedvisexact") != std::string::npos; }, 60));
    add(stufe8::warteSek("Bau mit -bhedvisexact fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pause(1.0));
    add(pruefe("vis1: -vis mit -bhedvisexact, bhed_q3map2 meldet das deterministische VIS", [] {
        const std::string k = stufe3::konsoleText();
        return k.find("-vis -saveprt -threads 1 -bhedvisexact -bhedvisstate \"") != std::string::npos &&
               k.find("BehavEd: deterministic vis (the result of -threads 1)") != std::string::npos;
    }));
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(klick(ke::trK(Str::KeVisExakt), "##Menu_", 0, false));
    add(pause(0.5));
    add(pruefe("vis1: wieder aus, gespeichert", [] { return !ke::editor().bau.visExakt && g_app->settings.karte["BhedVisExact"] == "0"; }));
    add(tu("Portal-Schwelle zurueck, Eintraege weg", [schwelle] {
        ke::Editor& e = ke::editor();
        e.optimierer.portalSchwelle = *schwelle;
        std::erase_if(e.bauProjekt.eintraege, [](const karte::BauEintrag& b) { return b.name == "Test VIS voll" || b.name == "Test VIS schnell"; });
    }));
    return s;
}

// --- ECHTFX: Messung mit wenigen Effekten (nur auf Wunsch: BHED_STUFE9D_NUR=fxwenig) ----------------------------------------
// Der Raum von fxrot mit drei Feuern vor der Kamera; 300 Bilder, die Kamera dreht sich langsam hin und her. Je 100 Bilder das
// Mittel der Effektzeit und des Bildabstands.
std::vector<Schritt> fxWenig() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("ECHTFX Wenig: Raum mit drei Feuern", [] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.karte.undo.alsGespeichertMarkieren();
        std::string t;
        for (int j = 0; j < 3; ++j) {
            t += "{\n\"classname\" \"fx_runner\"\n\"origin\" \"0 " + std::to_string(-100 + j * 100) + " 16\"\n\"fxFile\" \"env/fire\"\n}\n";
        }
        raumSchreiben(false, false, t);
        (void)ke::karteOeffnen(raumKarte());
        e.kameraE.modus = karte::KameraModus::Textur;
        e.echtLicht.an = true;
        e.echtLicht.backen = false;
        e.echtLicht.effekte = true;
        e.kamera.ursprung = karte::Vektor3f(-300, 0, 96);
        e.kamera.winkel = karte::Vektor3f(0.0F, 0.0F, 0.0F);
    }));
    add(warteBis("ECHTFX Wenig: Texturen", [] { return ke::kameraBilderFertig(); }, 3000));
    add(pause(2.0));
    auto ms = std::make_shared<std::vector<double>>();
    auto abstand = std::make_shared<std::vector<double>>();
    add({"ECHTFX Wenig: 300 Bilder", [ms, abstand](int b) {
             ke::Editor& e = ke::editor();
             if (b > 2) {
                 ms->push_back(e.echtLicht.effektMs);
                 abstand->push_back(static_cast<double>(ImGui::GetIO().DeltaTime) * 1000.0);
             }
             e.kamera.winkel[1] = static_cast<float>(std::sin(b * 0.02) * 20.0);
             ke::neuZeichnen();
             return b >= 302;
         }});
    add(tu("ECHTFX Wenig: Ergebnis", [ms, abstand] {
        std::string z = "Knopftest: ECHTFX Wenig - je 100 Bilder Effekte / Bildabstand im Mittel (ms):";
        for (std::size_t von = 0; von + 100 <= ms->size(); von += 100) {
            double a = 0;
            double b = 0;
            for (std::size_t i = von; i < von + 100; ++i) {
                a += (*ms)[i];
                b += (*abstand)[i];
            }
            char t[64];
            std::snprintf(t, sizeof(t), " %.3f / %.2f", a / 100.0, b / 100.0);
            z += t;
        }
        diag::detail(z);
    }));
    return s;
}

// --- EFXGRENZE Teil 3: Effekte wie im Spiel im Spielbild der Karte (allein: BHED_STUFE9D_NUR=efxvorrat) ----------------------------
// (Der Rauch steht mindestens 310 Einheiten vor der Wand: naeher ragen seine Vierecke - bis 90 gross, seitlich bis 60 getrieben - durch
// die Wand in die andere Haelfte, und die zeigt das Spiel aus dem PVS der rechten Haelfte nicht.)
// Eigene Karte: der Raum von Stufe 9d, durch eine Wand bei x = 0 in zwei geschlossene Haelften geteilt (q3map2 -vis -fast: keine sieht
// die andere). Links 40 volumetric/black_smoke2 - mehr, als der Vorrat MAX_EFFECTS 1200 haelt -, rechts 6 volumetric/pressurized_steam
// (ohne cullrange, zusammen unter 1200). Schnell-Backen und Spielbild, feste Zeit 20 s; je Kamera der Schalter Effects as in game an und
// aus (aus = wie bis rc613). Links: der Vorrat haelt hoechstens 1200, die Laeufer rechts spielen nicht. Rechts: die Laeufer links sind
// gestrichen, liegen aber hinter der Wand - das Bild ohne Mehrfachabtastung ist mit und ohne Schalter Byte fuer Byte dasselbe.
std::string efxSpielbildExtra() {
    std::string t = "{\n\"classname\" \"func_group\"\n" + quaderText(-8, -512, 0, 8, 512, 512) + "}\n";
    t += "{\n\"classname\" \"light\"\n\"origin\" \"-256 0 400\"\n\"light\" \"600\"\n}\n";
    t += "{\n\"classname\" \"light\"\n\"origin\" \"256 0 400\"\n\"light\" \"600\"\n}\n";
    char z[200];
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 8; ++j) {
            std::snprintf(z, sizeof(z), "{\n\"classname\" \"fx_runner\"\n\"origin\" \"%d %d 16\"\n\"fxFile\" \"volumetric/black_smoke2\"\n}\n", -470 + i * 40,
                          -420 + j * 120);
            t += z;
        }
    }
    for (int j = 0; j < 6; ++j) {
        std::snprintf(z, sizeof(z), "{\n\"classname\" \"fx_runner\"\n\"origin\" \"300 %d 16\"\n\"fxFile\" \"volumetric/pressurized_steam\"\n}\n", -250 + j * 100);
        t += z;
    }
    return t;
}

std::string efxStandText(const ke::SpielbildStand& st) {
    char t[200];
    std::snprintf(t, sizeof(t), "Vorrat %d (%zu geraeumt), %zu Teilchen, %d Ecken, %d von %d Laeufern spielen", st.effektVorrat, st.effektGeraeumt,
                  st.effektGezogen, st.effektEcken, st.effektSpielen, st.effektLaeufer);
    return t;
}

std::vector<Schritt> efxSpielbild() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto da = std::make_shared<bool>(false);
    auto vorher = std::make_shared<std::array<int, 2>>();
    add(tu("EFXGRENZE Spielbild: black_smoke2 und pressurized_steam im Spiel?", [da, vorher] {
        const auto& sp = ke::editor().spiel;
        std::string t;
        *da = sp && sp->fs.textLesen("effects/volumetric/black_smoke2.efx", t) && sp->fs.textLesen("effects/volumetric/pressurized_steam.efx", t);
        if (!*da) { diag::detail("Knopftest: EFXGRENZE Spielbild - Effekte fehlen im Spiel, Teil uebersprungen"); }
        (*vorher)[0] = g_app->effekteWieImSpiel ? 1 : 0;
        (*vorher)[1] = g_app->settings.rExtMultisample;
    }));
    add(tu("EFXGRENZE Spielbild: zwei Raeume, links 40 Rauch, rechts 6 Dampf; Schnell-Backen und Spielbild", [da] {
        if (!*da) { return; }
        karteDialogeZu();
        stufe3::q3map2Bereitstellen();
        ke::Editor& e = ke::editor();
        e.karte.undo.alsGespeichertMarkieren();
        raumSchreiben(false, false, efxSpielbildExtra());
        (void)ke::karteOeffnen(raumKarte());
        e.kameraE.modus = karte::KameraModus::Textur;
        e.kamera.ursprung = karte::Vektor3f(-490, 0, 200);
        e.kamera.winkel = karte::Vektor3f(-20.0F, 0.0F, 0.0F);
        g_app->effekteWieImSpiel = true;
        g_app->settings.rExtMultisample = 0;   // ohne Mehrfachabtastung (BILDSPEICHER): Bild fuer Bild vergleichbar
        e.echtLicht.an = true;
        e.echtLicht.effekte = true;
        e.echtLicht.pauseSekunden = 0.2;
        e.echtLicht.backen = true;
        e.echtLicht.spielbild = true;
    }));
    add(stufe9c::langeWarten("EFXGRENZE Spielbild: Schnell-Backen fertig", [da] {
        if (!*da) { return true; }
        const ke::Editor& e = ke::editor();
        if (e.echtLicht.bauStand == 5) {
            meldeFehler("EFXGRENZE Spielbild: Schnell-Backen gescheitert");
            return true;
        }
        return e.echtLicht.gebackenZeigen;
    }, 400000));
    add(stufe9c::langeWarten("EFXGRENZE Spielbild: Spielbild da", [da] { return !*da || ke::editor().echtLicht.spielbildGezeigt; }, 20000));
    add(tu("EFXGRENZE Spielbild: feste Zeit 20 s", [] { ke::spielbildZeitFest(20.0); }));
    add(pause(0.5));
    auto an = std::make_shared<ke::SpielbildStand>();
    auto aus = std::make_shared<ke::SpielbildStand>();
    const auto messen = [&add, da](const std::string& was, std::shared_ptr<ke::SpielbildStand> ziel, bool schalter, std::shared_ptr<std::vector<unsigned char>> bild) {
        add(tu("EFXGRENZE Spielbild: " + was + (schalter ? " an" : " aus"), [schalter] { g_app->effekteWieImSpiel = schalter; }));
        add(pause(0.4));
        add(tu("EFXGRENZE Spielbild: " + was + (schalter ? " an, Zahlen" : " aus, Zahlen"), [da, was, ziel, schalter, bild] {
            if (!*da) { return; }
            *ziel = ke::spielbildStand();
            int w = 0;
            int h = 0;
            if (bild) { (void)ke::kameraBild(*bild, w, h); }
            diag::detail("Knopftest: EFXGRENZE Spielbild " + was + (schalter ? " an:  " : " aus: ") + efxStandText(*ziel));
        }));
    };
    messen("links (Rauch)", aus, false, nullptr);
    messen("links (Rauch)", an, true, nullptr);
    add(pruefe("EFXGRENZE Spielbild links - hoechstens 1200 im Vorrat und im Bild, die 6 Laeufer hinter der Wand spielen nicht (aus: alle, ueber 2000)",
               [da, an, aus] {
                   return !*da || (an->effektVorrat > 1000 && an->effektVorrat <= kEffektVorratSp && an->effektGezogen <= kEffektVorratSp + kEffektVorratSp / 20 &&
                                   an->effektGeraeumt > 0U && an->effektSpielen == 40 && aus->effektVorrat < 0 && aus->effektGezogen > 2000U &&
                                   aus->effektSpielen == 46);
               }));
    // rechts: die Kamera in die andere Haelfte; der Schalter aus und wieder an faengt die Buchhaltung mit diesem Auge neu an
    add(tu("EFXGRENZE Spielbild: Kamera rechts vor den Dampf", [] {
        ke::Editor& e = ke::editor();
        e.kamera.ursprung = karte::Vektor3f(80, -400, 120);
        e.kamera.winkel = karte::Vektor3f(-10.0F, 60.0F, 0.0F);
    }));
    auto bildAus = std::make_shared<std::vector<unsigned char>>();
    auto bildAn = std::make_shared<std::vector<unsigned char>>();
    auto an2 = std::make_shared<ke::SpielbildStand>();
    auto aus2 = std::make_shared<ke::SpielbildStand>();
    messen("rechts (Dampf)", aus2, false, bildAus);
    messen("rechts (Dampf)", an2, true, bildAn);
    add(pruefe("EFXGRENZE Spielbild rechts - die 40 Laeufer hinter der Wand sind gestrichen, das Bild (ohne Mehrfachabtastung) ist dasselbe",
               [da, an2, aus2, bildAn, bildAus] {
                   if (!*da) { return true; }
                   const FxBildUnterschied u = fxBildUnterschied(*bildAn, *bildAus);
                   diag::detail("Knopftest: EFXGRENZE Spielbild rechts - Bild an gegen aus: " + std::to_string(u.punkte) + " Bildpunkte verschieden (groesste " +
                                std::to_string(u.groesste) + "), " + std::to_string(bildAn->size()) + " Bytes");
                   return !bildAn->empty() && u.punkte == 0U && an2->effektSpielen == 6 && aus2->effektSpielen == 46 && an2->effektGeraeumt == 0U;
               }));
    // Teil 4: die Echtzeit-Ansicht (ohne .bsp, also ohne PVS) - der Hinweis oben rechts, das Bild bleibt, wie es ist
    auto hinweisAn = std::make_shared<std::array<long long, 2>>();
    auto hinweisAus = std::make_shared<std::array<long long, 2>>();
    auto textAn = std::make_shared<std::string>();
    auto textAus = std::make_shared<std::string>();
    auto echtAn = std::make_shared<std::vector<unsigned char>>();
    auto echtAus = std::make_shared<std::vector<unsigned char>>();
    add(tu("EFXGRENZE Echtzeit: Spielbild aus, Kamera links, Effektuhr 20 s, ohne Mehrfachabtastung", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.spielbild = false;
        e.kamera.ursprung = karte::Vektor3f(-490, 0, 200);
        e.kamera.winkel = karte::Vektor3f(-20.0F, 0.0F, 0.0F);
        e.kameraE.msaa = 1;
        ke::echtEffekteZeitFest(20000.0);
    }));
    for (const bool schalter : {true, false}) {
        auto zahl = schalter ? hinweisAn : hinweisAus;
        auto text = schalter ? textAn : textAus;
        auto bild = schalter ? echtAn : echtAus;
        add(tu(std::string("EFXGRENZE Echtzeit: Schalter ") + (schalter ? "an" : "aus"), [schalter] { g_app->effekteWieImSpiel = schalter; }));
        add(pause(0.6));
        add(tu(std::string("EFXGRENZE Echtzeit: Hinweis ") + (schalter ? "an" : "aus"), [da, zahl, text, bild, schalter] {
            if (!*da) { return; }
            const ke::Editor& e = ke::editor();
            (*zahl)[0] = e.echtLicht.effektVorratGewollt;
            (*zahl)[1] = e.echtLicht.effektVorratAktiv;
            *text = e.echtLicht.effektVorratHinweis;
            int w = 0;
            int h = 0;
            (void)ke::kameraBild(*bild, w, h);
            diag::detail(std::string("Knopftest: EFXGRENZE Echtzeit ") + (schalter ? "an" : "aus") + ": gewollt " + std::to_string((*zahl)[0]) +
                         ", im Vorrat " + std::to_string((*zahl)[1]) + ", Hinweis \"" + *text + "\"");
        }));
    }
    add(pruefe("EFXGRENZE Echtzeit-Ansicht - der Hinweis nennt mehr als 1200 gewollte Teilchen und den Rauch, das Bild ist mit und ohne Schalter dasselbe",
               [da, hinweisAn, hinweisAus, textAn, textAus, echtAn, echtAus] {
                   if (!*da) { return true; }
                   const FxBildUnterschied u = fxBildUnterschied(*echtAn, *echtAus);
                   diag::detail("Knopftest: EFXGRENZE Echtzeit - Bild an gegen aus: " + std::to_string(u.punkte) + " Bildpunkte verschieden");
                   return (*hinweisAn)[0] > 2000 && (*hinweisAn)[1] > 1000 && (*hinweisAn)[1] <= kEffektVorratSp && textAn->find("black_smoke2") != std::string::npos &&
                          (*hinweisAus)[0] < 0 && textAus->empty() && !echtAn->empty() && u.punkte == 0U;
               }));
    add(tu("EFXGRENZE Spielbild: aufraeumen", [vorher] {
        ke::echtEffekteZeitFest(-1.0);
        ke::editor().kameraE.msaa = 8;
        ke::spielbildZeitFest(-1.0);
        g_app->effekteWieImSpiel = (*vorher)[0] != 0;
        g_app->settings.rExtMultisample = (*vorher)[1];
        ke::Editor& e = ke::editor();
        e.echtLicht.spielbild = false;
        e.echtLicht.backen = false;
    }));
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s;
    // ECHTFX: allein der Teil fxrot (Rot/Gruen, Bildbeleg) bzw. die Messung fxwenig
    if (const char* nur = std::getenv("BHED_STUFE9D_NUR"); nur != nullptr && (std::strcmp(nur, "fxrot") == 0 || std::strcmp(nur, "fxwenig") == 0)) {
        for (Schritt& x : mitEditorZeichner("ECHTFX", std::strcmp(nur, "fxrot") == 0 ? fxRot() : fxWenig())) { s.push_back(std::move(x)); }
        s.push_back(tu("Stufe 9d: Echtzeit-Licht aus, neue Karte", [] {
            ke::editor().echtLicht.an = false;
            ke::neueKarte();
        }));
        return s;
    }
    // EFXGRENZE Teil 3: allein die Pruefung des Spielbilds
    if (const char* nur = std::getenv("BHED_STUFE9D_NUR"); nur != nullptr && std::strcmp(nur, "efxvorrat") == 0) {
        for (Schritt& x : mitEditorZeichner("EFXGRENZE", efxSpielbild())) { s.push_back(std::move(x)); }
        s.push_back(tu("Stufe 9d: Echtzeit-Licht aus, neue Karte", [] {
            ke::editor().echtLicht.an = false;
            ke::neueKarte();
        }));
        return s;
    }
    for (Schritt& x : visHinweis()) { s.push_back(std::move(x)); }
    for (Schritt& x : mitEditorZeichner("Stufe 9d/2", modellSchatten())) { s.push_back(std::move(x)); }
    for (Schritt& x : nebel()) { s.push_back(std::move(x)); }
    for (Schritt& x : effekte()) { s.push_back(std::move(x)); }
    for (Schritt& x : mitEditorZeichner("ECHTFX", fxRot())) { s.push_back(std::move(x)); }
    for (Schritt& x : mitEditorZeichner("EFXGRENZE", efxSpielbild())) { s.push_back(std::move(x)); }
    for (Schritt& x : portal()) { s.push_back(std::move(x)); }
    for (Schritt& x : bruecke()) { s.push_back(std::move(x)); }
    s.push_back(tu("Stufe 9d: Echtzeit-Licht aus, neue Karte", [] {
        ke::editor().echtLicht.an = false;
        ke::neueKarte();
    }));
    return s;
}

}  // namespace stufe9d
