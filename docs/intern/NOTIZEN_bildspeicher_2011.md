# BILDSPEICHER: haengt das Bild des Echtzeit-Lichts an der Belegung von Speicherbloecken?

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_bildspeicher.md` (20.11.2026), Worktree `Y:\p_ap5`, Zweig `p_bildspeicher`, Basis
6d4983740 (ECHTGLOW), umgesetzt auf karte1 60ad5151b. Werkzeuge `Y:\werkzeuge\bildspeicher` (`UEBERGABE.md` dort). Opus 5.5.

## 1. Ergebnis

- Die Abweichung, mit der ECHTFX die zwei Tempo-Schritte wieder herausnahm, ist **kein Lesen ungeschriebenen Speichers**. Ein
  Shader liest weder ungeschriebene Bytes frischer Bloecke noch sonst Speicher, der nicht fuer dieses Bild geschrieben wurde
  (Pruefuellung ohne Wirkung, Abschnitt 3).
- Sie entsteht nur auf der NVIDIA-Karte (GeForce RTX 4070 Laptop GPU) **mit Mehrfachabtastung** (Kamera: 8 Proben, Vorgabe
  `karte::KameraEinstellungen::msaa`, include/bhed/karte/kamera.h:80), unter Direct3D 12 und 11 mit denselben Bildpunkten: Lesen
  aufeinanderfolgende Zeichenaufrufe ihre Konstanten aus DERSELBEN Adresse (Schritt (a)) oder werden zwei Stapel zu einem Aufruf
  (Schritt (b)), rundet die Karte an Mehrfachabtastungs-Kanten und in schwachen Rauchteilchen um 1 bis 6 Stufen anders. Ohne
  Mehrfachabtastung (NVIDIA, D3D12 und D3D11) und auf einer Intel UHD Graphics auch mit 8 Proben ist das Bild Byte fuer Byte gleich.
  Dasselbe Wackeln zeigt die Basis dort schon von Lauf zu Lauf mit demselben Programm.
- Entscheidung main (20.11. ~20:55, Vorschlag 1): (a) und (b) wieder eingebaut; "gleiches Bild" belegt ohne Mehrfachabtastung
  (NVIDIA D3D12 und D3D11) und auf Intel mit 8 Proben; die Abweichung unter NVIDIA mit Mehrfachabtastung ist als Verhalten der
  Grafikkarte gemessen und beschrieben (Abschnitt 4). Der Pruefschritt entscheidet mit msaa 1, mit 8 Proben misst er nur.
- Effekte in Runde 7 der Welle (duel_mos_espa): 8,9 / 12,9 ms -> 7,0 / 7,3 ms je Bild, Zeichenaufrufe -5,5 %, frische Bloecke im
  D3D12-Abgeber -88 % (Abschnitt 7).
- Die wackligen Fotos (Punkt 5) haben andere Ursachen: beide haengen an der Uhr (Abschnitt 8).

## 2. Nachgestellt (rot) im selben Programm

Diagnoseprogramm (nur Werkzeug: `Y:\werkzeuge\bildspeicher\diag_patch.py`, Schalter ueber `BHED_BS`) auf 6d4983740. Teil `fxrot`
(stufe9d, `BHED_STUFE9D_NUR=fxrot`, Lauf ke_karte): Raum mit 24 env/fire und 12 Dampfstoessen, Effektuhr fest auf 4000/6100/8250 ms,
Kamerabild 1920 x 1080, je Feuer und Dampf - 6 Fotos. Verglichen Bildpunkt fuer Bildpunkt (`fotovergleich.py`).

- `BHED_BS=a` (Schritt (a) zur Laufzeit: cb3 nur hochladen, wenn er sich vom zuletzt hochgeladenen unterscheidet) gegen ohne: 3 von 3
  Laeufen genau das Bild "T" von ECHTFX - 04000_feuer 474 Bildpunkte (groesste Abweichung 3/6/2), 08250_feuer 30 Bildpunkte (1/1/2).
  Unter Direct3D 11 dieselben 474 + 30 Bildpunkte. Rot nachgestellt.
- ECHTFX-Laeufe nachgerechnet: (a) allein, (b) allein und beide ergeben DASSELBE T; beide aus = Basis "V" (14 Laeufe).

## 3. Gesucht: liest ein Shader Speicher, der nicht fuer dieses Bild geschrieben wurde?

Je Schalter gegen denselben Lauf ohne Schalter (NVIDIA, D3D12, 8 Proben):

| Schalter | was er tut | Ergebnis |
|---|---|---|
| fuellff | jeden frischen Block (Map WRITE_DISCARD im Abgeber, gui/abgeber12_kontext_win32.cpp:1104) vor dem Schreiben ganz mit 0xFF (NaN), alle dynamischen Puffer | keine Wirkung (nur das Wackeln, s. u.) |
| doppelt | vor jedem Hochladen von cb3 ein zusaetzliches Map(WRITE_DISCARD) mit 0xFF | kein T |
| gift | 64 KB Stapel vor jedem Zeichenaufruf und vor den Effekten mit 0xCD | gleich |
| warte | 4 ms Warten je Bild | gleich |
| aneu | wie a, cb3 aber vor jedem Aufruf geloest und neu gebunden (gleiche Adresse, neuer Bindebefehl) | wie T (450 + 30) |
| ieee | alle Shader des Karten-Editors mit D3DCOMPILE_IEEE_STRICTNESS | weiter T (474 + 34, D3D11 502 + 30) |
| fxohnetiefe | Effekte ohne Tiefentest | weiter verschieden (192 Bildpunkte) |
| msaa1 | Kamera ohne Mehrfachabtastung | a gegen ohne: 6/6 Byte fuer Byte gleich (D3D12 und D3D11, je 2 Laeufe) |
| sparsam | Intel UHD Graphics (BHED_GPU=sparsam), D3D12, 8 Proben | a gegen ohne: 6/6 Byte fuer Byte gleich |

- Die Konstantenpuffer werden ganz beschrieben (cb3 `Konstanten3` gui/karte_gpu_win32.cpp:909, cb4 mit memset, KonstantenNebel mit
  memset, KonstantenSchatten ganz); Groessen und Anordnung der HLSL-cbuffer stimmen mit den C++-Strukturen ueberein (cb3 416 Bytes,
  cb4 2320, B5 2864, BS 112). Die Lichtlisten werden in den gelesenen Grenzen geschrieben (zbin auf n geklemmt, Kacheln ganz).
- Es kommt also auf die Adresse an, nicht auf den Inhalt und nicht auf den Bindebefehl: dieselben Konstanten aus frischen Adressen
  (Basis, doppelt) = V; aus derselben Adresse (a, aneu) oder in einem Aufruf (b) = T. Nur NVIDIA, nur mit Mehrfachabtastung.
- Unser Befehlsstrom ist mit (a) und (b) bitgleich zeichnend: Intel mit 8 Proben und NVIDIA ohne Mehrfachabtastung zeigen keinen
  Bildpunkt Unterschied. Geschlossen (nicht direkt belegt): die NVIDIA-Karte rundet beim Mischen auf Mehrfachabtastungs-Zielen je nach
  Befehlsmuster und Zeit anders (etwa komprimierte gegen einzeln gemischte Proben).
- Am Rand gemeldet von D3DCompile (Schalter warnungen): nur `X4000: use of potentially uninitialized variable (nebelAlpha)` in
  ps4, ps4Nebel und ps4NebelNach der Fassung ohne NEBEL_ECKE (gui/karte_gpu_win32.cpp kShader4, nebelAlpha bekommt die Eingabe-Struktur
  als Kopie; ohne NEBEL_ECKE liest sie nur i.welt). Nicht im Weg der Effekte (ps3); nicht gebaut.

## 4. NVIDIA mit Mehrfachabtastung: was abweicht, gegen das Wackeln von Lauf zu Lauf

- Mit (a) und/oder (b) gegen vorher (fxrot, 6 Fotos mit 8 Proben, NVIDIA): 04000_feuer **474 Bildpunkte**, groesste Abweichung
  3/6/2 Stufen (Rot/Gruen/Blau), Kasten 272..1200 x 592..731; 08250_feuer **30 Bildpunkte**, groesste 1/1/2, Kasten 687..1021 x
  635..651; die anderen 4 Fotos gleich. Unter D3D11 dieselben Bildpunkte (474 + 30). Wo: (1) ganze Dreiecke schwacher Rauchteilchen
  ueber den Flammen (je ein Dreieck eines Vierecks, ueberall Blau oder Gruen +1/+2, die Kanten gerade), (2) einzelne Striche im Rauch,
  wo die Rundung kippt, (3) die 1 Bildpunkt breiten Kanten der Entity-Kaesten (Oberseite und Seiten im Streiflicht) - Punkte, deren
  Proben teils Kasten, teils Wand sind.
- Wackeln mit demselben Programm (NVIDIA, 8 Proben): exe_basis B1 gegen B2/B3 06100_feuer 4 Bildpunkte (Kastenkante, +-1); Programm
  "vorher" V1 gegen alle anderen Laeufe 04000_dampf 21 Bildpunkte (linker Rand, x 3..5, y 820..879); ECHTFX Ds 37 Bildpunkte an derselben
  Stelle; J0a 06100_feuer 2 Bildpunkte; Hauptchat hc15 gegen hc16 1 Bildpunkt. Dieselbe Art (Kanten, +-1), seltener und kleiner.
- Verstaerkte Differenzbilder (Abweichung * 40, rot = heller, cyan = dunkler, auf grauem Bild): `Y:\werkzeuge\bildspeicher\`
  `differenz_nvidia_msaa_t04000_feuer.png`, `..._t08250_feuer.png` (je mit `_ausschnitt.png`: links vorher, Mitte nachher, rechts die
  Abweichung) und `differenz_wackeln_basis_t06100_feuer.png` (+ Ausschnitt).

## 5. Umbau: (a) und (b) wieder drin

- (a) `gui/karte_gpu_win32.cpp` `zustandSetzen`: Konstanten3 (:909) erst zusammenstellen, hochladen (Map(WRITE_DISCARD)) nur, wenn
  sich der Inhalt vom zuletzt hochgeladenen unterscheidet (:1357, memcmp gegen `g_cb3Inhalt` :933, gueltig solange
  `g.cb3Fuer == g.cb3`); gebunden wird wie bisher. `gebackenZeichnen` schreibt cb3 selbst und setzt `g.cb3Fuer` zurueck (:3016), ebenso
  `allesLoesen`. Fuer den Selbsttest: `kartegpu::konstantenImmerHochladen` (:1593, wie bis BILDSPEICHER) und
  `kartegpu::konstantenZahlen` (hochgeladen / gleich).
- (b) `src/efxdraw.cpp` `baueEffekte` wie ECHTFX-WIP 24e15886a: was zu nowMs nicht lebt, wird vor dem Stapelwechsel uebersprungen
  (`lebtVorab`, :2168), und der Stapel wechselt erst, wenn ein Teilchen Ecken bekommt (`stapelFuerEcken` :2240, vor addQuad/addBand/
  blitz/addCylinder). Dieselbe Pruefsumme des Netzes (Ecken in Zeichenreihenfolge mit dem Zustand ihres Stapels), weniger Stapel
  (04000_feuer 212 -> 196).

## 6. Pruefschritt (fxrot, gui/selbsttest_karte9d.inc)

- Je Stelle zwei Fotos: mit 8 Proben (`echtfx_t04000_feuer` usw., wie bisher - misst nur) und ohne Mehrfachabtastung
  (`echtfx_t04000_feuer_msaa1`, entscheidet; gui/selbsttest_karte9d.inc:744 die Schleife, :806 die Pruefung). Begruendung:
  Abschnitt 3/4 - mit 8 Proben wackelt NVIDIA schon von Lauf zu Lauf (Kommentar ueber kFxRotBilder, gui/selbsttest_karte9d.inc:588).
- Im selben Lauf jedes Bild noch einmal mit `konstantenImmerHochladen(true)`: ohne Mehrfachabtastung muss es Byte fuer Byte dasselbe
  sein (6 Vergleiche), dazu muss (a) gegriffen haben (`konstantenZahlen().gleich` waechst). Mit 8 Proben nur gemessen und protokolliert.
- Rot/Gruen am Pruefschritt: mit 8 Proben auf NVIDIA misst er die Abweichung (das waere rot), ohne entscheidet er gruen. Neu (exe_neu1):

| Lauf | ohne Mehrfachabtastung | mit 8 Proben (misst) | Konstanten hochgeladen / gleich |
|---|---|---|---|
| N1 NVIDIA D3D12 | 6 Vergleiche, keiner abweichend | 4 Bildpunkte, groesste 1 | 39 288 / 39 238 |
| N2 NVIDIA D3D12 | 6, keiner | 0 | 39 288 / 39 272 |
| N11 NVIDIA D3D11 | 6, keiner | 2 Bildpunkte, groesste 1 | 39 288 / 39 388 |
| NI Intel D3D12 | 6, keiner | 0 | 39 288 / 39 382 |

  (Mit 8 Proben vergleicht er im selben Lauf (a)+(b) gegen nur (b) - beide sind auf NVIDIA "T", daher nur das Wackeln.)

## 7. Beleg "gleiches Bild" und Messung (vorher gegen nachher)

Programme: vorher = `exe_vorher` (Tests und Zaehler des Zweigs, Code wie karte1 60ad5151b: Konstanten bei jedem Aufruf, efxdraw.cpp
von karte1), neu = `exe_neu1` (Zweig). fxrot, je 12 Fotos (6 ohne, 6 mit Mehrfachabtastung):

| Karte, Schnittstelle | ohne Mehrfachabtastung (entscheidet) | 8 Proben (misst) |
|---|---|---|
| NVIDIA, D3D12 (V1/N1, N2) | 6/6 Byte fuer Byte gleich | 04000_feuer 474, 08250_feuer 30 (dazu 04000_dampf 21 = Wackeln von V1) |
| NVIDIA, D3D11 (V11/N11) | 6/6 gleich | 04000_feuer 474, 08250_feuer 30 |
| Intel UHD, D3D12 (VI/NI) | 6/6 gleich | 6/6 gleich |
| neu gegen neu (N1/N2) | 6/6 gleich | 6/6 gleich |

Zusaetzlich mit dem Diagnoseprogramm einzeln: (b) allein (src/efxdraw.cpp aus 24e15886a) ohne Mehrfachabtastung D3D12 und D3D11 und
auf Intel mit 8 Proben je 6/6 gleich; (a)+(b) ebenso.

Messung (Welle, `fxwelle` in stufe7, duel_mos_espa, Lauf ke_licht, D3D12, Reihenfolge V1 N1 V2 N2, 20.11. 21:09-21:13, kein anderer
Agent, kein Bau). Bildabstand Mittel / p99 und Effekte je Bild (ms):

| Runde | V1 | N1 | V2 | N2 |
|---|---|---|---|---|
| 1 | 14,8 / 21,1 (6,4) | 12,6 / 42,0 (5,3) | 14,0 / 25,1 (6,0) | 13,0 / 19,4 (5,1) |
| 3 | 10,0 / 17,9 (3,5) | 13,5 / 20,5 (4,1) | 9,6 / 11,5 (3,4) | 9,7 / 15,4 (3,0) |
| 6 | 17,4 / 61,8 (9,0) | 17,4 / 31,9 (7,9) | 17,7 / 22,6 (8,7) | 15,6 / 20,1 (7,1) |
| 7 | 18,3 / 22,5 (8,9) | 15,5 / 18,8 (7,0) | 26,4 / 42,4 (12,9) | 16,3 / 22,2 (7,3) |
| 8 | 15,5 / 20,6 (6,9) | 13,8 / 17,2 (5,5) | 16,4 / 22,9 (7,2) | 15,5 / 25,3 (6,1) |
| 10 | 10,3 / 26,8 (3,7) | 9,2 / 11,1 (2,8) | 11,1 / 20,1 (4,2) | 9,9 / 16,0 (3,0) |

- Runde 7: Zeichenaufrufe 1466 / 1489 -> 1386 / 1388 (-5,5 %), Teilchen gleich (2796-2802); Effekte 8,9 / 12,9 -> 7,0 / 7,3 ms.
- Frische Bloecke im D3D12-Abgeber (ganzer Lauf): 2 130 024 / 2 133 152 -> 260 242 / 260 075 (-88 %); Zeichenbefehle 2 132 459 /
  2 135 609 -> 2 050 880 / 2 048 469.

## 8. Die wackligen Fotos (Punkt 5)

Beide wackeln nach der Uhr, nicht nach dem Speicher:

- **h_r2a_gras** (Handbuch-Schritt R2a, gui/selbsttest_editorportal.inc r2aHandbuchSchritte): textures/yavin/ground_grasssprite hat
  `ssWind 0.5` (assets1.pk3 shaders/yavin.shader), damit schwingen die Halme mit ssWindIdle nach der Zeit des Spielbilds
  (gui/app_karte_echtgras.inc:356, spielbildZeit = ImGui::GetTime ohne feste Zeit); der Schritt wartet 1,5 s Wanduhr und hielt die Zeit
  nicht fest (der Test r2a tut es, gui/selbsttest_r2a.inc). Gemessen mit `tools/handbuch/bildlauf.py` hb:r2a (eigener Laufordner, nichts
  ins Handbuch), zweimal dasselbe Programm: vorher 373 972 Bildpunkte des Fensters (10 %, nur Halme, bis 180 Stufen) verschieden,
  nachher (gui/selbsttest_editorportal.inc:902 `spielbildZeitFest(0.0)`, frei bei :934) Byte fuer Byte gleich; h_r2a_spiegel vorher wie
  nachher gleich.
- **s9d_modellschatten** (gui/selbsttest_karte9d.inc modellSchatten): der Lichtkegel des Modells light_base hat
  models/map_objects/imp_mine/minelamp_on mit `rgbGen wave sin 0.5 0.05 0 50` (50 Hz, assets1.pk3 shaders/models.shader) - wie TESTER1811
  fand. In den ke_karte-Laeufen des Hauptchats (D3D12, hc12 bis hc18) 6 verschiedene Fotos in 7 Laeufen, verschieden nur im oberen Band der
  Kamera (der Kegel; hc13 gegen hc14 9611 Bildpunkte, gegen hc16 108 528, je bis 3 Stufen); die Messwerte (Boden ohne 8,0, mit 4,33) stets
  gleich. Jetzt mit fester Zeit (gui/selbsttest_karte9d.inc:939, frei bei :1031). Nachher zwei volle ke_karte (exe_neu2, D3D12): das Foto Byte
  fuer Byte gleich, die Messwerte wie vorher (8,0 / 4,33).
- (stufe9d allein ueber BHED_KARTE_GRUPPEN=stufe9d bleibt am Ende in "Klick Discard: nicht gefunden" haengen - der volle ke_karte nicht;
  am Rand, nicht gebaut.)

## 9. Gegenprobe, Lints

Mit exe_neu2 (Zweig, 031a7150f), 20.11. 21:35-21:57, Platz jk, Leerlauf:

- Direct3D 12: ke_licht 159 OK / 0 FEHLER; ke_karte 348 OK / 0 FEHLER, 1 uebersprungen (Handbuchpruefung, Daten fehlen - wie vorher;
  +1 OK: die neue Pruefung in fxrot), ein zweites Mal ebenso; ke_tester1811 71 / 0; nebel2 (BHED_KARTE_NUR=nebel2 ueber ke_tester1811)
  55 / 0; teil13 3 / 0, teil13b 7 / 0, teil13c 8 / 0, teil13d 7 / 0; effektgrund 3 / 0.
- Direct3D 11: ke_licht 158 / 0; ke_karte 332 OK / 0 FEHLER, 1 uebersprungen (wie vorher 331 + die neue Pruefung).
- efxtest_probe (Effektproben): alle bestanden. Lints (`hauptchat_lints.py`): 0 von 33 rot.
- fxrot im vollen ke_karte gegen fxrot allein: 12/12 Fotos gleich.

## 10. Gemeinsame Dateien, Handbuch

- Geaendert: `gui/karte_gpu.h` (KonstantenZahlen, konstantenZahlen, konstantenImmerHochladen), `gui/karte_gpu_win32.cpp` ((a)),
  `src/efxdraw.cpp` ((b)), `gui/selbsttest_karte9d.inc` (fxrot: msaa1/8 Proben und Vergleich im selben Lauf; modellSchatten mit fester
  Zeit), `gui/selbsttest_editorportal.inc` (Handbuch-Schritt R2a mit fester Zeit, nur Testcode).
- Keine neuen Texte. Handbuchbilder: h_r2a_gras haelt jetzt die Zeit 0 fest (die Halme stehen in Ruhelage statt in der Phase der Uhr)
  - beim naechsten Bildlauf neu aufnehmen; sonst aendert der Zweig kein Handbuchbild (ohne Mehrfachabtastung byte-gleich; mit 8 Proben
  auf NVIDIA hoechstens Rundungen in Effekten wie oben).

## 11. Changelog (nur, was Nutzer merken)

### English
- Map editor, real-time view: effects draw faster (about 20 % less time for the effects in dense fire and smoke, far fewer fresh
  buffer blocks under Direct3D 12); the picture is the same.

### Deutsch
- Karten-Editor, Echtzeit-Ansicht: Effekte zeichnen schneller (rund 20 % weniger Zeit fuer die Effekte bei dichtem Feuer und Rauch,
  unter Direct3D 12 weit weniger frische Pufferbloecke); das Bild bleibt dasselbe.

### 中文
- 地图编辑器实时视图：特效绘制更快（浓密火焰和烟雾时特效耗时约减少 20%，Direct3D 12 下新分配的缓冲块大幅减少）；画面不变。

### 日本語
- マップエディターのリアルタイム表示：エフェクトの描画が速くなりました（濃い炎や煙でエフェクトの時間が約 20 % 短縮、Direct3D 12
  では新しいバッファブロックが大幅に減少）。画像は変わりません。

### Español
- Editor de mapas, vista en tiempo real: los efectos se dibujan más rápido (alrededor de un 20 % menos de tiempo para los efectos con
  fuego y humo densos, muchos menos bloques de búfer nuevos en Direct3D 12); la imagen es la misma.

### Čeština
- Editor map, zobrazení v reálném čase: efekty se kreslí rychleji (u hustého ohně a kouře asi o 20 % méně času na efekty, v Direct3D 12
  mnohem méně nových bloků vyrovnávací paměti); obraz zůstává stejný.
