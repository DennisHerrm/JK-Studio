# AUTOSPRITE (28.11.2026): Flaechenlicht auf autosprite-Shadern im Echtzeit-Licht

Auftrag (shank 28.11.: "Autosprite-Lichter"), Befund von TEMPO2 (21.11., NOTIZEN_tempo_2111.md Abschnitt 7 "Am Rand"): q3map2 macht aus
`q3map_surfacelight` auf einem Shader mit `deformVertexes autosprite`/`autosprite2` Punktlichter; die erreichten das Echtzeit-Licht des
Editors nicht. Begonnen auf karte1 6bb18fc73, umgesetzt auf 6715cf08f (KAMPF c2; dort Rot/Gruen, Gleichheit, Tempo, Gegenproben) und
zuletzt auf 097c8349d (KAMPF12; Endstand gebaut und geprueft, Abschnitt 6). Zweig p_autosprite, Worktree Y:\p_ap7.

## 1. Quelle

q3map2, wie im Repo portiert (`third_party/q3map2/tools/quake3/q3map2/`), dazu die Zeilen im Original (NetRadiant-Custom 20260114, wie
mit ee4920981 eingespielt):

| Was | Repo | Original |
|---|---|---|
| CreateSurfaceLights | light.cpp:591 | light.cpp:581 |
| `/* autosprite shaders become point lights */` - der ganze Zweig | light.cpp:645-664 | light.cpp:635-654 |
| `light.flags = LightFlags::DefaultQ3A` = AttenAngle, AttenDistance, Grid, Surfaces, Fast | light.cpp:651, q3map2.h:1180 | |
| `light.type = ELightType::Point`, `photons = si.value * pointScale`, `fade = 1` | light.cpp:652-654 | |
| `light.origin = info.minmax.origin()` | light.cpp:656 | light.cpp:646 |
| `light.color = si.color`, `falloffTolerance`, `style = si.lightStyle` | light.cpp:657-659 | light.cpp:647-649 |
| info.minmax = Kasten der Ecken der Zeichenflaeche | lightmaps_ydnar.cpp:1022-1027 | |
| autosprite nimmt die ganze Wicklung der Seite (nicht visibleHull) | surface.cpp:1415-1416 | |
| autosprite2: FixAutosprite2Surface ordnet die vier Ecken nur um (gleicher Kasten) | surface.cpp:2148-2222, :2358-2362 | |
| si.color: q3map_lightRGB normiert bzw. das Mittel des Bilds normiert | shaders.cpp:1243-1252, :704-724 | |
| si.autosprite: `deformVertexes` mit einem Wort, das mit "autosprite" beginnt (ohne Gross/klein) | shaders.cpp:929-941 | |
| SetupEnvelopes: Punktlicht mit Fast, nicht linear: envelope = sqrt(photons / falloffTolerance) | light_ydnar.cpp:5875-5906 | |

Wie ein `light` ohne spawnflags (CreateEntityLights: DefaultQ3A, Farbe normiert, photons = light * pointScale) - nur die Herkunft ist
eine Flaeche.

Der Kern rechnete das schon (`src/karte/echtlicht.cpp` autospriteLicht, Stufe 9d: Pinsel je Seite, Patch ueber die Kontrollpunkte,
misc_model ueber die Ecken der Flaeche). Es fehlte der Weg ins Echtzeit-Licht: `weltAktualisieren` (gui/app_karte_echtlicht.cpp) sammelt
die Lichter aus der Geometrie mit den Shadern und nimmt davon nur, was `lichtAusGeometrie` durchlaesst - Flaechenlichter und Sonnen ohne
Quelle. Das autosprite-Licht ist ein Punktlicht mit Quelle (der Entity der Flaeche) und fiel weg; die Lichter der Entities sammelt das
Echtzeit-Licht ohne Flaechen.

In den Spieldaten (base von Jedi Academy, Movie Duels) traegt kein Shader `deformVertexes autosprite[2]` und `q3map_surfacelight` zugleich
(je Shader gezaehlt: 0; in den Shaderdateien stehen 16 bzw. 147 Zeilen `deformVertexes autosprite[2]` und 158 bzw. 396 Zeilen
`q3map_surfacelight`, nie im selben Shader; `Y:\werkzeuge\autosprite\scan_autosprite.py`). Der Selbsttest hat
deshalb eigene Shader; betroffen sind Karten mit eigenen solchen Shadern.

## 2. Umsetzung

- `include/bhed/karte/echtlicht.h`, `src/karte/echtlicht.cpp`: `EchtLicht::autosprite` - autospriteLicht setzt es (die Werte des Lichts
  blieben, wie sie waren: sie sind schon die von light.cpp:645-664, siehe Unit-Test). Neu `echtLichtAusGeometrie(l)`: Flaechenlicht, Sonne
  ohne Quelle oder Punktlicht mit `autosprite` - die Regel, die bis dahin nur in der Oberflaeche stand (ohne den dritten Fall).
- `gui/app_karte_echtlicht.cpp`: `lichtAusGeometrie` fragt den Kern; damit nehmen das volle Sammeln (lichterVoll) und der Teil-Neubau
  (lichterTeil, TEMPO2: nur die Lichter der geaenderten Pinsel und Patches) die autosprite-Lichter auf dieselbe Weise mit - kein eigener
  Weg, kein Mehraufwand ausser dem einen Vergleich je Licht. `lichtDazu` (Pruefsummen der Lichter, Probe des Teil-Neubaus) haengt das
  Merkmal nur an, wenn es gesetzt ist: ohne autosprite-Flaechenlicht bleiben alle Summen dieselben. Die Lichter haben Schattenwuerfel wie
  jedes Punktlicht (q3map2 verfolgt auch ihre Strahlen).
- Selbsttest-Schalter `BHED_AUTOSPRITE_VORHER=1`: wie vorher (die Punktlichter fallen weg) - fuer den Rot-Lauf im selben Programm.
  `echtLichtAutospriteOrte()` (gui/karte_echtlicht.h): die Orte der autosprite-Lichter im Echtzeit-Licht, fuer den Selbsttest.
- Selbsttest: Teil `autosprite` der Gruppe ke_tester1811 (`gui/selbsttest_tester1811.inc`, `BHED_T1811=autosprite`), drei eigene Shader
  in t1811.pk3 (flare: autosprite, `q3map_surfacelight 400`, `q3map_lightRGB 1 0.5 0.25`; flare2: autosprite2, Farbe aus dem Bild 255 203 99;
  flare_aus: wie flare ohne Flaechenlicht). Im Hof (TESTER1811) ohne anderes Licht ein Wuerfel 16 mit dem Shader auf allen sechs Seiten:
  sechs Punktlichter an den Mitten der Seiten. Kontrolle: derselbe Wuerfel mit flare_aus und sechs `light` 400 mit `_color 1 0.5 0.25` an
  denselben Stellen. Gemessen wird an festen Stellen (Boden unter dem Wuerfel, 350 daneben, Westseite des Turms) die mittlere Farbe um die
  Bildmitte (1920 x 1080) im Echtzeit-Licht und nach dem Schnell-Backen mit bhed_q3map2 im Spielbild. Danach den Wuerfel verschieben
  (SelectNudgeUp, SelectNudgeDown): seine Lichter gehen mit, im Teil-Neubau der Lichter.
- Unit-Test `autosprite()` in `tests/karteechtlicht.cpp` (ctest karte_echtlicht): Pinsel (sechs Seiten), Patch (Kasten der Kontrollpunkte)
  und misc_model (Ecken der Flaeche) - Ort, photons 120 * 7500, fade 1, mit Winkel, nicht linear, Farbe normiert, Huelle sqrt(photons),
  Quelle; aus der Geometrie, das `light` nicht; echtPrimitivLichter (Teil-Neubau) gleich; der Beitrag Bit fuer Bit der eines `light` 120 mit
  derselben Farbe an derselben Stelle; ohne Flaechenlicht kein Licht, ohne autosprite Flaechenlichter; `deformVertexes autoSprite2`.

## 3. Rot/Gruen

Programm `exe_neu2` (Stand umgesetzt auf karte1 6715cf08f), Gruppe ke_tester1811 mit `BHED_T1811=autosprite`, Laeufe `Y:\werkzeuge\autosprite\laeufe`:
rot `ar_` = dasselbe Programm mit `BHED_AUTOSPRITE_VORHER=1` (wie vor AUTOSPRITE), gruen `ag_` (dazu `BHED_TEMPO_PROBE=1`: nach jedem
Teil-Neubau ein voller zum Vergleich), `ad11_` gruen unter Direct3D 11. Werte: mittlere Farbe 0..255 im Fenster 32 x 32 um die Bildmitte.

| Stelle | Kontrolle (6 light 400): Echtzeit / gebaut | autosprite rot: Echtzeit / gebaut | autosprite gruen: Echtzeit / gebaut (Abw.) |
|---|---|---|---|
| Boden unter dem Wuerfel | 48,0 22,7 10,4 / 48,0 22,6 10,3 | **0,0 0,0 0,0** / 48,0 22,6 10,3 | 48,0 22,7 10,4 / 48,0 22,6 10,3 (0,13) |
| Boden 350 daneben | 9,9 4,7 2,2 / 9,9 4,6 2,1 | **0,0 0,0 0,0** / 9,9 4,6 2,1 | 9,9 4,7 2,2 / 9,9 4,6 2,1 (0,12) |
| Westseite des Turms | 42,0 19,2 8,3 / 42,2 19,2 8,3 | **0,0 0,0 0,0** / 42,2 19,2 8,3 | 42,0 19,2 8,3 / 42,2 19,2 8,3 (0,13) |
| autosprite2, Farbe aus dem Bild: Boden | - | **0,0 0,0 0,0** / 48,0 36,1 16,2 | 48,0 36,1 16,2 / 48,0 36,1 16,2 (0,004) |
| autosprite2: Turm | - | **0,0 0,0 0,0** / 42,2 30,6 12,9 | 42,0 30,6 13,0 / 42,2 30,6 12,9 (0,13) |

- Rot `ar_`: 6 OK, 11 FEHLER - jede Pruefung des Echtzeit-Lichts der autosprite-Karten (3 Stellen gegen gebaut, 3 gegen die Kontrolle,
  2 autosprite2, Verschieben: 0 Lichter statt 6) und zweimal der Warteschritt "Echtzeit-Licht gerechnet" (ohne ein Licht zeichnet das
  Echtzeit-Licht nie ein Licht, `echtLicht.gezeichnet` bleibt 0). Gruen in beiden Laeufen: die Kontrolle und "gebaute Karte hell".
- Gruen `ag_` (D3D12): 15 OK, 0 FEHLER; `ad11_` (D3D11): 14 OK, 0 FEHLER (eine Pruefung des Direct3D-12-Abgebers weniger).
- Die autosprite-Lichter sind dieselben wie die sechs `light` der Kontrolle: im Echtzeit-Licht und in der gebauten Karte an jeder Stelle
  auf 0,0 gleich (q3map2 macht aus der Seite also genau das Punktlicht, das der Kern rechnet: Ort, Staerke, Farbe, Abfall).
- Abweichung Echtzeit gegen gebaut 0,004 bis 0,13 Stufen - wie bei der Kontrolle mit Lichtern, die das Echtzeit-Licht immer nahm
  (Spielraum der Pruefung 2 Stufen).
- Bearbeiten: Wuerfel um 16 verschoben (SelectNudgeUp) und zurueck - 6 / 6 / 6 Lichter an den Mitten der Seiten des Wuerfels an der
  jeweiligen Stelle, 2 Teil-Neubauten der Lichter (je 1 Primitiv), Probe 2 Vergleiche, 0 Abweichungen. Rot: 0 / 0 / 0 Lichter.
- Unit-Test `karteechtlicht` (ctest karte_echtlicht): 0 Fehlschlaege (neue Pruefungen in autosprite(); ohne die Aenderung nicht
  uebersetzbar - `EchtLicht::autosprite` und `echtLichtAusGeometrie` gibt es dort nicht).
- Erster Gruen-Lauf (exe_neu1, noch auf 6bb18fc73, Wert 120): 14 OK, 1 FEHLER - nur die eigene Schwelle "gebaut hell" (Boden 17,4 < 20);
  darauf der Testwert 400 (deutlicheres Signal). Sonst dieselben Befunde (Abweichung 0,07 bis 0,15).
- Bilder fuer den Bericht (1920 x 1080): `Y:\werkzeuge\autosprite\bilder\` - je Stelle `_1_vorher_echtzeit`, `_2_nachher_echtzeit`,
  `_3_gebaute_karte` und `autosprite_boden_unter_vorher_nachher_gebaut.png` (die drei nebeneinander, 5776 x 1080).

## 4. Gleiches Bild ohne autosprite

`exe_basis` = karte1 6715cf08f (die geaenderten Dateien im selben Bauordner auf den Stand von karte1 gesetzt, gebaut, danach zurueck),
`exe_neu2` = dieser Stand; Laeufe `q_` (Direct3D 12) und `qd11_` (Direct3D 11), Vergleich `Y:\werkzeuge\autosprite\vergleich.sh`:

| Lauf | Direct3D 12 | Direct3D 11 |
|---|---|---|
| ke_tempo mit `BHED_TEMPO_SUMME=1 BHED_TEMPO_MSAA1=1` (duel_mos_espa, 6 Klicks mit und ohne Echtzeit-Licht) | 7 Fotos Byte fuer Byte gleich, 19 Zeilen mit Pruefsummen gleich | ebenso |
| ke_tester1811 Teil licht (Sonne, Himmelslicht, Flaechenlicht des Himmels gegen die gebaute Karte) | 25 Messzeilen gleich, 50 von 51 Fotos gleich | ebenso |

- Die Fotos von ke_tempo tragen die bekannten Pruefsummen (kante_start ba144f90112b343e, kante_echt_1-3 e129ddc8c3811832, kante_ohne_1-3
  d3bab1daf69c4042), die Szene-Summen dieselben 8 Werte wie bei TEMPO/ECHTRENNEN.
- Das eine andere Foto ist `t1811_nutzer_sonne_nachher.bmp`, ein Foto des ganzen Fensters: 13 799 bzw. 14 102 Bildpunkte in der
  Statuszeile unten (y 1313..1450) - dort steht der Pfad des Laufordners (q_basis_ / q_neu2_). Die Kamera darin ist gleich.

## 5. Tempo

Klick bis ruhig in ke_tempo (duel_mos_espa, je Klick ein Befehl, mit und ohne Echtzeit-Licht; dieselbe Messung wie TEMPO2/TEMPO3), unter der
Messsperre (`Y:\werkzeuge\MESSUNG_LAEUFT.txt`, 28.11. 08:29-08:31, gut 2 Minuten, danach geloescht), Basis und neu im Wechsel, Direct3D 12 ohne
Debugschicht (`zeit.sh`, Auswertung `zeit_auswertung.sh`, Laeufe `z1_`, `z2_`), ms je Klick 1-6:

| Lauf | mit Echtzeit-Licht | ohne | Licht im ersten Bild (Welt) |
|---|---|---|---|
| z1 Basis | 50,1 48,3 49,1 47,8 49,7 49,3 | 26,1 26,9 27,5 25,8 26,6 27,3 | 0,9-2,7 (0,3-0,5) |
| z1 neu | 52,7 54,5 50,3 49,5 51,7 51,6 | 38,1 30,9 32,3 26,4 26,3 27,7 | 1,0-2,7 (0,3-0,4) |
| z2 Basis | 55,1 72,3 67,0 50,8 50,6 51,2 | 37,4 39,7 32,6 26,2 31,4 27,6 | 1,1-4,2 (0,3-0,6) |
| z2 neu | 56,0 52,2 49,9 51,0 48,4 50,6 | 26,6 27,5 28,8 26,5 25,7 29,9 | 1,0-2,7 (0,3-0,4) |

- Im Mittel mit Echtzeit-Licht Basis 53,4 ms, neu 51,5 ms; ohne 29,6 gegen 28,9 ms - gleich in der Streuung (dieselbe Fassung streut
  zwischen den Durchgaengen um bis zu 20 ms). In beiden die Lichter in 6 von 6 Klicks im Teil-Neubau; die Lichter der Karte im ersten
  Bild ("Welt") 0,3-0,4 ms wie vorher - der eine Vergleich je Licht faellt nicht ins Gewicht.
- Auf einer Karte mit autosprite-Flaechenlicht kommt je Zeichenflaeche ein Punktlicht dazu, mit Schattenwuerfel - so viele Lichter, wie
  q3map2 macht. Ihr Teil-Neubau nach einer Aenderung geht denselben Weg wie das Flaechenlicht (Selbsttest: 1 Primitiv neu, Probe gleich).

## 6. Gegenproben

Programm `exe_neu2`, nacheinander ueber den Platz jk (`gegenprobe.sh`, Laeufe `c_`, `cd11_`):

| Lauf | Direct3D 12 | Direct3D 11 |
|---|---|---|
| ke_licht | 162 OK, 0 FEHLER | 161 OK, 0 FEHLER (die Wiederholung "mit Pausen nach Bildern": 1 FEHLER in der Zeitpruefung "grosse Karte - keine Ruckler: 99. Perzentil unter 50 ms" unter der Last der anderen Agenten; duel_mos_espa hat kein autosprite-Flaechenlicht, dieselben Lichter wie vorher) |
| ke_karte (darin dxr, stufe9c, stufe9d, licht1, r3, rd) | 397 OK, 0 FEHLER, 1 uebersprungen (Daten fehlen) | 381 OK, 0 FEHLER, 1 uebersprungen |
| ke_tester1811 (alle Teile mit autosprite) | 84 OK, 0 FEHLER | - (Teil autosprite: ad11_ 14 OK, 0 FEHLER) |
| ke_echtglow | 36 OK, 0 FEHLER | 35 OK, 0 FEHLER |
| ke_echtziehen | 21 OK, 0 FEHLER | 20 OK, 0 FEHLER |
| patchlicht | 13 OK, 0 FEHLER | - |
| editorportal | 21 OK, 0 FEHLER | - |

Lints (`python -I Y:/werkzeuge/rel613/hauptchat_lints.py Y:\p_ap7 autosprite`): 0 von 33 rot. `tools/gen_i18n.py` und
`tools/gen_hilfe_orte.py`: ohne Unterschied (keine neuen Texte).

Endstand auf karte1 097c8349d (KAMPF12: src/ablauf.cpp, tests/ablauftest.cpp, Handbuchtexte - beruehrt keine Datei dieses Auftrags, das
Umsetzen ging ohne Konflikt): Bau ALL_BUILD `exe_ende` ohne Warnung, karteechtlicht 0 Fehlschlaege, Teil autosprite (`e_`, D3D12)
15 OK, 0 FEHLER mit denselben Messzeilen wie `ag_`, Lints 0 von 33 rot, gen_i18n/gen_hilfe_orte ohne Unterschied; ctest -j8 im eigenen
Bauordner (ALL_BUILD des Endstands): 295 von 295 bestanden (karte_echtlicht mit dem neuen Unit-Test darunter), 340 s.

## 7. Offen, am Rand

Nicht gebaut (gelten fuer alle Lichter aus Shadern im Echtzeit-Licht, nicht nur fuer autosprite):
- `q3map_lightStyle` (light.cpp:659 `light.style = si.lightStyle`; auch das Flaechenlicht, light_bounce.cpp): der Kern liest den Schluessel
  nicht, das Echtzeit-Licht unterscheidet Lichtstile ohnehin nicht (EchtLicht::stil geht nur in die Pruefsumme). Ein autosprite-Licht mit
  Stil leuchtet in der Vorschau wie Stil 0.
- `q3map_noFast` (light_ydnar.cpp:5840: `light->si->noFast` nimmt FastActual weg, die Huelle wird dann nicht nach -fast begrenzt): fuer kein
  Licht aus einem Shader gelesen.
- Zerteilte Zeichenflaechen: q3map2 macht das Licht je Zeichenflaeche. Eine Seite mit `tessSize`/`q3map_tessSize` (SubdivideFaceSurfaces)
  oder eine Seite, die ein Nebelpinsel schneidet (FogDrawSurfaces), wird in q3map2 mehrere Flaechen und damit mehrere Punktlichter; der
  Kern rechnet je Seite eines. Eine Seite ganz ohne sichtbaren Teil (visibleHull leer, ClipSidesIntoTree) legt q3map2 nicht an - der Kern
  rechnet auch dann ein Licht. Dasselbe gilt schon fuer das Flaechenlicht ohne autosprite.
- si.autosprite setzt q3map2 bei jedem `deformVertexes`-Wort, das mit "autosprite" beginnt (striEqualPrefix, shaders.cpp:933), der Kern bei
  genau autosprite und autosprite2 (ohne Gross/klein, optimierer_pruefen.cpp:1765) - fuer andere Woerter (die das Spiel nicht kennt)
  verschieden. Nicht geaendert: ShaderSkript::autosprite gilt auch im Optimierer.
- SetupEnvelopes nimmt ein Licht in einem undurchsichtigen Blatt heraus, nachdem es den Ort um bis zu einen LIGHT_NUDGE geschoben hat
  (light_ydnar.cpp:5794-5829) - wie fuer die Lichter der Entities nicht im Echtzeit-Licht.

Am Rand:
- Die Spieldaten tragen keinen solchen Shader (Abschnitt 1); betroffen sind eigene Shader von Kartenbauern (Leuchtflecke mit Licht).
- Ein Wuerfel mit autosprite auf allen sechs Seiten macht sechs Lichter (je Seite eines, auch die Unter- und Oberseite) - so in q3map2.

## 8. Handbuch, Bilder, gemeinsame Dateien

- Handbuchtext (nur Text, HTML nicht neu erzeugt): der Punkt "Surface light" im Kapitel Echtzeit-Licht des Karten-Editors bekommt einen
  Satz zu autosprite - `tools/handbuch/inhalt_karte7.py` (English, Deutsch, 中文, 日本語), `inhalt_es.py`, `inhalt_cs.py` (Schluessel = der
  englische Text, in allen drei Dateien gleich geaendert).
- Handbuchbilder: keins aufgenommen. Es aendert sich nur ein Bild mit Echtzeit-Licht auf einer Karte mit einem Shader, der
  `deformVertexes autosprite[2]` und `q3map_surfacelight` zugleich traegt - die Spieldaten haben keinen, die Handbuchszenen auch nicht.
  Die Handbuchbilder bleiben damit gleich.
- Gemeinsame Dateien: `gui/app_karte_echtlicht.cpp` (lichtAusGeometrie, lichtDazu, autospriteVorher, echtLichtAutospriteOrte),
  `gui/karte_echtlicht.h` (eine Erklaerung), `include/bhed/karte/echtlicht.h`, `src/karte/echtlicht.cpp`, `gui/selbsttest_tester1811.inc`
  (Shader und Bilder in t1811.pk3, Teil autosprite), `tests/karteechtlicht.cpp`, die drei Handbuchdateien, diese Notizen. Keine neuen
  Texte in i18n, kein neuer Lauf in tools/testrunde.py (der Teil gehoert zu ke_tester1811).

## 9. Changelog

### English
- Map editor, real-time light: surface light on shaders with `deformVertexes autosprite` or `autosprite2` (flares with `q3map_surfacelight`) now shines in the camera as in the built map - q3map2 makes every such surface one point light in the middle of its bounds; before, these lights were missing in the real-time light.

### Deutsch
- Karten-Editor, Echtzeit-Licht: Flächenlicht auf Shadern mit `deformVertexes autosprite` oder `autosprite2` (Leuchtflecke mit `q3map_surfacelight`) leuchtet jetzt in der Kamera wie in der gebauten Karte - q3map2 macht aus jeder solchen Fläche ein Punktlicht in der Mitte ihres umgebenden Quaders; bisher fehlten diese Lichter im Echtzeit-Licht.

### 中文
- 地图编辑器,实时光照:带 `deformVertexes autosprite` 或 `autosprite2` 的着色器上的面光源(带 `q3map_surfacelight` 的光斑)现在在摄像机中的照明与编译后的地图一致——q3map2 会把每个这样的表面变成其包围盒中心的一个点光源;以前实时光照中缺少这些光源。

### 日本語
- マップエディター、リアルタイムライト: `deformVertexes autosprite` または `autosprite2` のシェーダー上の面光源(`q3map_surfacelight` のあるフレア)が、カメラでもビルドしたマップと同じように光るようになりました。q3map2 はそのような面をそれぞれ外接ボックスの中心にある 1 つのポイントライトにします。これまではリアルタイムライトにこれらのライトがありませんでした。

### Español
- Editor de mapas, luz en tiempo real: la luz de superficie en shaders con `deformVertexes autosprite` o `autosprite2` (destellos con `q3map_surfacelight`) ahora ilumina en la cámara como en el mapa compilado: q3map2 convierte cada una de esas superficies en una luz puntual en el centro de su caja envolvente; antes faltaban estas luces en la luz en tiempo real.

### Čeština
- Editor map, světlo v reálném čase: světelný povrch na shaderech s `deformVertexes autosprite` nebo `autosprite2` (záblesky s `q3map_surfacelight`) teď v kameře svítí jako v sestavené mapě - q3map2 udělá z každé takové plochy jedno bodové světlo ve středu jejího ohraničujícího kvádru; dříve tato světla ve světle v reálném čase chyběla.
