# TESTER2111: zwei Himmel mit Sonne, Textur auf eine ganze Brush-Entity, Schalter ueber den Neustart

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_tester2111.md` (21.11.2026 abends, mit Nachtrag Teil 3), Worktree `Y:\p_ap8`, Zweig
`p_tester2111`, Basis karte1 beee9a222, umgesetzt auf 8e9fe802b und zuletzt 48576955e. Werkzeuge `Y:\werkzeuge\tester2111` (`UEBERGABE.md`, Patchskripte, die Karte des Testers -
die Karte kommt nie ins Repo, ins Handbuch oder in ein Paket). Drei Meldungen eines Testers (ueber shank):

> 1. another bug in the program, tho i need to test ingame, cause maybe the program cant handle atm 2 sunExt infos. sunExt is where the
>    sun should go with its color. atm i am using 2 skyboxes in the map and the program uses the latest skybox shader color.
> 2. when i press shift+L i see the entity list, there there are like func_breakable groups for example. when i click like the title of
>    that group (like func_breakable) it selects all the brushes, but if i want to quickly retexture it it does not work.
> 3. when i click on something like texture lock and vertex lock when i quit and come back it should be the same

Die Karte des Testers hat zwei Himmelsshader: einen oberen (76 Seiten, oben, z 2112..16384) und
einen zweiten (12 Seiten, ein Bereich tief darunter, z -30843..-5195) - zwei getrennte Bereiche unter je einem Himmel. Die Shader
(eigene Texturen des Testers) liegen nicht vor.

## 1. Teil 1: zwei Himmelsshader mit q3map_sun / q3map_sunExt

### Was q3map2 macht (Massstab: das Spiel nach dem Kompilieren)
Quelle: `third_party/q3map2/tools/quake3/q3map2` (die q3map2 von NetRadiant-Custom, mit der das Programm baut).
- `shaders.cpp:1068-1118`: jede Zeile `sun` / `q3map_sun` / `q3map_sunExt` eines Shaders wird eine Sonne (`si.suns.emplace_back`), der
  Shader bekommt `surfaceparm sky`.
- `light.cpp:591-638` (CreateSurfaceLights): ueber alle Flaechen der BSP - jeder benutzte Shader mit Sonnen legt sie EINMAL an
  (`CreateSunLight` :622, danach `si_.suns.clear()` :623). **Es entstehen die Sonnen aller Himmelsshader, nicht nur die des letzten.**
- `light.cpp:604-611` (assign_sky_index): jeder Shader mit Sonne oder Himmelslicht bekommt eine eigene Nummer (`skyIndex`, hoechstens
  `MAX_SKIES` 32, q3map2.h:180); `light.cpp:113`: `light.skyIndex = sun.skyIndex` (Himmelslicht :248).
- `light_trace.cpp:1304-1310` (TraceTriangle): Himmelsflaechen verdecken nie ("don't trace against sky"), der Strahl merkt sich ihre
  Nummer (`bit_enable( trace->skyIndices, si->skyIndex )`).
- `light.cpp:1119-1131` (LightContributionToSample, Sonne): dunkel, wenn der Strahl keinen Himmel traf, etwas Deckendes traf oder -
  ohne `-onesky` - **die Nummer der Sonne nicht dabei ist**. Ebenso das Lichtgitter (:1414-1418) und das GPU-Backen
  (src/q3map2/bhed_gpubacken.hlsl:564, :831).
- `-onesky` (light.cpp:3059-3060, help.cpp:251: "Fallback to old behavior: any sky emits total of all suns/skylights in the map"): jede
  Sonne durch jeden Himmel - so rechnen auch aeltere q3map2 (2.5.17 von GtkRadiant 1.5).
- Das Spiel selbst (OpenJK `code/rd-vanilla/tr_shader.cpp:2231-2260`) merkt sich nur die Richtung der zuletzt gelesenen Sonne
  (`tr.sunDirection`) - fuer Modelle ohne Lichtgitter (tr_light.cpp:413); Lightmaps und Lichtgitter tragen beide Sonnen, jede in ihrem
  Bereich. Das Programm bildet das in der Mission-Vorschau schon so nach (bspgeo `sonneAusShadern`).

### Was das Programm machte
- Echtzeit-Licht (`echtLichterSammeln`, src/karte/echtlicht.cpp): legte die Sonnen ALLER Himmelsshader an (je Shader einmal) - aber
  jede schien durch JEDEN Himmel: die Karte S der Sonnenkarten (Himmelstiefe, gui/karte_gpu_win32.cpp `sonnenKarte`) nahm alle
  Himmelsflaechen (Art 2), die Schattenstrahlen (gui/karte_dxr.hlsl `dxrZurSonne`) jeden ersten Himmelstreffer. Beide Bereiche bekamen
  so beide Sonnen gemischt; dazu bekam nur die staerkste Sonne die Kaskaden (fein um die Kamera), jede andere eine Karte 1024 x 1024
  ueber die ganze Karte (auf der Karte des Testers rund 120 Einheiten je Bildpunkt) - sichtbar blieb vor allem die Farbe der einen.
- Sonst nimmt nichts eine Sonne aus dem Himmelsshader: Spielbild und Mission-Vorschau zeigen die gebackene Karte, das Backen ist q3map2.

### Ursache und Behebung
- Ursache: `sonnenKarte` (gui/karte_gpu_win32.cpp) rendert die Karte S aus allen Teilen der Art 2 (`schattenZiehen(..., 1U << 2,
  ...)`), `dxrZurSonne` (gui/karte_dxr.hlsl) nahm den ersten Treffer mit `kDxrKennungArt + 2` - die Nummer des Himmels gab es nicht.
- `EchtLicht::himmelNr`, `EchtSonne::himmelNr` (include/bhed/karte/echtlicht.h): die Nummer des Shaders; `echtLichterSammeln` gibt
  sie jeder Sonne und jedem Himmelslicht des Shaders mit (src/karte/echtlicht.cpp, `himmelPruefen`; wie light.cpp:113 / :248).
  Sonnen aus Entities (`_sun`) behalten -1 und scheinen wie in q3map2 durch jeden Himmel.
- `himmelsNummer` (gui/app_karte_echtlicht.cpp): je Shader mit Sonne oder Himmelslicht eine feste Nummer (Name ohne Gross/klein), sonst
  -1. Die Eimer der Schattengeometrie tragen fuer Art 2 den Namen eines solchen Himmels im Schluessel (`eimerText`), die Teile ihre
  Nummer (`SchattenTeil::himmel`, gui/karte_gpu.h). Eine Karte mit nur einem Himmel hat dieselben Eimer in derselben Folge.
- `sonnenTeile`: die Teile fuer die Karten einer Sonne ohne die Himmelsflaechen anderer Himmel (auch eines Himmels ohne Sonne) - sie
  verdecken in q3map2 nicht und fehlen deshalb in S und O. Tragen alle Himmelsflaechen die Nummer der Sonne, bleibt es die Liste selbst.
  Die Sonnenkarten merken sich die Nummer (`SonnenKarte::himmel`).
- Schattenstrahlen: Instanzen der Himmel mit Sonne tragen `0xFFFE00 + Nummer` (gui/karte_dxr_win32.cpp `szeneBauen`); `dxrZurSonne`
  geht an der Flaeche eines anderen Himmels vorbei weiter (hoechstens 8 Runden), die Nummer der Sonne kommt ueber `LichtGpu::zusatz[2]`
  (Nummer + 1, 0: jeder Himmel).
- Hauptsonne: mit Sonnen aus mehreren Himmeln bekommt die Sonne des Himmels ueber der Kamera die Kaskaden (`hauptHimmelRechnen`: je
  Himmel der Kasten seiner Flaechen, der Strahl von der Kamera des Editors zu seiner staerksten Sonne; der naechste Kasten gewinnt,
  gleich nahe: die staerkste Sonne wie bisher). Sonst saehe der Bereich, in dem die Kamera steht, nur die eine 1024er-Karte seiner Sonne
  ueber die ganze Karte. Einmal je Bild, Teil des Schluessels der gemerkten Lichtauswahl (`BlickMerk::hauptHimmel`).
- Nicht nachgebildet: `MAX_SKIES` (32) - ab dem 33. Himmel mit Sonne in einer Karte scheint dessen Sonne in q3map2 durch jeden Himmel.
- `BHED_T2111_VORHER=1` (nur Selbsttest) stellt im selben Programm das Verhalten davor her (Rot-Lauf).

## 2. Teil 2: Entity List, Klick auf den Titel einer Brush-Entity, dann Textur

### Was NetRadiant-Custom macht (Quelle Tag 20260114; Kopfdateien aus dem oeffentlichen Repo, `Y:\werkzeuge\tester2111\nrc`)
- `radiant/entitylist.cpp:253-263`: ein Klick auf eine Zeile waehlt die Instanz der Zeile (`Instance_getSelectable( *instance )
  ->setSelected( true )`) - beim Titel func_breakable die Entity, nicht ihre Pinsel.
- `libs/scenelib.h:730-735` (`parentSelected`), `radiant/brush.h:3605`: die Pinsel einer gewaehlten Entity werden gewaehlt gezeichnet.
- `radiant/select.cpp:489-502` (Select_SetShader, ...Undo) -> `brushmanip.cpp:646-647` (Scene_BrushSetShader_Selected) ->
  `Scene_ForEachSelectedBrush_ForEachFace` -> `brush.h:4073-4091` (BrushSelectedVisitor, Scene_forEachSelectedBrush): besucht nur
  GEWAEHLTE Pinsel (`Instance_getBrush( instance )` der gewaehlten Instanz) - die Entity ist kein Pinsel, es passiert nichts (ein leerer
  Rueckgaengig-Schritt "textureNameSetSelected"). Ebenso Verschieben/Skalieren/Drehen der Textur (brushmanip.cpp:515-626) und Fit.
- **NRC tut also dasselbe wie das Programm** - das Programm war hier 1:1 portiert. Behoben als NRC-Fehler (Memory "Karteneditor":
  keine NRC-Fehler uebernehmen): was gewaehlt aussieht, bekommt die Textur.

## 3. Teil 3: Schalter ueber den Neustart

### Was NetRadiant-Custom dauerhaft speichert (GlobalPreferenceSystem().registerPreference, 134 Eintraege in radiant/ und plugins/entity)
Abgeglichen mit `einstellungenLaden`/`einstellungenSpeichern` (gui/app_karte_menue.cpp). Gespeichert war schon fast alles; es fehlten
die Schalter (Haken im Menue, Knoepfe):
| NRC (Datei) | Befehl | Feld im Programm |
|---|---|---|
| TextureLock (brushmodule.cpp:179) | TogTexLock | karte.kontext.texturLock |
| TextureVertexLock (brushmodule.cpp:180) | TogTexVertexLock | bearbeitung.texturEckenSperre |
| ShowSize2d, ShowCrosshair, SI_ShowCoords, SI_ShowOutlines, SI_ShowAxis, ShowWorkzone2d (xywindow.cpp) | View > Show ... | anzeige.* |
| SI_ShowAngles, SI_ShowNames, SI_ShowBboxes, SI_ShowConnections, LightRadiuses (plugins/entity/entity.cpp) | View > Show ... | anzeige.* |
| XYVIS, XZVIS, YZVIS (xywindow.cpp:2306-2308) | ToggleView, ToggleFrontView, ToggleSideView | schwebendSichtbar[2..0] |
Nicht gespeichert, wie in NRC: CamVIS (camwindow.cpp:2565 auskommentiert), ToggleGrid, ShowBlocks. Bewusst nicht: die Farben und
GUITheme (sie folgen dem Farbschema des Programms, Entscheidung shank), InstalledDevFilesPath (kein Installieren von Dev-Dateien im
Programm).

### Behebung Teil 2
- `gewaehltePrimitiveMitGanzen` (include/bhed/karte/komponenten.h, src/karte/komponenten.cpp): die gewaehlten Primitive und dazu die
  sichtbaren Primitive jeder als Ganzes gewaehlten Entity (was die Ansichten gewaehlt zeigen), jedes einmal.
- src/karte/texturbefehle.cpp `gewaehltePinsel`, `gewaehltePatches` (Tasten Shift/Scale/Rotate, Fit, Projektion, Werte des Surface
  Inspectors, Invertieren) und `siAusAuswahl` (die Anzeige des Surface Inspectors) nehmen sie.
- src/karte/auswahlbefehle.cpp `ganzeDazu`: `shaderSetzen` (Klick im Texturbrowser, Rechtsklick-Shader) und `texturenErsetzen` mit
  "nur in der Auswahl". Ein Rueckgaengig-Schritt wie bisher.

### Teil 2b: Zeilen der Entity List (Befund TEMPO5 ueber main)
- Befund: die offene Entity List baute in jedem Bild alle Zeilen neu (`listenZeilen`: alle Entities, sortiert; Filter; die Breite jeder
  sichtbaren Zeile mit `CalcTextSize`; je gewaehlter Zeile eine Suche ueber alle Zeilen).
- Behebung (gui/app_karte_entitaeten.cpp `listeAktuell`, `ListenMerk`): die Zeilen, die sichtbaren, die breiteste und ein Verzeichnis
  Instanz -> Zeile werden nur neu gebaut, wenn sich `karte::aenderungenGesamt()` (jedes Objekt der Karte), `objekteZerstoert()`, die
  Liste der Entities, der Ladezaehler, der Kartenname, der Namensschluessel (Entity Names = Targetnames), die aufgeklappten Knoten, der
  Filter oder die Schrift geaendert haben. Die Auswahl baut nichts neu (sie faerbt beim Zeichnen). Geschlossen haelt die Liste nichts
  fest. Zaehler `tempo.entListeNeubauten`, `tempo.entListeZeilen` (gui/karteneditor.h), Probe `entitaetenListeProbe` (gemerkt gegen frisch).
  `BHED_T2111_VORHER=1` baut wie vorher in jedem Bild (Rot-Lauf).

### Behebung Teil 3
- gui/app_karte_menue.cpp `einstellungenLaden` / `einstellungenSpeichern`: die 16 Schalter oben, Vorgaben wie NRC (auch nach "Reset
  Registry").
- Sichern bei Aenderung (wie das Build-Menue, ZUSTAND Punkt 0): die Befehle TogTexLock/TogTexVertexLock (gui/app_karte_auswahl.cpp),
  die Schalter von View > Show und ToggleView/FrontView/SideView (gui/app_karte_befehle.cpp) und der Schliessknopf der schwebenden
  Ansichten (gui/app_karte.cpp `schwebend`) rufen `einstellungenSpeichern`; das Zwischensichern schreibt die behaved.cfg nach
  hoechstens 2 s.

## 4. Rot und Gruen (Selbsttest ke_tester2111, gui/selbsttest_tester2111.inc)

Testkarte: drei Hoefe 1280 x 1280, 768 hoch, Steinboden, Waende und Decke aus Himmelspinseln: A `textures/t2111/himmel_rot`
(`q3map_sun 1 0.25 0.2 150 0 55`), B `himmel_blau` (`q3map_sunExt 0.2 0.4 1 150 180 55 2 4`), C `himmel_leer` (ohne Sonne); in jedem
Hof ein Punkt-Entity (sonst fuellt q3map2 die Hoefe ohne Entity als Leere - erster Rot-Lauf: gebaut nur Hof A, 6 Flaechen). Gemessen
der Boden je Hof (Mitte 32 x 32 des Bilds 1920 x 1080) im Echtzeit-Licht mit Schattenkarten und mit Schattenstrahlen (DXR, RTX 4070,
90 Strukturen) gegen das Schnell-Backen (q3map2 -light -fast, Prozessor). Grenze 4 Stufen.

| Hof | Rot (BHED_T2111_VORHER=1) Karten / Strahlen | gebaut | Abw. | Gruen Karten / Strahlen | Abw. |
|---|---|---|---|---|---|
| A rot | 26.5 12.6 19.9 / gleich | 22.0 4.7 3.2 | 16,7 | 22.1 4.8 3.3 / gleich | 0,14 |
| B blau | 26.5 12.6 19.9 / gleich | 4.2 7.7 16.5 | 22,3 | 4.3 7.7 16.6 / gleich | 0,10 |
| C ohne Sonne | 26.5 12.6 19.9 / gleich | 0.0 0.0 0.0 | 26,5 | 0.0 0.0 0.0 / gleich | 0,00 |

Vor dem Programm mit dem Fix lief derselbe Test im Programm ohne Fix (Lauf rot_, Karte noch ohne Punkt-Entities): Hof A ebenso
26.5 12.6 19.9 gegen gebaut 22.0 4.7 3.2 - der Schalter VORHER gibt dasselbe Bild wie das alte Programm.

Teil 2 (Karte: Welt-Pinsel und func_breakable aus drei Pinseln, Umschalt+L, Klick auf die Zeile func_breakable, M1 auf t2111/kiste):
| Schritt | Rot (ohne Fix) | Gruen |
|---|---|---|
| Textur | 0 von 3 Pinseln, kein Rueckgaengig-Schritt | 3 von 3, "textureNameSetSelected", Welt-Pinsel unveraendert |
| Strg+Z | (nichts zurueckzunehmen) | alle drei in einem Schritt wie vorher |
| TexShiftLeft / TexRotateClock / TexScaleUp / FitTexture | je 0 von 3 | je 3 von 3 ("brushShiftTexture -x -8 -y 0", "brushRotateTexture -angle -45", "brushScaleTexture -x 0 -y 0.5", "textureAutoFit"), Strg+Z je wie vorher |
Rot 6 FEHLER, Gruen 0.

Teil 3 (Lauf 1 ke_tester2111 stellt 16 Schalter um, Lauf 2 ke_tester2111neu startet mit dessen Einstellungen):
| | Rot (ohne Fix) | Gruen |
|---|---|---|
| Lauf 1: sofort in settings.karte | 16 FEHLER ("TextureLock=(fehlt)" ...) | 16 OK |
| Lauf 1: nach 5 s in der behaved.cfg | FEHLER | OK |
| Lauf 2: jeder Schalter wie vor dem Beenden | 16 FEHLER | 16 OK (Erwartung aus t2111_erwartet.txt von Lauf 1) |

Gesamt: Rot ke_tester2111 9 OK / 28 FEHLER, ke_tester2111neu 2 OK / 16 FEHLER; Gruen 37 OK / 0 FEHLER und 18 OK / 0 FEHLER.

Teil 2b (Entity List, Teil "liste" der Gruppe; Karte mit 400 info_notnull, func_breakable, Welt-Pinsel; Liste offen):
| Schritt | Rot (BHED_T2111_VORHER=1) | Gruen |
|---|---|---|
| 30 Bilder Stillstand | 35 Neubauten, 14105 Zeilen gebaut (470 je Bild) | 0 Neubauten |
| func_breakable aufgeklappt / targetname + Entity Names = Targetnames / Filter "kiste" | je 17 Neubauten in 12 Bildern | je 1 Neubau, Zeilen = frisch gebaute |
| func_breakable gewaehlt (nur die Auswahl) | (je Bild) | 0 Neubauten |

## 4b. Gegenprobe, Handbuch, gemeinsame Dateien
- Umgesetzt auf karte1 8e9fe802b, dann 48576955e (ohne Konflikt). Auf 8e9fe802b (Teile 1-3, ohne Entity-List-Zeilen): ke_karte 393 OK /
  0 FEHLER (1 uebersprungen, Daten fehlen), ke_licht 160/0, ke_tester1811 71/0, ke_befehle 1667/0 (Direct3D 12); Direct3D 11:
  ke_tester1811 70/0, ke_tester2111 36/0 (ohne Schattenstrahlen, Werte wie unter D3D12). ctest -j8: 295 von 295.
- Endstand auf 48576955e (alle Commits, Programm aus dem eigenen Bau, Direct3D 12): ke_tester2111 44 OK / 0 FEHLER (Teile sonnen,
  gruppe, liste, schalter), ke_tester2111neu 18/0, ke_grund 761/0, ke_karte 397/0 (1 uebersprungen, Daten fehlen), ke_befehle 1667/0.
  Rot der Entity List (BHED_T2111_VORHER=1, Teil liste): 5 FEHLER (Zahlen oben). ke_licht und ke_tester1811 liefen auf 8e9fe802b
  gruen (siehe oben); was danach dazukam (Entity List, PRUEF4-Schreibstellen), beruehrt ihr Zeichnen nicht.
- Lints 0 von 33 rot; `python -I tools/gen_i18n.py` (in einer Kopie) und `python -I tools/gen_hilfe_orte.py --check` ohne Unterschied -
  keine neuen Texte im Programm.
- Handbuchtexte (kein Bild, HTML nicht neu erzeugt): `tools/handbuch/inhalt_karte7.py` (Echtzeit-Licht: Listenpunkt "Mehrere Himmel"),
  `tools/handbuch/inhalt_karteneditor.py` (Texturbrowser: Textur auf eine ganze Brush-Entity; Schalter ueber den Neustart),
  `inhalt_es.py`, `inhalt_cs.py`.
- Handbuchbilder: keine betroffen - die Handbuchszenen mit Echtzeit-Licht haben hoechstens einen Himmelsshader (stufe9c himmelKarte:
  textures/fur/sky), die Schalter stehen in frischen Einstellungen auf den alten Vorgaben, die Entity List zeichnet dieselben Zeilen.
- Gemeinsame Dateien: include/bhed/karte/echtlicht.h, src/karte/echtlicht.cpp, gui/app_karte_echtlicht.cpp, gui/karte_gpu.h,
  gui/karte_gpu_win32.cpp (eine Zeile im Shader), gui/karte_dxr.h, gui/karte_dxr.hlsl, gui/karte_dxr_win32.cpp,
  include/bhed/karte/komponenten.h, src/karte/komponenten.cpp, src/karte/texturbefehle.cpp, src/karte/auswahlbefehle.cpp,
  gui/app_karte_menue.cpp, gui/app_karte_auswahl.cpp, gui/app_karte_befehle.cpp, gui/app_karte.cpp, gui/app_karte_entitaeten.cpp,
  gui/karteneditor.h (TempoZahlen: entListeNeubauten, entListeZeilen; entitaetenListeProbe), gui/selbsttest.cpp (Include und Gruppe),
  tools/testrunde.py (ke_tester2111, ke_tester2111neu), tools/test_betroffen.py ("tester" -> karteneditor), Handbuchtexte oben.
- Laufordner nach der Abgabe geloescht: build/laeufe_t2111 (17 Laeufe, 8,6 GB) und die Programmkopie exe_b3 (78 MB); die Summen und Pruefzeilen liegen in `Y:\werkzeuge\tester2111\summen`.

## 5. Antwort fuer den Tester (englisch)

> **Two skies with q3map_sun / q3map_sunExt.** q3map2 (that is what you see in the game after compiling) creates the suns of ALL sky
> shaders your map uses - every `q3map_sun` / `q3map_sunExt` line of every sky shader becomes a sun, not just the last one. The q3map2
> of NetRadiant-Custom, which JK Studio also compiles with, gives every sky shader with a sun its own number, and a sun only lights a
> spot if the line from that spot towards the sun leaves through a face of ITS OWN sky. So with your two skyboxes each area gets the
> sun of the sky above it, and an area under a sky without a sun gets no sun at all. Only with the `-onesky` switch (or an old q3map2
> such as 2.5.17 from GtkRadiant 1.5) does every sun shine through every sky. (The engine itself keeps only the direction of the last
> sun it read, for models without a light grid - the lightmaps and the light grid have both suns, each in its own area.)
>
> **What JK Studio does now:** the real-time light already made both suns, but it let each of them shine through every sky, so both
> of your areas got a mix of both suns - and only the strongest sun had the fine shadow cascades, the other one a single coarse shadow
> map over the whole map, which is why you mostly saw one sky's colour. Now each sun shines only through the faces of its own sky,
> exactly like q3map2 (with shadow maps and with ray-traced shadows), and the sun of the sky above the camera gets the fine shadows.
> In our test map with three courtyards (red sun, blue sun with q3map_sunExt, a sky without a sun) the real-time light now matches
> the compiled map within 0.2 of 255.

## 6. Changelog

## English

- Map editor, real-time light: with several sky shaders that have a sun (`q3map_sun`, `q3map_sunExt`) or `q3map_skyLight`, each sun shines only through the faces of its own sky, as q3map2 lights the map - two areas under two skies each get their own sun, an area under a sky without a sun gets none. Before, every sun shone through every sky and both areas got a mix. The sun of the sky above the camera gets the fine shadow cascades.
- Map editor: when a whole brush entity is selected - for example by a click on its line in the Entity List (Shift+L) - a texture from the texture browser goes onto all its brushes and patches in one undo step; the texture keys (shift, scale, rotate), Fit and the Surface Inspector work on them too. Before, nothing happened (as in NetRadiant-Custom).
- Map editor: Texture Lock, Texture Vertex Lock and the switches under View > Show (size, crosshair, coordinates, window outline, axes, workzone, angles, names, boxes, connections, light radii) stay as you left them after a restart, like NetRadiant-Custom's preferences.
- Map editor: the open Entity List rebuilds its rows only when the map, the expanded rows or the filter change - on big maps the editor stays smooth while the list is open.

## Deutsch

- Karten-Editor, Echtzeit-Licht: Bei mehreren Himmels-Shadern mit Sonne (`q3map_sun`, `q3map_sunExt`) oder `q3map_skyLight` scheint jede Sonne nur durch die Flächen ihres eigenen Himmels, so wie q3map2 die Karte beleuchtet - zwei Bereiche unter zwei Himmeln bekommen je ihre eigene Sonne, ein Bereich unter einem Himmel ohne Sonne keine. Vorher schien jede Sonne durch jeden Himmel und beide Bereiche bekamen eine Mischung. Die Sonne des Himmels über der Kamera bekommt die feinen Schattenstufen.
- Karten-Editor: Ist eine ganze Brush-Entity gewählt - zum Beispiel nach einem Klick auf ihre Zeile in der Entity-Liste (Umschalt+L) -, kommt eine Textur aus dem Texturbrowser auf alle ihre Brushes und Patches, in einem Rückgängig-Schritt; die Textur-Tasten (verschieben, skalieren, drehen), Fit und der Surface Inspector wirken ebenso auf sie. Vorher passierte nichts (wie in NetRadiant-Custom).
- Karten-Editor: Texture Lock, Texture Vertex Lock und die Schalter unter View > Show (Größe, Fadenkreuz, Koordinaten, Fensterrahmen, Achsen, Arbeitsbereich, Winkel, Namen, Kästen, Verbindungen, Lichtradien) bleiben nach einem Neustart so, wie du sie verlassen hast, wie die Einstellungen von NetRadiant-Custom.
- Karten-Editor: Die offene Entity-Liste baut ihre Zeilen nur noch neu, wenn sich die Karte, die aufgeklappten Zeilen oder der Filter ändern - auf großen Karten bleibt der Editor flüssig, solange die Liste offen ist.

## 中文

- 地图编辑器,实时光照:有多个带太阳(`q3map_sun`、`q3map_sunExt`)或 `q3map_skyLight` 的天空着色器时,每个太阳只透过它自己天空的面照射,与 q3map2 照亮地图的方式相同——两个天空下的两个区域各自得到自己的太阳,没有太阳的天空下的区域则没有阳光。以前每个太阳都透过每片天空照射,两个区域得到的是混合光。摄像机上方那片天空的太阳获得精细的阴影级联。
- 地图编辑器:选中整个画刷实体时(例如在实体列表(Shift+L)中点击它的那一行之后),纹理浏览器中的纹理会放到它的所有画刷和面片上,只占一个撤销步骤;纹理快捷键(平移、缩放、旋转)、Fit 和表面检查器也同样作用于它们。以前什么都不会发生(与 NetRadiant-Custom 相同)。
- 地图编辑器:Texture Lock、Texture Vertex Lock 以及 View > Show 下的开关(尺寸、十字线、坐标、窗口边框、坐标轴、工作区、角度、名称、包围盒、连线、灯光半径)在重新启动后保持你离开时的状态,与 NetRadiant-Custom 的首选项相同。
- 地图编辑器:打开的实体列表只在地图、展开的行或过滤条件改变时才重新生成各行——在大地图上列表打开时编辑器也保持流畅。

## 日本語

- マップエディター、リアルタイムライト:太陽(`q3map_sun`、`q3map_sunExt`)または `q3map_skyLight` を持つ空シェーダーが複数あるとき、各太陽は自分の空の面を通してだけ照らします。q3map2 がマップを照らす方法と同じで、2 つの空の下の 2 つの領域はそれぞれ自分の太陽を受け、太陽のない空の下の領域には太陽の光が届きません。以前はどの太陽もすべての空を通して照らし、両方の領域が混ざった光を受けていました。カメラの上にある空の太陽が細かい影のカスケードを受け持ちます。
- マップエディター:ブラシエンティティ全体が選択されているとき(たとえばエンティティ一覧(Shift+L)でその行をクリックしたあと)、テクスチャブラウザーのテクスチャはそのすべてのブラシとパッチに 1 回の元に戻す操作で貼られます。テクスチャのキー(移動・拡大縮小・回転)、Fit、Surface Inspector も同じように働きます。以前は何も起きませんでした(NetRadiant-Custom と同じ)。
- マップエディター:Texture Lock、Texture Vertex Lock、View > Show のスイッチ(サイズ、十字線、座標、ウィンドウの枠、軸、作業範囲、角度、名前、ボックス、接続、ライトの半径)は、NetRadiant-Custom の設定と同じく再起動後も最後の状態のままです。
- マップエディター:開いているエンティティ一覧は、マップ・展開した行・フィルターが変わったときだけ行を作り直します。大きなマップでも一覧を開いたままエディターが滑らかに動きます。

## Español

- Editor de mapas, luz en tiempo real: con varios shaders de cielo con sol (`q3map_sun`, `q3map_sunExt`) o `q3map_skyLight`, cada sol brilla solo a través de las caras de su propio cielo, como q3map2 ilumina el mapa: dos zonas bajo dos cielos reciben cada una su propio sol, y una zona bajo un cielo sin sol no recibe ninguno. Antes cada sol brillaba a través de todos los cielos y ambas zonas recibían una mezcla. El sol del cielo que está sobre la cámara recibe las cascadas de sombra finas.
- Editor de mapas: si está seleccionada una entidad de brushes completa (por ejemplo, tras un clic en su línea de la lista de entidades, Mayús+L), una textura del navegador de texturas va a todos sus brushes y patches en un solo paso de deshacer; las teclas de textura (desplazar, escalar, girar), Fit y el Surface Inspector también actúan sobre ellos. Antes no pasaba nada (igual que en NetRadiant-Custom).
- Editor de mapas: Texture Lock, Texture Vertex Lock y los interruptores de View > Show (tamaño, cruz, coordenadas, marco de la ventana, ejes, zona de trabajo, ángulos, nombres, cajas, conexiones, radios de luz) se quedan tras reiniciar como los dejaste, igual que las preferencias de NetRadiant-Custom.
- Editor de mapas: la lista de entidades abierta solo vuelve a construir sus líneas cuando cambian el mapa, las líneas desplegadas o el filtro; en mapas grandes el editor sigue fluido con la lista abierta.

## Čeština

- Editor map, světlo v reálném čase: s více shadery oblohy se sluncem (`q3map_sun`, `q3map_sunExt`) nebo `q3map_skyLight` svítí každé slunce jen skrz plochy své vlastní oblohy, tak jak mapu osvětluje q3map2 - dvě oblasti pod dvěma oblohami dostanou každá své slunce, oblast pod oblohou bez slunce žádné. Dříve svítilo každé slunce skrz každou oblohu a obě oblasti dostaly směs. Slunce oblohy nad kamerou dostane jemné kaskády stínů.
- Editor map: je-li vybrána celá brushová entita (například po kliknutí na její řádek v seznamu entit, Shift+L), textura z prohlížeče textur se nanese na všechny její brushe a patche v jediném kroku zpět; klávesy textury (posun, měřítko, otočení), Fit i Surface Inspector působí také na ně. Dříve se nestalo nic (stejně jako v NetRadiant-Custom).
- Editor map: Texture Lock, Texture Vertex Lock a přepínače ve View > Show (velikost, zaměřovací kříž, souřadnice, rámeček okna, osy, pracovní oblast, úhly, názvy, kvádry, spojení, poloměry světel) zůstanou po restartu tak, jak jsi je nechal, stejně jako předvolby NetRadiant-Custom.
- Editor map: otevřený seznam entit znovu sestaví své řádky jen tehdy, když se změní mapa, rozbalené řádky nebo filtr - na velkých mapách zůstane editor s otevřeným seznamem plynulý.
