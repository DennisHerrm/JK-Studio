// selbsttest_e2.inc - E2 (17.11., nach rc613): die Werkzeugleiste im Bedienmodus wie Blender breiter ziehen, drei Formen und Einrasten
// wie Blender 5.0 (BHED_EDITORTEST=modellblock, BHED_MODELL_NUR=e2 | e2sprache | e2neustart | e2hb)
//
//   e2          jede Pruefung einmal rot auf dem Stand vor der Umsetzung (914b8aa62):
//                 ab Werk die schmale Leiste (eine Spalte, 56 Punkte wie Blenders UI_TOOLBAR_WIDTH); die Kante mit Griff und Tooltip;
//                 Ziehen auf jede Form mit Einrasten wie ED_region_generic_tools_region_snap_size (56 bis 76, 96 bis 110, 124 bis 124,
//                 darueber frei), Verstecken unter 20 Punkten, Herausziehen und Klick auf den Streifen, Doppelklick; die Schwellen
//                 knapp unter und ueber 80 und 120 Punkten; jede Form in jedem Bereich (Spalten, Trenner, Aufteilung in Zeilen wie
//                 _layout_generator_multi_columns, Namen ohne Ueberlauf); Aufklappen der Gruppe Extrude durch Halten in jeder Form;
//                 Rechtsklick und Aktionssuche "Werkzeugnamen zeigen" (breite Form <-> schmale); der ganze Name im Tooltip, wenn er
//                 gekuerzt ist; Oberflaeche 100 % und 200 %; am Ende zwei Spalten fuer e2neustart (Datei e2_erwartet.txt)
//   e2sprache   die Form mit Namen in allen Bereichen (am Rastpunkt 124, mit "Werkzeugnamen zeigen", 160 Punkte): kein Ueberlauf in der
//               Sprache des Laufs (SPRACHE=de/ja/es im Laufskript), gekuerzt nur mit "..."
//   e2neustart  zweiter Start mit den Einstellungen von e2: die Breite und die Form sind wieder da
//   e2hb        die Bilder fuer das Handbuch (h_e2_schmal, h_e2_zwei, h_e2_namen; BHED_FOTOS, je Sprache)
//   BHED_E2_FENSTER=3840x2160@1.5   Fenstergroesse und Oberflaeche (Vorgabe wie ENT3A; e2hb: 2560x1440@1.75)
// Die Pruefungen messen am Bild (Kindfenster mtwerkzeugleiste, Knoepfe und Texte aus der Probe ModellBlender), die Breite der Einstellung
// in Blender-Punkten: Spalte = 2,6 Zeichenhoehen = 40 Punkte, dazu Blenders Rand von 16 Punkten (bhed/modell/werkzeugleiste.h).
// Eingebunden in selbsttest.cpp (nach selbsttest_cwmodell.inc).
namespace e2 {

namespace bl = modell::leiste;

void melde(const std::string& z) { diag::detail("Knopftest: E2 " + z); }

ModellTab& mtab() { return g_app->mtab; }
float em() { return std::max(ImGui::GetFontSize(), 1.0F); }
float skala() { return std::max(g_app->dpiScale * g_app->uiScale, 0.01F); }
float spalte() { return em() * 2.6F; }   // eine Spalte (kModellLeisteSpalte)
ImRect leiste() { return ap4::fenster("mtwerkzeugleiste"); }
// die Breite im Bild bzw. in der Einstellung, in Blender-Punkten
float punkteBild() { return bl::punkteAusSpalten(leiste().GetWidth() / spalte()); }
float punkteEinst() {
    const float p = g_app->settings.modellBlLeisteBreite;
    return p > 0.0F ? bl::punkteAusSpalten(p * skala() / spalte()) : 56.0F;
}
// die Einstellung fuer eine Breite in Blender-Punkten (wie modellBlLeisteBreiteSetzen, aus der Probe gerechnet)
float einstFuer(float punkte) { return bl::spaltenAusPunkten(punkte) * spalte() / skala(); }
void breiteSetzen(float punkte) {
    g_app->settings.modellBlWerkzeugnamen = false;
    g_app->settings.modellBlLeisteBreite = std::fabs(punkte - 56.0F) < 0.01F ? 0.0F : einstFuer(punkte);
    modellBl().werkzeugleiste = true;
}

bool gleich(float a, float b, float t) { return std::fabs(a - b) <= t; }

// wie viele Spalten die Knoepfe bilden (verschiedene linke Kanten)
int spaltenBild() {
    std::vector<float> x;
    for (const auto& k : modellBl().knoepfe) {
        if (std::none_of(x.begin(), x.end(), [&](float v) { return gleich(v, k.second.Min.x, 0.5F); })) { x.push_back(k.second.Min.x); }
    }
    return static_cast<int>(x.size());
}

std::string formText() {
    const ModellBlender& b = modellBl();
    char z[260];
    std::snprintf(z, sizeof z, "Leiste %.1f px = %.2f Punkte (Einstellung %.2f, Probe %.2f), Spalten %d (Probe %d), Namen %d, Knoepfe %zu, Texte %zu",
                  static_cast<double>(leiste().GetWidth()), static_cast<double>(punkteBild()), static_cast<double>(punkteEinst()), static_cast<double>(b.leistePunkte),
                  spaltenBild(), b.leisteSpalten, b.namenGezeigt ? 1 : 0, b.knoepfe.size(), b.leistenTexte.size());
    return z;
}

bool endetMitPunkten(const std::string& s) {
    const std::string p = "\xe2\x80\xa6";
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}

// Leer, wenn die Leiste die Form hat; sonst der Grund. Spalten, Trenner, Knoepfe in der Leiste, Aufteilung in Zeilen wie Blender (zwei
// Spalten: je Gruppe zwei Knoepfe in einer Zeile, ein einzelner links - rechts der leere Platz), Namen ohne Ueberlauf.
std::string formFehlt(int spalten, bool namen) {
    const ModellBlender& b = modellBl();
    const ImRect l = leiste();
    if (l.GetWidth() <= 0.0F) { return "keine Leiste"; }
    const int n = modellBlWerkzeugZahl();
    if (static_cast<int>(b.knoepfe.size()) != n) { return "Knoepfe " + std::to_string(b.knoepfe.size()) + " statt " + std::to_string(n); }
    ImRect lw = l;
    lw.Expand(0.5F);
    for (const auto& k : b.knoepfe) {
        if (!lw.Contains(k.second)) { return "Knopf " + k.first + " ausserhalb der Leiste"; }
    }
    if (spaltenBild() != spalten || b.leisteSpalten != spalten) { return "Spalten " + std::to_string(spaltenBild()) + "/" + std::to_string(b.leisteSpalten); }
    if (n > 4 && b.trennstrich != 4) { return "Trennstrich nach " + std::to_string(b.trennstrich); }
    if (namen) {
        if (!b.namenGezeigt || b.leistenTexte.size() != b.knoepfe.size()) { return "Namen fehlen"; }
        for (const auto& t : b.leistenTexte) {
            if (t.text.Max.x > t.knopf.Max.x + 0.5F || t.text.Min.x < t.knopf.Min.x) { return "Ueberlauf: " + t.name + " als " + t.gezeigt; }
            if (t.gezeigt != t.name && t.gezeigt.find("\xe2\x80\xa6") == std::string::npos) { return "gekuerzt ohne Punkte: " + t.gezeigt; }
            if (t.knopf.GetWidth() < l.GetWidth() - 1.0F) { return "Knopf nicht ueber die ganze Breite: " + t.name; }
        }
    } else {
        if (b.namenGezeigt || !b.leistenTexte.empty()) { return "Namen stehen da"; }
        for (const auto& k : b.knoepfe) {
            if (!gleich(k.second.GetWidth(), k.second.GetHeight(), 0.5F)) { return "Knopf nicht quadratisch: " + k.first; }
        }
    }
    if (spalten == 2) {
        float x0 = 1e9F;
        float x1 = -1e9F;
        for (const auto& k : b.knoepfe) {
            x0 = std::min(x0, k.second.Min.x);
            x1 = std::max(x1, k.second.Min.x);
        }
        // Gruppen: 0..3 und 4..n-1 (Trenner nach den vier Werkzeugen jedes Bereichs); in jeder Gruppe Paare in einer Zeile
        const auto paar = [&](int von, int bis) -> std::string {
            for (int i = von; i < bis; i += 2) {
                const ImRect& a = b.knoepfe[static_cast<std::size_t>(i)].second;
                if (!gleich(a.Min.x, x0, 0.5F)) { return "links fehlt in Zeile ab " + std::to_string(i); }
                if (i + 1 < bis) {
                    const ImRect& c = b.knoepfe[static_cast<std::size_t>(i + 1)].second;
                    if (!gleich(c.Min.x, x1, 0.5F) || !gleich(c.Min.y, a.Min.y, 0.5F)) { return "Paar " + std::to_string(i) + "/" + std::to_string(i + 1); }
                }
                if (i > von && b.knoepfe[static_cast<std::size_t>(i)].second.Min.y <= b.knoepfe[static_cast<std::size_t>(i - 1)].second.Max.y - 0.5F) {
                    return "Zeile " + std::to_string(i) + " nicht unter der vorigen";
                }
            }
            return {};
        };
        std::string f = paar(0, std::min(n, 4));
        if (f.empty() && n > 4) { f = paar(4, n); }
        if (!f.empty()) { return f; }
    }
    return {};
}

Schritt pruefeForm(const std::string& was, int spalten, bool namen) {
    return pruefe(was, [=] {
        const std::string f = formFehlt(spalten, namen);
        melde(was.substr(0, 60) + ": " + formText() + (f.empty() ? "" : " - " + f));
        return f.empty();
    });
}

// Die Kante der Leiste ziehen, bis die Breite ohne Einrasten `ziel` Punkte haette (Blender: delta = Bildpunkte / UI_SCALE_FAC; bei uns
// sind 40 Punkte eine Spalte). streifen: aus dem Streifen der versteckten Leiste heraus (Ursprung 0).
Schritt ziehen(const std::string& was, std::function<float()> zielFn, bool streifen = false) {
    auto von = std::make_shared<ImVec2>();
    auto bis = std::make_shared<float>(0.0F);
    return {"E2: " + was, [=](int b) {
                ImGuiIO& io = ImGui::GetIO();
                if (b == 0) {
                    float jetzt = 0.0F;
                    if (streifen) {
                        const ImRect s = modellBl().leiste;
                        *von = ImVec2{s.GetCenter().x, s.Min.y + em() * 0.8F};
                    } else {
                        const ImRect l = leiste();
                        if (l.GetWidth() <= 0.0F) { meldeFehler("E2: keine Werkzeugleiste zum Ziehen (" + was + ")"); }
                        *von = ImVec2{l.Max.x - std::max(std::floor(em() * 0.35F), 3.0F) * 0.5F, l.GetCenter().y};
                        // der Ursprung wie im Programm: die Breite der Form, gerundet (im Rot-Stand gibt es die Probe nicht: aus dem Bild)
                        jetzt = std::round(modellBl().leistePunkte > 0.0F ? modellBl().leistePunkte : punkteBild());
                    }
                    const float ziel = zielFn();
                    // eine halbe Einheit mehr in Zugrichtung: Blender schneidet delta ganzzahlig ab
                    const float d = ziel - jetzt;
                    *bis = von->x + (d + (d >= 0.0F ? 0.5F : -0.5F)) * spalte() / bl::kSpalte;
                    setzeMaus(*von);
                    return false;
                }
                if (b == 2) {
                    io.AddMouseButtonEvent(0, true);
                    return false;
                }
                if (b >= 3 && b <= 14) {
                    const float f = static_cast<float>(b - 2) / 12.0F;
                    setzeMaus(ImVec2{von->x + (*bis - von->x) * f, von->y});
                    return false;
                }
                if (b == 15) {
                    io.AddMouseButtonEvent(0, false);
                    return false;
                }
                if (b == 16) { setzeMaus(ImVec2{-50.0F, -50.0F}); }
                return b >= 20;
            }};
}

Schritt ziehen(const std::string& was, float ziel, bool streifen = false) {
    return ziehen(was, [ziel] { return ziel; }, streifen);
}

// Blenders Schwelle zum Verstecken (screen_ops.cc 3070: size_no_snap < UI_UNIT_X / aspect) in Punkten - UI_UNIT_X ist widget_unit
// in Bildpunkten (wm_window.cc 697), verglichen mit der Breite in Punkten: bei Oberflaeche 1 sind es 20, bei 2,25 schon 45
float versteckUnter() { return static_cast<float>(bl::widgetEinheit(skala())); }

Schritt doppelklickKante() {
    return {"E2: Doppelklick auf die Kante", [](int b) {
                ImGuiIO& io = ImGui::GetIO();
                if (b == 0) {
                    const ImRect l = leiste();
                    setzeMaus(ImVec2{l.Max.x - std::max(std::floor(em() * 0.35F), 3.0F) * 0.5F, l.GetCenter().y});
                    return false;
                }
                if (b == 2 || b == 4) {
                    io.AddMouseButtonEvent(0, true);
                    return false;
                }
                if (b == 3 || b == 5) {
                    io.AddMouseButtonEvent(0, false);
                    return false;
                }
                if (b == 6) { setzeMaus(ImVec2{-50.0F, -50.0F}); }
                return b >= 9;
            }};
}

Schritt rechtsklickLeiste(const std::string& was) {
    return klickAn("E2: Rechtsklick in die Werkzeugleiste unter den Knoepfen (" + was + ")", [] {
        const ImRect l = leiste();
        return ImVec2{l.Min.x + std::min(l.GetWidth() * 0.3F, em()), l.Max.y - em() * 0.8F};
    }, 1);
}

const Element* imPopup(const std::string& label) { return finde(label, "##Popup_", 0, false); }

void einrichten(std::vector<Schritt>& s, int b, int h, float z, bool fensterSetzen, const std::shared_ptr<std::array<float, 4>>& vorher) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("E2: Fenster, Skript fuer den Test", [=] {
        (*vorher)[0] = g_app->uiScale;
        (*vorher)[1] = g_app->settings.splitModel;
        (*vorher)[2] = static_cast<float>(g_app->settings.modellBedienung);
        (*vorher)[3] = g_app->settings.modellFeldBreite;
        if (fensterSetzen) {
            (void)platform::hauptfensterGroesse(b, h);
            g_app->uiScale = z;
        }
        openScriptFromMemory("//Generated by BehavEd\nwait ( 1000.000 );\n", "e2.txt");
    }));
    add(pause(0.8));
    for (Schritt& x : mb1::laden("models/players/kyle/model.glm")) { add(std::move(x)); }
    add(tu("E2: Aufteilung wie neue Einstellungen, wie Blender, Modellieren, torso", [] {
        g_app->settings.splitModel = Settings{}.splitModel;
        g_app->settings.modellFeldBreite = 0.0F;
        g_app->settings.modellAnzeigeUmzugGesehen = true;
        modellBedienungSetzen(1);
        mtab().bereich = ModellBereich::Modellieren;
        mtab().vierAnsichten = false;
        const int t = mb1::teil("torso");
        mtab().auswahl = t >= 0 ? std::vector<int>{t} : std::vector<int>{};
        modellBlGruppenVorgabe();
        char text[300];
        std::snprintf(text, sizeof text, "%s, Anzeige %.0f x %.0f, Oberflaeche %.2f, Schrift %.1f, Leiste %.2f / Namen %d", g_app->modelPath.c_str(),
                      static_cast<double>(ImGui::GetIO().DisplaySize.x), static_cast<double>(ImGui::GetIO().DisplaySize.y), static_cast<double>(g_app->uiScale),
                      static_cast<double>(ImGui::GetFontSize()), static_cast<double>(g_app->settings.modellBlLeisteBreite), g_app->settings.modellBlWerkzeugnamen ? 1 : 0);
        melde(text);
    }));
    add(pause(1.0));
    add(klickAn("E2: in die Ansicht (Fokus)", mbefoto::ansichtEcke));
    add(pause(0.4));
}

void zurueck(std::vector<Schritt>& s, const std::shared_ptr<std::array<float, 4>>& vorher, bool breiteLassen) {
    s.push_back(tu("E2: Model-Tab zurueck", [=] {
        if (mtab().mesh.kaestchenOffen) { modellMeshAbbrechen(); }
        modellBlGruppenVorgabe();
        if (!breiteLassen) { breiteSetzen(56.0F); }
        modellBl().werkzeugleiste = true;
        g_app->uiScale = (*vorher)[0];
        g_app->settings.splitModel = (*vorher)[1];
        modellBedienungSetzen(static_cast<int>((*vorher)[2]));
        g_app->settings.modellFeldBreite = (*vorher)[3];
        mtab().bereich = ModellBereich::Ansehen;
        mtab().auswahl.clear();
        g_app->leftMode = 1;
        g_app->doc.markSaved();
    }));
    s.push_back(pause(0.5));
}

const ModellBereich kBereiche[kModellBereiche] = {ModellBereich::Ansehen, ModellBereich::Modellieren, ModellBereich::Uv,
                                                  ModellBereich::Weights, ModellBereich::Painting,    ModellBereich::Animation};
const char* const kBereichKurz[kModellBereiche] = {"pruefen", "modell", "uv", "weights", "paint", "anim"};

// --- e2 ---------------------------------------------------------------------------------------------------------------------

void abWerkSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("E2: ab Werk (Einstellung 0, ohne Werkzeugnamen)", [] { breiteSetzen(56.0F); }));
    add(pause(0.6));
    add(pruefe("E2 ab Werk: die schmale Leiste - eine Spalte nur Symbole, eine Spalte breit (56 Punkte, Blenders UI_TOOLBAR_WIDTH)", [] {
        const std::string f = formFehlt(1, false);
        melde("ab Werk: " + formText() + (f.empty() ? "" : " - " + f));
        return f.empty() && gleich(punkteBild(), 56.0F, 1.0F) && g_app->settings.modellBlLeisteBreite == 0.0F && gleich(modellBl().leistePunkte, 56.0F, 0.01F);
    }));
    add(foto("e2_schmal"));
    // die Kante: Griff mit Mauszeiger <-> (ENT3A), Tooltip mit dem Einrasten
    add(tu("E2: Maus auf die Kante", [] {
        const ImRect l = leiste();
        setzeMaus(ImVec2{l.Max.x - std::max(std::floor(em() * 0.35F), 3.0F) * 0.5F, l.GetCenter().y});
    }));
    add(pause(1.2));
    add(pruefe("E2: ueber der Kante der Griff (Kante am rechten Rand der Leiste) und der Tooltip zum Ziehen mit Einrasten", [] {
        const ModellBlender& b = modellBl();
        melde("Kante " + std::to_string(b.leisteKante.Min.x) + ".." + std::to_string(b.leisteKante.Max.x) + ", Leiste bis " + std::to_string(leiste().Max.x) +
              ", Tooltip '" + b.leisteTooltip.substr(0, 60) + "' im Bild " + std::to_string(b.leisteTooltipBild) + " (jetzt " + std::to_string(ImGui::GetFrameCount()) + ")");
        return b.leisteKante.GetWidth() > 0.0F && gleich(b.leisteKante.Max.x, leiste().Max.x, 1.0F) && b.leisteTooltip == tr(Str::E2KanteHint) &&
               b.leisteTooltipBild >= ImGui::GetFrameCount() - 2;
    }));
    add(foto("e2_kante"));
    add(tu("E2: Maus weg", [] { setzeMaus(ImVec2{-50.0F, -50.0F}); }));
    add(pause(0.3));
}

struct Ziel {
    float ziel;
    float soll;
    int spalten;
    bool namen;
    const char* foto;
};

void ziehSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    // area_utils.cc: Rastpunkte 56, 96, 124; Abstand < 2 * widget_unit (bei Bildschirm 150 % und Oberflaeche 150 %, scale_factor 2,25:
    // 2 * 45 = 90 Punkte) - unter 124 rastet jede Breite auf den naechsten ein (Gleichstand 76/110: der kleinere), darueber frei
    static const Ziel kZiele[] = {{70.0F, 56.0F, 1, false, nullptr},   {80.0F, 96.0F, 2, false, "e2_zwei"},   {105.0F, 96.0F, 2, false, nullptr},
                                  {115.0F, 124.0F, 1, true, "e2_namen"}, {160.0F, 160.0F, 1, true, "e2_namen_160"}, {100.0F, 96.0F, 2, false, nullptr}};
    for (const Ziel& z : kZiele) {
        const std::string t = "auf " + std::to_string(static_cast<int>(z.ziel)) + " Punkte";
        add(ziehen("Kante " + t + " ziehen", z.ziel));
        add(pause(0.5));
        add(pruefe("E2 Ziehen " + t + ": rastet wie Blender auf " + std::to_string(static_cast<int>(z.soll)) + " Punkte (" + (z.namen ? "mit Namen" : (z.spalten == 2 ? "zwei Spalten" : "eine Spalte")) +
                       ")",
                   [z] {
                       const std::string f = formFehlt(z.spalten, z.namen);
                       melde("Ziehen " + std::to_string(z.ziel) + ": " + formText() + (f.empty() ? "" : " - " + f));
                       return f.empty() && gleich(punkteEinst(), z.soll, 1.01F) && gleich(punkteBild(), z.soll, 1.5F) && (z.soll != 56.0F || g_app->settings.modellBlLeisteBreite == 0.0F);
                   }));
        if (z.foto != nullptr) { add(foto(z.foto)); }
    }
    // knapp ueber Blenders Schwelle zum Verstecken: sichtbar, rastet auf die schmale Leiste
    add(ziehen("Kante auf widget_unit + 3 Punkte ziehen", [] { return versteckUnter() + 3.0F; }));
    add(pause(0.5));
    add(pruefe("E2 Ziehen knapp ueber UI_UNIT_X (widget_unit + 3 Punkte): sichtbar, rastet auf 56 Punkte (eine Spalte)", [] {
        const std::string f = formFehlt(1, false);
        melde("widget_unit " + std::to_string(versteckUnter()) + " + 3: " + formText() + (f.empty() ? "" : " - " + f));
        return modellBl().werkzeugleiste && f.empty() && g_app->settings.modellBlLeisteBreite == 0.0F;
    }));
    // screen_ops.cc 3070: darunter versteckt das Ziehen die Leiste; die Breite bleibt die beim Anfassen
    add(ziehen("Kante auf widget_unit - 3 Punkte ziehen", [] { return versteckUnter() - 3.0F; }));
    add(pause(0.5));
    add(pruefe("E2 Ziehen unter UI_UNIT_X (widget_unit - 3 Punkte): die Leiste ist versteckt (Streifen mit Pfeil), die Breite bleibt die schmale", [] {
        melde("versteckt: Leiste " + std::to_string(modellBl().werkzeugleiste ? 1 : 0) + ", Kindfenster " + std::to_string(mbefoto::kindFenster("mtwerkzeugleiste") != nullptr ? 1 : 0) +
              ", Einstellung " + std::to_string(g_app->settings.modellBlLeisteBreite));
        return !modellBl().werkzeugleiste && ap4::fenster("mtwerkzeugleiste").GetWidth() <= 0.0F && g_app->settings.modellBlLeisteBreite == 0.0F;
    }));
    add(foto("e2_versteckt"));
    add(tu("E2: Maus auf den Streifen", [] { setzeMaus(ImVec2{modellBl().leiste.GetCenter().x, modellBl().leiste.Min.y + em() * 0.8F}); }));
    add(pause(0.6));
    add(pruefe("E2: der Streifen sagt im Tooltip, dass Klicken die Leiste zeigt und Ziehen sie herauszieht", [] { return modellBl().leisteTooltip == tr(Str::E2StreifenHint); }));
    // region_scale_invoke mit versteckter Leiste: Ursprung 0, das Ziehen zeigt sie ab 20 Punkten mit der eingerasteten Breite
    add(ziehen("aus dem Streifen auf 90 Punkte herausziehen", 90.0F, true));
    add(pause(0.5));
    add(pruefe("E2 aus dem Streifen herausgezogen: die Leiste ist wieder da, eingerastet auf zwei Spalten (96 Punkte)", [] {
        const std::string f = formFehlt(2, false);
        melde("herausgezogen: " + formText() + (f.empty() ? "" : " - " + f));
        return modellBl().werkzeugleiste && f.empty() && gleich(punkteEinst(), 96.0F, 1.01F);
    }));
    // ein Klick auf den Streifen (Loslassen innerhalb der Ziehschwelle): die Leiste kommt in der Vorgabebreite (das Anfassen setzte 0)
    add(tu("E2: Leiste aus (T), Breite zwei Spalten", [] { modellBl().werkzeugleiste = false; }));
    add(pause(0.5));
    add(klickAn("E2: Klick auf den Streifen", [] { return ImVec2{modellBl().leiste.GetCenter().x, modellBl().leiste.Min.y + em() * 0.8F}; }));
    add(pause(0.5));
    add(pruefe("E2 Klick auf den Streifen: die Leiste ist da, schmal wie ab Werk (Blender: das Anfassen der versteckten Leiste setzt ihre Breite zurueck)", [] {
        const std::string f = formFehlt(1, false);
        melde("Klick Streifen: " + formText() + (f.empty() ? "" : " - " + f));
        return modellBl().werkzeugleiste && f.empty() && g_app->settings.modellBlLeisteBreite == 0.0F;
    }));
    // ENT3A: Doppelklick auf die Kante bringt die schmale Leiste
    add(ziehen("Kante auf 160 Punkte ziehen", 160.0F));
    add(pause(0.4));
    add(doppelklickKante());
    add(pause(0.5));
    add(pruefe("E2 Doppelklick auf die Kante: wieder die schmale Leiste (Einstellung 0, ohne Namen)", [] {
        const std::string f = formFehlt(1, false);
        return f.empty() && g_app->settings.modellBlLeisteBreite == 0.0F && !g_app->settings.modellBlWerkzeugnamen;
    }));
}

void schwellenSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    // space_toolsystem_common.py: "> 80" und "> 120" - knapp darunter und darueber (die Grenzen selbst prueft der ctest
    // modell_werkzeugleiste genau; hier zaehlt, dass die Leiste dieselbe Rechnung nimmt). Gesetzt ueber die Einstellung: das Ziehen
    // rastet unter 124 Punkten immer ein und kaeme nie dorthin.
    static const Ziel kSchwellen[] = {{79.9F, 79.9F, 1, false, nullptr}, {80.1F, 80.1F, 2, false, nullptr}, {119.9F, 119.9F, 2, false, nullptr}, {120.1F, 120.1F, 1, true, nullptr}};
    for (const Ziel& z : kSchwellen) {
        char t[80];
        std::snprintf(t, sizeof t, "%.1f Punkte", static_cast<double>(z.ziel));
        add(tu(std::string("E2: Breite ") + t + " (Einstellung)", [z] { breiteSetzen(z.ziel); }));
        add(pause(0.5));
        add(pruefe(std::string("E2 Schwelle: ") + t + " - " + (z.namen ? "mit Namen" : (z.spalten == 2 ? "zwei Spalten" : "eine Spalte")), [z] {
            const std::string f = formFehlt(z.spalten, z.namen);
            melde(std::to_string(z.ziel) + ": " + formText() + (f.empty() ? "" : " - " + f));
            return f.empty() && gleich(modellBl().leistePunkte, z.ziel, 0.02F);
        }));
    }
}

void bereichSchritte(std::vector<Schritt>& s, const std::string& foto) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    static const Ziel kFormen[] = {{56.0F, 56.0F, 1, false, "schmal"}, {96.0F, 96.0F, 2, false, "zwei"}, {124.0F, 124.0F, 1, true, "namen"}};
    for (int k = 0; k < kModellBereiche; ++k) {
        for (const Ziel& z : kFormen) {
            const std::string t = std::string(kBereichKurz[k]) + ", " + z.foto;
            add(tu("E2: " + t, [k, z] {
                mtab().bereich = kBereiche[k];
                breiteSetzen(z.ziel);
            }));
            add(pause(0.5));
            add(pruefeForm("E2 dieselbe Leiste in jedem Bereich: " + t, z.spalten, z.namen));
            if (!foto.empty() && z.spalten == 2) { add(::bhed::gui::foto(foto + "zwei_" + kBereichKurz[k])); }
        }
    }
    add(tu("E2: zurueck nach Modellieren, schmal", [] {
        mtab().bereich = ModellBereich::Modellieren;
        breiteSetzen(56.0F);
    }));
    add(pause(0.4));
}

void haltenSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    static const Ziel kFormen[] = {{56.0F, 56.0F, 1, false, "schmal"}, {96.0F, 96.0F, 2, false, "zwei Spalten"}, {124.0F, 124.0F, 1, true, "mit Namen"}};
    for (const Ziel& z : kFormen) {
        add(tu(std::string("E2: Modellieren, ") + z.foto + ", Gruppen wie nach dem Start", [z] {
            mtab().bereich = ModellBereich::Modellieren;
            breiteSetzen(z.ziel);
            modellBlGruppenVorgabe();
            mtab().mesh.cutAn = false;
            mtab().mesh.quickAn = false;
            setzeMaus(ImVec2{-50.0F, -50.0F});
        }));
        add(pause(0.6));
        add(pruefe(std::string("E2 ") + z.foto + ": Extrude Region und Knife sind Gruppen mit dem kleinen Dreieck unten rechts im Knopf", [] {
            const ModellBlender& b = modellBl();
            bool ok = b.gruppen.size() == 2 && b.dreiecke.size() == 2;
            for (std::size_t i = 0; ok && i < b.gruppen.size(); ++i) {
                const int k = ap4::knopfNr(b.gruppen[i]);
                ok = k >= 0 && b.knoepfe[static_cast<std::size_t>(k)].second.Contains(b.dreiecke[i]);
            }
            return ok;
        }));
        auto h = std::make_shared<ap4::Halten>();
        add(ap4::haltenUndLoslassen("Extrude Region 0,4 s, dann auf Extrude Individual loslassen", ap4::knopfOrt(tr(Str::BeExtrude)), 0.4, 0.0F, ap4::eintragOrt(Str::BeExtrudeEinzeln), h));
        add(pause(0.4));
        add(pruefe(std::string("E2 ") + z.foto + ": Halten oeffnet die Gruppe nach 0,2 s, Loslassen auf Extrude Individual waehlt es", [h] {
            const ModellMesh& m = mtab().mesh;
            char t[200];
            std::snprintf(t, sizeof t, "Halten: offen %d nach %.3f s; Werkzeug %d, Art %d", h->offen ? 1 : 0, static_cast<double>(h->nach), static_cast<int>(m.werkzeug), m.art);
            melde(t);
            return h->offen && h->nach >= 0.18F && h->nach < 0.4F && m.kaestchenOffen && m.werkzeug == MeshWerkzeug::Extrude && m.art == 2 && modellBl().gruppeOffen.empty();
        }));
        add(tu("E2: Kaestchen schliessen, Gruppen zurueck", [] {
            if (mtab().mesh.kaestchenOffen) { modellMeshUebernehmen(false); }
            modellBlGruppenVorgabe();
        }));
        add(pause(0.3));
    }
}

void menueSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    static const Ziel kVon[] = {{56.0F, 56.0F, 1, false, "schmal"}, {96.0F, 96.0F, 2, false, "zwei Spalten"}};
    for (const Ziel& z : kVon) {
        add(tu(std::string("E2: Modellieren, ") + z.foto, [z] {
            mtab().bereich = ModellBereich::Modellieren;
            breiteSetzen(z.ziel);
        }));
        add(pause(0.5));
        add(rechtsklickLeiste(z.foto));
        add(pause(0.5));
        add(pruefe(std::string("E2 Rechtsklick (") + z.foto + "): das Menue bietet \"Werkzeugnamen zeigen\"", [] { return imPopup(tr(Str::BeWerkzeugnamen)) != nullptr; }));
        if (z.spalten == 1) { add(foto("e2_menue")); }
        add(klick(tr(Str::BeWerkzeugnamen), "##Popup_"));
        add(pause(0.6));
        add(pruefe(std::string("E2 \"Werkzeugnamen zeigen\" aus ") + z.foto + ": die breite Form mit Namen, alle Namen ganz", [] {
            const std::string f = formFehlt(1, true);
            bool ganz = true;
            for (const auto& t : modellBl().leistenTexte) { ganz = ganz && t.gezeigt == t.name; }
            melde("Namen: " + formText() + (f.empty() ? "" : " - " + f));
            return f.empty() && ganz && punkteBild() > bl::kNamenUeber;
        }));
        add(rechtsklickLeiste("mit Namen"));
        add(pause(0.5));
        add(klick(tr(Str::BeWerkzeugnamen), "##Popup_"));
        add(pause(0.6));
        add(pruefe(std::string("E2 \"Werkzeugnamen zeigen\" noch einmal: zurueck die schmale Leiste (Einstellung 0)"), [] {
            const std::string f = formFehlt(1, false);
            return f.empty() && g_app->settings.modellBlLeisteBreite == 0.0F && !g_app->settings.modellBlWerkzeugnamen;
        }));
    }
    // breit gezogen ist die Leiste schon in der Form mit Namen: der Eintrag nimmt sie zurueck auf die schmale
    add(ziehen("Kante auf 160 Punkte ziehen", 160.0F));
    add(pause(0.4));
    add(rechtsklickLeiste("160 Punkte"));
    add(pause(0.5));
    add(klick(tr(Str::BeWerkzeugnamen), "##Popup_"));
    add(pause(0.6));
    add(pruefe("E2 auf 160 Punkte gezogen, \"Werkzeugnamen zeigen\" (mit Haken): zurueck die schmale Leiste", [] {
        return formFehlt(1, false).empty() && g_app->settings.modellBlLeisteBreite == 0.0F;
    }));
    // die Aktionssuche kennt den Eintrag
    add(tu("E2: Alle Aktionen suchen", [] { mtab().aktionenOffen = true; }));
    add(pause(0.5));
    add(tippe(tr(Str::BeWerkzeugnamen)));
    add(pause(0.5));
    add(pruefe("E2: \"Alle Aktionen suchen\" findet \"Werkzeugnamen zeigen\"", [] { return mtab().aktionenSichtbar && imPopup(tr(Str::BeWerkzeugnamen)) != nullptr; }));
    add(ap8::klickLetzter(tr(Str::BeWerkzeugnamen), "##Popup_"));
    add(pause(0.6));
    add(pruefe("E2 ueber die Suche: die breite Form mit Namen", [] { return formFehlt(1, true).empty(); }));
    add(mbefoto::popupsZu());
    add(tu("E2: schmal", [] { breiteSetzen(56.0F); }));
    add(pause(0.3));
}

// Ein Knopf mit gekuerztem Namen: der Tooltip nennt den ganzen (wie Blender)
void tooltipSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto name = std::make_shared<std::string>();
    add(tu("E2: Modellieren, Namen am Rastpunkt 124", [] {
        mtab().bereich = ModellBereich::Modellieren;
        breiteSetzen(124.0F);
    }));
    add(pause(0.6));
    add(pruefe("E2 am Rastpunkt 124 (2,7 Spalten): lange Namen sind mit ... gekuerzt, nichts laeuft ueber", [name] {
        const std::string f = formFehlt(1, true);
        int gekuerzt = 0;
        for (const auto& t : modellBl().leistenTexte) {
            if (t.gezeigt != t.name) {
                ++gekuerzt;
                if (name->empty()) { *name = t.name; }
                melde("gekuerzt: '" + t.name + "' -> '" + t.gezeigt + "'");
            }
        }
        return f.empty() && gekuerzt > 0;
    }));
    add(tu("E2: Maus auf den Knopf mit gekuerztem Namen", [name] {
        const Element* e = ap4::inLeiste(*name);
        setzeMaus(e != nullptr ? e->rect.GetCenter() : ImVec2{-50.0F, -50.0F});
    }));
    add(pause(1.2));
    add(pruefe("E2: der Tooltip des gekuerzten Knopfs nennt den ganzen Namen", [name] {
        melde("Tooltip '" + modellBl().leisteTooltip + "' fuer '" + *name + "'");
        return !name->empty() && modellBl().leisteTooltip == *name && modellBl().leisteTooltipBild >= ImGui::GetFrameCount() - 2;
    }));
    add(foto("e2_namen_tooltip"));
    add(tu("E2: Maus weg, schmal", [] {
        setzeMaus(ImVec2{-50.0F, -50.0F});
        breiteSetzen(56.0F);
    }));
    add(pause(0.3));
}

void skalaSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    for (const float z : {1.0F, 2.0F}) {
        const std::string t = std::to_string(static_cast<int>(z * 100.0F)) + " %";
        add(tu("E2: Oberflaeche " + t + ", schmal", [z] {
            g_app->uiScale = z;
            breiteSetzen(56.0F);
        }));
        add(pause(1.0));
        add(pruefe("E2 Oberflaeche " + t + ": schmal eine Spalte (56 Punkte)", [] { return formFehlt(1, false).empty() && gleich(punkteBild(), 56.0F, 1.5F); }));
        add(ziehen("Oberflaeche " + t + ": Kante auf 85 Punkte", 85.0F));
        add(pause(0.5));
        add(pruefe("E2 Oberflaeche " + t + ": auf 85 gezogen rastet auf zwei Spalten (96 Punkte)", [] {
            melde("85: " + formText());
            return formFehlt(2, false).empty() && gleich(punkteEinst(), 96.0F, 1.01F) && gleich(punkteBild(), 96.0F, 1.5F);
        }));
        add(foto("e2_skala" + std::to_string(static_cast<int>(z * 100.0F)) + "_zwei"));
        add(ziehen("Oberflaeche " + t + ": Kante auf 115 Punkte", 115.0F));
        add(pause(0.5));
        add(pruefe("E2 Oberflaeche " + t + ": auf 115 gezogen rastet auf 124 Punkte, die Namen ohne Ueberlauf", [] {
            melde("115: " + formText());
            return formFehlt(1, true).empty() && gleich(punkteEinst(), 124.0F, 1.01F);
        }));
        add(foto("e2_skala" + std::to_string(static_cast<int>(z * 100.0F)) + "_namen"));
        add(doppelklickKante());
        add(pause(0.5));
        add(pruefe("E2 Oberflaeche " + t + ": Doppelklick - schmal", [] { return formFehlt(1, false).empty() && g_app->settings.modellBlLeisteBreite == 0.0F; }));
    }
}

std::string erwartetDatei() { return platform::executableDirectory() + "\\e2_erwartet.txt"; }

void neustartVorbereiten(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(ziehen("fuer den zweiten Start: Kante auf 90 Punkte", 90.0F));
    add(pause(0.5));
    add(pruefe("E2: zwei Spalten fuer den zweiten Start; die Einstellungsdatei behaelt die Breite", [] {
        Settings neu;
        const bool datei = readSettings(writeSettings(g_app->settings), neu) && std::fabs(neu.modellBlLeisteBreite - g_app->settings.modellBlLeisteBreite) < 0.051F;
        std::ofstream o(::bhed::utf8Pfad(erwartetDatei()));
        o << g_app->settings.modellBlLeisteBreite << "\n";
        melde("fuer den Neustart: " + formText() + ", Datei " + std::to_string(datei ? 1 : 0));
        return formFehlt(2, false).empty() && datei && gleich(punkteEinst(), 96.0F, 1.01F);
    }));
}

// --- e2sprache --------------------------------------------------------------------------------------------------------------

void spracheSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(pruefe("E2 Sprache: " + std::string(i18n::kurzCode(i18n::currentLanguage())) + " - \"Werkzeugnamen zeigen\" heisst " + tr(Str::BeWerkzeugnamen), [] { return true; }));
    struct F {
        float punkte;
        bool menue;
        const char* name;
    };
    static const F kFormen[] = {{124.0F, false, "124"}, {0.0F, true, "menue"}, {160.0F, false, "160"}};
    for (int k = 0; k < kModellBereiche; ++k) {
        for (const F& f : kFormen) {
            const std::string t = std::string(kBereichKurz[k]) + ", Namen " + f.name;
            add(tu("E2 Sprache: " + t, [k, f] {
                mtab().bereich = kBereiche[k];
                breiteSetzen(f.menue ? 56.0F : f.punkte);
                g_app->settings.modellBlWerkzeugnamen = f.menue;
            }));
            add(pause(0.5));
            add(pruefe("E2 Sprache " + std::string(i18n::kurzCode(i18n::currentLanguage())) + ": " + t + " - kein Ueberlauf, gekuerzt nur mit ...", [t, f] {
                const std::string fehlt = formFehlt(1, true);
                std::string kurz;
                bool ganz = true;
                for (const auto& x : modellBl().leistenTexte) {
                    if (x.gezeigt != x.name) { kurz += " '" + x.gezeigt + "'"; }
                    ganz = ganz && x.gezeigt == x.name;
                }
                melde("Sprache " + t + ": " + formText() + (kurz.empty() ? "" : ", gekuerzt:" + kurz) + (fehlt.empty() ? "" : " - " + fehlt));
                return fehlt.empty() && (!f.menue || ganz);   // "Werkzeugnamen zeigen" ist so breit, dass jeder Name ganz steht
            }));
            if (k == 1) { add(foto(std::string("e2_sprache_modell_") + f.name)); }
        }
    }
    add(tu("E2 Sprache: schmal", [] { breiteSetzen(56.0F); }));
    add(pause(0.3));
}

// --- e2neustart -------------------------------------------------------------------------------------------------------------

void neustartSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto soll = std::make_shared<float>(-1.0F);
    add(tu("E2 Neustart: die im ersten Start gesetzte Breite lesen", [soll] {
        std::ifstream f(::bhed::utf8Pfad(erwartetDatei()));
        if (!(f >> *soll)) { meldeFehler("E2 Neustart: " + erwartetDatei() + " fehlt (der erste Start e2 lief nicht vor diesem)"); }
    }));
    add(pruefe("E2 Neustart: die Breite der Werkzeugleiste ist nach dem Neustart wieder da - zwei Spalten (96 Punkte)", [soll] {
        melde("Neustart: soll " + std::to_string(*soll) + ", " + formText());
        return *soll > 0.0F && std::fabs(g_app->settings.modellBlLeisteBreite - *soll) < 0.051F && formFehlt(2, false).empty() && gleich(punkteBild(), 96.0F, 1.5F);
    }));
    add(foto("e2_neustart"));
}

// --- e2hb -------------------------------------------------------------------------------------------------------------------

void handbuchSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(pruefe("E2 Handbuch: die Oberflaeche spricht die Sprache des Laufs (BHED_SPRACHE)", [] {
        const char* sp = std::getenv("BHED_SPRACHE");
        if (sp == nullptr || *sp == '\0') { return true; }
        const i18n::LanguageInfo* l = i18n::findLanguage(sp);
        return l != nullptr && l->language == i18n::currentLanguage();
    }));
    static const Ziel kFormen[] = {{56.0F, 56.0F, 1, false, "h_e2_schmal"}, {96.0F, 96.0F, 2, false, "h_e2_zwei"}, {0.0F, 0.0F, 1, true, "h_e2_namen"}};
    for (const Ziel& z : kFormen) {
        add(tu(std::string("E2 Handbuch: ") + z.foto, [z] {
            mtab().bereich = ModellBereich::Modellieren;
            breiteSetzen(z.namen ? 56.0F : z.ziel);
            g_app->settings.modellBlWerkzeugnamen = z.namen;
            setzeMaus(ImVec2{-50.0F, -50.0F});
        }));
        add(pause(1.0));
        add(pruefeForm(std::string("E2 Handbuch: ") + z.foto, z.spalten, z.namen));
        add(hb::fotoTeil(z.foto, [] {
            // die linke Seite mit Modusleiste, Werkzeugleiste und der Figur: 1920 breit (Regel Handbuchbilder), Hoehe wie das Fenster
            const ImVec2 d = ImGui::GetIO().DisplaySize;
            return hb::breit1920(ImRect{0.0F, 0.0F, std::min(d.x, 1920.0F), d.y});
        }));
    }
    add(tu("E2 Handbuch: schmal", [] {
        breiteSetzen(56.0F);
        g_app->settings.modellBlWerkzeugnamen = false;
    }));
    add(pause(0.3));
}

std::vector<Schritt> schritte(const char* nur) {
    std::vector<Schritt> s;
    const std::string n = nur != nullptr ? nur : "";
    if (n != "e2" && n != "e2sprache" && n != "e2neustart" && n != "e2hb") { return s; }
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    int b = n == "e2hb" ? 2560 : 3840;
    int h = n == "e2hb" ? 1440 : 2160;
    float z = n == "e2hb" ? 1.75F : 1.5F;
    const char* fenster = std::getenv("BHED_E2_FENSTER");
    if (fenster != nullptr) { (void)std::sscanf(fenster, "%dx%d@%f", &b, &h, &z); }
    auto vorher = std::make_shared<std::array<float, 4>>();
    if (n == "e2neustart") {
        // nur das Skript und der Blender-Modus - Fenster und Breite kommen aus den Einstellungen des ersten Starts
        add(tu("E2 Neustart: Skript", [] { openScriptFromMemory("//Generated by BehavEd\nwait ( 1000.000 );\n", "e2.txt"); }));
        add(pause(0.8));
        for (Schritt& x : mb1::laden("models/players/kyle/model.glm")) { add(std::move(x)); }
        add(tu("E2 Neustart: wie Blender, Modellieren", [] {
            g_app->settings.modellAnzeigeUmzugGesehen = true;
            modellBedienungSetzen(1);
            mtab().bereich = ModellBereich::Modellieren;
            mtab().vierAnsichten = false;
        }));
        add(pause(1.0));
        neustartSchritte(s);
        return s;
    }
    einrichten(s, b, h, z, true, vorher);
    if (n == "e2") {
        abWerkSchritte(s);
        ziehSchritte(s);
        schwellenSchritte(s);
        bereichSchritte(s, "e2_");
        haltenSchritte(s);
        menueSchritte(s);
        tooltipSchritte(s);
        skalaSchritte(s);
        add(tu("E2: Oberflaeche zurueck", [vorher] { g_app->uiScale = (*vorher)[0]; }));
        add(pause(0.8));
        neustartVorbereiten(s);
        zurueck(s, vorher, true);   // die Breite bleibt fuer e2neustart
    } else if (n == "e2sprache") {
        spracheSchritte(s);
        zurueck(s, vorher, false);
    } else {
        handbuchSchritte(s);
        zurueck(s, vorher, false);
    }
    return s;
}

}  // namespace e2
