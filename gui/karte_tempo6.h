// karte_tempo6.h - TEMPO6 (22.11.): Suchen und Vorschauen auf grossen Karten im Karteneditor. Schalter fuer den Vergleich im selben
// Programm (rot) und Zaehler ohne Uhr fuer den Selbsttest ke_tempo5 (gui/selbsttest_tempo5.inc). Notizen: docs/intern/NOTIZEN_tempo5_2111.md
// (Abschnitte TEMPO6).
#ifndef BHED_GUI_KARTE_TEMPO6_H
#define BHED_GUI_KARTE_TEMPO6_H

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

namespace bhed::karte {
class Entitaet;
struct Modell;
}  // namespace bhed::karte

namespace bhed::gui::karteneditor {
// TEMPO6 (Selbsttest B23, hier statt in karteneditor.h): die gemerkten Ecken des Drahtgitters einer Entity in den 2D-Ansichten
// (app_karte_xy.cpp) und ein Modell unter einem Pfad in die Ablage setzen bzw. mit nullptr entfernen (app_karte_modelle.cpp)
[[nodiscard]] std::size_t xyModellLinienEcken(const karte::Entitaet* ent);
void kartenModellTestSetzen(const std::string& pfad, std::shared_ptr<const karte::Modell> modell);
}  // namespace bhed::gui::karteneditor

namespace bhed::gui::karteneditor::tempo6 {

// BHED_TEMPO6_VORHER: die Buchstaben der Massnahmen, die wie vorher laufen (Selbsttest, rot im selben Programm):
//   f  Asset-Browser filtert jedes Bild alle Eintraege neu
//   v  Asset-Browser liest und rechnet die Vorschau (MD3, Klang, Prefab) im Hauptfaden, sobald eine Zelle sichtbar wird
//   b  Bildlager: Gamma und Stufen der Editorbilder im Hauptfaden (abholen) statt im Arbeitsfaden
//   p  2D-Ansichten erkennen das Modell eines gemerkten Drahtgitters am rohen Zeiger (B23)
//   o  Modell-Browser laedt beim Oeffnen eines Ordners alle Modelle nacheinander im Hauptfaden (wie NRC)
//   k  Kamera sucht je Stapel, Durchgang und Bild Shaderdefinition und Bild (shaderFinden, Bildlager::holen)
inline bool vorher(char massnahme) {
    static const char* const v = std::getenv("BHED_TEMPO6_VORHER");
    return v != nullptr && std::strchr(v, massnahme) != nullptr;
}

// Zaehler ohne Uhr (nur wachsend; der Selbsttest bildet Unterschiede)
struct Zahlen {
    std::size_t assetFilterLaeufe = 0;     // Asset-Browser: Filter ueber alle Eintraege gelaufen
    std::size_t assetFilterGemerkt = 0;    // ... die Treffer des letzten Bilds genommen
    std::size_t assetFilterProbe = 0;      // ... BHED_TEMPO5_PROBE=1: gemerkte Treffer gegen einen neuen Lauf verglichen
    std::size_t assetFilterAbweichungen = 0;
    std::size_t assetVorschauHaupt = 0;    // ... Vorschauen im Hauptfaden gelesen und gerechnet
    std::size_t assetVorschauFaden = 0;    // ... im Arbeitsfaden
    std::size_t bildlagerStufenHaupt = 0;  // Bildlager: Stufen eines Editorbilds im Hauptfaden gerechnet (abholen, kartegpu::bildAnlegen)
    std::size_t bildlagerStufenFaden = 0;  // ... im Arbeitsfaden
    std::size_t bildlagerNeuAngefordert = 0;   // ... neu angefordert (Gamma oder mipsWieSpiel inzwischen anders)
    std::size_t bildlagerProbe = 0;        // ... BHED_TEMPO5_PROBE=1: mit dem Weg im Hauptfaden verglichen (Stufen von der Grafikkarte)
    std::size_t bildlagerProbeAbweichungen = 0;
    std::size_t kameraShaderGesucht = 0;   // Kamera: Shaderdefinition eines Stapels gesucht (shaderFinden)
    std::size_t kameraShaderGemerkt = 0;   // ... gemerkt genommen
    std::size_t kameraProbe = 0;           // ... BHED_TEMPO5_PROBE=1: Gemerktes (Shader, Bild) gegen neues Suchen verglichen
    std::size_t kameraProbeAbweichungen = 0;
    std::size_t modellOrdnerSofort = 0;    // Modell-Browser: Modelle beim Oeffnen eines Ordners gleich (im Hauptfaden oder schon geladen)
    std::size_t modellImFaden = 0;         // ... dem Arbeitsfaden gegeben
    std::size_t modellEingesetzt = 0;      // ... aus dem Arbeitsfaden in die Ablage gesetzt
};
inline Zahlen& zahlen() {
    static Zahlen z;
    return z;
}

}  // namespace bhed::gui::karteneditor::tempo6

#endif
