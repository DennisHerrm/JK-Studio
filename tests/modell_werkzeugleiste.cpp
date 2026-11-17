// modell_werkzeugleiste.cpp - E2 (nach rc613): die Rechnung der Werkzeugleiste wie Blender 5.0 ohne Fenster
// (bhed/modell/werkzeugleiste.h)
//
//   Form          die Schwellen genau an 80 und 120 Punkten (space_toolsystem_common.py: "> 80", "> 120") und an den Rastpunkten
//   Einrasten     jede Breite 0..300 gegen die Regel von ED_region_generic_tools_region_snap_size (area_utils.cc 40-69): 56 bis 76,
//                 96 von 77 bis 110, 124 von 111 bis 124, darueber frei
//   widget_unit   wm_window.cc 680-697 bei Oberflaechengroesse 0,5 / 1 / 1,25 / 1,5 / 2 / 3 (von Hand nachgerechnet)
//   Ziehen        region_scale_modal: Einrasten, Schwelle 2 * widget_unit, Verstecken unter UI_UNIT_X, Wiederzeigen aus der
//                 versteckten Leiste (Ursprung 0), Grenze hoechstens, Begrenzung beim Wiederzeigen (region_scale_validate_size)
//   Aufteilung    gegen Blenders eigene Generatoren: Y:\werkzeuge\e2\generator_pruefen.py laesst _layout_generator_single_column
//                 und _multi_columns aus der installierten space_toolsystem_common.py (Blender 5.0) mit einem Ersatz-Layout laufen;
//                 kBlender unten ist seine Ausgabe (generator_ausgabe.txt)
//   Kuerzen       UI_text_clip_middle_ex mit einer festen Zeichenbreite: Mitte, Ende bei weniger als 10 Bytes links oder kleinem
//                 Ueberstand, ohne Punkte, wenn nichts passt; UTF-8 bleibt ganz
//
// Aufruf: modellwerkzeugleistetest
#include "bhed/modell/werkzeugleiste.h"

#include <cstddef>
#include <cstdio>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {
int fails = 0;
void expect(const std::string& what, bool ok) {
    std::printf("%s %s\n", ok ? "OK    " : "FEHLER", what.c_str());
    if (!ok) { ++fails; }
}
using namespace bhed::modell::leiste;

// Ausgabe von generator_pruefen.py (Blender 5.0, space_toolsystem_common.py)
const char* const kBlender = R"(1 WWWWTWWWWWW => g0: [0] [1] [2] [3] | g1: [4] [5] [6] [7] [8] [9]
1 WWWWTWWWWW => g0: [0] [1] [2] [3] | g1: [4] [5] [6] [7] [8]
1 WWWWTWWWW => g0: [0] [1] [2] [3] | g1: [4] [5] [6] [7]
1 WWWWTWWW => g0: [0] [1] [2] [3] | g1: [4] [5] [6]
1 WWWWTW => g0: [0] [1] [2] [3] | g1: [4]
1 W => g0: [0]
1 WW => g0: [0] [1]
1 WWW => g0: [0] [1] [2]
1 TWW => g0:  | g1: [0] [1]
1 WWTTWW => g0: [0] [1] | g1:  | g2: [2] [3]
1 WWWWTWWWWWWWWT => g0: [0] [1] [2] [3] | g1: [4] [5] [6] [7] [8] [9] [10] [11] | g2:
1 - => g0:
2 WWWWTWWWWWW => g0: [0,1] [2,3] [] | g1: [4,5] [6,7] [8,9] []
2 WWWWTWWWWW => g0: [0,1] [2,3] [] | g1: [4,5] [6,7] [8,-1]
2 WWWWTWWWW => g0: [0,1] [2,3] [] | g1: [4,5] [6,7] []
2 WWWWTWWW => g0: [0,1] [2,3] [] | g1: [4,5] [6,-1]
2 WWWWTW => g0: [0,1] [2,3] [] | g1: [4,-1]
2 W => g0: [0,-1]
2 WW => g0: [0,1] []
2 WWW => g0: [0,1] [2,-1]
2 TWW => g0: [] | g1: [0,1] []
2 WWTTWW => g0: [0,1] [] | g1: [] | g2: [2,3] []
2 WWWWTWWWWWWWWT => g0: [0,1] [2,3] [] | g1: [4,5] [6,7] [8,9] [10,11] [] | g2: []
2 - => g0: []
3 WWWWTWWWWWW => g0: [0,1,2] [3] | g1: [4,5,6] [7,8,9] []
3 WWWWTWWWWW => g0: [0,1,2] [3] | g1: [4,5,6] [7,8,-1]
3 WWWWTWWWW => g0: [0,1,2] [3] | g1: [4,5,6] [7]
3 WWWWTWWW => g0: [0,1,2] [3] | g1: [4,5,6] []
3 WWWWTW => g0: [0,1,2] [3] | g1: [4]
3 W => g0: [0]
3 WW => g0: [0,1,-1]
3 WWW => g0: [0,1,2] []
3 TWW => g0: [-1] | g1: [0,1,-1]
3 WWTTWW => g0: [0,1,-1] | g1: [-1] | g2: [2,3,-1]
3 WWWWTWWWWWWWWT => g0: [0,1,2] [3] | g1: [4,5,6] [7,8,9] [10,11,-1] | g2: []
3 - => g0: []
)";

std::string alsText(const std::vector<Gruppe>& g) {
    std::string s;
    for (std::size_t i = 0; i < g.size(); ++i) {
        if (i > 0) { s += " | "; }
        s += "g" + std::to_string(i) + ": ";
        for (std::size_t z = 0; z < g[i].size(); ++z) {
            if (z > 0) { s += " "; }
            s += "[";
            for (std::size_t c = 0; c < g[i][z].size(); ++c) {
                if (c > 0) { s += ","; }
                s += std::to_string(g[i][z][c]);
            }
            s += "]";
        }
    }
    return s;
}

void formTests() {
    expect("Form 56 Punkte (Vorgabe UI_TOOLBAR_WIDTH): eine Spalte ohne Namen", formAus(56.0F) == Form{1, false});
    expect("Form genau 80: noch eine Spalte (Blender: > 80)", formAus(80.0F) == Form{1, false});
    expect("Form 80,5: zwei Spalten", formAus(80.5F) == Form{2, false});
    expect("Form 96 (Rastpunkt): zwei Spalten", formAus(96.0F) == Form{2, false});
    expect("Form genau 120: noch zwei Spalten ohne Namen (Blender: > 120)", formAus(120.0F) == Form{2, false});
    expect("Form 120,5: eine Spalte mit Namen", formAus(120.5F) == Form{1, true});
    expect("Form 124 (Rastpunkt): mit Namen", formAus(124.0F) == Form{1, true});
    expect("Umrechnung: 1 Spalte = 56, 2 = 96, 2,7 = 124 Punkte; 80 = 1,6 und 120 = 2,6 Spalten",
           punkteAusSpalten(1.0F) == 56.0F && punkteAusSpalten(2.0F) == 96.0F && static_cast<int>(punkteAusSpalten(2.7F)) == 124 &&
               spaltenAusPunkten(80.0F) == 1.6F && spaltenAusPunkten(120.0F) == 2.6F);
}

void rastTests() {
    const std::vector<int> r = rastpunkte();
    expect("Rastpunkte bei aspect 1: 56, 96, 124", r == std::vector<int>{56, 96, 124});
    bool alle = true;
    std::string erster;
    for (int g = 0; g <= 300; ++g) {
        const int soll = g <= 76 ? 56 : (g <= 110 ? 96 : (g <= 124 ? 124 : g));
        if (einrasten(g) != soll && erster.empty()) { erster = std::to_string(g) + " -> " + std::to_string(einrasten(g)); }
        alle = alle && einrasten(g) == soll;
    }
    expect("Einrasten 0..300: bis 76 -> 56, 77..110 -> 96 (Gleichstand 76/110 bleibt beim kleineren), 111..124 -> 124, darueber frei" +
               (erster.empty() ? std::string() : " (zuerst falsch: " + erster + ")"),
           alle);
    expect("Einrasten mit aspect 2 (gezoomte Leiste): Rastpunkte 28, 48, 62", rastpunkte(2.0F) == std::vector<int>{28, 48, 62} && einrasten(40, 2.0F) == 48);
}

void einheitTests() {
    expect("widget_unit: 0,5 -> 11, 1 -> 20, 1,25 -> 25, 1,5 -> 29, 2 -> 40, 3 -> 60",
           widgetEinheit(0.5F) == 11 && widgetEinheit(1.0F) == 20 && widgetEinheit(1.25F) == 25 && widgetEinheit(1.5F) == 29 &&
               widgetEinheit(2.0F) == 40 && widgetEinheit(3.0F) == 60);
    expect("pixelsize: 1 bis 1,77, 2 ab 1,78 (U.dpi / 64), 3 bei 3", pixelGroesse(1.0F) == 1 && pixelGroesse(1.77F) == 1 && pixelGroesse(1.78F) == 2 &&
                                                                     pixelGroesse(3.0F) == 3);
}

void zugTests() {
    const auto z = [](int u, int d, int h, float sf, bool v) { return ziehen(u, d, h, sf, v); };
    expect("Ziehen 56 +10 -> rastet auf 56", z(56, 10, 1000, 1.0F, false) == Zug{56, false});
    expect("Ziehen 56 +21 (77) -> 96", z(56, 21, 1000, 1.0F, false) == Zug{96, false});
    expect("Ziehen 56 +54 (110) -> 96", z(56, 54, 1000, 1.0F, false) == Zug{96, false});
    expect("Ziehen 56 +55 (111) -> 124", z(56, 55, 1000, 1.0F, false) == Zug{124, false});
    expect("Ziehen 56 +69 (125) -> frei 125", z(56, 69, 1000, 1.0F, false) == Zug{125, false});
    expect("Ziehen 160 -40 (120) -> 124", z(160, -40, 1000, 1.0F, false) == Zug{124, false});
    expect("Ziehen 56 -36 (20) -> bleibt sichtbar, 56", z(56, -36, 1000, 1.0F, false) == Zug{56, false});
    expect("Ziehen 56 -37 (19 < UI_UNIT_X 20) -> versteckt, Breite bleibt 56", z(56, -37, 1000, 1.0F, false) == Zug{56, true});
    expect("Ziehen 96 -80 (16) -> versteckt, Breite bleibt 96", z(96, -80, 1000, 1.0F, false) == Zug{96, true});
    expect("aus der versteckten Leiste (Ursprung 0) +19 -> bleibt versteckt", z(0, 19, 1000, 1.0F, true) == Zug{0, true});
    expect("aus der versteckten Leiste +20 -> wieder da, 56", z(0, 20, 1000, 1.0F, true) == Zug{56, false});
    expect("aus der versteckten Leiste +80 -> wieder da, 96", z(0, 80, 1000, 1.0F, true) == Zug{96, false});
    expect("versteckt, dann zurueck in derselben Bewegung: 56 -40 versteckt, 56 +0 wieder da",
           z(56, -40, 1000, 1.0F, false).versteckt && z(56, 0, 1000, 1.0F, true) == Zug{56, false});
    expect("Grenze 100: 56 +60 -> 100, rastet auf 96", z(56, 60, 100, 1.0F, false) == Zug{96, false});
    expect("Grenze 90: 56 +60 -> 90, kein Rasten ueber die Grenze (96 > 90)", z(56, 60, 90, 1.0F, false) == Zug{90, false});
    expect("Wiederzeigen mit Grenze 60: 60 - widget_unit/scale 20 = 40", z(0, 100, 60, 1.0F, true) == Zug{40, false});
    expect("Oberflaeche 2: Schwelle 80, Verstecken unter 40 Punkten", z(56, -17, 1000, 2.0F, false) == Zug{56, true} && z(56, -16, 1000, 2.0F, false) == Zug{56, false});
    expect("Oberflaeche 0,5: Schwelle 22 - 30 rastet nicht mehr (|30-56| = 26), 11 versteckt nicht",
           z(56, -26, 1000, 0.5F, false) == Zug{30, false} && z(56, -45, 1000, 0.5F, false) == Zug{11, false} && z(56, -46, 1000, 0.5F, false).versteckt);
}

void aufteilTests() {
    std::istringstream ein(kBlender);
    std::string zeile;
    int faelle = 0;
    while (std::getline(ein, zeile)) {
        if (zeile.empty()) { continue; }
        const std::size_t pfeil = zeile.find(" => ");
        const int spalten = zeile[0] - '0';
        const std::string eingabe = zeile.substr(2, pfeil - 2);
        std::vector<bool> trenner;
        for (const char c : eingabe) {
            if (c == 'W' || c == 'T') { trenner.push_back(c == 'T'); }
        }
        // eine leere Gruppe endet in der Ausgabe mit "g<n>: " - Leerzeichen am Zeilenende zaehlen nicht
        const auto ohneRest = [](std::string s) {
            while (!s.empty() && s.back() == ' ') { s.pop_back(); }
            return s;
        };
        const std::string soll = ohneRest(zeile.substr(pfeil + 4));
        const std::string ist = ohneRest(alsText(aufteilen(trenner, spalten)));
        expect("Aufteilung " + zeile.substr(0, pfeil) + " wie Blender" + (ist == soll ? std::string() : " - ist: " + ist), ist == soll);
        ++faelle;
    }
    expect("Aufteilung: alle 36 Faelle der Blender-Ausgabe geprueft", faelle == 36);
}

// feste Breite: ASCII 7, jedes Zeichen aus mehreren Bytes (CJK, die Punkte) 14
float breite(std::string_view s) {
    float b = 0.0F;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const std::size_t n = c < 0x80U ? 1U : (c < 0xE0U ? 2U : (c < 0xF0U ? 3U : 4U));
        b += n == 1U ? 7.0F : 14.0F;
        i += n;
    }
    return b;
}

void kuerzTests() {
    const std::string p = "\xe2\x80\xa6";
    expect("Kuerzen: passt -> unveraendert", kuerzen("Bevel", 100.0F, 32.0F, breite) == "Bevel");
    expect("Kuerzen: genau so breit -> unveraendert", kuerzen("Bevel", 35.0F, 32.0F, breite) == "Bevel");
    // Extrude Region = 14 * 7 = 98; Platz 70: Teil (70-14)/2 = 28 -> links 3 Bytes < 10 -> Ende: 70-14 = 56 -> 7 Zeichen (49 < 56, 56 nicht)
    expect("Kuerzen: Extrude Region auf 70 -> 'Extrude' + Punkte am Ende (links < 10 Bytes)", kuerzen("Extrude Region", 70.0F, 32.0F, breite) == "Extrude" + p);
    // 40 Zeichen = 280 auf 200: Teil 93 -> links 13 (91 < 93, 98 nicht), Ueberstand 80 >= 32 -> Mitte, rechts 13 Zeichen
    const std::string lang = "abcdefghijklmnopqrstuvwxyz0123456789ABCD";
    expect("Kuerzen: 40 Zeichen auf 200 -> 13 + Punkte + 13 (Mitte)", kuerzen(lang, 200.0F, 32.0F, breite) == lang.substr(0, 13) + p + lang.substr(27));
    expect("Kuerzen: dieselben 40 Zeichen, Ueberstand 2 (278) < 32 -> am Ende", kuerzen(lang, 278.0F, 32.0F, breite) == lang.substr(0, 37) + p);
    expect("Kuerzen: Platz kleiner als die Punkte -> ohne Punkte, so viel wie passt", kuerzen("Extrude", 12.0F, 32.0F, breite) == "E");
    expect("Kuerzen: Platz 0 -> unveraendert (Blender: okwidth > 0)", kuerzen("Extrude", 0.0F, 32.0F, breite) == "Extrude");
    // "Oshidashi-ryoiki" (ja, sechs Zeichen zu je 3 Bytes, Text unten) = 6 * 14 = 84 auf 60: Teil 23 -> links 3 Bytes (14 < 23, 28 nicht) -> Ende: 46 -> 3 Zeichen (42 < 46)
    const std::string ja = "\xe6\x8a\xbc\xe3\x81\x97\xe5\x87\xba\xe3\x81\x97\xe9\xa0\x98\xe5\x9f\x9f";
    expect("Kuerzen: UTF-8 (ja) -> ganze Zeichen", kuerzen(ja, 60.0F, 32.0F, breite) == ja.substr(0, 9) + p);
    expect("vonVornBis: Summe muss kleiner als der Platz sein (Blender bricht bei >= ab)", vonVornBis("abc", 14.0F, breite) == 1 && vonVornBis("abc", 15.0F, breite) == 2);
    expect("vonHintenAb: das erste Zeichen zaehlt nie mit", vonHintenAb("abc", 100.0F, breite) == 1 && vonHintenAb("abc", 8.0F, breite) == 2);
}

}  // namespace

int main() {
    formTests();
    rastTests();
    einheitTests();
    zugTests();
    aufteilTests();
    kuerzTests();
    std::printf("%s\n", fails == 0 ? "ALLES OK" : "FEHLGESCHLAGEN");
    return fails == 0 ? 0 : 1;
}
