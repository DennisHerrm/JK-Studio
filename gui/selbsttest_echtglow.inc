// selbsttest_echtglow.inc - ECHTGLOW (20.11.): die Shader der Modelle im Echtzeit-Licht wie im Spiel - leuchtende Kristalle als
// misc_model. Meldung eines Testers (rc613): "model shader need update too, cause ingame my crystals are glowing but in real time it do
// not show" (sein Bild: Kristalle im Nebel, dunkelblau, ohne Leuchten).
//
// Allein: BHED_KARTE_NUR=echtglow (Modus karteneditor), Teile mit BHED_EG=kristalle,nebel,md,zeit (ohne die Variable: kristalle,
// nebel, md; "zeit" nur ausdruecklich, allein laufen lassen). Eingebunden in gui/selbsttest.cpp nach selbsttest_echtziehen.inc (braucht
// stufe9c, stufe9d, editorportal, r3, tester1811). Notizen: docs/intern/NOTIZEN_echtglow_2011.md.
//
// Eigene Testdaten, keine Spieldaten: ein Kristall als .md3 (sechsseitiges Prisma mit Spitze, flache Seiten) je Form eines leuchtenden
// Modell-Shaders, wie sie in den Spieldaten vorkommen (Zahl der Shader in JKA base, ein Beispiel je Form):
//   lm      { $lightmap } { Bild GL_DST_COLOR GL_ZERO } { Leuchten GL_ONE GL_ONE glow }          23, models/map_objects/rift/crystal_floor
//   diffus  { Bild rgbGen lightingDiffuse } { Leuchten GL_ONE GL_ONE glow }                    61, models/map_objects/byss/brace_light
//   env     { Bild GL_ONE GL_ONE glow tcGen environment } (nonopaque)                            3, textures/rift/env_crystal_blue (mp/crystal_*.md3)
//   dglow   { Bild GL_ONE GL_ZERO rgbGen lightingDiffuse glow } { Leuchten GL_ONE GL_ONE }      10, models/players/tavion_new/face_glow
//   ecke    { Bild rgbGen vertex } { Leuchten GL_ONE GL_ONE glow rgbGen vertex }                 1, models/map_objects/factory/s_light_bulbs
//   welle   q3map_onlyvertexlighting { Bild lightingDiffuse } { Leuchten glow rgbGen wave }    30, models/map_objects/imp_mine/crystal_slag
//   glanz   { Bild lightingDiffuse } { Leuchten glow } { Glanz GL_SRC_ALPHA GL_ONE lightingSpecular } 14, models/map_objects/kejim/raven_cap
//   ldglow  { Leuchten GL_ONE GL_ONE glow rgbGen lightingDiffuse } { Leuchten2 GL_ONE GL_ONE glow } 2, models/map_objects/yavin/light
// Je Form ein misc_model nebeneinander in einem dunklen Raum. Massstab ist die mit bhed_q3map2 gebaute Karte in "Built map as in the
// game" (Spielbild, der Zeichner der Vorschau: alle Stufen, rgbGen/alphaGen wie im Spiel, Gluehen): je Kristall an derselben Kamera die
// mittlere Farbe des Koerpers, die des Scheins in einem Ring daneben und die Zahl der leuchtenden Bildpunkte (Helligkeit >= 100) im
// Echtzeit-Licht gegen das Spielbild. Teil "nebel": dieselben Kristalle in einem Nebelpinsel (wie das Bild des Testers), Teil "md":
// beides unter Movie Duels, Teil "zeit": 480 Kristalle aller Formen, Bildzeit des Echtzeit-Lichts mit drehender Kamera.
namespace echtglow {

namespace ke = karteneditor;

std::string quelle() { return stufe2::laufDatei("eg_quelle"); }
std::string kartePfad() { return karteTestPfad("eg_kristalle.map"); }

// Teile der Gruppe (BHED_EG, durch Komma getrennt; ohne die Variable kristalle, nebel, md)
bool teilGewaehlt(const char* name) {
    const char* t = std::getenv("BHED_EG");
    const std::string s = (t == nullptr || t[0] == '\0') ? std::string("kristalle,nebel,md") : std::string(t);
    return ("," + s + ",").find("," + std::string(name) + ",") != std::string::npos;
}

struct Form {
    const char* kurz;
    const char* stufen;   // der Rumpf des Shaders (ohne Name und Klammern)
};
const char* const kOrdner = "models/echtglow/";
const Form kFormen[] = {
    {"lm", "\t{\n\t\tmap $lightmap\n\t}\n\t{\n\t\tmap models/echtglow/kristall\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n"
           "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen identity\n\t}\n"},
    {"diffus", "\tq3map_nolightmap\n\t{\n\t\tmap models/echtglow/kristall\n\t\trgbGen lightingDiffuse\n\t}\n"
               "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen identity\n\t}\n"},
    {"env", "\tsurfaceparm nonopaque\n\tsurfaceparm trans\n\tq3map_nolightmap\n"
            "\t{\n\t\tmap models/echtglow/kristall_env\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\ttcGen environment\n\t}\n"},
    {"dglow", "\tq3map_nolightmap\n\t{\n\t\tmap models/echtglow/kristall\n\t\tblendFunc GL_ONE GL_ZERO\n\t\tglow\n\t\trgbGen lightingDiffuse\n\t}\n"
              "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t}\n"},
    {"ecke", "\tq3map_nolightmap\n\t{\n\t\tmap models/echtglow/kristall\n\t\trgbGen vertex\n\t}\n"
             "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen vertex\n\t}\n"},
    {"welle", "\tq3map_nolightmap\n\tq3map_onlyvertexlighting\n\t{\n\t\tmap models/echtglow/kristall\n\t\tblendFunc GL_ONE GL_ZERO\n\t\trgbGen lightingDiffuse\n\t}\n"
              "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen wave sin 0.6 0.3 0.25 0.5\n\t}\n"},
    {"glanz", "\tq3map_nolightmap\n\t{\n\t\tmap models/echtglow/kristall\n\t\trgbGen lightingDiffuse\n\t}\n"
              "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen identity\n\t}\n"
              "\t{\n\t\tmap models/echtglow/kristall_env\n\t\tblendFunc GL_SRC_ALPHA GL_ONE\n\t\talphaGen lightingSpecular\n\t\ttcGen environment\n\t}\n"},
    {"ldglow", "\tq3map_nolightmap\n\tq3map_onlyvertexlighting\n"
               "\t{\n\t\tmap models/echtglow/kristall_glw\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t\trgbGen lightingDiffuse\n\t}\n"
               "\t{\n\t\tmap models/echtglow/kristall_glw2\n\t\tblendFunc GL_ONE GL_ONE\n\t\tglow\n\t}\n"},
};
constexpr std::size_t kFormZahl = sizeof(kFormen) / sizeof(kFormen[0]);
std::string shaderName(const Form& f) { return std::string(kOrdner) + f.kurz; }
constexpr const char* kWand = "textures/echtglow/wand";
constexpr const char* kNebel = "textures/echtglow/nebel";

std::array<std::string, kFormZahl>& modellPfade() {
    static std::array<std::string, kFormZahl> p;
    return p;
}
// Teil zeit: eine dichte Kugel (Radius 40, 40 Ringe x 50 Teile = 4000 Dreiecke, geteilte Ecken) mit dem Shader der Form lm
std::string& kugelPfad() {
    static std::string p;
    return p;
}

// Der Kristall: sechsseitiges Prisma (Radius 22, 0 .. 60) mit Spitze (100), flache Seiten, je Seite eigene Punkte; gegen den Uhrzeiger
// von aussen wie der Wuerfel von R3. Die Unterseite fehlt (er steht auf dem Boden).
karte::Md3Paket kristall(const std::string& shader, const std::string& stamm) {
    karte::ImportNetz netz;
    karte::ImportTeil t;
    t.name = "kristall";
    t.shaderFest = shader;
    t.hatUv = true;
    constexpr double kR = 22.0;
    constexpr double kH = 60.0;
    constexpr double kSpitze = 100.0;
    const auto ecke = [](int i) {
        const double w = static_cast<double>(i) * 3.14159265358979323846 / 3.0;
        return std::array<double, 2>{kR * std::cos(w), kR * std::sin(w)};
    };
    for (int i = 0; i < 6; ++i) {
        const auto a = ecke(i);
        const auto b = ecke(i + 1);
        auto basis = static_cast<std::uint32_t>(t.punkte.size());
        t.punkte.push_back({a[0], a[1], 0.0});
        t.punkte.push_back({b[0], b[1], 0.0});
        t.punkte.push_back({b[0], b[1], kH});
        t.punkte.push_back({a[0], a[1], kH});
        t.uv.push_back({0.0, 1.0});
        t.uv.push_back({1.0, 1.0});
        t.uv.push_back({1.0, 0.0});
        t.uv.push_back({0.0, 0.0});
        t.dreiecke.push_back({basis, basis + 1, basis + 2});
        t.dreiecke.push_back({basis, basis + 2, basis + 3});
        basis = static_cast<std::uint32_t>(t.punkte.size());
        t.punkte.push_back({a[0], a[1], kH});
        t.punkte.push_back({b[0], b[1], kH});
        t.punkte.push_back({0.0, 0.0, kSpitze});
        t.uv.push_back({0.0, 1.0});
        t.uv.push_back({1.0, 1.0});
        t.uv.push_back({0.5, 0.0});
        t.dreiecke.push_back({basis, basis + 1, basis + 2});
    }
    netz.teile.push_back(std::move(t));
    return karte::md3Paket(netz, stamm);
}

karte::Md3Paket kugel(const std::string& shader) {
    karte::ImportNetz netz;
    karte::ImportTeil t;
    t.name = "kugel";
    t.shaderFest = shader;
    t.hatUv = true;
    constexpr int kRinge = 40;
    constexpr int kTeile = 50;
    constexpr double kPiD = 3.14159265358979323846;
    for (int r = 0; r <= kRinge; ++r) {
        const double th = kPiD * static_cast<double>(r) / kRinge;
        for (int k = 0; k <= kTeile; ++k) {
            const double ph = 2.0 * kPiD * static_cast<double>(k) / kTeile;
            t.punkte.push_back({40.0 * std::sin(th) * std::cos(ph), 40.0 * std::sin(th) * std::sin(ph), 40.0 + 40.0 * std::cos(th)});
            t.uv.push_back({static_cast<double>(k) / kTeile, static_cast<double>(r) / kRinge});
        }
    }
    for (int r = 0; r < kRinge; ++r) {
        for (int k = 0; k < kTeile; ++k) {
            const auto i0 = static_cast<std::uint32_t>(r * (kTeile + 1) + k);
            const auto i1 = i0 + static_cast<std::uint32_t>(kTeile + 1);
            t.dreiecke.push_back({i0, i0 + 1, i1 + 1});
            t.dreiecke.push_back({i0, i1 + 1, i1});
        }
    }
    netz.teile.push_back(std::move(t));
    return karte::md3Paket(netz, "eg_kugel");
}

// Alles als .pk3 im Ordner des Laufs: der Editor liest ihn als Extra Resource Path, das Spielbild als Spielordner dieser Sitzung
void quelleSchreiben() {
    std::vector<Pk3Datei> pk3;
    std::string sh;
    for (std::size_t i = 0; i < kFormZahl; ++i) {
        const karte::Md3Paket m = kristall(shaderName(kFormen[i]), std::string("eg_") + kFormen[i].kurz);
        if (!m.fehler.empty()) { meldeFehler("ECHTGLOW: Kristall nicht gebaut: " + m.fehler); }
        modellPfade()[i] = m.modellPfad;
        for (const karte::Md3Paket::Datei& d : m.dateien) { pk3.push_back({d.pfad, d.inhalt}); }
        // der Shader heisst wie sein Grundbild (models/echtglow/<form>.tga, dieselbe Farbe wie kristall.tga) - wie in den Spieldaten
        // (models/map_objects/rift/crystal_floor mit crystal_floor.tga): kennt der Editor das Skript nicht, findet er das Bild unter
        // dem Namen des Shaders und zeigt die Kristalle blau ohne Leuchten (das Bild des Testers)
        std::string stufen = kFormen[i].stufen;
        for (std::size_t at = stufen.find("models/echtglow/kristall\n"); at != std::string::npos; at = stufen.find("models/echtglow/kristall\n", at)) {
            stufen.replace(at, std::string("models/echtglow/kristall\n").size(), shaderName(kFormen[i]) + "\n");
        }
        sh += shaderName(kFormen[i]) + "\n{\n" + stufen + "}\n";
        pk3.push_back({shaderName(kFormen[i]) + ".tga", editorportal::tga32(16, 16, [](int, int) { return std::array<unsigned char, 4>{30, 60, 130, 255}; })});
    }
    {
        const karte::Md3Paket m = kugel(shaderName(kFormen[0]));
        if (!m.fehler.empty()) { meldeFehler("ECHTGLOW: Kugel nicht gebaut: " + m.fehler); }
        kugelPfad() = m.modellPfad;
        for (const karte::Md3Paket::Datei& d : m.dateien) { pk3.push_back({d.pfad, d.inhalt}); }
    }
    sh += std::string(kWand) + "\n{\n\t{\n\t\tmap $lightmap\n\t}\n\t{\n\t\tmap textures/echtglow/wand\n\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n}\n";
    sh += std::string(kNebel) + "\n{\n\tqer_editorimage textures/echtglow/nebel\n\tqer_nocarve\n\tsurfaceparm fog\n\tsurfaceparm nonsolid\n"
                                "\tsurfaceparm trans\n\tsurfaceparm nolightmap\n\tfogparms ( 0.45 0.55 0.65 ) 1400\n}\n";
    pk3.push_back({"shaders/echtglow.shader", sh});
    const auto farbe = [](unsigned char r, unsigned char g, unsigned char b) {
        return editorportal::tga32(16, 16, [r, g, b](int, int) { return std::array<unsigned char, 4>{r, g, b, 255}; });
    };
    pk3.push_back({"models/echtglow/kristall.tga", farbe(30, 60, 130)});
    pk3.push_back({"models/echtglow/kristall_glw.tga", farbe(40, 190, 255)});
    pk3.push_back({"models/echtglow/kristall_glw2.tga", farbe(20, 90, 140)});
    // die Umgebung: ein Verlauf (tcGen environment haengt am Blick)
    pk3.push_back({"models/echtglow/kristall_env.tga", editorportal::tga32(64, 64, [](int x, int y) {
                       return std::array<unsigned char, 4>{static_cast<unsigned char>(40 + x), static_cast<unsigned char>(90 + y),
                                                           static_cast<unsigned char>(200 + x / 2), 255};
                   })});
    pk3.push_back({"textures/echtglow/wand.tga", farbe(70, 70, 70)});
    pk3.push_back({"textures/echtglow/nebel.tga", farbe(115, 140, 165)});
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(quelle()), ec);
    std::string err;
    if (!writePk3(quelle() + "\\eg.pk3", pk3, &err)) { meldeFehler("ECHTGLOW: .pk3 nicht geschrieben: " + err); }
}

// --- Die Karte ------------------------------------------------------------------------------------------------------------------
constexpr float kReiheY = 300.0F;
float kristallX(std::size_t i) { return -490.0F + 140.0F * static_cast<float>(i); }
const karte::Vektor3f kAuge(0.0F, -260.0F, 70.0F);
const karte::Vektor3f kZiel(0.0F, kReiheY, 50.0F);

void quader(karte::Karte& k, const std::shared_ptr<karte::Entitaet>& welt, const karte::Vektor3f& mitte, const karte::Vektor3f& halb,
            const char* shader) {
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    auto p = std::make_shared<karte::Pinsel>();
    p->quaderBauen(karte::Kasten(mitte, halb), shader, proj, k.kontext);
    welt->kindEinfuegen(p);
}

std::shared_ptr<karte::Entitaet> ent(karte::Karte& k, const char* klasse, const std::vector<std::pair<const char*, std::string>>& werte) {
    auto e = k.neueEntitaet(klasse, false);
    for (const auto& [a, b] : werte) { e->setzen(a, b); }
    k.entitaetEinfuegen(e);
    return e;
}

std::string ort(float x, float y, float z) {
    char o[96];
    std::snprintf(o, sizeof(o), "%g %g %g", static_cast<double>(x), static_cast<double>(y), static_cast<double>(z));
    return o;
}

// Raum x -700 .. 700, y -500 .. 900, z 0 .. 400 (Wand 16 dick). nebel: ein Nebelpinsel fuellt den Raum. viele > 0: so viele Kristalle
// (alle Formen der Reihe nach) in einem Raster statt der einen Reihe, dazu 60 dichte Kugeln (240 000 Dreiecke) an der hinteren Wand.
void karteSchreiben(bool nebel, int viele) {
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    quader(k, welt, karte::Vektor3f(0, 200, -8), karte::Vektor3f(716, 716, 8), kWand);
    quader(k, welt, karte::Vektor3f(0, 200, 408), karte::Vektor3f(716, 716, 8), kWand);
    quader(k, welt, karte::Vektor3f(-708, 200, 200), karte::Vektor3f(8, 700, 200), kWand);
    quader(k, welt, karte::Vektor3f(708, 200, 200), karte::Vektor3f(8, 700, 200), kWand);
    quader(k, welt, karte::Vektor3f(0, -508, 200), karte::Vektor3f(700, 8, 200), kWand);
    quader(k, welt, karte::Vektor3f(0, 908, 200), karte::Vektor3f(700, 8, 200), kWand);
    // Der Nebel muss ein Shader sein, den bhed_q3map2 kennt (sonst baut q3map2 einen festen Pinsel, der den Raum fuellt): unter
    // OpenJK liest q3map2 nur, was base/shaders/shaderlist.txt nennt - dort textures/fogs/hoth (fogs.shader: fogparms ( 0.666667
    // 0.666667 0.666667 ) 1500, grau wie im Bild des Testers; textures/fogs/bespin mit 768 deckte die Kristalle fast ganz zu);
    // sonst der Nebel des Tests
    if (nebel) {
        const auto& sp = ke::editor().karteSpiel;
        const bool hoth = sp && sp->q3map2.eintraege.count("textures/fogs/hoth") != 0U;
        quader(k, welt, karte::Vektor3f(0, 200, 200), karte::Vektor3f(700, 700, 200), hoth ? "textures/fogs/hoth" : kNebel);
        diag::detail(std::string("Knopftest: ECHTGLOW - Nebelpinsel mit ") + (hoth ? "textures/fogs/hoth" : kNebel));
    }
    welt->setzen("_ambient", "20");
    ent(k, "light", {{"origin", ort(0, 120, 300)}, {"light", "450"}});
    ent(k, "info_player_start", {{"origin", ort(0, -400, 24)}});
    if (viele <= 0) {
        for (std::size_t i = 0; i < kFormZahl; ++i) {
            ent(k, "misc_model", {{"origin", ort(kristallX(i), kReiheY, 0)}, {"model", modellPfade()[i]}, {"targetname", std::string("eg_") + kFormen[i].kurz}});
        }
    } else {
        // Raster 24 breit (x -660 .. 660), so viele Reihen wie noetig (y -200 .. 860)
        for (int n = 0; n < viele; ++n) {
            const float x = -660.0F + 57.4F * static_cast<float>(n % 24);
            const float y = -200.0F + 53.0F * static_cast<float>(n / 24);
            ent(k, "misc_model", {{"origin", ort(x, y, 0)}, {"model", modellPfade()[static_cast<std::size_t>(n) % kFormZahl]}});
        }
        for (int n = 0; n < 60; ++n) {
            ent(k, "misc_model", {{"origin", ort(-660.0F + 88.0F * static_cast<float>(n % 16), 700.0F + 60.0F * static_cast<float>(n / 16), 200.0F)},
                                  {"model", kugelPfad()}});
        }
    }
    (void)karte::karteSpeichern(kartePfad(), k, false);
}

// --- Messen -----------------------------------------------------------------------------------------------------------------------
struct Werte {
    std::array<double, 3> kern{-1.0, -1.0, -1.0};     // Koerper: das innere Rechteck des Kristalls (20 % Rand weg)
    std::array<double, 3> schein{-1.0, -1.0, -1.0};   // Ring 4 .. 30 Bildpunkte um das Rechteck (Gluehen)
    long hell = -1;                                    // Bildpunkte im Rechteck samt Ring mit (R + G + B) / 3 >= 100
};
struct Messung {
    std::array<Werte, kFormZahl> echt;
    std::array<Werte, kFormZahl> gebaut;
};

Werte werteVon(const stufe9c::Bild& b, std::size_t i) {
    Werte w;
    const karte::Vektor3f mitte(kristallX(i), kReiheY, 50.0F);
    const karte::Vektor3f halb(22.0F, 22.0F, 50.0F);
    const r3::Rechteck aussen = r3::rechteck(mitte, halb, b.breite, b.hoehe, 0.0F);
    const r3::Rechteck innen = r3::rechteck(mitte, halb, b.breite, b.hoehe, 0.2F);
    if (aussen.x1 < aussen.x0 || innen.x1 < innen.x0) { return w; }
    const auto px = [&b](int x, int y) {
        const std::size_t k = (static_cast<std::size_t>(y) * static_cast<std::size_t>(b.breite) + static_cast<std::size_t>(x)) * 4U;
        return std::array<int, 3>{b.rgba[k], b.rgba[k + 1], b.rgba[k + 2]};
    };
    double s[3] = {0, 0, 0};
    long n = 0;
    for (int y = innen.y0; y <= innen.y1; ++y) {
        for (int x = innen.x0; x <= innen.x1; ++x) {
            const auto c = px(x, y);
            for (int k = 0; k < 3; ++k) { s[k] += c[static_cast<std::size_t>(k)]; }
            ++n;
        }
    }
    for (std::size_t k = 0; k < 3 && n > 0; ++k) { w.kern[k] = s[k] / static_cast<double>(n); }
    double r[3] = {0, 0, 0};
    long m = 0;
    w.hell = 0;
    for (int y = aussen.y0 - 30; y <= aussen.y1 + 30; ++y) {
        for (int x = aussen.x0 - 30; x <= aussen.x1 + 30; ++x) {
            if (x < 0 || y < 0 || x >= b.breite || y >= b.hoehe) { continue; }
            const auto c = px(x, y);
            if (c[0] + c[1] + c[2] >= 300) { ++w.hell; }
            const int dx = x < aussen.x0 ? aussen.x0 - x : x > aussen.x1 ? x - aussen.x1 : 0;
            const int dy = y < aussen.y0 ? aussen.y0 - y : y > aussen.y1 ? y - aussen.y1 : 0;
            const int d = std::max(dx, dy);
            if (d < 4) { continue; }
            for (int k = 0; k < 3; ++k) { r[k] += c[static_cast<std::size_t>(k)]; }
            ++m;
        }
    }
    for (std::size_t k = 0; k < 3 && m > 0; ++k) { w.schein[k] = r[k] / static_cast<double>(m); }
    return w;
}

// Das Kamerabild als PNG in den Fotoordner (BHED_FOTOS)
void kameraFoto(const stufe9c::Bild& b, const std::string& name) {
    const char* ordner = std::getenv("BHED_FOTOS");
    if (ordner == nullptr || ordner[0] == '\0' || b.rgba.empty()) { return; }
    const std::string png = modell::texmalen::pngSchreiben(b.rgba.data(), b.breite, b.hoehe, false);
    std::ofstream f(std::string(ordner) + "\\" + name + ".png", std::ios::binary);
    f.write(png.data(), static_cast<std::streamsize>(png.size()));
}

Schritt bildMessen(const std::string& name, const std::shared_ptr<Messung>& m, bool gebaut) {
    return tu("ECHTGLOW " + name + ": " + (gebaut ? "gebaute Karte" : "Echtzeit-Licht") + " messen", [name, m, gebaut] {
        stufe9c::Bild b;
        if (!stufe9c::bildHolen(b) || b.breite < 640) {
            meldeFehler("ECHTGLOW " + name + ": Kamerabild nicht lesbar");
            return;
        }
        kameraFoto(b, "eg_" + name + (gebaut ? "_gebaut" : "_echt"));
        std::string z = "Knopftest: ECHTGLOW " + name + (gebaut ? " gebaut" : " echt") + " (" + std::to_string(b.breite) + "x" + std::to_string(b.hoehe) + "):";
        for (std::size_t i = 0; i < kFormZahl; ++i) {
            Werte& w = gebaut ? m->gebaut[i] : m->echt[i];
            w = werteVon(b, i);
            z += std::string(" | ") + kFormen[i].kurz + " Koerper " + stufe9d::farbText(w.kern) + " Schein " + stufe9d::farbText(w.schein) + " hell " +
                 std::to_string(w.hell);
        }
        diag::detail(z);
    });
}

double abweichung(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    double x = 0.0;
    for (std::size_t c = 0; c < 3; ++c) { x = std::max(x, std::fabs(a[c] - b[c])); }
    return x;
}

// Je Form: Koerper und Schein im Echtzeit-Licht wie in der gebauten Karte - je Farbe hoechstens 15 % (Koerper) bzw. 25 % (Schein) des
// gebauten Werts, mindestens 12 bzw. 8 Stufen (wie R3 Glow: das Licht je Bildpunkt gegen die Lightmap); leuchtende Bildpunkte bis auf
// ein Viertel gleich (mindestens 300 Bildpunkte).
bool formGleich(const Werte& e, const Werte& g, std::string& grund) {
    if (g.kern[0] < 0.0 || e.kern[0] < 0.0) {
        grund = "kein Bild";
        return false;
    }
    bool gut = true;
    for (std::size_t c = 0; c < 3; ++c) {
        if (std::fabs(e.kern[c] - g.kern[c]) > std::max(12.0, 0.15 * g.kern[c])) { gut = false; }
        if (std::fabs(e.schein[c] - g.schein[c]) > std::max(8.0, 0.25 * g.schein[c])) { gut = false; }
    }
    if (std::labs(e.hell - g.hell) > std::max(300L, g.hell / 4)) { gut = false; }
    char t[200];
    std::snprintf(t, sizeof(t), "Koerper %.1f, Schein %.1f, hell %ld gegen %ld", abweichung(e.kern, g.kern), abweichung(e.schein, g.schein), e.hell, g.hell);
    grund = t;
    return gut;
}

Schritt bilder(const std::string& was, int n) {
    return {"ECHTGLOW: " + std::to_string(n) + " Bilder (" + was + ")", [n](int b) { return b >= n; }};
}

// Nachtrag (Hauptchat): der Schalter "Glow" im Karten-Editor (View > Glow, app_karte_bau.cpp echtAnsichtSchalter) - zweimal ueber das
// Menue geklickt: er schaltet g_app->showGlow um (denselben Wert wie Glow im Mission-Tab, app_view3d.cpp, und das Spielbild), mit
// Schein sind der Ring neben dem Kristall lm heller und Gluehaufrufe da, ohne keine; nach dem zweiten Klick wie vorher.
struct GlowSchalter {
    bool vorher = false;
    bool wert[2]{false, false};
    double schein[2]{-1.0, -1.0};   // Gruen im Ring neben dem Kristall lm
    std::size_t aufrufe[2]{0, 0};
    double scheinVorher = -1.0;
};

std::vector<Schritt> glowSchalter(const std::string& name, const std::shared_ptr<Messung>& m) {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto z = std::make_shared<GlowSchalter>();
    add(tu("ECHTGLOW " + name + ": Glow-Schalter - Stand vorher", [z, m] {
        z->vorher = g_app->showGlow;
        z->scheinVorher = m->echt[0].schein[1];
        diag::detail(std::string("Knopftest: ECHTGLOW Glow-Schalter vorher ") + (z->vorher ? "an" : "aus") + " (Vorgabe des Regelwerks)");
    }));
    for (int k = 0; k < 2; ++k) {
        add(klick(ke::trK(Str::KeLView), "###main"));
        add(pause(0.3));
        add(klick(std::string(ke::trK(Str::KeEchtMenue)) + "###echtansicht", "##Menu_", 0, true));   // PRUEF2111: im Untermenue
        add(pause(0.3));
        add(klick(std::string(ke::trK(Str::MapGlow)) + "###echtglowview", "", 0, true));
        add(bilder(name + ", Glow-Schalter", 12));
        add(stufe9c::langeWarten("ECHTGLOW " + name + ": Glow-Schalter, Bild", [] { return ke::kameraBilderFertig(); }, 20000));
        add(bilder(name + ", Glow-Schalter", 6));
        add(tu("ECHTGLOW " + name + ": Glow-Schalter - Bild nach Klick " + std::to_string(k + 1), [z, k] {
            stufe9c::Bild b;
            if (!stufe9c::bildHolen(b) || b.breite < 640) {
                meldeFehler("ECHTGLOW: Kamerabild nach dem Glow-Schalter nicht lesbar");
                return;
            }
            z->wert[k] = g_app->showGlow;
            z->schein[k] = werteVon(b, 0).schein[1];
            z->aufrufe[k] = ke::editor().echtLicht.gluehAufrufe;
            char t2[200];
            std::snprintf(t2, sizeof(t2), "Knopftest: ECHTGLOW Glow-Schalter Klick %d - %s, Schein (Gruen) %.1f, Gluehaufrufe %zu", k + 1,
                          z->wert[k] ? "an" : "aus", z->schein[k], z->aufrufe[k]);
            diag::detail(t2);
        }));
    }
    add(pruefe("ECHTGLOW " + name + ": Glow im Karten-Editor schaltet den Schein (derselbe Wert wie Glow im Mission-Tab, r_DynamicGlow)", [z] {
        const int an = z->wert[0] ? 0 : 1;
        const int aus = 1 - an;
        const bool wechsel = z->wert[0] == !z->vorher && z->wert[1] == z->vorher;
        const bool schein = z->schein[an] >= z->schein[aus] + 5.0 && z->aufrufe[an] > 0 && z->aufrufe[aus] == 0;
        const bool zurueck = std::fabs(z->schein[1] - z->scheinVorher) <= 1.0;
        char t2[200];
        std::snprintf(t2, sizeof(t2), "Knopftest: ECHTGLOW Glow-Schalter - umgeschaltet %d, Schein an %.1f / aus %.1f, zurueck %.1f gegen %.1f", wechsel ? 1 : 0,
                      z->schein[an], z->schein[aus], z->schein[1], z->scheinVorher);
        diag::detail(t2);
        return wechsel && schein && zurueck;
    }));
    return s;
}

// Die Karte schreiben und oeffnen; erst das Echtzeit-Licht messen (mit Foto des ganzen Fensters), dann nach dem Schnell-Backen das
// Spielbild an derselben Kamera; je Form eine Pruefung.
std::vector<Schritt> messen(const std::string& name, bool nebel) {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<Messung>();
    auto vorher = std::make_shared<std::uint64_t>(0);
    add(tu("ECHTGLOW " + name + ": Karte, Echtzeit-Licht", [nebel, vorher] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.karte.undo.alsGespeichertMarkieren();
        karteSchreiben(nebel, 0);
        (void)ke::karteOeffnen(kartePfad());
        *vorher = ke::spielbildStand().nummer;
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = kAuge;
        e.kamera.winkel = tester1811::blick(kAuge, kZiel);
        ke::spielbildZeitFest(0.0);
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("ECHTGLOW " + name + ": Echtzeit-Licht gerechnet", [] {
        const ke::Editor& e = ke::editor();
        return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    add(bilder(name, 12));
    add(tu("ECHTGLOW " + name + ": Zaehler", [] {
        const ke::Editor& e = ke::editor();
        diag::detail("Knopftest: ECHTGLOW Echtzeit - Gluehaufrufe " + std::to_string(e.echtLicht.gluehAufrufe) + ", weitere Stufen " +
                     std::to_string(e.echtLicht.weitereStufen) + ", Nebeldurchgaenge " + std::to_string(e.echtLicht.nebelDurchgaenge));
    }));
    add(bildMessen(name, m, false));
    if (!nebel) {   // Nachtrag: der Schalter Glow im Karten-Editor (OpenJK: Vorgabe aus, Movie Duels: an)
        for (Schritt& x : glowSchalter(name, m)) { add(std::move(x)); }
    }
    add(tu("ECHTGLOW " + name + ": Foto des Fensters", [] { tester1811::zeigerAusDemBild(); }));
    add(bilder(name, 4));
    add(foto("eg_nutzer_" + name));
    add(tu("ECHTGLOW " + name + ": Schnell-Backen mit Spielbild", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.pauseSekunden = 0.2;
        e.echtLicht.backen = true;
        e.echtLicht.spielbild = true;
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("ECHTGLOW " + name + ": gebacken", [] {
        const ke::Editor& e = ke::editor();
        if (e.echtLicht.bauStand == 5) {
            meldeFehler("ECHTGLOW: Schnell-Backen gescheitert");
            return true;
        }
        return e.echtLicht.gebackenZeigen;
    }, 400000));
    add(stufe9c::langeWarten("ECHTGLOW " + name + ": Spielbild da", [vorher] {
        return ke::editor().echtLicht.spielbildGezeigt && ke::spielbildStand().nummer != *vorher;
    }, 20000));
    add(warteBis("ECHTGLOW " + name + ": Texturen (gebaut)", [] { return ke::kameraBilderFertig(); }, 20000));
    add(bilder(name + ", gebaut", 12));
    add(bildMessen(name, m, true));
    add(foto("eg_nutzer_" + name + "_gebaut"));
    for (std::size_t i = 0; i < kFormZahl; ++i) {
        if (std::string(kFormen[i].kurz) == "glanz") { continue; }
        add(pruefe("ECHTGLOW " + name + ": " + kFormen[i].kurz + " - Koerper, Schein und leuchtende Bildpunkte im Echtzeit-Licht wie in der gebauten Karte",
                   [m, i, name] {
                       std::string grund;
                       const bool gut = formGleich(m->echt[i], m->gebaut[i], grund);
                       diag::detail("Knopftest: ECHTGLOW " + name + " " + kFormen[i].kurz + " - " + grund);
                       return gut;
                   }));
    }
    // glanz = diffus + { Umgebung GL_SRC_ALPHA GL_ONE alphaGen lightingSpecular }. Das Spielbild rechnet das Glanzlicht der Welt nicht
    // (src/gpushader.cpp, "(void)kSpecular": Alpha bleibt 1, die ganze Umgebung kommt dazu) - Massstab ist hier RB_CalcSpecularAlpha
    // (tr_shade_calc.cpp:1046-1099 OpenJK) selbst: fuer diese Kamera an den Ecken der drei sichtbaren Seiten 5, 30 und 0 von 255
    // (nachgerechnet mit Q_rsqrt wie im Spiel, Werkzeugordner echtglow), also im Mittel des Koerpers rund 2 bis 3 Stufen Rot mehr als
    // diffus (Gruen und Blau sind dort schon gesaettigt). Geprueft: Rot 1 bis 8 Stufen ueber diffus, Gruen und Blau wie diffus (12),
    // Schein und leuchtende Bildpunkte wie in der gebauten Karte. Bis ECHTGLOW fehlte die Stufe ganz (Rot gleich diffus).
    std::size_t iGlanz = 0;
    std::size_t iDiffus = 0;
    for (std::size_t i = 0; i < kFormZahl; ++i) {
        if (std::string(kFormen[i].kurz) == "glanz") { iGlanz = i; }
        if (std::string(kFormen[i].kurz) == "diffus") { iDiffus = i; }
    }
    add(pruefe("ECHTGLOW " + name + ": glanz - das Glanzlicht der Welt wie RB_CalcSpecularAlpha (gegen diffus), Schein und leuchtende Bildpunkte wie gebaut",
               [m, iGlanz, iDiffus, name, nebel] {
                   const Werte& g = m->echt[iGlanz];
                   const Werte& d = m->echt[iDiffus];
                   const double rot = g.kern[0] - d.kern[0];
                   bool gut = g.kern[0] >= 0.0 && d.kern[0] >= 0.0 && std::fabs(g.kern[1] - d.kern[1]) <= 12.0 && std::fabs(g.kern[2] - d.kern[2]) <= 12.0;
                   // im Nebel deckt der Nebel das Glanzlicht fast ganz zu (RB_FogPass nach allen Stufen): dort nur wie diffus
                   gut = gut && (nebel ? std::fabs(rot) <= 12.0 : (rot >= 1.0 && rot <= 8.0));
                   Werte gs = g;
                   gs.kern = m->gebaut[iGlanz].kern;   // der Koerper ist oben geprueft
                   std::string grund;
                   gut = formGleich(gs, m->gebaut[iGlanz], grund) && gut;
                   char z[200];
                   std::snprintf(z, sizeof(z), "Rot %.1f ueber diffus (Gruen %.1f, Blau %.1f); ", rot, g.kern[1] - d.kern[1], g.kern[2] - d.kern[2]);
                   diag::detail("Knopftest: ECHTGLOW " + name + " glanz - " + z + grund);
                   return gut;
               }));
    add(tu("ECHTGLOW " + name + ": Backen aus", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
    }));
    return s;
}

// Bildzeit allein (BHED_EG=zeit): 480 Kristalle aller Formen und 60 dichte Kugeln im Echtzeit-Licht, 240 Bilder mit drehender
// Kamera; dazu die Gegenprobe der Kamera-Szene
std::vector<Schritt> zeit() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("ECHTGLOW Zeit: 480 Kristalle, Echtzeit-Licht", [] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.karte.undo.alsGespeichertMarkieren();
        karteSchreiben(false, 480);
        (void)ke::karteOeffnen(kartePfad());
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = karte::Vektor3f(0.0F, -440.0F, 160.0F);
        e.kamera.winkel = tester1811::blick(e.kamera.ursprung, karte::Vektor3f(0.0F, 300.0F, 0.0F));
        ke::spielbildZeitFest(-1.0);
        ke::neuZeichnen();
    }));
    // Gegenprobe und Zeit der Kamera-Szene: die Flaechen der Modelle je Ecke (ECHTGLOW) gegen je Dreieck (bis ECHTGLOW) - alle Stapel,
    // Ecken und Kanten Bit fuer Bit gleich; die Zeit je Weg das beste von fuenf Bauten
    auto probe = std::make_shared<long>(-1);
    add(tu("ECHTGLOW Zeit: Kamera-Szene je Ecke gegen je Dreieck", [probe] {
        const auto bauen = [](bool jeDreieck, double& ms) {
            karte::KameraSzenenOptionen o;
            o.teil = karte::KameraTeil::Geometrie;
            o.kanten = true;
            o.modellJeDreieck = jeDreieck;
            o.weltEigen = [](const std::string& sh) { return ke::shaderWeltEigen(sh); };
            const auto t0 = std::chrono::steady_clock::now();
            karte::KameraSzene sz = karte::kameraSzeneBauen(ke::editor().karte, o);
            ms = std::min(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
            return sz;
        };
        double msEcke = 1.0e30;
        double msDreieck = 1.0e30;
        karte::KameraSzene a;
        karte::KameraSzene b;
        for (int r = 0; r < 5; ++r) {
            a = bauen(false, msEcke);
            b = bauen(true, msDreieck);
        }
        long abweichungen = a.stapel.size() == b.stapel.size() ? 0 : 1;
        std::size_t ecken = 0;
        std::size_t kanten = 0;
        const auto gleichP = [](const karte::KameraPunkt& x, const karte::KameraPunkt& y) {
            return std::memcmp(&x.pos, &y.pos, sizeof(x.pos)) == 0 && std::memcmp(&x.normale, &y.normale, sizeof(x.normale)) == 0 &&
                   std::memcmp(&x.st, &y.st, sizeof(x.st)) == 0 && x.farbe == y.farbe;
        };
        const auto gleichK = [](const std::vector<karte::KameraKante>& x, const std::vector<karte::KameraKante>& y, std::size_t& n) {
            if (x.size() != y.size()) { return 1L; }
            long ab = 0;
            for (std::size_t i = 0; i < x.size(); ++i) {
                ++n;
                const bool g = std::memcmp(&x[i].a, &y[i].a, sizeof(x[i].a)) == 0 && std::memcmp(&x[i].b, &y[i].b, sizeof(x[i].b)) == 0 &&
                               std::memcmp(&x[i].c, &y[i].c, sizeof(x[i].c)) == 0 && x[i].fa == y[i].fa && x[i].fb == y[i].fb &&
                               x[i].polygon == y[i].polygon;
                ab += g ? 0 : 1;
            }
            return ab;
        };
        for (std::size_t i = 0; abweichungen == 0 && i < a.stapel.size(); ++i) {
            const karte::KameraStapel& x = a.stapel[i];
            const karte::KameraStapel& y = b.stapel[i];
            if (x.shader != y.shader || x.laufzeit != y.laufzeit || x.nebelZwang != y.nebelZwang || x.dreiecke.size() != y.dreiecke.size() ||
                x.objekte != y.objekte || x.transforms != y.transforms) {
                ++abweichungen;
                continue;
            }
            for (std::size_t j = 0; j < x.dreiecke.size(); ++j) {
                ++ecken;
                abweichungen += gleichP(x.dreiecke[j], y.dreiecke[j]) ? 0 : 1;
            }
            abweichungen += gleichK(x.kanten, y.kanten, kanten) + gleichK(x.kantenGewaehlt, y.kantenGewaehlt, kanten);
        }
        abweichungen += gleichK(a.wahlKanten, b.wahlKanten, kanten);
        *probe = abweichungen;
        char z[400];
        std::snprintf(z, sizeof(z),
                      "ECHTGLOW-Szene-Probe: %zu Stapel, %zu Ecken, %zu Kanten verglichen, %ld Abweichungen; Szene je Ecke %.2f ms, je Dreieck "
                      "(bis ECHTGLOW) %.2f ms (bestes von 5)",
                      a.stapel.size(), ecken, kanten, abweichungen, msEcke, msDreieck);
        diag::detail(z);
    }));
    add(pruefe("ECHTGLOW Zeit: die Kamera-Szene je Ecke gleicht der je Dreieck Bit fuer Bit", [probe] { return *probe == 0; }));
    add(stufe9c::langeWarten("ECHTGLOW Zeit: Echtzeit-Licht gerechnet", [] {
        const ke::Editor& e = ke::editor();
        return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    add(bilder("Zeit", 30));
    add(tu("ECHTGLOW Zeit: Szene", [] {
        const ke::Editor& e = ke::editor();
        char z[300];
        std::snprintf(z, sizeof(z), "ECHTGLOW-Szene: Neubau %.2f ms (Teile %.2f %.2f %.2f %.2f), Gluehaufrufe %zu, weitere Stufen %zu",
                      e.kameraNeubauMs, e.kameraNeubauTeile[0], e.kameraNeubauTeile[1], e.kameraNeubauTeile[2], e.kameraNeubauTeile[3],
                      e.echtLicht.gluehAufrufe, e.echtLicht.weitereStufen);
        diag::detail(z);
    }));
    auto bild = std::make_shared<std::vector<double>>();
    auto kam = std::make_shared<std::vector<double>>();
    add({"ECHTGLOW Zeit: 240 Bilder", [bild, kam](int b) {
             ke::Editor& e = ke::editor();
             if (b > 2) {
                 bild->push_back(static_cast<double>(ImGui::GetIO().DeltaTime) * 1000.0);
                 kam->push_back(e.kamFenster.zeichenMs);
             }
             e.kamera.ursprung = karte::Vektor3f(0.0F, -440.0F, 160.0F);
             e.kamera.winkel = tester1811::blick(e.kamera.ursprung, karte::Vektor3f(0.0F, 300.0F, 0.0F)) +
                               karte::Vektor3f(0.0F, static_cast<float>(b % 40) - 20.0F, 0.0F);
             ke::neuZeichnen();
             return b >= 242;
         }});
    add(tu("ECHTGLOW Zeit: Ergebnis", [bild, kam] {
        const auto werte = [](std::vector<double> v, double& mittel, double& p99) {
            std::sort(v.begin(), v.end());
            double summe = 0;
            for (const double t : v) { summe += t; }
            mittel = v.empty() ? 0.0 : summe / static_cast<double>(v.size());
            p99 = v.empty() ? 0.0 : v[std::min(v.size() - 1, v.size() * 99 / 100)];
        };
        double bm = 0, bp = 0, km = 0, kp = 0;
        werte(*bild, bm, bp);
        werte(*kam, km, kp);
        char z[300];
        std::snprintf(z, sizeof(z), "ECHTGLOW-Bildzeit: Bild Mittel %.2f ms p99 %.2f ms, Kamera (Prozessor) Mittel %.2f ms p99 %.2f ms (%zu Bilder)", bm, bp,
                      km, kp, bild->size());
        diag::detail(z);
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
    }));
    return s;
}

// --- Einrichten, Regelwerk, aufraeumen (wie tester1811) ---------------------------------------------------------------------------
std::vector<std::string>& laufOrdner() {
    static std::vector<std::string> o;
    return o;
}
// ... und die eingerichteten Spielordner (Einstellungen) vor dem Test
std::vector<std::string>& laufEingerichtet() {
    static std::vector<std::string> o;
    return o;
}
// Der Ordner des Tests liegt im Spiel wie das Paket des Testers in base: als eingerichteter Spielordner. Das Spiel des Editors
// (Spielkontext::spielShader, suchpfade) liest nur die eingerichteten Ordner, nicht den Extra Resource Path - den liest nur
// bhed_q3map2 (-fs_pakpath), unter OpenJK mit base/shaders/shaderlist.txt aber nicht die Shader-Datei des Tests.
void eingerichtetSetzen(const std::vector<std::string>& ordner) { g_app->settings.gamePaths = ordner; }
std::string& laufEngine() {
    static std::string e;
    return e;
}

std::vector<Schritt> quelleEinrichten() {
    std::vector<Schritt> s;
    s.push_back(tu("ECHTGLOW: Kristalle, Shader und Bilder des Tests in einen Extra Resource Path und als Spielordner dieser Sitzung", [] {
        karteDialogeZu();
        ke::editor().karte.undo.alsGespeichertMarkieren();
        quelleSchreiben();
        std::vector<std::string> ordner = aktiveSpielordner();
        laufOrdner() = ordner;
        laufEingerichtet() = g_app->settings.gamePaths;
        laufEngine() = ke::editor().enginePfad;
        ordner.push_back(quelle());
        eingerichtetSetzen(ordner);
        setzeSitzungsSpielordner(std::move(ordner));
        rescanGamePaths();
        ke::spielNeuRealisieren("Edit Project Settings", [] { ke::editor().zusatzPfade[0] = karte::ordnerBereinigt(quelle()); });
    }));
    s.push_back(stufe9c::langeWarten("ECHTGLOW: Spieldaten mit dem Extra Resource Path", [] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        // die Shader des Tests kennt das Spiel (Spielkontext::spielShader); das Inventar des Editors und bhed_q3map2 lesen unter
        // OpenJK nur, was base/shaders/shaderlist.txt nennt - genau der Fall des Testers
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->spielShader.count(kWand) != 0U;
    }, 20000));
    return s;
}

std::vector<Schritt> regelwerk(int r, const std::shared_ptr<int>& vorher) {
    std::vector<Schritt> s;
    const std::string rn = r == kRegelwerkOpenJK ? "OpenJK" : "Movie Duels";
    s.push_back(tu("ECHTGLOW: Regelwerk " + rn + " mit seinen Spieldaten", [r, vorher] {
        if (*vorher < 0) { *vorher = g_app->settings.regelwerk; }
        karteDialogeZu();
        ke::editor().karte.undo.alsGespeichertMarkieren();
        std::vector<std::string> ordner = laufOrdner();
        std::string engine = laufEngine();
        if (r == kRegelwerkOpenJK) {
            const char* ja = std::getenv("BHED_JKA_BASIS");
            if (ja == nullptr || ja[0] == '\0') {
                meldeFehler("ECHTGLOW: BHED_JKA_BASIS fehlt - ohne Jedi Academy kein OpenJK-Bild");
            } else {
                ordner = {ja};
                const std::u8string u = ::bhed::utf8Pfad(ja).parent_path().u8string();
                engine = karte::ordnerBereinigt(std::string(u.begin(), u.end()));
            }
        }
        ordner.push_back(quelle());
        eingerichtetSetzen(ordner);
        setzeSitzungsSpielordner(std::move(ordner));
        g_app->settings.regelwerk = r;
        rescanGamePaths();
        (void)regelwerkPruefen();
        ke::spielNeuRealisieren("Edit Project Settings", [engine] {
            ke::editor().zusatzPfade[0] = karte::ordnerBereinigt(quelle());
            ke::editor().enginePfad = engine;
        });
    }));
    // langeWarten: die Spieldaten von Jedi Academy zu laden dauert laenger als die 4000 Bilder eines Schritts (erster Lauf: "haengt")
    s.push_back(stufe9c::langeWarten("ECHTGLOW: Spieldaten unter " + rn, [] {
        ke::spielPruefen();
        const ke::Editor& e = ke::editor();
        // die Shader des Tests kennt das Spiel (Spielkontext::spielShader); das Inventar des Editors und bhed_q3map2 lesen unter
        // OpenJK nur, was base/shaders/shaderlist.txt nennt - genau der Fall des Testers
        return ke::spielBereit() && e.karteSpiel && e.karteSpiel->spielShader.count(kWand) != 0U;
    }, 20000));
    s.push_back(tu("ECHTGLOW: welche Shader des Tests bhed_q3map2 kennt (" + rn + ")", [rn] {
        const ke::Editor& e = ke::editor();
        if (!e.karteSpiel) { return; }
        std::size_t q3 = 0;
        std::size_t spiel = 0;
        for (const Form& f : kFormen) {
            q3 += e.karteSpiel->q3map2.eintraege.count(shaderName(f));
            spiel += e.karteSpiel->spielShader.count(shaderName(f));
        }
        diag::detail("Knopftest: ECHTGLOW " + rn + " - Kristall-Shader: bhed_q3map2 kennt " + std::to_string(q3) + ", das Spiel " + std::to_string(spiel) +
                     " von " + std::to_string(kFormZahl) + (e.karteSpiel->q3map2.shaderliste ? " (q3map2 liest shaderlist.txt)" : " (ohne shaderlist.txt)"));
    }));
    return s;
}

std::vector<Schritt> aufraeumen(const std::shared_ptr<int>& regelVorher) {
    std::vector<Schritt> s;
    s.push_back(tu("ECHTGLOW: aufraeumen", [regelVorher] {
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
        g_app->settings.gamePaths = laufEingerichtet();
        setzeSitzungsSpielordner(laufOrdner());
        rescanGamePaths();
        (void)regelwerkPruefen();
        ke::spielNeuRealisieren("Edit Project Settings", [] {
            ke::editor().zusatzPfade[0].clear();
            ke::editor().enginePfad = laufEngine();
        });
    }));
    s.push_back(stufe9c::langeWarten("ECHTGLOW: Spieldaten ohne den Extra Resource Path", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    s.push_back(tu("ECHTGLOW: neue Karte, zurueck zu Events", [] {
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
    dazu(regelwerk(kRegelwerkOpenJK, regelVorher));
    if (teilGewaehlt("kristalle")) { dazu(messen("kristalle", false)); }
    if (teilGewaehlt("nebel")) { dazu(messen("nebel", true)); }
    if (teilGewaehlt("zeit")) { dazu(zeit()); }
    if (teilGewaehlt("md")) {
        dazu(regelwerk(kRegelwerkMovieDuels, regelVorher));
        dazu(messen("md_kristalle", false));
        dazu(messen("md_nebel", true));
    }
    dazu(aufraeumen(regelVorher));
    return s;
}

}  // namespace echtglow
