# Notizen NEBEL3 (18.11.): Nebel-Reste und Licht unter Movie Duels

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_nebel3.md`, Regeln `auftraege/regeln_parallel_1811.md`. Herkunft: NEBEL613 und NEBEL2
(`NOTIZEN_nebel613_1711.md`, `NOTIZEN_nebel2_1811.md`, jeweils "Offen"). Basis karte1 = f2816494c, Zweig `p_nebel3`, Worktree
`Y:\p_ap6`. Werkzeuge, Laeufe, Fotos: `Y:\werkzeuge\nebel3` (Uebergabe `UEBERGABE.md`).

Quellen: OpenJK `code/rd-vanilla` (Lesekopie `<altesSP>\m3\ojq\src`), Movie Duels Update 9 (`Y:\werkzeuge\sp_654alt\md9`, Stand
cb841d7, `code/rd-vanilla`). Der Selbsttest laeuft als Teil von `BHED_KARTE_NUR=nebel2` (Modus karteneditor); `BHED_NEBEL_NUR=<Liste>`
faehrt nur die genannten Punkte (a bis e NEBEL2, 1 ... NEBEL3; `gui/selbsttest_nebel3.inc`).

# Teil 1 (frueh abgegeben): Punkt 1 - r_gammaShaders von Movie Duels im Echtzeit-Licht

## 1.1 Ursache

Kein Nebelfehler, sondern ein Durchgang, der einer Ansicht fehlte.

| | Quelle (md9 `code/rd-vanilla`) |
|---|---|
| Schalter | `tr_init.cpp:1720` r_gammaShaders "1" (CVAR_ARCHIVE_ND, CVAR_LATCH); gilt, wenn die Karte Fragmentprogramme und 3D-Texturen kann (`:711-725`) |
| Durchgang | `tr_backend.cpp:1650-1727` RB_GammaCorrectRender: der Bildpuffer als Textur (`qglCopyTexImage2D`), ein Viereck ueber das ganze Bild, nur die Farbe (`qglColorMask` ohne Alpha, `:1691`) |
| Wann | `tr_backend.cpp:1749-1753` in RB_SwapBuffers: einmal je Bild, nach allem (Szene, Gluehen, 2D) |
| Programm | `tr_arb.cpp:118-123` gammaCorrectPxShader: `TEX r0, texcoord, texture[0], RECT; TEX result.color, r0, texture[1], 3D` - die Farbe ist die Koordinate in der Tabelle |
| Tabelle | `tr_image.cpp:1534-1578` R_SetGammaCorrectionLUT: 64 Stufen je Achse, `(int)(i / 63 * 255 + 0.5)` bei r_gamma 1 (`tr_init.cpp:1759`), mal 2^tr.overbright (0: r_overBrightBits "0", `:1727`); GL_LINEAR, GL_CLAMP_TO_EDGE (`:1422-1427`) |

OpenJK (und Jedi Outcast) haben das nicht. Bei r_gamma 1 ist die Tabelle fast die Einheit, aber nicht genau: Texel i liegt bei
(i + 0,5) / 64, die Werte bei i / 63 - `aus = (ein * 64 / 255 - 0,5) * 255 / 63`, also rund `ein * 1,016 - 2`. Dunkle Werte fallen um
2 Stufen (13 -> 11, 5 -> 3), um 128 bleibt es gleich, helle steigen um bis zu 2 (242 -> 244).

Im Programm: Mission-Vorschau und Spielbild ("Gebaute Karte wie im Spiel") legen die Tabelle seit rc608 ueber ihr Bild
(`gpu::spielGammaAnwenden`, damals aus der DLL gelesen; die Quelle von Update 9 bestaetigt Formel, Filter und Zeitpunkt). Das
Echtzeit-Licht des Karten-Editors tat es nicht - **das war die falsche Ansicht**. Darum die Wand ohne Nebel 12,5 (Echtzeit-Licht)
gegen 10,4 (Spielbild) unter Movie Duels, unter OpenJK alle gleich.

Die 1,70 Stufen aus NEBEL2 (Punkt B, Movie Duels, Spielbild und Vorschau) waren ein Fehler im **Sollwert des Tests**, nicht im Bild:
er mischte den Nebel ueber die gemessene Wand, die die Tabelle schon hatte. Im Spiel mischt RB_FogPass im Bildpuffer, die Tabelle
kommt am Ende darueber. Richtig gerechnet (je Bildpunkt: zurueck vor die Tabelle, mischen, runden, Tabelle) bleiben 0,3.

Die Mission-Vorschau (11,2 bzw. roh 13,1 gegen 12,5 im Spielbild, auch unter OpenJK): nur der Bildausschnitt. Die freie Kamera der
Vorschau hat 73,7 Grad in der Hoehe bei 1350 x 931 Bildpunkten, das Spielbild 90 Grad ueber 1920; 32 Bildpunkte um die Mitte zeigen in
der Vorschau ein fast doppelt so breites Stueck Wand. Im selben Wandausschnitt (20 Bildpunkte) misst die Vorschau 10,3 9,4 8,4 gegen
10,4 9,6 8,6 im Spielbild (Movie Duels) und 12,4 11,4 10,2 gegen 12,5 11,6 10,5 (OpenJK) - kein Lichtunterschied.

## 1.2 Behebung

- `kartegpu::spielGammaAnwenden` (`gui/karte_gpu_win32.cpp`): das laufende Ziel in eine Kopie aufloesen (mit Mehrfachabtastung das
  aufgeloeste Bild, wie glCopyTexImage2D aus dem Bildpuffer), dann ein Vollbild-Dreieck durch die Tabelle zurueck ins Ziel, nur
  die Farbe, ohne Tiefe. Der Pixel-Shader ist `gpu::spielGammaLadenPixelShaderHlsl` (`src/gpushader.cpp`): dieselben Zeilen wie der
  Shader von Vorschau und Spielbild (`kSpielGammaRechnung`, ein Text fuer beide), das Bild je Bildpunkt geladen statt abgetastet.
  Direct3D 11 und 12 (Abgeber) nehmen denselben Weg; die Raytracing-Schatten (DXR) aendern nur die Schatten im Shader des
  Echtzeit-Lichts, der Durchgang liegt dahinter.
- `gui/app_karte_cam.cpp`: unter Movie Duels nach der Szene und dem Gluehen (RB_DrawSurfs), vor Auswahl, Griffen und Linien des
  Editors; nur im Hauptbild (Spiegel-, Portalsicht und Himmelsportal stehen schon darin - im Spiel laeuft der Durchgang einmal je
  Bild). Was der Editor in die Szene zeichnet (Entity-Kaesten, Punktdatei), geht mit durch die Tabelle wie der Hintergrund.
- Genau einmal: liegt eine Vorlage als Spielbild unter den Pinseln und zeichnet das Echtzeit-Licht darueber, laesst das Spielbild
  seine Tabelle fuer dieses Bild aus (`spielbildFuerKamera(..., echtFolgt)`, `spielbildZeichnen(..., ohneTabelle)`), die Kamera legt
  sie am Ende ueber alles. Ersetzt das Spielbild die Pinsel (Schnell-Backen, bearbeitete fertige Karte), bleibt alles wie bisher.
- Unter OpenJK und Jedi Outcast laeuft kein Durchgang: dasselbe Bild wie vorher, Byte fuer Byte (Abschnitt 1.5).

## 1.3 Selbsttests mit der Tabelle im Sollwert

`gui/selbsttest_spielgamma.inc` (neu, vor allen anderen eingebunden): eine eigene Abschrift von R_SetGammaCorrectionLUT und dem
Lesen mit GL_LINEAR (nicht `gpu::spielGammaWert`) - `spielgamma::wert`, `byte`, `urbild`, `zurueck`, und `bild`/`roh`/`gemischt`, die
unter OpenJK nichts tun. Damit rechnen:

- `gui/selbsttest_nebel2.inc` Punkt B unter Movie Duels (`nebelGemischtMd`, je Bildpunkt; Grenze dort 1 statt 2, weil die
  Reihenfolge 1,7 und eine fehlende Tabelle 1,4 Stufen ausmacht)
- `gui/selbsttest_karte9d.inc` (Gruppe stufe9d, ke_karte): `nebelAbweichung` (Nebelbild nahe am Auge, t je Ecke), die beiden alten
  Schritte "Boden im Nebelpinsel" und "globaler Nebel", die Rampe gegen die Dreiecke der .bsp

## 1.4 Rot/Gruen

Selbsttest `BHED_KARTE_NUR=nebel2` mit `BHED_NEBEL_NUR=b,1` (rot) bzw. ganz (gruen), `rotgruen.sh`. Rot: Bau r1 = der Code von
Teil 1 ohne den Aufruf in `gui/app_karte_cam.cpp` (die Datei auf dem Stand der Basis), mit den Tests von heute; gruen: Bau a4.
Direct3D 12 und Direct3D 11 mit denselben Werten.

| Pruefung | rot (r1) | gruen (a4) |
|---|---|---|
| NEBEL3 1: Echtzeit-Licht unter Movie Duels, Punkt fuer Punkt Tabelle(Bild davor) | kein Durchgang; 12,5 11,7 10,6 statt 10,5 9,7 8,6: im Mittel 1,997, groesste 2 | Durchgang ja; Mittel 0,000000, groesste 0 |
| NEBEL3 1: Wand ohne Nebel, Echtzeit-Licht gegen Spielbild (Movie Duels) | 12,5 11,7 10,6 gegen 10,4 9,6 8,6: 2,09 | 10,5 9,7 8,6 gegen 10,4 9,6 8,6: 0,09 |
| NEBEL2 B: globaler Nebel im Echtzeit-Licht unter Movie Duels (Tabelle nach dem Mischen, Grenze 1) | 205,8 121,3 84,6 statt 207,2 120,7 84,1: 1,40 | 206,8 120,3 83,6 gegen 206,8 120,3 83,7: 0,06 |
| NEBEL2 B: dito Spielbild / Mission-Vorschau (das Bild war richtig, der Sollwert falsch) | Sollwert von NEBEL2: 1,70 / 1,70 | 0,32 / 0,30 |
| NEBEL3 1: Echtzeit-Licht unter OpenJK - kein Durchgang; gegen das Spielbild | kein Durchgang; 0,08 | kein Durchgang; 0,08 |
| NEBEL3 1: Mission-Vorschau im selben Wandausschnitt gegen das Spielbild (Movie Duels / OpenJK) | 0,17 / 0,36 | 0,17 / 0,36 |
| NEBEL2 C: Glas im Nebel, Spielbild / Echtzeit-Licht (Sollwert mit der Tabelle) | Sollwert von NEBEL2: 1,63 / 0,37 | 0,50 / 0,50 |

Laeufe: r1 Direct3D 12 23 OK / 3 FEHLER, Direct3D 11 22 / 3 (`laeufe/r1_rotgruen.out`); a4 (alle Punkte) Direct3D 12 36 / 0,
Direct3D 11 35 / 0 (`laeufe/a4_rotgruen.out`; der eine Schritt mehr unter Direct3D 12 ist die Pruefung des Abgebers). Die uebrigen
Zeilen von NEBEL2 (A, B unter OpenJK, D, E) haben dieselben Werte wie in `NOTIZEN_nebel2_1811.md`.

ctest `gpushader`: die Tabelle fuer alle 256 Bytes gegen die Abschrift von R_SetGammaCorrectionLUT mit GL_LINEAR, und dieselbe
Rechnung in beiden Shadern (Vorschau/Spielbild und Echtzeit-Licht).

## 1.5 Was sich aendert und was gleich bleibt (Fotos Byte fuer Byte gegen die Basis)

Basis = karte1 f2816494c (`exe_basis`), neu = Bau a4; `py/fotovergleich.py`.

- Selbsttest nebel2, alle 33 Fotos der Basis gegen die des neuen Baus, Direct3D 12 und Direct3D 11 mit demselben Ergebnis:
  25 Byte fuer Byte gleich - **alle Fotos unter OpenJK** (Spielbild, Echtzeit-Licht, Mission-Vorschau, ohne und mit Nebel) und
  **alle Fotos von Spielbild und Mission-Vorschau unter Movie Duels**. Anders sind genau die 8 Fotos des Echtzeit-Lichts unter
  Movie Duels (nebel2_b_echt_ohne_md, _global_md, nebel2_c_echt_*, nebel2_d_echt_*, nebel2_e_echt_*), groesste Abweichung 2 Stufen.
- Die 39 Fotos des neuen Baus sind unter Direct3D 12 und Direct3D 11 Byte fuer Byte gleich.
- Selbsttest `leistung` mit `BHED_LEISTUNG_NUR=ke` (ohne Nebel: Mission-Vorschau md_toaj_jedi, Vorlage im Karten-Editor, Echtzeit-Licht
  auf md_rev_TarisUpper2_converted.map), Movie Duels, Direct3D 12, nur die Fotos (keine Zeitmessung neben anderen Agenten):
  leistung_toaj, leistung_editor_vorlage und leistung_editor_vorlage_spiel Byte fuer Byte gleich; leistung_editor_echtlicht und
  leistung_editor (das ganze Fenster mit der Kamera im Echtzeit-Licht) anders, groesste Abweichung 2.
- Unter den Einstellungen `regelwerk=openjk` braucht derselbe Lauf rund neun statt einer Minute (seine Karten liegen in den
  Movie-Duels-Ordnern, die Warteschritte laufen ab) - nach der Lastgrenze von 10:35 abgebrochen; fuer OpenJK stehen die Fotos von
  nebel2 oben (alle drei Ansichten, beide Schnittstellen).

## 1.6 Handbuchbilder (nicht aufgenommen, nicht angefasst - Liste fuer 1920)

Die Bildlaeufe stehen unter Movie Duels. Gemessen: die Gruppen hb:karte7, karte9c, karte9d, portale, r2a, r3 und dxr mit der Basis
und mit dem neuen Bau (en, Direct3D 12), verglichen im Ausschnitt des Handbuchbilds (`<name>.rect`, `py/rectvergleich.py`):

| Bild | Bildpunkte anders | mittel | groesste | ueber 2 |
|---|---|---|---|---|
| h_karte7_licht | 50,5 % | 0,68 | 2 | 0 |
| h_karte7_hangar | 28,7 % | 0,51 | 2 | 0 |
| h_karte7_menue | 15,5 % | 0,21 | 2 | 0 |
| h_karte9c_himmel | 98,3 % | 1,92 | 2 | 0 |
| h_karte9d_nebel | 100 % | 1,99 | 2 | 0 |
| h_karte_portale | 99,0 % | 1,86 | 2 | 0 |
| h_r2a_spiegel | 100 % | 1,66 | 2 | 0 |
| h_r2a_gras | 100 % | 9,9 | 187 | 33,7 % (die Halme wehen: von Lauf zu Lauf anders, dazu die Tabelle) |
| h_r3_glow | 98,6 % | 1,94 | 2 | 0 |
| h_dxr_karten | 20,6 % | 0,36 | 2 | 0 |
| h_dxr_strahlen | 20,5 % | 0,36 | 2 | 0 |
| h_dxr_menue | 20,5 % | 0,36 | 2 | 0 |

Das sind **12 Bilder** je Sprache: jedes mit der 3D-Ansicht im Echtzeit-Licht. Nicht betroffen: h_karte9d_shader (der Ausschnitt ist
nur das Shader-Fenster, 0 Bildpunkte anders - in der ersten Meldung an main stand es noch in der Liste), h_karte7_gebacken (das
Schnell-Backen als Spielbild hatte die Tabelle schon; 87 Bildpunkte in einem Feld 14 x 9 oben rechts sind eine Anzeige, die von Lauf
zu Lauf wechselt), h_karte7_view, _interface, _klein, h_karte9c_leisten (Byte fuer Byte).

`tools/handbuch/bildlicht.txt`, die Felder von h_karte9d_nebel - gemessen vom Selbsttest an seinem eigenen Foto (hb:karte9d, en,
Direct3D 12, neuer Bau):

| Feld | heute in bildlicht.txt | neu |
|---|---|---|
| wand | 14 13 11 | **12 11 9** |
| boden | 22 174 22 | **20 175 20** |
| wandnebel | 18 85 16 | **16 84 15** |
| wandunten | 19 99 18 | **17 98 15** |

Die Pruefung des eigenen Fotos gegen bildlicht.txt (`lichtWieHandbuch("h_karte9d_nebel")` in hb:karte9d) bleibt mit den alten
Sollwerten gruen (6 OK, 0 FEHLER), liegt aber an der Grenze: wandunten Blau 15 gegen 18 ist genau die Toleranz 3. Der ctest
handbuch_bildlicht misst nur die Bilddateien und bleibt gruen, bis die Bilder neu sind. Die Felder der Zeitleiste und von
geschuetz_feuer zeigen die Mission-Vorschau (unveraendert).

## 1.7 Gegenprobe, Lints, ctest (auf karte1 d26dcadf3 umgesetzt)

Teil 1 ist auf karte1 = d26dcadf3 umgesetzt (ZUSTAND: Lints 0, Kopfdateien, Einstellungen sichern), ohne Konflikt. Danach:

- Bau aller Ziele (`ctest_waechter.py`, --parallel 2 ueber den gemeinsamen Platz): Rueckgabe 0, keine Warnung.
- **ctest -j8: 288/288 in 356 s**, kein Haenger (`ctest_j8.log`). Vor dem Umsetzen (Basis f2816494c) ebenso 288/288 in 302 s.
- Lints (`lints.py`, alle 33 tools/lint_*.py): **alle 0** (`lints_teil1b.txt`); vor dem Umsetzen wie die Basis (dieselben vier roten).
- `tools/test_betroffen.py`: ALLES (gpushader.h/.cpp) und karteneditor. Gewaehlt sind die Laeufe, die das Echtzeit-Licht zeichnen
  oder messen; fuer Vorschau und Spielbild stehen die Fotos Byte fuer Byte (1.5). Jeder Lauf einzeln ueber den gemeinsamen Platz
  (`gegenprobe.sh`, tools/testrunde.py mit Pool 1).

| Lauf | Direct3D 12 | Direct3D 11 |
|---|---|---|
| nebel2 mit NEBEL3 (`rotgruen.sh a4`) | 36 OK / 0 | 35 / 0 |
| ke_karte (Stufe 9c, 9d, licht1, r2a, r3, rd, dxr ...) | 346 / 0 (1 uebersprungen, Daten fehlen) | 330 / 0 (1 uebersprungen) |
| ke_licht (Stufe 7, grosse Karte) | 154 / 0 | 153 / 0 |
| editorportal | 21 / 0 | 20 / 0 |
| patchlicht | 13 / 0 | 12 / 0 |
| teil13 | 3 / 0 | 2 / 0 |
| teil13c | 8 / 0 | 7 / 0 |
| geschuetzbild | 3 / 0 | 2 / 0 |
| kemd | 14 / 0 | 13 / 0 |
| dock1 | 100 / 0 | - |
| grafik (Direct3D 11 gegen 12) | 22 / 0 | 21 / 0 (grafik_d3d11) |
| teil11 | 4 / 1 - mit der Basis ebenso | 3 / 1 |

- ke_licht, editorportal und patchlicht unter Direct3D 12 liefen mit dem Bau vor dem Umsetzen (derselbe Code von Teil 1), alle
  anderen mit dem umgesetzten Bau.
- ke_karte war im ersten Lauf 345 / 1: "Stufe 9c/2: der Himmelspinsel wirft keinen Schatten" prueft neben dem Verhaeltnis Echtzeit zu
  gebacken (45 gegen 44, vorher 51 gegen 50) eine feste Schwelle 45 fuer die Summe der Kanaele - die gilt jetzt fuer den Wert vor
  der Tabelle. Dort laeuft das Schnell-Backen im Zeichner des Editors ("Built map as in the game" aus): solange das Echtzeit-Licht
  an ist, geht auch dieses Bild unter Movie Duels durch die Tabelle (ein Durchgang ueber das ganze Kamerabild).
- Messzeilen Basis gegen neu (`py/logvergleich.py`, ke_karte): alle Werte des Echtzeit-Lichts um die Tabelle verschoben (dunkel bis
  -2), z. B. Himmelsportal 39,5 34,1 27,8 -> 37,9 32,4 26,0; die Nebelpruefungen der Stufe 9d mit der Tabelle im Sollwert 0,10
  bis 0,60 (Grenze 2 bzw. 12).
- ke_licht unter Direct3D 11: der Durchgang mit Pausen nach Bildern war rot in der Zeitpruefung "grosse Karte - keine Ruckler"
  (99. Perzentil unter 50 ms; andere Agenten bauten), die Wiederholung nach der Wanduhr gruen - das zaehlt (tools/testrunde.py).
- teil11 "Zeichner des Editors - Lightmap mal 1" ist rot, aber nicht durch Teil 1: der Boden misst 52,1 52,1 52,1 (die Flaechen ohne
  Bild - der Schritt wartet nach dem Umschalten nur 1 s auf die Texturen des Editors), einzeln wiederholt mit dem neuen Bau UND
  mit der Basis f2816494c (`exe_basis`) genauso. NEBEL613 kannte das als Wackler in der Runde; heute (andere Agenten bauen) ist
  es auch allein rot. Die Pruefungen des Spielbilds in teil11 (Boden 32,1 25,8 13,9 gegen das Spiel, Fenster, PVS) sind gruen -
  dort liegt die Vorlage als Spielbild unter dem Echtzeit-Licht: die Tabelle gilt genau einmal.
- Beide Regelwerke: nebel2/NEBEL3 misst Movie Duels und OpenJK in allen drei Ansichten; die Laeufe der Runde stehen unter Movie Duels.

## Changelog Teil 1

## English

- Map editor, real-time light: under the Movie Duels rule set the picture now goes through the game's colour table (`r_gammaShaders`) like "Built map as in the game" and the Mission preview. Dark areas are up to 2 steps darker and bright ones up to 2 brighter, so switching between real-time light and the built map no longer changes the brightness. Nothing changes under OpenJK and Jedi Outcast.

## Deutsch

- Karten-Editor, Echtzeit-Licht: Unter dem Regelwerk Movie Duels geht das Bild jetzt durch die Farbtabelle des Spiels (`r_gammaShaders`) wie „Gebaute Karte wie im Spiel“ und die Mission-Vorschau. Dunkle Stellen sind bis zu 2 Stufen dunkler, helle bis zu 2 heller; beim Wechsel zwischen Echtzeit-Licht und gebauter Karte ändert sich die Helligkeit nicht mehr. Unter OpenJK und Jedi Outcast ändert sich nichts.

## 中文

- 地图编辑器，实时光照：在 Movie Duels 规则集下，画面现在与"已构建的地图如游戏中显示"和任务预览一样经过游戏的颜色表（`r_gammaShaders`）。暗处最多暗 2 级，亮处最多亮 2 级；在实时光照和已构建地图之间切换时亮度不再变化。在 OpenJK 和 Jedi Outcast 下没有变化。

## 日本語

- マップエディター、リアルタイムライト: Movie Duels のルールセットでは、画像が「ビルドしたマップをゲームと同じ表示に」やミッションプレビューと同じく、ゲームのカラーテーブル (`r_gammaShaders`) を通るようになりました。暗い部分は最大 2 段階暗く、明るい部分は最大 2 段階明るくなり、リアルタイムライトとビルドしたマップを切り替えても明るさが変わりません。OpenJK と Jedi Outcast では変わりません。

## Español

- Editor de mapas, luz en tiempo real: con las reglas de Movie Duels la imagen pasa ahora por la tabla de color del juego (`r_gammaShaders`), igual que "Mapa compilado como en el juego" y la vista previa de la misión. Las zonas oscuras quedan hasta 2 niveles más oscuras y las claras hasta 2 más claras; al cambiar entre la luz en tiempo real y el mapa compilado el brillo ya no cambia. Con OpenJK y Jedi Outcast no cambia nada.

## Čeština

- Editor map, světlo v reálném čase: pod pravidly Movie Duels teď obraz prochází barevnou tabulkou hry (`r_gammaShaders`) stejně jako „Sestavená mapa jako ve hře“ a náhled mise. Tmavá místa jsou až o 2 stupně tmavší, světlá až o 2 světlejší; při přepnutí mezi světlem v reálném čase a sestavenou mapou se jas už nemění. Pod OpenJK a Jedi Outcast se nic nemění.

# Teil 2: Punkte 2 bis 5 und K2

Aufgesetzt auf Teil 1 (in karte1), umgesetzt auf karte1 5baff037d. Selbsttest: `BHED_KARTE_NUR=nebel2` mit
`BHED_NEBEL_NUR=2,3,4,5,k2`. Zeilen ohne Pfad: OpenJK `code/rd-vanilla`. Punkt 6 ist nicht begonnen (Abschnitt 8).

## 2. Punkt 2: Figuren im Nebel (Mission-Vorschau)

Quelle:
- Eine Figur (Ghoul2) bekommt ihren Nebel aus R_GComputeFogNum (`tr_ghoul2.cpp:786-830`). Mit r_drawfog 2 (OpenJK) und dem
  globalen Nebel zeichnet RB_IterateStagesGeneric JEDE Stufe eines Shaders mit fogPass mit GL-Nebel (`tr_shade.cpp:1798-1864`),
  die Nebelfarbe je Stufe nach mGLFogColorOverride (`:1928-1943`; FinishShader `tr_shader.cpp:3184-3229`: GL_ONE GL_ONE
  schwarz, GL_DST_COLOR GL_ZERO ohne Lightmap schwarz, eine Stufe ohne Mischung hinter der ersten weiss ...); RB_FogPass gibt es
  dann nicht (`:2150`).
- Ein gemischter Shader (Sortierung hinter SS_SEE_THROUGH) hat keinen fogPass, also weder GL-Nebel noch RB_FogPass; seine
  gemischten Stufen rechnen adjustColorsForFog (FinishShader `:3133-3160`, ComputeColors `tr_shade.cpp:1628-1650` fragt nur
  tess.fogNum - in jedem Nebel, unter beiden Regelwerken).

Vorher: der GL-Nebel lag als EIN Durchgang ueber der fertigen Figur (`zeichneNebel`, `gNebelGl`). Das stimmt fuer eine deckende
Grundstufe mit additiven weiteren Stufen (`f (c1 + c2) + (1 - f) F`), nicht fuer multiplizierende Stufen oder eine zweite Stufe
ohne Mischung. Eine Figur mit gemischtem Shader (Hologramm) blieb im Nebel ganz ohne Nebel.

Umsetzung:
- `stufenNebel(info, nr)` (`src/shaderscript.cpp`): Nebelfarbe (Bild und Gluehen) und adjustColorsForFog einer Stufe - EINE
  Rechnung fuer Karte (`stufenNebelSetzen`) und Figur (`figurStufenListe`).
- `figurVertexShaderHlsl(kGlNebel | kNebelEcke)`: der Figuren-Shader mit den Gliedern des Nebels (nebelZ = w der Projektion;
  adjustColorsForFog auf dem Byte der Stufenfarbe, abgeschnitten wie `colors[i] *= f`), dazu `pixelShaderHlsl(kRohEcke | kGlNebel |
  kNebelEcke)` - dieselben Pixelzeilen wie an der Karte. Nur fuer Figuren im globalen Nebel mit r_drawfog 2 (`zeichneFigurIn`:
  `FigurLicht::nebel`); alle anderen zeichnen wie vorher, Bild fuer Bild.
- JeNebel (b6) je Stufe (`packeNebelWerte`), im Gluehpuffer mit der Nebelfarbe des Gluehens; die Leuchtstufen als weitere Stufe.
- Der Durchgang in `zeichneNebel` entfaellt fuer Figuren mit GL-Nebel in den Stufen (`FigurSchatten::nebelInStufen`); im
  Nebelpinsel und unter Movie Duels (r_drawfog 1) bleibt RB_FogPass wie bisher.

Offen in Punkt 2: adjustColorsForFog an Figuren im Nebelpinsel und unter Movie Duels (erst muessen die gemischten Flaechen der
Figuren hinter den Nebeldurchgang der Karte, Abschnitt 8); Gegenstaende und Abwuerfe (Ghoul2 ohne Eintrag in der Nebelliste)
haben weiter keinen Nebel; der Nebel im Gluehpuffer einer Figur im Nebelpinsel (RB_FogPass im Gluehdurchgang) fehlt wie vorher.

## 3. Punkt 3: Effekte und Laufzeitmodelle

Quelle:
- Ein Teilchen, eine Linie, ein Blitz, ein Zylinder ist im Spiel ein refEntity mit Ursprung und Radius (FxPrimitives.cpp:
  `mRefEnt.radius` = die Groesse, CParticle::UpdateSize :431; Draw: `AddFxToScene`). R_AddEntitySurfaces gibt ihm
  `R_SpriteFogNum(ent)` (`tr_main.cpp:1050-1094`, Aufruf `:1317`): der erste Nebel, dessen Kasten den Wuerfel Ursprung +- Radius
  ganz enthaelt; liegt nur eine der beiden Ecken darin ("partially inside"), gilt er, wenn das Auge in ihm steht
  (`tr.refdef.fogIndex`, R_SetViewFogIndex `:1460-1495`: nur mit CONTENTS_FOG am Auge) oder er dieselbe Farbe hat
  (R_FogParmsMatch `:1448-1458`: parms.color[0] und [1]), sonst der erste solche. Der globale Nebel hat den Kasten der Welt
  (R_LoadFogs, `tr_bsp.cpp:1040-1050`) und steht in der .bsp hinter den Pinsel-Nebeln.
- Dieselbe Regel haben Ghoul2-Modelle (R_GComputeFogNum, `tr_ghoul2.cpp:786-830`), md3-Modelle (R_ComputeFogNum,
  `tr_mesh.cpp:243-290`: Ursprung + localOrigin des Bilds, radius des Bilds) und Polys (RE_AddPolyToScene, `tr_scene.cpp:158-197`:
  der Kasten ihrer Ecken).
- Was der Nebel dann tut, haengt am Shader: fogPass (RB_FogPass bzw. GL-Nebel) nur bis SS_SEE_THROUGH
  (GeneratePermanentShader, `tr_shader.cpp:2811-2815`). Effektshader mischen fast immer - sie bekommen keinen Durchgang, aber
  adjustColorsForFog je Stufe (FinishShader `:3133-3160`; ComputeColors `tr_shade.cpp:1628-1650` fragt nur `tess.fogNum`, also
  auch mit r_drawfog 0 und 2): GL_ONE GL_ONE die Farbe, SRC_ALPHA/ONE_MINUS_SRC_ALPHA das Alpha mal 1 - R_FogFactor der Ecken
  (`tr_shade_calc.cpp:743-800`). Ein Effekt blendet im Nebel also aus, statt dessen Farbe anzunehmen.

Umsetzung:
- `bhed::objektNebelFuer` und `ansichtNebelFuer` (`src/bspgeo.cpp`): die Regel einmal fuer alle (Kasten, Nebel des Auges, Farben).
- `buildEffectMesh(..., const EffektNebel*)` (`src/efxdraw.cpp`): jedes Primitiv (Teilchen, gerichtetes Teilchen, Linie/Tail,
  Blitz, Zylinder) fragt mit Ursprung und Groesse seinen Nebel; ein Batch mit Nebel traegt Abschnitte (`BspMesh::Run::nebel`).
  Ohne Nebel in der Karte bleibt das Netz, wie es war (keine Abschnitte).
- Mission-Vorschau und Spielbild: der Zeichner nimmt den Nebel des Abschnitts (`nebelAbschnitte`) und rechnet adjustColorsForFog je
  Stufe mit der Fassung `_ne` aus NEBEL2; `ladeEffektShader` setzt dafuer `Tex::nebelAnpassung` der Grundstufe (ohne Skript:
  LIGHTMAP_2D, SRC_ALPHA/ONE_MINUS_SRC_ALPHA - das Alpha).
- Echtzeit-Licht: `echtNebelKaesten` (die Nebel des Bilds als Kaesten), je Abschnitt ein Zeichenaufruf mit `nebelZwang` und
  `nebelAnpassung` (ps4Durch aus NEBEL2 Punkt C).
- adjustColorsForFog schneidet das BYTE der Eckenfarbe ab (`colors[i] *= f`, RB_CalcModulateColorsByFog): im Effektnetz
  (`vertexShaderHlsl` mit kRohEcke) und in `vs4` des Echtzeit-Lichts rechnet das jetzt der Vertexshader auf der Eckenfarbe;
  vorher wurde der Faktor wie fuer Weiss abgeschnitten und im Pixelshader multipliziert (Farbe 63: 24,2 statt 23).

Offen in Punkt 3:
- Laufzeitmodelle von misc_model_static (md3): weiter der Nebel am Ursprung (`nebelFuerIn`). R_ComputeFogNum nimmt Ursprung +
  localOrigin +- radius des Bilds mit der Teilweise-Regel; `src/md3.cpp` liest bisher nur die Grenzen des Bilds (md3Frame_t hat
  localOrigin und radius direkt dahinter). Sichtbar wird der Unterschied nur, wenn der Ursprung ausserhalb des Nebelkastens liegt
  und das Modell hineinreicht (oder umgekehrt ganz darin liegt und der Ursprung am Rand).
- Polys der Effekte (CPoly) und die Marken (Decals) haben keinen Nebel; deckende Effektshader (selten) keinen RB_FogPass.
- "Im Nebelpinsel" fuer tr.refdef.fogIndex ist hier der Kasten eines Pinsel-Nebels (das Spiel fragt CONTENTS_FOG am Auge).

## 4. Punkt 4: weitere Stufen im Echtzeit-Licht

Quelle: RB_StageIteratorGeneric (`tr_shade.cpp:2080-2154`) ruft erst RB_IterateStagesGeneric (alle Stufen), dann RB_FogPass
(`:1333-1361`, FP_EQUAL: GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA mit GLS_DEPTHFUNC_EQUAL) ueber die fertige Flaeche. Mit r_drawfog 2
gilt im globalen Nebel der GL-Nebel fuer jede Stufe (`:1809-1857`), die Farbe nach mGLFogColorOverride der Stufe (`:1928-1943`,
FinishShader `tr_shader.cpp:3184-3229`: GL_ONE GL_ONE schwarz - die Stufe blendet mit f aus).

Vorher: `ps4` mischte den Nebel in die Grundstufe, die weiteren Stufen (`sd.weitere`) kamen ungenebelt darueber - eine leuchtende
Stufe schien durch den Nebel.

Umsetzung (`gui/app_karte_cam.cpp`, `gui/karte_gpu_win32.cpp`): hat ein deckender Shader weitere Stufen und die Karte Nebel,
zeichnet die Grundstufe ohne RB_FogPass (`Zustand3::nebelSpaeter`; der GL-Nebel bleibt, er gilt je Stufe), die weiteren Stufen
mit ihrem GL-Nebel (`glNebelStufe`, `ps4Durch`), danach ein eigener Durchgang `ps4NebelNach` mit `TiefenTest::Gleich`. Shader
ohne weitere Stufen und Karten ohne Nebel nehmen den Weg von vorher.

## 5. Punkt 5: "special fog", Entfernungsnebel, linFogStart

- Nachtsicht (RE_LAGoggles, `tr_cmds.cpp:310-323`: der Nebel `tr.world->numfogs`) schaltet nur der Spieler
  (CG_ToggleLAGoggles); der Entfernungsnebel des Zooms (`cg_view.cpp:2113-2126`: cgi_R_SetRangeFog bei cg.zoomMode) haengt am
  Fernglas und am Scharfschuetzengewehr des Spielers. Beides gibt es in keiner Ansicht des Programms (die Kamera einer Cutscene
  aendert den Bildwinkel, nicht cg.zoomMode) - abgehakt.
- **Nicht abgehakt: der worldspawn-Schluessel `linFogStart`** (R_LoadEntities, `tr_bsp.cpp:1296-1300`; Movie Duels 9 `:1277-1282`):
  `tr.rangedFog = -Wert`. Im globalen Nebel mit r_drawfog 2 nimmt RB_IterateStagesGeneric dann GL_LINEAR statt GL_EXP2
  (`tr_shade.cpp:1813-1845`): GL_FOG_START linFogStart, GL_FOG_END depthForOpaque; liegt der Anfang nicht vor dem Ende, einen
  Schritt davor. Movie Duels hat denselben Code, aber r_drawfog 1 - dort laeuft der Zweig nicht. Den Zustand erreicht jede
  Ansicht unter OpenJK-Regeln, sobald eine Karte den Schluessel setzt.
- Keine der 356 Karten der Spieldaten setzt ihn (61 Jedi Academy, 295 Movie Duels; `py/linfog_suche.py`, `linfog.txt`) - also auch
  keine Karte der Handbuchlaeufe. Es betrifft eigene Karten.

Umsetzung: `gpu::glNebelLinear` (`include/bhed/gpushader.h`: beide Zweige von tr.rangedFog, auch der mit positivem Wert aus einem
negativen Schluessel: von depthForOpaque bis distanceCull) liefert Anfang und Ende als zwei Faktoren; die Shader rechnen
`f = Ende / (Ende - Anfang) - z / (Ende - Anfang)` (`glNebelFaktor` in JeNebel fuer Vorschau und Spielbild, `glNebelF` im
Echtzeit-Licht). Der Schluessel kommt aus dem worldspawn der .bsp (`kartenRangedFogAus`) bzw. der Karte des Editors, ohne
Gross- und Kleinschreibung wie Q_stricmp.

## 6. K2 (Fund ZUSTAND): durchscheinender Patch im Nebel beim Schnell-Backen im Zeichner des Editors

`gui/app_karte_cam.cpp`: im deckenden Durchgang laesst der Zeichner beim Schnell-Backen ("Built map as in the game" aus) g_geo
und g_spielPatch aus (die gebauten Flaechen ersetzen sie), im durchscheinenden nur g_geo. Ein Patch mit durchscheinendem Shader,
der einen Nebelpinsel beruehrt (NEBEL2 Punkt E: seine Stuecke stehen in g_spielPatch), kam dort ein zweites Mal aus der Geometrie
des Editors. Behoben mit derselben Ausnahme in beiden Durchgaengen.

## 7. Rot/Gruen Teil 2

Selbsttest `BHED_KARTE_NUR=nebel2` (darin die Punkte von NEBEL3; `BHED_NEBEL_NUR=<Punkte>` waehlt aus). Rot ohne zweiten Bau:
`BHED_NEBEL3_AUS=<Punkte>` (nur Selbsttest, `nebel3Aus` in `gui/app_regelwerk.cpp`) nimmt fuer die Punkte 2, 3, 4, 5 den Weg von
vorher. K2 hat keinen Schalter: rot gesehen mit dem Bau vor dem Fix (52ab4203d).

| Punkt | Messung | Rot (Weg von vorher) | Gruen D3D12 | Gruen D3D11 |
|---|---|---|---|---|
| 2 a | Figur, eine deckende Stufe, globaler Nebel OpenJK, gegen GL_EXP2 im Abstand 114 | 0,75 (der eine Durchgang stimmt hier) | 0,75 | 0,75 |
| 2 b | Figur, zweite Stufe GL_DST_COLOR GL_ZERO, je Bildpunkt gegen a * f * Stufe | 19,0 (groesste 27): 58 45 40 statt 31 28 27 | 0,00 (31 28 27) | 0,00 |
| 2 c | Figur, GL_ONE GL_ONE, Beitrag je Lage im Nebel, erwartet 31 (ohne Nebel 51) | 51,0 (Abweichung 20) | 30,6 (0,36; groesste 0,67) | 30,6 (0,36) |
| 2 | Stufen der Figur mit Nebel im Bild | 0 | 42 | 42 |
| 3 | Teilchen im Nebelpinsel, Beitrag, erwartet 23 (ohne Nebel 63) | 58,2 / 58,1 (Echtzeit-Licht / Spielbild) | 23,2 / 23,2 | 23,2 / 23,2 |
| 3 | Abschnitte des Effektnetzes im Nebel | 0 | 1 | 1 |
| 4 | Shader mit weiterer Stufe im Nebelpinsel, Echtzeit-Licht | 1,56 (kein Durchgang nach den Stufen) | 0,68 (1 Durchgang) | 0,68 |
| 4 | dasselbe im globalen Nebel unter OpenJK (GL-Nebel je Stufe) | 1,15 | 0,01 | 0,01 |
| 5 | linFogStart 256, OpenJK: Echtzeit-Licht / Spielbild / Mission-Vorschau | 98,9 / 98,9 / 98,7 | 0,04 / 0,04 / 0,03 | 0,04 / 0,04 / 0,03 |
| 5 | linFogStart 1000 (hinter depthForOpaque): die Wand bleibt klar | 218,1 | 0,00 | 0,00 |
| 5 | Movie Duels (r_drawfog 1): unveraendert | 0,06 / 0,32 / 0,30 | 0,06 / 0,32 / 0,30 | ebenso |
| K2 | durchscheinender Patch im Nebelpinsel gegen daneben, Schnell-Backen im Zeichner des Editors | 24,9 je Bildpunkt (42,9 gegen 18,0) | 0,03 (18,0 gegen 18,0) | gruen |

Die Grenze steht bei 2 Stufen, bei Punkt 4 und 2 b bei 1. Punkt 3 lag zuerst bei 24,2 gegen 23: der Faktor wurde wie fuer Weiss
abgeschnitten und im Pixelshader multipliziert; jetzt schneidet der Vertexshader das Byte der Eckenfarbe ab wie das Spiel
(`colors[i] *= f`) - im Effektnetz (kRohEcke), in den Stufen der Figur und in `vs4` des Echtzeit-Lichts (fuer weisse Ecken dasselbe
wie vorher: alle 39 Fotos der Punkte von NEBEL2 und von Punkt 1 sind Byte fuer Byte gleich geblieben, D3D12).

Der ganze Selbsttest nebel2 auf dem umgesetzten Stand (karte1 5baff037d, Vollbau): D3D12 55 OK, 0 FEHLER; D3D11 54 OK, 0 FEHLER.
Rot auf demselben Bau: D3D12 Punkt 2 mit 3 FEHLER, D3D11 Punkte 2 bis 5 mit 13 FEHLER (dieselben Schritte wie unter D3D12).

## 8. Offen und Nebenfunde

- **Punkt 6 (sichtbare Huelle und T-Kreuzungen im Echtzeit-Licht): nicht begonnen.** Der Plan ist freigegeben (gemeinsamer Kern,
  keine zweite Abschrift), die Auflagen stehen in `Y:\werkzeuge\nebel3\UEBERGABE.md` (keine Loecher bei ausgeblendeten Pinseln,
  kein Flackern, Abfrage "exakter Nebel liegt vor", Leck wie beim Decal-Auftrag, ohne Nebelpinsel kein Auftrag, Rot/Gruen mit
  tkreuz.map). Ansatz: die fertigen Flaechen aus `karte::markenWeltBauen` (der Auftrag laeuft schon asynchron in
  `gui/app_karte_echtfx.inc`) am Ende von `metaFlaechen` einsammeln und wie die Patchstuecke von NEBEL2 Punkt E (`g_spielPatch`)
  an Stelle der Editor-Geometrie zeichnen.
- **Punkt 3, md3-Laufzeitmodelle (misc_model_static):** weiter der Nebel am Ursprung (`nebelFuerIn`). R_ComputeFogNum
  (`tr_mesh.cpp:243-290`) nimmt Ursprung + localOrigin +- radius des Bilds mit der Teilweise-Regel; die Regel steht als
  `objektNebelFuer` bereit, `src/md3.cpp` liest localOrigin und radius noch nicht. Sichtbar nur, wenn ein Modell ueber den Rand
  eines Nebelpinsels ragt. Im Echtzeit-Licht bekommen Laufzeitmodelle den Nebel je Bildpunkt nach dem Ort.
- **Nebenfund, Reihenfolge der gemischten Figurenflaechen:** die Mission-Vorschau zeichnet ALLE Flaechen einer Figur im deckenden
  Durchgang, der Nebeldurchgang der Karte (RB_FogPass der Waende) kommt danach. Eine Figur mit gemischtem Shader (Hologramm) vor
  einer Wand im Nebel wird darum vom Nebel der WAND gedaempft: unter Movie Duels im globalen Nebel bespin 20 von erwarteten 89
  Stufen (Figur c mit 0,25, zwei bis drei Lagen). Im Spiel liegt der gemischte Shader hinter allem Deckenden samt dessen
  RB_FogPass und bekommt nur adjustColorsForFog. Darum gilt adjustColorsForFog an Figuren hier nur im globalen Nebel mit r_drawfog 2
  (dort gibt es keinen Nebeldurchgang der Karte); mit beidem zusammen waere die Figur dunkler als vorher (12 statt 20). Der Weg:
  die gemischten Flaechen der Figuren nach dem Nebeldurchgang zeichnen (wie die Karte: Deckend, Nebel, Gemischt), samt Gluehen.
- **Nebenfund, Texturkompression im Test:** ein Bild mit dem Wert 64 wird mit Texturkompression 66 65 66 (RGB565), und ein Bild,
  das schon ein Shader mit Kompression geladen hat, behaelt sie auch unter `noTC` (R_FindImageFile_NoLoad, wie im Spiel). Sollwerte
  mit Bildern nur mit 0 oder 255 rechnen.
- Figuren im globalen Nebel unter OpenJK-Regeln zeichnen ihre Stufen ueber den Bezugsweg (JeNebel je Stufe), nicht ueber den
  schnellen Stufenweg von rc603 - dieselben Bildpunkte, aber mehr Zustandswechsel je Figur. Nicht gemessen (keine Zeitmessung,
  solange andere Agenten laufen); wer dort viele Figuren hat, sollte JeNebel in den Ring des schnellen Wegs legen.
- Ohne eigenen Test: die Nebelfarbe im Gluehpuffer fuer glow-Stufen einer Figur im GL-Nebel (`glNebelGlueh`, dieselbe Rechnung
  wie an der Karte) und die Leuchtstufen (`gluehStufen`) als weitere Stufe.
- Gegenstaende und Abwuerfe (Ghoul2 ohne Eintrag in der Nebelliste) haben weiter keinen Nebel; Polys der Effekte (CPoly) und
  Marken ebenso; deckende Effektshader bekommen keinen RB_FogPass.
- Zum Himmel und Portalhimmel im Echtzeit-Licht (TESTER1811) ist mir nichts aufgefallen; die Zusatzstufen eines Himmelsshaders
  nimmt `nebelNach` aus (`!himmel`).

## 9. Handbuchbilder, Gegenprobe, Lints, ctest (Teil 2, auf karte1 3bfd1fcca umgesetzt)

Handbuchbilder (nichts aufgenommen, `handbuch/bilder`, `gui/selbsttest_handbuch.inc` und `tools/handbuch` nicht angefasst):

- Die 7 Gruppen mit Echtzeit-Licht (karte7, karte9c, karte9d, portale, r2a, r3, dxr), Fotos von Teil 1 gegen Teil 2, D3D12,
  Englisch: 16 von 18 Fotos Byte fuer Byte gleich, darunter **h_karte9d_nebel und h_karte9d_shader** (die Lichtwerte aus Teil 1
  gelten weiter). Anders nur h_r2a_gras (nur die Halme: 31 % der Bildpunkte im Ausschnitt) und h_karte7_gebacken (0,007 % der
  Bildpunkte im Ausschnitt). Beide unterscheiden sich auch von Lauf zu Lauf: h_r2a_gras zwischen zwei Laeufen DESSELBEN Programms
  (9,7 % der Bildpunkte, mittel 2,5), h_karte7_gebacken zwischen dem Bau vor und nach dem letzten Umsetzen (derselbe Zeichner;
  einzelne Bildpunkte, mittel 0,002, groesste 204). Das ist nicht Teil 2 (die Karten haben keinen Nebel), sondern die Bewegung
  der Halme (`echtLicht.grasZeit`) bzw. das Backen.
- Durch Teil 2 aendert sich also keines dieser Bilder. Aendern koennen sich Bilder der Mission-Vorschau, die Effekte IN einem
  Nebel zeigen (die Effekte blenden dort jetzt aus), und unter OpenJK-Regeln Figuren im globalen Nebel; die Handbuchlaeufe laufen
  unter Movie Duels, dort betrifft es nur die Effekte. Einen vollen Handbuchlauf habe ich dafuer nicht gemacht (volle Runde nur
  einmal nach dem Zusammenfuehren).

Geaenderte gemeinsame Dateien: `gui/app_internal.h` (`nebel3Aus`), `gui/app_view3d.cpp`, `gui/app_view3d_bedienung.inc`,
`gui/app_ablage.inc`, `gui/app_regelwerk.cpp`, `gui/gpumap.h`, `gui/gpumap_win32.cpp`, `include/bhed/bspgeo.h`, `efxdraw.h`,
`gpushader.h`, `shaderscript.h` und die vier `src/`-Dateien dazu, `tests/gpushader.cpp`. Keine neuen Texte (i18n), keine
Einstellungen, kein Dateiformat.

Gegenprobe (ein Programm zur Zeit, Platz `jk`), Einstellungen der Laeufe: Movie Duels; beide Regelwerke stecken im Selbsttest
nebel2 selbst:

| Lauf | D3D12 | D3D11 |
|---|---|---|
| nebel2 (alle Punkte von NEBEL2 und NEBEL3) | 55 OK, 0 FEHLER | 54 OK, 0 FEHLER |
| nebel2 Punkt 4 mit DXR (`BHED_DXR=1`, 35 Strukturen, Debugschicht 0 Fehler) | 18 OK, 0 FEHLER | - |
| ke_karte | 346 / 0 | 330 / 0 |
| ke_licht | 153 / 1 (zweimal; nur die Zeitgrenze, siehe unten) | 153 / 0 |
| editorportal | 21 / 0 | 20 / 0 |
| patchlicht | 13 / 0 | 12 / 0 |
| teil11 | 5 / 0 | 4 / 0 |
| teil13 | 3 / 0 | 2 / 0 |
| teil13c | 8 / 0 | 7 / 0 |
| geschuetzbild | 3 / 0 | 2 / 0 |
| kemd | 14 / 0 | 13 / 0 |
| dock1 | 100 / 0 | - |
| grafik / grafik_d3d11 | 22 / 0 | 21 / 0 |
| karte (Mission-Vorschau) | 235 / 0 | 234 / 0 |
| lava | 7 / 0 | 6 / 0 |
| gras | 16 / 0 | 15 / 0 |
| jk2 | 17 / 0 | - |

Mit DXR lief Punkt 4 zuerst rot: der Durchgang nach den Stufen hatte die DXIL-Fassung von `vs4` mit seinem DXBC-Pixelshader
verbunden (1 Fehler der Debugschicht, kein Nebel). Jetzt nimmt er seine eigenen DXBC-Shader wie die weiteren Stufen; die Tiefe
stimmt Bit fuer Bit (GLS_DEPTHFUNC_EQUAL greift, Abweichung 0,68 wie ohne DXR).

ke_licht unter D3D12: der eine rote Schritt ist die Zeitgrenze auf der grossen Karte ("keine Ruckler: 99. Perzentil des
Bildabstands unter 50 ms", duel_mos_espa mit 172 Lichtern): 59,9 und 67,3 ms (Mittel 33 und 39 ms); bei Teil 1 am 18.11. waren es
22,4 ms (Mittel 13,2). Die Karte hat keinen Nebel, kein Weg von Teil 2 laeuft dort. Lauf an Lauf gemessen, waehrend die anderen
Agenten bauten und testeten: die Basis f2816494c (vor Teil 1) Mittel 32,3 ms, p99 70,6; der neue Bau Mittel 36,1 ms, p99 56,4 -
beide ueber der Grenze, also die Last des Rechners, keine Zeitmessung als Beleg. Unter D3D11 lief derselbe Schritt gruen (p99
45,9 ms). Bitte bei der Abnahme ohne Nebenlast noch einmal ansehen.

Lints (`hauptchat_lints.py`): 0 von 33 rot. `git log -p karte1..HEAD` ohne private Angaben (0 Treffer).

Bau, ctest, Selbsttests und Gegenprobe liefen auf karte1 3bfd1fcca + Teil 2. Danach ohne Konflikte auf karte1 ea86e2434 umgesetzt
(Model-Tab Skin/LODs, Starter, Texte - keine Datei gemeinsam mit Teil 2); dort nur die Lints neu (0 von 33 rot).

Bau und ctest: ein Vollbau (ALL_BUILD, --parallel 2) ohne Fehler und ohne Warnungen; ctest -j8: 291 von 291 in 437 s, kein Haenger (`ctest_j8.log`).

## Changelog Teil 2

## English

- Fog as in the game, second part. Effects (particles, lines, lightning, cylinders) now take the fog they stand in and fade out in it the way the game does, in the Mission preview, in "Built map as in the game" and in the map editor's real-time light. Under OpenJK rules a figure in the global fog gets the fog stage by stage, so shaders with a multiplying or a second opaque stage no longer look too bright, and a figure with a blended shader fades with the distance. In the real-time light the fog of a fog brush now lies over all stages of a shader (a glowing stage no longer shines through the fog), and in the global fog every further stage is fogged on its own. The worldspawn key `linFogStart` gives the linear fog of the game under OpenJK rules in all three views. With the quick bake, a translucent patch touching a fog brush was drawn twice in the editor's own drawing; it is drawn once.

## Deutsch

- Nebel wie im Spiel, zweiter Teil. Effekte (Teilchen, Linien, Blitze, Zylinder) nehmen jetzt den Nebel, in dem sie stehen, und blenden darin so aus wie im Spiel - in der Mission-Vorschau, in „Gebaute Karte wie im Spiel“ und im Echtzeit-Licht des Karten-Editors. Unter OpenJK-Regeln bekommt eine Figur im globalen Nebel den Nebel Stufe für Stufe: Shader mit einer multiplizierenden oder einer zweiten deckenden Stufe sind nicht mehr zu hell, und eine Figur mit gemischtem Shader blendet mit der Entfernung aus. Im Echtzeit-Licht liegt der Nebel eines Nebelpinsels jetzt über allen Stufen eines Shaders (eine leuchtende Stufe scheint nicht mehr durch den Nebel), und im globalen Nebel wird jede weitere Stufe für sich genebelt. Der worldspawn-Schlüssel `linFogStart` ergibt unter OpenJK-Regeln in allen drei Ansichten den linearen Nebel des Spiels. Beim Schnell-Backen wurde ein durchscheinender Patch, der einen Nebelpinsel berührt, im Zeichner des Editors doppelt gezeichnet; er wird einmal gezeichnet.

## 中文

- 与游戏一致的雾效，第二部分。特效（粒子、线条、闪电、圆柱）现在会取得其所在位置的雾，并像游戏中那样在雾中淡出——在任务预览、"已构建的地图如游戏中显示"以及地图编辑器的实时光照中均如此。在 OpenJK 规则下，处于全局雾中的角色按着色器阶段逐一加雾：带有相乘阶段或第二个不透明阶段的着色器不再偏亮，使用混合着色器的角色会随距离淡出。在实时光照中，雾刷的雾现在覆盖着色器的所有阶段（发光阶段不再透过雾显现），而在全局雾中每个后续阶段都单独加雾。worldspawn 键 `linFogStart` 在 OpenJK 规则下于三个视图中都给出游戏的线性雾。快速烘焙时，接触雾刷的半透明曲面在编辑器自身的绘制中被画了两次；现在只画一次。

## 日本語

- ゲームと同じフォグ、第 2 部。エフェクト（パーティクル、ライン、稲妻、シリンダー）は、置かれている場所のフォグを受け取り、ゲームと同じようにフォグの中で薄れるようになりました。ミッションプレビュー、「ビルドしたマップをゲームと同じ表示に」、マップエディターのリアルタイムライトのいずれでも同じです。OpenJK ルールでは、グローバルフォグの中のキャラクターにステージごとにフォグがかかります。乗算ステージや 2 つ目の不透明ステージを持つシェーダーが明るすぎることはなくなり、ブレンドシェーダーのキャラクターは距離に応じて薄れます。リアルタイムライトでは、フォグブラシのフォグがシェーダーのすべてのステージの上にかかるようになり（発光ステージがフォグを透けて見えることはありません）、グローバルフォグでは追加の各ステージに個別にフォグがかかります。worldspawn のキー `linFogStart` は、OpenJK ルールのとき 3 つのビューすべてでゲームの線形フォグになります。クイックベイクで、フォグブラシに接する半透明パッチがエディター自身の描画で 2 回描かれていましたが、1 回になりました。

## Español

- Niebla como en el juego, segunda parte. Los efectos (partículas, líneas, rayos, cilindros) toman ahora la niebla en la que están y se desvanecen en ella igual que en el juego: en la vista previa de la misión, en "Mapa compilado como en el juego" y en la luz en tiempo real del editor de mapas. Con las reglas de OpenJK, una figura en la niebla global recibe la niebla etapa por etapa: los shaders con una etapa multiplicativa o una segunda etapa opaca ya no se ven demasiado claros, y una figura con shader mezclado se desvanece con la distancia. En la luz en tiempo real, la niebla de un pincel de niebla queda ahora sobre todas las etapas de un shader (una etapa luminosa ya no brilla a través de la niebla), y en la niebla global cada etapa adicional recibe su propia niebla. La clave `linFogStart` del worldspawn da, con las reglas de OpenJK, la niebla lineal del juego en las tres vistas. Con el horneado rápido, un parche translúcido que toca un pincel de niebla se dibujaba dos veces en el dibujado propio del editor; ahora se dibuja una vez.

## Čeština

- Mlha jako ve hře, druhá část. Efekty (částice, čáry, blesky, válce) teď přebírají mlhu, ve které stojí, a mizí v ní stejně jako ve hře – v náhledu mise, v „Sestavená mapa jako ve hře“ i ve světle v reálném čase v editoru map. S pravidly OpenJK dostává postava v globální mlze mlhu po jednotlivých stupních: shadery s násobicím nebo druhým neprůhledným stupněm už nejsou příliš světlé a postava s míchaným shaderem se vzdáleností mizí. Ve světle v reálném čase leží mlha mlžného štětce nově přes všechny stupně shaderu (svítící stupeň už mlhou neprosvítá) a v globální mlze se každý další stupeň mlží zvlášť. Klíč `linFogStart` ve worldspawn dává s pravidly OpenJK ve všech třech pohledech lineární mlhu hry. Při rychlém zapečení se průsvitný patch, který se dotýká mlžného štětce, kreslil ve vlastním vykreslování editoru dvakrát; teď se kreslí jednou.
