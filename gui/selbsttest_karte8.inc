// selbsttest_karte8.inc - Stufe 8a des Karten-Editors: Kompilier-Fortschritt,
// BSP-Import ohne Datenverlust und Teil-Kompilierungen.
//
// Eingebunden in gui/selbsttest.cpp (namenloser Namensraum, nach Stufe 7).
// BHED_KARTE_NUR=stufe8 laesst nur diese Schritte laufen; BHED_STUFE8_NUR=<Teil>
// (fortschritt, ...) nur einen Teil.
namespace stufe8 {

namespace ke = karteneditor;
using stufe3::abgebrochenZeile;
using stufe3::bspLumps;
using stufe3::istDatei;
using stufe3::bauMenuepunkt;
using stufe3::konsoleText;
using stufe3::q3map2Bereitstellen;
using stufe3::raumKarteOeffnen;
using stufe3::zaehle;

// Warten mit einer Zeitgrenze in Sekunden (ein Bau dauert laenger als 4000 Bilder)
Schritt warteSek(const std::string& was, std::function<bool()> bedingung, double sekunden) {
    auto t0 = std::make_shared<std::chrono::steady_clock::time_point>();
    Schritt x{"Warte: " + was, [=](int b) {
                  if (b == 0) { *t0 = std::chrono::steady_clock::now(); }
                  const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - *t0).count();
                  if (bedingung()) {
                      char z[64];
                      std::snprintf(z, sizeof(z), " nach %.2f s", t);
                      diag::detail("Knopftest: " + was + z);
                      return true;
                  }
                  if (t > sekunden) {
                      meldeFehler(was + ": nicht nach " + std::to_string(static_cast<int>(sekunden)) + " s");
                      return true;
                  }
                  return false;
              }};
    x.eigeneZeitgrenze = true;
    return x;
}

// TESTTEMPO (rc612): auf das Ende der Rueckgewinnung warten. Sie laedt die Modelle in einem Prozess mit niedriger Prioritaet -
// neben anderen Laeufen und Bauten brauchte dieselbe kleine Karte 172 s statt 21-24 s (Runde rc611), bei LCB2 und VIS2c ueber
// die bisherigen 180 s ("nicht nach 180 s", ohne dass etwas falsch war). Das Ereignis: sie lief (oder hat schon ein Ergebnis)
// und laeuft nicht mehr. Endet sie ohne Ergebnis (Fehler, abgebrochen), ist das sofort ein FEHLER - vorher erst nach Ablauf der
// Grenze. Die Grenze faengt nur noch das Haengen: 1500 s wie dieselben Warteschritte in selbsttest_bspmerge.inc.
constexpr double kRueckGrenze = 1500.0;
Schritt rueckFertig(const std::string& was) {
    auto t0 = std::make_shared<std::chrono::steady_clock::time_point>();
    auto lief = std::make_shared<bool>(false);
    Schritt x{"Warte: " + was, [=](int b) {
                  if (b == 0) {
                      *t0 = std::chrono::steady_clock::now();
                      *lief = false;
                  }
                  const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - *t0).count();
                  const int stand = ke::bspRueckStand().stand;
                  const bool ergebnis = ke::editor().bspRueckLetzt.sekunden > 0;
                  *lief = *lief || stand != 0 || ergebnis;
                  if (*lief && stand == 0) {
                      if (!ergebnis) {
                          meldeFehler(was + ": zu Ende ohne Ergebnis (Fehler oder abgebrochen)");
                          return true;
                      }
                      char z[64];
                      std::snprintf(z, sizeof(z), " nach %.2f s", t);
                      diag::detail("Knopftest: " + was + z);
                      return true;
                  }
                  if (t > kRueckGrenze) {
                      meldeFehler(was + ": nicht nach " + std::to_string(static_cast<int>(kRueckGrenze)) + " s");
                      return true;
                  }
                  return false;
              }};
    x.eigeneZeitgrenze = true;
    return x;
}

// TESTTEMPO (rc612): auf einen Zustand warten, den nur ein LAUFENDER Bau zeigt (Schritt, Durchgang, Pacifier). Unter Last
// dauerte derselbe Bau 82 s statt 6-10 s, die bisherigen 60 s liefen ab, ehe q3map2 beim Licht war ("nicht nach 60 s").
// Das Ereignis: der Zustand ist da - oder der Bau lief und ist zu Ende, ohne ihn gezeigt zu haben (dann sofort FEHLER).
// Die Grenze faengt nur noch das Haengen.
Schritt warteImBau(const std::string& was, std::function<bool()> bedingung) {
    auto t0 = std::make_shared<std::chrono::steady_clock::time_point>();
    auto lief = std::make_shared<bool>(false);
    Schritt x{"Warte: " + was, [=](int b) {
                  if (b == 0) {
                      *t0 = std::chrono::steady_clock::now();
                      *lief = false;
                  }
                  const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - *t0).count();
                  if (bedingung()) {
                      char z[64];
                      std::snprintf(z, sizeof(z), " nach %.2f s", t);
                      diag::detail("Knopftest: " + was + z);
                      return true;
                  }
                  const bool laeuft = ke::bauLaeuft();
                  if (*lief && !laeuft) {
                      meldeFehler(was + ": der Bau ist zu Ende, ohne das gezeigt zu haben");
                      return true;
                  }
                  *lief = *lief || laeuft;
                  if (t > kRueckGrenze) {
                      meldeFehler(was + ": nicht nach " + std::to_string(static_cast<int>(kRueckGrenze)) + " s");
                      return true;
                  }
                  return false;
              }};
    x.eigeneZeitgrenze = true;
    return x;
}

// reste2 Punkt 1: wie ein Mensch das Mausrad ueber dem Fenster des Eintrags drehen (eine Raste je
// zwei Bilder), bis der Eintrag ganz zu sehen ist - hoechstens 60 Rasten.
Schritt radBisSichtbar(const std::string& label, const std::string& fenster) {
    return {"Mausrad, bis \"" + label + "\" zu sehen ist", [=](int b) {
                const Element* e = finde(label, fenster, 0, false);
                if (e == nullptr) {
                    meldeFehler("Mausrad: \"" + label + "\" nicht gefunden");
                    return true;
                }
                if (ganzSichtbar(*e)) { return true; }
                if (b >= 120) {
                    meldeFehler("Mausrad: \"" + label + "\" nach 60 Rasten nicht zu sehen");
                    return true;
                }
                if (b % 2 == 0) {
                    if (const ImGuiWindow* w = ImGui::FindWindowByName(e->innen.c_str())) { setzeMaus(w->InnerRect.GetCenter()); }
                } else {
                    ImGui::GetIO().AddMouseWheelEvent(0.0F, -1.0F);
                }
                return false;
            }};
}

std::string bauZeitenDatei() { return platform::settingsDirectory() + "\\karte_bauzeiten.json"; }

bool fensterSichtbar(const char* teil) {
    for (ImGuiWindow* w : GImGui->Windows) {
        if (w->WasActive && !w->Hidden && std::strstr(w->Name, teil) != nullptr) { return true; }
    }
    return false;
}

// Der Anfang einer Vorlage bis zum ersten Platzhalter (fuer die Suche in der Konsole)
std::string vorlageAnfang(Str id) {
    // uebersetzung1: bei Zaehltexten nur der Anfang, den alle Formen teilen
    // (cs "Odhadnuto %d světel" / "Odhadnuta %d světla").
    std::string v = ke::trKN(id, 5, 5, 5, 5);
    for (const long long n : {1LL, 2LL}) {
        const std::string f = ke::trKN(id, n, n, n, n);
        std::size_t i = 0;
        while (i < v.size() && i < f.size() && v[i] == f[i]) { ++i; }
        v.resize(i);
    }
    return v.substr(0, v.find('%'));
}

// --- Punkt 1: Fortschritt mit Restzeit ----------------------------------------------
//
// Wirkung: waehrend des Baus zeigt das Fenster "Build progress" Schritt, Stufe,
// Phase von q3map2 mit Pacifier bzw. Bounce, einen Gesamtbalken und die Restzeit
// (erster Bau: geschaetzt aus der Phase; zweiter Bau: aus dem letzten Bau, mit
// Rueckblick der Schaetzung gegen die echte Dauer); am Ende die Zeit je Schritt
// gegen den letzten Bau in der Konsole; die Bauzeiten bleiben je Karte und
// Eintrag gespeichert; Abbrechen im Fenster beendet q3map2; "Melden" ruft im
// Selbsttest nie Windows auf (es wird nur gezaehlt).
std::vector<Schritt> fortschritt() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    const char* kEintrag = "Test Fortschritt";
    add(tu("Stufe 8/1: bhed_q3map2, Build-Menue frisch, Testkarte raum8, keine Bauzeiten, Eintraege Test Fortschritt / Test langsam", [kEintrag] {
        karteDialogeZu();
        q3map2Bereitstellen();
        ke::Editor& e = ke::editor();
        std::error_code ec;
        std::filesystem::remove(std::filesystem::path(ke::bauMenueDateiPfad()), ec);
        std::filesystem::remove(std::filesystem::path(bauZeitenDatei()), ec);
        g_app->settings.karte.erase("BuildMenu");
        e.bauProjektFuer = -2;
        e.bauGeaendert = false;
        ke::bauMenueSicherstellen();
        e.bau = ke::Editor::BauEinstellungen{};
        ke::einstellungenSpeichern();
        raumKarteOeffnen("raum8", false);
        ke::konsoleLeeren();
        e.bauMeldungenTest = 0;
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{kEintrag,
                                                           {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -saveprt \"[MapFile]\"",
                                                            "[q3map2] -light -super 4 -samples 4 -filter -bounce 16 \"[MapFile]\""}});
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test langsam", {"[q3map2] -light -super 8 -samples 16 -bounce 100 \"[MapFile]\""}});
    }));
    add(bauMenuepunkt(kEintrag));
    add(warteImBau("erster Bau: Schritt 3 (LIGHT) mit einer Phase von q3map2", [] {
        const ke::BauFortschrittStand st = ke::bauFortschrittStand();
        return st.laeuft && st.schritt == 2 && st.stufe == "LIGHT" && !st.phase.empty();
    }));
    add(pause(0.6));
    add(pruefe("erster Bau: Fenster \"Build progress\" offen, Stufe LIGHT, keine Restzeit aus einem Verlauf", [] {
        const ke::BauFortschrittStand st = ke::bauFortschrittStand();
        diag::detail("Knopftest: Stufe 8/1 erster Bau - Phase " + st.phase + ", Pacifier " + std::to_string(st.pacifier) + ", Bounce " +
                     std::to_string(st.bounce) + "/" + std::to_string(st.bounceVon) + ", gesamt " + std::to_string(st.schaetzung.gesamtAnteil) +
                     ", Text " + ke::editor().bauFortschrittText);
        return fensterSichtbar("###kartebaufortschritt") && st.stufe == "LIGHT" && !st.schaetzung.ausVerlauf && st.schaetzung.gesamtAnteil >= 2.0 / 3.0 - 1e-6;
    }));
    add(foto("karteneditor_s8_fortschritt_erster"));
    add(warteSek("erster Bau fertig", [] { return !ke::bauLaeuft(); }, 180));
    add(pruefe("erster Bau: Zeit je Schritt in der Konsole (BSP, VIS, LIGHT) ohne Vergleich, Bauzeiten gespeichert, gemeldet (nur gezaehlt), Fenster zu", [kEintrag] {
        const std::string k = konsoleText();
        const std::string kopf = ke::trK(Str::KeFsZeitenKopf);
        const std::string vgl = vorlageAnfang(Str::KeFsZeitVergleich);
        const std::string datei = dateiInhalt(bauZeitenDatei());
        diag::detail("Knopftest: Stufe 8/1 Konsole: " + k.substr(k.find(kopf) == std::string::npos ? 0 : k.find(kopf), 200));
        return k.find(kopf) != std::string::npos && k.find(" 1 BSP: ") != std::string::npos && k.find(" 2 VIS: ") != std::string::npos &&
               k.find(" 3 LIGHT: ") != std::string::npos && k.find(vgl) == std::string::npos && datei.find(std::string("\\t") + kEintrag) != std::string::npos &&
               ke::editor().bauMeldungenTest == 1 && !ke::bauFortschrittStand().laeuft && !fensterSichtbar("###kartebaufortschritt");
    }));
    // Zweiter Bau: die Restzeit aus dem ersten
    auto schaetzung = std::make_shared<std::array<double, 3>>();   // geschaetzte Gesamtdauer, Zeitpunkt, echte Dauer
    auto start = std::make_shared<std::chrono::steady_clock::time_point>();
    add(tu("Konsole leeren, zweiter Bau", [start] {
        ke::konsoleLeeren();
        *start = std::chrono::steady_clock::now();
    }));
    add(bauMenuepunkt(kEintrag));
    // Nicht die Phase: "Radiosity" steht nur kurz je Durchgang (die Lichtphasen des Durchgangs folgen), die
    // Bilder trafen sie mal, mal nicht (rot bei 3,9 s LIGHT). Der Durchgang bleibt bis zum Ende des Schritts.
    add(warteImBau("zweiter Bau: Schritt 3 im zweiten Durchgang", [] {
        const ke::BauFortschrittStand st = ke::bauFortschrittStand();
        return st.laeuft && st.schritt == 2 && st.stufe == "LIGHT" && st.bounce >= 2;
    }));
    add(pruefe("zweiter Bau: Restzeit aus dem letzten Bau dieser Karte", [schaetzung] {
        const ke::BauFortschrittStand st = ke::bauFortschrittStand();
        (*schaetzung)[0] = st.vergangen + st.schaetzung.rest;
        (*schaetzung)[1] = st.vergangen;
        diag::detail("Knopftest: Stufe 8/1 zweiter Bau - nach " + std::to_string(st.vergangen) + " s Rest " + std::to_string(st.schaetzung.rest) +
                     " s, gesamt " + std::to_string(st.schaetzung.gesamtAnteil) + ", Text " + ke::editor().bauFortschrittText);
        return st.schaetzung.ausVerlauf && st.schaetzung.rest > 0.0 && st.schaetzung.gesamtAnteil > 0.0 && st.schaetzung.gesamtAnteil < 1.0;
    }));
    add(foto("karteneditor_s8_fortschritt_restzeit"));
    add(warteSek("zweiter Bau fertig", [] { return !ke::bauLaeuft(); }, 180));
    add(pruefe("zweiter Bau: Zeit je Schritt gegen den letzten Bau (3 Vergleiche); Schaetzung gegen die echte Dauer", [schaetzung, start] {
        const std::string k = konsoleText();
        const double echt = std::chrono::duration<double>(std::chrono::steady_clock::now() - *start).count();
        (*schaetzung)[2] = echt;
        char z[200];
        std::snprintf(z, sizeof(z), "Knopftest: Stufe 8/1 Schaetzung nach %.1f s: %.1f s, echt %.1f s (%+.0f %%)", (*schaetzung)[1], (*schaetzung)[0], echt,
                      ((*schaetzung)[0] - echt) / echt * 100.0);
        diag::detail(z);
        return zaehle(k, vorlageAnfang(Str::KeFsZeitVergleich)) == 3 && std::fabs((*schaetzung)[0] - echt) / echt < 0.5 && ke::editor().bauMeldungenTest == 2;
    }));
    // Ein langer Lichtlauf: Bounce x von 100, dann Abbrechen im Fenster
    add(tu("Konsole leeren", [] { ke::konsoleLeeren(); }));
    add(bauMenuepunkt("Test langsam"));
    add(warteImBau("Test langsam: Bounce 1 von 100 mit Pacifier", [] {
        const ke::BauFortschrittStand st = ke::bauFortschrittStand();
        return st.laeuft && st.bounce >= 1 && st.bounceVon == 100 && st.pacifier >= 0.0;
    }));
    add(pause(0.3));
    add(foto("karteneditor_s8_fortschritt_bounce"));
    add(klick(ke::trK(Str::KeBmAbbrechen), "kartebaufortschritt"));
    add(pause(0.3));
    add(pruefe("Abbrechen im Fortschrittsfenster: q3map2 beendet, Zeile in der Konsole, Fenster zu, nichts gemeldet", [] {
        return !ke::bauLaeuft() && konsoleText().find(abgebrochenZeile("Test langsam", 1, 1)) != std::string::npos &&
               !fensterSichtbar("###kartebaufortschritt") && ke::editor().bauMeldungenTest == 2;
    }));
    // Menuepunkt "Melden, wenn der Bau fertig ist": Haken umschalten, gespeichert.
    // reste2 Punkt 1: mit allen Eintraegen ist das Build-Menue hoeher als der Bildschirm (Stufe 8
    // allein: der Eintrag lag unter dem sichtbaren Teil, der Klick traf kein Fenster). Mit so vielen
    // Fuelleintraegen, wie Zeilen des Programms auf den Bildschirm passen, ist es das auf jedem
    // Bildschirm. Im Stil des Programms begrenzt ImGui das Menue auf den Bildschirm und das Mausrad
    // rollt es; im Stil von NRC bricht es wie QMenu in Spalten um (updateActionRects) - jeder
    // Eintrag liegt auf dem Bildschirm.
    auto stilVorher = std::make_shared<bool>(false);
    add(tu("Build-Menue hoeher als der Bildschirm: Fuelleintraege, Stil des Programms", [stilVorher] {
        ke::Editor& e = ke::editor();
        *stilVorher = e.menueNrcStil;
        const ImGuiPlatformMonitor* mon = ImGui::GetViewportPlatformMonitor(ImGui::GetMainViewport());
        const float hoehe = mon != nullptr ? mon->WorkSize.y : ImGui::GetMainViewport()->WorkSize.y;
        const int fuellung = static_cast<int>(std::ceil(hoehe / ImGui::GetTextLineHeightWithSpacing()));
        diag::detail("Knopftest: Stufe 8/1 " + std::to_string(fuellung) + " Fuelleintraege");
        for (int i = 0; i < fuellung; ++i) {
            e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test Fuellung " + std::to_string(i), {"[q3map2] -meta \"[MapFile]\""}});
        }
        e.menueNrcStil = false;
    }));
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(pruefe("Stil des Programms: das Menue rollt, Melden liegt unter dem sichtbaren Teil", [] {
        const Element* m = finde(ke::trK(Str::KeFsMelden), "##Menu_", 0, false);
        const ImGuiWindow* w = m != nullptr ? ImGui::FindWindowByName(m->innen.c_str()) : nullptr;
        return w != nullptr && !ganzSichtbar(*m) && w->ScrollMax.y > 0.0F;
    }));
    add(radBisSichtbar(ke::trK(Str::KeFsMelden), "##Menu_"));
    add(klick(ke::trK(Str::KeFsMelden), "##Menu_", 0, false));
    add(pause(0.2));
    add(pruefe("Build > Melden: aus, als BhedBuildNotify 0 gespeichert", [] {
        return !ke::editor().bau.melden && g_app->settings.karte["BhedBuildNotify"] == "0";
    }));
    add(tu("Stil wie NRC", [] { ke::editor().menueNrcStil = true; }));
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(pruefe("Stil wie NRC: das Menue bricht in Spalten um, jeder Eintrag liegt auf dem Bildschirm", [] {
        const Element* m = finde(ke::trK(Str::KeFsMelden), "##Menu_", 0, false);
        ImGuiWindow* w = m != nullptr ? ImGui::FindWindowByName(m->innen.c_str()) : nullptr;
        if (w == nullptr) { return false; }
        // der ganze Bildschirm (Qt: UseFullScreenForPopupMenu - ein Menue darf ueber der Taskleiste liegen)
        const ImGuiPlatformMonitor* mon = ImGui::GetViewportPlatformMonitor(w->Viewport);
        const ImRect platz = mon != nullptr ? ImRect{mon->MainPos, ImVec2{mon->MainPos.x + mon->MainSize.x, mon->MainPos.y + mon->MainSize.y}}
                                            : ImGui::GetPopupAllowedExtentRect(w);
        int eintraege = 0;
        int draussen = 0;
        std::set<int> spalten;
        for (const Element& e : g_elemente) {
            if (e.innen != m->innen || e.label.empty()) { continue; }
            ++eintraege;
            spalten.insert(static_cast<int>(std::lround(e.rect.Min.x)));
            if (e.rect.Min.y < platz.Min.y - 0.5F || e.rect.Max.y > platz.Max.y + 0.5F || e.rect.Min.x < platz.Min.x - 0.5F ||
                e.rect.Max.x > platz.Max.x + 0.5F) {
                ++draussen;
            }
        }
        char z[240];
        std::snprintf(z, sizeof(z), "Knopftest: Stufe 8/1 Build-Menue wie NRC: %d Eintraege, %zu Spalten, %d ausserhalb von %.0f..%.0f (Fenster %.0f..%.0f)",
                      eintraege, spalten.size(), draussen, static_cast<double>(platz.Min.y), static_cast<double>(platz.Max.y),
                      static_cast<double>(w->Pos.y), static_cast<double>(w->Pos.y + w->Size.y));
        diag::detail(z);
        return spalten.size() >= 2 && draussen == 0 && ganzSichtbar(*m);
    }));
    // Abschluss rc607: ein Untermenue in einer linken Spalte geht wie in Qt neben seiner Spalte auf
    // (QMenu::internalDelayedPopup: actionRect.right() + PM_SubMenuOverlap + 1), nicht neben dem
    // ganzen Menue. Fuelleintraege, bis nur noch Melden in der Spalte rechts von "Im Spiel testen" steht.
    add(warteBis("Stil wie NRC: 'Im Spiel testen' unten in einer linken Spalte", [] {
        const Element* st = finde(ke::trK(Str::KeStMenue), "##Menu_", 0, false);
        const Element* me = finde(ke::trK(Str::KeFsMelden), "##Menu_", 0, false);
        if (st == nullptr || me == nullptr) { return false; }
        if (me->rect.Min.x > st->rect.Max.x - 1.0F) { return true; }
        auto& v = ke::editor().bauProjekt.eintraege;
        v.push_back(karte::BauEintrag{"Test Fuellung +" + std::to_string(v.size()), {"[q3map2] -meta \"[MapFile]\""}});
        return false;
    }, 400));
    add(klick(ke::trK(Str::KeStMenue), "##Menu_", 0, false));
    add(pause(0.3));
    add(pruefe("Stil wie NRC: das Untermenue 'Im Spiel testen' geht neben seiner Spalte auf (wie Qt), nicht neben dem ganzen Menue", [] {
        const Element* st = finde(ke::trK(Str::KeStMenue), "##Menu_", 0, false);
        const ImGuiWindow* w = st != nullptr ? ImGui::FindWindowByName(st->innen.c_str()) : nullptr;
        const ImGuiContext& g = *GImGui;
        const ImGuiWindow* kind = g.OpenPopupStack.Size > 0 ? g.OpenPopupStack.back().Window : nullptr;
        if (w == nullptr || kind == nullptr || kind == w) { return false; }
        char z[260];
        std::snprintf(z, sizeof(z), "Knopftest: Stufe 8/1 Untermenue %.0f..%.0f, Spalte %.0f..%.0f, Menue %.0f..%.0f",
                      static_cast<double>(kind->Pos.x), static_cast<double>(kind->Pos.x + kind->Size.x), static_cast<double>(st->rect.Min.x),
                      static_cast<double>(st->rect.Max.x), static_cast<double>(w->Pos.x), static_cast<double>(w->Pos.x + w->Size.x));
        diag::detail(z);
        // QMenu::internalDelayedPopup/popup: rechts neben der Spalte, passt es dort nicht auf den Bildschirm,
        // links davon. PM_SubMenuOverlap -1 (Fusion): ein Punkt Ueberlappung, je nach Skalierung bis 2 Bildpunkte.
        const bool rechts = kind->Pos.x >= st->rect.Max.x - 3.0F && kind->Pos.x <= st->rect.Max.x + 1.0F;
        const bool links = kind->Pos.x + kind->Size.x <= st->rect.Min.x + 3.0F && kind->Pos.x + kind->Size.x >= st->rect.Min.x - 1.0F;
        return rechts || links;
    }));
    add(klick(ke::trK(Str::KeFsMelden), "##Menu_", 0, false));
    add(pause(0.2));
    add(pruefe("Build > Melden: wieder an, als BhedBuildNotify 1 gespeichert", [] {
        return ke::editor().bau.melden && g_app->settings.karte["BhedBuildNotify"] == "1";
    }));
    add(tu("Stil wie vorher, Testeintraege weg", [stilVorher] {
        ke::Editor& e = ke::editor();
        e.menueNrcStil = *stilVorher;
        auto& v = e.bauProjekt.eintraege;
        v.erase(std::remove_if(v.begin(), v.end(),
                               [](const karte::BauEintrag& b) {
                                   return b.name == "Test Fortschritt" || b.name == "Test langsam" || b.name.rfind("Test Fuellung ", 0) == 0;
                               }),
                v.end());
        ke::konsoleLeeren();
    }));
    return s;
}


// --- Punkt 2: Editor-Daten behalten ----------------------------------------------
//
// Wirkung: dieselbe Karte ohne und mit der Option gebaut - Lumps 1..17 Byte fuer
// Byte gleich, nur der Entity-Lump hat mit der Option alle drei Lichter (sonst nur
// das schaltbare); daneben <karte>.bhed. Open .bsp bringt mit der Begleitdatei die
// Quelle zurueck (Lichter, misc_model mit seinen Schluesseln, func_group mit seinen
// zwei Pinseln, gleiche Pinselzahl, gespeichert Byte fuer Byte wie die Quelle);
// ohne Begleitdatei kommen nur die Lichter zurueck (-keeplights).
std::string edKarte() { return karteTestPfad("s8ed\\ed.map"); }
std::string edStamm() { return karteTestPfad("s8ed\\ed"); }

void edKarteSchreiben() {
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    const auto quader = [&](const std::shared_ptr<karte::Entitaet>& en, const karte::Vektor3f& mitte, const karte::Vektor3f& halb) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, halb), "textures/yavin/temple_stone2", proj, k.kontext);
        en->kindEinfuegen(p);
    };
    quader(welt, karte::Vektor3f(0, 0, -8), karte::Vektor3f(512, 512, 8));
    quader(welt, karte::Vektor3f(0, 0, 520), karte::Vektor3f(512, 512, 8));
    quader(welt, karte::Vektor3f(-520, 0, 256), karte::Vektor3f(8, 528, 272));
    quader(welt, karte::Vektor3f(520, 0, 256), karte::Vektor3f(8, 528, 272));
    quader(welt, karte::Vektor3f(0, -520, 256), karte::Vektor3f(512, 8, 272));
    quader(welt, karte::Vektor3f(0, 520, 256), karte::Vektor3f(512, 8, 272));
    const auto punkt = [&](const char* klasse, std::vector<std::pair<const char*, const char*>> kv) {
        auto en = k.neueEntitaet(klasse, false);
        for (const auto& [a, b] : kv) { en->setzen(a, b); }
        k.entitaetEinfuegen(en);
    };
    punkt("light", {{"origin", "0 0 96"}, {"light", "300"}});
    punkt("light", {{"origin", "256 0 96"}, {"light", "200"}, {"_color", "1 0.5 0.25"}});
    punkt("light", {{"origin", "-256 0 96"}, {"light", "250"}, {"targetname", "schalter"}});
    punkt("misc_model", {{"origin", "128 128 0"}, {"model", "models/map_objects/bounty/pillar.md3"}, {"angle", "45"}, {"modelscale", "1.5"}});
    punkt("info_player_start", {{"origin", "-128 -128 24"}});
    auto gruppe = k.neueEntitaet("func_group", true);
    gruppe->setzen("_bhed_notiz", "zwei Kisten");
    quader(gruppe, karte::Vektor3f(-200, 200, 32), karte::Vektor3f(32, 32, 32));
    quader(gruppe, karte::Vektor3f(-120, 200, 32), karte::Vektor3f(32, 32, 32));
    k.entitaetEinfuegen(gruppe);
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(edKarte()).parent_path(), ec);
    (void)karte::karteSpeichern(edKarte(), k, false);
}

struct EdZahl {
    int lichter = 0;
    int schaltbar = 0;
    int modelle = 0;
    int gruppen = 0;
    int gruppenPinsel = 0;
    int pinsel = 0;
    std::string modellSchluessel;
};
EdZahl edZaehlen() {
    EdZahl z;
    for (const auto& en : ke::editor().karte.entitaeten()) {
        const std::string c = en->klassenname();
        if (c == "light") {
            ++z.lichter;
            if (!en->wert("targetname").empty()) { ++z.schaltbar; }
        }
        if (c == "misc_model") {
            ++z.modelle;
            z.modellSchluessel = en->wert("model") + "|" + en->wert("angle") + "|" + en->wert("modelscale") + "|" + en->wert("origin");
        }
        if (c == "func_group") {
            ++z.gruppen;
            z.gruppenPinsel += static_cast<int>(en->kinder().size());
        }
        for (const auto& p : en->kinder()) { z.pinsel += p->art() == karte::Primitiv::Art::Pinsel ? 1 : 0; }
    }
    return z;
}

std::string edZahlText(const EdZahl& z) {
    return "Lichter " + std::to_string(z.lichter) + " (schaltbar " + std::to_string(z.schaltbar) + "), misc_model " + std::to_string(z.modelle) + " [" +
           z.modellSchluessel + "], func_group " + std::to_string(z.gruppen) + " mit " + std::to_string(z.gruppenPinsel) + " Pinseln, Pinsel " +
           std::to_string(z.pinsel);
}

int lichterImLump(const std::string& lump) { return static_cast<int>(zaehle(lump, "\"classname\" \"light\"")); }

std::vector<Schritt> editordaten() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    const char* kEintrag = "Test Editordaten";
    auto quelle = std::make_shared<std::string>();
    add(tu("Stufe 8/2: Testkarte mit 3 Lichtern (1 schaltbar), misc_model, func_group (2 Pinsel); Option aus; Eintrag Test Editordaten", [kEintrag, quelle] {
        karteDialogeZu();
        q3map2Bereitstellen();
        ke::bauMenueSicherstellen();   // sonst laedt bauStarten das Menue neu und der Eintrag ist weg
        ke::Editor& e = ke::editor();
        e.bau.editorDaten = false;
        ke::einstellungenSpeichern();
        edKarteSchreiben();
        (void)ke::karteOeffnen(edKarte());
        *quelle = dateiInhalt(edKarte());
        std::error_code ec;
        for (const char* x : {".bsp", ".prt", ".srf", ".bhed", "_ohne.bsp"}) { std::filesystem::remove(std::filesystem::path(edStamm() + x), ec); }
        ke::konsoleLeeren();
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{
            kEintrag, {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -threads 1 \"[MapFile]\"", "[q3map2] -light -fast -samples 2 -bounce 2 \"[MapFile]\""}});
    }));
    add(bauMenuepunkt(kEintrag));
    add(warteSek("Bau ohne Option fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("ohne Option: .bsp ohne .bhed, keine -keeplights, im Entity-Lump nur das schaltbare Licht", [] {
        const std::vector<std::string> l = bspLumps(edStamm() + ".bsp");
        std::error_code ec;
        std::filesystem::copy_file(std::filesystem::path(edStamm() + ".bsp"), std::filesystem::path(edStamm() + "_ohne.bsp"),
                                   std::filesystem::copy_options::overwrite_existing, ec);
        const std::string k = konsoleText();
        return l.size() == 18 && lichterImLump(l[0]) == 1 && !istDatei(edStamm() + ".bhed") && k.find("-keeplights") == std::string::npos;
    }));
    // Die Option ueber das Build-Menue
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(klick(ke::trK(Str::KeEdMenue), "##Menu_", 0, false));
    add(pause(0.2));
    add(pruefe("Build > Editor-Daten behalten: an, als BhedKeepEditorData 1 gespeichert", [] {
        return ke::editor().bau.editorDaten && g_app->settings.karte["BhedKeepEditorData"] == "1";
    }));
    add(tu("Konsole leeren, mit Option bauen", [] { ke::konsoleLeeren(); }));
    add(bauMenuepunkt(kEintrag));
    add(warteSek("Bau mit Option fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("mit Option: -keeplights nur fuer -meta, <karte>.bhed geschrieben (Kopf + die Quelle Byte fuer Byte)", [quelle] {
        const std::string k = konsoleText();
        char z[256];
        std::snprintf(z, sizeof(z), ke::trKN(Str::KeEdLichter, 1), 1);
        const std::string b = dateiInhalt(edStamm() + ".bhed");
        return k.find(z) != std::string::npos && zaehle(k, " -meta -keeplights \"") == 1 && k.find("-vis -threads 1 -keeplights") == std::string::npos &&
               k.find("-bounce 2 -keeplights") == std::string::npos && k.find(vorlageAnfang(Str::KeEdGeschrieben)) != std::string::npos && !quelle->empty() && b.size() > quelle->size() &&
               b.compare(b.size() - quelle->size(), quelle->size(), *quelle) == 0;
    }));
    add(pruefe("Byte-Vergleich: Lumps 1..17 (Geometrie, Lightmaps, Lichtgitter, Sicht) gleich, nur der Entity-Lump anders - mit allen 3 Lichtern", [] {
        const std::vector<std::string> a = bspLumps(edStamm() + "_ohne.bsp");
        const std::vector<std::string> b = bspLumps(edStamm() + ".bsp");
        if (a.size() != 18 || b.size() != 18) { return false; }
        int anders = 0;
        std::string welche;
        for (std::size_t i = 1; i < 18; ++i) {
            if (a[i] != b[i]) {
                ++anders;
                welche += " " + std::to_string(i);
            }
        }
        diag::detail("Knopftest: Stufe 8/2 Entity-Lump ohne " + std::to_string(a[0].size()) + " Byte, mit " + std::to_string(b[0].size()) +
                     " Byte; Lichter " + std::to_string(lichterImLump(a[0])) + " -> " + std::to_string(lichterImLump(b[0])) + "; andere Lumps:" + welche);
        return anders == 0 && a[0] != b[0] && lichterImLump(b[0]) == 3 && b[14].size() > 0;
    }));
    // PRUEF4 (B1): .bhed und karte_bauzeiten.json (alle Karten in einer Datei) wurden mit trunc geschrieben, ohne Pruefung nach dem
    // Schliessen - eine halbe Datei verlor den Verlauf aller Karten. Jetzt bhed::sicherSchreiben, ein Fehler steht in der Konsole.
    auto zeiten = std::make_shared<std::string>();
    add(tu("PRUEF4 B1: .bsp und .bhed zur Seite, .bhed weg; Fehler beim Schliessen fuer .bhed und karte_bauzeiten.json; noch einmal bauen", [zeiten] {
        std::error_code ec;
        for (const char* x : {".bsp", ".bhed"}) {
            std::filesystem::copy_file(std::filesystem::path(edStamm() + x), std::filesystem::path(edStamm() + "_p4" + x),
                                       std::filesystem::copy_options::overwrite_existing, ec);
        }
        std::filesystem::remove(std::filesystem::path(edStamm() + ".bhed"), ec);
        *zeiten = dateiInhalt(bauZeitenDatei());
        ke::konsoleLeeren();
        bhed::sicherSchreibenFehlerEinbauen(2, ".bhed");
        bhed::sicherSchreibenFehlerEinbauen(2, "karte_bauzeiten.json");
    }));
    add(bauMenuepunkt(kEintrag));
    add(warteSek("PRUEF4 B1: Bau mit Schreibfehlern fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("PRUEF4 B1: keine .bhed und keine .bhed.tmp, Konsole \"writing ... failure\"; karte_bauzeiten.json unveraendert, Konsole \"Could not write\"", [zeiten] {
        const std::string k = konsoleText();
        const bool bhedOk = !istDatei(edStamm() + ".bhed") && !istDatei(edStamm() + ".bhed.tmp") && k.find(".bhed failure") != std::string::npos;
        const std::string jetzt = dateiInhalt(bauZeitenDatei());
        const bool zeitenOk = !zeiten->empty() && jetzt == *zeiten && !istDatei(bauZeitenDatei() + ".tmp") &&
                              k.find(vorlageAnfang(Str::KePkFehler)) != std::string::npos && k.find("karte_bauzeiten.json") != std::string::npos;
        diag::detail("Knopftest: PRUEF4 B1 - .bhed da " + std::to_string(istDatei(edStamm() + ".bhed") ? 1 : 0) + ", Bauzeiten " +
                     std::to_string(zeiten->size()) + " -> " + std::to_string(jetzt.size()) + " Byte, gleich " + std::to_string(jetzt == *zeiten ? 1 : 0));
        return bhedOk && zeitenOk;
    }));
    add(tu("PRUEF4 B1: Fehler aus, .bsp und .bhed zurueck", [] {
        bhed::sicherSchreibenFehlerEinbauen(0);
        std::error_code ec;
        for (const char* x : {".bsp", ".bhed"}) {
            std::filesystem::copy_file(std::filesystem::path(edStamm() + "_p4" + x), std::filesystem::path(edStamm() + x),
                                       std::filesystem::copy_options::overwrite_existing, ec);
            std::filesystem::remove(std::filesystem::path(edStamm() + "_p4" + x), ec);
        }
    }));
    add(tu("File > Open .bsp (mit ed.bhed daneben)", [] {
        ke::konsoleLeeren();
        (void)ke::bspOeffnenDatei(edStamm() + ".bsp");
    }));
    add(pause(0.5));
    add(pruefe("Open .bsp mit Begleitdatei: genaue Quelle - 3 Lichter, misc_model mit Schluesseln, func_group mit 2 Pinseln, 8 Pinsel", [quelle] {
        const EdZahl z = edZaehlen();
        diag::detail("Knopftest: Stufe 8/2 mit .bhed: " + edZahlText(z));
        const std::string k = konsoleText();
        return k.find(vorlageAnfang(Str::KeEdGefunden)) != std::string::npos && z.lichter == 3 && z.schaltbar == 1 && z.modelle == 1 &&
               z.modellSchluessel == "models/map_objects/bounty/pillar.md3|45|1.5|128 128 0" && z.gruppen == 1 && z.gruppenPinsel == 2 && z.pinsel == 8;
    }));
    add(pruefe("die geoeffnete Karte gespeichert: Byte fuer Byte die Quelle", [quelle] {
        const std::string p = karteTestPfad("s8ed\\zurueck.map");
        (void)ke::karteSpeichernUnter(p);
        return dateiInhalt(p) == *quelle;
    }));
    add(tu("Begleitdatei weg, Open .bsp noch einmal (ohne die Rueckgewinnung aus Punkt 3: hier zaehlt der Entity-Lump)", [] {
        ke::editor().bspRueck.modelle = false;
        ke::editor().bspRueck.lichter = false;
        std::error_code ec;
        std::filesystem::remove(std::filesystem::path(edStamm() + ".bhed"), ec);
        ke::konsoleLeeren();
        (void)ke::bspOeffnenDatei(edStamm() + ".bsp");
    }));
    add(pause(0.5));
    add(pruefe("Open .bsp ohne Begleitdatei: die 3 Lichter kommen aus dem Entity-Lump zurueck (misc_model und func_group nicht - eingebacken)", [] {
        const EdZahl z = edZaehlen();
        diag::detail("Knopftest: Stufe 8/2 ohne .bhed: " + edZahlText(z));
        return konsoleText().find(vorlageAnfang(Str::KeEdGefunden)) == std::string::npos && z.lichter == 3 && z.modelle == 0 && z.gruppen == 0;
    }));
    add(tu("Option aus, Rueckgewinnung wieder wie vorgegeben, Eintrag weg", [] {
        ke::Editor& e = ke::editor();
        e.bau.editorDaten = false;
        e.bspRueck = ke::Editor::BspRueckEinstellungen{};
        ke::einstellungenSpeichern();
        auto& v = e.bauProjekt.eintraege;
        v.erase(std::remove_if(v.begin(), v.end(), [](const karte::BauEintrag& b) { return b.name == "Test Editordaten"; }), v.end());
    }));
    return s;
}


// --- Punkt 3: misc_model aus der Geometrie zurueckgewinnen ------------------------------
//
// Wirkung: die Testkarte aus Punkt 2 (misc_model pillar.md3 bei 128 128 0, angle 45,
// modelscale 1.5) ohne Editor-Daten bauen und als .bsp oeffnen - im Hintergrund kommt
// das misc_model mit denselben Schluesseln zurueck (ein Rueckgaengig-Schritt), "Update
// entities only" bleibt moeglich; ohne die Option kommt keins.
std::vector<Schritt> modelle() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("Stufe 8/3: Testkarte (misc_model pillar.md3, angle 45, modelscale 1.5) ohne Editor-Daten bauen", [] {
        karteDialogeZu();
        q3map2Bereitstellen();
        ke::bauMenueSicherstellen();
        ke::Editor& e = ke::editor();
        e.bau.editorDaten = false;
        e.bspRueck = ke::Editor::BspRueckEinstellungen{};
        ke::einstellungenSpeichern();
        edKarteSchreiben();
        (void)ke::karteOeffnen(edKarte());
        std::error_code ec;
        for (const char* x : {".bsp", ".prt", ".srf", ".bhed"}) { std::filesystem::remove(std::filesystem::path(edStamm() + x), ec); }
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test Modelle", {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -fast \"[MapFile]\"", "[q3map2] -light -fast \"[MapFile]\""}});
        ke::konsoleLeeren();
    }));
    add(bauMenuepunkt("Test Modelle"));
    add(warteSek("Bau fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(tu("File > Open .bsp (ohne .bhed): Dekompilat, dann die Rueckgewinnung im Hintergrund", [] {
        ke::konsoleLeeren();
        ke::editor().bspRueckLetzt = ke::Editor::BspRueckLetzt{};
        (void)ke::bspOeffnenDatei(edStamm() + ".bsp");
    }));
    add(warteSek("Rueckgewinnung laeuft (Fenster)", [] { return ke::bspRueckStand().stand == 1 || ke::bspRueckStand().stand == 2 || ke::editor().bspRueckLetzt.sekunden > 0; }, 30));
    add(foto("karteneditor_s8_modelle_laeuft"));
    add(rueckFertig("Rueckgewinnung fertig"));
    add(pruefe("misc_model zurueck: pillar.md3 mit origin 128 128 0, angle 45, modelscale 1.5; Konsole; Update entities only moeglich", [] {
        const EdZahl z = edZaehlen();
        const ke::Editor& e = ke::editor();
        diag::detail("Knopftest: Stufe 8/3 " + edZahlText(z) + ", Treffer " + std::to_string(e.bspRueckLetzt.treffer) + ", Fehler " +
                     std::to_string(e.bspRueckLetzt.maxFehler) + ", " + std::to_string(e.bspRueckLetzt.sekunden) + " s");
        return z.modelle == 1 && z.modellSchluessel == "models/map_objects/bounty/pillar.md3|45|1.5|128 128 0" && e.bspRueckLetzt.treffer == 1 &&
               e.bspRueckLetzt.maxFehler < 0.01 && konsoleText().find(vorlageAnfang(Str::KeRkFertig)) != std::string::npos && ke::bspNurEntitaetenMoeglich() &&
               !ke::bspGeometrieGeaendert();
    }));
    add(foto("karteneditor_s8_modelle"));
    add(tu("Rueckgaengig", [] { (void)ke::editor().karte.undo.undo(); }));
    add(pruefe("Rueckgaengig nimmt das misc_model wieder weg (ein Schritt)", [] { return edZaehlen().modelle == 0; }));
    add(tu("Option aus, noch einmal oeffnen", [] {
        ke::editor().bspRueck.modelle = false;
        ke::editor().bspRueckLetzt = ke::Editor::BspRueckLetzt{};
        (void)ke::bspOeffnenDatei(edStamm() + ".bsp");
    }));
    add(pause(1.0));
    add(pruefe("ohne die Option: keine Rueckgewinnung, kein misc_model", [] {
        return ke::bspRueckStand().stand == 0 && ke::editor().bspRueckLetzt.sekunden == 0 && edZaehlen().modelle == 0;
    }));
    // Die Geometrie aendert sich, waehrend die Rueckgewinnung laeuft (etwa File > Import oder ein
    // verschobener Pinsel): das Ergebnis darf den Fingerabdruck nicht neu setzen - sonst gaebe
    // "Update entities only" eine geaenderte Geometrie als unveraendert aus. Es wird verworfen.
    auto liefNoch = std::make_shared<bool>(false);
    add(tu("Option wieder an, noch einmal oeffnen", [] {
        ke::editor().bspRueck = ke::Editor::BspRueckEinstellungen{};
        ke::editor().bspRueckLetzt = ke::Editor::BspRueckLetzt{};
        ke::konsoleLeeren();
        (void)ke::bspOeffnenDatei(edStamm() + ".bsp");
    }));
    add(tu("waehrend der Rueckgewinnung einen Pinsel verschieben (SelectNudgeUp)", [liefNoch] {
        *liefNoch = ke::bspRueckStand().stand == 1 || ke::bspRueckStand().stand == 2;
        ke::Editor& e = ke::editor();
        e.karte.auswahl.leeren();
        e.karte.auswahl.waehlen(e.karte.welt(), e.karte.welt()->kinder().front());
        ke::auswahlGeaendert();
        (void)ke::ausfuehren("SelectNudgeUp");
        e.karte.auswahl.leeren();
        ke::auswahlGeaendert();
    }));
    add(warteSek("Rueckgewinnung beendet", [] { return ke::bspRueckStand().stand == 0; }, kRueckGrenze));   // TESTTEMPO: Grenze nur gegen das Haengen
    add(pause(0.3));
    add(pruefe("Geometrie waehrend der Rueckgewinnung geaendert: Ergebnis verworfen (Konsole), kein misc_model, Fingerabdruck bleibt anders", [liefNoch] {
        const EdZahl z = edZaehlen();
        diag::detail("Knopftest: Stufe 8/3 Geometrie geaendert - lief noch " + std::to_string(*liefNoch) + ", " + edZahlText(z) + ", geaendert " +
                     std::to_string(ke::bspGeometrieGeaendert()));
        return *liefNoch && z.modelle == 0 && ke::bspGeometrieGeaendert() && konsoleText().find(ke::trK(Str::KeRkGeaendert)) != std::string::npos;
    }));
    add(tu("Rueckgaengig (der Pinsel), Option wie vorgegeben, Eintrag weg", [] {
        (void)ke::ausfuehren("Undo");
        ke::Editor& e = ke::editor();
        e.bspRueck = ke::Editor::BspRueckEinstellungen{};
        ke::einstellungenSpeichern();
        auto& v = e.bauProjekt.eintraege;
        v.erase(std::remove_if(v.begin(), v.end(), [](const karte::BauEintrag& b) { return b.name == "Test Modelle"; }), v.end());
    }));
    add(pruefe("Rueckgaengig: Geometrie wie die .bsp, Update entities only wieder moeglich", [] { return !ke::bspGeometrieGeaendert(); }));
    return s;
}


// --- Punkt 4: Lichter schaetzen (experimentell) ------------------------------------------
//
// Wirkung: die Testkarte aus Punkt 2 (Lichter 300 bei 0 0 96, 200 bei 256 0 96, das
// schaltbare 250 bei -256 0 96) ohne Editor-Daten gebaut und mit "Lichter schaetzen"
// geoeffnet: in der Ebene "Geschaetzte Lichter" liegen Lichter mit _bhed_geschaetzt 1
// nahe an den zwei entfernten; das schaltbare kommt aus dem Entity-Lump (keine Doppelung).
std::vector<Schritt> lichter() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("Stufe 8/4: Testkarte ohne Editor-Daten bauen", [] {
        karteDialogeZu();
        q3map2Bereitstellen();
        ke::bauMenueSicherstellen();
        ke::Editor& e = ke::editor();
        e.bau.editorDaten = false;
        e.bspRueck = ke::Editor::BspRueckEinstellungen{};
        e.bspRueck.modelle = false;
        e.bspRueck.lichter = true;
        ke::einstellungenSpeichern();
        edKarteSchreiben();
        (void)ke::karteOeffnen(edKarte());
        std::error_code ec;
        for (const char* x : {".bsp", ".prt", ".srf", ".bhed"}) { std::filesystem::remove(std::filesystem::path(edStamm() + x), ec); }
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test Lichter", {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -fast \"[MapFile]\"", "[q3map2] -light -fast \"[MapFile]\""}});
    }));
    add(bauMenuepunkt("Test Lichter"));
    add(warteSek("Bau fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(tu("File > Open .bsp mit \"Lichter schaetzen\"", [] {
        ke::konsoleLeeren();
        ke::editor().bspRueckLetzt = ke::Editor::BspRueckLetzt{};
        (void)ke::bspOeffnenDatei(edStamm() + ".bsp");
    }));
    add(warteSek("Schaetzung fertig", [] { return ke::bspRueckStand().stand == 0 && konsoleText().find(vorlageAnfang(Str::KeLsFertig)) != std::string::npos; }, 120));
    add(pruefe("geschaetzte Lichter: Ebene \"Geschaetzte Lichter\", _bhed_geschaetzt 1, eines nahe an 0 0 96; das schaltbare nicht doppelt", [] {
        const ke::Editor& e = ke::editor();
        int ebene = -1;
        for (std::size_t i = 0; i < e.karte.schichten.size(); ++i) {
            if (e.karte.schichten[i].name == ke::trK(Str::KeLsEbene)) { ebene = static_cast<int>(i); }
        }
        const double ziel[3][3] = {{0, 0, 96}, {256, 0, 96}, {-256, 0, 96}};
        double naechst[3] = {1e9, 1e9, 1e9};
        int geschaetzt = 0;
        int inEbene = 0;
        std::string text;
        for (const auto& en : e.karte.entitaeten()) {
            if (en->klassenname() != "light" || en->wert("_bhed_geschaetzt") != "1") { continue; }
            ++geschaetzt;
            inEbene += en->schicht == ebene ? 1 : 0;
            double p[3] = {0, 0, 0};
            (void)std::sscanf(en->wert("origin").c_str(), "%lf %lf %lf", &p[0], &p[1], &p[2]);
            text += " [" + en->wert("origin") + " light " + en->wert("light") + "]";
            for (int z = 0; z < 3; ++z) {
                naechst[z] = std::min(naechst[z], std::sqrt((p[0] - ziel[z][0]) * (p[0] - ziel[z][0]) + (p[1] - ziel[z][1]) * (p[1] - ziel[z][1]) +
                                                            (p[2] - ziel[z][2]) * (p[2] - ziel[z][2])));
            }
        }
        diag::detail("Knopftest: Stufe 8/4 " + std::to_string(geschaetzt) + " geschaetzt:" + text + "; Abstand " + std::to_string(naechst[0]) + " / " +
                     std::to_string(naechst[1]) + " / schaltbar " + std::to_string(naechst[2]));
        // experimentell: geprueft wird die Wirkung (Ebene, Schluessel, eines nahe am hellsten Licht, keins am behaltenen),
        // die Genauigkeit steht in den Notizen (drei Lichter auf einer Linie: das zweite liegt 84 Einheiten daneben)
        return ebene >= 0 && geschaetzt >= 1 && inEbene == geschaetzt && naechst[0] < 48.0 && naechst[2] > 47.0 &&
               e.bspRueckLetzt.lichter == static_cast<std::size_t>(geschaetzt);
    }));
    add(foto("karteneditor_s8_lichter"));
    add(tu("Optionen zurueck, Eintrag weg", [] {
        ke::Editor& e = ke::editor();
        e.bspRueck = ke::Editor::BspRueckEinstellungen{};
        ke::einstellungenSpeichern();
        auto& v = e.bauProjekt.eintraege;
        v.erase(std::remove_if(v.begin(), v.end(), [](const karte::BauEintrag& b) { return b.name == "Test Lichter"; }), v.end());
    }));
    return s;
}


// --- Punkt 5: Teil-Kompilierungen ----------------------------------------------------------
//
// a/b) Build > "VIS wiederverwenden" und "Licht wiederverwenden": die Testkarte bauen, ein
// Licht verschieben (nur eine Entity), wieder bauen - die Sichtbarkeit kommt aus dem Cache,
// ein Teil der Lightmaps auch; danach nur -light mit anderem -gamma: alles aus dem Cache.
// (Byte-Gleichheit gegen den vollen Bau: ctest q3map2_teilbau.)
// c) "Zur fertigen Karte hinzufuegen": die gebaute Testkarte als Vorlage, eine Saeule in
// einer eigenen Ebene, gebaut und eingefuegt; die Saeule stoppt den Spieler im CM-Port,
// keine Grenze ueberschritten.
std::vector<Schritt> teilbau() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    add(tu("Stufe 8/5: Testkarte, VIS und Licht wiederverwenden an (Build-Menue), Eintrag Test Teilbau", [] {
        karteDialogeZu();
        q3map2Bereitstellen();
        ke::bauMenueSicherstellen();
        ke::Editor& e = ke::editor();
        e.bau = ke::Editor::BauEinstellungen{};
        e.bspRueck = ke::Editor::BspRueckEinstellungen{};
        ke::einstellungenSpeichern();
        edKarteSchreiben();
        (void)ke::karteOeffnen(edKarte());
        std::error_code ec;
        for (const char* x : {".bsp", ".prt", ".srf", ".bhed", ".bhedvis", ".bhedlight"}) { std::filesystem::remove(std::filesystem::path(edStamm() + x), ec); }
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{
            "Test Teilbau", {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -threads 1 \"[MapFile]\"", "[q3map2] -light -fast \"[MapFile]\""}});
        e.bauProjekt.eintraege.push_back(karte::BauEintrag{"Test Teilbau Licht", {"[q3map2] -light -fast -gamma 0.8 \"[MapFile]\""}});
        ke::konsoleLeeren();
    }));
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(klick(ke::trK(Str::KeTkVis), "##Menu_", 0, false));
    add(pause(0.2));
    add(klick(ke::trK(Str::KeLBuild), "###main"));
    add(pause(0.25));
    add(klick(ke::trK(Str::KeTkLicht), "##Menu_", 0, false));
    add(pause(0.2));
    add(pruefe("Build > Teil-Kompilierung: VIS und Licht wiederverwenden an, gespeichert", [] {
        return ke::editor().bau.visWieder && ke::editor().bau.lichtWieder && g_app->settings.karte["BhedVisReuse"] == "1" &&
               g_app->settings.karte["BhedLightReuse"] == "1";
    }));
    add(bauMenuepunkt("Test Teilbau"));
    add(warteSek("erster Bau fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("erster Bau: -bhedvisreuse und -bhedlightcache in den Befehlen, Caches geschrieben", [] {
        const std::string k = konsoleText();
        return k.find("-vis -threads 1 -bhedvisreuse -bhedvisstate \"") != std::string::npos && k.find("-light -fast -bhedlightcache -bhedgpubakeauto ") != std::string::npos &&
               istDatei(edStamm() + ".bhedvis") && istDatei(edStamm() + ".bhedlight");
    }));
    add(tu("ein Licht verschieben (256 0 96 -> 256 64 96), speichern, Konsole leeren", [] {
        karte::Karte& k = ke::editor().karte;
        k.undo.start();   // mit Rueckgaengig: die Karte gilt als geaendert und wird gespeichert
        for (const auto& en : k.entitaeten()) {
            if (en->klassenname() == "light" && en->wert("origin") == "256 0 96") { en->setzen("origin", "256 64 96"); }
        }
        k.undo.finish("Stufe 8 test: move light");
        (void)ke::karteSpeichern();
        ke::konsoleLeeren();
    }));
    add(bauMenuepunkt("Test Teilbau"));
    add(warteSek("zweiter Bau fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("nach einer Entity-Aenderung: Sichtbarkeit wiederverwendet, ein Teil der Lightmaps aus dem Cache", [] {
        const std::string k = konsoleText();
        const std::size_t p = k.find("light cache: ");
        diag::detail("Knopftest: Stufe 8/5 " + (p == std::string::npos ? std::string("-") : k.substr(p, 120)));
        int aus = -1;
        int alle = -1;
        if (p != std::string::npos) { (void)std::sscanf(k.c_str() + p, "light cache: %d of %d", &aus, &alle); }
        return k.find("visibility reused") != std::string::npos && aus > 0 && aus < alle;
    }));
    add(tu("Konsole leeren", [] { ke::konsoleLeeren(); }));
    add(bauMenuepunkt("Test Teilbau Licht"));
    add(warteSek("nur -light mit -gamma 0.8 fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("nur die Nachbearbeitung geaendert (-gamma 0.8): alle Lightmaps und das Gitter aus dem Cache", [] {
        const std::string k = konsoleText();
        const std::size_t p = k.find("light cache: ");
        int aus = -1;
        int alle = -2;
        if (p != std::string::npos) { (void)std::sscanf(k.c_str() + p, "light cache: %d of %d", &aus, &alle); }
        return aus == alle && k.find("grid from the cache") != std::string::npos;
    }));
    // lcb1: der Licht-Cache mit -bounce und die Zeile im Fenster Baufortschritt - erst greift er nicht (andere Schalter),
    // nach einer Licht-Aenderung uebernimmt jeder Durchgang einen Teil, ohne "Licht wiederverwenden" sagt er, dass er aus ist
    // (Byte-Gleichheit gegen den vollen Bau: ctest q3map2_teilbau, Teil e)
    const auto cacheZeile = [] {
        const std::string k = konsoleText();
        int pass = 0;
        int von = 0;
        int aus = -1;
        int alle = -1;
        for (std::size_t p = k.find("light cache pass "); p != std::string::npos; p = k.find("light cache pass ", p + 1)) {
            int a = 0;
            int b = 0;
            int c = 0;
            int d = 0;
            const std::size_t zeilenEnde = k.find('\n', p);
            const std::string zeile = k.substr(p, zeilenEnde == std::string::npos ? std::string::npos : zeilenEnde - p);
            if (zeile.find(" lightmaps from the cache") != std::string::npos &&
                std::sscanf(zeile.c_str(), "light cache pass %d of %d: %d of %d", &a, &b, &c, &d) == 4) {   // nicht die Zeile der Flaechen
                pass = a;
                von = b;
                aus = c;
                alle = d;
            }
        }
        return std::array<int, 4>{pass, von, aus, alle};
    };
    add(tu("lcb1: Eintrag Test Teilbau Bounce (-light -fast -bounce 2), Konsole leeren", [] {
        ke::editor().bauProjekt.eintraege.push_back(karte::BauEintrag{
            "Test Teilbau Bounce", {"[q3map2] -meta \"[MapFile]\"", "[q3map2] -vis -threads 1 \"[MapFile]\"", "[q3map2] -light -fast -bounce 2 \"[MapFile]\""}});
        ke::editor().bauLichtCacheLetzt.clear();
        ke::konsoleLeeren();
    }));
    add(bauMenuepunkt("Test Teilbau Bounce"));
    add(warteSek("Bounce-Bau 1 fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("lcb1: andere Schalter als im Cache (-bounce 2): Fenster sagt \"Licht-Cache greift nicht: die Licht-Schalter haben sich geaendert\"", [] {
        char z[512];
        std::snprintf(z, sizeof(z), ke::trK(Str::KeLcNicht), ke::trK(Str::KeLcGrundSchalter));
        diag::detail("Knopftest: lcb1 " + ke::editor().bauLichtCacheLetzt);
        return ke::editor().bauLichtCacheLetzt == z && konsoleText().find("light cache not usable: light switches changed") != std::string::npos;
    }));
    add(tu("lcb1: das Licht verschieben (256 64 96 -> 256 128 96), speichern, Konsole leeren", [] {
        karte::Karte& k = ke::editor().karte;
        k.undo.start();
        for (const auto& en : k.entitaeten()) {
            if (en->klassenname() == "light" && en->wert("origin") == "256 64 96") { en->setzen("origin", "256 128 96"); }
        }
        k.undo.finish("lcb1 test: move light");
        (void)ke::karteSpeichern();
        ke::editor().bauLichtCacheLetzt.clear();
        ke::konsoleLeeren();
    }));
    add(bauMenuepunkt("Test Teilbau Bounce"));
    add(warteSek("Bounce-Bau 2 fertig", [] { return !ke::bauLaeuft(); }, 300));
    // (in diesem einen Raum erreicht das geaenderte Bounce-Licht jede Lightmap: die Bounces rechnen alles neu - Treffer in den
    // Bounces auf zwei getrennten Raeumen prueft der ctest q3map2_teilbau)
    add(pruefe("lcb1: nach der Licht-Aenderung: der erste Durchgang nimmt einen Teil aus dem Cache, das Fenster nennt den letzten Durchgang", [cacheZeile] {
        const std::string k = konsoleText();
        const std::array<int, 4> z = cacheZeile();
        char soll[512];
        std::snprintf(soll, sizeof(soll), ke::trK(Str::KeLcUebernommen), z[2], z[3], z[0], z[1]);
        int erster = -1;
        int ersterAlle = -1;
        if (const std::size_t p = k.find("light cache pass 1 of 3: "); p != std::string::npos) {
            (void)std::sscanf(k.c_str() + p, "light cache pass 1 of 3: %d of %d", &erster, &ersterAlle);
        }
        diag::detail("Knopftest: lcb1 " + ke::editor().bauLichtCacheLetzt + " (erster Durchgang " + std::to_string(erster) + "/" + std::to_string(ersterAlle) +
                     ")");
        return z[0] == 3 && z[1] == 3 && z[2] >= 0 && erster > 0 && erster < ersterAlle && ke::editor().bauLichtCacheLetzt == soll &&
               k.find("light cache found") != std::string::npos;
    }));
    add(tu("lcb1: Licht wiederverwenden aus, Konsole leeren", [] {
        ke::editor().bau.lichtWieder = false;
        ke::editor().bauLichtCacheLetzt.clear();
        ke::konsoleLeeren();
    }));
    add(bauMenuepunkt("Test Teilbau Bounce"));
    add(warteSek("Bounce-Bau 3 (ohne Cache) fertig", [] { return !ke::bauLaeuft(); }, 300));
    add(pruefe("lcb1: ohne Licht wiederverwenden: das Fenster sagt, dass der Licht-Cache aus ist und wo er angeht", [] {
        const bool ok = ke::editor().bauLichtCacheLetzt == ke::trK(Str::KeLcAusSchalter) && konsoleText().find("-bhedlightcache") == std::string::npos;
        ke::editor().bau.lichtWieder = true;
        return ok;
    }));
    // c) Zur fertigen Karte hinzufuegen
    auto ebene = std::make_shared<int>(-1);
    add(tu("Zur fertigen Karte hinzufuegen: Ebene \"Neu\" mit einer Saeule (32 -160 0 .. 96 -96 128), Vorlage = die gebaute Testkarte", [ebene] {
        ke::Editor& e = ke::editor();
        karte::Karte& k = e.karte;
        const std::size_t vorher = k.aktuelleSchicht;
        (void)karte::ebeneNeu(k, -1, "Neu", ebene.get());
        k.aktuelleSchicht = vorher;
        karte::TexturProjektion proj;
        karte::texdefStandard(karte::TexdefArt::Quake, proj);
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(karte::Vektor3f(64, -128, 64), karte::Vektor3f(32, 32, 64)), "textures/yavin/temple_stone2", proj, k.kontext);
        p->schicht = *ebene;
        k.weltHolenOderAnlegen()->kindEinfuegen(p);
        ke::zusammenDialogOeffnen();
        ke::zusammenVorlageWaehlenDatei(edStamm() + ".bsp");
        ke::editor().kamera.ursprung = karte::Vektor3f(-300, -300, 200);
        ke::editor().kamera.winkel = karte::Vektor3f(-20.0F, 45.0F, 0.0F);
        ++e.sichtStand;
    }));
    add(pause(1.0));
    add(pruefe("Vorlage geladen: aktiv, Kanten fuer 2D", [] { return ke::vorlageAktiv() && !ke::vorlageLinien().empty(); }));
    add(foto("karteneditor_s8_zusammen_vorlage"));
    // PRUEF5: scheitert das Schreiben der Arbeitskopie <stamm>_teil.map (hier beim Schliessen), sagt das Fenster es und baut nicht -
    // bis PRUEF5 lief q3map2 mit der halben Ebene (und ein Fehler beim Oeffnen hiess "die Ebene ist leer")
    add(tu("Bauen und hinzufuegen mit Fehler beim Schliessen von _teil.map", [ebene] {
        ke::konsoleLeeren();
        bhed::sicherSchreibenFehlerEinbauen(2, "_teil.map");
        ke::zusammenStarten(*ebene);
    }));
    add(warteSek("Schreibfehler: Zusammenfuehren beendet", [] { return ke::zusammenStand().stand == 2 || ke::zusammenStand().stand == 3; }, 300));
    add(pruefe("Schreibfehler: Stand Fehler, Befund \"writing ..._teil.map failure\", kein Bau", [] {
        bhed::sicherSchreibenFehlerEinbauen(0);
        const ke::ZusammenStand& z = ke::zusammenStand();
        std::string b;
        bool schreib = false;
        for (const std::string& x : z.befunde) {
            b += " | " + x;
            schreib = schreib || x.find("_teil.map failure") != std::string::npos;
        }
        diag::detail("Knopftest: Stufe 8/5c Schreibfehler: Stand " + std::to_string(z.stand) + b);
        return z.stand == 3 && schreib;
    }));
    add(tu("Bauen und hinzufuegen", [ebene] {
        ke::konsoleLeeren();
        ke::zusammenStarten(*ebene);
    }));
    add(warteSek("zusammengefuehrt", [] { return ke::zusammenStand().stand == 2 || ke::zusammenStand().stand == 3; }, 300));
    add(pruefe("zusammengefuehrt: <karte>_merged.bsp, laedt im CM-Port, die Saeule stoppt den Spieler, keine Grenze ueber, keine Fehler", [] {
        const ke::ZusammenStand& z = ke::zusammenStand();
        std::string b;
        for (const std::string& x : z.befunde) { b += " | " + x; }
        diag::detail("Knopftest: Stufe 8/5c Stand " + std::to_string(z.stand) + ", Kollision " + std::to_string(z.kollisionStoppen) + "/" +
                     std::to_string(z.kollisionGesamt) + ", Grenzen ueber " + std::to_string(z.grenzenUeber) + ", " + z.ergebnis + b);
        return z.stand == 2 && istDatei(z.ergebnis) && z.kollisionGeladen && z.kollisionGesamt >= 1 && z.kollisionStoppen == z.kollisionGesamt &&
               z.grenzenUeber == 0 && z.fehler == 0;
    }));
    add(foto("karteneditor_s8_zusammen_fertig"));
    add(tu("Vorlage entfernen, Optionen zurueck, Eintraege weg", [] {
        ke::vorlageEntfernen();
        ke::Editor& e = ke::editor();
        e.bau = ke::Editor::BauEinstellungen{};
        ke::einstellungenSpeichern();
        auto& v = e.bauProjekt.eintraege;
        v.erase(std::remove_if(v.begin(), v.end(), [](const karte::BauEintrag& b) { return b.name.rfind("Test Teilbau", 0) == 0; }), v.end());
    }));
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s;
    const char* nur = std::getenv("BHED_STUFE8_NUR");
    const auto teil = [nur](const char* t) { return nur == nullptr || std::strcmp(nur, t) == 0; };
    const auto dazu = [&s](std::vector<Schritt> x) {
        for (Schritt& y : x) { s.push_back(std::move(y)); }
    };
    if (teil("fortschritt")) { dazu(fortschritt()); }
    if (teil("editordaten")) { dazu(editordaten()); }
    if (teil("modelle")) { dazu(modelle()); }
    if (teil("lichter")) { dazu(lichter()); }
    if (teil("teilbau")) { dazu(teilbau()); }
    return s;
}

}  // namespace stufe8
