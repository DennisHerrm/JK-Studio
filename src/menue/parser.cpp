// parser.cpp - Menue-Editor M1: menuDef/itemDef/assetGlobalDef lesen wie die
// Engine, ins Modell mit Quelltext-Spannen.
//
// Portiert aus OpenJK: codemp/ui/ui_shared.c (PC_Float_Parse, PC_Int_Parse,
// PC_Rect_Parse, PC_String_Parse, PC_Script_Parse, itemParseKeywords,
// menuParseKeywords, Item_Parse, Menu_Parse, Menu_New, Menu_PostParse,
// Menu_UpdatePosition, Item_SetScreenCoords, Item_ValidateTypeData),
// codemp/ui/ui_main.c (UI_ParseMenu, Load_Menu, UI_LoadMenus, Asset_Parse),
// code/ui/ui_shared.cpp und code/ui/ui_main.cpp (dieselben Funktionen der
// SP-Fassung mit COM_ParseExt, den Namenstabellen types[]/styles[]/
// alignment[]/itemFlags[] und PC_ParseWarning) sowie aus Movie Duels
// code/ui/ui_shared.cpp (cvarInt, cvarRotateScale, exec, ownerdrawID) und Movie Duels
// codemp/ui/ui_shared.c (itemParseKeywords, ItemParse_cvarInt, ItemParse_cvar, PC_Script_Parse,
// Item_ValidateTypeData mit ITEM_TYPE_MODEL_ITEM).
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
#include "bhed/menue/menue.h"
#include "bhed/menue/profil.h"

#include "lexer.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

namespace bhed::menue {

using intern::ComLeser;
using intern::PcQuelle;

namespace {

bool gleichOhneFall(const std::string& a, const char* b) noexcept {
    const std::size_t n = std::strlen(b);
    if (a.size() != n) { return false; }
    for (std::size_t i = 0; i < n; ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

// --- Die Argumentarten der Schluesselwoerter --------------------------------
enum class Art {
    Str,          // PC_String_Parse / PC_ParseStringMem
    Tok,          // trap->PC_ReadToken / PC_ParseString (background, focusSound ...)
    Int,
    Float,
    Rect,
    Color,
    Vec3,
    Script,
    Keine,        // decoration, wrapped ...
    Name,         // SP: type/style/textalign/descAlignment als Name
    Flag,         // flag WINDOW_INACTIVE
    CvarFloat,    // cvar def min max
    CvarInt,      // MD MP ItemParse_cvarInt: cvar, dann drei PC_Int_Parse ohne Pruefung
    CvarRotate,   // MD: cvar range
    CvarStrList,
    CvarFloatList,
    Columns,
    ColorRange,
    ImmerFalsch,  // MD ItemParse_ownerdrawID: return qfalse
};

enum Bit : unsigned {
    kSP = 1U,      // in code/ui (JA SP, JK2 SP)
    kMP = 2U,      // in codemp/ui
    kMD = 4U,      // nur Movie Duels (SP)
    kTD = 8U,      // braucht typeData (Item_ValidateTypeData, sonst qfalse)
    kMDMP = 16U,   // Movie Duels MP zusaetzlich (md9 codemp/ui/ui_shared.c itemParseKeywords :9617 ff.)
};

struct Schluessel {
    const char* name;
    Art sp;       // Art in der SP-Fassung
    Art mp;       // Art in der MP-Fassung
    unsigned bits;
};

constexpr unsigned kBeide = kSP | kMP;

// itemParseKeywords - Reihenfolge wie in code/ui/ui_shared.cpp; MP-only und
// MD-only am Ende ihrer Gruppe.
const Schluessel kItem[] = {
    {"accept", Art::Script, Art::Script, kSP},
    {"selectNext", Art::Script, Art::Script, kSP},
    {"selectPrev", Art::Script, Art::Script, kSP},
    {"action", Art::Script, Art::Script, kBeide},
    {"addColorRange", Art::ColorRange, Art::ColorRange, kBeide},
    {"align", Art::Int, Art::Int, kBeide},
    {"appearance_slot", Art::Int, Art::Int, kBeide},
    {"asset_model", Art::Tok, Art::Tok, kBeide | kTD},
    {"asset_shader", Art::Tok, Art::Tok, kBeide},
    {"isCharacter", Art::Int, Art::Int, kBeide},
    {"isSaber", Art::Int, Art::Int, kBeide},
    {"isSaber2", Art::Int, Art::Int, kBeide},
    {"autowrapped", Art::Keine, Art::Keine, kBeide},
    {"backcolor", Art::Color, Art::Color, kBeide},
    {"background", Art::Tok, Art::Tok, kBeide},
    {"border", Art::Int, Art::Int, kBeide},
    {"bordercolor", Art::Color, Art::Color, kBeide},
    {"bordersize", Art::Float, Art::Float, kBeide},
    {"cinematic", Art::Str, Art::Str, kBeide},
    {"columns", Art::Columns, Art::Columns, kBeide | kTD},
    {"cvar", Art::Str, Art::Str, kBeide},
    {"cvarFloat", Art::CvarFloat, Art::CvarFloat, kBeide | kTD},
    {"cvarInt", Art::CvarFloat, Art::CvarInt, kMD | kMDMP | kTD},
    {"cvarRotateScale", Art::CvarRotate, Art::CvarRotate, kMD | kMDMP | kTD},
    {"cvarFloatList", Art::CvarFloatList, Art::CvarFloatList, kBeide | kTD},
    {"cvarSubString", Art::Keine, Art::Keine, kSP | kMDMP},
    {"cvarStrList", Art::CvarStrList, Art::CvarStrList, kBeide | kTD},
    {"cvarTest", Art::Str, Art::Str, kBeide},
    {"decoration", Art::Keine, Art::Keine, kBeide},
    {"desctext", Art::Str, Art::Str, kBeide},
    {"disableCvar", Art::Script, Art::Script, kBeide},
    {"doubleclick", Art::Script, Art::Script, kBeide | kTD},
    {"elementheight", Art::Float, Art::Float, kBeide | kTD},
    {"elementtype", Art::Int, Art::Int, kBeide | kTD},
    {"elementwidth", Art::Float, Art::Float, kBeide | kTD},
    {"enableCvar", Art::Script, Art::Script, kBeide},
    {"exec", Art::Script, Art::Script, kMD},
    {"feeder", Art::Float, Art::Float, kBeide},
    {"flag", Art::Flag, Art::Flag, kBeide},
    {"focusSound", Art::Tok, Art::Tok, kBeide},
    {"font", Art::Int, Art::Int, kBeide},
    {"forecolor", Art::Color, Art::Color, kBeide},
    {"group", Art::Str, Art::Str, kBeide},
    {"hideCvar", Art::Script, Art::Script, kBeide},
    {"horizontalscroll", Art::Keine, Art::Keine, kBeide},
    {"leaveFocus", Art::Script, Art::Script, kBeide},
    {"maxChars", Art::Int, Art::Int, kBeide | kTD},
    {"maxPaintChars", Art::Int, Art::Int, kBeide | kTD},
    {"model_angle", Art::Int, Art::Int, kBeide | kTD},
    {"model_fovx", Art::Float, Art::Float, kBeide | kTD},
    {"model_fovy", Art::Float, Art::Float, kBeide | kTD},
    {"model_origin", Art::Vec3, Art::Vec3, kBeide | kTD},
    {"model_rotation", Art::Int, Art::Int, kBeide | kTD},
    {"model_g2mins", Art::Vec3, Art::Vec3, kBeide | kTD},
    {"model_g2maxs", Art::Vec3, Art::Vec3, kBeide | kTD},
    {"model_g2scale", Art::Vec3, Art::Vec3, kMP | kTD},
    {"model_g2skin", Art::Tok, Art::Tok, kBeide | kTD},
    {"model_g2anim", Art::Tok, Art::Tok, kBeide | kTD},
    {"mouseEnter", Art::Script, Art::Script, kBeide},
    {"mouseEnterText", Art::Script, Art::Script, kBeide},
    {"mouseExit", Art::Script, Art::Script, kBeide},
    {"mouseExitText", Art::Script, Art::Script, kBeide},
    {"name", Art::Str, Art::Str, kBeide},
    {"notselectable", Art::Keine, Art::Keine, kBeide},
    {"scrollhidden", Art::Keine, Art::Keine, kBeide},
    {"onFocus", Art::Script, Art::Script, kBeide},
    {"outlinecolor", Art::Color, Art::Color, kBeide},
    {"ownerdraw", Art::Int, Art::Int, kBeide},
    {"ownerdrawFlag", Art::Int, Art::Int, kBeide},
    {"ownerdrawID", Art::ImmerFalsch, Art::ImmerFalsch, kMD},
    {"rect", Art::Rect, Art::Rect, kBeide},
    {"rectcvar", Art::Tok, Art::Tok, kMP},
    {"showCvar", Art::Script, Art::Script, kBeide},
    {"special", Art::Float, Art::Float, kBeide},
    {"style", Art::Name, Art::Int, kBeide},
    {"text", Art::Str, Art::Str, kBeide},
    {"text2", Art::Str, Art::Str, kBeide},
    {"text2alignx", Art::Float, Art::Float, kBeide},
    {"text2aligny", Art::Float, Art::Float, kBeide},
    {"textalign", Art::Name, Art::Int, kBeide},
    {"textalignx", Art::Float, Art::Float, kBeide},
    {"textaligny", Art::Float, Art::Float, kBeide},
    {"textscale", Art::Float, Art::Float, kBeide},
    {"textstyle", Art::Int, Art::Int, kBeide},
    {"type", Art::Name, Art::Int, kBeide},
    {"visible", Art::Int, Art::Int, kBeide},
    {"wrapped", Art::Keine, Art::Keine, kBeide},
    {"invertyesno", Art::Int, Art::Int, kBeide},
    {"xoffset", Art::Int, Art::Int, kSP},   // MP: "xoffset\t\t" - passt nie (Tabs im Namen)
    {"lineHeight", Art::Int, Art::Int, kBeide | kTD},
    {"maxLineChars", Art::Int, Art::Int, kMP | kTD},
};

// menuParseKeywords
const Schluessel kMenu[] = {
    {"appearanceIncrement", Art::Float, Art::Float, kBeide},
    {"backcolor", Art::Color, Art::Color, kBeide},
    {"background", Art::Tok, Art::Tok, kBeide},
    {"border", Art::Int, Art::Int, kBeide},
    {"bordercolor", Art::Color, Art::Color, kBeide},
    {"borderSize", Art::Float, Art::Float, kBeide},
    {"cinematic", Art::Str, Art::Str, kBeide},
    {"descAlignment", Art::Name, Art::Int, kBeide},
    {"descTextStyle", Art::Int, Art::Int, kSP},
    {"desccolor", Art::Color, Art::Color, kBeide},
    {"descX", Art::Int, Art::Int, kBeide},
    {"descY", Art::Int, Art::Int, kBeide},
    {"descScale", Art::Float, Art::Float, kBeide},
    {"disablecolor", Art::Color, Art::Color, kBeide},
    {"fadeClamp", Art::Float, Art::Float, kBeide},
    {"fadeCycle", Art::Int, Art::Int, kBeide},
    {"fadeAmount", Art::Float, Art::Float, kBeide},
    {"focuscolor", Art::Color, Art::Color, kBeide},
    {"font", Art::Str, Art::Str, kBeide},
    {"forecolor", Art::Color, Art::Color, kBeide},
    {"fullscreen", Art::Int, Art::Int, kBeide},
    {"itemDef", Art::Keine, Art::Keine, kBeide},
    {"name", Art::Str, Art::Str, kBeide},
    {"onClose", Art::Script, Art::Script, kBeide},
    {"onAccept", Art::Script, Art::Script, kBeide},
    {"onESC", Art::Script, Art::Script, kBeide},
    {"onOpen", Art::Script, Art::Script, kBeide},
    {"outlinecolor", Art::Color, Art::Color, kBeide},
    {"outOfBoundsClick", Art::Keine, Art::Keine, kBeide},
    {"ownerdraw", Art::Int, Art::Int, kBeide},
    {"ownerdrawFlag", Art::Int, Art::Int, kBeide},
    {"ownerdrawID", Art::ImmerFalsch, Art::ImmerFalsch, kMD},   // MD MenuParse_ownerdrawID: Rumpf auskommentiert, return qfalse
    {"popup", Art::Keine, Art::Keine, kBeide},
    {"rect", Art::Rect, Art::Rect, kBeide},
    {"soundLoop", Art::Str, Art::Str, kBeide},
    {"style", Art::Name, Art::Int, kBeide},
    {"visible", Art::Int, Art::Int, kBeide},
    {"ignoreescape", Art::Int, Art::Int, kSP},
};

// Jedi Outcast SP (jk2sp.exe 1.04, Steam): diese Woerter der JA-Tabellen fehlen im Programm ganz
// (Namen der Tabellen im Programm gelesen; OpenJKs JK2_MODE nimmt die JA-Tabellen)
bool nichtInJk2Sp(const char* n) noexcept {
    static const char* const fehlt[] = {"accept",       "selectNext",   "selectPrev",   "isCharacter",  "isSaber",     "isSaber2",
                                        "cvarSubString", "model_g2mins", "model_g2maxs", "model_g2skin", "model_g2anim", "scrollhidden",
                                        "invertyesno",  "xoffset",      "lineHeight",   "descTextStyle", "onAccept",    "ignoreescape"};
    for (const char* f : fehlt) {
        if (std::strcmp(f, n) == 0) { return true; }
    }
    return false;
}

bool gilt(const Schluessel& k, Dialekt d, Spiel s) noexcept {
    // Movie Duels MP: eigene Tabelle (md9 codemp/ui/ui_shared.c itemParseKeywords/menuParseKeywords) -
    // die von OpenJK MP plus cvarInt, cvarRotateScale und cvarSubString; ohne exec und ownerdrawID.
    if (d == Dialekt::MP) { return (k.bits & kMP) != 0 || ((k.bits & kMDMP) != 0 && s == Spiel::MD); }
    if (s == Spiel::JK2 && nichtInJk2Sp(k.name)) { return false; }
    if ((k.bits & kSP) != 0) { return true; }
    return (k.bits & kMD) != 0 && s == Spiel::MD;
}

template <std::size_t N>
const Schluessel* sucheIn(const Schluessel (&tab)[N], const std::string& wort, Dialekt d, Spiel s) {
    for (const Schluessel& k : tab) {
        if (gilt(k, d, s) && gleichOhneFall(wort, k.name)) { return &k; }
    }
    return nullptr;
}

// SP-Namenstabellen (code/ui/ui_shared.cpp)
const char* const kStyles[] = {"WINDOW_STYLE_EMPTY",  "WINDOW_STYLE_FILLED",   "WINDOW_STYLE_GRADIENT",
                               "WINDOW_STYLE_SHADER", "WINDOW_STYLE_TEAMCOLOR", "WINDOW_STYLE_CINEMATIC"};
const char* const kTypes[] = {"ITEM_TYPE_TEXT",     "ITEM_TYPE_BUTTON",   "ITEM_TYPE_RADIOBUTTON",
                              "ITEM_TYPE_CHECKBOX", "ITEM_TYPE_EDITFIELD", "ITEM_TYPE_COMBO",
                              "ITEM_TYPE_LISTBOX",  "ITEM_TYPE_MODEL",    "ITEM_TYPE_OWNERDRAW",
                              "ITEM_TYPE_NUMERICFIELD", "ITEM_TYPE_SLIDER", "ITEM_TYPE_YESNO",
                              "ITEM_TYPE_MULTI",    "ITEM_TYPE_BIND",     "ITEM_TYPE_TEXTSCROLL",
                              // Movie Duels (code/ui/ui_shared.cpp types[], menudef.h 15/16)
                              "ITEM_TYPE_SLIDER_INTEGER", "ITEM_TYPE_SLIDER_ROTATE"};
const char* const kAlign[] = {"ITEM_ALIGN_LEFT", "ITEM_ALIGN_CENTER", "ITEM_ALIGN_RIGHT"};

template <std::size_t N>
int nameIndex(const char* const (&tab)[N], const std::string& w) {
    for (std::size_t i = 0; i < N; ++i) {
        if (gleichOhneFall(w, tab[i])) { return static_cast<int>(i); }
    }
    return -1;
}

// Q_strcat (shared/qcommon/q_string.c:199, OpenJK und Movie Duels gleich) in einen Puffer von groesse
// Bytes: passt src nicht ganz hinein, haengt es nichts an (kein Kuerzen).
void qStrcat(std::string& ziel, std::size_t groesse, const std::string& src) {
    if (ziel.size() >= groesse) { return; }
    if (src.size() + 1 > groesse - ziel.size()) { return; }
    ziel += src;
}

// PC_Script_Parse: ein Wort an das Skript haengen (lange in "", dann " ")
void skriptWort(std::string& s, std::size_t groesse, const std::string& wort) {
    qStrcat(s, groesse, wort.size() > 1 ? "\"" + wort + "\"" : wort);
    qStrcat(s, groesse, " ");
}

// ============================================================================
// Die Grundleser beider Fassungen, mit Aufzeichnung der Woerter.
// ============================================================================
class Grund {
public:
    virtual ~Grund() = default;
    std::vector<Token>* aufz = nullptr;
    // true = gelesen (MP-Sinn; die SP-Fassung dreht ihre Rueckgaben um)
    virtual bool str(std::string& out) = 0;
    virtual bool tok(std::string& out) = 0;
    virtual bool ganz(int& v) = 0;
    virtual bool komma(float& v) = 0;
    virtual bool skript(std::string& out) = 0;
    // Wort fuer die Schluesselwort-Schleife des Items/Menues
    virtual bool schluesselwort(Token& t, bool imItem) = 0;
    virtual void warn(const std::string& text, bool fehler) = 0;
    bool farbe(Farbe& c) {
        float f[4] = {0, 0, 0, 0};
        for (float& x : f) {
            if (!komma(x)) { return false; }
        }
        c = Farbe{f[0], f[1], f[2], f[3]};
        return true;
    }
    bool rechteck(Rechteck& r) {
        return komma(r.x) && komma(r.y) && komma(r.w) && komma(r.h);
    }
    bool vec3(float (&v)[3]) { return komma(v[0]) && komma(v[1]) && komma(v[2]); }

protected:
    void merk(const Token& t) {
        if (aufz != nullptr) { aufz->push_back(t); }
    }
};

class SpGrund final : public Grund {
public:
    SpGrund(const std::string& text, Datei& d) : lex_(text), d_(d) { lex_.printf = &printf_; }
    ComLeser lex_;
    Datei& d_;
    std::vector<std::string> printf_;

    void flush() {
        for (const std::string& p : printf_) {
            d_.meldungen.push_back(Meldung{0, lex_.zeile(), p, false});
        }
        printf_.clear();
    }
    // PC_ParseString / PC_ParseStringMem
    bool str(std::string& out) override {
        Token t;
        const bool err = lex_.parseString(t);
        flush();
        if (err) { return false; }
        merk(t);
        out = t.s;
        return true;
    }
    bool tok(std::string& out) override { return str(out); }
    bool ganz(int& v) override {
        Token t;
        const bool err = lex_.parseInt(v, t);
        flush();
        if (err) { return false; }
        merk(t);
        return true;
    }
    bool komma(float& v) override {
        Token t;
        const bool err = lex_.parseFloat(v, t);
        flush();
        if (err) { return false; }
        merk(t);
        return true;
    }
    // PC_Script_Parse (SP, OJ code/ui/ui_shared.cpp:288, MD :297): Woerter mit PC_ParseExt, lange in "",
    // je ein " ", in char script[4096] mit Q_strcat.
    bool skript(std::string& out) override {
        std::string s;
        Token t = lex_.parseExt(true);
        if (t.s.empty() && t.typ != TT_STRING) { return false; }
        merk(t);
        if (t.s.empty() || t.s[0] != '{') { return false; }
        while (true) {
            t = lex_.parseExt(true);
            if (t.s.empty() && lex_.amEnde()) { return false; }
            merk(t);
            if (!t.s.empty() && t.s[0] == '}') {
                out = s;
                return true;
            }
            skriptWort(s, 4096, t.s);
        }
    }
    bool schluesselwort(Token& t, bool imItem) override {
        if (imItem) {
            const bool err = lex_.parseString(t);
            flush();
            return !err;
        }
        t = lex_.parseExt(true);   // Menu_Parse: PC_ParseExt - nie NULL, leer = Ende
        return true;
    }
    void warn(const std::string& text, bool fehler) override {
        d_.meldungen.push_back(Meldung{0, lex_.zeile(), text, fehler});
    }
};

class MpGrund final : public Grund {
public:
    MpGrund(PcQuelle& q, Datei& d) : q_(q), d_(d) {}
    PcQuelle& q_;
    Datei& d_;
    bool mdMp = false;   // Movie Duels MP: PC_Script_Parse setzt "-" und eine Zahl wieder zusammen
    bool lese(Token& t) {
        const bool ok = q_.lies(t);
        if (ok) { merk(t); }
        return ok;
    }
    bool str(std::string& out) override {
        Token t;
        if (!lese(t)) { return false; }
        out = t.s;
        return true;
    }
    bool tok(std::string& out) override { return str(out); }
    bool ganz(int& v) override {   // PC_Int_Parse
        Token t;
        bool neg = false;
        if (!lese(t)) { return false; }
        if (!t.s.empty() && t.s[0] == '-') {
            if (!lese(t)) { return false; }
            neg = true;
        }
        if (t.typ != TT_NUMBER) {
            q_.uiFehler("expected integer but found " + t.s);
            return false;
        }
        v = static_cast<int>(t.ival);
        if (neg) { v = -v; }
        return true;
    }
    bool komma(float& v) override {   // PC_Float_Parse
        Token t;
        bool neg = false;
        if (!lese(t)) { return false; }
        if (!t.s.empty() && t.s[0] == '-') {
            if (!lese(t)) { return false; }
            neg = true;
        }
        if (t.typ != TT_NUMBER) {
            q_.uiFehler("expected float but found " + t.s);
            return false;
        }
        v = neg ? -static_cast<float>(t.fval) : static_cast<float>(t.fval);
        return true;
    }
    // PC_Script_Parse (MP, OJ codemp/ui/ui_shared.c:584, MD :627): char script[2048] mit Q_strcat
    bool skript(std::string& out) override {
        std::string s;
        Token t;
        if (!lese(t)) { return false; }
        if (!gleichOhneFall(t.s, "{")) { return false; }
        while (true) {
            if (!lese(t)) { return false; }
            if (gleichOhneFall(t.s, "}")) {
                out = s;
                return true;
            }
            if (mdMp && t.s == "-") {   // MD :656-674: "-204" kommt als "-" und "204"
                if (!lese(t)) { return false; }
                if (t.typ == TT_NUMBER) {
                    qStrcat(s, 2048, "\"-" + t.s + "\" ");
                    continue;
                }
                qStrcat(s, 2048, "- ");
                if (gleichOhneFall(t.s, "}")) {
                    out = s;
                    return true;
                }
            }
            skriptWort(s, 2048, t.s);
        }
    }
    bool schluesselwort(Token& t, bool) override { return q_.lies(t); }
    void warn(const std::string& text, bool fehler) override {
        q_.uiFehler(text);
        d_.meldungen.back().fehler = fehler;
    }
};

// ============================================================================
// Die Schluesselwoerter anwenden.
// ============================================================================

void typDatenPruefen(Item& it, Dialekt d, Spiel spiel) {   // Item_ValidateTypeData
    if (it.typeData) { return; }
    if (spiel == Spiel::MD && (it.type == ITEM_TYPE_SLIDER_INTEGER || it.type == ITEM_TYPE_SLIDER_ROTATE)) {
        it.typeData = true;
        return;
    }
    if (spiel == Spiel::MD && d == Dialekt::MP && it.type == ITEM_TYPE_MODEL_ITEM) {   // md9 codemp/ui/ui_shared.c:7868
        it.typeData = true;
        return;
    }
    switch (it.type) {
        case ITEM_TYPE_LISTBOX:
        case ITEM_TYPE_TEXT:
        case ITEM_TYPE_EDITFIELD:
        case ITEM_TYPE_NUMERICFIELD:
        case ITEM_TYPE_YESNO:
        case ITEM_TYPE_BIND:
        case ITEM_TYPE_SLIDER:
        case ITEM_TYPE_MULTI:
        case ITEM_TYPE_MODEL:
        case ITEM_TYPE_TEXTSCROLL:
            it.typeData = true;
            if (it.type == ITEM_TYPE_EDITFIELD || it.type == ITEM_TYPE_NUMERICFIELD) { it.maxPaintChars = 256; }
            break;
        default:
            break;
    }
}

// ItemParse_cvar: minVal, maxVal und defVal auf -1 fuer diese Typen (mit typeData), ITEM_TYPE_SLIDER_ROTATE
// dazu range 720. OJ SP code/ui/ui_shared.cpp:4394 (mit TEXTSCROLL), OJ MP codemp/ui/ui_shared.c:7956
// (ohne TEXTSCROLL), MD SP code/ui/ui_shared.cpp:4311 und MD MP codemp/ui/ui_shared.c (je mit
// SLIDER_INTEGER/INTSLIDER und SLIDER_ROTATE; MD MP ohne TEXTSCROLL).
// typeData haben SLIDER_INTEGER und SLIDER_ROTATE nur in Movie Duels (typDatenPruefen).
void cvarVorgaben(Item& it, Dialekt d) {
    if (!it.typeData) { return; }
    switch (it.type) {
        case ITEM_TYPE_EDITFIELD:
        case ITEM_TYPE_NUMERICFIELD:
        case ITEM_TYPE_YESNO:
        case ITEM_TYPE_BIND:
        case ITEM_TYPE_SLIDER:
        case ITEM_TYPE_SLIDER_INTEGER:
        case ITEM_TYPE_TEXT:
            break;
        case ITEM_TYPE_TEXTSCROLL:
            if (d == Dialekt::MP) { return; }
            break;
        case ITEM_TYPE_SLIDER_ROTATE:
            it.range = 720;
            break;
        default:
            return;
    }
    it.minVal = it.maxVal = it.defVal = -1;
}

// Liest die Argumente von k fuer ein Item. false = "couldn't parse".
bool itemArg(Grund& g, const Schluessel& k, Dialekt d, Spiel spiel, Item& it) {
    const std::string n = k.name;
    const Art art = (d == Dialekt::MP) ? k.mp : k.sp;
    if ((k.bits & kTD) != 0 || n == "cvar" || n == "font" || n == "notselectable" || n == "scrollhidden") {
        typDatenPruefen(it, d, spiel);
    }
    if ((k.bits & kTD) != 0 && !it.typeData) { return false; }
    switch (art) {
        case Art::ImmerFalsch:
            return false;
        case Art::Keine:
            if (n == "decoration") { it.window.flags |= WINDOW_DECORATION; }
            else if (n == "wrapped") { it.window.flags |= WINDOW_WRAPPED; }
            else if (n == "autowrapped") { it.window.flags |= WINDOW_AUTOWRAPPED; }
            else if (n == "horizontalscroll") { it.window.flags |= WINDOW_HORIZONTAL; }
            else if (n == "notselectable") { if (it.type == ITEM_TYPE_LISTBOX && it.typeData) { it.notselectable = true; } }
            else if (n == "scrollhidden") { if (it.typeData) { it.scrollhidden = true; } }
            else if (n == "cvarSubString") { it.cvarFlags |= CVAR_SUBSTRING; }
            return true;
        case Art::Str:
        case Art::Tok: {
            std::string s;
            if (!g.str(s)) { return false; }
            if (n == "name") { it.window.name = s; }
            else if (n == "group") { it.window.group = s; }
            else if (n == "text") { it.text = s; }
            else if (n == "text2") { it.text2 = s; }
            else if (n == "desctext") { it.descText = s; }
            else if (n == "cinematic") { it.window.cinematicName = s; }
            else if (n == "cvar") {
                it.cvar = s;
                cvarVorgaben(it, d);
            }
            else if (n == "cvarTest") { it.cvarTest = s; }
            else if (n == "background") { it.window.background = s; }
            else if (n == "focusSound") { it.focusSound = s; }
            else if (n == "asset_model") { it.assetModel = s; }
            else if (n == "asset_shader") { it.assetShader = s; }
            else if (n == "model_g2skin") { it.g2skin = s; }
            else if (n == "model_g2anim") {
                it.g2anim = s;
                it.g2animOhneWirkung = !it.assetModel.empty() || (d == Dialekt::MP && spiel != Spiel::MD);
            }
            else if (n == "rectcvar") { it.rectcvar = s; }
            return true;
        }
        case Art::Int: {
            int v = 0;
            if (!g.ganz(v)) { return false; }
            if (n == "align") { it.alignment = v; }
            else if (n == "appearance_slot") { it.appearanceSlot = v; }
            else if (n == "isCharacter") { if (v != 0) { it.itemFlags |= ITF_ISCHARACTER; } else { it.itemFlags &= ~ITF_ISCHARACTER; } }
            else if (n == "isSaber") { if (v != 0) { it.itemFlags |= ITF_ISSABER; } else { it.itemFlags &= ~ITF_ISSABER; } }
            else if (n == "isSaber2") { if (v != 0) { it.itemFlags |= ITF_ISSABER2; } else { it.itemFlags &= ~ITF_ISSABER2; } }
            else if (n == "border") { it.window.border = v; }
            else if (n == "elementtype") { it.elementStyle = v; }
            else if (n == "font") { it.font = v; }
            else if (n == "maxChars") { it.maxChars = v; }
            else if (n == "maxPaintChars") { it.maxPaintChars = v; }
            else if (n == "model_angle") { it.angle = v; }
            else if (n == "model_rotation") { it.rotationSpeed = v; }
            else if (n == "ownerdraw") { it.window.ownerDraw = v; it.type = ITEM_TYPE_OWNERDRAW; }
            else if (n == "ownerdrawFlag") { it.window.ownerDrawFlags |= v; }
            else if (n == "style") { it.window.style = v; }
            else if (n == "textalign") { it.textalignment = v; }
            else if (n == "textstyle") { it.textStyle = v; }
            else if (n == "type") { it.type = v; typDatenPruefen(it, d, spiel); }
            else if (n == "visible") { if (v != 0) { it.window.flags |= WINDOW_VISIBLE; } }
            else if (n == "invertyesno") { it.invertYesNo = v; }
            else if (n == "xoffset") { it.xoffset = v; }
            else if (n == "lineHeight") { it.lineHeight = v; }
            else if (n == "maxLineChars") { it.maxLineChars = v; }
            return true;
        }
        case Art::Float: {
            float v = 0;
            if (!g.komma(v)) { return false; }
            if (n == "bordersize") { it.window.borderSize = v; }
            else if (n == "elementheight") { it.elementHeight = v; }
            else if (n == "elementwidth") { it.elementWidth = v; }
            else if (n == "feeder" || n == "special") { it.special = v; }
            else if (n == "model_fovx") { it.fovx = v; }
            else if (n == "model_fovy") { it.fovy = v; }
            else if (n == "text2alignx") { it.text2alignx = v; }
            else if (n == "text2aligny") { it.text2aligny = v; }
            else if (n == "textalignx") { it.textalignx = v; }
            else if (n == "textaligny") { it.textaligny = v; }
            else if (n == "textscale") { it.textscale = v; }
            return true;
        }
        case Art::Rect:
            return g.rechteck(it.window.rectClient);
        case Art::Color: {
            if (n == "forecolor") {   // ItemParse_forecolor: Anteil fuer Anteil, negativ = Spielerfarbe
                float* ziel[4] = {&it.window.foreColor.r, &it.window.foreColor.g, &it.window.foreColor.b, &it.window.foreColor.a};
                for (float* z : ziel) {
                    float f = 0;
                    if (!g.komma(f)) { return false; }
                    if (f < 0) {
                        it.window.flags |= WINDOW_PLAYERCOLOR;
                        return true;
                    }
                    *z = f;
                    it.window.flags |= WINDOW_FORECOLORSET;
                }
                return true;
            }
            Farbe c;
            if (!g.farbe(c)) { return false; }
            if (n == "backcolor") { it.window.backColor = c; it.window.flags |= WINDOW_BACKCOLORSET; }
            else if (n == "forecolor") { it.window.foreColor = c; it.window.flags |= WINDOW_FORECOLORSET; }
            else if (n == "bordercolor") { it.window.borderColor = c; }
            else if (n == "outlinecolor") { it.window.outlineColor = c; }
            return true;
        }
        case Art::Vec3:
            if (n == "model_origin") { return g.vec3(it.origin); }
            if (n == "model_g2mins") { return g.vec3(it.g2mins); }
            if (n == "model_g2maxs") { return g.vec3(it.g2maxs); }
            return g.vec3(it.g2scale);
        case Art::Script: {
            std::string s;
            if (!g.skript(s)) {
                // MP enable/disable/show/hideCvar: "if (PC_Script_Parse(...)) {...return qtrue} return qfalse"
                return false;
            }
            if (n == "action") { it.action = s; }
            else if (n == "accept") { it.accept = s; }
            else if (n == "selectNext") { it.selectNext = s; }
            else if (n == "selectPrev") { it.selectPrev = s; }
            else if (n == "doubleclick") { it.doubleClick = s; }
            else if (n == "onFocus") { it.onFocus = s; }
            else if (n == "leaveFocus") { it.leaveFocus = s; }
            else if (n == "mouseEnter") { it.mouseEnter = s; }
            else if (n == "mouseExit") { it.mouseExit = s; }
            else if (n == "mouseEnterText") { it.mouseEnterText = s; }
            else if (n == "mouseExitText") { it.mouseExitText = s; }
            else if (n == "enableCvar") { it.enableCvar = s; it.cvarFlags = CVAR_ENABLE; }
            else if (n == "disableCvar") { it.enableCvar = s; it.cvarFlags = CVAR_DISABLE; }
            else if (n == "showCvar") { it.enableCvar = s; it.cvarFlags = CVAR_SHOW; }
            else if (n == "hideCvar") { it.enableCvar = s; it.cvarFlags = CVAR_HIDE; }
            return true;
        }
        case Art::Name: {
            std::string s;
            if (!g.str(s)) { return false; }
            if (n == "type") {
                int i = nameIndex(kTypes, s);
                if (i >= ITEM_TYPE_SLIDER_INTEGER && spiel != Spiel::MD) { i = -1; }   // nur Movie Duels
                if (i < 0) { g.warn("Unknown item type value '" + s + "'", false); }
                else { it.type = i; }
                typDatenPruefen(it, d, spiel);
            } else if (n == "style") {
                const int i = nameIndex(kStyles, s);
                if (i < 0) { g.warn("Unknown item style value '" + s + "'", false); }
                else { it.window.style = i; }
            } else if (n == "textalign") {
                const int i = nameIndex(kAlign, s);
                if (i < 0) { g.warn("Unknown text alignment value '" + s + "'", false); }
                else { it.textalignment = i; }
            }
            return true;
        }
        case Art::Flag: {
            std::string s;
            if (!g.tok(s)) { return false; }
            if (gleichOhneFall(s, "WINDOW_INACTIVE")) { it.window.flags |= WINDOW_INACTIVE; }
            else if (d == Dialekt::MP) { g.warn("Unknown item style value '" + s + "'", false); }
            else { g.warn("Unknown item flag value '" + s + "'", false); }
            return true;
        }
        case Art::CvarFloat: {
            std::string c;
            if (g.str(c) && g.komma(it.defVal) && g.komma(it.minVal) && g.komma(it.maxVal)) {
                it.cvar = c;
                return true;
            }
            return false;
        }
        case Art::CvarInt: {   // md9 codemp/ui/ui_shared.c:9257: die Zahlen ohne Pruefung, sonst 0
            std::string c;
            if (!g.str(c)) { return false; }
            it.cvar = c;
            int def = 0, lo = 0, hi = 0;
            static_cast<void>(g.ganz(def));
            static_cast<void>(g.ganz(lo));
            static_cast<void>(g.ganz(hi));
            it.defVal = static_cast<float>(def);
            it.minVal = static_cast<float>(lo);
            it.maxVal = static_cast<float>(hi);
            return true;
        }
        case Art::CvarRotate: {
            std::string c;
            float range = 0;
            if (g.str(c) && g.komma(range)) {
                it.cvar = c;
                it.range = range;
                return true;
            }
            return false;
        }
        case Art::CvarStrList:
        case Art::CvarFloatList: {
            const bool strList = art == Art::CvarStrList;
            it.cvarList.clear();
            it.cvarStr.clear();
            it.cvarValue.clear();
            it.strDef = strList;
            std::string s;
            if (!g.tok(s)) { return false; }
            if (strList && gleichOhneFall(s, "feeder")) {
                // FEEDER_PLAYER_SPECIES / FEEDER_LANGUAGES (menudef.h: SP 0x10/0x17, MP 0x13/0x28):
                // die Liste kommt aus dem Spiel
                const float arten = (d == Dialekt::MP) ? 19.0F : 16.0F;
                const float sprachen = (d == Dialekt::MP) ? 40.0F : 23.0F;
                it.multiFeeder = (it.special == arten) ? "FEEDER_PLAYER_SPECIES"
                                 : (it.special == sprachen) ? "FEEDER_LANGUAGES" : "feeder";
                if (it.special == arten || it.special == sprachen) { return true; }
            }
            if (s.empty() || s[0] != '{') { return false; }
            // MD9OD: MAX_MULTI_CVARS ist 32 (OpenJK code/ui/ui_shared.h, codemp/ui/ui_shared.h), in Movie Duels 128
            // (md9 code/ui/ui_shared.h:103, codemp/ui/ui_shared.h:215)
            const std::size_t maxMulti = spiel == Spiel::MD ? 128 : 32;
            int pass = 0;
            while (true) {
                if (!g.str(s)) {
                    g.warn(d == Dialekt::MP ? "end of file inside menu item" : "end of file inside menu item\n", d == Dialekt::MP);
                    return false;
                }
                if (!s.empty() && s[0] == '}') { return true; }
                if (!s.empty() && (s[0] == ',' || s[0] == ';')) { continue; }
                if (strList) {
                    if (pass == 0) {
                        it.cvarList.push_back(s);
                        pass = 1;
                    } else {
                        it.cvarStr.push_back(s);
                        pass = 0;
                        if (it.cvarStr.size() >= maxMulti) { return false; }   // MAX_MULTI_CVARS
                    }
                } else {
                    it.cvarList.push_back(s);
                    float v = 0;
                    if (!g.komma(v)) { return false; }
                    it.cvarValue.push_back(v);
                    if (it.cvarValue.size() >= maxMulti) { return false; }
                }
            }
        }
        case Art::Columns: {
            int num = 0;
            if (!g.ganz(num)) { return false; }
            num = std::min(num, 16);   // MAX_LB_COLUMNS
            it.columns.clear();
            for (int i = 0; i < num; ++i) {
                Spalte sp;
                if (!(g.ganz(sp.pos) && g.ganz(sp.width) && g.ganz(sp.maxChars))) { return false; }
                it.columns.push_back(sp);
            }
            return true;
        }
        case Art::ColorRange: {
            ColorRange c;
            if (g.komma(c.low) && g.komma(c.high) && g.farbe(c.color)) {
                if (it.colorRanges.size() < 10) { it.colorRanges.push_back(c); }   // MAX_COLOR_RANGES
                return true;
            }
            return false;
        }
    }
    return false;
}

bool menuArg(Grund& g, const Schluessel& k, Dialekt d, Menu& m) {
    const std::string n = k.name;
    const Art art = (d == Dialekt::MP) ? k.mp : k.sp;
    switch (art) {
        case Art::ImmerFalsch:
            return false;
        case Art::Keine:
            if (n == "popup") { m.window.flags |= WINDOW_POPUP; }
            else if (n == "outOfBoundsClick") { m.window.flags |= WINDOW_OOB_CLICK; }
            return true;
        case Art::Str:
        case Art::Tok: {
            std::string s;
            if (!g.str(s)) { return false; }
            if (n == "name") { m.window.name = s; }
            else if (n == "font") { m.font = s; }
            else if (n == "cinematic") { m.window.cinematicName = s; }
            else if (n == "soundLoop") { m.soundName = s; }
            else if (n == "background") { m.window.background = s; }
            return true;
        }
        case Art::Int: {
            int v = 0;
            if (!g.ganz(v)) { return false; }
            if (n == "border") { m.window.border = v; }
            else if (n == "descTextStyle") { m.descTextStyle = v; }
            else if (n == "descX") { m.descX = v; }
            else if (n == "descY") { m.descY = v; }
            else if (n == "fadeCycle") { m.fadeCycle = v; }
            else if (n == "fullscreen") { m.fullScreen = v; }
            else if (n == "ownerdraw") { m.window.ownerDraw = v; }
            else if (n == "ownerdrawFlag") { m.window.ownerDrawFlags |= v; }
            else if (n == "style") { m.window.style = v; }
            else if (n == "descAlignment") { m.descAlignment = v; }
            else if (n == "visible") { if (v != 0) { m.window.flags |= WINDOW_VISIBLE; } }
            return true;
        }
        case Art::Float: {
            float v = 0;
            if (!g.komma(v)) { return false; }
            if (n == "appearanceIncrement") { m.appearanceIncrement = v; }
            else if (n == "borderSize") { m.window.borderSize = v; }
            else if (n == "descScale") { m.descScale = v; }
            else if (n == "fadeClamp") { m.fadeClamp = v; }
            else if (n == "fadeAmount") { m.fadeAmount = v; }
            return true;
        }
        case Art::Rect:
            return g.rechteck(m.window.rect);
        case Art::Color: {
            Farbe c;
            if (!g.farbe(c)) { return false; }
            if (n == "backcolor") { m.window.backColor = c; m.window.flags |= WINDOW_BACKCOLORSET; }
            else if (n == "forecolor") { m.window.foreColor = c; m.window.flags |= WINDOW_FORECOLORSET; }
            else if (n == "bordercolor") { m.window.borderColor = c; }
            else if (n == "focuscolor") { m.focusColor = c; }
            else if (n == "disablecolor") { m.disableColor = c; }
            else if (n == "desccolor") { m.descColor = c; }
            else if (n == "outlinecolor") { m.window.outlineColor = c; }
            return true;
        }
        case Art::Script: {
            std::string s;
            if (!g.skript(s)) { return false; }
            if (n == "onOpen") { m.onOpen = s; }
            else if (n == "onClose") { m.onClose = s; }
            else if (n == "onAccept") { m.onAccept = s; }
            else if (n == "onESC") { m.onESC = s; }
            return true;
        }
        case Art::Name: {
            std::string s;
            if (!g.str(s)) { return false; }
            if (n == "style") {
                const int i = nameIndex(kStyles, s);
                if (i < 0) { g.warn("Unknown menu style value '" + s + "'", false); }
                else { m.window.style = i; }
            } else if (n == "descAlignment") {
                const int i = nameIndex(kAlign, s);
                if (i < 0) { g.warn("Unknown desc alignment value '" + s + "'", false); }
                else { m.descAlignment = i; }
            }
            return true;
        }
        default:
            return false;
    }
}

// ============================================================================
// Item_Parse / Menu_Parse
// ============================================================================

// Asset_Parse-Schluessel je Dialekt (Art der Argumente)
enum AssetArt { kAsUnbekannt, kAsSchrift, kAsSchriftMp, kAsText, kAsTextKannFehlen, kAsKomma, kAsGanz, kAsFarbe, kAsSkript };
int assetArtSp(const std::string& k, Spiel spiel) {
    auto ist = [&](const char* s) { return gleichOhneFall(k, s); };
    if (ist("smallFont") || ist("mediumFont") || ist("bigFont")) { return kAsSchrift; }
    if (ist("stripedFile")) { return spiel == Spiel::JK2 ? kAsText : kAsUnbekannt; }   // #ifdef JK2_MODE
    static const char* const texte[] = {"gradientbar", "menuEnterSound", "menuExitSound", "itemFocusSound", "menuBuzzSound",
                                        "forceChosenSound", "forceUnchosenSound", "datapadmoveRollSound", "datapadmoveJumpSound",
                                        "datapadmoveSaberSound1", "datapadmoveSaberSound2", "datapadmoveSaberSound3",
                                        "datapadmoveSaberSound4", "datapadmoveSaberSound5", "datapadmoveSaberSound6", "cursor"};
    for (const char* s : texte) {
        if (ist(s)) { return kAsText; }
    }
    if (spiel == Spiel::MD) {   // Movie Duels code/ui/ui_main.cpp
        static const char* const md[] = {"cursor_anakin", "cursor_jk", "cursor_katarn", "cursor_kylo", "cursor_luke", "cursor_obiwan",
                                         "cursor_oldrepublic", "cursor_quigon", "cursor_rey", "cursor_vader", "cursor_windu"};
        for (const char* s : md) {
            if (ist(s)) { return kAsText; }
        }
    }
    if (ist("fadeClamp") || ist("fadeAmount") || ist("shadowX") || ist("shadowY")) { return kAsKomma; }
    if (ist("fadeCycle")) { return kAsGanz; }
    if (ist("shadowColor")) { return kAsFarbe; }
    if (ist("precacheSound")) { return kAsSkript; }
    return kAsUnbekannt;
}
int assetArtMp(const std::string& k) {
    auto ist = [&](const char* s) { return gleichOhneFall(k, s); };
    if (ist("font") || ist("smallFont") || ist("small2Font") || ist("bigFont")) { return kAsSchriftMp; }
    if (ist("cursor") || ist("gradientbar") || ist("menuEnterSound") || ist("menuExitSound") || ist("itemFocusSound") ||
        ist("menuBuzzSound")) {
        return kAsText;
    }
    if (ist("fadeClamp") || ist("fadeAmount") || ist("shadowX") || ist("shadowY")) { return kAsKomma; }
    if (ist("fadeCycle")) { return kAsGanz; }
    if (ist("shadowColor")) { return kAsFarbe; }
    static const char* const kann[] = {"moveRollSound", "moveJumpSound", "datapadmoveSaberSound1", "datapadmoveSaberSound2",
                                       "datapadmoveSaberSound3", "datapadmoveSaberSound4", "datapadmoveSaberSound5",
                                       "datapadmoveSaberSound6"};
    for (const char* s : kann) {
        if (ist(s)) { return kAsTextKannFehlen; }
    }
    if (ist("precacheSound")) { return kAsSkript; }
    return kAsUnbekannt;
}
// Der Name in "Bad 1st parameter for keyword '...'" (mit den Abweichungen der Engine)
std::string assetWarnName(const std::string& k) {
    if (gleichOhneFall(k, "mediumFont")) { return "font"; }
    if (gleichOhneFall(k, "datapadmoveJumpSound")) { return "datapadmoveRoll"; }
    if (gleichOhneFall(k, "cursor_jk")) { return "cursor_jk3"; }
    // die Engine schreibt den Namen aus ihrer Tabelle, nicht wie im Text
    static const char* const alle[] = {"smallFont", "bigFont", "stripedFile", "gradientbar", "menuEnterSound", "menuExitSound",
                                       "itemFocusSound", "menuBuzzSound", "forceChosenSound", "forceUnchosenSound",
                                       "datapadmoveRollSound", "datapadmoveSaberSound1", "datapadmoveSaberSound2",
                                       "datapadmoveSaberSound3", "datapadmoveSaberSound4", "datapadmoveSaberSound5",
                                       "datapadmoveSaberSound6", "cursor", "cursor_anakin", "cursor_katarn", "cursor_kylo",
                                       "cursor_luke", "cursor_obiwan", "cursor_oldrepublic", "cursor_quigon", "cursor_rey",
                                       "cursor_vader", "cursor_windu", "fadeClamp", "fadeCycle", "fadeAmount", "shadowX", "shadowY",
                                       "shadowColor"};
    for (const char* s : alle) {
        if (gleichOhneFall(k, s)) { return s; }
    }
    return k;
}

class Leser {
public:
    Leser(Grund& g, Datei& d) : g_(g), d_(d) {}
    bool weiterlesen = false;   // LeseOptionen::weiterlesen

    // M5b: ein Schluessel aus dem Mod-Profil als Tabelleneintrag (Name zeigt in das Profil)
    bool profilSchluessel(bool item, const std::string& wort, Schluessel& out) const {
        if (!d_.profil) { return false; }
        const std::string* kanon = nullptr;
        const std::string a = profilSchluesselArt(*d_.profil, item, wort, &kanon);
        if (a.empty() || kanon == nullptr) { return false; }
        const Art art = a == "int" ? Art::Int : a == "float" ? Art::Float : a == "string" ? Art::Str : a == "rect" ? Art::Rect
                      : a == "color" ? Art::Color : a == "vec3" ? Art::Vec3 : a == "script" ? Art::Script : a == "none" ? Art::Keine : Art::Tok;
        out = Schluessel{kanon->c_str(), art, art, kBeide};
        return true;
    }

    // Item_Parse (nach "itemDef")
    bool item(Item& it, Menu& m) {
        Token t;
        if (!g_.schluesselwort(t, true)) { return false; }
        if (t.s.empty() || t.s[0] != '{') { return false; }
        int stumm = 0;   // weiterlesen: die uebrigen Woerter der Zeile, an der das Spiel aufhoert
        while (true) {
            if (!g_.schluesselwort(t, true)) {
                g_.warn(mp() ? "end of file inside menu item" : "End of file inside menu item", mp());
                return false;
            }
            if (!t.s.empty() && t.s[0] == '}') {
                it.ende = t.ende;
                return true;
            }
            if (t.zeile == stumm) { continue; }
            const Schluessel* k = sucheIn(kItem, t.s, d_.dialekt, d_.spiel);
            Eigenschaft e;
            e.schluessel = t.s;
            e.kopf = t;
            Schluessel ausProfil{};
            if (k == nullptr && profilSchluessel(true, t.s, ausProfil)) {   // M5b: die Engine der Mod kennt ihn
                k = &ausProfil;
                e.ausProfil = true;
            }
            if (k == nullptr) {
                g_.warn(mp() ? "unknown menu item keyword " + t.s : "Unknown item keyword '" + t.s + "'", mp());
                e.ok = false;
                it.eigenschaften.push_back(e);
                continue;
            }
            e.kanon = k->name;
            g_.aufz = &e.args;
            const bool ok = itemArg(g_, *k, d_.dialekt, d_.spiel, it);
            g_.aufz = nullptr;
            e.ok = ok;
            it.eigenschaften.push_back(e);
            if (!ok) {
                g_.warn(mp() ? "couldn't parse menu item keyword " + t.s : "Couldn't parse item keyword '" + t.s + "'",
                        mp());
                if (!weiterlesen) { return false; }
                abbruchMerken(m, t);
                it.ok = false;
                stumm = t.zeile;
            }
        }
    }

    // MD9OD: Item_ApplyHacks (md9 code/ui/ui_shared.cpp:1031-1100 SP, codemp/ui/ui_shared.c:9781-9860 MP) - nur unter Movie Duels.
    // OpenJK hat dieselben Stellen (code/ui/ui_shared.cpp:1036 ff., codemp/ui/ui_shared.c:8463 ff.); das Regelwerk Jedi Academy
    // der Vorschau folgt aber dem Originalspiel (jasp.exe/jamp.exe, 32 Bit, ohne diese Zusaetze) und bleibt wie es war.
    //   - "#if !defined(_WIN32) || (defined(_WIN32) && defined(idx64))": die Programme von Movie Duels sind 64 Bit
    //     (MovieDuels-SP.x86_64.exe, MovieDuels-MP.x86_64.exe). Die Mehrfachwahl mit cvar s_UseOpenAL wird gesperrt
    //     (item->disabled), der Text "eax_icon" mit cvarTest s_UseOpenAL, enableCvar und CVAR_HIDE gesperrt und verborgen
    //     (disabledHidden); beide setzen parent->disableColor auf 0,5 0,5 0,5 1 - ein spaeteres "disablecolor" ueberschreibt es.
    //   - MP: das Eingabefeld von ui_favoriteAddress fasst mindestens 48 Zeichen, die von ui_Name und ui_findplayer
    //     MAX_NAME_LENGTH (64, codemp/qcommon/q_shared.h:229; maxPaintChars hoechstens das alte maxChars).
    //   - die Mehrfachwahl "sound_quality" bekommt "@MENUS_VERY_HIGH" = 44, wenn der Wert fehlt; im SP die Mehrfachwahl
    //     "voice" mit cvar g_subtitles "@MENUS_ALL_VOICEOVERS" = 1 (MAX_MULTI_CVARS 128).
    void hacksAnwenden(Item& it, Menu& m) const {
        if (d_.spiel != Spiel::MD) { return; }
        const Farbe grau{0.5F, 0.5F, 0.5F, 1.0F};
        if (it.type == ITEM_TYPE_MULTI && gleichOhneFall(it.cvar, "s_UseOpenAL")) {
            m.disableColor = grau;
            it.disabled = true;
            it.window.flags &= ~WINDOW_MOUSEOVER;
        }
        if (it.type == ITEM_TYPE_TEXT && gleichOhneFall(it.window.name, "eax_icon") && gleichOhneFall(it.cvarTest, "s_UseOpenAL") &&
            !it.enableCvar.empty() && (it.cvarFlags & CVAR_HIDE) != 0) {
            m.disableColor = grau;
            it.disabled = true;
            it.disabledHidden = true;
            it.window.flags &= ~WINDOW_MOUSEOVER;
        }
        if (mp()) {
            if (it.type == ITEM_TYPE_EDITFIELD && gleichOhneFall(it.cvar, "ui_favoriteAddress") && it.typeData && it.maxChars < 48) { it.maxChars = 48; }
            if (it.type == ITEM_TYPE_EDITFIELD && (gleichOhneFall(it.cvar, "ui_Name") || gleichOhneFall(it.cvar, "ui_findplayer")) && it.typeData &&
                it.maxChars < 64) {
                if (it.maxPaintChars > it.maxChars) { it.maxPaintChars = it.maxChars; }
                it.maxChars = 64;
            }
        }
        const auto mehr = [&it](float wert, const char* text) {   // multiPtr->cvarList/cvarValue um einen Eintrag erweitern
            if (!it.typeData || it.strDef) { return; }
            for (const float v : it.cvarValue) {
                if (v == wert) { return; }
            }
            if (it.cvarValue.size() < 128) {
                it.cvarList.emplace_back(text);
                it.cvarValue.push_back(wert);
            }
        };
        if (it.type == ITEM_TYPE_MULTI && gleichOhneFall(it.window.name, "sound_quality")) { mehr(44.0F, "@MENUS_VERY_HIGH"); }
        if (!mp() && it.type == ITEM_TYPE_MULTI && gleichOhneFall(it.window.name, "voice") && gleichOhneFall(it.cvar, "g_subtitles")) {
            mehr(1.0F, "@MENUS_ALL_VOICEOVERS");
        }
    }

    void abbruchMerken(Menu& m, const Token& t) const {
        if (m.abbruchZeile == 0) {
            m.abbruchZeile = t.zeile;
            m.abbruchStelle = t.anfang;
        }
    }

    // Menu_Parse (nach "menuDef")
    bool menu(Menu& m) {
        Token t;
        int stumm = 0;   // wie in item
        if (mp()) {
            if (!g_.schluesselwort(t, false)) { return false; }
            if (t.s.empty() || t.s[0] != '{') { return false; }
        } else {
            g_.schluesselwort(t, false);
            if (t.s.empty() || t.s[0] != '{') {
                g_.warn("Misplaced {", false);
                return false;
            }
        }
        while (true) {
            const bool gelesen = g_.schluesselwort(t, false);
            if (!gelesen || (!mp() && t.s.empty() && t.typ != TT_STRING)) {
                g_.warn(mp() ? "end of file inside menu" : "End of file inside menu.", mp());
                return false;
            }
            if (!t.s.empty() && t.s[0] == '}') {
                m.ende = t.ende;
                return m.abbruchZeile == 0;
            }
            if (t.zeile == stumm) { continue; }
            const Schluessel* k = sucheIn(kMenu, t.s, d_.dialekt, d_.spiel);
            Schluessel ausProfil{};
            const bool vomProfil = k == nullptr && profilSchluessel(false, t.s, ausProfil);   // M5b
            if (vomProfil) { k = &ausProfil; }
            if (k == nullptr) {
                g_.warn(mp() ? "unknown menu keyword " + t.s : "Unknown menu keyword " + t.s, mp());
                Eigenschaft e;
                e.schluessel = t.s;
                e.kopf = t;
                e.ok = false;
                m.eigenschaften.push_back(e);
                continue;
            }
            if (std::strcmp(k->name, "itemDef") == 0) {
                // MenuParse_itemDef
                Item it;
                it.kopf = t;
                it.anfang = t.anfang;
                it.zeile = t.zeile;
                const bool ok = item(it, m);
                const bool geschlossen = ok && it.ok;
                it.ok = geschlossen;
                if (!geschlossen) {
                    if (it.ende < it.anfang) { it.ende = it.anfang; }
                    m.items.push_back(std::move(it));
                    g_.warn(mp() ? "couldn't parse menu keyword " + t.s : "Couldn't parse menu keyword " + t.s + " as " + k->name,
                            mp());
                    if (!ok) { return false; }   // Dateiende: auch weiterlesen geht nicht
                    continue;
                }
                hacksAnwenden(it, m);   // MenuParse_itemDef: Item_ApplyHacks(newItem) nach Item_Parse
                m.items.push_back(std::move(it));
                continue;
            }
            Eigenschaft e;
            e.schluessel = t.s;
            e.kanon = k->name;
            e.ausProfil = vomProfil;
            e.kopf = t;
            g_.aufz = &e.args;
            const bool ok = menuArg(g_, *k, d_.dialekt, m);
            g_.aufz = nullptr;
            e.ok = ok;
            m.eigenschaften.push_back(e);
            if (!ok) {
                g_.warn(mp() ? "couldn't parse menu keyword " + t.s : "Couldn't parse menu keyword " + t.s + " as " + k->name,
                        mp());
                if (!weiterlesen) { return false; }
                abbruchMerken(m, t);
                stumm = t.zeile;
            }
        }
    }

    // Asset_Parse: so streng wie das Spiel. Bekannte Schluessel lesen ihre
    // Argumente mit den Lesern der Engine (Fehler beenden assetGlobalDef wie
    // dort mit qfalse), unbekannte Woerter ueberspringt die Engine still -
    // ihre Argumente werden dann selbst als Schluessel gelesen.
    //   SP  code/ui/ui_main.cpp Asset_Parse (JA, JK2 mit stripedFile; Movie
    //       Duels zusaetzlich cursor_*), Warnungen im Wortlaut von PC_ParseWarning
    //   MP  codemp/ui/ui_main.c Asset_Parse (font/smallFont/small2Font/bigFont
    //       mit PC_ReadToken + PC_Int_Parse, kein mediumFont)
    bool assets() {
        Token t;
        if (!g_.schluesselwort(t, false) || t.s != "{") { return false; }
        while (true) {
            if (!g_.schluesselwort(t, false) || (t.s.empty() && t.typ != TT_STRING)) { return false; }
            if (t.s == "}") {
                d_.assets.ende = t.ende;
                return true;
            }
            Eigenschaft e;
            e.schluessel = t.s;
            e.kopf = t;
            g_.aufz = &e.args;
            const int art = mp() ? assetArtMp(t.s) : assetArtSp(t.s, d_.spiel);
            bool ok = true;
            std::string s;
            int i = 0;
            float f = 0;
            Farbe c;
            const std::string bad = "Bad 1st parameter for keyword '" + assetWarnName(t.s) + "'";
            switch (art) {
                case kAsSchrift:   // SP: PC_ParseString, dann PC_ParseInt (Ergebnis egal)
                    if (!g_.str(s)) {
                        g_.warn(bad, false);
                        ok = false;
                        break;
                    }
                    (void)g_.ganz(i);
                    break;
                case kAsSchriftMp:   // MP: PC_ReadToken || PC_Int_Parse
                    ok = g_.tok(s) && g_.ganz(i);
                    break;
                case kAsText:
                    if (!g_.str(s)) {
                        if (!mp() || gleichOhneFall(t.s, "cursor")) { g_.warn(bad, false); }
                        ok = false;
                    }
                    break;
                case kAsTextKannFehlen:   // MP moveRollSound ...: if (PC_ReadToken) ...; continue
                    (void)g_.tok(s);
                    break;
                case kAsKomma:
                    if (!g_.komma(f)) {
                        if (!mp()) { g_.warn(bad, false); }
                        ok = false;
                    }
                    break;
                case kAsGanz:
                    if (!g_.ganz(i)) {
                        if (!mp()) { g_.warn(bad, false); }
                        ok = false;
                    }
                    break;
                case kAsFarbe:
                    if (!g_.farbe(c)) {
                        if (!mp()) { g_.warn(bad, false); }
                        ok = false;
                    }
                    break;
                case kAsSkript:   // precacheSound { "a.wav" ... } - PC_Script_Parse
                    (void)g_.skript(s);
                    break;
                default:          // unbekannt: das Spiel liest das naechste Wort als Schluessel
                    break;
            }
            g_.aufz = nullptr;
            e.ok = ok && art != kAsUnbekannt;
            d_.assets.eigenschaften.push_back(e);
            if (!ok) { return false; }
        }
    }

    // Load_Menu: loadMenu { "a.menu" "b.menu" }
    bool loadMenu() {
        Token t;
        if (!g_.schluesselwort(t, false) || t.s.empty() || t.s[0] != '{') { return false; }
        while (true) {
            if (!g_.schluesselwort(t, false) || t.s.empty()) { return false; }
            if (t.s[0] == '}') { return true; }
            d_.loadMenus.push_back(t.s);
        }
    }

private:
    bool mp() const { return d_.dialekt == Dialekt::MP; }
    Grund& g_;
    Datei& d_;
};

// Menu_PostParse + Menu_UpdatePosition + Item_SetScreenCoords
void nachLesen(Menu& m) {
    if (m.fullScreen != 0) { m.window.rect = Rechteck{0, 0, 640, 480}; }
    float x = m.window.rect.x;
    float y = m.window.rect.y;
    if (m.window.border != 0) {
        x += m.window.borderSize;
        y += m.window.borderSize;
    }
    for (Item& it : m.items) {
        float ix = x;
        float iy = y;
        if (it.window.border != 0) {
            ix += it.window.borderSize;
            iy += it.window.borderSize;
        }
        it.window.rect.x = ix + it.window.rectClient.x;
        it.window.rect.y = iy + it.window.rectClient.y;
        it.window.rect.w = it.window.rectClient.w;
        it.window.rect.h = it.window.rectClient.h;
    }
}

}  // namespace

// ============================================================================
// UI_ParseMenu / UI_LoadMenus
// ============================================================================

Datei lies(const std::string& pfad, const std::string& text, const LeseOptionen& opt) {
    Datei d;
    d.pfad = pfad;
    d.text = text;
    d.dialekt = opt.dialekt;
    d.spiel = opt.spiel;
    d.profil = opt.profil;
    d.quellen.push_back(Quelle{pfad, std::string()});   // [0]: Text steht in d.text

    const bool istMenu = pfad.size() >= 5 && gleichOhneFall(pfad.substr(pfad.size() - 5), ".menu");

    auto menuNeu = [&](Leser& l, const Token& kopf) {
        Menu m;
        m.kopf = kopf;
        m.anfang = kopf.anfang;
        m.zeile = kopf.zeile;
        l.weiterlesen = opt.weiterlesen;
        m.ok = l.menu(m);
        if (m.ok || opt.weiterlesen) { nachLesen(m); }
        if (m.ende < m.anfang) {
            m.ende = m.items.empty() ? m.anfang : std::max(m.anfang, m.items.back().ende);
        }
        d.menus.push_back(std::move(m));
    };

    if (opt.dialekt == Dialekt::SP) {
        SpGrund g(d.text, d);
        Leser l(g, d);
        while (true) {
            Token t = g.lex_.parseExt(true);
            if (t.s.empty()) { break; }
            if (t.s[0] == '{') { continue; }
            if (t.s[0] == '}') { break; }
            if (gleichOhneFall(t.s, "assetGlobalDef")) {
                d.assets.vorhanden = true;
                d.assets.anfang = t.anfang;
                if (l.assets()) { continue; }
                break;
            }
            if (gleichOhneFall(t.s, "menudef")) {
                menuNeu(l, t);
                continue;
            }
            if (gleichOhneFall(t.s, "loadmenu") && !istMenu) {
                if (l.loadMenu()) { continue; }
                break;
            }
            g.warn("Invalid keyword '" + t.s + "'", false);
        }
        return d;
    }

    // MP: botlib mit den globalen Defines (UI_LoadMenus: PC_LoadGlobalDefines)
    // Die Hauptdatei steht als Quelle 0 mit Text, damit botlib sie lesen kann.
    d.quellen[0].text = text;
    PcQuelle q(opt.lader, d.quellen, d.meldungen);
    if (!opt.globaleDefines.empty()) {
        if (!q.ladeGlobal(opt.globaleDefines)) {
            d.meldungen.push_back(Meldung{0, 0, "global defines " + opt.globaleDefines + " not found", false});
        }
    }
    for (const auto& [name, def] : q.globale) {
        if (def.tokens.size() == 1 && def.parms.empty() && def.tokens[0].typ == TT_NUMBER) {
            d.defines[name] = static_cast<long>(def.tokens[0].ival);
        }
    }
    q.oeffne(0);
    MpGrund g(q, d);
    g.mdMp = opt.spiel == Spiel::MD;
    Leser l(g, d);
    while (true) {
        Token t;
        if (!q.lies(t)) { break; }
        if (!t.s.empty() && t.s[0] == '}') { break; }
        if (gleichOhneFall(t.s, "assetGlobalDef")) {
            d.assets.vorhanden = true;
            d.assets.anfang = t.anfang;
            if (l.assets()) { continue; }
            break;
        }
        if (gleichOhneFall(t.s, "menudef")) {
            menuNeu(l, t);
            continue;
        }
        if (gleichOhneFall(t.s, "loadmenu") && !istMenu) {
            if (l.loadMenu()) { continue; }
            break;
        }
    }
    d.quellen[0].text.clear();   // der Text steht in d.text
    return d;
}

const std::string& schreib(const Datei& d) noexcept { return d.text; }

LeseOptionen optionenFuer(const std::string& pfad, Spiel spiel, Lader lader) {
    LeseOptionen o;
    o.spiel = spiel;
    o.lader = std::move(lader);
    std::string p;
    for (const char c : pfad) { p += (c == '\\') ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    const std::size_t ui = p.rfind("ui/");
    if (ui != std::string::npos) {
        const std::string rest = p.substr(ui + 3);
        const std::size_t slash = rest.find('/');
        if (slash != std::string::npos) {
            const std::string ordner = rest.substr(0, slash);
            if (ordner == "jamp" || ordner == "jk2mp" || ordner == "md_mp") {
                o.dialekt = Dialekt::MP;
                // Gross/Klein wie im Archiv: ui/MD_MP/menudef.h
                const std::string orig = pfad.substr(ui + 3, slash);
                o.globaleDefines = "ui/" + orig + "/menudef.h";
            }
        }
    }
    return o;
}

const char* typName(int typ) noexcept {
    return (typ >= 0 && typ < 17) ? kTypes[typ] : "";
}
const char* styleName(int style) noexcept {
    return (style >= 0 && style < 6) ? kStyles[style] : "";
}

std::vector<std::string> menuSchluessel(Dialekt d, Spiel s) {
    std::vector<std::string> v;
    for (const Schluessel& k : kMenu) {
        if (gilt(k, d, s)) { v.emplace_back(k.name); }
    }
    return v;
}
int zahlArgumente(Dialekt d, Spiel s, bool item, const std::string& schluessel) {
    const Schluessel* k = item ? sucheIn(kItem, schluessel, d, s) : sucheIn(kMenu, schluessel, d, s);
    if (k == nullptr) { return -1; }
    switch (d == Dialekt::MP ? k->mp : k->sp) {
        case Art::Int:
        case Art::Float: return 1;
        case Art::Vec3: return 3;
        case Art::Rect:
        case Art::Color: return 4;
        default: return 0;
    }
}

std::vector<std::string> itemSchluessel(Dialekt d, Spiel s) {
    std::vector<std::string> v;
    for (const Schluessel& k : kItem) {
        if (gilt(k, d, s)) { v.emplace_back(k.name); }
    }
    return v;
}

}  // namespace bhed::menue
