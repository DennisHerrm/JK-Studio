# ECHTFX: Effekte im Echtzeit-Licht werden nach rund 10 s sehr langsam

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_echtfx.md` (20.11.2026), Worktree `Y:\p_ap5`, Zweig `p_echtfx`, Basis karte1 afe638fbd.
Werkzeuge `Y:\werkzeuge\echtfx` (`UEBERGABE.md` dort). Opus 5.5. Sicherungszweig `p_echtfx_sicherung` (alle WIP-Staende).
Teil 1: die Welle (Ursache, Rot/Gruen, Behebung). Teil 2 (Erweiterung durch main, 20.11.): der ganze Weg der Effekte so schnell
wie moeglich bei gleichem Bild - folgt als eigener Abschnitt.

## 1. Gemessen: wohin die Zeit geht

Messteil `fxwelle` (Gruppe stufe7, nur mit `BHED_STUFE7_NUR=fxwelle` und `BHED_KARTE_GROSS`, Lauf ke_licht): duel_mos_espa,
dieselbe Kamera wie der fruehere Teil tempo (je Runde 30 + 10 Bilder Ruhe, dann 80 Bilder `freiBewegen(6, +-1)`), 10 Runden. Je Bild
eine Zeile mit dem Bildabstand, den Teilen von `echtEffekteZeichnen` (Zaehler `ed.echtLicht.effektVorMs/FolgeMs/NetzMs/MarkenMs/
ZeichnenMs/DreieckeMs`) und dem, was sie rechneten (`effektInstanzen/Folgen/Durchgaenge/Gezogen/Teilchen/Stapel/Aufrufe`,
`bhed::letzteEffektNetzZahlen`). Lauf `d1_welle_ke_licht` (nur Zaehler, Code wie die Basis), Direct3D 12:

| Runde | Bildabstand Mittel / p99 | Effekte | davon Netz | davon Zeichnen (kartegpu::dreiecke) | Teilchen | Aufrufe | je Aufruf |
|---|---|---|---|---|---|---|---|
| 1 | 30,8 / 54,7 | 15,8 | 1,4 | 14,4 (11,4) | 1501 | 1035 | 11 us |
| 3 | 22,7 / 31,6 | 10,2 | 1,1 | 9,1 (7,2) | 819 | 570 | 13 us |
| 5 | 218,8 / 1122,4 | 119,8 | 1,5 | 118,3 (114,6) | 1241 | 710 | 161 us |
| 6 | 1006,5 / 1353,9 | 469,0 | 2,2 | 466,7 (455,2) | 2844 | 1421 | 320 us |
| 7 | 1123,1 / 1741,6 | 500,3 | 2,6 | 497,6 (485,0) | 2781 | 1465 | 331 us |
| 10 | 306,9 / 550,2 | 185,4 | 1,2 | 184,3 (179,5) | 817 | 562 | 320 us |

- Folgeeffekte 0 ms: die Effekte der Karte (env/fire 109, volumetric/black_smoke2 33, volumetric/pressurized_steam 18,
  volumetric/smoke 3, env/flame_jet 1, alle delay 200) haben keine (kein impactFx/deathFx/emitFx/playFx). Teilchen bauen
  (`buildEffectMesh`) 1 bis 6 ms. Marken 0 (keine Decals). 97 bis 99 % stecken in `kartegpu::dreiecke` der Zeichenschleife.
- Was waechst: nicht die Zahl der Teilchen, sondern die Kosten JE ZEICHENAUFRUF - von 11 bis 13 us auf 160 bis 830 us, ab
  Runde 5 Bild 61, und sie bleiben: Runde 10 blickt in dieselbe Richtung wie Runde 3 (die Kamera dreht sich je Bild um 0,6 Grad
  weiter) und zeichnet fast gleich viel (562 gegen 570 Aufrufe), braucht aber 179,5 statt 7,2 ms. Die "Welle" ist danach nur noch
  die Zahl der Aufrufe je Blickrichtung - deshalb faellt sie wieder.
- Der Ausloeser in Bild 5/61: Teilchen 1261 -> 1590 bei nur 866 -> 890 Stapeln, also ein einzelner grosser Stapel mit mehr als
  1820 Ecken (64 KB) - aus den Zahlen geschlossen; welcher Shader es war, ist nicht gemessen (ein Shader je Teilchen haben z. B. die
  pressurized_steam, deren Laeufer in der Karte hintereinander stehen).
- Der Abgeber zaehlt es mit: "Ressourcen angelegt" am Ende des Laufs d1 953 045 (Teil tempo des Vorgaengers 759 330), ein Lauf ohne
  die Welle 714.

## 2. Die Ursache (Datei:Zeile im Stand afe638fbd)

- `gui/app_karte_echtfx.inc:424/427`: jeder Stapel des Effektnetzes geht einzeln durch `kartegpu::dreiecke(std::vector)` - bei
  Shadern, die je Teilchen gewuerfelt werden (env/fire: fire2/3/4; black_smoke2: drei), ist fast jedes Teilchen ein Stapel,
  rund 1000 Aufrufe je Bild; das Gluehen zeichnet dieselben noch einmal (`gui/app_karte_cam.cpp:2042`).
- `gui/karte_gpu_win32.cpp:1339-1361` `dynamischFuellen`: der gemeinsame Einmal-Puffer `einmal3` waechst auf das 1,5-fache des
  groessten Stapels (`:1344`, nie kleiner), und JEDER Aufruf verwirft ihn ganz (`:1357`, `Map(WRITE_DISCARD)`), auch fuer 200 Bytes.
- Direct3D 12 (`gui/abgeber12_geraet_win32.cpp`): `Map(WRITE_DISCARD)` gibt dem Puffer einen frischen Block seiner vollen Groesse
  (`blockWieNehmen`, `:891`). Bis 64 KB kommen Bloecke aus Seiten zu 1 MB (billig); darueber ist jeder Block eine eigene Ressource
  (`blockNehmen`, `:872-888`, `CreateCommittedResource`), von gleich grossen freien hebt der Abgeber hoechstens drei auf (`:335`).
  Nach dem ersten Stapel ueber 64 KB legt also jeder der rund 1000 Aufrufe je Bild eine Ressource an und gibt sie spaeter frei.
- Direct3D 11: der Treiber benennt den Puffer um; derselbe Ablauf kostet dort weniger, aber auch: Lauf `r1_welle11` (Basis-Code)
  je Aufruf 5,7 us in Runde 3, 41 us in Runde 10 (Effekte 22,9 statt 3,1 ms).
- Wie im Spiel? Die Teilchen sind nicht der Grund: das Netz (Simulation zur Zeit, `buildEffectMesh`) kostet 1 bis 6 ms. Gerechnet
  wird nicht mehr als vorher - gezeichnet wird teuer. Siehe aber Abschnitt 7 (Vorrat MAX_EFFECTS des Spiels).
- Mission-Vorschau und Spielbild der Karte: zeichnen das Effektnetz aus EINEM Puffer (gpumap, `buildEffectMesh` -> MoverDraw bzw.
  `app_karte_spielbild.cpp` `effektNetzBauen`) - der Weg ueber `dynamischFuellen` ist dort nicht dabei (aus dem Code geschlossen).

## 3. Die Behebung

`gui/karte_gpu_win32.cpp` `dynamischFuellen` als Ring: jeder Aufruf haengt seine Ecken hinter die des vorigen
(`Map(WRITE_NO_OVERWRITE)`, die Grafikkarte liest die vorigen noch), erst wenn sie nicht mehr dahinter passen, beginnt der Ring mit
`Map(WRITE_DISCARD)` vorn; gezeichnet wird ab der ersten Ecke dort (`Draw(anzahl, erstes)`). Fuer `dreiecke()` und `linien()` mit
std::vector (einmal3, einmalL). Dieselben Ecken mit demselben Zustand in derselben Reihenfolge - nur aus einer anderen Stelle des
Puffers. Gilt fuer jeden Aufrufer (auch Auswahl, Clipper, Umrisse in der Kamera), unter Direct3D 12 und 11.

## 4. Rot/Gruen (selber Pruefschritt)

Teil `fxrot` der Gruppe stufe9d (`gui/selbsttest_karte9d.inc`, laeuft in ke_karte mit; allein `BHED_KARTE_GRUPPEN=stufe9d
BHED_STUFE9D_NUR=fxrot`): ein Raum mit 24 env/fire vor der Kamera und 12 volumetric/pressurized_steam hintereinander dahinter.
A: Blick auf die Feuer, B: auf den Dampf (ein Stapel ueber 64 KB), C: wieder wie A; je 50 gezaehlte Bilder. Pruefung: hoechstens
4 verworfene Bytes je geschriebenem Byte in den Einmal-Puffern (Zahl ohne Uhr: `kartegpu::einmalZahlen`) in A und C, Effektzeit C
hoechstens 3 x A + 5 ms, mehr als 100 Aufrufe je Bild in A.
Rot = `exe_rot2` (dieser Test, `dynamischFuellen` wie die Basis), Gruen = `exe_gruen1`:

| Lauf | A: Effekte, Aufrufe, verworfen je Byte | C: Effekte, Aufrufe, verworfen je Byte | Ergebnis |
|---|---|---|---|
| Rot D3D12 (R2_rot) | 2,84 ms, 195, 241,0 | **63,77 ms**, 189, **642,3** (3102 MB verworfen fuer 4,8 MB) | 14 OK, **1 FEHLER** |
| Rot D3D11 (R2_rot11) | 1,48 ms, 172, 214,9 | 1,85 ms, 182, **620,6** | 13 OK, **1 FEHLER** |
| Gruen D3D12 (G1_rot) | 2,28 ms, 185, 1,0 | 2,16 ms, 198, 1,0 (28-mal verworfen, 4,8 MB) | 15 OK, 0 FEHLER |
| Gruen D3D11 (G1_rot11) | 1,66 ms, 176, 1,0 | 3,04 ms, 198, 1,0 | 14 OK, 0 FEHLER |

Rot auch mit Pausen nach Bildern (testrunde wiederholt einen roten Lauf so): dieselben Zeilen.

## 5. Gleiches Bild

Im selben Teil `fxrot`: die Effektuhr festgehalten (`ke::echtEffekteZeitFest`, nur Selbsttest) auf 4000, 6100 und 8250 ms, je Blick
auf Feuer und Dampf; das Kamerabild 1920 x 1080 als PNG im Fotoordner und als Pruefsumme, dazu die Pruefsumme dessen, was das Netz
zeichnet (`netzPruefsumme`: jede Ecke in Zeichenreihenfolge mit Ort, st, Farbe und dem Zustand ihres Stapels), Teilchen, Ecken,
Stapel. Rot gegen Gruen (`bildvergleich.py`): D3D12 6 von 6 Zeilen gleich, 6 von 6 PNG Byte fuer Byte gleich; D3D11 ebenso 6/6, 6/6.

## 6. Messung Basis gegen neu

20.11. mittags, ausser diesem kein Agent, Leerlauf-Prioritaet, Platz "jk", Direct3D 12.
B = `exe_rot2` (Code wie die Basis afe638fbd, dazu Zaehler und Tests - das Basis-Programm `exe_basis` kennt den Messteil nicht),
N = `exe_gruen1` (Teil 1). Reihenfolge B1 N1 B2 N2. Die Welle (`fxwelle`, duel_mos_espa), Bildabstand in ms je Runde, in Klammern
die Effekte (`effektMs`):

| Runde | B1 Mittel / p99 (Effekte) | N1 Mittel / p99 (Effekte) | B2 Mittel / p99 (Effekte) | N2 Mittel / p99 (Effekte) |
|---|---|---|---|---|
| 1 | 19,4 / 34,7 (9,7) | 20,9 / 33,6 (10,4) | 17,4 / 26,3 (9,0) | 13,4 / 30,4 (6,9) |
| 2 | 12,9 / 16,6 (5,8) | 17,6 / 30,5 (8,1) | 16,9 / 26,6 (8,0) | 10,0 / 15,8 (4,6) |
| 3 | 12,3 / 16,4 (5,2) | 16,6 / 55,7 (6,9) | 10,2 / 12,6 (4,5) | 9,2 / 20,4 (3,9) |
| 4 | 12,0 / 14,9 (5,3) | 13,2 / 23,5 (5,8) | 11,5 / 14,9 (5,1) | 9,7 / 15,1 (4,2) |
| 5 | 136,5 / 638,7 (72,9) | 15,0 / 24,3 (6,9) | 122,3 / 554,7 (64,7) | 11,0 / 20,7 (5,1) |
| 6 | 847,0 / 1300,4 (397,8) | 22,8 / 38,8 (12,8) | 635,2 / 806,5 (285,5) | 17,5 / 33,3 (9,9) |
| 7 | 894,0 / 1675,9 (387,1) | 24,1 / 31,4 (13,2) | 710,0 / 1290,5 (305,8) | 18,7 / 29,3 (10,4) |
| 8 | 780,1 / 1047,7 (348,6) | 20,3 / 60,3 (10,8) | 512,7 / 710,5 (225,0) | 14,7 / 18,0 (7,4) |
| 9 | 502,0 / 745,5 (269,5) | 15,5 / 22,5 (7,3) | 284,5 / 494,3 (151,6) | 11,0 / 15,1 (5,2) |
| 10 | 270,6 / 435,2 (161,7) | 14,5 / 24,4 (6,1) | 188,4 / 352,8 (111,3) | 8,3 / 10,0 (3,5) |

- Runden 1 bis 4 (die ersten Sekunden, vor der Welle) gleich innerhalb der Streuung. Ab Runde 5: N ohne Welle (hoechstens 24,1 ms
  im Mittel, p99 hoechstens 60,3 ms), B bis 894 ms im Mittel und 1676 ms p99.
- ke_licht "Stufe 7: grosse Karte" (240 Bilder, die ersten 4 s): Basis `exe_basis` 11,08 / 18,08 / max 33,36 ms, N 11,50 / 18,13 /
  max 22,55 ms (Mittel / p99 / max) - kein Unterschied.
- Direct3D 11, dieselbe Zeitpruefung, Basis gegen N im Wechsel (B1 N1 B2 N2): Mittel / p99 14,54 / 23,07, 14,71 / 21,29,
  16,40 / 36,63, 19,74 / 43,04 ms - gleiche Streuung. (Im Lauf ke_licht unter Direct3D 11 war sie einmal mit Pausen nach Bildern
  rot - p99 78,7 ms, max 213 ms - und in der Wiederholung des Laufs gruen, 18,07 / 23,75 ms.)
- Gegenprobe mit N: ke_licht D3D12 159 OK, 0 FEHLER; ke_karte D3D12 347 OK, 0 FEHLER, 1 uebersprungen (Handbuchpruefung, Daten
  fehlen - wie vorher); ke_licht D3D11 158 OK, 0 FEHLER (siehe oben); teil13 3, teil13b 7, teil13c 8, teil13d 7, effektgrund 3 OK,
  je 0 FEHLER. Lints (`hauptchat_lints.py`): 0 von 33 rot.

## 7. Am Rand (nicht gebaut)

- Wie viele Teilchen das Spiel haette: hoechstens 1200 lebende Primitive fuer alle Effekte zusammen (`MAX_EFFECTS`,
  OpenJK code/cgame/FxPrimitives.h:31, Movie Duels 9 ebenso); ist der Vorrat voll, raeumt `FX_GetValidEffect` den ERSTEN Platz der
  Liste (FxUtil.cpp:164-196, MD9 FxUtil.cpp:180-196) - nicht den aeltesten. Die Vorschau rechnet ohne Vorrat (efxdraw.h sagt es,
  `durchgaenge` begrenzt nur je Laeufer auf 64 Durchgaenge): auf duel_mos_espa zeichnet sie bis rund 3000 Teilchen im Blick, das
  Spiel haette hoechstens 1200 lebende (abzueglich der Laeufer ausserhalb des PVS, deren Ereignis den Spieler nicht erreicht). Das
  nachzubilden hiesse, die Teilchen in Bildschritten mit Geschichte zu simulieren statt geschlossen zur Zeit - ein anderes
  Verfahren (eigener Auftrag, Plan an main). Nicht die Ursache der Welle.
- `gui/karte_gpu_win32.cpp:506-532` `fuellen` (Linien der 2D-Ansichten, `g.einmal`): dasselbe Muster (waechst, jeder Aufruf
  verwirft den ganzen Puffer). Wie oft je Bild und was es unter Direct3D 12 kostet: nicht gemessen.
- `gui/abgeber12_geraet_win32.cpp:335`: hoechstens drei freie grosse Bloecke je Groesse. Ein Aufrufer, der einen dynamischen Puffer
  ueber 64 KB oefter als dreimal je Bild verwirft, legt je Map eine Ressource an; Direct3D 11 hat diesen Absturz der Kosten nicht.
  Nach ECHTFX tut das im Karten-Editor kein Weg mehr, den ich kenne; andere nicht gesucht.

## 8. Gemeinsame Dateien, Handbuch

- Geaendert (Teil 1): `gui/karte_gpu.h`, `gui/karte_gpu_win32.cpp` (Ring, `einmalZahlen`), `gui/app_karte_echtfx.inc` (Zaehler,
  Effektuhr fest, Pruefsumme), `gui/karteneditor.h` (Zaehler, `echtEffekteZeitFest`), `include/bhed/efxdraw.h` und
  `src/efxdraw.cpp` (`EffektNetzZahlen`, nur Zaehler), `gui/selbsttest_karte7.inc` (fxwelle), `gui/selbsttest_karte9d.inc` (fxrot).
- Keine neuen Texte, keine Handbuchbilder. Das Bild bleibt gleich (Abschnitt 5); die Handbuchbilder mit Effekten aendern sich nicht.

## 9. Changelog

### English
- Map editor, real-time light: effects (fx_runner) no longer make the view slow after a while. On maps with many effects, frames grew to over a second after about ten seconds of looking around and stayed slow; the effects are now drawn as fast as at the start, with the same picture.

### Deutsch
- Karten-Editor, Echtzeit-Licht: Effekte (fx_runner) machen die Ansicht nicht mehr nach einer Weile langsam. Auf Karten mit vielen Effekten wurden die Bilder nach etwa zehn Sekunden Umschauen länger als eine Sekunde und blieben langsam; jetzt werden die Effekte so schnell gezeichnet wie am Anfang, mit demselben Bild.

### 中文
- 地图编辑器, 实时光照: 特效 (fx_runner) 不会再在一段时间后让视图变慢。在特效很多的地图上, 环顾大约十秒后每帧会超过一秒并一直很慢; 现在特效的绘制和开始时一样快, 画面完全相同。

### 日本語
- マップエディター、リアルタイムライト: エフェクト (fx_runner) がしばらくするとビューを遅くすることはなくなりました。エフェクトの多いマップでは、10 秒ほど見回すと 1 フレームが 1 秒を超え、そのまま遅いままでした。現在は最初と同じ速さで、同じ画像のままエフェクトを描画します。

### Español
- Editor de mapas, luz en tiempo real: los efectos (fx_runner) ya no hacen lenta la vista al cabo de un rato. En mapas con muchos efectos, tras unos diez segundos mirando alrededor los fotogramas superaban un segundo y seguían lentos; ahora los efectos se dibujan tan rápido como al principio, con la misma imagen.

### Čeština
- Editor map, světlo v reálném čase: efekty (fx_runner) už po chvíli nezpomalují pohled. Na mapách s mnoha efekty trvaly snímky po zhruba deseti sekundách rozhlížení déle než sekundu a zůstaly pomalé; teď se efekty kreslí stejně rychle jako na začátku, se stejným obrazem.
