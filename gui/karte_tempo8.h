// karte_tempo8.h - TEMPO8 (28.11.): "Show All" im Texturbrowser stand bis zu 45 s - in Wahrheit die Verzeichnisse davor, deren
// Bilder je neuem Shader ganz entpackt wurden, nur fuer die Groesse (Texturinventar::bildMass). Schalter fuer den Vergleich im selben
// Programm (rot). Notizen: docs/intern/NOTIZEN_tempo8_2811.md.
#ifndef BHED_GUI_KARTE_TEMPO8_H
#define BHED_GUI_KARTE_TEMPO8_H

#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace bhed::platform {
// Der aufrufende Faden laeuft unter den anderen des Programms (gui/platform_win32.cpp) - fuer Arbeitsfaeden im Hintergrund
void fadenUnterNormal();
}  // namespace bhed::platform

namespace bhed::gui::tempo8 {

// BHED_TEMPO8_VORHER: die Buchstaben der Massnahmen, die wie vorher laufen (Selbsttest, rot im selben Programm):
//   c  Texturinventar::bildMass entpackt das ganze Bild (image::decode) statt image::mass (src/karte/texturen.cpp, im Kern)
//   a  der Texturbrowser zeigt ein Verzeichnis sofort im Hauptfaden (die Masse dort), ohne Arbeitsfaeden
//   j  der JPEG-Leser rechnet IDCT, Runden und Farben wie vorher (src/image_jpeg.cpp, im Kern)
inline bool vorher(char massnahme) {
    static const char* const v = std::getenv("BHED_TEMPO8_VORHER");
    return v != nullptr && std::strchr(v, massnahme) != nullptr;
}

// Zaehler fuer ke_tempo5 (nur wachsend; die "meist"-Werte setzt der Selbsttest je Handlung zurueck). Zeiten nur der Arbeit selbst.
struct Zahlen {
    std::size_t gezeigt = 0;          // Verzeichnisse gezeigt (der Aufruf von bisher, auftragJetzt)
    double zeigenMsMeist = 0.0;       // ... laengster Aufruf
    std::size_t teile = 0;            // Teile eines Verzeichnisses gerechnet (die Suche im Dateisystem)
    double teileMsMeist = 0.0;        // ... laengste
    std::size_t baum = 0;             // der Verzeichnisbaum neu gebaut (TextureBrowser_constructTreeStore)
    double baumMsMeist = 0.0;         // ... laengster Bau
    double browserMsMeist = 0.0;      // texturBrowserZeichnen: laengstes Bild
};
inline Zahlen& zahlen() {
    static Zahlen z;
    return z;
}

}  // namespace bhed::gui::tempo8

#endif
