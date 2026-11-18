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
