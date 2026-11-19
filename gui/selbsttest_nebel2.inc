// selbsttest_nebel2.inc - NEBEL2: der Nebel in den spielnahen Ansichten wie im Spiel (OpenJK und Movie Duels).
//
// Allein: BHED_KARTE_NUR=nebel2 (Modus karteneditor). Eingebunden in gui/selbsttest.cpp nach den Editor-Tests (braucht
// editorportal::tga32 und stufe9d). Notizen: docs/intern/NOTIZEN_nebel2_1811.md.
//
// Die Sollwerte kommen aus der Quelle, nicht aus einem alten Bild: fuer "zeichnet nichts" ein Bild derselben Karte ohne die
// Flaeche (gleiche Kamera, gleiches Licht), fuer den Nebel die C++-Abschrift von RB_CalcFogTexCoords und tr.fogImage
// (karte::echtNebelSt, karte::echtNebelBild) auf der Farbe ohne Nebel.
//
// NEBEL3 (selbsttest_nebel3.inc) haengt seine Punkte an diesen Lauf; BHED_NEBEL_NUR=<Liste mit Kommas> faehrt nur die genannten
// Punkte (a, b, c, d, e hier; 1 ... dort).
namespace nebel3 {
std::vector<Schritt> punkte(const std::function<bool(const char*)>& will);   // selbsttest_nebel3.inc
void quelleDazu(std::vector<Pk3Datei>& pk3);                                   // ... seine Dateien im .pk3 des Tests
}  // namespace nebel3

namespace nebel2 {

namespace ke = karteneditor;

// Shader und Bilder des Tests als .pk3 im Laufordner: der Editor liest sie als Extra Resource Path, das Spielbild (Zeichner der
// Vorschau) als Spielordner dieser Sitzung - wie ein Mod-Ordner (Vorlage: editorportal R2a).
std::string quelle() { return stufe2::laufDatei("nebel2_quelle"); }
// Die feste Zeit (s) von Spielbild und Echtzeit-Licht in den Messungen (ke::spielbildZeitFest); NEBEL3 Punkt 3 stellt sie vor,
// damit sein Effekt schon laeuft
double& testZeit() {
    static double z = 0.0;
    return z;
}
std::string karte() { return karteTestPfad("nebel2_raum.map"); }

// Die Spielordner der Sitzung vor dem Test (ohne den Extra Resource Path des Tests) - fuer Movie Duels wieder diese
std::vector<std::string>& laufOrdner() {
    static std::vector<std::string> o;
    return o;
}
// ... und der Engine-Pfad des Editors vor dem Test
std::string& laufEngine() {
    static std::string e;
    return e;
}

// Punkt A: ein Skript ohne Stufe (kein Nebel), eines nur mit $lightmap und die Gegenprobe Lightmap mal weisses Bild
constexpr const char* kLeer = "textures/nebel2/leer";
constexpr const char* kLicht = "textures/nebel2/licht";
constexpr const char* kLichtWeiss = "textures/nebel2/lichtweiss";
// Punkt C: durchscheinend (GL_ONE GL_ONE, ein graues Bild 64 64 64), Punkt D: q3map_noFog (Lightmap mal Grau, deckend)
constexpr const char* kGlas = "textures/nebel2/glas";
constexpr const char* kOhneNebel = "textures/nebel2/ohnenebel";
constexpr int kGrau = 64;
// Punkt E: ein Patch (Lightmap mal Grau, beidseitig) und ein Modell (Viereck, md3Paket wie ein Import)
constexpr const char* kPatch = "textures/nebel2/patch";
std::string& modellPfad() {
    static std::string p;
    return p;
}
karte::Md3Paket viereckModell() {
    karte::ImportNetz netz;
    karte::ImportTeil t;
    t.name = "viereck";
    t.material = "viereck";
    t.textur = "viereck.tga";
    t.texturEndung = "tga";
    t.texturDaten = editorportal::tga32(16, 16, [](int, int) {
        return std::array<unsigned char, 4>{static_cast<unsigned char>(kGrau * 2), static_cast<unsigned char>(kGrau * 2), static_cast<unsigned char>(kGrau * 2), 255};
    });
    t.hatUv = true;
    // senkrecht in x 0, y -100 .. 100, z 0 .. 200, nach +x (gegen den Uhrzeiger von +x gesehen)
    const double ecken[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (const auto& e : ecken) {
        karte::ImportPunkt q;
        q.x = 0.0;
        q.y = 100.0 * e[0];
        q.z = 100.0 + 100.0 * e[1];
        t.punkte.push_back(q);
        t.uv.push_back({(e[0] + 1.0) * 0.5, (1.0 - e[1]) * 0.5});
    }
    t.dreiecke.push_back({0, 1, 2});
    t.dreiecke.push_back({0, 2, 3});
    netz.teile.push_back(std::move(t));
    return karte::md3Paket(netz, "nebel2viereck");
}

void quelleSchreiben() {
    std::vector<Pk3Datei> pk3(4);
    pk3[0].name = "shaders/nebel2.shader";
    pk3[0].inhalt = std::string(kLeer) +
                    "\n{\n\tqer_editorimage textures/nebel2/editor\n\tsurfaceparm nonsolid\n\tsurfaceparm trans\n\tsurfaceparm nolightmap\n}\n" +
                    kLicht + "\n{\n\tqer_editorimage textures/nebel2/editor\n\t{\n\t\tmap $lightmap\n\t}\n}\n" + kLichtWeiss +
                    "\n{\n\tqer_editorimage textures/nebel2/editor\n\t{\n\t\tmap $lightmap\n\t}\n\t{\n\t\tmap textures/nebel2/weiss\n"
                    "\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n}\n" + kGlas +
                    "\n{\n\tqer_editorimage textures/nebel2/grau\n\tqer_trans 0.5\n\tsurfaceparm nonsolid\n\tsurfaceparm trans\n"
                    "\tsurfaceparm nolightmap\n\t{\n\t\tmap textures/nebel2/grau\n\t\tblendFunc GL_ONE GL_ONE\n\t}\n}\n" + kOhneNebel +
                    "\n{\n\tqer_editorimage textures/nebel2/grau\n\tq3map_noFog\n\t{\n\t\tmap $lightmap\n\t}\n\t{\n\t\tmap textures/nebel2/grau\n"
                    "\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n}\n";
    pk3[1].name = "textures/nebel2/weiss.tga";
    pk3[1].inhalt = editorportal::tga32(16, 16, [](int, int) { return std::array<unsigned char, 4>{255, 255, 255, 255}; });
    pk3[2].name = "textures/nebel2/editor.tga";
    pk3[2].inhalt = editorportal::tga32(16, 16, [](int x, int y) {
        return ((x / 4 + y / 4) % 2) == 0 ? std::array<unsigned char, 4>{200, 60, 200, 255} : std::array<unsigned char, 4>{60, 200, 60, 255};
    });
    pk3.push_back({"shaders/nebel2_patch.shader", std::string(kPatch) +
                                                      "\n{\n\tqer_editorimage textures/nebel2/grau\n\tcull disable\n\t{\n\t\tmap $lightmap\n\t}\n"
                                                      "\t{\n\t\tmap textures/nebel2/grau\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n}\n"});
    const karte::Md3Paket m = viereckModell();
    if (!m.fehler.empty()) { meldeFehler("NEBEL2: Modell nicht gebaut: " + m.fehler); }
    modellPfad() = m.modellPfad;
    for (const karte::Md3Paket::Datei& d : m.dateien) { pk3.push_back({d.pfad, d.inhalt}); }
    pk3[3].name = "textures/nebel2/grau.tga";
    pk3[3].inhalt = editorportal::tga32(16, 16, [](int, int) {
        return std::array<unsigned char, 4>{static_cast<unsigned char>(kGrau), static_cast<unsigned char>(kGrau), static_cast<unsigned char>(kGrau), 255};
    });
    nebel3::quelleDazu(pk3);
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(quelle()), ec);
    std::string err;
    if (!writePk3(quelle() + "\\nebel2.pk3", pk3, &err)) { meldeFehler("NEBEL2: .pk3 nicht geschrieben: " + err); }
}

// Ein Kasten der Karte: Mitte, halbe Groesse, Shader
struct Kasten {
    karte::Vektor3f mitte;
    karte::Vektor3f halb;
    std::string shader;
};

// Punkt E: was raumSchreiben zusaetzlich in die Karte legt (Patch, misc_model); leer: nichts
std::function<void(karte::Karte&, const std::shared_ptr<karte::Entitaet>&)>& raumZusatz() {
    static std::function<void(karte::Karte&, const std::shared_ptr<karte::Entitaet>&)> f;
    return f;
}

// Der Steinraum von Stufe 9d (1024 x 1024, 512 hoch, ein Punktlicht ueber der Mitte) mit weiteren Kaesten; global: worldspawn "_fog"
void raumSchreiben(const std::vector<Kasten>& kaesten, const std::string& global = std::string()) {
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    if (raumZusatz()) { raumZusatz()(k, welt); }
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    const auto quader = [&](const karte::Vektor3f& mitte, const karte::Vektor3f& halb, const char* shader) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, halb), shader, proj, k.kontext);
        welt->kindEinfuegen(p);
    };
    const char* stein = "textures/yavin/temple_stone2";
    quader(karte::Vektor3f(0, 0, -8), karte::Vektor3f(528, 528, 8), stein);
    quader(karte::Vektor3f(0, 0, 520), karte::Vektor3f(528, 528, 8), stein);
    quader(karte::Vektor3f(-520, 0, 256), karte::Vektor3f(8, 512, 256), stein);
    quader(karte::Vektor3f(520, 0, 256), karte::Vektor3f(8, 512, 256), stein);
    quader(karte::Vektor3f(0, -520, 256), karte::Vektor3f(512, 8, 256), stein);
    quader(karte::Vektor3f(0, 520, 256), karte::Vektor3f(512, 8, 256), stein);
    for (const Kasten& x : kaesten) { quader(x.mitte, x.halb, x.shader.c_str()); }
    if (!global.empty()) { welt->setzen("_fog", global); }
    welt->setzen("_ambient", "60");
    auto licht = k.neueEntitaet("light", false);
    licht->setzen("origin", "0 0 400");
    licht->setzen("light", "800");
    k.entitaetEinfuegen(licht);
    auto start = k.neueEntitaet("info_player_start", false);
    start->setzen("origin", "-400 -400 24");
    k.entitaetEinfuegen(start);
    (void)karte::karteSpeichern(karte(), k, false);
}

// Mittlere Farbe (0..255) im Fenster 32 x 32 um die Bildmitte des Kamerabilds; mit Namen auch das Bild nach BHED_FOTOS
std::array<double, 3> mitte(const std::string& name = std::string()) {
    std::vector<unsigned char> px;
    int w = 0;
    int h = 0;
    std::array<double, 3> r{-1.0, -1.0, -1.0};
    if (!ke::kameraBild(px, w, h) || w < 64 || h < 64) { return r; }
    if (!name.empty()) { editorportal::bmp(name, std::vector<std::uint8_t>(px.begin(), px.end()), w, h); }
    double sum[3] = {0.0, 0.0, 0.0};
    long n = 0;
    for (int y = h / 2 - 16; y < h / 2 + 16; ++y) {
        for (int x = w / 2 - 16; x < w / 2 + 16; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4U;
            for (std::size_t c = 0; c < 3; ++c) { sum[c] += px[i + c]; }
            ++n;
        }
    }
    for (std::size_t c = 0; c < 3; ++c) { r[c] = sum[c] / static_cast<double>(n); }
    return r;
}

// Die Bildpunkte eines Fensters 2 * halb x 2 * halb um die Mitte eines RGBA-Bilds (leer: das Bild ist zu klein)
std::vector<std::array<int, 3>> fensterAus(const std::vector<unsigned char>& px, int w, int h, int halb) {
    std::vector<std::array<int, 3>> r;
    if (halb < 1 || w < 2 * halb || h < 2 * halb || px.size() < static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4U) { return r; }
    for (int y = h / 2 - halb; y < h / 2 + halb; ++y) {
        for (int x = w / 2 - halb; x < w / 2 + halb; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4U;
            r.push_back({px[i], px[i + 1], px[i + 2]});
        }
    }
    return r;
}

// Die Bildpunkte desselben Fensters (fuer den Vergleich Punkt fuer Punkt)
std::vector<std::array<int, 3>> fenster() {
    std::vector<unsigned char> px;
    int w = 0;
    int h = 0;
    if (!ke::kameraBild(px, w, h) || w < 64 || h < 64) { return {}; }
    return fensterAus(px, w, h, 16);
}

// Mittel der groessten Abweichung je Bildpunkt (0..255) zweier Fenster; -1, wenn eines fehlt
double punktAbweichung(const std::vector<std::array<int, 3>>& a, const std::vector<std::array<int, 3>>& b) {
    if (a.empty() || a.size() != b.size()) { return -1.0; }
    double s = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        int m = 0;
        for (std::size_t c = 0; c < 3; ++c) { m = std::max(m, std::abs(a[i][c] - b[i][c])); }
        s += m;
    }
    return s / static_cast<double>(a.size());
}

double abweichung(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    double m = 0.0;
    for (std::size_t c = 0; c < 3; ++c) { m = std::max(m, std::fabs(a[c] - b[c])); }
    return m;
}

// Die Farbe, die RB_FogPass aus `ohne` mischt (GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA, fog->colorInt in Bytes)
// NEBEL3 Punkt 1: unter Movie Duels liegt die Tabelle von r_gammaShaders ueber dem gemischten Bild (spielgamma::gemischt: zurueck vor
// die Tabelle, mischen, Tabelle); unter OpenJK nur das Mischen wie bisher.
std::array<double, 3> nebelGemischt(const std::array<double, 3>& ohne, const float farbe[3], float alpha) {
    double f[3] = {0.0, 0.0, 0.0};
    for (std::size_t c = 0; c < 3; ++c) { f[c] = static_cast<double>(static_cast<unsigned char>(farbe[c] * 255.0F)); }   // ColorBytes4 (tr_bsp.cpp R_LoadFogs)
    return spielgamma::gemischt(ohne, f, static_cast<double>(alpha));
}

// Karte schreiben und oeffnen, Kamera setzen, Schnell-Backen mit Spielbild; danach das Spielbild der neuen Karte
std::vector<Schritt> gebaut(const std::string& was, std::vector<Kasten> kaesten, const karte::Vektor3f& auge, const karte::Vektor3f& winkel,
                            const std::string& global = std::string()) {
    std::vector<Schritt> s;
    auto vorher = std::make_shared<std::uint64_t>(0);
    s.push_back(tu("NEBEL2: " + was + " - Karte, Schnell-Backen, Spielbild", [kaesten, auge, winkel, global, vorher] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.karte.undo.alsGespeichertMarkieren();
        raumSchreiben(kaesten, global);
        (void)ke::karteOeffnen(karte());
        *vorher = ke::spielbildStand().nummer;
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = auge;
        e.kamera.winkel = winkel;
        e.echtLicht.pauseSekunden = 0.2;
        e.echtLicht.backen = true;
        e.echtLicht.spielbild = true;
        ke::spielbildZeitFest(testZeit());
        ++e.sichtStand;
    }));
    s.push_back(stufe9c::langeWarten("NEBEL2: gebacken (" + was + ")", [] {
        const ke::Editor& e = ke::editor();
        if (e.echtLicht.bauStand == 5) {
            meldeFehler("NEBEL2: Schnell-Backen gescheitert");
            return true;
        }
        return e.echtLicht.gebackenZeigen;
    }, 400000));
    s.push_back(stufe9c::langeWarten("NEBEL2: Spielbild da (" + was + ")", [vorher] {
        return ke::editor().echtLicht.spielbildGezeigt && ke::spielbildStand().nummer != *vorher;
    }, 20000));
    s.push_back(warteBis("NEBEL2: Texturen (" + was + ")", [] { return ke::kameraBilderFertig(); }, 20000));
    s.push_back(pause(1.0));
    return s;
}

// Vor allen Punkten: die Shader und Bilder des Tests als Extra Resource Path und Spielordner dieser Sitzung
std::vector<Schritt> quelleEinrichten() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("NEBEL2 A: Shader und Bilder des Tests in einen Extra Resource Path und als Spielordner dieser Sitzung", [] {
        karteDialogeZu();
        ke::editor().karte.undo.alsGespeichertMarkieren();
        quelleSchreiben();
        std::vector<std::string> ordner = aktiveSpielordner();
        laufOrdner() = ordner;
        laufEngine() = ke::editor().enginePfad;
        ordner.push_back(quelle());
        setzeSitzungsSpielordner(std::move(ordner));
        rescanGamePaths();
        ke::spielNeuRealisieren("Edit Project Settings", [] { ke::editor().zusatzPfade[0] = karte::ordnerBereinigt(quelle()); });
    }));
    add(warteBis("NEBEL2 A: Spieldaten mit dem Extra Resource Path", [] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->inventar.shaderFinden(kLeer) != nullptr;
    }, 20000));
    return s;
}

// --- Punkt A: ein Skript ohne Stufe zeichnet nichts, eines nur mit $lightmap die Lightmap ---------------------------------------
std::vector<Schritt> punktA() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    // Farben: 0 Wand ohne Tafel, 1 Wand hinter der Tafel ohne Stufe, 2 Tafel nur $lightmap, 3 Tafel Lightmap mal Weiss,
    // 4 Boden ohne Nebel, 5 Boden unter dem Nebelpinsel, 6 Decke ohne Nebel (Auge auf z 64), 7 Decke durch die Nebelflaeche
    auto f = std::make_shared<std::array<std::array<double, 3>, 8>>();
    auto px = std::make_shared<std::array<std::vector<std::array<int, 3>>, 4>>();   // Bildpunkte zu 0 .. 3
    // (1) Eine Tafel x -300 zwischen Auge (z 200, Blick -x) und Wand; das Licht (0 0 400) geht ueber ihr an die Stelle der Wand
    // im Bild (bei x -300 auf z 283 > 250) - die Wand hat mit und ohne Tafel dasselbe Licht.
    const karte::Vektor3f wandAuge(0, 0, 200);
    const karte::Vektor3f wandWinkel(0, 180, 0);
    const Kasten tafel{karte::Vektor3f(-300, 0, 150), karte::Vektor3f(4, 128, 100), kLeer};
    add2(gebaut("Wand ohne Tafel", {}, wandAuge, wandWinkel));
    add(tu("NEBEL2 A: Wand ohne Tafel", [f, px] {
        (*f)[0] = mitte("nebel2_a_wand");
        (*px)[0] = fenster();
    }));
    add2(gebaut("Tafel mit Skript ohne Stufe vor der Wand", {tafel}, wandAuge, wandWinkel));
    add(tu("NEBEL2 A: Tafel ohne Stufe", [f, px] {
        (*f)[1] = mitte("nebel2_a_leer");
        (*px)[1] = fenster();
    }));
    add(pruefe("NEBEL2 A: Skript ohne Stufe zeichnet im Spielbild nichts (FinishShader: SS_FOG, keine Stufe) - die Wand wie ohne Tafel", [f, px] {
        const double a = abweichung((*f)[0], (*f)[1]);
        const double p = punktAbweichung((*px)[0], (*px)[1]);
        diag::detail("Knopftest: NEBEL2 A ohne Stufe - Wand " + stufe9d::farbText((*f)[0]) + ", mit Tafel " + stufe9d::farbText((*f)[1]) +
                     ", Abweichung " + std::to_string(a) + ", je Bildpunkt " + std::to_string(p));
        return (*f)[0][0] >= 0.0 && a <= 2.0 && p >= 0.0 && p <= 2.0;
    }));
    // (2) Dieselbe Tafel nur mit $lightmap gegen Lightmap mal Weiss: im Spiel dasselbe Bild (die Lightmap)
    add2(gebaut("Tafel nur mit $lightmap", {Kasten{tafel.mitte, tafel.halb, kLicht}}, wandAuge, wandWinkel));
    add(tu("NEBEL2 A: Tafel nur $lightmap", [f, px] {
        (*f)[2] = mitte("nebel2_a_licht");
        (*px)[2] = fenster();
    }));
    add2(gebaut("Tafel Lightmap mal Weiss", {Kasten{tafel.mitte, tafel.halb, kLichtWeiss}}, wandAuge, wandWinkel));
    add(tu("NEBEL2 A: Tafel Lightmap mal Weiss", [f, px] {
        (*f)[3] = mitte("nebel2_a_lichtweiss");
        (*px)[3] = fenster();
    }));
    add(pruefe("NEBEL2 A: Skript nur mit $lightmap zeichnet die Lightmap - wie Lightmap mal weisses Bild (Punkt fuer Punkt)", [f, px] {
        const double a = abweichung((*f)[2], (*f)[3]);
        const double p = punktAbweichung((*px)[2], (*px)[3]);
        diag::detail("Knopftest: NEBEL2 A nur $lightmap - " + stufe9d::farbText((*f)[2]) + ", Lightmap mal Weiss " + stufe9d::farbText((*f)[3]) +
                     ", Abweichung " + std::to_string(a) + ", je Bildpunkt " + std::to_string(p));
        return (*f)[3][0] >= 0.0 && a <= 2.0 && p >= 0.0 && p <= 2.0;
    }));
    // (3) Nebelpinsel textures/fogs/bespin (fogparms ( 0.984314 0.576471 0.4 ) 768, assets1.pk3) ueber dem Boden (z 0 .. 128). Von
    // oben (Auge z 300): die Aussenseite (fogNum -1) zeichnet nichts, der Boden hat RB_FogPass - s = 300 / (768 * 8) + 1/512, t aller
    // Ecken gleich (Tiefe 128, Auge 172 ueber der Flaeche).
    const Kasten nebelKasten{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const karte::Vektor3f obenAuge(0, 0, 300);
    const karte::Vektor3f obenWinkel(-89.9F, 0, 0);
    add2(gebaut("Boden ohne Nebel, von oben", {}, obenAuge, obenWinkel));
    add(tu("NEBEL2 A: Boden ohne Nebel", [f] { (*f)[4] = mitte("nebel2_a_boden"); }));
    add2(gebaut("Boden unter dem Nebelpinsel textures/fogs/bespin, von oben", {nebelKasten}, obenAuge, obenWinkel));
    add(tu("NEBEL2 A: Boden im Nebel", [f] { (*f)[5] = mitte("nebel2_a_boden_nebel"); }));
    add(pruefe("NEBEL2 A: Nebelpinsel im Spielbild - die Aussenseite zeichnet nichts, der Boden hat den Nebel von RB_FogPass", [f, obenAuge, obenWinkel] {
        karte::EchtNebel n;
        n.tcScale = 1.0F / (768.0F * 8.0F);
        n.hatFlaeche = true;
        n.ebene[2] = -1.0F;
        n.ebene[3] = 128.0F;
        const float nr = obenWinkel[0] * 3.14159265F / 180.0F;
        const karte::Vektor3f vorn(std::cos(nr), 0, std::sin(nr));
        const karte::EchtNebelSt st = karte::echtNebelSt(n, karte::Vektor3f(0, 0, 0), obenAuge, vorn);
        const float alpha = karte::echtNebelBild(st.s, st.t);
        const float farbe[3] = {0.984314F, 0.576471F, 0.4F};
        const std::array<double, 3> soll = nebelGemischt((*f)[4], farbe, alpha);
        const double a = abweichung(soll, (*f)[5]);
        diag::detail("Knopftest: NEBEL2 A Nebelpinsel von oben - s " + std::to_string(st.s) + ", t " + std::to_string(st.t) + ", Alpha " +
                     std::to_string(alpha) + ", Boden ohne " + stufe9d::farbText((*f)[4]) + ", mit " + stufe9d::farbText((*f)[5]) + ", erwartet " +
                     stufe9d::farbText(soll) + ", Abweichung " + std::to_string(a));
        return (*f)[4][0] >= 0.0 && alpha > 0.1F && a <= 2.0;
    }));
    // (4) Im Nebel (Auge z 64), Blick nach oben an die Decke (z 512, ausserhalb): die Innenseite der Nebelflaeche (fogNum 0) zeichnet
    // nur den Nebel (FP_LE) - an der Flaeche (Tiefe 0) gilt t = 31/32, s = 64 / (768 * 8) + 1/512.
    const karte::Vektor3f innenAuge(0, 0, 64);
    const karte::Vektor3f innenWinkel(89.9F, 0, 0);
    add2(gebaut("Decke ohne Nebel, von unten", {}, innenAuge, innenWinkel));
    add(tu("NEBEL2 A: Decke ohne Nebel", [f] { (*f)[6] = mitte("nebel2_a_decke"); }));
    add2(gebaut("Decke durch die Nebelflaeche, das Auge im Nebel", {nebelKasten}, innenAuge, innenWinkel));
    add(tu("NEBEL2 A: Decke durch die Nebelflaeche", [f] { (*f)[7] = mitte("nebel2_a_decke_nebel"); }));
    add(pruefe("NEBEL2 A: Innenseite des Nebelpinsels zeichnet nur den Nebel (FP_LE) - die Decke dahinter durch tr.fogImage gemischt", [f, innenAuge, innenWinkel] {
        karte::EchtNebel n;
        n.tcScale = 1.0F / (768.0F * 8.0F);
        n.hatFlaeche = true;
        n.ebene[2] = -1.0F;
        n.ebene[3] = 128.0F;
        const float nr = innenWinkel[0] * 3.14159265F / 180.0F;
        const karte::Vektor3f vorn(std::cos(nr), 0, std::sin(nr));
        const karte::EchtNebelSt st = karte::echtNebelSt(n, karte::Vektor3f(0, 0, 128), innenAuge, vorn);
        const float alpha = karte::echtNebelBild(st.s, st.t);
        const float farbe[3] = {0.984314F, 0.576471F, 0.4F};
        const std::array<double, 3> soll = nebelGemischt((*f)[6], farbe, alpha);
        const double a = abweichung(soll, (*f)[7]);
        diag::detail("Knopftest: NEBEL2 A Innenseite - s " + std::to_string(st.s) + ", t " + std::to_string(st.t) + ", Alpha " + std::to_string(alpha) +
                     ", Decke ohne " + stufe9d::farbText((*f)[6]) + ", durch den Nebel " + stufe9d::farbText((*f)[7]) + ", erwartet " +
                     stufe9d::farbText(soll) + ", Abweichung " + std::to_string(a));
        return (*f)[6][0] >= 0.0 && alpha > 0.1F && a <= 2.0;
    }));
    return s;
}

// Karte schreiben und oeffnen, nur das Echtzeit-Licht des Editors (ohne Backen und Spielbild)
std::vector<Schritt> echt(const std::string& was, std::vector<Kasten> kaesten, const karte::Vektor3f& auge, const karte::Vektor3f& winkel,
                          const std::string& global = std::string()) {
    std::vector<Schritt> s;
    s.push_back(tu("NEBEL2: " + was + " - Karte, Echtzeit-Licht", [kaesten, auge, winkel, global] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.karte.undo.alsGespeichertMarkieren();
        raumSchreiben(kaesten, global);
        (void)ke::karteOeffnen(karte());
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = auge;
        e.kamera.winkel = winkel;
        ke::spielbildZeitFest(testZeit());
        ++e.sichtStand;
    }));
    s.push_back(stufe9c::langeWarten("NEBEL2: Echtzeit-Licht gerechnet (" + was + ")", [] {
        const ke::Editor& e = ke::editor();
        return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    s.push_back(pause(1.0));
    return s;
}

// Das Regelwerk fuer die folgenden Schritte (kRegelwerkOpenJK, kRegelwerkMovieDuels); merkt das alte. Unter OpenJK die Spieldaten von
// Jedi Academy (BHED_JKA_BASIS, wie tools/handbuch/bildlauf.py und testrunde.py es setzen), unter Movie Duels die des Laufs - jeweils
// mit dem Extra Resource Path des Tests; der Editor laedt sein Spiel dazu neu.
std::vector<Schritt> regelwerk(int r, const std::shared_ptr<int>& vorher) {
    std::vector<Schritt> s;
    const std::string rn = r == kRegelwerkOpenJK ? "OpenJK" : "Movie Duels";
    s.push_back(tu("NEBEL2: Regelwerk " + rn + " mit seinen Spieldaten", [r, vorher] {
        if (*vorher < 0) { *vorher = g_app->settings.regelwerk; }
        karteDialogeZu();
        ke::editor().karte.undo.alsGespeichertMarkieren();
        std::vector<std::string> ordner = laufOrdner();
        std::string engine = laufEngine();
        if (r == kRegelwerkOpenJK) {
            const char* ja = std::getenv("BHED_JKA_BASIS");
            if (ja == nullptr || ja[0] == '\0') {
                meldeFehler("NEBEL2: BHED_JKA_BASIS fehlt - ohne Jedi Academy kein OpenJK-Bild");
            } else {
                ordner = {ja};
                // der Editor nimmt unter OpenJK keine Movie-Duels-Ordner (suchpfade) - sein Engine-Pfad: der Ordner ueber base
                const std::u8string u = ::bhed::utf8Pfad(ja).parent_path().u8string();
                engine = karte::ordnerBereinigt(std::string(u.begin(), u.end()));
            }
        }
        ordner.push_back(quelle());
        setzeSitzungsSpielordner(std::move(ordner));
        g_app->settings.regelwerk = r;
        rescanGamePaths();
        (void)regelwerkPruefen();
        ke::spielNeuRealisieren("Edit Project Settings", [engine] {
            ke::editor().zusatzPfade[0] = karte::ordnerBereinigt(quelle());
            ke::editor().enginePfad = engine;
        });
    }));
    s.push_back(warteBis("NEBEL2: Spieldaten unter " + rn, [] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        // (mit der shaderlist.txt von Jedi Academy liest der Editor wie NRC nur die gelisteten Dateien - ohne nebel2.shader)
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->inventar.shaderFinden("textures/fogs/bespin") != nullptr;
    }, 20000));
    return s;
}

// --- Die Sollwerte aus der Quelle ---------------------------------------------------------------------------------------------
// GL_FOG_MODE GL_EXP2 (r_drawfog 2, tr_shade.cpp:1849-1850): Dichte logtestExp2 / depthForOpaque, logtestExp2 = sqrt(-log(1/255))
// (:1798); f = exp(-(Dichte * z)^2) mit z = Abstand in der Augenebene (OpenJK und MD setzen GL_NV_fog_distance nicht: Vorgabe
// GL_EYE_PLANE_ABSOLUTE_NV); C = f C + (1 - f) Nebelfarbe (fog->parms.color, Gleitkomma).
std::array<double, 3> glNebelSoll(const std::array<double, 3>& ohne, const float farbe[3], float tiefe, float z) {
    const float dichte = static_cast<float>(std::sqrt(-std::log(1.0 / 255.0))) / tiefe;
    const double f = std::exp(-static_cast<double>(dichte * z) * static_cast<double>(dichte * z));
    std::array<double, 3> r{};
    for (std::size_t c = 0; c < 3; ++c) { r[c] = f * ohne[c] + (1.0 - f) * 255.0 * static_cast<double>(farbe[c]); }
    return r;
}

// NEBEL3 Punkt 1, Movie Duels (r_drawfog 1): RB_FogPass mischt im Bildpuffer (GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA, Bytes), die Tabelle
// von r_gammaShaders (selbsttest_spielgamma.inc) kommt am Ende des Bilds darueber. Der Sollwert je Bildpunkt aus dem Bild OHNE Nebel
// (das die Tabelle schon hat): zurueck vor die Tabelle, mischen, runden, Tabelle. Mittel ueber das Fenster.
std::array<double, 3> nebelGemischtMd(const std::vector<std::array<int, 3>>& ohne, const float farbe[3], float alpha) {
    std::array<double, 3> r{-1.0, -1.0, -1.0};
    if (ohne.empty()) { return r; }
    double sum[3] = {0.0, 0.0, 0.0};
    for (const std::array<int, 3>& p : ohne) {
        for (std::size_t c = 0; c < 3; ++c) {
            const double roh = static_cast<double>(spielgamma::urbild(p[c]));
            const double f = static_cast<double>(static_cast<unsigned char>(farbe[c] * 255.0F));   // ColorBytes4 (tr_bsp.cpp R_LoadFogs)
            const int gemischt = static_cast<int>(std::floor(roh + (f - roh) * static_cast<double>(alpha) + 0.5));
            sum[c] += static_cast<double>(spielgamma::byte(std::clamp(gemischt, 0, 255)));
        }
    }
    for (std::size_t c = 0; c < 3; ++c) { r[c] = sum[c] / static_cast<double>(ohne.size()); }
    return r;
}

// R_FogFactor (tr_image.cpp:1210-1234) mit tr.fogTable (R_InitFogTable :1187-1199: pow(i / 255, 0.5)) - je Ecke fuer
// RB_CalcModulate*ByFog, ohne tr.fogImage
float rFogFactor(float s, float t) {
    s -= 1.0F / 512.0F;
    if (s < 0.0F || t < 1.0F / 32.0F) { return 0.0F; }
    if (t < 31.0F / 32.0F) { s *= (t - 1.0F / 32.0F) / (30.0F / 32.0F); }
    s *= 8.0F;
    if (s > 1.0F) { s = 1.0F; }
    return static_cast<float>(std::pow(static_cast<double>(static_cast<int>(s * 255.0F)) / 255.0, 0.5));
}

// Die .bsp des letzten Schnell-Backens (fuer die Mission-Vorschau)
std::string schnellBsp() {
    const std::string pfad = ke::schnellBspFuer(ke::geometrieStand());
    std::ifstream f(::bhed::utf8Pfad(pfad), std::ios::binary);
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}

// Eine gebaute Karte in der Mission-Vorschau (derselbe Zeichner und Lader wie das Spielbild, mit den Einstellungen der Vorschau),
// Kamera wie im Editor (Nicken: die Vorschau positiv nach unten); das Bild (RGBA, Zeilen von oben; leer: nicht lesbar) nach `ziel`
// NEBEL3 Punkt 2: `bereit` (wenn gesetzt) wartet nach dem Zeichnen, bis es gilt (eine Figur ist geladen und gezeichnet)
std::vector<Schritt> vorschauBild(const std::string& was, std::shared_ptr<std::string> bsp, const karte::Vektor3f& auge,
                                  const karte::Vektor3f& winkel, std::function<void(const std::vector<std::uint8_t>&, int, int)> ziel,
                                  const std::string& foto, std::function<bool()> bereit = {}) {
    std::vector<Schritt> s;
    s.push_back(tu("NEBEL2: Mission-Vorschau laden (" + was + ")", [bsp] {
        if (bsp->empty()) {
            meldeFehler("NEBEL2: keine gebaute Karte fuer die Mission-Vorschau");
            return;
        }
        g_app->leftMode = 1;   // Kartenansicht
        loadMapFromBytes(*bsp, "maps/nebel2_vorschau.bsp");
        g_app->mapDirty = true;
    }));
    s.push_back(stufe9c::langeWarten("NEBEL2: Mission-Vorschau geladen (" + was + ")", [] { return g_app->mapBereit && g_app->camTrackValid; }, 20000));
    s.push_back(tu("NEBEL2: Mission-Vorschau Kamera (" + was + ")", [auge, winkel] {
        g_app->throughCamera = false;
        g_app->cameraSelected = false;
        g_app->draufsicht = false;
        for (int k = 0; k < 3; ++k) { g_app->cam.pos[k] = auge[k]; }
        g_app->cam.angles[0] = -winkel[0];
        g_app->cam.angles[1] = winkel[1];
        g_app->cam.angles[2] = 0.0F;
        g_app->playing = false;
        g_app->camViewActive = false;
        g_app->followCam = false;
        g_app->playMs = 0.0;
        g_app->mapDirty = true;
    }));
    s.push_back(stufe9c::langeWarten("NEBEL2: Mission-Vorschau gezeichnet (" + was + ")", [] { return g_app->mapBereit && !g_app->mapDirty; }, 20000));
    s.push_back(pause(1.0));
    if (bereit) {
        s.push_back(stufe9c::langeWarten("NEBEL2: Mission-Vorschau bereit (" + was + ")", bereit, 30000));
        s.push_back(pause(0.5));
    }
    s.push_back(tu("NEBEL2: Mission-Vorschau messen (" + was + ")", [ziel, foto] {
        std::vector<std::uint8_t> px;
        int w = 0;
        int h = 0;
        if (!gpu::leseFarbe(px, w, h) || w < 64 || h < 64) {
            meldeFehler("NEBEL2: Bild der Mission-Vorschau nicht lesbar");
            px.clear();
        } else {
            editorportal::bmp(foto, px, w, h);
        }
        ziel(px, w, h);
    }));
    return s;
}

// Mittel eines Fensters (-1: leer)
std::array<double, 3> fensterMittel(const std::vector<std::array<int, 3>>& p) {
    std::array<double, 3> r{-1.0, -1.0, -1.0};
    if (p.empty()) { return r; }
    double sum[3] = {0.0, 0.0, 0.0};
    for (const std::array<int, 3>& x : p) {
        for (std::size_t c = 0; c < 3; ++c) { sum[c] += x[c]; }
    }
    for (std::size_t c = 0; c < 3; ++c) { r[c] = sum[c] / static_cast<double>(p.size()); }
    return r;
}

// Regelwerk, Spielordner und Engine-Pfad wie vor regelwerk() (vorher < 0: nichts gemerkt)
std::vector<Schritt> regelwerkZurueck(const std::shared_ptr<int>& vorher, const std::string& punkt) {
    std::vector<Schritt> s;
    s.push_back(tu(punkt + ": Regelwerk und Spielordner zurueck", [vorher] {
        if (*vorher >= 0) { g_app->settings.regelwerk = *vorher; }
        std::vector<std::string> ordner = laufOrdner();
        ordner.push_back(quelle());
        setzeSitzungsSpielordner(std::move(ordner));
        rescanGamePaths();
        (void)regelwerkPruefen();
        ke::spielNeuRealisieren("Edit Project Settings", [] {
            ke::editor().zusatzPfade[0] = karte::ordnerBereinigt(quelle());
            ke::editor().enginePfad = laufEngine();
        });
    }));
    s.push_back(warteBis(punkt + ": Spieldaten wie vorher", [] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->inventar.shaderFinden(kLeer) != nullptr;
    }, 20000));
    return s;
}

// --- Punkt B: der globale Nebel mit r_drawfog 2 (OpenJK) bzw. 1 (Movie Duels) ----------------------------------------------------
// worldspawn "_fog" textures/fogs/bespin (fogparms ( 0.984314 0.576471 0.4 ) 768): q3map2 gibt jeder Flaeche ausserhalb anderer Nebel
// den globalen Nebel. Die Wand x -512 frontal aus 512 Einheiten: OpenJK zeichnet sie mit GL-Nebel GL_EXP2 (kein RB_FogPass), Movie
// Duels (r_drawfog 1, md9 tr_init.cpp:1796) mit RB_FogPass - globaler Nebel ohne Flaeche: t = 31/32, s = 512 / (768 * 8) + 1/512.
std::vector<Schritt> punktB() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    auto vorher = std::make_shared<int>(-1);
    const karte::Vektor3f auge(0, 0, 200);
    const karte::Vektor3f winkel(0, 180, 0);
    const float farbe[3] = {0.984314F, 0.576471F, 0.4F};
    for (const int r : {kRegelwerkOpenJK, kRegelwerkMovieDuels}) {
        const std::string rn = r == kRegelwerkOpenJK ? "OpenJK" : "Movie Duels";
        auto f = std::make_shared<std::array<std::array<double, 3>, 6>>();   // Spielbild, Echtzeit-Licht, Mission-Vorschau: je ohne/mit
        // NEBEL3 Punkt 1: die Bildpunkte der drei Bilder ohne Nebel (unter Movie Duels rechnet der Sollwert je Bildpunkt, nebelGemischtMd)
        auto pxOhne = std::make_shared<std::array<std::vector<std::array<int, 3>>, 3>>();
        auto bspOhne = std::make_shared<std::string>();
        auto bspMit = std::make_shared<std::string>();
        add2(regelwerk(r, vorher));
        add2(gebaut("Wand ohne Nebel (" + rn + ")", {}, auge, winkel));
        add(tu("NEBEL2 B: Wand ohne Nebel (Spielbild, " + rn + ")", [f, r, bspOhne, pxOhne] {
            (*f)[0] = mitte(r == kRegelwerkOpenJK ? "nebel2_b_ohne_oj" : "nebel2_b_ohne_md");
            (*pxOhne)[0] = fenster();
            *bspOhne = schnellBsp();
        }));
        add2(gebaut("Wand im globalen Nebel (" + rn + ")", {}, auge, winkel, "textures/fogs/bespin"));
        add(tu("NEBEL2 B: Wand im globalen Nebel (Spielbild, " + rn + ")", [f, r, bspMit] {
            (*f)[1] = mitte(r == kRegelwerkOpenJK ? "nebel2_b_global_oj" : "nebel2_b_global_md");
            *bspMit = schnellBsp();
        }));
        add2(echt("Wand ohne Nebel, Echtzeit-Licht (" + rn + ")", {}, auge, winkel));
        add(tu("NEBEL2 B: Wand ohne Nebel (Echtzeit-Licht, " + rn + ")", [f, r, pxOhne] {
            (*f)[2] = mitte(r == kRegelwerkOpenJK ? "nebel2_b_echt_ohne_oj" : "nebel2_b_echt_ohne_md");
            (*pxOhne)[1] = fenster();
        }));
        add2(echt("Wand im globalen Nebel, Echtzeit-Licht (" + rn + ")", {}, auge, winkel, "textures/fogs/bespin"));
        add(tu("NEBEL2 B: Wand im globalen Nebel (Echtzeit-Licht, " + rn + ")", [f, r] { (*f)[3] = mitte(r == kRegelwerkOpenJK ? "nebel2_b_echt_global_oj" : "nebel2_b_echt_global_md"); }));
        add2(vorschauBild("Wand ohne Nebel, " + rn, bspOhne, auge, winkel, [f, pxOhne](const std::vector<std::uint8_t>& bild, int w, int h) {
            (*pxOhne)[2] = fensterAus(bild, w, h, 16);
            (*f)[4] = fensterMittel((*pxOhne)[2]);
        }, r == kRegelwerkOpenJK ? "nebel2_b_vorschau_ohne_oj" : "nebel2_b_vorschau_ohne_md"));
        add2(vorschauBild("Wand im globalen Nebel, " + rn, bspMit, auge, winkel, [f](const std::vector<std::uint8_t>& bild, int w, int h) {
            (*f)[5] = fensterMittel(fensterAus(bild, w, h, 16));
        }, r == kRegelwerkOpenJK ? "nebel2_b_vorschau_global_oj" : "nebel2_b_vorschau_global_md"));
        add(tu("NEBEL2 B: zurueck in den Karten-Editor", [] { g_app->leftMode = 3; }));
        for (int ansicht = 0; ansicht < 3; ++ansicht) {
            const std::string an = ansicht == 0 ? "Spielbild" : ansicht == 1 ? "Echtzeit-Licht" : "Mission-Vorschau";
            add(pruefe("NEBEL2 B: globaler Nebel im " + an + " unter " + rn +
                           (r == kRegelwerkOpenJK ? " - r_drawfog 2, GL_EXP2 (Augenebene)" : " - r_drawfog 1, RB_FogPass, danach die Tabelle von r_gammaShaders"),
                       [f, pxOhne, r, ansicht, farbe, rn, an] {
                const std::array<double, 3>& ohne = (*f)[static_cast<std::size_t>(ansicht * 2)];
                const std::array<double, 3>& mit = (*f)[static_cast<std::size_t>(ansicht * 2 + 1)];
                std::array<double, 3> soll{};
                // NEBEL3 Punkt 1: unter Movie Duels liegt die Tabelle von r_gammaShaders ueber dem gemischten Bild (RB_GammaCorrectRender am
                // Ende des Bilds) - bis NEBEL2 mischte der Sollwert den Nebel ueber den Wert NACH der Tabelle (1,70 Stufen daneben). Die
                // Reihenfolge macht 1,7 Stufen aus, eine fehlende Tabelle 1,2: die Grenze liegt dort darum bei 1 statt 2.
                double grenze = 2.0;
                if (r == kRegelwerkOpenJK) {
                    soll = glNebelSoll(ohne, farbe, 768.0F, 512.0F);
                } else {
                    soll = nebelGemischtMd((*pxOhne)[static_cast<std::size_t>(ansicht)], farbe,
                                           karte::echtNebelBild(512.0F / (768.0F * 8.0F) + 1.0F / 512.0F, 31.0F / 32.0F));
                    grenze = 1.0;
                }
                const double a = abweichung(soll, mit);
                diag::detail("Knopftest: NEBEL2 B " + an + " " + rn + " - ohne " + stufe9d::farbText(ohne) + ", mit " + stufe9d::farbText(mit) + ", erwartet " +
                             stufe9d::farbText(soll) + ", Abweichung " + std::to_string(a));
                return ohne[0] >= 0.0 && soll[0] >= 0.0 && a <= grenze;
            }));
        }
    }
    add2(regelwerkZurueck(vorher, "NEBEL2 B"));
    return s;
}

// --- Punkt C: durchscheinend im Nebel (adjustColorsForFog) ------------------------------------------------------------------------
// Eine Glastafel (GL_ONE GL_ONE, Grau 64) x -200 im Nebelpinsel bespin (z 0 .. 128), das Auge im Nebel (0 0 64), Blick -x: kein
// RB_FogPass, die Farbe der Stufe mal 1 - R_FogFactor je Ecke (ACFF_MODULATE_RGB) - s = 200 / (768 * 8) + 1/512, t = 31/32 an allen
// Ecken. Dahinter die Wand im Nebel; die Tafel addiert Grau * (1 - f).
std::vector<Schritt> punktC() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const Kasten nebelKasten{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const Kasten glas{karte::Vektor3f(-202, 0, 64), karte::Vektor3f(2, 128, 50), kGlas};
    const karte::Vektor3f auge(0, 0, 64);
    const karte::Vektor3f winkel(0, 180, 0);
    auto f = std::make_shared<std::array<std::array<double, 3>, 4>>();   // Spielbild ohne/mit Glas, Echtzeit-Licht ohne/mit
    add2(gebaut("Nebel ohne Glas", {nebelKasten}, auge, winkel));
    add(tu("NEBEL2 C: Nebel ohne Glas (Spielbild)", [f] { (*f)[0] = mitte("nebel2_c_ohne"); }));
    add2(gebaut("Glastafel im Nebel", {nebelKasten, glas}, auge, winkel));
    add(tu("NEBEL2 C: Glastafel im Nebel (Spielbild)", [f] { (*f)[1] = mitte("nebel2_c_glas"); }));
    add2(echt("Nebel ohne Glas, Echtzeit-Licht", {nebelKasten}, auge, winkel));
    add(tu("NEBEL2 C: Nebel ohne Glas (Echtzeit-Licht)", [f] { (*f)[2] = mitte("nebel2_c_echt_ohne"); }));
    add2(echt("Glastafel im Nebel, Echtzeit-Licht", {nebelKasten, glas}, auge, winkel));
    add(tu("NEBEL2 C: Glastafel im Nebel (Echtzeit-Licht)", [f] { (*f)[3] = mitte("nebel2_c_echt_glas"); }));
    for (int ansicht = 0; ansicht < 2; ++ansicht) {
        const std::string an = ansicht == 0 ? "Spielbild" : "Echtzeit-Licht";
        add(pruefe("NEBEL2 C: durchscheinende Flaeche im Nebel im " + an + " - kein RB_FogPass, die Farbe mal 1 - R_FogFactor je Ecke (adjustColorsForFog)",
                   [f, ansicht, an] {
            const std::array<double, 3>& ohne = (*f)[static_cast<std::size_t>(ansicht * 2)];
            const std::array<double, 3>& mit = (*f)[static_cast<std::size_t>(ansicht * 2 + 1)];
            const float nf = rFogFactor(200.0F / (768.0F * 8.0F) + 1.0F / 512.0F, 31.0F / 32.0F);
            // ComputeColors: rgbGen identity 255, RB_CalcModulateColorsByFog: colors[i] *= 1 - f (Byte); dann Bild mal Farbe, GL_ONE GL_ONE
            const double byte = std::floor(255.0 * static_cast<double>(1.0F - nf));
            std::array<double, 3> soll{};
            // NEBEL3 Punkt 1: beide Bilder haben unter Movie Duels die Tabelle von r_gammaShaders - addiert wird davor
            for (std::size_t c = 0; c < 3; ++c) {
                soll[c] = spielgamma::bild(std::min(255.0, spielgamma::roh(ohne[c]) + static_cast<double>(kGrau) * byte / 255.0));
            }
            const double a = abweichung(soll, mit);
            diag::detail("Knopftest: NEBEL2 C " + an + " - R_FogFactor " + std::to_string(nf) + ", ohne Glas " + stufe9d::farbText(ohne) + ", mit " +
                         stufe9d::farbText(mit) + ", erwartet " + stufe9d::farbText(soll) + ", Abweichung " + std::to_string(a));
            return ohne[0] >= 0.0 && nf > 0.2F && a <= 2.0;
        }));
    }
    return s;
}

// --- Punkt D: q3map_noFog - die Flaeche hat im Spiel keinen Nebel (q3map2 FogDrawSurfaces: fogNum -1) --------------------------------
std::vector<Schritt> punktD() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const Kasten nebelKasten{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const Kasten tafel{karte::Vektor3f(-208, 0, 64), karte::Vektor3f(8, 128, 50), kOhneNebel};
    const karte::Vektor3f auge(0, 0, 64);
    const karte::Vektor3f winkel(0, 180, 0);
    auto px = std::make_shared<std::array<std::vector<std::array<int, 3>>, 4>>();   // Echtzeit-Licht ohne/mit Nebel, Spielbild ohne/mit
    add2(echt("Tafel q3map_noFog ohne Nebelpinsel, Echtzeit-Licht", {tafel}, auge, winkel));
    add(tu("NEBEL2 D: Tafel ohne Nebelpinsel (Echtzeit-Licht)", [px] {
        (void)mitte("nebel2_d_echt_ohne");
        (*px)[0] = fenster();
    }));
    add2(echt("Tafel q3map_noFog im Nebelpinsel, Echtzeit-Licht", {nebelKasten, tafel}, auge, winkel));
    add(tu("NEBEL2 D: Tafel im Nebelpinsel (Echtzeit-Licht)", [px] {
        (void)mitte("nebel2_d_echt_nebel");
        (*px)[1] = fenster();
    }));
    add2(gebaut("Tafel q3map_noFog ohne Nebelpinsel", {tafel}, auge, winkel));
    add(tu("NEBEL2 D: Tafel ohne Nebelpinsel (Spielbild)", [px] {
        (void)mitte("nebel2_d_ohne");
        (*px)[2] = fenster();
    }));
    add2(gebaut("Tafel q3map_noFog im Nebelpinsel", {nebelKasten, tafel}, auge, winkel));
    add(tu("NEBEL2 D: Tafel im Nebelpinsel (Spielbild)", [px] {
        (void)mitte("nebel2_d_nebel");
        (*px)[3] = fenster();
    }));
    for (int ansicht = 0; ansicht < 2; ++ansicht) {
        const std::string an = ansicht == 0 ? "Echtzeit-Licht" : "Spielbild";
        add(pruefe("NEBEL2 D: q3map_noFog im " + an + " - die Flaeche im Nebelpinsel ohne Nebel (Punkt fuer Punkt wie ohne Nebelpinsel)", [px, ansicht, an] {
            const double p = punktAbweichung((*px)[static_cast<std::size_t>(ansicht * 2)], (*px)[static_cast<std::size_t>(ansicht * 2 + 1)]);
            diag::detail("Knopftest: NEBEL2 D " + an + " - Abweichung je Bildpunkt " + std::to_string(p));
            return p >= 0.0 && p <= 2.0;
        }));
    }
    return s;
}

// Abstand eines Punkts zu einem Dreieck (naechster Punkt, Ericson "Real-Time Collision Detection" 5.1.5)
double abstandDreieck(const std::array<double, 3>& p, const std::array<double, 3>& a, const std::array<double, 3>& b, const std::array<double, 3>& c) {
    const auto sub = [](const std::array<double, 3>& x, const std::array<double, 3>& y) { return std::array<double, 3>{x[0] - y[0], x[1] - y[1], x[2] - y[2]}; };
    const auto dot = [](const std::array<double, 3>& x, const std::array<double, 3>& y) { return x[0] * y[0] + x[1] * y[1] + x[2] * y[2]; };
    const auto len = [&](const std::array<double, 3>& x) { return std::sqrt(dot(x, x)); };
    const auto lin = [](const std::array<double, 3>& x, const std::array<double, 3>& d, double s) {
        return std::array<double, 3>{x[0] + d[0] * s, x[1] + d[1] * s, x[2] + d[2] * s};
    };
    const std::array<double, 3> ab = sub(b, a);
    const std::array<double, 3> ac = sub(c, a);
    const std::array<double, 3> ap = sub(p, a);
    const double d1 = dot(ab, ap);
    const double d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) { return len(ap); }
    const std::array<double, 3> bp = sub(p, b);
    const double d3 = dot(ab, bp);
    const double d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) { return len(bp); }
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) { return len(sub(p, lin(a, ab, d1 / (d1 - d3)))); }
    const std::array<double, 3> cp = sub(p, c);
    const double d5 = dot(ab, cp);
    const double d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) { return len(cp); }
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) { return len(sub(p, lin(a, ac, d2 / (d2 - d6)))); }
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) { return len(sub(p, lin(b, sub(c, b), (d4 - d3) / ((d4 - d3) + (d5 - d6))))); }
    const double den = 1.0 / (va + vb + vc);
    const std::array<double, 3> q = lin(lin(a, ab, vb * den), ac, vc * den);
    return len(sub(p, q));
}

// NEBEL2 Punkt E, Nebenmessung (nur Protokoll): was das Spiel-Gitter ohne Nebel aendern wuerde - ein gebogener Patch (Viertelzylinder,
// Radius R, R hoch; R 64, 128, 512, 2048) mit der Tessellierung des Editors gegen R_SubdividePatchToGrid (r_subdivisions 4) und das LOD
// von RB_SurfaceGrid aus 300 und 1500 Einheiten: Zahl der Dreiecke und der groesste Abstand der Ecken des einen von der Flaeche des anderen
Schritt patchOhneNebelMessen() {
    return tu("NEBEL2 E: ohne Nebel - Tessellierung des Editors gegen das Spiel-Gitter (Viertelzylinder)", [] {
        for (const float rad : {64.0F, 128.0F, 512.0F, 2048.0F}) {
            karte::Patch p;
            p.setzeGroesse(3, 3);
            std::vector<karte::PatchPunkt> pk(9);
            const float xy[3][2] = {{rad, 0}, {rad, rad}, {0, rad}};
            for (std::size_t r = 0; r < 3; ++r) {
                for (std::size_t c = 0; c < 3; ++c) {
                    pk[r * 3 + c].vertex = karte::Vektor3f(xy[c][0], xy[c][1], static_cast<float>(r) * rad * 0.5F);
                    pk[r * 3 + c].texcoord = karte::Vektor2f(static_cast<float>(c) * 0.5F, static_cast<float>(r) * 0.5F);
                }
            }
            p.punkteSetzen(pk);
            const karte::PatchTesselierung& nrc = p.tesselierung();
            std::vector<BspVertex> kontrolle(9);
            float lod[2][3] = {{0, 0, 0}, {rad, rad, rad}};
            for (std::size_t i = 0; i < 9; ++i) {
                for (int k = 0; k < 3; ++k) { kontrolle[i].xyz[k] = pk[i].vertex[static_cast<std::size_t>(k)]; }
            }
            std::vector<BspVertex> ecken;
            const BspMesh::PatchGitter g = spielPatchGitter(3, 3, kontrolle.data(), lod, ecken);
            std::vector<int> sp(static_cast<std::size_t>(g.breite));
            std::vector<int> ze(static_cast<std::size_t>(g.hoehe));
            for (int i = 0; i < g.breite; ++i) { sp[static_cast<std::size_t>(i)] = i; }
            for (int i = 0; i < g.hoehe; ++i) { ze[static_cast<std::size_t>(i)] = i; }
            std::vector<std::uint32_t> voll;
            patchLodIndizes(g, sp, ze, voll);
            std::string lodText;
            for (const float abstand : {300.0F, 1500.0F}) {
                const float auge[3] = {rad * 0.5F + abstand * 0.7071F, rad * 0.5F + abstand * 0.7071F, rad * 0.5F};
                const float vorn[3] = {-0.7071F, -0.7071F, 0.0F};
                std::vector<int> s2;
                std::vector<int> z2;
                patchLodTabellen(g, g.lodOrt, auge, vorn, kRLodCurveError, s2, z2);
                std::vector<std::uint32_t> idx;
                patchLodIndizes(g, s2, z2, idx);
                lodText += ", aus " + std::to_string(static_cast<int>(abstand)) + ": " + std::to_string(idx.size() / 3) + " Dreiecke";
            }
            double groesste = 0.0;
            for (const karte::NetzPunkt& v : nrc.vertices) {
                const std::array<double, 3> q{v.vertex[0], v.vertex[1], v.vertex[2]};
                double best = 1e30;
                for (std::size_t i = 0; i + 2 < voll.size(); i += 3) {
                    const auto e = [&](std::uint32_t j) {
                        return std::array<double, 3>{ecken[j].xyz[0], ecken[j].xyz[1], ecken[j].xyz[2]};
                    };
                    best = std::min(best, abstandDreieck(q, e(voll[i]), e(voll[i + 1]), e(voll[i + 2])));
                }
                groesste = std::max(groesste, best);
            }
            // umgekehrt: die Ecken des Spiel-Gitters gegen die Dreiecksstreifen des Editors
            double umgekehrt = 0.0;
            const auto nrcPunkt = [&](std::size_t j) {
                const karte::NetzPunkt& v = nrc.vertices[nrc.indices[j]];
                return std::array<double, 3>{v.vertex[0], v.vertex[1], v.vertex[2]};
            };
            for (const BspVertex& v : ecken) {
                const std::array<double, 3> q{v.xyz[0], v.xyz[1], v.xyz[2]};
                double best = 1e30;
                for (std::size_t s = 0; s < nrc.numStrips; ++s) {
                    for (std::size_t i = 0; i + 2 < nrc.lenStrips; ++i) {
                        const std::size_t j = s * nrc.lenStrips + i;
                        best = std::min(best, abstandDreieck(q, nrcPunkt(j), nrcPunkt(j + 1), nrcPunkt(j + 2)));
                    }
                }
                umgekehrt = std::max(umgekehrt, best);
            }
            const std::size_t nrcDreiecke = nrc.numStrips * (nrc.lenStrips >= 2 ? (nrc.lenStrips - 2) : 0);
            diag::detail("Knopftest: NEBEL2 E ohne Nebel - Viertelzylinder R " + std::to_string(static_cast<int>(rad)) + ": Editor " +
                         std::to_string(nrcDreiecke) + " Dreiecke (" +
                         std::to_string(nrc.vertices.size()) + " Ecken), Spiel-Gitter " + std::to_string(g.breite) + " x " + std::to_string(g.hoehe) + " = " +
                         std::to_string(voll.size() / 3) + " Dreiecke" + lodText + "; groesster Abstand einer Ecke des Editors von der Flaeche des Spiels " +
                         std::to_string(groesste) + ", einer Ecke des Spiels von der Flaeche des Editors " + std::to_string(umgekehrt));
        }
    });
}

// --- Punkt E: ein Patch und ein Modell, die aus dem Nebel ragen ----------------------------------------------------------------------
// Im Spiel gilt st je Ecke (RB_CalcFogTexCoords). q3map2 teilt einen Patch nur an der oberen und unteren Ebene des Nebels
// (ChopPatchSurfaceByBrush, fog.c, port metaflaechen.inc patchImNebel), eine Dreiecksflaeche (misc_model) gar nicht ("fixme: split
// triangle surfaces") - sie liegt ganz im Nebel. Gemessen wird das Alpha des Nebels a = (mit - ohne) / (Nebelfarbe - ohne) (Gruen)
// an Punkten des Patches (y -150) und des Modells (y 150), beide x -300, z 0 .. 200 (Nebel z 0 .. 128); Auge draussen (0 0 220).
// Der Massstab ist die gebaute Karte (Spielbild): ihr Alpha je Punkt mal (Nebelfarbe - ohne) gegen das des Echtzeit-Lichts.
std::vector<Schritt> punktE() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const Kasten nebelKasten{karte::Vektor3f(0, 0, 64), karte::Vektor3f(512, 512, 64), "textures/fogs/bespin"};
    const karte::Vektor3f auge(0, 0, 220);
    const karte::Vektor3f winkel(-std::atan2(120.0F, 300.0F) * 180.0F / 3.14159265F, 180, 0);
    static const float kHoehe[6] = {15, 35, 55, 75, 95, 115};
    using Messung = std::array<std::array<double, 3>, 12>;   // 0..5 Patch, 6..11 Modell
    auto m = std::make_shared<std::array<Messung, 4>>();   // Echtzeit ohne/mit, Spielbild ohne/mit
    add(tu("NEBEL2 E: Patch (x -300, y -250 .. -50, z 0 .. 200) und misc_model (Viereck, y 50 .. 250) in der Karte", [] {
        raumZusatz() = [](karte::Karte& k, const std::shared_ptr<karte::Entitaet>& welt) {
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
            p->setzeShader(kPatch);
            welt->kindEinfuegen(p);
            auto e = k.neueEntitaet("misc_model", false);
            e->setzen("origin", "-300 150 0");
            e->setzen("model", modellPfad());
            k.entitaetEinfuegen(e);
        };
    }));
    const auto messen = [m](int nr, const std::string& foto) {
        return tu("NEBEL2 E: messen (" + foto + ")", [m, nr, foto] {
            (void)mitte(foto);
            std::vector<unsigned char> b;
            int w = 0;
            int h = 0;
            const karte::Matrix4 vp = ke::editor().kamera.sicht();
            if (!ke::kameraBild(b, w, h)) { return; }
            for (std::size_t k = 0; k < 12; ++k) {
                const float y = k < 6 ? -150.0F : 150.0F;
                const karte::Vektor3f q = karte::projiziert(karte::transformierterVektor4(vp, karte::Vektor4f(-299.0F, y, kHoehe[k % 6], 1)));
                const int dx = static_cast<int>(std::lround((q[0] * 0.5F + 0.5F) * static_cast<float>(w))) - w / 2;
                const int dy = static_cast<int>(std::lround((0.5F - q[1] * 0.5F) * static_cast<float>(h))) - h / 2;
                (*m)[static_cast<std::size_t>(nr)][k] = stufe9d::mittelFarbe(1, dx, dy);
            }
        });
    };
    add2(echt("Patch und Modell ohne Nebel, Echtzeit-Licht", {}, auge, winkel));
    add(messen(0, "nebel2_e_echt_ohne"));
    add2(echt("Patch und Modell im Nebelpinsel, Echtzeit-Licht", {nebelKasten}, auge, winkel));
    add(messen(1, "nebel2_e_echt_nebel"));
    add2(gebaut("Patch und Modell ohne Nebel", {}, auge, winkel));
    add(messen(2, "nebel2_e_ohne"));
    add2(gebaut("Patch und Modell im Nebelpinsel", {nebelKasten}, auge, winkel));
    add(messen(3, "nebel2_e_nebel"));
    add(tu("NEBEL2 E: Zusatz weg", [] { raumZusatz() = nullptr; }));
    add(patchOhneNebelMessen());
    for (int teil = 0; teil < 2; ++teil) {
        const std::string tn = teil == 0 ? "Patch (q3map2 teilt an Ober- und Unterseite des Nebels)" : "Modell (q3map2 teilt nicht, ganz im Nebel)";
        add(pruefe("NEBEL2 E: " + tn + " aus dem Nebel ragend - Echtzeit-Licht wie die gebaute Karte (st je Ecke)", [m, teil] {
            double groesste = 0.0;
            constexpr double kNebelG = 147.0;   // 0.576471 * 255
            for (std::size_t j = 0; j < 6; ++j) {
                const std::size_t k = static_cast<std::size_t>(teil) * 6U + j;
                const double e0 = (*m)[0][k][1];
                const double e1 = (*m)[1][k][1];
                const double s0 = (*m)[2][k][1];
                const double s1 = (*m)[3][k][1];
                const double ae = (e1 - e0) / std::max(1.0, kNebelG - e0);
                const double as = (s1 - s0) / std::max(1.0, kNebelG - s0);
                const double stufen = std::fabs(ae - as) * (kNebelG - s0);
                groesste = std::max(groesste, stufen);
                diag::detail("Knopftest: NEBEL2 E " + std::string(teil == 0 ? "Patch" : "Modell") + " z " + std::to_string(kHoehe[j]) + " - Echtzeit " +
                             std::to_string(e0) + " -> " + std::to_string(e1) + " (Alpha " + std::to_string(ae) + "), gebaut " + std::to_string(s0) + " -> " +
                             std::to_string(s1) + " (Alpha " + std::to_string(as) + "), Unterschied " + std::to_string(stufen) + " Stufen");
            }
            return groesste <= 2.0;
        }));
    }
    return s;
}

// Aufraeumen: Schalter zurueck, Spielordner und Extra Resource Path wie vorher
std::vector<Schritt> aufraeumen() {
    std::vector<Schritt> s;
    s.push_back(tu("NEBEL2: aufraeumen", [] {
        ke::spielbildZeitFest(-1.0);
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.an = false;
        e.kamFenster.messBreite = 0;
        e.kamFenster.messHoehe = 0;
        e.filterMaske = 0;
        e.karte.undo.alsGespeichertMarkieren();
        setzeSitzungsSpielordner(laufOrdner());
        rescanGamePaths();
        ke::spielNeuRealisieren("Edit Project Settings", [] { ke::editor().zusatzPfade[0].clear(); });
    }));
    s.push_back(warteBis("NEBEL2: Spieldaten ohne den Extra Resource Path", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s = stufe9c::einrichten();
    // BHED_NEBEL_NUR=<Liste mit Kommas>: nur diese Punkte (a .. e NEBEL2, 1 ... NEBEL3); ohne: alle
    const std::function<bool(const char*)> will = [](const char* punkt) {
        const char* nur = std::getenv("BHED_NEBEL_NUR");
        if (nur == nullptr || nur[0] == '\0') { return true; }
        return ("," + std::string(nur) + ",").find("," + std::string(punkt) + ",") != std::string::npos;
    };
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    dazu(quelleEinrichten());
    if (will("a")) { dazu(punktA()); }
    if (will("b")) { dazu(punktB()); }
    if (will("c")) { dazu(punktC()); }
    if (will("d")) { dazu(punktD()); }
    if (will("e")) { dazu(punktE()); }
    dazu(nebel3::punkte(will));
    dazu(aufraeumen());
    return s;
}

}  // namespace nebel2
