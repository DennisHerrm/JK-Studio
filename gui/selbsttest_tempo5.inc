// selbsttest_tempo5.inc - TEMPO5 (21.11.): grosse Karten im Karteneditor - was ohne Echtzeit-Licht mit der Groesse der Karte waechst.
//
// Allein: BHED_KARTE_NUR=tempo5 (Modus karteneditor), die Karte aus BHED_TEMPO5_KARTE (ohne: uebersprungen). Notizen:
// docs/intern/NOTIZEN_tempo5_2111.md.
//
// Je Stelle Bild fuer Bild Prozessor und Grafikkarte (render::bildZeiten, wie der Selbsttest leistung): im Stillstand, beim Drehen
// und Fahren der Kamera, beim Verschieben der 2D-Ansicht, je Tastendruck in der Suche des Texturbrowsers und des Asset-Browsers
// (Modelle), bei einem Klick zur Auswahl, beim Oeffnen und Filtern der Entity-Liste; Speicher. Die Zeilen "TEMPO-PROFIL an <name>" /
// "TEMPO-PROFIL aus" begrenzen, was Y:\werkzeuge\tempo5\prof.py abtastet.
namespace tempo5 {

namespace ke = karteneditor;
namespace ez = echtziehen;

bool teilGewaehlt(const char* name) {
    const char* t = std::getenv("BHED_TEMPO5");
    if (t == nullptr || t[0] == '\0') { return true; }
    return ("," + std::string(t) + ",").find("," + std::string(name) + ",") != std::string::npos;
}
// TEMPO7: ein Teil, der nur laeuft, wenn BHED_TEMPO5 ihn nennt (nicht in "alle")
bool teilAusdruecklich(const char* name) {
    const char* t = std::getenv("BHED_TEMPO5");
    return t != nullptr && ("," + std::string(t) + ",").find("," + std::string(name) + ",") != std::string::npos;
}

std::string zahlen(const std::vector<double>& v) {
    if (v.empty()) { return "-"; }
    std::vector<double> s = v;
    std::sort(s.begin(), s.end());
    double summe = 0.0;
    for (const double x : s) { summe += x; }
    const auto q = [&s](double a) { return s[std::min(s.size() - 1U, static_cast<std::size_t>(a * static_cast<double>(s.size() - 1U) + 0.5))]; };
    char z[160];
    std::snprintf(z, sizeof(z), "Mittel %.2f p50 %.2f max %.2f Summe %.1f ms", summe / static_cast<double>(s.size()), q(0.5), s.back(), summe);
    return z;
}

// Eine Handlung in Bild 1 (tun; Bild 0 schreibt nur die Profil-Zeile, damit der Profiler eine Stockung im Bild der Handlung sieht),
// danach "bilder" Bilder: Prozessor und Grafikkarte je Bild und der Abstand der Bilder (Wanduhr). Die Zeile nennt die ersten Bilder
// einzeln (der Tastendruck selbst), die Summe und die Neubauten der Szenen (Kamera, 2D) in dieser Zeit.
Schritt handeln(const std::string& name, std::function<void()> tun, int bilder = 24) {
    struct Stand {
        std::vector<double> cpu, gpu, abstand;
        int cpuBilder = 0;
        int gpuBilder = 0;
        std::size_t geo0 = 0;
        std::size_t rest0 = 0;
        double kameraMs = 0;
        double xyMs = 0;
        double ruhigMs = -1.0;
        std::chrono::steady_clock::time_point vorher{};
        std::chrono::steady_clock::time_point anfang{};
        tempo7::Zahlen z7;   // TEMPO7: Stand der Zaehler bei der Handlung
        std::size_t m8gelesen = 0;      // TEMPO8: Texturinventar::bildMass bei der Handlung
        int ladenBild = 0;              // TEMPO8: das letzte Bild der Handlung, in dem der Texturbrowser noch Verzeichnisse las
        std::uint64_t m8ns = 0;
    };
    auto st = std::make_shared<Stand>();
    return {"TEMPO5 " + name, [=](int b) {
                const auto jetzt = std::chrono::steady_clock::now();
                ke::Editor& ed = ke::editor();
                if (b == 0) {
                    *st = Stand();
                    g_m1Messen = true;   // ohne Element-Register, wie im Alltag
                    render::bildMessung(true);
                    diag::detail("TEMPO-PROFIL an tempo5_" + name.substr(0, name.find(' ')));   // je Reihe (bis zum ersten Leerzeichen)
                    return false;
                }
                if (b == 1) {
                    st->cpuBilder = render::bildZeiten().cpuBilder;
                    st->gpuBilder = render::bildZeiten().gpuBilder;
                    st->geo0 = ed.geoNeubauten;
                    st->rest0 = ed.restNeubauten;
                    ed.kameraNeubauMs = 0;
                    ed.xyNeubauMs = 0;
                    st->anfang = jetzt;
                    st->vorher = jetzt;
                    tempo7::zahlen().meistJeBild = 0;
                    tempo7::zahlen().anlegenMsMeistJeBild = 0.0;
                    st->z7 = tempo7::zahlen();
                    st->m8gelesen = karte::bildMassZahlen().gelesen.load();
                    tempo8::zahlen().zeigenMsMeist = 0.0;
                    tempo8::zahlen().teileMsMeist = 0.0;
                    tempo8::zahlen().baumMsMeist = 0.0;
                    tempo8::zahlen().browserMsMeist = 0.0;
                    st->m8ns = karte::bildMassZahlen().nanosekunden.load();
                    if (tun) { tun(); }
                    return false;
                }
                const render::BildZeiten z = render::bildZeiten();
                if (z.cpuBilder != st->cpuBilder) { st->cpu.push_back(z.cpuMs); }
                if (z.gpuBilder != st->gpuBilder) { st->gpu.push_back(z.gpuMs); }
                st->cpuBilder = z.cpuBilder;
                st->gpuBilder = z.gpuBilder;
                st->abstand.push_back(std::chrono::duration<double, std::milli>(jetzt - st->vorher).count());
                st->vorher = jetzt;
                st->kameraMs = std::max(st->kameraMs, ed.kameraNeubauMs);
                st->xyMs = std::max(st->xyMs, ed.xyNeubauMs);
                // TEMPO6: bis ruhig - keine Bilder und Vorschauen mehr unterwegs (kameraBrauchtBilder; die Kamera steht hier); die Reihe
                // laeuft dafuer ueber die "bilder" hinaus (hoechstens 400 Bilder)
                if (st->ruhigMs < 0.0 && !ke::kameraBrauchtBilder()) { st->ruhigMs = std::chrono::duration<double, std::milli>(jetzt - st->anfang).count(); }
                // TEMPO8: solange der Texturbrowser Verzeichnisse liest, und danach noch einmal 400 Bilder fuer die Vorschaubilder
                if (ke::texturenLaden()) { st->ladenBild = b; }
                if (b < bilder + 1 || (st->ruhigMs < 0.0 && b < std::min(40000, std::max(400, st->ladenBild + 400)))) { return false; }
                diag::detail("TEMPO-PROFIL aus");
                render::bildMessung(false);
                g_m1Messen = false;
                std::string erste;
                for (std::size_t i = 0; i < std::min<std::size_t>(4, st->cpu.size()); ++i) {
                    char t[40];
                    std::snprintf(t, sizeof(t), "%s%.1f", i == 0 ? "" : " ", st->cpu[i]);
                    erste += t;
                }
                char n[260];
                std::snprintf(n, sizeof(n), " | Neubauten Geometrie %zu, Rest %zu, laengster Kamera %.1f ms, 2D %.1f ms | ruhig nach %.0f ms, %zu Bilder",
                              ed.geoNeubauten - st->geo0, ed.restNeubauten - st->rest0, st->kameraMs, st->xyMs, st->ruhigMs, st->cpu.size());
                diag::detail("TEMPO5 " + name + ": Prozessor " + zahlen(st->cpu) + " | Grafikkarte " + zahlen(st->gpu) + " | Abstand " + zahlen(st->abstand) +
                             " | erste Bilder (Prozessor) " + erste + " | gesamt " +
                             std::to_string(static_cast<int>(std::chrono::duration<double, std::milli>(jetzt - st->anfang).count())) + " ms" + n);
                // TEMPO7: was das Bildlager in dieser Zeit angelegt hat - je Bild hoechstens wie viele und wie lange, wie viele auf ein
                // spaeteres Bild warteten (Zeitbudget), und die Aufrufe von holen
                const tempo7::Zahlen& z7 = tempo7::zahlen();
                char t7[480];
                std::snprintf(t7, sizeof(t7), "TEMPO7 %s: angelegt %zu in %zu Bildern, hoechstens %zu je Bild (%.1f ms), aufgeschoben %zu, Anlegen %.1f ms, Budget %.1f ms, "
                              "Bilder ueber 4/8/16 ms %zu/%zu/%zu, abholen %zu",
                              name.c_str(), z7.angelegt - st->z7.angelegt, z7.bilderMitAnlegen - st->z7.bilderMitAnlegen, z7.meistJeBild,
                              z7.anlegenMsMeistJeBild, z7.aufgeschoben - st->z7.aufgeschoben, z7.anlegenMsSumme - st->z7.anlegenMsSumme, z7.budgetMs, z7.bilderUeber[0] - st->z7.bilderUeber[0], z7.bilderUeber[1] - st->z7.bilderUeber[1], z7.bilderUeber[2] - st->z7.bilderUeber[2],
                              z7.abholenAufrufe - st->z7.abholenAufrufe);
                diag::detail(t7);
                // TEMPO8: das Bild der Handlung selbst und was bildMass darin gelesen hat (alle Faeden zusammen)
                char t8[420];
                const tempo8::Zahlen& z8 = tempo8::zahlen();
                std::snprintf(t8, sizeof(t8),
                              "TEMPO8 %s: Bild der Handlung %.1f ms, laengstes danach %.1f ms, bildMass gelesen %zu in %.1f ms, ruhig nach %.0f ms | laengstes: "
                              "Verzeichnis zeigen %.1f, Teile %.1f, Baum %.1f, Browser %.1f ms",
                              name.c_str(), st->cpu.empty() ? 0.0 : st->cpu[0],
                              st->cpu.size() > 1 ? *std::max_element(st->cpu.begin() + 1, st->cpu.end()) : 0.0,
                              karte::bildMassZahlen().gelesen.load() - st->m8gelesen,
                              static_cast<double>(karte::bildMassZahlen().nanosekunden.load() - st->m8ns) / 1.0e6, st->ruhigMs, z8.zeigenMsMeist,
                              z8.teileMsMeist, z8.baumMsMeist, z8.browserMsMeist);
                diag::detail(t8);
                return true;
            }};
}

// Bildzeit ueber viele Bilder (wie leistung::bildzeit) mit Profil-Zeilen
void bildzeit(std::vector<Schritt>& s, const std::string& name, std::function<void(int)> bewegen, int bilder = 120) {
    s.push_back(tu("TEMPO5 Profil an " + name, [name] { diag::detail("TEMPO-PROFIL an tempo5_" + name); }));
    s.push_back(leistung::bildzeit("TEMPO5 " + name, [] {}, std::move(bewegen), bilder));
    s.push_back(tu("TEMPO5 Profil aus " + name, [] { diag::detail("TEMPO-PROFIL aus"); }));
}

// Das Zielbild einer Ansicht des Karteneditors (kartegpu-Kennung: 200 Kamera, 100.. 2D, 300 Modell-Browser) als PNG in BHED_FOTOS und
// seine Pruefsumme ins Protokoll (Byte-Vergleich zwischen zwei Programmen bzw. vorher/nachher)
Schritt zielFoto(const std::string& name, int kennung) {
    return tu("TEMPO5 Foto " + name, [name, kennung] {
        std::vector<unsigned char> rgba;
        int b = 0;
        int h = 0;
        if (!kartegpu::bildLesen(kennung, rgba, b, h)) {
            diag::detail("TEMPO5 Foto " + name + ": kein Bild");
            return;
        }
        std::uint64_t summe = 1469598103934665603ULL;
        for (const unsigned char c : rgba) { summe = (summe ^ c) * 1099511628211ULL; }
        char t[200];
        std::snprintf(t, sizeof(t), "TEMPO5 Foto %s: %d x %d, Pruefsumme %016llx", name.c_str(), b, h, static_cast<unsigned long long>(summe));
        diag::detail(t);
        if (const char* ordner = std::getenv("BHED_FOTOS"); ordner != nullptr && ordner[0] != '\0') {
            const std::string png = modell::texmalen::pngSchreiben(rgba.data(), b, h, false);
            std::ofstream f(std::string(ordner) + "\\tempo5_" + name + ".png", std::ios::binary);
            f.write(png.data(), static_cast<std::streamsize>(png.size()));
        }
    });
}

// Was der Texturbrowser jetzt zeigt (sichtbare: Lage, Groesse, Rahmen, Strichel, Name) als Pruefsumme - gleich zwischen vorher/nachher
std::uint64_t texturBrowserSumme(std::size_t& anzahl) {
    ke::Editor& ed = ke::editor();
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](std::uint64_t x) { h = (h ^ x) * 1099511628211ULL; };
    const std::vector<karte::TexturLage> v = ed.texBro.sichtbare(ed.aktiveShader);
    anzahl = v.size();
    for (const karte::TexturLage& l : v) {
        dazu(static_cast<std::uint64_t>(static_cast<std::uint32_t>(l.x)));
        dazu(static_cast<std::uint64_t>(static_cast<std::uint32_t>(l.y)));
        dazu(static_cast<std::uint64_t>(static_cast<std::uint32_t>(l.b)));
        dazu(static_cast<std::uint64_t>(static_cast<std::uint32_t>(l.h)));
        dazu(static_cast<std::uint64_t>(l.rand));
        dazu(l.strichel ? 1U : 0U);
        for (const char c : l.shader->name) { dazu(static_cast<unsigned char>(c)); }
    }
    dazu(static_cast<std::uint64_t>(static_cast<std::uint32_t>(ed.texBro.gesamtHoehe(ed.aktiveShader))));
    return h;
}

Schritt texturBrowserMelden(const std::string& wann) {
    return tu("TEMPO5 Texturbrowser " + wann, [wann] {
        std::size_t n = 0;
        const std::uint64_t h = texturBrowserSumme(n);
        char t[200];
        std::snprintf(t, sizeof(t), "TEMPO5 Texturbrowser %s: %zu sichtbar, Pruefsumme %016llx", wann.c_str(), n, static_cast<unsigned long long>(h));
        diag::detail(t);
    });
}

// TEMPO7: die Bilder, die der Texturbrowser jetzt zeigt (jede Stufe jedes sichtbaren Vorschaubilds von der Grafikkarte) als Pruefsumme -
// gleich zwischen vorher/nachher, wenn alle Bilder da sind (kameraBilderFertig)
Schritt texturBrowserBilderMelden(const std::string& wann) {
    return tu("TEMPO7 Texturbrowser Bilder " + wann, [wann] {
        ke::Editor& ed = ke::editor();
        std::uint64_t h = 1469598103934665603ULL;
        const auto dazu = [&h](std::uint64_t x) { h = (h ^ x) * 1099511628211ULL; };
        std::size_t mit = 0;
        std::size_t ohne = 0;
        std::size_t stufen = 0;
        for (const karte::TexturLage& l : ed.texBro.sichtbare(ed.aktiveShader)) {
            void* srv = ke::texturBild(l.shader->name);
            if (srv == nullptr) {
                ++ohne;
                dazu(0);
                continue;
            }
            ++mit;
            int anzahl = 1;
            for (int s = 0; s < anzahl; ++s) {
                std::vector<unsigned char> px;
                int b = 0;
                int hh = 0;
                if (!kartegpu::texturLesen(srv, s, px, b, hh, anzahl)) {
                    dazu(1);
                    break;
                }
                ++stufen;
                dazu(static_cast<std::uint64_t>(b));
                dazu(static_cast<std::uint64_t>(hh));
                for (const unsigned char c : px) { dazu(c); }
            }
        }
        char t[240];
        std::snprintf(t, sizeof(t), "TEMPO7 Texturbrowser Bilder %s: %zu mit Bild, %zu ohne, %zu Stufen, Pruefsumme %016llx", wann.c_str(), mit, ohne, stufen,
                      static_cast<unsigned long long>(h));
        diag::detail(t);
    });
}

// Was ausgewaehlt ist (Nummer der Entity, des Primitivs) als Pruefsumme
Schritt auswahlMelden(const std::string& wann) {
    return tu("TEMPO5 Auswahl " + wann, [wann] {
        const ke::Editor& ed = ke::editor();
        std::uint64_t h = 1469598103934665603ULL;
        std::string text;
        for (std::size_t i = 0; i < ed.karte.entitaeten().size(); ++i) {
            const auto& ent = ed.karte.entitaeten()[i];
            if (ed.karte.auswahl.gewaehlt(ent.get())) {
                h = (h ^ (i * 4096U + 4095U)) * 1099511628211ULL;
                text += " e" + std::to_string(i);
            }
            for (std::size_t j = 0; j < ent->kinder().size(); ++j) {
                if (ed.karte.auswahl.gewaehlt(ent.get(), ent->kinder()[j].get())) {
                    h = (h ^ (i * 4096U + j)) * 1099511628211ULL;
                    text += " " + std::to_string(i) + "/" + std::to_string(j);
                }
            }
        }
        char t[120];
        std::snprintf(t, sizeof(t), "TEMPO5 Auswahl %s: %zu Elemente, Pruefsumme %016llx:", wann.c_str(), ed.karte.auswahl.anzahl(),
                      static_cast<unsigned long long>(h));
        diag::detail(t + text.substr(0, 300));
    });
}

std::string zahlenText() {
    const ke::tempo5::Zahlen& z = ke::tempo5::zahlen();
    const karte::SzenenTestZahlen& a = karte::szenenTestZahlen();
    char t[800];
    std::snprintf(t, sizeof(t),
                  "Modell-Browser %zu Bilder gezeichnet, %zu stehen gelassen, %zu Ecken gerechnet; Texturbrowser %zu Anordnungen; Auswahl %zu getestet, "
                  "%zu ausserhalb ausgelassen, Probe %zu Treffer im Ausgelassenen; 2D-Rest Grund %zu neu, %zu nur Auswahl, Modelldreiecke %zu gerechnet, "
                  "%zu gemerkt, Probe %zu Vergleiche %zu Abweichungen; spielPruefen %zu ausgefuehrt, %zu ausgelassen",
                  z.modellBilder, z.modellGemerkt, z.modellEcken, ke::editor().texBro.anordnungen, a.getestet, a.uebersprungen, a.probeTreffer,
                  z.xyGrundNeu, z.xyAuswahlGaenge, z.xyModellDreieckeGerechnet, z.xyModellDreieckeGemerkt, z.xyProbeVergleiche, z.xyProbeAbweichungen, z.spielPruefungen,
                  z.spielPruefungGespart);
    return t;
}

std::string zahlen6Text() {
    const ke::tempo6::Zahlen& z = ke::tempo6::zahlen();
    char t[800];
    std::snprintf(t, sizeof(t),
                  "Asset-Browser Filter %zu gelaufen, %zu gemerkt (Probe %zu, %zu Abweichungen), Vorschauen %zu im Hauptfaden, %zu im Arbeitsfaden; "
                  "Bildlager Stufen %zu im Hauptfaden, %zu im Arbeitsfaden, %zu neu angefordert, Probe %zu Bilder %zu Abweichungen; "
                  "Kamera Shader %zu gesucht, %zu gemerkt, Probe %zu Vergleiche %zu Abweichungen; Modell-Browser %zu Modelle gleich, %zu im Arbeitsfaden, "
                  "%zu eingesetzt",
                  z.assetFilterLaeufe, z.assetFilterGemerkt, z.assetFilterProbe, z.assetFilterAbweichungen, z.assetVorschauHaupt, z.assetVorschauFaden,
                  z.bildlagerStufenHaupt, z.bildlagerStufenFaden, z.bildlagerNeuAngefordert, z.bildlagerProbe, z.bildlagerProbeAbweichungen,
                  z.kameraShaderGesucht, z.kameraShaderGemerkt, z.kameraProbe, z.kameraProbeAbweichungen, z.modellOrdnerSofort, z.modellImFaden,
                  z.modellEingesetzt);
    return t;
}

std::string zahlen7Text() {
    const tempo7::Zahlen& z = tempo7::zahlen();
    char t[520];
    std::snprintf(t, sizeof(t),
                  "Bildlager angelegt %zu in %zu Bildern, aufgeschoben %zu, Anlegen %.1f ms, Bilder ueber 4/8/16 ms %zu/%zu/%zu, abholen %zu; Lichter neu "
                  "gesammelt nach Bildern %zu",
                  z.angelegt, z.bilderMitAnlegen, z.aufgeschoben, z.anlegenMsSumme, z.bilderUeber[0], z.bilderUeber[1], z.bilderUeber[2], z.abholenAufrufe,
                  ke::editor().tempo.lichtBildNachgeholt);
    return t;
}

Schritt zahlenMelden(const std::string& wann) {
    return tu("TEMPO5 Zaehler " + wann, [wann] {
        diag::detail("TEMPO5 Zaehler " + wann + ": " + zahlenText());
        diag::detail("TEMPO6 Zaehler " + wann + ": " + zahlen6Text());
        diag::detail("TEMPO7 Zaehler " + wann + ": " + zahlen7Text());
    });
}

// TEMPO6: was der Asset-Browser zeigt (Treffer, sichtbare Zellen mit Vorschau), nachdem alle Vorschauen und Bilder da sind
void assetMelden(std::vector<Schritt>& s, const std::string& wann) {
    s.push_back(warteBis("TEMPO6: Asset-Browser Vorschauen fertig (" + wann + ")", [] { return !ke::assetVorschauLaeuft() && ke::kameraBilderFertig(); }, 30000));
    s.push_back(pause(0.3));
    s.push_back(tu("TEMPO6 Asset-Browser " + wann, [wann] {
        std::size_t treffer = 0;
        std::size_t zellen = 0;
        const std::uint64_t h = ke::assetAnzeigeSumme(treffer, zellen);
        char t[240];
        std::snprintf(t, sizeof(t), "TEMPO6 Asset-Browser %s: %zu Treffer, %zu Zellen sichtbar, Pruefsumme %016llx", wann.c_str(), treffer, zellen,
                      static_cast<unsigned long long>(h));
        diag::detail(t);
    }));
}

// TEMPO8: jedes Bild der Spieldaten (jpg, png, tga; je Pfad das erste Archiv wie dateiLesen) und je Bild 16 verfaelschte Fassungen
// (abgeschnitten auf 1/8, 1/4, 1/2, 3/4, ein Byte weniger, 40 Bytes; 10 einzelne Bytes gekippt, 4 davon im Kopf) mit zwei Lesern
// vergleichen - in 8 Arbeitsfaeden (Lastgrenze), der Hauptfaden wartet. vergleich liefert leer bei Gleichheit, sonst was abweicht,
// und zaehlt die Zeit beider Leser (nur Originale); nurJpeg: nur Dateien mit JPEG-Inhalt.
using BildVergleich = std::function<std::string(const unsigned char*, std::size_t, bool, double&, double&, bool&)>;
void bilderVergleichen(std::vector<Schritt>& s, const std::string& name, const std::string& wasA, const std::string& wasB, bool nurJpeg,
                       BildVergleich vergleich) {
    struct Probe {
        std::atomic<bool> fertig{false};
        std::atomic<std::size_t> naechste{0};
        std::vector<std::string> pfade;
        std::mutex sperre;
        std::vector<std::string> abweichungen;
        std::size_t bilder = 0;
        std::size_t fassungen = 0;
        std::size_t gleich = 0;
        std::size_t okA = 0;
        std::size_t okVerfaelscht = 0;
        std::array<std::size_t, 4> jeArt{};   // Unbekannt, Tga, Png, Jpeg (Originale)
        double msA = 0.0;                     // nur die Originale, Summe der Faeden
        double msB = 0.0;
        std::vector<std::thread> faeden;
    };
    auto pr = std::make_shared<Probe>();
    s.push_back(tu("TEMPO8: " + name + " pruefen (Start)", [pr, name, nurJpeg, vergleich] {
        const std::shared_ptr<ke::Spielkontext> spiel = ke::editor().karteSpiel;
        if (!spiel) {
            diag::detail("TEMPO8 " + name + ": kein Spiel");
            pr->fertig = true;
            return;
        }
        std::set<std::string> gesehen;
        for (const char* typ : {"jpg", "png", "tga"}) {
            for (const std::string& d : spiel->fs.dateien("", typ, 64)) {
                if (gesehen.insert(d).second) { pr->pfade.push_back(d); }
            }
        }
        diag::detail("TEMPO8 " + name + ": " + std::to_string(pr->pfade.size()) + " Bilder in " + std::to_string(spiel->fs.anzahl()) + " Archiven");
        if (pr->pfade.empty()) {
            pr->fertig = true;
            return;
        }
        auto fertigeFaeden = std::make_shared<std::atomic<int>>(0);
        constexpr int kFaeden = 8;
        for (int f = 0; f < kFaeden; ++f) {
            pr->faeden.emplace_back([pr, spiel, fertigeFaeden, nurJpeg, vergleich] {
                for (;;) {
                    const std::size_t i = pr->naechste++;
                    if (i >= pr->pfade.size()) { break; }
                    std::string daten;
                    if (!spiel->fs.dateiLesen(pr->pfade[i], daten)) { continue; }
                    const auto* d0 = reinterpret_cast<const unsigned char*>(daten.data());
                    const std::size_t n = daten.size();
                    if (nurJpeg && image::sniff(d0, n) != image::Format::Jpeg) { continue; }
                    const std::string& pfad = pr->pfade[i];
                    std::size_t fassungen = 0;
                    std::size_t gleich = 0;
                    std::size_t okA = 0;
                    std::size_t okVerf = 0;
                    double msA = 0.0;
                    double msB = 0.0;
                    std::vector<std::string> ab;
                    const auto pruefen = [&](const unsigned char* d, std::size_t len, const std::string& wie, bool original) {
                        bool ok = false;
                        const std::string anders = vergleich(d, len, original, msA, msB, ok);
                        (original ? okA : okVerf) += ok ? 1U : 0U;
                        ++fassungen;
                        if (anders.empty()) {
                            ++gleich;
                        } else {
                            ab.push_back(wie + ": " + anders);
                        }
                    };
                    pruefen(d0, n, pfad, true);
                    for (const std::size_t len : {n / 8, n / 4, n / 2, (n * 3) / 4, n > 0 ? n - 1 : 0, std::min<std::size_t>(n, 40)}) {
                        pruefen(d0, len, pfad + " auf " + std::to_string(len) + " Bytes", false);
                    }
                    std::vector<unsigned char> v(d0, d0 + n);
                    for (std::size_t k = 1; k <= 10 && n > 0; ++k) {
                        const std::size_t at = k <= 6 ? static_cast<std::size_t>((k * 2654435761ULL) % n) : (k * 37U) % std::min<std::size_t>(n, 200);
                        v[at] ^= 0xA5;
                        pruefen(v.data(), n, pfad + " Byte " + std::to_string(at) + " gekippt", false);
                        v[at] ^= 0xA5;
                    }
                    std::lock_guard<std::mutex> l(pr->sperre);
                    ++pr->bilder;
                    ++pr->jeArt[static_cast<std::size_t>(image::sniff(d0, n))];
                    pr->fassungen += fassungen;
                    pr->gleich += gleich;
                    pr->okA += okA;
                    pr->okVerfaelscht += okVerf;
                    pr->msA += msA;
                    pr->msB += msB;
                    for (std::string& x : ab) { pr->abweichungen.push_back(std::move(x)); }
                }
                if (++*fertigeFaeden == kFaeden) { pr->fertig = true; }
            });
        }
    }));
    s.push_back(stufe9c::langeWarten("TEMPO8: " + name + " geprueft", [pr] { return pr->fertig.load(); }, 3600000));
    s.push_back(tu("TEMPO8: " + name + " pruefen (Ergebnis)", [pr, name, wasA, wasB] {
        for (std::thread& t : pr->faeden) { t.join(); }
        pr->faeden.clear();
        char t[520];
        std::snprintf(t, sizeof(t),
                      "TEMPO8 %s: %zu Bilder (TGA %zu, PNG %zu, JPEG %zu, unbekannt %zu), davon %s ok %zu; %zu Fassungen, gleich %zu, Abweichungen %zu; "
                      "verfaelschte %s ok %zu; Originale %s %.0f ms, %s %.0f ms (Summe der Faeden)",
                      name.c_str(), pr->bilder, pr->jeArt[1], pr->jeArt[2], pr->jeArt[3], pr->jeArt[0], wasA.c_str(), pr->okA, pr->fassungen, pr->gleich,
                      pr->abweichungen.size(), wasA.c_str(), pr->okVerfaelscht, wasA.c_str(), pr->msA, wasB.c_str(), pr->msB);
        diag::detail(t);
        for (std::size_t i = 0; i < std::min<std::size_t>(40, pr->abweichungen.size()); ++i) {
            diag::detail("TEMPO8 " + name + " Abweichung: " + pr->abweichungen[i]);
        }
    }));
    s.push_back(pruefe("TEMPO8: " + name + " - " + wasB + " = " + wasA + " fuer alle Bilder und Fassungen", [pr] { return pr->bilder > 0 && pr->abweichungen.empty(); }));
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    const char* pfad = std::getenv("BHED_TEMPO5_KARTE");
    std::error_code ec;
    if (pfad == nullptr || pfad[0] == '\0' || !std::filesystem::is_regular_file(std::filesystem::path(pfad), ec)) {
        add(ohneSpieldaten("TEMPO5", "BHED_TEMPO5_KARTE fehlt oder die Karte ist nicht da"));
        return s;
    }
    const std::string karte = pfad;
    for (Schritt& x : stufe9c::einrichten()) { s.push_back(std::move(x)); }   // in den Karten-Editor, Spieldaten bereit
    auto anker = std::make_shared<karte::Vektor3f>(0.0F, 0.0F, 0.0F);
    auto t0 = std::make_shared<std::chrono::steady_clock::time_point>();
    add(tu("TEMPO5: " + karte + " oeffnen", [karte, anker, t0] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.echtLicht.backen = false;
        *t0 = std::chrono::steady_clock::now();
        if (!ke::karteOeffnen(karte)) { meldeFehler("TEMPO5: " + karte + " nicht geoeffnet"); }
        std::shared_ptr<karte::Entitaet> start = ez::entitaetMit("info_player_start", "", "");
        if (!start) { start = ez::entitaetMit("info_player_deathmatch", "", ""); }
        *anker = start ? ez::entitaetOrt(start) : karte::Vektor3f(0, 0, 0);
        e.kameraE.modus = karte::KameraModus::Textur;
        ez::ansichtSetzen(*anker + karte::Vektor3f(-256, -256, 96), karte::Vektor3f(-15, 45, 0), *anker, 0.5F);
        // BHED_TEMPO_MSAA1=1: Kamera und 2D ohne Mehrfachabtastung (Fotos Byte fuer Byte vergleichbar, wie ke_tempo)
        if (const char* m = std::getenv("BHED_TEMPO_MSAA1"); m != nullptr && m[0] == '1') {
            e.kameraE.msaa = 1;
            e.anzeige.msaa = 1;
        }
    }));
    add(warteBis("TEMPO5: Texturen", [] { return ke::kameraBilderFertig(); }, 20000));
    add(tu("TEMPO5: Lage", [karte, anker, t0] {
        const ke::Editor& e = ke::editor();
        std::size_t pinsel = 0;
        std::size_t patches = 0;
        std::size_t flaechen = 0;
        for (const auto& ent : e.karte.entitaeten()) {
            for (const auto& p : ent->kinder()) {
                if (p->art() == karte::Primitiv::Art::Pinsel) {
                    ++pinsel;
                    flaechen += static_cast<const karte::Pinsel&>(*p).flaechen().size();
                } else {
                    ++patches;
                }
            }
        }
        char z[400];
        std::snprintf(z, sizeof(z), "TEMPO5: Karte %s | %zu Entities, %zu Pinsel, %zu Flaechen, %zu Patches, %zu aktive Shader | %.0f ms bis die Texturen fertig sind | "
                      "Anker %.0f %.0f %.0f",
                      karte.c_str(), e.karte.entitaeten().size(), pinsel, flaechen, patches, e.aktiveShader.alle().size(),
                      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - *t0).count(), static_cast<double>((*anker)[0]),
                      static_cast<double>((*anker)[1]), static_cast<double>((*anker)[2]));
        diag::detail(z);
        diag::detail("TEMPO5: " + ke::kameraSzeneMass());
        diag::detail("TEMPO5: " + ke::xySzeneMass());
        leistung::speicher("TEMPO5 nach dem Oeffnen");
    }));
    add(pause(2.0));
    if (teilGewaehlt("ruhe")) {
        add(zahlenMelden("vor ruhe"));
        bildzeit(s, "ruhe", nullptr);
        add(zahlenMelden("nach ruhe"));
        // Im Alltag zeichnen die Ansichten nur bei Bedarf (jede Eingabe ueber dem Editor zeichnet alle neu - das ist "ruhe" oben,
        // der Selbsttest zeichnet sonst immer)
        add(tu("TEMPO5: nur bei Bedarf zeichnen", [] { ke::zeichnenNachBedarfImTest(true); }));
        bildzeit(s, "ruhe_nachbedarf", nullptr);
        add(tu("TEMPO5: wieder jedes Bild zeichnen", [] { ke::zeichnenNachBedarfImTest(false); }));
        bildzeit(s, "kamera_dreht", [](int b) {
            ke::Editor& ed = ke::editor();
            ed.kamera.freiBewegen(6, (b / 60) % 2 == 0 ? 1 : -1, ed.kameraE);
        });
        bildzeit(s, "kamera_faehrt", [](int b) {
            ke::Editor& ed = ke::editor();
            const float r = (b / 60) % 2 == 0 ? 8.0F : -8.0F;
            ed.kamera.ursprung = ed.kamera.ursprung + karte::Vektor3f(r, r, 0);
        });
        bildzeit(s, "xy_verschieben", [](int b) {
            ke::Editor& ed = ke::editor();
            const float r = (b / 60) % 2 == 0 ? 16.0F : -16.0F;
            ed.xy[0].ansicht.setzeUrsprung(ed.xy[0].ansicht.ursprung + karte::Vektor3f(r, 0, 0));
        });
        bildzeit(s, "xy_zoom", [](int b) {
            ke::Editor& ed = ke::editor();
            const float m = ed.xy[0].ansicht.massstab;
            ed.xy[0].ansicht.setzeMassstab((b / 60) % 2 == 0 ? m * 0.97F : m / 0.97F);
        });
        add(tu("TEMPO5: Ansicht zurueck", [anker] { ez::ansichtSetzen(*anker + karte::Vektor3f(-256, -256, 96), karte::Vektor3f(-15, 45, 0), *anker, 0.5F); }));
        add(pause(0.5));
    }
    // TEMPO7 (nur mit BHED_TEMPO5=...,echt): das Echtzeit-Licht still - der Prozessor je Bild und die Zaehler davor und danach (die Messung
    // von Bildlager::holen je Bild, Notizen tempo7 Abschnitt 2)
    if (teilAusdruecklich("echt")) {
        add(tu("TEMPO7: Echtzeit-Licht an", [] { ke::editor().echtLicht.an = true; }));
        add(stufe9c::langeWarten("TEMPO7: Echtzeit-Licht gerechnet", [] {
            const ke::Editor& e = ke::editor();
            return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
        }, 60000));
        add(pause(1.0));
        add(zahlenMelden("vor echt_ruhe"));
        bildzeit(s, "echt_ruhe", nullptr);
        add(zahlenMelden("nach echt_ruhe"));
        add(tu("TEMPO7: Echtzeit-Licht aus", [] { ke::editor().echtLicht.an = false; }));
        add(pause(0.5));
    }
    // Texturbrowser: je Tastendruck im Filter (wie das Tippen: texFilterText und filter, hoeheGeaendert)
    const auto texTippen = [&add](const std::string& art, const std::string& wort) {
        for (std::size_t i = 1; i <= wort.size(); ++i) {
            const std::string f = wort.substr(0, i);
            add(handeln("texsuche_" + art + " '" + f + "'", [f] {
                ke::Editor& ed = ke::editor();
                ed.texFilterText = f;
                ed.texBro.filter = f;
                ed.texBro.hoeheGeaendert();
            }));
            if (i == 1) {   // TEMPO7: der erste Buchstabe bringt die meisten neuen Vorschaubilder - das fertige Bild
                add(warteBis("TEMPO7: Bilder des Texturbrowsers " + art + " '" + f + "'", [] { return ke::kameraBilderFertig(); }, 20000));
                add(texturBrowserBilderMelden(art + " '" + f + "'"));
            }
        }
        add(texturBrowserMelden(art + " '" + wort + "'"));
        add(warteBis("TEMPO7: Bilder des Texturbrowsers " + art + " '" + wort + "'", [] { return ke::kameraBilderFertig(); }, 20000));
        add(texturBrowserBilderMelden(art + " '" + wort + "'"));
        add(handeln("texsuche_" + art + " leeren", [] {
            ke::Editor& ed = ke::editor();
            ed.texFilterText.clear();
            ed.texBro.filter.clear();
            ed.texBro.hoeheGeaendert();
        }));
    };
    if (teilGewaehlt("texsuche")) {
        add(tu("TEMPO5: Texturbrowser", [] {
            const ke::Editor& ed = ke::editor();
            diag::detail("TEMPO5: Texturbrowser " + std::to_string(ed.aktiveShader.alle().size()) + " aktive Shader, Verzeichnis '" + ed.texBro.verzeichnis + "'");
        }));
        texTippen("karte", "wall");
        // Wie nach einer Weile im Browser: die Verzeichnisse der Shader der Karte und alle (Show All, zweimal: erst die benutzten)
        // TEMPO7: als Handlung gemessen (bis ruhig) - Show All bringt die meisten neuen Vorschaubilder auf einmal
        add(handeln("texbrowser_showall", [] {
            ke::Editor& ed = ke::editor();
            std::set<std::string> dirs;
            for (const auto& [n, sh] : ed.aktiveShader.alle()) {
                (void)sh;
                const std::size_t a = n.find('/');
                const std::size_t z = n.rfind('/');
                if (a != std::string::npos && z != a) { dirs.insert(n.substr(a + 1, z - a)); }
            }
            for (const std::string& d : dirs) { ke::texturVerzeichnisZeigen(d); }
            ke::texturBefehl("ShowAllTextures");
            // TEMPO8: nach Verzeichnissen immer ein zweites Mal (sie schalten Hide Unused aus, das erste Show All ein) - der Zustand
            // steht erst nach dem Laden fest, die Befehle warten dahinter
            if (!dirs.empty() || ed.texBro.unbenutzteVerstecken) { ke::texturBefehl("ShowAllTextures"); }
            diag::detail("TEMPO5: Texturbrowser nach " + std::to_string(dirs.size()) + " Verzeichnissen: " + std::to_string(ed.aktiveShader.alle().size()) +
                         " aktive Shader");
        }));
        add(warteBis("TEMPO5: Bilder des Texturbrowsers", [] { return ke::kameraBilderFertig(); }, 20000));
        add(pause(1.0));
        add(texturBrowserMelden("viele"));
        add(texturBrowserBilderMelden("viele"));
        add(zahlenMelden("vor texbrowser_ruhe"));
        bildzeit(s, "texbrowser_ruhe", nullptr);
        add(zahlenMelden("nach texbrowser_ruhe"));
        add(texturBrowserMelden("nach Ruhe"));
        texTippen("viele", "wall");
        add(zahlenMelden("vor texbrowser_rollen"));
        bildzeit(s, "texbrowser_rollen", [](int b) {
            ke::Editor& ed = ke::editor();
            ed.texBro.setzeUrsprungY(ed.texBro.ursprungY(ed.aktiveShader) + ((b / 60) % 2 == 0 ? -24 : 24), ed.aktiveShader);
        });
        add(zahlenMelden("nach texbrowser_rollen"));
        // TEMPO7: was holen je Vorschaubild kostet (texturBild wie ansichtZeichnen, alle sichtbaren, 2000 Runden; Notizen tempo7 Abschnitt 2)
        add(tu("TEMPO7 holen je Vorschaubild", [] {
            ke::Editor& ed = ke::editor();
            std::vector<std::string> namen;
            for (const karte::TexturLage& l : ed.texBro.sichtbare(ed.aktiveShader)) { namen.push_back(l.shader->name); }
            constexpr int kRunden = 2000;
            std::size_t da = 0;
            const auto t0 = std::chrono::steady_clock::now();
            for (int r = 0; r < kRunden; ++r) {
                for (const std::string& n : namen) { da += ke::texturBild(n) != nullptr ? 1U : 0U; }
            }
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            const double aufrufe = static_cast<double>(namen.size()) * kRunden;
            char t[260];
            std::snprintf(t, sizeof(t), "TEMPO7 holen: %zu sichtbare Vorschaubilder, %d Runden, %.3f us je Aufruf, %.1f us je Bild (alle sichtbaren), %zu mit Bild",
                          namen.size(), kRunden, aufrufe > 0.0 ? ms * 1000.0 / aufrufe : 0.0, ms * 1000.0 / kRunden, da / kRunden);
            diag::detail(t);
        }));
    }
    // TEMPO8 (nur mit BHED_TEMPO5=...,klicks): wie ein Nutzer - Show All gleich nach dem Oeffnen (zweimal: die benutzten, dann alle),
    // dann je Klick ein Verzeichnis des Baums (die Verzeichnisse der Shader der Karte wie texbrowser_showall, je eines je Handlung wie
    // baumAktivieren), dann Show All (zweimal); danach Lage, Bilder und die Liste der aktiven Shader (Pruefsummen gegen rot)
    if (teilAusdruecklich("klicks")) {
        auto dirs = std::make_shared<std::vector<std::string>>();
        add(tu("TEMPO8: Verzeichnisse der Karte", [dirs] {
            ke::Editor& ed = ke::editor();
            std::set<std::string> d;
            for (const auto& [n, sh] : ed.aktiveShader.alle()) {
                (void)sh;
                const std::size_t a = n.find('/');
                const std::size_t z = n.rfind('/');
                if (a != std::string::npos && z != a) { d.insert(n.substr(a + 1, z - a)); }
            }
            dirs->assign(d.begin(), d.end());
            std::string t;
            for (const std::string& x : *dirs) { t += " " + x; }
            diag::detail("TEMPO8: " + std::to_string(dirs->size()) + " Verzeichnisse der Karte:" + t + " | " + std::to_string(ed.aktiveShader.alle().size()) +
                         " aktive Shader");
        }));
        add(handeln("texklick_showall_vorher1", [] { ke::texturBefehl("ShowAllTextures"); }));
        add(handeln("texklick_showall_vorher2", [] { ke::texturBefehl("ShowAllTextures"); }));
        constexpr std::size_t kPlaetze = 16;   // so viele Klicks hoechstens (die Ersatzkarte hat 12 Verzeichnisse)
        for (std::size_t i = 0; i < kPlaetze; ++i) {
            add(handeln("texklick_" + std::to_string(i + 1), [dirs, i] {
                if (i >= dirs->size()) { return; }
                ke::texturVerzeichnisZeigen((*dirs)[i]);
                diag::detail("TEMPO8: Klick " + std::to_string(i + 1) + " '" + (*dirs)[i] + "' angefordert");
            }, 6));
            add(warteBis("TEMPO8: Klick " + std::to_string(i + 1) + " gezeigt", [] { return !ke::texturenLaden(); }, 60000));
            add(tu("TEMPO8: Klick " + std::to_string(i + 1) + " Stand", [dirs, i] {
                if (i >= dirs->size()) { return; }
                diag::detail("TEMPO8: Klick " + std::to_string(i + 1) + " '" + (*dirs)[i] + "': " + std::to_string(ke::editor().aktiveShader.alle().size()) +
                             " aktive Shader");
            }));
        }
        add(handeln("texklick_showall1", [] { ke::texturBefehl("ShowAllTextures"); }));
        add(handeln("texklick_showall2", [] {
            if (ke::editor().texBro.unbenutzteVerstecken) { ke::texturBefehl("ShowAllTextures"); }
        }));
        add(warteBis("TEMPO8: Bilder des Texturbrowsers", [] { return ke::kameraBilderFertig(); }, 20000));
        add(pause(1.0));
        add(texturBrowserMelden("klicks"));
        add(texturBrowserBilderMelden("klicks"));
        add(tu("TEMPO8: Liste der aktiven Shader", [] {
            // die Trefferliste in ihrer Reihenfolge mit Mass, notex (bildFehlt) und Art: die Pruefsumme gegen rot
            const ke::Editor& ed = ke::editor();
            std::uint64_t h = 1469598103934665603ULL;
            const auto dazu = [&h](std::uint64_t x) { h = (h ^ x) * 1099511628211ULL; };
            std::size_t fehlt = 0;
            for (const auto& [n, sh] : ed.aktiveShader.alle()) {
                for (const char c : n) { dazu(static_cast<unsigned char>(c)); }
                dazu(sh.breite);
                dazu(sh.hoehe);
                dazu(sh.bildFehlt ? 1U : 0U);
                dazu(sh.standard ? 1U : 0U);
                fehlt += sh.bildFehlt ? 1U : 0U;
            }
            char t[260];
            std::snprintf(t, sizeof(t), "TEMPO8 aktive Shader: %zu, ohne Bild %zu, Pruefsumme %016llx, Verzeichnis '%s', unbenutzte versteckt %d",
                          ed.aktiveShader.alle().size(), fehlt, static_cast<unsigned long long>(h), ed.texBro.verzeichnis.c_str(),
                          ed.texBro.unbenutzteVerstecken ? 1 : 0);
            diag::detail(t);
        }));
    }
    // TEMPO8 (nur mit BHED_TEMPO5=...,mass): image::mass gegen image::decode - ok, Breite und Hoehe muessen gleich sein
    if (teilAusdruecklich("mass")) {
        bilderVergleichen(s, "Bildmasse", "decode", "mass", false,
                          [](const unsigned char* d, std::size_t n, bool original, double& msA, double& msB, bool& okA) -> std::string {
                              const auto t0 = std::chrono::steady_clock::now();
                              const image::Image a = image::decode(d, n);
                              const auto t1 = std::chrono::steady_clock::now();
                              const image::Mass b = image::mass(d, n);
                              const auto t2 = std::chrono::steady_clock::now();
                              if (original) {
                                  msA += std::chrono::duration<double, std::milli>(t1 - t0).count();
                                  msB += std::chrono::duration<double, std::milli>(t2 - t1).count();
                              }
                              okA = a.ok;
                              if (a.ok == b.ok && (!a.ok || (a.width == b.width && a.height == b.height))) { return {}; }
                              return "decode ok " + std::to_string(a.ok ? 1 : 0) + " " + std::to_string(a.width) + "x" + std::to_string(a.height) + ", mass ok " +
                                     std::to_string(b.ok ? 1 : 0) + " " + std::to_string(b.width) + "x" + std::to_string(b.height);
                          });
    }
    // TEMPO8 (nur mit BHED_TEMPO5=...,jpeg): der JPEG-Leser wie vorher (image::tempo8JpegVorher, je Faden) gegen neu - ok, Fehlertext,
    // Breite, Hoehe, Alpha und jedes Byte der Bildpunkte muessen gleich sein (nur Dateien mit JPEG-Inhalt)
    if (teilAusdruecklich("jpeg")) {
        bilderVergleichen(s, "JPEG", "vorher", "neu", true,
                          [](const unsigned char* d, std::size_t n, bool original, double& msA, double& msB, bool& okA) -> std::string {
                              image::tempo8JpegVorher(true);
                              const auto t0 = std::chrono::steady_clock::now();
                              const image::Image a = image::decode(d, n);
                              const auto t1 = std::chrono::steady_clock::now();
                              image::tempo8JpegVorher(false);
                              const image::Image b = image::decode(d, n);
                              const auto t2 = std::chrono::steady_clock::now();
                              if (original) {
                                  msA += std::chrono::duration<double, std::milli>(t1 - t0).count();
                                  msB += std::chrono::duration<double, std::milli>(t2 - t1).count();
                              }
                              okA = a.ok;
                              if (a.ok == b.ok && a.error == b.error && a.width == b.width && a.height == b.height && a.hasAlpha == b.hasAlpha && a.rgba == b.rgba) {
                                  return {};
                              }
                              std::size_t erste = 0;
                              while (erste < std::min(a.rgba.size(), b.rgba.size()) && a.rgba[erste] == b.rgba[erste]) { ++erste; }
                              return "vorher ok " + std::to_string(a.ok ? 1 : 0) + " " + std::to_string(a.width) + "x" + std::to_string(a.height) + " (" + a.error +
                                     "), neu ok " + std::to_string(b.ok ? 1 : 0) + " " + std::to_string(b.width) + "x" + std::to_string(b.height) + " (" + b.error +
                                     "), erstes anderes Byte " + std::to_string(erste);
                          });
    }
    if (teilGewaehlt("asset")) {
        add(tu("TEMPO5: Asset-Browser auf (Modelle)", [] {
            if (!ke::assetBrowserOffen()) { ke::assetBrowserUmschalten(); }
            ke::assetSucheSetzen("", 0);
        }));
        add(warteBis("TEMPO5: Asset-Browser gesammelt", [] { return !ke::assetSammelnLaeuft() && !ke::assetListeAlle().empty(); }, 60000));
        add(pause(1.0));
        add(tu("TEMPO5: Asset-Browser Liste", [] { diag::detail("TEMPO5: Asset-Browser " + std::to_string(ke::assetListeAlle().size()) + " Eintraege"); }));
        assetMelden(s, "Modelle leer");
        add(zahlenMelden("vor asset_ruhe"));
        bildzeit(s, "asset_ruhe", nullptr);
        add(zahlenMelden("nach asset_ruhe"));
        // TEMPO6: je Tastendruck in der Suche (Modelle, dann Klaenge): Filter und die Vorschauen der neu sichtbaren Zellen
        const auto assetTippen = [&add, &s](const std::string& reihe, const std::string& wort, int art) {
            for (std::size_t i = 1; i <= wort.size(); ++i) {
                const std::string f = wort.substr(0, i);
                add(handeln(reihe + " '" + f + "'", [f, art] { ke::assetSucheSetzen(f, art); }));
            }
            add(zahlenMelden("nach " + reihe + " '" + wort + "'"));
            assetMelden(s, reihe + " '" + wort + "'");
            add(handeln(reihe + " leeren", [art] { ke::assetSucheSetzen("", art); }));
        };
        assetTippen("assetsuche", "crate", 0);
        assetMelden(s, "Modelle wieder leer");
        assetTippen("assetsuche_klang", "saber", 2);
        assetMelden(s, "Klaenge leer");
        add(tu("TEMPO6: Asset-Browser zurueck auf Modelle", [] { ke::assetSucheSetzen("", 0); }));
        add(tu("TEMPO5: Asset-Browser zu", [] {
            if (ke::assetBrowserOffen()) { ke::assetBrowserUmschalten(); }
        }));
    }
    if (teilGewaehlt("auswahl")) {
        const auto kameraMitte = [] {
            const ke::KameraFenster& f = ke::editor().kamFenster;
            return ImVec2{f.bildX + static_cast<float>(f.breite) * 0.5F, f.bildY + static_cast<float>(f.hoehe) * 0.5F};
        };
        add(tu("TEMPO5: Auswahl leer", [] {
            ke::editor().karte.auswahl.leeren();
            ke::auswahlGeaendert();
        }));
        add(pause(0.3));
        add(zahlenMelden("vor auswahl_kamera"));
        add(handeln("auswahl_kamera Shift+M1", [kameraMitte] {
            ImGuiIO& io = ImGui::GetIO();
            const ImVec2 p = kameraMitte();
            io.AddKeyEvent(ImGuiMod_Shift, true);
            io.AddMousePosEvent(p.x, p.y);
            io.AddMouseButtonEvent(0, true);
        }, 4));
        add(handeln("auswahl_kamera loslassen", [] {
            ImGuiIO& io = ImGui::GetIO();
            io.AddMouseButtonEvent(0, false);
            io.AddKeyEvent(ImGuiMod_Shift, false);
        }, 24));
        add(tu("TEMPO5: Auswahl", [] { diag::detail("TEMPO5: Auswahl " + std::to_string(ke::editor().karte.auswahl.anzahl()) + " Elemente"); }));
        add(zahlenMelden("nach auswahl_kamera"));
        add(auswahlMelden("Kamera"));
        add(zielFoto("xy_auswahl_kamera", 100));
        add(zielFoto("kamera_auswahl_kamera", 200));
        add(handeln("auswahl_leeren Esc", [] {
            ke::editor().karte.auswahl.leeren();
            ke::auswahlGeaendert();
        }));
        const auto xyMitte = [] {
            const ke::XyFenster& f = ke::editor().xy[0];
            return ImVec2{f.bildX + static_cast<float>(f.ansicht.breite) * 0.5F, f.bildY + static_cast<float>(f.ansicht.hoehe) * 0.5F};
        };
        add(handeln("auswahl_xy Shift+M1", [xyMitte] {
            ImGuiIO& io = ImGui::GetIO();
            const ImVec2 p = xyMitte();
            io.AddKeyEvent(ImGuiMod_Shift, true);
            io.AddMousePosEvent(p.x, p.y);
            io.AddMouseButtonEvent(0, true);
        }, 4));
        add(handeln("auswahl_xy loslassen", [] {
            ImGuiIO& io = ImGui::GetIO();
            io.AddMouseButtonEvent(0, false);
            io.AddKeyEvent(ImGuiMod_Shift, false);
        }, 24));
        add(tu("TEMPO5: Auswahl 2D", [] { diag::detail("TEMPO5: Auswahl 2D " + std::to_string(ke::editor().karte.auswahl.anzahl()) + " Elemente"); }));
        add(zahlenMelden("nach auswahl_xy"));
        add(auswahlMelden("2D"));
        add(zielFoto("xy_auswahl_xy", 100));
        add(zielFoto("kamera_auswahl_xy", 200));
        add(handeln("auswahl_leeren2 Esc", [] {
            ke::editor().karte.auswahl.leeren();
            ke::auswahlGeaendert();
        }));
    }
    if (teilGewaehlt("liste")) {
        add(handeln("entliste_oeffnen", [] { (void)ke::ausfuehren("ToggleEntityList"); }, 30));
        bildzeit(s, "entliste_ruhe", nullptr, 60);
        add(handeln("entliste_karte_auf", [] { ke::editor().ent.listeOffeneKnoten.insert("karte"); }, 30));
        bildzeit(s, "entliste_karte_auf_ruhe", nullptr, 60);
        const std::string wort = "light";
        for (std::size_t i = 1; i <= wort.size(); ++i) {
            const std::string f = wort.substr(0, i);
            add(handeln("entliste_filter '" + f + "'", [f] { ke::editor().ent.listeFilter = f; }));
        }
        add(handeln("entliste_filter leeren", [] { ke::editor().ent.listeFilter.clear(); }));
        add(handeln("entliste_welt_auf", [] {
            ke::Editor& ed = ke::editor();
            if (!ed.karte.entitaeten().empty()) {
                char k[32];
                std::snprintf(k, sizeof(k), "%p", static_cast<const void*>(ed.karte.entitaeten().front().get()));
                ed.ent.listeOffeneKnoten.insert(k);
            }
        }, 30));
        bildzeit(s, "entliste_welt_auf_ruhe", nullptr, 60);
        for (std::size_t i = 1; i <= wort.size(); ++i) {
            const std::string f = wort.substr(0, i);
            add(handeln("entliste_welt_filter '" + f + "'", [f] { ke::editor().ent.listeFilter = f; }));
        }
        add(handeln("entliste_welt_filter leeren", [] { ke::editor().ent.listeFilter.clear(); }));
        add(handeln("entliste_schliessen", [] {
            ke::Editor& ed = ke::editor();
            ed.ent.listeOffeneKnoten.clear();
            ed.ent.listeOffen = false;
        }));
    }
    // Modell-Browser (Seite Models des Gruppendialogs): ein Ordner mit vielen Modellen, dann still und beim Rollen
    if (teilGewaehlt("modelle")) {
        add(tu("TEMPO5: Model Browser", [] {
            ke::editor().gruppenSeite = 0;
            (void)ke::ausfuehren("ToggleModelBrowser");
        }));
        add(pause(0.5));
        add(handeln("modellbrowser_ordner models/map_objects/imperial/", [] {
            if (!ke::modellBrowserOrdnerZeigen("models/map_objects/imperial/")) { meldeFehler("TEMPO5: models/map_objects/imperial/ nicht im Modell-Browser"); }
        }, 30));
        // TEMPO6: die Modelle kommen nach und nach aus dem Arbeitsfaden - das Foto, wenn alle da sind
        add(warteBis("TEMPO6: Modell-Browser hat alle Modelle", [] { return !ke::modellBrowserLaedt(); }, 60000));
        add(zahlenMelden("nach modellbrowser_ordner"));
        add(tu("TEMPO5: Model Browser Ordner", [] {
            diag::detail("TEMPO5: Modell-Browser " + ke::modellBrowserOrdner() + " mit " + std::to_string(ke::modellBrowserDateien().size()) + " Modellen");
        }));
        add(pause(1.0));
        add(zielFoto("modellbrowser", 300));
        add(zahlenMelden("vor modellbrowser_ruhe"));
        bildzeit(s, "modellbrowser_ruhe", nullptr);
        add(zahlenMelden("nach modellbrowser_ruhe"));
        add(zielFoto("modellbrowser_nach", 300));
        add(tu("TEMPO5: Model Browser zu", [] { (void)ke::ausfuehren("ToggleEntityInspector"); }));
    }
    // TEMPO6 (B23, PRUEF6): ein neu geladenes Modell an derselben Adresse - das gemerkte Drahtgitter der 2D-Ansicht muss neu entstehen.
    // Modell A (ein Dreieck) und B (zwei) liegen nacheinander im selben Speicher (zeigerPuffer, die Ablage gibt A frei, bevor B dort
    // entsteht); rot im selben Programm: BHED_TEMPO6_VORHER=p (am rohen Zeiger) behaelt das Gitter von A.
    if (teilGewaehlt("zeiger")) {
        struct ZeigerProbe {
            std::shared_ptr<karte::Entitaet> ent;
            std::weak_ptr<const karte::Modell> alt;
            std::size_t ecken1 = 0;
            bool gleicheAdresse = false;
        };
        auto pr = std::make_shared<ZeigerProbe>();
        static const std::string kPfad = "models/tempo6/zeigerprobe.md3";
        const auto modellBauen = [](int dreiecke, bool imPuffer) {
            alignas(karte::Modell) static unsigned char zeigerPuffer[sizeof(karte::Modell)];
            karte::Modell* m = imPuffer ? new (zeigerPuffer) karte::Modell() : new karte::Modell();
            karte::ModellFlaeche f;
            f.shader = "textures/common/caulk";
            for (int d = 0; d < dreiecke; ++d) {
                const float x = 64.0F * static_cast<float>(d);
                for (const karte::Vektor3f& q : {karte::Vektor3f(x, 0, 0), karte::Vektor3f(x + 32, 0, 0), karte::Vektor3f(x, 32, 16)}) {
                    karte::ModellPunkt mp;
                    mp.ort = q;
                    f.indizes.push_back(static_cast<std::uint32_t>(f.punkte.size()));
                    f.punkte.push_back(mp);
                }
            }
            f.grenzen = karte::kastenAusMinMax(karte::Vektor3f(0, 0, 0), karte::Vektor3f(64.0F * static_cast<float>(dreiecke), 32, 16));
            m->grenzen = f.grenzen;
            m->flaechen.push_back(std::move(f));
            if (imPuffer) { return std::shared_ptr<const karte::Modell>(m, [](const karte::Modell* x) { x->~Modell(); }); }
            return std::shared_ptr<const karte::Modell>(m);
        };
        add(tu("TEMPO6 B23: Modell A und ein misc_model damit", [pr, modellBauen, anker] {
            ke::Editor& ed = ke::editor();
            std::shared_ptr<const karte::Modell> a = modellBauen(1, true);
            pr->alt = a;
            ke::kartenModellTestSetzen(kPfad, std::move(a));
            karte::Befehl undo(ed.karte.undo, "entityCreate -class misc_model");
            auto ent = ed.karte.neueEntitaet("misc_model", false);
            char o[96];
            std::snprintf(o, sizeof(o), "%g %g %g", static_cast<double>((*anker)[0]), static_cast<double>((*anker)[1]), static_cast<double>((*anker)[2] + 64.0F));
            ent->setzen("origin", o);
            ent->setzen("model", kPfad);
            ed.karte.entitaetEinfuegen(ent);
            pr->ent = ent;
            ++ed.sichtStand;
        }));
        add(pause(0.5));
        add(tu("TEMPO6 B23: Drahtgitter von A", [pr] {
            pr->ecken1 = ke::xyModellLinienEcken(pr->ent.get());
            diag::detail("TEMPO6 B23: gemerkte Ecken mit A " + std::to_string(pr->ecken1));
        }));
        add(tu("TEMPO6 B23: A vergessen, B an derselben Adresse", [pr, modellBauen] {
            ke::modellVergessen(kPfad);   // wie RefreshReferences fuer dieses Modell: die Ablage gibt A frei
            pr->gleicheAdresse = pr->alt.expired();   // nur dann darf B in denselben Speicher (sonst haelt noch jemand A)
            ke::kartenModellTestSetzen(kPfad, modellBauen(2, pr->gleicheAdresse));
            diag::detail(std::string("TEMPO6 B23: B ") + (pr->gleicheAdresse ? "an derselben Adresse wie A" : "an anderer Adresse (A noch gehalten)"));
        }));
        add(pause(0.5));
        add(pruefe("TEMPO6 B23: das Drahtgitter der 2D-Ansicht zeigt nach dem neuen Laden B, nicht das gemerkte von A", [pr] {
            const std::size_t ecken2 = ke::xyModellLinienEcken(pr->ent.get());
            diag::detail("TEMPO6 B23: gemerkte Ecken mit A " + std::to_string(pr->ecken1) + ", mit B " + std::to_string(ecken2) +
                         (pr->gleicheAdresse ? " (gleiche Adresse)" : " (andere Adresse)"));
            return pr->ecken1 == 3U && ecken2 == 6U;
        }));
        add(tu("TEMPO6 B23: Probe-Modell aus der Ablage", [] { ke::kartenModellTestSetzen(kPfad, nullptr); }));
    }
    add(zahlenMelden("am Ende"));
    if (const char* p = std::getenv("BHED_TEMPO5_PROBE"); p != nullptr && p[0] == '1') {
        add(pruefe("TEMPO5 Probe: nichts Ausgelassenes der Auswahl haette getroffen", [] {
            const karte::SzenenTestZahlen& a = karte::szenenTestZahlen();
            return a.uebersprungen > 0 && a.probeTreffer == 0;
        }));
        add(pruefe("TEMPO5 Probe: der 2D-Rest aus Grund und Auswahl gleich dem vollen Neubau", [] {
            const ke::tempo5::Zahlen& z = ke::tempo5::zahlen();
            return z.xyProbeVergleiche > 0 && z.xyProbeAbweichungen == 0;
        }));
        if (!ke::tempo6::vorher('b')) {
            add(pruefe("TEMPO6 Probe: Bilder mit Stufen aus dem Arbeitsfaden gleich denen aus dem Hauptfaden", [] {
                const ke::tempo6::Zahlen& z = ke::tempo6::zahlen();
                return z.bildlagerProbe > 0 && z.bildlagerProbeAbweichungen == 0;
            }));
        }
        if (!ke::tempo6::vorher('k')) {
            add(pruefe("TEMPO6 Probe: gemerkte Shader und Bilder der Kamera gleich neuem Suchen", [] {
                const ke::tempo6::Zahlen& z = ke::tempo6::zahlen();
                return z.kameraProbe > 0 && z.kameraProbeAbweichungen == 0;
            }));
        }
        if (teilGewaehlt("asset") && !ke::tempo6::vorher('f')) {
            add(pruefe("TEMPO6 Probe: die gemerkten Treffer des Asset-Browsers gleich einem neuen Filterlauf", [] {
                const ke::tempo6::Zahlen& z = ke::tempo6::zahlen();
                return z.assetFilterProbe > 0 && z.assetFilterAbweichungen == 0;
            }));
        }
    }
    add(tu("TEMPO5: Speicher am Ende", [] { leistung::speicher("TEMPO5 am Ende"); }));
    add(tu("TEMPO5: Ende, neue Karte", [] {
        ke::Editor& e = ke::editor();
        e.kameraE.msaa = karte::KameraEinstellungen().msaa;
        e.anzeige.msaa = ke::Anzeige().msaa;
        e.karte.undo.alsGespeichertMarkieren();
        ke::neueKarte();
        g_app->leftMode = 0;
    }));
    add(pause(0.3));
    return s;
}

}  // namespace tempo5
