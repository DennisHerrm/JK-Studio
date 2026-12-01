// app_karte_echtwetter.inc - TESTER1811 Punkt 2: das Wetter der offenen Karte in der Echtzeit-Ansicht der Kamera (Schalter
// "Show weather"). Eingebunden in app_karte_cam.cpp (braucht lager(), SpielLaden).
//
// Die Teilchen kommen aus demselben Kern wie in der Mission-Vorschau und im Spielbild (wetterTeilchenFuer, app_wetter.cpp:
// CS_WORLD_FX der Entities, tr_WorldEffects.cpp) - hier nur das Zeichnen mit dem Zeichner der Kamera: nach allem anderen,
// tiefengetestet ohne die Tiefe zu schreiben, additiv (GL_ONE GL_ONE: Farbe mal Alpha der Wolke) bzw. gemischt (mBlendMode 0).
// Die Bilder wie RE_WorldEffectCommand sie laedt (CWeatherParticleCloud::Initialize: R_FindImageFile ohne Mipmaps, ohne picmip,
// ohne Kompression, GL_CLAMP).
namespace {

// WETTER615: im letzten gezeichneten Bild stand die Kollision des Wetters noch aus (echtWetterTeilchen) - die Kamera zeichnet weiter
// (ZeichenAnlass 2048 wie mit Teilchen); ohne Wetter im Bild false
bool g_wetterWartet = false;

void echtWetterZeichnen(const karte::Kamera& k, int breite, int hoehe, std::size_t geoStand, const kartegpu::Zustand3& basis) {
    Editor& ed = e();
    std::vector<gpu::KlingenQuad> quads;
    std::vector<std::pair<std::size_t, std::string>> abschnitte;
    const int n = echtWetterTeilchen(k, breite, hoehe, geoStand, quads, abschnitte, g_wetterWartet);
    ed.echtLicht.wetterTeilchen = static_cast<std::size_t>(std::max(0, n));
    if (quads.empty()) { return; }
    static const int kFolge[6] = {0, 1, 2, 0, 2, 3};
    static const float kU[4] = {0.0F, 1.0F, 1.0F, 0.0F};
    static const float kV[4] = {0.0F, 0.0F, 1.0F, 1.0F};
    std::vector<kartegpu::Punkt3> d;
    for (std::size_t a = 0; a < abschnitte.size(); ++a) {
        const std::size_t von = abschnitte[a].first;
        const std::size_t bis = a + 1 < abschnitte.size() ? abschnitte[a + 1].first : quads.size();
        if (bis <= von) { continue; }
        SpielLaden l;
        l.dxt = false;
        l.keinMip = true;
        l.klammern = true;
        const Bild* bild = lager().holen("?" + abschnitte[a].second, l);
        if (bild == nullptr || !bild->fertig || bild->ersatz || bild->srv == nullptr) { continue; }   // laedt noch (oder fehlt)
        kartegpu::Zustand3 z = basis;
        z.licht = false;
        z.echtLicht = false;
        z.wegschneiden = false;
        z.tiefe = kartegpu::TiefenTest::KleinerGleich;
        z.tiefeSchreiben = false;
        z.bild = bild->srv;
        z.klammern = true;
        z.farbe[0] = z.farbe[1] = z.farbe[2] = z.farbe[3] = 1.0F;
        const bool gemischt = quads[von].mischung == 1;
        z.mischen = gemischt ? kartegpu::Mischen::Alpha : kartegpu::Mischen::Additiv;
        d.clear();
        d.reserve((bis - von) * 6U);
        for (std::size_t i = von; i < bis; ++i) {
            const gpu::KlingenQuad& q = quads[i];
            const float s = std::clamp(q.staerke, 0.0F, 1.0F);
            // wie zeichneKlingen (gpumap): additiv Bild mal Farbe mal Staerke, gemischt Bild mal Farbe mit Alpha mal Staerke
            std::uint32_t farbe = 0;
            for (int c = 0; c < 3; ++c) {
                const float w = q.farbe[c] / 255.0F * (gemischt ? 1.0F : s);
                farbe |= static_cast<std::uint32_t>(std::clamp(w, 0.0F, 1.0F) * 255.0F + 0.5F) << (8 * c);
            }
            farbe |= static_cast<std::uint32_t>((gemischt ? s : 1.0F) * 255.0F + 0.5F) << 24;
            for (const int ecke : kFolge) {
                kartegpu::Punkt3 p{};
                for (int c = 0; c < 3; ++c) { p.pos[c] = q.ecke[ecke][c]; }
                p.normale[2] = 1.0F;
                p.st[0] = kU[ecke];
                p.st[1] = kV[ecke];
                p.farbe = farbe;
                d.push_back(p);
            }
        }
        kartegpu::dreiecke(d, z);
    }
}

}  // namespace
