// bildtext.h - der Text, den ImGui in ein fertiges Bild gezeichnet hat, aus den Zeichenlisten zurueckgelesen (REST613)
//
// Herkunft: eigener Code; das Format der Glyphen-Vierecke nach Dear ImGui 1.92.9b (imgui_draw.cpp ImFont::RenderText: je Glyphe vier
// Ecken in der Reihenfolge links oben, rechts oben, rechts unten, links unten mit den UV des Glyphen U0/V0 bis U1/V1).
//
// Wozu: Die Handbuchbilder duerfen keinen Pfad des Testlaufs zeigen (Arbeitsbereich Y:, Laufordner, Benutzerordner). Bis REST613
// pruefte das nur, wer fuer ein Bild ausdruecklich hb::keinLaufpfad mit dem Pfad aufrief, den er im Bild vermutete - die Bilder
// h_mb7_* (Stufe 7, vor dieser Pruefung entstanden) zeigten im Feld "Output folder" den Laufordner, und niemand fragte. Jetzt liest
// das Foto selbst, was im Bild steht: jedes Viereck der Zeichenlisten, dessen vier UV genau die eines Glyphen des Schriftatlas sind,
// ist dieser Buchstabe. Ganz verdeckte Glyphen zeichnet ImGui nicht; angeschnittene (Rand eines Felds) haben andere UV und fehlen.
#ifndef BHED_GUI_BILDTEXT_H
#define BHED_GUI_BILDTEXT_H

#include <string>
#include <vector>

namespace bildtext {

// Eine gezeichnete Glyphe: Zeichen, Rechteck in Bildschirmpunkten (wie ImGui), Schriftgroesse, dazu Versatz X0 und Vorschub des
// Glyphen (fuer die Luecke zum naechsten), und ob mit ihr eine neue Zeichenliste beginnt.
struct Zeichen {
    unsigned int code = 0;
    float x0 = 0.0F;
    float y0 = 0.0F;
    float x1 = 0.0F;
    float y1 = 0.0F;
    float groesse = 0.0F;
    float versatz = 0.0F;
    float vorschub = 0.0F;
    bool neueListe = false;
};

// Alle Glyphen der Zeichenlisten aller Ansichtsfenster (ImGui::GetPlatformIO().Viewports, DrawData) in Zeichenreihenfolge.
// Gueltig zwischen ImGui::Render() und dem naechsten NewFrame() (die Zeichenlisten des fertigen Bilds).
// OFFEN613: nurHaupt - nur die des Hauptfensters. Ein Foto ohne die eigenen Fenster (render::fotoAnfordern) zeigt nur das
// Hauptfenster; die Glyphen eines eigenen Fensters (Multi-Viewport) gehoeren nicht zu seinem Text.
[[nodiscard]] std::vector<Zeichen> lesen(bool nurHaupt = false);

// Der Text der Glyphen, deren Mitte im Rechteck x0,y0 - x1,y1 liegt, als UTF-8 (das Rechteck eines Bildausschnitts). Eine neue Zeile
// beginnt, wo die naechste Glyphe nicht rechts daneben in derselben Zeile steht; eine Luecke wird ein Leerzeichen.
[[nodiscard]] std::string text(const std::vector<Zeichen>& z, float x0, float y0, float x1, float y1);

}  // namespace bildtext

#endif  // BHED_GUI_BILDTEXT_H
