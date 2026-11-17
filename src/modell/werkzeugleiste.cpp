// modell/werkzeugleiste.cpp - die Werkzeugleiste wie Blender 5.0 (E2): Rechnung ohne Oberflaeche. Belege in werkzeugleiste.h.
//
// Herkunft: portiert aus Blender 5.0 (Tag v5.0.0 = a37564c4d; Dateien und Zeilen im Kopf von werkzeugleiste.h),
//   GPL-2.0-or-later. Copyright (C) Blender Authors.
#include "bhed/modell/werkzeugleiste.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdlib>

namespace bhed::modell::leiste {

namespace {

// BLI_STR_UTF8_HORIZONTAL_ELLIPSIS
constexpr std::string_view kPunkte = "\xe2\x80\xa6";

bool folgeByte(char c) { return (static_cast<unsigned char>(c) & 0xC0U) == 0x80U; }

// das naechste ganze UTF-8-Zeichen ab i (Ende: text.size())
std::size_t naechstes(std::string_view text, std::size_t i) {
    ++i;
    while (i < text.size() && folgeByte(text[i])) { ++i; }
    return i;
}

// der Anfang des Zeichens vor i (BLI_str_find_prev_char_utf8)
std::size_t vorheriges(std::string_view text, std::size_t i) {
    if (i == 0) { return 0; }
    --i;
    while (i > 0 && folgeByte(text[i])) { --i; }
    return i;
}

int ganz(float b) { return static_cast<int>(b); }   // ft_pix_to_int bzw. die int-Uebergabe der Breite: abgeschnitten

}  // namespace

Form formAus(float punkte) {
    // _layout_generator_detect_from_region: width_scale = region.width * view2d_scale / system.ui_scale (system.ui_scale ist
    // U.scale_factor, rna_userdef.cc 5983-5985) - die Breite in Punkten
    if (punkte > kNamenUeber) { return Form{1, true}; }
    if (punkte > kZweiSpaltenUeber) { return Form{2, false}; }
    return Form{1, false};
}

std::vector<int> rastpunkte(float aspekt) {
    const float spalte = kSpalte / aspekt;
    const float rand = kRand / aspekt;
    // area_utils.cc 48-52: snap_units[] = {column + margin, (2.0f * column) + margin, (2.7f * column) + margin}; test_size ist int
    return {static_cast<int>(spalte + rand), static_cast<int>((2.0F * spalte) + rand), static_cast<int>((2.7F * spalte) + rand)};
}

int einrasten(int groesse, float aspekt) {
    const float spalte = kSpalte / aspekt;
    const float rand = kRand / aspekt;
    const float einheiten[3] = {spalte + rand, (2.0F * spalte) + rand, (2.7F * spalte) + rand};
    int besterAbstand = INT_MAX;
    int beste = groesse;
    // "Only snap if less than last snap unit."
    if (static_cast<float>(groesse) <= einheiten[2]) {
        for (const float e : einheiten) {
            const int test = static_cast<int>(e);
            const int abstand = std::abs(test - groesse);
            if (abstand < besterAbstand) {
                beste = test;
                besterAbstand = abstand;
            }
        }
    }
    return beste;
}

int pixelGroesse(float sf) {
    // auto_dpi = max(Bildschirm-DPI, 96) * native pixel size (Windows 1); U.dpi = auto_dpi * U.ui_scale * (72.0 / 96.0f) als int.
    // Unser sf = dpiScale * uiScale = (DPI / 96) * Oberflaechengroesse, also U.dpi = int(72 * sf).
    const int dpi = static_cast<int>(72.0 * static_cast<double>(sf));
    const int p = std::max(1, dpi / 64);
    return std::max(1, p + 0);   // + U.ui_line_width (Vorgabe 0)
}

int widgetEinheit(float sf) {
    const int dpi = static_cast<int>(72.0 * static_cast<double>(sf));
    const float faktor = static_cast<float>(dpi) / 72.0F;   // U.scale_factor = U.dpi / 72.0f
    return static_cast<int>(std::round(18.0F * faktor)) + (2 * pixelGroesse(sf));
}

Zug ziehen(int ursprung, int delta, int hoechstens, float sf, bool versteckt, float aspekt) {
    const int wu = widgetEinheit(sf);
    // screen_ops.cc 3040: const int snap_size_threshold = (U.widget_unit * 2) / aspect;
    const int schwelle = static_cast<int>(static_cast<float>(wu * 2) / aspekt);
    Zug z{ursprung, versteckt};
    const int ohneRaster = ursprung + delta;   // 3052
    z.groesse = std::clamp(ohneRaster, 0, std::max(hoechstens, 0));   // 3053-3056
    const int test = einrasten(z.groesse, aspekt);   // 3058-3067
    if (std::abs(z.groesse - test) < schwelle && test <= hoechstens) { z.groesse = test; }
    if (static_cast<float>(ohneRaster) < static_cast<float>(wu) / aspekt) {   // 3070: UI_UNIT_X / aspect
        z.groesse = ursprung;
        z.versteckt = true;   // region_scale_toggle_hidden, wenn sie noch nicht versteckt war
    } else if (z.versteckt) {
        z.versteckt = false;   // 3076-3078: wieder zeigen; region_scale_validate_size (2983-3001) begrenzt die Breite
        const float faktor = static_cast<float>(static_cast<int>(72.0 * static_cast<double>(sf))) / 72.0F;
        const auto grenze = static_cast<short>(static_cast<float>(hoechstens) - (static_cast<float>(wu) / faktor));
        if (z.groesse > grenze && grenze > 0) { z.groesse = grenze; }
    }
    return z;
}

std::vector<Gruppe> aufteilen(const std::vector<bool>& trenner, int spalten) {
    std::vector<Gruppe> g;
    int nr = 0;
    if (spalten <= 1) {
        // _layout_generator_single_column: eine Spalte je Gruppe, jedes Werkzeug darunter; ein Trenner beginnt die naechste
        g.emplace_back();
        for (const bool t : trenner) {
            if (t) {
                g.emplace_back();
            } else {
                g.back().push_back(Zeile{nr++});
            }
        }
        return g;
    }
    // _layout_generator_multi_columns(layout, column_count, scale_y), Schritt fuer Schritt wie der Generator
    const int letzte = spalten - 1;   // column_last
    g.push_back(Gruppe{Zeile{}});     // col = layout.column(align=True); row = col.row(align=True)
    int index = 0;                    // column_index
    const auto neueZeile = [&] { g.back().emplace_back(); };
    for (const bool t : trenner) {
        // is_sep = yield row (zurueck mit t)
        if (index == spalten) {
            index = 0;
            neueZeile();
        }
        ++index;
        if (t) {
            if (index != letzte) { g.back().back().push_back(-1); }   // row.label(text="")
            g.push_back(Gruppe{Zeile{}});
            index = 0;
            continue;   // die gelieferte Zeile verwirft draw_cls beim Trenner
        }
        g.back().back().push_back(nr++);   // sub = ui_gen.send(False); sub.operator(...)
    }
    // ui_gen.send(None)
    if (index == letzte) {
        g.back().back().push_back(-1);
    } else {
        if (index == spalten) {
            index = 0;
            neueZeile();
        }
        ++index;
    }
    return g;
}

std::size_t vonVornBis(std::string_view text, float platz, const Breite& breite) {
    // blf_font_width_to_strlen: Zeichen fuer Zeichen; bricht ab, sobald die Summe (ganzzahlig) die Breite erreicht - geliefert wird
    // der Anfang dieses Zeichens
    const int b = ganz(platz);
    std::size_t vor = 0;
    std::size_t i = 0;
    while (i < text.size() && text[i] != '\0') {
        const std::size_t n = naechstes(text, i);
        if (ganz(breite(text.substr(0, n))) >= b) { return vor; }
        vor = n;
        i = n;
    }
    return vor;
}

std::size_t vonHintenAb(std::string_view text, float platz, const Breite& breite) {
    // blf_font_width_to_rstrlen: vom letzten Zeichen nach vorn; die Schleife laeuft nur, solange i > 0
    const int b = ganz(platz);
    std::size_t i = vorheriges(text, text.size());
    bool davor = false;
    std::size_t danach = i;   // i_next
    while (i > 0) {
        if (ganz(breite(text.substr(i))) >= b) { break; }
        davor = true;
        danach = i;
        i = vorheriges(text, i);
    }
    return davor ? danach : i;
}

std::string kuerzen(const std::string& text, float platz, float mindestens, const Breite& breite) {
    if (text.empty()) { return text; }
    const float textBreite = breite(text);
    if (!(platz > 0.0F && textBreite > platz)) { return text; }
    const float punkteBreite = breite(kPunkte);
    const float teil = (platz - punkteBreite) / 2.0F;   // parts_strwidth
    const std::size_t links = vonVornBis(text, teil, breite);
    if (links < 10 || std::min(teil, textBreite - platz) < mindestens) {
        // ui_text_clip_right_ex: so viel von vorn, wie mit "..." passt; passt nicht einmal ein Zeichen, ohne "..."
        std::size_t l = vonVornBis(text, platz - punkteBreite, breite);
        if (l > 0) { return text.substr(0, l) + std::string(kPunkte); }
        l = vonVornBis(text, platz, breite);
        return text.substr(0, l);
    }
    const std::size_t rechts = vonHintenAb(text, teil, breite);
    // (der Fall "kein Speicher fuer die Punkte" von Blender - max_len UI_MAX_DRAW_STR - tritt bei std::string nicht auf)
    return text.substr(0, links) + std::string(kPunkte) + text.substr(rechts);
}

}  // namespace bhed::modell::leiste
