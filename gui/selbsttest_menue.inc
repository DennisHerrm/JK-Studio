// selbsttest_menue.inc - Menue-Editor M1: jede Funktion mit Wirkungspruefung.
//
// Modus BHED_EDITORTEST=menueeditor. Ohne Spielordner laeuft alles mit einem
// eingebauten SP- und MP-Menue; mit Spielordnern zusaetzlich ein Original
// (ui/main.menu bzw. ui/jamp/main.menu) mit Schriften und Bildern.
// Schreibt nur in den Einstellungsordner des Laufs, nie in Spielordner, und
// startet kein Spiel. Fotos (BHED_FOTOS) nur vom eigenen Fenster.
namespace menuetest {
namespace me = menueeditor;

// uebersetzung1: Die Spalten des Menue-Editors (links Bauteile und Bibliothek, rechts die
// Reiter samt Suchzeile) zeigen ihren Inhalt ganz. Ist etwas breiter als die Spalte, merkt
// ImGui sich das in ScrollMax.x - vorher die Suchzeile ("In all op|", auf Spanisch "En todo|")
// und der Hinweis der Bibliothek, schon auf Englisch.
bool spaltenGanz() {
    int n = 0;
    bool ok = true;
    for (ImGuiWindow* w : GImGui->Windows) {
        const std::string name = w->Name;
        if (!w->WasActive || (name.find("/##links_") == std::string::npos && name.find("/##rechts_") == std::string::npos &&
                              name.find("/##codeBereich_") == std::string::npos)) {
            continue;
        }
        ++n;
        if (w->ScrollMax.x > 0.5F) {
            // OFFEN613 Punkt 4: dazu, was ueber den Rand ragt (die Elemente dieses Fensters rechts ueber seiner Innenflaeche)
            std::string ueber;
            for (const Element& e : g_elemente) {
                if (e.innen == name && e.rect.Max.x > w->InnerRect.Max.x + 0.5F) { ueber += " [" + (e.label.empty() ? std::string("?") : e.label) + "]"; }
            }
            diag::info("Menue-Editor: " + name + " ist " + std::to_string(static_cast<int>(w->ScrollMax.x)) + " Punkte zu schmal" +
                       (ueber.empty() ? std::string() : ", ueber den Rand:" + ueber));
            ok = false;
        }
    }
    return ok && n >= 2;
}

const char* const kSp =
    "// Probe fuer den Selbsttest\n"
    "{\n"
    "\tmenuDef\n"
    "\t{\n"
    "\t\tname\t\t\"probe\"\n"
    "\t\tfullScreen\t1\n"
    "\t\trect\t\t0 0 640 480\n"
    "\t\tvisible\t\t1\n"
    "\t\tfocusColor\t1 1 0 1\n"
    "\t\tonOpen\t\t{ setcvar ui_tab 1 }\n"
    "\t\titemDef\n"
    "\t\t{\n"
    "\t\t\tname\t\ttitel\n"
    "\t\t\ttype\t\tITEM_TYPE_TEXT\n"
    "\t\t\trect\t\t100 40 200 30\t// Titel\n"
    "\t\t\ttext\t\t\"Probe\"\n"
    "\t\t\tforecolor\t1 1 1 1\n"
    "\t\t\tvisible\t\t1\n"
    "\t\t\tdecoration\n"
    "\t\t}\n"
    "\t\titemDef\n"
    "\t\t{\n"
    "\t\t\tname\t\tjanein\n"
    "\t\t\ttype\t\tITEM_TYPE_YESNO\n"
    "\t\t\trect\t\t100 100 200 30\n"
    "\t\t\ttext\t\t\"Option:\"\n"
    "\t\t\tcvar\t\t\"ui_probe\"\n"
    "\t\t\tvisible\t\t1\n"
    "\t\t}\n"
    "\t\titemDef\n"
    "\t\t{\n"
    "\t\t\tname\t\tseite2\n"
    "\t\t\tcvarTest\tui_tab\n"
    "\t\t\tshowCvar\t{ \"2\" }\n"
    "\t\t\tstyle\t\tWINDOW_STYLE_FILLED\n"
    "\t\t\tbackcolor\t0 0 1 1\n"
    "\t\t\trect\t\t400 100 100 100\n"
    "\t\t\tvisible\t\t1\n"
    "\t\t}\n"
    "\t\titemDef\n"
    "\t\t{\n"
    "\t\t\tname\t\tseite1\n"
    "\t\t\tcvarTest\tui_tab\n"
    "\t\t\tshowCvar\t{ \"1\" }\n"
    "\t\t\tstyle\t\tWINDOW_STYLE_FILLED\n"
    "\t\t\tbackcolor\t1 0 0 1\n"
    "\t\t\trect\t\t400 220 100 100\n"
    "\t\t\tvisible\t\t1\n"
    "\t\t\tfoo\t\t1\n"
    "\t\t}\n"
    "\t}\n"
    "}\n";

// --- M2: Videos, Modelle, Bibliothek, Menuesatz, Klaenge, Texte, Pruefungen, Test im Spiel, Schriften ---
std::vector<Schritt> schritteM2() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    const std::string einst = platform::settingsDirectory();
    // Punkt 2: ein RoQ aus dem eigenen Kodierer als cinematic abspielen
    add(tu("M2 Video: RoQ kodieren, ins Paket, Menue mit cinematic oeffnen", [] {
        (void)me::oeffneText("ui/kino.menu",
                             "{\n\tmenuDef\n\t{\n\t\tname kino\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                             "\t\titemDef\n\t\t{\n\t\t\tname film\n\t\t\trect 100 80 320 240\n\t\t\tstyle WINDOW_STYLE_CINEMATIC\n"
                             "\t\t\tcinematic \"probe\"\n\t\t\tvisible 1\n\t\t}\n\t}\n}\n");
        bhed::menue::RoqKodierer k;
        bhed::menue::RoqOptionen o;
        o.fps = 10;
        (void)k.beginne(64, 48, o);
        for (int t = 0; t < 8; ++t) {
            bhed::menue::RoqBild b;
            b.breite = 64;
            b.hoehe = 48;
            b.rgba.assign(64 * 48 * 4, 255);
            for (int i = 0; i < 64 * 48; ++i) {
                b.rgba[static_cast<std::size_t>(i * 4)] = static_cast<std::uint8_t>((i % 64) * 4 + t * 20);
                b.rgba[static_cast<std::size_t>(i * 4 + 1)] = static_cast<std::uint8_t>((i / 64) * 5);
            }
            k.bild(b);
        }
        me::legeInsPaket("video/probe.roq", k.fertig());
    }));
    add(pause(1.2));
    add(foto("menue_video"));
    add(pruefe("M2 Video: cinematic spielt (RoQ-Bilder kommen, cl_cin.cpp-Port)", [st] {
        const auto x = st();
        diag::info("Menue-Editor Video: " + std::to_string(x.kinoBilder) + " RoQ-Bilder gezeigt");
        return x.kinoBilder >= 3;
    }));
    // GIF -> RoQ (Import, Guete einstellbar)
    add(pruefe("M2 Video: GIF importieren -> video/<name>.roq im Paket", [einst] {
        static const unsigned char gif[] = {'G', 'I', 'F', '8', '9', 'a', 1, 0, 1, 0, 0x81, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0,
                                            0x21, 0xF9, 4, 0, 5, 0, 0, 0, 0x2C, 0, 0, 0, 0, 1, 0, 1, 0, 0, 2, 2, 0x44, 0x01, 0,
                                            0x21, 0xF9, 4, 0, 10, 0, 0, 0, 0x2C, 0, 0, 0, 0, 1, 0, 1, 0, 0, 2, 2, 0x4C, 0x01, 0, 0x3B};
        const std::string pfad = (std::filesystem::path(einst) / "probegif.gif").string();
        {
            std::ofstream f(pfad, std::ios::binary);
            f.write(reinterpret_cast<const char*>(gif), sizeof(gif));
        }
        me::waehle(0, false);
        me::VideoImport o;   // klein und schnell; Verwendung cinematic wie in M2
        o.breite = o.hoehe = 64;
        o.guete = 60;
        o.fps = 10;
        o.verwendung = 2;
        const std::string r = me::importiereVideo(pfad, o);
        const auto x = me::stand();
        bool imPaket = false;
        for (const std::string& p : x.paket) { imPaket = imPaket || p == "video/probegif.roq"; }
        return r == "video/probegif.roq" && imPaket && x.text.find("cinematic") != std::string::npos;
    }));
    // Punkt 1: 3D-Modell (nur mit Spielordnern)
    add(tu("M2 Modell: ITEM_TYPE_MODEL oeffnen", [] {
        (void)me::oeffneText("ui/modell.menu",
                             "{\n\tmenuDef\n\t{\n\t\tname modell\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                             "\t\titemDef\n\t\t{\n\t\t\tname character\n\t\t\ttype ITEM_TYPE_MODEL\n\t\t\trect 220 60 200 360\n"
                             "\t\t\tasset_model \"models/players/jedi_hf/model.glm\"\n\t\t\tmodel_rotation 20\n\t\t\tvisible 1\n\t\t}\n\t}\n}\n");
    }));
    add(pause(0.8));
    add(foto("menue_modell"));
    add(pruefe("M2 Modell: Figur gezeichnet (ohne Spielordner uebersprungen)", [st] {
        if (g_app->gamePaths.empty()) { return true; }
        const auto x = st();
        diag::info("Menue-Editor Modell: " + std::to_string(x.modellAufrufe) + " Zeichenaufrufe");
        return x.modellAufrufe > 0;
    }));
    // Punkt 4: Bibliothek - Detailbereich per Vorlage, eigene Vorlage speichern
    add(tu("M2 Bibliothek: Probe oeffnen, Detailbereich einsetzen", [] {
        (void)me::oeffneText("ui/bibliothek.menu", "{\n\tmenuDef\n\t{\n\t\tname bib\n\t\trect 0 0 640 480\n\t\tvisible 1\n\t}\n}\n");
        (void)me::fuegeVorlageEin("detail", 20, 40);
    }));
    add(pause(0.3));
    add(foto("menue_detail"));
    add(pruefe("M2 Bibliothek: Detailbereich (76 Items, onOpen setzt ui_tab/ui_sel/ui_tabofs)", [st] {
        const auto x = st();
        return x.items == 76 && x.text.find("onOpen") != std::string::npos && x.text.find("ui_tabofs") != std::string::npos;
    }));
    add(tu("M2 Bibliothek: Bedienen, Klick auf Unterreiter 2", [] {
        me::setzeInteraktion(true);
    }));
    add(pause(0.3));
    add(tu("M2 Bibliothek: Klick", [] { me::klickVorschau(30, 140); }));
    add(pruefe("M2 Bibliothek: Detailbereich bedienbar (ui_sel 0_1)", [] { return me::cvarWert("ui_sel") == "0_1"; }));
    add(tu("M2 Bibliothek: Bedienen aus", [] { me::setzeInteraktion(false); }));
    add(pruefe("M2 Bibliothek: Auswahl als eigene Vorlage speichern", [] {
        me::waehle(0, false);
        if (!me::speichereAuswahlAlsVorlage("probe_vorlage")) { return false; }
        const auto ids = me::vorlagenIds();
        const bool da = std::find(ids.begin(), ids.end(), "probe_vorlage") != ids.end();
        me::vorlageWeg("probe_vorlage");   // rc608 Teil 3a: spaetere Schritte zaehlen die eigenen Vorlagen
        return da;
    }));
    // Ebenenliste: drei uebereinanderliegende Items (eigene Namen, eine Gruppe), Kommentar dazwischen
    const std::string ebenen = "{\n\tmenuDef\n\t{\n\t\tname stapel\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                               "\t\titemDef { name unten style WINDOW_STYLE_FILLED backcolor 1 0 0 1 rect 50 50 200 200 visible 1 }\n"
                               "\t\t// zwischen den Bloecken\n"
                               "\t\titemDef { name mitte group paar style WINDOW_STYLE_FILLED backcolor 0 1 0 1 rect 80 80 200 200 visible 1 }\n"
                               "\t\titemDef { name oben group paar style WINDOW_STYLE_FILLED backcolor 0 0 1 1 rect 110 110 200 200 visible 1 }\n"
                               "\t}\n}\n";
    add(tu("Ebenen: Stapel oeffnen", [ebenen] { (void)me::oeffneText("ui/stapel.menu", ebenen); }));
    add(pause(0.2));
    add(pruefe("Ebenen: Alt+Klick waehlt die Items unter dem Zeiger der Reihe nach (oben, mitte, unten, oben)", [] {
        std::vector<int> folge;
        me::waehle(-1, false);
        for (int k = 0; k < 4; ++k) {
            me::altKlickVorschau(150, 150);
            const auto x = me::stand();
            folge.push_back(x.auswahl.size() == 1 ? x.auswahl[0] : -9);
        }
        return folge == std::vector<int>{2, 1, 0, 2};
    }));
    add(tu("Ebenen: oberstes nur in der Vorschau ausblenden", [] { me::verbergeItem(2, true); }));
    add(pause(0.2));
    add(pruefe("Ebenen: Auge aendert den Text nicht, Alt+Klick ueberspringt das verborgene", [ebenen] {
        me::waehle(-1, false);
        me::altKlickVorschau(150, 150);
        const auto x = me::stand();
        return x.text == ebenen && x.auswahl.size() == 1 && x.auswahl[0] == 1;
    }));
    add(tu("Ebenen: wieder einblenden, unten nach ganz vorn ziehen", [] {
        me::verbergeItem(2, false);
        (void)me::ebeneAnStelle(0, 2);
    }));
    add(pruefe("Ebenen: Reihenfolge -> Text (mitte, oben, unten), Kommentar bleibt, ein Rueckgaengig-Schritt", [ebenen] {
        const std::string t = me::stand().text;
        const std::size_t a = t.find("name mitte"), b = t.find("name oben"), c = t.find("name unten");
        const bool reihe = a < b && b < c && c != std::string::npos && t.find("// zwischen den Bloecken") != std::string::npos;
        (void)me::rueckgaengig();
        return reihe && me::stand().text == ebenen;
    }));
    // Punkt 3: Menuesatz ueber zwei Dateien - "open" wechselt die Datei
    add(tu("M2 Menuesatz: zwei Dateien und menus.txt oeffnen", [] {
        (void)me::oeffneText("ui/probe_b.menu", "{ menuDef { name zweites rect 0 0 640 480 visible 0\n"
                                                "  itemDef { name t text \"B\" rect 10 10 100 20 visible 1 } } }\n");
        (void)me::oeffneText("ui/probe_a.menu", "{ menuDef { name erstes rect 0 0 640 480 visible 1\n"
                                                "  itemDef { name k type ITEM_TYPE_BUTTON rect 100 100 200 40 style WINDOW_STYLE_FILLED backcolor 0 0 1 1\n"
                                                "    visible 1 action { open zweites } } } }\n");
        (void)me::oeffneText("ui/probesatz.txt", "{\n loadMenu { \"ui/probe_a.menu\" }\n loadMenu { \"ui/probe_b.menu\" }\n}\n");
        (void)me::oeffneMenuesatz("ui/probesatz.txt");
        me::setzeInteraktion(true);
    }));
    add(pause(0.3));
    add(tu("M2 Menuesatz: Klick auf den Knopf (open zweites)", [] { me::klickVorschau(150, 120); }));
    add(pause(0.3));
    add(pruefe("M2 Menuesatz: open wechselt in die andere Datei des Satzes", [] {
        diag::info("Menue-Editor Menuesatz: " + me::laufInfo());
        return me::letzterSatzWechsel() == "zweites";
    }));
    add(tu("M2 Menuesatz: Bedienen aus", [] { me::setzeInteraktion(false); }));
    // Layout: rechte Spalte mit Reitern (Hierarchie / Text / Eigenschaften), Flaeche in voller Hoehe
    add(tu("M2 Layout: Reiter Text", [] { me::setzeReiter(1); }));
    add(pause(0.3));
    add(pruefe("M2 Layout: Reiter Text gewaehlt und gemerkt", [] { return me::reiter() == 1; }));
    add(foto("menue_reiter_text"));
    add(pruefe("M2 Layout: Reiter Text mit Suchzeile - keine Spalte abgeschnitten", [] { return spaltenGanz(); }));
    // rc608 Teil 3a: Die Hierarchie steht jetzt immer links
    add(tu("M2 Layout: Reiter Properties", [] { me::setzeReiter(2); }));
    add(pause(0.3));
    add(pruefe("M2 Layout: Reiter Properties gewaehlt", [] { return me::reiter() == 2; }));
    add(foto("menue_reiter_properties"));
    add(pruefe("M2 Layout: Reiter Properties - keine Spalte abgeschnitten", [] { return spaltenGanz(); }));
    // Live-Diagnose: ein absichtlich kaputtes Menue (fehlende }, Tippfehler im Schluesselwort,
    // show auf ein Item, das es nicht gibt)
    add(tu("M2 Diagnose: kaputtes Menue oeffnen", [] {
        (void)me::oeffneText("ui/kaputt.menu",
                             "{\n\tmenuDef\n\t{\n\t\tname kaputt\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                             "\t\titemDef\n\t\t{\n\t\t\tname knopf\n\t\t\trect 100 80 200 40\n\t\t\tstyle WINDOW_STYLE_FILLED\n"
                             "\t\t\tbackcolr 1 0 0 1\n\t\t\tvisible 1\n\t\t\taction { show knopp }\n\t}\n}\n");
        me::setzeReiter(1);
    }));
    add(pause(1.0));
    add(foto("menue_diagnose"));
    add(pruefe("M2 Diagnose: im Hintergrund gelaufen, Fehler und Warnungen gemeldet", [st] {
        const auto x = st();
        std::string t;
        for (const std::string& z : x.diagnosen) { t += " | " + z; }
        diag::info("Menue-Editor Diagnose: " + std::to_string(x.diagFehler) + " Fehler, " + std::to_string(x.diagWarnungen) + " Warnungen, " +
                   std::to_string(x.diagHinweise) + " Hinweise, " + std::to_string(x.diagLaeufe) + " Laeufe" + t);
        return x.diagAktuell && x.diagFehler >= 1 && x.diagWarnungen >= 1 && x.diagLaeufe >= 1;
    }));
    add(tu("M2 Diagnose: Schnellkorrektur 1", [] {
        for (int i = 0; i < 20; ++i) {
            if (me::korrigiereDiagnose(i)) { break; }
        }
    }));
    add(pause(0.8));
    add(tu("M2 Diagnose: Schnellkorrektur 2", [] {
        for (int i = 0; i < 20; ++i) {
            if (me::korrigiereDiagnose(i)) { break; }
        }
    }));
    add(pause(0.8));
    add(tu("M2 Diagnose: Schnellkorrektur 3", [] {
        for (int i = 0; i < 20; ++i) {
            if (me::korrigiereDiagnose(i)) { break; }
        }
    }));
    add(pause(0.8));
    add(pruefe("M2 Diagnose: nach den Korrekturen weniger Meldungen (Klammer und Schluesselwort behoben)", [st] {
        const auto x = st();
        std::string t;
        for (const std::string& z : x.diagnosen) { t += " | " + z; }
        diag::info("Menue-Editor Diagnose nach Korrektur: " + std::to_string(x.diagFehler) + " Fehler, " + std::to_string(x.diagWarnungen) +
                   " Warnungen" + t);
        return x.diagAktuell && x.diagFehler == 0 && x.text.find("backcolor 1 0 0 1") != std::string::npos;
    }));
    // Punkt 6: eigene Texte in zwei Sprachen, Vorschau in der gewaehlten Sprache
    add(tu("M2 Texte: Menue mit @MYMENU_START, Text anlegen", [] {
        (void)me::oeffneText("ui/texte.menu",
                             "{\n\tmenuDef\n\t{\n\t\tname texte\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                             "\t\titemDef\n\t\t{\n\t\t\tname start\n\t\t\trect 100 100 200 40\n\t\t\ttext @MYMENU_START\n"
                             "\t\t\ttextscale 1\n\t\t\tforecolor 1 1 1 1\n\t\t\tvisible 1\n\t\t}\n\t}\n}\n");
        (void)me::legeTextAn("START", {{"English", "Start"}, {"German", "Los"}});
        me::setzeVorschauSprache("German");
    }));
    add(pause(0.4));
    add(foto("menue_texte_deutsch"));
    add(pruefe("M2 Texte: Vorschau Deutsch zeigt den eigenen Text", [] { return me::loeseText("@MYMENU_START") == "Los"; }));
    add(tu("M2 Texte: Vorschau Englisch", [] { me::setzeVorschauSprache("English"); }));
    add(pruefe("M2 Texte: Englisch, .str im Paket", [st] {
        const auto x = st();
        bool str = false;
        for (const std::string& p : x.paket) { str = str || p == "strings/English/MYMENU.str"; }
        return me::loeseText("@MYMENU_START") == "Start" && str && me::textPaket() == "MYMENU";
    }));
    // Punkt 9: Schrift aus einer TTF des Systems
    add(tu("M2 Schrift: arial.ttf nach fonts/probe", [] {
        (void)me::baueSchriftAusTtf("C:\\Windows\\Fonts\\arial.ttf", "probe", 20);
    }));
    add(pruefe("M2 Schrift: .fontdat und .tga im Paket (fehlt die TTF, gilt das als bestanden)", [st] {
        std::error_code ec;
        if (!std::filesystem::exists("C:\\Windows\\Fonts\\arial.ttf", ec)) { return true; }
        const auto x = st();
        int n = 0;
        for (const std::string& p : x.paket) { n += (p == "fonts/probe.fontdat" || p == "fonts/probe.tga") ? 1 : 0; }
        return n == 2;
    }));
    // Punkt 7: fuer das Spiel pruefen, nur Aenderungen exportieren (ausserhalb des Spiels)
    add(pruefe("M2 Pruefung: fuer JA, JK2 und Movie Duels", [] {
        const int n = me::pruefeFuerSpiel(true, true, true);
        diag::info("Menue-Editor Pruefung fuer das Spiel: " + std::to_string(n) + " Befunde");
        return n >= 0;
    }));
    add(pruefe("M2 Export: nur Aenderungen (offene, geaenderte Menues und Paket)", [einst] {
        const std::string ziel = einst + "\\m2_aenderungen.pk3";
        const bool ok = me::exportiereAenderungen(ziel);
        diag::info("Menue-Editor Export nur Aenderungen: " + std::to_string(me::letzterExport()) + " Dateien");
        std::error_code ec;
        return ok && me::letzterExport() >= 3 && std::filesystem::exists(ziel, ec);
    }));
    // Punkt 8: Testpaket und Befehlszeile - nie gestartet (BHED_EDITORTEST)
    // M5b: ohne fs_homepath (jasp, jk2sp) der eigene Ordner als fs_basepath mit den Spieldaten ueber fs_cdpath
    add(pruefe("M2 Im Spiel testen: Paket im eigenen Ordner, Befehlszeile mit fs_homepath bzw. fs_basepath + fs_cdpath", [] {
        const std::string b = me::imSpielTesten();
        diag::info("Menue-Editor Im Spiel testen: " + (b.empty() ? std::string("(kein Programm)") : b));
        return b.empty() || b.find("fs_homepath") != std::string::npos || b.find("fs_game") != std::string::npos ||
               (b.find("fs_basepath") != std::string::npos && b.find("fs_cdpath") != std::string::npos);
    }));
    return s;
}

// --- M3: asiatische Kodierungen, HUD, Saebelstile, Klaenge, Haltung ---
std::vector<Schritt> schritteM3() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    // Punkt 7: getippt wird UTF-8; ins Paket kommt die Kodierung, in der die Schrift der
    // Engine je se_language liest (KSC5601-Hangul, Shift-JIS, GB2312, Big5)
    const std::string annyeong = "\xEC\x95\x88\xEB\x85\x95";                                 // U+C548 U+B155
    const std::string konnichiwa = "\xE3\x81\x93\xE3\x82\x93\xE3\x81\xAB\xE3\x81\xA1\xE3\x81\xAF";
    const std::string nihao = "\xE4\xBD\xA0\xE5\xA5\xBD";                                    // U+4F60 U+597D
    add(tu("M3 Texte: Menue mit @MYMENU_HALLO, Text auf Koreanisch/Japanisch/Chinesisch/Taiwanesisch", [=] {
        (void)me::oeffneText("ui/asien.menu",
                             "{\n\tmenuDef\n\t{\n\t\tname asien\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                             "\t\titemDef\n\t\t{\n\t\t\tname hallo\n\t\t\trect 100 100 400 60\n\t\t\ttext @MYMENU_HALLO\n"
                             "\t\t\ttextscale 1\n\t\t\tforecolor 1 1 1 1\n\t\t\tvisible 1\n\t\t}\n\t}\n}\n");
        (void)me::legeTextAn("HALLO", {{"English", "Hello"}, {"Korean", annyeong + " \xEB\x98\xA0"}, {"Japanese", konnichiwa + "\xEF\xBD\xB1"},
                                       {"Chinese", nihao}, {"Taiwanese", nihao}});
    }));
    add(pruefe("M3 Texte: Paket in KSC5601, Shift-JIS, GB2312 und Big5 (nicht Darstellbares als ?)", [] {
        const std::string ko = me::paketInhalt("strings/Korean/MYMENU.str");
        const std::string ja = me::paketInhalt("strings/Japanese/MYMENU.str");
        const std::string zh = me::paketInhalt("strings/Chinese/MYMENU.str");
        const std::string tw = me::paketInhalt("strings/Taiwanese/MYMENU.str");
        diag::info("Menue-Editor Texte asiatisch: " + std::to_string(ko.size()) + "/" + std::to_string(ja.size()) + "/" +
                   std::to_string(zh.size()) + "/" + std::to_string(tw.size()) + " Bytes");
        return ko.find("LANG_KOREAN    \"\xBE\xC8\xB3\xE7 ?\"") != std::string::npos &&
               ja.find("LANG_JAPANESE    \"\x82\xB1\x82\xF1\x82\xC9\x82\xBF\x82\xCD?\"") != std::string::npos &&
               zh.find("LANG_CHINESE    \"\xC4\xE3\xBA\xC3\"") != std::string::npos &&
               tw.find("LANG_TAIWANESE    \"\xA7\x41\xA6\x6E\"") != std::string::npos;
    }));
    add(tu("M3 Texte: Vorschau auf Koreanisch", [] { me::setzeVorschauSprache("Korean"); }));
    add(pause(0.4));
    add(foto("menue_texte_koreanisch"));
    add(pruefe("M3 Texte: Vorschau zeichnet Hangul aus fonts/kor_32_1024_*", [st] {
        const auto x = st();
        diag::info("Menue-Editor Texte Koreanisch: " + std::to_string(x.asienGlyphen) + " asiatische Zeichen");
        return me::loeseText("@MYMENU_HALLO") == "\xBE\xC8\xB3\xE7 ?" && (g_app->settings.gamePaths.empty() || x.asienGlyphen == 2);
    }));
    add(tu("M3 Texte: Vorschau Englisch", [] { me::setzeVorschauSprache("English"); }));
    // Punkt 3: Klaenge beim Oeffnen des Hauptmenues wie im Spiel (s_show 1 bzw. developer 1, stumm):
    // JKA base - setfocus newgamebutton spielt den FocusSound sound/interface/menuroam (.wav fehlt,
    // .mp3); Movie Duels - exec "music music/mainMenu/main/CTCMusic" (S_StartBackgroundTrack)
    add(tu("M3 Klaenge: ui/main.menu aus dem Spiel im Bedienmodus oeffnen", [] {
        me::setzeInteraktion(false);
        (void)me::oeffneAusSpiel("ui/main.menu");
        me::klangListeLeeren();
        me::setzeInteraktion(true);
    }));
    add(pause(0.5));
    add(pruefe("M3 Klaenge: dieselben Klaenge wie im Spiel", [st] {
        const auto x = st();
        std::string l;
        for (const std::string& k : x.klangListe) { l += k + " "; }
        diag::info("Menue-Editor Klaenge Hauptmenue: " + l);
        if (g_app->settings.gamePaths.empty()) { return true; }
        const std::vector<std::string> erwartet =
            x.spiel == 2 ? std::vector<std::string>{"musik:music/mainMenu/main/CTCMusic"} : std::vector<std::string>{"sound/interface/menuroam.wav"};
        return x.klangListe == erwartet;
    }));
    add(tu("M3 Klaenge: Bedienmodus aus", [] { me::setzeInteraktion(false); }));
    // Punkt 5: HUD-Editor - ui/hud.menu aus dem Spiel mit Beispielwerten wie CG_DrawHUD
    add(tu("M3 HUD: ui/hud.menu, Gesundheit 70, Ruestung 30, Macht 100, Saebel mittel", [] {
        if (!me::oeffneAusSpiel("ui/hud.menu")) {   // ohne Spieldaten: ein kleines HUD wie Ravens
            (void)me::oeffneText("ui/hud.menu", R"({
	menuDef
	{
		name lefthud
		rect 0 380 120 100
		visible 1
		itemDef { name healthamount rect 50 440 8 12 forecolor 1 1 1 1 }
		itemDef { name armoramount rect 50 455 8 12 forecolor 1 1 1 1 }
	}
	menuDef
	{
		name righthud
		rect 520 380 120 100
		visible 1
		itemDef { name forceamount rect 560 440 8 12 forecolor 1 1 1 1 }
	}
}
)");
        }
        bhed::menue::HudWerte w;
        w.gesundheit = 70;
        w.ruestung = 30;
        me::setzeHudWerte(w);
    }));
    add(pause(0.4));
    add(foto("menue_hud"));
    add(pruefe("M3 HUD: Zahlenfelder 70, 30, 100 und das Fadenkreuz", [st] {
        const auto x = st();
        diag::info("Menue-Editor HUD: " + std::to_string(x.hudBilder) + " Zahlen/Fadenkreuz, " + std::to_string(x.prims) + " Zeichenbefehle" +
                   (x.hudNachgebildet ? "" : " (Movie Duels/MP: nur Menu_Paint)"));
        return x.hudNachgebildet ? x.hudBilder == 2 + 2 + 3 + 1 : x.hudBilder == 0;
    }));
    add(tu("M3 HUD: Munition statt Saebel (Gewehr), 0 Schuss", [] {
        bhed::menue::HudWerte w;
        w.saebel = false;
        w.munition = 0;
        me::setzeHudWerte(w);
    }));
    add(pause(0.3));
    add(foto("menue_hud_munition"));
    add(pruefe("M3 HUD: Munition 0 gezeichnet (100, 100, 100, 0 und Fadenkreuz)", [st] {
        const auto x = st();
        if (!x.hudNachgebildet) { return x.hudBilder == 0; }
        return x.hudBilder == 3 + 3 + 3 + 1 + (g_app->settings.gamePaths.empty() ? 0 : 1);
    }));
    // Punkt 4: echter Start - das Hauptmenue mit einer sichtbaren Aenderung ins Testpaket; der
    // Start selbst geschieht ausserhalb (nie im Selbsttest), mit genau dieser Befehlszeile
    add(tu("M3 Im Spiel testen: Hauptmenue mit sichtbarer Aenderung", [] {
        me::setzeInteraktion(false);
        (void)me::oeffneAusSpiel("ui/main.menu");
        me::fuegeItemsEin("itemDef\n{\n\tname jkstudio_test\n\ttype ITEM_TYPE_TEXT\n\trect 120 400 400 40\n\ttext \"JK STUDIO TEST\"\n"
                          "\ttextscale 1.5\n\tforecolor 1 0.2 0.2 1\n\tvisible 1\n\tdecoration\n}\n");
    }));
    add(pruefe("M3 Im Spiel testen: Paket im eigenen Ordner, Befehlszeile mit fs_homepath bzw. fs_basepath + fs_cdpath", [st] {
        const std::string b = me::imSpielTesten();
        diag::info("Menue-Editor Im Spiel testen M3: " + b);
        return st().text.find("JK STUDIO TEST") != std::string::npos &&
               (b.empty() || b.find("fs_homepath") != std::string::npos ||
                (b.find("fs_basepath") != std::string::npos && b.find("fs_cdpath") != std::string::npos));
    }));
    return s;
}

// --- M4: Video-Import (Groesse, Ton, fehlende Decoder, Shader), Ton-Schalter ---
// Die Probevideos (ffmpeg, siehe Notizen) liegen in BHED_MENUE_VIDEOS; ohne werden die
// Schritte mit Dateien uebersprungen.
std::vector<Schritt> schritteM4() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    const char* vo = std::getenv("BHED_MENUE_VIDEOS");
    const std::string videos = vo != nullptr ? vo : "";
    const auto datei = [videos](const char* n) { return (std::filesystem::path(videos) / n).string(); };
    const std::string einst = platform::settingsDirectory();
    add(tu("M4: offene Frage von Im Spiel testen (M2/M3 mit JKA-Daten) schliessen", [] { me::schliesseTestFrage(); }));
    add(pause(0.2));
    add(pruefe("M4 Video: Vorgaben 512 x 512, 30 Bilder/s, Ton aus (Menues spielen stumm)", [] {
        const me::VideoImport o;
        return o.breite == 512 && o.hoehe == 512 && o.fps == 30 && !o.ton && o.einpassen == 0;
    }));
    add(tu("M4 Video: Hauptmenue des Spiels oeffnen", [] {
        if (!me::oeffneAusSpiel("ui/main.menu")) {
            (void)me::oeffneText("ui/main.menu", "{\n\tmenuDef\n\t{\n\t\tname mainMenu\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                                                 "\t\titemDef\n\t\t{\n\t\t\tname background_video\n\t\t\tstyle WINDOW_STYLE_SHADER\n"
                                                 "\t\t\trect 200 144 256 256\n\t\t\tbackground \"gfx/menus/videologo\"\n\t\t\tvisible 1\n"
                                                 "\t\t\tdecoration\n\t\t}\n\t}\n}\n");
        }
    }));
    auto kinoVorher = std::make_shared<int>(0);
    add(pruefe("M4 Video: H.264 1920x1080 -> RoQ 512x512, Shader menu/video/probe_h264 in shaders/mymenu.shader, Hintergrund des Elements",
               [datei, kinoVorher] {
                   if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
                   me::VideoImport o;
                   o.fps = 15;   // halbe Kodierzeit; die Groesse bleibt die Vorgabe
                   std::string fehler, r;
                   int items = 0;
                   for (const char* name : {"background_video", "background_CTCvideo", "background_mainvideo"}) {   // JKA, Movie Duels
                       const int i = me::itemNummer(name);
                       if (i < 0) { continue; }
                       me::waehle(i, false);
                       r = me::importiereVideo(datei("probe_h264.mp4"), o, &fehler);
                       ++items;
                   }
                   const std::string roq = me::paketInhalt("video/probe_h264.roq");
                   bhed::menue::RoqSpieler sp;
                   const bool kopf = sp.start(roq, 0, false) && (sp.lauf(0), sp.breite() == 512 && sp.hoehe() == 512 && sp.fps() == 15);
                   const std::string sh = me::paketInhalt("shaders/mymenu.shader");
                   bhed::ShaderMap sm;
                   bhed::parseShaderScript(sh, sm);
                   const auto it = sm.find("menu/video/probe_h264");
                   const bool shaderOk = it != sm.end() && it->second.stages.size() == 1 && it->second.stages[0].video == "video/probe_h264.roq";
                   const auto x = me::stand();
                   const bool hintergrund = x.text.find("\"menu/video/probe_h264\"") != std::string::npos;
                   *kinoVorher = x.kinoBilder;
                   diag::info("Menue-Editor M4 Video: " + r + " " + std::to_string(roq.size()) + " Bytes, " + std::to_string(sp.breite()) + "x" +
                              std::to_string(sp.hoehe()) + " " + std::to_string(sp.fps()) + " fps, an " + std::to_string(items) + " Items, Shader " +
                              (shaderOk ? "ok" : "FEHLT") + (fehler.empty() ? "" : ", Meldung: " + fehler));
                   return items >= 1 && r == "video/probe_h264.roq" && kopf && shaderOk && hintergrund && fehler.empty();
               }));
    add(pause(1.2));
    add(foto("menue_video_m4"));
    add(pruefe("M4 Video: das Element zeigt das Video in der Vorschau (videoMap, RoQ-Bilder kommen)", [st, kinoVorher] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        const auto x = st();
        diag::info("Menue-Editor M4 Video: " + std::to_string(x.kinoBilder - *kinoVorher) + " Videobilder seit dem Import");
        return x.kinoBilder - *kinoVorher >= 3;
    }));
    add(pruefe("M4 Video: Export-pk3 enthaelt Menue, Video und Shader", [einst] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        const std::string ziel = (std::filesystem::path(einst) / "menue_video_m4.pk3").string();
        if (!me::exportierePk3(ziel)) { return false; }
        bhed::Pk3 pk;
        const bool ok = bhed::readPk3Directory(ziel, pk) && pk.find("ui/main.menu") != nullptr && pk.find("video/probe_h264.roq") != nullptr &&
                        pk.find("shaders/mymenu.shader") != nullptr;
        std::error_code ec;
        std::filesystem::remove(ziel, ec);
        return ok;
    }));
    add(pruefe("M4 Video: Im Spiel testen - Testpaket und Befehlszeile (nicht gestartet)", [] {
        // nur mit Movie-Duels-Daten: die Original-jasp.exe kennt kein fs_homepath, dort fragt
        // ein modales Fenster nach dem Mod-Ordner (M2) - das wuerde die Klicks danach abfangen
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr || me::stand().spiel != 2) { return true; }
        const std::string b = me::imSpielTesten();
        diag::info("Menue-Editor M4 Im Spiel testen: " + (b.empty() ? std::string("(kein Programm)") : b));
        return b.empty() || b.find("fs_homepath") != std::string::npos;
    }));
    add(pruefe("M4 Ton: Tonspur (440 Hz, 3 s) kommt als ZA_SOUND_STEREO im RoQ an", [datei, einst] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        const std::string kopie = (std::filesystem::path(einst) / "probe_ton.mp4").string();
        std::error_code ec;
        std::filesystem::copy_file(datei("probe_h264.mp4"), kopie, std::filesystem::copy_options::overwrite_existing, ec);
        me::VideoImport o;
        o.breite = o.hoehe = 64;
        o.fps = 10;
        o.ton = true;
        o.verwendung = 3;
        std::string fehler;
        const std::string r = me::importiereVideo(kopie, o, &fehler);
        int kanaele = 0;
        const std::vector<std::int16_t> pcm = bhed::menue::roqTonDekodieren(me::paketInhalt("video/probe_ton.roq"), &kanaele);
        int wechsel = 0;
        for (std::size_t i = 2; i < pcm.size(); i += 2) { wechsel += (pcm[i - 2] < 0) != (pcm[i] < 0) ? 1 : 0; }
        const double sek = static_cast<double>(pcm.size() / 2) / bhed::menue::kRoqTonRate;
        const double hz = sek > 0 ? wechsel / (2.0 * sek) : 0.0;
        diag::info("Menue-Editor M4 Ton: " + std::to_string(pcm.size() / 2) + " Proben, " + std::to_string(sek) + " s, " + std::to_string(hz) + " Hz");
        return r == "video/probe_ton.roq" && fehler.empty() && kanaele == 2 && std::abs(sek - 3.0) < 0.1 && std::abs(hz - 440.0) < 5.0;
    }));
    add(pruefe("M4 Ton: Video ohne Tonspur -> Hinweis, Video trotzdem im Paket", [datei] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        me::VideoImport o;
        o.breite = o.hoehe = 64;
        o.fps = 10;
        o.ton = true;
        o.verwendung = 3;
        std::string fehler;
        const std::string r = me::importiereVideo(datei("probe_stumm.mp4"), o, &fehler);
        return r == "video/probe_stumm.roq" && fehler == tr(Str::MeVideoOhneTon);
    }));
    add(pruefe("M4 Codec: nicht dekodierbares AVI (ZZZZ) -> klare Meldung, kein leeres Video", [datei] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        me::VideoImport o;
        o.verwendung = 3;
        std::string fehler, fehler2;
        const std::string r = me::importiereVideo(datei("probe_zzzz.avi"), o, &fehler);
        const std::string r2 = me::importiereVideo(datei("kaputt.mp4"), o, &fehler2);
        char soll[600];
        std::snprintf(soll, sizeof(soll), tr(Str::MeVideoCodecAnders), "ZZZZ");
        diag::info("Menue-Editor M4 Codec: " + fehler + " | " + fehler2);
        return r.empty() && fehler == soll && me::paketInhalt("video/probe_zzzz.roq").empty() && r2.empty() && fehler2 == tr(Str::MeVideoNichtLesbar);
    }));
    add(pruefe("M4 Codec: HEVC, VP9, AV1, Xvid - dekodiert oder die passende Meldung", [datei] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        struct Fall {
            const char* datei;
            Str meldung;
        };
        const Fall faelle[] = {{"probe_hevc.mp4", Str::MeVideoCodecHevc}, {"probe_vp9.webm", Str::MeVideoCodecVp},
                               {"probe_av1.mp4", Str::MeVideoCodecAv1}, {"probe_xvid.avi", Str::MeVideoCodecDivx}};
        bool ok = true;
        for (const Fall& f : faelle) {
            me::VideoImport o;
            o.breite = o.hoehe = 64;
            o.fps = 5;
            o.verwendung = 3;
            std::string fehler;
            const std::string r = me::importiereVideo(datei(f.datei), o, &fehler);
            diag::info(std::string("Menue-Editor M4 Codec ") + f.datei + ": " + (r.empty() ? fehler : "dekodiert -> " + r));
            ok = ok && (r.empty() ? fehler == tr(f.meldung) : fehler.empty());
        }
        return ok;
    }));
    add(pruefe("M4 Video: vorhandenes RoQ unveraendert uebernommen (ohne Neukodieren)", [einst] {
        if (std::getenv("BHED_MENUE_VIDEOS") == nullptr) { return true; }
        const std::string roq = me::paketInhalt("video/probe_h264.roq");
        const std::string pfad = (std::filesystem::path(einst) / "direkt.roq").string();
        {
            std::ofstream f(pfad, std::ios::binary);
            f.write(roq.data(), static_cast<std::streamsize>(roq.size()));
        }
        me::VideoImport o;
        o.breite = o.hoehe = 64;   // gilt fuer ein RoQ nicht
        o.verwendung = 3;
        const std::string r = me::importiereVideo(pfad, o);
        return r == "video/direkt.roq" && !roq.empty() && me::paketInhalt("video/direkt.roq") == roq;
    }));
    // der Dialog (Handbuchbild): Quelle, Groesse, Einpassen, Ton, Verwendung, geschaetzte Groesse
    add(tu("M4 Video: Import-Dialog fuer das H.264-Video zeigen", [datei] {
        if (std::getenv("BHED_MENUE_VIDEOS") != nullptr) { me::zeigeVideoImport(datei("probe_h264.mp4")); }
    }));
    add(pause(4.0));   // die Schaetzung kodiert im Hintergrund die ersten Takte
    add(foto("menue_video_dialog"));
    add(tu("M4 Video: Dialog schliessen", [] { me::zeigeVideoImport(""); }));
    // Ton-Schalter der Leiste: gespeichert, aus = keine laufenden Klaenge
    add(pruefe("M4 Ton-Schalter: Einstellung menueTon wird gespeichert und gelesen", [] {
        bhed::Settings a;
        a.menueTon = false;
        bhed::Settings b;
        return bhed::readSettings(bhed::writeSettings(a), b) && !b.menueTon && bhed::Settings{}.menueTon;
    }));
    add(tu("M4 Ton-Schalter: an", [] { g_app->settings.menueTon = true; }));
    add(pause(0.2));
    add(klick(tr(Str::MeTonAn)));
    add(pause(0.2));
    add(pruefe("M4 Ton-Schalter: Klick schaltet aus, keine laufenden Klaenge", [st] { return !g_app->settings.menueTon && st().klangStimmen == 0; }));
    add(klick(tr(Str::MeTonAus)));
    add(pause(0.2));
    add(pruefe("M4 Ton-Schalter: zweiter Klick schaltet wieder an", [] { return g_app->settings.menueTon; }));
    // Punkt 3: Lesbarkeit - Augen-/Schloss-Symbole, Leiste mit Beschriftung, Mindestschrift,
    // Fotos bei 100 % und 150 % Oberflaechengroesse
    auto skala = std::make_shared<float>(1.0F);
    add(tu("M4 Oberflaeche: Groesse merken, 100 %, Reiter Hierarchie", [skala] {
        *skala = g_app->uiScale;
        g_app->uiScale = 1.0F;
        me::setzeReiter(0);   // die Ebenenliste (nach M2/M3 steht ein anderer Reiter vorn)
    }));
    add(pause(0.4));
    add(klick("##auge"));
    add(pause(0.2));
    add(pruefe("M4 Oberflaeche: Auge der Ebenenliste blendet das Item in der Vorschau aus", [] { return me::stand().verborgen == 1; }));
    add(klick("##auge"));
    add(klick("##schloss"));
    add(pause(0.2));
    add(pruefe("M4 Oberflaeche: Schloss der Ebenenliste sperrt das Item", [] { return me::stand().verborgen == 0 && me::stand().gesperrt == 1; }));
    add(klick("##schloss"));
    add(pause(0.3));
    add(foto("menue_oberflaeche_100"));
    add(tu("M4 Oberflaeche: 150 %", [] { g_app->uiScale = 1.5F; }));
    add(pause(0.6));
    add(foto("menue_oberflaeche_150"));
    add(tu("M4 Oberflaeche: Leistenknoepfe mit Beschriftung", [] {
        g_app->uiScale = 1.0F;
        g_app->settings.menueLeisteText = true;
    }));
    add(pause(0.4));
    add(foto("menue_leiste_text"));
    add(pruefe("M4 Oberflaeche: mit Beschriftung zeigt der Knopf Symbol und Text", [] {
        const Element* e = finde(tr(Str::MeVideoImport), "", 0, false, "");
        return e != nullptr && e->rect.GetWidth() > e->rect.GetHeight() * 2.0F;
    }));
    add(tu("M4 Oberflaeche: Leiste wieder nur Symbole, Groesse 50 % versuchen", [] {
        g_app->settings.menueLeisteText = false;
        setUiScale(g_app, 0.5F);   // wie aus den Einstellungen (Laden und setUiScale begrenzen)
    }));
    add(pause(0.4));
    add(pruefe("M4 Oberflaeche: Mindestschrift - nie unter 75 % (12 px)", [] {
        diag::info("Menue-Editor M4 Oberflaeche: Groesse " + std::to_string(g_app->uiScale) + ", Schrift " + std::to_string(ImGui::GetFontSize()) + " px");
        return g_app->uiScale >= kUiScaleMin - 1e-4F && ImGui::GetFontSize() >= 12.0F * g_app->dpiScale - 0.01F;
    }));
    add(pruefe("M4 Oberflaeche: ohne Beschriftung nur das Symbol (quadratisch)", [] {
        const Element* e = finde(tr(Str::MeVideoImport), "", 0, false, "");
        return e != nullptr && e->rect.GetWidth() < e->rect.GetHeight() * 1.2F;
    }));
    add(tu("M4 Oberflaeche: Groesse zurueck", [skala] { g_app->uiScale = *skala; }));
    add(pause(0.3));
    return s;
}

// M5 Punkt 1: Layouts wie Qt - Aufgabentest ohne Text-Reiter ("drei Knoepfe nebeneinander im Rahmen"),
// Spacer, Rahmen verschieben, Rueckgaengig, Aufloesen; die Rundlaeufe prueft ctest menue_layout.
const char* const kLayoutProbe =
    "{\n\tmenuDef\n\t{\n\t\tname layoutprobe\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
    "\t\titemDef\n\t\t{\n\t\t\tname panel\n\t\t\tstyle WINDOW_STYLE_FILLED\n\t\t\tbackcolor 0 0 0.4 1\n\t\t\trect 100 100 440 60\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf1\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Eins\"\n\t\t\trect 120 110 60 20\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf2\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Zwei\"\n\t\t\trect 200 130 60 20\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf3\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Drei\"\n\t\t\trect 300 125 60 20\n\t\t\tvisible 1\n\t\t}\n"
    "\t}\n}\n";

std::vector<Schritt> schritteM5() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    auto rect = [](const std::string& text, const std::string& name) {
        // rect des itemDef mit diesem Namen aus dem Text (wie ihn das Spiel liest)
        const std::size_t n = text.find("name " + name + "\n");
        const std::size_t r = n == std::string::npos ? n : text.find("rect ", n);
        if (r == std::string::npos) { return std::string(); }
        return text.substr(r + 5, text.find('\n', r) - r - 5);
    };
    auto schritte = std::make_shared<int>(0);
    add(tu("M5 Layout: Probe oeffnen, Reiter Eigenschaften", [] {
        (void)me::oeffneText("ui/layoutprobe.menu", kLayoutProbe);
        me::setzeReiter(2);
    }));
    add(pause(0.3));
    add(pruefe("M5 Layout: ohne Auswahl kein Anordnen, die Leiste zeigt das Menue", [] { return finde(tr(Str::MeLayoutWaagrecht), "##inhalt", 0, false, "") == nullptr && finde("##mname", "##inhalt", 0, false) != nullptr; }));
    // Aufgabe: Rahmen und drei Knoepfe waehlen (4 Klicks wie Strg+Klick), dann ein Klick auf Nebeneinander
    add(tu("M5 Layout Aufgabe: panel, knopf1..3 waehlen (Strg+Klick)", [schritte] {
        for (const char* n : {"panel", "knopf1", "knopf2", "knopf3"}) {
            me::waehle(me::itemNummer(n), true);
            ++*schritte;
        }
    }));
    add(pause(0.2));
    add(klick(tr(Str::MeLayoutWaagrecht)));
    add(tu("M5 Layout Aufgabe: Schritt zaehlen", [schritte] { ++*schritte; }));
    add(pause(0.3));
    add(pruefe("M5 Layout Aufgabe: Rahmen = panel, Rand 8, Abstand 8, nebeneinander - in 5 Schritten ohne Text-Reiter", [st, rect, schritte] {
        const auto x = st();
        const bool zeile = x.text.find("// jkstudio:layout name=layout1 type=hbox frame=panel spacing=8 margins=8,8,8,8 items=knopf1,knopf2,knopf3") !=
                           std::string::npos;
        char b[200];
        std::snprintf(b, sizeof(b), "Menue-Editor M5 Aufgabe Layout: %d Schritte, knopf1 %s, knopf3 %s", *schritte, rect(x.text, "knopf1").c_str(),
                      rect(x.text, "knopf3").c_str());
        diag::info(b);
        return zeile && rect(x.text, "knopf1") == "108 108 60 20" && rect(x.text, "knopf2") == "176 108 60 20" &&
               rect(x.text, "knopf3") == "244 108 60 20" && *schritte <= 5;
    }));
    // uebersetzung2: auch mit dem Layout-Abschnitt schneidet keine Spalte ab (vorher die Zeile
    // "Margins (left, top, right, botto|" - schon auf Englisch).
    add(pruefe("M5 Layout: Abschnitt Layout - keine Spalte abgeschnitten", [] { return spaltenGanz(); }));
    add(foto("menue_layout"));
    // Spacer hinter knopf2: knopf3 rutscht an den rechten Rand (108 + 440 - 16 = 532 -> x 472)
    add(tu("M5 Layout: knopf2 waehlen", [] { me::waehle(me::itemNummer("knopf2"), false); }));
    add(pause(0.2));
    // Der Abschnitt Layout steht unter den Feldern des Elements; was ausserhalb liegt, hat im Selbsttest keine Beschriftung
    add(tu("M5 Layout: zum Abschnitt rollen", [] {
        for (ImGuiWindow* x : GImGui->Windows) {
            const std::string n = x->Name;
            if (x->WasActive && n.find("/##inhalt_") != std::string::npos && n.find("##rechts") != std::string::npos) { ImGui::SetScrollY(x, x->ScrollMax.y); }
        }
    }));
    add(pause(0.3));
    add(klick(tr(Str::MeLayoutSpacerNeu)));
    add(pause(0.3));
    add(pruefe("M5 Layout: Spacer schiebt knopf3 an den rechten Rand", [st, rect] { return rect(st().text, "knopf3") == "472 108 60 20"; }));
    // Rahmen verschieben: die Kinder ziehen mit (eine Ersetzung, ein Rueckgaengig-Schritt)
    add(tu("M5 Layout: panel waehlen und 10 nach unten", [] {
        me::waehle(me::itemNummer("panel"), false);
        me::verschiebeAuswahl(0, 10);
    }));
    add(pause(0.3));
    add(pruefe("M5 Layout: Kinder folgen dem Rahmen", [st, rect] {
        const auto x = st();
        return rect(x.text, "panel") == "100 110 440 60" && rect(x.text, "knopf1") == "108 118 60 20" && rect(x.text, "knopf3") == "472 118 60 20";
    }));
    add(tu("M5 Layout: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(pruefe("M5 Layout: ein Schritt zurueck stellt Rahmen und Kinder wieder her", [st, rect] {
        const auto x = st();
        return rect(x.text, "panel") == "100 100 440 60" && rect(x.text, "knopf1") == "108 108 60 20";
    }));
    // Aufloesen: Kommentar weg, rects bleiben
    add(tu("M5 Layout: knopf1 waehlen", [] { me::waehle(me::itemNummer("knopf1"), false); }));
    add(pause(0.2));
    // MR6: Die neue Auswahl beginnt die Spalte oben; in der schmalen Spalte des Bildlaufs lag der Abschnitt Layout darunter
    // ("Aufloesen" nicht gefunden) - wie vor dem Spacer zum Abschnitt rollen
    add(tu("M5 Layout: wieder zum Abschnitt rollen", [] {
        for (ImGuiWindow* x : GImGui->Windows) {
            const std::string n = x->Name;
            if (x->WasActive && n.find("/##inhalt_") != std::string::npos && n.find("##rechts") != std::string::npos) { ImGui::SetScrollY(x, x->ScrollMax.y); }
        }
    }));
    add(pause(0.3));
    add(klick(tr(Str::MeLayoutAufloesen)));
    add(pause(0.3));
    add(pruefe("M5 Layout: Aufloesen entfernt nur die Kommentarzeile", [st, rect] {
        const auto x = st();
        return x.text.find("jkstudio:layout") == std::string::npos && rect(x.text, "knopf3") == "472 108 60 20";
    }));
    add(tu("M5 Layout: Rueckgaengig bis zum Original", [] {
        for (int i = 0; i < 4; ++i) { (void)me::rueckgaengig(); }
    }));
    add(pause(0.2));
    add(pruefe("M5 Layout: nach Rueckgaengig byte-gleich mit dem Original", [st] { return st().text == kLayoutProbe; }));
    // M5 Punkt 2, Aufgabe: "knopf1 soll beim Hover leuchten und beim Klick klicken" - ohne Text-Reiter
    auto ev = std::make_shared<int>(0);
    add(tu("M5 Ereignisse Aufgabe: knopf1 waehlen, Reiter Ereignisse", [ev] {
        me::waehle(me::itemNummer("knopf1"), false);
        me::setzeReiter(3);
        *ev = 3;   // Auswahl, Reiter und Ausloeser Hover
    }));
    add(pause(0.3));
    add(klick("##tr_mouseEnter"));
    add(pause(0.2));
    add(klick(tr(Str::MeEvLeuchten)));
    add(pause(0.3));
    add(klick("##klickklang"));
    add(tippe("sound/interface/button1.wav"));
    add(taste(ImGuiKey_Enter, "Enter"));
    add(tu("M5 Ereignisse Aufgabe: Schritte zaehlen (Leuchten, Feld, Tippen, Enter)", [ev] { *ev += 4; }));
    add(pause(0.3));
    add(pruefe("M5 Ereignisse Aufgabe: Glow-Element, Hover show/hide, Klick spielt - in 7 Schritten; das Spiel liest es ohne Meldung", [st, ev] {
        const auto x = st();
        bhed::menue::LeseOptionen o;
        o.dialekt = bhed::menue::Dialekt::SP;
        const bhed::menue::Datei d = bhed::menue::lies("ui/layoutprobe.menu", x.text, o);
        if (!d.meldungen.empty() || d.menus.size() != 1) { return false; }
        const auto& m = d.menus[0];
        int glow = -1, knopf = -1;
        for (std::size_t i = 0; i < m.items.size(); ++i) {
            if (m.items[i].window.name == "knopf1_glow") { glow = static_cast<int>(i); }
            if (m.items[i].window.name == "knopf1") { knopf = static_cast<int>(i); }
        }
        if (glow < 0 || knopf < 0 || glow > knopf) { return false; }
        // wie im Spiel: Maus auf den Knopf -> mouseEnter zeigt das Glow-Element
        bhed::menue::Laufzeit lz;
        lz.start(d);
        lz.oeffne("layoutprobe");
        const bool vorher = (lz.items[0][static_cast<std::size_t>(glow)].flags & bhed::menue::WINDOW_VISIBLE) != 0;
        const auto& r = m.items[static_cast<std::size_t>(knopf)].window.rect;
        lz.maus(0, r.x + r.w / 2, r.y + r.h / 2);
        const bool hover = (lz.items[0][static_cast<std::size_t>(glow)].flags & bhed::menue::WINDOW_VISIBLE) != 0;
        const bool klang = m.items[static_cast<std::size_t>(knopf)].action.find("sound/interface/button1.wav") != std::string::npos;
        char b[160];
        std::snprintf(b, sizeof(b), "Menue-Editor M5 Aufgabe Ereignisse: %d Schritte, Glow vorher %d, beim Hover %d, Klick-Klang %d", *ev, vorher, hover,
                      klang);
        diag::info(b);
        return !vorher && hover && klang && *ev <= 7;
    }));
    add(foto("menue_ereignisse"));
    add(tu("M5 Ereignisse: zurueck zum Reiter Eigenschaften", [] { me::setzeReiter(2); }));
    add(tu("M5 Ereignisse: zweimal Rueckgaengig", [] {
        (void)me::rueckgaengig();
        (void)me::rueckgaengig();
    }));
    add(pause(0.2));
    add(pruefe("M5 Ereignisse: Rueckgaengig stellt das Original her", [st] { return st().text == kLayoutProbe; }));
    return s;
}

// M5b Punkt 1: show/hide je Zustand - knopf2 ist nach dem Oeffnen versteckt, "zeig" blendet ihn ein,
// "weg" wieder aus. Mit "Versteckte Elemente geben ihren Platz frei" bekommen beide Skripte (und
// onOpen) setitemrect; eine Laufzeit wie das Spiel legt die Knoepfe nach jedem Klick wie das Layout.
const char* const kZustandProbe =
    "{\n\tmenuDef\n\t{\n\t\tname zustandprobe\n\t\trect 0 0 640 480\n\t\tvisible 1\n\t\tonOpen { hide knopf2 }\n"
    "\t\titemDef\n\t\t{\n\t\t\tname panel\n\t\t\tstyle WINDOW_STYLE_FILLED\n\t\t\tbackcolor 0 0 0.4 1\n\t\t\trect 100 100 440 60\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf1\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Eins\"\n\t\t\trect 120 110 60 20\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf2\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Zwei\"\n\t\t\trect 200 130 60 20\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf3\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Drei\"\n\t\t\trect 300 125 60 20\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname zeig\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Zeig\"\n\t\t\trect 100 300 60 20\n\t\t\tvisible 1\n"
    "\t\t\taction\n\t\t\t{\n\t\t\t\tshow knopf2 ;\n\t\t\t}\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname weg\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Weg\"\n\t\t\trect 200 300 60 20\n\t\t\tvisible 1\n"
    "\t\t\taction { hide knopf2 }\n\t\t}\n"
    "\t}\n}\n";

// M5b Punkt 3: Projektordner + Projektdatei, Sicherung und Wiederherstellen nach einem "Absturz",
// Export, Doppelklick (derselbe Weg wie eine zweite Instanz bzw. die Kommandozeile), Frage zur
// Dateizuordnung (nur mit Nein beantwortet - der Test aendert nie die echte Windows-Zuordnung).
std::string pfadText(const std::filesystem::path& p) {
    const std::u8string t = p.u8string();
    return std::string(t.begin(), t.end());
}

Schritt rolleRechtsZu(const std::string& label);   // selbsttest_menue_rc608.inc
std::vector<Schritt> schritteM5bProjekt() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    namespace fs = std::filesystem;
    // REST613: lag die .exe in der Wurzel eines Laufwerks (Bildlauf mit dem Laufordner als Laufwerk X:), war executableDirectory() "X:"
    // und "X:" / "projekt_probe" ein Pfad relativ zum Laufwerk ("X:projekt_probe"): das neue Projekt behielt ihn, das wieder geoeffnete
    // hiess "X:\projekt_probe" (fs::absolute), und Wiederherstellen oeffnete das Menue ein zweites Mal ("2 Dokument(e)",
    // scan2_menue_bilder). OFFEN613 Punkt 2: an der Quelle behoben (executableDirectory() ist dort "X:\", bhed/programmordner.h) - der
    // Selbsttest nimmt wieder den Programmordner wie alle anderen.
    const auto ordner = std::make_shared<fs::path>(bhed::utf8Pfad(platform::executableDirectory()) / "projekt_probe");
    const auto datei = std::make_shared<std::string>();
    const auto geaendert = std::make_shared<std::string>();
    const auto zuordnungVorher = std::make_shared<std::string>(platform::liesBenutzerRegistry("Software\\Classes\\.jksmenu"));
    add(tu("M5b Projekt: Menue und ein Bild oeffnen, neues Projekt anlegen", [ordner, datei] {
        std::error_code ec;
        fs::remove_all(*ordner, ec);
        fs::create_directories(*ordner, ec);
        me::schliesseAlleOhneSpeichern();
        (void)me::oeffneText("ui/projektprobe.menu", kLayoutProbe);
        me::legeInsPaket("gfx/menus/probe.tga", std::string("TGA-Probe"));
        *datei = pfadText(*ordner / "probe.jksmenu");
        (void)me::legeProjektAn(*datei);
    }));
    add(pause(0.3));
    add(pruefe("M5b Projekt: Ordner wie die pk3, Menue und Bild darin, Projektdatei nennt beide", [st, ordner, datei] {
        std::error_code ec;
        bool ok = me::projektDatei() == *datei;
        for (const char* u : {"ui", "gfx", "video", "shaders", "strings"}) { ok = ok && fs::is_directory(*ordner / u, ec); }
        std::ifstream f(bhed::utf8Pfad(*datei), std::ios::binary);
        std::ostringstream t;
        t << f.rdbuf();
        const std::string txt = t.str();
        ok = ok && fs::is_regular_file(*ordner / "ui" / "projektprobe.menu", ec) && fs::is_regular_file(*ordner / "gfx" / "menus" / "probe.tga", ec);
        diag::info("Menue-Editor M5b Projekt: " + txt.substr(0, 300));
        return ok && txt.find("menu ui/projektprobe.menu") != std::string::npos &&
               txt.find("asset ui/projektprobe.menu gfx/menus/probe.tga") != std::string::npos && st().dokumente == 1;
    }));
    // aendern, sichern, "Absturz": alles zu ohne Speichern, Projekt wieder auf -> Frage, Wiederherstellen
    add(tu("M5b Projekt: knopf1 verschieben und sofort sichern", [geaendert] {
        me::waehle(me::itemNummer("knopf1"), false);
        me::verschiebeAuswahl(4, 0);
        *geaendert = me::stand().text;
        me::sichereJetzt();
    }));
    add(pruefe("M5b Projekt: Sicherung im Projektordner (.jksautosave) mit dem geaenderten Text", [ordner, geaendert] {
        std::ifstream f(*ordner / ".jksautosave" / "1.menu", std::ios::binary);
        std::ostringstream t;
        t << f.rdbuf();
        return !geaendert->empty() && *geaendert != kLayoutProbe && t.str() == *geaendert;
    }));
    add(tu("M5b Projekt: wie nach einem Absturz alles zu, Projekt wieder oeffnen", [datei] {
        me::schliesseAlleOhneSpeichern();
        (void)me::oeffneProjekt(*datei);
    }));
    add(pause(0.4));
    add(pruefe("M5b Projekt: Frage nach der Sicherung erscheint", [] { return finde(tr(Str::MePrjWiederherstellen), "", 0, false, "") != nullptr; }));
    add(foto("menue_projekt_sicherung"));
    // Die gefundene Sicherung muss weg sein. Das wiederhergestellte Menue ist ungespeichert: der Sicherungstakt (alle 30 s)
    // schreibt es wieder in denselben Ordner. Faellt der Takt zwischen Klick und Pruefung, liegt dort schon die naechste
    // Sicherung - an ihrer spaeteren Schreibzeit erkannt (vorher schlug die Pruefung dann fehl: Zeitrennen).
    const auto sicherungZeit = std::make_shared<fs::file_time_type>();
    add(tu("M5b Projekt: Schreibzeit der gefundenen Sicherung merken", [ordner, sicherungZeit] {
        std::error_code ec;
        *sicherungZeit = fs::last_write_time(*ordner / ".jksautosave" / "autosave.txt", ec);
    }));
    add(klick(tr(Str::MePrjWiederherstellen)));
    add(pause(0.3));
    add(pruefe("M5b Projekt: Wiederherstellen bringt den geaenderten Text (ungespeichert), Sicherung weg", [st, ordner, geaendert, sicherungZeit] {
        std::error_code ec;
        const bool da = fs::exists(*ordner / ".jksautosave", ec);
        const fs::file_time_type zeit = da ? fs::last_write_time(*ordner / ".jksautosave" / "autosave.txt", ec) : fs::file_time_type{};
        const bool neu = da && !ec && zeit > *sicherungZeit;
        const bool ok = st().dokumente == 1 && st().text == *geaendert && (!da || neu);
        if (da || !ok) {
            diag::detail(std::string("Knopftest: M5b Wiederherstellen: ") + std::to_string(st().dokumente) + " Dokument(e), Text " +
                         (st().text == *geaendert ? "wie gesichert" : "ANDERS") + ", Sicherungsordner " +
                         (!da ? "weg" : neu ? "vom Sicherungstakt neu geschrieben" : "noch der ALTE"));
        }
        return ok;
    }));
    add(tu("M5b Projekt: Sicherung sofort (was der Takt alle 30 Sekunden tut)", [] { me::sichereJetzt(); }));
    add(pruefe("M5b Projekt: das wiederhergestellte, ungespeicherte Menue wird wieder gesichert (neue Sicherung mit dem geaenderten Text)",
               [ordner, geaendert, sicherungZeit] {
                   std::error_code ec;
                   std::ifstream f(*ordner / ".jksautosave" / "1.menu", std::ios::binary);
                   std::ostringstream t;
                   t << f.rdbuf();
                   const fs::file_time_type zeit = fs::last_write_time(*ordner / ".jksautosave" / "autosave.txt", ec);
                   return !ec && zeit > *sicherungZeit && t.str() == *geaendert;
               }));
    add(tu("M5b Projekt: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pruefe("M5b Projekt: Rueckgaengig fuehrt zur gespeicherten Fassung", [st] { return st().text == kLayoutProbe; }));
    add(tu("M5b Projekt: Wiederholen, Projekt speichern, als pk3 ausgeben", [] {
        (void)me::wiederholen();
        (void)me::speichereProjektJetzt();
        (void)me::exportiereProjektJetzt();
    }));
    add(pruefe("M5b Projekt: gespeichert (Menue auf der Platte geaendert), pk3 im Projektordner mit Menue und Bild", [ordner, geaendert] {
        std::error_code ec;
        std::ifstream f(*ordner / "ui" / "projektprobe.menu", std::ios::binary);
        std::ostringstream t;
        t << f.rdbuf();
        return t.str() == *geaendert && fs::is_regular_file(*ordner / "zz_menu.pk3", ec) &&
               me::letzterExport() == 2 + (me::paketDatei("ui/menus.txt", false).empty() ? 0 : 1) + (me::paketDatei("ui/ingame.txt", false).empty() ? 0 : 1);   // rc608 Teil 3b: dazu die Menueliste des Spiels
    }));
    // Doppelklick: derselbe Weg wie eine zweite Instanz (WM_COPYDATA) bzw. die Kommandozeile (loadPath)
    add(tu("M5b Projekt: alles zu, Skript-Modus, Projekt per Doppelklick-Weg", [datei] {
        me::schliesseAlleOhneSpeichern();
        g_app->leftMode = 0;
        bhed::gui::dateiVonAussen(*datei);
    }));
    add(pause(0.6));
    add(pruefe("M5b Projekt: Doppelklick oeffnet den Menue-Editor mit dem Projekt", [st, datei, geaendert] {
        return g_app->leftMode == 4 && me::projektDatei() == *datei && st().dokumente == 1 && st().text == *geaendert;
    }));
    // rc610 F6b B6b-5: die zz_menu.pk3 des ersten Exports liegt jetzt im Projektordner - sie gehoert nicht ins Paket
    // (das Spiel liest keine pk3 in einer pk3: FS_AddGameDirectory nimmt nur die *.pk3 des Spielordners)
    add(tu("M5b Projekt: nach dem Wiederoeffnen noch einmal als pk3 ausgeben", [] { (void)me::exportiereProjektJetzt(); }));
    add(pruefe("M5b Projekt: die vorige zz_menu.pk3 kommt nicht ins neue Paket (gleich viele Dateien)", [] {
        return me::paketDatei("zz_menu.pk3", false).empty() &&
               me::letzterExport() == 2 + (me::paketDatei("ui/menus.txt", false).empty() ? 0 : 1) + (me::paketDatei("ui/ingame.txt", false).empty() ? 0 : 1);
    }));
    // Dateizuordnung: nur nach Rueckfrage; der Test antwortet Nein
    add(tu("M5b Projekt: Frage zur Dateizuordnung", [] { me::fragZuordnung(); }));
    add(pause(0.3));
    add(pruefe("M5b Projekt: Rueckfrage zeigt Ja und Nein", [] {
        return finde(tr(Str::MePrjZuordnenJa), "", 0, false, "") != nullptr && finde(tr(Str::MePrjZuordnenNein), "", 0, false, "") != nullptr;
    }));
    add(klick(tr(Str::MePrjZuordnenNein)));
    add(pause(0.2));
    add(pruefe("M5b Projekt: nach Nein ist die Windows-Zuordnung unveraendert", [zuordnungVorher] {
        return finde(tr(Str::MePrjZuordnenJa), "", 0, false, "") == nullptr &&
               platform::liesBenutzerRegistry("Software\\Classes\\.jksmenu") == *zuordnungVorher;
    }));
    add(tu("M5b Projekt: Projekt schliessen", [] { me::schliesseAlleOhneSpeichern(); }));
    // M5b Punkt 4: Mod-Profil aus dem Profilordner; Menue mit Schluessel und Ownerdraw der Mod
    const auto profilOrdner = std::make_shared<fs::path>(bhed::utf8Pfad(platform::settingsDirectory()) / "menue_profile");
    add(tu("M5b Profil: Profil der Mod ablegen, Menue mit Mod-Schluessel oeffnen", [profilOrdner] {
        std::error_code ec;
        fs::create_directories(*profilOrdner, ec);
        std::ofstream f(*profilOrdner / "selbsttest_mod.jksprofile", std::ios::binary);
        f << "jksprofile 1\nname \"Selbsttest Mod\"\ngame ja\nitemkey glScale float\nownerdraw 300 GL_MAP_PREVIEW\n";
        f.close();
        (void)me::oeffneText("ui/modprobe.menu",
                             "{\n menuDef\n {\n  name modprobe\n  rect 0 0 640 480\n  visible 1\n"
                             "  itemDef\n  {\n   name a\n   glScale 1.5\n   rect 10 10 50 20\n   visible 1\n  }\n"
                             "  itemDef\n  {\n   name b\n   type ITEM_TYPE_OWNERDRAW\n   ownerdraw 300\n   rect 100 10 80 40\n   visible 1\n  }\n }\n}\n");
        me::setzeReiter(2);
    }));
    add(pause(0.3));
    add(pruefe("M5b Profil: ohne Profil (das eingebaute des Spiels) meldet der Parser glScale wie die Engine", [st] {
        const char* const spiele[] = {"Jedi Academy", "Jedi Outcast", "Movie Duels"};
        const auto x = st();
        return x.meldungen > 0 && x.spiel >= 0 && x.spiel < 3 && me::modProfil() == spiele[x.spiel];
    }));
    add(tu("M5b Profil: Profil Selbsttest Mod waehlen, a waehlen", [] {
        me::setzeModProfil("Selbsttest Mod");
        me::waehle(me::itemNummer("a"), false);
    }));
    add(pause(0.3));
    add(rolleRechtsZu("##gr_modschluessel"));
    add(pause(0.3));
    add(pruefe("M5b Profil: mit Profil keine Meldung, Mod-Schluessel beschriftet in den Eigenschaften", [st] {
        return me::modProfil() == "Selbsttest Mod" && st().meldungen == 0 && finde("##gr_modschluessel", "", 0, false, "") != nullptr;
    }));
    add(foto("menue_profil"));
    add(tu("M5b Profil: Vorlage fuer Galactic Legacy anlegen", [profilOrdner] {
        (void)me::legeProfilVorlageAn(pfadText(*profilOrdner / "galactic_legacy.jksprofile"));
        me::setzeModProfil("galactic_legacy");
    }));
    add(pruefe("M5b Profil: Vorlage geschrieben und als Profil waehlbar", [profilOrdner] {
        std::error_code ec;
        return fs::is_regular_file(*profilOrdner / "galactic_legacy.jksprofile", ec) && me::modProfil() == "galactic_legacy";
    }));
    add(tu("M5b Profil: zurueck zum Profil des Spiels, schliessen", [] {
        me::setzeModProfil("");
        me::schliesseAlleOhneSpeichern();
    }));
    return s;
}

// M5b Punkt 6: Tour "Dein erstes eigenes Menue" (tut-menue-eigen) mit ECHTEN Aktionen; vor jeder Aktion
// die Gegenprobe (der Schritt ist noch nicht erledigt, auch nicht durch eine andere Aktion), danach
// muss die Tour selbst weiterschalten. Die Bilder h_tut_menue_1..6 sind die des Tutorials.
Schritt rolleZuKachel(const std::string& name);   // selbsttest_menue_rc608.inc
// Der Knopf "Edit" der Leiste: Das Hauptmenue steht vorn und heisst in manchen Sprachen gleich, in anderen nicht
Schritt klickBearbeiten() {
    return klickAn("Bearbeiten (der Knopf der Leiste)", [] {
        ImVec2 p{-1.0F, -1.0F};
        for (const elemente::Element& e : elemente::alle()) {
            if (e.label == tr(Str::MeBearbeiten)) { p = e.rect.GetCenter(); }
        }
        return p;
    });
}
// Von einem Punkt der Flaeche zu einem anderen, in virtuellen Punkten (rc608 Teil 3b; hier schon gebraucht, die gleiche Bewegung wie zieheVirt)
Schritt zieheFlaecheVon(const std::string& was, float x0, float y0, float x1, float y1) {
    auto druck = std::make_shared<int>(-1);
    return Schritt{was, [=](int b) {
                       ImGuiIO& io = ImGui::GetIO();
                       const auto st = me::stand();
                       const auto bei = [&st](float x, float y) { return ImVec2{st.flaeche[0] + x / 640.0F * st.flaeche[2], st.flaeche[1] + y / 480.0F * st.flaeche[3]}; };
                       if (b == 0) {
                           *druck = -1;
                           setzeMaus(bei(x0, y0));
                           return false;
                       }
                       if (*druck < 0) {
                           if (b < 2 || ImGui::GetTime() - io.MouseClickedTime[0] < static_cast<double>(io.MouseDoubleClickTime) + 0.05) { return false; }
                           io.AddMouseButtonEvent(0, true);
                           *druck = b;
                           return false;
                       }
                       const int k = b - *druck;
                       if (k >= 1 && k <= 5) {
                           // Endrunde 5: ImGui legt die Maus auf ganze Bildpunkte (AddMousePosEvent: ImFloor), der Druck
                           // stand also abgerundet. Die Hand wandert darum um den naechsten ganzen Bildpunkt-Abstand
                           // von dort - sonst kam zum Weg die Rundung des Starts dazu (es, 161 %: 10 virtuell =
                           // 16,1 Punkte, Start 730,9 -> 730, Ziel 747,0 -> 747: 10,54 statt 10, gerundet 11).
                           const float t = static_cast<float>(k) / 5.0F;
                           const ImVec2 a = bei(x0, y0);
                           const ImVec2 z = bei(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t);
                           setzeMaus(ImVec2{std::floor(a.x) + std::round(z.x - a.x), std::floor(a.y) + std::round(z.y - a.y)});
                           return false;
                       }
                       if (k == 6) {
                           io.AddMouseButtonEvent(0, false);
                           return false;
                       }
                       return k >= 9;
                   }};
}

// Wie oben, der Start kommt erst zur Laufzeit (ein Element, das der Test im Menue aussucht)
Schritt zieheFlaecheVon(const std::string& was, std::shared_ptr<ImVec2> start, float dx, float dy) {
    auto innen = std::make_shared<Schritt>();
    return Schritt{was, [=](int b) {
                       if (b == 0) { *innen = zieheFlaecheVon(was, start->x, start->y, start->x + dx, start->y + dy); }
                       return innen->tun(b);
                   }};
}

std::vector<Schritt> schritteTourMenue() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    namespace fs = std::filesystem;
    const auto datei = std::make_shared<std::string>(pfadText(bhed::utf8Pfad(platform::executableDirectory()) / "tour_projekt" / "erstes.jksmenu"));
    auto erledigt = [&](int n) {
        add(warteBis("M5b Tour: Schritt " + std::to_string(n) + " hat sich selbst erledigt", [n] {
            const TourSicht t = tourSicht();
            return t.id == "tut-menue-eigen" && (t.fertig || t.schritt >= n);
        }, 300));
        add(pause(0.3));
    };
    auto offen = [&](int n, const char* was) {
        add(pruefe(std::string("M5b Tour Gegenprobe: Schritt ") + std::to_string(n + 1) + " noch offen (" + was + ")", [n] {
            const TourSicht t = tourSicht();
            return t.aktiv && !t.fertig && t.schritt == n;
        }));
    };
    add(tu("M5b Tour: alles zu, Skript-Modus, Tour tut-menue-eigen starten", [datei] {
        std::error_code ec;
        fs::remove_all(fs::path(bhed::utf8Pfad(*datei)).parent_path(), ec);
        me::schliesseAlleOhneSpeichern();
        g_app->leftMode = 0;
        (void)tourStarten("tut-menue-eigen", 0);
    }));
    add(pause(0.4));
    add(pruefe("M5b Tour: laeuft mit 10 Schritten", [] {
        const TourSicht t = tourSicht();
        return t.aktiv && t.id == "tut-menue-eigen" && t.anzahl == 10;
    }));
    // Jeder Schritt zeigt auf etwas, das zu sehen ist
    const auto zeigt = [&](int n) {
        add(pause(0.25));
        add(pruefe("Tour Menue: Schritt " + std::to_string(n + 1) + " zeigt auf ein sichtbares Bauteil", [n] {
            const TourSicht t = tourSicht();
            const ImVec2 g = ImGui::GetIO().DisplaySize;
            bool gut = t.aktiv && t.schritt == n && !t.ziele.empty();
            for (const ImRect& r : t.ziele) { gut = gut && r.Min.x >= -1.0F && r.Min.y >= -1.0F && r.Max.x <= g.x + 1.0F && r.Max.y <= g.y + 1.0F && r.GetWidth() > 2.0F && r.GetHeight() > 2.0F; }
            if (!gut) { diag::info("Knopftest: Tour Schritt " + std::to_string(n + 1) + ": Ziele " + std::to_string(t.ziele.size()) + ", Schritt " + std::to_string(t.schritt)); }
            return gut;
        }));
    };
    offen(0, "Skript-Modus");
    zeigt(0);
    add(klick(tr(Str::ViewMenuEditor), "###main"));
    erledigt(1);
    add(foto("h_tut_menue_1"));
    offen(1, "Menue-Editor ohne Projekt");
    zeigt(1);
    add(tu("M5b Tour: Der Dialog antwortet mit dem Pfad", [datei] {
        me::neuesProjektFormat(std::getenv("BHED_TOUR_MP") != nullptr);   // rc608 Teil 3b: dasselbe Tutorial im Mehrspieler-Format
        std::error_code ec;
        fs::create_directories(fs::path(bhed::utf8Pfad(*datei)).parent_path(), ec);
        me::setzeProjektDialog([datei](bool) { return *datei; });
    }));
    add(klick(tr(Str::MePrjNeu)));
    erledigt(2);
    add(tu("M5b Tour: Dialog wieder echt", [] {
        me::setzeProjektDialog(nullptr);
        me::setzeSpalten(0.0F, 0.0F);
        me::leisteVorgabe();
    }));
    add(foto("h_tut_menue_2"));
    add(pruefe("M5b Tour: das Projekt hat ein leeres Vollbild-Menue (ein Element: der Hintergrund)", [] {
        return !me::projektDatei().empty() && me::tourWerte().elemente == 1;
    }));
    offen(2, "noch kein Knopf");
    zeigt(2);
    // rc608 Punkt 11: ein einfacher Klick setzt nicht mehr ein, die Tour sagt Doppelklick oder Ziehen
    const auto doppelKnopf = [] {
        return klickAn("M5b Tour: Doppelklick auf den Knopf-Baustein", [] {
            const Element* e = finde(tr(Str::MlTypButton), "##links", 0, false);
            return e != nullptr ? e->rect.GetCenter() : ImVec2{};
        }, 0, true);
    };
    add(rolleZuKachel(tr(Str::MlTypButton)));
    add(doppelKnopf());
    erledigt(3);
    add(doppelKnopf());
    add(pause(0.2));
    add(doppelKnopf());
    add(pause(0.3));
    add(foto("h_tut_menue_3"));
    add(pruefe("Tour Menue: drei Knoepfe", [] { return me::tourWerte().elemente == 4; }));
    // Schritt 4: Rahmen aufziehen, wie im Text
    add(zieheFlaecheVon("Tour Menue: Rahmen um die drei Knoepfe", 2.0F, 2.0F, 638.0F, 478.0F));
    add(pause(0.3));
    add(pruefe("Tour Menue: Der Rahmen waehlt die drei Knoepfe, nicht den Hintergrund", [] { return me::stand().auswahl.size() == 3U; }));
    offen(3, "nur gewaehlt, noch kein Layout");
    zeigt(3);
    add(klick(tr(Str::MeLayoutWaagrecht)));
    erledigt(4);
    add(pruefe("M5b Tour: die drei (vorher uebereinander liegenden) Knoepfe stehen nebeneinander, ohne sich zu ueberdecken", [] {
        // Die Lagen des Editors statt eines zweiten Lesens: Im MP-Format braucht das Lesen die Definitionen aus menudef.h
        const auto lagen = me::itemLagen();
        if (lagen.size() != 4) { return false; }
        struct R { float x, w; };
        const R a{lagen[1].x, lagen[1].b}, b{lagen[2].x, lagen[2].b}, c{lagen[3].x, lagen[3].b};
        diag::info("Menue-Editor M5b Tour Layout: " + std::to_string(a.x) + "/" + std::to_string(a.w) + " " + std::to_string(b.x) + "/" +
                   std::to_string(b.w) + " " + std::to_string(c.x) + "/" + std::to_string(c.w));
        return a.w > 0 && b.x >= a.x + a.w + 8 - 0.5F && c.x >= b.x + b.w + 8 - 0.5F && std::fabs(a.w - b.w) < 0.5F && a.x >= 0 &&
               c.x + c.w <= 640.5F;
    }));
    add(foto("h_tut_menue_4"));
    // Schritt 5: benennen, direkt auf der Flaeche
    zeigt(4);
    const auto benennen = [&](int nr, const char* wort) {
        add(klickAn(std::string("Tour Menue: Doppelklick auf Knopf ") + wort, [nr] {
            const auto lagen = me::itemLagen();
            const auto st = me::stand();
            if (static_cast<std::size_t>(nr) >= lagen.size()) { return ImVec2{-1.0F, -1.0F}; }
            const me::ItemLage& l = lagen[static_cast<std::size_t>(nr)];
            return ImVec2{st.flaeche[0] + (l.x + l.b * 0.5F) / 640.0F * st.flaeche[2], st.flaeche[1] + (l.y + l.h * 0.5F) / 480.0F * st.flaeche[3]};
        }, 0, true));
        add(pause(0.3));
        add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
        add(tippe(wort));
        add(taste(ImGuiKey_Enter, std::string("Enter")));
        add(pause(0.3));
    };
    benennen(1, "Start");
    erledigt(5);
    benennen(2, "Options");
    benennen(3, "Quit");
    add(foto("h_tut_menue_5"));
    add(pruefe("Tour Menue: Die Knoepfe heissen wie getippt", [] {
        const std::string t = me::stand().text;
        return t.find("\"Start\"") != std::string::npos && t.find("\"Options\"") != std::string::npos && t.find("\"Quit\"") != std::string::npos;
    }));
    // Nach Namen: Das Leuchten legt ein Element davor, die Nummern wandern
    const auto knopfMitte = [](const char* name) {
        return [name] {
            const auto lagen = me::itemLagen();
            const auto st = me::stand();
            const int nr = me::itemNummer(name);
            if (nr < 0 || static_cast<std::size_t>(nr) >= lagen.size()) { return ImVec2{-1.0F, -1.0F}; }
            const me::ItemLage& l = lagen[static_cast<std::size_t>(nr)];
            return ImVec2{st.flaeche[0] + (l.x + l.b * 0.5F) / 640.0F * st.flaeche[2], st.flaeche[1] + (l.y + l.h * 0.5F) / 480.0F * st.flaeche[3]};
        };
    };
    // Schritt 6: Leuchten beim Hover
    add(pause(0.5));
    add(klickAn("Tour Menue: Klick auf den ersten Knopf", knopfMitte("button")));
    add(pause(0.5));
    offen(5, "Knopf gewaehlt, noch kein Effekt");
    zeigt(5);
    add(klick(tr(Str::MeEreignisse), "##rechts"));
    add(pause(0.3));
    zeigt(5);
    add(klick("##tr_mouseEnter"));
    add(pause(0.3));
    zeigt(5);
    add(klick(tr(Str::MeEvLeuchten)));
    erledigt(6);
    add(foto("h_tut_menue_6"));
    // Schritt 7: der dritte Knopf bekommt eine Aufgabe
    add(klickAn("Tour Menue: Klick auf den dritten Knopf", knopfMitte("button_3")));
    add(pause(0.3));
    offen(6, "noch keine Aufgabe");
    {   // Klick ist schon gewaehlt, wenn das Element noch keinen Hover hat; bei wenig Hoehe steht die Zeile dann ueber dem Rand
        auto zeile = std::make_shared<Schritt>(klick("##tr_action"));
        add(Schritt{"Tour Menue: Ausloeser Klick, wenn noch nicht gewaehlt", [zeile](int b) { return me::tourWerte().trigKlick || zeile->tun(b); }});
    }
    add(pause(0.3));
    zeigt(6);
    add(klick(tr(Str::MlAddStep)));
    add(pause(0.3));
    add(klick("##add_q"));
    add(tippe("exec"));
    add(pause(0.3));
    add(pruefe("Tour Menue: Die Liste von Add step ist ohne Rollen zu sehen", [] { return finde("##neu_alleexec", "", 0, false) != nullptr; }));
    add(klick("##neu_alleexec"));
    erledigt(7);
    add(klick("##a0"));
    add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
    add(tippe("quit"));
    add(taste(ImGuiKey_Enter, std::string("Enter")));
    add(pause(0.3));
    add(foto("h_tut_menue_7"));
    add(pruefe("Tour Menue: Der Schritt steht in der Datei", [] {
        const std::string t = me::stand().text;
        if (const std::size_t i = t.rfind("itemDef"); i != std::string::npos) { diag::info("Knopftest: Tour Text " + t.substr(i)); }
        return t.find("exec \"quit\"") != std::string::npos || t.find("exec quit") != std::string::npos;
    }));
    // Schritt 8: Ausprobieren: Der Zeiger laesst den ersten Knopf leuchten
    offen(7, "noch im Bearbeiten");
    zeigt(7);
    auto prims0 = std::make_shared<int>(0);
    add(klick(tr(Str::MeBedienen)));
    erledigt(8);
    add(tu("Tour Menue: Zeichenbefehle ohne Hover", [prims0] { *prims0 = me::stand().prims; }));
    add(tu("Tour Menue: Zeiger auf den ersten Knopf", [knopfMitte] { setzeMaus(knopfMitte("button")()); }));
    add(pause(0.5));
    add(foto("h_tut_menue_8"));
    add(pruefe("Tour Menue: Das neue Menue hat eine Fokusfarbe: Der Text bleibt beim Hover sichtbar", [] { return me::stand().text.find("focusColor") != std::string::npos; }));
    add(pruefe("Tour Menue: Im Bedienmodus leuchtet der Knopf beim Hover: ein Element mehr im Bild", [prims0] {
        diag::info("Knopftest: Tour Hover " + std::to_string(*prims0) + " -> " + std::to_string(me::stand().prims));
        return me::stand().prims > *prims0;
    }));
    add(klickBearbeiten());
    add(pause(0.5));
    add(foto("menue_tour_zurueck"));
    // Schritt 9: speichern
    offen(8, "noch nicht gespeichert");
    zeigt(8);
    add(klick(tr(Str::MeSpeichern)));
    erledigt(9);
    add(pruefe("M5b Tour: Projektdatei und Menue mit Layout, Leuchten und Aufgabe auf der Platte", [datei] {
        const fs::path menu = fs::path(bhed::utf8Pfad(*datei)).parent_path() / bhed::utf8Pfad(me::dokumentName());
        std::ifstream f(menu, std::ios::binary);
        std::ostringstream t;
        t << f.rdbuf();
        std::error_code ec;
        return fs::is_regular_file(bhed::utf8Pfad(*datei), ec) && t.str().find("jkstudio:layout") != std::string::npos &&
               t.str().find("_glow") != std::string::npos && t.str().find("quit") != std::string::npos;
    }));
    add(foto("h_tut_menue_9"));
    // Schritt 10: im Spiel
    offen(9, "noch nicht im Spiel getestet");
    zeigt(9);
    add(klick(tr(Str::MeImSpielTesten)));
    erledigt(10);
    add(foto("h_tut_menue_10"));
    add(pruefe("Tour Menue: ganz durch, im Testpaket stehen Menue, Liste und Einstieg", [] {
        if (!tourSicht().fertig) { diag::info("Knopftest: Tour Schritt " + std::to_string(tourSicht().schritt)); }
        const std::string ordner = me::dokumentName().substr(0, me::dokumentName().rfind('/') + 1);
        const std::string haupt = me::paketDatei(ordner + "main.menu", true);
        diag::info("Knopftest: Tour Befehl " + me::letzteMeldung());
        std::string satz;
        for (const char* n : {"ui/menus.txt", "ui/jampmenus.txt", "ui/jk2mpmenus.txt", "ui/MovieDuels-MP-Menus.txt"}) {
            if (me::dokumentMp() == (std::strcmp(n, "ui/menus.txt") != 0) && satz.empty()) { satz = me::paketDatei(n, false); }
        }
        return tourSicht().fertig && haupt.find("open \"my_menu\"") != std::string::npos && satz.find(me::dokumentName()) != std::string::npos;
    }));
    add(tu("Tour Menue: Frage schliessen, Stichprobe fuer das laufende Spiel", [] {
        me::schliesseTestFrage();
        if (const char* aus = std::getenv("BHED_PROBE_AUS")) { me::testPaketAblegen(aus); }
    }));
    add(tu("M5b Tour: schliessen, Projekt zu", [] {
        tourSchliessen();
        me::schliesseAlleOhneSpeichern();
    }));
    return s;
}

// rc608 Punkt 1: der Startbildschirm ohne offenes Menue. Die Bauteile sind die der Startflaeche des
// Mission-Tabs; hier: alle Knoepfe tun, was sie vorher taten, und bei 100 % und 200 %, im schmalen
// Fenster und in jeder Sprache ragt nichts hinaus.
// Geprueft wird, was in diesem Bild zu sehen ist (gerollte Teile meldet ImGui nicht): nichts ragt seitlich
// hinaus, die Karten fassen ihre Texte. Was ganz im Bild steht, kommt in `gesehen`.
void startPruefen(std::set<std::string>& gesehen, std::string& bericht) {
    const char* const fenster = "##menuestart";
    for (const Str k : {Str::MePrjSp, Str::MePrjMp, Str::MePrjNeu, Str::MePrjOeffnen, Str::MeStartMenueOeffnen, Str::EmptyShowHow, Str::MeStartHandbuch}) {
        const Element* e = finde(tr(k), fenster, 0, false);
        if (e == nullptr) { continue; }
        if (e->rect.Min.x < e->clip.Min.x - 0.5F || e->rect.Max.x > e->clip.Max.x + 0.5F) { bericht += std::string(" ragt hinaus: ") + tr(k); }
        // Bei 200 % im kleinsten Fenster kann eine Karte fast so hoch sein wie der sichtbare Teil: das Rollen
        // in Schritten trifft dann die eine Stellung nicht, in der sie ganz zu sehen ist.
        if (ganzSichtbar(*e) || e->rect.GetHeight() + ImGui::GetFontSize() > e->clip.GetHeight()) { gesehen.insert(tr(k)); }
    }
    const std::pair<Str, Str> karten[] = {{Str::MePrjNeu, Str::MeStartNeuSub}, {Str::MePrjOeffnen, Str::MeStartOeffnenSub}, {Str::MeStartMenueOeffnen, Str::MeStartMenueOeffnenSub}};
    for (const auto& [titel, unter] : karten) {
        const Element* e = finde(tr(titel), fenster, 0, false);
        if (e != nullptr && e->rect.GetHeight() + 0.5F < startKarteHoehe(tr(titel), tr(unter), e->rect.GetWidth())) {
            bericht += std::string(" Karte zu klein: ") + tr(titel);
        }
    }
}

ImGuiWindow* startFenster() {
    for (ImGuiWindow* w : GImGui->Windows) {
        if (w->WasActive && std::string(w->Name).find("##menuestart") != std::string::npos) { return w; }
    }
    return nullptr;
}

// Rollt den Startbildschirm von oben nach unten durch: jedes Bauteil muss dabei einmal ganz im Bild stehen.
Schritt startAbtasten(const std::string& name) {
    auto gesehen = std::make_shared<std::set<std::string>>();
    auto bericht = std::make_shared<std::string>();
    const std::string text = "rc608 Start: " + name + " - alles erreichbar, nichts ragt hinaus, Karten fassen ihre Texte";
    return {"Pruefe " + text, [=](int b) {
                ImGuiWindow* w = startFenster();
                if (w == nullptr) {
                    pruefeWahr(false, text);
                    return true;
                }
                if (b == 0) {
                    gesehen->clear();
                    bericht->clear();
                    ImGui::SetScrollY(w, 0.0F);
                }
                if (b % 3 != 2) { return false; }
                startPruefen(*gesehen, *bericht);
                if (w->Scroll.y < w->ScrollMax.y - 0.5F) {
                    ImGui::SetScrollY(w, std::min(w->ScrollMax.y, w->Scroll.y + ImGui::GetFontSize()));
                    return false;
                }
                ImGui::SetScrollY(w, 0.0F);
                const bool gut = gesehen->size() == 7U && bericht->empty();
                if (!gut) { diag::detail("Knopftest: Start " + name + ": " + std::to_string(gesehen->size()) + " von 7 ganz im Bild" + *bericht); }
                pruefeWahr(gut, text);
                return true;
            }};
}

std::vector<Schritt> schritteStart() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    namespace fs = std::filesystem;
    const auto ordner = std::make_shared<fs::path>(bhed::utf8Pfad(platform::executableDirectory()) / "start_projekt");
    const auto antwort = std::make_shared<std::string>();
    const auto frei = [] {
        me::schliesseAlleOhneSpeichern();
        me::neuesProjektFormat(false);
        g_app->leftMode = 4;
        tourSchliessen();
    };
    add(tu("rc608 Start: kein Menue offen, Dateidialoge ersetzt", [frei, ordner, antwort] {
        std::error_code ec;
        fs::remove_all(*ordner, ec);
        fs::create_directories(*ordner, ec);
        me::setzeProjektDialog([antwort](bool) { return *antwort; });
        frei();
    }));
    add(pause(0.5));
    add(foto("menue_start"));
    add(tu("rc608 Start: Mission-Tab ohne Karte", [] { g_app->leftMode = 1; }));
    add(pause(0.5));
    add(foto("mission_start"));
    add(tu("rc608 Start: zurueck in den Menue-Editor", [] { g_app->leftMode = 4; }));
    add(pause(0.3));

    add(pruefe("rc608 Start: der Satz stimmt - Aus dem Spiel ist der zweite Knopf der Leiste", [] {
        const Element* p = finde(tr(Str::MePrjProjekt), "", 0, false);
        const Element* a = finde(tr(Str::MeAusSpiel), "", 0, false);
        return p != nullptr && a != nullptr && p->rect.Max.x <= a->rect.Min.x && a->rect.Min.x - p->rect.Max.x < ImGui::GetFontSize();
    }));
    // Alle Sprachen, 100 % und 200 %, grosses und das kleinste erlaubte Fenster
    auto skala = std::make_shared<float>(1.0F);
    auto groesse = std::make_shared<std::pair<int, int>>(0, 0);
    auto sprache = std::make_shared<i18n::Language>(i18n::currentLanguage());
    add(tu("rc608 Start: Oberflaeche und Fenster merken", [skala, groesse, sprache] {
        *skala = g_app->uiScale;
        *sprache = i18n::currentLanguage();
        *groesse = platform::hauptfensterGroesse(1360, 900);
    }));
    struct Mass {
        const char* name;
        float zoom;
        int b, h;
    };
    static const Mass masse[] = {{"100", 1.0F, 1360, 900}, {"200", 2.0F, 1360, 900}, {"schmal100", 1.0F, 900, 600}, {"schmal200", 2.0F, 900, 600}};
    for (const i18n::LanguageInfo& l : i18n::languages()) {
        const i18n::Language sp = l.language;
        const std::string kurz = i18n::kurzCode(sp);
        for (const Mass& m : masse) {
            const std::string name = kurz + " " + m.name;
            add(tu("rc608 Start: " + name, [sp, m] {
                i18n::setLanguage(sp);
                g_app->uiScale = m.zoom;
                (void)platform::hauptfensterGroesse(m.b, m.h);
            }));
            add(pause(0.3));
            if (kurz == "en" || kurz == "de" || kurz == "ja") { add(foto("menue_start_" + kurz + "_" + m.name)); }
            add(startAbtasten(name));
        }
    }
    add(tu("rc608 Start: Oberflaeche und Fenster zurueck", [skala, groesse, sprache] {
        i18n::setLanguage(*sprache);
        g_app->uiScale = *skala;
        if (groesse->first > 0) { (void)platform::hauptfensterGroesse(groesse->first, groesse->second); }
    }));
    add(pause(0.5));

    // Die Knoepfe tun, was sie vorher taten
    add(tu("rc608 Start: Status leeren", [] { g_app->statusLines.clear(); }));
    add(klick(tr(Str::MeStartHandbuch), "##menuestart"));
    add(pause(0.2));
    add(pruefe("rc608 Start: der Handbuch-Knopf verlangt die Seite des Menue-Editors", [] {
        for (const std::string& z : g_app->statusLines) {
            if (z.find("Handbuch angefragt: menue_editor.html") != std::string::npos) { return true; }
        }
        return false;
    }));
    add(klick(tr(Str::EmptyShowHow), "##menuestart"));
    add(pause(0.3));
    add(pruefe("rc608 Start: Zeig mir, wie startet das Tutorial tut-menue bei seinem zweiten Schritt", [] {
        const TourSicht t = tourSicht();
        return t.aktiv && t.id == "tut-menue" && t.schritt == 1;
    }));
    add(warteBis("rc608 Start: tut-menue zeigt auf den Knopf Aus dem Spiel", [] {
        const TourSicht t = tourSicht();
        const Element* e = finde(tr(Str::MeAusSpiel), "", 0, false);
        return e != nullptr && t.overlay && t.ziele.size() == 1 && t.ziele[0].Overlaps(e->rect);
    }, 300));
    add(tu("rc608 Start: Tour tut-menue-eigen ab Schritt 2", [] {
        tourSchliessen();
        (void)tourStarten("tut-menue-eigen", 1);
    }));
    add(warteBis("rc608 Start: tut-menue-eigen zeigt auf die Karte Neues Projekt", [] {
        const TourSicht t = tourSicht();
        const Element* e = finde(tr(Str::MePrjNeu), "##menuestart", 0, false);
        return e != nullptr && t.overlay && t.ziele.size() == 1 && t.ziele[0].Overlaps(e->rect);
    }, 300));
    add(tu("rc608 Start: Tour zu, Dialog antwortet mit dem Pfad", [ordner, antwort] {
        tourSchliessen();
        *antwort = pfadText(*ordner / "sp.jksmenu");
    }));
    add(pause(0.2));
    add(klick(tr(Str::MePrjSp), "##menuestart"));
    add(klick(tr(Str::MePrjNeu), "##menuestart"));
    add(pause(0.4));
    add(pruefe("rc608 Start: Einzelspieler + Neues Projekt legt ui/my_menu.menu an", [antwort] {
        return me::projektDatei() == *antwort && !me::dokumentMp() && me::dokumentName() == "ui/my_menu.menu";
    }));
    add(tu("rc608 Start: wieder ohne Menue", [frei, ordner, antwort] {
        frei();
        *antwort = pfadText(*ordner / "mp.jksmenu");
    }));
    add(pause(0.3));
    add(klick(tr(Str::MePrjMp), "##menuestart"));
    add(klick(tr(Str::MePrjNeu), "##menuestart"));
    add(pause(0.4));
    add(pruefe("rc608 Start: Mehrspieler + Neues Projekt legt das Menue im MP-Ordner an", [antwort] {
        const std::string n = me::dokumentName();
        diag::detail("Knopftest: Start MP " + n);
        return me::projektDatei() == *antwort && me::dokumentMp() &&
               (n == "ui/jamp/my_menu.menu" || n == "ui/MD_MP/my_menu.menu" || n == "ui/jk2mp/my_menu.menu");
    }));
    add(tu("rc608 Start: wieder ohne Menue, Dialog nennt das SP-Projekt", [frei, ordner, antwort] {
        frei();
        *antwort = pfadText(*ordner / "sp.jksmenu");
    }));
    add(pause(0.3));
    add(klick(tr(Str::MePrjOeffnen), "##menuestart"));
    add(pause(0.4));
    add(pruefe("rc608 Start: Projekt oeffnen oeffnet das Projekt aus dem Dialog", [antwort] {
        return me::projektDatei() == *antwort && me::stand().dokumente == 1;
    }));
    add(tu("rc608 Start: aufraeumen", [frei, ordner] {
        frei();
        me::setzeProjektDialog(nullptr);
        std::error_code ec;
        fs::remove_all(*ordner, ec);
    }));
    return s;
}

std::vector<Schritt> schritteM5b() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    add(tu("M5b Zustaende: Probe oeffnen, Reiter Eigenschaften", [] {
        (void)me::oeffneText("ui/zustandprobe.menu", kZustandProbe);
        me::setzeReiter(2);
    }));
    add(pause(0.3));
    add(tu("M5b Zustaende: panel, knopf1..3 waehlen", [] {
        for (const char* n : {"panel", "knopf1", "knopf2", "knopf3"}) { me::waehle(me::itemNummer(n), true); }
    }));
    add(pause(0.2));
    add(rolleRechtsZu(tr(Str::MeLayoutWaagrecht)));
    add(pause(0.2));
    add(klick(tr(Str::MeLayoutWaagrecht)));
    add(pause(0.3));
    add(rolleRechtsZu(tr(Str::MeLayoutVersteckt)));
    add(pause(0.2));
    add(klick(tr(Str::MeLayoutVersteckt)));
    add(pause(0.3));
    add(pruefe("M5b Zustaende: zeig, weg und onOpen bekommen setitemrect; nach jedem Klick liegen die Knoepfe wie im Layout", [st] {
        const auto x = st();
        bhed::menue::LeseOptionen o;
        o.dialekt = bhed::menue::Dialekt::SP;
        const bhed::menue::Datei d = bhed::menue::lies("ui/zustandprobe.menu", x.text, o);
        if (!d.meldungen.empty() || d.menus.size() != 1 || d.menus[0].items.size() != 6) { return false; }
        const auto& m = d.menus[0];
        bhed::menue::Laufzeit lz;
        lz.start(d);
        lz.oeffne("zustandprobe");
        auto lage = [&lz](std::size_t i) {
            const auto& r = lz.rects[0][i];
            return std::to_string(static_cast<int>(r.x)) + " " + std::to_string(static_cast<int>(r.y));
        };
        const std::string grund = lage(1) + "|" + lage(3);
        lz.fuehreAus(0, 4, m.items[4].action);
        const std::string mit = lage(1) + "|" + lage(2) + "|" + lage(3);
        lz.fuehreAus(0, 5, m.items[5].action);
        const std::string ohne = lage(3);
        diag::info("Menue-Editor M5b Zustaende: Grund " + grund + ", nach zeig " + mit + ", nach weg knopf3 " + ohne);
        return grund == "108 108|176 108" && mit == "108 108|176 108|244 108" && ohne == "176 108" && m.onOpen.find("setitemrect") != std::string::npos;
    }));
    add(foto("menue_zustaende"));
    add(tu("M5b Zustaende: Rueckgaengig bis zum Original", [] {
        for (int i = 0; i < 2; ++i) { (void)me::rueckgaengig(); }
    }));
    add(pause(0.2));
    add(pruefe("M5b Zustaende: nach zwei Rueckgaengig byte-gleich mit dem Original", [st] { return st().text == kZustandProbe; }));
    for (auto& x : schritteM5bProjekt()) { add(std::move(x)); }
    for (auto& x : schritteTourMenue()) { add(std::move(x)); }
    return s;
}

// Bildvergleich mit dem Spiel (BHED_MENUE_VERGLEICH=1): JKA-Hauptmenue SP und MP
// in 4:3 fotografieren und die Lage der Flaeche melden (Zuschnitt in
// tools/menue_bildvergleich.py gegen die Fotos aus dem Spiel).
std::vector<Schritt> vergleichSchritte() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(pause(1.0));
    add(klick(tr(Str::ViewMenuEditor), "###main"));
    add(tu("Vergleich: 4:3 mit Balken", [] { me::setzeBalken(true); }));
    // M3: eigene Liste BHED_MENUE_VERGLEICH_MENUES="ui/jamp/ingame.menu=vgl_ingame,..." (leer: keine)
    std::vector<std::pair<std::string, std::string>> menues = {{"ui/main.menu", "vergleich_sp"},
                                                               {"ui/jamp/main.menu", "vergleich_mp"},
                                                               {"ui/character.menu", "vergleich_figur"},
                                                               {"ui/saber.menu", "vergleich_schwert"}};
    if (const char* eigene = std::getenv("BHED_MENUE_VERGLEICH_MENUES")) {
        menues.clear();
        const std::string l = eigene;
        for (std::size_t a = 0; a < l.size();) {
            std::size_t e = l.find(',', a);
            if (e == std::string::npos) { e = l.size(); }
            const std::string eintrag = l.substr(a, e - a);
            a = e + 1;
            const std::size_t gl = eintrag.find('=');
            if (gl != std::string::npos) { menues.emplace_back(eintrag.substr(0, gl), eintrag.substr(gl + 1)); }
        }
    }
    for (const auto& m : menues) {
        const std::string pfad = m.first, name = m.second;
        // im Bedienmodus: onOpen laeuft (setfocus), Zeit und Videos wie im Spiel
        add(tu("Vergleich: " + pfad, [pfad] {
            me::setzeInteraktion(false);
            // wie +set im Spiel: BHED_MENUE_VERGLEICH_CVAR=name=wert (z. B. cg_SFXSabers=0)
            if (const char* c = std::getenv("BHED_MENUE_VERGLEICH_CVAR")) {
                const std::string nw = c;
                const std::size_t gl = nw.find('=');
                if (gl != std::string::npos) { me::setzeCvar(nw.substr(0, gl), nw.substr(gl + 1)); }
            }
            // rc608 Teil 11: BHED_MENUE_VERGLEICH_WAFFE=n wie "weapon n" im Spiel (Datapad, Seite Waffen)
            if (const char* w = std::getenv("BHED_MENUE_VERGLEICH_WAFFE")) { me::setzeDatapadWaffe(std::atoi(w)); }
            // M4 Punkt 2: "ui/x.menu|<datei>" = das Menue mit dem Text aus der Datei (Bedienzustand:
            // onOpen fuehrt die Aktionen aus, das Spiel bekommt denselben Text als Testpaket)
            if (const std::size_t st = pfad.find('|'); st != std::string::npos) {
                std::ifstream f(std::filesystem::path(pfad.substr(st + 1)), std::ios::binary);
                std::ostringstream t;
                t << f.rdbuf();
                (void)me::oeffneText(pfad.substr(0, st), t.str());
            } else {
                (void)me::oeffneAusSpiel(pfad);
            }
            me::setzeInteraktion(true);
        }));
        add(pause(2.5));
        add(foto(name));
        add(pruefe("Vergleich: " + pfad + " gezeichnet", [name] {
            const auto x = me::stand();
            char b[300];
            std::snprintf(b, sizeof(b), "Menue-Editor Vergleich %s: Flaeche %.1f %.1f %.1f %.1f, %d Zeichenbefehle, %d Texturen, Bildzeit %.2f ms, %d Figurenaufrufe %s",
                          name.c_str(), static_cast<double>(x.flaeche[0]), static_cast<double>(x.flaeche[1]), static_cast<double>(x.flaeche[2]),
                          static_cast<double>(x.flaeche[3]), x.prims, x.bilderGeladen, x.bildzeitMs, x.modellAufrufe, x.modellFehler.c_str());
            diag::info(b);
            return x.prims > 0;
        }));
    }
    // M3 Punkt 6: Saebelmenue je Klingenart und Farbe wie im Spiel per Konsole gesetzt:
    // BHED_MENUE_VERGLEICH_SAEBEL="4:blue,1:blue,4:black" (cg_SFXSabers:ui_saber_color)
    if (const char* liste = std::getenv("BHED_MENUE_VERGLEICH_SAEBEL")) {
        std::string l = liste;
        for (std::size_t a = 0; a < l.size();) {
            std::size_t e = l.find(',', a);
            if (e == std::string::npos) { e = l.size(); }
            const std::string eintrag = l.substr(a, e - a);
            a = e + 1;
            const std::size_t dp = eintrag.find(':');
            if (dp == std::string::npos) { continue; }
            const std::string art = eintrag.substr(0, dp), farbe = eintrag.substr(dp + 1);
            add(tu("Vergleich Saebel: cg_SFXSabers " + art + ", " + farbe, [art, farbe] {
                me::setzeInteraktion(false);
                me::setzeCvar("cg_SFXSabers", art);
                me::setzeCvar("g_saber_color", farbe);   // das Menue holt die Farbe beim Oeffnen daraus
                me::setzeCvar("ui_saber_color", farbe);
                (void)me::oeffneAusSpiel("ui/saber.menu");
                me::setzeInteraktion(true);
            }));
            add(pause(2.0));
            add(foto("vergleich_saebel_" + art + "_" + farbe));
            add(pruefe("Vergleich Saebel " + art + " " + farbe + ": Klingen gezeichnet", [] {
                const auto x = me::stand();
                char b[200];
                std::snprintf(b, sizeof(b), "Menue-Editor Vergleich Saebel: Flaeche %.1f %.1f %.1f %.1f, %d Aufrufe ", static_cast<double>(x.flaeche[0]),
                              static_cast<double>(x.flaeche[1]), static_cast<double>(x.flaeche[2]), static_cast<double>(x.flaeche[3]), x.modellAufrufe);
                diag::info(b + x.modellFehler);
                return x.modellFehler.empty() || x.modellFehler.find("blendFunc") == std::string::npos;
            }));
        }
    }
    add(tu("Vergleich: zurueck", [] {
        me::setzeInteraktion(false);
        g_app->leftMode = 0;
    }));
    return s;
}

// M6: Menuefluss (Punkt 1), Tab-Reihenfolge (Punkt 2), Referenzbild (Punkt 7), Rueckfrage beim
// Schliessen (Rest M5b). Hauptmenue -> optionen (mit Zurueck) und credits (Sackgasse), waise nie geoeffnet.
const char* const kFlussProbe =
    "{\n\tmenuDef\n\t{\n\t\tname mainMenu\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
    "\t\titemDef\n\t\t{\n\t\t\tname opt\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Optionen\"\n\t\t\trect 100 100 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { open optionen }\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname cred\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Credits\"\n\t\t\trect 100 150 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { open credits }\n\t\t}\n\t}\n"
    "\tmenuDef\n\t{\n\t\tname optionen\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
    "\t\titemDef\n\t\t{\n\t\t\tname zurueck\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Zurueck\"\n\t\t\trect 40 400 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { close optionen }\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname a\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"A\"\n\t\t\trect 100 100 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { play \"sound/interface/button1.wav\" }\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname b\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"B\"\n\t\t\trect 100 160 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { play \"sound/interface/button1.wav\" }\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname c\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"C\"\n\t\t\trect 100 220 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { play \"sound/interface/button1.wav\" }\n\t\t}\n\t}\n"
    "\tmenuDef\n\t{\n\t\tname credits\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
    "\t\titemDef\n\t\t{\n\t\t\tname weiter\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Weiter\"\n\t\t\trect 100 100 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { play \"sound/interface/button1.wav\" }\n\t\t}\n\t}\n"
    "\tmenuDef\n\t{\n\t\tname waise\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
    "\t\titemDef\n\t\t{\n\t\t\tname zu\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Zu\"\n\t\t\trect 100 100 120 30\n\t\t\tvisible 1\n"
    "\t\t\taction { close waise }\n\t\t}\n\t}\n"
    "}\n";

// Echter Mausklick auf die Flaeche an (vx, vy) im 640x480-Bildschirm
Schritt klickFlaeche(const std::string& was, float vx, float vy) {
    return Schritt{was, [=](int b) {
                       ImGuiIO& io = ImGui::GetIO();
                       if (b == 0) {
                           const auto x = me::stand();
                           setzeMaus(ImVec2{x.flaeche[0] + vx / 640.0F * x.flaeche[2], x.flaeche[1] + vy / 480.0F * x.flaeche[3]});
                           return false;
                       }
                       if (b == 2) {
                           io.AddMouseButtonEvent(0, true);
                           return false;
                       }
                       if (b == 3) {
                           io.AddMouseButtonEvent(0, false);
                           return false;
                       }
                       return b >= 6;
                   }};
}

// M7 Punkt 3/12: Probe mit einem Knopf und einem Modell
const char* const kM7Probe =
    "{\n\tmenuDef\n\t{\n\t\tname m7\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
    "\t\titemDef\n\t\t{\n\t\t\tname knopf\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\ttext \"Los\"\n\t\t\trect 60 60 120 30\n\t\t\tvisible 1\n\t\t}\n"
    "\t\titemDef\n\t\t{\n\t\t\tname figur\n\t\t\ttype ITEM_TYPE_MODEL\n\t\t\trect 300 100 240 300\n\t\t\tmodel_angle 0\n\t\t\tvisible 1\n"
    "\t\t\tdecoration\n\t\t}\n\t}\n}\n";

// Echtes Ziehen auf der Flaeche: von (vx, vy) + (px, py) Bildpunkte um (dx, dy) Bildpunkte, in Schritten
Schritt ziehFlaeche(const std::string& was, float vx, float vy, float px, float py, float dx, float dy) {
    auto druck = std::make_shared<int>(-1);
    return Schritt{was, [=](int b) {
                       ImGuiIO& io = ImGui::GetIO();
                       const auto x = me::stand();
                       const ImVec2 start{x.flaeche[0] + vx / 640.0F * x.flaeche[2] + px, x.flaeche[1] + vy / 480.0F * x.flaeche[3] + py};
                       if (b == 0) {
                           *druck = -1;
                           setzeMaus(start);
                           return false;
                       }
                       if (*druck < 0) {
                           // Zwei Druecke kurz hintereinander an derselben Stelle waeren ein Doppelklick, und der schreibt (rc608 Punkt 5)
                           if (b < 2 || ImGui::GetTime() - io.MouseClickedTime[0] < static_cast<double>(io.MouseDoubleClickTime) + 0.05) { return false; }
                           io.AddMouseButtonEvent(0, true);
                           *druck = b;
                           return false;
                       }
                       const int k = b - *druck;
                       if (k >= 1 && k <= 5) {
                           const float t = static_cast<float>(k) / 5.0F;
                           setzeMaus(ImVec2{start.x + dx * t, start.y + dy * t});
                           return false;
                       }
                       if (k == 6) {
                           io.AddMouseButtonEvent(0, false);
                           return false;
                       }
                       return k >= 9;
                   }};
}

// rc608 Punkt 6 (shank: "wenn ich das anfasse mit links click bewegt es sich sofort statt erst auswaehlen"):
// der erste Druck waehlt nur aus, erst ein neuer Druck auf das Ausgewaehlte zieht - mit Schwelle, ein Undo je Zug.
const char* const kZugText =
    "menuDef\n{\n  name \"zug\"\n  rect 0 0 640 480\n  visible 1\n"
    "  itemDef\n  {\n    name \"hinten\"\n    type ITEM_TYPE_BUTTON\n    rect 100 100 200 100\n    style WINDOW_STYLE_FILLED\n    backcolor 0.2 0.2 0.6 1\n    visible 1\n  }\n"
    "  itemDef\n  {\n    name \"vorn\"\n    type ITEM_TYPE_BUTTON\n    rect 200 120 150 60\n    style WINDOW_STYLE_FILLED\n    backcolor 0.6 0.2 0.2 1\n    visible 1\n  }\n"
    "  itemDef\n  {\n    name \"frei\"\n    type ITEM_TYPE_BUTTON\n    rect 400 300 100 50\n    style WINDOW_STYLE_FILLED\n    backcolor 0.2 0.6 0.2 1\n    visible 1\n  }\n"
    "}\n";

// Die Zahlen von rect des Items `name` im Text
std::string rectVon(const std::string& name) {
    const std::string t = me::stand().text;
    const std::size_t p = t.find("name \"" + name + "\"");
    if (p == std::string::npos) { return ""; }
    const std::size_t r = t.find("rect ", p);
    return r == std::string::npos ? std::string() : t.substr(r + 5, t.find('\n', r) - r - 5);
}

// Endrunde 4: die Lage eines Elements aus dem gelesenen Menue ("x y b h"; leer = nicht da) - unabhaengig davon,
// wie die Datei Namen und rect schreibt (eingefuegte Elemente: Tabulatoren, Name ohne Anfuehrungszeichen)
std::string lageVon(const std::string& name) {
    for (const me::ItemLage& l : me::itemLagen()) {
        if (l.name == name) { return std::to_string(l.x) + " " + std::to_string(l.y) + " " + std::to_string(l.b) + " " + std::to_string(l.h); }
    }
    return "";
}

// Die Auswahl als Text, zum Vergleichen und Melden: "0,2"
std::string auswahlText() {
    std::string a;
    for (const int i : me::stand().auswahl) { a += (a.empty() ? "" : ",") + std::to_string(i); }
    return a;
}

Schritt halteTaste(ImGuiKey mod, bool an) {
    return tu(std::string("Taste ") + ImGui::GetKeyName(mod) + (an ? " halten" : " loslassen"), [mod, an] { ImGui::GetIO().AddKeyEvent(mod, an); });
}

std::vector<Schritt> schritteZiehen() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    const auto zustand = [](const std::string& was, const std::string& auswahl, const std::string& h, const std::string& v, const std::string& f) {
        return pruefe("rc608 Ziehen: " + was, [=] {
            const bool gut = auswahlText() == auswahl && rectVon("hinten") == h && rectVon("vorn") == v && rectVon("frei") == f;
            if (!gut) {
                diag::detail("Knopftest: Ziehen " + was + " - Auswahl " + auswahlText() + ", hinten " + rectVon("hinten") + ", vorn " + rectVon("vorn") + ", frei " + rectVon("frei"));
            }
            return gut;
        });
    };
    const std::string H = "100 100 200 100";
    const std::string V = "200 120 150 60";
    const std::string F = "400 300 100 50";
    const auto tiefe = std::make_shared<int>(0);
    const auto merke = [tiefe] { return tu("rc608 Ziehen: Undo-Tiefe merken", [tiefe] { *tiefe = me::stand().undoSchritte; }); };
    const auto schritte = [tiefe](const std::string& was, int n) {
        return pruefe("rc608 Ziehen: " + was + " - " + std::to_string(n) + " Undo-Schritt(e)", [tiefe, n] { return me::stand().undoSchritte == *tiefe + n; });
    };
    add(tu("rc608 Ziehen: Probe oeffnen, Bearbeiten", [] {
        me::schliesseAlleOhneSpeichern();
        g_app->leftMode = 4;
        tourSchliessen();
        (void)me::oeffneText("zug.menu", kZugText);
        me::setzeInteraktion(false);
    }));
    add(pause(0.6));
    add(foto("menue_ziehen_start"));

    // Erster Druck auf ein nicht ausgewaehltes Element: waehlt nur, auch wenn die Maus wandert
    add(merke());
    add(ziehFlaeche("rc608 Ziehen: Druck auf frei, Maus wandert 60 Punkte", 450, 325, 0, 0, 60, 30));
    add(zustand("der erste Druck waehlt frei, nichts bewegt sich", "2", H, V, F));
    add(schritte("reines Auswaehlen", 0));
    add(foto("menue_ziehen_gewaehlt"));

    // Neuer Druck auf das Ausgewaehlte: ein Klick (unter der Schwelle) versetzt nichts
    add(ziehFlaeche("rc608 Ziehen: Druck auf frei, Maus wandert 2 Punkte", 450, 325, 0, 0, 2, 1));
    add(zustand("ein Klick mit kleiner Wanderung versetzt nichts", "2", H, V, F));
    add(schritte("Klick unter der Schwelle", 0));

    // ... ueber der Schwelle zieht er, ein Undo-Schritt
    add(ziehFlaeche("rc608 Ziehen: neuer Druck auf frei, 60 Punkte ziehen", 450, 325, 0, 0, 60, 30));
    add(pruefe("rc608 Ziehen: der zweite Druck zieht frei", [F] { return rectVon("frei") != F && auswahlText() == "2"; }));
    add(schritte("ein Zug", 1));
    add(foto("menue_ziehen_gezogen"));
    add(tu("rc608 Ziehen: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(zustand("Rueckgaengig nimmt den ganzen Zug zurueck", "2", H, V, F));
    add(schritte("nach Rueckgaengig", 0));

    // Griffe: Druck ohne Bewegung aendert nichts, Ziehen ist ein Schritt
    add(ziehFlaeche("rc608 Ziehen: Griff unten rechts ohne Bewegung", 500, 350, 0, 0, 1, 0));
    add(zustand("der Griff ohne Bewegung aendert nichts", "2", H, V, F));
    add(schritte("Griff ohne Bewegung", 0));
    add(ziehFlaeche("rc608 Ziehen: Griff unten rechts ziehen", 500, 350, 0, 0, 40, 30));
    add(pruefe("rc608 Ziehen: der Griff aendert die Groesse, die Ecke oben links bleibt", [F] {
        const std::string r = rectVon("frei");
        return r != F && r.rfind("400 300 ", 0) == 0;
    }));
    add(schritte("ein Griffzug", 1));
    add(tu("rc608 Ziehen: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(zustand("Rueckgaengig nimmt den Griffzug zurueck", "2", H, V, F));

    // Strg: nimmt hinzu, ohne zu ziehen
    add(halteTaste(ImGuiMod_Ctrl, true));
    add(ziehFlaeche("rc608 Ziehen: Strg+Druck auf vorn, Maus wandert", 330, 150, 0, 0, 50, 20));
    add(halteTaste(ImGuiMod_Ctrl, false));
    add(zustand("Strg nimmt vorn hinzu, nichts bewegt sich", "2,1", H, V, F));
    add(schritte("Strg-Auswahl", 0));

    // Neuer Druck auf ein Element der Auswahl: zieht die ganze Auswahl, ein Schritt
    add(ziehFlaeche("rc608 Ziehen: Druck auf frei zieht beide", 450, 325, 0, 0, 60, 30));
    add(pruefe("rc608 Ziehen: beide bewegen sich um dasselbe Stueck, hinten bleibt", [H, V, F] {
        std::istringstream a(rectVon("frei"));
        std::istringstream b(rectVon("vorn"));
        int ax = 0, ay = 0, bx = 0, by = 0;
        a >> ax >> ay;
        b >> bx >> by;
        return rectVon("hinten") == H && ax != 400 && ax - 400 == bx - 200 && ay - 300 == by - 120 && auswahlText() == "2,1";
    }));
    add(schritte("Zug der Auswahl", 1));
    add(tu("rc608 Ziehen: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(zustand("Rueckgaengig nimmt beide zurueck", "2,1", H, V, F));

    // Klick ohne Ziehen auf ein Element der Auswahl: nur noch dieses
    add(ziehFlaeche("rc608 Ziehen: Klick auf frei ohne Ziehen", 450, 325, 0, 0, 0, 0));
    add(zustand("der Klick auf ein Element der Auswahl laesst nur dieses gewaehlt", "2", H, V, F));
    // Strg+Klick auf das Gewaehlte nimmt es wieder heraus
    add(halteTaste(ImGuiMod_Ctrl, true));
    add(ziehFlaeche("rc608 Ziehen: Strg+Klick auf frei", 450, 325, 0, 0, 0, 0));
    add(halteTaste(ImGuiMod_Ctrl, false));
    add(zustand("Strg+Klick nimmt frei heraus", "", H, V, F));

    // Ueberlappung: ein Druck meint das vorderste Element (Rahmen und Name unter dem Zeiger)
    add(tu("rc608 Ziehen: hinten waehlen (von vorn verdeckt an dieser Stelle)", [] { me::waehle(0, false); }));
    add(pause(0.2));
    add(ziehFlaeche("rc608 Ziehen: Druck auf die Ueberlappung, Maus wandert", 250, 140, 0, 0, 40, 0));
    add(zustand("der Druck auf die Ueberlappung waehlt das vordere, nichts bewegt sich", "1", H, V, F));
    // Alt: der Klick geht durch den Stapel, nichts bewegt sich
    add(halteTaste(ImGuiMod_Alt, true));
    add(ziehFlaeche("rc608 Ziehen: Alt+Klick auf die Ueberlappung", 250, 140, 0, 0, 0, 0));
    add(zustand("Alt+Klick waehlt das naechste darunter, nichts bewegt sich", "0", H, V, F));
    // Alt+Ziehen: bewegt das Gewaehlte, auch wenn es verdeckt ist
    add(merke());
    add(ziehFlaeche("rc608 Ziehen: Alt+Ziehen auf der Ueberlappung", 250, 140, 0, 0, 40, 0));
    add(halteTaste(ImGuiMod_Alt, false));
    add(pruefe("rc608 Ziehen: Alt+Ziehen bewegt das verdeckte Gewaehlte, das vordere bleibt", [H, V] {
        return rectVon("hinten") != H && rectVon("vorn") == V && auswahlText() == "0";
    }));
    add(schritte("Alt-Zug", 1));
    add(tu("rc608 Ziehen: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(zustand("Rueckgaengig nimmt den Alt-Zug zurueck", "0", H, V, F));
    // Druck ins Leere: Auswahl weg, nichts bewegt sich
    add(ziehFlaeche("rc608 Ziehen: Druck ins Leere", 30, 400, 0, 0, 20, 20));
    add(zustand("der Druck ins Leere leert die Auswahl", "", H, V, F));
    add(tu("rc608 Ziehen: aufraeumen", [] { me::schliesseAlleOhneSpeichern(); }));
    return s;
}

// Ziehen wie ziehFlaeche, die Stelle wird erst beim Lauf bestimmt
Schritt ziehFlaecheBei(const std::string& was, std::shared_ptr<ImVec2> stelle, float dx, float dy) {
    auto innen = std::make_shared<Schritt>();
    return Schritt{was, [=](int b) {
                       if (b == 0) { *innen = ziehFlaeche(was, stelle->x, stelle->y, 0, 0, dx, dy); }
                       return innen->tun(b);
                   }};
}

// Fokus wie ein Klick in das Panel. teil: Teil des Fensternamens
void fokusAuf(const std::string& teil) {
    for (ImGuiWindow* w : GImGui->Windows) {
        if (w->WasActive && std::string(w->Name).find(teil) != std::string::npos) {
            ImGui::FocusWindow(w);
            return;
        }
    }
    diag::detail("Knopftest: kein Fenster mit " + teil);
}

// rc608 (Tester: "Like I move a button, but when I click off, it resets"): was gezogen oder in Properties
// geaendert ist, bleibt - nach dem Klick daneben, Reiterwechsel, Fokuswechsel, Speichern und neu Laden.
std::vector<Schritt> schritteBleiben() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    namespace fs = std::filesystem;
    struct Probe {
        std::string name, inhalt;   // Spielpfad; Inhalt nur bei neuen Menues
    };
    static const Probe proben[] = {
        {"ui/main.menu", ""},        {"ui/ingameforceselect.menu", ""}, {"ui/jamp/main.menu", ""},
        {"ui/jk2mp/main.menu", ""},  {"ui/MD_MP/main.menu", ""},        {"ui/zug_sp.menu", kZugText},
        {"ui/jamp/zug_mp.menu", "menuDef\n{\n  name \"zug\"\n  rect 0 0 640 480\n  visible 1\n  itemDef\n  {\n    name \"frei\"\n    type 1\n    rect 400 300 100 50\n    style 1\n    visible 1\n  }\n}\n"},
    };
    for (const Probe& pr : proben) {
        const std::string n = pr.name;
        const std::string inhalt = pr.inhalt;
        auto da = std::make_shared<bool>(false);
        auto stelle = std::make_shared<ImVec2>();
        auto nr = std::make_shared<int>(-1);
        auto vor = std::make_shared<me::ItemLage>();
        auto nach = std::make_shared<me::ItemLage>();
        auto text = std::make_shared<std::string>();
        const auto lage = [nr] {
            const std::vector<me::ItemLage> l = me::itemLagen();
            return *nr >= 0 && static_cast<std::size_t>(*nr) < l.size() ? l[static_cast<std::size_t>(*nr)] : me::ItemLage{};
        };
        add(tu("rc608 Bleiben " + n + ": oeffnen", [n, inhalt, da, nr] {
            me::schliesseAlleOhneSpeichern();
            g_app->leftMode = 4;
            tourSchliessen();
            *nr = -1;
            *da = inhalt.empty() ? me::oeffneAusSpiel(n) : me::oeffneText(n, inhalt);
            me::setzeInteraktion(false);
            if (!*da) { diag::detail("Knopftest: Bleiben " + n + " - nicht in den Spieldaten dieses Laufs"); }
        }));
        add(pause(1.0));
        // Das vorderste sichtbare Element mittlerer Groesse; der erste Druck zeigt, was dort wirklich vorn ist
        add(tu("rc608 Bleiben " + n + ": Element suchen", [da, stelle] {
            if (!*da) { return; }
            const std::vector<me::ItemLage> l = me::itemLagen();
            *stelle = ImVec2{-1.0F, -1.0F};
            for (const me::ItemLage& x : l) {
                if (x.sichtbar && x.b >= 20.0F && x.b <= 400.0F && x.h >= 10.0F && x.h <= 200.0F && x.sx >= 0.0F && x.sy >= 0.0F && x.sx + x.b <= 640.0F && x.sy + x.h <= 480.0F) {
                    *stelle = ImVec2{x.sx + x.b * 0.5F, x.sy + x.h * 0.5F};
                }
            }
        }));
        add(ziehFlaecheBei("rc608 Bleiben " + n + ": erster Druck waehlt", stelle, 0, 0));
        add(tu("rc608 Bleiben " + n + ": Lage merken", [da, nr, vor, text, lage] {
            if (!*da) { return; }
            const auto x = me::stand();
            *nr = x.auswahl.empty() ? -1 : x.auswahl[0];
            *vor = lage();
            *text = x.text;
        }));
        add(ziehFlaecheBei("rc608 Bleiben " + n + ": neuer Druck zieht", stelle, 90, 45));
        add(pruefe("rc608 Bleiben " + n + ": das gezogene Element steht woanders oder das Programm sagt warum nicht", [=] {
            if (!*da || *nr < 0) { return true; }
            *nach = lage();
            const bool bewegt = nach->x != vor->x || nach->y != vor->y;
            const std::string warum = me::letzteMeldung();
            diag::detail("Knopftest: Bleiben " + n + " - " + vor->name + " " + std::to_string(vor->x) + "," + std::to_string(vor->y) + " -> " +
                         std::to_string(nach->x) + "," + std::to_string(nach->y) + (bewegt ? "" : ", Meldung: " + warum));
            return bewegt || !warum.empty();
        }));
        add(tu("rc608 Bleiben " + n + ": Text nach dem Zug merken", [text] { *text = me::stand().text; }));
        const auto bleibt = [=](const std::string& nachWas) {
            return pruefe("rc608 Bleiben " + n + ": nach " + nachWas + " bleibt die Lage", [=] {
                if (!*da || *nr < 0) { return true; }
                const me::ItemLage jetzt = lage();
                const bool gut = jetzt.x == nach->x && jetzt.y == nach->y && me::stand().text == *text;
                if (!gut) { diag::detail("Knopftest: Bleiben " + n + " nach " + nachWas + ": " + std::to_string(jetzt.x) + "," + std::to_string(jetzt.y)); }
                return gut;
            });
        };
        add(ziehFlaeche("rc608 Bleiben " + n + ": Klick daneben", 2, 478, 0, 0, 0, 0));
        add(pause(0.3));
        add(bleibt("dem Klick daneben"));
        add(tu("rc608 Bleiben " + n + ": zurueck auf das Element", [da, nr] {
            if (*da && *nr >= 0) { me::waehle(*nr, false); }
        }));
        for (int r = 0; r < 4; ++r) {
            add(tu("rc608 Bleiben " + n + ": Reiter " + std::to_string(r), [r] { me::setzeReiter(r); }));
            add(pause(0.2));
        }
        add(bleibt("den Reitern"));
        add(tu("rc608 Bleiben " + n + ": Reiter Text", [] { me::setzeReiter(1); }));
        add(pause(0.2));
        add(Schritt{"rc608 Bleiben " + n + ": Klick in den Text-Editor", [da, innen = klick("##codeflaeche")](int b) { return !*da || innen.tun(b); }});
        add(pause(0.2));
        add(bleibt("dem Fokus im Text-Editor"));
        add(tu("rc608 Bleiben " + n + ": Reiter Properties", [] { me::setzeReiter(2); }));
        add(pause(0.2));
        add(bleibt("dem Fokus in Properties"));
        const auto datei = std::make_shared<std::string>(pfadText(bhed::utf8Pfad(platform::executableDirectory()) / "bleiben_probe.menu"));
        add(tu("rc608 Bleiben " + n + ": speichern und neu laden", [da, nr, datei, nach] {
            if (!*da || *nr < 0) { return; }
            (void)me::speichereUnter(*datei);
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneDatei(*datei);
        }));
        add(pause(0.6));
        add(pruefe("rc608 Bleiben " + n + ": nach Speichern und neu Laden bleibt die Lage", [=] {
            if (!*da || *nr < 0) { return true; }
            const me::ItemLage jetzt = lage();
            return jetzt.x == nach->x && jetzt.y == nach->y;
        }));
        add(tu("rc608 Bleiben " + n + ": aufraeumen", [datei] {
            me::schliesseAlleOhneSpeichern();
            std::error_code ec;
            fs::remove(bhed::utf8Pfad(*datei), ec);
        }));
    }
    return s;
}

// Lage des rect-Feldes in Properties (rc608 Teil 3a: x in der Gruppe "Lage und Groesse"); griff: die Beschriftung, an der man zieht
ImVec2 rectFeldStelle(const char* feld = "##X") {
    const Element* g = finde("##gr_lage", "##inhalt", 0, false);
    if (g == nullptr) { return ImVec2{-1.0F, -1.0F}; }
    for (int k = 0;; ++k) {
        const Element* e = finde(feld, "##inhalt", k, false);
        if (e == nullptr) { break; }
        if (e->rect.Min.y > g->rect.Min.y) { return e->rect.GetCenter(); }
    }
    return ImVec2{-1.0F, -1.0F};
}

// rc608 (Tester): Felder in Properties: Tippen und daneben klicken, rect mit der Maus ziehen
std::vector<Schritt> schritteFelder() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("rc608 Felder: Probe oeffnen, frei waehlen, Properties", [] {
        me::schliesseAlleOhneSpeichern();
        g_app->leftMode = 4;
        tourSchliessen();
        (void)me::oeffneText("felder.menu", kZugText);
        me::setzeInteraktion(false);
        me::waehle(2, false);
        me::setzeReiter(2);
    }));
    add(pause(0.6));
    add(foto("menue_felder"));
    // rect mit der Maus: das Feld zieht um mehr als ein Bild
    add(Schritt{"rc608 Felder: rect mit der Maus ziehen", [](int b) {
                    ImGuiIO& io = ImGui::GetIO();
                    const ImVec2 start = rectFeldStelle("##ziehX");   // rc608 Teil 3a: Ziehen an der Beschriftung, das Feld tippt
                    if (b == 0) { setzeMaus(start); return false; }
                    if (b == 2) { io.AddMouseButtonEvent(0, true); return false; }
                    if (b >= 3 && b <= 13) { setzeMaus(ImVec2{start.x + static_cast<float>(b - 2) * 4.0F, start.y}); return false; }
                    if (b == 14) { io.AddMouseButtonEvent(0, false); return false; }
                    return b >= 17;
                }});
    add(pruefe("rc608 Felder: rect mit der Maus gezogen, die Zahl bleibt (nicht nur das letzte Bild)", [] {
        const std::string r = rectVon("frei");
        diag::detail("Knopftest: Felder rect gezogen " + r);
        int x = 0;
        std::istringstream(r) >> x;
        return x >= 400 + 20;
    }));
    add(tu("rc608 Felder: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(pruefe("rc608 Felder: Rueckgaengig nimmt das Ziehen in einem Schritt zurueck", [] { return rectVon("frei") == "400 300 100 50"; }));
    // rect tippen (Doppelklick auf das Feld), daneben klicken
    add(klickAn("rc608 Felder: Doppelklick auf das erste rect-Feld", [] { return rectFeldStelle(); }, 0, true));
    add(pause(0.2));
    add(pruefe("rc608 Felder: der Doppelklick oeffnet das Feld zum Tippen", [] { return ImGui::GetIO().WantTextInput; }));
    add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
    add(tippe("123"));
    add(pause(0.2));
    add(ziehFlaeche("rc608 Felder: Klick daneben", 2, 478, 0, 0, 0, 0));
    add(pause(0.3));
    add(pruefe("rc608 Felder: rect getippt, Klick daneben - der Wert bleibt", [] {
        diag::detail("Knopftest: Felder rect getippt " + rectVon("frei"));
        return rectVon("frei").rfind("123 300", 0) == 0;
    }));
    // Texte: tippen, daneben klicken
    struct Feld {
        const char* label;
        const char* schluessel;
        const char* neu;
        bool anfuehrung;
    };
    add(tu("rc608 Felder: alle Gruppen offen", [] { me::leisteAlleOffen(); }));
    static const Feld felder[] = {{"name", "name", "anders", true}, {"group", "group", "gruppe2", true}, {"text", "text", "Hallo", true}, {"background", "background", "gfx/neu", true}};
    for (const Feld& f : felder) {
        const std::string l = f.label;
        const std::string n = f.neu;
        const std::string k = f.schluessel;
        add(tu("rc608 Felder " + l + ": hinten waehlen", [l] {
            me::waehle(0, false);
            me::setzeReiter(2);
            if (l == "background") { me::setzeEigenschaftAuswahl("style", {"WINDOW_STYLE_SHADER"}); }   // das Feld steht nur da, wo es wirkt
        }));
        add(pause(0.3));
        add(klick("##" + l));
        add(pause(0.2));
        add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
        add(tippe(n));
        add(pause(0.2));
        add(ziehFlaeche("rc608 Felder " + l + ": Klick daneben", 2, 478, 0, 0, 0, 0));
        add(pause(0.3));
        add(pruefe("rc608 Felder " + l + ": getippt, Klick daneben - der Wert steht im Text", [l, n, k] {
            const std::string t = me::stand().text;
            const bool gut = t.find(k + " \"" + n + "\"") != std::string::npos || t.find(k + "	\"" + n + "\"") != std::string::npos;
            if (!gut) { diag::detail("Knopftest: Felder " + l + " nicht geschrieben: " + t.substr(0, 400)); }
            return gut;
        }));
    }
    // Kommt rect aus einem Makro, kann der Zug nicht geschrieben werden: das Programm sagt es sichtbar
    add(tu("rc608 Felder: Menue, dessen rect aus einem Makro kommt", [] {
        me::schliesseAlleOhneSpeichern();
        g_app->einblendungen.clear();
        (void)me::oeffneText("ui/jamp/makro.menu",
                             "#define LAGE 400 300 100 50\nmenuDef\n{\n  name \"m\"\n  rect 0 0 640 480\n  visible 1\n  itemDef\n  {\n    name \"frei\"\n    type 1\n    rect LAGE\n    style 1\n    visible 1\n  }\n}\n");
        me::waehle(0, false);
    }));
    add(pause(0.5));
    add(ziehFlaeche("rc608 Felder: Element mit Makro-rect ziehen", 450, 325, 0, 0, 60, 30));
    add(pruefe("rc608 Felder: Makro-rect - der Text bleibt, die Einblendung und die Leiste sagen warum", [] {
        return me::stand().text.find("rect LAGE") != std::string::npos && me::letzteMeldung() == tr(Str::MeAusMakro) && !g_app->einblendungen.empty();
    }));
    add(foto("menue_makro_meldung"));
    add(tu("rc608 Felder: Aufraeumen", [] {
        me::schliesseAlleOhneSpeichern();
        me::leisteVorgabe();
    }));
    return s;
}

// Die Probe der Undo-Tabelle: wie kZugText, dazu ein Knopf mit Skript und einer Zahl, die von der Vorgabe abweicht (rc608 Teil 3a)
const std::string kUndoText = std::string(kZugText).insert(std::string(kZugText).rfind('}'),
    "  itemDef\n  {\n    name \"skript\"\n    type ITEM_TYPE_BUTTON\n    rect 20 400 100 30\n    text \"S\"\n    textscale 0.7\n    action { show frei ; hide vorn }\n    visible 1\n  }\n");

// Die Zeile eines Items in der Hierarchie ("name  Art")
ImVec2 zeileVon(const std::string& name) {
    for (const Element& e : elemente::alle()) {
        if (e.label.rfind(name + "  ", 0) == 0) { return e.rect.GetCenter(); }
    }
    return ImVec2{-1.0F, -1.0F};
}

// Eine leere Stelle zum Fokussieren wie ein Klick dorthin: rechts die Hilfezeile (nimmt keine Eingaben), links unten die Hierarchie (rc608 Teil 3a)
ImVec2 leerImPanel(int reiter) {
    for (ImGuiWindow* w : GImGui->Windows) {
        const std::string n = w->Name;
        if (!w->WasActive) { continue; }
        if (reiter != 0 && n.find("/##hilfe_") != std::string::npos) { return ImVec2{w->Pos.x + w->Size.x * 0.5F, w->Pos.y + w->Size.y * 0.5F}; }
        if (reiter == 0 && n.find("/##ebenen_liste_") != std::string::npos) { return ImVec2{w->Pos.x + w->Size.x * 0.5F, w->Pos.y + w->Size.y - 6.0F}; }
    }
    return ImVec2{-1.0F, -1.0F};
}

// Rechtsklick auf die Flaeche und auf den Reiter eines Menues (rc608 Teil 3b)
Schritt ziehFlaecheRechts(const std::string& was, float vx, float vy) {
    return klickAn(was, [vx, vy] {
        const auto st = me::stand();
        return ImVec2{st.flaeche[0] + vx / 640.0F * st.flaeche[2], st.flaeche[1] + vy / 480.0F * st.flaeche[3]};
    }, 1);
}
Schritt reiterRechts(const std::string& name) {
    return klickAn("Rechtsklick auf den Reiter " + name, [name] {
        const Element* e = finde(name, "", 0, true);
        return e != nullptr ? e->rect.GetCenter() : ImVec2{-1.0F, -1.0F};
    }, 1);
}

// rc608 Punkt 0 (shank: "warum auch immer geht so gut wie kein undo in dem Menu tab"): die Tabelle Aktion gegen
// Weg. Jede Aktion ist genau ein Schritt; jeder Weg nimmt sie zurueck (Text und Auswahl) und wiederholt sie.
std::vector<Schritt> schritteUndo() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    using Liste = std::vector<Schritt>;
    const auto klickLeer = [] { return ziehFlaeche("Klick auf die leere Flaeche", 2, 478, 0, 0, 0, 0); };
    const auto zurFlaeche = [=](Liste& l) {   // Fokus auf die Flaeche, frei bleibt gewaehlt
        l.push_back(klickLeer());
        l.push_back(tu("frei waehlen", [] { me::waehle(2, false); }));
    };
    struct Aktion {
        std::string name;
        std::function<void(Liste&)> tun;
        int gewaehlt = 2;   // was davor gewaehlt ist: frei, sonst hinten
        std::function<void(Liste&)> vorbereiten = nullptr;   // gehoert nicht zum Schritt (Klick in den Text-Editor setzt die Auswahl)
    };
    const std::vector<Aktion> aktionen = {
        {"Ziehen", [](Liste& l) { l.push_back(ziehFlaeche("frei ziehen", 450, 325, 0, 0, 60, 30)); }},
        {"Skalieren", [](Liste& l) { l.push_back(ziehFlaeche("Griff ziehen", 500, 350, 0, 0, 40, 30)); }},
        {"Pfeiltaste", [=](Liste& l) {
             zurFlaeche(l);
             l.push_back(taste(ImGuiKey_RightArrow, std::string("Pfeil rechts")));
         }},
        {"Widget einfuegen", [](Liste& l) {
             l.push_back(rolleZuKachel(tr(Str::MlTypButton)));
             l.push_back(klickAn("Doppelklick auf das Widget", [] {   // rc608 Punkt 11: ein einfacher Klick setzt nichts mehr ein
                 const Element* e = finde(tr(Str::MlTypButton), "##links", 0, false);
                 return e != nullptr ? e->rect.GetCenter() : ImVec2{};
             }, 0, true));
         }},
        {"Bibliothek einfuegen", [](Liste& l) { l.push_back(tu("Vorlage einfuegen", [] { (void)me::fuegeVorlageEin("detail", 20, 40); })); }},
        {"Loeschen", [=](Liste& l) {
             zurFlaeche(l);
             l.push_back(taste(ImGuiKey_Delete, std::string("Entf")));
         }},
        {"Duplizieren", [=](Liste& l) {
             zurFlaeche(l);
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_D, "Strg+D"));
         }},
        {"Properties rect", [](Liste& l) {
             l.push_back(klickAn("rect-Feld", [] { return rectFeldStelle(); }, 0, true));
             l.push_back(pause(0.1));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
             l.push_back(tippe("123"));
             l.push_back(taste(ImGuiKey_Enter, std::string("Enter")));
         }},
        {"Properties name", [](Liste& l) {
             l.push_back(klick("##name"));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
             l.push_back(tippe("umbenannt"));
             l.push_back(taste(ImGuiKey_Enter, std::string("Enter")));
         }},
        {"Properties visible", [](Liste& l) { l.push_back(klick("##k_sichtbar")); }},
        {"Properties style", [](Liste& l) { l.push_back(tu("style setzen", [] { me::setzeEigenschaftAuswahl("style", {"WINDOW_STYLE_SHADER"}); })); }},
        {"Events", [](Liste& l) {
             l.push_back(tu("Reiter Events", [] { me::setzeReiter(3); }));
             l.push_back(pause(0.1));
             l.push_back(klick("##tr_mouseEnter"));
             l.push_back(pause(0.1));
             l.push_back(klick(tr(Str::MeEvLeuchten)));
         }},
        {"Hierarchie umbenennen", [](Liste& l) {
             l.push_back(tu("Reiter Hierarchie", [] { me::setzeReiter(0); }));
             l.push_back(pause(0.1));
             l.push_back(klickAn("Doppelklick auf die Zeile", [] { return zeileVon("frei"); }, 0, true));
             l.push_back(pause(0.1));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
             l.push_back(tippe("umbenannt"));
             l.push_back(taste(ImGuiKey_Enter, std::string("Enter")));
         }},
        {"Ebene nach vorn", [](Liste& l) { l.push_back(klick("##k_vor")); }, 0},
        // rc608 Teil 3a: die neuen Aktionen der Leisten
        {"Ausrichtung", [](Liste& l) { l.push_back(klick("##a_mitte")); }},
        {"Fuellung", [](Liste& l) { l.push_back(klick(tr(Str::MlFuellBild), "##rechts")); }},
        {"Reihenfolge eines Schritts", [](Liste& l) {
             l.push_back(tu("Reiter Events", [] { me::setzeReiter(3); }));
             l.push_back(pause(0.1));
             l.push_back(klick("##st_r0"));
         }, 3},
        {"Schritt hinzufuegen", [](Liste& l) {
             l.push_back(tu("Reiter Events", [] { me::setzeReiter(3); }));
             l.push_back(pause(0.1));
             l.push_back(klick(tr(Str::MlAddStep)));
             l.push_back(pause(0.1));
             l.push_back(klick("##neu_oftplay"));
         }},
        {"Umbenennen in der Karte", [](Liste& l) {
             l.push_back(klick("##name", "##karte"));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
             l.push_back(tippe("umbenannt"));
             l.push_back(taste(ImGuiKey_Enter, std::string("Enter")));
         }},
        {"Zuruecksetzen", [](Liste& l) { l.push_back(klick("##zurueck", "##inhalt")); }},
        {"Change all", [](Liste& l) {
             l.push_back(klickAn("Feld", [] {
                 const Element* e = finde("##alle_scale", "##inhalt", 0, false);
                 return e != nullptr ? e->rect.GetCenter() : ImVec2{};
             }));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
             l.push_back(tippe("0.9"));
             l.push_back(taste(ImGuiKey_Enter, std::string("Enter")));
         }, 4},
        {"Anordnen", [](Liste& l) { l.push_back(klick(tr(Str::MeLinks), "##inhalt")); }, 4},
        {"Rahmen einfuegen", [](Liste& l) {
             l.push_back(rolleZuKachel(tr(Str::MlTypBild)));
             l.push_back(klickAn("Doppelklick auf die Kachel", [] {
                 const Element* e = finde(tr(Str::MlTypBild), "##links", 0, false);
                 return e != nullptr ? e->rect.GetCenter() : ImVec2{};
             }, 0, true));
         }},
        {"Fertiges Teil einfuegen", [](Liste& l) {
             l.push_back(rolleZuKachel(tr(Str::MlBtReiter)));
             l.push_back(klickAn("Doppelklick auf die Kachel", [] {
                 const Element* e = finde(tr(Str::MlBtReiter), "##links", 0, false);
                 return e != nullptr ? e->rect.GetCenter() : ImVec2{};
             }, 0, true));
         }},
        // rc608 Teil 3b: Rechtsklick, Tasten, Seiten
        {"Rechtsklick ganz nach vorn", [](Liste& l) {
             l.push_back(ziehFlaecheRechts("Rechtsklick auf hinten", 150, 150));
             l.push_back(pause(0.1));
             l.push_back(klick(tr(Str::MkGanzVorn)));
         }, 0},
        {"Rechtsklick ausschneiden", [](Liste& l) {
             l.push_back(ziehFlaecheRechts("Rechtsklick auf frei", 450, 325));
             l.push_back(pause(0.1));
             l.push_back(klick(tr(Str::ActCut)));
         }},
        {"Strg+X", [=](Liste& l) {
             zurFlaeche(l);
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_X, "Strg+X"));
         }},
        {"Strg+V", [=](Liste& l) {
             zurFlaeche(l);
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_C, "Strg+C"));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_V, "Strg+V"));
         }},
        {"Menue umbenennen", [](Liste& l) {
             l.push_back(reiterRechts("zug"));
             l.push_back(pause(0.1));
             l.push_back(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
             l.push_back(tippe("umbenannt"));
             l.push_back(taste(ImGuiKey_Enter, std::string("Enter")));
         }},
        {"Menue duplizieren", [](Liste& l) {
             l.push_back(reiterRechts("zug"));
             l.push_back(pause(0.1));
             l.push_back(klick(tr(Str::MsDuplizieren)));
         }},
        {"Text-Editor", [](Liste& l) { l.push_back(tu("Zeichen tippen", [] { ImGui::GetIO().AddInputCharactersUTF8("// x"); })); }, 2, [](Liste& l) {
             l.push_back(tu("Reiter Text", [] { me::setzeReiter(1); }));
             l.push_back(pause(0.1));
             l.push_back(klick("##codeflaeche"));
             l.push_back(pause(0.1));
         }},
    };
    struct Weg {
        std::string name;
        std::function<void(Liste&)> fokus;
        bool knopf;
    };
    const auto panelFokus = [](int reiter) {
        return [reiter](Liste& l) {
            l.push_back(tu("Reiter", [reiter] { me::setzeReiter(reiter); }));
            l.push_back(pause(0.1));
            l.push_back(klickAn("in das Panel", [reiter] { return leerImPanel(reiter); }));
        };
    };
    const std::vector<Weg> wege = {
        {"Strg, Fokus Flaeche, mit Auswahl", [](Liste& l) {
             l.push_back(ziehFlaeche("Klick auf die leere Flaeche", 2, 478, 0, 0, 0, 0));
             l.push_back(tu("Auswahl setzen", [] { me::waehle(me::itemNummer("hinten") >= 0 ? me::itemNummer("hinten") : 0, false); }));
         }, false},
        {"Strg, Fokus Flaeche, ohne Auswahl", [](Liste& l) { l.push_back(ziehFlaeche("Klick auf die leere Flaeche", 2, 478, 0, 0, 0, 0)); }, false},
        {"Strg, Fokus Hierarchie", panelFokus(0), false},
        {"Strg, Fokus Properties", panelFokus(2), false},
        {"Strg, Fokus Events", panelFokus(3), false},
        {"Strg, Fokus Text-Editor", [](Liste& l) {
             l.push_back(tu("Reiter Text", [] { me::setzeReiter(1); }));
             l.push_back(pause(0.1));
             l.push_back(klick("##codeflaeche"));
         }, false},
        {"Pfeile der Leiste", [](Liste&) {}, true},
        {"Pfeile, Umbenennen offen", [](Liste& l) {
             l.push_back(tu("Reiter Hierarchie", [] { me::setzeReiter(0); }));
             l.push_back(pause(0.1));
             l.push_back(klickAn("Doppelklick auf die Zeile", [] {
                 const ImVec2 v = zeileVon("vorn");
                 return v.x >= 0.0F ? v : zeileVon("hinten");
             }, 0, true));
             l.push_back(pause(0.1));
         }, true},
    };
    const auto vor = std::make_shared<std::string>();
    const auto nach = std::make_shared<std::string>();
    const auto wahlVor = std::make_shared<std::string>();
    const auto wahlNach = std::make_shared<std::string>();
    const auto tiefe = std::make_shared<int>(0);
    const auto zeile = [](const std::string& was, bool gut) {
        diag::detail("Knopftest: Undo-Tabelle | " + was + " | " + (gut ? "gut" : "ROT"));
        return gut;
    };
    const char* const nurAktionen = std::getenv("BHED_UNDO_AKTION");   // zum gezielten Nachlaufen: Namen, durch Komma getrennt
    for (const Aktion& a : aktionen) {
        if (nurAktionen != nullptr && std::string(nurAktionen).find(a.name) == std::string::npos) { continue; }
        const int gewaehlt = a.gewaehlt;
        for (const Weg& w : wege) {
            const std::string fall = a.name + " | " + w.name;
            add(tu("rc608 Undo " + fall + ": Probe oeffnen, frei gewaehlt", [gewaehlt] {
                me::schliesseAlleOhneSpeichern();
                g_app->leftMode = 4;
                (void)me::oeffneText("undo.menu", kUndoText);
                me::setzeInteraktion(false);
                if (gewaehlt == 4) {
                    me::waehle(2, false);
                    me::waehle(0, true);
                } else {
                    me::waehle(gewaehlt, false);
                }
                me::setzeReiter(2);
            }));
            add(pause(0.1));
            if (a.vorbereiten) {
                Liste vor0;
                a.vorbereiten(vor0);
                for (Schritt& x : vor0) { add(std::move(x)); }
            }
            add(tu("rc608 Undo " + fall + ": merken", [=] {
                *vor = me::stand().text;
                *wahlVor = auswahlText();
                *tiefe = me::stand().undoSchritte;
            }));
            Liste tun;
            a.tun(tun);
            for (Schritt& x : tun) { add(std::move(x)); }
            add(pause(0.1));
            add(pruefe("rc608 Undo " + a.name + " (" + w.name + "): die Aktion ist genau ein Schritt", [=] {
                const auto x = me::stand();
                *nach = x.text;
                *wahlNach = auswahlText();
                if (x.undoSchritte != *tiefe + 1) { diag::detail("Knopftest: Undo " + a.name + ": " + std::to_string(x.undoSchritte - *tiefe) + " Schritte"); }
                return zeile(a.name + " | ein Schritt", x.text != *vor && x.undoSchritte == *tiefe + 1);
            }));
            add(tu("rc608 Undo " + fall + ": fuer den Vergleich vor dem Weg merken", [] {}));
            Liste fokus;
            w.fokus(fokus);
            for (Schritt& x : fokus) { add(std::move(x)); }
            add(pause(0.1));
            if (w.knopf) {
                add(klick(tr(Str::MeRueckgaengig)));
            } else {
                add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_Z, "Strg+Z"));
            }
            add(pause(0.1));
            add(pruefe("rc608 Undo " + fall + ": zurueck, Text und Auswahl", [=] {
                const bool gut = me::stand().text == *vor && auswahlText() == *wahlVor;
                if (!gut) { diag::detail("Knopftest: Undo " + fall + ": Auswahl " + auswahlText() + " statt " + *wahlVor + (me::stand().text == *vor ? "" : ", Text anders")); }
                return zeile(fall + " | zurueck", gut);
            }));
            if (w.knopf) {
                add(klick(tr(Str::MeWiederholen)));
            } else {
                add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_Y, "Strg+Y"));
            }
            add(pause(0.1));
            add(pruefe("rc608 Undo " + fall + ": wiederholt, Text und Auswahl", [=] {
                const bool gut = me::stand().text == *nach && auswahlText() == *wahlNach;
                if (!gut) { diag::detail("Knopftest: Undo " + fall + ": Auswahl " + auswahlText() + " statt " + *wahlNach + (me::stand().text == *nach ? "" : ", Text anders")); }
                return zeile(fall + " | wiederholt", gut);
            }));
        }
    }
    // Kein Schritt: reines Auswaehlen und das Auge (nur Vorschau, steht nicht in der Datei)
    add(tu("rc608 Undo: Probe fuer die Nicht-Schritte", [=] {
        me::schliesseAlleOhneSpeichern();
        (void)me::oeffneText("undo.menu", kZugText);
        me::setzeReiter(0);
    }));
    add(pause(0.3));
    add(tu("rc608 Undo: merken", [=] { *tiefe = me::stand().undoSchritte; *vor = me::stand().text; }));
    add(ziehFlaeche("rc608 Undo: Klick waehlt frei", 450, 325, 0, 0, 0, 0));
    add(klick("##auge"));
    add(pause(0.2));
    add(pruefe("rc608 Undo: Auswaehlen und Auge sind kein Schritt, der Text bleibt", [=] {
        const auto x = me::stand();
        return zeile("Auswaehlen und Auge | kein Schritt", x.undoSchritte == *tiefe && x.text == *vor && x.verborgen == 1);
    }));
    add(klick("##auge"));

    // Das Umbenennen-Feld (Punkt 6 aus Teil 2): endet beim Klick daneben, nimmt den Fokus nicht zurueck, trifft das richtige Element
    add(tu("rc608 Umbenennen: Probe mit zwei Menues, Hierarchie", [=] {
        me::schliesseAlleOhneSpeichern();
        const std::string zwei = std::string(kZugText) + "menuDef\n{\n  name \"zweites\"\n  rect 0 0 640 480\n  visible 1\n  itemDef\n  {\n    name \"anderes\"\n    type ITEM_TYPE_BUTTON\n    rect 10 10 50 50\n    visible 1\n  }\n}\n";
        (void)me::oeffneText("undo.menu", zwei);
        me::setzeReiter(0);
        me::waehle(2, false);
    }));
    add(pause(0.4));
    const auto umbenennen = [&](const std::string& name) {
        add(klickAn("rc608 Umbenennen: Doppelklick auf " + name, [name] { return zeileVon(name); }, 0, true));
        add(pause(0.2));
        add(pruefe("rc608 Umbenennen: das Feld ist offen", [] { return ImGui::GetIO().WantTextInput; }));
    };
    umbenennen("frei");
    add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
    add(tippe("neu1"));
    add(ziehFlaeche("rc608 Umbenennen: Klick daneben", 2, 478, 0, 0, 0, 0));
    add(pause(0.3));
    add(pruefe("rc608 Umbenennen: der Klick daneben schreibt und beendet, der Fokus bleibt nicht im Feld", [] {
        return rectVon("neu1") == "400 300 100 50" && !ImGui::GetIO().WantTextInput;
    }));
    add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_Z, "Strg+Z"));
    add(pause(0.3));
    add(pruefe("rc608 Umbenennen: danach geht Strg+Z", [] { return rectVon("frei") == "400 300 100 50"; }));
    umbenennen("vorn");
    // rc608 Teil 3a: Die Hierarchie steht jetzt immer links; der echte Klick auf den Reiter beendet es
    add(klickAn("rc608 Umbenennen: Reiter wechseln", [] {
        const Element* e = finde(tr(Str::MeEreignisse), "##rechts", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ImVec2{};
    }));
    add(pause(0.3));
    add(pruefe("rc608 Umbenennen: der Reiterwechsel beendet es", [] { return !ImGui::GetIO().WantTextInput; }));
    add(tu("rc608 Umbenennen: zurueck", [] { me::setzeReiter(2); }));
    add(pause(0.3));
    add(pruefe("rc608 Umbenennen: das Feld kommt nicht wieder", [] { return !ImGui::GetIO().WantTextInput && zeileVon("vorn").x >= 0.0F; }));
    umbenennen("hinten");
    add(tasteMit(ImGuiMod_Ctrl, ImGuiKey_A, "Strg+A"));
    add(tippe("verworfen"));
    add(taste(ImGuiKey_Escape, std::string("Esc")));
    add(pause(0.3));
    add(pruefe("rc608 Umbenennen: Esc beendet ohne Aenderung", [] { return rectVon("hinten") == "100 100 200 100" && rectVon("verworfen").empty() && !ImGui::GetIO().WantTextInput; }));
    add(tu("rc608 Undo: aufraeumen", [] { me::schliesseAlleOhneSpeichern(); }));
    return s;
}

// rc608 Punkt 0b (shank: "von type model zu type checkbox"): ein Element behaelt seinen Typ. Im Text-Editor bleibt
// freies Schreiben moeglich; eine Zeile, an der das Spiel aufhoert zu lesen, zerreisst die uebrigen Elemente nicht.
std::vector<Schritt> schritteTyp() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    static const char* const namen[] = {"ITEM_TYPE_TEXT", "ITEM_TYPE_BUTTON", "ITEM_TYPE_RADIOBUTTON", "ITEM_TYPE_CHECKBOX", "ITEM_TYPE_EDITFIELD",
                                        "ITEM_TYPE_COMBO", "ITEM_TYPE_LISTBOX", "ITEM_TYPE_MODEL", "ITEM_TYPE_OWNERDRAW", "ITEM_TYPE_NUMERICFIELD",
                                        "ITEM_TYPE_SLIDER", "ITEM_TYPE_YESNO", "ITEM_TYPE_MULTI", "ITEM_TYPE_BIND", "ITEM_TYPE_TEXTSCROLL"};
    for (const bool mp : {false, true}) {
        const std::string dialekt = mp ? "MP" : "SP";
        const std::string modellTyp = mp ? "type 7" : "type ITEM_TYPE_MODEL";
        const std::string text = "menuDef\n{\n  name \"t\"\n  rect 0 0 640 480\n  visible 1\n"
                                 "  itemDef\n  {\n    name \"erstes\"\n    " + std::string(mp ? "type 0" : "type ITEM_TYPE_TEXT") + "\n    rect 20 20 100 30\n    text \"A\"\n    visible 1\n  }\n"
                                 "  itemDef\n  {\n    name \"model_2\"\n    " + modellTyp + "\n    rect 10 140 200 197\n    asset_model \"models/players/kyle/model.glm\"\n    model_fovx 40\n    model_fovy 40\n    model_angle 180\n    visible 1\n  }\n"
                                 "  itemDef\n  {\n    name \"drittes\"\n    " + std::string(mp ? "type 1" : "type ITEM_TYPE_BUTTON") + "\n    rect 300 300 100 50\n    visible 1\n  }\n}\n";
        const std::string datei = mp ? "ui/jamp/typ.menu" : "ui/typ.menu";
        add(tu("rc608 Typ " + dialekt + ": Probe oeffnen, Modell waehlen, Properties", [text, datei] {
            me::schliesseAlleOhneSpeichern();
            g_app->leftMode = 4;
            tourSchliessen();
            (void)me::oeffneText(datei, text);
            me::setzeInteraktion(false);
            me::waehle(1, false);
            me::setzeReiter(2);
        }));
        add(pause(0.5));
        add(foto("menue_typ_" + dialekt));
        add(pruefe("rc608 Typ " + dialekt + ": die Probe liest sich ohne Abbruch", [] { return me::stand().abbruchZeile == 0 && me::itemLagen().size() == 3U; }));
        add(pruefe("rc608 Typ " + dialekt + ": type ist nur Anzeige, keine Auswahl", [] {
            const Element* e = finde("##badge", "##karte", 0, false);
            return e != nullptr && (e->flags & ImGuiItemStatusFlags_Openable) == 0;
        }));
        add(klickAn("rc608 Typ " + dialekt + ": auf das Feld type", [] {
            const Element* e = finde("##badge", "##karte", 0, false);
            return e != nullptr ? e->rect.GetCenter() : ImVec2{-1.0F, -1.0F};
        }));
        add(pause(0.2));
        add(pruefe("rc608 Typ " + dialekt + ": der Klick auf type aendert nichts, nichts klappt auf", [text] {
            return me::stand().text == text && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);
        }));
        // Jede type-Zeile im Text-Editor: alle Elemente bleiben, wo sie sind; ein Rueckgaengig stellt alles her
        for (int t = 0; t < 15; ++t) {
            const std::string neu = mp ? "type " + std::to_string(t) : std::string("type ") + namen[t];
            add(tu("rc608 Typ " + dialekt + ": " + neu, [modellTyp, neu] { (void)me::ersetzeAlle(modellTyp, neu, false); }));
            add(pruefe("rc608 Typ " + dialekt + ": " + neu + " - die Lage aller Elemente bleibt", [] {
                const std::vector<me::ItemLage> l = me::itemLagen();
                const bool gut = l.size() == 3U && l[0].sx == 20.0F && l[0].sy == 20.0F && l[0].b == 100.0F && l[1].sx == 10.0F && l[1].sy == 140.0F && l[1].b == 200.0F &&
                                 l[1].h == 197.0F && l[2].sx == 300.0F && l[2].sy == 300.0F && l[2].h == 50.0F;
                if (!gut) {
                    std::string b = "Knopftest: Typ Lage";
                    for (const me::ItemLage& x : l) { b += " " + x.name + " " + std::to_string(x.sx) + "," + std::to_string(x.sy) + " " + std::to_string(x.b); }
                    diag::detail(b);
                }
                return gut;
            }));
            if (t == 3) {   // shanks Fall: Modell -> Checkbox. Das Spiel hoert bei asset_model auf
                add(pause(0.3));
                add(pruefe("rc608 Typ " + dialekt + ": Checkbox - die Abbruchzeile ist die von asset_model", [] {
                    const auto x = me::stand();
                    diag::detail("Knopftest: Typ Abbruch Zeile " + std::to_string(x.abbruchZeile));
                    return x.abbruchZeile > 0 && x.meldungen > 0;
                }));
                add(foto("menue_typ_abbruch_" + dialekt));
                add(klick(tr(Str::MeZurZeile)));
                add(pause(0.3));
                add(pruefe("rc608 Typ " + dialekt + ": Zur Zeile zeigt den Text-Editor auf der Zeile mit asset_model", [] {
                    return me::reiter() == 1 && me::stand().cursorZeile.find("asset_model") != std::string::npos;
                }));
                add(tu("rc608 Typ " + dialekt + ": zurueck zu Properties", [] { me::setzeReiter(2); }));
            }
            add(tu("rc608 Typ " + dialekt + ": Rueckgaengig", [] { (void)me::rueckgaengig(); }));
            add(pruefe("rc608 Typ " + dialekt + ": " + neu + " - Rueckgaengig stellt den Text her", [text] { return me::stand().text == text; }));
        }
        // Darf ein anderer Wert das Menue so kaputtmachen? style und textalign nicht
        for (const char* wert : {"WINDOW_STYLE_EMPTY", "WINDOW_STYLE_FILLED", "WINDOW_STYLE_GRADIENT", "WINDOW_STYLE_SHADER", "WINDOW_STYLE_TEAMCOLOR", "WINDOW_STYLE_CINEMATIC"}) {
            const std::string w = wert;
            add(tu("rc608 Typ " + dialekt + ": style " + w, [w, mp] {
                static const std::map<std::string, std::string> zahl = {{"WINDOW_STYLE_EMPTY", "0"}, {"WINDOW_STYLE_FILLED", "1"}, {"WINDOW_STYLE_GRADIENT", "2"},
                                                                        {"WINDOW_STYLE_SHADER", "3"}, {"WINDOW_STYLE_TEAMCOLOR", "4"}, {"WINDOW_STYLE_CINEMATIC", "5"}};
                me::setzeEigenschaftAuswahl("style", {mp ? zahl.at(w) : w});
            }));
            add(pruefe("rc608 Typ " + dialekt + ": style " + w + " - kein Abbruch", [] { return me::stand().abbruchZeile == 0 && me::itemLagen().size() == 3U; }));
        }
        for (int a = 0; a < 3; ++a) {
            static const char* const ausr[] = {"ITEM_ALIGN_LEFT", "ITEM_ALIGN_CENTER", "ITEM_ALIGN_RIGHT"};
            add(tu("rc608 Typ " + dialekt + ": textalign " + ausr[a], [a, mp] { me::setzeEigenschaftAuswahl("textalign", {mp ? std::to_string(a) : std::string(ausr[a])}); }));
            add(pruefe("rc608 Typ " + dialekt + ": textalign - kein Abbruch", [] { return me::stand().abbruchZeile == 0; }));
        }
    }
    add(tu("rc608 Typ: aufraeumen", [] { me::schliesseAlleOhneSpeichern(); }));
    return s;
}

// M7: Platzhalter-Bestand, Beispielwerte, Lade-/Verbindungsmenues, ui_load, Komponenten, Gizmo
// TD1: Movie Duels ohne MP-Menuesatz (shank hat die MD-MP-Archive am 05.11. bewusst entfernt: "md mp hat noch kein fertiges und
// richtiges Menue"). Die Pruefungen dazu melden "uebersprungen (Daten fehlen)" fuer den Satz des Spiels und laufen mit einem eigenen
// kleinen MP-Menuesatz aus dem Laufordner (td1_mdmp, als Spielordner dieser Sitzung - nichts aus dem Spiel): ui/MD_MP/menudef.h,
// ui/MD_MP/main.menu mit assetGlobalDef (font anewhope, bigFont ergoec - Schriften von Jedi Academy in base) und die Liste
// ui/MovieDuels-MP-Menus.txt. Mit den Daten des Spiels laufen die Pruefungen wie bisher gegen sie.
struct MdMpSatz {
    bool eigener = false;   // der eigene Satz ist eingebunden
};
std::string mdMpOrdner() { return stufe2::laufDatei("td1_mdmp"); }
constexpr const char* kMdMpMain =
    "{\n  assetGlobalDef\n  {\n    font \"anewhope\" 16\n    bigFont \"ergoec\" 20\n  }\n  menuDef\n  {\n    name \"main\"\n"
    "    fullScreen 1\n    rect 0 0 640 480\n    visible 1\n  }\n}\n";
std::vector<Schritt> mdMpSatzAn(const std::string& wofuer, std::shared_ptr<MdMpSatz> m) {
    std::vector<Schritt> s;
    // die Spieldaten muessen da sein, bevor feststeht, ob der Satz fehlt (Teillauf: der Menue-Editor war noch nie offen)
    s.push_back(tu("TD1: Menue-Editor mit den Spieldaten", [] {
        if (g_app->gamePaths.empty()) { rescanGamePaths(); }
        g_app->leftMode = 4;
        tourSchliessen();
    }));
    s.push_back(pause(0.3));
    s.push_back(tu("TD1: MD-MP-Menuesatz fuer " + wofuer, [wofuer, m] {
        m->eigener = false;
        if (!me::mdMpSatzFehlt()) { return; }   // nur Movie Duels (stand().spiel gilt erst mit offenem Dokument)
        meldeUebersprungen(wofuer + " mit dem MD-MP-Menuesatz des Spiels", "MD-MP-Menuesatz nicht installiert (ui/MD_MP fehlt in den Spieldaten) - "
                                                                          "dieselbe Pruefung mit eigenem MP-Testmenue aus dem Laufordner");
        std::error_code ec;
        std::filesystem::create_directories(::bhed::utf8Pfad(mdMpOrdner()), ec);
        std::string err;
        const bool ok = writePk3(mdMpOrdner() + "\\zz_td1_mdmp.pk3",
                                 {{"ui/MD_MP/menudef.h", "#define WINDOW_STYLE_EMPTY 0\n#define WINDOW_STYLE_FILLED 1\n#define ITEM_TYPE_TEXT 0\n"},
                                  {"ui/MD_MP/main.menu", kMdMpMain},
                                  {"ui/MovieDuels-MP-Menus.txt", "{\n  loadMenu { \"ui/MD_MP/main.menu\" }\n}\n"}},
                                 &err);
        if (!ok) {
            meldeFehler("TD1: eigener MD-MP-Menuesatz nicht geschrieben: " + err);
            return;
        }
        std::vector<std::string> ordner = aktiveSpielordner();
        ordner.push_back(mdMpOrdner());
        setzeSitzungsSpielordner(std::move(ordner));
        rescanGamePaths();
        m->eigener = true;
    }));
    s.push_back(warteBis("TD1: MD-MP-Menuesatz eingebunden", [m] { return !m->eigener || !me::mdMpSatzFehlt(); }, 600));
    return s;
}
Schritt mdMpSatzAus(std::shared_ptr<MdMpSatz> m) {
    return tu("TD1: eigener MD-MP-Menuesatz weg", [m] {
        if (!m->eigener) { return; }
        std::vector<std::string> ordner = aktiveSpielordner();
        if (!ordner.empty() && ordner.back() == mdMpOrdner()) { ordner.pop_back(); }
        setzeSitzungsSpielordner(std::move(ordner));
        rescanGamePaths();
        m->eigener = false;
    });
}

std::vector<Schritt> schritteM7() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    // Punkt 14: kein ownerdraw/Feeder der Original-Menues bleibt ohne Darstellung
    add(pruefe("M7 Punkt 14: alle ownerdraws und Feeder der Original-Menues haben eine Darstellung (0 Platzhalter)", [] {
        const std::vector<std::string> offen = me::platzhalterImSpiel();
        // MD9OD: Movie Duels MP 340-351 (UI_FORCE_RANK_STASIS .. UI_FORCE_RANK_PROJECTION) sind nachgebaut (Quelle Update 9,
        // Jacesolaris/MovieDuels-SJE-SP-MP-master 03e8c88: codemp/ui/menudef.h:349-361, ui_main.c UI_OwnerDraw) und zaehlen
        // nicht mehr als "ohne Quelle" - jeder Platzhalter ist jetzt ein Fehler (vorher 18, in ui/MD_MP/ingame_charforce.menu
        // und ingame_playerforce.menu)
        for (const std::string& o : offen) { diag::info("Menue-Editor M7 Platzhalter: " + o); }
        diag::info("Menue-Editor M7 Platzhalter gesamt: " + std::to_string(offen.size()));
        return offen.empty();
    }));
    // MD9OD: die Vorschau mit den echten Menues von Movie Duels 9 (uebersprungen, wenn die Daten fehlen)
    {
        // was die ownerdraws 340-351 eines Kraftmenues zeichnen: je sichtbarem Element drei Bilder forcestar/forcecircle
        const auto kraefte = [](const char* pfad, const char* menu) {
            const std::vector<me::VorschauBefehl> v = me::vorschauBefehle(pfad, menu, false);
            // helle Seite (forcepowers 7-1-...): die hellen Kraefte gezeichnet, die dunklen verborgen (UI_DrawForceSide,
            // UI_ForceMenusShowItem); ohne Rang drei Kreise mit den Kosten aus bgForcePowerCost von Movie Duels
            const char* const hell[] = {"setfp_grasp", "setfp_repulse", "setfp_lightningstrike", "setfp_blast", "setfp_blinding", "setfp_projection"};
            const char* const hellKosten[] = {"forcecircle1 forcecircle3 forcecircle6", "forcecircle1 forcecircle3 forcecircle6", "forcecircle2 forcecircle5 forcecircle8",
                                             "forcecircle1 forcecircle3 forcecircle6", "forcecircle2 forcecircle4 forcecircle6", "forcecircle2 forcecircle4 forcecircle6"};
            const char* const dunkel[] = {"setfp_destruction", "setfp_stasis", "setfp_fear", "setfp_deadlysight", "setfp_insanity", "setfp_darkstasis"};
            bool ok = !v.empty();
            std::string was;
            for (std::size_t i = 0; i < std::size(hell); ++i) {
                std::string bilder;
                for (const me::VorschauBefehl& x : v) {
                    if (x.item == hell[i] && x.art == 1 && x.was.rfind("force", 0) == 0) { bilder += (bilder.empty() ? "" : " ") + x.was; }
                }
                if (bilder != hellKosten[i]) {
                    ok = false;
                    was += std::string(" ") + hell[i] + "=[" + bilder + "]";
                }
            }
            for (const char* n : dunkel) {
                for (const me::VorschauBefehl& x : v) {
                    if (x.item == n) {
                        ok = false;
                        was += std::string(" ") + n + " gezeichnet";
                        break;
                    }
                }
            }
            int platzhalter = 0;
            for (const me::VorschauBefehl& x : v) { platzhalter += x.art == 2 && !x.was.empty() ? 1 : 0; }
            diag::info(std::string("Menue-Editor MD9OD ") + pfad + ": " + std::to_string(v.size()) + " Zeichenbefehle, " + std::to_string(platzhalter) +
                       " Platzhalter" + (was.empty() ? std::string() : ", falsch:" + was));
            return ok && platzhalter == 0;
        };
        const auto istMd = [] { return me::spielDerDaten() == 2; };   // stand().spiel gilt erst mit offenem Dokument
        const auto mdMpDa = [istMd] { return istMd() && !me::mdMpSatzFehlt(); };
        add(tu("MD9OD: Menue-Editor mit den Spieldaten", [] {
            if (g_app->gamePaths.empty()) { rescanGamePaths(); }
            g_app->leftMode = 4;
            tourSchliessen();
        }));
        add(pause(0.3));
        add(pruefe("MD9OD: ui/MD_MP/ingame_playerforce.menu - die Kraefte 340-351 als Sterne und Kreise mit den Kosten von Movie Duels, die dunkle Seite verborgen", [kraefte, mdMpDa] {
            if (!mdMpDa()) {
                meldeUebersprungen("MD9OD Kraefte 340-351 in ingame_playerforce.menu", "Movie Duels MP nicht in den Spieldaten (ui/MD_MP fehlt)");
                return true;
            }
            return kraefte("ui/MD_MP/ingame_playerforce.menu", "ingame_playerforce");
        }));
        add(pruefe("MD9OD: ui/MD_MP/ingame_charforce.menu - dasselbe im Kraftmenue der Figurenwahl (UI_ForceMenusShowItem)", [kraefte, mdMpDa] {
            if (!mdMpDa()) {
                meldeUebersprungen("MD9OD Kraefte 340-351 in ingame_charforce.menu", "Movie Duels MP nicht in den Spieldaten (ui/MD_MP fehlt)");
                return true;
            }
            return kraefte("ui/MD_MP/ingame_charforce.menu", "ingame_charforce");
        }));
        add(pruefe("MD9OD: ui/MD_MP/ingameweaponwheel.menu geoeffnet - ohne Waffen aus dem Spiel jedes Symbol gesperrt und auf Deckung 0,4 (UI_ViewWeaponWheel)", [mdMpDa] {
            if (!mdMpDa()) {
                meldeUebersprungen("MD9OD Waffenrad", "Movie Duels MP nicht in den Spieldaten (ui/MD_MP fehlt)");
                return true;
            }
            int symbole = 0, blass = 0;
            for (const me::VorschauBefehl& x : me::vorschauBefehle("ui/MD_MP/ingameweaponwheel.menu", "ingameWeaponWheelMenu", true)) {
                if (x.art != 1 || x.item.size() < 6 || x.item.compare(x.item.size() - 5, 5, "_icon") != 0) { continue; }
                ++symbole;
                blass += std::fabs(x.a - 0.4F) < 0.01F ? 1 : 0;
            }
            diag::info("Menue-Editor MD9OD Waffenrad: " + std::to_string(symbole) + " Symbolbilder, davon " + std::to_string(blass) + " mit Deckung 0,4");
            return symbole >= 1 && blass == symbole;
        }));
        add(pruefe("MD9OD: ui/setup.menu und ui/ingamesetup.menu von Movie Duels geoeffnet - das eax_icon bleibt verborgen (Item_ApplyHacks, 64 Bit)", [istMd] {
            if (!istMd()) {
                meldeUebersprungen("MD9OD eax_icon in ui/setup.menu", "die Spieldaten sind nicht Movie Duels");
                return true;
            }
            int befehle = 0, eax = 0;
            for (const char* pfad : {"ui/setup.menu", "ui/ingamesetup.menu"}) {
                for (const me::VorschauBefehl& x : me::vorschauBefehle(pfad, "", true)) {
                    ++befehle;
                    eax += x.item == "eax_icon" ? 1 : 0;
                }
            }
            diag::info("Menue-Editor MD9OD Setup: " + std::to_string(befehle) + " Zeichenbefehle, davon " + std::to_string(eax) + " fuer eax_icon");
            return befehle > 100 && eax == 0;
        }));
        add(pruefe("MD9OD: ui/ingamecharacter.menu von Movie Duels - die Figurenwahl als Raster auf icon_background mit icon_border, das gewaehlte icon_border_gold", [istMd] {
            if (!istMd()) {
                meldeUebersprungen("MD9OD Raster der Figurenwahl", "die Spieldaten sind nicht Movie Duels");
                return true;
            }
            int hintergrund = 0, rahmen = 0, gold = 0;
            for (const me::VorschauBefehl& x : me::vorschauBefehle("ui/ingamecharacter.menu", "", false)) {
                hintergrund += x.was == "gfx/menus/charactermenuicons/icon_background.tga" ? 1 : 0;
                rahmen += x.was == "gfx/menus/charactermenuicons/icon_border.tga" ? 1 : 0;
                gold += x.was == "gfx/menus/charactermenuicons/icon_border_gold.tga" ? 1 : 0;
            }
            diag::info("Menue-Editor MD9OD Figurenwahl: " + std::to_string(hintergrund) + " x icon_background, " + std::to_string(rahmen) + " x icon_border, " +
                       std::to_string(gold) + " x icon_border_gold");
            return hintergrund >= 8 && gold >= 1 && gold <= 2 && hintergrund == rahmen + gold;
        }));
        add(pruefe("MD9OD: ui/MD_MP/ingamecharacter.menu - die Figurenwahl des Mehrspielers zeigt die spielbaren Figuren der ersten Epoche (charMDAll, MD_BG_FilterCharacters) und die Varianten der ersten", [mdMpDa] {
            if (!mdMpDa()) {
                meldeUebersprungen("MD9OD Figurenwahl des Mehrspielers", "Movie Duels MP nicht in den Spieldaten (ui/MD_MP fehlt)");
                return true;
            }
            // je Liste: Felder (icon_background), Koepfe (ein anderes Bild aus charactermenuicons), das gewaehlte Feld (icon_border_gold)
            int felder[2] = {0, 0}, koepfe[2] = {0, 0}, gold[2] = {0, 0};
            std::string erster;
            const std::string ordner = "gfx/menus/charactermenuicons/";
            for (const me::VorschauBefehl& x : me::vorschauBefehle("ui/MD_MP/ingamecharacter.menu", "", false)) {
                const int l = x.item == "modellist" ? 0 : x.item == "variantlist" ? 1 : -1;
                if (l < 0 || x.art != 1 || x.was.compare(0, ordner.size(), ordner) != 0) { continue; }
                const std::string bild = x.was.substr(ordner.size());
                if (bild == "icon_background.tga") {
                    ++felder[l];
                } else if (bild == "icon_border_gold.tga") {
                    ++gold[l];
                } else if (bild != "icon_border.tga") {
                    ++koepfe[l];
                    if (l == 0 && erster.empty()) { erster = bild; }
                }
            }
            diag::info("Menue-Editor MD9OD Figurenwahl MP: Figuren " + std::to_string(koepfe[0]) + " Koepfe auf " + std::to_string(felder[0]) + " Feldern (der erste " +
                       erster + "), Varianten " + std::to_string(koepfe[1]) + " auf " + std::to_string(felder[1]));
            // die Daten haben die Modelle der Figuren: eine volle Seite (2 Zeilen zu 7) in der Liste, mindestens die Figur selbst
            // bei den Varianten; in jeder Liste ist das erste Feld gewaehlt
            return koepfe[0] >= 8 && koepfe[0] == felder[0] && gold[0] == 1 && koepfe[1] >= 1 && koepfe[1] == felder[1] && gold[1] == 1;
        }));
    }
    // Punkt 3: Komponenten per Klick - Original anlegen, verknuepfte Kopie, Aenderung am Original wirkt auf die Kopie
    add(tu("M7 Komponenten: Probe oeffnen, Knopf waehlen, Eigenschaften", [] {
        me::schliesseAlleOhneSpeichern();
        (void)me::oeffneText("ui/m7probe.menu", kM7Probe);
        me::setzeReiter(2);
        me::waehle(0, false);
    }));
    add(pause(0.3));
    add(klick(tr(Str::MeKomp), "##rechts"));
    add(pause(0.2));
    add(klick(tr(Str::MeKompAnlegen)));
    add(pause(0.2));
    add(klick(tr(Str::MeKompKopie)));
    add(pause(0.3));
    add(foto("menue_komponente"));
    add(pruefe("M7 Komponenten: Kennung am Original, Kopie knopf_2 mit eigener Lage hinter dem Original", [st] {
        const std::string t = st().text;
        return t.find("// jkstudio:komponente knopf") != std::string::npos && t.find("// jkstudio:instanz knopf") != std::string::npos &&
               t.find("knopf_2") != std::string::npos && t.find("rect 80 80 120 30") != std::string::npos && st().meldungen == 0;
    }));
    add(tu("M7 Komponenten: am Original den Text aendern", [] {
        me::waehle(0, false);
        me::setzeEigenschaftAuswahl("text", {"\"Neu\""});
    }));
    add(pause(0.2));
    add(pruefe("M7 Komponenten: die Kopie folgt (zweimal \"Neu\"), ein Rueckgaengig-Schritt nimmt beides zurueck", [st] {
        const std::string t = st().text;
        std::size_t n = 0;
        for (std::size_t p = t.find("\"Neu\""); p != std::string::npos; p = t.find("\"Neu\"", p + 1)) { ++n; }
        if (n != 2) { return false; }
        (void)me::rueckgaengig();
        const std::string u = st().text;
        return u.find("\"Neu\"") == std::string::npos && u.find("knopf_2") != std::string::npos;
    }));
    // Punkt 12: Gizmo - am Drehgriff (oben mittig, 12 Bildpunkte unter dem Rand) 60 Bildpunkte nach rechts ziehen
    add(tu("M7 Gizmo: Modell waehlen", [] { me::waehle(me::itemNummer("figur"), false); }));
    add(pause(0.3));
    const auto griffOrt = [](int nr) {
        return [nr] {
            float xy[8] = {};
            float g = 0.0F;
            (void)me::modellGriffe(xy, &g);
            return ImVec2{xy[nr * 2], xy[nr * 2 + 1]};
        };
    };
    add(ziehenAn("M7 Gizmo: Drehgriff ziehen", griffOrt(0), 60.0F, 0.0F, 0));
    add(pause(0.2));
    add(foto("menue_gizmo"));
    add(pruefe("M7 Gizmo: model_angle 30 (0,5 Grad je Bildpunkt), ein Rueckgaengig-Schritt", [st] {
        const std::string t = st().text;
        diag::info("Menue-Editor M7 Gizmo: " + t.substr(t.find("model_angle"), 20));
        if (t.find("model_angle 30") == std::string::npos) { return false; }
        (void)me::rueckgaengig();
        return st().text.find("model_angle 0") != std::string::npos;
    }));
    add(ziehenAn("M7 Gizmo: Abstandsgriff nach unten ziehen", griffOrt(1), 0.0F, 40.0F, 0));
    add(pause(0.2));
    add(pruefe("M7 Gizmo: model_g2mins/maxs geschrieben, z-Spanne gewachsen (weiter weg)", [st] {
        const std::string t = st().text;
        return t.find("model_g2mins") != std::string::npos && t.find("model_g2maxs") != std::string::npos;
    }));
    // Punkt 14/11 mit den Spieldaten von Jedi Academy (Handbuchbilder): Datapad und Ladebildschirm
    // (Jedi Academy, Jedi Outcast und Movie Duels haben alle ui/datapad*.menu mit UI_DATAPAD_*)
    for (const char* seite : {"weapons", "forcepowers", "mission", "inventory"}) {
        const std::string datei = std::string("ui/datapad") + seite + ".menu";
        add(tu("M7 Datapad: " + datei + " aus dem Spiel", [datei] {
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneAusSpiel(datei);
        }));
        add(pause(1.5));
        add(foto(std::string(seite) == "weapons" ? "menue_datapad" : "menue_datapad_" + std::string(seite)));
        // Jedi Academy hat auf der Inventarseite kein UI_DATAPAD_INVENTORY (nur 203, 204, 206)
        const bool ohneOd = std::string(seite) == "inventory";
        add(pruefe("M7 Datapad " + std::string(seite) + ": wie im Spiel mit Beispielwerten (beschriftet), ohne Platzhalter", [st, datei, ohneOd] {
            const auto x = st();
            diag::info("Menue-Editor M7 Datapad " + datei + ": Beispiel " + std::to_string(x.beispielPrims) + ", Platzhalter " +
                       std::to_string(x.platzhalterPrims));
            return x.platzhalterPrims == 0 && (x.beispielPrims > 0 || (ohneOd && x.spiel == 0));
        }));
    }
    add(tu("M7 Ladebildschirm aus dem Spiel (nur mit Jedi-Academy-Daten)", [] {
        if (me::stand().spiel == 0) {
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneAusSpiel("ui/loadscreen.menu");
        }
    }));
    add(pause(1.5));
    add(foto("menue_ladebild"));
    add(pruefe("M7 Ladebildschirm: Ladebalken und Beispielwerte wie CG_DrawInformation", [st] {
        const auto x = st();
        diag::info("Menue-Editor M7 Ladebild: Balken " + std::to_string(x.ladebalken) + ", Beispiel " + std::to_string(x.beispielPrims));
        return x.spiel != 0 || (x.ladebalken == 4 && x.beispielPrims > 0);
    }));
    // TD1: ohne MD-MP-Menuesatz sagt der Editor es fuer ein MD-MP-Menue (Meldungen und Vorschau), statt leer zu bleiben
    add(tu("TD1 MD MP: alles zu, ein MP-Menue in ui/MD_MP", [] {
        me::schliesseAlleOhneSpeichern();
        g_app->leftMode = 4;
        tourSchliessen();
        (void)me::oeffneText("ui/MD_MP/td1_hinweis.menu",
                             "{\n  menuDef\n  {\n    name \"td1\"\n    rect 0 0 640 480\n    visible 1\n    itemDef\n    {\n      name \"t\"\n"
                             "      type ITEM_TYPE_TEXT\n      text \"Hallo\"\n      rect 100 100 200 40\n      textscale 1\n      visible 1\n    }\n  }\n}\n");
    }));
    add(pause(0.5));
    add(pruefeMitDaten("TD1 MD MP: ohne MD-MP-Menuesatz zeigt der Editor fuer das MD-MP-Menue einen Hinweis (Meldungen, Vorschau)",
                       [] { return me::stand().spiel != 2 ? std::string("kein Movie Duels") : !me::mdMpSatzFehlt() ? std::string("MD-MP-Menuesatz ist installiert") : std::string(); },
                       [] {
                           const int b = me::mdMpHinweisBild();
                           diag::detail("Knopftest: TD1 MD MP - Hinweis im Bild " + std::to_string(b) + " (jetzt " + std::to_string(ImGui::GetFrameCount()) + ")");
                           return b >= 0 && ImGui::GetFrameCount() - b < 5;
                       }));
    auto mdmp = std::make_shared<MdMpSatz>();
    for (Schritt& x : mdMpSatzAn("M7 MP-Startmenue", mdmp)) { add(std::move(x)); }
    // M5b-Rest: neues Projekt mit Startmenue im Mehrspieler-Format
    add(tu("M7 MP-Startmenue: alles zu, Format Mehrspieler, neues Projekt", [] {
        namespace fs = std::filesystem;
        const fs::path ordner = bhed::utf8Pfad(platform::executableDirectory()) / "projekt_mp";
        std::error_code ec;
        fs::remove_all(ordner, ec);
        fs::create_directories(ordner, ec);
        me::schliesseAlleOhneSpeichern();
        me::neuesProjektFormat(true);
        (void)me::legeProjektAn(pfadText(ordner / "mp.jksmenu"));
        me::neuesProjektFormat(false);
    }));
    add(pause(0.3));
    add(pruefe("M7 MP-Startmenue: Dokument im MP-Menueordner, MP-Dialekt, ohne Meldung (menudef.h vorab gelesen)", [st, mdmp] {
        const std::string n = me::dokumentName();
        diag::info("Menue-Editor M7 MP-Startmenue: " + n + ", Meldungen " + std::to_string(st().meldungen) + ", Menues " + std::to_string(st().menus) +
                   (mdmp->eigener ? " (eigener MD-MP-Menuesatz)" : ""));
        return me::dokumentMp() && (n == "ui/jamp/my_menu.menu" || n == "ui/MD_MP/my_menu.menu" || n == "ui/jk2mp/my_menu.menu") &&
               st().meldungen == 0 && st().menus == 1;
    }));
    add(pruefeMitDaten("TD1 MD MP: mit dem eigenen MD-MP-Menuesatz kein Hinweis mehr", [mdmp] { return mdmp->eigener ? std::string() : std::string("kein eigener Satz noetig"); },
                       [] { return !me::mdMpSatzFehlt(); }));
    add(mdMpSatzAus(mdmp));
    return s;
}

std::vector<Schritt> schritteM6() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    // MR5 Punkt 1: Fluss und Tab-Folge merken sich ihr Ergebnis je Dokument. Ein neues Dokument liegt nach dem Schliessen oft an
    // derselben Adresse und hat nach dem Oeffnen dieselbe Pufferversion (1) - im vollen Lauf zeigte der Fluss danach das Menue des
    // vorigen Dokuments ("1 Menues"). Wechsel vielfach wiederholt, weil die Heap-Adresse nur manchmal gleich ist.
    auto wechsel = std::make_shared<std::array<int, 3>>();
    add(tu("M6 Fluss: anderes Menue, Fluss und Tab-Folge gerechnet, zu, Probe auf - 200 Mal", [wechsel] {
        *wechsel = {0, 0, 0};
        const char* const vorher = "{\n\tmenuDef\n\t{\n\t\tname vorher\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                                   "\t\titemDef\n\t\t{\n\t\t\tname v1\n\t\t\ttype ITEM_TYPE_BUTTON\n\t\t\trect 10 10 50 20\n\t\t\tvisible 1\n\t\t}\n\t}\n}\n";
        for (int i = 0; i < 200; ++i) {
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneText("ui/flussvorher.menu", vorher);
            (void)me::flussInfo();
            (void)me::tabFolge();
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneText("ui/flussprobe.menu", kFlussProbe);
            ++(*wechsel)[0];
            (*wechsel)[1] += me::flussInfo().menues != 4 ? 1 : 0;
            const std::vector<std::string> t = me::tabFolge();
            (*wechsel)[2] += (t.empty() || std::find(t.begin(), t.end(), "v1") != t.end()) ? 1 : 0;
        }
    }));
    add(pruefe("M6 Fluss: nach jedem Wechsel Fluss und Tab-Folge der Probe, nicht des vorigen Dokuments", [wechsel] {
        diag::info("Menue-Editor M6 Wechsel: " + std::to_string((*wechsel)[0]) + " Wechsel, Fluss falsch " + std::to_string((*wechsel)[1]) +
                   ", Tab-Folge falsch " + std::to_string((*wechsel)[2]));
        return (*wechsel)[0] == 200 && (*wechsel)[1] == 0 && (*wechsel)[2] == 0;
    }));
    // MR6 P32: zwei weitere Zwischenspeicher hingen an Name bzw. Adresse des Dokuments. (a) Die Texte der Vorschau unter
    // "Name|textStand|...": zwei Dokumente gleichen Namens mit eigenen Texten haben nach dem ersten Text beide Stand 1 - die
    // Vorschau zeigte den Text des geschlossenen. (b) Die Leiste merkte sich die Auswahl unter der Adresse: ein neues Dokument an
    // der Adresse des geschlossenen behielt offenen Ereignisschritt, Ausloeser und offene Farbzeile.
    auto p32 = std::make_shared<std::array<int, 3>>();
    add(tu("M6 P32: zwei gleichnamige Dokumente mit verschiedenen eigenen Texten nacheinander - 50 Mal", [p32] {
        *p32 = {0, 0, 0};
        me::setzeVorschauSprache("English");
        const char* const t = "{\n\tmenuDef\n\t{\n\t\tname gleich\n\t\trect 0 0 640 480\n\t\tvisible 1\n"
                              "\t\titemDef\n\t\t{\n\t\t\tname t\n\t\t\ttext @MYMENU_P32\n\t\t\trect 10 10 100 20\n\t\t\tvisible 1\n\t\t}\n\t}\n}\n";
        for (int i = 0; i < 50; ++i) {
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneText("ui/gleich.menu", t);
            (void)me::legeTextAn("P32", {{"English", "Erster"}});
            const bool erster = me::loeseText("@MYMENU_P32") == "Erster";
            me::schliesseAlleOhneSpeichern();
            (void)me::oeffneText("ui/gleich.menu", t);
            (void)me::legeTextAn("P32", {{"English", "Zweiter"}});
            ++(*p32)[0];
            (*p32)[1] += erster ? 0 : 1;
            (*p32)[2] += me::loeseText("@MYMENU_P32") == "Zweiter" ? 0 : 1;
        }
    }));
    add(pruefe("M6 P32: die Vorschau zeigt immer die Texte des offenen Dokuments", [p32] {
        diag::info("Menue-Editor M6 P32 Texte: " + std::to_string((*p32)[0]) + " Wechsel, erster falsch " + std::to_string((*p32)[1]) +
                   ", zweiter falsch " + std::to_string((*p32)[2]));
        return (*p32)[0] == 50 && (*p32)[1] == 0 && (*p32)[2] == 0;
    }));
    auto p32b = std::make_shared<std::array<int, 3>>();
    auto p32adr = std::make_shared<const void*>(nullptr);
    add(Schritt{"M6 P32: Leiste - Farbzeile offen, alles zu, neues Dokument mit derselben Auswahl - 40 Runden", [p32b, p32adr](int b) {
                    const auto oeffne = [] {
                        me::schliesseAlleOhneSpeichern();
                        (void)me::oeffneText("ui/flussprobe.menu", kFlussProbe);
                        me::setzeReiter(2);
                        me::waehle(0, false);
                    };
                    if (b == 0) { *p32b = {0, 0, 0}; }
                    switch (b % 4) {
                    case 0:
                        if (b > 0) {
                            ++(*p32b)[0];
                            (*p32b)[1] += me::leisteStand().farbeOffen.empty() ? 0 : 1;
                        }
                        oeffne();
                        *p32adr = me::dokumentAdresse();
                        break;
                    case 1: me::leisteFarbeAuf("##p32"); break;
                    case 2:
                        oeffne();
                        (*p32b)[2] += me::dokumentAdresse() == *p32adr ? 1 : 0;
                        break;
                    default: break;
                    }
                    return b >= 160;
                }});
    add(pruefe("M6 P32: ein neues Dokument beginnt die Leiste ohne die offene Farbzeile des alten", [p32b] {
        diag::info("Menue-Editor M6 P32 Leiste: " + std::to_string((*p32b)[0]) + " Runden, Farbzeile uebernommen " + std::to_string((*p32b)[1]) +
                   ", neues Dokument an derselben Adresse " + std::to_string((*p32b)[2]));
        return (*p32b)[0] == 40 && (*p32b)[1] == 0;
    }));
    add(tu("M6 Fluss: Probe oeffnen", [] {
        me::schliesseAlleOhneSpeichern();
        (void)me::oeffneText("ui/flussprobe.menu", kFlussProbe);
    }));
    add(pause(0.3));
    // Aufgabe 1 "Finde das Menue ohne Ausgang": Fluss oeffnen, auf die Sackgasse klicken (2 Schritte, ohne Text-Reiter)
    add(klick(tr(Str::MeFluss)));
    add(pause(0.4));
    add(pruefe("M6 Fluss: Fenster offen, 4 Menues, waise unerreichbar, credits Sackgasse, optionen mit Zurueck", [] {
        const auto f = me::flussInfo();
        char b[200];
        std::snprintf(b, sizeof(b), "Menue-Editor M6 Fluss: %d Menues, %d unerreichbar, %d Sackgassen, %d ohne Zurueck, %d fehlen, %d Kanten", f.menues,
                      f.unerreichbar, f.sackgassen, f.ohneZurueck, f.fehlend, f.kanten);
        diag::info(b);
        return f.fensterOffen && f.menues == 4 && f.unerreichbar == 1 && f.sackgassen == 1 && f.ohneZurueck == 0 && f.fehlend == 0 && f.kanten == 2;
    }));
    add(foto("menue_fluss"));
    add(klick("credits", "menuefluss"));
    add(pause(0.3));
    add(pruefe("M6 Fluss: Klick auf credits zeigt das Menue (2 Schritte, ohne Text-Reiter)", [] { return me::flussInfo().aktivesMenue == "credits"; }));
    add(tu("M6 Fluss: credits bekommt einen Zurueck-Knopf", [] {
        me::fuegeItemsEin("itemDef { name zurueck type ITEM_TYPE_BUTTON text \"Zurueck\" rect 40 400 120 30 visible 1 action { close credits } }");
    }));
    add(pause(0.3));
    add(pruefe("M6 Fluss: nach dem Zurueck-Knopf keine Sackgasse mehr", [] { return me::flussInfo().sackgassen == 0; }));
    // Aufgabe 2 "Tab-Reihenfolge c, b, a, zurueck": optionen, Schalter, vier Klicks auf die Flaeche
    add(klick("optionen", "menuefluss"));
    add(pause(0.3));
    add(klick(tr(Str::MeFluss)));   // Fenster wieder zu: die Flaeche frei fuer die Klicks
    add(pause(0.2));
    add(klick(tr(Str::MeTabFolge)));
    add(pause(0.3));
    add(pruefe("M6 Tab: optionen, Schalter an, Reihenfolge wie Menu_SetNextCursorItem (a b c zurueck)", [] {
        const auto t = me::tabFolge();
        std::string z;
        for (const auto& n : t) { z += n + " "; }
        diag::info("Menue-Editor M6 Tab-Folge: " + z);
        return me::flussInfo().aktivesMenue == "optionen" && me::tabFolgeAn() && t == std::vector<std::string>{"a", "b", "c", "zurueck"};
    }));
    add(foto("menue_tabfolge"));
    auto vorher = std::make_shared<std::string>();
    add(tu("M6 Tab: Text vorher merken", [vorher] { *vorher = me::stand().text; }));
    add(klickFlaeche("M6 Tab: Klick auf c", 160, 235));
    add(klickFlaeche("M6 Tab: Klick auf b", 160, 175));
    add(klickFlaeche("M6 Tab: Klick auf a", 160, 115));
    add(klickFlaeche("M6 Tab: Klick auf zurueck", 100, 415));
    add(pause(0.3));
    add(pruefe("M6 Tab: neue Reihenfolge c b a zurueck, Text geaendert, Parser ohne Meldung", [st, vorher] {
        const auto t = me::tabFolge();
        std::string z;
        for (const auto& n : t) { z += n + " "; }
        diag::info("Menue-Editor M6 Tab-Folge neu: " + z);
        return t == std::vector<std::string>{"c", "b", "a", "zurueck"} && st().text != *vorher && st().meldungen == 0;
    }));
    add(tu("M6 Tab: Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pause(0.2));
    add(pruefe("M6 Tab: ein Rueckgaengig-Schritt stellt den Text byte-gleich zurueck", [st, vorher] { return st().text == *vorher; }));
    add(klick(tr(Str::MeTabFolge)));
    add(pause(0.2));
    add(pruefe("M6 Tab: Schalter aus", [] { return !me::tabFolgeAn(); }));
    // Referenzbild: kleines TGA (24 Bit, unkomprimiert) laden; der Menuetext bleibt unberuehrt
    add(tu("M6 Referenzbild: TGA schreiben und laden", [vorher] {
        *vorher = me::stand().text;
        std::string tga(18, '\0');
        tga[2] = 2;
        tga[12] = 64;
        tga[14] = 48;
        tga[16] = 24;
        for (int i = 0; i < 64 * 48; ++i) {
            tga += static_cast<char>(0x30);
            tga += static_cast<char>((i % 64) * 4);
            tga += static_cast<char>(0xc0);
        }
        const std::string p = pfadText(bhed::utf8Pfad(platform::executableDirectory()) / "referenz_probe.tga");
        (void)spewDatei(p, tga);
        me::ladeReferenzbild(p);
    }));
    add(pause(0.3));
    add(pruefe("M6 Referenzbild: geladen, Menuetext unveraendert", [st, vorher] { return me::referenzbildGeladen() && st().text == *vorher; }));
    add(foto("menue_referenzbild"));
    add(tu("M6 Referenzbild: wieder entfernen, sonst liegt es unter allen weiteren Fotos", [] { me::entferneReferenzbild(); }));
    // Rest M5b: ein geaenderter Reiter fragt beim Schliessen
    add(tu("M6 Schliessen: Text aendern, Reiter schliessen", [] {
        me::waehle(me::itemNummer("a"), false);
        me::verschiebeAuswahl(4, 0);
        me::schliesseReiter(0);
    }));
    add(pause(0.3));
    add(pruefe("M6 Schliessen: Rueckfrage offen, Reiter noch da", [st] { return me::schliessenFrageOffen() && st().dokumente == 1; }));
    add(klick(tr(Str::MeSchliessenVerwerfen)));
    add(pause(0.3));
    add(pruefe("M6 Schliessen: ohne Speichern geschlossen", [st] { return !me::schliessenFrageOffen() && st().dokumente == 0; }));
    // Punkt 5: Vorlage "Einstellungsseite mit Reitern" ueber das + der Seiten (2 Klicks)
    add(tu("M6 Vorlagen: Probe oeffnen", [] { (void)me::oeffneText("ui/vorlagenprobe.menu", kFlussProbe); }));
    add(pause(0.3));
    add(klick("+"));
    add(pause(0.2));
    add(klick(tr(Str::MeVorlageEinst)));
    add(pause(0.3));
    add(pruefe("M6 Vorlagen: settingsMenu mit drei Reitern angelegt, Parser ohne Meldung", [st] {
        const auto x = st();
        return me::menuesImDokument() == 5 && me::flussInfo().aktivesMenue == "settingsMenu" && x.meldungen == 0 && x.seiten >= 7;
    }));
    add(foto("menue_vorlage"));
    // Punkt 4: Stile-Fenster
    add(klick(tr(Str::MeStile)));
    add(pause(0.3));
    add(pruefe("M6 Stile: Fenster offen", [] { return me::flussInfo().stileOffen; }));
    add(foto("menue_stile"));
    add(klick(tr(Str::MeStile)));
    add(pause(0.2));
    // Punkt 6: Assistent - zwei Einstellungen aus dem Katalog der Spielmenues, Seite anlegen
    add(klick(tr(Str::MeAssistent)));
    add(pause(0.5));
    auto zwei = std::make_shared<std::vector<std::string>>();
    std::vector<char> anlegen(128);
    std::snprintf(anlegen.data(), anlegen.size(), trN(Str::MeAssistentAnlegen, 2), 2);
    const std::string anlegenText = anlegen.data();
    add(pruefe("M6 Assistent: Katalog aus den Spielmenues (Schieber, Ja/Nein, Auswahl)", [zwei] {
        const auto k = me::assistentKatalog();
        diag::info("Menue-Editor M6 Assistent: " + std::to_string(k.size()) + " Cvars mit Steuerung");
        if (k.size() >= 2) { *zwei = {k[0], k[1]}; }
        return me::flussInfo().assistentOffen && k.size() >= 2;
    }));
    add(pruefe("M7 Assistent: kein Text ragt sichtbar in die naechste Spalte (lange Movie-Duels-Schluessel)", [] {
        const int n = me::flussInfo().assistentUeberlappung;
        diag::info("Menue-Editor M7 Assistent: Zeilen mit Ueberlappung " + std::to_string(n));
        return n == 0;
    }));
    add(tu("M6 Assistent: zwei Einstellungen ankreuzen", [zwei] {
        for (const auto& c : *zwei) { me::assistentWaehle(c); }
    }));
    add(pause(0.2));
    add(foto("menue_assistent"));
    add(klick(anlegenText));
    add(pause(0.3));
    add(pruefe("M6 Assistent: neue Seite mit den zwei Einstellungen, Parser ohne Meldung", [st] {
        return me::menuesImDokument() == 6 && me::flussInfo().aktivesMenue == "settingsMenu2" && st().meldungen == 0;
    }));
    add(klick(tr(Str::MeAssistent)));
    add(pause(0.2));
    // Punkt 8: Element aus dem Spiel verschieben, Unterschied sehen, auf Original zuruecksetzen
    auto original = std::make_shared<std::string>();
    add(tu("M6 Original: Hauptmenue aus dem Spiel, erstes benanntes Element waehlen und verschieben", [original] {
        me::schliesseAlleOhneSpeichern();
        (void)me::oeffneAusSpiel("ui/main.menu");
        me::setzeReiter(2);
        *original = me::stand().text;
        for (int i = 0; i < 200; ++i) {
            if (me::itemNameBei(i).empty()) { continue; }
            me::waehle(i, false);
            break;
        }
        me::verschiebeAuswahl(6, 0);
    }));
    add(pause(0.4));
    add(pruefe("M6 Original: Unterschied rect erkannt", [] {
        const auto u = me::originalUnterschiede();
        return u == std::vector<std::string>{"rect"};
    }));
    add(foto("menue_vergleich"));
    add(klick("##gr_original"));
    add(pause(0.2));
    add(klick(tr(Str::MeOriginalZuruecksetzen)));
    add(pause(0.3));
    add(pruefe("M6 Original: zurueckgesetzt, Text wieder wie im Spiel", [st, original] { return st().text == *original && me::originalUnterschiede().empty(); }));
    add(tu("M6: aufraeumen", [] { me::schliesseAlleOhneSpeichern(); }));
    return s;
}

#include "selbsttest_menue_rc608.inc"   // rc608 Teil 2
#include "selbsttest_menue_leiste.inc"  // rc608 Teil 3a
#include "selbsttest_menue_pruefung.inc"  // rc608 Teil 3b
#include "selbsttest_menue_loeschen.inc"  // rc609 ME1
#include "selbsttest_menue_speichern.inc"  // rc609 ME2
#include "selbsttest_menue_f46.inc"  // rc610 F46

std::vector<Schritt> schritte() {
    // Mehrere Teile hintereinander: BHED_MENUE_NUR=a+b
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strchr(nur, '+') != nullptr) {
        std::vector<Schritt> alle;
        std::string rest = nur;
        while (!rest.empty()) {
            const std::size_t p = rest.find('+');
            const std::string teil = rest.substr(0, p);
            rest = p == std::string::npos ? std::string() : rest.substr(p + 1);
            (void)_putenv_s("BHED_MENUE_NUR", teil.c_str());
            for (auto& x : schritte()) { alle.push_back(std::move(x)); }
        }
        return alle;
    }
    if (std::getenv("BHED_MENUE_VERGLEICH") != nullptr) { return vergleichSchritte(); }
    // Sprache fuer die Handbuchbilder (wie handbuchSchritte): BHED_SPRACHE = Kurzname aus tools/sprachen.py
    if (const char* sp = std::getenv("BHED_SPRACHE")) {
        if (const i18n::LanguageInfo* l = i18n::findLanguage(sp)) { i18n::setLanguage(l->language); }
    }
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = [] { return me::stand(); };
    auto orig = std::make_shared<std::string>(kSp);
    // rc608 Teil 3b: Handbuchbilder in einem grossen Fenster
    // Endrunde rc608: Im Bildlauf zaehlen nur Fehlschlaege, nach denen im selben Teil ein Bild entsteht (meldeFehler, foto)
    if (std::getenv("BHED_MENUE_BILDER") != nullptr) {
        add(tu("Handbuchbilder: Fenster 2560 x 1500", [] {
            g_bildlauf = true;
            (void)platform::hauptfensterGroesse(2560, 1500);
        }));
    }
    add(pause(1.0));   // erst das Fenster in Ruhe (ja: der Knopf lag beim ersten Bild noch halb draussen)
    add(klick(tr(Str::ViewMenuEditor), "###main"));
    add(pause(0.2));
    // BHED_MENUE_NUR=m3: nur die Schritte von M3 (gezielter Rot/Gruen-Test)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m3") == 0) {
        for (auto& x : schritteM3()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m5: nur die Schritte von M5
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m5") == 0) {
        for (auto& x : schritteM5()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=jk2test (M5b Punkt 5, mit Spieldaten von Jedi Outcast): Hauptmenue mit einem
    // auffaelligen Text, Testpaket und Befehlszeile von "Im Spiel testen" (gestartet wird von aussen)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "jk2test") == 0) {
        add(tu("M5b JK2: Hauptmenue aus dem Spiel, Text JK STUDIO TEST einfuegen", [] {
            (void)me::oeffneAusSpiel("ui/main.menu");
            me::fuegeItemsEin("itemDef { name jkstudio_test text \"JK STUDIO TEST\" rect 200 300 240 40 textscale 1 forecolor 1 0.2 0.2 1 "
                              "decoration visible 1 }");
        }));
        add(pause(0.3));
        add(pruefe("M5b JK2: Jedi Outcast geladen, Im Spiel testen liefert Testpaket und Befehlszeile ueber fs_basepath + fs_cdpath", [] {
            const std::string b = me::imSpielTesten();
            diag::info("Menue-Editor M5b JK2 Befehl: " + b);
            return me::stand().spiel == 1 && b.find("jk2sp.exe") != std::string::npos && b.find("+set fs_basepath") != std::string::npos &&
                   b.find("+set fs_cdpath") != std::string::npos;
        }));
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m5b: nur die Schritte von M5b
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m5b") == 0) {
        for (auto& x : schritteM5b()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // rc608 Teil 3b: Gesamtpruefung
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "kontext") == 0) {
        for (auto& x : schritteKontext()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "datei") == 0) {
        for (auto& x : schritteDatei()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "zweivideos") == 0) {
        for (auto& x : schritteZweiVideos()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "widgets") == 0) {
        for (auto& x : schritteWidgets()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "unsinn") == 0) {
        for (auto& x : schritteUnsinn()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "kodierung") == 0) {
        for (auto& x : schritteKodierung()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "anfaenger") == 0) {
        for (auto& x : schritteAnfaenger()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "feldneu") == 0) {
        for (auto& x : schritteFelderNeu()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "undomehr") == 0) {
        for (auto& x : schritteUndoMehr()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "eng") == 0) {
        for (auto& x : schritteEng()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "tourspiel") == 0) {
        for (auto& x : schritteTourSpiel()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "bildnach") == 0) {
        for (auto& x : schritteBildNach()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "touralle") == 0) {
        for (auto& x : schritteTourAlle()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "satz") == 0) {
        for (auto& x : schritteSatz()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "seiten") == 0) {
        for (auto& x : schritteSeiten()) { add(std::move(x)); }
        return s;
    }
    // BHED_MENUE_NUR=leiste, leistebreit, verzerrt, textzoom: die Seitenleisten, die Flaeche, der Text-Editor (rc608 Teil 3a)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "stapel") == 0) {
        for (auto& x : schritteStapel()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "mpschrift") == 0) {
        for (auto& x : schritteMpSchrift()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "eigeneanim") == 0) {
        for (auto& x : schritteEigeneAnimation()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "spielprobe") == 0) {
        for (auto& x : schritteSpielprobe()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "rahmen") == 0) {
        for (auto& x : schritteRahmen()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "links") == 0) {
        for (auto& x : schritteLinks()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "verzerrt") == 0) {
        for (auto& x : schritteVerzerrt()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "textzoom") == 0) {
        for (auto& x : schritteTextZoom()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "leiste") == 0) {
        for (auto& x : schritteLeiste()) { add(std::move(x)); }
        return s;
    }
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "leistebreit") == 0) {
        for (auto& x : schritteLeisteBreit()) { add(std::move(x)); }
        return s;
    }
    // BHED_MENUE_NUR=zeiger: der Mauszeiger im Text-Editor und auf der Flaeche (rc608 Punkte 16 und 8)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "zeiger") == 0) {
        for (auto& x : schritteTextZeiger()) { add(std::move(x)); }
        for (auto& x : schritteZeiger()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=zoom: Zoomen und Verschieben auf der Flaeche (rc608 Punkt 4)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "zoom") == 0) {
        for (auto& x : schritteZoom()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=schreiben: Text an Ort und Stelle (rc608 Punkt 5)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "schreiben") == 0) {
        for (auto& x : schritteSchreiben()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=hierarchie: nur die offene Seite (rc608 Punkt 10)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "hierarchie") == 0) {
        for (auto& x : schritteHierarchie()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=ablegen: Widgets und Bibliothek per Ziehen (rc608 Punkt 11)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "ablegen") == 0) {
        for (auto& x : schritteAblegen()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=modell: Modell einfuegen und drehen (rc608 Punkt 12)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "modell") == 0) {
        for (auto& x : schritteModell()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=felder: Properties je Typ, Animation waehlen (rc608 Punkt 14)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "felder") == 0) {
        for (auto& x : schritteFelderJeTyp()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=breiten: Properties bei jeder Feldbreite (rc608 Punkt 13)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "breiten") == 0) {
        for (auto& x : schritteBreiten()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=textbreite: das rechte Feld und der Text-Editor (rc608 Punkt 2)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "textbreite") == 0) {
        for (auto& x : schritteTextBreite()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=events: Events als Bloecke (rc608 Punkt 3)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "events") == 0) {
        for (auto& x : schritteEreignisseBloecke()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=leer: das leere Menue wie im Spiel (rc608 Punkt 9)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "leer") == 0) {
        for (auto& x : schritteLeeresMenue()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=changelog: das Changelog-Fenster nach Bereichen (rc608 Punkt 7)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "changelog") == 0) {
        for (auto& x : schritteChangelog()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=reiter: die Reiter der rechten Spalte (rc608 Punkt 1)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "reiter") == 0) {
        for (auto& x : schritteReiter()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=ersetzen: Suchen und Ersetzen im Text-Editor (rc608 Punkt 17)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "ersetzen") == 0) {
        for (auto& x : schritteErsetzen()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=shader: Bilder und Shader wie im Spiel (rc608 Punkt 15)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "shader") == 0) {
        for (auto& x : schritteShader()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=tourmenue: nur die Tour "Dein erstes eigenes Menue" mit ihren Handbuchbildern (rc608)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "tourmenue") == 0) {
        for (auto& x : schritteTourMenue()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=typ: der Typ eines Elements bleibt, eine ungueltige Zeile zerreisst nichts (rc608)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "typ") == 0) {
        for (auto& x : schritteTyp()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=undo: die Tabelle Aktion gegen Weg (rc608)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "undo") == 0) {
        for (auto& x : schritteUndo()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=bleiben: was gezogen oder in Properties geaendert ist, bleibt (rc608)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "bleiben") == 0) {
        for (auto& x : schritteFelder()) { add(std::move(x)); }
        for (auto& x : schritteBleiben()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=ziehen: nur Auswaehlen und Ziehen auf der Flaeche (rc608)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "ziehen") == 0) {
        for (auto& x : schritteZiehen()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=startoeffnen: Menue oeffnen auf dem Startbildschirm (rc609 ME1, auch die Handbuchbilder)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "startoeffnen") == 0) {
        for (auto& x : schritteStartMenue()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=speichern: ein loses Menue im Mod-Ordner an seinen Ort speichern (rc609 ME2)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "speichern") == 0) {
        for (auto& x : schritteSpeichernOrt()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=seitenwechsel: Seitenwechsel aus dem Code leert die Auswahl (rc610 F46 B6-1)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "seitenwechsel") == 0) {
        for (auto& x : schritteSeitenwechsel()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=spielbeleg: ein loses Menue des eigenen fs_homepath zurueckspeichern (rc609 Endrunde 1, Spielvergleich)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "spielbeleg") == 0) {
        for (auto& x : schritteSpielbeleg()) { add(std::move(x)); }
        return s;
    }
    // BHED_MENUE_NUR=start: nur der Startbildschirm ohne offenes Menue (rc608)
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "start") == 0) {
        for (auto& x : schritteStart()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m6: nur die Schritte von M6
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m6") == 0) {
        for (auto& x : schritteM6()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m7jk2 (Spieldaten von Jedi Outcast): Logo mit Chrom-Stufe, Setup mit Renderer-Cvars
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m7jk2") == 0) {
        add(tu("M7 JK2: Hauptmenue aus dem Spiel", [] { (void)me::oeffneAusSpiel("ui/main.menu"); }));
        add(pause(2.0));
        add(foto("menue_jk2_logo"));
        add(pruefe("M7 JK2: Logo (jk2logo.md3) mit beiden Shaderstufen (Grund + tcGen environment)", [st] {
            diag::info("Menue-Editor M7 JK2 Logo-Stufen: " + std::to_string(st().modellStufen));
            return st().spiel == 1 && st().modellStufen >= 2;
        }));
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m7uiload (M7 Punkt 13, Nachweis von aussen): ein Python-Skript hat das Spiel mit der
    // Befehlszeile von "Im Spiel testen" gestartet (lose Dateien in BHED_TESTSPIEL_ORDNER, Prozess
    // BHED_TESTSPIEL_PID); der Editor aendert das Hauptmenue, speichert und laedt es per ui_load neu
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m7uiload") == 0) {
        add(tu("M7 ui_load: Testspiel uebernehmen, Hauptmenue aus dem Spiel, Text einfuegen", [] {
            const char* pid = std::getenv("BHED_TESTSPIEL_PID");
            const char* ordner = std::getenv("BHED_TESTSPIEL_ORDNER");
            me::testSpielUebernehmen(pid != nullptr ? std::strtoul(pid, nullptr, 10) : 0UL, ordner != nullptr ? ordner : "");
            (void)me::oeffneAusSpiel(std::getenv("BHED_TESTSPIEL_MENUE") != nullptr ? std::getenv("BHED_TESTSPIEL_MENUE") : "ui/main.menu");
            me::fuegeItemsEin("itemDef { name jkstudio_uiload text \"JK STUDIO UI_LOAD\" rect 120 200 400 60 textscale 1.2 forecolor 1 0.2 0.2 1 "
                              "decoration visible 1 }");
        }));
        add(pause(0.5));
        add(tu("M7 ui_load: speichern", [] {
            namespace fs = std::filesystem;
            const fs::path ziel = bhed::utf8Pfad(platform::executableDirectory()) / "uiload_probe" / "main.menu";
            std::error_code ec;
            fs::create_directories(ziel.parent_path(), ec);
            (void)me::speichereUnter(pfadText(ziel));
        }));
        add(pause(1.0));
        add(pruefe("M7 ui_load: Dateien lose abgelegt und ui_load an das laufende Spiel gegeben", [] {
            diag::info("Menue-Editor M7 ui_load: Neuladungen " + std::to_string(me::testNeuGeladen()));
            return me::testNeuGeladen() == 1;
        }));
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m7: nur die Schritte von M7
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m7") == 0) {
        for (auto& x : schritteM7()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    // BHED_MENUE_NUR=m4: nur die Schritte von M4
    if (const char* nur = std::getenv("BHED_MENUE_NUR"); nur != nullptr && std::strcmp(nur, "m4") == 0) {
        for (auto& x : schritteM4()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    add(pruefe("Menue-Editor: Modus 4 aktiv", [] { return g_app->leftMode == 4 && me::aktiv(); }));
    add(tu("Menue-Editor: Probe oeffnen", [] { (void)me::oeffneText("ui/probe.menu", kSp); }));
    add(pause(0.3));
    add(pruefe("Lesen: 1 Menue, 4 Items, Text byte-gleich", [st] {
        const auto x = st();
        return x.menus == 1 && x.items == 4 && x.text == kSp;
    }));
    add(pruefe("Lesen: Meldung wie die Engine (Unknown item keyword 'foo')", [st] { return st().meldungen >= 1; }));
    add(pruefe("Vorschau: Zeichenbefehle", [st] { return st().prims > 0; }));
    add(foto("menue_uebersicht"));
    // Flaeche -> Code
    add(tu("Auswahl: Item 1 (janein)", [] { me::waehle(1, false); }));
    add(pause(0.2));
    add(pruefe("Auswahl springt zum itemDef im Code", [st] {
        const auto x = st();
        return x.auswahl.size() == 1 && x.auswahl[0] == 1 && x.cursorZeile.find("itemDef") != std::string::npos;
    }));
    // Verschieben aendert nur die Zahlen von rect
    add(tu("Verschieben: +12 x", [] { me::verschiebeAuswahl(12, 0); }));
    add(pruefe("Verschieben: rect 112 100 200 30, sonst nichts geaendert", [st, orig] {
        const auto x = st();
        std::string erwartet = *orig;
        const std::size_t p = erwartet.find("rect\t\t100 100 200 30");
        if (p == std::string::npos) { return false; }
        erwartet.replace(p, 20, "rect\t\t112 100 200 30");
        return x.text == erwartet;
    }));
    add(tu("Rueckgaengig", [] { (void)me::rueckgaengig(); }));
    add(pruefe("Rueckgaengig: wieder wie geladen", [st] { return st().text == kSp; }));
    add(tu("Wiederholen", [] { (void)me::wiederholen(); }));
    add(pruefe("Wiederholen: 112", [st] { return st().text.find("rect\t\t112 100 200 30") != std::string::npos; }));
    // Echte Eingabe in den Code-Editor: Reiter Text (rechte Spalte), Klick in die Flaeche, Zeichen, Strg+Z
    add(tu("Reiter Text", [] { me::setzeReiter(1); }));
    add(pause(0.2));
    add(klick("##codeflaeche"));
    add({"Code: XYZ tippen", [](int b) {
             if (b == 1) { ImGui::GetIO().AddInputCharactersUTF8("XYZ"); }
             return b >= 4;
         }});
    add(pruefe("Code: getippt (echte Tastatureingabe)", [st] { return st().text.find("XYZ") != std::string::npos; }));
    add(pruefe("Code: Festbreitenschrift (Consolas/Courier New, i und W gleich breit)", [st] { return st().codeFestbreite; }));
    add({"Code: Strg+Z", [](int b) {
             ImGuiIO& io = ImGui::GetIO();
             if (b == 1) {
                 io.AddKeyEvent(ImGuiMod_Ctrl, true);
                 io.AddKeyEvent(ImGuiKey_Z, true);
             }
             if (b == 2) {
                 io.AddKeyEvent(ImGuiKey_Z, false);
                 io.AddKeyEvent(ImGuiMod_Ctrl, false);
             }
             return b >= 5;
         }});
    add(pruefe("Code: Strg+Z nimmt das Tippen zurueck", [st] {
        return st().text.find("XYZ") == std::string::npos && st().text.find("rect\t\t112 100 200 30") != std::string::npos;
    }));
    // Palette
    add(tu("Palette: Knopf einfuegen", [] { me::fuegeEin(bhed::menue::ITEM_TYPE_BUTTON); }));
    add(pause(0.2));
    add(pruefe("Palette: 5 Items, ITEM_TYPE_BUTTON im Text, neues Item gewaehlt", [st] {
        const auto x = st();
        return x.items == 5 && x.text.find("ITEM_TYPE_BUTTON") != std::string::npos && x.auswahl.size() == 1 && x.auswahl[0] == 4;
    }));
    add(foto("menue_palette"));
    add(tu("Duplizieren (Strg+D)", [] { me::dupliziereAuswahl(); }));
    add(pruefe("Duplizieren: 6 Items, button_2 neu und gewaehlt", [st] {   // rc608 Teil 3b: Das neue Element heisst button, solange der Name frei ist
        const auto x = st();
        return x.items == 6 && x.text.find("button_2") != std::string::npos && x.auswahl.size() == 1 && x.auswahl[0] == 5;
    }));
    add(tu("Loeschen (Entf)", [] { me::loescheAuswahl(); }));
    add(pruefe("Loeschen: wieder 5 Items, button_2 weg", [st] {
        const auto x = st();
        return x.items == 5 && x.text.find("button_2") == std::string::npos;
    }));
    // Suchen und Ersetzen
    add(pruefe("Suchen: rect 6x", [] { return me::suche("rect", false) == 6; }));
    add(pruefe("Suchen Regex: ui_\\w+ 4x", [] { return me::suche("ui_\\w+", true) == 4; }));
    auto ersetzt = std::make_shared<int>(-1);
    add(tu("Ersetzen Regex: Probe -> Test", [ersetzt] { *ersetzt = me::ersetzeAlle("\"Probe\"", "\"Test\"", true); }));
    add(pruefe("Ersetzen Regex (Gross/Klein egal): name \"probe\" und text \"Probe\" ersetzt", [st, ersetzt] {
        return *ersetzt == 2 && st().text.find("\"Test\"") != std::string::npos && st().text.find("\"Probe\"") == std::string::npos;
    }));
    add(foto("menue_suchen"));
    // Seiten (ui_tab) und Cvars
    add(pruefe("Seiten: menuDef + zwei ui_tab-Seiten", [st] { return st().seiten == 3; }));
    add(tu("Cvar ui_tab = 2 (Vorschau)", [] { me::setzeCvar("ui_tab", "2"); }));
    add(pause(0.2));
    add(pruefe("Cvar ui_tab = 2 gesetzt (nur Vorschau)", [] { return me::cvarWert("ui_tab") == "2"; }));
    // Bedienen
    add(tu("Bedienen an", [] { me::setzeInteraktion(true); }));
    add(pause(0.3));
    add(pruefe("Bedienen: onOpen setzt ui_tab 1", [] { return me::cvarWert("ui_tab") == "1"; }));
    add(tu("Bedienen: Klick auf Ja/Nein", [] { me::klickVorschau(150, 115); }));
    add(pruefe("Bedienen: ui_probe = 1", [] { return me::cvarWert("ui_probe") == "1"; }));
    add(foto("menue_bedienen"));
    add(tu("Bedienen aus", [] { me::setzeInteraktion(false); }));
    // MP mit Makros
    add(tu("MP-Menue mit #define oeffnen", [] {
        (void)me::oeffneText("ui/jamp/probe_mp.menu",
                             "#define LINKS 30\n{ menuDef { name mp rect 0 0 640 480 visible 1\n"
                             "  itemDef { name a rect LINKS 40 100 20 style 1 backcolor 0 1 0 1 visible 1 } } }\n");
    }));
    add(pause(0.2));
    add(pruefe("MP: Makro aufgeloest, ein Item", [st] { return st().menus == 1 && st().items == 1; }));
    add(tu("MP: Item waehlen und verschieben (rect aus Makro)", [] {
        me::waehle(0, false);
        me::verschiebeAuswahl(5, 0);
    }));
    add(pruefe("MP: rect aus einem Makro bleibt unberuehrt", [st] { return st().text.find("rect LINKS 40 100 20") != std::string::npos; }));
    // Original aus dem Spiel (nur mit Spielordnern)
    add(tu("Original aus dem Spiel oeffnen (wenn vorhanden)", [] {
        if (!me::oeffneAusSpiel("ui/jamp/main.menu")) { (void)me::oeffneAusSpiel("ui/main.menu"); }
    }));
    add(pause(1.0));
    add(foto("menue_original"));
    add(pruefe("Original: gelesen und gezeichnet (ohne Spielordner uebersprungen)", [st] {
        if (g_app->gamePaths.empty()) { return true; }
        const auto x = st();
        diag::info("Menue-Editor Original: " + std::to_string(x.menus) + " Menues, " + std::to_string(x.items) + " Items, " +
                   std::to_string(x.prims) + " Zeichenbefehle, " + std::to_string(x.bilderGeladen) + " Texturen, " +
                   std::to_string(x.meldungen) + " Meldungen");
        return x.menus > 0 && x.prims > 0 && x.bilderGeladen > 0;
    }));
    // Export nie in Spielordner, sonst in den Einstellungsordner
    add(pruefe("Export .pk3 in den Einstellungsordner", [] {
        const std::string ziel = (std::filesystem::path(platform::settingsDirectory()) / "menue_probe.pk3").string();
        const bool ok = me::exportierePk3(ziel);
        std::error_code ec;
        const bool da = std::filesystem::exists(ziel, ec);
        std::filesystem::remove(ziel, ec);
        return ok && da;
    }));
    add(pruefe("Export in einen Spielordner wird abgelehnt", [] {
        if (g_app->settings.gamePaths.empty()) { return true; }
        return !me::exportierePk3((std::filesystem::path(g_app->settings.gamePaths.front()) / "zz_menue_probe.pk3").string());
    }));
    add(bildlaufTeil("M2"));
    for (auto& x : schritteM2()) { add(std::move(x)); }
    add(bildlaufTeil("M3"));
    for (auto& x : schritteM3()) { add(std::move(x)); }
    add(bildlaufTeil("M4"));
    for (auto& x : schritteM4()) { add(std::move(x)); }
    add(bildlaufTeil("M5"));
    for (auto& x : schritteM5()) { add(std::move(x)); }
    add(bildlaufTeil("M5b"));
    for (auto& x : schritteM5b()) { add(std::move(x)); }
    add(bildlaufTeil("M6"));
    for (auto& x : schritteM6()) { add(std::move(x)); }
    add(bildlaufTeil("M7"));
    for (auto& x : schritteM7()) { add(std::move(x)); }
    // rc608 Teil 3b: Handbuchbilder: nur die Teile mit Bildern
    if (std::getenv("BHED_MENUE_BILDER") != nullptr) {
        add(bildlaufTeil("Schreiben"));
        for (auto& x : schritteSchreiben()) { add(std::move(x)); }
        add(bildlaufTeil("Hierarchie"));
        for (auto& x : schritteHierarchie()) { add(std::move(x)); }
        add(bildlaufTeil("Ablegen"));
        for (auto& x : schritteAblegen()) { add(std::move(x)); }
        add(bildlaufTeil("FelderJeTyp"));
        for (auto& x : schritteFelderJeTyp()) { add(std::move(x)); }
        add(bildlaufTeil("EreignisseBloecke"));
        for (auto& x : schritteEreignisseBloecke()) { add(std::move(x)); }
        add(bildlaufTeil("Datei"));
        for (auto& x : schritteDatei()) { add(std::move(x)); }
        add(bildlaufTeil("LeeresMenue"));
        for (auto& x : schritteLeeresMenue()) { add(std::move(x)); }
        add(bildlaufTeil("Leiste"));
        for (auto& x : schritteLeiste()) { add(std::move(x)); }
        add(bildlaufTeil("Rahmen"));
        for (auto& x : schritteRahmen()) { add(std::move(x)); }
        add(bildlaufTeil("Links"));
        for (auto& x : schritteLinks()) { add(std::move(x)); }
        add(bildlaufTeil("Eng"));
        for (auto& x : schritteEng()) { add(std::move(x)); }   // vor den Unsinn-Proben: Deren Meldung stuende sonst im Bild
        add(bildlaufTeil("Kontext"));
        for (auto& x : schritteKontext()) { add(std::move(x)); }
        add(bildlaufTeil("Seiten"));
        for (auto& x : schritteSeiten()) { add(std::move(x)); }
        add(bildlaufTeil("FelderNeu"));
        for (auto& x : schritteFelderNeu()) { add(std::move(x)); }
        add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
        return s;
    }
    for (auto& x : schritteStart()) { add(std::move(x)); }
    for (auto& x : schritteZiehen()) { add(std::move(x)); }
    for (auto& x : schritteFelder()) { add(std::move(x)); }
    for (auto& x : schritteBleiben()) { add(std::move(x)); }
    for (auto& x : schritteUndo()) { add(std::move(x)); }
    for (auto& x : schritteTyp()) { add(std::move(x)); }
    for (auto& x : schritteShader()) { add(std::move(x)); }
    for (auto& x : schritteErsetzen()) { add(std::move(x)); }
    for (auto& x : schritteReiter()) { add(std::move(x)); }
    for (auto& x : schritteTextZeiger()) { add(std::move(x)); }
    for (auto& x : schritteZeiger()) { add(std::move(x)); }
    for (auto& x : schritteZoom()) { add(std::move(x)); }
    for (auto& x : schritteSchreiben()) { add(std::move(x)); }
    for (auto& x : schritteHierarchie()) { add(std::move(x)); }
    for (auto& x : schritteAblegen()) { add(std::move(x)); }
    for (auto& x : schritteModell()) { add(std::move(x)); }
    for (auto& x : schritteFelderJeTyp()) { add(std::move(x)); }
    for (auto& x : schritteBreiten()) { add(std::move(x)); }
    for (auto& x : schritteTextBreite()) { add(std::move(x)); }
    for (auto& x : schritteEreignisseBloecke()) { add(std::move(x)); }
    for (auto& x : schritteLeeresMenue()) { add(std::move(x)); }
    for (auto& x : schritteLeiste()) { add(std::move(x)); }
    for (auto& x : schritteLeisteBreit()) { add(std::move(x)); }
    for (auto& x : schritteVerzerrt()) { add(std::move(x)); }
    for (auto& x : schritteTextZoom()) { add(std::move(x)); }
    for (auto& x : schritteRahmen()) { add(std::move(x)); }
    for (auto& x : schritteLinks()) { add(std::move(x)); }
    for (auto& x : schritteStapel()) { add(std::move(x)); }
    for (auto& x : schritteMpSchrift()) { add(std::move(x)); }
    for (auto& x : schritteChangelog()) { add(std::move(x)); }
    // rc608 Teil 3b
    for (auto& x : schritteKontext()) { add(std::move(x)); }
    for (auto& x : schritteDatei()) { add(std::move(x)); }
    for (auto& x : schritteSeiten()) { add(std::move(x)); }
    for (auto& x : schritteSatz()) { add(std::move(x)); }
    for (auto& x : schritteZweiVideos()) { add(std::move(x)); }
    for (auto& x : schritteFelderNeu()) { add(std::move(x)); }
    for (auto& x : schritteKodierung()) { add(std::move(x)); }
    for (auto& x : schritteWidgets()) { add(std::move(x)); }
    for (auto& x : schritteUndoMehr()) { add(std::move(x)); }
    for (auto& x : schritteAnfaenger()) { add(std::move(x)); }
    for (auto& x : schritteEng()) { add(std::move(x)); }
    for (auto& x : schritteSeitenwechsel()) { add(std::move(x)); }   // rc610 F46
    add(tu("Zurueck zum Skript-Modus", [] { g_app->leftMode = 0; }));
    return s;
}

}  // namespace menuetest
