// vorschau.h - Menue-Editor M1 Punkt 2: ein Menue zeichnen wie die Engine.
//
// Portiert aus OpenJK: codemp/ui/ui_shared.c (Menu_Paint, Item_Paint,
// Window_Paint, Item_SetTextExtents, ToWindowCoords, Item_TextColor,
// Item_Text_Paint, Item_Text_Wrapped_Paint, Item_Text_AutoWrapped_Paint,
// Item_TextField_Paint, Item_YesNo_Paint, Item_Multi_Paint,
// Item_Multi_Setting, Item_Slider_Paint, Item_Slider_ThumbPosition,
// Item_ListBox_Paint, Item_EnableShowViaCvar), codemp/ui/ui_main.c
// (Text_Paint, Text_Width, Text_Height, MenuFontToHandle) und
// code/rd-common/tr_font.cpp (dfontdat_t, CFontInfo, RE_Font_StrLenPixels,
// RE_Font_HeightPixels, RE_Font_DrawString).
//
//   Copyright (C) 1999 - 2005, Id Software, Inc.
//   Copyright (C) 2000 - 2013, Raven Software, Inc.
//   Copyright (C) 2001 - 2013, Activision, Inc.
//   Copyright (C) 2013 - 2015, OpenJK contributors
//
//   OpenJK is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License version 2 as published by the
//   Free Software Foundation. This program is distributed in the hope that it
//   will be useful, but WITHOUT ANY WARRANTY; without even the implied
//   warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
//   GNU General Public License for more details (LICENSE).
//
// Das Ergebnis ist eine Liste von Zeichenbefehlen im virtuellen Bildschirm
// 640x480 (wie RE_StretchPic/RE_SetColor sie bekaemen). Die Oberflaeche
// bildet sie auf ihr Fenster ab (gestreckt wie das Original oder 4:3 mit
// Balken) und laedt die Shader aus den Spieldaten.
#ifndef BHED_MENUE_VORSCHAU_H
#define BHED_MENUE_VORSCHAU_H

#include "bhed/menue/kodierung.h"
#include "bhed/menue/menue.h"
#include "bhed/menue/ownerdraw.h"

#include <functional>
#include <string>
#include <vector>

namespace bhed::menue {

inline constexpr float kSchirmBreite = 640.0F;   // SCREEN_WIDTH
inline constexpr float kSchirmHoehe = 480.0F;    // SCREEN_HEIGHT
inline constexpr float kScrollbar = 16.0F;       // SCROLLBAR_SIZE
inline constexpr const char* kDefaultShader = "*default";   // M5: tr.defaultShader (Griff 0)
inline constexpr int kUiAllmapsSelection = 236;   // code/ui/menudef.h UI_ALLMAPS_SELECTION (Spielstand-Vorschau)
inline constexpr int kUiKeybindStatus = 250;      // UI_KEYBINDSTATUS
inline constexpr float kSliderHoehe = 16.0F;          // SLIDER_HEIGHT (alle Fassungen)
inline constexpr float kSliderDaumenBreite = 12.0F;   // SLIDER_THUMB_WIDTH (alle Fassungen)
// M7: SLIDER_WIDTH und Item_Slider_Paint je Fassung (im Spiel fotografiert): JA/JK2 SP (code/ui) 128 breit,
// Leiste und Daumen bei y + 2, Daumen 16 hoch; Movie Duels SP 96 breit, sonst wie SP; MP (codemp/ui,
// jk2mp, Movie Duels MP) 96 breit, Leiste bei y, Daumen bei y - 2 und 20 hoch.
struct SliderMasse {
    float breite = 96.0F, leisteY = 0.0F, daumenY = -2.0F, daumenHoehe = 20.0F;
};
[[nodiscard]] SliderMasse sliderMasse(Dialekt d, Spiel s);

// glyphInfo_t / dfontdat_t (tr_font.h)
struct Glyph {
    short width = 0, height = 0, horizAdvance = 0, horizOffset = 0;
    int baseline = 0;
    float s = 0, t = 0, s2 = 0, t2 = 0;
};
struct Schrift {
    std::string name;     // "ergoec"
    std::string shader;   // "fonts/ergoec"
    Glyph glyph[256];
    short pointSize = 0, height = 0, ascender = 0, descender = 0;
    bool ok = false;
};
// CFontInfo::CFontInfo: die Datei muss genau sizeof(dfontdat_t) = 7180 Bytes haben.
[[nodiscard]] bool ladeFontdat(const std::string& name, const std::string& daten, Schrift& out);
// M7: Jedi Outcast rechnet Farbcodes anders als Jedi Academy und Movie Duels (jk2sp.exe und jk2mp.exe
// im Spiel fotografiert, SP\m7\caret): Nein = JA/MD, Sp = jk2sp.exe (JK2_MODE), Mp = jk2mp.exe.
enum class Jk2Schrift { Nein, Sp, Mp };
// RE_Font_StrLenPixels (JA): ^0-^9 zaehlen nicht, Zeilenumbruch beginnt neu, ceilf.
// M3: Zeichen wie AnyLanguage_ReadCharFromString in der Kodierung der Sprache; asiatische
// Glyphen nur, wenn die Seiten da sind (AsianGlyphsAvailable), Codes > 255 mit 0.75.
// M7: jk2 Sp - jedes Zeichen zaehlt, auch ^ und die Ziffer (JK2_MODE); Mp - von ^ und Ziffer zaehlt
// die Ziffer, ^ mit anderem Zeichen zaehlt beide.
[[nodiscard]] int schriftBreite(const Schrift& f, const std::string& text, float scale, Kodierung k = Kodierung::Latin1,
                                bool asienGlyphen = false, Jk2Schrift jk2 = Jk2Schrift::Nein);
// RE_Font_HeightPixels: mPointSize * scale.
// rc608 Teil 13: jk2sp.exe rechnet mit mbRoundCalcs (Round je Zeichen in StrLenPixels und DrawString, Round in
// HeightPixels) - OpenJK hat es abgeschaltet ("false /*!!strstr(fontName,"ergo")*/"). Messgrund: Datapad im Spiel
// fotografiert (ocr_a 0.7): Zeilenabstand 19 statt 18 virtuelle Punkte, Zeilenbreite 491 statt 496.
[[nodiscard]] int schriftHoehe(const Schrift& f, float scale, Jk2Schrift jk2 = Jk2Schrift::Nein);

enum class PrimArt {
    Fuellen,      // DC->fillRect
    Bild,         // DC->drawHandlePic / RE_StretchPic (shader, s/t)
    Platzhalter,  // ownerdraw, Feeder ohne Spiel: Rahmen mit Beschriftung
    Modell,       // ITEM_TYPE_MODEL: die 3D-Vorschau zeichnet die Oberflaeche
    Kino,         // WINDOW_STYLE_CINEMATIC (RoQ)
    Beispiel,     // M7: Hinweis "Beispielwerte" ueber einem ownerdraw (nur die Oberflaeche, nicht im Spiel)
};

struct Prim {
    PrimArt art = PrimArt::Fuellen;
    float x = 0, y = 0, w = 0, h = 0;
    float s0 = 0, t0 = 0, s1 = 1, t1 = 1;
    Farbe farbe{1, 1, 1, 1};
    std::string shader;   // Bild/Kino: Shadername; Platzhalter: Beschriftung
    int item = -1;        // Index im Menue (-1 = das Menue selbst)
};

// Eine Zeile einer Listbox: DC->feederItemText je Spalte, DC->feederItemImage
// und die optionalen Bilder je Spalte (SP optionalImage, MP optionalImage1).
// RE_Font_DrawString: je Zeichen ein Bild (PrimArt::Bild, Shader der Schrift
// oder der asiatischen Glyphe) im virtuellen Bildschirm, ab (ox, oy) oben
// links. ^0-^9 wechseln die Farbe (Deckung bleibt), ausser imSchatten
// (gbInShadow); ein ^ ohne Ziffer wird gezeichnet ("purposely falls thrugh"),
// in Jedi Outcast (jk2Modus) nicht: dort ist jedes Zeichen nach ^ eine Farbe,
// ColorIndex(c) = (c - '0') & 7 (jk2sp.exe und jk2mp.exe im Spiel fotografiert,
// SP\m7\caret); maxPixel -1 = ohne Grenze.
// Kodierung/asienGlyphen wie schriftBreite (M3). Auch fuer die Untertitel der
// Vorschau (bhed/untertitel.h).
void schriftZeichnen(const Schrift& f, int ox, int oy, const std::string& text, Farbe farbe, int maxPixel, float scale,
                     bool imSchatten, std::vector<Prim>& out, Kodierung k = Kodierung::Latin1, bool asienGlyphen = false,
                     Jk2Schrift jk2 = Jk2Schrift::Nein);

struct FeederEintrag {
    std::vector<std::string> spalten;
    std::string bild;
    std::vector<std::string> spaltenBild;
};

// Laufzeitstand eines Items (die Skripte aendern ihn: show/hide/setfocus ...).
struct ItemZustand {
    int flags = 0;        // windowDef_t.flags
    bool gueltig = false; // false = die gelesenen Flags nehmen
    int startPos = 0;     // M4: textScrollDef_t.startPos (erste gezeigte Zeile); MD9OD: auch listBoxDef_t.startPos
    // MD9OD: item->disabled / disabledHidden (Script "disable", Item_ApplyHacks, uiScripts von Movie Duels)
    bool disabled = false, disabledHidden = false;
    int cursorPos = 0;    // MD9OD: item->cursorPos - die gewaehlte Zeile einer Listbox
    int listCursor = 0;   // MD9OD: listBoxDef_t.cursorPos - die Zeile unter dem Zeiger (Item_ListBox_MouseEnter)
};
// MD9OD: der Zustand eines Items, wie die Engine es nach dem Lesen hat (Flags, disabled aus Item_ApplyHacks)
[[nodiscard]] ItemZustand zustandAus(const Item& it);

// rc608 Punkt 5: eine vom Spiel gezeichnete Textzeile, fuer das Schreiben an Ort und Stelle (Cursor und Auswahl)
struct TextLauf {
    float x = 0, y = 0, scale = 1;
    const Schrift* schrift = nullptr;
    std::string text;
};

struct Umgebung {
    float rahmenX = 1.0F, rahmenY = 1.0F;   // uiInfo.uiDC.xscale, yscale: Aufloesung des Spiels / 640 x 480 (Dicke der Rahmen)
    const Texte* texte = nullptr;
    // DC->getCVarString; "" wenn unbekannt
    std::function<std::string(const std::string&)> cvar;
    // Schrift zu item->font (SP) bzw. iMenuFont (MP), schon nach Dialekt
    // aufgeloest; nullptr = keine Schrift (dann zeichnet die Engine nichts).
    std::function<const Schrift*(int font)> schrift;
    // DC->ownerDrawVisible; ohne: sichtbar
    std::function<bool(int flags)> ownerDrawSichtbar;
    // Feeder: die Zeilen einer Listbox (DC->feederCount/feederItemText/feederItemImage);
    // ohne: beschrifteter Platzhalter
    std::function<std::vector<FeederEintrag>(float feeder)> feeder;
    // M7: 0 = Liste ohne Darstellung (Platzhalter), 1 = wie im Spiel, 2 = Beispielwerte (FeederDaten::art); ohne: 1
    std::function<int(float feeder)> feederArt;
    // M7: BindingFromName(befehl) fuer ITEM_TYPE_BIND (tasten.h); ohne: "???"
    std::function<std::string(const std::string& befehl)> bindung;
    // M7: DC->ownerDrawItem (ownerdraw.h); ohne: Platzhalter
    std::function<OdErgebnis(const OdAufruf&)> ownerDraw;
    // rc610 F46 B6-3: DC->ownerDrawWidth (UI_OwnerDrawWidth, ownerdraw.h) fuer Item_SetTextExtents; ohne: 0
    std::function<int(int ownerDraw, float scale)> ownerDrawBreite;
    // M7: Schrift beim Namen (cgame zeichnet mit cgs.media.qhFont* statt item->font); ohne: keine
    std::function<const Schrift*(const std::string& name)> schriftNamens;
    // M5: laedt der Renderer dieses Bild/diesen Shader? (RE_RegisterShaderNoMip: fehlt es, kommt
    // Griff 0 = "<default>"-Kasten zurueck; ohne: alles da)
    std::function<bool(const std::string& shader)> bildDa;
    // rc608 Punkt 5: die Textzeilen dieses Items aufzeichnen, und ab welcher Zeile ein Textscroll zeigt
    std::vector<TextLauf>* textLaeufe = nullptr;
    int textLaeufeItem = -1;
    int textLaeufeStart = 0;
    int listCursor = 0;                   // item->cursorPos
    int zeitMs = 0;                       // DC->realTime
    std::vector<ItemZustand> zustand;     // je Item (leer = gelesene Flags)
    bool erzwingen = true;                // forcePaint: auch unsichtbare Menues
    bool alleItems = false;               // Editor: auch unsichtbare Items (gedimmt)
    Dialekt dialekt = Dialekt::MP;
    // M3: se_language der Vorschau (tr_font GetLanguageEnum) und ob die asiatischen
    // Glyphenseiten im Spiel liegen (fonts/<kor|tai|jap|chi>_*_1024_0)
    Kodierung kodierung = Kodierung::Latin1;
    bool asienGlyphen = false;
    Jk2Schrift jk2 = Jk2Schrift::Nein;   // M7: Jedi Outcast (Farbcodes in Breite und Zeichnen)
};

// Menu_Paint fuer ein Menue der Datei.
void zeichneMenu(const Datei& d, int menu, const Umgebung& u, std::vector<Prim>& out);
// M7: Zeichenbefehle (cgame-Text, Bilder) mit Schrift und Farbcodes der Vorschau, Item -1
void zeichneTeile(const std::vector<OdTeil>& teile, const Umgebung& u, std::vector<Prim>& out);

// M4: ITEM_TYPE_TEXTSCROLL. Der Text, wie Item_TextScroll_Paint ihn nimmt (cvar ersetzt text,
// "@" = SE_GetString), umgebrochen wie Item_TextScroll_BuildLines (Breite rect.w - 16 - 10,
// Umbruch nach Leer- und Satzzeichen, AnyLanguage_ReadCharFromString). da[i] = false: NULL-Zeile.
inline constexpr std::size_t kMaxTextScrollZeilen = 256;   // MAX_TEXTSCROLL_LINES
struct TextScrollZeilen {
    std::vector<std::string> zeilen;
    std::vector<bool> da;
};
[[nodiscard]] std::string textScrollText(const Item& it, const Umgebung& u);
[[nodiscard]] TextScrollZeilen textScrollZeilen(const Item& it, const Umgebung& u);
// M7: eine Zeile wie Item_TextScroll_BuildLines bzw. CG_DisplayBoxedText (Zeichen wie
// AnyLanguage_ReadCharFromString, Umbruch hinter dem letzten Leer-/Satzzeichen, sobald die Breite
// boxBreite erreicht); pos wird weitergesetzt. umbruch = false: der Text endete vorher.
struct UmbruchZeile {
    std::string text;
    bool umbruch = false;
};
[[nodiscard]] UmbruchZeile naechsteZeile(const std::string& text, std::size_t& pos, int boxBreite,
                                         const std::function<int(const std::string&)>& breite, Kodierung k);
[[nodiscard]] int textScrollMaxScroll(const Item& it, int zeilen);          // Item_TextScroll_MaxScroll
// MD9OD: die Listbox wie die Engine sie fuehrt. Item_ListBox_MaxScroll und Item_ListBox_ThumbPosition (OpenJK
// code/ui/ui_shared.cpp:8902-8968, codemp/ui/ui_shared.c:2584-2640; Movie Duels md9 codemp/ui/ui_shared.c:2747-2804 mit dem
// Raster der Figurenwahl), dazu endPos und drawPadding, wie Item_ListBox_Paint sie beim Zeichnen hinterlaesst
// (Item_ListBox_MouseEnter rechnet damit).
struct ListenMass {
    int startPos = 0;      // nach der Klemme von Item_ListBox_Paint
    int endPos = 0;
    float drawPadding = 0;
};
[[nodiscard]] bool mdRaster(const Item& it, Spiel spiel);   // FEEDER_MD_MODELS / FEEDER_MD_VARIANTS unter Movie Duels
[[nodiscard]] int listenMaxScroll(const Item& it, int flags, int anzahl, Spiel spiel);
[[nodiscard]] int listenDaumen(const Item& it, int flags, int anzahl, int startPos, Spiel spiel);
[[nodiscard]] ListenMass listenMass(const Item& it, int flags, int anzahl, int startPos, Dialekt d, Spiel spiel);
[[nodiscard]] float textScrollDaumen(const Item& it, int zeilen, int startPos);   // Item_TextScroll_ThumbPosition

// Item_EnableShowViaCvar
[[nodiscard]] bool itemZeigtUeberCvar(const Item& it, int flag, const Umgebung& u);
// Ist das Item gerade sichtbar (Item_Paint: ownerDrawFlags, cvarTest, WINDOW_VISIBLE)?
[[nodiscard]] bool itemSichtbar(const Item& it, int flags, const Umgebung& u);

// rc608 Teil 3a: RE_Font_DrawString: um so viel unter textaligny liegen die Oberkante der grossen Buchstaben und die Grundlinie
struct TextMass {
    float oben = 0, unten = 0;
};
[[nodiscard]] TextMass textMasse(const Item& it, const Umgebung& u);

// Item_SetTextExtents: textRect (x, y, w, h) im Bildschirm fuer text.
[[nodiscard]] Rechteck textRechteck(const Item& it, const std::string& text, const Umgebung& u, Spiel spiel = Spiel::JA);

// Welche Schrift hinter einer Nummer steckt (Namen aus assetGlobalDef und
// den menuDef-Schriften der Datei), Index = item->font bzw. iMenuFont:
//   MP: MenuFontToHandle - 1 smallFont, 2 font, 3 bigFont, 4 small2Font, sonst font.
//   SP: wie UI_RegisterFont/RE_RegisterFont anmelden (fehlende Schrift belegt
//       einen Griff, dann "ergoec"); 0 = qhMediumFont. OpenJK (JA, JK2):
//       Nummer n = registeredFonts[n-1] (UI_MenuFontToReal); Movie Duels:
//       Nummer = Renderer-Griff. "" = zeichnet nichts.
// gibt: gibt es fonts/<name>.fontdat? (leer = alle vorhanden, keine _sharp-Varianten)
using GibtSchrift = std::function<bool(const std::string& name)>;
[[nodiscard]] std::vector<std::string> schriftNamen(const Datei& assets, Dialekt d, Spiel spiel = Spiel::JA,
                                                    const GibtSchrift& gibt = {});
// Dasselbe ueber alle Dateien eines Menuesatzes in Ladereihenfolge (UI_LoadMenus).
[[nodiscard]] std::vector<std::string> schriftNamen(const std::vector<const Datei*>& satz, Dialekt d, Spiel spiel,
                                                    const GibtSchrift& gibt);

// Item_Multi_Setting: der Text einer Mehrfachwahl zum Cvar-Wert (mit cvarStrList feeder
// wie ItemParse_cvarStrList: FEEDER_PLAYER_SPECIES -> "@MENUS_<NAME>").
[[nodiscard]] std::string multiText(const Item& it, const Umgebung& u);

// Was die Engine beim Start selbst an Cvars anlegt, die Menues lesen (SP: ui_char_*
// aus g_char_* von UI_Init) - fuer die Vorschau, solange niemand sie setzt. "" = keine.
[[nodiscard]] std::string spielCvarVorgabe(Dialekt d, Spiel s, const std::string& name);
// rc608 Teil 3a: die Namen dieser Tabellen, fuer die Vorschlaege in Events
[[nodiscard]] std::vector<std::string> spielCvarNamen(Dialekt d, Spiel s);

// Abbildung des virtuellen Bildschirms auf ein Fenster.
enum class Seitenverhaeltnis {
    Strecken,     // wie das Original: 640x480 auf das ganze Fenster
    Balken,       // 4:3 in der Mitte, Balken links/rechts bzw. oben/unten
};
struct Abbildung {
    float sx = 1, sy = 1, ox = 0, oy = 0;
    [[nodiscard]] float x(float v) const { return ox + v * sx; }
    [[nodiscard]] float y(float v) const { return oy + v * sy; }
};
[[nodiscard]] Abbildung abbildung(float breite, float hoehe, Seitenverhaeltnis s);

}  // namespace bhed::menue

#endif  // BHED_MENUE_VORSCHAU_H
