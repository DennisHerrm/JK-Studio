// karte_tempo7.h - TEMPO7 (28.11.): die kleinen Reste aus TEMPO6 (Notizen tempo5_2111 Abschnitt 6.7). Schalter fuer den Vergleich im
// selben Programm (rot) und Zaehler fuer die Selbsttests ke_tempo5 (gui/selbsttest_tempo5.inc) und modellsetzen
// (gui/selbsttest_modellsetzen.inc). Notizen: docs/intern/NOTIZEN_tempo7_2811.md.
#ifndef BHED_GUI_KARTE_TEMPO7_H
#define BHED_GUI_KARTE_TEMPO7_H

#include <cstddef>
#include <cstdlib>
#include <array>
#include <cstring>
#include <vector>

namespace bhed::gui {
// TEMPO7 (Selbsttest): die Treffer, die das Fenster "Modelle" des Mission-Tabs gerade zeigt (Nummern in modellBrowserListe)
[[nodiscard]] const std::vector<std::size_t>& modellFensterTreffer();
}  // namespace bhed::gui

namespace bhed::gui::tempo7 {

// BHED_TEMPO7_VORHER: die Buchstaben der Massnahmen, die wie vorher laufen (Selbsttest, rot im selben Programm):
//   a  Bildlager: abholen legt alle fertigen Bilder im selben Bild an (ohne Zeitbudget je Bild)
//   m  Mission-Tab, Fenster "Modelle": filtert jedes Bild alle Modelle neu
inline bool vorher(char massnahme) {
    static const char* const v = std::getenv("BHED_TEMPO7_VORHER");
    return v != nullptr && std::strchr(v, massnahme) != nullptr;
}

// Zaehler (nur wachsend; der Selbsttest bildet Unterschiede, die "meist"-Werte setzt er selbst zurueck). Die Zeiten zaehlen nur die
// Arbeit selbst (Messung, kein Pruefwert).
struct Zahlen {
    std::size_t angelegt = 0;            // Bildlager: Bilder auf der Grafikkarte angelegt (abholen)
    std::size_t aufgeschoben = 0;        // ... in ein spaeteres Bild verschoben, weil das Zeitbudget des Bilds verbraucht war
    std::size_t bilderMitAnlegen = 0;    // ... Bilder (Frames), in denen etwas angelegt wurde
    std::size_t meistJeBild = 0;         // ... hoechstens in einem Bild angelegt
    double anlegenMsSumme = 0.0;         // ... Zeit des Anlegens insgesamt
    double anlegenMsMeistJeBild = 0.0;   // ... hoechstens in einem Bild
    double budgetMs = 0.0;               // ... das Zeitbudget des letzten Bilds (ms)
    std::size_t abholenAufrufe = 0;      // ... abholen aufgerufen
    std::array<std::size_t, 3> bilderUeber{};   // ... Bilder (Frames) mit mehr als 4, 8, 16 ms Anlegen
    std::size_t missionFilter = 0;       // Mission-Tab "Modelle": Filter ueber alle Modelle gelaufen
    std::size_t missionGemerkt = 0;      // ... die Treffer des letzten Bilds genommen
};
inline Zahlen& zahlen() {
    static Zahlen z;
    return z;
}

}  // namespace bhed::gui::tempo7

#endif
