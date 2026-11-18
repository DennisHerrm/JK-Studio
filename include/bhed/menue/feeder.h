// feeder.h - Menue-Editor M2 Punkt 1: die Listen der Listboxen (Feeder) aus
// den Spieldaten, wie das Spiel sie fuellt.
//
// Portiert aus OpenJK: code/ui/ui_main.cpp (UI_FeederCount, UI_FeederItemText,
// UI_FeederItemImage, UI_BuildPlayerModel_List, IsImageFile,
// UI_ParseColorData, datapadMoveTitleData/datapadMoveData, UI_LoadMods,
// UI_LoadLanguages) und codemp/ui/ui_main.c (UI_FeederCount,
// UI_FeederItemText, UI_LoadArenas/UI_ParseInfos fuer FEEDER_MAPS/ALLMAPS,
// UI_BuildQ3Model_List fuer FEEDER_Q3HEADS, UI_LoadDemos, UI_LoadMovies,
// UI_LoadForceConfig_List) sowie code/qcommon/files.cpp (FS_GetFileList ->
// FS_ListFilteredFiles: Reihenfolge der Suchpfade, Tiefe, keine Doppelten).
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
// MD9OD: Movie Duels MP nach Update 9 (Jacesolaris/MovieDuels-SJE-SP-MP-master 03e8c88): codemp/ui/ui_main.c
// (UI_FeederCount, UI_FeederItemText, MD_BuildSaberHiltList mit mdSingleSaberHilts/mdStaffSaberHilts,
// uiInfo.holocronNames) und codemp/game/bg_saberLoad.c (WP_SaberLoadParms aus ext_data/MD_MP_SABERS,
// WP_SaberGetHiltInfo, WP_SaberValidForPlayerInMP, WP_IsSaberStaffType); die Figurenwahl des MP: codemp/ui/ui_main.c
// (MD_CharModelSupported, MD_BG_FilterCharacters, MD_PlayerModelForCharacter, MD_BG_GenerateEraIndexes, MD_FeederCount,
// MD_FeederItemImage, MD_UI_SelectedTeamHead_SubDivs, MD_VariantCount) mit codemp/ui/ui_mdchars.h (charMDAll),
// codemp/game/bg_skeleton.c (BG_ModelSkeletonFlags, BG_ClassSkeletonOk, BG_ModelUsesHumanoidGLA, BG_IsHumanoidFamilyPath),
// codemp/game/bg_misc.c (BG_IsOwnSkeletonModel, BG_BoneCountIsOwnSkeleton, BG_MasterBoneCount) und
// codemp/game/bg_classmodel.c mit g_classmodels.h (BG_ModelBlocked, BG_CharVariantOrigin, BG_ClassModelBotclass).
//
// Was ein laufendes Spiel braucht (Server, Spieler, Punktestand, Siege-
// Klassen) bleibt leer - so zeigt das Spiel diese Listen im Hauptmenue auch.
#ifndef BHED_MENUE_FEEDER_H
#define BHED_MENUE_FEEDER_H

#include "bhed/menue/menue.h"
#include "bhed/menue/spieldaten.h"
#include "bhed/menue/vorschau.h"

#include <functional>
#include <string>
#include <vector>

namespace bhed::menue {

// Die Feeder-Nummern je Dialekt (menudef.h)
namespace feeder_sp {
inline constexpr int SAVEGAMES = 0x00, MODS = 0x09, PLAYER_SPECIES = 0x10, PLAYER_SKIN_HEAD = 0x11, PLAYER_SKIN_TORSO = 0x12,
                     PLAYER_SKIN_LEGS = 0x13, COLORCHOICES = 0x14, MOVES = 0x15, MOVES_TITLES = 0x16, LANGUAGES = 0x17;
}
namespace feeder_mp {
inline constexpr int MAPS = 0x01, SERVERS = 0x02, ALLMAPS = 0x04, MODS = 0x09, DEMOS = 0x0a, Q3HEADS = 0x0c, CINEMATICS = 0x0f,
                     FORCECFG = 0x10, PLAYER_SPECIES = 0x13, PLAYER_SKIN_HEAD = 0x14, PLAYER_SKIN_TORSO = 0x15, PLAYER_SKIN_LEGS = 0x16,
                     COLORCHOICES = 0x17, LANGUAGES = 0x28, MOVES = 0x29, MOVES_TITLES = 0x2a, PLAYER_LIST = 0x07,
                     SABER_SINGLE_INFO = 0x2b, SABER_STAFF_INFO = 0x2c;
// MD9OD: Movie Duels MP (md9 codemp/ui/menudef.h:138-144)
inline constexpr int HOLOCRON_LIST = 0x2d, MD_FACTION = 0x54, MD_MODELS = 0x55, MD_VARIANTS = 0x56, SINGLE_SABER_HILTS = 0x58,
                     STAFF_SABER_HILTS = 0x59;
}

// Ein Spezies-Ordner aus models/players (UI_BuildPlayerModel_List)
struct Spezies {
    std::string name;
    std::vector<std::string> kopf, rumpf, beine;   // head_*, torso_*, lower_* (mit Symbol)
    std::vector<std::string> farbShader;           // PlayerChoice.txt
    std::vector<std::string> farbAktion;
};

struct FeederDaten {
    const Spieldaten* daten = nullptr;
    Dialekt dialekt = Dialekt::SP;
    Spiel spiel = Spiel::JA;
    // Ordner der Spieldaten auf der Platte (fuer saves/, Mods, demos/)
    std::vector<std::string> ordner;
    std::string basisOrdner;   // fs_basepath (Eltern von base)

    // Einmal aufbauen (UI_Init/UI_Load der Engine)
    void baue();
    // Eintraege einer Liste; spezies = uiInfo.playerSpeciesIndex, titel = movesTitleIndex
    [[nodiscard]] std::vector<FeederEintrag> eintraege(float feeder, int spezies = 0, int titel = 0) const;
    // M5: uiInfo.playerSpeciesIndex aus ui_char_model wie UI_GetCharacterCvars ("getcharcvars"):
    // SP (code/ui ui_main.cpp) nimmt den letzten passenden Ordner, MP (codemp UI_UpdateCharacterSkin
    // u. a.) den ersten; ohne Treffer bleibt bzw. wird es 0.
    [[nodiscard]] int speziesIndex(const std::string& modell) const;
    // M7: hat die Liste eine Darstellung? 0 = nein (Platzhalter), 1 = wie im Spiel (auch leer, z. B. die
    // Serverliste vor der Abfrage), 2 = Beispielwerte (nur im laufenden Spiel gefuellt)
    [[nodiscard]] int art(float feeder) const;
    void mdEintraege(int f, std::vector<FeederEintrag>& r) const;
    // MD9OD: die Listen, die nur Movie Duels MP hat (FEEDER_HOLOCRON_LIST, FEEDER_MD_FACTION, FEEDER_MD_MODELS/VARIANTS,
    // FEEDER_SINGLE/STAFF_SABER_HILTS)
    void mdMpEintraege(int f, std::vector<FeederEintrag>& r) const;
    // MD9OD: charMD von Movie Duels MP = die spielbaren Zeilen von charMDAll (MD_BG_FilterCharacters), beim ersten Gebrauch
    // aus den Spieldaten bestimmt. zeile = Index in charMDAll; subDiv kann von der Tabelle abweichen (faellt die Hauptzeile
    // einer Figur weg, nimmt ihre erste spielbare Variante ihren Platz ein).
    struct MdMpZeile {
        int zeile = 0;
        bool subDiv = false;
    };
    mutable std::vector<MdMpZeile> mdMpFiguren;
    mutable bool mdMpFigurenDa = false;
    void mdMpFigurenBauen() const;
    std::vector<Spezies> spezies;
    std::vector<std::string> sprachen;
    std::vector<std::pair<std::string, std::string>> mods;   // Ordner, Beschreibung
    std::vector<std::pair<std::string, std::string>> karten; // MP: Langname, "1" = FFA-tauglich (arenas)
    std::vector<std::string> kartenDatei;                   // MP: mapLoadName je Karte (gleiche Reihenfolge)
    std::vector<std::pair<std::string, int>> spieltypen;    // MP: ui/jamp/gameinfo.txt gametypes (Name, gtEnum)
    std::vector<std::pair<std::string, int>> joinSpieltypen;   // M7: joingametypes (UI_JOINGAMETYPE)
    std::vector<std::string> bots;                          // MP: Botnamen (UI_LoadBots)
    std::vector<std::string> koepfe;                        // MP: kopf/skin (icon)
    std::vector<std::string> demos, filme, kraefte;
    std::function<std::string(const std::string&)> se;   // M7: SE_GetStringTextString (ohne "@"); die Oberflaeche setzt es
    std::vector<std::string> saberEinhand, saberStab;   // M7: WP_SaberGetHiltInfo (MP), Name wie UI_SaberProperNameForSaber
    // MD9OD: dazu die Saebelnamen selbst (saberSingleHiltInfo / saberStaffHiltInfo), gleiche Reihenfolge - Movie Duels MP
    // sucht seine Griffliste darin (MD_HiltLoaded)
    std::vector<std::string> saberEinhandNamen, saberStabNamen;
    std::vector<std::pair<std::string, std::string>> spielstaende;   // Name, Datum
    std::string mdShop;      // Movie Duels 9: ext_data/md_shop.dat (Shop_LoadItems liest sie einmal)
    bool mdShopDa = false;
    bool gebaut = false;
};

// FS_GetFileList(pfad, endung) wie die Engine; endung "/" = Ordner.
[[nodiscard]] std::vector<std::string> dateiListe(const Spieldaten& d, const std::string& pfad, const std::string& endung);

// M7: WP_SaberGetHiltInfo ueber saberParms (alle .sab hintereinander): jeder Name mit "{" auf einer
// folgenden Zeile, ohne notInMP; twoHanded -> Stab. Eintrag = "name" des Saebels (UI_SaberProperNameForSaber).
void saberListen(const std::string& parms, std::vector<std::string>& einhand, std::vector<std::string>& stab);
// MD9OD: dasselbe mit den Regeln von Movie Duels MP (md9 codemp/game/bg_saberLoad.c:3299-3316, :3478-3540): ein Saebel gilt nur
// mit "notInMP 0" (fehlt die Angabe: nein), ein Stab ist "twoHanded" ungleich 0 oder ein saberType, der mit SABER_STAFF
// beginnt; je Liste MAX_SABER_HILTS - 1 = 511. namen = die Saebelnamen, eigen = "name" des Saebels dazu.
void saberListenMdMp(const std::string& parms, std::vector<std::string>& einhandNamen, std::vector<std::string>& einhandEigen,
                     std::vector<std::string>& stabNamen, std::vector<std::string>& stabEigen);
// MD9OD: Movie Duels MP - was der Server spielen laesst (die Figurenwahl zeigt nur das). modell ist die Zeichenkette des
// Spielermodells ("ordner", "ordner/skin" oder "ordner/kopf|rumpf|beine").
//   mdMpModellSpielbar  MD_CharModelSupported (md9 codemp/ui/ui_main.c:95-141)
//   mdMpSkelettFlags    BG_ModelSkeletonFlags (codemp/game/bg_skeleton.c:230-348): SKELF_* des eigenen Skeletts, 0 = keins
//   mdMpKlasse          BG_ClassModelBotclass (codemp/game/bg_classmodel.c:180-282): der Name der Klasse (BCLASS_*)
[[nodiscard]] bool mdMpModellSpielbar(const Spieldaten& d, const std::string& modell);
[[nodiscard]] int mdMpSkelettFlags(const Spieldaten& d, const std::string& modell);
[[nodiscard]] std::string mdMpKlasse(const Spieldaten& d, const std::string& modell);
// M7: Movie Duels duelMaps[index].duelMapImage (UI_DUELMAPS_SELECTION); "" ausserhalb
[[nodiscard]] std::string mdDuellKarteBild(int index);

}  // namespace bhed::menue

#endif  // BHED_MENUE_FEEDER_H
