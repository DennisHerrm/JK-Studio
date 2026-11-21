// selbsttest_tempo.inc - TEMPO (21.11.): so schnell wie moeglich bei gleichem Bild. Messteile und Pruefungen.
//
// Allein: BHED_KARTE_NUR=tempo (Modus karteneditor), Teile mit BHED_TEMPO=kante,... (ohne: alle; kante nur mit BHED_KARTE_GROSS).
// Notizen: docs/intern/NOTIZEN_tempo_2111.md.
//
// kante: Bearbeiten auf der grossen Karte (duel_mos_espa) wie ein Mensch, der klickt - je Aenderung ein Befehl (Verschieben um das
// Raster, Textur drehen), danach Bild fuer Bild aufschreiben, bis alles ruhig ist (Szene der Kamera neu, Halme, Nebel, Lichter und
// Schattengeometrie, alle Schattenwuerfel). Mit und ohne Echtzeit-Licht. Fotos der Kamera nach jedem Paar (BHED_FOTOS, mit
// BHED_TEMPO_MSAA1=1 ohne Mehrfachabtastung: Byte fuer Byte vergleichbar zwischen zwei Programmen).
// Profil: die Zeilen "TEMPO-PROFIL an <name>" / "TEMPO-PROFIL aus" begrenzen, was Y:\werkzeuge\tempo\prof.py abtastet.
namespace tempo2111 {

namespace ke = karteneditor;
namespace ez = echtziehen;

bool teilGewaehlt(const char* name) {
    const char* t = std::getenv("BHED_TEMPO");
    if (t == nullptr || t[0] == '\0') { return true; }
    return ("," + std::string(t) + ",").find("," + std::string(name) + ",") != std::string::npos;
}

// BHED_TEMPO_SUMME=1: Pruefsummen der Kamera-Geometrie bei jedem Neubau (kostet Zeit - die Zeiten gelten dann nicht)
bool summen() {
    const char* v = std::getenv("BHED_TEMPO_SUMME");
    return v != nullptr && v[0] == '1';
}

bool msaa1() {
    const char* v = std::getenv("BHED_TEMPO_MSAA1");
    return v != nullptr && v[0] == '1';
}

// Was eine Aenderung kostete: je Bild wie ein Bild des Ziehens (echtziehen::ZiehBild), bis alles ruhig ist
struct Aenderung {
    std::string name;
    std::vector<ez::ZiehBild> bilder;
    ez::Zaehler start;
    ez::Zaehler ruhig;
    int bilderBisRuhig = 0;
    double msBisRuhig = 0;
    bool fertig = false;
};

// Den Befehl ausfuehren (im Bild b == 0), dann je Bild aufschreiben; ruhig: das Echtzeit-Licht lief seither zweimal, kein Wuerfel
// steht aus, die Kamera zeichnete danach noch zwei Bilder (wie echtziehen::ziehen nach dem Loslassen)
Schritt aendern(const std::string& text, std::function<void()> tun, std::shared_ptr<Aenderung> a) {
    auto uhr = std::make_shared<std::chrono::steady_clock::time_point>();
    auto anfang = std::make_shared<std::chrono::steady_clock::time_point>();
    auto vor = std::make_shared<ez::Zaehler>();
    auto aufrufe0 = std::make_shared<std::size_t>(0);
    auto ruhigAb = std::make_shared<std::size_t>(0);
    return {text, [=](int b) {
                const auto jetzt = std::chrono::steady_clock::now();
                const ke::Editor& e = ke::editor();
                if (b == 0) {
                    a->name = text;
                    a->bilder.clear();
                    a->fertig = false;
                    a->start = ez::zaehlerJetzt();
                    *vor = a->start;
                    *aufrufe0 = e.echtLicht.wuerfelAufrufe;
                    *ruhigAb = e.kamFenster.bilder;
                    *uhr = jetzt;
                    *anfang = jetzt;
                    {   // TEMPO3: die Zaehler je Aenderung
                        ke::Editor::TempoZahlen& tz = ke::editor().tempo;
                        tz.standFlaechen = 0;
                        tz.laeufe = 0;
                        tz.laufGenutzt = 0;
                        tz.grasPrimitive = 0;
                        tz.grasNetze = 0;
                        tz.nebelPinsel = 0;
                        tz.xyTeilPrimitive = 0;
                        tz.xyVollPrimitive = 0;
                    }
                    tun();
                    return false;
                }
                const ez::Zaehler z = ez::zaehlerJetzt();
                a->bilder.push_back(ez::bildAus(*vor, z, std::chrono::duration<double, std::milli>(jetzt - *uhr).count()));
                *vor = z;
                *uhr = jetzt;
                const bool lichtGelaufen = !ke::echtLichtAktiv() || e.echtLicht.wuerfelAufrufe >= *aufrufe0 + 2;
                if (!lichtGelaufen || e.echtLicht.wuerfelAusstehend != 0) {
                    *ruhigAb = e.kamFenster.bilder;
                    if (b > 3000) {
                        meldeFehler(text + ": nicht ruhig");
                        return true;
                    }
                    return false;
                }
                if (e.kamFenster.bilder < *ruhigAb + 2) { return false; }
                a->ruhig = z;
                a->bilderBisRuhig = b;
                a->msBisRuhig = std::chrono::duration<double, std::milli>(jetzt - *anfang).count();
                a->fertig = true;
                return true;
            }};
}

// Die Zeilen einer Aenderung: das erste Bild (der Neubau) im Einzelnen, die Summe bis ruhig, wie viele Bilder ohne Echtzeit-Licht
void aenderungMelden(const Aenderung& a, bool echt) {
    double summe[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    std::size_t ohneEcht = 0;
    std::size_t neubauten = 0;
    for (const ez::ZiehBild& b : a.bilder) {
        summe[0] += b.neubau;
        summe[1] += b.licht;
        summe[2] += b.welt;
        summe[3] += b.geo;
        summe[4] += b.gras;
        summe[5] += b.effekt;
        summe[6] += b.wuerfelMs;
        summe[7] += b.kamera;
        if (echt && b.kamera > 0 && !b.echt) { ++ohneEcht; }
        neubauten += b.szene;
    }
    const ez::ZiehBild erstes = a.bilder.empty() ? ez::ZiehBild() : a.bilder.front();
    char t[900];
    std::snprintf(t, sizeof(t),
                  "TEMPO kante %s: bis ruhig %d Bilder, %.1f ms; Summe Szene %.1f, Licht %.1f (Welt %.1f, Geometrie %.1f, Wuerfel %.1f), Halme %.1f, Effekte %.1f, "
                  "Kamera %.1f ms; Szene neu %zu, Bilder ohne Echtzeit-Licht %zu | erstes Bild: Abstand %.1f, Kamera %.1f, Szene %.1f (Nebel %.1f, Bewegtes %.1f, "
                  "Geometrie %.1f, Rest %.1f), Licht %.1f (Welt %.1f, Geometrie %.1f), Halme %.1f, Echtzeit-Licht %s",
                  a.name.c_str(), a.bilderBisRuhig, a.msBisRuhig, summe[0], summe[1], summe[2], summe[3], summe[6], summe[4], summe[5], summe[7], neubauten, ohneEcht,
                  erstes.abstand, erstes.kamera, erstes.neubau, erstes.szeneTeile[0], erstes.szeneTeile[1], erstes.szeneTeile[2], erstes.szeneTeile[3], erstes.licht,
                  erstes.welt, erstes.geo, erstes.gras, erstes.echt ? "ja" : "nein");
    diag::detail(t);
    // Zaehler ohne Uhr (TempoZahlen) des Neubaus dieser Aenderung und die Pruefsummen dessen, was er baute
    const ke::Editor::TempoZahlen& z = ke::editor().tempo;
    std::snprintf(t, sizeof(t),
                  "TEMPO kante %s Zaehler: Shader-Menge %zu Einfuegungen (Summe %016llx), Umkopieren %zu Umzuege %llu Bytes, Szene Summe %016llx, Nebel %zu Abfragen "
                  "%zu nachgeschlagen, Halme %zu nachgeschlagen",
                  a.name.c_str(), z.texturEinfuegen, static_cast<unsigned long long>(z.texturSumme), z.szeneUmzuege,
                  static_cast<unsigned long long>(z.szeneUmzugBytes), static_cast<unsigned long long>(z.szeneSumme), z.nebelAbfragen, z.nebelNachgeschlagen,
                  z.grasNachgeschlagen);
    diag::detail(t);
    std::snprintf(t, sizeof(t),
                  "TEMPO kante %s Teil-Neubau: %zu bisher, zuletzt %zu Primitive mit %zu Ecken neu, %zu abgelehnt; Probe %zu Vergleiche, %zu Abweichungen; "
                  "Portale %zu nachgeschlagen, Schattengeometrie %zu Skript-Fragen",
                  a.name.c_str(), z.szeneTeilNeubauten, z.szeneTeilPrimitive, z.szeneTeilEcken, z.szeneTeilAbgelehnt, z.probeVergleiche, z.probeAbweichungen,
                  z.portalNachgeschlagen, z.schattenSkriptFragen);
    diag::detail(t);
    // TEMPO2 Schritt 3b: die Schattengeometrie - wie viele Dreiecke diese Aenderung in Eimer legte (alle Neubauten bis ruhig; voll: die
    // ganze Karte), die Teil-Neubauten und ihre Probe
    std::size_t schattenDreiecke = 0;
    for (const ez::ZiehBild& b : a.bilder) { schattenDreiecke += b.geoDreiecke; }
    std::snprintf(t, sizeof(t),
                  "TEMPO kante %s Schatten: %zu Dreiecke in Eimer gelegt; Teil-Neubau %zu bisher, zuletzt %zu Primitive mit %zu Ecken neu, %zu abgelehnt; "
                  "Probe %zu Vergleiche, %zu Abweichungen",
                  a.name.c_str(), schattenDreiecke, z.schattenTeilNeubauten, z.schattenTeilPrimitive, z.schattenTeilEcken, z.schattenTeilAbgelehnt,
                  z.schattenProbeVergleiche, z.schattenProbeAbweichungen);
    diag::detail(t);
    std::snprintf(t, sizeof(t), "TEMPO kante %s Lichter: Teil-Neubau %zu bisher, zuletzt %zu Primitive neu, %zu abgelehnt; Probe %zu Vergleiche, %zu Abweichungen",
                  a.name.c_str(), z.lichtTeilNeubauten, z.lichtTeilPrimitive, z.lichtTeilAbgelehnt, z.lichtProbeVergleiche, z.lichtProbeAbweichungen);
    diag::detail(t);
    // TEMPO3: je Aenderung (bis ruhig) - Flaechen, die fuer Aenderungsstaende gelesen wurden, und der gemeinsame Lauf; die Halme (Primitive
    // gelesen, Netz neu) und der Nebel (Fragen nach Shadern, geaenderte Pinsel geprueft) mit ihren Teil-Neubauten und Proben
    std::snprintf(t, sizeof(t),
                  "TEMPO kante %s TEMPO3: Flaechen fuer Aenderungsstaende %zu (Laeufe %zu, genutzt %zu); Halme: %zu Primitive gelesen, Netz %zu mal neu, "
                  "Teil-Neubau %zu bisher, %zu abgelehnt; Nebel: %zu Abfragen, %zu Pinsel geprueft, Teil-Neubau %zu bisher, %zu abgelehnt; Probe Lauf %zu/%zu, "
                  "Halme %zu/%zu, Nebel %zu/%zu",
                  a.name.c_str(), z.standFlaechen, z.laeufe, z.laufGenutzt, z.grasPrimitive, z.grasNetze, z.grasTeilNeubauten, z.grasTeilAbgelehnt, z.nebelAbfragen,
                  z.nebelPinsel, z.nebelTeilNeubauten, z.nebelTeilAbgelehnt, z.laufProbeVergleiche, z.laufProbeAbweichungen, z.grasProbeVergleiche,
                  z.grasProbeAbweichungen, z.nebelProbeVergleiche, z.nebelProbeAbweichungen);
    diag::detail(t);
    std::snprintf(t, sizeof(t), "TEMPO kante %s 2D-Kanten: %zu Primitive im Teil-Neubau (%zu bisher), %zu Primitive voll; Probe %zu/%zu", a.name.c_str(),
                  z.xyTeilPrimitive, z.xyTeilNeubauten, z.xyVollPrimitive, z.xyProbeVergleiche, z.xyProbeAbweichungen);
    diag::detail(t);
    // TEMPO2: die Lichter der Karte und die Schattengeometrie im ersten Bild in Teilen (ms)
    std::snprintf(t, sizeof(t),
                  "TEMPO kante %s Teile Bild 0: Welt Flaechen %.2f, Entities %.2f; Schattengeometrie Kaesten %.2f, Flaechen %.2f, Leere %.2f, Patches %.2f, "
                  "Modelle %.2f, Eimer %.2f, Hoch %.2f",
                  a.name.c_str(), erstes.weltFlaechen, erstes.weltEntitaeten, erstes.geoTeile[0], erstes.geoTeile[1], erstes.geoTeile[2], erstes.geoTeile[3],
                  erstes.geoTeile[4], erstes.geoTeile[5], erstes.geoTeile[6]);
    diag::detail(t);
    int n = 0;
    for (const ez::ZiehBild& b : a.bilder) {
        if (n < 6) {
            std::snprintf(t, sizeof(t),
                          "TEMPO kante %s Bild %d: Abstand %.1f, Kamera %.1f, Szene %zu %.1f (%.1f/%.1f/%.1f/%.1f), Licht %.1f (Welt %.1f, Geometrie %.1f [%zu, %.1f ms], "
                          "Wuerfel %.1f [%zu gerechnet, %zu ungueltig]), Halme %.1f, Effekte %.1f, echt %d",
                          a.name.c_str(), n, b.abstand, b.kamera, b.szene, b.neubau, b.szeneTeile[0], b.szeneTeile[1], b.szeneTeile[2], b.szeneTeile[3], b.licht, b.welt,
                          b.geo, b.geoBauten, b.geoBauMs, b.wuerfelMs, b.gerechnet, b.ungueltig, b.gras, b.effekt, b.echt ? 1 : 0);
            diag::detail(t);
        }
        ++n;
    }
}

// Ein Foto der Kamera (BHED_FOTOS/tempo_<name>.png) und seine Pruefsumme ins Protokoll
Schritt foto(const std::string& name) {
    return tu("TEMPO Foto " + name, [name] {
        const ez::KameraBild b = ez::kameraBildLesen();
        ez::kameraFoto(b, "tempo_" + name);
        char t[200];
        std::snprintf(t, sizeof(t), "TEMPO Foto %s: %d x %d, Pruefsumme %016llx", name.c_str(), b.breite, b.hoehe, static_cast<unsigned long long>(b.summe));
        diag::detail(t);
    });
}

// --- kante: Bearbeiten auf duel_mos_espa ---------------------------------------------------------------------------------------
std::vector<Schritt> kante() {
    std::vector<Schritt> s;
    const char* pfad = std::getenv("BHED_KARTE_GROSS");
    if (pfad == nullptr || pfad[0] == '\0') { return s; }
    const std::string karte = pfad;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto anker = std::make_shared<karte::Vektor3f>(0.0F, 0.0F, 0.0F);
    add(tu("TEMPO kante: " + karte + ", Echtzeit-Licht an", [karte, anker] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.echtLicht.backen = false;
        (void)ke::karteOeffnen(karte);
        *anker = ez::entitaetOrt(ez::entitaetMit("info_player_deathmatch", "", ""));
        e.kameraE.modus = karte::KameraModus::Textur;
        if (msaa1()) { e.kameraE.msaa = 1; }
        // BHED_TEMPO_VORHER=1: wie bis TEMPO Teil 3 (die Kamera-Geometrie und die Schattengeometrie nach jeder Aenderung voll neu);
        // BHED_TEMPO_VORHER=3b: wie bis Schritt 3b (nur die Schattengeometrie voll neu)
        if (const char* v = std::getenv("BHED_TEMPO_VORHER"); v != nullptr && v[0] == '1') {
            ke::kameraGeometrieTeilAus(true);
            ke::echtLichtSchattenTeilAus(true);
        } else if (v != nullptr && std::strcmp(v, "3b") == 0) {
            ke::echtLichtSchattenTeilAus(true);
        }
        // TEMPO3: BHED_TEMPO_VORHER=t3 wie bis TEMPO3 (jeder laeuft selbst ueber alle Flaechen, Halme, Nebel und 2D-Kanten voll); t3a nur die
        // Halme, t3b nur der Nebel, t3c nur ohne gemeinsamen Lauf, t3d nur die 2D-Kanten
        const char* const vorher = std::getenv("BHED_TEMPO_VORHER");
        const auto vorherIst = [vorher](const char* a, const char* b) { return vorher != nullptr && (std::strcmp(vorher, a) == 0 || std::strcmp(vorher, b) == 0); };
        if (vorherIst("t3", "t3a")) { ke::echtGrasTeilAus(true); }
        if (vorherIst("t3", "t3b")) { ke::echtNebelTeilAus(true); }
        if (vorherIst("t3", "t3c")) { ke::aenderungsLaufAus(true); }
        if (vorherIst("t3", "t3d")) { ke::xyGeoTeilAus(true); }
        (void)ke::ausfuehren("MouseDrag");
        ez::ansichtSetzen(*anker + karte::Vektor3f(-256, -256, 96), karte::Vektor3f(-15, 45, 0), *anker, 0.5F);
        ke::spielbildZeitFest(10.0);
        ke::echtEffekteZeitFest(10000.0);
        ke::bewegungZeitFest(0.0);
        e.echtLicht.an = true;
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        ke::kameraSzeneSumme(summen());
    }));
    add(warteBis("TEMPO kante: Texturen", [] { return ke::kameraBilderFertig(); }, 6000));
    add(ez::ruhigWarten("TEMPO kante: alle Schattenwuerfel"));
    add(tu("TEMPO kante: Lage", [anker] {
        const ke::Editor& e = ke::editor();
        diag::detail("TEMPO kante: " + ke::kameraSzeneMass());
        char z[200];
        std::snprintf(z, sizeof(z), "TEMPO kante: Anker %.0f %.0f %.0f, Lichter %zu, Wuerfel %zu", static_cast<double>((*anker)[0]), static_cast<double>((*anker)[1]),
                      static_cast<double>((*anker)[2]), e.echtLicht.lichter, e.echtLicht.wuerfel);
        diag::detail(z);
    }));
    add(foto("kante_start"));
    const std::vector<std::pair<std::string, std::string>> befehle = {{"SelectNudgeRight", "verschieben rechts"}, {"SelectNudgeLeft", "verschieben links"},
                                                                     {"TexRotateClock", "Textur drehen"},        {"TexRotateCounter", "Textur zurueck"},
                                                                     {"SelectNudgeUp", "verschieben hoch"},       {"SelectNudgeDown", "verschieben runter"}};
    for (const bool echt : {true, false}) {
        const std::string art = echt ? "mit Echtzeit-Licht" : "ohne Echtzeit-Licht";
        add(tu("TEMPO kante " + art + ": Pinsel am Startpunkt waehlen", [anker, echt] {
            ke::editor().echtLicht.an = echt;
            ez::waehlePinsel(ez::pinselBei((*anker)[0], (*anker)[1]));
        }));
        add(ez::ruhigWarten("TEMPO kante " + art + ": ruhig"));
        add(tu("TEMPO kante " + art + ": Profil an", [echt] { diag::detail(std::string("TEMPO-PROFIL an kante_") + (echt ? "echt" : "ohne")); }));
        for (std::size_t i = 0; i < befehle.size(); ++i) {
            const std::string befehl = befehle[i].first;
            const std::string name = art + " " + std::to_string(i + 1) + " " + befehle[i].second;
            auto a = std::make_shared<Aenderung>();
            add(aendern("TEMPO kante " + name, [befehl] { (void)ke::ausfuehren(befehl); }, a));
            add(tu("TEMPO kante " + name + ": melden", [a, echt] { aenderungMelden(*a, echt); }));
            if (i % 2 == 1) {
                add(tu("TEMPO kante: Profil aus fuer das Foto", [] { diag::detail("TEMPO-PROFIL aus"); }));
                add(foto(std::string("kante_") + (echt ? "echt_" : "ohne_") + std::to_string(i / 2 + 1)));
                add(tu("TEMPO kante: Profil wieder an", [echt] { diag::detail(std::string("TEMPO-PROFIL an kante_") + (echt ? "echt" : "ohne")); }));
            }
        }
        add(tu("TEMPO kante " + art + ": Profil aus", [] { diag::detail("TEMPO-PROFIL aus"); }));
    }
    add(tu("TEMPO kante: Ende, neue Karte", [] {
        ke::Editor& e = ke::editor();
        ke::spielbildZeitFest(-1.0);
        ke::echtEffekteZeitFest(-1.0);
        ke::bewegungZeitFest(-1.0);
        e.kamFenster.messBreite = 0;
        e.kamFenster.messHoehe = 0;
        e.kameraE.msaa = karte::KameraEinstellungen().msaa;
        e.echtLicht.an = false;
        ke::kameraSzeneSumme(false);
        ke::kameraGeometrieTeilAus(false);
        ke::echtLichtSchattenTeilAus(false);
        ke::echtGrasTeilAus(false);
        ke::echtNebelTeilAus(false);
        ke::aenderungsLaufAus(false);
        ke::xyGeoTeilAus(false);
        e.karte.undo.alsGespeichertMarkieren();
        ke::neueKarte();
    }));
    add(pause(0.3));
    return s;
}

// --- speicher: wofuer die Mission-Vorschau ihren Arbeitsspeicher braucht (Modus teil13c, BHED_TEIL13C_NUR=tempospeicher) ---------
// Je Station: Prozess (Arbeitssatz, privat, Spitze), Heaps, Grafikspeicher und die Zwischenspeicher der Vorschau mit ihren Bytes
// (Bilder im Arbeitsspeicher samt Pyramide, Modelle mit Netzen und Bildern, Skelette, Griffe, Gegenstaende). Gezaehlt wird jede
// Ablage einmal (geteilte Bilder ueber ihre Adresse).
struct Ablage {
    std::size_t n = 0;
    std::uint64_t bytes = 0;
};

std::uint64_t texBytes(const TextureSet::Tex& t) {
    std::uint64_t b = t.rgba.capacity();
    for (const TextureSet::Tex::Mip& m : t.mips) { b += m.rgba.capacity(); }
    return b;
}

std::uint64_t glmBytes(const GlmModel& m) {
    std::uint64_t b = 0;
    for (const GlmSurface& s : m.surfaces) {
        b += s.verts.capacity() * sizeof(GlmVertex) + s.indexes.capacity() * sizeof(std::uint32_t) + s.grobVerts.capacity() * sizeof(GlmVertex) +
             s.grobIndexes.capacity() * sizeof(std::uint32_t);
    }
    return b;
}

std::string speicherInventur() {
    std::set<const void*> gesehen;   // Bildpunkte, die mehrere halten (geteilte Tex), nur einmal
    const auto tex = [&gesehen](const TextureSet::Tex& t, Ablage& a) {
        if (!gesehen.insert(t.rgba.data()).second && !t.rgba.empty()) { return; }
        ++a.n;
        a.bytes += texBytes(t);
    };
    Ablage cache, modellNetz, modellBilder, modellGlueh, modellStufen, modellPixel, lods, skel, griffe, gegen, waffen;
    for (const auto& [k, t] : g_app->texCache) {
        (void)k;
        tex(t, cache);
    }
    const auto modell = [&](const App::ActorAssets& a, Ablage& netz) {
        ++netz.n;
        netz.bytes += glmBytes(a.model);
        for (const GlmModel& l : a.lodModelle) {
            ++lods.n;
            lods.bytes += glmBytes(l);
        }
        for (const TextureSet::Tex& t : a.textures.bySurface) { tex(t, modellBilder); }
        for (const auto& v : a.textures.gluehStufen) {
            for (const TextureSet::Tex& t : v) { tex(t, modellGlueh); }
        }
        for (const auto& v : a.textures.stufen) {
            for (const auto& st : v) {
                for (const TextureSet::Tex& t : st.bilder) { tex(t, modellStufen); }
                for (const auto& p : st.pixel) {
                    if (p) { tex(*p, modellPixel); }
                }
            }
        }
    };
    for (const auto& [k, a] : g_app->modelCache) {
        (void)k;
        if (a) { modell(*a, modellNetz); }
    }
    for (const auto& [k, a] : g_app->hiltCache) {
        (void)k;
        modell(a, griffe);
    }
    for (const auto& [k, a] : g_app->gegenstandGlmCache) {
        (void)k;
        modell(a, gegen);
    }
    for (const auto& [k, s] : g_app->skeletons) {
        (void)k;
        ++skel.n;
        skel.bytes += s.anim.bonePool.capacity() + s.anim.indexes.capacity() * sizeof(std::uint32_t) + s.anim.roh.capacity() * sizeof(BoneMatrix);
    }
    for (const auto& [k, m] : g_app->weaponModels) {
        (void)k;
        ++waffen.n;
        for (const Md3Surface& su : m.surfaces) { waffen.bytes += su.verts.capacity() * sizeof(Md3Vertex) + su.indexes.capacity() * sizeof(std::uint32_t); }
    }
    const auto mb = [](const Ablage& a) { return static_cast<double>(a.bytes) / 1048576.0; };
    char z[900];
    std::snprintf(z, sizeof(z),
                  "texCache %zu / %.0f MB; Modelle %zu: Netze %.0f MB, LOD-Netze %zu / %.0f MB, Bilder %zu / %.0f MB, Gluehstufen %zu / %.0f MB, Stufenbilder %zu / %.0f MB, "
                  "Stufenpixel %zu / %.0f MB; Skelette %zu / %.0f MB; Griffe %zu (Netze %.0f MB); Gegenstaende %zu (Netze %.0f MB); Waffen %zu / %.0f MB; Figuren %zu",
                  cache.n, mb(cache), modellNetz.n, mb(modellNetz), lods.n, mb(lods), modellBilder.n, mb(modellBilder), modellGlueh.n, mb(modellGlueh), modellStufen.n,
                  mb(modellStufen), modellPixel.n, mb(modellPixel), skel.n, mb(skel), griffe.n, mb(griffe), gegen.n, mb(gegen), waffen.n, mb(waffen),
                  g_app->actorAssets.size());
    return z;
}

void speicherZeile(const std::string& wann) {
    const platform::ProzessStand p = platform::prozessStand();
    const gpu::SpeicherStand g = gpu::speicherStand();
    char z[400];
    std::snprintf(z, sizeof(z), "TEMPO Speicher %s | Arbeitssatz %lld MB, privat %lld MB, Spitze %lld MB, Heaps zugeteilt %lld MB belegt %lld MB, Grafikkarte %lld MB",
                  wann.c_str(), static_cast<long long>(p.arbeitBytes / 1048576), static_cast<long long>(p.privatBytes / 1048576),
                  static_cast<long long>(p.spitzeBytes / 1048576), static_cast<long long>(g.heapZugeteilt / 1048576), static_cast<long long>(g.heapBelegt / 1048576),
                  static_cast<long long>(g.grafikBytes / 1048576));
    diag::detail(z);
    diag::detail("TEMPO Speicher " + wann + " | " + speicherInventur());
    for (const std::string& zeile : render::grafikSpeicherZeilen()) { diag::detail("TEMPO Speicher " + wann + " | " + zeile); }
}

std::vector<Schritt> speicher() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("TEMPO Speicher: Anfang", [] { speicherZeile("am Anfang"); }));
    const char* k = std::getenv("BHED_TEMPO_KARTE");
    const char* sk = std::getenv("BHED_TEMPO_SKRIPT");
    const std::string karte = k != nullptr && k[0] != '\0' ? k : "maps/md_ga_jedi.bsp";
    const std::string skript = sk != nullptr ? sk : "scripts/md_ga/intro_jedi";
    add(tu("TEMPO Speicher: Karte " + karte, [karte] {
        g_app->leftMode = 1;
        g_app->throughCamera = false;
        g_app->playing = false;
        if (!loadMapFromArchive(karte)) { meldeFehler("TEMPO Speicher: " + karte + " nicht geladen"); }
    }));
    add(warteBis("TEMPO Speicher: Karte bereit", [] { return g_app->mapBereit; }, 900));
    add(stufe9c::langeWarten("TEMPO Speicher: Karte fertig", [] { return g_app->mapBereit && !g_app->mapDirty; }, 20000));
    add({"TEMPO Speicher: 30 Bilder ohne Skript", [](int b) {
             g_app->mapDirty = true;
             return b >= 30;
         }});
    add(tu("TEMPO Speicher: nach der Karte", [] { speicherZeile("nach der Karte"); }));
    if (!skript.empty()) {
        add(tu("TEMPO Speicher: Skript " + skript, [skript] {
            std::string data;
            std::string gefunden;
            for (const char* ext : {".txt", ".icarus", ".ibi", ".IBI"}) {
                if (readFromArchives(skript + ext, data)) {
                    gefunden = ext;
                    break;
                }
            }
            if (gefunden.empty()) {
                meldeFehler("TEMPO Speicher: Skript " + skript + " nicht gefunden");
                return;
            }
            const std::size_t strich = skript.find_last_of('/');
            openScriptFromMemory(data, (strich == std::string::npos ? skript : skript.substr(strich + 1)) + gefunden);
            g_app->camTrackValid = false;
            g_app->playing = false;
        }));
        add(stufe9c::langeWarten("TEMPO Speicher: Szene", [] { return g_app->mapBereit && !g_app->mapDirty && g_app->camTrackValid; }, 20000));
        add(tu("TEMPO Speicher: nach dem Skript", [] { speicherZeile("nach dem Skript"); }));
        for (const double ms : {1000.0, 20000.0, 52000.0}) {
            const std::string w = std::to_string(static_cast<int>(ms / 1000.0)) + " s";
            add({"TEMPO Speicher: 60 Bilder bei " + w, [ms](int b) {
                     g_app->throughCamera = true;
                     g_app->playMs = ms + 16.0 * b;
                     g_app->mapDirty = true;
                     return b >= 60;
                 }});
            add(pause(0.5));
            add(tu("TEMPO Speicher: bei " + w, [w] { speicherZeile("bei " + w); }));
        }
        // Bildzeit beim Abspielen (die Szene laeuft je Bild 16 ms weiter), Prozessor und Grafikkarte wie der Selbsttest leistung
        const char* zt = std::getenv("BHED_TEMPO_ZEITEN");
        std::string zeiten = zt != nullptr && zt[0] != '\0' ? zt : "20,49";
        std::stringstream zs(zeiten);
        for (std::string t; std::getline(zs, t, ',');) {
            const double ab = std::atof(t.c_str()) * 1000.0;
            const std::string w = t + " s";
            add(tu("TEMPO Bildzeit: Profil an " + w, [w] { diag::detail("TEMPO-PROFIL an szene_" + w); }));
            auto uhr = std::make_shared<double>(ab);
            s.push_back(leistung::bildzeit("Szene " + w, [ab, uhr] {
                *uhr = ab;
                g_app->throughCamera = true;
                g_app->playing = false;
                g_app->playMs = ab;
                g_app->mapDirty = true;
            }, [uhr](int) {
                *uhr += 16.0;
                g_app->playMs = *uhr;
                g_app->mapDirty = true;
            }));
            add(tu("TEMPO Bildzeit: Profil aus " + w, [] { diag::detail("TEMPO-PROFIL aus"); }));
            add(tu("TEMPO Speicher: nach der Bildzeit " + w, [w] { speicherZeile("nach der Bildzeit " + w); }));
        }
    }
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s = stufe9c::einrichten();
    std::vector<Schritt> innen;
    const auto innenDazu = [&innen](std::vector<Schritt> v) {
        for (Schritt& x : v) { innen.push_back(std::move(x)); }
    };
    if (teilGewaehlt("kante")) { innenDazu(kante()); }
    for (Schritt& x : mitEditorZeichner("TEMPO", std::move(innen))) { s.push_back(std::move(x)); }
    if (const char* v = std::getenv("BHED_TEMPO_PROBE"); v != nullptr && v[0] == '1') {
        s.push_back(pruefe("TEMPO: Probe - jeder Teil-Neubau der Kamera-Geometrie, der Schattengeometrie und der Lichter gleich dem vollen Neubau", [] {
            const ke::Editor::TempoZahlen& z = ke::editor().tempo;
            diag::detail("TEMPO Probe gesamt: " + std::to_string(z.probeVergleiche) + " Vergleiche, " + std::to_string(z.probeAbweichungen) +
                         " Abweichungen; Schattengeometrie " + std::to_string(z.schattenProbeVergleiche) + " Vergleiche, " +
                         std::to_string(z.schattenProbeAbweichungen) + " Abweichungen; Lichter " + std::to_string(z.lichtProbeVergleiche) + " Vergleiche, " +
                         std::to_string(z.lichtProbeAbweichungen) + " Abweichungen");
            return z.probeVergleiche > 0 && z.probeAbweichungen == 0 && z.schattenProbeVergleiche > 0 && z.schattenProbeAbweichungen == 0 &&
                   z.lichtProbeVergleiche > 0 && z.lichtProbeAbweichungen == 0;
        }));
    }
    s.push_back(tu("TEMPO: neue Karte, zurueck zu Events", [] {
        ke::editor().karte.undo.alsGespeichertMarkieren();
        ke::neueKarte();
        g_app->leftMode = 0;
    }));
    return s;
}

}  // namespace tempo2111
