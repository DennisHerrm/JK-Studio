// selbsttest_objbrush.inc - OBJBRUSH (19.11.2026): "Import geometry as brushes" an einer ganzen Karte pruefen
// (BHED_EDITORTEST=objbrush).
//
// Eingebunden in gui/selbsttest.cpp hinter den Karten-Editor-Teilen (alle Helfer davor).
//
// Teil "eigen" (laeuft immer): eine kleine Strasse, die der Test selbst schreibt - siehe namespace eigen unten.
//
// Teil "aussen" - eine Datei, die nicht im Repo liegt: BHED_OBJBRUSH_DATEI=<Pfad einer .obj/.fbx/.glb/.gltf>. Kein Test des
// Repos haengt an ihr; ohne die Variable entfaellt der Teil. Der Weg ist der des Nutzers: das Fenster von File > Import geometry
// as brushes... (geoImportLaden ist die Funktion hinter dem Dateidialog, der die Nachrichtenschleife anhielte), die Vorgaben
// des Fensters, der Massstab in sein Feld getippt, die Vorschau, Insert (geoImportEinfuegen ist die Funktion des Knopfs). Gemessen
// wird nach <Lauf>/objbrush_bericht.txt, Bilder nach BHED_FOTOS:
//   vorgabe  laden mit den Vorgaben (Zeit, Speicher, Tabelle der Teile), einfuegen, ein Undo
//   auto     Massstab BHED_OBJBRUSH_SKALA getippt, alles Auto: einfuegen, Optimierer, Bilder, Abstand der Clip-Brushes zum Netz
//   pinsel   alle Teile als Brushes: Zahl und Art der Brushes, Abstand der Seiten zum Netz, Loecher, Shader, Texturkoordinaten
//            je Probe gegen die der Datei, Bilder aus denselben Kameras, Bildzeit, Auswahl verschieben, Undo, speichern, neu laden
//   bilder   BHED_OBJBRUSH_TEXTUREN="shader=Bilddatei;..." legt die Bilder unter den Shadernamen in den Import-Ordner des Laufs (was
//            ein Import taete, der die Texturen mitnimmt). Dann noch einmal Auto (das Netz als misc_model: das Original, vom Editor
//            gezeichnet) und alles als Brushes, Bilder aus denselben Kameras - der Vergleich Original gegen Ergebnis
// BHED_OBJBRUSH_PHASEN waehlt (Vorgabe: vorgabe,auto,pinsel; bilder dazu, wenn BHED_OBJBRUSH_TEXTUREN gesetzt ist),
// BHED_OBJBRUSH_KAMERAS="vonX,vonY,vonZ,nachX,nachY,nachZ;..." die Kameras (Karteneinheiten nach dem Massstab; sonst eine
// Uebersicht von schraeg oben).
namespace objbrush {

namespace ke = karteneditor;
using Uhr = std::chrono::steady_clock;

double msSeit(Uhr::time_point t) { return std::chrono::duration<double, std::milli>(Uhr::now() - t).count(); }

template <typename... A>
std::string txt(const char* f, A... a) {
    char z[2048];
    std::snprintf(z, sizeof(z), f, a...);
    return z;
}

std::string& berichtText() {
    static std::string t;
    return t;
}

void zeile(const std::string& s) {
    berichtText() += s + "\n";
    diag::detail("Knopftest: OBJBRUSH - " + s);
    std::ofstream f(std::filesystem::path(stufe2::laufDatei("objbrush_bericht.txt")), std::ios::binary);
    f << berichtText();
}

struct P3 {
    double x = 0, y = 0, z = 0;
};
P3 operator+(P3 a, P3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
P3 operator-(P3 a, P3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
P3 operator*(P3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double punkt(P3 a, P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
P3 kreuz(P3 a, P3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double laenge(P3 a) { return std::sqrt(punkt(a, a)); }
P3 kleiner(P3 a, P3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
P3 groesser(P3 a, P3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }

// Eine Brush-Seite, wie der Editor sie zeichnet: Wicklung mit den Texturkoordinaten des Editors
struct Seite {
    std::vector<P3> w;
    std::vector<std::array<double, 2>> st;
    P3 n;
    double d = 0;
    double flaeche = 0;
    std::string shader;
    std::size_t pinsel = 0;
    std::size_t i1 = 1, i2 = 2;   // mit w[0] das groesste Dreieck der Wicklung (st affin daraus)
};
struct Klotz {
    std::size_t erste = 0, anzahl = 0;
    P3 mn{1e30, 1e30, 1e30}, mx{-1e30, -1e30, -1e30};
    bool detail = false, entartet = false, euler = false;
};
struct Abbild {
    std::vector<Seite> seiten;
    std::vector<Klotz> kloetze;
};

Abbild abbildLesen() {
    Abbild a;
    const ke::Editor& ed = ke::editor();
    for (const auto& p : tutgeo::weltPinsel()) {
        Klotz k;
        k.erste = a.seiten.size();
        k.entartet = p->entartet(ed.karte.kontext);
        k.euler = p->eulerFehler(ed.karte.kontext);
        k.detail = p->istDetail();
        P3 summe;
        std::size_t punkte = 0;
        for (const auto& f : p->flaechen()) {
            if (!f->traegtBei()) { continue; }
            const karte::Wicklung& w = f->wicklung();
            Seite s;
            for (std::size_t i = 0; i < w.numpoints; ++i) {
                const P3 q{w[i].vertex[0], w[i].vertex[1], w[i].vertex[2]};
                s.w.push_back(q);
                s.st.push_back({static_cast<double>(w[i].texcoord[0]), static_cast<double>(w[i].texcoord[1])});
                k.mn = kleiner(k.mn, q);
                k.mx = groesser(k.mx, q);
                summe = summe + q;
                ++punkte;
            }
            P3 nn;
            for (std::size_t i = 1; i + 1 < s.w.size(); ++i) { nn = nn + kreuz(s.w[i] - s.w[0], s.w[i + 1] - s.w[0]); }
            s.flaeche = 0.5 * laenge(nn);
            s.n = s.flaeche > 0 ? nn * (0.5 / s.flaeche) : P3{0, 0, 1};
            double best = -1;
            for (std::size_t i = 1; i < s.w.size(); ++i) {
                for (std::size_t j = i + 1; j < s.w.size(); ++j) {
                    const double fl = laenge(kreuz(s.w[i] - s.w[0], s.w[j] - s.w[0]));
                    if (fl > best) {
                        best = fl;
                        s.i1 = i;
                        s.i2 = j;
                    }
                }
            }
            s.shader = f->shader();
            s.pinsel = a.kloetze.size();
            a.seiten.push_back(std::move(s));
        }
        k.anzahl = a.seiten.size() - k.erste;
        // die Normale nach aussen (weg von der Mitte des Brushs)
        const P3 mitte = punkte > 0 ? summe * (1.0 / static_cast<double>(punkte)) : P3{};
        for (std::size_t i = k.erste; i < a.seiten.size(); ++i) {
            Seite& s = a.seiten[i];
            if (punkt(s.n, s.w[0] - mitte) < 0) { s.n = s.n * -1.0; }
            s.d = punkt(s.n, s.w[0]);
        }
        a.kloetze.push_back(k);
    }
    return a;
}

// Punkt q (auf der Ebene) im konvexen Vieleck w, Umlauf beliebig; tol = Abstand ausserhalb der Kante, der noch zaehlt
bool imVieleck(const std::vector<P3>& w, P3 n, P3 q, double tol) {
    bool plus = true, minus = true;
    for (std::size_t i = 0; i < w.size(); ++i) {
        const P3 a = w[i];
        const P3 k = w[(i + 1) % w.size()] - a;
        const double l = laenge(k);
        if (l < 1e-9) { continue; }
        const double s = punkt(kreuz(k, q - a), n) / l;
        if (s < -tol) { plus = false; }
        if (s > tol) { minus = false; }
    }
    return plus || minus;
}

// affin aus drei Punkten mit Werten fortgesetzt
std::array<double, 2> affin(P3 a, P3 b, P3 c, const std::array<double, 2>& ua, const std::array<double, 2>& ub, const std::array<double, 2>& uc, P3 q) {
    const P3 e0 = b - a, e1 = c - a, e2 = q - a;
    const double d00 = punkt(e0, e0), d01 = punkt(e0, e1), d11 = punkt(e1, e1), d20 = punkt(e2, e0), d21 = punkt(e2, e1);
    const double den = d00 * d11 - d01 * d01;
    if (std::fabs(den) < 1e-18) { return ua; }
    const double v = (d11 * d20 - d01 * d21) / den;
    const double w = (d00 * d21 - d01 * d20) / den;
    const double u = 1.0 - v - w;
    return {u * ua[0] + v * ub[0] + w * uc[0], u * ua[1] + v * ub[1] + w * uc[1]};
}

struct Gitter {
    double zelle = 64.0;
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>> feld;
    static std::uint64_t schluessel(long long x, long long y, long long z) {
        const auto t = [](long long v) { return static_cast<std::uint64_t>(v + 1048576) & 0x1FFFFFU; };
        return t(x) | (t(y) << 21U) | (t(z) << 42U);
    }
    [[nodiscard]] long long z1(double v) const { return static_cast<long long>(std::floor(v / zelle)); }
    void einfuegen(P3 mn, P3 mx, std::uint32_t i) {
        for (long long x = z1(mn.x - 0.5); x <= z1(mx.x + 0.5); ++x) {
            for (long long y = z1(mn.y - 0.5); y <= z1(mx.y + 0.5); ++y) {
                for (long long z = z1(mn.z - 0.5); z <= z1(mx.z + 0.5); ++z) { feld[schluessel(x, y, z)].push_back(i); }
            }
        }
    }
    [[nodiscard]] const std::vector<std::uint32_t>* bei(P3 p) const {
        const auto it = feld.find(schluessel(z1(p.x), z1(p.y), z1(p.z)));
        return it == feld.end() ? nullptr : &it->second;
    }
};

struct Dreieck {
    P3 a, b, c, n;
    std::array<std::array<double, 2>, 3> uv{};
    double flaeche = 0;
    int shader = 0;
};

karte::ZerlegOptionen zerlegOptionen() {
    karte::ZerlegOptionen o;
    o.shaderVorsatz = ke::editor().geoImport.vorsatz;
    if (!o.shaderVorsatz.empty() && o.shaderVorsatz.back() != '/') { o.shaderVorsatz += '/'; }
    return o;
}

void huelle(const karte::ImportNetz& netz, P3& mn, P3& mx, std::size_t& dreiecke) {
    mn = {1e30, 1e30, 1e30};
    mx = {-1e30, -1e30, -1e30};
    dreiecke = 0;
    for (const karte::ImportTeil& t : netz.teile) {
        dreiecke += t.dreiecke.size();
        for (const karte::ImportPunkt& p : t.punkte) {
            mn = kleiner(mn, {p.x, p.y, p.z});
            mx = groesser(mx, {p.x, p.y, p.z});
        }
    }
}

// Die Tabelle des Fensters als Text: was es vorschlaegt und was je Teil entsteht
void teileBericht(const std::string& titel) {
    const ke::GeoImportZustand& z = ke::editor().geoImport;
    P3 mn, mx;
    std::size_t dreiecke = 0;
    huelle(z.netz, mn, mx, dreiecke);
    zeile(txt("[%s] Fenster offen %d, Massstab %g, Y oben %d, Vorlage %d, Umlauf umdrehen %d, Vorsatz %s, Optimierer %d", titel.c_str(), z.offen ? 1 : 0,
              static_cast<double>(z.skala), z.yOben ? 1 : 0, z.vorlage, z.umdrehen ? 1 : 0, z.vorsatz, z.optimierer ? 1 : 0));
    zeile(txt("[%s] Groesse %.1f x %.1f x %.1f (x, y, z; z oben), von %.1f %.1f %.1f bis %.1f %.1f %.1f; %zu Teile, %zu Dreiecke", titel.c_str(), mx.x - mn.x,
              mx.y - mn.y, mx.z - mn.z, mn.x, mn.y, mn.z, mx.x, mx.y, mx.z, z.netz.teile.size(), dreiecke));
    double hoch = 0, runter = 0;   // Flaeche der waagerechten Dreiecke nach Richtung: Boeden zeigen nach oben
    for (const karte::ImportTeil& t : z.netz.teile) {
        for (const auto& d : t.dreiecke) {
            if (d[0] >= t.punkte.size() || d[1] >= t.punkte.size() || d[2] >= t.punkte.size()) { continue; }
            const P3 a{t.punkte[d[0]].x, t.punkte[d[0]].y, t.punkte[d[0]].z};
            const P3 n = kreuz(P3{t.punkte[d[1]].x, t.punkte[d[1]].y, t.punkte[d[1]].z} - a, P3{t.punkte[d[2]].x, t.punkte[d[2]].y, t.punkte[d[2]].z} - a);
            const double l = laenge(n);
            if (l > 1e-9 && std::fabs(n.z) / l > 0.99) { (n.z > 0 ? hoch : runter) += 0.5 * l; }
        }
    }
    zeile(txt("[%s] waagerechte Flaechen: %.0f zeigen nach oben, %.0f nach unten (Boeden muessen nach oben zeigen)", titel.c_str(), hoch, runter));
    std::size_t geschlossen = 0, alsPinsel = 0, alsModell = 0, detail = 0, pinsel = 0, ohneUv = 0, mitBild = 0;
    std::map<std::string, int> namen;
    for (std::size_t i = 0; i < z.netz.teile.size() && i < z.vorschau.size(); ++i) {
        const karte::TeilErgebnis& r = z.vorschau[i];
        const karte::ImportTeil& t = z.netz.teile[i];
        geschlossen += r.geschlossen ? 1 : 0;
        alsPinsel += r.art == karte::TeilArt::Pinsel ? 1 : 0;
        alsModell += r.art == karte::TeilArt::ModellClip ? 1 : 0;
        detail += r.detail ? 1 : 0;
        pinsel += r.pinsel.size();
        ohneUv += t.hatUv ? 0 : 1;
        mitBild += t.texturDaten.empty() ? 0 : 1;
        ++namen[t.name];
    }
    int doppelt = 0;
    for (const auto& [n, k] : namen) { doppelt += k > 1 ? k : 0; }
    zeile(txt("[%s] geschlossen %zu, als Brushes %zu, als Modell + Clip %zu, detail %zu, Brushes der Vorschau %zu, Teile ohne UV %zu, Teile mit Bilddaten %zu, "
              "Zeilen mit einem Namen, den es mehrfach gibt %d",
              titel.c_str(), geschlossen, alsPinsel, alsModell, detail, pinsel, ohneUv, mitBild, doppelt));
    std::string bilder;
    std::size_t ausschnitt = 0;
    for (const karte::ImportBild& b : z.bilder.bilder) {
        ausschnitt += b.ausschnitt ? 1 : 0;
        bilder += txt(" %s (%zux%zu%s%s);", b.pfad.c_str(), b.breite, b.hoehe, b.alpha ? ", Alpha" : "", b.ausschnitt ? ", Ausschnitt" : "");
    }
    zeile(txt("[%s] Umlauf erkannt und umgedreht %d; Bilder der Datei %zu, davon mit Ausschnitt %zu, Skript '%s':%s", titel.c_str(), z.umlaufErkannt ? 1 : 0,
              z.bilder.bilder.size(), ausschnitt, z.bilder.skriptPfad.c_str(), bilder.c_str()));
    const karte::ZerlegOptionen o = zerlegOptionen();
    for (std::size_t i = 0; i < z.netz.teile.size() && i < z.vorschau.size(); ++i) {
        const karte::TeilErgebnis& r = z.vorschau[i];
        const karte::ImportTeil& t = z.netz.teile[i];
        zeile(txt("[%s] Teil %zu '%s' Material '%s' Textur '%s' -> %s: Dreiecke %zu, Ebenen %zu, geschlossen %d, %s, %zu Brushes%s", titel.c_str(), i, t.name.c_str(),
                  t.material.c_str(), t.textur.c_str(), karte::teilShader(t, o).c_str(), r.dreiecke, r.ebenen, r.geschlossen ? 1 : 0,
                  r.art == karte::TeilArt::Pinsel ? "Brushes" : "Modell+Clip", r.pinsel.size(), r.detail ? " detail" : ""));
    }
}

// Zahl und Art der Brushes der Karte
void pinselBericht(const std::string& titel, const Abbild& a, const karte::ZerlegOptionen& o) {
    std::size_t entartet = 0, euler = 0, detail = 0, duenn = 0, ausserhalb = 0, wenig = 0, sichtbar = 0, caulk = 0, clip = 0, winzig = 0;
    std::size_t minSeiten = 1000000, maxSeiten = 0;
    double kleinste = 1e30, duennste = 1e30;
    std::map<std::size_t, std::size_t> jeSeitenzahl;
    std::map<std::string, std::size_t> shader;
    for (const Klotz& k : a.kloetze) {
        entartet += k.entartet ? 1 : 0;
        euler += k.euler ? 1 : 0;
        detail += k.detail ? 1 : 0;
        wenig += k.anzahl < 4 ? 1 : 0;
        minSeiten = std::min(minSeiten, k.anzahl);
        maxSeiten = std::max(maxSeiten, k.anzahl);
        ++jeSeitenzahl[k.anzahl];
        if (k.anzahl == 0) { continue; }
        const double m = std::min({k.mx.x - k.mn.x, k.mx.y - k.mn.y, k.mx.z - k.mn.z});
        duennste = std::min(duennste, m);
        duenn += m < 1.0 ? 1 : 0;
        const double g = std::max({std::fabs(k.mn.x), std::fabs(k.mn.y), std::fabs(k.mn.z), std::fabs(k.mx.x), std::fabs(k.mx.y), std::fabs(k.mx.z)});
        ausserhalb += g > 65536.0 ? 1 : 0;
    }
    for (const Seite& s : a.seiten) {
        ++shader[s.shader];
        kleinste = std::min(kleinste, s.flaeche);
        winzig += s.flaeche < 1.0 ? 1 : 0;
        if (s.shader == o.caulk) {
            ++caulk;
        } else if (s.shader == o.clip) {
            ++clip;
        } else {
            ++sichtbar;
        }
    }
    zeile(txt("[%s] Brushes %zu (detail %zu), Seiten %zu: sichtbar %zu, caulk %zu, clip %zu; Seiten je Brush %zu bis %zu", titel.c_str(), a.kloetze.size(), detail,
              a.seiten.size(), sichtbar, caulk, clip, a.kloetze.empty() ? std::size_t{0} : minSeiten, maxSeiten));
    std::string h;
    for (const auto& [n, k] : jeSeitenzahl) { h += txt(" %zu Seiten: %zu;", n, k); }
    zeile(txt("[%s] Brushes je Seitenzahl:%s", titel.c_str(), h.c_str()));
    zeile(txt("[%s] entartet %zu, Euler-Fehler %zu, unter 4 Seiten %zu, duenner als 1 Einheit %zu (duennster %.4f), ausserhalb +-65536 %zu, Seiten unter 1 "
              "Quadrateinheit %zu (kleinste %.5f)",
              titel.c_str(), entartet, euler, wenig, duenn, a.kloetze.empty() ? 0.0 : duennste, ausserhalb, winzig, a.seiten.empty() ? 0.0 : kleinste));
    std::vector<std::pair<std::size_t, std::string>> sh;
    for (const auto& [n, k] : shader) { sh.emplace_back(k, n); }
    std::sort(sh.rbegin(), sh.rend());
    std::string st;
    for (std::size_t i = 0; i < sh.size() && i < 16; ++i) {
        const auto [w, hh] = ke::editor().karte.kontext.groesse(sh[i].second);
        st += txt(" %s %zu (%zux%zu, Ersatzbild %d);", sh[i].second.c_str(), sh[i].first, w, hh, ke::kameraBildErsatz(sh[i].second));
    }
    zeile(txt("[%s] Shader der Seiten (%zu verschiedene):%s", titel.c_str(), sh.size(), st.c_str()));
}

// Abstand der Brush-Oberflaechen zum Netz der Datei, Loecher, Shader und Texturkoordinaten.
//   Netz -> Brushes: je Dreieck vier Proben (Mitte und nahe jeder Ecke). Gesucht ist die Seite gleicher Richtung, in deren Vieleck
//   die Probe liegt - keine: Loch. Sonst Abstand zur Ebene, Shader gegen den des Teils, st der Seite (affin aus ihrer Wicklung)
//   gegen st des Dreiecks, in Texeln eines Bilds von 256. Dazu: steckt die Mitte in einem anderen Brush (tiefer als 0,5)?
//   Brushes -> Netz: die Mitte jeder sichtbaren Seite muss auf einem Dreieck gleicher Richtung liegen, sonst steht sie ueber.
// clip: die Clip-Brushes von Modell + Clip (Seiten mit dem Clip-Shader, ohne Shader- und st-Vergleich)
struct Mass {
    std::size_t proben = 0;
    double lochProzent = 0, vergrabenProzent = 0, falscherShaderProzent = 0, uvFalschProzent = 0, uvGroesster = 0, ueberstandProzent = 0;
};
Mass messen(const std::string& titel, const karte::ImportNetz& netz, const karte::ZerlegOptionen& o, const Abbild& a, bool clip) {
    const auto t0 = Uhr::now();
    Mass erg;
    std::vector<Dreieck> dreiecke;
    std::vector<std::string> shaderNamen;
    P3 mn{1e30, 1e30, 1e30}, mx{-1e30, -1e30, -1e30};
    for (const karte::ImportTeil& t : netz.teile) {
        const std::string teilName = karte::teilShader(t, o);
        const bool jeDreieck = t.dreieckShader.size() == t.dreiecke.size();   // Dreiecke auf Bildpunkten mit Loechern: <shader>_a
        for (std::size_t di = 0; di < t.dreiecke.size(); ++di) {
            const auto& d = t.dreiecke[di];
            if (d[0] >= t.punkte.size() || d[1] >= t.punkte.size() || d[2] >= t.punkte.size()) { continue; }
            const std::string& name = jeDreieck ? t.dreieckShader[di] : teilName;
            std::size_t ni = 0;
            while (ni < shaderNamen.size() && shaderNamen[ni] != name) { ++ni; }
            if (ni == shaderNamen.size()) { shaderNamen.push_back(name); }
            Dreieck x;
            x.a = {t.punkte[d[0]].x, t.punkte[d[0]].y, t.punkte[d[0]].z};
            x.b = {t.punkte[d[1]].x, t.punkte[d[1]].y, t.punkte[d[1]].z};
            x.c = {t.punkte[d[2]].x, t.punkte[d[2]].y, t.punkte[d[2]].z};
            const P3 nn = kreuz(x.b - x.a, x.c - x.a);
            x.flaeche = 0.5 * laenge(nn);
            if (x.flaeche < 1e-6) { continue; }
            x.n = nn * (0.5 / x.flaeche);
            if (t.hatUv) { x.uv = {t.uv[d[0]], t.uv[d[1]], t.uv[d[2]]}; }
            x.shader = static_cast<int>(ni);
            mn = kleiner(mn, kleiner(x.a, kleiner(x.b, x.c)));
            mx = groesser(mx, groesser(x.a, groesser(x.b, x.c)));
            dreiecke.push_back(x);
        }
    }
    if (dreiecke.empty()) { return erg; }
    Gitter gs, gd, gk;
    gs.zelle = gd.zelle = gk.zelle = std::max(8.0, std::max({mx.x - mn.x, mx.y - mn.y, mx.z - mn.z}) / 160.0);
    for (std::size_t i = 0; i < a.seiten.size(); ++i) {
        const Seite& s = a.seiten[i];
        const bool zaehlt = clip ? s.shader == o.clip : (s.shader != o.caulk && s.shader != o.clip);
        if (!zaehlt || s.w.size() < 3) { continue; }
        P3 a0 = s.w[0], a1 = s.w[0];
        for (const P3& q : s.w) {
            a0 = kleiner(a0, q);
            a1 = groesser(a1, q);
        }
        gs.einfuegen(a0, a1, static_cast<std::uint32_t>(i));
    }
    for (std::size_t i = 0; i < a.kloetze.size(); ++i) {
        if (a.kloetze[i].anzahl >= 4) { gk.einfuegen(a.kloetze[i].mn, a.kloetze[i].mx, static_cast<std::uint32_t>(i)); }
    }
    for (std::size_t i = 0; i < dreiecke.size(); ++i) {
        const Dreieck& d = dreiecke[i];
        gd.einfuegen(kleiner(d.a, kleiner(d.b, d.c)), groesser(d.a, groesser(d.b, d.c)), static_cast<std::uint32_t>(i));
    }
    double gesamt = 0, loch = 0, falscherShader = 0, uvFalsch = 0, vergraben = 0, maxAbstand = 0, summeAbstand = 0;
    std::size_t proben = 0, loecher = 0, getroffen = 0;
    std::vector<float> uvFehler;
    for (const Dreieck& d : dreiecke) {
        const P3 ecken[3] = {d.a, d.b, d.c};
        for (int k = 0; k < 4; ++k) {
            double g[3] = {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0};
            if (k > 0) {
                g[0] = g[1] = g[2] = 0.1;
                g[k - 1] = 0.8;
            }
            const P3 q = ecken[0] * g[0] + ecken[1] * g[1] + ecken[2] * g[2];
            const double gewicht = d.flaeche * 0.25;
            gesamt += gewicht;
            ++proben;
            const std::vector<std::uint32_t>* liste = gs.bei(q);
            int best = -1;
            double bestD = 1.0;   // weiter als 1 Einheit von der Ebene: nicht diese Flaeche
            if (liste != nullptr) {
                for (const std::uint32_t idx : *liste) {
                    const Seite& s = a.seiten[idx];
                    if (punkt(s.n, d.n) < 0.99) { continue; }
                    const double ab = std::fabs(punkt(s.n, q) - s.d);
                    if (ab >= bestD || !imVieleck(s.w, s.n, q, 0.05)) { continue; }
                    bestD = ab;
                    best = static_cast<int>(idx);
                }
            }
            if (best < 0) {
                loch += gewicht;
                ++loecher;
                continue;
            }
            ++getroffen;
            maxAbstand = std::max(maxAbstand, bestD);
            summeAbstand += bestD;
            const Seite& s = a.seiten[static_cast<std::size_t>(best)];
            if (!clip) {
                if (s.shader != shaderNamen[static_cast<std::size_t>(d.shader)]) { falscherShader += gewicht; }
                const std::array<double, 2> soll = {g[0] * d.uv[0][0] + g[1] * d.uv[1][0] + g[2] * d.uv[2][0], g[0] * d.uv[0][1] + g[1] * d.uv[1][1] + g[2] * d.uv[2][1]};
                const std::array<double, 2> ist = affin(s.w[0], s.w[s.i1], s.w[s.i2], s.st[0], s.st[s.i1], s.st[s.i2], q);
                const double du = ist[0] - soll[0], dv = ist[1] - soll[1];
                const double f = 256.0 * std::max(std::fabs(du - std::round(du)), std::fabs(dv - std::round(dv)));
                uvFehler.push_back(static_cast<float>(f));
                if (f > 1.0) { uvFalsch += gewicht; }
            }
            if (k == 0) {
                if (const std::vector<std::uint32_t>* kl = gk.bei(q); kl != nullptr) {
                    for (const std::uint32_t ki : *kl) {
                        if (ki == s.pinsel) { continue; }
                        const Klotz& kz = a.kloetze[ki];
                        bool drin = true;
                        for (std::size_t si = kz.erste; si < kz.erste + kz.anzahl && drin; ++si) { drin = punkt(a.seiten[si].n, q) - a.seiten[si].d < -0.5; }
                        if (drin) {
                            vergraben += d.flaeche;
                            break;
                        }
                    }
                }
            }
        }
    }
    erg.proben = proben;
    erg.lochProzent = gesamt > 0 ? 100.0 * loch / gesamt : 0.0;
    erg.vergrabenProzent = gesamt > 0 ? 100.0 * vergraben / gesamt : 0.0;
    zeile(txt("[%s] Netz -> %s: %zu Proben auf %zu Dreiecken; ohne Seite (Loch) %zu = %.2f %% der Flaeche; Abstand zur Seite im Mittel %.4f, groesster %.4f", titel.c_str(),
              clip ? "Clip-Brushes" : "Brushes", proben, dreiecke.size(), loecher, gesamt > 0 ? 100.0 * loch / gesamt : 0.0,
              getroffen > 0 ? summeAbstand / static_cast<double>(getroffen) : 0.0, maxAbstand));
    zeile(txt("[%s] Mitte des Dreiecks steckt tiefer als 0,5 in einem anderen Brush: %.2f %% der Flaeche", titel.c_str(), gesamt > 0 ? 100.0 * vergraben / gesamt : 0.0));
    if (!clip) {
        std::sort(uvFehler.begin(), uvFehler.end());
        const auto anteil = [&](double p) { return uvFehler.empty() ? 0.0 : static_cast<double>(uvFehler[std::min(uvFehler.size() - 1, static_cast<std::size_t>(p * static_cast<double>(uvFehler.size())))]); };
        erg.falscherShaderProzent = gesamt > 0 ? 100.0 * falscherShader / gesamt : 0.0;
        erg.uvFalschProzent = gesamt > 0 ? 100.0 * uvFalsch / gesamt : 0.0;
        erg.uvGroesster = uvFehler.empty() ? 0.0 : static_cast<double>(uvFehler.back());
        zeile(txt("[%s] falscher Shader %.2f %% der Flaeche; Texturkoordinaten gegen die Datei (Texel bei 256): ueber 1 Texel daneben %.2f %% der Flaeche; Median %.3f, 90 %% "
                  "%.3f, 99 %% %.3f, groesster %.3f",
                  titel.c_str(), gesamt > 0 ? 100.0 * falscherShader / gesamt : 0.0, gesamt > 0 ? 100.0 * uvFalsch / gesamt : 0.0, anteil(0.5), anteil(0.9), anteil(0.99),
                  uvFehler.empty() ? 0.0 : static_cast<double>(uvFehler.back())));
        double seitenFlaeche = 0, ueber = 0;
        std::size_t seiten = 0, ueberZahl = 0;
        for (const Seite& s : a.seiten) {
            if (s.shader == o.caulk || s.shader == o.clip || s.w.size() < 3) { continue; }
            P3 m;
            for (const P3& q : s.w) { m = m + q; }
            m = m * (1.0 / static_cast<double>(s.w.size()));
            seitenFlaeche += s.flaeche;
            ++seiten;
            bool auf = false;
            if (const std::vector<std::uint32_t>* liste = gd.bei(m); liste != nullptr) {
                for (const std::uint32_t idx : *liste) {
                    const Dreieck& d = dreiecke[idx];
                    if (punkt(d.n, s.n) < 0.99 || std::fabs(punkt(d.n, m) - punkt(d.n, d.a)) > 0.1) { continue; }
                    if (imVieleck({d.a, d.b, d.c}, d.n, m, 0.05)) {
                        auf = true;
                        break;
                    }
                }
            }
            if (!auf) {
                ueber += s.flaeche;
                ++ueberZahl;
            }
        }
        erg.ueberstandProzent = seitenFlaeche > 0 ? 100.0 * ueber / seitenFlaeche : 0.0;
        zeile(txt("[%s] Brushes -> Netz: %zu sichtbare Seiten, Flaeche %.0f (Netz %.0f); Mitte nicht auf dem Netz: %zu Seiten = %.2f %% der Flaeche", titel.c_str(), seiten,
                  seitenFlaeche, gesamt, ueberZahl, seitenFlaeche > 0 ? 100.0 * ueber / seitenFlaeche : 0.0));
    }
    zeile(txt("[%s] (Messung %.0f ms)", titel.c_str(), msSeit(t0)));
    return erg;
}

// Je Seite ein Schluessel fuer den Rundlauf: Ebene, Shader, Ecken mit Texturkoordinaten (gerundet, sortiert)
std::vector<std::string> signatur(const Abbild& a) {
    std::vector<std::string> v;
    v.reserve(a.seiten.size());
    for (const Seite& s : a.seiten) {
        // st bis auf ganze Wiederholungen des Bilds: bezogen auf die Ecke mit der kleinsten Lage (die Reihenfolge der Wicklung darf sich
        // aendern), deren st auf den Rest gebracht (0,996 und -0,004 sind dasselbe)
        const auto rund = [](double x, double teil) { return std::round(x / teil) * teil + 0.0; };
        const auto lage = [&](std::size_t i) {
            return std::array<long long, 3>{std::llround(s.w[i].x * 10.0), std::llround(s.w[i].y * 10.0), std::llround(s.w[i].z * 10.0)};
        };
        std::size_t bezug = 0;
        for (std::size_t i = 1; i < s.w.size(); ++i) {
            if (lage(i) < lage(bezug)) { bezug = i; }
        }
        const double ku = s.w.empty() ? 0.0 : std::floor(s.st[bezug][0] + 0.005), kv = s.w.empty() ? 0.0 : std::floor(s.st[bezug][1] + 0.005);
        std::vector<std::string> ecken;
        for (std::size_t i = 0; i < s.w.size(); ++i) {
            ecken.push_back(txt("%.1f,%.1f,%.1f,%.2f,%.2f", rund(s.w[i].x, 0.1), rund(s.w[i].y, 0.1), rund(s.w[i].z, 0.1), rund(s.st[i][0] - ku, 0.01), rund(s.st[i][1] - kv, 0.01)));
        }
        std::sort(ecken.begin(), ecken.end());
        std::string k = s.shader + txt("|%.3f,%.3f,%.3f,%.1f", s.n.x + 0.0, s.n.y + 0.0, s.n.z + 0.0, s.d + 0.0);
        for (const std::string& e : ecken) { k += "|" + e; }
        v.push_back(std::move(k));
    }
    std::sort(v.begin(), v.end());
    return v;
}

void ordnerBericht(const std::string& titel) {
    const std::filesystem::path wurzel = std::filesystem::path(platform::settingsDirectory()) / "import";
    std::error_code ec;
    std::size_t zahl = 0;
    std::string liste;
    if (std::filesystem::is_directory(wurzel, ec)) {
        for (const auto& d : std::filesystem::recursive_directory_iterator(wurzel, ec)) {
            if (!d.is_regular_file(ec)) { continue; }
            ++zahl;
            if (zahl <= 24) { liste += txt(" %s (%lld Bytes);", std::filesystem::relative(d.path(), wurzel, ec).generic_string().c_str(), static_cast<long long>(d.file_size(ec))); }
        }
    }
    zeile(txt("[%s] Import-Ordner der Einstellungen: %zu Dateien:%s", titel.c_str(), zahl, liste.c_str()));
}

struct Lauf {
    std::string datei;
    float skala = 0.0F;
    bool umdrehen = false;   // BHED_OBJBRUSH_UMDREHEN=1: das Kaestchen "Umlauf umdrehen" (ausser in der Phase vorgabe)
    std::vector<std::array<double, 6>> kameras;
    Uhr::time_point marke;
    std::vector<std::string> sig;
    std::size_t pinselVorher = 0;
    int undoVorher = 0;
};

void kameraSetzen(const std::array<double, 6>& k) {
    ke::Editor& e = ke::editor();
    const double dx = k[3] - k[0], dy = k[4] - k[1], dz = k[5] - k[2];
    const double gier = std::atan2(dy, dx) * 180.0 / 3.14159265358979323846;
    const double nick = std::atan2(dz, std::sqrt(dx * dx + dy * dy)) * 180.0 / 3.14159265358979323846;
    e.kamera.setzeUrsprung(karte::Vektor3f(static_cast<float>(k[0]), static_cast<float>(k[1]), static_cast<float>(k[2])));
    e.kamera.setzeWinkel(karte::Vektor3f(static_cast<float>(nick), static_cast<float>(gier), 0.0F));
    ++e.sichtStand;
}

// Die Kameras des Laufs: BHED_OBJBRUSH_KAMERAS, sonst eine Uebersicht von schraeg oben ueber die Huelle des Netzes
std::vector<std::array<double, 6>> kamerasFuer(const karte::ImportNetz& netz) {
    std::vector<std::array<double, 6>> v;
    if (const char* k = std::getenv("BHED_OBJBRUSH_KAMERAS"); k != nullptr && *k != 0) {
        std::string s = k;
        std::size_t a = 0;
        while (a < s.size()) {
            const std::size_t e = std::min(s.find(';', a), s.size());
            std::array<double, 6> w{};
            if (std::sscanf(s.substr(a, e - a).c_str(), "%lf,%lf,%lf,%lf,%lf,%lf", &w[0], &w[1], &w[2], &w[3], &w[4], &w[5]) == 6) { v.push_back(w); }
            a = e + 1;
        }
    }
    if (v.empty()) {
        P3 mn, mx;
        std::size_t n = 0;
        huelle(netz, mn, mx, n);
        const P3 m = (mn + mx) * 0.5;
        const double r = std::max(mx.x - mn.x, mx.y - mn.y);
        v.push_back({m.x - 0.45 * r, m.y - 0.45 * r, mx.z + 0.35 * r, m.x, m.y, m.z});
    }
    return v;
}

// drehen: die Kamera dreht sich je Bild ein Stueck (neu zeichnen, die Szene bleibt); neuaufbau: dazu gilt die Karte je Bild als
// geaendert (sichtStand) - die Szene wird wie nach jeder Bearbeitung neu aufgebaut
Schritt bildzeit(const std::string& was, int bilder, bool drehen, bool neuaufbau = false) {
    auto t = std::make_shared<Uhr::time_point>();
    auto laengstes = std::make_shared<double>(0.0);
    auto summe = std::make_shared<double>(0.0);
    return {"OBJBRUSH: Bildzeit " + was, [=](int b) {
                const auto jetzt = Uhr::now();
                if (b == 0) {
                    *laengstes = 0.0;
                    *summe = 0.0;
                } else {
                    const double ms = std::chrono::duration<double, std::milli>(jetzt - *t).count();
                    *laengstes = std::max(*laengstes, ms);
                    *summe += ms;
                }
                *t = jetzt;
                if (drehen) {
                    ke::Editor& e = ke::editor();
                    karte::Vektor3f w = e.kamera.winkel;
                    w[1] += (b < bilder / 2) ? 0.25F : -0.25F;
                    e.kamera.setzeWinkel(w);
                    ke::schrittWieEingabe();
                    if (neuaufbau) { ++e.sichtStand; }
                }
                if (b < bilder) { return false; }
                zeile(txt("Bildzeit %s: Mittel %.1f ms, laengstes %.1f ms (%d Bilder%s%s)", was.c_str(), *summe / bilder, *laengstes, bilder,
                          drehen ? ", die Kamera dreht sich" : "", neuaufbau ? ", die Szene wird je Bild neu aufgebaut" : ""));
                return true;
            }};
}

// warten mit eigener Zeitgrenze (Sekunden); meldet die Dauer
Schritt warteZeit(const std::string& was, std::function<bool()> fertig, double sekunden) {
    auto t = std::make_shared<Uhr::time_point>();
    Schritt s{"OBJBRUSH: warte auf " + was, [=](int b) {
                  if (b == 0) { *t = Uhr::now(); }
                  const double ms = msSeit(*t);
                  if (fertig()) {
                      zeile(txt("%s nach %.0f ms", was.c_str(), ms));
                      return true;
                  }
                  if (ms > sekunden * 1000.0) {
                      zeile(txt("%s: nach %.0f s nicht fertig", was.c_str(), sekunden));
                      return true;
                  }
                  return false;
              }};
    s.eigeneZeitgrenze = true;
    return s;
}

void fotos(std::vector<Schritt>& s, std::shared_ptr<Lauf> z, const std::string& name) {
    for (std::size_t i = 0; i < 8; ++i) {
        s.push_back({"OBJBRUSH: Kamera " + std::to_string(i + 1) + " (" + name + ")", [=](int b) {
                         if (i >= z->kameras.size()) { return true; }
                         if (b == 0) { kameraSetzen(z->kameras[i]); }
                         return b >= 3;
                     }});
        s.push_back(warteZeit("Texturen der Kamera " + std::to_string(i + 1) + " (" + name + ")", [=] { return i >= z->kameras.size() || ke::kameraBilderFertig(); }, 60.0));
        s.push_back({"OBJBRUSH: Foto " + name + "_k" + std::to_string(i + 1), [=, f = foto("ob_" + name + "_k" + std::to_string(i + 1))](int b) {
                         if (i >= z->kameras.size()) { return true; }
                         return f.tun(b);
                     }});
    }
}

// Alle Teile auf "Brushes": im Fenster je Zeile die Klappliste (einen Knopf fuer alle gibt es nicht) - hier der Zustand dahinter;
// die Vorschau rechnet das Fenster im naechsten Bild
Schritt allePinsel(const std::string& titel) {
    auto t = std::make_shared<Uhr::time_point>();
    Schritt x{"OBJBRUSH " + titel + ": alle Teile auf Brushes, Vorschau", [=](int b) {
                  ke::GeoImportZustand& g = ke::editor().geoImport;
                  if (b == 0) {
                      for (int& w : g.wahl) { w = static_cast<int>(karte::TeilArt::Pinsel); }
                      g.neu = true;
                      *t = Uhr::now();
                      return false;
                  }
                  if (g.neu) { return false; }
                  zeile(txt("[%s] Vorschau fuer alle Teile als Brushes nach %.0f ms (ein Bild, die Oberflaeche steht)", titel.c_str(), msSeit(*t)));
                  return true;
              }};
    x.eigeneZeitgrenze = true;
    return x;
}

std::vector<Schritt> aussen(const std::string& datei) {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto z = std::make_shared<Lauf>();
    z->datei = datei;
    if (const char* k = std::getenv("BHED_OBJBRUSH_SKALA")) { z->skala = static_cast<float>(std::atof(k)); }
    if (const char* k = std::getenv("BHED_OBJBRUSH_UMDREHEN")) { z->umdrehen = std::atoi(k) != 0; }
    const char* ph = std::getenv("BHED_OBJBRUSH_PHASEN");
    const char* tx = std::getenv("BHED_OBJBRUSH_TEXTUREN");
    const std::string texturen = tx != nullptr ? tx : "";
    const std::string phasen = ph != nullptr && *ph != 0 ? ph : (texturen.empty() ? "vorgabe,auto,pinsel" : "vorgabe,auto,pinsel,bilder");
    const auto mit = [&](const char* p) { return ("," + phasen + ",").find(std::string(",") + p + ",") != std::string::npos; };
    const std::string fenster = "###geoimport";
    const auto neueKarte = [] {
        karteDialogeZu();
        ke::optimiererSchliessen();
        ke::editor().karte.undo.alsGespeichertMarkieren();   // sonst fragt New Map, ob gespeichert werden soll
        (void)ke::ausfuehren("NewMap");
        ke::Editor& e = ke::editor();
        e.geoImport = ke::GeoImportZustand{};
        e.kameraE.modus = karte::KameraModus::Textur;
        ++e.sichtStand;
    };
    const auto laden = [z](const char* titel) {
        const platform::ProzessStand vor = platform::prozessStand();
        zeile(txt("[%s] lade %s ...", titel, z->datei.substr(z->datei.find_last_of("/\\") + 1).c_str()));
        const auto t = Uhr::now();
        const bool ok = ke::geoImportLaden(z->datei);
        const double ms = msSeit(t);
        const platform::ProzessStand nach = platform::prozessStand();
        zeile(txt("[%s] geoImportLaden %s nach %.0f ms (die Oberflaeche steht so lange: kein Fortschritt, kein Abbrechen); Speicher privat %.0f -> %.0f MB, Spitze des "
                  "Arbeitssatzes %.0f MB",
                  titel, ok ? "fertig" : "FEHLGESCHLAGEN", ms, static_cast<double>(vor.privatBytes) / 1048576.0, static_cast<double>(nach.privatBytes) / 1048576.0,
                  static_cast<double>(nach.spitzeBytes) / 1048576.0));
        return ok;
    };
    const auto einfuegen = [z](const char* titel) {
        ke::Editor& e = ke::editor();
        z->pinselVorher = tutgeo::weltPinsel().size();
        const auto t = Uhr::now();
        ke::geoImportEinfuegen();
        const double ms = msSeit(t);
        std::size_t modelle = 0;
        for (const auto& en : e.karte.entitaeten()) { modelle += en->wert("classname") == "misc_model" ? 1 : 0; }
        zeile(txt("[%s] Insert nach %.0f ms: %zu Brushes, %zu misc_model gemeldet; in der Karte %zu Brushes mehr, %zu misc_model, gewaehlt %zu, Optimierer offen %d", titel, ms,
                  e.geoImport.letztes.pinsel, e.geoImport.letztes.modelle, tutgeo::weltPinsel().size() - z->pinselVorher, modelle, e.karte.auswahl.anzahl(),
                  ke::optimiererOffen() ? 1 : 0));
    };
    const auto optimierer = [](const std::string& titel) {
        const ke::OptimiererBlick b = ke::optimiererBlick();
        std::string ids;
        for (std::size_t i = 0; i < b.befundIds.size() && i < 20; ++i) {
            ids += " " + b.befundIds[i] + "=" + std::to_string(i < b.befundAnzahl.size() ? b.befundAnzahl[i] : 0);
        }
        std::string grenzen;
        for (const std::string& g : b.grenzenIds) { grenzen += " " + g; }
        zeile(txt("[%s] Optimierer: Ergebnis %d, Pruefung %.0f ms (Start auf dem Hauptfaden %.0f ms), Grenzen ueber %d, knapp %d (%s ), Befunde %d:%s", titel.c_str(),
                  b.hatErgebnis ? 1 : 0, b.ms, b.startGesamtMs, b.grenzenUeber, b.grenzenKnapp, grenzen.c_str(), b.befunde, ids.c_str()));
    };
    const auto undo = [z](const char* titel) {
        ke::Editor& e = ke::editor();
        const auto t = Uhr::now();
        (void)ke::ausfuehren("Undo");
        const double ms = msSeit(t);
        std::size_t modelle = 0;
        for (const auto& en : e.karte.entitaeten()) { modelle += en->wert("classname") == "misc_model" ? 1 : 0; }
        zeile(txt("[%s] ein Undo nach %.0f ms: Brushes %zu (vor dem Insert %zu), misc_model %zu", titel, ms, tutgeo::weltPinsel().size(), z->pinselVorher, modelle));
    };
    // nach einem Insert: auf den Optimierer warten (wenn er aufging), sein Ergebnis, ein Bild, zu; Auswahl weg; die Kameras
    const auto nachInsert = [&](const std::string& titel, const std::string& bild) {
        add(pause(0.3));
        add(warteBis("OBJBRUSH " + titel + ": Spieldaten (mit den Bildern im Import-Ordner) neu gelesen", [] {
            ke::spielPruefen();
            return ke::spielBereit();
        }, 20000));
        add(warteZeit(titel + ": Optimierer fertig", [] { return !ke::optimiererOffen() || (!ke::optimiererLaeuft() && ke::optimiererBlick().hatErgebnis); }, 900.0));
        add(pause(0.5));
        add(foto("ob_" + bild + "_optimierer"));
        add(tu("OBJBRUSH " + titel + ": Optimierer zu, Auswahl weg", [=] {
            if (ke::optimiererOffen()) { optimierer(titel); }
            ke::optimiererSchliessen();
            ke::editor().karte.auswahl.leeren();
            ++ke::editor().sichtStand;
            z->kameras = kamerasFuer(ke::editor().geoImport.netz);
        }));
    };
    // die eingefuegten Brushes vermessen, Bildzeit, alles waehlen und schieben, speichern und neu laden
    const auto pinselMessen = [&](const std::string& titel, const std::string& kartenName) {
        add(tu("OBJBRUSH " + titel + ": Brushes, Abstand zum Netz, Texturkoordinaten, Import-Ordner", [=] {
            const karte::ZerlegOptionen o = zerlegOptionen();
            const Abbild a = abbildLesen();
            pinselBericht(titel, a, o);
            (void)messen(titel, ke::editor().geoImport.netz, o, a, false);
            ordnerBericht(titel);
        }));
        add(bildzeit(titel + ": nach Insert (Brushes), nichts gewaehlt", 60, true));
        add(bildzeit(titel + ": Neuaufbau der Szene (wie nach jeder Bearbeitung)", 12, true, true));
        // wohin die Bildzeit geht: ohne die caulk-Seiten, als Drahtmodell, einfarbig, mit Blick ins Leere (nur das Durchgehen der Szene)
        add(tu("OBJBRUSH " + titel + ": Filter caulk an", [] {
            zeile("Szene: " + ke::kameraSzeneMass());
            ke::filterBefehl("FilterCaulk");
            ++ke::editor().sichtStand;
        }));
        add(pause(0.5));
        add(bildzeit(titel + ": ohne caulk-Seiten (Filter Caulk)", 40, true));
        add(tu("OBJBRUSH " + titel + ": Filter caulk aus, Kamera als Drahtmodell", [] {
            ke::filterBefehl("FilterCaulk");
            ke::editor().kameraE.modus = karte::KameraModus::Draht;
            ++ke::editor().sichtStand;
        }));
        add(pause(0.5));
        add(bildzeit(titel + ": Drahtmodell", 40, true));
        add(tu("OBJBRUSH " + titel + ": Kamera einfarbig (Flat)", [] {
            ke::editor().kameraE.modus = karte::KameraModus::Flach;
            ++ke::editor().sichtStand;
        }));
        add(pause(0.5));
        add(bildzeit(titel + ": einfarbig (Flat)", 40, true));
        add(tu("OBJBRUSH " + titel + ": Kamera wieder mit Texturen, Blick senkrecht nach oben (nichts im Bild)", [] {
            ke::Editor& e = ke::editor();
            e.kameraE.modus = karte::KameraModus::Textur;
            const karte::Vektor3f u = e.kamera.ursprung;
            kameraSetzen({u[0], u[1], u[2], u[0], u[1] + 1.0, u[2] + 1000.0});
        }));
        add(pause(0.5));
        add(bildzeit(titel + ": Blick ins Leere", 40, true));
        add(tu("OBJBRUSH " + titel + ": Kamera zurueck", [=] {
            if (!z->kameras.empty()) { kameraSetzen(z->kameras[0]); }
        }));
        add(pause(0.5));
        add(tu("OBJBRUSH " + titel + ": alles waehlen (InvertSelection), einen Rasterschritt nach rechts, Undo", [=] {
            ke::Editor& e = ke::editor();
            auto t = Uhr::now();
            (void)ke::ausfuehren("InvertSelection");
            const double waehlen = msSeit(t);
            const std::size_t gewaehlt = e.karte.auswahl.anzahl();
            t = Uhr::now();
            (void)ke::ausfuehren("SelectNudgeRight");
            const double schieben = msSeit(t);
            t = Uhr::now();
            (void)ke::ausfuehren("Undo");
            const double zurueck = msSeit(t);
            zeile(txt("[%s] alles waehlen %.0f ms (%zu gewaehlt), um einen Rasterschritt schieben %.0f ms, Undo %.0f ms", titel.c_str(), waehlen, gewaehlt, schieben, zurueck));
        }));
        add(bildzeit(titel + ": nach Insert (Brushes), alles gewaehlt", 30, true));
        add(tu("OBJBRUSH " + titel + ": speichern, neu laden, vergleichen", [=] {
            ke::Editor& e = ke::editor();
            e.karte.auswahl.leeren();
            const std::string pfad = stufe2::laufDatei(kartenName.c_str());
            const Abbild vorher = abbildLesen();
            z->sig = signatur(vorher);
            auto t = Uhr::now();
            const bool gespeichert = ke::karteSpeichernUnter(pfad);
            const double speichern = msSeit(t);
            std::error_code ec;
            const auto bytes = std::filesystem::file_size(std::filesystem::path(pfad), ec);
            t = Uhr::now();
            const bool geladen = ke::karteOeffnen(pfad);
            const double ladenMs = msSeit(t);
            const Abbild nachher = abbildLesen();
            const std::vector<std::string> sig2 = signatur(nachher);
            std::vector<std::string> nurVor, nurNach;
            std::set_difference(z->sig.begin(), z->sig.end(), sig2.begin(), sig2.end(), std::back_inserter(nurVor));
            std::set_difference(sig2.begin(), sig2.end(), z->sig.begin(), z->sig.end(), std::back_inserter(nurNach));
            zeile(txt("[%s] Rundlauf %s: gespeichert %d nach %.0f ms (%lld Bytes), neu geladen %d nach %.0f ms; Brushes %zu -> %zu, Seiten %zu -> %zu; Seiten nur "
                      "vorher %zu, nur nachher %zu (Ebene, Shader, Ecken auf 0,1, st auf 0,01)",
                      titel.c_str(), kartenName.c_str(), gespeichert ? 1 : 0, speichern, static_cast<long long>(bytes), geladen ? 1 : 0, ladenMs, vorher.kloetze.size(),
                      nachher.kloetze.size(), vorher.seiten.size(), nachher.seiten.size(), nurVor.size(), nurNach.size()));
            // dieselbe Seite vorher und nachher (Brush und Seite in derselben Reihenfolge): groesste Verschiebung einer Ecke und groesste
            // Abweichung der Texturkoordinaten an der naechsten Ecke, bis auf ganze Wiederholungen, in Texeln eines Bilds von 256
            double lageMax = 0, stMax = 0;
            std::size_t stUeber = 0, verglichen = 0;
            for (std::size_t i = 0; i < vorher.seiten.size() && i < nachher.seiten.size(); ++i) {
                const Seite& a = vorher.seiten[i];
                const Seite& b = nachher.seiten[i];
                if (a.shader != b.shader || a.w.size() != b.w.size() || a.w.empty()) { continue; }
                ++verglichen;
                double ganzU = 0, ganzV = 0, seiteMax = 0;
                for (std::size_t k = 0; k < a.w.size(); ++k) {
                    std::size_t naechste = 0;
                    double best = 1e30;
                    for (std::size_t m = 0; m < b.w.size(); ++m) {
                        const double dd = laenge(a.w[k] - b.w[m]);
                        if (dd < best) {
                            best = dd;
                            naechste = m;
                        }
                    }
                    lageMax = std::max(lageMax, best);
                    const double du = b.st[naechste][0] - a.st[k][0], dv = b.st[naechste][1] - a.st[k][1];
                    if (k == 0) {
                        ganzU = std::round(du);
                        ganzV = std::round(dv);
                    }
                    seiteMax = std::max(seiteMax, 256.0 * std::max(std::fabs(du - ganzU), std::fabs(dv - ganzV)));
                }
                stMax = std::max(stMax, seiteMax);
                stUeber += seiteMax > 0.5 ? 1 : 0;
            }
            zeile(txt("[%s] Rundlauf je Seite (%zu verglichen): groesste Verschiebung einer Ecke %.5f Einheiten, groesste Abweichung der Texturkoordinaten %.4f Texel "
                      "(bei 256), Seiten ueber ein halbes Texel %zu",
                      titel.c_str(), verglichen, lageMax, stMax, stUeber));
        }));
        add(pause(0.5));
    };

    add(tu("OBJBRUSH: Fenster (Zeichenflaeche mindestens 1920 x 1080), Karten-Editor", [] {
        (void)platform::hauptfensterGroesse(1960, 1150);
        g_app->leftMode = 3;
    }));
    add(warteBis("OBJBRUSH: Spieldaten geladen", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    add(tu("OBJBRUSH: Anordnung Regular, neue Karte", [neueKarte] {
        ke::Editor& e = ke::editor();
        e.anordnung = karte::befehle::Anordnung::Regular;
        e.anzeige = ke::Anzeige{};
        neueKarte();
        zeile(txt("Kartenformat %d (0 Quake3 axial, 1 Brush Primitives, 2 Valve 220), Spiel bereit %d", static_cast<int>(e.karte.kontext.format), ke::spielBereit() ? 1 : 0));
    }));
    add(pause(0.5));
    add(tu("OBJBRUSH: die Kamera gross (MaximizeView, das Feld rechts oben)", [] {
        ke::Editor& e = ke::editor();
        e.mausX = 100000;
        e.mausY = 0;
        ke::maximierenUmschalten();
    }));
    add(pause(0.5));
    add(tu("OBJBRUSH: Groesse der Kamera", [] {
        const ke::KameraFenster& kf = ke::editor().kamFenster;
        const ImVec2 d = ImGui::GetIO().DisplaySize;
        zeile(txt("Zeichenflaeche %.0f x %.0f, Kamera %d x %d", static_cast<double>(d.x), static_cast<double>(d.y), kf.breite, kf.hoehe));
    }));

    // vorgabe: nichts angefasst - was der Nutzer bekommt, der die Datei waehlt und Insert drueckt
    if (mit("vorgabe")) {
        add(tu("OBJBRUSH vorgabe: laden mit den Vorgaben des Fensters", [=] {
            if (laden("vorgabe")) { teileBericht("vorgabe"); }
        }));
        add(pause(0.5));
        add(foto("ob_vorgabe_dialog"));
        add(bildzeit("vorgabe: mit offenem Import-Fenster", 30, false));
        add(tu("OBJBRUSH vorgabe: Insert", [=] { einfuegen("vorgabe"); }));
        nachInsert("vorgabe", "vorgabe");
        add(tu("OBJBRUSH vorgabe: Brushes, Import-Ordner; Kamera auf die Uebersicht", [=] {
            pinselBericht("vorgabe", abbildLesen(), zerlegOptionen());
            ordnerBericht("vorgabe");
            z->kameras.resize(1);   // die genannten Kameras gelten fuer den Massstab des Laufs
            P3 mn, mx;
            std::size_t n = 0;
            huelle(ke::editor().geoImport.netz, mn, mx, n);
            const P3 m = (mn + mx) * 0.5;
            const double r = std::max(mx.x - mn.x, mx.y - mn.y);
            z->kameras[0] = {m.x - 0.45 * r, m.y - 0.45 * r, mx.z + 0.35 * r, m.x, m.y, m.z};
            kameraSetzen(z->kameras[0]);
        }));
        add(pause(1.0));
        add(foto("ob_vorgabe_ergebnis"));
        add(tu("OBJBRUSH vorgabe: ein Undo", [=] {
            undo("vorgabe");
            neueKarte();
        }));
        add(pause(0.3));
    }

    // auto: der Massstab ins Feld getippt, alles Auto
    if (mit("auto")) {
        add(tu("OBJBRUSH auto: laden", [=] {
            ke::editor().geoImport.umdrehen = z->umdrehen;
            (void)laden("auto");
        }));
        add(pause(0.3));
        if (z->skala > 0.0F) {
            add(klick(std::string(ke::trK(Str::KeGiSkala)) + "##giskala", fenster));
            add(tasteKombi(ImGuiMod_Ctrl | ImGuiKey_A, "Strg+A (Massstab waehlen)"));
            add(tippe(karte::zahlText(z->skala)));
            add(tu("OBJBRUSH auto: Zeitmarke vor Enter", [z] { z->marke = Uhr::now(); }));
            add(taste(ImGuiKey_Enter, "Enter"));
            add(tu("OBJBRUSH auto: Massstab getippt", [z] {
                const ke::GeoImportZustand& g = ke::editor().geoImport;
                zeile(txt("[auto] Massstab %s getippt und Enter: Feld %g, neu gelesen und Vorschau nach hoechstens %.0f ms (mit den Bildern des Tastendrucks)",
                          karte::zahlText(z->skala).c_str(), static_cast<double>(g.skala), msSeit(z->marke)));
            }));
        }
        add(tu("OBJBRUSH auto: Tabelle", [] { teileBericht("auto"); }));
        add(pause(0.5));
        add(foto("ob_auto_dialog"));
        add(bildzeit("auto: mit offenem Import-Fenster", 30, false));
        add(tu("OBJBRUSH auto: Insert", [=] { einfuegen("auto"); }));
        nachInsert("auto", "auto");
        add(tu("OBJBRUSH auto: Brushes, Abstand der Clip-Brushes, Import-Ordner", [=] {
            const karte::ZerlegOptionen o = zerlegOptionen();
            const Abbild a = abbildLesen();
            pinselBericht("auto", a, o);
            (void)messen("auto", ke::editor().geoImport.netz, o, a, true);
            ordnerBericht("auto");
        }));
        fotos(s, z, "auto");
        add(bildzeit("auto: nach Insert", 60, true));
        add(tu("OBJBRUSH auto: ein Undo", [=] {
            undo("auto");
            neueKarte();
        }));
        add(pause(0.3));
    }

    // pinsel: alle Teile als Brushes
    if (mit("pinsel")) {
        add(tu("OBJBRUSH pinsel: laden mit dem Massstab", [=] {
            if (z->skala > 0.0F) { ke::editor().geoImport.skala = z->skala; }
            ke::editor().geoImport.umdrehen = z->umdrehen;
            (void)laden("pinsel");
        }));
        add(pause(0.3));
        add(allePinsel("pinsel"));
        add(tu("OBJBRUSH pinsel: Tabelle", [] { teileBericht("pinsel"); }));
        add(pause(0.5));
        add(foto("ob_pinsel_dialog"));
        add(tu("OBJBRUSH pinsel: Insert", [=] { einfuegen("pinsel"); }));
        nachInsert("pinsel", "pinsel");
        fotos(s, z, "pinsel");
        pinselMessen("pinsel", "objbrush_pinsel.map");
        add(tu("OBJBRUSH pinsel: neue Karte", [=] { neueKarte(); }));
    }

    // bilder: EIN Laden; erst wie es ist (Auto, das Netz als misc_model), dann die Bilder der Datei unter den Shadernamen in den
    // Import-Ordner (was ein Import taete, der die Texturen mitnimmt) - das misc_model ist dann das Original, vom Editor gezeichnet;
    // danach dasselbe Netz als Brushes, Bilder aus denselben Kameras
    if (mit("bilder")) {
        add(tu("OBJBRUSH bilder: laden mit dem Massstab, alles Auto", [=] {
            ke::GeoImportZustand& g = ke::editor().geoImport;
            if (z->skala > 0.0F) { g.skala = z->skala; }
            g.umdrehen = z->umdrehen;
            if (laden("bilder/auto")) { teileBericht("bilder/auto"); }
        }));
        add(pause(0.5));
        add(foto("ob_bilder_dialog_auto"));
        add(bildzeit("bilder/auto: mit offenem Import-Fenster", 30, false));
        add(tu("OBJBRUSH bilder: Insert (Auto)", [=] { einfuegen("bilder/auto"); }));
        nachInsert("bilder/auto", "bilder_auto");
        add(tu("OBJBRUSH bilder: Clip-Brushes, Import-Ordner", [=] {
            const karte::ZerlegOptionen o = zerlegOptionen();
            const Abbild a = abbildLesen();
            pinselBericht("bilder/auto", a, o);
            (void)messen("bilder/auto", ke::editor().geoImport.netz, o, a, true);
            ordnerBericht("bilder/auto");
        }));
        add(tu("OBJBRUSH bilder: Filter Clips an (die Clip-Brushes liegen auf dem Modell)", [] {
            ke::filterBefehl("FilterClips");
            ++ke::editor().sichtStand;
        }));
        add(pause(0.5));
        fotos(s, z, "modell");
        add(bildzeit("bilder/auto: nur das Modell (Clip-Brushes ausgeblendet)", 40, true));
        add(tu("OBJBRUSH bilder: Filter Clips aus", [] {
            ke::filterBefehl("FilterClips");
            ++ke::editor().sichtStand;
        }));
        add(bildzeit("bilder/auto: nach Insert", 60, true));
        if (!texturen.empty()) {
            add(tu("OBJBRUSH bilder: die Bilder unter den Shadernamen in den Import-Ordner des Laufs, Suchpfad neu", [=] {
                std::size_t ab = 0, kopiert = 0;
                while (ab < texturen.size()) {
                    const std::size_t bis = std::min(texturen.find(';', ab), texturen.size());
                    const std::string paar = texturen.substr(ab, bis - ab);
                    ab = bis + 1;
                    const std::size_t gleich = paar.find('=');
                    if (gleich == std::string::npos) { continue; }
                    const std::filesystem::path quelle(paar.substr(gleich + 1));
                    const std::filesystem::path ziel = std::filesystem::path(platform::settingsDirectory()) / "import" / (paar.substr(0, gleich) + quelle.extension().string());
                    std::error_code ec;
                    std::filesystem::create_directories(ziel.parent_path(), ec);
                    kopiert += std::filesystem::copy_file(quelle, ziel, std::filesystem::copy_options::overwrite_existing, ec) ? 1 : 0;
                }
                ke::editor().spielKennung.clear();   // den Suchpfad neu lesen (EnginePath_Realise), wie nach einem abgelegten Modell
                zeile(txt("[bilder] %zu Bilder in den Import-Ordner gelegt", kopiert));
                ordnerBericht("bilder");
            }));
            add(pause(0.5));
            add(warteBis("OBJBRUSH bilder: Spieldaten neu geladen", [] {
                ke::spielPruefen();
                return ke::spielBereit();
            }, 20000));
            add(pause(1.0));
            fotos(s, z, "ref_modell");
        }
        add(tu("OBJBRUSH bilder: ein Undo; neue Karte, das gelesene Netz bleibt im Fenster (kein zweites Lesen)", [=] {
            undo("bilder/auto");
            ke::GeoImportZustand merk = std::move(ke::editor().geoImport);
            neueKarte();
            ke::editor().geoImport = std::move(merk);
            ke::editor().geoImport.offen = true;
        }));
        add(pause(0.3));
        add(allePinsel("bilder/pinsel"));
        add(tu("OBJBRUSH bilder: Tabelle", [] { teileBericht("bilder/pinsel"); }));
        add(pause(0.5));
        add(foto("ob_bilder_dialog_pinsel"));
        add(tu("OBJBRUSH bilder: Insert (Brushes)", [=] { einfuegen("bilder/pinsel"); }));
        nachInsert("bilder/pinsel", "bilder_pinsel");
        fotos(s, z, "pinsel_mit_caulk");
        // fuer den Vergleich mit dem Modell ohne die caulk-Seiten (Rueckseiten und Raender der Prismen; im Spiel unsichtbar)
        add(tu("OBJBRUSH bilder: Filter caulk an", [] {
            ke::filterBefehl("FilterCaulk");
            ++ke::editor().sichtStand;
        }));
        add(pause(0.5));
        fotos(s, z, "ref_pinsel");
        add(tu("OBJBRUSH bilder: Filter caulk aus", [] {
            ke::filterBefehl("FilterCaulk");
            ++ke::editor().sichtStand;
        }));
        add(pause(0.5));
        pinselMessen("bilder/pinsel", "objbrush_bilder.map");
    }
    add(tu("OBJBRUSH: Ende - neue Karte, Import wie vorgegeben", [neueKarte] {
        neueKarte();
        zeile("Ende");
    }));
    return s;
}

// -----------------------------------------------------------------------------------------------------------------------
// Der Teil mit eigener kleiner Datei (laeuft immer): eine Strasse, wie aus einem Spiel geholt - Y oben, die Dreiecke laufen
// verkehrt herum, je Kachel eigene Punkte und ein Feld eines Atlas, ein Zaun mit Loechern im Bild, eine geschlossene Kiste, eine
// Linie. Geprueft wird, was an der grossen Karte falsch war: der Umlauf wird erkannt; die Bilder der Datei kommen in den
// Import-Ordner und heissen wie ihr Shader; Kacheln, deren Abbildung springt, bleiben getrennte Brushes; die Texturkoordinaten des
// Editors sind die der Datei - in jedem Kartenformat; das Bild mit Loechern bekommt alphaFunc; speichern und neu laden aendert
// nichts; ein Undo nimmt alles zurueck.
namespace eigen {

std::string ordner() { return stufe2::laufDatei("objbrush_eigen"); }
std::string datei() { return ordner() + "\\strasse.obj"; }
const char* const kShader = "textures/import/strasse/atlas";

// Atlas 8 x 8: links oben A, rechts oben B, links unten C, rechts unten D (Gitter: jeder zweite Bildpunkt durchsichtig)
constexpr unsigned char kFeld[4][3] = {{200, 120, 60}, {60, 120, 220}, {70, 180, 80}, {230, 220, 90}};
std::string atlasTga() {
    std::vector<unsigned char> p(8 * 8 * 4, 255);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const int feld = (x >= 4 ? 1 : 0) + (y >= 4 ? 2 : 0);
            const std::size_t i = static_cast<std::size_t>((y * 8 + x) * 4);
            p[i] = kFeld[feld][0];
            p[i + 1] = kFeld[feld][1];
            p[i + 2] = kFeld[feld][2];
            p[i + 3] = (feld == 3 && (x + y) % 2 == 0) ? 0 : 255;
        }
    }
    const std::vector<unsigned char> t = image::encodeTga(p.data(), 8, 8);
    return std::string(t.begin(), t.end());
}

// Die .obj: Flaechen in Q3-Koordinaten (z oben) von aussen gegen den Uhrzeiger angegeben, geschrieben mit Y oben (x, z, -y) und
// im Uhrzeigersinn - wie die geholte Karte. feld: 0 A, 1 B, 2 C, 3 D.
struct Schreiber {
    std::string text = "# JK Studio self-test OBJBRUSH\nmtllib strasse.mtl\n";
    int punkte = 0;
    void viereck(const std::array<std::array<double, 3>, 4>& e, int feld) {
        const double s0 = (feld & 1) != 0 ? 0.5 : 0.0, t0 = (feld & 2) != 0 ? 0.5 : 0.0;
        const double st[4][2] = {{s0, t0 + 0.5}, {s0 + 0.5, t0 + 0.5}, {s0 + 0.5, t0}, {s0, t0}};   // unten links, unten rechts, oben rechts, oben links
        for (std::size_t i = 0; i < 4; ++i) {
            char z[200];
            std::snprintf(z, sizeof(z), "v %g %g %g\nvt %g %g\n", e[i][0], e[i][2], -e[i][1], st[i][0], 1.0 - st[i][1]);
            text += z;
        }
        const int b = punkte + 1;
        punkte += 4;
        char z[200];   // (0 1 2) und (0 2 3) umgedreht
        std::snprintf(z, sizeof(z), "f %d/%d %d/%d %d/%d\nf %d/%d %d/%d %d/%d\n", b + 2, b + 2, b + 1, b + 1, b, b, b + 3, b + 3, b + 2, b + 2, b, b);
        text += z;
    }
};

void schreiben() {
    Schreiber s;
    s.text += "o Boden\nusemtl Stein\n";
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            const double x0 = 64.0 * x, y0 = 64.0 * y;
            s.viereck({{{x0, y0, 0}, {x0 + 64, y0, 0}, {x0 + 64, y0 + 64, 0}, {x0, y0 + 64, 0}}}, (x + y) % 2);
        }
    }
    s.text += "o Zaun\nusemtl Stein\n";   // steht bei y = 256, schaut nach -y
    s.viereck({{{64, 256, 0}, {128, 256, 0}, {128, 256, 64}, {64, 256, 64}}}, 3);
    s.text += "o Kiste\nusemtl Stein\n";   // 32 x 32 x 32 auf dem Boden
    const double a = 160, b = 192, c = 96, d = 128;
    s.viereck({{{a, c, 0}, {b, c, 0}, {b, c, 32}, {a, c, 32}}}, 2);    // vorn (-y)
    s.viereck({{{b, d, 0}, {a, d, 0}, {a, d, 32}, {b, d, 32}}}, 2);    // hinten
    s.viereck({{{b, c, 0}, {b, d, 0}, {b, d, 32}, {b, c, 32}}}, 2);    // rechts
    s.viereck({{{a, d, 0}, {a, c, 0}, {a, c, 32}, {a, d, 32}}}, 2);    // links
    s.viereck({{{a, c, 32}, {b, c, 32}, {b, d, 32}, {a, d, 32}}}, 2);  // oben
    s.viereck({{{a, d, 0}, {b, d, 0}, {b, c, 0}, {a, c, 0}}}, 2);      // unten
    s.text += "l 1 2\n";
    stufe2::testDateiSchreiben(datei(), s.text);
    stufe2::testDateiSchreiben(ordner() + "\\strasse.mtl", "newmtl Stein\nKd 0.8 0.8 0.8\nmap_Kd atlas.tga\n");
    stufe2::testDateiSchreiben(ordner() + "\\atlas.tga", atlasTga());
}

void neueKarte(int format) {
    karteDialogeZu();
    ke::optimiererSchliessen();
    ke::Editor& e = ke::editor();
    e.karte.undo.alsGespeichertMarkieren();
    (void)ke::ausfuehren("NewMap");
    e.karte.kontext.format = static_cast<karte::PinselFormat>(format);
    e.geoImport = ke::GeoImportZustand{};
    e.geoImport.optimierer = false;
    e.kameraE.modus = karte::KameraModus::Textur;
    ++e.sichtStand;
}

// Das Feld des Atlas, dessen Farbe dem Bildpunkt in der Mitte der Kamera am naechsten ist (-1: kein Bild)
int feldInDerMitte() {
    const ke::KameraFenster& f = ke::editor().kamFenster;
    unsigned char p[4] = {0, 0, 0, 0};
    if (!ke::kameraPixel(f.breite / 2, f.hoehe / 2, p)) { return -1; }
    int best = -1;
    double bestD = 1e30;
    for (int i = 0; i < 4; ++i) {
        // die Kamera schattiert nach der Richtung der Flaeche: die Farbe bis auf die Helligkeit vergleichen
        const double hell = (p[0] + p[1] + p[2] + 1.0) / (kFeld[i][0] + kFeld[i][1] + kFeld[i][2] + 1.0);
        double dd = 0;
        for (int k = 0; k < 3; ++k) { dd += std::fabs(p[k] - hell * kFeld[i][k]); }
        if (dd < bestD) {
            bestD = dd;
            best = i;
        }
    }
    diag::detail("Knopftest: OBJBRUSH - Mitte der Kamera " + std::to_string(p[0]) + " " + std::to_string(p[1]) + " " + std::to_string(p[2]) + " -> Feld " + std::to_string(best));
    return best;
}

// laden, alle Teile als Brushes, einfuegen, pruefen - in einem Kartenformat
void formatSchritte(std::vector<Schritt>& s, int format, const std::string& name) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("OBJBRUSH " + name + ": neue Karte in diesem Format, die Datei oeffnen", [=] {
        neueKarte(format);
        if (!ke::geoImportLaden(datei())) { meldeFehler("OBJBRUSH: strasse.obj nicht lesbar"); }
    }));
    add(pause(0.3));
    add(allePinsel(name));
    add(pruefe("OBJBRUSH " + name + ": Vorschau - die 16 Kacheln sind 4 Brushes (je Reihe laeuft die Abbildung durch, von Reihe zu Reihe springt sie), der Zaun "
               "einer, die geschlossene Kiste einer mit sechs Seiten", [] {
        const ke::GeoImportZustand& z = ke::editor().geoImport;
        if (z.vorschau.size() != 3) { return false; }
        diag::detail("Knopftest: OBJBRUSH - Vorschau " + std::to_string(z.vorschau[0].pinsel.size()) + " / " + std::to_string(z.vorschau[1].pinsel.size()) + " / " +
                     std::to_string(z.vorschau[2].pinsel.size()));
        return z.vorschau[0].pinsel.size() == 4 && z.vorschau[1].pinsel.size() == 1 && z.vorschau[2].geschlossen && z.vorschau[2].pinsel.size() == 1 &&
               z.vorschau[2].pinsel[0].seiten.size() == 6;
    }));
    add(tu("OBJBRUSH " + name + ": Insert", [] { ke::geoImportEinfuegen(); }));
    add(pause(0.3));
    add(warteBis("OBJBRUSH " + name + ": Spieldaten mit dem Import-Ordner neu gelesen", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    add(tu("OBJBRUSH " + name + ": Auswahl weg, Kamera senkrecht ueber die erste Kachel", [] {
        ke::editor().karte.auswahl.leeren();
        kameraSetzen({32, 31, 120, 32, 32, 0});
    }));
    add(warteBis("OBJBRUSH " + name + ": Texturen geladen", [] { return ke::kameraBilderFertig(); }, 6000));
    add(pause(0.5));
    add(pruefe("OBJBRUSH " + name + ": 6 Brushes; das Bild der Datei wird gezeigt (kein Ersatzbild)", [] {
        const int ersatz = ke::kameraBildErsatz(kShader);
        diag::detail("Knopftest: OBJBRUSH - Brushes " + std::to_string(tutgeo::weltPinsel().size()) + ", Ersatzbild " + std::to_string(ersatz));
        return tutgeo::weltPinsel().size() == 6 && ersatz == 0;
    }));
    add(pruefe("OBJBRUSH " + name + ": keine Loecher, der Shader des Bilds, Texturkoordinaten wie die Datei (unter einem halben Texel bei 256)", [=] {
        const karte::ZerlegOptionen o = zerlegOptionen();
        const Mass m = messen(name, ke::editor().geoImport.netz, o, abbildLesen(), false);
        return m.proben > 0 && m.lochProzent == 0.0 && m.falscherShaderProzent == 0.0 && m.uvFalschProzent == 0.0 && m.uvGroesster < 0.5 && m.ueberstandProzent == 0.0;
    }));
    add(pruefe("OBJBRUSH " + name + ": die erste Kachel zeigt Feld A", [] { return feldInDerMitte() == 0; }));
    add(tu("OBJBRUSH " + name + ": Kamera ueber die zweite Kachel", [] { kameraSetzen({96, 31, 120, 96, 32, 0}); }));
    add(pause(0.5));
    add(pruefe("OBJBRUSH " + name + ": die zweite Kachel zeigt Feld B (vorher lag hier die Fortsetzung von A)", [] { return feldInDerMitte() == 1; }));
    add(tu("OBJBRUSH " + name + ": Kamera ueber die Kiste", [] { kameraSetzen({176, 111, 120, 176, 112, 0}); }));
    add(pause(0.5));
    add(pruefe("OBJBRUSH " + name + ": die Kiste zeigt oben Feld C", [] { return feldInDerMitte() == 2; }));
    auto sig = std::make_shared<std::vector<std::string>>();
    add(tu("OBJBRUSH " + name + ": speichern", [=] {
        *sig = signatur(abbildLesen());
        (void)ke::karteSpeichernUnter(stufe2::laufDatei(("objbrush_eigen_" + name + ".map").c_str()));
    }));
    add(pruefe("OBJBRUSH " + name + ": neu geladen - dieselben Seiten (Ebene, Shader, Ecken, Texturkoordinaten)", [=] {
        if (!ke::karteOeffnen(stufe2::laufDatei(("objbrush_eigen_" + name + ".map").c_str()))) { return false; }
        const std::vector<std::string> nach = signatur(abbildLesen());
        std::vector<std::string> anders;
        std::set_symmetric_difference(sig->begin(), sig->end(), nach.begin(), nach.end(), std::back_inserter(anders));
        if (!anders.empty()) { diag::detail("Knopftest: OBJBRUSH - anders: " + anders[0].substr(0, 300)); }
        return !sig->empty() && anders.empty();
    }));
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto typVorher = std::make_shared<int>(1);
    add(tu("OBJBRUSH: die eigene kleine Karte schreiben (strasse.obj, .mtl, atlas.tga), Karten-Editor", [=] {
        schreiben();
        g_app->leftMode = 3;
        *typVorher = ke::editor().pinselTyp;
    }));
    add(warteBis("OBJBRUSH: Spieldaten geladen", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    add(tu("OBJBRUSH: neue Karte (Brush Primitives, die Vorgabe), die Datei oeffnen", [] {
        neueKarte(1);
        if (!ke::geoImportLaden(datei())) { meldeFehler("OBJBRUSH: strasse.obj nicht lesbar"); }
    }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH: drei Teile; der Umlauf ist erkannt (die Boeden zeigten nach unten) - das Kaestchen ist gesetzt, die Boeden zeigen nach oben", [] {
        const ke::GeoImportZustand& z = ke::editor().geoImport;
        return z.offen && z.netz.teile.size() == 3 && z.umlaufErkannt && z.umdrehen && karte::umlaufRichtung(z.netz) == 1;
    }));
    add(pruefe("OBJBRUSH: ein Bild aus der Datei, Shader textures/import/strasse/atlas, 8 x 8, mit Ausschnitt (der Zaun liegt auf den Loechern): Skript mit alphaFunc", [] {
        const ke::GeoImportZustand& z = ke::editor().geoImport;
        if (z.bilder.bilder.size() != 1) { return false; }
        const karte::ImportBild& b = z.bilder.bilder[0];
        diag::detail("Knopftest: OBJBRUSH - Bild " + b.shader + " " + b.pfad + " Skript " + z.bilder.skriptPfad);
        return b.shader == kShader && b.pfad == std::string(kShader) + ".tga" && b.breite == 8 && b.hoehe == 8 && b.ausschnitt &&
               z.bilder.skriptPfad == "shaders/strasse_import.shader" && z.bilder.skript.find("alphaFunc GE128") != std::string::npos;
    }));
    add(pruefe("OBJBRUSH: Auto - die offenen Teile werden Modell + Clip, die Kiste Brushes; der Boden braucht als Clip hoechstens vier Brushes statt sechzehn", [] {
        const ke::GeoImportZustand& z = ke::editor().geoImport;
        return z.vorschau.size() == 3 && z.vorschau[0].art == karte::TeilArt::ModellClip && !z.vorschau[0].pinsel.empty() && z.vorschau[0].pinsel.size() <= 4 &&
               z.vorschau[1].art == karte::TeilArt::ModellClip && z.vorschau[2].art == karte::TeilArt::Pinsel;
    }));
    // das Fenster fuer ganze Karten: alle Zeilen auf einmal, die Summe, der Massstab ueber die laengste Seite
    add(klickAn("OBJBRUSH: Klappliste Alle Teile als", stufe2::klappOrt("##gialle")));
    add(pause(0.3));
    add(klick(ke::trK(Str::KeGiPinsel), "##Combo"));
    add(pause(0.3));
    add(pruefe("OBJBRUSH: Alle Teile als Brushes - jede Zeile steht auf Brushes, zusammen 6 Brushes", [] {
        const ke::GeoImportZustand& z = ke::editor().geoImport;
        std::size_t pinsel = 0;
        bool alle = z.vorschau.size() == 3;
        for (std::size_t i = 0; i < z.vorschau.size(); ++i) {
            alle = alle && z.wahl[i] == static_cast<int>(karte::TeilArt::Pinsel) && z.vorschau[i].art == karte::TeilArt::Pinsel;
            pinsel += z.vorschau[i].pinsel.size();
        }
        return alle && pinsel == 6;
    }));
    add(klick(std::string(ke::trK(Str::KeObLaengste)) + "##gilaengste", "###geoimport"));
    add(tasteKombi(ImGuiMod_Ctrl | ImGuiKey_A, "Strg+A (laengste Seite waehlen)"));
    add(tippe("512"));
    add(taste(ImGuiKey_Enter, "Enter"));
    add(pause(0.3));
    add(pruefe("OBJBRUSH: Laengste Seite 512 getippt - der Massstab ist 2, die Strasse 512 breit, Umlauf und Wahl bleiben", [] {
        const ke::GeoImportZustand& z = ke::editor().geoImport;
        double mn = 1e30, mx = -1e30;
        for (const karte::ImportTeil& teil : z.netz.teile) {
            for (const karte::ImportPunkt& q : teil.punkte) {
                mn = std::min(mn, q.x);
                mx = std::max(mx, q.x);
            }
        }
        diag::detail("Knopftest: OBJBRUSH - Massstab " + std::to_string(z.skala) + ", Breite " + std::to_string(mx - mn));
        return std::fabs(z.skala - 2.0F) < 1e-4F && std::fabs((mx - mn) - 512.0) < 0.01 && z.umdrehen && karte::umlaufRichtung(z.netz) == 1 && !z.wahl.empty() &&
               z.wahl[0] == static_cast<int>(karte::TeilArt::Pinsel);
    }));
    formatSchritte(s, 1, "bp");
    add(pruefe("OBJBRUSH: im Import-Ordner liegen das Bild unter dem Shadernamen, noch einmal als ..._a (fuer q3map2) und das Skript - aber keine shaderlist.txt "
               "(mit ihr laedt der Editor nur noch die genannten Skripte)", [] {
        const std::filesystem::path w = std::filesystem::path(platform::settingsDirectory()) / "import";
        std::error_code ec;
        return std::filesystem::is_regular_file(w / (std::string(kShader) + ".tga"), ec) && std::filesystem::is_regular_file(w / (std::string(kShader) + "_a.tga"), ec) &&
               std::filesystem::is_regular_file(w / "shaders" / "strasse_import.shader", ec) && !std::filesystem::exists(w / "shaders" / "shaderlist.txt", ec);
    }));
    // Auto: das Netz bleibt ein Modell - es zeigt die Bilder der Datei (mit einer shaderlist.txt im Import-Ordner zeigte es "SHADER NOT FOUND")
    add(tu("OBJBRUSH: neue Karte, oeffnen, alles Auto, Insert; Clip-Brushes ausblenden, Kamera ueber die erste Kachel", [] {
        neueKarte(1);
        (void)ke::geoImportLaden(datei());
        ke::geoImportEinfuegen();
        ke::editor().karte.auswahl.leeren();
        ke::filterBefehl("FilterClips");
        kameraSetzen({32, 31, 120, 32, 32, 0});
    }));
    add(pause(0.3));
    add(warteBis("OBJBRUSH: Spieldaten neu gelesen (Modell)", [] {
        ke::spielPruefen();
        return ke::spielBereit();
    }, 20000));
    add(warteBis("OBJBRUSH: Texturen geladen (Modell)", [] { return ke::kameraBilderFertig(); }, 6000));
    add(pause(1.0));
    add(pruefe("OBJBRUSH: das Modell (misc_model models/import/strasse.obj) zeigt ueber der ersten Kachel Feld A", [] { return feldInDerMitte() == 0; }));
    add(tu("OBJBRUSH: Kamera ueber die zweite Kachel (Modell)", [] { kameraSetzen({96, 31, 120, 96, 32, 0}); }));
    add(pause(0.5));
    add(pruefe("OBJBRUSH: das Modell zeigt ueber der zweiten Kachel Feld B", [] { return feldInDerMitte() == 1; }));
    add(tu("OBJBRUSH: Clip-Brushes wieder zeigen", [] {
        ke::filterBefehl("FilterClips");
        ++ke::editor().sichtStand;
    }));
    formatSchritte(s, 0, "axial");
    formatSchritte(s, 2, "valve220");
    // winziger Massstab (die Kacheln 0,26 Einheiten): was eingefuegt wird, sind Brushes mit Flaechen - keine entarteten
    add(tu("OBJBRUSH: neue Karte, Massstab 0,004, alles als Brushes, Insert", [] {
        neueKarte(1);
        ke::editor().geoImport.skala = 0.004F;
        (void)ke::geoImportLaden(datei());
        for (int& w : ke::editor().geoImport.wahl) { w = static_cast<int>(karte::TeilArt::Pinsel); }
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(tu("OBJBRUSH: Insert (winzig)", [] { ke::geoImportEinfuegen(); }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH: winziger Massstab - kein entarteter Brush in der Karte, jeder hat mindestens vier Seiten mit Flaeche", [] {
        const Abbild a = abbildLesen();
        std::size_t entartet = 0, vorschau = 0;
        for (const Klotz& k : a.kloetze) { entartet += (k.entartet || k.anzahl < 4) ? 1 : 0; }
        for (const karte::TeilErgebnis& r : ke::editor().geoImport.vorschau) { vorschau += r.pinsel.size(); }
        diag::detail("Knopftest: OBJBRUSH - winzig: Vorschau " + std::to_string(vorschau) + ", in der Karte " + std::to_string(a.kloetze.size()) + ", entartet " +
                     std::to_string(entartet));
        return entartet == 0;
    }));
    // ein Undo nimmt den ganzen Import zurueck
    auto vorher = std::make_shared<std::size_t>(0);
    add(tu("OBJBRUSH: neue Karte, oeffnen, alles als Brushes, Insert", [=] {
        neueKarte(1);
        *vorher = tutgeo::weltPinsel().size();
        (void)ke::geoImportLaden(datei());
        for (int& w : ke::editor().geoImport.wahl) { w = static_cast<int>(karte::TeilArt::Pinsel); }
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(tu("OBJBRUSH: Insert", [] { ke::geoImportEinfuegen(); }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH: 6 Brushes eingefuegt und gewaehlt", [=] { return tutgeo::weltPinsel().size() == *vorher + 6 && ke::editor().karte.auswahl.anzahl() == 6; }));
    add(tu("OBJBRUSH: Undo", [] { (void)ke::ausfuehren("Undo"); }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH: ein Undo nimmt alle Brushes zurueck", [=] { return tutgeo::weltPinsel().size() == *vorher; }));
    // OBJBRUSH2: eine Kiste ohne Boden (wie die Kisten der Modelle des Spiels) - mit "Fill volumes" (Vorgabe) ein Brush, der sie fuellt;
    // ausgeschaltet wie bis rc613 je Flaeche ein Prisma
    const auto summe = [] {
        std::size_t n = 0;
        for (const karte::TeilErgebnis& r : ke::editor().geoImport.vorschau) { n += r.pinsel.size(); }
        return n;
    };
    add(tu("OBJBRUSH2: kiste_offen.obj (fuenf Seiten, kein Boden) schreiben und oeffnen, alles als Brushes", [] {
        neueKarte(1);
        Schreiber k;
        k.text += "o KisteOffen\nusemtl Stein\n";
        const double a = 0, b = 64, c = 0, d = 64;
        k.viereck({{{a, c, 0}, {b, c, 0}, {b, c, 64}, {a, c, 64}}}, 2);
        k.viereck({{{b, d, 0}, {a, d, 0}, {a, d, 64}, {b, d, 64}}}, 2);
        k.viereck({{{b, c, 0}, {b, d, 0}, {b, d, 64}, {b, c, 64}}}, 2);
        k.viereck({{{a, d, 0}, {a, c, 0}, {a, c, 64}, {a, d, 64}}}, 2);
        k.viereck({{{a, c, 64}, {b, c, 64}, {b, d, 64}, {a, d, 64}}}, 2);
        stufe2::testDateiSchreiben(ordner() + "\\kiste_offen.obj", k.text);
        ke::editor().geoImport.skala = 1.0F;
        (void)ke::geoImportLaden(ordner() + "\\kiste_offen.obj");
        for (int& w : ke::editor().geoImport.wahl) { w = static_cast<int>(karte::TeilArt::Pinsel); }
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH2: Fill volumes an (Vorgabe) - die Kiste ohne Boden ist ein Brush (vorher fuenf Prismen)", [=] {
        diag::detail("Knopftest: OBJBRUSH2 - an: " + std::to_string(summe()) + " Brushes");
        return ke::editor().geoImport.volumen && ke::editor().geoImport.vorschau.size() == 1 && summe() == 1;
    }));
    add(klick(std::string(ke::trK(Str::KeOb2Volumen)) + "##givolumen", "###geoimport"));
    add(pause(0.3));
    add(pruefe("OBJBRUSH2: Fill volumes aus - wie bis rc613 je Flaeche ein Prisma (5 Brushes)", [=] {
        diag::detail("Knopftest: OBJBRUSH2 - aus: " + std::to_string(summe()) + " Brushes");
        return !ke::editor().geoImport.volumen && summe() == 5;
    }));
    add(klick(std::string(ke::trK(Str::KeOb2Volumen)) + "##givolumen", "###geoimport"));
    add(pause(0.3));
    add(pruefe("OBJBRUSH2: wieder an - ein Brush", [=] { return ke::editor().geoImport.volumen && summe() == 1; }));
    // OBJBRUSH3 T2a: eine Kiste ohne Boden, die ueber dem Boden steht (daneben ein Wuerfel am Boden - die offene Unterseite liegt nicht am
    // Kasten des Teils): die ebene Oeffnung bekommt einen unsichtbaren Deckel, die Kiste wird ein Brush von 16 bis 80, darunter nichts
    add(tu("OBJBRUSH3: kiste_schwebend.obj (Kiste ohne Boden auf 16, Wuerfel daneben) schreiben und oeffnen, alles als Brushes", [] {
        neueKarte(1);
        Schreiber k;
        k.text += "o KisteSchwebend\nusemtl Stein\n";
        const double a = 0, b = 64, c = 0, d = 64, u = 16, o = 80;
        k.viereck({{{a, c, u}, {b, c, u}, {b, c, o}, {a, c, o}}}, 2);
        k.viereck({{{b, d, u}, {a, d, u}, {a, d, o}, {b, d, o}}}, 2);
        k.viereck({{{b, c, u}, {b, d, u}, {b, d, o}, {b, c, o}}}, 2);
        k.viereck({{{a, d, u}, {a, c, u}, {a, c, o}, {a, d, o}}}, 2);
        k.viereck({{{a, c, o}, {b, c, o}, {b, d, o}, {a, d, o}}}, 2);
        // der Wuerfel 96..104 x 0..8 x 0..8 (geschlossen), im selben Teil
        const double x0 = 96, x1 = 104, y0 = 0, y1 = 8, z0 = 0, z1 = 8;
        k.viereck({{{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}}}, 2);
        k.viereck({{{x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {x1, y0, z0}}}, 2);
        k.viereck({{{x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}}}, 2);
        k.viereck({{{x1, y1, z0}, {x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}}}, 2);
        k.viereck({{{x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1}}}, 2);
        k.viereck({{{x0, y1, z0}, {x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}}}, 2);
        stufe2::testDateiSchreiben(ordner() + "\\kiste_schwebend.obj", k.text);
        ke::editor().geoImport.skala = 1.0F;
        (void)ke::geoImportLaden(ordner() + "\\kiste_schwebend.obj");
        for (int& w : ke::editor().geoImport.wahl) { w = static_cast<int>(karte::TeilArt::Pinsel); }
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH3: die schwebende Kiste ist ein Brush, der Wuerfel einer - und unter der offenen Unterseite liegt kein Brush", [=] {
        std::size_t deckel = 0;
        bool darunter = false;
        for (const karte::TeilErgebnis& r : ke::editor().geoImport.vorschau) {
            deckel += r.zellen.deckel;
            for (const karte::ImportPinsel& b : r.pinsel) {
                bool drin = !b.seiten.empty();
                for (const karte::ImportSeite& sei : b.seiten) {
                    // Normale (p2 - p0) x (p1 - p0); (32, 32, 8) innen, wenn hinter jeder Seite
                    const double ux = sei.p[2].x - sei.p[0].x, uy = sei.p[2].y - sei.p[0].y, uz = sei.p[2].z - sei.p[0].z;
                    const double vx = sei.p[1].x - sei.p[0].x, vy = sei.p[1].y - sei.p[0].y, vz = sei.p[1].z - sei.p[0].z;
                    const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
                    drin = drin && nx * (32 - sei.p[0].x) + ny * (32 - sei.p[0].y) + nz * (8 - sei.p[0].z) < 0;
                }
                darunter = darunter || drin;
            }
        }
        diag::detail("Knopftest: OBJBRUSH3 - " + std::to_string(summe()) + " Brushes, Deckel " + std::to_string(deckel) + ", unter der Kiste " +
                     (darunter ? "ein Brush" : "nichts"));
        return ke::editor().geoImport.volumen && summe() == 2 && deckel == 1 && !darunter;
    }));
    // OBJBRUSH3 T2b: ein Gewoelbe (Kugelkappe von innen, je Viereck eine Ebene) - "Simplify curved surfaces" 4 vereinfacht es (weniger
    // Brushes), 0 (Vorgabe) gibt dieselbe Zahl wie vorher
    auto gewoelbeVorher = std::make_shared<std::size_t>(0);
    add(tu("OBJBRUSH3: gewoelbe.obj (Kugelkappe von innen, 12 x 24 Vierecke) schreiben und oeffnen, alles als Brushes", [] {
        neueKarte(1);
        // gemeinsame Punkte, Abbildung von oben (x/64, y/64) - durchgehend, ohne Naehte; Umlauf wie Schreiber::viereck (Flaechen umgedreht)
        std::string text = "o Gewoelbe\nusemtl Stein\n";
        const auto nr = [](int i, int j) { return (i - 1) * 24 + ((j % 24) + 24) % 24 + 1; };
        for (int i = 1; i <= 12; ++i) {
            for (int j = 0; j < 24; ++j) {
                const double th = 0.7 * i / 12.0, ph = 6.283185307179586 * j / 24.0;
                const double x = 256 * std::sin(th) * std::cos(ph), y = 256 * std::sin(th) * std::sin(ph), z = 256 * std::cos(th);
                char zl[200];
                std::snprintf(zl, sizeof(zl), "v %g %g %g\nvt %g %g\n", x, z, -y, x / 64.0, 1.0 - y / 64.0);
                text += zl;
            }
        }
        for (int i = 1; i < 12; ++i) {
            for (int j = 0; j < 24; ++j) {
                const int e0 = nr(i, j), e1 = nr(i, j + 1), e2 = nr(i + 1, j + 1), e3 = nr(i + 1, j);
                char zl[200];
                std::snprintf(zl, sizeof(zl), "f %d/%d %d/%d %d/%d\nf %d/%d %d/%d %d/%d\n", e2, e2, e1, e1, e0, e0, e3, e3, e2, e2, e0, e0);
                text += zl;
            }
        }
        stufe2::testDateiSchreiben(ordner() + "\\gewoelbe.obj", text);
        ke::editor().geoImport.skala = 1.0F;
        ke::editor().geoImport.naeherung = 0;
        (void)ke::geoImportLaden(ordner() + "\\gewoelbe.obj");
        for (int& w : ke::editor().geoImport.wahl) { w = static_cast<int>(karte::TeilArt::Pinsel); }
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(tu("OBJBRUSH3: Gewoelbe genau (0) - Zahl merken, Simplify curved surfaces 4", [=] {
        *gewoelbeVorher = summe();
        diag::detail("Knopftest: OBJBRUSH3 - Gewoelbe genau: " + std::to_string(*gewoelbeVorher) + " Brushes");
        ke::editor().geoImport.naeherung = 3;
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH3: Simplify curved surfaces 4 - der Teil wird vereinfacht (weniger Dreiecke), nicht mehr Brushes als genau", [=] {
        std::size_t vorher = 0, nachher = 0;
        for (const karte::TeilErgebnis& r : ke::editor().geoImport.vorschau) {
            vorher += r.dreiecke;
            nachher += r.zellen.naeherungDreiecke;
        }
        diag::detail("Knopftest: OBJBRUSH3 - Gewoelbe mit 4: " + std::to_string(summe()) + " Brushes, Dreiecke " + std::to_string(vorher) + " -> " +
                     std::to_string(nachher));
        return *gewoelbeVorher > 0 && summe() <= *gewoelbeVorher && nachher > 0 && nachher < vorher;
    }));
    add(tu("OBJBRUSH3: zurueck auf 0", [] {
        ke::editor().geoImport.naeherung = 0;
        ke::editor().geoImport.neu = true;
    }));
    add(pause(0.3));
    add(pruefe("OBJBRUSH3: 0 (Vorgabe) - dieselbe Zahl wie vorher", [=] { return summe() == *gewoelbeVorher; }));
    add(tu("OBJBRUSH: Ende - neue Karte, Import und Brush-Typ wie vorher", [=] {
        neueKarte(*typVorher);
        ke::editor().geoImport = ke::GeoImportZustand{};
        ke::editor().pinselTyp = *typVorher;
    }));
    add(pause(0.3));
    return s;
}

}  // namespace eigen

}  // namespace objbrush

std::vector<Schritt> objbrushSchritte() {
    std::vector<Schritt> s;
    s.push_back(tu("OBJBRUSH: Spielordner", [] {
        if (g_app->gamePaths.empty()) { rescanGamePaths(); }
    }));
    // BHED_OBJBRUSH_NUR=aussen: nur die Datei von aussen (der Vergleich an der grossen Karte)
    const char* nur = std::getenv("BHED_OBJBRUSH_NUR");
    if (nur == nullptr || std::strcmp(nur, "aussen") != 0) {
        for (Schritt& x : objbrush::eigen::schritte()) { s.push_back(std::move(x)); }
    }
    if (const char* d = std::getenv("BHED_OBJBRUSH_DATEI"); d != nullptr && *d != 0) {
        for (Schritt& x : objbrush::aussen(d)) { s.push_back(std::move(x)); }
    }
    return s;
}
