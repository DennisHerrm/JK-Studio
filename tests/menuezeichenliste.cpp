// menuezeichenliste.cpp - MD9OD: Gegenprobe "die Vorschau zeichnet dasselbe wie vorher".
//
// Aufruf: menuezeichenliste <ja|jk2|md> <ordner> [<ordner> ...]
//
// Liest jedes ui/**.menu der Spielordner (nur lesen) mit dem Regelwerk des Spiels und zeichnet jedes menuDef wie die
// Vorschau (zeichneMenu) - einmal wie gelesen und einmal nach Menus_OpenByName (onOpen gelaufen, Laufzeit) - mit Texten,
// Listen (Feeder), ownerdraws und der Schrift ergoec aus den Spieldaten, zur festen Zeit 0. Je Datei eine Zeile mit der
// Pruefsumme (FNV-1a, 64 Bit) ueber alle Zeichenbefehle, am Ende die Summe ueber alles. Zwei Fassungen des Programms mit
// derselben Ausgabe zeichnen jedes Menue dieser Daten bitgleich; eine Zeile, die abweicht, nennt das Menue.
// MENUE_ZEIGE=<pfad> (Umgebung): fuer diese Datei dazu jeden Zeichenbefehl "wie gelesen" (Art, Element, Lage, Farbe, Shader) -
// zum Nachsehen, was sich geaendert hat.
// Ohne Ordner oder ohne Menues: Hinweis, Rueckgabe 0 (der ctest laeuft dann nur als Aufrufprobe).
//
// Aufruf: menuezeichenliste kopf <ordner> [<ordner> ...]
// Gegenprobe fuer Spieldaten::liesAnfang mit den echten (gepackten) Archiven: fuer jede model.glm und jede .gla unter
// models/players muss der Anfang (1, 100, 144, 164, 65536, 131072 Bytes) Byte fuer Byte der Anfang der ganzen Datei sein.
// Dazu die Figurenwahl von Movie Duels MP: wie viele Zeilen von charMDAll diese Daten spielbar machen. Rueckgabe 1 bei
// einer Abweichung.
#include "bhed/menue/feeder.h"
#include "bhed/menue/menue.h"
#include "bhed/menue/ownerdraw.h"
#include "bhed/menue/skript.h"
#include "bhed/menue/spieldaten.h"
#include "bhed/menue/vorschau.h"
#include "bhed/shaderscript.h"

#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace bhed::menue;

namespace {

struct Summe {
    std::uint64_t h = 1469598103934665603ULL;
    void bytes(const void* p, std::size_t n) {
        const auto* b = static_cast<const unsigned char*>(p);
        for (std::size_t i = 0; i < n; ++i) {
            h ^= b[i];
            h *= 1099511628211ULL;
        }
    }
    void zahl(float f) { bytes(&f, sizeof(f)); }
    void ganz(int i) { bytes(&i, sizeof(i)); }
    void text(const std::string& s) {
        ganz(static_cast<int>(s.size()));
        bytes(s.data(), s.size());
    }
    void prims(const std::vector<Prim>& p) {
        ganz(static_cast<int>(p.size()));
        for (const Prim& x : p) {
            ganz(static_cast<int>(x.art));
            for (const float f : {x.x, x.y, x.w, x.h, x.s0, x.t0, x.s1, x.t1, x.farbe.r, x.farbe.g, x.farbe.b, x.farbe.a}) { zahl(f); }
            text(x.shader);
            ganz(x.item);
        }
    }
};

std::string klein(std::string s) {
    for (char& c : s) { c = c == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

// der Aufruf "kopf"; gegen einen Stand ohne liesAnfang gebaut: nichts zu pruefen
template <typename D>
int kopfProbe(const D& daten, const std::vector<std::string>& ordner) {
    std::string a;
    if constexpr (requires { daten.liesAnfang(std::string(), std::size_t{1}, a); }) {
        int dateien = 0, vergleiche = 0, fehler = 0;
        for (const std::string& pfad : daten.liste("models/players/", {".glm", ".gla"})) {
            const std::string k = klein(pfad);
            if (k.size() > 4 && k.compare(k.size() - 4, 4, ".glm") == 0 && (k.size() < 10 || k.compare(k.size() - 10, 10, "/model.glm") != 0)) { continue; }
            std::string ganz;
            if (!daten.lies(pfad, ganz)) { continue; }
            ++dateien;
            for (const std::size_t n : {std::size_t{1}, std::size_t{100}, std::size_t{144}, std::size_t{164}, std::size_t{65536}, std::size_t{131072}}) {
                ++vergleiche;
                const bool da = daten.liesAnfang(pfad, n, a);
                if (!da || a != ganz.substr(0, n)) {
                    ++fehler;
                    std::printf("FEHLER %s: Anfang %zu weicht ab (%s, %zu Bytes, Datei %zu)\n", pfad.c_str(), n, da ? "gelesen" : "nicht gelesen", a.size(),
                                ganz.size());
                }
            }
        }
        std::printf("menuezeichenliste kopf: %d Dateien, %d Vergleiche, %d Abweichungen\n", dateien, vergleiche, fehler);
        FeederDaten fd;
        fd.daten = &daten;
        fd.dialekt = Dialekt::MP;
        fd.spiel = Spiel::MD;
        fd.ordner = ordner;
        fd.baue();
        if constexpr (requires { fd.mdMpFigurenBauen(); }) {
            const auto t0 = std::chrono::steady_clock::now();
            fd.mdMpFigurenBauen();
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            int haupt = 0;
            std::string weg;   // die Zeilen von charMDAll (ab 0), die fehlen
            int erwartet = 0;
            for (const auto& z : fd.mdMpFiguren) {
                haupt += z.subDiv ? 0 : 1;
                for (; erwartet < z.zeile; ++erwartet) { weg += " " + std::to_string(erwartet); }
                erwartet = z.zeile + 1;
            }
            std::printf("Figurenwahl Movie Duels MP: Filter in %.0f ms, nicht spielbar die Zeilen:%s\n", ms, weg.empty() ? " keine" : weg.c_str());
            std::printf("Figurenwahl Movie Duels MP: %zu Zeilen spielbar (mit Abschlusszeile), davon %d Hauptzeilen; Liste 85: %zu, Liste 86: %zu\n",
                        fd.mdMpFiguren.size(), haupt, fd.eintraege(85.0F, 0).size(), fd.eintraege(86.0F, 0).size());
        }
        return fehler == 0 ? 0 : 1;
    } else {
        (void)ordner;
        std::printf("menuezeichenliste kopf: dieser Stand hat kein liesAnfang\n");
        return 0;
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("menuezeichenliste: Aufruf <ja|jk2|md> <ordner> ... - ohne Spielordner nichts zu tun\n");
        return 0;
    }
    const std::string welches = argv[1];
    const Spiel spiel = welches == "jk2" ? Spiel::JK2 : welches == "md" ? Spiel::MD : Spiel::JA;
    Spieldaten daten;
    std::vector<std::string> ordner;
    for (int i = 2; i < argc; ++i) {
        if (argv[i][0] == 0) { continue; }
        if (daten.ordnerDazu(argv[i])) { ordner.emplace_back(argv[i]); }
    }
    if (welches == "kopf") { return kopfProbe(daten, ordner); }
    const std::vector<std::string> dateien = daten.liste("ui/", {".menu"});
    if (dateien.empty()) {
        std::printf("menuezeichenliste %s: keine Menues gefunden (%zu Ordner)\n", welches.c_str(), ordner.size());
        return 0;
    }
    const Texte texte = ladeTexte(daten, spiel);
    Schrift schrift;
    {
        std::string fd;
        if (daten.lies("fonts/ergoec.fontdat", fd)) { (void)ladeFontdat("ergoec", fd, schrift); }
    }
    bhed::ShaderMap shader;   // Bild oder Shader (R_RegisterShaderNoMip)
    for (const std::string& sp : daten.liste("shaders/", {".shader"})) {
        std::string st;
        if (daten.lies(sp, st)) { bhed::parseShaderScript(st, shader); }
    }
    const auto bildDa = [&](const std::string& p0) {
        const std::string p = klein(p0);
        const std::size_t pt = p.rfind('.');
        if (shader.count(p) != 0 || (pt != std::string::npos && shader.count(p.substr(0, pt)) != 0)) { return true; }
        for (const char* e : {"", ".tga", ".jpg", ".png"}) {
            if (daten.gibt(p + e)) { return true; }
        }
        return false;
    };
    FeederDaten feeder[2];
    for (int i = 0; i < 2; ++i) {
        feeder[i].daten = &daten;
        feeder[i].dialekt = i == 0 ? Dialekt::SP : Dialekt::MP;
        feeder[i].spiel = spiel;
        feeder[i].ordner = ordner;
        feeder[i].se = [&texte](const std::string& key) { return texte.imSpiel("@" + key); };
        feeder[i].baue();
    }
    Summe gesamt;
    int menues = 0, gezeichnet = 0;
    for (const std::string& pfad : dateien) {
        std::string text;
        if (!daten.lies(pfad, text)) { continue; }
        const Datei d = lies(pfad, text, optionenFuer(pfad, spiel, daten.lader()));
        const Dialekt dl = d.dialekt;
        const FeederDaten* fd = &feeder[dl == Dialekt::MP ? 1 : 0];
        Umgebung u;
        u.texte = &texte;
        u.dialekt = dl;
        u.schrift = [&schrift](int) -> const Schrift* { return schrift.ok ? &schrift : nullptr; };
        u.schriftNamens = [&schrift](const std::string&) -> const Schrift* { return schrift.ok ? &schrift : nullptr; };
        u.cvar = [dl, spiel](const std::string& n) { return spielCvarVorgabe(dl, spiel, n); };
        u.feeder = [fd, cv = u.cvar](float f) { return fd->eintraege(f, fd->speziesIndex(cv("ui_char_model"))); };
        u.feederArt = [fd](float f) { return fd->art(f); };
        u.bildDa = bildDa;
        u.zeitMs = 0;
        if (spiel == Spiel::JK2) { u.jk2 = dl == Dialekt::MP ? Jk2Schrift::Mp : Jk2Schrift::Sp; }
        OdKontext k;
        k.dialekt = dl;
        k.spiel = spiel;
        k.daten = fd;
        k.cvar = u.cvar;
        k.se = [&texte](const std::string& key) { return texte.imSpiel("@" + key); };
        k.breite = [&schrift, j = u.jk2](const std::string& t, float sc, int, const std::string&) {
            return schrift.ok ? schriftBreite(schrift, t, sc, Kodierung::Latin1, false, j) : 0;
        };
        k.hoehe = [&schrift, j = u.jk2](float sc, int, const std::string&) { return schrift.ok ? schriftHoehe(schrift, sc, j) : 0; };
        k.bildDa = bildDa;
        k.zeitMs = 0;
        u.ownerDraw = [k](const OdAufruf& a) { return ownerDraw(a, k); };
        u.ownerDrawBreite = [k](int id, float scale) { return ownerDrawBreite(id, scale, k); };
        Summe statisch, offen;
        int prims = 0;
        for (std::size_t m = 0; m < d.menus.size(); ++m) {
            std::vector<Prim> p;
            zeichneMenu(d, static_cast<int>(m), u, p);
            statisch.prims(p);
            if (const char* zeige = std::getenv("MENUE_ZEIGE"); zeige != nullptr && klein(zeige) == klein(pfad)) {
                for (const Prim& x : p) {
                    const std::string element = x.item >= 0 && static_cast<std::size_t>(x.item) < d.menus[m].items.size()
                                                    ? d.menus[m].items[static_cast<std::size_t>(x.item)].window.name
                                                    : std::string("-");
                    std::printf("  %d %s %.2f %.2f %.2f %.2f farbe %.3f %.3f %.3f %.3f %s\n", static_cast<int>(x.art), element.c_str(),
                                static_cast<double>(x.x), static_cast<double>(x.y), static_cast<double>(x.w), static_cast<double>(x.h),
                                static_cast<double>(x.farbe.r), static_cast<double>(x.farbe.g), static_cast<double>(x.farbe.b),
                                static_cast<double>(x.farbe.a), x.shader.c_str());
                }
            }
            prims += static_cast<int>(p.size());
            // nach Menus_OpenByName: onOpen gelaufen, Flags und Aenderungen der Skripte aus der Laufzeit
            Laufzeit l;
            l.basis = u;
            l.start(d);
            l.oeffne(d.menus[m].window.name);
            Umgebung u2;
            l.fuelle(static_cast<int>(m), u2);
            Datei kopie = d;
            l.anwenden(kopie);
            std::vector<Prim> q;
            zeichneMenu(kopie, static_cast<int>(m), u2, q);
            offen.prims(q);
            ++menues;
            gezeichnet += p.empty() ? 0 : 1;
        }
        std::printf("%s %s %zu Menues %d Befehle %016llx %016llx\n", pfad.c_str(), dl == Dialekt::MP ? "MP" : "SP", d.menus.size(), prims,
                    static_cast<unsigned long long>(statisch.h), static_cast<unsigned long long>(offen.h));
        gesamt.text(pfad);
        gesamt.bytes(&statisch.h, sizeof(statisch.h));
        gesamt.bytes(&offen.h, sizeof(offen.h));
    }
    std::printf("menuezeichenliste %s: %zu Dateien, %d Menues (%d mit Zeichenbefehlen), Schrift %s, Summe %016llx\n", welches.c_str(), dateien.size(),
                menues, gezeichnet, schrift.ok ? "ergoec" : "fehlt", static_cast<unsigned long long>(gesamt.h));
    return 0;
}
