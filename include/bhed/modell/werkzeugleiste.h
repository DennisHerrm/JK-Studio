// modell/werkzeugleiste.h - die Werkzeugleiste im Bedienmodus wie Blender: Form nach der Breite, Einrasten beim Ziehen, Aufteilung
// in Zeilen und das Kuerzen der Namen (E2, nach rc613). Nur Rechnung, ohne Oberflaeche (gui/app_modelltab_leiste.cpp zeichnet).
//
// Herkunft: portiert aus Blender 5.0 (Tag v5.0.0 = a37564c4d; Dateien und Zeilen im Kopf von werkzeugleiste.h),
//   GPL-2.0-or-later. Copyright (C) Blender Authors.
//
// Vorbild Blender 5.0 (Tag v5.0.0 = a37564c4df7a9b604809e5192918400e46a0205f; v5.0.1 = a3db93c5b259 hat dieselben Stellen):
//   scripts/startup/bl_ui/space_toolsystem_common.py   _layout_generator_single_column, _multi_columns, _detect_from_region
//   source/blender/editors/screen/area_utils.cc 40-69 ED_region_generic_tools_region_snap_size (space_view3d.cc 1670 setzt sie
//                                                      fuer die Werkzeugleiste der 3D-Ansicht; 5.0 kennt kein view3d_tools_region_snap_size)
//   source/blender/editors/screen/screen_ops.cc 2903-3088 region_scale_invoke/region_scale_modal (Ziehen der Kante)
//   source/blender/windowmanager/intern/wm_window.cc 680-697 (U.dpi, U.pixelsize, U.widget_unit)
//   source/blender/editors/include/UI_interface_c.hh 308-312, UI_interface_icons.hh 34 (UI_TOOLBAR_COLUMN/_MARGIN/_WIDTH)
//   source/blender/editors/interface/interface_widgets.cc 1497-1670 (UI_text_clip_middle_ex, ui_text_clip_middle)
//   source/blender/blenfont/intern/blf_font.cc 786-890 (blf_font_width_to_strlen / _rstrlen)
//   source/blender/makesdna/DNA_theme_types.h 17, 23 (UI_SCALE_FAC, UI_ICON_SIZE)
//
// Masseinheit "Punkte" ist die von Blender: region->sizex (DNA_screen_types.h 531: "in unscaled pixels"), die Bildpunkte geteilt
// durch UI_SCALE_FAC. Umrechnung auf unsere Leiste: Blender baut die Breite aus Spalten und einem Rand (UI_TOOLBAR_WIDTH =
// UI_TOOLBAR_MARGIN + UI_TOOLBAR_COLUMN, Rastpunkte Spalte + Rand, 2 Spalten + Rand, 2,7 Spalten + Rand). Unsere Spalte ist der Knopf
// (2,6 Zeichenhoehen, Entwurf 34 px bei 13 px Schrift), unser Rand liegt ausserhalb der Leiste (Zellabstand der Tabellenspalte).
// Eine Leiste von n Spalten entspricht also punkteAusSpalten(n) = 16 + 40 n Punkten - die Schwellen 80 und 120 liegen bei 1,6 und
// 2,6 Spalten, die Rastpunkte bei 1, 2 und 2,7 Spalten.
#ifndef BHED_MODELL_WERKZEUGLEISTE_H
#define BHED_MODELL_WERKZEUGLEISTE_H

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace bhed::modell::leiste {

// UI_interface_icons.hh 34: ICON_DEFAULT_HEIGHT_TOOLBAR; UI_interface_c.hh 308/310: UI_TOOLBAR_COLUMN, UI_TOOLBAR_MARGIN
inline constexpr float kSymbol = 32.0F;
inline constexpr float kSpalte = 1.25F * kSymbol;   // 40 Punkte: eine Spalte von Symbolen
inline constexpr float kRand = 0.5F * kSymbol;      // 16 Punkte: zwischen Leiste und Rand des Bereichs
// space_toolsystem_common.py _layout_generator_detect_from_region: "if width_scale > 120.0: show_text ... if width_scale > 80.0:
// column_count = 2"
inline constexpr float kZweiSpaltenUeber = 80.0F;
inline constexpr float kNamenUeber = 120.0F;

[[nodiscard]] constexpr float punkteAusSpalten(float spalten) { return kRand + kSpalte * spalten; }
[[nodiscard]] constexpr float spaltenAusPunkten(float punkte) { return (punkte - kRand) / kSpalte; }

// Die Form der Leiste bei dieser Breite (Punkte): eine Spalte nur Symbole, zwei Spalten nur Symbole, eine Spalte mit Namen.
struct Form {
    int spalten = 1;
    bool namen = false;
    bool operator==(const Form&) const = default;
};
[[nodiscard]] Form formAus(float punkte);

// ED_region_generic_tools_region_snap_size fuer die Achse x: der naechste der Rastpunkte (Spalte + Rand, 2 Spalten + Rand,
// 2,7 Spalten + Rand), nur bis zum letzten; aspekt ist das Verhaeltnis der View2D (1: ohne Zoom - unsere Leiste hat keinen).
[[nodiscard]] int einrasten(int groesse, float aspekt = 1.0F);
// Die Rastpunkte selbst (56, 96, 124 bei aspekt 1)
[[nodiscard]] std::vector<int> rastpunkte(float aspekt = 1.0F);

// wm_window.cc WM_window_set_dpi bei scale_factor sf (Ressourcen- und Bildschirmgroesse): U.dpi = auto_dpi * ui_scale * 72/96
// (ganzzahlig), pixelsize = max(1, dpi / 64) + ui_line_width (Vorgabe 0, userdef_default.c 68), widget_unit = round(18 sf) +
// 2 pixelsize - 20 bei sf 1.
[[nodiscard]] int pixelGroesse(float sf);
[[nodiscard]] int widgetEinheit(float sf);

// Das Ziehen der rechten Kante (screen_ops.cc region_scale_modal, Achse x, Kante AE_RIGHT_TO_TOPLEFT): ursprung = sizex beim
// Anfassen (region_scale_invoke: 0, wenn die Leiste versteckt ist), delta = der Weg der Maus in Punkten (dort: Bildpunkte /
// UI_SCALE_FAC, ganzzahlig), hoechstens = die groesste Breite. Liefert die neue Breite und ob die Leiste danach versteckt ist:
// unter UI_UNIT_X / aspekt wird sie versteckt (die Breite bleibt die beim Anfassen), darueber wieder gezeigt. Die Schwelle des
// Einrastens ist 2 * widget_unit / aspekt (in Blender Bildpunkte, verglichen mit Punkten - so uebernommen).
struct Zug {
    int groesse = 0;
    bool versteckt = false;
    bool operator==(const Zug&) const = default;
};
[[nodiscard]] Zug ziehen(int ursprung, int delta, int hoechstens, float sf, bool versteckt, float aspekt = 1.0F);

// Die Werkzeuge in Gruppen und Zeilen (space_toolsystem_common.py: _layout_generator_single_column bzw. _multi_columns). Eingabe
// in der Reihenfolge der Leiste: true = Trenner (None in tools_from_context), false = ein Werkzeug. Ausgabe je Gruppe die Zeilen,
// je Zeile die Zellen: die Nummer des Werkzeugs (in der Reihenfolge ohne Trenner) oder -1 fuer den leeren Platz (row.label(text=""),
// mit dem Blender eine angefangene Zeile vor einem Trenner und am Ende auffuellt). Leere Zeilen, die der Generator anlegt (nach
// einer vollen Zeile), stehen mit drin - sie haben keine Zelle und damit keine Hoehe.
using Zeile = std::vector<int>;
using Gruppe = std::vector<Zeile>;
[[nodiscard]] std::vector<Gruppe> aufteilen(const std::vector<bool>& trenner, int spalten);

// Das Kuerzen eines Namens auf `platz` (UI_text_clip_middle_ex mit clip_right_if_tight = true, ohne rpart_sep; ui_text_clip_middle):
// passt er nicht, kommt "..." (U+2026) in die Mitte - oder ans Ende, wenn links weniger als 10 Bytes bleiben oder ein Teil kleiner
// als `mindestens` waere (Blender: 2 * UI_ICON_SIZE). `breite` misst einen Text (wie BLF_width).
using Breite = std::function<float(std::string_view)>;
[[nodiscard]] std::string kuerzen(const std::string& text, float platz, float mindestens, const Breite& breite);
// blf_font_width_to_strlen: wie viele Bytes von vorn passen (ganze UTF-8-Zeichen, Summe der Breiten < platz)
[[nodiscard]] std::size_t vonVornBis(std::string_view text, float platz, const Breite& breite);
// blf_font_width_to_rstrlen: ab welchem Byte der Rest von hinten passt (das erste Zeichen zaehlt nie mit, wie dort)
[[nodiscard]] std::size_t vonHintenAb(std::string_view text, float platz, const Breite& breite);

}  // namespace bhed::modell::leiste

#endif  // BHED_MODELL_WERKZEUGLEISTE_H
