// karte_tempo5.h - TEMPO5 (21.11.): grosse Karten im Karteneditor. Schalter fuer den Vergleich im selben Programm (rot) und Zaehler ohne
// Uhr fuer den Selbsttest ke_tempo5 (gui/selbsttest_tempo5.inc). Notizen: docs/intern/NOTIZEN_tempo5_2111.md.
#ifndef BHED_GUI_KARTE_TEMPO5_H
#define BHED_GUI_KARTE_TEMPO5_H

#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace bhed::gui::karteneditor::tempo5 {

// BHED_TEMPO5_VORHER: die Buchstaben der Massnahmen, die wie vorher laufen (Selbsttest, rot im selben Programm):
//   m  Modell-Browser zeichnet jedes Bild alle Modelle neu (Ecken je Bild in die Zelle gerechnet)
//   t  Texturbrowser ordnet jedes Bild alle aktiven Shader neu an (src/karte/texturbrowser.cpp, eigener Schalter dort)
//   a  Auswahl testet jeden Pinsel, Patch und jedes Kartenmodell, auch ganz ausserhalb des Auswahlvolumens (src/karte/auswahlsystem.cpp)
//   z  2D-Ansichten bauen bei jeder Auswahl den ganzen Rest neu (alle Modelle als Drahtgitter neu gerechnet und hochgeladen)
//   s  spielPruefen fragt jedes Bild das Dateisystem (Import-Ordner, Suchpfade)
inline bool vorher(char massnahme) {
    static const char* const v = std::getenv("BHED_TEMPO5_VORHER");
    return v != nullptr && std::strchr(v, massnahme) != nullptr;
}

// Zaehler ohne Uhr (nur wachsend; der Selbsttest bildet Unterschiede)
struct Zahlen {
    std::size_t modellBilder = 0;        // Modell-Browser: Bilder der Ansicht neu gezeichnet
    std::size_t modellGemerkt = 0;       // ... das letzte Bild stehen gelassen
    std::size_t modellEcken = 0;         // ... Ecken in die Zelle gerechnet
    std::size_t xyGrundNeu = 0;          // 2D: Grund des Rests neu gebaut (alle Entities ohne Auswahl)
    std::size_t xyAuswahlGaenge = 0;     // 2D: nur die Auswahl neu (der Grund blieb)
    std::size_t xyModellDreieckeGerechnet = 0;   // 2D: Dreiecke der Kartenmodelle in die Welt gerechnet
    std::size_t xyModellDreieckeGemerkt = 0;     // ... aus dem Gemerkten genommen
    std::size_t xyProbeVergleiche = 0;   // 2D, BHED_TEMPO5_PROBE=1: Rest nach einer Auswahl mit dem vollen Neubau verglichen
    std::size_t xyProbeAbweichungen = 0;
    std::size_t spielPruefungen = 0;     // spielPruefen im Bild ausgefuehrt
    std::size_t spielPruefungGespart = 0;   // ... ausgelassen (keine 250 ms seit der letzten)
};
inline Zahlen& zahlen() {
    static Zahlen z;
    return z;
}

}  // namespace bhed::gui::karteneditor::tempo5

#endif
