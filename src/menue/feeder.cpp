// feeder.cpp - Menue-Editor M2 Punkt 1: Listbox-Feeder aus den Spieldaten.
// Portiert aus OpenJK (code/ui/ui_main.cpp, codemp/ui/ui_main.c, codemp/ui/ui_gameinfo.c).
// Herkunft und Lizenz siehe include/bhed/menue/feeder.h (OpenJK
// code/ui/ui_main.cpp, codemp/ui/ui_main.c, codemp/ui/ui_gameinfo.c,
// code/qcommon/files.cpp).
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
#include "bhed/menue/feeder.h"
#include "bhed/utf8pfad.h"

#include "bhed/pk3.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <iterator>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <set>

namespace bhed::menue {

namespace {

// M7: die festen Tabellen der Movie-Duels-Oberflaeche (tools/gen_md_tabellen.py)
struct MdFigur {
    const char* name;
    const char* icon;
    const char* npc;
    const char* model;
    const char* skin;
    int era;
    const char* desc;
    bool subDiv;
};
struct MdDuellKarte {
    const char* name;
    const char* desc;
    const char* bsp;
    const char* bild;
};
struct MdGriff {
    const char* name;
    const char* griff;
};
struct MdMpKlasse {   // classModel_t (codemp/game/g_classmodels.h): pattern, botclass, exactOnly
    const char* muster;
    const char* klasse;
    bool nurGenau;
};
#include "md_tabellen.inc"
#include "md_mp_tabellen.inc"   // MD9OD: Movie Duels MP (mdSingleSaberHilts, mdStaffSaberHilts, charMDAll, classModels)

constexpr int kMdEpochenZahl = static_cast<int>(std::size(kMdEpochen));   // TOTAL_ERAS
constexpr int kMdFigurenZahl = static_cast<int>(std::size(kMdFiguren));   // NO_OF_MD_MODELS

std::string klein(std::string s);

// M7: COM_ParseExt / SkipRestOfLine ueber saberParms (codemp/qcommon/q_shared.c), fuer
// WP_SaberGetHiltInfo und WP_SaberParseParm (codemp/game/bg_saberLoad.c)
struct SaberText {
    const std::string& t;
    std::size_t p = 0;
    bool ende() const { return p >= t.size(); }
    // COM_ParseExt(&p, allowLineBreaks): "" am Ende bzw. am Zeilenende ohne allowLineBreaks
    std::string wort(bool zeilen) {
        while (true) {
            while (p < t.size() && static_cast<unsigned char>(t[p]) <= ' ') {
                if (t[p] == '\n' && !zeilen) { return {}; }
                ++p;
            }
            if (p >= t.size()) { return {}; }
            if (t.compare(p, 2, "//") == 0) {
                while (p < t.size() && t[p] != '\n') { ++p; }
                continue;
            }
            if (t.compare(p, 2, "/*") == 0) {
                const std::size_t e = t.find("*/", p + 2);
                p = e == std::string::npos ? t.size() : e + 2;
                continue;
            }
            break;
        }
        std::string w;
        if (t[p] == '"') {
            ++p;
            while (p < t.size() && t[p] != '"') { w += t[p++]; }
            if (p < t.size()) { ++p; }
            return w;
        }
        while (p < t.size() && static_cast<unsigned char>(t[p]) > ' ') { w += t[p++]; }
        return w;
    }
    void zeilenRest() {   // SkipRestOfLine
        while (p < t.size() && t[p] != '\n') { ++p; }
        if (p < t.size()) { ++p; }
    }
    void klammerBlock() {   // SkipBracedSection(&p, 0): mit Tiefe 0 genau ein Wort
        int tiefe = 0;
        do {
            const std::string w = wort(true);
            if (w == "{") { ++tiefe; }
            else if (w == "}") { --tiefe; }
        } while (tiefe != 0 && !ende());
    }
};

// WP_SaberParseParm(saberName, parmname)
std::string saberParm(const std::string& parms, const std::string& name, const std::string& parm) {
    SaberText s{parms};
    while (true) {
        const std::string w = s.wort(true);
        if (w.empty()) { return {}; }
        if (klein(w) == klein(name)) { break; }
        s.klammerBlock();
    }
    if (s.wort(true) != "{") { return {}; }
    while (true) {
        const std::string w = s.wort(true);
        if (w.empty() || w == "}") { return {}; }
        if (klein(w) == klein(parm)) { return s.wort(false); }
        s.zeilenRest();
    }
}

// MD_BG_GenerateEraIndexes: eraIndex[TOTAL_ERAS + 1] (die Abschlusszeile setzt den letzten)
std::array<int, kMdEpochenZahl + 1> mdEpochenIndex() {
    std::array<int, kMdEpochenZahl + 1> e{};
    int f = 0;
    for (int i = 0; i < kMdFigurenZahl; ++i) {
        if (kMdFiguren[i].era != f && f < kMdEpochenZahl) {
            ++f;
            e[static_cast<std::size_t>(f)] = i;
        }
    }
    return e;
}

std::string klein(std::string s) {
    for (char& c : s) { c = c == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}
int tiefe(const std::string& s) { return static_cast<int>(std::count(s.begin(), s.end(), '/')); }
bool endetMitOhneFall(const std::string& s, const std::string& e) {
    return s.size() >= e.size() && klein(s.substr(s.size() - e.size())) == klein(e);
}
std::string ohneEndung(const std::string& s) {   // COM_StripExtension
    const std::size_t p = s.rfind('.');
    const std::size_t sl = s.rfind('/');
    return (p != std::string::npos && (sl == std::string::npos || p > sl)) ? s.substr(0, p) : s;
}

// COM_ParseExt (vereinfacht wie im Spiel: Kommentare, "..." und Woerter)
struct Woerter {
    const std::string& t;
    std::size_t p = 0;
    explicit Woerter(const std::string& s) : t(s) {}
    std::string naechstes(bool zeilen, bool* zeileUmbruch = nullptr) {
        while (p < t.size()) {
            const char c = t[p];
            if (c == '\n') {
                if (!zeilen) {
                    if (zeileUmbruch != nullptr) { *zeileUmbruch = true; }
                    return {};
                }
                ++p;
            } else if (static_cast<unsigned char>(c) <= ' ') {
                ++p;
            } else if (c == '/' && p + 1 < t.size() && t[p + 1] == '/') {
                while (p < t.size() && t[p] != '\n') { ++p; }
            } else if (c == '/' && p + 1 < t.size() && t[p + 1] == '*') {
                p += 2;
                while (p + 1 < t.size() && !(t[p] == '*' && t[p + 1] == '/')) { ++p; }
                p += 2;
            } else {
                break;
            }
        }
        if (p >= t.size()) { return {}; }
        std::string w;
        if (t[p] == '"') {
            ++p;
            while (p < t.size() && t[p] != '"') { w += t[p++]; }
            ++p;
            return w;
        }
        while (p < t.size() && static_cast<unsigned char>(t[p]) > ' ') { w += t[p++]; }
        return w;
    }
};

// Movie-Tabellen (code/ui/ui_main.cpp datapadMoveTitleData, datapadMoveData[..].title)
const char* const kMoveTitel[] = {"@MENUS_ACROBATICS", "@MENUS_SINGLE_FAST", "@MENUS_SINGLE_MEDIUM",
                                  "@MENUS_SINGLE_STRONG", "@MENUS_DUAL_SABERS", "@MENUS_SABER_STAFF"};
const std::vector<std::vector<const char*>>& moveDaten() {
    static const std::vector<std::vector<const char*>> d = {
        {"@MENUS_FORCE_JUMP1", "@MENUS_FORCE_FLIP", "@MENUS_ROLL", "@MENUS_BACKFLIP_OFF_WALL", "@MENUS_SIDEFLIP_OFF_WALL", "@MENUS_WALL_RUN",
         "@MENUS_LONG_JUMP", "@MENUS_WALL_GRAB_JUMP", "@MENUS_RUN_UP_WALL_BACKFLIP", "@MENUS_JUMPUP_FROM_KNOCKDOWN",
         "@MENUS_JUMPKICK_FROM_KNOCKDOWN", "@MENUS_ROLL_FROM_KNOCKDOWN"},
        {"@MENUS_STAB_BACK", "@MENUS_LUNGE_ATTACK", "@MENUS_FORCE_PULL_IMPALE", "@MENUS_FAST_ATTACK_KATA", "@MENUS_ATTACK_ENEMYONGROUND",
         "@MENUS_CARTWHEEL", "@MENUS_BOTH_ROLL_STAB"},
        {"@MENUS_SLASH_BACK", "@MENUS_FLIP_ATTACK", "@MENUS_FORCE_PULL_SLASH", "@MENUS_MEDIUM_ATTACK_KATA", "@MENUS_ATTACK_ENEMYONGROUND",
         "@MENUS_CARTWHEEL", "@MENUS_BOTH_ROLL_STAB"},
        {"@MENUS_SLASH_BACK", "@MENUS_JUMP_ATTACK", "@MENUS_FORCE_PULL_SLASH", "@MENUS_STRONG_ATTACK_KATA", "@MENUS_ATTACK_ENEMYONGROUND",
         "@MENUS_CARTWHEEL", "@MENUS_BOTH_ROLL_STAB"},
        {"@MENUS_SLASH_BACK", "@MENUS_FLIP_FORWARD_ATTACK", "@MENUS_DUAL_SABERS_TWIRL", "@MENUS_ATTACK_ENEMYONGROUND",
         "@MENUS_DUAL_SABER_BARRIER", "@MENUS_DUAL_STAB_FRONT_BACK", "@MENUS_DUAL_STAB_LEFT_RIGHT", "@MENUS_CARTWHEEL",
         "@MENUS_BOTH_ROLL_STAB"},
        {"@MENUS_STAB_BACK", "@MENUS_BACK_FLIP_ATTACK", "@MENUS_SABER_STAFF_TWIRL", "@MENUS_ATTACK_ENEMYONGROUND", "@MENUS_SPINNING_KATA",
         "@MENUS_KICK1", "@MENUS_JUMP_KICK", "@MENUS_SPLIT_KICK", "@MENUS_SPIN_KICK", "@MENUS_FLIP_KICK", "@MENUS_BUTTERFLY_ATTACK",
         "@MENUS_BOTH_ROLL_STAB"},
    };
    return d;
}
}  // namespace

std::vector<std::string> dateiListe(const Spieldaten& d, const std::string& pfadRoh, const std::string& endung) {
    // FS_ListFilteredFiles: Suchpfade von der hoechsten Prioritaet abwaerts -
    // je Spielordner zuerst die losen Dateien (Sys_ListFiles), dann die pk3
    // rueckwaerts (paksort, jede vorne eingehaengt) in Archivreihenfolge;
    // FS_AddFileToList nimmt jeden Namen (Gross/Klein egal) nur einmal.
    std::string pfad = klein(pfadRoh);
    while (!pfad.empty() && pfad.back() == '/') { pfad.pop_back(); }
    const int pfadTiefe = pfad.empty() ? -1 : tiefe(pfad);
    std::vector<std::string> v;
    std::set<std::string> gesehen;
    auto dazu = [&](const std::string& n) {
        if (gesehen.insert(klein(n)).second) { v.push_back(n); }
    };
    for (auto o = d.ordner.rbegin(); o != d.ordner.rend(); ++o) {
        if (!o->directory.empty()) {
            std::error_code ec;
            const std::filesystem::path dir = utf8Pfad(o->directory) / utf8Pfad(pfadRoh);
            std::vector<std::string> lose;
            if (std::filesystem::is_directory(dir, ec)) {
                for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
                    const std::u8string u = e.path().filename().u8string();
                    const std::string n(u.begin(), u.end());
                    if (endung == "/") {
                        if (e.is_directory(ec)) { lose.push_back(n); }
                    } else if (e.is_regular_file(ec) && (endung.empty() || endetMitOhneFall(n, endung))) {
                        lose.push_back(n);
                    }
                }
            }
            std::sort(lose.begin(), lose.end(), [](const std::string& a, const std::string& b) { return klein(a) < klein(b); });
            for (const std::string& n : lose) { dazu(n); }
        }
        for (auto a = o->archives.rbegin(); a != o->archives.rend(); ++a) {
            const bool ordnerListe = endung == "/";
            const std::size_t n = ordnerListe ? a->directories.size() : a->entries.size();
            for (std::size_t i = 0; i < n; ++i) {
                const std::string& name = ordnerListe ? a->directories[i] : a->entries[i].name;
                const std::string kl = klein(name);
                const int t = tiefe(kl);
                if (!pfad.empty() && (kl.size() <= pfad.size() || kl.compare(0, pfad.size(), pfad) != 0 || kl[pfad.size()] != '/')) { continue; }
                if ((t - pfadTiefe) > 2) { continue; }
                if (!endung.empty() && !endetMitOhneFall(kl, endung)) { continue; }
                std::string rest = name.substr(pfad.empty() ? 0 : pfad.size() + 1);
                if (ordnerListe) {
                    if (rest.empty()) { continue; }   // "models/players/" selbst: leerer Name
                    rest.pop_back();                  // "kyle/" -> "kyle"
                }
                dazu(rest);
            }
        }
    }
    return v;
}

void FeederDaten::baue() {
    gebaut = true;
    spezies.clear();
    sprachen.clear();
    mods.clear();
    karten.clear();
    koepfe.clear();
    demos.clear();
    filme.clear();
    kraefte.clear();
    spielstaende.clear();
    spieltypen.clear();
    joinSpieltypen.clear();
    bots.clear();
    kartenDatei.clear();
    mdShop.clear();
    mdShopDa = false;
    saberEinhand.clear();
    saberStab.clear();
    saberEinhandNamen.clear();
    saberStabNamen.clear();
    mdMpFiguren.clear();   // MD9OD: die Figurenwahl des MP haengt an den Spieldaten - beim naechsten Gebrauch neu bestimmen
    mdMpFigurenDa = false;
    if (daten == nullptr) { return; }
    const Spieldaten& d = *daten;
    if (spiel == Spiel::MD) { mdShopDa = d.lies("ext_data/md_shop.dat", mdShop); }   // Shop_LoadItems (MD 9)
    // UI_BuildPlayerModel_List (SP und MP gleich aufgebaut)
    for (const std::string& dir : dateiListe(d, "models/players", "/")) {
        if (dir == "." || dir == "..") { continue; }
        std::string choice;
        if (!d.lies("models/players/" + dir + "/PlayerChoice.txt", choice)) { continue; }
        Spezies s;
        s.name = dir;
        // UI_ParseColorData
        Woerter w(choice);
        while (true) {
            const std::string shader = w.naechstes(true);
            if (shader.empty()) { break; }
            if (w.naechstes(true) != "{") { break; }
            std::string aktion;
            bool ok = true;
            while (true) {
                const std::string x = w.naechstes(true);
                if (x.empty()) {
                    ok = false;
                    break;
                }
                if (x == "}") { break; }
                aktion += x + " ";
            }
            if (!ok) { break; }
            s.farbShader.push_back(shader);
            s.farbAktion.push_back(aktion);
        }
        int teile = 0;
        for (const std::string& f : dateiListe(d, "models/players/" + dir, ".skin")) {
            const std::string skin = ohneEndung(f);
            // IsImageFile: icon_<skin>.jpg, sonst .png, sonst .tga
            const std::string ic = "models/players/" + dir + "/icon_" + skin;
            if (!d.gibt(ic + ".jpg") && !d.gibt(ic + ".png") && !d.gibt(ic + ".tga")) { continue; }
            const std::string k = klein(skin);
            if (k.compare(0, 5, "head_") == 0) {
                s.kopf.push_back(skin);
                teile |= 1;
            } else if (k.compare(0, 6, "torso_") == 0) {
                s.rumpf.push_back(skin);
                teile |= 2;
            } else if (k.compare(0, 6, "lower_") == 0) {
                s.beine.push_back(skin);
                teile |= 4;
            }
        }
        if (teile != 7) { continue; }   // nicht fuer jeden Teil eine Haut
        spezies.push_back(s);
    }
    // UI_LoadLanguages (SE_GetNumLanguages): die Ordner unter strings/
    for (const std::string& s : dateiListe(d, "strings", "/")) { sprachen.push_back(s); }
    // UI_LoadMods (FS_GetFileList("$modlist")): Ordner neben base mit description.txt
    if (!basisOrdner.empty()) {
        std::error_code ec;
        std::vector<std::string> ord;
        for (const auto& e : std::filesystem::directory_iterator(basisOrdner, ec)) {
            if (!e.is_directory(ec)) { continue; }
            const std::u8string u = e.path().filename().u8string();
            const std::string n(u.begin(), u.end());
            if (klein(n) == "base") { continue; }
            ord.push_back(n);
        }
        std::sort(ord.begin(), ord.end(), [](const std::string& a, const std::string& b) { return klein(a) < klein(b); });
        for (const std::string& n : ord) {
            const std::filesystem::path dir = utf8Pfad(basisOrdner) / utf8Pfad(n);
            bool hatPk3 = false;
            for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
                hatPk3 = hatPk3 || endetMitOhneFall(e.path().filename().string(), ".pk3");
            }
            if (!hatPk3) { continue; }   // FS_GetModList: nur Ordner mit pk3
            std::string beschr;
            std::FILE* f = std::fopen((dir / "description.txt").string().c_str(), "rb");
            if (f != nullptr) {
                char buf[256] = {};
                const std::size_t n2 = std::fread(buf, 1, sizeof(buf) - 1, f);
                std::fclose(f);
                beschr.assign(buf, n2);
                while (!beschr.empty() && (beschr.back() == '\n' || beschr.back() == '\r')) { beschr.pop_back(); }
            }
            mods.emplace_back(n, beschr);
        }
    }
    // Spielstaende (SP ReadSaveDirectory): saves/*.sav der Spielordner
    for (const std::string& o : ordner) {
        std::error_code ec;
        const std::filesystem::path dir = std::filesystem::path(o) / "saves";
        std::vector<std::pair<std::string, std::string>> st;
        for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
            if (!e.is_regular_file(ec) || !endetMitOhneFall(e.path().filename().string(), ".sav")) { continue; }
            const auto zeit = std::chrono::clock_cast<std::chrono::system_clock>(e.last_write_time(ec));
            const std::time_t tt = std::chrono::system_clock::to_time_t(zeit);
            std::tm tm{};
#if defined(_WIN32)
            (void)localtime_s(&tm, &tt);
#else
            (void)localtime_r(&tt, &tm);
#endif
            char buf[64];
            std::strftime(buf, sizeof(buf), "%m/%d/%Y %H:%M", &tm);
            st.emplace_back(ohneEndung(e.path().filename().string()), buf);
        }
        std::sort(st.begin(), st.end());
        for (auto& s : st) { spielstaende.push_back(s); }
    }
    if (dialekt == Dialekt::MP) {
        // UI_LoadArenas: scripts/*.arena, je { map ... longname ... type ... }
        std::vector<std::string> arenen = dateiListe(d, "scripts", ".arena");
        // rc608: Jedi Outcast hat fast alle in scripts/arenas.txt (die Kartenliste blieb leer)
        if (spiel == Spiel::JK2) { arenen.insert(arenen.begin(), "arenas.txt"); }
        for (const std::string& f : arenen) {
            std::string t;
            if (!d.lies("scripts/" + f, t)) { continue; }
            Woerter w(t);
            while (true) {
                const std::string tok = w.naechstes(true);
                if (tok != "{") { break; }
                std::string map, lang, typ;
                while (true) {
                    const std::string k = w.naechstes(true);
                    if (k.empty() || k == "}") { break; }
                    bool umbruch = false;
                    std::string val = w.naechstes(false, &umbruch);
                    if (val.empty()) { val = "<NULL>"; }
                    if (klein(k) == "map") { map = val; }
                    else if (klein(k) == "longname") { lang = val; }
                    else if (klein(k) == "type") { typ = val; }
                }
                // typeBits: ohne type FFA + Jedi Master; "ffa" = FFA, Team, Jedi Master
                karten.emplace_back(lang.empty() ? map : lang, typ.empty() || typ.find("ffa") != std::string::npos ? "1" : "0");
                kartenDatei.push_back(map);
            }
        }
        // UI_BuildQ3Model_List (M5 1:1): je <ordner>/*.skin der Teil ab dem ersten '_' ("model_default"
        // -> "_default"), gilt, wenn icon_<rest>.jpg/.png/.tga da ist (bIsImageFile); Name "<ordner>/<rest>",
        // ohne Doppelte, hoechstens MAX_Q3PLAYERMODELS (1024)
        for (const std::string& dir : dateiListe(d, "models/players", "/")) {
            if (dir == "." || dir == "..") { continue; }
            for (const std::string& f : dateiListe(d, "models/players/" + dir, ".skin")) {
                std::string skin = ohneEndung(f);
                const std::size_t u = skin.find('_');
                if (u != std::string::npos) { skin = skin.substr(u); }
                if (skin.size() < 2) { continue; }
                const std::string ic = "models/players/" + dir + "/icon_" + skin.substr(1);
                if (!d.gibt(ic + ".jpg") && !d.gibt(ic + ".png") && !d.gibt(ic + ".tga")) { continue; }
                if (skin[0] == '_') { skin[0] = '/'; }
                const std::string name = dir + skin;
                if (std::any_of(koepfe.begin(), koepfe.end(), [&](const std::string& k) { return klein(k) == klein(name); })) { continue; }
                koepfe.push_back(name);
                if (koepfe.size() >= 1024) { break; }
            }
            if (koepfe.size() >= 1024) { break; }
        }
        // UI_ParseGameInfo("ui/jamp/gameinfo.txt", Jedi Outcast ui/jk2mp/gameinfo.txt): gametypes und
        // joingametypes { { "Name" gtEnum } ... } (GameType_Parse)
        std::string gi;
        if (d.lies(spiel == Spiel::JK2 ? "ui/jk2mp/gameinfo.txt" : "ui/jamp/gameinfo.txt", gi)) {
            Woerter w(gi);
            for (std::string tok = w.naechstes(true); !tok.empty(); tok = w.naechstes(true)) {
                const std::string t = klein(tok);
                if (t != "gametypes" && t != "joingametypes") { continue; }
                auto& liste = t == "gametypes" ? spieltypen : joinSpieltypen;
                liste.clear();
                if (w.naechstes(true) != "{") { break; }
                for (std::string x = w.naechstes(true); x == "{"; x = w.naechstes(true)) {
                    const std::string name = w.naechstes(true);
                    const int gt = std::atoi(w.naechstes(true).c_str());
                    liste.emplace_back(name, gt);
                    if (w.naechstes(true) != "}") { break; }
                }
            }
        }
        // UI_LoadBots: botfiles/bots.txt (g_botsFile leer), dann scripts/*.bot; je { ... name <x> ... }
        auto botsAus = [&](const std::string& pfad) {
            std::string t;
            if (!d.lies(pfad, t)) { return; }
            Woerter w(t);
            for (std::string tok = w.naechstes(true); tok == "{"; tok = w.naechstes(true)) {
                std::string name;
                for (std::string k = w.naechstes(true); !k.empty() && k != "}"; k = w.naechstes(true)) {
                    const std::string v = w.naechstes(false);
                    if (klein(k) == "name") { name = v; }
                }
                bots.push_back(name.empty() ? std::string("Kyle") : name);   // UI_GetBotNameByNumber: ohne name "Kyle"
            }
        };
        botsAus("botfiles/bots.txt");
        for (const std::string& f : dateiListe(d, "scripts", ".bot")) { botsAus("scripts/" + f); }
        // M7: WP_SaberLoadParms (alle ext_data/sabers/*.sab hintereinander) und WP_SaberGetHiltInfo: jeder
        // Name mit "{" in einer folgenden Zeile, ohne notInMP; twoHanded -> Stab-Liste (je MAX_SABER_HILTS - 1)
        std::string parms;
        if (spiel == Spiel::MD) {
            // MD9OD: Movie Duels MP laedt seine Saebel aus ext_data/MD_MP_SABERS (md9 codemp/game/bg_saberLoad.c:3416-3450; je
            // Datei ein Zeilenende dahinter) und sortiert sie nach eigenen Regeln (saberListenMdMp)
            for (const std::string& f : dateiListe(d, "ext_data/MD_MP_SABERS", ".sab")) {
                std::string t;
                if (d.lies("ext_data/MD_MP_SABERS/" + f, t)) { parms += t + "\n"; }
            }
            saberListenMdMp(parms, saberEinhandNamen, saberEinhand, saberStabNamen, saberStab);
        } else {
            for (const std::string& f : dateiListe(d, "ext_data/sabers", ".sab")) {
                std::string t;
                if (d.lies("ext_data/sabers/" + f, t)) { parms += t; }
            }
            saberListen(parms, saberEinhand, saberStab);
        }
        for (const std::string& f : dateiListe(d, "demos", ".dm_26")) { demos.push_back(ohneEndung(f)); }   // UI_LoadDemos
        for (const std::string& f : dateiListe(d, "video", ".roq")) { filme.push_back(ohneEndung(f)); }     // UI_LoadMovies
        kraefte.emplace_back("Custom");   // UI_LoadForceConfig_List: [0] immer "custom"
        for (const std::string& f : dateiListe(d, "forcecfg/light", ".fcf")) { kraefte.push_back(ohneEndung(f)); }
    }
}

int FeederDaten::speziesIndex(const std::string& modell) const {
    int i = 0;
    for (std::size_t k = 0; k < spezies.size(); ++k) {
        if (klein(spezies[k].name) != klein(modell)) { continue; }
        i = static_cast<int>(k);
        if (dialekt == Dialekt::MP) { break; }   // MP: break; SP: Schleife laeuft weiter
    }
    return i;
}

std::vector<FeederEintrag> FeederDaten::eintraege(float feeder, int sp, int titel) const {
    std::vector<FeederEintrag> r;
    auto zeile = [&](std::string a, std::string bild = {}) {
        FeederEintrag e;
        e.spalten.push_back(std::move(a));
        e.bild = std::move(bild);
        r.push_back(std::move(e));
    };
    const int f = static_cast<int>(feeder);
    if (static_cast<float>(f) != feeder) { return r; }
    const Spezies* s = (sp >= 0 && static_cast<std::size_t>(sp) < spezies.size()) ? &spezies[static_cast<std::size_t>(sp)] : nullptr;
    auto haeute = [&](const std::vector<std::string>& v) {
        if (s == nullptr) { return; }
        for (const std::string& h : v) {
            // UI_FeederItemText: *handle = icon_<skin>.jpg
            FeederEintrag e;
            e.spalten.push_back(h);
            e.spaltenBild.push_back("models/players/" + s->name + "/icon_" + h + ".jpg");
            e.bild = e.spaltenBild.back();   // UI_FeederItemImage
            r.push_back(std::move(e));
        }
    };
    auto farben = [&]() {
        if (s == nullptr) { return; }
        for (const std::string& c : s->farbShader) {
            FeederEintrag e;
            e.spalten.push_back(c);
            e.spaltenBild.push_back(c);
            e.bild = c;
            r.push_back(std::move(e));
        }
    };
    auto moves = [&]() {
        const auto& m = moveDaten();
        const auto t = static_cast<std::size_t>(std::clamp(titel, 0, static_cast<int>(m.size()) - 1));
        for (const char* x : m[t]) { zeile(x); }
    };
    auto modListe = [&]() {
        for (const auto& [n, b] : mods) { zeile(b.empty() ? n : b); }
    };
    if (dialekt == Dialekt::SP) {
        switch (f) {
            case feeder_sp::SAVEGAMES:
                for (const auto& [n, dt] : spielstaende) {
                    FeederEintrag e;
                    e.spalten = {n, dt};
                    r.push_back(e);
                }
                break;
            case feeder_sp::MOVES: moves(); break;
            case feeder_sp::MOVES_TITLES:
                for (const char* x : kMoveTitel) { zeile(x); }
                break;
            case feeder_sp::PLAYER_SPECIES:
                for (const Spezies& x : spezies) { zeile(x.name); }
                break;
            case feeder_sp::LANGUAGES:
                if (spiel != Spiel::JK2) {   // JK2_MODE: NULL
                    for (const std::string& x : sprachen) { zeile(x); }
                }
                break;
            case feeder_sp::PLAYER_SKIN_HEAD: haeute(s != nullptr ? s->kopf : std::vector<std::string>{}); break;
            case feeder_sp::PLAYER_SKIN_TORSO: haeute(s != nullptr ? s->rumpf : std::vector<std::string>{}); break;
            case feeder_sp::PLAYER_SKIN_LEGS: haeute(s != nullptr ? s->beine : std::vector<std::string>{}); break;
            case feeder_sp::COLORCHOICES: farben(); break;
            case feeder_sp::MODS: modListe(); break;
            default: break;
        }
        if (spiel == Spiel::MD) { mdEintraege(f, r); }
        return r;
    }
    switch (f) {
        case feeder_mp::MAPS:   // nur Einzelspieler-Karten (GT_SINGLE_PLAYER): keine Arena traegt das
            break;
        case feeder_mp::ALLMAPS:
            for (const auto& [n, ffa] : karten) {
                if (ffa == "1") { zeile(n); }
            }
            break;
        case feeder_mp::Q3HEADS:
            // UI_SelectedTeamHead: nur Koepfe mit "/default" (uiSkinColor TEAM_FREE beim Start)
            for (const std::string& k : koepfe) {
                if (k.find("/default") == std::string::npos) { continue; }
                const std::size_t p = k.rfind('/');
                const std::string dir = p == std::string::npos ? k : k.substr(0, p);
                const std::string skin = p == std::string::npos ? "default" : k.substr(p + 1);
                zeile(k, "models/players/" + dir + "/icon_" + skin + ".jpg");
            }
            break;
        case feeder_mp::MODS: modListe(); break;
        case feeder_mp::DEMOS:
            for (const std::string& x : demos) { zeile(x); }
            break;
        case feeder_mp::CINEMATICS:
            for (const std::string& x : filme) { zeile(x); }
            break;
        case feeder_mp::FORCECFG:
            for (const std::string& x : kraefte) { zeile(x); }
            break;
        case feeder_mp::PLAYER_SPECIES:
            for (const Spezies& x : spezies) { zeile(x.name); }
            break;
        case feeder_mp::PLAYER_SKIN_HEAD: haeute(s != nullptr ? s->kopf : std::vector<std::string>{}); break;
        case feeder_mp::PLAYER_SKIN_TORSO: haeute(s != nullptr ? s->rumpf : std::vector<std::string>{}); break;
        case feeder_mp::PLAYER_SKIN_LEGS: haeute(s != nullptr ? s->beine : std::vector<std::string>{}); break;
        case feeder_mp::COLORCHOICES: farben(); break;
        case feeder_mp::SABER_SINGLE_INFO:   // M7: UI_SaberProperNameForSaber ("@" ueber SE_GetStringTextString)
            for (const std::string& x : saberEinhand) { zeile(!x.empty() && x[0] == '@' && se ? se(x.substr(1)) : x); }
            break;
        case feeder_mp::SABER_STAFF_INFO:
            for (const std::string& x : saberStab) { zeile(!x.empty() && x[0] == '@' && se ? se(x.substr(1)) : x); }
            break;
        case feeder_mp::PLAYER_LIST:   // M7: uiInfo.playerNames (Beispiel: Spielername und zwei Bots)
            for (const char* x : {"Padawan", "Kyle", "Jan"}) { zeile(x); }
            break;
        case feeder_mp::MOVES: moves(); break;
        case feeder_mp::MOVES_TITLES:
            for (const char* x : kMoveTitel) { zeile(x); }
            break;
        case feeder_mp::LANGUAGES:   // MP UI_FeederItemText: return 0 (nichts zu zeichnen)
            for (std::size_t i = 0; i < sprachen.size(); ++i) {
                FeederEintrag e;
                r.push_back(e);
            }
            break;
        default:   // Server, Spieler, Siege ...: ohne laufendes Spiel leer
            if (spiel == Spiel::MD) { mdMpEintraege(f, r); }
            break;
    }
    return r;
}

// MD9OD: die Listen von Movie Duels MP (md9 codemp/ui/ui_main.c UI_FeederCount :10233-10250 und :10439, UI_FeederItemText
// :10540-10560 und :10935-10942)
void FeederDaten::mdMpEintraege(int f, std::vector<FeederEintrag>& r) const {
    auto eintrag = [&](std::string text) {
        FeederEintrag x;
        x.spalten.push_back(std::move(text));
        r.push_back(std::move(x));
    };
    auto eigenname = [&](const std::string& x) { return !x.empty() && x[0] == '@' && se ? se(x.substr(1)) : x; };
    // MD_BuildSaberHiltList (:7108-7140): erst die Zeilen der Tabelle, deren Saebel geladen ist (MD_HiltLoaded, ohne
    // Gross/Klein), mit dem Text der Tabelle; dann die geladenen Saebel, die in der Tabelle fehlen, mit ihrem eigenen Namen
    // (UI_SaberProperNameForSaber, leer: der Saebelname). Hoechstens MAX_SABER_HILTS (512, codemp/ui/ui_local.h:42).
    auto griffe = [&](const MdGriff* tab, std::size_t n, const std::vector<std::string>& namen, const std::vector<std::string>& eigen) {
        constexpr std::size_t kMax = 512;
        std::size_t anzahl = 0;
        for (std::size_t i = 0; i < n && anzahl < kMax; ++i) {
            const bool geladen = std::any_of(namen.begin(), namen.end(), [&](const std::string& x) { return klein(x) == klein(tab[i].griff); });
            if (!geladen) { continue; }
            const std::string name = tab[i].name;
            std::string text;
            if (!name.empty() && name[0] == '@') {
                text = se ? se(name.substr(1)) : name;
            } else {
                for (std::size_t k = 0; k < namen.size() && k < eigen.size(); ++k) {
                    if (klein(namen[k]) == klein(tab[i].griff)) {
                        text = eigenname(eigen[k]);
                        break;
                    }
                }
                if (text.empty()) { text = tab[i].griff; }
            }
            eintrag(text);
            ++anzahl;
        }
        for (std::size_t k = 0; k < namen.size() && anzahl < kMax; ++k) {
            bool inTabelle = false;
            for (std::size_t i = 0; i < n && !inTabelle; ++i) { inTabelle = klein(namen[k]) == klein(tab[i].griff); }
            if (inTabelle) { continue; }
            std::string text = k < eigen.size() ? eigenname(eigen[k]) : std::string();
            if (text.empty()) { text = namen[k]; }
            eintrag(text);
            ++anzahl;
        }
    };
    // die Figurenwahl: charMD (gefiltert), uiEra = 0, uiModelIndex = 0 wie nach dem Start
    auto figurBild = [](int zeile) {   // MD_FeederItemImage: gfx/menus/charactermenuicons/<icon, sonst npc>
        const MdFigur& m = kMdMpFiguren[zeile];
        return std::string("gfx/menus/charactermenuicons/") + (m.icon[0] != 0 ? m.icon : m.npc);
    };
    auto bildEintrag = [&](std::string bild) {
        FeederEintrag x;
        x.spalten.emplace_back();
        x.bild = std::move(bild);
        r.push_back(std::move(x));
    };
    switch (f) {
        case feeder_mp::MD_MODELS:
        case feeder_mp::MD_VARIANTS: {
            mdMpFigurenBauen();
            const std::vector<MdMpZeile>& t = mdMpFiguren;
            const int n = static_cast<int>(t.size());   // NO_OF_MD_MODELS = mdNumModels
            constexpr int uiEra = 0, uiModelIndex = 0;
            // MD_BG_GenerateEraIndexes (:192-205)
            std::array<int, kMdEpochenZahl + 1> ei{};
            int era = 0;
            for (int i = 0; i < n; ++i) {
                while (era < kMdEpochenZahl && kMdMpFiguren[t[static_cast<std::size_t>(i)].zeile].era > era) {
                    ++era;
                    ei[static_cast<std::size_t>(era)] = i;
                }
            }
            const auto sub = [&](int i) { return i >= 0 && i < n && t[static_cast<std::size_t>(i)].subDiv; };   // dahinter: leere Zeilen
            if (f == feeder_mp::MD_MODELS) {
                int anzahl = 0;   // MD_FeederCount (:326-337)
                for (int i = ei[uiEra]; i < ei[uiEra + 1]; ++i) { anzahl += sub(i) ? 0 : 1; }
                for (int index = 0; index < anzahl; ++index) {
                    // MD_UI_SelectedTeamHead_SubDivs (:224-256); ohne Treffer bleibt actual 0
                    int actual = 0;
                    int c = 0;
                    for (int i = ei[uiEra]; i < ei[uiEra + 1]; ++i) {
                        if (!sub(i)) {
                            for (int k = 1; k < n; ++k) {
                                if (sub(i + k)) {
                                    --c;
                                } else {
                                    break;
                                }
                            }
                        }
                        if (c == index) {
                            while (sub(i)) { --i; }
                            actual = i;
                            break;
                        }
                        ++c;
                    }
                    // MD_FeederItemImage (:341-370): nur Zeilen der Epoche haben ein Bild
                    bildEintrag(actual >= ei[uiEra] && actual < ei[uiEra + 1] && actual < n ? figurBild(t[static_cast<std::size_t>(actual)].zeile) : std::string());
                }
            } else {
                int varianten = 1;   // MD_VariantCount (:259-269)
                for (int i = 1; uiModelIndex + i < n; ++i) {
                    if (!sub(uiModelIndex + i)) {
                        varianten = i;
                        break;
                    }
                }
                for (int index = 0; index < varianten; ++index) {
                    const int i = uiModelIndex + index;
                    bildEintrag(i < n ? figurBild(t[static_cast<std::size_t>(i)].zeile) : std::string());
                }
            }
            break;
        }
        case feeder_mp::HOLOCRON_LIST:   // uiInfo.holocronNames (:12707-12717)
            for (const char* n : {"Push", "Pull", "Speed", "Grip", "Lightning", "Rage", "Protect", "Absorb", "Heal", "Sight"}) { eintrag(n); }
            break;
        case feeder_mp::MD_FACTION:   // eraNames (codemp/ui/ui_mdchars.h:30-39, dieselben acht wie im SP)
            for (const char* n : kMdEpochen) { eintrag(n); }
            break;
        case feeder_mp::SINGLE_SABER_HILTS: griffe(kMdMpEinhandGriffe, std::size(kMdMpEinhandGriffe), saberEinhandNamen, saberEinhand); break;
        case feeder_mp::STAFF_SABER_HILTS: griffe(kMdMpStabGriffe, std::size(kMdMpStabGriffe), saberStabNamen, saberStab); break;
        default: break;
    }
}

// M7: Movie Duels FEEDER_MD_FACTION .. FEEDER_STAFF_SABER_HILTS (code/ui/ui_main.cpp UI_FeederCount,
// UI_FeederItemText, UI_FeederItemImage) mit uiEra = 0, uiModelIndex = 0 wie nach dem Start
void FeederDaten::mdEintraege(int f, std::vector<FeederEintrag>& r) const {
    const auto e = mdEpochenIndex();
    constexpr int uiEra = 0, uiModelIndex = 0;
    auto bild = [](int i) {   // gfx/menus/charactermenuicons/<icon, sonst npc>
        const MdFigur& m = kMdFiguren[i];
        return std::string("gfx/menus/charactermenuicons/") + (m.icon[0] == 0 ? m.npc : m.icon);
    };
    auto eintrag = [&](std::string text, std::string b = {}) {
        FeederEintrag x;
        x.spalten.push_back(std::move(text));
        x.bild = std::move(b);
        r.push_back(std::move(x));
    };
    switch (f) {
        case 0x54:   // FEEDER_MD_FACTION
            for (const char* n : kMdEpochen) { eintrag(n); }
            break;
        case 0x55: {   // FEEDER_MD_MODELS: Figuren der Epoche ohne die Unterteilungen (MD_UI_SelectedTeamHead_SubDivs)
            int anzahl = e[uiEra + 1] - e[uiEra];
            for (int i = 0; i < e[uiEra + 1] - e[uiEra]; ++i) {
                if (kMdFiguren[e[uiEra] + i].subDiv) { --anzahl; }
            }
            for (int index = 0; index < anzahl; ++index) {
                int c = 0;
                for (int i = e[uiEra]; i < e[uiEra + 1]; ++i) {
                    if (!kMdFiguren[i].subDiv) {
                        for (int k = 1; k < kMdFigurenZahl && i + k < kMdFigurenZahl; ++k) {
                            if (!kMdFiguren[i + k].subDiv) { break; }
                            --c;
                        }
                    }
                    if (c == index) {
                        while (i > 0 && kMdFiguren[i].subDiv) { --i; }
                        eintrag("", bild(i));
                        break;
                    }
                    ++c;
                }
            }
            break;
        }
        case 0x56: {   // FEEDER_MD_VARIANTS: die gewaehlte Figur und ihre Unterteilungen
            int anzahl = 1;
            for (int i = 1; i < kMdFigurenZahl && uiModelIndex + i < kMdFigurenZahl; ++i) {
                if (!kMdFiguren[uiModelIndex + i].subDiv) {
                    anzahl = i;
                    break;
                }
            }
            for (int index = 0; index < anzahl; ++index) {
                const int i = e[uiEra] + index + uiModelIndex - e[uiEra];   // MD_UI_SelectedTeamHead + Versatz
                if (i >= uiModelIndex && i < uiModelIndex + anzahl) { eintrag("", bild(i)); }
            }
            break;
        }
        case 0x57:   // FEEDER_DUEL_MAPS
            for (const MdDuellKarte& k : kMdDuellKarten) { eintrag(k.name); }
            break;
        case 0x58:   // FEEDER_SINGLE_SABER_HILTS
            for (const MdGriff& g : kMdEinhandGriffe) { eintrag(g.name); }
            break;
        case 0x59:   // FEEDER_STAFF_SABER_HILTS
            for (const MdGriff& g : kMdStabGriffe) { eintrag(g.name); }
            break;
        default: break;
    }
}

int FeederDaten::art(float feeder) const {
    const int f = static_cast<int>(feeder);
    if (static_cast<float>(f) != feeder) { return 0; }
    if (dialekt == Dialekt::SP) {
        switch (f) {
            case feeder_sp::SAVEGAMES:
            case feeder_sp::MODS:
            case feeder_sp::PLAYER_SPECIES:
            case feeder_sp::PLAYER_SKIN_HEAD:
            case feeder_sp::PLAYER_SKIN_TORSO:
            case feeder_sp::PLAYER_SKIN_LEGS:
            case feeder_sp::COLORCHOICES:
            case feeder_sp::MOVES:
            case feeder_sp::MOVES_TITLES:
            case feeder_sp::LANGUAGES: return 1;
            default: return (spiel == Spiel::MD && f >= 0x54 && f <= 0x59) ? 1 : 0;
        }
    }
    switch (f) {
        case feeder_mp::PLAYER_LIST: return 2;   // nur im laufenden Spiel gefuellt: Beispielnamen
        case feeder_mp::MAPS:
        case feeder_mp::SERVERS:   // leer bis zur Abfrage (wie im Hauptmenue)
        case feeder_mp::ALLMAPS:
        case 0x05:                 // FEEDER_REDTEAM_LIST
        case 0x06:                 // FEEDER_BLUETEAM_LIST
        case 0x08:                 // FEEDER_TEAM_LIST
        case feeder_mp::MODS:
        case feeder_mp::DEMOS:
        case 0x0b:                 // FEEDER_SCOREBOARD
        case feeder_mp::Q3HEADS:
        case 0x0d:                 // FEEDER_SERVERSTATUS: leer bis zur Abfrage
        case 0x0e:                 // FEEDER_FINDPLAYER: leer bis zur Suche
        case feeder_mp::CINEMATICS:
        case feeder_mp::FORCECFG:
        case 0x11:                 // FEEDER_SIEGE_TEAM1/2: ohne Siege-Partie leer
        case 0x12:
        case feeder_mp::PLAYER_SPECIES:
        case feeder_mp::PLAYER_SKIN_HEAD:
        case feeder_mp::PLAYER_SKIN_TORSO:
        case feeder_mp::PLAYER_SKIN_LEGS:
        case feeder_mp::COLORCHOICES:
        case 0x24:                 // FEEDER_SIEGE_BASE_CLASS / _CLASS_WEAPONS/_INVENTORY/_FORCE: ohne Klasse leer
        case 0x25:
        case 0x26:
        case 0x27:
        case feeder_mp::LANGUAGES:
        case feeder_mp::MOVES:
        case feeder_mp::MOVES_TITLES:
        case feeder_mp::SABER_SINGLE_INFO:
        case feeder_mp::SABER_STAFF_INFO: return 1;
        default:
            // MD9OD: Movie Duels MP - Holocron-Liste, Epochen, Figurenwahl, Griffe
            if (spiel == Spiel::MD && (f == feeder_mp::HOLOCRON_LIST || f == feeder_mp::MD_FACTION || f == feeder_mp::MD_MODELS ||
                                       f == feeder_mp::MD_VARIANTS || f == feeder_mp::SINGLE_SABER_HILTS || f == feeder_mp::STAFF_SABER_HILTS)) {
                return 1;
            }
            return (f >= 0x18 && f <= 0x23) ? 1 : 0;   // FEEDER_TEAM1/2_*: Siege-Klassen der Partie
    }
}

void saberListen(const std::string& parms, std::vector<std::string>& einhand, std::vector<std::string>& stab) {
    einhand.clear();
    stab.clear();
    SaberText st{parms};
    while (!st.ende()) {
        const std::string name = st.wort(true);
        if (name.empty()) { continue; }
        st.zeilenRest();
        if (st.wort(true) != "{") { continue; }
        const std::string nichtMp = saberParm(parms, name, "notInMP");
        if (!nichtMp.empty() && std::atoi(nichtMp.c_str()) != 0) {
            st.klammerBlock();
            continue;
        }
        // UI_SaberProperNameForSaber: "name" ("@" = StringEd)
        const std::string proper = saberParm(parms, name, "name");
        const std::string zwei = saberParm(parms, name, "twoHanded");
        auto& liste = (!zwei.empty() && std::atoi(zwei.c_str()) != 0) ? stab : einhand;
        if (liste.size() < 255) { liste.push_back(proper); }   // MAX_SABER_HILTS 256, NULL-Ende
        st.klammerBlock();
    }
}

// ============================================================================
// MD9OD: Movie Duels MP - welche Figuren die Figurenwahl zeigt. Das Menue bietet an, was der Server spielen laesst
// (MD_CharModelSupported, md9 codemp/ui/ui_main.c:95-141): kein gesperrtes Modell (BG_ModelBlocked), eine model.glm, und
// entweder bleibt die glm auf einem Humanoid-Satz (BG_ModelUsesHumanoidGLA) oder das Modell hat ein eigenes Skelett
// (BG_ModelSkeletonFlags), das die Klasse des Modells benutzen darf (BG_ClassModelBotclass, BG_ClassSkeletonOk).
// Gelesen werden nur die Koepfe von model.glm und der .gla (Spieldaten::liesAnfang).
// ============================================================================
namespace {

constexpr int SKELF_OWN = 0x0001, SKELF_RHAND = 0x0002, SKELF_LHAND = 0x0004, SKELF_HEAD = 0x0008, SKELF_MOTION = 0x0010, SKELF_LLUMBAR = 0x0020,
              SKELF_ULUMBAR = 0x0040, SKELF_CRANIUM = 0x0080, SKELF_FULL = 0x0100;   // codemp/game/bg_public.h:2263-2271
constexpr std::size_t kQPath = 64;   // MAX_QPATH

char kleinZ(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c | 0x20) : c; }
bool gleichQ(const std::string& a, const std::string& b) {   // Q_stricmp == 0
    if (a.size() != b.size()) { return false; }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (kleinZ(a[i]) != kleinZ(b[i])) { return false; }
    }
    return true;
}
// Q_IsColorString (shared/qcommon/q_color.h:16): '^' und eine Ziffer
bool farbcode(const std::string& s, std::size_t i) { return s[i] == '^' && i + 1 < s.size() && s[i + 1] >= '0' && s[i + 1] <= '9'; }

// der Ordner einer Modell-Zeichenkette: bis '/', '\' oder '|', ohne Farbcodes (bg_skeleton.c:316-326, bg_misc.c:4214-4224)
std::string modellOrdner(const std::string& model) {
    std::string f;
    for (std::size_t i = 0; i < model.size() && model[i] != '/' && model[i] != '\\' && model[i] != '|' && f.size() < kQPath - 1; ++i) {
        if (farbcode(model, i)) {
            ++i;
            continue;
        }
        f += model[i];
    }
    return f;
}

// Com_sprintf / Q_strncpyz in ein char[MAX_QPATH]: was nicht passt, faellt weg
std::string qpfad(std::string s) {
    if (s.size() > kQPath - 1) { s.resize(kQPath - 1); }
    return s;
}

// BG_ClassModelHas (bg_classmodel.c:32-78): das Muster irgendwo im Namen, ohne Gross/Klein; ein '^' im Namen ueberspringt drei Zeichen
bool klasseHat(const std::string& hay, const std::string& needle) {
    for (std::size_t s0 = 0; s0 < hay.size(); ++s0) {
        std::size_t h = s0, n = 0;
        if (kleinZ(hay[h]) != kleinZ(needle.empty() ? '\0' : needle[0])) { continue; }
        while (h < hay.size() && n < needle.size()) {
            if (hay[h] == '^') {
                for (int i = 0; i < 3; ++i) {
                    if (h < hay.size()) { ++h; }
                }
                continue;
            }
            if (kleinZ(hay[h]) != kleinZ(needle[n])) { break; }
            ++h;
            ++n;
        }
        if (n >= needle.size()) { return true; }
    }
    return false;
}

// BG_ModelBlocked (bg_classmodel.c:80-98)
bool modellGesperrt(const std::string& model) {
    static constexpr const char* kGesperrt[] = {"model_siege", "atst", "lambdashuttle", "marka_ragnos", "probe", "rocks", "sand_creature", "sentry",
                                                "swoop", "tauntaun", "tie_bomber", "tie_fighter", "droideka", "droideka/main", "droideka_mp",
                                                "x-wing", "z-95"};
    for (const char* g : kGesperrt) {
        if (klasseHat(model, g)) { return true; }
    }
    return false;
}

// BG_IsHumanoidFamilyPath (bg_skeleton.c:102-157): der Pfad beginnt mit einem der Humanoid-Ordner (strstr(path, prefix) == path)
bool humanoidPfad(const std::string& pfad) {
    static constexpr const char* kPraefixe[] = {
        "models/players/_humanoid",        "models/players/JK2anims",           "models/players/_humanoid_ani",   "models/players/_humanoid_bdroid",
        "models/players/_humanoid_ben",    "models/players/_humanoid_cal",      "models/players/_humanoid_clo",   "models/players/_humanoid_deka",
        "models/players/_humanoid_df2",    "models/players/_humanoid_dooku",    "models/players/_humanoid_galen", "models/players/_humanoid_gon",
        "models/players/_humanoid_grievous", "models/players/_humanoid_jabba",  "models/players/_humanoid_jango", "models/players/_humanoid_kotor",
        "models/players/_humanoid_luke",   "models/players/_humanoid_mace",     "models/players/_humanoid_maul",  "models/players/_humanoid_md",
        "models/players/_humanoid_melee",  "models/players/_humanoid_obi",      "models/players/_humanoid_obi3",  "models/players/_humanoid_pal",
        "models/players/_humanoid_reb",    "models/players/_humanoid_ren",      "models/players/_humanoid_rey",   "models/players/_humanoid_sbd",
        "models/players/_humanoid_vader",  "models/players/_humanoid_yoda",     "models/players/darktrooper_tv",
        "models/players/hazardtrooper/hazardtrooper", "models/players/rockettrooper/rockettrooper", "models/players/protocol/protocol",
        "models/players/assassin_droid/model", "models/players/saber_droid/model", "models/players/wampa/wampa"};
    if (pfad.empty()) { return false; }
    for (const char* p : kPraefixe) {
        if (pfad.compare(0, std::strlen(p), p) == 0) { return true; }
    }
    return false;
}

// BG_ClassIsCreature (bg_skeleton.c:353-372) und BG_ClassSkeletonOk (:377-402), mit dem Namen der Klasse
bool klasseIstKreatur(const std::string& k) {
    for (const char* c : {"BCLASS_R2D2", "BCLASS_R5D2", "BCLASS_GONK", "BCLASS_PROTOCOL", "BCLASS_WAMPA", "BCLASS_RANCOR", "BCLASS_HOWLER",
                          "BCLASS_MINEMONSTER", "BCLASS_ASSASSIN_DROID", "BCLASS_HAZARDTROOPER", "BCLASS_SABER_DROID"}) {
        if (k == c) { return true; }
    }
    return false;
}
bool klasseSkelettOk(const std::string& klasse, int flags) {
    if ((flags & SKELF_OWN) == 0 || (flags & SKELF_FULL) != 0) { return true; }
    if (klasse == "BCLASS_ELDER") { return (flags & (SKELF_RHAND | SKELF_LHAND | SKELF_HEAD)) == (SKELF_RHAND | SKELF_LHAND | SKELF_HEAD); }
    if (!klasseIstKreatur(klasse)) { return false; }
    if (klasse == "BCLASS_ASSASSIN_DROID" || klasse == "BCLASS_HAZARDTROOPER") { return (flags & SKELF_RHAND) != 0; }
    if (klasse == "BCLASS_SABER_DROID") { return (flags & (SKELF_RHAND | SKELF_LHAND)) == (SKELF_RHAND | SKELF_LHAND); }
    return true;
}

struct MdMpSkelett {
    const Spieldaten& d;
    mutable int meister = 0;   // BG_MasterBoneCount
    mutable std::map<std::string, std::string> glmKoepfe;   // Pfad (klein) -> die ersten 164 Bytes der model.glm
    mutable std::map<std::string, int> skelette;            // Ordner (klein) -> SKELF_* (die Quelle merkt sie sich auch je Ordner)

    // Der Kopf einer model.glm, einmal gelesen. Die Quelle liest ihn dreimal: die Laenge (FS_Open), 144 Bytes
    // (BG_IsOwnSkeletonModel) und 164 (BG_ModelUsesHumanoidGLA) - alle drei sind der Anfang dieser 164.
    const std::string& glmKopf(const std::string& pfad) const {
        const std::string k = klein(pfad);
        auto it = glmKoepfe.find(k);
        if (it == glmKoepfe.end()) { it = glmKoepfe.emplace(k, anfang(pfad, 164)).first; }
        return it->second;
    }

    // BG_ReadFileStart / BG_ReadFileHead: hoechstens n Bytes, leer = nicht lesbar oder leer
    std::string anfang(const std::string& pfad, std::size_t n) const {
        std::string s;
        if (!d.liesAnfang(pfad, n, s)) { s.clear(); }
        return s;
    }
    static int zahlBei(const std::string& b, std::size_t ofs) {   // BG_ReadFileInt: -1 ausserhalb
        if (ofs + 4 > b.size()) { return -1; }
        int v = 0;
        std::memcpy(&v, b.data() + ofs, 4);
        return v;
    }
    static bool nameBei(const std::string& b, std::size_t ofs, std::string& out) {   // BG_ReadFileName: char[64] mit Endnull
        if (ofs + kQPath > b.size() || std::memchr(b.data() + ofs, 0, kQPath) == nullptr) { return false; }
        out.assign(b.data() + ofs);
        return true;
    }
    // BG_GLAHasBone (bg_skeleton.c:67-94): numBones bei 84, hinter dem Kopf von 100 Bytes die Versatztabelle, jeder Knochen
    // beginnt mit seinem Namen
    static bool glaHatKnochen(const std::string& b, const std::string& name) {
        if (b.size() < 100 || b.compare(0, 4, "2LGA") != 0) { return false; }
        const int anzahl = zahlBei(b, 84);
        if (anzahl <= 0 || anzahl > 1024) { return false; }
        for (int i = 0; i < anzahl; ++i) {
            const int versatz = zahlBei(b, 100 + static_cast<std::size_t>(i) * 4);
            if (versatz < 0 || 100 + static_cast<std::size_t>(versatz) + kQPath > b.size()) { return false; }
            std::string n;
            if (nameBei(b, 100 + static_cast<std::size_t>(versatz), n) && gleichQ(n, name)) { return true; }
        }
        return false;
    }
    // BG_GLMHasSurface (bg_skeleton.c:193-222): numSurfaces bei 152, ofsSurfHierarchy bei 156; je Flaeche name[64] flags
    // shader[64] shaderIndex parentIndex numChildren childIndexes[numChildren]
    static bool glmHatFlaeche(const std::string& b, const std::string& name) {
        if (b.size() < 164 || b.compare(0, 4, "2LGM") != 0) { return false; }
        const int anzahl = zahlBei(b, 152);
        const int start = zahlBei(b, 156);
        if (anzahl <= 0 || anzahl > 1024 || start < 164) { return false; }
        std::size_t ofs = static_cast<std::size_t>(start);
        for (int i = 0; i < anzahl; ++i) {
            std::string n;
            const bool da = nameBei(b, ofs, n);
            const int kinder = zahlBei(b, ofs + kQPath + 4 + kQPath + 4 + 4);
            if (!da || kinder < 0 || kinder > 1024) { return false; }
            if (gleichQ(n, name)) { return true; }
            ofs += kQPath + 4 + kQPath + 4 + 4 + 4 + static_cast<std::size_t>(kinder) * 4;
        }
        return false;
    }
    // BG_MasterBoneCount (bg_misc.c:4038-4050) ueber BG_GLABoneCount: numBones der _humanoid.gla, sonst 53
    int meisterKnochen() const {
        if (meister <= 0) {
            const std::string kopf = anfang(qpfad("models/players/_humanoid/_humanoid.gla"), 100);
            meister = kopf.size() >= 100 && kopf.compare(0, 4, "2LGA") == 0 ? zahlBei(kopf, 84) : 0;
            if (meister <= 0) { meister = 53; }
        }
        return meister;
    }
    // BG_BoneCountIsOwnSkeleton (bg_misc.c:4055-4058); 72 = BG_OLD_HUMANOID_BONES
    bool eigeneKnochenzahl(int n) const { return n > 0 && n != 72 && n != meisterKnochen(); }
    // BG_IsOwnSkeletonModel (bg_misc.c:4202-4258): die glm hat weder die Knochenzahl des Meisters noch 72 - oder ihre GLA liegt
    // ausserhalb der Humanoid-Ordner - und im Ordner der GLA liegt eine animation.cfg
    bool eigenesSkelett(const std::string& ordner) const {
        const std::string& kopf = glmKopf(qpfad("models/players/" + ordner + "/model.glm"));   // die Quelle: genau 144 Bytes gelesen
        std::string anim;
        if (kopf.size() < 144 || kopf.compare(0, 4, "2LGM") != 0 || !nameBei(kopf, 72, anim)) { return false; }
        if (!eigeneKnochenzahl(zahlBei(kopf, 140)) && humanoidPfad(anim)) { return false; }
        const std::size_t strich = anim.rfind('/');
        if (strich == std::string::npos || anim.size() + std::strlen("/animation.cfg") >= kQPath) { return false; }
        return d.gibt(anim.substr(0, strich) + "/animation.cfg");
    }
    // BG_ModelSkeletonCheck (bg_skeleton.c:230-297)
    int skelettPruefen(const std::string& ordner) const {
        if (!eigenesSkelett(ordner)) { return 0; }
        const std::string glm = anfang(qpfad("models/players/" + ordner + "/model.glm"), 131072);
        std::string anim;
        if (glm.size() < 164 || glm.compare(0, 4, "2LGM") != 0 || !nameBei(glm, 72, anim) || anim.empty()) { return 0; }
        const std::string gla = anfang(qpfad(anim + ".gla"), 65536);
        if (gla.empty() || !glaHatKnochen(gla, "model_root")) { return 0; }
        const auto bolzen = [&](const char* n) { return glmHatFlaeche(glm, n) || glaHatKnochen(gla, n); };   // BG_SkelHasBolt
        int flags = SKELF_OWN;
        if (bolzen("*r_hand")) { flags |= SKELF_RHAND; }
        if (bolzen("*l_hand")) { flags |= SKELF_LHAND; }
        const bool kopfOben = bolzen("*head_top") || bolzen("ceyebrow");
        if (kopfOben || bolzen("*head_t") || bolzen("*head_eyes")) { flags |= SKELF_HEAD; }
        if (bolzen("Motion")) { flags |= SKELF_MOTION; }
        if (bolzen("lower_lumbar")) { flags |= SKELF_LLUMBAR; }
        if (glaHatKnochen(gla, "upper_lumbar")) { flags |= SKELF_ULUMBAR; }
        if (glaHatKnochen(gla, "cranium")) { flags |= SKELF_CRANIUM; }
        constexpr int kAlle = SKELF_RHAND | SKELF_LHAND | SKELF_MOTION | SKELF_LLUMBAR | SKELF_ULUMBAR | SKELF_CRANIUM;
        if (kopfOben && (flags & kAlle) == kAlle) { flags |= SKELF_FULL; }
        return flags;
    }
    // BG_ModelSkeletonFlags (bg_skeleton.c:301-348)
    int skelettFlags(const std::string& model) const {
        const std::string ordner = modellOrdner(model);
        if (ordner.empty()) { return 0; }
        const std::string k = klein(ordner);
        auto it = skelette.find(k);
        if (it == skelette.end()) { it = skelette.emplace(k, skelettPruefen(ordner)).first; }
        return it->second;
    }
    // BG_ModelUsesHumanoidGLA (bg_skeleton.c:408-443)
    bool nutztHumanoid(const std::string& model) const {
        const std::string ordner = modellOrdner(model);
        if (ordner.empty()) { return false; }
        const std::string& kopf = glmKopf(qpfad("models/players/" + ordner + "/model.glm"));
        std::string anim;
        if (kopf.size() < 164 || kopf.compare(0, 4, "2LGM") != 0 || !nameBei(kopf, 72, anim)) { return false; }
        return humanoidPfad(anim) && !eigeneKnochenzahl(zahlBei(kopf, 140));
    }
    // BG_CharVariantOrigin / BG_ReadCharVariant (bg_classmodel.c:115-178): das erste Wort von models/players/<ordner>/charvariant.txt
    std::string variantenUrsprung(const std::string& ordner) const {
        if (ordner.empty() || ordner.size() >= kQPath) { return {}; }
        const std::string t = anfang("models/players/" + ordner + "/charvariant.txt", kQPath * 2 - 1);
        std::size_t i = 0;
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) { ++i; }
        std::string wort;
        while (i < t.size() && t[i] != '\0' && t[i] != ' ' && t[i] != '\t' && t[i] != '\r' && t[i] != '\n' && wort.size() < kQPath - 1) { wort += t[i++]; }
        return wort;
    }
    // BG_ClassModelLookup (bg_classmodel.c:180-251): 1. die Zeile, die genau dieses Modell/Skin nennt (auch "ordner/X" fuer
    // "ordner/head_X|torso_X|lower_X"), 2. die Zeile, die genau den Ordner nennt, 3. das erste Muster, das im Namen vorkommt
    static int klassenZeile(const std::string& model) {
        std::string rein;
        for (std::size_t i = 0; i < model.size() && rein.size() < kQPath - 1; ++i) {
            if (farbcode(model, i)) {
                ++i;
                continue;
            }
            rein += model[i];
        }
        const std::size_t strich = rein.find('/');
        const std::string ordner = rein.substr(0, strich);
        std::string einheitlich;
        if (strich != std::string::npos) {
            // sscanf(skin, "head_%63[^|]|torso_%63[^|]|lower_%63s", ...) == 3 und dreimal derselbe Name
            const std::string skin = rein.substr(strich + 1);
            const auto leer = [](char c) { return c == ' ' || (c >= '\t' && c <= '\r'); };   // isspace
            const auto teil = [&skin, &leer](std::size_t& p, const char* vor, bool wort, std::string& out) {
                const std::size_t n = std::strlen(vor);
                if (skin.compare(p, n, vor) != 0) { return false; }
                p += n;
                out.clear();
                if (wort) {   // %63s: Leerraum davor ueberspringen, dann bis zum naechsten Leerraum
                    while (p < skin.size() && leer(skin[p])) { ++p; }
                }
                while (p < skin.size() && out.size() < 63 && (wort ? !leer(skin[p]) : skin[p] != '|')) { out += skin[p++]; }
                return !out.empty();
            };
            std::size_t p = 0;
            std::string kopf, rumpf, beine;
            if (teil(p, "head_", false, kopf) && teil(p, "|torso_", false, rumpf) && teil(p, "|lower_", true, beine) && gleichQ(kopf, rumpf) &&
                gleichQ(kopf, beine)) {
                einheitlich = ordner + "/" + kopf;
            }
        }
        const int n = static_cast<int>(std::size(kMdMpKlassen));
        const auto mitSkin = [](const char* muster) {
            const char* s = std::strchr(muster, '/');
            return s != nullptr && s[1] != '\0';
        };
        for (int i = 0; i < n; ++i) {
            const char* m = kMdMpKlassen[i].muster;
            if (mitSkin(m) && (gleichQ(m, rein) || (!einheitlich.empty() && gleichQ(m, einheitlich)))) { return i; }
        }
        for (int i = 0; i < n; ++i) {
            const char* m = kMdMpKlassen[i].muster;
            if (mitSkin(m)) { continue; }
            const char* s = std::strchr(m, '/');
            const std::string name = s != nullptr ? std::string(m, static_cast<std::size_t>(s - m)) : std::string(m);
            if (gleichQ(name, ordner)) { return i; }
        }
        for (int i = 0; i < n; ++i) {
            if (!kMdMpKlassen[i].nurGenau && klasseHat(model, kMdMpKlassen[i].muster)) { return i; }
        }
        return -1;
    }
    // BG_ClassModelIndex / BG_ClassModelBotclass (bg_classmodel.c:253-282)
    std::string klasse(const std::string& model) const {
        if (model.empty()) { return "BCLASS_SABERNOFP"; }
        const std::string ordner = model.substr(0, std::min(model.find('/'), kQPath - 1));
        const std::string ursprung = variantenUrsprung(ordner);
        const int i = klassenZeile(ursprung.empty() ? model : ursprung);
        return i >= 0 ? kMdMpKlassen[i].klasse : "BCLASS_SABERNOFP";
    }
    // MD_CharModelSupported (codemp/ui/ui_main.c:95-141)
    bool spielbar(const std::string& model) const {
        if (model.empty()) { return true; }
        const std::string ordner = model.substr(0, std::min(model.find('/'), kQPath - 1));
        if (gleichQ(ordner, "wampa")) { return false; }   // "the Wampa is a bot only, not a player choice"
        if (modellGesperrt(model)) { return false; }
        if (glmKopf("models/players/" + ordner + "/model.glm").empty()) { return false; }   // FS_Open: len <= 0
        const int flags = skelettFlags(model);
        if (flags == 0) { return nutztHumanoid(model); }
        return klasseSkelettOk(klasse(model), flags);
    }
};

// MD_PlayerModelForCharacter (codemp/ui/ui_main.c:300-318): "model", "model/skin" (model_<skin>.skin) oder "model/kopf|rumpf|beine"
std::string mdMpSpielermodell(const MdFigur& c) {
    const std::string skin = c.skin;
    if (skin.empty() || gleichQ(skin, "model_default")) { return qpfad(c.model); }   // char modelString[MAX_QPATH]
    if (skin.compare(0, 6, "model_") == 0) { return qpfad(std::string(c.model) + "/" + skin.substr(6)); }
    if (skin[0] == '|') { return qpfad(std::string(c.model) + "/" + skin.substr(1)); }
    return qpfad(std::string(c.model) + "/" + skin);
}

}  // namespace

bool mdMpModellSpielbar(const Spieldaten& d, const std::string& modell) { return MdMpSkelett{d}.spielbar(modell); }
int mdMpSkelettFlags(const Spieldaten& d, const std::string& modell) { return MdMpSkelett{d}.skelettFlags(modell); }
std::string mdMpKlasse(const Spieldaten& d, const std::string& modell) { return MdMpSkelett{d}.klasse(modell); }

// MD_BG_FilterCharacters (codemp/ui/ui_main.c:147-179): charMD = die spielbaren Zeilen von charMDAll; faellt die Hauptzeile
// einer Figur weg, nimmt ihre erste spielbare Variante ihren Platz ein. Die Abschlusszeile (Epoche TOTAL_ERAS) bleibt.
void FeederDaten::mdMpFigurenBauen() const {
    if (mdMpFigurenDa) { return; }
    mdMpFigurenDa = true;
    mdMpFiguren.clear();
    if (daten == nullptr) { return; }
    const MdMpSkelett s{*daten};
    std::map<std::string, bool> bekannt;   // je Modell-Zeichenkette einmal nachsehen
    bool hauptWeg = false;
    for (int i = 0; i < static_cast<int>(std::size(kMdMpFiguren)); ++i) {
        const MdFigur& c = kMdMpFiguren[i];
        const std::string modell = mdMpSpielermodell(c);
        auto gefunden = bekannt.find(modell);
        if (gefunden == bekannt.end()) { gefunden = bekannt.emplace(modell, s.spielbar(modell)).first; }
        if (c.era != kMdEpochenZahl && !gefunden->second) {
            if (!c.subDiv) { hauptWeg = true; }
            continue;
        }
        MdMpZeile z{i, c.subDiv};
        if (!c.subDiv) {
            hauptWeg = false;
        } else if (hauptWeg) {
            z.subDiv = false;
            hauptWeg = false;
        }
        mdMpFiguren.push_back(z);
    }
}

void saberListenMdMp(const std::string& parms, std::vector<std::string>& einhandNamen, std::vector<std::string>& einhandEigen,
                     std::vector<std::string>& stabNamen, std::vector<std::string>& stabEigen) {
    einhandNamen.clear();
    einhandEigen.clear();
    stabNamen.clear();
    stabEigen.clear();
    SaberText st{parms};
    while (!st.ende()) {
        const std::string name = st.wort(true);
        if (name.empty()) { continue; }
        st.zeilenRest();
        if (st.wort(true) != "{") { continue; }
        // WP_SaberValidForPlayerInMP: ohne notInMP oder mit leerem Wert nicht; nur der Wert 0 gilt
        const std::string nichtMp = saberParm(parms, name, "notInMP");
        if (nichtMp.empty() || std::atoi(nichtMp.c_str()) != 0) {
            st.klammerBlock();
            continue;
        }
        const std::string zwei = saberParm(parms, name, "twoHanded");
        const std::string typ = klein(saberParm(parms, name, "saberType"));
        const bool stab = (!zwei.empty() && std::atoi(zwei.c_str()) != 0) || typ.compare(0, 11, "saber_staff") == 0;   // WP_IsSaberStaffType
        auto& namen = stab ? stabNamen : einhandNamen;
        auto& eigen = stab ? stabEigen : einhandEigen;
        if (namen.size() < 511) {   // MAX_SABER_HILTS 512, NULL-Ende
            namen.push_back(name);
            eigen.push_back(saberParm(parms, name, "name"));
        }
        st.klammerBlock();
    }
}

std::string mdDuellKarteBild(int index) {
    if (index < 0 || index >= static_cast<int>(std::size(kMdDuellKarten))) { return {}; }
    return kMdDuellKarten[index].bild;
}

}  // namespace bhed::menue
