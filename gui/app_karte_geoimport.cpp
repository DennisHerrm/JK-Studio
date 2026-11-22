// app_karte_geoimport.cpp - Karten-Editor, Stufe 9 Punkt 2: Geometrie zu Brushes
// (eigene Funktion, nicht in NetRadiant-Custom).
//
// File > Import geometry as brushes...: eine .obj/.fbx/.glb/.gltf lesen (karte::netzLesen) - ASEB: .ase, .md3 und jedes
// weitere Format, das q3map2 liest, genau wie q3map2 (karte::modellWieQ3map2, die Shadernamen von AssModelMesh), je Koerper ein
// Teil (karte::nachKoerpern); .glm mit Meldung (Ghoul2, keine Kartengeometrie); "Modell in Brushes umwandeln" nimmt die gewaehlten
// misc_model mit Lage, Skin und _remap und ersetzt sie beim Einfuegen -
// je Teil Auto / Brushes / Modell + Clip waehlen, die Vorschau zeigt je Teil, was entsteht
// (Brushes, detail), "Einfuegen" setzt alles als eine Undo-Stufe ein (karte::importEinfuegen),
// danach auf Wunsch der Optimierer. Teile als Modell + Clip kommen als .obj in den
// Import-Ordner des Programms (<Einstellungen>/import/models/import), den Editor und
// q3map2 (-fs_pakpath) als Suchordner kennen - nie in einen Spielordner. Eine .bsp oeffnet
// "Open .bsp" mit dem Leser ihres Spiels (karte::q3map2TypFuerBsp).
#include "karteneditor.h"

#include "app_internal.h"
#include "platform.h"
#include "textumbruch.h"

#include "bhed/karte/brushexport.h"
#include "bhed/karte/cwimport.h"
#include "bhed/karte/cwwerkzeuge.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/modell.h"
#include "bhed/karte/modellimport.h"
#include "bhed/karte/rueckgaengig.h"
#include "bhed/karte/spielbeschreibung.h"
#include "bhed/sicherschreiben.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace bhed::gui::karteneditor {

namespace {

namespace fs = std::filesystem;
using i18n::Str;

Editor& e() { return editor(); }

fs::path pfadVon(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

// PRUEF4 (B12): die Dateien des Imports und des Exports - bis 21.11. ofstream mit dem Zustand vor dem Schliessen (ein Fehler beim Leeren
// liess eine halbe Datei als geschrieben stehen) bzw. gar nicht geprueft, und ein Schreibfehler hiess "Cannot read <quelle>: write".
// Jetzt bhed::sicherSchreiben (legt den Ordner an, die alte Datei bleibt) und die Meldung nennt das Ziel und den Grund.
bool importSchreiben(const fs::path& ziel, const std::string& inhalt) {
    const std::u8string u = ziel.u8string();
    const std::string p(u.begin(), u.end());
    std::string grund;
    if (bhed::sicherSchreiben(p, inhalt, &grund)) { return true; }
    char t[1400];
    std::snprintf(t, sizeof(t), trK(Str::KePkFehler), p.c_str(), grund.c_str());
    fehler(t);
    return false;
}

std::string endungVon(const std::string& pfad) {
    const std::u8string u = pfadVon(pfad).extension().u8string();
    std::string x(u.begin(), u.end());
    if (!x.empty() && x[0] == '.') { x.erase(0, 1); }
    for (char& c : x) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return x;
}

std::string stammVon(const std::string& pfad) {
    const std::u8string u = pfadVon(pfad).stem().u8string();
    std::string s(u.begin(), u.end());
    for (char& c : s) {
        const unsigned char u8 = static_cast<unsigned char>(c);
        c = (std::isalnum(u8) != 0 || c == '_' || c == '-') ? static_cast<char>(std::tolower(u8)) : '_';
    }
    return s.empty() ? std::string("import") : s;
}

bool dateiLesen(const std::string& pfad, std::string& bytes) {
    std::ifstream f(pfadVon(pfad), std::ios::binary);
    if (!f) { return false; }
    std::ostringstream s;
    s << f.rdbuf();
    bytes = s.str();
    return true;
}

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

// Die Formate von Blender (netzLesen: je Knoten ein Teil, Shader-Vorsatz, Y oben waehlbar)
bool netzFormat(const std::string& x) { return x == "obj" || x == "fbx" || x == "glb" || x == "gltf"; }

// ASEB: der Name, unter dem q3map2 die Datei als misc_model laede - er gibt die Wurzel der Shadernamen (AssModelMesh: rootPath):
// relativ zu einem Ordner des Suchpfads; sonst ab "models/" (ein Spielordner, der nicht eingerichtet ist); sonst der Dateiname
std::string vfsNameFuer(const std::string& pfad) {
    std::string p = pfad;
    std::replace(p.begin(), p.end(), '\\', '/');
    const std::string k = klein(p);
    if (const std::shared_ptr<Spielkontext>& sp = e().karteSpiel) {
        for (const std::string& a : sp->fs.archive(false)) {
            if (a.empty() || a.back() != '/') { continue; }   // nur Ordner, keine .pk3
            std::string ka = klein(a);
            std::replace(ka.begin(), ka.end(), '\\', '/');
            if (k.size() > ka.size() && k.compare(0, ka.size(), ka) == 0) { return p.substr(ka.size()); }
        }
    }
    if (const std::size_t m = k.rfind("/models/"); m != std::string::npos) { return p.substr(m + 1); }
    return p.substr(p.find_last_of('/') + 1);
}

// ASEB: eine Modelldatei von der Platte wie q3map2 - die Datei und ihre Nachbarn (.mtl) unter ihrem VFS-Namen, alles andere aus dem Spiel
bool modellDateiLesen(const std::string& pfad, karte::Modell& m, std::string& grund) {
    const std::string vfs = vfsNameFuer(pfad);
    const std::string vfsOrdner = vfs.substr(0, vfs.find_last_of('/') + 1);
    std::string platte = pfad;
    std::replace(platte.begin(), platte.end(), '\\', '/');
    const std::string platteOrdner = platte.substr(0, platte.find_last_of('/') + 1);
    const std::shared_ptr<Spielkontext> sp = e().karteSpiel;
    const karte::ModellDateiLeser leser = [&](const std::string& p, std::string& b) {
        if (klein(p) == klein(vfs)) { return dateiLesen(pfad, b); }
        if (klein(p).compare(0, vfsOrdner.size(), klein(vfsOrdner)) == 0 && dateiLesen(platteOrdner + p.substr(vfsOrdner.size()), b)) { return true; }
        return sp && sp->fs.dateiLesen(p, b);
    };
    return karte::modellWieQ3map2(vfs, leser, m, &grund);
}

// CW-IMPORT Punkt 2: die Lese-Optionen aus Skala, Y oben, Vorlage, eigenen Achsen und Umlauf (Vorlage Heute: genau wie bisher)
karte::NetzOptionen netzOptionen() {
    const GeoImportZustand& z = e().geoImport;
    karte::NetzOptionen no;
    no.skala = static_cast<double>(z.skala);
    no.yOben = z.yOben;
    const auto v = static_cast<karte::AchsVorlage>(std::clamp(z.vorlage, 0, karte::kAchsVorlagen - 1));
    const karte::AchsWerte w = karte::achsVorlage(v);
    no.achsenGesetzt = w.achsenGesetzt;
    no.achse = v == karte::AchsVorlage::Eigene ? z.achse : w.achse;
    no.vorzeichen = v == karte::AchsVorlage::Eigene ? z.vorzeichen : w.vorzeichen;
    no.umdrehen = z.umdrehen;
    return no;
}

karte::ZerlegOptionen optionen() {
    karte::ZerlegOptionen o;
    o.umgebung = e().geoImport.umgebung;   // OBJBRUSH: Gehrung an Aussenkanten
    o.volumen = e().geoImport.volumen;     // OBJBRUSH2: Zellen statt einer Platte je Flaeche
    // OBJBRUSH3 T2b: gekruemmte offene Flaechen vereinfachen (nur mit Fill volumes; 0 = genau)
    o.naeherung = karte::kNaeherungStufen[static_cast<std::size_t>(std::clamp(e().geoImport.naeherung, 0, static_cast<int>(std::size(karte::kNaeherungStufen)) - 1))];
    o.shaderVorsatz = e().geoImport.vorsatz;
    if (!o.shaderVorsatz.empty() && o.shaderVorsatz.back() != '/') { o.shaderVorsatz += '/'; }
    return o;
}

void vorschauRechnen() {
    GeoImportZustand& z = e().geoImport;
    const karte::ZerlegOptionen o = optionen();
    if (z.bilderVorsatz != o.shaderVorsatz) {   // OBJBRUSH: der Vorsatz gilt auch fuer die Bilder der Datei
        karte::importBilderBenennen(z.netz, z.bilder, o);
        z.bilderVorsatz = o.shaderVorsatz;
    }
    z.vorschau.clear();
    for (std::size_t i = 0; i < z.netz.teile.size(); ++i) {
        z.vorschau.push_back(karte::teilUmwandeln(z.netz.teile[i], static_cast<karte::TeilArt>(z.wahl[i]), o));
    }
    z.neu = false;
}

}  // namespace

std::string importOrdner() {
    const std::string o = platform::settingsDirectory() + "\\import";
    std::error_code ec;
    if (!fs::is_directory(pfadVon(o), ec)) { return std::string(); }
    return karte::ordnerBereinigt(o);
}

bool geoImportLaden(const std::string& pfad) {
    GeoImportZustand& z = e().geoImport;
    // OBJBRUSH: eine Datei wird geoeffnet (nicht: das offene Fenster liest sie mit anderem Massstab neu) - dann den Umlauf erkennen
    const bool geoeffnet = !z.offen || z.datei != pfad;
    const std::string x = endungVon(pfad);
    char t[1400];
    if (x == "glm") {   // ASEB: Ghoul2 - weder q3map2 noch assimp lesen es als Geometrie
        std::snprintf(t, sizeof(t), trK(Str::KeGiGlm), pfad.c_str());
        fehler(t);
        return false;
    }
    karte::ImportNetz netz;
    std::string grund;
    bool ok = false;
    const bool modellNamen = !netzFormat(x) && karte::modellArtQ3map2(pfad);
    if (modellNamen) {
        // ASEB: wie q3map2 das Modell als misc_model laede; die Flaechen eines Koerpers bleiben ein Teil
        karte::Modell m;
        ok = modellDateiLesen(pfad, m, grund);
        if (ok) {
            netz = karte::nachKoerpern(karte::netzVonModell(m, nullptr, nullptr));
            for (karte::ImportTeil& teil : netz.teile) {
                for (karte::ImportPunkt& p : teil.punkte) { p = {p.x * z.skala, p.y * z.skala, p.z * z.skala}; }
            }
            if (z.umdrehen) { karte::umlaufUmdrehen(netz); }   // CW-IMPORT Punkt 2
            ok = !netz.teile.empty();
            if (!ok) { grund = "no triangles"; }
        }
    } else {
        // OBJBRUSH: von der Platte, damit die .mtl und die Bilder neben der Datei mitkommen (bis dahin aus dem Speicher: ohne
        // .mtl, kein Bild kam an). CW-IMPORT Punkt 2: mit Vorlage und Umlauf
        ok = karte::netzLesenDatei(pfad, netzOptionen(), netz, &grund);
        // nennt die Datei eine Textur, die es nicht gibt, bleibt es beim Namen des Materials (Vorsatz + Material, wie bisher)
        for (karte::ImportTeil& teil : netz.teile) {
            if (teil.texturDaten.empty() && !teil.materialName.empty()) { teil.material = teil.materialName; }
        }
        // ein Koerper mit mehreren Materialien kommt als mehrere Netze gleichen Namens: die Zeilen der Tabelle am Bild bzw. Material
        // unterscheiden (an der grossen Karte trugen 57 von 84 Zeilen einen Namen, den es mehrfach gab)
        std::map<std::string, int> namen;
        for (const karte::ImportTeil& teil : netz.teile) { ++namen[teil.name]; }
        for (karte::ImportTeil& teil : netz.teile) {
            if (namen[teil.name] < 2) { continue; }
            std::string zusatz = teil.textur.empty() ? teil.materialName : teil.textur;
            if (const std::size_t sl = zusatz.find_last_of("/\\"); sl != std::string::npos) { zusatz = zusatz.substr(sl + 1); }
            if (!zusatz.empty()) { teil.name += " - " + zusatz; }
        }
    }
    if (!ok) {
        std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), pfad.c_str(), grund.c_str());
        fehler(t);
        return false;
    }
    // OBJBRUSH: laufen die Dreiecke verkehrt herum (aus einem Spiel geholte Karten: die Boeden zeigen nach unten), das Kaestchen
    // "Umlauf umdrehen" setzen bzw. zuruecknehmen - nur beim Oeffnen; danach gilt, was der Nutzer waehlt
    if (geoeffnet) {
        z.umlaufErkannt = karte::umlaufRichtung(netz) < 0;
        if (z.umlaufErkannt) {
            z.umdrehen = !z.umdrehen;
            karte::umlaufUmdrehen(netz);
        }
    }
    z.datei = pfad;
    z.modellNamen = modellNamen;
    z.ersetzt.clear();
    z.netz = std::move(netz);
    z.umgebung = karte::importUmgebung(z.netz);
    // OBJBRUSH: die Bilder der Datei als Texturen (ein Modell wie q3map2 hat seine Shader schon)
    z.bilder = modellNamen ? karte::ImportBilder{} : karte::importBilder(z.netz, stammVon(pfad), optionen());
    z.bilderVorsatz = optionen().shaderVorsatz;
    z.wahl.assign(z.netz.teile.size(), static_cast<int>(karte::TeilArt::Auto));
    z.offen = true;
    vorschauRechnen();
    return true;
}

void geoImportOeffnen() {
    // ASEB: dazu .ase, .md3 und jedes weitere Format, das q3map2 liest (die Endungen des Modell-Browsers)
    std::string muster = "*.obj;*.fbx;*.glb;*.gltf";
    for (const std::string& x : karte::modellEndungenAssimp()) {
        if (!netzFormat(x)) { muster += ";*." + x; }
    }
    muster += ";*.bsp";
    const std::string pfad = kartenDateiDialog(true, "Import geometry", (muster + "|" + muster + "|*.*|*.*").c_str(), kartenStartOrdner());
    if (pfad.empty()) { return; }
    if (endungVon(pfad) == "bsp") {   // BSPs (auch anderer id-Tech-3-Spiele): wie Open .bsp
        (void)bspOeffnenDatei(pfad);
        return;
    }
    (void)geoImportLaden(pfad);
}

void geoImportEinfuegen() {
    if (bspRueckSperre()) { return; }   // Stufe 9d: erst nach der Rueckgewinnung (Open .bsp)
    Editor& ed = e();
    GeoImportZustand& z = ed.geoImport;
    if (z.neu) { vorschauRechnen(); }
    const karte::ZerlegOptionen o = optionen();
    std::vector<const karte::ImportTeil*> modellTeile;
    for (std::size_t i = 0; i < z.vorschau.size(); ++i) {
        if (z.vorschau[i].art == karte::TeilArt::ModellClip) { modellTeile.push_back(&z.netz.teile[i]); }
    }
    std::string modell;
    if (!modellTeile.empty()) {
        const std::string stamm = stammVon(z.datei);
        const fs::path ordner = pfadVon(platform::settingsDirectory() + "\\import") / "models" / "import";
        if (!importSchreiben(ordner / (stamm + ".obj"), karte::modellObj(modellTeile, o))) { return; }   // nichts eingefuegt, der Dialog bleibt
        modell = "models/import/" + stamm + ".obj";
        const std::u8string u = (ordner / (stamm + ".obj")).u8string();
        char t[1400];
        std::snprintf(t, sizeof(t), trK(Str::KeGiModellDatei), std::string(u.begin(), u.end()).c_str());
        ausgabe(t);
    }
    std::vector<const karte::Entitaet*> weg;   // ASEB: die umgewandelten misc_model
    std::vector<std::shared_ptr<karte::Entitaet>> halten;
    for (const auto& w : z.ersetzt) {
        if (auto en = w.lock()) {
            weg.push_back(en.get());
            halten.push_back(std::move(en));
        }
    }
    // CW-IMPORT Punkt 6: mit dem Pruefprofil Clone-Wars-Kette kommen die Clip-Brushes von Modell + Clip in die Ebene Collision
    int clipEbene = -1;
    if (ed.optimierer.clonewars && !modellTeile.empty()) { clipEbene = karte::kollisionsEbeneHolen(ed.karte); }
    // OBJBRUSH: die Bilder der Datei in den Import-Ordner (nie in einen Spielordner), unter ihrem Shadernamen - Editor, q3map2
    // (-fs_pakpath) und das Paket fuer das Spiel finden sie dort. Gleiches bleibt liegen (kein neuer Stand fuer die Live-Wache).
    z.bilderGeschrieben = 0;
    const karte::BildGroessen groessen = z.bilder.groessen();
    {
        const fs::path wurzel = pfadVon(platform::settingsDirectory() + "\\import");
        const auto ablegen = [&](const std::string& rel, const std::string& inhalt) {
            const fs::path ziel = wurzel / pfadVon(rel);
            std::string alt;
            {
                std::ifstream f(ziel, std::ios::binary);
                std::ostringstream o2;
                o2 << f.rdbuf();
                alt = o2.str();
            }
            if (alt == inhalt) { return; }
            if (importSchreiben(ziel, inhalt)) { ++z.bilderGeschrieben; }
        };
        for (const karte::ImportBild& b : z.bilder.bilder) {
            ablegen(b.pfad, b.inhalt);
            // das Bild noch einmal unter dem Namen des Shaders mit alphaFunc: q3map2 liest nur Skripte, die eine shaderlist.txt nennt,
            // und findet das Bild so am Namen. Eine eigene shaderlist.txt im Import-Ordner waere falsch - der Editor laedt alle
            // Skripte nur, solange es keine Liste gibt (mit ihr blieben die Skripte des Spiels weg).
            if (b.ausschnitt) { ablegen(b.shader + "_a." + b.endung, b.inhalt); }
        }
        if (!z.bilder.skriptPfad.empty()) { ablegen(z.bilder.skriptPfad, z.bilder.skript); }
    }
    z.letztes = karte::importEinfuegen(ed.karte, z.vorschau, modell, weg, clipEbene, &groessen);
    if (z.bilderGeschrieben > 0) { ed.spielKennung.clear(); }   // den Suchpfad neu lesen: die neuen Dateien (EnginePath_Realise)
    z.ersetzt.clear();
    ++ed.sichtStand;
    auswahlGeaendert();
    char t[1400];
    std::snprintf(t, sizeof(t), trKN(Str::KeGiFertig, z.letztes.pinsel, z.letztes.modelle), z.datei.c_str(), static_cast<int>(z.letztes.pinsel), static_cast<int>(z.letztes.modelle));
    ausgabe(t);
    z.offen = false;
    if (z.optimierer) { optimiererOeffnen(); }
}

namespace {

// ASEB: die gewaehlten misc_model mit einem Modell (nicht "*n")
std::vector<std::shared_ptr<karte::Entitaet>> gewaehlteModelle() {
    std::vector<std::shared_ptr<karte::Entitaet>> v;
    for (const karte::AuswahlElement& a : e().karte.auswahl.elemente()) {
        const auto en = a.entitaet.lock();
        if (!en || !a.primitiv.expired() || klein(en->klassenname()) != "misc_model") { continue; }
        const std::string m = kartenModellSchluessel(*en);
        if (m.empty() || m[0] == '*' || std::find(v.begin(), v.end(), en) != v.end()) { continue; }
        v.push_back(en);
    }
    return v;
}

}  // namespace

bool modellZuBrushesMoeglich() { return !gewaehlteModelle().empty(); }

void modellZuBrushesOeffnen() {
    Editor& ed = e();
    const std::vector<std::shared_ptr<karte::Entitaet>> modelle = gewaehlteModelle();
    char t[1400];
    if (modelle.empty()) {
        fehler(trK(Str::KeMbKeins));
        return;
    }
    const std::shared_ptr<Spielkontext> sp = ed.karteSpiel;
    const karte::ModellDateiLeser leser = [sp](const std::string& p, std::string& b) { return sp && sp->fs.dateiLesen(p, b); };
    karte::ImportNetz netz;
    std::string namen;
    for (const auto& en : modelle) {
        const std::string pfad = kartenModellSchluessel(*en);
        karte::Modell m;
        std::string grund;
        // InsertModel: LoadModel, Skin und _remap je Flaeche, die Lage des misc_model (ModelGetTransform)
        if (!karte::modellWieQ3map2(pfad, leser, m, &grund)) {
            std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), pfad.c_str(), grund.c_str());
            fehler(t);
            return;
        }
        const std::vector<std::string> shader = kartenModellShader(*en, m);
        const karte::Matrix4 lage = karte::miscModellMatrix(*en);
        karte::ImportNetz teil = karte::nachKoerpern(karte::netzVonModell(m, &shader, &lage));
        for (karte::ImportTeil& x : teil.teile) {
            if (modelle.size() > 1) { x.name = pfad.substr(pfad.find_last_of('/') + 1) + " " + x.name; }
            netz.teile.push_back(std::move(x));
        }
        namen += (namen.empty() ? "" : ", ") + pfad;
    }
    if (netz.teile.empty()) {
        std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), namen.c_str(), "no triangles");
        fehler(t);
        return;
    }
    GeoImportZustand& z = ed.geoImport;
    z.datei = namen;
    z.modellNamen = true;
    z.netz = std::move(netz);
    z.umgebung = karte::importUmgebung(z.netz);
    z.bilder = karte::ImportBilder{};
    z.umlaufErkannt = false;
    z.ersetzt.assign(modelle.begin(), modelle.end());
    z.wahl.assign(z.netz.teile.size(), static_cast<int>(karte::TeilArt::Auto));
    z.offen = true;
    vorschauRechnen();
}

bool blenderExport(const std::string& pfadWahl) {
    Editor& ed = e();
    char t[1400];
    bool pinsel = false;
    for (const auto& a : ed.karte.auswahl.elemente()) {
        const auto p = a.primitiv.lock();
        pinsel = pinsel || (p && p->art() == karte::Primitiv::Art::Pinsel);
    }
    if (!pinsel) {
        fehler(trK(Str::KeBlNichts));
        return false;
    }
    const std::string pfad = pfadWahl.empty() ? kartenDateiDialog(false, "Export for Blender", "*.glb|*.glb|*.obj|*.obj", kartenStartOrdner(), "export.glb")
                                              : pfadWahl;
    if (pfad.empty()) { return false; }
    const bool glb = endungVon(pfad) == "glb";
    const std::string objPfad = glb ? pfad.substr(0, pfad.size() - 4) + ".obj" : pfad;
    karte::brushexport::Optionen o;   // je Brush eine Gruppe, mit Materialien
    const karte::brushexport::Ergebnis r = karte::brushexport::exportieren(ed.karte, o, objPfad, [](const std::string&) {
        return std::array<float, 3>{1.0F, 1.0F, 1.0F};
    });
    std::string inhalt;
    if (glb) {
        karte::ImportNetz netz;
        karte::NetzOptionen no;
        no.yOben = true;   // brushexport schreibt schon Y oben (x, z, -y; brushexport.cpp wie NRC)
        std::string grund;
        if (!karte::netzLesen(r.obj, "obj", no, netz, &grund)) {
            std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), pfad.c_str(), grund.c_str());
            fehler(t);
            return false;
        }
        inhalt = karte::glbSchreiben(netz, true);
    } else {
        inhalt = r.obj;   // NRCs brushexport schreibt die .obj schon mit Y oben
    }
    if (!importSchreiben(pfadVon(pfad), inhalt)) { return false; }
    if (!glb && !r.mtl.empty() && !importSchreiben(pfadVon(r.mtlPfad), r.mtl)) { return false; }
    std::snprintf(t, sizeof(t), trK(Str::KeBlFertig), pfad.c_str());
    ausgabe(t);
    return true;
}

bool istModellDatei(const std::string& pfad) {
    const std::string x = endungVon(pfad);
    return x == "obj" || x == "fbx" || x == "glb" || x == "gltf";
}

// Wohin etwas Abgelegtes kommt: unter dem Zeiger in einer 2D-Ansicht (XYWnd_MouseToPoint, dritte
// Achse = Mitte der Workzone), in der Kamera auf die Flaeche unter dem Zeiger (Scene_Intersect),
// sonst 128 vor der Kamera; auf das Raster.
karte::Vektor3f ablageOrt(ImVec2 punkt) {
    Editor& ed = e();
    karte::Vektor3f ort = ed.kamera.ursprung + (karte::Vektor3f(0, 0, 0) - ed.kamera.vpn) * 128.0F;
    for (std::size_t i = 0; i < ed.xy.size(); ++i) {
        XyFenster& f = ed.xy[i];
        const float bx = punkt.x - f.bildX;
        const float by = punkt.y - f.bildY;
        if (bx < 0 || by < 0 || bx >= static_cast<float>(f.ansicht.breite) || by >= static_cast<float>(f.ansicht.hoehe)) { continue; }
        ort = f.ansicht.zuPunkt(static_cast<int>(bx), static_cast<int>(by), ed.raster.einrastGroesse());
        const auto achse = static_cast<std::size_t>(karte::blickachse(f.ansicht.typ));
        const karte::Kasten& wz = ed.workzone;
        ort[achse] = karte::zahlEingerastet(karte::zahlMitte(wz.origin[achse] - wz.extents[achse], wz.origin[achse] + wz.extents[achse]), ed.raster.groesse());
        return ort;
    }
    const KameraFenster& kf = ed.kamFenster;
    const float kx = punkt.x - kf.bildX, ky = punkt.y - kf.bildY;
    if (kx >= 0 && ky >= 0 && kx < static_cast<float>(kf.breite) && ky < static_cast<float>(kf.hoehe)) {
        karte::Kamera& k = ed.kamera;
        const karte::GeraeteVektor eps(8.F / static_cast<float>(k.breite), 8.F / static_cast<float>(k.hoehe));
        ort = karte::szeneSchnitt(ed.karte, ed.blicke[3], k.geraetePunkt(kx, ky), eps);
    }
    karte::einrasten(ort, ed.raster.einrastGroesse());
    return ort;
}

bool modellAbgelegt(const std::string& pfad, ImVec2 punkt) {
    Editor& ed = e();
    const karte::NetzOptionen no = netzOptionen();   // CW-IMPORT Punkt 2: Vorlage, Achsen und Umlauf wie im Dialog
    karte::ImportNetz netz;
    std::string grund;
    char t[1400];
    if (!karte::netzLesenDatei(pfad, no, netz, &grund)) {
        std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), pfad.c_str(), grund.c_str());
        fehler(t);
        return false;
    }
    const karte::Md3Paket paket = karte::md3Paket(netz, stammVon(pfad));
    if (!paket.fehler.empty()) {
        std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), pfad.c_str(), paket.fehler.c_str());
        fehler(t);
        return false;
    }
    // in den Import-Ordner (eigener Suchordner, nie der Spielordner)
    const fs::path wurzel = pfadVon(platform::settingsDirectory() + "\\import");
    for (const karte::Md3Paket::Datei& d : paket.dateien) {
        if (!importSchreiben(wurzel / pfadVon(d.pfad), d.inhalt)) { return false; }
    }
    const karte::Vektor3f ort = ablageOrt(punkt);
    {
        karte::Befehl undo(ed.karte.undo, "entityCreate -class misc_model");
        ed.karte.auswahl.leeren();
        auto ent = ed.karte.neueEntitaet("misc_model", false);
        char o[96];
        std::snprintf(o, sizeof(o), "%g %g %g", static_cast<double>(ort.x()), static_cast<double>(ort.y()), static_cast<double>(ort.z()));
        ent->setzen("origin", o);
        ent->setzen("model", paket.modellPfad);
        if (paket.modelscale != 1.0) {
            std::snprintf(o, sizeof(o), "%g", paket.modelscale);
            ent->setzen("modelscale", o);
        }
        ed.karte.entitaetEinfuegen(ent);
        ed.karte.auswahl.waehlen(ent);
    }
    ed.spielKennung.clear();   // den Suchpfad neu lesen: die neuen Dateien (EnginePath_Realise)
    ++ed.sichtStand;
    auswahlGeaendert();
    std::snprintf(t, sizeof(t), trKN(Str::KeMiFertig, paket.flaechen, paket.dreiecke), pfad.c_str(), paket.modellPfad.c_str(), static_cast<int>(paket.flaechen),
                  static_cast<int>(paket.dreiecke));
    ausgabe(t);
    return true;
}

bool modellUmwandelnNoetig(const std::string& pfad, bool nurMd3) {
    if (!karte::modellArtBekannt(pfad)) { return false; }
    const std::string x = endungVon(pfad);
    return x != "md3" && (nurMd3 || x != "glm");
}

ModellUmwandlung modellUmwandeln(const std::string& vfsPfad) {
    Editor& ed = e();
    char t[1400];
    const karte::ModellAnsicht a = kartenModellPfad(vfsPfad);
    if (!a.modell || a.modell->null) {
        std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), vfsPfad.c_str(), "model load failed");
        fehler(t);
        return {};
    }
    const std::shared_ptr<Spielkontext> sp = ed.karteSpiel;
    // Je Shader: ein Skript des Spiels bleibt; sonst das Bild, das das Spiel naehme (R_LoadImage ohne Endung: die Lader
    // in der Reihenfolge von R_ImageLoader_Init, rd-common/tr_image_load.cpp:95-97 - jpg, png, tga)
    const karte::ModellBildHolen holen = [sp](const std::string& shader, std::string& bild, std::string& bytes) {
        if (!sp) { return false; }
        if (const karte::ShaderEintrag* s = sp->inventar.shaderFinden(shader); s != nullptr && !s->istStandard()) { return false; }
        for (const char* x : {"jpg", "png", "tga"}) {
            if (sp->fs.dateiLesen(shader + "." + x, bytes)) {
                bild = shader + "." + x;
                return true;
            }
        }
        return false;
    };
    const karte::Md3Paket paket = karte::md3PaketAusModell(*a.modell, karte::importStamm(vfsPfad), holen);
    if (!paket.fehler.empty()) {
        std::snprintf(t, sizeof(t), trK(Str::KeGiFehler), vfsPfad.c_str(), paket.fehler.c_str());
        fehler(t);
        return {};
    }
    const bool ersterOrdner = importOrdner().empty();
    const fs::path wurzel = pfadVon(platform::settingsDirectory() + "\\import");
    for (const karte::Md3Paket::Datei& d : paket.dateien) {
        const fs::path ziel = wurzel / pfadVon(d.pfad);
        std::string alt;
        {
            std::ifstream f(ziel, std::ios::binary);
            std::ostringstream o;
            o << f.rdbuf();
            alt = o.str();
        }
        if (alt == d.inhalt) { continue; }   // gleich: kein neuer Stand (die Live-Wache laedt sonst neu)
        if (!importSchreiben(ziel, d.inhalt)) { return {}; }
    }
    if (ersterOrdner) { ed.spielKennung.clear(); }   // EnginePath_Realise: der neue Import-Ordner kommt in den Suchpfad
    std::snprintf(t, sizeof(t), trKN(Str::KeMoUmgewandelt, paket.flaechen, paket.dreiecke), vfsPfad.c_str(), paket.modellPfad.c_str(),
                  static_cast<int>(paket.flaechen), static_cast<int>(paket.dreiecke));
    ausgabe(t);
    return {paket.modellPfad, paket.modelscale};
}

namespace {

// CW-IMPORT Punkt 2: die Klappliste Vorlage (und bei "Eigene" die drei Achsen); true = neu lesen
bool vorlageZeichnen(float sk) {
    GeoImportZustand& z = e().geoImport;
    bool neu = false;
    const char* vorlagen[karte::kAchsVorlagen] = {trK(Str::KeCwVorHeute), trK(Str::KeCwVorBf3), trK(Str::KeCwVorBf2), trK(Str::KeCwVorSource),
                                                  trK(Str::KeCwVorEigene)};
    float breite = 0.0F;
    for (const char* v : vorlagen) { breite = std::max(breite, ImGui::CalcTextSize(v).x); }
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(trK(Str::KeCwVorlage));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(breite + ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2.0F);
    int v = std::clamp(z.vorlage, 0, karte::kAchsVorlagen - 1);
    if (ImGui::Combo("##givorlage", &v, vorlagen, karte::kAchsVorlagen)) {
        z.vorlage = v;
        const karte::AchsWerte w = karte::achsVorlage(static_cast<karte::AchsVorlage>(v));
        if (w.skalaSetzen) { z.skala = static_cast<float>(w.skala); }
        neu = true;
        einstellungenSpeichern();
    }
    e().klappOrte.push_back({"##givorlage", ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y, ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y});
    ImGui::SetItemTooltip("%s", trK(Str::KeCwVorlageTip));
    if (z.vorlage == static_cast<int>(karte::AchsVorlage::Eigene)) {
        static const char* const kAchsen[6] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
        for (int i = 0; i < 3; ++i) {
            const std::size_t a = static_cast<std::size_t>(i);
            int wahl = z.achse[a] * 2 + (z.vorzeichen[a] < 0 ? 1 : 0);
            ImGui::SameLine();
            ImGui::TextUnformatted(i == 0 ? "X =" : i == 1 ? "Y =" : "Z =");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(std::round(60.0F * sk));
            const std::string id = "##giachse" + std::to_string(i);
            if (ImGui::Combo(id.c_str(), &wahl, kAchsen, 6)) {
                z.achse[a] = wahl / 2;
                z.vorzeichen[a] = (wahl % 2) != 0 ? -1 : 1;
                neu = true;
                einstellungenSpeichern();
            }
            e().klappOrte.push_back({id, ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y, ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y});
        }
    }
    return neu;
}

// CW-IMPORT Punkt 2: die Groesse in Einheiten und Testfiguren, "Hoehe = Testfigur" und die Vorderansicht neben der Figur; true = neu lesen
bool groesseUndVorschau(float sk) {
    GeoImportZustand& z = e().geoImport;
    bool neu = false;
    double mn[3] = {1e30, 1e30, 1e30}, mx[3] = {-1e30, -1e30, -1e30};
    std::size_t dreiecke = 0;
    for (const karte::ImportTeil& t : z.netz.teile) {
        dreiecke += t.dreiecke.size();
        for (const karte::ImportPunkt& p : t.punkte) {
            const double v[3] = {p.x, p.y, p.z};
            for (int i = 0; i < 3; ++i) {
                mn[i] = std::min(mn[i], v[i]);
                mx[i] = std::max(mx[i], v[i]);
            }
        }
    }
    if (dreiecke == 0 || mn[0] > mx[0]) { return false; }
    const karte::Spielfigur fig = karte::spielfigur(optimiererRegelwerk());
    const double hoch = fig.hoehe();
    const double b = mx[0] - mn[0], t = mx[1] - mn[1], h = mx[2] - mn[2];
    char text[256];
    std::snprintf(text, sizeof(text), trK(Str::KeCwGroesse), karte::zahlText(static_cast<float>(b)).c_str(), karte::zahlText(static_cast<float>(t)).c_str(),
                  karte::zahlText(static_cast<float>(h)).c_str(), karte::zahlText(static_cast<float>(h / hoch)).c_str());
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
    if (z.ersetzt.empty()) {
        ImGui::SameLine();
        if (ImGui::Button((std::string(trK(Str::KeCwAufFigur)) + "##giauffigur").c_str()) && h > 0.001) {
            z.skala = static_cast<float>(static_cast<double>(z.skala) * hoch / h);
            neu = true;
        }
        ImGui::SetItemTooltip("%s", trK(Str::KeCwAufFigurTip));
        // OBJBRUSH: die laengste Seite in Karteneinheiten vorgeben - fuer ganze Karten ("Hoehe = Testfigur" passt nur fuer Figuren)
        const double laengste = std::max({b, t, h});
        float soll = static_cast<float>(laengste);
        ImGui::SetNextItemWidth(std::round(110.0F * sk));
        if (ImGui::InputFloat((std::string(trK(Str::KeObLaengste)) + "##gilaengste").c_str(), &soll, 0.0F, 0.0F, "%.0f", ImGuiInputTextFlags_EnterReturnsTrue) &&
            soll > 0.0F && laengste > 0.001) {
            z.skala = static_cast<float>(static_cast<double>(z.skala) * static_cast<double>(soll) / laengste);
            neu = true;
        }
        ImGui::SetItemTooltip("%s", trK(Str::KeObLaengsteTip));
    }
    // OBJBRUSH: eine flache Karte (viel breiter und tiefer als hoch) waere von vorn ein Strich
    const bool flach = h < 0.25 * std::max(b, t);
    // die Vorderansicht: X nach rechts, Z nach oben; rechts daneben die Figur (32 x 64), die Fuesse auf der Unterkante des Modells
    // OBJBRUSH: bei vielen Teilen (eine ganze Karte) braucht die Tabelle den Platz - bei grosser Schrift blieben zwei Zeilen sichtbar
    const float hoehePx = std::round((z.netz.teile.size() > 8 ? 100.0F : 170.0F) * sk);
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const float breitePx = ImGui::GetContentRegionAvail().x;
    ImGui::InvisibleButton("##givorschau", ImVec2(breitePx, hoehePx));
    ImGui::SetItemTooltip("%s", trK(flach ? Str::KeObVorschauOben : Str::KeCwVorschauTip));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(o, ImVec2(o.x + breitePx, o.y + hoehePx), IM_COL32(28, 30, 34, 255), 3.0F);
    if (flach) {
        // von oben (X nach rechts, Y nach oben): nach Hoehe geschichtet (tiefe Flaechen zuerst) und nach Hoehe gefaerbt; unten links ein
        // Massbalken (eine Zweierpotenz, hoechstens ein Viertel der Breite) und der Grundriss der Testfigur
        const double randO = 10.0 * static_cast<double>(sk);
        const double mO = std::min((static_cast<double>(breitePx) - 2 * randO) / std::max(b, 1e-6), (static_cast<double>(hoehePx) - 2 * randO) / std::max(t, 1e-6));
        const double xO = static_cast<double>(o.x) + (static_cast<double>(breitePx) - b * mO) * 0.5;
        const double yO = static_cast<double>(o.y) + (static_cast<double>(hoehePx) + t * mO) * 0.5;
        const auto PO = [&](double x, double y) { return ImVec2(static_cast<float>(xO + (x - mn[0]) * mO), static_cast<float>(yO - (y - mn[1]) * mO)); };
        dl->PushClipRect(o, ImVec2(o.x + breitePx, o.y + hoehePx), true);
        constexpr int kSchichten = 8;
        std::size_t oben = 0;
        for (int schicht = 0; schicht < kSchichten; ++schicht) {
            for (const karte::ImportTeil& teil : z.netz.teile) {
                for (const auto& d : teil.dreiecke) {
                    if (d[0] >= teil.punkte.size() || d[1] >= teil.punkte.size() || d[2] >= teil.punkte.size()) { continue; }
                    const karte::ImportPunkt& a = teil.punkte[d[0]];
                    const karte::ImportPunkt& c = teil.punkte[d[1]];
                    const karte::ImportPunkt& e2 = teil.punkte[d[2]];
                    const double hz = std::clamp(((a.z + c.z + e2.z) / 3.0 - mn[2]) / std::max(h, 1e-6), 0.0, 1.0);
                    if (std::min(static_cast<int>(hz * kSchichten), kSchichten - 1) != schicht || oben >= 120000) { continue; }
                    const int g = static_cast<int>(std::lround(70.0 + 160.0 * hz));
                    dl->AddTriangleFilled(PO(a.x, a.y), PO(c.x, c.y), PO(e2.x, e2.y), IM_COL32(g, g, std::min(255, g + 15), 255));
                    ++oben;
                }
            }
        }
        double balken = 1.0;
        while (balken * 2.0 <= b / 4.0) { balken *= 2.0; }
        const float bx = o.x + static_cast<float>(randO);
        const float by = o.y + hoehePx - static_cast<float>(randO) * 0.6F;
        const ImU32 hell = IM_COL32(235, 235, 235, 255);
        dl->AddLine(ImVec2(bx, by), ImVec2(bx + static_cast<float>(balken * mO), by), hell, 2.0F);
        dl->AddText(ImVec2(bx + static_cast<float>(balken * mO) + 6.0F, by - ImGui::GetFontSize() * 0.6F), hell, karte::zahlText(static_cast<float>(balken)).c_str());
        const float fq = std::max(2.0F, static_cast<float>(fig.halb * 2.0 * mO));
        dl->AddRectFilled(ImVec2(bx, by - 6.0F - fq), ImVec2(bx + fq, by - 6.0F), IM_COL32(255, 158, 38, 255));
        dl->PopClipRect();
        ++z.vorschauGezeichnet;
        return neu;
    }
    const double luecke = std::max(16.0, b * 0.1);
    const double figB = fig.halb * 2.0;
    const double spanX = b + luecke + figB;
    const double spanZ = std::max(h, hoch);
    const double rand = 12.0 * static_cast<double>(sk);
    const double m = std::min((static_cast<double>(breitePx) - 2 * rand) / spanX, (static_cast<double>(hoehePx) - 2 * rand) / spanZ);
    const double x0 = static_cast<double>(o.x) + rand + (static_cast<double>(breitePx) - 2 * rand - spanX * m) * 0.5;
    const double boden = static_cast<double>(o.y + hoehePx) - rand;
    const auto P = [&](double x, double zz) { return ImVec2(static_cast<float>(x0 + (x - mn[0]) * m), static_cast<float>(boden - (zz - mn[2]) * m)); };
    dl->PushClipRect(o, ImVec2(o.x + breitePx, o.y + hoehePx), true);
    dl->AddLine(ImVec2(o.x, static_cast<float>(boden)), ImVec2(o.x + breitePx, static_cast<float>(boden)), IM_COL32(90, 90, 90, 255));
    std::size_t gezeichnet = 0;
    for (const karte::ImportTeil& teil : z.netz.teile) {
        for (const auto& d : teil.dreiecke) {
            if (gezeichnet >= 40000) { break; }   // sehr grosse Modelle: die ersten 40000 Dreiecke (Vorschau)
            if (d[0] >= teil.punkte.size() || d[1] >= teil.punkte.size() || d[2] >= teil.punkte.size()) { continue; }
            const karte::ImportPunkt& a = teil.punkte[d[0]];
            const karte::ImportPunkt& c = teil.punkte[d[1]];
            const karte::ImportPunkt& e2 = teil.punkte[d[2]];
            // Helligkeit nach der Normalen (zur Kamera -y; Netze laufen von aussen gegen den Uhrzeiger)
            const double ux = c.x - a.x, uy = c.y - a.y, uz = c.z - a.z, vx = e2.x - a.x, vy = e2.y - a.y, vz = e2.z - a.z;
            const double ny = uz * vx - ux * vz;
            const double l = std::sqrt((uy * vz - uz * vy) * (uy * vz - uz * vy) + ny * ny + (ux * vy - uy * vx) * (ux * vy - uy * vx));
            const double hell = l > 0 ? 0.35 + 0.65 * std::fabs(ny / l) : 0.5;
            const int g = static_cast<int>(std::lround(90.0 + 120.0 * hell));
            dl->AddTriangleFilled(P(a.x, a.z), P(c.x, c.z), P(e2.x, e2.z), IM_COL32(g, g, std::min(255, g + 15), 200));
            ++gezeichnet;
        }
    }
    // die Testfigur: Kasten, Marke STEPSIZE, Hoehe
    const double fx = mx[0] + luecke;
    const ImU32 orange = IM_COL32(255, 158, 38, 255);
    dl->AddRect(P(fx, mn[2] + hoch), P(fx + figB, mn[2]), orange, 0.0F, 0, 2.0F);
    dl->AddLine(P(fx - 4, mn[2] + fig.stufe), P(fx + figB + 4, mn[2] + fig.stufe), IM_COL32(102, 242, 115, 255), 1.5F);
    dl->AddLine(P(fx, mn[2] + fig.geduckt - fig.unten), P(fx + figB, mn[2] + fig.geduckt - fig.unten), IM_COL32(115, 204, 255, 255), 1.0F);
    const std::string zahl = karte::zahlText(static_cast<float>(hoch));
    dl->AddText(ImVec2(P(fx + figB, mn[2] + hoch).x + 4.0F, P(fx + figB, mn[2] + hoch).y), orange, zahl.c_str());
    dl->PopClipRect();
    ++z.vorschauGezeichnet;
    return neu;
}

}  // namespace

void geoImportDialogZeichnen() {
    GeoImportZustand& z = e().geoImport;
    if (!z.offen) { return; }
    const std::string titel = std::string(trK(Str::KeGiTitel)) + "###geoimport";
    // rc610 TUT-GEO: Groesse mit der Schrift des Karten-Editors (13 Punkte = 1, wie die Ansichten; sie waechst mit der
    // Oberflaechengroesse und den DPI), hoechstens 60 x 80 % des Fensters (daneben bleibt Platz fuer das Tutorial); die Tabelle fuellt es bis ueber die Knoepfe - bei
    // 150 % lag die dritte Zeile unter dem festen Tabellenrand von 220 Punkten, und die Vorschau war abgeschnitten
    const float sk = std::max(1.0F, ImGui::GetFontSize() / 13.0F);
    const ImVec2 platz = ImGui::GetMainViewport()->WorkSize;
    ImGui::SetNextWindowSize(ImVec2(std::min(std::round(760.0F * sk), platz.x * 0.6F), std::min(std::round(700.0F * sk), platz.y * 0.8F)),
                             ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5F, 0.5F));
    bool offen = true;
    if (ui::fensterBegin(titel.c_str(), &offen)) {
        ImGui::TextUnformatted(z.datei.c_str());
        bool neuLesen = false;
        // ASEB: ein misc_model hat seine Lage schon (modelscale); ein Modell wie q3map2 hat Z oben und seine Shader
        if (z.ersetzt.empty()) {
            ImGui::SetNextItemWidth(std::round(120.0F * sk));
            neuLesen |= ImGui::InputFloat((std::string(trK(Str::KeGiSkala)) + "##giskala").c_str(), &z.skala, 0.0F, 0.0F, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::SetItemTooltip("%s", trK(Str::KeObSkalaTip));   // OBJBRUSH: ein ganzes Level ist mit 1 meist viel zu klein
        }
        if (!z.modellNamen) {
            ImGui::SameLine();
            ImGui::BeginDisabled(z.vorlage != 0);   // CW-IMPORT Punkt 2: die anderen Vorlagen legen die Achsen selbst fest
            neuLesen |= ImGui::Checkbox((std::string(trK(Str::KeGiYOben)) + "##giyoben").c_str(), &z.yOben);
            ImGui::EndDisabled();
            neuLesen |= vorlageZeichnen(sk);
            ImGui::SetNextItemWidth(std::round(260.0F * sk));
            if (ImGui::InputText((std::string(trK(Str::KeGiVorsatz)) + "##givorsatz").c_str(), z.vorsatz, sizeof(z.vorsatz))) { z.neu = true; }
        } else {
            ImGui::TextDisabled("%s", trK(Str::KeGiModellNamen));
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::SetTooltip("%s", trK(Str::KeGiModellNamenTip)); }
        }
        if (ImGui::Checkbox((std::string(trK(Str::KeCwUmdrehen)) + "##giumdrehen").c_str(), &z.umdrehen)) {   // CW-IMPORT Punkt 2 (EaW)
            neuLesen = true;
            einstellungenSpeichern();
        }
        ImGui::SetItemTooltip("%s", trK(Str::KeCwUmdrehenTip));
        ImGui::SameLine();
        ImGui::Checkbox((std::string(trK(Str::KeGiOptimierer)) + "##gioptimierer").c_str(), &z.optimierer);
        // OBJBRUSH2: Volumen fuellen (ab Werk an); aus: wie bis rc613 je ebene Flaeche eines offenen Teils ein Prisma
        ImGui::SameLine();
        if (ImGui::Checkbox((std::string(trK(Str::KeOb2Volumen)) + "##givolumen").c_str(), &z.volumen)) {
            z.neu = true;
            einstellungenSpeichern();
        }
        ImGui::SetItemTooltip("%s", trK(Str::KeOb2VolumenTip));
        // OBJBRUSH3 T2b: "Simplify curved surfaces" mit der groessten Abweichung in Einheiten (0 = genau, ab Werk); nur mit Fill volumes
        {
            ImGui::BeginDisabled(!z.volumen);
            char stufen[5][32];
            const char* namen[5];
            for (int i = 0; i < 5; ++i) {
                if (i == 0) {
                    std::snprintf(stufen[i], sizeof(stufen[i]), "%s", trK(Str::KeOb3NaeherungGenau));
                } else {
                    std::snprintf(stufen[i], sizeof(stufen[i]), "%g", karte::kNaeherungStufen[i]);
                }
                namen[i] = stufen[i];
            }
            ImGui::SetNextItemWidth(ImGui::CalcTextSize(stufen[0]).x + ImGui::GetFrameHeight() * 2.0F);
            if (ImGui::Combo((std::string(trK(Str::KeOb3Naeherung)) + "##ginaeherung").c_str(), &z.naeherung, namen, 5)) {
                z.neu = true;
                einstellungenSpeichern();
            }
            ImGui::SetItemTooltip("%s", trK(Str::KeOb3NaeherungTip));
            ImGui::EndDisabled();
        }
        // OBJBRUSH: der beim Oeffnen erkannte Umlauf und die Bilder, die die Datei mitbringt
        if (z.umlaufErkannt) { cjkTextWrapped("%s", trK(Str::KeObUmlauf)); }
        if (!z.modellNamen && z.ersetzt.empty()) {
            if (!z.bilder.bilder.empty()) {
                char bt[512];
                std::snprintf(bt, sizeof(bt), trK(Str::KeObBilder), static_cast<int>(z.bilder.bilder.size()), (optionen().shaderVorsatz + z.bilder.stamm + "/").c_str());
                cjkTextWrapped("%s", bt);
                if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", trK(Str::KeObBilderTip)); }
            }
            std::vector<std::string> fehlt;   // genannte Bilder, die nicht neben der Datei liegen
            for (const karte::ImportTeil& teil : z.netz.teile) {
                if (!teil.textur.empty() && teil.texturDaten.empty() && std::find(fehlt.begin(), fehlt.end(), teil.textur) == fehlt.end()) { fehlt.push_back(teil.textur); }
            }
            if (!fehlt.empty()) {
                char bt[512];
                std::snprintf(bt, sizeof(bt), trK(Str::KeObBilderFehlen), static_cast<int>(fehlt.size()));
                cjkTextWrapped("%s", bt);
            }
        }
        neuLesen |= groesseUndVorschau(sk);
        if (neuLesen && z.skala > 0.0F && z.ersetzt.empty() && !z.datei.empty()) {
            const std::vector<int> alt = z.wahl;
            if (geoImportLaden(z.datei) && alt.size() == z.wahl.size()) {
                z.wahl = alt;
                z.neu = true;
            }
        }
        const char* arten[3] = {trK(Str::KeGiAuto), trK(Str::KeGiPinsel), trK(Str::KeGiModellClip)};
        float artBreite = 0.0F;   // die Klappliste so breit wie ihr laengster Eintrag (in jeder Sprache)
        for (const char* a : arten) { artBreite = std::max(artBreite, ImGui::CalcTextSize(a).x); }
        artBreite += ImGui::GetFrameHeight() + ImGui::GetStyle().FramePadding.x * 2.0F;
        // ASEB: der Teil so breit wie sein laengster Name (Koerper "1: holz (+1)"; in Japanisch schnitt die alte Dehnung ab),
        // hoechstens 40 % der Tabelle - laengere zeigt der Tooltip ganz
        float teilBreite = ImGui::CalcTextSize(trK(Str::KeGiTeil)).x;
        for (const karte::ImportTeil& t : z.netz.teile) { teilBreite = std::max(teilBreite, ImGui::CalcTextSize(t.name.c_str()).x); }
        teilBreite = std::min(teilBreite + ImGui::GetStyle().CellPadding.x * 2.0F, ImGui::GetContentRegionAvail().x * 0.4F);
        // OBJBRUSH: eine ganze Karte hat Dutzende Teile - die Wahl aller Zeilen auf einmal, dazu was insgesamt entsteht
        if (z.wahl.size() > 1) {
            int alle = z.wahl.front();
            for (const int w : z.wahl) {
                if (w != alle) { alle = -1; }
            }
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(trK(Str::KeObAlle));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(artBreite);
            if (ImGui::Combo("##gialle", &alle, arten, 3) && alle >= 0) {
                for (int& w : z.wahl) { w = alle; }
                z.neu = true;
            }
            e().klappOrte.push_back({"##gialle", ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y, ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y});
            ImGui::SetItemTooltip("%s", trK(Str::KeObAlleTip));
            std::size_t pinsel = 0, modelle = 0;
            for (const karte::TeilErgebnis& r : z.vorschau) {
                pinsel += r.pinsel.size();
                modelle += r.art == karte::TeilArt::ModellClip ? 1 : 0;
            }
            char st[256];
            std::snprintf(st, sizeof(st), trK(Str::KeObSumme), static_cast<int>(pinsel), static_cast<int>(modelle));
            ImGui::SameLine();
            ImGui::TextUnformatted(st);
        }
        // die Tabelle fuellt das Fenster bis ueber die Knoepfe; Dreiecke und Geschlossen so breit wie ihr Inhalt
        if (ImGui::BeginTable("##giteile", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                              ImVec2(0.0F, std::max(ImGui::GetFrameHeightWithSpacing() * 3.0F, ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing())))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn(trK(Str::KeGiTeil), ImGuiTableColumnFlags_WidthFixed, teilBreite);
            ImGui::TableSetupColumn(trK(Str::KeGiDreiecke), ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn(trK(Str::KeGiGeschlossen), ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn(trK(Str::KeGiArt), ImGuiTableColumnFlags_WidthFixed, artBreite);
            ImGui::TableSetupColumn(trK(Str::KeGiErgebnis), ImGuiTableColumnFlags_WidthStretch, 2.0F);
            ImGui::TableHeadersRow();
            for (std::size_t i = 0; i < z.netz.teile.size() && i < z.vorschau.size(); ++i) {
                const karte::TeilErgebnis& r = z.vorschau[i];
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(z.netz.teile[i].name.c_str());
                if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", z.netz.teile[i].name.c_str()); }
                ImGui::TableNextColumn();
                ImGui::Text("%d", static_cast<int>(r.dreiecke));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(r.geschlossen ? trK(Str::KeGiJa) : trK(Str::KeGiNein));
                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(-1);
                const std::string id = "##giart" + std::to_string(i);
                // OBJBRUSH: nur diese Zeile neu rechnen (vorher alle Teile - bei einer ganzen Karte stand das Fenster bei jeder Wahl)
                if (ImGui::Combo(id.c_str(), &z.wahl[i], arten, 3)) { z.vorschau[i] = karte::teilUmwandeln(z.netz.teile[i], static_cast<karte::TeilArt>(z.wahl[i]), optionen()); }
                // die Lage fuer den Selbsttest (ImGui meldet eine Klappliste nicht unter ihrer Kennung, wie klappe())
                e().klappOrte.push_back({id, ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y, ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y});
                ImGui::TableNextColumn();
                char t[256];
                std::snprintf(t, sizeof(t), trKN(Str::KeGiVorschauText, r.pinsel.size()), static_cast<int>(r.pinsel.size()),
                              r.detail ? trK(Str::KeGiDetail) : trK(Str::KeGiStruktur));
                std::string text = t;
                if (r.art == karte::TeilArt::ModellClip) { text += std::string(" + ") + trK(Str::KeGiModellClip); }
                // umbrechen statt abschneiden (p_karte: "1 個(detail) + モデル + クリップ" lief im Japanischen ueber den Rand)
                cjkTextWrapped("%s", text.c_str());
            }
            ImGui::EndTable();
        }
        if (z.neu) { vorschauRechnen(); }
        if (ImGui::Button((std::string(trK(Str::KeGiEinfuegen)) + "##gieinfuegen").c_str())) { geoImportEinfuegen(); }
        ImGui::SameLine();
        if (ImGui::Button((std::string(trK(Str::KeGiAbbrechen)) + "##giabbrechen").c_str())) { z.offen = false; }
    }
    ImGui::End();
    if (!offen) { z.offen = false; }
}

}  // namespace bhed::gui::karteneditor
