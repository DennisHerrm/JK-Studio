// selbsttest_sofort.inc - ZUSTAND Punkt 0 (Testermeldung 18.11.2026): "yesterday i saved a new compile command pack in the build
// place but now i opened JK studio and its not there". Was der Nutzer im Karten-Editor anlegt, steht auf der Platte, sobald er es
// bestaetigt - nicht erst beim sauberen Beenden (BHED_EDITORTEST=sofortsichern, BHED_SOFORT=<lauf>; drei Laeufe mit EINEM
// Einstellungsordner, tools/testrunde.py sofort1 -> sofort2 -> sofort3).
//
//   1  Build > Customize...: ein Eintrag mit Sonderzeichen im Namen (Anfuehrungszeichen, &, <, >, Umlaute) und einem Befehl mit einem
//      Pfad mit Leerzeichen, OK. Die Datei des Build-Menues steht sofort im Einstellungsordner. Dann endet der Prozess HART (wie
//      Absturz oder Task-Manager: kein destroyApp).
//      Rot (bis ZUSTAND): das Build-Menue schrieb nur beimBeenden (wie NRC BuildMenu_Destroy) - die Datei fehlte, der Eintrag war weg.
//   2  Neustart: der Eintrag ist da, Name und Befehl Zeichen fuer Zeichen. Dann die Fehlerwege: eine Datei, die sich nicht lesen
//      laesst, bleibt als Kopie erhalten und wird gemeldet (bis ZUSTAND fiel der Leser still auf die Vorgabe zurueck, das naechste
//      Speichern ueberschrieb die Datei des Nutzers); schlaegt das Schreiben fehl, steht eine Meldung da und die alte Datei bleibt.
//      Zum Schluss ein zweiter Eintrag, eine Karte geoeffnet, und Windows meldet ab (WM_QUERYENDSESSION, WM_ENDSESSION, Prozessende
//      ohne Aufraeumen).
//      Rot (bis ZUSTAND): WM_ENDSESSION schrieb nichts - behaved.cfg (LastMap und alle Einstellungen der Sitzung) blieb, wie sie beim
//      Start war.
//   3  Neustart: beide Eintraege da, LastMap ist die Karte von Lauf 2. Aufraeumen.
// Eingebunden in selbsttest.cpp (nach den Gruppen des Karten-Editors: bauZeile, bauNamen aus stufe3).
namespace sofort {

namespace ke = karteneditor;

// UTF-8: Mein "Paket" <ae & oe> (mit Umlauten)
const char* const kName1 = "Mein \"Paket\" <\xc3\xa4 & \xc3\xb6>";
const char* const kBefehl1 = "[q3map2] -meta \"C:/Meine Karten/gro\xc3\x9f & klein/a b.map\" <-v>";
const char* const kName2 = "Zweites Paket";
constexpr std::size_t kVorgabe = 17;   // Eintraege der default_build_menu.xml (JA)

void melde(const std::string& z) { diag::detail("Knopftest: SOFORT " + z); }

std::string menueDatei() { return dateiInhalt(ke::bauMenueDateiPfad()); }

std::string karteProbe() { return karteTestPfad("sofort_probe.map"); }

int eintragMit(const std::string& name) {
    const auto& e = ke::editor().bauProjekt.eintraege;
    for (std::size_t i = 0; i < e.size(); ++i) {
        if (e[i].name == name) { return static_cast<int>(i); }
    }
    return -1;
}

// der Name so, wie er in der Datei steht (XMLStreamWriter maskiert & < > ")
std::string inXml(std::string s) {
    std::string o;
    for (const char c : s) {
        switch (c) {
        case '&': o += "&amp;"; break;
        case '<': o += "&lt;"; break;
        case '>': o += "&gt;"; break;
        case '"': o += "&quot;"; break;
        default: o += c; break;
        }
    }
    return o;
}

void editorAuf(std::vector<Schritt>& s) {
    s.push_back(tu("SOFORT: Spielordner, Modus Events", [] {
        if (g_app->gamePaths.empty()) { rescanGamePaths(); }
        g_app->leftMode = 0;
    }));
    s.push_back(pause(0.3));
    s.push_back(klick(tr(Str::ViewMapEditor), "###main"));
    s.push_back(pause(0.3));
    s.push_back(warteBis("SOFORT: Karten-Editor, Spieldaten geladen", [] {
        ke::spielPruefen();
        return g_app->leftMode == 3 && ke::aktiv() && ke::spielBereit();
    }, 20000));
    s.push_back(tu("SOFORT: Build-Menue des Spiels", [] {
        karteDialogeZu();
        ke::bauMenueSicherstellen();
    }));
    s.push_back(pause(0.3));
}

// Build > Customize..., ein neuer Eintrag am Ende (Doppelklick auf "+"), dazu ein Befehl; OK
void eintragAnlegen(std::vector<Schritt>& s, const std::string& name, const std::string& befehl) {
    s.push_back(tu("SOFORT: Customize... (BuildMenuCustomize)", [] { (void)ke::ausfuehren("BuildMenuCustomize"); }));
    s.push_back(pause(0.4));
    s.push_back(radAn("SOFORT: Liste nach unten rollen", stufe3::bauZeile(1, 8), -8.0F));
    s.push_back(pause(0.2));
    s.push_back(klickAn("SOFORT: \"+\" doppelt", [] { return ke::bauDialogZeile(1, static_cast<int>(ke::editor().bauProjekt.eintraege.size())); }, 0, true));
    s.push_back(pause(0.2));
    s.push_back(tippe(name));
    s.push_back(taste(ImGuiKey_Enter, "Enter"));
    s.push_back(pause(0.2));
    if (!befehl.empty()) {
        s.push_back(klickAn("SOFORT: \"+\" der Befehle doppelt", stufe3::bauZeile(2, 0), 0, true));
        s.push_back(pause(0.2));
        s.push_back(tippe(befehl));
        s.push_back(taste(ImGuiKey_Enter, "Enter"));
        s.push_back(pause(0.2));
    }
    s.push_back(klick(ke::trK(Str::KePrefOk), "###kartebaumenue"));
    s.push_back(pause(0.3));
}

// Warten in echter Zeit (die Pausen der Laeufe zaehlen Bilder; das Zwischensichern der Einstellungen zaehlt Sekunden)
Schritt warteEcht(const std::string& was, double sekunden) {
    auto ab = std::make_shared<std::chrono::steady_clock::time_point>();
    return Schritt{was, [=](int b) {
                       if (b == 0) { *ab = std::chrono::steady_clock::now(); }
                       return std::chrono::duration<double>(std::chrono::steady_clock::now() - *ab).count() >= sekunden;
                   }};
}

// Der Lauf endet ohne destroyApp: die Zusammenfassung von Hand (endeSchritte kommt nicht mehr dran), dann der Prozess.
Schritt endeOhneAufraeumen(bool abmelden) {
    return tu(abmelden ? "SOFORT: Windows meldet ab (WM_QUERYENDSESSION, WM_ENDSESSION), der Prozess endet ohne Aufraeumen"
                       : "SOFORT: der Prozess endet hart (wie Absturz oder Task-Manager), ohne Aufraeumen",
              [abmelden] {
                  if (std::string befund; !render::grafikBefund(befund)) {
                      ++g_fehler;
                      diag::detail("Knopftest FEHLER: " + befund);
                  }
                  char z[120];
                  std::snprintf(z, sizeof(z), "Knopftest fertig: %d OK, %d FEHLER", g_ok, g_fehler);
                  diag::detail(z);
                  if (abmelden) { render::abmeldenSpielen(); }   // kehrt nicht zurueck
                  std::_Exit(0);
              });
}

// --- Lauf 1 ------------------------------------------------------------------------------------------------------------------------
std::vector<Schritt> lauf1() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    editorAuf(s);
    add(tu("SOFORT 1: eigene build_menu.xml weg, Build-Menue frisch (default_build_menu.xml)", [] {
        ke::Editor& e = ke::editor();
        std::error_code ec;
        std::filesystem::remove(std::filesystem::path(ke::bauMenueDateiPfad()), ec);
        g_app->settings.karte.erase("BuildMenu");
        e.bauProjektFuer = -2;
        e.bauGeaendert = false;
        ke::bauMenueSicherstellen();
    }));
    add(pause(0.3));
    add(pruefe("SOFORT 1: Ausgangslage - die Vorgabe (17 Eintraege), keine eigene build_menu.xml im Einstellungsordner", [] {
        std::error_code ec;
        melde("1 Datei " + ke::bauMenueDateiPfad());
        return stufe3::bauNamen().size() == kVorgabe && !std::filesystem::exists(std::filesystem::path(ke::bauMenueDateiPfad()), ec);
    }));
    eintragAnlegen(s, kName1, kBefehl1);
    add(pruefe("SOFORT 1: OK - der Dialog ist zu, der Eintrag mit Sonderzeichen steht im Build-Menue, sein Befehl dazu", [] {
        const int i = eintragMit(kName1);
        const auto& e = ke::editor().bauProjekt.eintraege;
        melde("1 nach OK: " + std::to_string(e.size()) + " Eintraege, letzter \"" + (e.empty() ? std::string() : e.back().name) + "\"");
        return !ke::bauDialogStand().offen && e.size() == kVorgabe + 1 && i == static_cast<int>(kVorgabe) &&
               e[static_cast<std::size_t>(i)].befehle == std::vector<std::string>{kBefehl1};
    }));
    add(pruefe("SOFORT 1: nach OK steht die Datei des Build-Menues SOFORT im Einstellungsordner, mit dem neuen Eintrag (nicht erst beim Beenden)", [] {
        const std::string t = menueDatei();
        const bool da = t.find("<build name=\"" + inXml(kName1) + "\">") != std::string::npos && t.find(inXml(kBefehl1)) != std::string::npos;
        melde(std::string("1 Datei nach OK: ") + std::to_string(t.size()) + " Bytes, Eintrag " + (da ? "da" : "FEHLT") + ", ungespeichert (g_build_changed) " +
              (ke::editor().bauGeaendert ? "ja" : "nein"));
        return da && !ke::editor().bauGeaendert;
    }));
    add(pruefe("SOFORT 1: neben der Datei bleibt keine halbe (.tmp)", [] {
        std::error_code ec;
        return !std::filesystem::exists(std::filesystem::path(ke::bauMenueDateiPfad() + ".tmp"), ec);
    }));
    // --- die behaved.cfg: eine Einstellung der Sitzung steht auf der Platte, bevor das Programm endet ---
    add(tu("SOFORT 1: eine eigene Taste fuer BuildMenuCustomize (wie Edit > Shortcuts): Ctrl+Alt+F11", [] {
        const std::vector<std::string> m = ke::editor().belegung.laden({{"BuildMenuCustomize", "Ctrl+Alt+F11"}});
        ke::einstellungenSpeichern();   // wie der Dialog: die Belegung in die Einstellungen (karteTasten) - auf die Platte kam sie erst beim Beenden
        const auto t = g_app->settings.karteTasten.find("BuildMenuCustomize");
        melde("1 Taste gesetzt: \"" + (t != g_app->settings.karteTasten.end() ? t->second : std::string("-")) + "\", Meldungen " + std::to_string(m.size()));
    }));
    add(warteEcht("SOFORT 1: vier Sekunden Ruhe (keine Maustaste, kein Feld aktiv)", 4.0));
    add(pruefe("SOFORT 1: die behaved.cfg auf der Platte kennt die neue Taste schon, waehrend das Programm laeuft (nicht erst beim Beenden)", [] {
        const std::string cfg = dateiInhalt(g_app->settingsFile);
        const bool taste = cfg.find("BuildMenuCustomize=Ctrl+Alt+F11") != std::string::npos;
        melde(std::string("1 behaved.cfg ") + std::to_string(cfg.size()) + " Bytes, Taste " + (taste ? "da" : "FEHLT") + ", legalExit=" +
              (cfg.find("legalExit=0") != std::string::npos ? "0" : cfg.find("legalExit=1") != std::string::npos ? "1" : "?"));
        return taste;
    }));
    add(pruefe("SOFORT 1: behaved.cfg.vorher daneben ist der Stand vom Start dieser Sitzung (ohne die neue Taste)", [] {
        const std::string vorher = dateiInhalt(g_app->settingsFile + ".vorher");
        melde("1 behaved.cfg.vorher " + std::to_string(vorher.size()) + " Bytes");
        return vorher.size() > 100U && vorher.find("Ctrl+Alt+F11") == std::string::npos && vorher.rfind("# behaved", 0) == 0;
    }));
    add(endeOhneAufraeumen(false));
    return s;
}

// --- Lauf 2 ------------------------------------------------------------------------------------------------------------------------
struct Stand2 {
    std::string kaputt;          // Inhalt der unlesbaren Datei
    std::string vorFehler;       // Datei vor dem gescheiterten Schreiben
    bool meldungUnlesbar = false;
    std::string meldungText;
    std::size_t eintraegeNachUnlesbar = 0;
    std::string kopie;           // Pfad der Kopie
    bool kopieGleich = false;
    bool originalWeg = false;
};

std::vector<Schritt> lauf2() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<Stand2>();
    auto gut = std::make_shared<std::string>();   // die gute Datei aus Lauf 1
    add(pruefe("SOFORT 2: nach dem harten Ende von Lauf 1 hat der Start die Einstellungen der Sitzung gelesen - die eigene Taste und den Namen des Build-Menues", [] {
        const auto t = g_app->settings.karteTasten.find("BuildMenuCustomize");
        const auto k = g_app->settings.karte.find("BuildMenu");
        const std::string taste = t != g_app->settings.karteTasten.end() ? t->second : std::string("-");
        const std::string menue = k != g_app->settings.karte.end() ? k->second : std::string("-");
        melde("2 aus der behaved.cfg: Taste BuildMenuCustomize \"" + taste + "\", BuildMenu \"" + menue + "\"");
        return taste == "Ctrl+Alt+F11" && menue == "build_menu.xml";
    }));
    editorAuf(s);
    add(pruefe("SOFORT 2: nach dem harten Ende von Lauf 1 ist der Eintrag beim naechsten Start da - Name und Befehl Zeichen fuer Zeichen", [gut] {
        const int i = eintragMit(kName1);
        const auto& e = ke::editor().bauProjekt.eintraege;
        *gut = menueDatei();
        melde("2 nach dem Neustart: " + std::to_string(e.size()) + " Eintraege, Datei " + std::to_string(gut->size()) + " Bytes, Eintrag " +
              (i >= 0 ? "da" : "FEHLT"));
        return e.size() == kVorgabe + 1 && i == static_cast<int>(kVorgabe) && e[static_cast<std::size_t>(i)].befehle == std::vector<std::string>{kBefehl1};
    }));
    // --- eine Datei, die sich nicht lesen laesst ---
    add(tu("SOFORT 2: die build_menu.xml des Nutzers ist kaputt (abgeschnitten, mitten im Eintrag); Build-Menue neu lesen wie beim Start", [st, gut] {
        ke::Editor& e = ke::editor();
        st->kaputt = gut->substr(0, gut->size() > 60 ? gut->size() - 40 : gut->size() / 2);
        std::ofstream f(std::filesystem::path(ke::bauMenueDateiPfad()), std::ios::binary | std::ios::trunc);
        f.write(st->kaputt.data(), static_cast<std::streamsize>(st->kaputt.size()));
        f.close();
        e.meldung.offen = false;
        e.bauProjektFuer = -2;   // wie ein Neustart: BuildMenu_Construct
        e.bauGeaendert = false;
        ke::bauMenueSicherstellen();
    }));
    add(pause(0.3));
    add(tu("SOFORT 2: Stand nach dem Lesen der kaputten Datei", [st] {
        ke::Editor& e = ke::editor();
        st->meldungUnlesbar = e.meldung.offen;
        st->meldungText = e.meldung.text;
        st->eintraegeNachUnlesbar = e.bauProjekt.eintraege.size();
        std::error_code ec;
        const std::string pfad = ke::bauMenueDateiPfad();
        st->originalWeg = !std::filesystem::exists(std::filesystem::path(pfad), ec);
        for (const char* endung : {".bak", ".bak2", ".bak3"}) {
            if (std::filesystem::exists(std::filesystem::path(pfad + endung), ec)) {
                st->kopie = pfad + endung;
                st->kopieGleich = dateiInhalt(st->kopie) == st->kaputt;
                break;
            }
        }
        melde("2 unlesbar: Meldung " + std::string(st->meldungUnlesbar ? "offen" : "KEINE") + " \"" + st->meldungText.substr(0, 200) + "\", " +
              std::to_string(st->eintraegeNachUnlesbar) + " Eintraege, Kopie " + (st->kopie.empty() ? std::string("KEINE") : st->kopie) +
              (st->kopieGleich ? " (gleich)" : " (anders)") + ", Original " + (st->originalWeg ? "beiseite" : "liegt noch da"));
        e.meldung.offen = false;
    }));
    add(pruefe("SOFORT 2: eine unlesbare build_menu.xml wird gemeldet (Meldungsfenster nennt die Datei), geladen ist die Vorgabe ohne Reste", [st] {
        return st->meldungUnlesbar && st->meldungText.find("build_menu.xml") != std::string::npos && st->eintraegeNachUnlesbar == kVorgabe;
    }));
    add(pruefe("SOFORT 2: die unlesbare Datei des Nutzers bleibt als Kopie daneben erhalten, Byte fuer Byte", [st] { return !st->kopie.empty() && st->kopieGleich; }));
    eintragAnlegen(s, "Nach dem Schaden", "");
    add(pruefe("SOFORT 2: das naechste Speichern schreibt eine neue Datei - die Kopie der unlesbaren bleibt, wie sie war", [st] {
        const std::string t = menueDatei();
        const bool neu = t.find("<build name=\"Nach dem Schaden\">") != std::string::npos;
        const bool kopie = !st->kopie.empty() && dateiInhalt(st->kopie) == st->kaputt;
        melde(std::string("2 nach dem Speichern: neue Datei ") + (neu ? "da" : "FEHLT") + ", Kopie " + (kopie ? "unveraendert" : "VERAENDERT oder weg"));
        return neu && kopie;
    }));
    // --- die gute Datei zurueck, dann ein Schreibfehler ---
    add(tu("SOFORT 2: die Datei aus Lauf 1 zurueck, Kopien weg, neu lesen", [gut] {
        ke::Editor& e = ke::editor();
        std::error_code ec;
        const std::string pfad = ke::bauMenueDateiPfad();
        for (const char* endung : {".bak", ".bak2", ".bak3"}) { std::filesystem::remove(std::filesystem::path(pfad + endung), ec); }
        std::ofstream f(std::filesystem::path(pfad), std::ios::binary | std::ios::trunc);
        f.write(gut->data(), static_cast<std::streamsize>(gut->size()));
        f.close();
        e.meldung.offen = false;
        e.bauProjektFuer = -2;
        e.bauGeaendert = false;
        ke::bauMenueSicherstellen();
    }));
    add(pause(0.3));
    add(pruefe("SOFORT 2: die gute Datei liest sich ohne Meldung", [] { return !ke::editor().meldung.offen && eintragMit(kName1) == static_cast<int>(kVorgabe); }));
    // ein anderes Programm haelt die Datei offen (fopen teilt Lesen und Schreiben, nicht das Ersetzen): das Schreiben scheitert
    auto sperre = std::make_shared<std::ifstream>();
    add(tu("SOFORT 2: die build_menu.xml ist von einem anderen Programm geoeffnet - das naechste Schreiben scheitert", [st, sperre] {
        st->vorFehler = menueDatei();
        sperre->open(std::filesystem::path(ke::bauMenueDateiPfad()), std::ios::binary);
    }));
    eintragAnlegen(s, "Geht nicht", "");
    add(pruefe("SOFORT 2: scheitert das Schreiben, steht eine Meldung da (sie nennt die Datei), die alte Datei ist unveraendert und das Menue gilt weiter als ungespeichert", [st, sperre] {
        ke::Editor& e = ke::editor();
        const bool meldung = e.meldung.offen && e.meldung.text.find("build_menu.xml") != std::string::npos;
        const bool gehalten = sperre->is_open();
        sperre->close();
        const bool alt = menueDatei() == st->vorFehler;
        melde(std::string("2 Schreibfehler: Meldung ") + (e.meldung.offen ? "offen" : "KEINE") + " \"" + e.meldung.text.substr(0, 200) + "\", alte Datei " +
              (alt ? "unveraendert" : "VERAENDERT") + ", ungespeichert " + (e.bauGeaendert ? "ja" : "nein") + ", Sperre " + (gehalten ? "gehalten" : "NICHT gehalten"));
        e.meldung.offen = false;
        return gehalten && meldung && alt && e.bauGeaendert;
    }));
    add(tu("SOFORT 2: \"Geht nicht\" wieder weg (Datei aus Lauf 1 neu lesen)", [] {
        ke::Editor& e = ke::editor();
        e.bauProjektFuer = -2;
        e.bauGeaendert = false;
        ke::bauMenueSicherstellen();
    }));
    add(pause(0.3));
    // --- die behaved.cfg laesst sich nicht schreiben: einmal gemeldet, die alte Datei bleibt, das Ende der Sitzung holt es nach ---
    auto cfgSperre = std::make_shared<std::ifstream>();
    auto statusVorher = std::make_shared<std::size_t>(0);
    add(tu("SOFORT 2: die behaved.cfg ist von einem anderen Programm geoeffnet; die Taste von BuildMenuCustomize wird Ctrl+Alt+F12", [cfgSperre, statusVorher] {
        cfgSperre->open(::bhed::utf8Pfad(g_app->settingsFile), std::ios::binary);
        *statusVorher = g_app->statusLines.size();
        (void)ke::editor().belegung.laden({{"BuildMenuCustomize", "Ctrl+Alt+F12"}});
        ke::einstellungenSpeichern();
    }));
    add(warteEcht("SOFORT 2: fuenf Sekunden Ruhe (zwei Pruefungen des Zwischensicherns)", 5.0));
    add(pruefe("SOFORT 2: laesst sich die behaved.cfg nicht schreiben, steht das EINMAL in der Statuszeile (nicht alle 2 Sekunden); die Datei auf der Platte bleibt die alte", [cfgSperre, statusVorher] {
        std::size_t gemeldet = 0;
        for (std::size_t i = *statusVorher; i < g_app->statusLines.size(); ++i) { gemeldet += g_app->statusLines[i].find("behaved.cfg") != std::string::npos ? 1U : 0U; }
        const bool gehalten = cfgSperre->is_open();
        cfgSperre->close();
        const std::string cfg = dateiInhalt(g_app->settingsFile);
        const bool alt = cfg.find("BuildMenuCustomize=Ctrl+Alt+F11") != std::string::npos && cfg.find("Ctrl+Alt+F12") == std::string::npos;
        melde("2 behaved.cfg gesperrt: " + std::to_string(gemeldet) + " Meldung(en) in der Statuszeile, Datei " + (alt ? "die alte" : "GEAENDERT") + ", Sperre " +
              (gehalten ? "gehalten" : "NICHT gehalten"));
        return gehalten && gemeldet == 1U && alt;
    }));
    // --- zweiter Eintrag, eine Karte, Windows meldet ab ---
    eintragAnlegen(s, kName2, "");
    add(tu("SOFORT 2: eine Karte schreiben und oeffnen (LastMap)", [] {
        const std::string pfad = karteProbe();
        std::ofstream f(std::filesystem::path(pfad), std::ios::binary | std::ios::trunc);
        f << "// entity 0\n{\n\"classname\" \"worldspawn\"\n}\n";
        f.close();
        (void)ke::karteOeffnen(pfad);
    }));
    add(pause(0.5));
    add(pruefe("SOFORT 2: beide Eintraege im Menue und in der Datei, die Karte ist offen", [] {
        const std::string t = menueDatei();
        melde("2 vor dem Abmelden: Karte " + ke::editor().name);
        return eintragMit(kName1) >= 0 && eintragMit(kName2) >= 0 && t.find("<build name=\"" + std::string(kName2) + "\">") != std::string::npos &&
               ke::editor().name.find("sofort_probe.map") != std::string::npos;
    }));
    add(endeOhneAufraeumen(true));
    return s;
}

// --- Lauf 3 ------------------------------------------------------------------------------------------------------------------------
std::vector<Schritt> lauf3() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto letzte = std::make_shared<std::string>();
    add(tu("SOFORT 3: LastMap aus der behaved.cfg, wie der Start sie gelesen hat", [letzte] {
        const auto it = g_app->settings.karte.find("LastMap");
        *letzte = it != g_app->settings.karte.end() ? it->second : std::string();
        melde("3 LastMap \"" + *letzte + "\"");
    }));
    add(pruefe("SOFORT 3: Windows hat in Lauf 2 abgemeldet - die behaved.cfg ist trotzdem geschrieben (LastMap ist die Karte von Lauf 2)",
               [letzte] { return letzte->find("sofort_probe.map") != std::string::npos; }));
    add(pruefe("SOFORT 3: was das Zwischensichern in Lauf 2 nicht schreiben konnte (Datei gesperrt), hat das Ende der Sitzung nachgeholt - die Taste ist Ctrl+Alt+F12", [] {
        const auto t = g_app->settings.karteTasten.find("BuildMenuCustomize");
        melde("3 Taste BuildMenuCustomize \"" + (t != g_app->settings.karteTasten.end() ? t->second : std::string("-")) + "\"");
        return t != g_app->settings.karteTasten.end() && t->second == "Ctrl+Alt+F12";
    }));
    editorAuf(s);
    add(pruefe("SOFORT 3: beide Eintraege des Build-Menues sind nach dem Abmelden da", [] {
        melde("3 Eintraege " + std::to_string(ke::editor().bauProjekt.eintraege.size()));
        return eintragMit(kName1) >= 0 && eintragMit(kName2) >= 0 && ke::editor().bauProjekt.eintraege.size() == kVorgabe + 2;
    }));
    add(tu("SOFORT 3: aufraeumen - build_menu.xml weg, Vorgabe neu, keine Karte", [] {
        ke::Editor& e = ke::editor();
        karteDialogeZu();
        std::error_code ec;
        std::filesystem::remove(std::filesystem::path(ke::bauMenueDateiPfad()), ec);
        std::filesystem::remove(std::filesystem::path(karteProbe()), ec);
        g_app->settings.karte.erase("BuildMenu");
        g_app->settings.karte.erase("LastMap");
        e.belegung.zuruecksetzen("BuildMenuCustomize");
        ke::einstellungenSpeichern();
        e.letzteKarte.clear();
        e.name = "unnamed.map";
        e.bauProjektFuer = -2;
        e.bauGeaendert = false;
        ke::bauMenueSicherstellen();
    }));
    add(tu("SOFORT 3: zurueck zu Events", [] { g_app->leftMode = 0; }));
    add(pause(0.3));
    return s;
}

std::vector<Schritt> schritte() {
    const char* w = std::getenv("BHED_SOFORT");
    const std::string lauf = w != nullptr ? w : "1";
    if (lauf == "2") { return lauf2(); }
    if (lauf == "3") { return lauf3(); }
    return lauf1();
}

}  // namespace sofort
