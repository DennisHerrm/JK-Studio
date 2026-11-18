# NOTIZEN MD9OD (18.11.2026): Menü-Editor – Ownerdraws und Menüteile von Movie Duels 9 wie im Spiel

Zweig `p_md9od` auf karte1 f2816494c. Auftrag `auftrag_md9od.md`. Nichts im Spiel gemessen (kein Spielstart): alles aus den
Quellen und den Spieldaten dieser Platte.

## 1. Quelle

- Neue Lesekopie von Movie Duels: `https://github.com/Jacesolaris/MovieDuels-SJE-SP-MP-master`, Zweig
  `MovieDuels-SJE-MP-Rend2-master`, Stand **03e8c88d137ee64ad54f2ff1102ea7e3eaa61756 vom 17.11.2026 16:25 UTC**
  (im Werkzeugordner unter `md9od\md9_neu`, flach ab 02.11., der alte Stand cb841d7 vom 03.11. ist enthalten). Nur gelesen.
  Im Folgenden „md9“. OpenJK zum Vergleich wie bisher (`ojq\src`).
- Die Spieldaten dieser Platte (Programme vom 15.11.) haben dieselben Tabellen wie md9: zwischen f1e66ac (14.11.) und
  03e8c88 ändert sich in `code/ui/ui_main.cpp` nur das Baudatum.
- **351 gibt es:** `UI_FORCE_RANK_PROJECTION 351` (`codemp/ui/menudef.h:361`), seit ed91684 vom 09.11. („Force Projection In
  mp“). `FP_PROJECTION` ist die 30. Kraft (`codemp/qcommon/q_shared.h:437`), `UI_FORCE_RANK_INDEX` reicht bis 351
  (`codemp/ui/ui_force.h:47-49`).
- Seit cb841d7 sonst neu in der Oberfläche (codemp/ui, code/ui):
  - Ownerdraw: nur 351. Feeder: keiner. Schlüsselwörter (itemParseKeywords, menuParseKeywords): keine.
  - `ui_force.c`: Tabellen um FP_PROJECTION verlängert (hell). `ui_shared.c` HolocronIcons, `ui_main.c` forcepowerDesc ebenso.
  - `_UI_DrawRect` (MP, `ui_main.c:1456-1467`, 16.11.): die Seiten nur noch zwischen der oberen und unteren Linie, die Ecken
    werden nicht mehr doppelt gezeichnet (bei durchscheinenden Rahmen dunklere Ecken). **Nicht nachgebaut** (die Programme
    auf dieser Platte sind vom 15.11. und zeichnen noch doppelt) – offen, siehe 6.
  - `Fade` mit Klemme (tAdjust 0..4, Deckung nie unter 0), `frameTime` geklemmt; `PC_Script_GluePaths` (nicht gequotete
    Pfade in Skripten werden wieder zusammengesetzt, 16.11.) – nicht nachgebaut, offen.
  - uiScript `missionSaves`, Cvars `ui_missionContinueJA/JO` (jedes Bild gesetzt), `g_update9firststartup`,
    `g_missionCutscenes`, `g_missionSkipIntro`; `cg_drawCrosshair` 1 statt 2, `cg_drawCrosshairNames` 0 statt 1.
  - `g_bindCommands`: MP `+force_stasis` … `+force_strike`, `cl_run !`, `force_projection`; SP `ally_follow/hold/attack`.
  - SP `Menu_SetItemExec`/`Script_SetItemExec`/`ItemParse_exec` ohne try/catch (gleiches Verhalten).
  - `charMD`, `duelMaps` (160 statt 155 Duellkarten), Griffe: `src/menue/md_tabellen.inc` stammte von einem Stand vor dem 03.11.
    und ist aus md9 neu erzeugt (370 Zeilen dazu, 66 weg).

## 2. Bestand: alle Menüs der Movie-Duels-Daten auf dieser Platte

257 Menüs (`ui/**.menu`): `MD\Update9.pk3` 89 (alle `ui/MD_MP/*` und ein Teil des SP), `MD\MD_Assets.pk3` 118, `base\assets1.pk3` 48,
`base\assets3.pk3` 2. Gezählt mit `bestand.py` (Werkzeugordner), Namen über die `menudef.h` der Engine (MP lädt sie global:
`ui/MD_MP/menudef.h`, md9 `codemp/ui/ui_main.c:1707`). „MP-jamp“ sind die Menüs von Jedi Academy aus `base`, die Movie Duels nicht
lädt (`ui/MovieDuels-MP-Menus.txt`), die Vorschau aber unter dem Regelwerk Movie Duels öffnen kann.

Was die Vorschau **vor** MD9OD nicht nachbildete (Vorkommen / Dateien):

| Art | Wert | Vorkommen | Dateien |
|---|---|---|---|
| ownerdraw MP | 340–351 (UI_FORCE_RANK_STASIS … _PROJECTION) | je 2 | `ui/MD_MP/ingame_charforce.menu`, `ui/MD_MP/ingame_playerforce.menu` |
| ownerdraw MP | 259–276, 288 mit den Regeln und Kosten von OpenJK statt Movie Duels | je 2 (288: 3) | dieselben, 288 auch `ingame_player.menu` |
| ownerdraw MP | 207, 240, 258, 286, 220, 247 mit Texten aus MP_INGAME statt MD_MP_INGAME; 241 „Red“ statt „Auto (faction)“; 222 mit Modliste statt „MovieDuels“; 245/253 ohne MD_MENU_MP; 255 ohne unknownmap0..8 | 2, 1, 3, 2, 1, 1; 1; 1; 3/1; 3 | `createserver`, `quickgame2`, `ingame_addbot`, `ingame_player`, `ingame_*force`, `advancedcreateserver`, `joinserver`, `ingame_callvote`, `quickgame` (alle `ui/MD_MP/`) |
| feeder MP | 45 FEEDER_HOLOCRON_LIST | 1 | `ui/MD_MP/ingame_admin.menu` |
| feeder MP | 88 / 89 FEEDER_SINGLE/STAFF_SABER_HILTS | 8 / 4 | `ui/MD_MP/saber.menu`, `ingame_saber.menu`, `ingame_saber2.menu`, `ingame_saber3.menu` |
| feeder MP | 85 / 86 FEEDER_MD_MODELS / _VARIANTS (Liste leer, kein Raster) | 1 / 1 | `ui/MD_MP/ingamecharacter.menu` |
| feeder SP | 85 / 86 als gewöhnliche Bildliste statt als Raster mit icon_background/icon_border | 1 / 1 | `ui/ingamecharacter.menu` |
| Skriptbefehl MP | `disable` (nur gemeldet) | 46 (MP-jamp 81) | `ui/MD_MP/ingame_voicechat.menu` (und `ui/jamp/ingame_voicechat.menu`) |
| uiScript MP | `md_viewweaponwheel` 2, `md_wheelpick` 29 (ohne sein Wort gelesen) | | `ui/MD_MP/ingameweaponwheel.menu` |
| Item_ApplyHacks | Element `eax_icon` (cvarTest s_UseOpenAL) | 1 / 1 / 1 / 1 | `ui/setup.menu`, `ui/ingamesetup.menu`, `ui/MD_MP/setup.menu`, `ui/MD_MP/ingame_setup.menu` |

- **Schlüsselwörter:** Jedes Wort, das in den 257 Menüs an einer Schlüsselstelle steht (itemDef 80 verschiedene, menuDef 30), kennt
  der Nachbau in der Tabelle der jeweiligen Fassung. Keines ohne Darstellung gefunden. `disabled` ist kein Schlüsselwort, sondern
  ein Zustand (`item->disabled`).
- **Übrige ownerdraws/Feeder der MD-Menüs** (MP 207–297 ohne die oben, SP 203–206, 236, 249, 250, 257, Pazaak 2001–2900, Laden
  3000–3208; Feeder MP 2, 4, 7, 10, 13, 14, 16, 19–23, 40–42, SP 9, 16–23, 85–89): hatten schon eine Darstellung.
- **Nur gemeldet bleiben** (ohne Spiel nicht ausführbar): `exec` (MD-MP 786), `defer`/`rundeferred`, `setitembackground` (63),
  `delay`, die meisten uiScripts (45 Namen im MD-MP, u. a. `closeingame`, `saber_color`, `updatecharcvars`, `md_char`, `ERA_*`,
  `md_assignsaber*`, `setsiegeobjbuttons` 17).

## 3. Nachgebaut (Datei:Zeile der Quelle im Code)

### A. Ownerdraws von Movie Duels MP
- **340–351:** `UI_OwnerDraw` md9 `codemp/ui/ui_main.c:4194-4235` – `findex = UI_FORCE_RANK_INDEX(ownerDraw)`
  (`ui_force.h:47-49`: 340 → FP_STASIS 18 … 351 → FP_PROJECTION 29), `UI_DrawForceStars` (`ui_force.c:184-224`): drei Bilder
  16×16 ab x, Abstand 20, y + 6; Stern bis zum Rang, sonst Kreis; die Zahl im Bildnamen ist `bgForcePowerCost`
  (`codemp/game/bg_misc.c:195-229`). `UI_OwnerDrawWidth` (`:3725-3765`): Breite von `va("%i", uiForcePowersRank[findex])`.
- **Eigene Kraftregeln von Movie Duels MP** (galten bisher wie OpenJK, auch für 259–276 und 288): `UI_UpdateForcePowers`
  (`ui_force.c:700-825`) und `UpdateForceUsed` (`:359-540`): 30 Kräfte, alle beginnen mit 0, der Sprung hat keine freie Stufe,
  eine Zeichenkette mit 18 Stellen gilt (die portierten Kräfte sind dann 0), Jedi gegen Söldner: nur der Säbelangriff ist das
  Jedi-Merkmal; Kosten Sprung 2/4/6 (OpenJK 0/2/6), Säbelwurf 2/6/8 (OpenJK 4/6/8); mit `ui_freeSaber` ist die erste Stufe von
  Säbelangriff und -abwehr auch im Bild 0 (`forcestar0`). Vorgabe `forcepowers 7-1-032330000000001333`
  (`codemp/client/cl_main.cpp:2981`): Movie Duels 16 Punkte frei, OpenJK 18.
- **UI_DrawForceSide** (`:2769-2839`): `UI_ForceMenusShowItem` (`ui_force.c:345-357`) zeigt/verbirgt die Gruppen auch in
  `ingame_charforce` – dort standen alle zwölf neuen Kräfte übereinander.
- **Texte:** `UI_DrawForceMastery` (`:2741`), `UI_DrawSkill` (`:2709`), `UI_DrawBotSkill` (`:3926`), `UI_DrawServerRefreshDate`
  (`:3976-4000`), `GetNetSourceString` (`:1362`) aus `MD_MP_INGAME`; `UI_GetGameTypeName` (`:2496-2522`) GT_JEDIMASTER und
  GT_SINGLE_PLAYER aus `MD_MENU_MP` („Saber Hunt“, „SinglePlayer Missions“); `UI_DrawRedBlue` (`:3931-3950`) „Auto (faction)“;
  `UI_DrawNetFilter` (`:3386-3414`) fest „MovieDuels“ (die Breite rechnete mit „Movie Duels“); `UI_DrawJoinGameType`
  (`:2587-2597`) `>= numJoinGameTypes`; `UI_GetCurrentLevelshot` (`:3028-3068`): Karte ohne levelshot zeigt
  `menu/art/unknownmap<n>` im Wechsel alle 2,5 s.

### B. `disabled`
- **Zustand:** `ItemZustand::disabled/disabledHidden` (Laufzeit), `Item::disabled/disabledHidden` (nach dem Lesen).
- **Wirkung** (OpenJK `code/ui/ui_shared.cpp` und `codemp/ui/ui_shared.c`, Movie Duels gleich): `Item_TextColor` und
  `Item_OwnerDraw_Paint` nehmen `parent->disableColor`; `Item_Paint` zeichnet ein Element mit `disabledHidden` nicht;
  `Menu_HandleMouseMove` übergeht es, `Item_MouseEnter` kehrt um, `Item_SetFocus` lehnt ab (auch in der Tab-Reihenfolge),
  `Menu_HandleKey` übergeht den Klick und führt nach `Item_HandleKey` keine `Item_Action` aus, wenn das Element danach gesperrt ist.
- **Script `disable`** (`Script_Disable`, `Menu_ItemDisable`; OpenJK `codemp/ui/ui_shared.c:1713-1760`): im MP von Jedi Academy und
  Movie Duels ausgeführt (Name oder Gruppe, `*cvar` = Name aus der cvar, auf dem Menü mit Fokus). SP hat den Befehl nicht in der
  commandList; Jedi Outcast MP hat hier keine Quelle und meldet ihn wie bisher nur.
- **Item_ApplyHacks** (md9 `code/ui/ui_shared.cpp:1031-1100`, `codemp/ui/ui_shared.c:9781-9860`) – war gar nicht portiert, jetzt
  unter dem Regelwerk Movie Duels (Programme sind 64 Bit): Mehrfachwahl von `s_UseOpenAL` gesperrt, `eax_icon` gesperrt und
  verborgen, beide setzen `disableColor` des Menüs auf 0,5 0,5 0,5 1 (ein späteres `disablecolor` überschreibt es);
  `sound_quality` bekommt „@MENUS_VERY_HIGH“ = 44, im SP `voice`/`g_subtitles` „@MENUS_ALL_VOICEOVERS“ = 1; im MP
  `ui_favoriteAddress` mindestens 48 Zeichen, `ui_Name`/`ui_findplayer` 64. Unter Jedi Academy bleibt alles wie es war: das
  Regelwerk folgt dem Originalspiel (32 Bit, ohne diese Zusätze von OpenJK).
- **MAX_MULTI_CVARS** ist in Movie Duels 128 (md9 `code/ui/ui_shared.h:103`, `codemp/ui/ui_shared.h:215`), in OpenJK 32: eine
  Mehrfachwahl mit 32 oder mehr Werten ließ unter Movie Duels das ganze Menü scheitern.
- **Movie Duels MP `md_viewweaponwheel`** (`UI_ViewWeaponWheel`, `codemp/ui/ui_main.c:7775-7830`): Symbole der Waffen, die der
  Spieler nicht hat, gesperrt und auf Deckung 0,4; vorhandene weiß, mit Bit in `cg_holsterHide` rötlich. Die Bits kommen im Spiel
  von cgame (`ui_wheelweapons`, `ui_wheelweapons2`) – ohne Spiel leer, also alles gesperrt; in der Vorschau über die Cvars setzbar.
  `md_wheelpick` liest sein Wort (`:8214-8221`).

### C. Listbox und Textscroll unter der Maus
- **Item_ListBox_MouseEnter / Item_ListBox_OverLB** (OpenJK `code/ui/ui_shared.cpp:8970-9110`, `codemp/ui/ui_shared.c:2642-2845`;
  md9 mit dem Zweig der Figurenwahl `codemp/ui/ui_shared.c:3004-3116`): die Flags `WINDOW_LB_LEFTARROW/RIGHTARROW/THUMB/PGUP/PGDN`
  und `listPtr->cursorPos` (die Zeile unter dem Zeiger), mit `endPos` und `drawPadding`, wie `Item_ListBox_Paint` sie hinterlässt
  (`listenMass`).
- **Item_ListBox_HandleKey mit der Maus** (`codemp/ui/ui_shared.c:3170-3225`, md9 `:3478-3540`): Pfeile eine Zeile, neben dem
  Daumen eine Seite, auf dem Daumen nichts, sonst die Zeile wählen (`item->cursorPos`, `DC->feederSelection`), `doubleClick` binnen
  300 ms; danach `Item_Action`. Die Vorschau malt Listen jetzt ab `startPos` mit dem Daumen an seiner Stelle und der gewählten Zeile.
- **Item_TextScroll_MouseEnter / OverLB / HandleKey** (md9 `codemp/ui/ui_shared.c:2558-2710`): der Klick handelt nach den Flags
  der letzten Mausbewegung (vorher nach der Lage beim Klick: nach einem Seitenschritt lag der Daumen unter dem Zeiger und der
  nächste Klick tat nichts); danach `Item_Action`.
- **Die Figurenwahl von Movie Duels** (SP `NEW_FEEDER_V5`, md9 `code/ui/ui_shared.cpp:6571-6690`, `q_shared.h:319-329`; MP
  `Item_ListBox_PaintMDGrid`, `codemp/ui/ui_shared.c:6358-6490`): FEEDER_MD_MODELS und _VARIANTS als Raster – eine Seite Bilder
  in Spalten und Zeilen, jedes auf `icon_background`, darüber `icon_border` bzw. `icon_border_gold` für das gewählte; die Leiste
  nur, wenn es etwas zu rollen gibt (`Item_ListBox_MaxScroll` mit dem Sonderfall der Figurenwahl).
- `DC->feederSelection`: ausgeführt für FEEDER_HOLOCRON_LIST (`ui_selectedHolocron`), sonst mit Liste und Zeile gemeldet.

### D. Listen von Movie Duels MP
- **45 FEEDER_HOLOCRON_LIST:** zehn feste Namen (`codemp/ui/ui_main.c:12707-12717`).
- **88 / 89:** `MD_BuildSaberHiltList` (`:7108-7140`) aus `mdSingleSaberHilts` (183) / `mdStaffSaberHilts` (46)
  (`src/menue/md_mp_tabellen.inc`, erzeugt mit `tools/gen_md_tabellen.py --mp`), soweit der Säbel geladen ist, dann die übrigen
  geladenen. Geladen wird aus `ext_data/MD_MP_SABERS` (`codemp/game/bg_saberLoad.c:3416-3450`); ein Säbel gilt nur mit
  `notInMP 0` (`:3299-3316`), ein Stab ist `twoHanded` oder ein `saberType SABER_STAFF*` (`:3478-3540`). Dieselben Regeln gelten
  unter Movie Duels jetzt auch für 43/44.
- **84 FEEDER_MD_FACTION** im MP: die acht Epochen.
- **85 / 86 FEEDER_MD_MODELS / FEEDER_MD_VARIANTS im MP** (`ui/MD_MP/ingamecharacter.menu`): Movie Duels MP hat eine eigene Tabelle
  (`codemp/ui/ui_mdchars.h`, `charMDAll`, 727 Zeilen – nicht die des SP mit 1001) und zeigt davon nur, was der Server spielen
  lässt. Nachgebaut:
  - `MD_BG_FilterCharacters` (`codemp/ui/ui_main.c:147-179`): `charMD` = die spielbaren Zeilen; fällt die Hauptzeile einer Figur
    weg, nimmt ihre erste spielbare Variante ihren Platz ein; `MD_PlayerModelForCharacter` (`:300-318`).
  - `MD_CharModelSupported` (`:95-141`): nicht `wampa`, nicht gesperrt (`BG_ModelBlocked`, `codemp/game/bg_classmodel.c:80-98`),
    eine `model.glm`; ohne eigenes Skelett muss die glm auf einem Humanoid-Satz bleiben (`BG_ModelUsesHumanoidGLA`,
    `bg_skeleton.c:408-443`, `BG_IsHumanoidFamilyPath` `:102-157`), mit eigenem Skelett muss die Klasse des Modells es benutzen
    dürfen (`BG_ClassSkeletonOk` `:377-402`).
  - `BG_ModelSkeletonFlags` (`bg_skeleton.c:230-348`) mit `BG_IsOwnSkeletonModel` (`bg_misc.c:4202-4258`), `BG_MasterBoneCount`
    (`:4038-4050`), `BG_GLAHasBone` (`bg_skeleton.c:67-94`), `BG_GLMHasSurface` (`:193-222`): aus dem Kopf von `model.glm`
    (Animationsname, Knochenzahl, Flächenliste) und der `.gla` (Knochennamen) die Bolzen `*r_hand`, `*l_hand`, `*head_top` …
  - `BG_ClassModelBotclass` (`bg_classmodel.c:180-282`) über die Klassentabelle `codemp/game/g_classmodels.h` (1622 Zeilen, mit
    `exactOnly`) und `charvariant.txt` (`:115-178`).
  - Liste und Bild: `MD_BG_GenerateEraIndexes` (`ui_main.c:192-205`), `MD_FeederCount` (`:326-337`),
    `MD_UI_SelectedTeamHead_SubDivs` (`:224-256`), `MD_FeederItemImage` (`:341-370`), `MD_VariantCount` (`:259-269`), mit
    `uiEra` 0 und `uiModelIndex` 0 wie nach dem Start.
  - Beide Tabellen in `src/menue/md_mp_tabellen.inc` (erzeugt mit `tools/gen_md_tabellen.py --mp`).
  - **Dateianfänge aus den Archiven** (neu, gemeinsame Dateien `include/bhed/pk3.h`, `src/pk3.cpp`: `readPk3FileAnfang`;
    `Spieldaten::liesAnfang`): gelesen wird je Modell nur der Kopf von `model.glm` (höchstens 131072 Bytes) und der `.gla`
    (höchstens 65536) – aus einem gepackten Archiveintrag nur so viele Bytes, wie dafür nötig sind, statt der ganzen Datei von
    mehreren MB. Bestimmt wird die Liste einmal je Spieldatenstand, beim ersten Gebrauch der Figurenwahl.
  - Mit den Daten dieser Platte: 725 der 727 Zeilen spielbar (269 Figuren); es fallen weg Zeile 333 (Youngling, Modell
    `youngshak`) und 382 (Droideka, gesperrt). Die erste Epoche zeigt 23 Figuren (eine Seite 2 × 7 und die Leiste), die
    Varianten die erste Figur. Der Filter über die ganze Tabelle braucht 39 ms.
  - Gegenprobe des Lesers (`menuezeichenliste kopf`, als ctest `menue_dateianfang` mit den Daten von Jedi Academy): jede
    `model.glm` und `.gla` unter `models/players` der Movie-Duels-Daten (677 Dateien) mit 1, 100, 144, 164, 65536 und
    131072 Bytes = 4062 Vergleiche des Anfangs gegen die ganze Datei, 0 Abweichungen.

## 4. Rot / Grün

- **ctest `menue_md9od`** (`tests/menuemd9od.cpp`, kleine Menüs als Text, Sollwerte von Hand nach der Quelle; die Datei baut auch
  gegen den Stand vorher, weil sie erkennt, was es dort nicht gibt):
  - rot gegen die Basis (die Dateien der Umsetzung auf f2816494c zurückgesetzt, Test gebaut und gelaufen): **165 Fehler**
    (A 42, B 34, C 81, D 8); grün mit der Umsetzung: **0 Fehler**. Die Gegenproben für Jedi Academy und Jedi Outcast in
    derselben Datei sind in beiden Läufen grün.
  - Teil D2 (Figurenwahl des MP), danach geschrieben: ein Spielordner aus losen Dateien mit kleinen `model.glm` und `.gla`
    (Humanoid, eigenes Skelett mit allen Bolzen, eigenes Skelett ohne Hände, gesperrtes Modell, Modell ohne glm,
    `charvariant.txt`) – rot gegen den Stand davor **25 Fehler**, grün **0 Fehler**. Dazu ein eigener
    Fehler, im Test nachgestellt: nach anderen Spieldaten (`FeederDaten::baue`) blieb die Liste stehen – rot **1 Fehler**,
    grün nach dem Zurücksetzen in `baue`.
- **ctest `menue_skript`** (bestehender Test, im vollen ctest rot geworden: 3 Fehler bei „Textscroll: Pfeile der Leiste“
  und Mausrad): Der Test klickt an eine zweite Stelle, ohne den Zeiger dorthin zu bewegen; seit C handelt der Klick nach
  den Flags der letzten Mausbewegung und rollte noch einmal nach unten. Im Spiel gibt es keinen Klick an einer Stelle, an
  der der Zeiger nicht steht (davor läuft `Menu_HandleMouseMove`). `Laufzeit::klick` setzt deshalb die Flags der Liste
  für die neue Stelle, wenn sie von der Stelle des letzten `maus()` abweicht – grün. Im Editor ändert das nichts (er meldet
  jede Bewegung vor dem Klick).
- **Selbsttest `menueeditor` Gruppe M7** (`BHED_MENUE_NUR=m7`), Punkt 14 „0 Platzhalter“: Basis 18 Platzhalter (340–351 in
  `ui/MD_MP/ingame_charforce.menu` 12 und `ingame_playerforce.menu` 6), die als „ohne Quelle“ durchgingen; jetzt ist jeder
  Platzhalter ein Fehler: mit der Umsetzung **0 Platzhalter** (beide Kraftmenüs je 537 Zeichenbefehle), Gruppe M7 allein
  (Stand 797c1905b, vor D2) 18 OK, 0 FEHLER (Basis 13 OK und die 18 Platzhalter „ohne Quelle“); der ganze Lauf steht in 5.
- **Selbsttest mit den echten Menüs** (neu in M7): Kräfte 340–351 in beiden Kraftmenüs mit den Kosten von Movie Duels und
  verborgener dunkler Seite, Waffenrad nach dem Öffnen, `eax_icon` verborgen, Raster der Figurenwahl.
- **Zeichenbefehle aller Menüs** (`menuezeichenliste`, Prüfsumme je Datei, wie gelesen und nach dem Öffnen): siehe 5.

## 5. Gegenprobe

- **Jedi Academy und Jedi Outcast unverändert:** `menuezeichenliste ja` (86 Dateien, 98 Menüs) und `jk2` (57 Dateien, 63 Menüs)
  liefern vor und nach MD9OD Zeile für Zeile dieselben Prüfsummen (Summe ja 590fb61ee41ceaa3, jk2 567ebc51f7c44813) – jeder
  Zeichenbefehl jedes Menüs bitgleich, wie gelesen und nach dem Öffnen.
- **Movie Duels:** 16 von 257 Dateien zeichnen anders (Summe 85c775ab54557b58 → a6576b37e31916c9): `ui/MD_MP/ingame_charforce`,
  `ingame_playerforce`, `ingame_player`, `ingame_addbot`, `joinserver`, `ingamecharacter`, `ingameweaponwheel` (nur nach dem
  Öffnen), `ui/ingamecharacter`, `ui/setup` und `ui/ingamesetup` (nur nach dem Öffnen: eax_icon), dazu die Menüs von Jedi Academy
  unter dem Regelwerk Movie Duels (`ui/jamp/ingame_addbot`, `ingame_player`, `ingame_playerforce`, `ingame_saber`, `saber`,
  `joinserver`). Die Figurenwahl des MP (`ui/MD_MP/ingamecharacter`) zeichnet mit D2 479 statt 422 Befehle (vor MD9OD: zwei
  leere Listen).
- **Menü-Fotos** (Bildlauf `BHED_MENUE_VERGLEICH` des Menü-Editors im Bedienmodus, nur der eine Spielordner eingerichtet,
  Direct3D 12; das Programm der Basis f2816494c gegen den Zweig): Jedi Academy 16 Menüs (6 SP, 10 MP), Jedi Outcast 15
  (6 SP, 9 MP), alle Läufe grün. **Byte für Byte gleich ist je Spiel nur ein Bild** (`f_mp_addbot`); die übrigen weichen in
  0,2 bis 9 % der Bytes ab. Genauso weichen aber zwei Läufe **desselben** Programms voneinander ab (Jedi Academy, Zweig
  gegen Zweig: dieselben 15 Bilder, dieselben Bildbereiche, dieselbe Größenordnung – `fotovergleich_bereiche.txt` im
  Werkzeugordner): Der Bedienmodus zeichnet bewegte Shader nach der Uhr (`ImGui::GetTime`), ein Foto ist zwischen zwei
  Läufen nicht bytegleich. Die Fotos belegen deshalb nur „kein Unterschied außerhalb der bewegten Flächen“; der bitgenaue
  Nachweis für Jedi Academy und Jedi Outcast ist die Prüfsumme der Zeichenbefehle oben. Bytegleiche Fotos bräuchten eine
  feste Zeit im Bildlauf – offen, siehe 6.
- **Selbsttests** (`tools/testrunde.py`, ein jkstudio zur Zeit über den gemeinsamen Platz, Leerlauf; der ganze Lauf
  `menueeditor` enthält die Gruppe M7 und alle Nachbargruppen):
  - Direct3D 12: `menueeditor` **2794 OK, 0 FEHLER**, 2 übersprungen (Daten fehlen, wie die Basis), 448 s;
    `menueloeschen` 109 OK, 0 FEHLER.
  - Direct3D 11 (`BHED_D3D12=0`): `menueeditor` **2793 OK, 0 FEHLER**, 2 übersprungen, 456 s; `menueloeschen` 108 OK, 0 FEHLER.
  - Darin die Prüfungen mit den echten Menüs von Movie Duels: beide Kraftmenüs 537 Zeichenbefehle und 0 Platzhalter,
    Waffenrad 3 von 3 Symbolen auf Deckung 0,4, Setup 1035 Zeichenbefehle und keiner für `eax_icon`, Figurenwahl SP
    15 Felder (13 `icon_border`, 2 `icon_border_gold`), Figurenwahl MP 14 Köpfe auf 14 Feldern (der erste `md_atris`)
    und 1 Variante.
- **Lints** (alle `tools/lint_*.py`): wie die Basis – rot schon vorher `lint_efxflags` (Aufbau), `lint_fremdprogramm`
  (`tools/kartenpruefung.py`), `lint_portability` 96 und `lint_pruefcodes` 11; die übrigen 29 ohne Beanstandung. Eine neue
  Beanstandung (`tests/menuezeichenliste.cpp`: `std::size_t` ohne `<cstddef>`) behoben.
- **ctest** (`ctest -C Release -j8` nach dem vollen Bau ohne Warnung, über den gemeinsamen Bauplatz): erster Lauf 290 von
  291, rot `menue_skript` (siehe 4); nach der Behebung **291 von 291 in 302 s**. Neu darin `menue_md9od`,
  `menue_zeichenliste` und `menue_dateianfang`.
- Nach dieser letzten Änderung (sie betrifft nur einen Klick an einer Stelle, an die der Zeiger nicht bewegt wurde) liefen
  die Zeichenlisten noch einmal (Jedi Academy und Jedi Outcast wie die Basis, Movie Duels wie oben) und der volle ctest.
  **Kein Selbsttest-Lauf mit jkstudio auf dem letzten Stand:** die beiden ganzen Läufe `menueeditor` oben stammen vom Stand
  davor (d5def8812); ein kurzer Lauf der Gruppe M7 danach kam nicht mehr an die Reihe (der gemeinsame Platz war über
  20 Minuten belegt) und ist offen.

## 5b. Geänderte gemeinsame Dateien

- `include/bhed/pk3.h`, `src/pk3.cpp`: neu `readPk3FileAnfang` (nur dazu, nichts Bestehendes geändert).
- `include/bhed/menue/spieldaten.h`, `src/menue/spieldaten.cpp`: neu `Spieldaten::liesAnfang`.
- `CMakeLists.txt`: drei Tests dazu (`menue_md9od`, `menue_zeichenliste`, `menue_dateianfang`), nach `menue_f6b`.
- `gui/selbsttest_menue.inc` (M7 Punkt 14 und die Prüfungen MD9OD), `gui/menueeditor.h`, `gui/app_menue.cpp`,
  `gui/app_menue_m7.inc` (`me::vorschauBefehle`, `me::spielDerDaten` für den Selbsttest).
- `tools/gen_md_tabellen.py` (Aufruf `--mp`), `src/menue/md_tabellen.inc` neu erzeugt.
- Nicht geändert: `handbuch/`, `gui/selbsttest_handbuch.inc`, `tools/handbuch/`, i18n, Changelog-Dateien.

## 6. Offen

- Figurenwahl im MP: die Liste steht auf der ersten Epoche und der ersten Figur (`uiEra` 0, `uiModelIndex` 0); die Epoche
  wechseln (`ERA_*`, `md_char`) und die Wahl in die Cvars schreiben bleibt gemeldet.
- Der Bildlauf `BHED_MENUE_VERGLEICH` hat keine feste Zeit: Menüs mit bewegten Shadern geben in zwei Läufen desselben
  Programms verschiedene Fotos (siehe 5). Für einen Fotovergleich Byte für Byte bräuchte er eine Zeit aus der Umgebung.
- `DC->feederSelection` für die übrigen Listen (UI_FeederSelection: Cvars, Figurenwahl mit uiEra/uiModelIndex) nur gemeldet;
  Mausrad über Listen (`A_MWHEELUP/DOWN` in `Item_ListBox_HandleKey`) und das Ziehen des Daumens nicht nachgebaut.
- `setsiegeobjbuttons` (MP, sperrt den gewählten Knopf über `Menu_ItemDisable`) weiter nur gemeldet.
- SP-uiScripts `md_viewweaponwheel`/`md_viewforcewheel` brauchen den Spieler (`svs.clients[0]`) – ohne Spiel tun sie nichts.
- Aus md9 seit dem 16.11., von den Programmen dieser Platte (15.11.) noch nicht gezeichnet: `_UI_DrawRect` ohne doppelte Ecken,
  `Fade` mit Klemme, `PC_Script_GluePaths`.
- Die Cvar-Vorgaben von Movie Duels MP kommen weiter aus OpenJK MP (`tools/gen_menue_cvarvorgaben.py`: „Movie Duels hat keine
  Mehrspieler-Quellen“ – inzwischen gibt es `codemp/ui/ui_xcvar.h` und `codemp/client/cl_main.cpp` in md9, z. B. `g_cursor 10`,
  `ui_char_model jedi_hm`).
- Jedi Academy mit `ui_freeSaber 1`: `UpdateForceUsed` schreibt die Kosten 0 in `bgForcePowerCost`, das Bild der ersten Stufe von
  Säbelangriff/-abwehr wäre `forcestar0`; der Nachbau nimmt dort die feste Tabelle (unter Movie Duels jetzt richtig). Nicht
  angefasst, weil sich unter Jedi Academy nichts ändern sollte.
- OpenJK MP zeichnet die senkrechte Leiste von FEEDER_Q3HEADS um 2 nach links (`codemp/ui/ui_shared.c:5661`) – nicht im Nachbau.

## 6b. Versehen: fremde Arbeitsausgabe überschrieben

- **Was:** `Y:\werkzeuge\nebel2\lints.txt` und `lints_voll.txt` (Arbeitsausgaben des abgeschlossenen Pakets NEBEL2) enthalten seit
  dem 18.11.2026 10:38 die Lint-Ergebnisse von **p_md9od** (Stand 797c1905b), nicht mehr die von NEBEL2.
- **Warum:** meine Kopie von `nebel2\lints.py` hatte nach einem fehlerhaften `sed` noch die Ausgabepfade des Vorgängers; der
  Lint-Lauf über `Y:\p_gd` schrieb dorthin. Das Original war nicht gesichert. Die NEBEL2-Werte stehen in den NEBEL2-Notizen.
- **Danach:** an den Hauptchat gemeldet, dort auf seine Weisung nichts wiederhergestellt und nichts weiter angefasst; das Skript
  schreibt nur noch in den eigenen Werkzeugordner.

## 7. Handbuch

- Kein Handbuchbild aufgenommen. Die Bilder `m_*` zeigen das Hauptmenü, Probemenüs und die Seitenleisten; keines der 16 geänderten
  Menüs von Movie Duels kommt darin vor (Liste in 5).
- Handbuchtext nicht geändert (`tools/handbuch` gehört in dieser Runde 1920). Vorschlag für den Hauptchat, im Absatz
  „**{{MeBedienen}}** runs the menu like the game …“ (`tools/handbuch/inhalt_menue*.py` und Übersetzungen) hinter
  „… yes/no, multi choice and sliders change their cvar,“ einfügen:
  - en: list boxes scroll by their arrows and page areas and select the row under the pointer (a second click within 300 ms runs `doubleclick`), an item locked with `disable` is drawn in the menu's disable colour and takes neither pointer nor click,
  - de: Listen rollen über ihre Pfeile und Seitenflächen und wählen die Zeile unter dem Zeiger (ein zweiter Klick binnen 300 ms führt `doubleclick` aus), ein mit `disable` gesperrtes Element wird in der Sperrfarbe des Menüs gezeichnet und nimmt weder Zeiger noch Klick,
  - zh: 列表通过箭头和翻页区域滚动，并选择指针下的行（300 毫秒内的第二次点击会执行 `doubleclick`），用 `disable` 锁定的元素以菜单的禁用颜色绘制，既不响应指针也不响应点击，
  - ja: リストは矢印とページ領域でスクロールし、ポインターの下の行を選択します（300 ミリ秒以内の 2 回目のクリックで `doubleclick` を実行）。`disable` でロックされた要素はメニューの無効色で描かれ、ポインターにもクリックにも反応しません。
  - es: las listas se desplazan con sus flechas y zonas de página y seleccionan la fila bajo el puntero (un segundo clic en 300 ms ejecuta `doubleclick`), un elemento bloqueado con `disable` se dibuja en el color de bloqueo del menú y no acepta ni el puntero ni el clic,
  - cs: seznamy se posouvají šipkami a plochami pro stránkování a vybírají řádek pod ukazatelem (druhý klik do 300 ms spustí `doubleclick`), prvek zamčený příkazem `disable` se kreslí barvou zámku nabídky a nepřijímá ukazatel ani klik,

## 8. Changelog

### English
- Menu editor, Movie Duels multiplayer: the force menus draw the twelve powers ported from single player (Stasis … Projection) as stars and circles like the game, with Movie Duels' own force rules and costs; texts come from Movie Duels' string files (ranks, skill, game types, "Auto (faction)", "MovieDuels" server filter).
- Menu editor, Use mode: list boxes react to the pointer like the game – arrows, page areas, selecting a row, double click; a locked item (script "disable") is greyed out and takes neither pointer nor click.
- Menu editor, Movie Duels: the character selection is drawn as a grid with its frames and, in multiplayer, lists the characters the game lets you play; the weapon wheel greys out weapons the player does not have; the saber menus list Movie Duels' hilts; the admin menu lists the holocrons; a multiple choice may have up to 128 values.

### Deutsch
- Menü-Editor, Movie Duels Mehrspieler: Die Kraftmenüs zeichnen die zwölf aus dem Einzelspieler portierten Kräfte (Stasis … Projection) als Sterne und Kreise wie das Spiel, mit den eigenen Kraftregeln und Kosten von Movie Duels; die Texte kommen aus den Textdateien von Movie Duels (Ränge, Schwierigkeit, Spielarten, „Auto (faction)“, Serverfilter „MovieDuels“).
- Menü-Editor, Bedienen: Listen reagieren auf den Zeiger wie im Spiel – Pfeile, Seitenflächen, Zeile wählen, Doppelklick; ein gesperrtes Element (Skript „disable“) ist ausgegraut und nimmt weder Zeiger noch Klick.
- Menü-Editor, Movie Duels: Die Figurenwahl wird als Raster mit ihren Rahmen gezeichnet und zeigt im Mehrspieler die Figuren, die das Spiel spielen lässt; das Waffenrad graut Waffen aus, die der Spieler nicht hat; die Säbelmenüs zeigen die Griffe von Movie Duels; das Admin-Menü zeigt die Holocrons; eine Mehrfachwahl darf bis zu 128 Werte haben.

### 中文
- 菜单编辑器，Movie Duels 多人模式：原力菜单像游戏一样用星形和圆圈绘制从单人模式移植的十二种原力（Stasis … Projection），并采用 Movie Duels 自己的原力规则和花费；文字取自 Movie Duels 的文本文件（等级、难度、游戏类型、“Auto (faction)”、服务器筛选“MovieDuels”）。
- 菜单编辑器，操作模式：列表像游戏中一样响应指针——箭头、翻页区域、选择行、双击；被锁定的元素（脚本“disable”）变灰，既不响应指针也不响应点击。
- 菜单编辑器，Movie Duels：角色选择以带边框的网格绘制，在多人模式中列出游戏允许使用的角色；武器轮盘将玩家没有的武器变灰；光剑菜单列出 Movie Duels 的剑柄；管理菜单列出全息记录仪；多选项最多可有 128 个值。

### 日本語
- メニューエディター、Movie Duels マルチプレイヤー：フォースメニューは、シングルプレイヤーから移植された 12 のフォース（Stasis … Projection）をゲームと同じく星と丸で描き、Movie Duels 独自のフォース規則とコストを使います。文字列は Movie Duels のテキストファイルから取ります（ランク、難易度、ゲームタイプ、「Auto (faction)」、サーバーフィルター「MovieDuels」）。
- メニューエディター、操作モード：リストはゲームと同じようにポインターに反応します（矢印、ページ領域、行の選択、ダブルクリック）。ロックされた要素（スクリプト「disable」）は灰色になり、ポインターにもクリックにも反応しません。
- メニューエディター、Movie Duels：キャラクター選択は枠付きのグリッドで描かれ、マルチプレイヤーではゲームでプレイできるキャラクターを一覧表示します。武器ホイールはプレイヤーが持っていない武器を灰色にします。セーバーメニューは Movie Duels のヒルトを一覧表示します。管理メニューはホロクロンを一覧表示します。複数選択は最大 128 個の値を持てます。

### Español
- Editor de menús, multijugador de Movie Duels: los menús de la Fuerza dibujan los doce poderes portados del modo de un jugador (Stasis … Projection) como estrellas y círculos igual que el juego, con las reglas y costes propios de Movie Duels; los textos salen de los archivos de texto de Movie Duels (rangos, dificultad, tipos de partida, «Auto (faction)», filtro de servidores «MovieDuels»).
- Editor de menús, modo Usar: las listas reaccionan al puntero como en el juego: flechas, zonas de página, selección de fila, doble clic; un elemento bloqueado (script «disable») aparece en gris y no acepta ni el puntero ni el clic.
- Editor de menús, Movie Duels: la selección de personaje se dibuja como una cuadrícula con sus marcos y, en multijugador, lista los personajes que el juego permite jugar; la rueda de armas muestra en gris las armas que el jugador no tiene; los menús de sable listan las empuñaduras de Movie Duels; el menú de administración lista los holocrones; una opción múltiple puede tener hasta 128 valores.

### Čeština
- Editor nabídek, Movie Duels pro více hráčů: nabídky Síly kreslí dvanáct schopností přenesených z hry pro jednoho hráče (Stasis … Projection) jako hvězdy a kroužky stejně jako hra, s vlastními pravidly a cenami Síly z Movie Duels; texty pocházejí z textových souborů Movie Duels (hodnosti, obtížnost, typy her, „Auto (faction)“, filtr serverů „MovieDuels“).
- Editor nabídek, režim Ovládání: seznamy reagují na ukazatel jako ve hře – šipky, plochy pro stránkování, výběr řádku, dvojklik; zamčený prvek (skript „disable“) je zašedlý a nepřijímá ukazatel ani klik.
- Editor nabídek, Movie Duels: výběr postavy se kreslí jako mřížka s rámečky a ve hře pro více hráčů uvádí postavy, za které hra dovolí hrát; kolo zbraní zašedí zbraně, které hráč nemá; nabídky mečů uvádějí jílce z Movie Duels; nabídka správce uvádí holokrony; vícenásobná volba může mít až 128 hodnot.
