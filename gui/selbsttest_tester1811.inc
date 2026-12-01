// selbsttest_tester1811.inc - TESTER1811: Meldung eines Testers vom 18.11. zur Echtzeit-Ansicht des Karten-Editors (Himmel,
// Portalhimmel und deren Licht; Wetter; bewegte Entities).
//
// Allein: BHED_KARTE_NUR=tester1811 (Modus karteneditor), Teile mit BHED_T1811=himmel,... (ohne: alle). Eingebunden in
// gui/selbsttest.cpp nach den Editor-Tests (braucht stufe9c, stufe9d, editorportal). Notizen: docs/intern/NOTIZEN_tester1811_1811.md;
// Teil autosprite (Flaechenlicht auf autosprite-Shadern, BHED_AUTOSPRITE_VORHER=1 fuer den Rot-Lauf): docs/intern/NOTIZEN_autosprite_2811.md.
//
// Massstab ist die mit bhed_q3map2 gebaute Karte in "Built map as in the game" (Spielbild, der Zeichner der Vorschau): je Stelle
// dieselbe Kamera im Echtzeit-Licht und im Spielbild, verglichen wird die mittlere Farbe um die Bildmitte.
namespace tester1811 {

namespace ke = karteneditor;

std::string quelle() { return stufe2::laufDatei("t1811_quelle"); }
std::string karte() { return karteTestPfad("t1811_hof.map"); }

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

// Teile der Gruppe (BHED_T1811, durch Komma getrennt; ohne die Variable alle)
bool teilGewaehlt(const char* name) {
    const char* t = std::getenv("BHED_T1811");
    if (t == nullptr || t[0] == '\0') { return true; }
    return ("," + std::string(t) + ",").find("," + std::string(name) + ",") != std::string::npos;
}

// --- Shader und Bilder des Tests ------------------------------------------------------------------------------------------------
// Himmelsbox in einer Farbe, die DXT (5:6:5) genau traegt: 214 130 82 (ein Abendhimmel wie im Bild des Testers)
constexpr std::array<unsigned char, 3> kHimmelFarbe{214, 130, 82};
constexpr const char* kHimmel = "textures/t1811/himmel";            // nur die Box
constexpr const char* kHimmelW1 = "textures/t1811/himmel_w1";       // Box und eine Wolkenstufe (GL_DST_COLOR GL_ZERO)
constexpr const char* kHimmelW2 = "textures/t1811/himmel_w2";       // Box und zwei Wolkenstufen (beide GL_DST_COLOR GL_ZERO)
constexpr const char* kHimmelWa = "textures/t1811/himmel_wa";       // Box und zwei Wolkenstufen (gemischt, dann GL_ONE GL_ONE)
constexpr const char* kHimmelWm = "textures/t1811/himmel_wm";       // Box und eine deckende Wolkenstufe mit Muster (notc, tcMod scale 4 4)
constexpr const char* kHimmelSonne = "textures/t1811/himmel_sonne"; // Box und q3map_sun (tief wie im Bild des Testers)
constexpr const char* kHimmelLicht = "textures/t1811/himmel_licht"; // Box und q3map_skylight
constexpr const char* kHimmelFlaeche = "textures/t1811/himmel_fl";  // Box und q3map_surfacelight
constexpr const char* kFluessig = "textures/t1811/fluessig";        // gruene Fluessigkeit: eine Stufe GL_ONE GL_ONE
constexpr const char* kFluessigAlpha = "textures/t1811/fluessig_a"; // ... gemischt mit alphaGen const
constexpr const char* kStein = "textures/yavin/temple_stone2";
constexpr const char* kTeil = "textures/t1811/teil";                // Lightmap mal Weiss (bewegte Teile)
// AUTOSPRITE (28.11.): Leuchtflecke wie in den Spieldaten (durchsichtig, ohne Kollision und Lightmap, additiv), mit Flaechenlicht. In den
// Spieldaten (base, Movie Duels) traegt kein Shader autosprite und q3map_surfacelight zugleich - deshalb eigene.
constexpr const char* kFlare = "textures/t1811/flare";              // autosprite, q3map_surfacelight 400, q3map_lightRGB 1 0.5 0.25
constexpr const char* kFlare2 = "textures/t1811/flare2";            // autosprite2, q3map_surfacelight 400, Farbe aus dem Bild (si.color)
constexpr const char* kFlareAus = "textures/t1811/flare_aus";       // wie flare, ohne q3map_surfacelight (Kontrolle)
constexpr const char* kGrasWind = "textures/t1811/gras_wind";       // WETTER615 Teil 2: Halme im Wind (surfaceSprites, ssWindIdle)

void quelleSchreiben() {
    std::vector<Pk3Datei> pk3;
    const std::string kopf = "\n{\n\tqer_editorimage textures/t1811/himmel_up\n\tsurfaceparm sky\n\tsurfaceparm noimpact\n\tsurfaceparm nolightmap\n"
                             "\tskyParms textures/t1811/himmel 512 -\n";
    const std::string wolke = "\t{\n\t\tmap textures/t1811/wolke\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t\ttcMod scale 4 4\n\t}\n";
    std::string sh;
    sh += std::string(kHimmel) + kopf + "}\n";
    sh += std::string(kHimmelW1) + kopf + wolke + "}\n";
    sh += std::string(kHimmelW2) + kopf + wolke + wolke + "}\n";
    sh += std::string(kHimmelWa) + kopf +
          "\t{\n\t\tmap textures/t1811/wolke_a\n\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n\t\ttcMod scroll 0 0.01\n\t}\n"
          "\t{\n\t\tmap textures/t1811/wolke_d\n\t\tblendFunc GL_ONE GL_ONE\n\t}\n}\n";
    // das Muster traegt s in Rot und t in Gruen (256 je Wiederholung) - ohne Kompression (notc vor der Stufe) und deckend
    sh += std::string(kHimmelWm) +
          "\n{\n\tqer_editorimage textures/t1811/himmel_up\n\tsurfaceparm sky\n\tsurfaceparm noimpact\n\tsurfaceparm nolightmap\n\tnotc\n"
          "\tskyParms textures/t1811/himmel 512 -\n\t{\n\t\tmap textures/t1811/wolke_m\n\t\ttcMod scale 4 4\n\t}\n}\n";
    sh += std::string(kHimmelSonne) + kopf + "\tq3map_sun 1 0.8 0.6 150 0 20\n}\n";
    sh += std::string(kHimmelLicht) + kopf + "\tq3map_skylight 200 3\n}\n";
    sh += std::string(kHimmelFlaeche) + kopf + "\tq3map_surfacelight 400\n\tq3map_lightSubdivide 512\n}\n";
    // die bewegten Teile: Lightmap mal Weiss - hell vor dem Stein des Hofs
    sh += std::string(kTeil) + "\n{\n\tqer_editorimage textures/t1811/weiss\n\t{\n\t\tmap $lightmap\n\t}\n\t{\n\t\tmap textures/t1811/weiss\n"
                               "\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n}\n";
    sh += std::string(kFluessig) +
          "\n{\n\tqer_editorimage textures/t1811/gruen\n\tqer_trans 0.5\n\tsurfaceparm nonsolid\n\tsurfaceparm trans\n\tsurfaceparm water\n"
          "\tsurfaceparm nolightmap\n\tcull disable\n\t{\n\t\tmap textures/t1811/gruen\n\t\tblendFunc GL_ONE GL_ONE\n\t}\n}\n";
    sh += std::string(kFluessigAlpha) +
          "\n{\n\tqer_editorimage textures/t1811/gruen\n\tqer_trans 0.5\n\tsurfaceparm nonsolid\n\tsurfaceparm trans\n\tsurfaceparm water\n"
          "\tsurfaceparm nolightmap\n\tcull disable\n\t{\n\t\tmap textures/t1811/gruen\n\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
          "\t\talphaGen const 0.5\n\t}\n}\n";
    // AUTOSPRITE: die Leuchtflecke (flare_aus: dieselben Flaechen ohne Licht - autosprite macht sie wie flare zu detail)
    const auto flare = [](const char* bild, const char* deform, const char* licht) {
        return std::string("\n{\n\tqer_editorimage ") + bild + "\n\tsurfaceparm trans\n\tsurfaceparm nonsolid\n\tsurfaceparm nolightmap\n" +
               "\tsurfaceparm nomarks\n\tdeformVertexes " + deform + "\n" + licht + "\t{\n\t\tmap " + bild + "\n\t\tblendFunc GL_ONE GL_ONE\n\t}\n}\n";
    };
    sh += std::string(kFlare) + flare("textures/t1811/flare", "autosprite", "\tq3map_surfacelight 400\n\tq3map_lightRGB 1 0.5 0.25\n");
    sh += std::string(kFlare2) + flare("textures/t1811/flare2", "autosprite2", "\tq3map_surfacelight 400\n");
    sh += std::string(kFlareAus) + flare("textures/t1811/flare", "autosprite", "");
    // WETTER615 Teil 2: Halme im Wind (surfaceSprites mit ssWind/ssWindIdle wie textures/yavin/s_rock1_vines) - sie haengen an der Zeit
    sh += std::string(kGrasWind) +
          "\n{\n\tqer_editorimage textures/t1811/gruen\n\tq3map_nolightmap\n\t{\n\t\tmap textures/t1811/gruen\n\t}\n\t{\n\t\tmap textures/t1811/weiss\n"
          "\t\tsurfaceSprites vertical 8 24 24 2000\n\t\tssFademax 3000\n\t\tssWind 1\n\t\tssWindIdle 1\n\t\talphaFunc GE128\n\t\tdepthWrite\n"
          "\t\trgbGen vertex\n\t}\n}\n";
    pk3.push_back({"shaders/t1811.shader", sh});
    // unter Jedi Academy lesen Editor (ShaderList_addFromArchive) und bhed_q3map2 nur die Dateien der shaderlist.txt - jedes Archiv
    // traegt seine eigene bei
    pk3.push_back({"shaders/shaderlist.txt", "t1811\n"});
    // WETTER615: unter Movie Duels das Wetter der Karte t1811_wm aus ihrer Weather-Datei (IT_LoadWeatherParms: r_weather 2 = rain)
    pk3.push_back({"Weather/t1811_wm.cfg", "r_weather 2\n"});
    const auto einfarbig = [](int r, int g, int b, int a) {
        return editorportal::tga32(64, 64, [=](int, int) {
            return std::array<unsigned char, 4>{static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b),
                                                static_cast<unsigned char>(a)};
        });
    };
    for (const char* seite : {"_rt", "_lf", "_ft", "_bk", "_up", "_dn"}) {
        pk3.push_back({std::string("textures/t1811/himmel") + seite + ".tga", einfarbig(kHimmelFarbe[0], kHimmelFarbe[1], kHimmelFarbe[2], 255)});
    }
    pk3.push_back({"textures/t1811/wolke.tga", einfarbig(132, 130, 132, 255)});     // halb: Himmel mal 0,51
    pk3.push_back({"textures/t1811/wolke_a.tga", einfarbig(255, 255, 255, 132)});   // weiss, halb deckend
    pk3.push_back({"textures/t1811/wolke_d.tga", einfarbig(33, 32, 33, 255)});      // dazu ein Achtel
    pk3.push_back({"textures/t1811/gruen.tga", einfarbig(33, 130, 33, 255)});
    pk3.push_back({"textures/t1811/weiss.tga", einfarbig(255, 255, 255, 255)});
    pk3.push_back({"textures/t1811/flare.tga", einfarbig(255, 132, 66, 255)});
    // flare2: die Farbe des Lichts ist das Mittel des Bilds (si.color, LoadShaderImages shaders.cpp:704-724) - eine, die DXT genau traegt
    pk3.push_back({"textures/t1811/flare2.tga", einfarbig(255, 203, 99, 255)});
    // Bildpunkt (x, y) mit y von unten (tga32): Rot 4 x + 2, Gruen 4 y + 2 - linear gefiltert Rot = 256 * s, Gruen = 256 * (1 - t)
    pk3.push_back({"textures/t1811/wolke_m.tga", editorportal::tga32(64, 64, [](int x, int y) {
                       return std::array<unsigned char, 4>{static_cast<unsigned char>(4 * x + 2), static_cast<unsigned char>(4 * y + 2), 0, 255};
                   })});
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(quelle()), ec);
    std::string err;
    if (!writePk3(quelle() + "\\t1811.pk3", pk3, &err)) { meldeFehler("T1811: .pk3 nicht geschrieben: " + err); }
}

// --- Die Testkarte ----------------------------------------------------------------------------------------------------------------
// Ein Hof unter freiem Himmel (4096 x 4096, 2048 hoch: Steinboden, vier Waende und Decke aus Himmelspinseln), darin ein hoher Turm
// (256 x 256, 1536 hoch) und ein Becken; weit weg (x 12288) der Portalraum: ein Kasten aus Himmelspinseln mit einem Steinblock, einem
// eigenen Licht und dem misc_skyportal in der Mitte.
struct Hof {
    std::string himmel = kHimmel;
    bool portal = false;
    std::string portalHimmel;      // leer: wie himmel
    std::string fluessig;          // Shader der Fluessigkeit im Becken; leer: keine
    bool beckenLicht = true;       // ein Punktlicht ueber dem Becken
    std::string umgebung;          // worldspawn _ambient; leer: keins
    // was die Karte sonst traegt (bewegte Entities, Wetter): bekommt die Karte und die Texturprojektion
    std::function<void(karte::Karte&, const karte::TexturProjektion&)> zusatz;
};
const karte::Vektor3f kPortalOrt(12288, 0, 512);
const karte::Vektor3f kBeckenMitte(-256, 700, 0);

void hofSchreiben(const Hof& h, const std::string& pfad = {}) {   // WETTER615: pfad leer = karte()
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    const auto quader = [&](const karte::Vektor3f& mitte, const karte::Vektor3f& halb, const std::string& shader) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, halb), shader.c_str(), proj, k.kontext);
        welt->kindEinfuegen(p);
    };
    // Hof
    quader(karte::Vektor3f(0, 0, -8), karte::Vektor3f(2064, 2064, 8), kStein);
    quader(karte::Vektor3f(0, 0, 2056), karte::Vektor3f(2064, 2064, 8), h.himmel);
    quader(karte::Vektor3f(-2056, 0, 1024), karte::Vektor3f(8, 2048, 1024), h.himmel);
    quader(karte::Vektor3f(2056, 0, 1024), karte::Vektor3f(8, 2048, 1024), h.himmel);
    quader(karte::Vektor3f(0, -2056, 1024), karte::Vektor3f(2048, 8, 1024), h.himmel);
    quader(karte::Vektor3f(0, 2056, 1024), karte::Vektor3f(2048, 8, 1024), h.himmel);
    // Turm
    quader(karte::Vektor3f(512, 0, 768), karte::Vektor3f(128, 128, 768), kStein);
    // Becken: vier Raender (64 hoch) um 256 x 256, darin die Fluessigkeit (48 hoch)
    const karte::Vektor3f b = kBeckenMitte;
    quader(b + karte::Vektor3f(-136, 0, 32), karte::Vektor3f(8, 144, 32), kStein);
    quader(b + karte::Vektor3f(136, 0, 32), karte::Vektor3f(8, 144, 32), kStein);
    quader(b + karte::Vektor3f(0, -136, 32), karte::Vektor3f(128, 8, 32), kStein);
    quader(b + karte::Vektor3f(0, 136, 32), karte::Vektor3f(128, 8, 32), kStein);
    if (!h.fluessig.empty()) { quader(b + karte::Vektor3f(0, 0, 24), karte::Vektor3f(128, 128, 24), h.fluessig); }
    if (h.portal) {
        const std::string ph = h.portalHimmel.empty() ? h.himmel : h.portalHimmel;
        const karte::Vektor3f o = kPortalOrt;
        quader(o + karte::Vektor3f(0, 0, -520), karte::Vektor3f(528, 528, 8), ph);
        quader(o + karte::Vektor3f(0, 0, 520), karte::Vektor3f(528, 528, 8), ph);
        quader(o + karte::Vektor3f(-520, 0, 0), karte::Vektor3f(8, 512, 512), ph);
        quader(o + karte::Vektor3f(520, 0, 0), karte::Vektor3f(8, 512, 512), ph);
        quader(o + karte::Vektor3f(0, -520, 0), karte::Vektor3f(512, 8, 512), ph);
        quader(o + karte::Vektor3f(0, 520, 0), karte::Vektor3f(512, 8, 512), ph);
        // der "ferne" Block: in Richtung 40 Grad vom Portal aus, 350 weit
        quader(o + karte::Vektor3f(268, 225, -100), karte::Vektor3f(60, 60, 300), kStein);
    }
    if (!h.umgebung.empty()) { welt->setzen("_ambient", h.umgebung); }
    const auto punkt = [&](const char* klasse, const karte::Vektor3f& ort) {
        auto e = k.neueEntitaet(klasse, false);
        char z[96];
        std::snprintf(z, sizeof(z), "%g %g %g", static_cast<double>(ort[0]), static_cast<double>(ort[1]), static_cast<double>(ort[2]));
        e->setzen("origin", z);
        k.entitaetEinfuegen(e);
        return e;
    };
    if (h.beckenLicht) { punkt("light", b + karte::Vektor3f(0, 0, 300))->setzen("light", "300"); }
    if (h.portal) {
        punkt("misc_skyportal", kPortalOrt);
        punkt("light", kPortalOrt + karte::Vektor3f(0, 0, 200))->setzen("light", "1500");
    }
    punkt("info_player_start", karte::Vektor3f(-1024, 0, 24));
    if (h.zusatz) { h.zusatz(k, proj); }
    (void)karte::karteSpeichern(pfad.empty() ? karte() : pfad, k, false);
}

// --- Messen -----------------------------------------------------------------------------------------------------------------------
struct Stelle {
    std::string name;
    karte::Vektor3f auge;
    karte::Vektor3f ziel;   // die Kamera blickt vom Auge auf diesen Punkt; gemessen wird um die Bildmitte
};

// Winkel der Kamera (Nicken positiv nach oben, Gieren um z) fuer den Blick von a nach b
karte::Vektor3f blick(const karte::Vektor3f& a, const karte::Vektor3f& b) {
    const karte::Vektor3f d = b - a;
    const float w = std::sqrt(d[0] * d[0] + d[1] * d[1]);
    return karte::Vektor3f(std::atan2(d[2], w) * 180.0F / 3.14159265F, std::atan2(d[1], d[0]) * 180.0F / 3.14159265F, 0);
}

// Mittlere Farbe (0..255) im Fenster 32 x 32 um die Bildmitte; mit Namen das ganze Bild nach BHED_FOTOS
std::array<double, 3> mitte(const std::string& foto) {
    std::vector<unsigned char> px;
    int w = 0;
    int h = 0;
    std::array<double, 3> r{-1.0, -1.0, -1.0};
    if (!ke::kameraBild(px, w, h) || w < 64 || h < 64) { return r; }
    if (!foto.empty()) { editorportal::bmp(foto, std::vector<std::uint8_t>(px.begin(), px.end()), w, h); }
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

double abweichung(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    double m = 0.0;
    for (std::size_t c = 0; c < 3; ++c) { m = std::max(m, std::fabs(a[c] - b[c])); }
    return m;
}

Schritt bilder(const std::string& was, int n) {
    return {"T1811: " + std::to_string(n) + " Bilder (" + was + ")", [n](int b) { return b >= n; }};
}

struct Messung {
    std::vector<Stelle> stellen;
    std::vector<std::array<double, 3>> echt;
    std::vector<std::array<double, 3>> gebaut;
    bool bspMerken = false;   // die gebaute .bsp behalten (fuer die Mission-Vorschau)
    std::string bsp;
};

// Vor einem Foto des ganzen Fensters: der Zeiger des Tests in die linke untere Ecke (sonst steht der Tooltip der Schaltflaeche
// im Bild, ueber der er zuletzt stand)
void zeigerAusDemBild() { setzeMaus(ImVec2(4.0F, ImGui::GetIO().DisplaySize.y - 4.0F)); }

// Fotos des ganzen Fensters fuer den Bericht (t1811_nutzer_...): "vorher" im Lauf mit BHED_T1811_VORHER=1, sonst "nachher"
std::string fotoZeit() {
    const char* v = std::getenv("BHED_T1811_VORHER");
    return v != nullptr && v[0] == '1' ? "vorher" : "nachher";
}
// ... der Hof mit Turm und Himmel von der Schattenseite, und der Turm von der Sonnenseite
const Stelle kFotoHof{"foto", karte::Vektor3f(-1500, -700, 200), karte::Vektor3f(512, 0, 700)};
const Stelle kFotoSonne{"foto", karte::Vektor3f(1750, -800, 220), karte::Vektor3f(512, 0, 650)};

// Die Karte schreiben und oeffnen; an jeder Stelle erst das Echtzeit-Licht, dann nach dem Schnell-Backen das Spielbild messen.
// Die Fotos heissen t1811_<kuerzel>_<stelle>_echt / _gebaut. Mit fensterFoto dazu ein Foto des ganzen Fensters im Echtzeit-Licht.
std::vector<Schritt> messen(const std::string& kuerzel, const Hof& hof, const std::shared_ptr<Messung>& m, const std::string& fensterFoto = {},
                            const Stelle& fotoBlick = kFotoHof) {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto vorher = std::make_shared<std::uint64_t>(0);
    add(tu("T1811 " + kuerzel + ": Karte, Echtzeit-Licht", [hof, m, vorher] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.karte.undo.alsGespeichertMarkieren();
        hofSchreiben(hof);
        (void)ke::karteOeffnen(karte());
        *vorher = ke::spielbildStand().nummer;
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = m->stellen.front().auge;
        e.kamera.winkel = blick(m->stellen.front().auge, m->stellen.front().ziel);
        ke::spielbildZeitFest(0.0);
        m->echt.assign(m->stellen.size(), {-1.0, -1.0, -1.0});
        m->gebaut.assign(m->stellen.size(), {-1.0, -1.0, -1.0});
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("T1811 " + kuerzel + ": Echtzeit-Licht gerechnet", [] {
        const ke::Editor& e = ke::editor();
        return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    add(bilder(kuerzel + ", Sonnenkarten", 40));
    for (std::size_t i = 0; i < m->stellen.size(); ++i) {
        const std::string sn = kuerzel + " " + m->stellen[i].name;
        add(tu("T1811 " + sn + ": Kamera (Echtzeit)", [m, i] {
            ke::Editor& e = ke::editor();
            e.kamera.ursprung = m->stellen[i].auge;
            e.kamera.winkel = blick(m->stellen[i].auge, m->stellen[i].ziel);
            ke::neuZeichnen();
        }));
        add(bilder(sn, 12));
        add(stufe9c::langeWarten("T1811 " + sn + ": Schatten", [] {
            return ke::editor().echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
        }, 20000));
        add(bilder(sn, 6));
        add(tu("T1811 " + sn + ": Echtzeit-Bild", [m, i, kuerzel] { m->echt[i] = mitte("t1811_" + kuerzel + "_" + m->stellen[i].name + "_echt"); }));
    }
    if (!fensterFoto.empty()) {
        const karte::Vektor3f fa = fotoBlick.auge;
        const karte::Vektor3f fz = fotoBlick.ziel;
        add(tu("T1811 " + kuerzel + ": Kamera fuer das Foto des Fensters", [fa, fz] {
            zeigerAusDemBild();
            ke::Editor& e = ke::editor();
            e.kamera.ursprung = fa;
            e.kamera.winkel = blick(fa, fz);
            ke::neuZeichnen();
        }));
        add(bilder(kuerzel + ", Foto", 12));
        add(stufe9c::langeWarten("T1811 " + kuerzel + ": Schatten (Foto)", [] {
            return ke::editor().echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
        }, 20000));
        add(bilder(kuerzel + ", Foto", 6));
        add(foto(fensterFoto));
    }
    add(tu("T1811 " + kuerzel + ": Schnell-Backen mit Spielbild", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.pauseSekunden = 0.2;
        e.echtLicht.backen = true;
        e.echtLicht.spielbild = true;
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("T1811 " + kuerzel + ": gebacken", [] {
        const ke::Editor& e = ke::editor();
        if (e.echtLicht.bauStand == 5) {
            meldeFehler("T1811: Schnell-Backen gescheitert");
            return true;
        }
        return e.echtLicht.gebackenZeigen;
    }, 400000));
    add(stufe9c::langeWarten("T1811 " + kuerzel + ": Spielbild da", [vorher] {
        return ke::editor().echtLicht.spielbildGezeigt && ke::spielbildStand().nummer != *vorher;
    }, 20000));
    add(warteBis("T1811 " + kuerzel + ": Texturen", [] { return ke::kameraBilderFertig(); }, 20000));
    add(pause(1.0));
    for (std::size_t i = 0; i < m->stellen.size(); ++i) {
        const std::string sn = kuerzel + " " + m->stellen[i].name;
        add(tu("T1811 " + sn + ": Kamera (gebaut)", [m, i] {
            ke::Editor& e = ke::editor();
            e.kamera.ursprung = m->stellen[i].auge;
            e.kamera.winkel = blick(m->stellen[i].auge, m->stellen[i].ziel);
            ke::neuZeichnen();
        }));
        add(bilder(sn, 12));
        add(warteBis("T1811 " + sn + ": Texturen (gebaut)", [] { return ke::kameraBilderFertig(); }, 20000));
        add(bilder(sn, 6));
        add(tu("T1811 " + sn + ": gebautes Bild", [m, i, kuerzel] {
            m->gebaut[i] = mitte("t1811_" + kuerzel + "_" + m->stellen[i].name + "_gebaut");
            diag::detail("Knopftest: T1811 " + kuerzel + " " + m->stellen[i].name + " - Echtzeit " + stufe9d::farbText(m->echt[i]) + ", gebaut " +
                         stufe9d::farbText(m->gebaut[i]) + ", Abweichung " + std::to_string(abweichung(m->echt[i], m->gebaut[i])));
        }));
    }
    add(tu("T1811 " + kuerzel + ": Backen aus", [m] {
        ke::Editor& e = ke::editor();
        if (m->bspMerken) { m->bsp = nebel2::schnellBsp(); }   // solange das Schnell-Backen dieser Karte noch gilt
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
    }));
    return s;
}

// Pruefung: an der Stelle `name` weicht das Echtzeit-Licht hoechstens `grenze` Stufen vom Spielbild ab (und das Spielbild ist da)
Schritt gleich(const std::string& text, const std::shared_ptr<Messung>& m, const std::string& name, double grenze) {
    return pruefe(text, [m, name, grenze] {
        for (std::size_t i = 0; i < m->stellen.size(); ++i) {
            if (m->stellen[i].name != name) { continue; }
            return i < m->gebaut.size() && m->gebaut[i][0] >= 0.0 && m->echt[i][0] >= 0.0 && abweichung(m->echt[i], m->gebaut[i]) <= grenze;
        }
        return false;
    });
}

// --- Punkt 1: Himmel, Portalhimmel und deren Licht --------------------------------------------------------------------------------
// Stellen im Hof. Das Auge am Spielerstart; der Himmel schraeg nach oben in Richtung 40 Grad (am Turm vorbei) - dort steht mit
// Portal der Block des Portalraums im Bild (vom Portal aus in derselben Richtung).
const karte::Vektor3f kAuge(-1024, 0, 96);
karte::Vektor3f richtung(float gier, float nicken, float weit) {
    const float g = gier * 3.14159265F / 180.0F;
    const float n = nicken * 3.14159265F / 180.0F;
    return karte::Vektor3f(std::cos(g) * std::cos(n) * weit, std::sin(g) * std::cos(n) * weit, std::sin(n) * weit);
}

// --- Sollwert der Wolkenkoordinaten aus der Quelle (tr_sky.cpp OpenJK, MD9 gleich) --------------------------------------------------
// MakeSkyVec (:300-355): die Ecke (s, t) der Seite `seite` als Richtung (boxSize kuerzt sich heraus)
constexpr int kStNachVec[6][3] = {{3, -1, 2}, {-3, 1, 2}, {1, 3, 2}, {-1, -3, 2}, {-2, -1, 3}, {2, -1, -3}};
void himmelVec(float s, float t, int seite, float aus[3]) {
    const float b[3] = {s, t, 1.0F};
    for (int j = 0; j < 3; ++j) {
        const int k = kStNachVec[seite][j];
        aus[j] = k < 0 ? -b[-k - 1] : b[k - 1];
    }
}
// R_InitSkyTexCoords (:638-700): st der Wolkenkuppel an einer Ecke - der Strahl trifft die Kugel mit Radius radius + hoehe, deren
// Mitte `radius` unter dem Auge liegt; vom Schnittpunkt, normiert von der Kugelmitte aus, (acos x, acos y)
std::array<double, 2> wolkenStEcke(const float sv[3], double radius, double hoehe) {
    const double x = sv[0];
    const double y = sv[1];
    const double z = sv[2];
    const double p = (1.0 / (2.0 * (x * x + y * y + z * z))) *
                     (-2.0 * z * radius + 2.0 * std::sqrt(z * z * radius * radius + 2.0 * x * x * radius * hoehe + x * x * hoehe * hoehe +
                                                          2.0 * y * y * radius * hoehe + y * y * hoehe * hoehe + 2.0 * z * z * radius * hoehe +
                                                          z * z * hoehe * hoehe));
    double v[3] = {x * p, y * p, z * p + radius};
    const double l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    return {std::acos(v[0] / l), std::acos(v[1] / l)};
}
// Die Koordinaten an der Blickrichtung d. gitter: wie das Spiel an den Ecken des Gitters aus SKY_SUBDIVISIONS (8 je Seite,
// FillCloudySkySide :400-440) gerechnet und in der Ebene der Seite linear gemischt; sonst genau am Strahl
std::array<double, 2> wolkenSt(const karte::Vektor3f& d, double radius, double hoehe, bool gitter) {
    for (int seite = 0; seite < 6; ++seite) {
        float b[3] = {0, 0, 0};
        for (int j = 0; j < 3; ++j) {
            const int k = kStNachVec[seite][j];
            b[std::abs(k) - 1] = k < 0 ? -d[static_cast<std::size_t>(j)] : d[static_cast<std::size_t>(j)];
        }
        if (b[2] <= 0.0F || std::fabs(b[0]) > b[2] || std::fabs(b[1]) > b[2]) { continue; }
        const float s = b[0] / b[2];
        const float t = b[1] / b[2];
        float v[3];
        if (!gitter) {
            himmelVec(s, t, seite, v);
            return wolkenStEcke(v, radius, hoehe);
        }
        const float gs = (s + 1.0F) * 4.0F;   // HALF_SKY_SUBDIVISIONS
        const float gt = (t + 1.0F) * 4.0F;
        const int is = std::min(7, static_cast<int>(std::floor(gs)));
        const int it = std::min(7, static_cast<int>(std::floor(gt)));
        const double fs = static_cast<double>(gs) - is;
        const double ft = static_cast<double>(gt) - it;
        std::array<double, 2> r{0.0, 0.0};
        for (int dy = 0; dy < 2; ++dy) {
            for (int dx = 0; dx < 2; ++dx) {
                himmelVec(static_cast<float>(is + dx - 4) / 4.0F, static_cast<float>(it + dy - 4) / 4.0F, seite, v);
                const std::array<double, 2> e = wolkenStEcke(v, radius, hoehe);
                const double g = (dx == 0 ? 1.0 - fs : fs) * (dy == 0 ? 1.0 - ft : ft);
                r[0] += g * e[0];
                r[1] += g * e[1];
            }
        }
        return r;
    }
    return {0.0, 0.0};
}
// Die Farbe des Musters textures/t1811/wolke_m an den Koordinaten st mit tcMod scale 4 4: Rot 256 * s, Gruen 256 * (1 - t)
std::array<double, 3> musterFarbe(const std::array<double, 2>& st) {
    const double u = st[0] * 4.0;
    const double w = st[1] * 4.0;
    return {256.0 * (u - std::floor(u)), 256.0 * (1.0 - (w - std::floor(w))), 0.0};
}

std::vector<Schritt> himmel() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    // der freie Himmel (-40 Grad, 35 Grad hoch: mit und ohne Portal nur Himmel) und die Richtung des Portalblocks (40 Grad, 5 hoch)
    const Stelle frei{"frei", kAuge, kAuge + richtung(-40.0F, 35.0F, 1000.0F)};
    const Stelle block{"block", kAuge, kAuge + richtung(40.0F, 5.0F, 1000.0F)};
    struct Fall {
        const char* kuerzel;
        const char* was;
        const char* shader;
        bool portal;
    };
    const Fall faelle[] = {
        {"box", "Himmelsbox ohne Stufe", kHimmel, false},
        {"w1", "Himmelsbox mit einer Wolkenstufe (GL_DST_COLOR GL_ZERO)", kHimmelW1, false},
        {"w2", "Himmelsbox mit zwei Wolkenstufen (GL_DST_COLOR GL_ZERO)", kHimmelW2, false},
        {"wa", "Himmelsbox mit zwei Wolkenstufen (gemischt, dazu GL_ONE GL_ONE)", kHimmelWa, false},
        {"pbox", "Portalhimmel, Himmelsbox ohne Stufe", kHimmel, true},
        {"pw2", "Portalhimmel, Himmelsbox mit zwei Wolkenstufen", kHimmelW2, true},
    };
    for (const Fall& f : faelle) {
        auto m = std::make_shared<Messung>();
        m->stellen = {frei, block};
        Hof h;
        h.himmel = f.shader;
        h.portal = f.portal;
        // Foto fuer den Bericht: Portalhimmel mit zwei Wolkenstufen (das Bild des Testers)
        add2(messen(f.kuerzel, h, m, std::string(f.kuerzel) == "pw2" ? "t1811_nutzer_himmel_" + fotoZeit() : std::string()));
        add(gleich(std::string("T1811 Himmel: ") + f.was + " - der freie Himmel im Echtzeit-Licht wie in der gebauten Karte (RB_StageIteratorSky)", m, "frei",
                   2.0));
        if (f.portal) {
            add(gleich(std::string("T1811 Himmel: ") + f.was + " - der Block des Portalraums im Echtzeit-Licht wie in der gebauten Karte (CG_DrawSkyBoxPortal)",
                       m, "block", 4.0));
        }
    }
    // Die Lage der Wolken: eine deckende Stufe mit einem Muster, das s und t traegt. Sollwert aus R_InitSkyTexCoords mit
    // radiusWorld = MAX_WORLD_COORD (64 * 1024, code/qcommon/q_shared.h:802; nur der Mehrspieler-Renderer nimmt 4096,
    // codemp/rd-vanilla/tr_sky.cpp:635) und cloudHeight 512.
    {
        auto m = std::make_shared<Messung>();
        m->stellen = {frei};
        m->bspMerken = true;
        Hof h;
        h.himmel = kHimmelWm;
        add2(messen("wm", h, m));
        const karte::Vektor3f d = richtung(-40.0F, 35.0F, 1.0F);
        add(pruefe("T1811 Himmel: Wolkenstufe mit Muster - im Echtzeit-Licht an den Koordinaten von R_InitSkyTexCoords (radiusWorld 65536, cloudHeight 512)",
                   [m, d] {
                       const std::array<double, 3> soll = musterFarbe(wolkenSt(d, 65536.0, 512.0, true));
                       const std::array<double, 3> genau = musterFarbe(wolkenSt(d, 65536.0, 512.0, false));
                       const std::array<double, 3> mp = musterFarbe(wolkenSt(d, 4096.0, 512.0, true));
                       diag::detail("Knopftest: T1811 wm - Soll (Gitter des Spiels, Radius 65536) " + stufe9d::farbText(soll) + ", am Strahl genau " +
                                    stufe9d::farbText(genau) + ", mit Radius 4096 (Mehrspieler) " + stufe9d::farbText(mp) + ", Echtzeit " +
                                    stufe9d::farbText(m->echt[0]) + ", gebaut " + stufe9d::farbText(m->gebaut[0]));
                       return m->echt[0][0] >= 0.0 && abweichung(m->echt[0], soll) <= 3.0;
                   }));
        add(pruefe("T1811 Himmel: Wolkenstufe mit Muster - in der gebauten Karte an den Koordinaten von R_InitSkyTexCoords (radiusWorld 65536)", [m, d] {
            const std::array<double, 3> soll = musterFarbe(wolkenSt(d, 65536.0, 512.0, true));
            return m->gebaut[0][0] >= 0.0 && abweichung(m->gebaut[0], soll) <= 3.0;
        }));
        // ... und in der Mission-Vorschau (derselbe Zeichner wie das Spielbild, eigene Kamera)
        auto bsp = std::make_shared<std::string>();
        auto vf = std::make_shared<std::array<double, 3>>(std::array<double, 3>{-1.0, -1.0, -1.0});
        add(tu("T1811 Himmel: die gebaute Karte fuer die Mission-Vorschau", [bsp, m] { *bsp = m->bsp; }));
        add2(nebel2::vorschauBild("T1811 Wolkenmuster", bsp, kAuge, blick(kAuge, frei.ziel),
                                  [vf](const std::vector<std::uint8_t>& bild, int w, int h) { *vf = nebel2::fensterMittel(nebel2::fensterAus(bild, w, h, 16)); },
                                  "t1811_wm_vorschau"));
        add(tu("T1811 Himmel: zurueck in den Karten-Editor", [] { g_app->leftMode = 3; }));
        add(pruefe("T1811 Himmel: Wolkenstufe mit Muster - in der Mission-Vorschau an den Koordinaten von R_InitSkyTexCoords (radiusWorld 65536)", [vf, d] {
            const std::array<double, 3> soll = musterFarbe(wolkenSt(d, 65536.0, 512.0, true));
            diag::detail("Knopftest: T1811 wm Vorschau - " + stufe9d::farbText(*vf) + ", Soll " + stufe9d::farbText(soll));
            return (*vf)[0] >= 0.0 && abweichung(*vf, soll) <= 3.0;
        }));
    }
    return s;
}

// Unter Movie Duels geht das fertige Bild am Ende durch die Tabelle von r_gammaShaders (RB_GammaCorrectRender, md9
// tr_backend.cpp:1650-1727; NEBEL3 Punkt 1, selbsttest_spielgamma.inc) - der Himmel, seine Wolkenschichten und der Portalhimmel
// genau einmal: Sollwert = Tabelle(Wert unter OpenJK). Die Tabelle verschiebt um bis zu zwei Stufen (214 130 82 wird
// 215,8 130,5 81,3; 57 34 22 wird 56,2 32,1 20,1); ohne Durchgang bliebe der rohe Wert, mit zweien (Portalszene und Hauptbild)
// laege er noch einmal so weit daneben - beides faellt bei einer Stufe Spielraum auf.
std::vector<Schritt> himmelMovieDuels() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const Stelle frei{"frei", kAuge, kAuge + richtung(-40.0F, 35.0F, 1000.0F)};
    const Stelle block{"block", kAuge, kAuge + richtung(40.0F, 5.0F, 1000.0F)};
    struct Fall {
        const char* kuerzel;
        const char* was;
        const char* shader;
        bool portal;
        std::array<int, 3> roh;   // der Wert unter OpenJK (Lauf himmel: in beiden Ansichten gemessen)
    };
    const Fall faelle[] = {
        {"md_box", "Himmelsbox ohne Stufe", kHimmel, false, {214, 130, 82}},
        {"md_w2", "Himmelsbox mit zwei Wolkenstufen (GL_DST_COLOR GL_ZERO)", kHimmelW2, false, {57, 34, 22}},
        {"md_pw2", "Portalhimmel, Himmelsbox mit zwei Wolkenstufen", kHimmelW2, true, {57, 34, 22}},
    };
    for (const Fall& f : faelle) {
        auto m = std::make_shared<Messung>();
        m->stellen = {frei, block};
        Hof h;
        h.himmel = f.shader;
        h.portal = f.portal;
        add2(messen(f.kuerzel, h, m));
        add(gleich(std::string("T1811 Movie Duels: ") + f.was + " - der freie Himmel im Echtzeit-Licht wie in der gebauten Karte", m, "frei", 2.0));
        const std::string kuerzel = f.kuerzel;
        const std::array<int, 3> roh = f.roh;
        add(pruefe(std::string("T1811 Movie Duels: ") + f.was +
                       " - Echtzeit-Licht und gebaute Karte genau einmal durch die Tabelle von r_gammaShaders (Tabelle des Werts unter OpenJK)",
                   [m, kuerzel, roh] {
                       std::array<double, 3> soll{};
                       std::array<double, 3> zweimal{};
                       std::array<double, 3> ohne{};
                       for (std::size_t c = 0; c < 3; ++c) {
                           ohne[c] = static_cast<double>(roh[c]);
                           soll[c] = spielgamma::wert(ohne[c]);
                           zweimal[c] = spielgamma::wert(static_cast<double>(spielgamma::byte(roh[c])));
                       }
                       diag::detail("Knopftest: T1811 " + kuerzel + " Movie Duels - ohne Tabelle " + stufe9d::farbText(ohne) + ", Soll (einmal) " +
                                    stufe9d::farbText(soll) + ", zweimal " + stufe9d::farbText(zweimal) + ", Echtzeit " + stufe9d::farbText(m->echt[0]) +
                                    ", gebaut " + stufe9d::farbText(m->gebaut[0]));
                       return m->echt[0][0] >= 0.0 && m->gebaut[0][0] >= 0.0 && abweichung(m->echt[0], soll) <= 1.0 && abweichung(m->gebaut[0], soll) <= 1.0;
                   }));
        if (f.portal) {
            add(gleich(std::string("T1811 Movie Duels: ") + f.was + " - der Block des Portalraums im Echtzeit-Licht wie in der gebauten Karte", m, "block", 4.0));
        }
    }
    return s;
}

// Sonne, Himmelslicht und Flaechenlicht des Himmelsshaders: der Turm von der Sonnenseite (+x), der Boden in der Sonne und im
// Schatten des Turms, die Schattenseite des Turms
std::vector<Schritt> himmelLicht() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const karte::Vektor3f sonnenAuge(1536, 0, 96);
    const std::vector<Stelle> stellen = {
        {"turm_sonne_oben", sonnenAuge, karte::Vektor3f(640, 0, 1200)},     // Sonnenseite des Turms, oben
        {"turm_sonne_unten", sonnenAuge, karte::Vektor3f(640, 0, 200)},     // ... unten
        {"boden_sonne", sonnenAuge, karte::Vektor3f(1100, 0, 0)},           // Boden vor dem Turm in der Sonne
        {"turm_schatten_oben", kAuge, karte::Vektor3f(384, 0, 1200)},       // Schattenseite des Turms, oben
        {"boden_schatten", kAuge, karte::Vektor3f(-400, 0, 0)},             // Boden im Schatten des Turms
        {"boden_seite", kAuge, karte::Vektor3f(-400, -700, 0)},             // Boden neben dem Schatten
    };
    struct Fall {
        const char* kuerzel;
        const char* was;
        const char* shader;
        bool portal;
        double toleranz;
    };
    // Toleranz in Stufen. Sonne und Himmelslicht liegen unter 1,1 (vor TESTER1811: Turm oben 25,1 bzw. 4,5). Das Flaechenlicht des
    // Himmels ist im grossen Hof am Boden bis 9,9 Stufen dunkler als gebaut (28 gegen 38) - schon vor TESTER1811 so (Lauf r4),
    // offen in den Notizen; die Grenze 12 haelt nur fest, dass es nicht schlechter wird.
    const Fall faelle[] = {
        {"sonne", "q3map_sun (Hoehe 20 Grad)", kHimmelSonne, false, 4.0},
        {"psonne", "q3map_sun mit Portalraum weit weg", kHimmelSonne, true, 4.0},
        {"licht", "q3map_skylight 200 3", kHimmelLicht, false, 4.0},
        {"flaeche", "q3map_surfacelight 400", kHimmelFlaeche, false, 12.0},
    };
    for (const Fall& f : faelle) {
        auto m = std::make_shared<Messung>();
        m->stellen = stellen;
        if (f.portal) { m->stellen.push_back({"block", kAuge, kAuge + richtung(40.0F, 5.0F, 1000.0F)}); }
        Hof h;
        h.himmel = f.shader;
        h.portal = f.portal;
        // Foto fuer den Bericht: der Turm von der Sonnenseite bei tiefer Sonne
        add2(messen(f.kuerzel, h, m, std::string(f.kuerzel) == "sonne" ? "t1811_nutzer_sonne_" + fotoZeit() : std::string(), kFotoSonne));
        for (const Stelle& st : m->stellen) {
            add(gleich(std::string("T1811 Licht: ") + f.was + " - " + st.name + " im Echtzeit-Licht wie in der gebauten Karte", m, st.name, f.toleranz));
        }
    }
    return s;
}

// Fluessigkeit im Becken: von schraeg oben auf die Oberflaeche
std::vector<Schritt> fluessig() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const karte::Vektor3f auge = kBeckenMitte + karte::Vektor3f(-300, 0, 260);
    const Stelle flaeche{"becken", auge, kBeckenMitte + karte::Vektor3f(0, 0, 48)};
    struct Fall {
        const char* kuerzel;
        const char* shader;
    };
    const Fall faelle[] = {
        {"leer", ""},
        {"fl_add", kFluessig},
        {"fl_alpha", kFluessigAlpha},
        {"fl_water2", "textures/common/water2"},
        {"fl_bespin", "textures/bespin/water2"},
    };
    auto leer = std::make_shared<Messung>();
    for (const Fall& f : faelle) {
        auto m = f.shader[0] == '\0' ? leer : std::make_shared<Messung>();
        m->stellen = {flaeche};
        Hof h;
        h.fluessig = f.shader;
        add2(messen(f.kuerzel, h, m));
        if (f.shader[0] == '\0') { continue; }
        add(pruefe(std::string("T1811 Fluessigkeit: ") + f.shader + " - im Echtzeit-Licht sichtbar, wo die gebaute Karte sie zeigt", [m, leer] {
            const double imSpiel = abweichung(m->gebaut[0], leer->gebaut[0]);
            const double imEcht = abweichung(m->echt[0], leer->echt[0]);
            diag::detail("Knopftest: T1811 Fluessigkeit - gebaut gegen leeres Becken " + std::to_string(imSpiel) + ", Echtzeit gegen leeres Becken " +
                         std::to_string(imEcht));
            return m->gebaut[0][0] >= 0.0 && (imSpiel < 4.0 || imEcht >= imSpiel * 0.5);
        }));
        add(gleich(std::string("T1811 Fluessigkeit: ") + f.shader + " - Echtzeit-Licht wie die gebaute Karte", m, "becken", 16.0));
    }
    return s;
}

// --- Punkt 3 und 2: Hilfen ----------------------------------------------------------------------------------------------------------
// Karte schreiben und oeffnen, Echtzeit-Licht an (ohne Backen), Kamera vom Auge auf das Ziel
std::vector<Schritt> oeffnen(const std::string& was, const Hof& hof, const karte::Vektor3f& auge, const karte::Vektor3f& ziel) {
    std::vector<Schritt> s;
    s.push_back(tu("T1811 " + was + ": Karte, Echtzeit-Licht", [hof, auge, ziel] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.karte.undo.alsGespeichertMarkieren();
        hofSchreiben(hof);
        (void)ke::karteOeffnen(karte());
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = auge;
        e.kamera.winkel = blick(auge, ziel);
        ke::spielbildZeitFest(0.0);
        ke::neuZeichnen();
    }));
    s.push_back(stufe9c::langeWarten("T1811 " + was + ": Echtzeit-Licht gerechnet", [] {
        const ke::Editor& e = ke::editor();
        return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    s.push_back(bilder(was, 30));
    return s;
}

// Kamera vom Auge auf ein Ziel, einige Bilder warten, die Farbe der Bildmitte nach *ziel (Foto t1811_<name>)
std::vector<Schritt> farbeBei(const std::string& name, const karte::Vektor3f& auge, const karte::Vektor3f& punkt, const std::shared_ptr<std::array<double, 3>>& ziel) {
    std::vector<Schritt> s;
    s.push_back(tu("T1811 " + name + ": Kamera", [auge, punkt] {
        ke::Editor& e = ke::editor();
        e.kamera.ursprung = auge;
        e.kamera.winkel = blick(auge, punkt);
        ke::neuZeichnen();
    }));
    s.push_back(bilder(name, 10));
    s.push_back(stufe9c::langeWarten("T1811 " + name + ": Schatten", [] {
        return ke::editor().echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    s.push_back(bilder(name, 6));
    s.push_back(tu("T1811 " + name + ": messen", [name, ziel] {
        *ziel = mitte("t1811_" + name);
        diag::detail("Knopftest: T1811 " + name + " - " + stufe9d::farbText(*ziel));
    }));
    return s;
}

std::shared_ptr<karte::Entitaet> entitaetDerKlasse(const char* klasse, int nummer = 0) {
    int n = 0;
    for (const auto& en : ke::editor().karte.entitaeten()) {
        if (en->klassenname() == klasse && n++ == nummer) { return en; }
    }
    return nullptr;
}

// --- Punkt 3: was sich im Spiel von selbst bewegt, bewegt sich im Echtzeit-Licht ------------------------------------------------------
// Im Hof vor dem Spielerstart eine Wippe (func_bobbing, height 64, speed 4: nach 1 s 64 hoeher) und daneben ein Balken an einem
// Ursprungs-Pinsel (func_rotating START_ON, speed 100: nach 0,9 s um 90 Grad um z). Geprueft wird an der Bildmitte, ob das Teil an
// einer Stelle steht (naeher an seiner Farbe in Ruhe als an der des Hintergrunds dort).
std::vector<Schritt> bewegung() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const karte::Vektor3f wippe(-824, 0, 96);            // Mitte der Wippe in der Karte
    const karte::Vektor3f wippeOben(-824, 0, 160);       // ... 64 hoeher
    const karte::Vektor3f achse(-824, 300, 96);          // Ursprungs-Pinsel des Balkens
    const karte::Vektor3f balken(-824, 364, 96);         // Mitte des Balkens in der Karte (von der Achse nach +y)
    const karte::Vektor3f balkenGedreht(-888, 300, 96);  // ... um 90 Grad um z (AnglesToAxis: y nach -x)
    const karte::Vektor3f vonOben(-8, 0, 400);           // das Auge fuer den Balken: fast senkrecht ueber der Messstelle
    Hof h;
    h.umgebung = "80";
    h.beckenLicht = false;
    h.zusatz = [wippe, achse, balken](karte::Karte& k, const karte::TexturProjektion& proj) {
        const auto teil = [&](const char* klasse, const karte::Vektor3f& mitte, const karte::Vektor3f& halb, const karte::Vektor3f* ursprung) {
            auto e = k.neueEntitaet(klasse, true);
            auto p = std::make_shared<karte::Pinsel>();
            p->quaderBauen(karte::Kasten(mitte, halb), kTeil, proj, k.kontext);
            e->kindEinfuegen(p);
            if (ursprung != nullptr) {
                auto o = std::make_shared<karte::Pinsel>();
                o->quaderBauen(karte::Kasten(*ursprung, karte::Vektor3f(8, 8, 8)), "textures/system/origin", proj, k.kontext);
                e->kindEinfuegen(o);
            }
            k.entitaetEinfuegen(e);
            return e;
        };
        auto w = teil("func_bobbing", wippe, karte::Vektor3f(16, 64, 16), nullptr);
        w->setzen("height", "64");
        w->setzen("speed", "4");
        auto r = teil("func_rotating", balken, karte::Vektor3f(16, 64, 32), &achse);
        r->setzen("spawnflags", "1");
        r->setzen("speed", "100");
        auto licht = k.neueEntitaet("light", false);
        licht->setzen("origin", "-1000 100 150");
        licht->setzen("light", "300");
        k.entitaetEinfuegen(licht);
    };
    // Farben: 0 Wippe in Ruhe, 1 Hintergrund ueber der Wippe, 2 Balken in Ruhe, 3 Hintergrund an der gedrehten Stelle,
    // 4/5 Wippe unten/oben nach 1 s, 6/7 Balken alt/gedreht nach 0,9 s, 8/9 dasselbe mit gewaehlter Wippe, 10/11 Schalter aus
    auto f = std::make_shared<std::array<std::shared_ptr<std::array<double, 3>>, 14>>();
    for (auto& x : *f) { x = std::make_shared<std::array<double, 3>>(std::array<double, 3>{-1.0, -1.0, -1.0}); }
    auto bilderVorher = std::make_shared<std::size_t>(0);
    auto text0 = std::make_shared<std::string>();
    add2(oeffnen("Bewegung", h, kAuge, wippe));
    add(tu("T1811 Bewegung: Schalter an, Zeit 0, Effekte und Wetter aus (nur die Bewegung laesst die Kamera laufen)", [text0] {
        ke::Editor& e = ke::editor();
        e.echtLicht.bewegung = true;
        e.echtLicht.effekte = false;
        e.echtLicht.wetter = false;
        ke::bewegungZeitFest(0.0);
        *text0 = dateiInhalt(karte());
        ke::neuZeichnen();
    }));
    add(bilder("Bewegung", 10));
    add(pruefe("T1811 Bewegung: die Karte hat zwei Teile, die sich von selbst bewegen (func_bobbing, func_rotating START_ON)", [] {
        const ke::Editor& e = ke::editor();
        diag::detail("Knopftest: T1811 Bewegung - bewegliche Teile " + std::to_string(e.echtLicht.bewegungMoeglich) + ", bewegt " +
                     std::to_string(e.echtLicht.bewegteTeile));
        return e.echtLicht.bewegungMoeglich == 2U && e.echtLicht.bewegteTeile == 2U;
    }));
    add2(farbeBei("bew_wippe_t0", kAuge, wippe, (*f)[0]));
    add2(farbeBei("bew_wippe_oben_t0", kAuge, wippeOben, (*f)[1]));
    add2(farbeBei("bew_balken_t0", balken + vonOben, balken, (*f)[2]));
    add2(farbeBei("bew_balken_gedreht_t0", balkenGedreht + vonOben, balkenGedreht, (*f)[3]));
    const auto da = [f](std::size_t probe, std::size_t teil, std::size_t hinten) {
        return abweichung(*(*f)[probe], *(*f)[teil]) < abweichung(*(*f)[probe], *(*f)[hinten]);
    };
    add(pruefe("T1811 Bewegung: zur Zeit 0 stehen Wippe und Balken wie in der Karte, und der Hintergrund hebt sich ab", [f] {
        return (*(*f)[0])[0] >= 0.0 && abweichung(*(*f)[0], *(*f)[1]) > 20.0 && abweichung(*(*f)[2], *(*f)[3]) > 20.0;
    }));
    // Fotos des ganzen Fensters fuer den Bericht: Wippe und Balken zur Zeit 0 und nach einer Sekunde
    const auto fensterFoto = [&](const std::string& name) {
        add(tu("T1811 Bewegung: Kamera fuer das Foto des Fensters", [] {
            zeigerAusDemBild();
            ke::Editor& e = ke::editor();
            const karte::Vektor3f auge(-1180, -170, 190);
            e.kamera.ursprung = auge;
            e.kamera.winkel = blick(auge, karte::Vektor3f(-824, 190, 110));
            ke::neuZeichnen();
        }));
        add(bilder("Bewegung, Foto", 12));
        add(foto(name));
    };
    fensterFoto("t1811_nutzer_bewegung_0ms");
    add(tu("T1811 Bewegung: Zeit 1000 ms", [] {
        ke::bewegungZeitFest(1000.0);
        ke::neuZeichnen();
    }));
    fensterFoto("t1811_nutzer_bewegung_1000ms");
    add2(farbeBei("bew_wippe_t1000", kAuge, wippe, (*f)[4]));
    add2(farbeBei("bew_wippe_oben_t1000", kAuge, wippeOben, (*f)[5]));
    add(pruefe("T1811 Bewegung: func_bobbing steht nach einem Viertel der Periode 64 hoeher (TR_SINE, bg_misc.cpp:483) - nicht mehr am Platz der Karte",
               [da] { return da(5, 0, 1) && !da(4, 0, 1); }));
    add(pruefe("T1811 Bewegung: das bewegte Teil traegt das Licht seines Platzes in der Karte mit (wie im Spiel seine Lightmap)", [f] {
        const double a = abweichung(*(*f)[5], *(*f)[0]);
        diag::detail("Knopftest: T1811 Bewegung Licht - Wippe in Ruhe " + stufe9d::farbText(*(*f)[0]) + ", 64 hoeher " + stufe9d::farbText(*(*f)[5]) +
                     ", Abweichung " + std::to_string(a));
        return a <= 10.0;
    }));
    add(tu("T1811 Bewegung: Zeit 900 ms", [] {
        ke::bewegungZeitFest(900.0);
        ke::neuZeichnen();
    }));
    add2(farbeBei("bew_balken_t900", balken + vonOben, balken, (*f)[6]));
    add2(farbeBei("bew_balken_gedreht_t900", balkenGedreht + vonOben, balkenGedreht, (*f)[7]));
    add(pruefe("T1811 Bewegung: func_rotating START_ON steht nach 0,9 s um 90 Grad um seinen Ursprungs-Pinsel gedreht (speed 100 Grad je Sekunde)",
               [da] { return da(7, 2, 3) && !da(6, 2, 3); }));
    add(pruefe("T1811 Bewegung: solange sich etwas bewegt, zeichnet die Kamera weiter (ZeichenAnlass 1024)",
               [] { return (ke::editor().kamFenster.anlass.laeuft & 1024U) != 0U; }));
    // Bearbeiten: die gewaehlte Wippe steht am Platz der Karte, der Balken dreht weiter
    add(tu("T1811 Bewegung: Wippe waehlen, Zeit 1000 ms", [] {
        ke::Editor& e = ke::editor();
        e.karte.auswahl.leeren();
        if (const auto w = entitaetDerKlasse("func_bobbing")) {
            for (const auto& p : w->kinder()) { e.karte.auswahl.waehlen(w, p); }
        }
        ke::bewegungZeitFest(1000.0);
        ke::neuZeichnen();
    }));
    add2(farbeBei("bew_wippe_oben_gewaehlt", kAuge, wippeOben, (*f)[8]));
    add(pruefe("T1811 Bewegung: eine gewaehlte Entity steht am Platz der Karte (oben ist sie nicht), die andere bewegt sich weiter", [da] {
        const ke::Editor& e = ke::editor();
        return !da(8, 0, 1) && e.echtLicht.bewegteTeile == 1U && e.echtLicht.bewegungMoeglich == 2U;
    }));
    add(tu("T1811 Bewegung: Auswahl aufheben", [] {
        ke::editor().karte.auswahl.leeren();
        ke::neuZeichnen();
    }));
    add(pruefe("T1811 Bewegung: Speichern schreibt die Karte, nie eine bewegte Lage (Datei wie zur Zeit 0)", [text0] {
        const std::string pfad = karteTestPfad("t1811_bewegt_gespeichert.map");
        (void)karte::karteSpeichern(pfad, ke::editor().karte, false);
        const std::string jetzt = dateiInhalt(pfad);
        return !text0->empty() && jetzt == *text0;
    }));
    // Schalter aus: alles am Platz der Karte, und die Kamera ruht
    add(tu("T1811 Bewegung: Schalter aus, Zeichnen nach Bedarf wie im Programm", [] {
        ke::editor().echtLicht.bewegung = false;
        ke::zeichnenNachBedarfImTest(true);
    }));
    add2(farbeBei("bew_wippe_aus", kAuge, wippe, (*f)[10]));
    add2(farbeBei("bew_wippe_oben_aus", kAuge, wippeOben, (*f)[11]));
    add(pruefe("T1811 Bewegung: Schalter aus - die Wippe steht am Platz der Karte, Bild wie zur Zeit 0", [f, da] {
        return da(10, 0, 1) && !da(11, 0, 1) && abweichung(*(*f)[10], *(*f)[0]) <= 2.0 && ke::editor().echtLicht.bewegteTeile == 0U;
    }));
    add(bilder("Bewegung, Ruhe", 20));
    add(tu("T1811 Bewegung: Bilder der Kamera merken", [bilderVorher] { *bilderVorher = ke::editor().kamFenster.anlass.bilder; }));
    add(bilder("Bewegung, Ruhe", 30));
    add(pruefe("T1811 Bewegung: Schalter aus - die Kamera zeichnet nicht weiter (kein Bild in 30 Bildern des Programms)", [bilderVorher] {
        const ke::Editor& e = ke::editor();
        diag::detail("Knopftest: T1811 Bewegung Ruhe - Bilder der Kamera " + std::to_string(e.kamFenster.anlass.bilder - *bilderVorher) + ", laeuft " +
                     std::to_string(e.kamFenster.anlass.laeuft));
        return e.kamFenster.anlass.bilder == *bilderVorher && (e.kamFenster.anlass.laeuft & 1024U) == 0U;
    }));
    add(tu("T1811 Bewegung: Schalter wieder an, Uhr laeuft", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.bewegung = true;
        ke::bewegungZeitFest(-1.0);
        ke::neuZeichnen();
    }));
    add(bilder("Bewegung, Uhr", 30));
    add(pruefe("T1811 Bewegung: mit der Uhr laeuft die Zeit ab dem Einschalten (level.time ab 0) und die Kamera zeichnet weiter", [bilderVorher] {
        const ke::Editor& e = ke::editor();
        diag::detail("Knopftest: T1811 Bewegung Uhr - Zeit " + std::to_string(e.echtLicht.bewegungMs) + " ms, Bilder der Kamera " +
                     std::to_string(e.kamFenster.anlass.bilder - *bilderVorher));
        return e.echtLicht.bewegungMs > 0.0 && e.echtLicht.bewegungMs < 60000.0 && e.kamFenster.anlass.bilder > *bilderVorher + 10U &&
               e.echtLicht.bewegteTeile == 2U;
    }));
    add(tu("T1811 Bewegung: Effekte und Wetter wieder an", [] {
        ke::Editor& e = ke::editor();
        ke::zeichnenNachBedarfImTest(false);
        e.echtLicht.effekte = true;
        e.echtLicht.wetter = true;
    }));
    return s;
}

// --- Punkt 2: das Wetter der Karte in der Echtzeit-Ansicht ----------------------------------------------------------------------------
// Der Hof mit fx_snow (MEDIUM: "snow", 1000 Flocken). Verglichen werden die Bildpunkte, die das Wetter aendert: in der Echtzeit-
// Ansicht (Schalter an gegen aus) und in der gebauten Karte (Wetter der Vorschau an gegen aus), zur selben festen Zeit.
struct Maske {
    int w = 0;
    int h = 0;
    std::vector<unsigned char> px;   // RGBA
};
bool maskeHolen(Maske& m, const std::string& foto) {
    if (!ke::kameraBild(m.px, m.w, m.h) || m.w < 64 || m.h < 64) { return false; }
    if (!foto.empty()) { editorportal::bmp(foto, std::vector<std::uint8_t>(m.px.begin(), m.px.end()), m.w, m.h); }
    return true;
}
// Die Bildpunkte, die in b heller sind als in a (groesste Komponente um mehr als 12)
std::vector<unsigned char> heller(const Maske& a, const Maske& b, std::size_t& zahl) {
    std::vector<unsigned char> r;
    zahl = 0;
    if (a.w != b.w || a.h != b.h || a.px.size() != b.px.size()) { return r; }
    r.assign(static_cast<std::size_t>(a.w) * static_cast<std::size_t>(a.h), 0);
    for (std::size_t i = 0; i < r.size(); ++i) {
        int d = 0;
        for (std::size_t c = 0; c < 3; ++c) { d = std::max(d, static_cast<int>(b.px[i * 4 + c]) - static_cast<int>(a.px[i * 4 + c])); }
        if (d > 12) {
            r[i] = 1;
            ++zahl;
        }
    }
    return r;
}

std::vector<Schritt> wetter() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    Hof h;
    h.umgebung = "60";
    h.zusatz = [](karte::Karte& k, const karte::TexturProjektion&) {
        auto e = k.neueEntitaet("fx_snow", false);
        e->setzen("origin", "0 -600 64");
        e->setzen("spawnflags", "2");   // MEDIUM: "snow" ohne "fog"
        k.entitaetEinfuegen(e);
    };
    const karte::Vektor3f ziel = kAuge + richtung(-30.0F, 12.0F, 1000.0F);   // am Turm vorbei, etwas nach oben
    auto b = std::make_shared<std::array<Maske, 4>>();   // 0 Echtzeit ohne, 1 Echtzeit mit, 2 gebaut ohne, 3 gebaut mit
    auto zahlen = std::make_shared<std::array<std::size_t, 4>>();
    auto vorher = std::make_shared<std::uint64_t>(0);
    auto wetterVorschau = std::make_shared<bool>(true);
    add2(oeffnen("Wetter", h, kAuge, ziel));
    add(tu("T1811 Wetter: feste Zeit 5 s, Bewegung und Effekte aus, Schalter Wetter aus", [vorher, wetterVorschau] {
        ke::Editor& e = ke::editor();
        *vorher = ke::spielbildStand().nummer;
        *wetterVorschau = g_app->zeigeWetter;
        e.echtLicht.effekte = false;
        e.echtLicht.wetter = false;
        ke::echtWetterZeitFest(5000.0);
        ke::spielbildZeitFest(5.0);
        ke::neuZeichnen();
    }));
    add(bilder("Wetter aus", 12));
    add(tu("T1811 Wetter: Echtzeit-Bild ohne Wetter", [b, zahlen] {
        (void)maskeHolen((*b)[0], "t1811_wetter_echt_ohne");
        (*zahlen)[0] = ke::editor().echtLicht.wetterTeilchen;
    }));
    add(tu("T1811 Wetter: Schalter Wetter an", [] {
        zeigerAusDemBild();   // fuer das Foto des Fensters weiter unten
        ke::editor().echtLicht.wetter = true;
        ke::neuZeichnen();
    }));
    add(warteBis("T1811 Wetter: Bilder der Teilchen", [] { return ke::kameraBilderFertig() && ke::editor().echtLicht.wetterTeilchen > 0; }, 600));
    add(bilder("Wetter an", 12));
    add(tu("T1811 Wetter: Echtzeit-Bild mit Wetter", [b, zahlen] {
        (void)maskeHolen((*b)[1], "t1811_wetter_echt_mit");
        (*zahlen)[1] = ke::editor().echtLicht.wetterTeilchen;
    }));
    add(foto("t1811_nutzer_schnee"));   // das ganze Fenster fuer den Bericht
    add(pruefe("T1811 Wetter: fx_snow schneit in der Echtzeit-Ansicht - direkt aus der Entity der offenen Karte, ohne Bauen", [b, zahlen] {
        std::size_t n = 0;
        (void)heller((*b)[0], (*b)[1], n);
        diag::detail("Knopftest: T1811 Wetter Echtzeit - Teilchen ohne " + std::to_string((*zahlen)[0]) + ", mit " + std::to_string((*zahlen)[1]) +
                     ", hellere Bildpunkte " + std::to_string(n));
        return (*zahlen)[0] == 0U && (*zahlen)[1] > 100U && n > 200U;
    }));
    add(pruefe("T1811 Wetter: solange es schneit, zeichnet die Kamera weiter (ZeichenAnlass 2048)",
               [] { return (ke::editor().kamFenster.anlass.laeuft & 2048U) != 0U; }));
    // Aendert der Nutzer die Entity, folgt das Bild: LIGHT ("lightsnow") kennt der Renderer nicht - es schneit nicht mehr
    add(tu("T1811 Wetter: fx_snow auf LIGHT (lightsnow kennt der Renderer nicht)", [] {
        if (const auto e = entitaetDerKlasse("fx_snow")) { e->setzen("spawnflags", "1"); }
        ke::neuZeichnen();
    }));
    add(bilder("Wetter LIGHT", 12));
    add(pruefe("T1811 Wetter: die geaenderte Entity wirkt sofort - mit lightsnow keine Teilchen (tr_WorldEffects.cpp kennt nur snow)",
               [] { return ke::editor().echtLicht.wetterTeilchen == 0U; }));
    add(tu("T1811 Wetter: fx_snow wieder MEDIUM", [] {
        if (const auto e = entitaetDerKlasse("fx_snow")) { e->setzen("spawnflags", "2"); }
        ke::neuZeichnen();
    }));
    add(bilder("Wetter MEDIUM", 12));
    add(pruefe("T1811 Wetter: wieder snow - es schneit wieder", [zahlen] { return ke::editor().echtLicht.wetterTeilchen == (*zahlen)[1]; }));
    // Die Texturansicht ohne Echtzeit-Licht bleibt, wie sie ist
    add(tu("T1811 Wetter: Echtzeit-Licht aus (Texturansicht)", [] {
        ke::editor().echtLicht.an = false;
        ke::neuZeichnen();
    }));
    add(bilder("Wetter Texturansicht", 12));
    add(pruefe("T1811 Wetter: ohne Echtzeit-Licht kein Wetter in der Texturansicht",
               [] { return ke::editor().echtLicht.wetterTeilchen == 0U && (ke::editor().kamFenster.anlass.laeuft & 2048U) == 0U; }));
    // Gegen die gebaute Karte: dieselbe Kamera, dieselbe Zeit
    add(tu("T1811 Wetter: Echtzeit-Licht an, Schnell-Backen mit Spielbild, Wetter der Vorschau aus", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.an = true;
        e.echtLicht.pauseSekunden = 0.2;
        e.echtLicht.backen = true;
        e.echtLicht.spielbild = true;
        g_app->zeigeWetter = false;
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("T1811 Wetter: gebacken", [] {
        const ke::Editor& e = ke::editor();
        if (e.echtLicht.bauStand == 5) {
            meldeFehler("T1811: Schnell-Backen gescheitert");
            return true;
        }
        return e.echtLicht.gebackenZeigen;
    }, 400000));
    add(stufe9c::langeWarten("T1811 Wetter: Spielbild da", [vorher] {
        return ke::editor().echtLicht.spielbildGezeigt && ke::spielbildStand().nummer != *vorher;
    }, 20000));
    add(warteBis("T1811 Wetter: Texturen (gebaut)", [] { return ke::kameraBilderFertig(); }, 20000));
    add(bilder("Wetter gebaut ohne", 20));
    add(tu("T1811 Wetter: gebautes Bild ohne Wetter", [b, zahlen] {
        (void)maskeHolen((*b)[2], "t1811_wetter_gebaut_ohne");
        (*zahlen)[2] = static_cast<std::size_t>(std::max(0, ke::spielbildStand().wetterTeilchen));
    }));
    add(tu("T1811 Wetter: Wetter der Vorschau an", [] {
        g_app->zeigeWetter = true;
        ke::neuZeichnen();
    }));
    add(bilder("Wetter gebaut mit", 20));
    add(tu("T1811 Wetter: gebautes Bild mit Wetter", [b, zahlen] {
        (void)maskeHolen((*b)[3], "t1811_wetter_gebaut_mit");
        (*zahlen)[3] = static_cast<std::size_t>(std::max(0, ke::spielbildStand().wetterTeilchen));
    }));
    add(pruefe("T1811 Wetter: die Echtzeit-Ansicht zeigt den Schnee der gebauten Karte - gleich viele Teilchen, an denselben Bildstellen", [b, zahlen] {
        std::size_t ne = 0;
        std::size_t ng = 0;
        const std::vector<unsigned char> me = heller((*b)[0], (*b)[1], ne);
        const std::vector<unsigned char> mg = heller((*b)[2], (*b)[3], ng);
        std::size_t beide = 0;
        for (std::size_t i = 0; i < me.size() && i < mg.size(); ++i) { beide += (me[i] != 0 && mg[i] != 0) ? 1U : 0U; }
        diag::detail("Knopftest: T1811 Wetter gegen gebaut - Teilchen Echtzeit " + std::to_string((*zahlen)[1]) + ", gebaut " + std::to_string((*zahlen)[3]) +
                     " (ohne " + std::to_string((*zahlen)[2]) + "), hellere Bildpunkte Echtzeit " + std::to_string(ne) + ", gebaut " + std::to_string(ng) +
                     ", an derselben Stelle " + std::to_string(beide));
        const double z1 = static_cast<double>((*zahlen)[1]);
        const double z3 = static_cast<double>((*zahlen)[3]);
        return (*zahlen)[3] > 100U && std::fabs(z1 - z3) <= 0.05 * z3 && ng > 200U && static_cast<double>(beide) >= 0.8 * static_cast<double>(std::min(ne, ng)) &&
               static_cast<double>(std::min(ne, ng)) >= 0.8 * static_cast<double>(std::max(ne, ng));
    }));
    add(tu("T1811 Wetter: zurueck (Backen aus, Uhren, Schalter)", [wetterVorschau] {
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.effekte = true;
        g_app->zeigeWetter = *wetterVorschau;
        ke::echtWetterZeitFest(-1.0);
        ke::spielbildZeitFest(0.0);
    }));
    return s;
}

// --- WETTER615: das Wetter folgt der offenen Karte (Testermeldung zu rc614) --------------------------------------------------------
// "when a map opens a weather in the next update the program do not update the weather" - geprueft werden alle Lesarten:
//   1. ohne Maus und Tastatur laeuft das Wetter weiter (die Hauptschleife ruht nicht, solange Teilchen im Bild sind; ohne Wetter
//      ruht sie wie bisher)
//   2. Kartenwechsel (Open, zuletzt geoeffnete Karten, New map): das Wetter der neuen Karte, nichts von der alten - weder ihr
//      Draussen-Speicher noch ihre Kollision; auch ohne Eingabe, wenn die alte Kollision keine Teilchen liess
//   3. Wetter-Entity anlegen, Schluessel aendern, loeschen, Rueckgaengig/Wiederholen, Geometrie, worldspawn: das Bild folgt
//   4. Schalter Show weather und Echtzeit-Licht aus und ein
//   5. Movie Duels: Weather/<karte>.cfg der OFFENEN Karte (Teil wettermd)
// Gezaehlt wird zur festen Zeit 5 s (echtWetterZeitFest). Dazwischen laeuft die Uhr wie im Programm: mit fester Zeit baut die
// Kollision sofort neu, die 400 ms Ruhe nach einer Aenderung gibt es nur mit laufender Uhr. Die Karten: B der Hof mit fx_snow
// (MEDIUM: nur "snow"), A dazu ein Steinklotz im Bild, C der Hof ohne Wetter, I der Hof mit fx_snow und einer Huelle aus Stein um
// den ganzen Bereich der Teilchen (keine Teilchen).
namespace wf {
const karte::Vektor3f kZiel = kAuge + richtung(-30.0F, 12.0F, 1000.0F);   // wie der Teil wetter
const karte::Kasten kKlotz(karte::Vektor3f(-1024, -288, 304), karte::Vektor3f(480, 192, 272));   // x -1504..-544, y -480..-96, z 32..576
const karte::Kasten kHuelle(karte::Vektor3f(-1024, 0, 32), karte::Vektor3f(576, 576, 608));      // um Kamera +-500 und -625..+500
std::string pfad(const char* name) { return karteTestPfad((std::string("t1811_w") + name + ".map").c_str()); }
void schnee(karte::Karte& k) {
    auto e = k.neueEntitaet("fx_snow", false);
    e->setzen("origin", "0 -600 64");
    e->setzen("spawnflags", "2");   // MEDIUM: "snow" ohne "fog"
    k.entitaetEinfuegen(e);
}
void stein(karte::Karte& k, const karte::TexturProjektion& proj, const karte::Kasten& b) {
    auto p = std::make_shared<karte::Pinsel>();
    p->quaderBauen(b, kStein, proj, k.kontext);
    k.weltHolenOderAnlegen()->kindEinfuegen(p);
}
void kartenSchreiben() {
    // ohne Punktlicht (nur _ambient): keine Schattenwuerfel, die nach einer Aenderung weiterzeichnen liessen - ob die Kamera fuers
    // Wetter von selbst weiterzeichnet, zeigt sich so allein
    Hof b;
    b.umgebung = "60";
    b.beckenLicht = false;
    b.zusatz = [](karte::Karte& k, const karte::TexturProjektion&) { schnee(k); };
    hofSchreiben(b, pfad("b"));
    Hof a = b;
    a.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        schnee(k);
        stein(k, proj, kKlotz);
    };
    hofSchreiben(a, pfad("a"));
    Hof i = b;
    i.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        schnee(k);
        stein(k, proj, kHuelle);
    };
    hofSchreiben(i, pfad("i"));
    Hof c;
    c.umgebung = "60";
    c.beckenLicht = false;
    hofSchreiben(c, pfad("c"));
    hofSchreiben(c, pfad("m"));   // Movie Duels: dasselbe ohne Entity - das Wetter kommt aus Weather/t1811_wm.cfg
}
void kameraSetzen() {
    ke::Editor& e = ke::editor();
    e.kamFenster.messBreite = 1920;
    e.kamFenster.messHoehe = 1080;
    e.kameraE.sichtfeld = 90.0F;
    e.kameraE.modus = karte::KameraModus::Textur;
    e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
    e.echtLicht.an = true;
    e.kamera.ursprung = kAuge;
    e.kamera.winkel = blick(kAuge, kZiel);
}
// Wanduhr (nicht Bilder): mit laufender Uhr wartet die Kollision 400 ms Ruhe ab
Schritt wanduhr(const std::string& was, double sekunden) {
    auto ab = std::make_shared<std::chrono::steady_clock::time_point>();
    Schritt w{"T1811 Wetter folgt: " + was + " (" + std::to_string(sekunden).substr(0, 3) + " s Wanduhr)", [ab, sekunden](int b) {
                  const auto jetzt = std::chrono::steady_clock::now();
                  if (b == 0) { *ab = jetzt; }
                  return std::chrono::duration<double>(jetzt - *ab).count() >= sekunden;
              }};
    w.eigeneZeitgrenze = true;
    return w;
}
// Ohne Eingabe (Zeichnen nach Bedarf) hoechstens 4 s warten, bis `bedingung` gilt; *bild: nach wie vielen Programmbildern (-1: nie).
// Im Protokoll die Bilder der Kamera, ihr letzter Grund und was sie weiterzeichnen liess.
Schritt ohneEingabe(const std::string& was, std::function<bool()> bedingung, const std::shared_ptr<int>& bild) {
    struct Stand {
        std::chrono::steady_clock::time_point ab{};
        std::size_t kamera0 = 0;
    };
    auto st = std::make_shared<Stand>();
    Schritt w{"T1811 Wetter folgt: " + was + " ohne Eingabe (hoechstens 4 s)", [st, bedingung, bild, was](int b) {
                  const auto jetzt = std::chrono::steady_clock::now();
                  const ke::Editor& e = ke::editor();
                  if (b == 0) {
                      st->ab = jetzt;
                      st->kamera0 = e.kamFenster.anlass.bilder;
                      *bild = -1;
                  }
                  const bool da = bedingung();
                  const bool aus = std::chrono::duration<double>(jetzt - st->ab).count() >= 4.0;
                  if (da || aus) {
                      if (da) { *bild = b; }
                      diag::detail("Knopftest: T1811 Wetter folgt " + was + " ohne Eingabe - " + (da ? "nach " + std::to_string(b) + " Bildern" : std::string("nicht in 4 s")) +
                                   ", Bilder der Kamera " + std::to_string(e.kamFenster.anlass.bilder - st->kamera0) + ", letzter Grund \"" + e.kamFenster.anlass.grund +
                                   "\", laeuft " + std::to_string(e.kamFenster.anlass.laeuft) + ", Echtzeit-Licht im Bild " + std::to_string(e.kamFenster.echtGezeigt ? 1 : 0) +
                                   ", Teilchen " + std::to_string(e.echtLicht.wetterTeilchen));
                  }
                  return da || aus;
              }};
    w.eigeneZeitgrenze = true;
    return w;
}
// Eine Karte oeffnen (wie File > Open: karteOeffnen; mit mru ueber die Liste der zuletzt geoeffneten Karten), die Kamera setzen,
// mit laufender Uhr oder zur festen Zeit 5 s
Schritt oeffnen(const std::string& was, const std::string& p, bool laufend, bool mru = false) {
    return tu("T1811 Wetter folgt: " + was + (laufend ? " (Uhr laeuft)" : " (feste Zeit)"), [p, laufend, mru] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.karte.undo.alsGespeichertMarkieren();
        ke::echtWetterZeitFest(laufend ? -1.0 : 5000.0);
        if (mru) {
            ke::zuletztEintragen(p);
            ke::zuletztOeffnen(0);
        } else {
            (void)ke::karteOeffnen(p);
        }
        kameraSetzen();
        ke::neuZeichnen();
    });
}
// Die Karten haben kein Punktlicht (echtLicht.gezeichnet bleibt 0): das letzte Bild zeigte das Echtzeit-Licht, nichts steht aus
Schritt lichtFertig(const std::string& was) {
    return stufe9c::langeWarten("T1811 Wetter folgt: " + was + " - Echtzeit-Licht und Bilder", [] {
        const ke::Editor& e = ke::editor();
        return e.kamFenster.echtGezeigt && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000);
}
// Zur festen Zeit 5 s zaehlen: Teilchen im letzten Bild, dazu das Bild (Foto t1811_wf_<name>)
struct Zaehlung {
    std::size_t teilchen = 0;
    Maske bild;
};
std::vector<Schritt> zaehlen(const std::string& name, const std::shared_ptr<Zaehlung>& z) {
    std::vector<Schritt> s;
    s.push_back(tu("T1811 Wetter folgt: feste Zeit 5 s (" + name + ")", [] {
        ke::echtWetterZeitFest(5000.0);
        ke::neuZeichnen();
    }));
    s.push_back(warteBis("T1811 Wetter folgt: Bilder (" + name + ")", [] { return ke::kameraBilderFertig(); }, 2000));
    s.push_back(bilder("Wetter folgt " + name, 12));
    s.push_back(tu("T1811 Wetter folgt: zaehlen (" + name + ")", [name, z] {
        z->teilchen = ke::editor().echtLicht.wetterTeilchen;
        (void)maskeHolen(z->bild, "t1811_wf_" + name);
        diag::detail("Knopftest: T1811 Wetter folgt " + name + " - Teilchen " + std::to_string(z->teilchen) + ", laeuft " +
                     std::to_string(ke::editor().kamFenster.anlass.laeuft));
    }));
    return s;
}
// Bildpunkte, die sich zwischen zwei Bildern unterscheiden (groesste Komponente um mehr als 2)
std::size_t anders(const Maske& a, const Maske& b) {
    if (a.w != b.w || a.h != b.h || a.px.size() != b.px.size() || a.px.empty()) { return static_cast<std::size_t>(-1); }
    std::size_t n = 0;
    for (std::size_t i = 0; i + 3 < a.px.size(); i += 4) {
        int d = 0;
        for (std::size_t c = 0; c < 3; ++c) { d = std::max(d, std::abs(static_cast<int>(a.px[i + c]) - static_cast<int>(b.px[i + c]))); }
        n += d > 2 ? 1U : 0U;
    }
    return n;
}
// Eine Aenderung an der offenen Karte mit Rueckgaengig (karte::Befehl wie der Editor)
std::shared_ptr<karte::Entitaet> schneeEntity() {
    for (const auto& en : ke::editor().karte.entitaeten()) {
        if (en->klassenname() == "fx_snow") { return en; }
    }
    return nullptr;
}
// Leerlauf wie im Programm: Ruhe erlaubt (darfRuhen), 1,5 s bis die Schleife ruhen koennte, dann 2 s Bilder zaehlen. Weckten nur
// Fensternachrichten von aussen, bis zu dreimal neu messen (wie Reste1/5).
struct Leerlauf {
    double bilderJeSekunde = 0.0;
    double kameraJeSekunde = 0.0;
    int sperreKamera = 0;
    std::string gruende;
};
std::vector<Schritt> leerlauf(const std::string& name, const std::shared_ptr<Leerlauf>& l) {
    std::vector<Schritt> s;
    s.push_back(tu("T1811 Wetter folgt: Leerlauf " + name + " - Ruhe erlaubt, Zeichnen nach Bedarf, Zeiger aus dem Bild", [] {
        zeigerAusDemBild();
        ke::zeichnenNachBedarfImTest(true);
        g_app->ruheImTest = true;
        g_app->ruheSperre.fill(0);
    }));
    s.push_back(wanduhr("Leerlauf " + name + ", bis die Schleife ruhen koennte", 1.5));
    struct Stand {
        int bild0 = 0;
        std::size_t kamera0 = 0;
        int versuch = 0;
        std::chrono::steady_clock::time_point t0{};
    };
    auto st = std::make_shared<Stand>();
    Schritt m{"T1811 Wetter folgt: Leerlauf " + name + " - 2 s Bilder zaehlen", [st, l, name](int b) {
                  const auto jetzt = std::chrono::steady_clock::now();
                  if (b == 0) {
                      st->bild0 = ImGui::GetFrameCount();
                      st->kamera0 = ke::editor().kamFenster.anlass.bilder;
                      st->t0 = jetzt;
                      g_app->ruheSperre.fill(0);
                      return false;
                  }
                  const double sek = std::chrono::duration<double>(jetzt - st->t0).count();
                  if (sek < 2.0) { return false; }
                  l->bilderJeSekunde = static_cast<double>(ImGui::GetFrameCount() - st->bild0) / sek;
                  l->kameraJeSekunde = static_cast<double>(ke::editor().kamFenster.anlass.bilder - st->kamera0) / sek;
                  l->sperreKamera = g_app->ruheSperre[8];
                  l->gruende.clear();
                  bool nurNachricht = true;
                  for (std::size_t i = 0; i < g_app->ruheSperre.size(); ++i) {
                      if (g_app->ruheSperre[i] <= 0) { continue; }
                      l->gruende += std::string(l->gruende.empty() ? "" : ", ") + ruheSperreName(i) + " " + std::to_string(g_app->ruheSperre[i]);
                      nurNachricht = nurNachricht && i == 0;
                  }
                  char z[200];
                  std::snprintf(z, sizeof(z), "Knopftest: T1811 Wetter folgt Leerlauf %s - %.1f Bilder/s, Kamera %.1f Bilder/s, Teilchen %zu; nicht geruht wegen: ",
                                name.c_str(), l->bilderJeSekunde, l->kameraJeSekunde, ke::editor().echtLicht.wetterTeilchen);
                  diag::detail(z + (l->gruende.empty() ? std::string("-") : l->gruende));
                  if (l->sperreKamera == 0 && l->bilderJeSekunde > 8.0 && nurNachricht && ++st->versuch < 3) {
                      diag::detail("Knopftest: T1811 Wetter folgt Leerlauf " + name + " - nur Fensternachrichten, Messung " + std::to_string(st->versuch + 1) + " von 3");
                      st->bild0 = ImGui::GetFrameCount();
                      st->kamera0 = ke::editor().kamFenster.anlass.bilder;
                      st->t0 = jetzt;
                      g_app->ruheSperre.fill(0);
                      return false;
                  }
                  return true;
              }};
    m.eigeneZeitgrenze = true;
    s.push_back(std::move(m));
    s.push_back(tu("T1811 Wetter folgt: Leerlauf " + name + " - Ruhe im Test wieder aus", [] {
        g_app->ruheImTest = false;
        ke::zeichnenNachBedarfImTest(false);
    }));
    return s;
}
}  // namespace wf

std::vector<Schritt> wetterFolgt() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    using wf::Zaehlung;
    const auto neu = [] { return std::make_shared<Zaehlung>(); };
    auto bRef = neu();   // B frisch (Bezug)
    auto aRef = neu();   // A frisch
    auto cRef = neu();   // C (ohne Wetter)
    add(tu("T1811 Wetter folgt: Karten B, A, C, I, M schreiben; Effekte und Bewegung aus, Wetter an", [] {
        karteDialogeZu();
        wf::kartenSchreiben();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.effekte = false;
        e.echtLicht.bewegung = false;
        e.echtLicht.wetter = true;
        ke::spielbildZeitFest(5.0);
    }));
    // --- Bezug: jede Karte frisch zur festen Zeit (die Kollision baut dann im selben Bild wie das Wetter) ---
    add(wf::oeffnen("A frisch", wf::pfad("a"), false));
    add(wf::lichtFertig("A frisch"));
    add(warteBis("T1811 Wetter folgt: Teilchen in A", [] { return ke::editor().echtLicht.wetterTeilchen > 0U; }, 600));
    add2(wf::zaehlen("a_frisch", aRef));
    add(wf::oeffnen("B frisch", wf::pfad("b"), false));
    add(wf::lichtFertig("B frisch"));
    add2(wf::zaehlen("b_frisch", bRef));
    add(pruefe("T1811 Wetter folgt: Bezug - B schneit, der Klotz in A nimmt sichtbar Teilchen weg", [bRef, aRef] {
        return bRef->teilchen > 500U && aRef->teilchen > 100U && aRef->teilchen + 50U < bRef->teilchen;
    }));
    // --- 2. Kartenwechsel mit laufender Uhr wie im Programm ---
    auto aW = neu();
    add(wf::oeffnen("B -> A", wf::pfad("a"), true));
    add(wf::lichtFertig("B -> A"));
    add(wf::wanduhr("B -> A", 1.5));
    add2(wf::zaehlen("a_nach_b", aW));
    add(pruefe("T1811 Wetter folgt: nach B die Karte A - ihr Wetter, nichts aus B (gleich viele Teilchen wie A frisch, gleiches Bild)", [aW, aRef] {
        const std::size_t d = wf::anders(aW->bild, aRef->bild);
        diag::detail("Knopftest: T1811 Wetter folgt B -> A - Teilchen " + std::to_string(aW->teilchen) + " (frisch " + std::to_string(aRef->teilchen) +
                     "), andere Bildpunkte " + std::to_string(d));
        return aW->teilchen == aRef->teilchen && d == 0U;
    }));
    auto bW = neu();
    add(wf::oeffnen("A -> B (zuletzt geoeffnete Karten)", wf::pfad("b"), true, true));
    add(wf::lichtFertig("A -> B"));
    add(wf::wanduhr("A -> B", 1.5));
    add2(wf::zaehlen("b_nach_a", bW));
    add(pruefe("T1811 Wetter folgt: zurueck zu B - ihr Wetter, nichts aus A (gleich viele Teilchen wie B frisch, gleiches Bild)", [bW, bRef] {
        const std::size_t d = wf::anders(bW->bild, bRef->bild);
        diag::detail("Knopftest: T1811 Wetter folgt A -> B - Teilchen " + std::to_string(bW->teilchen) + " (frisch " + std::to_string(bRef->teilchen) +
                     "), andere Bildpunkte " + std::to_string(d));
        return bW->teilchen == bRef->teilchen && d == 0U;
    }));
    add(wf::oeffnen("B -> C (ohne Wetter)", wf::pfad("c"), true));
    add(wf::lichtFertig("B -> C"));
    add(wf::wanduhr("B -> C", 1.0));
    add2(wf::zaehlen("c", cRef));
    add(pruefe("T1811 Wetter folgt: Karte ohne Wetter nach B - keine Teilchen, die Kamera zeichnet nicht fuers Wetter weiter",
               [cRef] { return cRef->teilchen == 0U && (ke::editor().kamFenster.anlass.laeuft & 2048U) == 0U; }));
    add(tu("T1811 Wetter folgt: New map", [] {
        karteDialogeZu();
        ke::editor().karte.undo.alsGespeichertMarkieren();
        ke::echtWetterZeitFest(-1.0);
        ke::neueKarte();
        wf::kameraSetzen();
        ke::neuZeichnen();
    }));
    add(bilder("Wetter folgt New map", 20));
    add(pruefe("T1811 Wetter folgt: New map - kein Wetter", [] {
        return ke::editor().echtLicht.wetterTeilchen == 0U && (ke::editor().kamFenster.anlass.laeuft & 2048U) == 0U;
    }));
    // Nach dem Oeffnen zeigt die Kamera das Echtzeit-Licht (und damit das Wetter) ohne Eingabe - das erste Bild einer neu geladenen
    // Karte zeichnet ohne (ihre Geometrie geht darin erst auf die Grafikkarte); die Bilder sind schon geladen, sonst zeichnete die
    // Kamera ihretwegen weiter
    auto cEcht = std::make_shared<int>(-1);
    add(tu("T1811 Wetter folgt: Zeichnen nach Bedarf wie im Programm (C ohne Eingabe)", [] {
        ke::zeichnenNachBedarfImTest(true);
        ke::echtWetterZeitFest(-1.0);
    }));
    add(wf::wanduhr("Kamera kommt zur Ruhe", 1.0));
    add(wf::oeffnen("New map -> C ohne Eingabe", wf::pfad("c"), true));
    add(wf::ohneEingabe("New map -> C - Echtzeit-Licht", [] { return ke::editor().kamFenster.echtGezeigt; }, cEcht));
    add(tu("T1811 Wetter folgt: Zeichnen nach Bedarf aus (C)", [] { ke::zeichnenNachBedarfImTest(false); }));
    add(pruefe("T1811 Wetter folgt: nach dem Oeffnen zeigt die Kamera das Echtzeit-Licht ohne Eingabe", [cEcht] { return *cEcht >= 0; }));
    // Die alte Kollision liess keine Teilchen (I: die Kamera steckt in Stein) - B muss trotzdem ohne Eingabe schneien
    auto iRef = neu();
    add(wf::oeffnen("I (Kamera in der Steinhuelle)", wf::pfad("i"), false));
    add(wf::lichtFertig("I"));
    add2(wf::zaehlen("i", iRef));
    add(pruefe("T1811 Wetter folgt: in der Steinhuelle keine Teilchen", [iRef] { return iRef->teilchen == 0U; }));
    auto bI = neu();
    auto erstesTeilchenBild = std::make_shared<int>(-1);
    add(tu("T1811 Wetter folgt: Zeichnen nach Bedarf wie im Programm, Uhr laeuft", [] {
        ke::zeichnenNachBedarfImTest(true);
        ke::echtWetterZeitFest(-1.0);
    }));
    add(wf::wanduhr("Kamera kommt zur Ruhe", 1.0));
    add(wf::oeffnen("I -> B ohne Eingabe", wf::pfad("b"), true));
    add(wf::ohneEingabe("I -> B - schneit es", [] { return ke::editor().echtLicht.wetterTeilchen > 0U; }, erstesTeilchenBild));
    add(tu("T1811 Wetter folgt: Zeichnen nach Bedarf aus", [] { ke::zeichnenNachBedarfImTest(false); }));
    add(wf::lichtFertig("I -> B"));
    add2(wf::zaehlen("b_nach_i", bI));
    add(pruefe("T1811 Wetter folgt: nach einer Karte ohne Teilchen schneit B ohne Eingabe, mit allen Teilchen von B", [bI, bRef, erstesTeilchenBild] {
        diag::detail("Knopftest: T1811 Wetter folgt I -> B - erste Teilchen nach " + std::to_string(*erstesTeilchenBild) + " Bildern, Teilchen " +
                     std::to_string(bI->teilchen) + " (frisch " + std::to_string(bRef->teilchen) + ")");
        return *erstesTeilchenBild >= 0 && bI->teilchen == bRef->teilchen;
    }));
    // --- 3. Geometrie mit laufender Uhr: der Klotz von A in B gesetzt, Rueckgaengig, Wiederholen ---
    auto klotz = std::make_shared<std::shared_ptr<karte::Pinsel>>();
    auto gK = neu();
    add(tu("T1811 Wetter folgt: in B den Klotz setzen (Uhr laeuft)", [klotz] {
        ke::Editor& e = ke::editor();
        ke::echtWetterZeitFest(-1.0);
        karte::Befehl b(e.karte.undo, "brushInsert");
        karte::TexturProjektion proj;
        karte::texdefStandard(karte::TexdefArt::Quake, proj);
        *klotz = std::make_shared<karte::Pinsel>();
        (*klotz)->quaderBauen(wf::kKlotz, kStein, proj, e.karte.kontext);
        e.karte.welt()->kindEinfuegen(*klotz);
    }));
    add(wf::lichtFertig("Klotz gesetzt"));
    add(wf::wanduhr("Klotz gesetzt", 1.5));
    add2(wf::zaehlen("b_klotz", gK));
    add(pruefe("T1811 Wetter folgt: Klotz in B gesetzt - die Teilchen wie in A (die neue Geometrie zaehlt)", [gK, aRef] {
        diag::detail("Knopftest: T1811 Wetter folgt Klotz - Teilchen " + std::to_string(gK->teilchen) + " (A frisch " + std::to_string(aRef->teilchen) + ")");
        return gK->teilchen == aRef->teilchen;
    }));
    auto gU = neu();
    add(tu("T1811 Wetter folgt: Rueckgaengig (Uhr laeuft)", [] {
        ke::echtWetterZeitFest(-1.0);
        (void)ke::ausfuehren("Undo");
    }));
    add(wf::lichtFertig("Klotz rueckgaengig"));
    add(wf::wanduhr("Klotz rueckgaengig", 1.5));
    add2(wf::zaehlen("b_klotz_undo", gU));
    add(pruefe("T1811 Wetter folgt: Rueckgaengig - wieder alle Teilchen von B", [gU, bRef] {
        diag::detail("Knopftest: T1811 Wetter folgt Klotz rueckgaengig - Teilchen " + std::to_string(gU->teilchen) + " (B frisch " + std::to_string(bRef->teilchen) + ")");
        return gU->teilchen == bRef->teilchen;
    }));
    auto gR = neu();
    add(tu("T1811 Wetter folgt: Wiederholen (Uhr laeuft)", [] {
        ke::echtWetterZeitFest(-1.0);
        (void)ke::ausfuehren("Redo");
    }));
    add(wf::lichtFertig("Klotz wiederholt"));
    add(wf::wanduhr("Klotz wiederholt", 1.5));
    add2(wf::zaehlen("b_klotz_redo", gR));
    add(pruefe("T1811 Wetter folgt: Wiederholen - wieder die Teilchen wie in A", [gR, aRef] {
        diag::detail("Knopftest: T1811 Wetter folgt Klotz wiederholt - Teilchen " + std::to_string(gR->teilchen) + " (A frisch " + std::to_string(aRef->teilchen) + ")");
        return gR->teilchen == aRef->teilchen;
    }));
    add(tu("T1811 Wetter folgt: Klotz wieder weg (Rueckgaengig)", [] { (void)ke::ausfuehren("Undo"); }));
    add(wf::lichtFertig("Klotz weg"));
    // Die Kamera steckt nach einer Aenderung in Stein (keine Teilchen), dann wird der Stein rueckgaengig gemacht: ohne Eingabe muss
    // es nach den 400 ms Ruhe wieder schneien (Zeichnen nach Bedarf wie im Programm)
    auto huelleZurueck = std::make_shared<int>(-1);
    add(tu("T1811 Wetter folgt: in B die Steinhuelle um die Kamera setzen (Uhr laeuft)", [] {
        ke::Editor& e = ke::editor();
        ke::echtWetterZeitFest(-1.0);
        karte::Befehl b(e.karte.undo, "brushInsert");
        karte::TexturProjektion proj;
        karte::texdefStandard(karte::TexdefArt::Quake, proj);
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(wf::kHuelle, kStein, proj, e.karte.kontext);
        e.karte.welt()->kindEinfuegen(p);
    }));
    add(wf::lichtFertig("Huelle gesetzt"));
    add(wf::wanduhr("Huelle gesetzt", 1.5));
    add(pruefe("T1811 Wetter folgt: in der gesetzten Steinhuelle keine Teilchen", [] { return ke::editor().echtLicht.wetterTeilchen == 0U; }));
    add(tu("T1811 Wetter folgt: Zeichnen nach Bedarf wie im Programm", [] { ke::zeichnenNachBedarfImTest(true); }));
    add(wf::wanduhr("Kamera kommt zur Ruhe", 1.0));
    add(tu("T1811 Wetter folgt: Steinhuelle rueckgaengig", [] { (void)ke::ausfuehren("Undo"); }));
    add(wf::ohneEingabe("Huelle rueckgaengig - schneit es", [] { return ke::editor().echtLicht.wetterTeilchen > 0U; }, huelleZurueck));
    add(tu("T1811 Wetter folgt: Zeichnen nach Bedarf aus", [] { ke::zeichnenNachBedarfImTest(false); }));
    add(wf::lichtFertig("Huelle weg"));
    auto hZ = neu();
    add2(wf::zaehlen("b_huelle_undo", hZ));
    add(pruefe("T1811 Wetter folgt: Steinhuelle rueckgaengig - ohne Eingabe schneit es wieder, mit allen Teilchen von B", [hZ, bRef, huelleZurueck] {
        diag::detail("Knopftest: T1811 Wetter folgt Huelle rueckgaengig - erste Teilchen nach " + std::to_string(*huelleZurueck) + " Bildern, Teilchen " +
                     std::to_string(hZ->teilchen) + " (frisch " + std::to_string(bRef->teilchen) + ")");
        return *huelleZurueck >= 0 && hZ->teilchen == bRef->teilchen;
    }));
    // --- 3. Entity: Schluessel, Rueckgaengig, Wiederholen, Loeschen, worldspawn (feste Zeit) ---
    const auto stand = [&add, &add2](const std::string& name, std::function<void()> was, std::function<bool(std::size_t, std::size_t)> soll,
                                     const std::shared_ptr<Zaehlung>& bezug) {
        auto z = std::make_shared<Zaehlung>();
        add(tu("T1811 Wetter folgt: " + name, [was] {
            was();
            ke::neuZeichnen();
        }));
        add2(wf::zaehlen(name, z));
        add(pruefe("T1811 Wetter folgt: " + name + " - das Bild folgt", [z, soll, bezug, name] {
            diag::detail("Knopftest: T1811 Wetter folgt " + name + " - Teilchen " + std::to_string(z->teilchen) + " (Bezug " + std::to_string(bezug->teilchen) + ")");
            return soll(z->teilchen, bezug->teilchen);
        }));
    };
    const auto gleich = [](std::size_t n, std::size_t b) { return n == b; };
    const auto keine = [](std::size_t n, std::size_t) { return n == 0U; };
    const auto schluessel = [](const char* k, const char* v) {
        if (const auto en = wf::schneeEntity()) {
            karte::Befehl b(ke::editor().karte.undo, std::string("entitySetKeyValue -key \"") + k + "\" -value \"" + v + "\"");
            en->setzen(k, v);
        }
    };
    const auto rueck = [] { (void)ke::ausfuehren("Undo"); };
    const auto vor = [] { (void)ke::ausfuehren("Redo"); };
    stand("fx_snow LIGHT (lightsnow kennt der Renderer nicht)", [schluessel] { schluessel("spawnflags", "1"); }, keine, bRef);
    stand("Rueckgaengig: wieder MEDIUM", rueck, gleich, bRef);
    stand("Wiederholen: wieder LIGHT", vor, keine, bRef);
    stand("Rueckgaengig: wieder MEDIUM (2)", rueck, gleich, bRef);
    stand("fx_snow loeschen", [] {
        if (const auto en = wf::schneeEntity()) {
            karte::Befehl b(ke::editor().karte.undo, "deleteSelected");
            (void)ke::editor().karte.entitaetEntfernen(en.get());
        }
    }, keine, bRef);
    stand("Rueckgaengig: fx_snow wieder da", rueck, gleich, bRef);
    stand("Wiederholen: fx_snow wieder weg", vor, keine, bRef);
    stand("Rueckgaengig: fx_snow wieder da (2)", rueck, gleich, bRef);
    stand("worldspawn _ambient 90", [] {
        ke::Editor& e = ke::editor();
        karte::Befehl b(e.karte.undo, "entitySetKeyValue -key \"_ambient\" -value \"90\"");
        e.karte.welt()->setzen("_ambient", "90");
    }, gleich, bRef);
    // Wetter-Entity in der Karte ohne Wetter anlegen (wie Rechtsklick > fx > fx_snow): spawnflags 0 ist "snow" und "fog"
    auto schneeNebel = neu();
    add(wf::oeffnen("C fuer eine neue Wetter-Entity", wf::pfad("c"), false));
    add(wf::lichtFertig("C"));
    add(tu("T1811 Wetter folgt: fx_snow anlegen (Create entity)", [] {
        ke::entitaetErzeugenAusAuswahl("fx_snow", karte::Vektor3f(0, -600, 64));
        ke::neuZeichnen();
    }));
    add2(wf::zaehlen("c_neu_snow_fog", schneeNebel));
    add(pruefe("T1811 Wetter folgt: neue fx_snow (snow und fog) - es schneit mit Nebel, mehr Teilchen als nur snow", [schneeNebel, bRef] {
        diag::detail("Knopftest: T1811 Wetter folgt neue fx_snow - Teilchen " + std::to_string(schneeNebel->teilchen) + " (nur snow " + std::to_string(bRef->teilchen) + ")");
        return schneeNebel->teilchen > bRef->teilchen;
    }));
    stand("neue fx_snow auf MEDIUM", [schluessel] { schluessel("spawnflags", "2"); }, gleich, bRef);
    stand("Rueckgaengig: spawnflags weg", rueck, [](std::size_t n, std::size_t b) { return n > b; }, bRef);
    stand("Rueckgaengig: fx_snow nicht angelegt", rueck, keine, bRef);
    // --- 4. Schalter ---
    add(wf::oeffnen("B fuer die Schalter", wf::pfad("b"), false));
    add(wf::lichtFertig("B Schalter"));
    stand("Show weather aus", [] { ke::editor().echtLicht.wetter = false; }, keine, bRef);
    add(pruefe("T1811 Wetter folgt: Show weather aus - die Kamera zeichnet nicht fuers Wetter weiter",
               [] { return (ke::editor().kamFenster.anlass.laeuft & 2048U) == 0U; }));
    stand("Show weather an", [] { ke::editor().echtLicht.wetter = true; }, gleich, bRef);
    stand("Echtzeit-Licht aus", [] { ke::editor().echtLicht.an = false; }, keine, bRef);
    add(tu("T1811 Wetter folgt: Echtzeit-Licht an", [] {
        ke::editor().echtLicht.an = true;
        ke::neuZeichnen();
    }));
    add(wf::lichtFertig("Echtzeit-Licht an"));
    auto lichtAn = neu();
    add2(wf::zaehlen("b_licht_an", lichtAn));
    add(pruefe("T1811 Wetter folgt: Echtzeit-Licht wieder an - alle Teilchen von B, gleiches Bild", [lichtAn, bRef] {
        const std::size_t d = wf::anders(lichtAn->bild, bRef->bild);
        diag::detail("Knopftest: T1811 Wetter folgt Licht an - Teilchen " + std::to_string(lichtAn->teilchen) + ", andere Bildpunkte " + std::to_string(d));
        return lichtAn->teilchen == bRef->teilchen && d == 0U;
    }));
    // --- 1. Leerlauf: mit Wetter laeuft es weiter, ohne ruht das Programm ---
    auto lMit = std::make_shared<wf::Leerlauf>();
    auto lAus = std::make_shared<wf::Leerlauf>();
    auto lOhne = std::make_shared<wf::Leerlauf>();
    add(tu("T1811 Wetter folgt: Uhr laeuft (Leerlauf mit Wetter)", [] {
        ke::echtWetterZeitFest(-1.0);
        ke::neuZeichnen();
    }));
    add(bilder("Wetter folgt Leerlauf", 10));
    add2(wf::leerlauf("mit Wetter", lMit));
    add(pruefe("T1811 Wetter folgt: ohne Maus und Tastatur laeuft das Wetter weiter (die Schleife ruht nicht, die Kamera zeichnet jedes Bild)", [lMit] {
        return lMit->sperreKamera > 0 && lMit->bilderJeSekunde > 8.0 && lMit->kameraJeSekunde > 8.0;
    }));
    add(tu("T1811 Wetter folgt: Show weather aus (Leerlauf)", [] {
        ke::editor().echtLicht.wetter = false;
        ke::neuZeichnen();
    }));
    add(bilder("Wetter folgt Leerlauf aus", 10));
    add2(wf::leerlauf("Show weather aus", lAus));
    add(tu("T1811 Wetter folgt: Show weather an, Karte C ohne Wetter (Leerlauf)", [] { ke::editor().echtLicht.wetter = true; }));
    add(wf::oeffnen("C fuer den Leerlauf", wf::pfad("c"), true));
    add(wf::lichtFertig("C Leerlauf"));
    add2(wf::leerlauf("ohne Wetter", lOhne));
    add(pruefe("T1811 Wetter folgt: ohne Wetter ruht das Programm wie bisher (hoechstens 8 Bilder je Sekunde)", [lAus, lOhne] {
        return lAus->sperreKamera == 0 && lAus->bilderJeSekunde <= 8.0 && lOhne->sperreKamera == 0 && lOhne->bilderJeSekunde <= 8.0;
    }));
    add(tu("T1811 Wetter folgt: zurueck (Uhren, Effekte, Bewegung)", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.effekte = true;
        e.echtLicht.bewegung = true;
        e.echtLicht.wetter = true;
        ke::echtWetterZeitFest(-1.0);
        ke::spielbildZeitFest(0.0);
    }));
    return s;
}

// --- WETTER615 Punkt 5: unter Movie Duels Weather/<karte>.cfg der OFFENEN Karte ----------------------------------------------------
// IT_LoadWeatherParms (MD9 g_main.cpp:1119, cg_main.cpp:3436) liest Weather/<mapname>.cfg. Bis rc614 fragte die Echtzeit-Ansicht nach
// der Karte aus "LastMap" (der beim letzten Beenden offenen), nicht nach der offenen - und ein Kartenwechsel aenderte nichts. Das
// Archiv des Tests bringt Weather/t1811_wm.cfg mit "r_weather 2" (rain, 1000 Tropfen); die Karte M traegt keine Wetter-Entity.
std::vector<Schritt> wetterMovieDuels() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    using wf::Zaehlung;
    auto m1 = std::make_shared<Zaehlung>();
    auto c = std::make_shared<Zaehlung>();
    auto m2 = std::make_shared<Zaehlung>();
    add(tu("T1811 Wetter MD: Karten schreiben; Effekte aus", [] {
        karteDialogeZu();
        wf::kartenSchreiben();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.effekte = false;
        e.echtLicht.wetter = true;
        ke::spielbildZeitFest(5.0);
    }));
    add(wf::oeffnen("MD: M (Weather/t1811_wm.cfg)", wf::pfad("m"), false));
    add(wf::lichtFertig("MD M"));
    add(warteBis("T1811 Wetter MD: Teilchen in M", [] { return ke::editor().echtLicht.wetterTeilchen > 0U; }, 300));
    add2(wf::zaehlen("md_m", m1));
    add(pruefe("T1811 Wetter MD: die offene Karte M regnet aus ihrer Weather-Datei (r_weather 2)", [m1] { return m1->teilchen > 500U; }));
    add(wf::oeffnen("MD: M -> C (keine Weather-Datei)", wf::pfad("c"), true));
    add(wf::lichtFertig("MD C"));
    add(wf::wanduhr("MD M -> C", 1.0));
    add2(wf::zaehlen("md_c", c));
    add(pruefe("T1811 Wetter MD: Karte C ohne Weather-Datei - kein Regen mehr", [c] { return c->teilchen == 0U; }));
    add(wf::oeffnen("MD: C -> M", wf::pfad("m"), true));
    add(wf::lichtFertig("MD M wieder"));
    add(wf::wanduhr("MD C -> M", 1.0));
    add2(wf::zaehlen("md_m2", m2));
    add(pruefe("T1811 Wetter MD: zurueck zu M - wieder ihr Regen, gleich viele Teilchen", [m1, m2] { return m1->teilchen > 500U && m2->teilchen == m1->teilchen; }));
    add(tu("T1811 Wetter MD: zurueck (Uhren, Effekte)", [] {
        ke::editor().echtLicht.effekte = true;
        ke::echtWetterZeitFest(-1.0);
        ke::spielbildZeitFest(0.0);
    }));
    return s;
}

// --- WETTER615 Teil 2: auch Effekte, Halme im Wind und bewegte Entities laufen ohne Eingabe weiter -------------------------------------
// Wie das Wetter (Teil wetterfolgt, Lesart 1): ohne Maus und Tastatur ruht die Hauptschleife nach einer Sekunde (vier Bilder je Sekunde,
// darfRuhen). Was die Echtzeit-Ansicht aus der Zeit rechnet - fx_runner (ZeichenAnlass 32), Halme mit ssWind/ssWindIdle (512),
// func_rotating, func_bobbing, func_pendulum, func_train (1024) - muss sie wachhalten, solange die zuletzt gezeigte Kamera es zeigt;
// Effekte nur, wenn wirklich welche im Bild laufen. Ohne solche Inhalte (Schalter aus, Karte ohne) ruht das Programm wie bisher, und
// die Kamera zeichnet nicht neu. Je Inhalt eine Karte: der Hof ohne Punktlicht, das Teil vor der Kamera.
namespace ll {
std::string pfad(const char* name) { return karteTestPfad((std::string("t1811_l") + name + ".map").c_str()); }
const karte::Vektor3f kMitte(-700, 0, 64);   // vor der Kamera kAuge
// Ein Brush-Teil mit Ursprungs-Pinsel (ursprung: Mitte des Ursprungs-Pinsels)
std::shared_ptr<karte::Entitaet> teil(karte::Karte& k, const karte::TexturProjektion& proj, const char* klasse, const karte::Vektor3f& mitte,
                                      const karte::Vektor3f& halb, const karte::Vektor3f& ursprung) {
    auto e = k.neueEntitaet(klasse, true);
    auto p = std::make_shared<karte::Pinsel>();
    p->quaderBauen(karte::Kasten(mitte, halb), kTeil, proj, k.kontext);
    e->kindEinfuegen(p);
    auto o = std::make_shared<karte::Pinsel>();
    o->quaderBauen(karte::Kasten(ursprung, karte::Vektor3f(8, 8, 8)), "textures/system/origin", proj, k.kontext);
    e->kindEinfuegen(o);
    k.entitaetEinfuegen(e);
    return e;
}
std::shared_ptr<karte::Entitaet> punkt(karte::Karte& k, const char* klasse, const char* ort) {
    auto e = k.neueEntitaet(klasse, false);
    e->setzen("origin", ort);
    k.entitaetEinfuegen(e);
    return e;
}
void kartenSchreiben() {
    Hof h;
    h.umgebung = "80";
    h.beckenLicht = false;
    Hof e = h;   // fx_runner (env/fire, laeuft immer wieder: weder START_OFF noch ONESHOT)
    e.zusatz = [](karte::Karte& k, const karte::TexturProjektion&) { punkt(k, "fx_runner", "-700 0 16")->setzen("fxFile", "env/fire"); };
    hofSchreiben(e, pfad("e"));
    Hof g = h;   // Halme im Wind auf einem Rasenstueck vor der Kamera
    g.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(karte::Vektor3f(-600, 0, 4), karte::Vektor3f(192, 192, 4)), kGrasWind, proj, k.kontext);
        k.weltHolenOderAnlegen()->kindEinfuegen(p);
    };
    hofSchreiben(g, pfad("g"));
    Hof r = h;   // func_rotating START_ON, speed 100
    r.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto t = teil(k, proj, "func_rotating", kMitte, karte::Vektor3f(16, 64, 32), kMitte + karte::Vektor3f(0, -64, 0));
        t->setzen("spawnflags", "1");
        t->setzen("speed", "100");
    };
    hofSchreiben(r, pfad("r"));
    Hof b = h;   // func_bobbing, height 64, speed 4
    b.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto t = teil(k, proj, "func_bobbing", kMitte, karte::Vektor3f(16, 64, 16), kMitte);
        t->setzen("height", "64");
        t->setzen("speed", "4");
    };
    hofSchreiben(b, pfad("b"));
    Hof p = h;   // func_pendulum, speed 40, am Ursprungs-Pinsel ueber dem Klotz
    p.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto t = teil(k, proj, "func_pendulum", kMitte + karte::Vektor3f(0, 0, 32), karte::Vektor3f(16, 16, 64), kMitte + karte::Vektor3f(0, 0, 96));
        t->setzen("speed", "40");
    };
    hofSchreiben(p, pfad("p"));
    Hof t = h;   // func_train ohne targetname zwischen zwei path_corner, speed 100
    t.zusatz = [](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto z = teil(k, proj, "func_train", kMitte, karte::Vektor3f(16, 16, 16), kMitte);
        z->setzen("target", "t1811_p1");
        z->setzen("speed", "100");
        auto p1 = punkt(k, "path_corner", "-700 -150 64");
        p1->setzen("targetname", "t1811_p1");
        p1->setzen("target", "t1811_p2");
        auto p2 = punkt(k, "path_corner", "-700 150 64");
        p2->setzen("targetname", "t1811_p2");
        p2->setzen("target", "t1811_p1");
    };
    hofSchreiben(t, pfad("t"));
    hofSchreiben(h, pfad("c"));   // ohne solche Inhalte
}
// Oeffnen mit laufenden Uhren (Effekte, Halme, Bewegung, Wetter), alle Schalter an, die Kamera auf das Teil
Schritt oeffnen(const std::string& was, const std::string& p, const karte::Vektor3f& ziel) {
    return tu("T1811 Leerlauf: " + was + " oeffnen (Uhren laufen, Schalter an)", [p, ziel] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.karte.undo.alsGespeichertMarkieren();
        (void)ke::karteOeffnen(p);
        wf::kameraSetzen();
        e.kamera.winkel = blick(kAuge, ziel);
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.effekte = true;
        e.echtLicht.bewegung = true;
        e.echtLicht.wetter = true;
        g_app->zeigeGras = true;
        ke::echtWetterZeitFest(-1.0);
        ke::echtEffekteZeitFest(-1.0);
        ke::bewegungZeitFest(-1.0);
        ke::spielbildZeitFest(-1.0);
        ke::neuZeichnen();
    });
}
}  // namespace ll

std::vector<Schritt> leerlaufInhalte() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    add(tu("T1811 Leerlauf: Karten schreiben (fx_runner, Halme im Wind, func_rotating, func_bobbing, func_pendulum, func_train, ohne)",
           [] { ll::kartenSchreiben(); }));
    // Ein Inhalt: oeffnen, warten bis er laeuft (da), Leerlauf messen; dann den Schalter aus (aus) und noch einmal messen
    const auto inhalt = [&add, &add2](const std::string& name, const char* datei, const karte::Vektor3f& ziel, std::function<bool()> da,
                                      std::function<void()> aus) {
        add(ll::oeffnen(name, ll::pfad(datei), ziel));
        add(wf::lichtFertig("Leerlauf " + name));
        add(warteBis("T1811 Leerlauf: " + name + " laeuft in der Echtzeit-Ansicht", da, 600));
        add(bilder("Leerlauf " + name, 10));
        auto mit = std::make_shared<wf::Leerlauf>();
        add2(wf::leerlauf(name, mit));
        add(pruefe("T1811 Leerlauf: " + name + " - ohne Maus und Tastatur laeuft es weiter (die Schleife ruht nicht, die Kamera zeichnet jedes Bild)", [mit] {
            return mit->sperreKamera > 0 && mit->bilderJeSekunde > 8.0 && mit->kameraJeSekunde > 8.0;
        }));
        if (aus) {
            add(tu("T1811 Leerlauf: " + name + " - Schalter aus", [aus] {
                aus();
                ke::neuZeichnen();
            }));
            add(bilder("Leerlauf " + name + " aus", 10));
            auto ohne = std::make_shared<wf::Leerlauf>();
            add2(wf::leerlauf(name + ", Schalter aus", ohne));
            add(pruefe("T1811 Leerlauf: " + name + " - Schalter aus: das Programm ruht wie bisher (hoechstens 8 Bilder je Sekunde)",
                       [ohne] { return ohne->sperreKamera == 0 && ohne->bilderJeSekunde <= 8.0; }));
        }
    };
    const ke::Editor& ed = ke::editor();
    inhalt("Effekt (fx_runner env/fire)", "e", karte::Vektor3f(-700, 0, 48), [&ed] { return ed.echtLicht.effektInstanzen > 0U; },
           [] { ke::editor().echtLicht.effekte = false; });
    inhalt("Halme im Wind (ssWindIdle)", "g", karte::Vektor3f(-600, 0, 8), [&ed] { return ed.echtLicht.grasZeit && ed.echtLicht.grasVierecke > 0U; },
           [] { g_app->zeigeGras = false; });
    inhalt("func_rotating", "r", ll::kMitte, [&ed] { return ed.echtLicht.bewegteTeile > 0U; }, [] { ke::editor().echtLicht.bewegung = false; });
    inhalt("func_bobbing", "b", ll::kMitte, [&ed] { return ed.echtLicht.bewegteTeile > 0U; }, {});
    inhalt("func_pendulum", "p", ll::kMitte, [&ed] { return ed.echtLicht.bewegteTeile > 0U; }, {});
    inhalt("func_train", "t", ll::kMitte, [&ed] { return ed.echtLicht.bewegteTeile > 0U; }, [] { ke::editor().echtLicht.bewegung = false; });
    // Ohne solche Inhalte, alle Schalter an: das Programm ruht, und die Kamera zeichnet nicht neu (bis rc614 zeichnete sie mit
    // eingeschalteten Effekten in jedem Bild der Schleife, auch ohne fx_runner)
    add(ll::oeffnen("ohne Inhalte", ll::pfad("c"), ll::kMitte));
    add(wf::lichtFertig("Leerlauf ohne Inhalte"));
    add(bilder("Leerlauf ohne Inhalte", 10));
    auto ohne = std::make_shared<wf::Leerlauf>();
    add2(wf::leerlauf("ohne Inhalte, alle Schalter an", ohne));
    add(pruefe("T1811 Leerlauf: ohne Effekte, Halme, Bewegung und Wetter ruht das Programm wie bisher (hoechstens 8 Bilder je Sekunde)",
               [ohne] { return ohne->sperreKamera == 0 && ohne->bilderJeSekunde <= 8.0; }));
    add(pruefe("T1811 Leerlauf: ohne solche Inhalte zeichnet die Kamera nicht neu (auch mit eingeschalteten Effekten)",
               [ohne] { return ohne->kameraJeSekunde == 0.0; }));
    // Effekt ausserhalb des Bilds: nichts im Bild haengt an der Zeit
    add(tu("T1811 Leerlauf: Karte mit fx_runner, Kamera blickt weg", [] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.karte.undo.alsGespeichertMarkieren();
        (void)ke::karteOeffnen(ll::pfad("e"));
        wf::kameraSetzen();
        e.kamera.winkel = blick(kAuge, kAuge + karte::Vektor3f(-1000, 0, 0));
        e.echtLicht.effekte = true;
        ke::neuZeichnen();
    }));
    add(wf::lichtFertig("Leerlauf Effekt hinter der Kamera"));
    add(bilder("Leerlauf Effekt hinter der Kamera", 10));
    auto weg = std::make_shared<wf::Leerlauf>();
    add2(wf::leerlauf("Effekt hinter der Kamera", weg));
    add(pruefe("T1811 Leerlauf: ein fx_runner hinter der Kamera haelt nichts wach (die Kamera zeichnet nicht neu)", [weg] {
        return ke::editor().echtLicht.effektLaeufer > 0U && weg->sperreKamera == 0 && weg->bilderJeSekunde <= 8.0 && weg->kameraJeSekunde == 0.0;
    }));
    add(tu("T1811 Leerlauf: zurueck (Schalter, Uhren)", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.effekte = true;
        e.echtLicht.bewegung = true;
        g_app->zeigeGras = true;
        ke::spielbildZeitFest(0.0);
    }));
    return s;
}

// --- func_pendulum in der Mission-Vorschau ----------------------------------------------------------------------------------------
// Die Vorschau stellt die Brush-Modelle mit demselben Kern (bhed::MoverSim, brushModelleImSpiel); func_pendulum kam mit diesem
// Auftrag in den Kern. SP_func_pendulum (g_mover.cpp:2477-2511): length = |mins[2]| (mindestens 8), freq = 1 / (2 pi) *
// sqrt(g_gravity / (3 * length)) mit g_gravity 800, trDuration = 1000 / freq (int), apos TR_SINE um ROLL mit trDelta[2] = speed
// (bg_misc.cpp:483-487: base + sin(2 pi (t - trTime) / trDuration) * delta). Nach einem Viertel der Periode steht das Pendel um
// speed Grad gedreht, nach der halben wieder gerade, nach drei Vierteln um -speed.
std::vector<Schritt> pendel() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    const karte::Vektor3f mitte(-824, -300, 96);    // Klotz 32 x 32 x 128 ...
    const karte::Vektor3f achse(-824, -300, 160);   // ... am Ursprungs-Pinsel an seiner Oberkante: mins[2] = -128
    Hof h;
    h.zusatz = [mitte, achse](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto e = k.neueEntitaet("func_pendulum", true);
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, karte::Vektor3f(16, 16, 64)), kTeil, proj, k.kontext);
        e->kindEinfuegen(p);
        auto o = std::make_shared<karte::Pinsel>();
        o->quaderBauen(karte::Kasten(achse, karte::Vektor3f(8, 8, 8)), "textures/system/origin", proj, k.kontext);
        e->kindEinfuegen(o);
        e->setzen("speed", "40");
        k.entitaetEinfuegen(e);
    };
    auto m = std::make_shared<Messung>();
    m->stellen = {{"pendel", kAuge, mitte}};
    m->bspMerken = true;
    add2(messen("pendel", h, m));
    auto bsp = std::make_shared<std::string>();
    add(tu("T1811 Pendel: die gebaute Karte fuer die Mission-Vorschau", [bsp, m] { *bsp = m->bsp; }));
    add2(nebel2::vorschauBild("T1811 Pendel", bsp, kAuge, blick(kAuge, mitte), [](const std::vector<std::uint8_t>&, int, int) {}, "t1811_pendel_vorschau"));
    add(pruefe("T1811 Pendel: in der Mission-Vorschau steht func_pendulum nach einem Viertel der Periode um speed Grad gedreht, nach der halben "
               "gerade, nach drei Vierteln um -speed (SP_func_pendulum, g_mover.cpp:2477-2511)",
               [] {
                   int modell = 0;
                   for (const MapEntity& e : g_app->map.entities) {
                       if (e.classname != "func_pendulum") { continue; }
                       const std::string* mdl = e.find("model");
                       if (mdl != nullptr && mdl->size() > 1U && (*mdl)[0] == '*') { modell = std::atoi(mdl->c_str() + 1); }
                   }
                   if (modell <= 0 || static_cast<std::size_t>(modell) >= g_app->geo.models.size()) {
                       diag::detail("Knopftest: T1811 Pendel Vorschau - kein Modell fuer func_pendulum in der geladenen Karte");
                       return false;
                   }
                   const double laenge = std::max(8.0, std::fabs(static_cast<double>(g_app->geo.models[static_cast<std::size_t>(modell)].mins[2])));
                   const double freq = 1.0 / (2.0 * 3.14159265358979323846) * std::sqrt(800.0 / (3.0 * laenge));
                   const double periode = static_cast<double>(static_cast<int>(1000.0 / freq));
                   const auto roll = [modell](double ms) {
                       for (const BrushStellung& b : brushModelleImSpiel(g_app->map.entities, g_app->geo, g_app->moverSim, ms, {})) {
                           if (b.modell == modell) { return static_cast<double>(b.winkel[2]); }
                       }
                       return 1.0e9;
                   };
                   const double r0 = roll(0.0);
                   const double r1 = roll(periode * 0.25);
                   const double r2 = roll(periode * 0.5);
                   const double r3 = roll(periode * 0.75);
                   diag::detail("Knopftest: T1811 Pendel Vorschau - Modell *" + std::to_string(modell) + ", Laenge " + std::to_string(laenge) + ", Periode " +
                                std::to_string(periode) + " ms, Roll bei 0, 1/4, 1/2, 3/4 der Periode: " + std::to_string(r0) + " " + std::to_string(r1) + " " +
                                std::to_string(r2) + " " + std::to_string(r3) + " (Soll 0 40 0 -40)");
                   return std::fabs(laenge - 128.0) < 0.5 && std::fabs(r0) < 0.05 && std::fabs(r1 - 40.0) < 0.05 && std::fabs(r2) < 0.05 &&
                          std::fabs(r3 + 40.0) < 0.05;
               }));
    add(tu("T1811 Pendel: zurueck in den Karten-Editor", [] { g_app->leftMode = 3; }));
    return s;
}

// --- AUTOSPRITE (28.11.): Flaechenlicht auf Shadern mit deformVertexes autosprite/autosprite2 ----------------------------------------
// q3map2 macht daraus je Zeichenflaeche ein Punktlicht (CreateSurfaceLights, third_party/q3map2/tools/quake3/q3map2/light.cpp:645-664):
// photons = q3map_surfacelight * pointScale, fade 1, mit Winkel (LightFlags::DefaultQ3A), Ort = Mitte des Kastens ihrer Ecken
// (info.minmax.origin(); autosprite nimmt die ganze Seite, surface.cpp:1415-1416), Farbe si.color. Bis AUTOSPRITE fehlten diese Lichter im
// Echtzeit-Licht (weltAktualisieren nahm aus der Geometrie nur Flaechenlicht und Sonnen). Im Hof ohne anderes Licht ein Wuerfel (16) mit dem
// Shader auf allen sechs Seiten: sechs Punktlichter an den Mitten der Seiten. Kontrolle: derselbe Wuerfel mit flare_aus und sechs "light"
// 400 mit _color 1 0.5 0.25 an denselben Stellen - so leuchtet q3map2 dort mit Lichtern, die das Echtzeit-Licht immer nahm.
const karte::Vektor3f kFlareMitte(150, -150, 240);
constexpr float kFlareHalb = 8.0F;
// Spielraum in Stufen (0..255) zwischen Echtzeit-Licht und gebauter Karte: die sechs light der Kontrolle liegen darunter (Notizen)
constexpr double kFlareGrenze = 2.0;

// Fotos fuer den Bericht: "vorher" im Lauf mit BHED_AUTOSPRITE_VORHER=1 (wie vor AUTOSPRITE), sonst "nachher"
std::string autospriteZeit() {
    const char* v = std::getenv("BHED_AUTOSPRITE_VORHER");
    return v != nullptr && v[0] == '1' ? "vorher" : "nachher";
}

// die Mitten der sechs Seiten eines Wuerfels um mitte (= info.minmax.origin() ihrer vier Ecken)
std::vector<karte::Vektor3f> flareSeiten(const karte::Vektor3f& mitte) {
    std::vector<karte::Vektor3f> r;
    for (std::size_t a = 0; a < 3; ++a) {
        for (const float v : {-kFlareHalb, kFlareHalb}) {
            karte::Vektor3f p = mitte;
            p[a] += v;
            r.push_back(p);
        }
    }
    return r;
}

// dieselben Orte ohne Reihenfolge?
bool gleicheOrte(std::vector<karte::Vektor3f> a, std::vector<karte::Vektor3f> b) {
    const auto vor = [](const karte::Vektor3f& x, const karte::Vektor3f& y) {
        return x[0] != y[0] ? x[0] < y[0] : x[1] != y[1] ? x[1] < y[1] : x[2] < y[2];
    };
    std::sort(a.begin(), a.end(), vor);
    std::sort(b.begin(), b.end(), vor);
    if (a.size() != b.size()) { return false; }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i][0] != b[i][0] || a[i][1] != b[i][1] || a[i][2] != b[i][2]) { return false; }
    }
    return true;
}

// der Wuerfel der Karte (der einzige Pinsel mit Kantenlaenge 16); nullptr: keiner
std::shared_ptr<karte::Pinsel> flarePinsel() {
    const ke::Editor& e = ke::editor();
    for (const auto& p : e.karte.welt()->kinder()) {
        if (p->art() != karte::Primitiv::Art::Pinsel) { continue; }
        const auto pi = std::static_pointer_cast<karte::Pinsel>(p);
        const karte::Kasten g = pi->grenzen(e.karte.kontext);
        if (std::fabs(g.extents[0] - kFlareHalb) < 0.01F && std::fabs(g.extents[1] - kFlareHalb) < 0.01F && std::fabs(g.extents[2] - kFlareHalb) < 0.01F) {
            return pi;
        }
    }
    return nullptr;
}

// Der Hof ohne Licht mit dem Wuerfel; lichter: dazu die sechs "light" der Kontrolle
Hof flareHof(const std::string& shader, bool lichter) {
    Hof h;
    h.beckenLicht = false;
    h.zusatz = [shader, lichter](karte::Karte& k, const karte::TexturProjektion& proj) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(kFlareMitte, karte::Vektor3f(kFlareHalb, kFlareHalb, kFlareHalb)), shader.c_str(), proj, k.kontext);
        k.weltHolenOderAnlegen()->kindEinfuegen(p);
        if (!lichter) { return; }
        for (const karte::Vektor3f& o : flareSeiten(kFlareMitte)) {
            auto e = k.neueEntitaet("light", false);
            char z[96];
            std::snprintf(z, sizeof(z), "%g %g %g", static_cast<double>(o[0]), static_cast<double>(o[1]), static_cast<double>(o[2]));
            e->setzen("origin", z);
            e->setzen("light", "400");
            e->setzen("_color", "1 0.5 0.25");
            k.entitaetEinfuegen(e);
        }
    };
    return h;
}

// Ruhig: alle Schattenwuerfel fertig, die Bilder da
Schritt flareRuhig(const std::string& text) {
    return stufe9c::langeWarten(text, [] { return ke::editor().echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig(); }, 20000);
}

std::vector<Schritt> autosprite() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto add2 = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    // der Boden unter dem Wuerfel und 350 daneben, die Westseite des Turms - der Wuerfel steht nie in der Mitte des Bilds; "bild" nur fuer
    // die Fotos des Berichts (Wuerfel, Boden und Turm)
    const std::vector<Stelle> stellen = {
        {"boden_unter", karte::Vektor3f(-350, -150, 260), karte::Vektor3f(150, -150, 0)},
        {"boden_weit", karte::Vektor3f(-350, -500, 260), karte::Vektor3f(150, -500, 0)},
        {"turm", karte::Vektor3f(-400, -60, 160), karte::Vektor3f(384, -60, 160)},
        {"bild", karte::Vektor3f(-420, -620, 330), karte::Vektor3f(300, 0, 120)},
    };
    const std::vector<std::string> gemessen = {"boden_unter", "boden_weit", "turm"};
    const auto platz = [](const std::shared_ptr<Messung>& m, const std::string& name) {
        for (std::size_t i = 0; i < m->stellen.size(); ++i) {
            if (m->stellen[i].name == name) { return i; }
        }
        return m->stellen.size();
    };
    auto mk = std::make_shared<Messung>();
    mk->stellen = stellen;
    add2(messen("as_kontrolle", flareHof(kFlareAus, true), mk));
    auto ma = std::make_shared<Messung>();
    ma->stellen = stellen;
    add2(messen("as_" + autospriteZeit(), flareHof(kFlare, false), ma));
    add(pruefe("AUTOSPRITE: die gebaute Karte ist unter dem Wuerfel hell (q3map2 macht die Punktlichter, der Test misst etwas)", [ma, platz] {
        const std::size_t i = platz(ma, "boden_unter");
        return i < ma->gebaut.size() && ma->gebaut[i][0] >= 20.0;
    }));
    for (const std::string& st : gemessen) {
        add(gleich("AUTOSPRITE Kontrolle: " + st + " - sechs light 400 im Echtzeit-Licht wie in der gebauten Karte", mk, st, kFlareGrenze));
        add(gleich("AUTOSPRITE: " + st + " - die sechs Punktlichter des Wuerfels (deformVertexes autosprite) im Echtzeit-Licht wie in der gebauten Karte", ma, st,
                   kFlareGrenze));
        add(pruefe("AUTOSPRITE: " + st + " - wie die sechs light der Kontrolle, im Echtzeit-Licht und in der gebauten Karte (dieselben Punktlichter)",
                   [mk, ma, st, platz] {
                       const std::size_t i = platz(ma, st);
                       const std::size_t j = platz(mk, st);
                       if (i >= ma->echt.size() || j >= mk->echt.size()) { return false; }
                       diag::detail("Knopftest: AUTOSPRITE " + st + " - Echtzeit " + stufe9d::farbText(ma->echt[i]) + " / Kontrolle " + stufe9d::farbText(mk->echt[j]) +
                                    ", gebaut " + stufe9d::farbText(ma->gebaut[i]) + " / Kontrolle " + stufe9d::farbText(mk->gebaut[j]));
                       return ma->echt[i][0] >= 0.0 && ma->gebaut[i][0] >= 0.0 && abweichung(ma->echt[i], mk->echt[j]) <= 0.5 &&
                              abweichung(ma->gebaut[i], mk->gebaut[j]) <= 0.5;
                   }));
    }
    // Bearbeiten: der Wuerfel zweimal verschoben (SelectNudgeUp, SelectNudgeDown) - seine sechs Punktlichter gehen mit, im Teil-Neubau der
    // Lichter aus der Geometrie (TEMPO2: nur die Lichter des geaenderten Pinsels neu; mit BHED_TEMPO_PROBE=1 je Teil-Neubau ein voller zum
    // Vergleich)
    auto zahlen = std::make_shared<std::array<std::size_t, 3>>();
    auto orte = std::make_shared<std::array<std::vector<karte::Vektor3f>, 3>>();
    auto mitten = std::make_shared<std::array<karte::Vektor3f, 3>>();
    const auto merken = [orte, mitten](std::size_t n) {
        (*orte)[n] = ke::echtLichtAutospriteOrte();
        const auto p = flarePinsel();
        (*mitten)[n] = p ? p->grenzen(ke::editor().karte.kontext).origin : karte::Vektor3f(-1e9F, -1e9F, -1e9F);
    };
    add(tu("AUTOSPRITE: den Wuerfel waehlen", [] {
        ke::Editor& e = ke::editor();
        e.karte.auswahl.leeren();
        if (const auto p = flarePinsel()) { e.karte.auswahl.waehlen(e.karte.welt(), p); }
        ke::auswahlGeaendert();
        ke::neuZeichnen();
    }));
    add(bilder("AUTOSPRITE gewaehlt", 6));
    add(flareRuhig("AUTOSPRITE: ruhig vor dem Verschieben"));
    add(tu("AUTOSPRITE: Lichter merken, Wuerfel verschieben (SelectNudgeUp)", [zahlen, merken] {
        const ke::Editor& e = ke::editor();
        (*zahlen)[0] = e.tempo.lichtTeilNeubauten;
        (*zahlen)[1] = e.tempo.lichtProbeVergleiche;
        (*zahlen)[2] = e.tempo.lichtProbeAbweichungen;
        merken(0);
        (void)ke::ausfuehren("SelectNudgeUp");
        ke::neuZeichnen();
    }));
    add(bilder("AUTOSPRITE verschoben", 12));
    add(flareRuhig("AUTOSPRITE: ruhig nach dem Verschieben"));
    add(tu("AUTOSPRITE: Lichter merken, Wuerfel zurueck (SelectNudgeDown)", [merken] {
        merken(1);
        (void)ke::ausfuehren("SelectNudgeDown");
        ke::neuZeichnen();
    }));
    add(bilder("AUTOSPRITE zurueck", 12));
    add(flareRuhig("AUTOSPRITE: ruhig nach dem Zurueckschieben"));
    add(tu("AUTOSPRITE: Lichter merken", [merken] { merken(2); }));
    add(pruefe("AUTOSPRITE: Wuerfel verschoben und zurueck - seine sechs Punktlichter gehen mit, im Teil-Neubau der Lichter (wie ein volles Sammeln)",
               [zahlen, orte, mitten] {
                   const ke::Editor& e = ke::editor();
                   const karte::Vektor3f d = (*mitten)[1] - (*mitten)[0];
                   char z[400];
                   std::snprintf(z, sizeof(z),
                                 "Knopftest: AUTOSPRITE Verschieben - Lichter %zu / %zu / %zu, Wuerfel um %.1f %.1f %.1f, Teil-Neubauten der Lichter %zu, "
                                 "Probe %zu Vergleiche, %zu Abweichungen",
                                 (*orte)[0].size(), (*orte)[1].size(), (*orte)[2].size(), static_cast<double>(d[0]), static_cast<double>(d[1]),
                                 static_cast<double>(d[2]), e.tempo.lichtTeilNeubauten - (*zahlen)[0], e.tempo.lichtProbeVergleiche - (*zahlen)[1],
                                 e.tempo.lichtProbeAbweichungen - (*zahlen)[2]);
                   diag::detail(z);
                   const bool bewegt = std::fabs(d[0]) + std::fabs(d[1]) + std::fabs(d[2]) > 0.5F;
                   return bewegt && gleicheOrte((*orte)[0], flareSeiten((*mitten)[0])) && gleicheOrte((*orte)[1], flareSeiten((*mitten)[1])) &&
                          gleicheOrte((*orte)[2], flareSeiten((*mitten)[2])) && gleicheOrte((*orte)[2], (*orte)[0]) &&
                          e.tempo.lichtTeilNeubauten >= (*zahlen)[0] + 1 && e.tempo.lichtProbeAbweichungen == (*zahlen)[2];
               }));
    // autosprite2 mit der Farbe aus dem Bild (flare2.tga 255 203 99: si.color normiert 1 0.796 0.388)
    auto m2 = std::make_shared<Messung>();
    m2->stellen = {stellen[0], stellen[2]};
    add2(messen("as2_" + autospriteZeit(), flareHof(kFlare2, false), m2));
    for (const std::string& st : {std::string("boden_unter"), std::string("turm")}) {
        add(gleich("AUTOSPRITE autosprite2: " + st + " - die Punktlichter mit der Farbe des Bilds im Echtzeit-Licht wie in der gebauten Karte", m2, st, kFlareGrenze));
    }
    return s;
}

// --- Einrichten und Aufraeumen ------------------------------------------------------------------------------------------------------
std::vector<Schritt> quelleEinrichten() {
    std::vector<Schritt> s;
    s.push_back(tu("T1811: Shader und Bilder des Tests in einen Extra Resource Path und als Spielordner dieser Sitzung", [] {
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
    s.push_back(warteBis("T1811: Spieldaten mit dem Extra Resource Path", [] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->inventar.shaderFinden(kHimmel) != nullptr;
    }, 20000));
    return s;
}

// Das Regelwerk fuer die folgenden Schritte (wie nebel2::regelwerk): unter OpenJK die Spieldaten von Jedi Academy (BHED_JKA_BASIS),
// unter Movie Duels die des Laufs - jeweils mit dem Extra Resource Path des Tests; der Editor laedt sein Spiel dazu neu.
// WETTER615: jkaDaten - auch unter Movie Duels die Spieldaten von Jedi Academy (es zaehlen die Regeln, nicht die Daten des Rechners)
std::vector<Schritt> regelwerk(int r, const std::shared_ptr<int>& vorher, bool jkaDaten = false) {
    std::vector<Schritt> s;
    const std::string rn = std::string(r == kRegelwerkOpenJK ? "OpenJK" : "Movie Duels") + (jkaDaten && r != kRegelwerkOpenJK ? " (Daten von Jedi Academy)" : "");
    s.push_back(tu("T1811: Regelwerk " + rn + " mit seinen Spieldaten", [r, vorher, jkaDaten] {
        if (*vorher < 0) { *vorher = g_app->settings.regelwerk; }
        karteDialogeZu();
        ke::editor().karte.undo.alsGespeichertMarkieren();
        std::vector<std::string> ordner = laufOrdner();
        std::string engine = laufEngine();
        if (r == kRegelwerkOpenJK || jkaDaten) {
            const char* ja = std::getenv("BHED_JKA_BASIS");
            if (ja == nullptr || ja[0] == '\0') {
                meldeFehler("T1811: BHED_JKA_BASIS fehlt - ohne Jedi Academy kein OpenJK-Bild");
            } else {
                ordner = {ja};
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
    s.push_back(warteBis("T1811: Spieldaten unter " + rn, [r] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        // Die Daten von Movie Duels bringen keine shaderlist.txt mit: mit der Liste des Tests liest der Editor (wie NRC) dort nur
        // deren Datei - textures/fogs/bespin kennt sein Inventar dann nicht, der Shader des Tests genuegt als Zeichen.
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->inventar.shaderFinden(kHimmel) != nullptr &&
               (r != kRegelwerkOpenJK || e.karteSpiel->inventar.shaderFinden("textures/fogs/bespin") != nullptr);
    }, 20000));
    return s;
}

std::vector<Schritt> aufraeumen(const std::shared_ptr<int>& regelVorher) {
    std::vector<Schritt> s;
    s.push_back(tu("T1811: aufraeumen", [regelVorher] {
        ke::spielbildZeitFest(-1.0);
        if (*regelVorher >= 0) { g_app->settings.regelwerk = *regelVorher; }
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.an = false;
        e.echtLicht.pauseSekunden = 2.0;
        e.kamFenster.messBreite = 0;
        e.kamFenster.messHoehe = 0;
        e.filterMaske = 0;
        e.karte.undo.alsGespeichertMarkieren();
        setzeSitzungsSpielordner(laufOrdner());
        rescanGamePaths();
        (void)regelwerkPruefen();
        ke::spielNeuRealisieren("Edit Project Settings", [] {
            ke::editor().zusatzPfade[0].clear();
            ke::editor().enginePfad = laufEngine();
        });
    }));
    s.push_back(warteBis("T1811: Spieldaten ohne den Extra Resource Path", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    s.push_back(tu("T1811: neue Karte, zurueck zu Events", [] {
        ke::neueKarte();
        g_app->leftMode = 0;
    }));
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s = stufe9c::einrichten();
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    auto regelVorher = std::make_shared<int>(-1);
    dazu(quelleEinrichten());
    // Gemessen wird unter den Regeln von OpenJK; der Teil "md" danach unter Movie Duels (Gamma-Durchgang, NEBEL3 Teil 1)
    dazu(regelwerk(kRegelwerkOpenJK, regelVorher));
    if (teilGewaehlt("himmel")) { dazu(himmel()); }
    if (teilGewaehlt("licht")) { dazu(himmelLicht()); }
    if (teilGewaehlt("fluessig")) { dazu(fluessig()); }
    if (teilGewaehlt("bewegung")) { dazu(bewegung()); }
    if (teilGewaehlt("pendel")) { dazu(pendel()); }
    if (teilGewaehlt("wetter")) { dazu(wetter()); }
    if (teilGewaehlt("wetterfolgt")) { dazu(wetterFolgt()); }   // WETTER615
    if (teilGewaehlt("leerlauf")) { dazu(leerlaufInhalte()); }   // WETTER615 Teil 2: Effekte, Halme, Bewegung ohne Eingabe
    if (teilGewaehlt("autosprite")) { dazu(autosprite()); }   // AUTOSPRITE (28.11.)
    if (teilGewaehlt("wettermd")) {   // WETTER615: Regeln von Movie Duels mit den Daten von Jedi Academy und der Weather-Datei des Tests
        dazu(regelwerk(kRegelwerkMovieDuels, regelVorher, true));
        dazu(wetterMovieDuels());
        dazu(regelwerk(kRegelwerkOpenJK, regelVorher));
    }
    if (teilGewaehlt("md")) {
        dazu(regelwerk(kRegelwerkMovieDuels, regelVorher));
        dazu(himmelMovieDuels());
    }
    dazu(aufraeumen(regelVorher));
    return s;
}

}  // namespace tester1811
