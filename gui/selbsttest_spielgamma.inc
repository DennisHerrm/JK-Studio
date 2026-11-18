// selbsttest_spielgamma.inc - NEBEL3 Punkt 1: r_gammaShaders von Movie Duels als Sollwert der Selbsttests.
//
// Movie Duels 9 (code/rd-vanilla; OpenJK und Jedi Outcast haben es nicht): r_gammaShaders "1" (tr_init.cpp:1720). Am Ende jedes Bilds
// (RB_SwapBuffers, tr_backend.cpp:1749-1753) zeichnet RB_GammaCorrectRender (:1650-1727) den Bildpuffer durch eine Tabelle: jede
// Farbe ist die Koordinate in eine 3D-Textur aus 64 Stufen je Achse (gammaCorrectPxShader, tr_arb.cpp:118-123). Mission-Vorschau,
// Spielbild und seit NEBEL3 das Echtzeit-Licht des Karten-Editors zeichnen das unter dem Regelwerk Movie Duels nach
// (gpu::spielGammaAnwenden, kartegpu::spielGammaAnwenden). Ein Selbsttest, der eine dieser Ansichten gegen einen gerechneten Wert
// misst, rechnet die Tabelle hier mit - eine eigene Abschrift der Quelle, nicht gpu::spielGammaWert.
namespace spielgamma {

// R_SetGammaCorrectionLUT (tr_image.cpp:1534-1578) mit r_gamma 1 (tr_init.cpp:1759) und tr.overbright 0 (r_overBrightBits "0", :1727):
// gamma_corrected[i] = (int)(i / 63 * 255 + 0.5)
inline int stufe(int i) { return static_cast<int>(static_cast<float>(i) / 63.0F * 255.0F + 0.5F); }

// Die Tabelle gelesen mit GL_LINEAR und GL_CLAMP_TO_EDGE (tr_image.cpp:1423-1427): Texel i liegt bei (i + 0,5) / 64. Wert und
// Ergebnis in 0..255.
inline double wert(double roh) {
    const double u = std::clamp(roh / 255.0 * 64.0 - 0.5, 0.0, 63.0);
    const int i = static_cast<int>(std::floor(u));
    const int j = std::min(i + 1, 63);
    return static_cast<double>(stufe(i)) + static_cast<double>(stufe(j) - stufe(i)) * (u - static_cast<double>(i));
}

// ... als Byte im Bildpuffer (GL_RGBA8 bzw. R8G8B8A8_UNORM: zur naechsten Stufe gerundet)
inline int byte(int roh) { return static_cast<int>(std::floor(wert(static_cast<double>(roh)) + 0.5)); }

// Das Byte vor der Tabelle zu einem Byte danach: die Tabelle steigt mit rund 64/63 je Stufe - das Byte, dessen Bild am naechsten liegt
inline int urbild(int nachher) {
    int best = 0;
    int abstand = 1000;
    for (int v = 0; v < 256; ++v) {
        const int a = std::abs(byte(v) - nachher);
        if (a < abstand) {
            abstand = a;
            best = v;
        }
    }
    return best;
}

// Die Umkehrung fuer einen Mittelwert (0..255): der Wert vor der Tabelle (stueckweise linear, steigend; an den geklemmten Enden der
// naechste Wert im Inneren)
inline double zurueck(double nachher) {
    if (nachher <= 0.0) { return 0.5 * 255.0 / 64.0; }
    for (int i = 0; i < 63; ++i) {
        const double a = static_cast<double>(stufe(i));
        const double b = static_cast<double>(stufe(i + 1));
        if (nachher <= b) { return (static_cast<double>(i) + (nachher - a) / (b - a) + 0.5) * 255.0 / 64.0; }
    }
    return 63.5 * 255.0 / 64.0;
}

// Gilt die Tabelle im Bild der spielnahen Ansichten? (das Regelwerk Movie Duels)
inline bool an() { return regelwerkMovieDuels(); }
// Ein ohne Tabelle gerechneter Wert (0..255), wie ihn die Ansicht unter dem aktiven Regelwerk zeigt - und zurueck
inline double bild(double roh) { return an() ? wert(roh) : roh; }
inline double roh(double gezeigt) { return an() ? zurueck(gezeigt) : gezeigt; }

// Der Sollwert einer Mischung im Bildpuffer (GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA mit `farbe` 0..255 und `alpha`) ueber eine gemessene
// Farbe `ohne`, beide Bilder aus derselben Ansicht: unter Movie Duels zurueck vor die Tabelle, mischen, Tabelle; sonst nur mischen.
inline std::array<double, 3> gemischt(const std::array<double, 3>& ohne, const double farbe[3], double alpha) {
    std::array<double, 3> r{};
    for (std::size_t c = 0; c < 3; ++c) {
        const double v = roh(ohne[c]);
        r[c] = bild(v + (farbe[c] - v) * alpha);
    }
    return r;
}

}  // namespace spielgamma
