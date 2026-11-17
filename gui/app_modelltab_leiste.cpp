// app_modelltab_leiste.cpp - E2 (17.11., nach rc613): die Werkzeugleiste im Bedienmodus wie Blender breiter ziehen - Kante mit
// Einrasten, Verstecken durch Ziehen, Herausziehen aus dem Streifen, "Werkzeugnamen zeigen" (gui/modelltab.h, Abschnitt E2).
//
// Vorbild Blender 5.0, Rechnung und Belege in bhed/modell/werkzeugleiste.h: screen_ops.cc region_scale_invoke/region_scale_modal
// (2903-3088, Loslassen 3153-3170), area_utils.cc ED_region_generic_tools_region_snap_size (40-69). Wie dort zaehlt die Breite in
// Blender-Punkten; unsere Spalte (ein Knopf, kModellLeisteSpalte Zeichenhoehen) ist Blenders UI_TOOLBAR_COLUMN (40 Punkte), Blenders
// UI_TOOLBAR_MARGIN (16 Punkte) liegt bei uns ausserhalb der Leiste (der Zellabstand der Tabellenspalte). Die Einstellung
// modelBlenderToolbarWidth behaelt ihre Einheit von ENTSCHEID3A (Bildpunkte des Inhalts geteilt durch Bildschirm- und
// Oberflaechengroesse; 0 = die schmale Vorgabe des Entwurfs), umgerechnet wird nur hier.
//
// Abweichungen, bewusst: die groesste Breite ist ein Drittel des Fensters (wie ENTSCHEID3A; Blender: der freie Platz im Bereich,
// ED_area_max_regionsize), ein Doppelklick auf die Kante bringt die schmale Leiste zurueck (ENTSCHEID3A, in Blender nicht), und
// "Werkzeugnamen zeigen" gibt es in Blender 5.0 nicht (ENTSCHEID1; Blenders Rechtsklick der Werkzeugleiste kennt keinen solchen
// Eintrag - interface_context_menu.cc, screen_ops.cc screen_context_menu_invoke).
#include "app_internal.h"
#include "textumbruch.h"

#include "bhed/modell/werkzeugleiste.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace bhed::gui {

namespace {

namespace bl = modell::leiste;

// UI_SCALE_FAC: Bildschirm- mal Oberflaechengroesse (wm_window.cc: scale_factor = dpi / 72, dpi = auto_dpi * ui_scale * 72 / 96)
float skala() { return std::max(g_app->dpiScale * g_app->uiScale, 0.01F); }

// eine Spalte (ein Knopf) in Bildpunkten
float spalte() { return std::max(ImGui::GetFontSize(), 1.0F) * kModellLeisteSpalte; }

// Das laufende Ziehen (Blender: RegionMoveData) - es gehoert keinem Fenster: wird die Leiste dabei versteckt, zieht es weiter, bis
// die Maustaste losgelassen wird.
struct Zug {
    bool an = false;
    ImVec2 start;          // orig_xy
    int ursprung = 0;      // origval (Punkte)
    bool versteckt = false;
    bool bewegt = false;   // erst ein MOUSEMOVE rechnet
};
Zug g_zug;
bool g_kanteDoppel = false;   // nach einem Doppelklick zaehlt das Halten der zweiten Taste nicht als Ziehen

}  // namespace

float modellBlLeistePunkte(float bildpunkte) { return bl::punkteAusSpalten(bildpunkte / spalte()); }

float modellBlLeisteBildpunkte(float punkte) { return bl::spaltenAusPunkten(punkte) * spalte(); }

void modellBlLeisteBreiteSetzen(float punkte) {
    // in der Einheit der Einstellung; genau eine Spalte ist die schmale Vorgabe (0) - so bleibt die Leiste ab Werk wie im Entwurf
    const float px = modellBlLeisteBildpunkte(punkte);
    g_app->settings.modellBlLeisteBreite = std::fabs(px - spalte()) < 0.5F ? 0.0F : std::max(px, 1.0F) / skala();
}

void modellBlLeisteNamenSchalten() {
    // ENTSCHEID1 "Werkzeugnamen zeigen": aus der schmalen (oder zweispaltigen) Form die breite mit den Namen, aus der breiten
    // zurueck die schmale (E2)
    if (modellBlLeistenForm().namen) {
        g_app->settings.modellBlWerkzeugnamen = false;
        g_app->settings.modellBlLeisteBreite = 0.0F;
    } else {
        g_app->settings.modellBlWerkzeugnamen = true;
    }
    modellBl().werkzeugleiste = true;
}

void modellBlLeisteZugBeginnen(bool versteckt) {
    g_zug = Zug{};
    g_zug.an = true;
    g_zug.start = ImGui::GetIO().MousePos;
    g_zug.versteckt = versteckt;
    // region_scale_invoke: die Breite beim Anfassen; eine versteckte Leiste beginnt bei 0 ("Reset our saved widths if the region is
    // hidden. Otherwise you can't drag it out a second time.")
    g_zug.ursprung = versteckt ? 0 : static_cast<int>(std::lround(modellBlLeistenForm().punkte));
}

void modellBlLeisteZugBild() {
    ModellBlender& b = modellBl();
    b.leisteZieht = g_zug.an;
    if (!g_zug.an) { return; }
    const ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        // LEFTMOUSE KM_RELEASE: innerhalb der Ziehschwelle (WM_event_drag_threshold: U.drag_threshold_mouse 3 * UI_SCALE_FAC) zeigt
        // das Loslassen eine versteckte Leiste wieder - der Klick auf den Streifen; sie kommt mit der Breite, auf die das Anfassen
        // sie gesetzt hat (versteckt: 0, also die Vorgabe)
        const float weg = std::fabs(io.MousePos.x - g_zug.start.x) + std::fabs(io.MousePos.y - g_zug.start.y);
        if (weg <= 3.0F * skala() && g_zug.versteckt) {
            b.werkzeugleiste = true;
            g_app->settings.modellBlLeisteBreite = 0.0F;
            g_app->settings.modellBlWerkzeugnamen = false;
        }
        g_zug.an = false;
        b.leisteZieht = false;
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        // EVT_ESCKEY: das Ziehen endet, die Breite bleibt, wie sie gerade ist
        g_zug.an = false;
        b.leisteZieht = false;
        return;
    }
    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    if (!g_zug.bewegt && io.MousePos.x == g_zug.start.x && io.MousePos.y == g_zug.start.y) { return; }
    g_zug.bewegt = true;
    // delta = (Bildpunkte) / UI_SCALE_FAC, ganzzahlig - bei uns ist eine Spalte (spalte() Bildpunkte) kSpalte Punkte breit
    const int delta = static_cast<int>((io.MousePos.x - g_zug.start.x) / (spalte() / bl::kSpalte));
    const int hoechstens = static_cast<int>(modellBlLeistePunkte(std::max(io.DisplaySize.x / 3.0F, spalte())));
    const bl::Zug z = bl::ziehen(g_zug.ursprung, delta, hoechstens, skala(), g_zug.versteckt);
    g_zug.versteckt = z.versteckt;
    b.werkzeugleiste = !z.versteckt;
    // die Breite bestimmt jetzt die Form - "Werkzeugnamen zeigen" gilt nicht mehr (der Zug begann bei ihrer Breite, nichts springt)
    g_app->settings.modellBlWerkzeugnamen = false;
    modellBlLeisteBreiteSetzen(static_cast<float>(z.groesse));
    ++b.leisteZuege;
}

void modellBlLeisteKante() {
    // im Fenster der Leiste VOR den Knoepfen: wo sie sich ueberdecken, gehoert die Maus der Kante (ImGui gibt das Schweben dem
    // ersten Element, das es beansprucht)
    ModellBlender& b = modellBl();
    const float fs = ImGui::GetFontSize();
    const ImVec2 pos = ImGui::GetWindowPos();
    const ImVec2 gr = ImGui::GetWindowSize();
    const float breite = std::max(std::floor(fs * 0.35F), 3.0F);
    const ImVec2 vorher = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2{pos.x + gr.x - breite, pos.y});
    ImGui::InvisibleButton("##blleistekante", ImVec2{breite, std::max(gr.y, 1.0F)});
    const bool ueber = ImGui::IsItemHovered();
    b.leisteKante = ImRect{ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
    b.leisteKanteUeber = ueber || g_zug.an;
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { g_kanteDoppel = false; }
    if (ueber && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        // ENTSCHEID3A: zurueck zur schmalen Leiste
        g_zug.an = false;
        g_kanteDoppel = true;
        g_app->settings.modellBlLeisteBreite = 0.0F;
        g_app->settings.modellBlWerkzeugnamen = false;
    } else if (ImGui::IsItemActivated() && !g_kanteDoppel) {
        modellBlLeisteZugBeginnen(false);
    }
    if (ueber || g_zug.an) {
        // der Griff: Mauszeiger <-> und die Kante hervorgehoben (Blender: Aktionszone am Rand des Bereichs)
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        const float x = std::floor(pos.x + gr.x - 1.0F);
        ImGui::GetWindowDrawList()->AddLine(ImVec2{x, pos.y}, ImVec2{x, pos.y + gr.y}, ImGui::GetColorU32(g_zug.an ? ImGuiCol_SeparatorActive : ImGuiCol_SeparatorHovered),
                                            2.0F);
    }
    if (ueber && !g_zug.an && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
        modellBlLeisteTooltip(tr(Str::E2KanteHint));
    }
    ImGui::SetCursorScreenPos(vorher);
}

void modellBlLeisteTooltip(const char* text) {
    // umbrochen wie die Tooltips der Knoepfe (24 Zeichenhoehen breit) - der Text der Kante ist lang
    if (ImGui::BeginTooltip()) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24.0F);
        cjkTextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    modellBl().leisteTooltip = text;
    modellBl().leisteTooltipBild = ImGui::GetFrameCount();
}

}  // namespace bhed::gui
