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

- Wie viele Teilchen das Spiel haette (Vorrat MAX_EFFECTS 1200): eigener Auftrag laut main; was ich dazu weiss, steht in
  Abschnitt 13.
- `gui/karte_gpu_win32.cpp:506-532` `fuellen` (Linien der 2D-Ansichten, `g.einmal`): dasselbe Muster - in Teil 2 gemessen und
  behoben (Abschnitt 11).
- `gui/abgeber12_geraet_win32.cpp:335`: hoechstens drei freie grosse Bloecke je Groesse. Ein Aufrufer, der einen dynamischen Puffer
  ueber 64 KB oefter als dreimal je Bild verwirft, legt je Map eine Ressource an; Direct3D 11 hat diesen Absturz der Kosten nicht.
  Nach ECHTFX tut das im Karten-Editor kein Weg mehr, den ich kenne; andere nicht gesucht.

## 8. Gemeinsame Dateien, Handbuch

- Geaendert (Teil 1): `gui/karte_gpu.h`, `gui/karte_gpu_win32.cpp` (Ring, `einmalZahlen`), `gui/app_karte_echtfx.inc` (Zaehler,
  Effektuhr fest, Pruefsumme), `gui/karteneditor.h` (Zaehler, `echtEffekteZeitFest`), `include/bhed/efxdraw.h` und
  `src/efxdraw.cpp` (`EffektNetzZahlen`, nur Zaehler), `gui/selbsttest_karte7.inc` (fxwelle), `gui/selbsttest_karte9d.inc` (fxrot).
- Keine neuen Texte, keine Handbuchbilder. Das Bild bleibt gleich (Abschnitt 5); die Handbuchbilder mit Effekten aendern sich nicht.

# Teil 2: der ganze Weg der Effekte so schnell wie moeglich, gleiches Bild (Erweiterung durch main, 20.11.)

## 10. Was der Weg kostet und was herausging

Nach Teil 1 (duel_mos_espa, Runde 7 der Welle, D3D12): Effekte ~12 ms je Bild, davon Netz (`buildEffectMesh`) ~1,5 ms, Zeichnen
~10,5 ms bei ~1450 Zeichenaufrufen (~7 us je Aufruf), Folgeeffekte und Decals 0. Was bei gleichem Bild herausging:

- `src/efxdraw.cpp` `baueEffekte` (Netz, auch Mission-Vorschau und Spielbild): ein Teilchen, das zur Zeit nicht lebt (oder im
  Markenfenster nicht entsteht), wird nicht mehr ganz gewuerfelt. Medium und `life` kommen vorab aus denselben Zuegen in derselben
  Reihenfolge wie am Anfang von `ziehe`, aus einer Kopie seines eigenen Stroms (`lebensdauerVorab`); jedes lebende Teilchen bekommt
  dieselben Werte. Der Stapel wechselt wie bisher fuer jedes Teilchen (auch fuer ein totes) - die Stapel und Zeichenaufrufe bleiben
  genau dieselben (siehe Abschnitt 12, warum das wichtig ist). Gezogen je Bild auf duel_mos_espa 4900 -> 3470 (Runde 7), in der
  Mission-Vorschau (md_am_sith) 2554 -> 1422 bei 1422 lebenden. Dasselbe in `sammleBahnen`, `folgeEffekte`, `sammleFolgeBahnen`.
- `gui/app_karte_echtfx.inc` Zeichenschleife: der Zustand je Shader einmal je Bild (vorher je Stapel: Name kopieren, shaderFinden,
  spielDarstellung, spielLaden, lager().holen mit Kleinschreibung und Schluessel, echtShaderInfo), die Ecken eines Stapels in einem
  Vektor, der bleibt (vorher je Stapel neu angelegt), Abschnitte im Nebel ohne Kopie (`kartegpu::dreiecke` mit Zeiger).
- `gui/karte_gpu_win32.cpp`: der Einmal-Puffer der 2D-Ansichten als Ring (Abschnitt 11).
- Was blieb: je Stapel ein Zeichenaufruf mit eigenem Bild (die Shader der Feuer und des Rauchs werden je Teilchen gewuerfelt), je
  Zeichenaufruf ein `Map(WRITE_DISCARD)` des Konstantenpuffers. Beides zu verringern aendert das Bild (Abschnitt 12) - nicht gemacht.

## 11. Der Einmal-Puffer der 2D-Ansichten und andere Puffer mit WRITE_DISCARD je Aufruf

- 2D (`gui/karte_gpu_win32.cpp` `fuellen`, `auswahlRechteck`; Puffer `g.einmal`): je Bild und 2D-Ansicht nur 3 bis 4 Aufrufe (Raster,
  Raster grob, Kamera/Kreuz, dazu Portale usw.). Messteil `zweid` (stufe7, duel_mos_espa, 2D rollt; B: 4096 Portale in 2D aus einer
  Portaldatei = 16 384 Linien in einer Liste): vorher verwarf jeder Aufruf den ganzen Puffer - A 96 KB je Bild, nach den Portalen (C)
  2304 KB je Bild und unter D3D12 0,24 bzw. 0,04 angelegte Ressourcen je Bild (B: 1,03). Nachher (Ring wie einmal3): A 5,4 KB, C 3,8 KB,
  0 Ressourcen. Die Bildzeit aenderte sich dabei nicht messbar (4,3-5,6 ms, Streuung) - das Muster zeigte sich, aber klein. Behoben wie
  in Teil 1, gleiche Linien in gleicher Reihenfolge; Bilder der 2D-Ansicht A/B/C vorher gegen nachher Byte fuer Byte gleich.
- Gesucht im ganzen Programm (`git grep D3D11_MAP_WRITE_DISCARD`): ausser Konstantenpuffern (klein, aus Seiten) nur
  `gui/gpumap_win32.cpp`: `g_cbRing` (schon ein Ring), `g_klingeVb` (Klingen, einmal je Bild), `g_himmelVb` (einmal je Bild), `np.vb/np.ib`
  (Netze der Vorschau, einmal je Netz und Bild), `gui/gpumap_formen.inc` `g_formVb` (Model-Tab, hoechstens zweimal je Bild). Keiner
  verwirft je Aufruf in einer Schleife. Gemessen: die Mission-Vorschau auf md_am_sith, 240 Bilder vor dem ersten Laeufer, die
  Zeitleiste laeuft: 0,00 angelegte Ressourcen und 0,0 frische Bloecke je Bild (vorher und nachher) - ob die Effekte dabei im Bild
  standen, habe ich nicht geprueft. Model-Tab: nicht gemessen (aus dem Code geschlossen).

## 12. Gleiches Bild, Messung vorher/nachher

Programme: V = `exe_vorher2` (Code von Teil 1, Tests und Zaehler von Teil 2: Commit 1 von Teil 2), U = `exe_teil2b` (Teil 2).

**Zwei Versuche, die das Bild aenderten (verworfen).** Ein erster Stand (`exe_teil2`, WIP 24e15886a) hatte dazu: (a) die Konstanten
eines Zeichenaufrufs (`zustandSetzen`, cb3) nur hochladen, wenn sie sich vom zuletzt hochgeladenen Inhalt unterscheiden (vergleichen
Byte fuer Byte; im Abgeber 88 % weniger frische Bloecke), (b) den Stapel erst wechseln, wenn ein Teilchen wirklich Ecken bekommt
(5-13 % weniger Zeichenaufrufe). Die Pruefsumme dessen, was das Netz zeichnet, blieb gleich, aber 2 der 6 Fotos (D3D12; D3D11: 1)
wichen um 1 bis 6 Stufen in 30 bis 474 Bildpunkten ab - auf Waenden und Kastenkanten unter Rauch und Feuer, nicht in den Teilchen
selbst. Diagnose mit einzeln abschaltbaren Teilen (`exe_diag2`, nur Werkzeug, `BHED_ECHTFX_OHNE`): (a) allein aendert das Bild,
(b) allein ebenso, der Zustand je Shader nicht; beide aus = Bild von V Byte fuer Byte. Gemeinsam ist (a) und (b) nur: weniger
`Map(WRITE_DISCARD)` des Konstantenpuffers je Bild bei byte-gleichem Inhalt. Unter korrekter Benutzung der Schnittstelle darf das das
Bild nicht aendern; unter D3D11 und D3D12 dieselben 30 Bildpunkte - also kein Treiberzufall, sondern ein Abhaengigkeit des Bilds von
der Belegung frisch vergebener Speicherbloecke. Verdacht (nicht belegt): ein Shader des Echtzeit-Lichts liest Pufferspeicher, der nicht
fuer dieses Bild geschrieben wurde. Eigener Punkt; (a) und (b) sind deshalb nicht in Teil 2.

**Gleiches Bild (U gegen V).** Teil `fxrot` (Effektuhr fest 4000/6100/8250 ms, Feuer und Dampf, Kamerabild 1920 x 1080):
D3D12 6 von 6 PNG Byte fuer Byte gleich und 6 von 6 Zeilen gleich (Teilchen, Ecken, Stapel, Pruefsumme des Netzes); D3D11 ebenso
6/6, 6/6. Die Stapel bleiben gleich (212, 190, 188 bei den Feuern). Teil `zweid`: die drei Bilder der 2D-Ansicht (ohne, mit, nach den
Portalen) Byte fuer Byte gleich. Mission-Vorschau (`fxvorschau`, md_am_sith, 26 Laeufer): zu 5, 10, 20, 40 s dieselbe Pruefsumme,
dieselben Ecken, Indizes und Stapel (839, 980, 1056, 1115). Einheitstest `efxtest_probe` (Effektproben, auch die Vergleiche mit und
ohne Merkzettel): V und U alle bestanden.

**Messung im Wechsel** (20.11. nachmittags, ausser diesem kein Agent; der Hauptchat nahm zeitweise Teil 1 ab - Bau und ctest im
Platz "bau"). Die Welle auf duel_mos_espa (`fxwelle`; nach Teil 1 ohne Welle), Bildabstand Mittel / p99 je Runde, in Klammern die
Effekte, Reihenfolge V2 U1 V3 U2 (V1 lief vorher in der ersten Runde):

| Runde | V2 Mittel / p99 (Effekte) | U1 Mittel / p99 (Effekte) | V3 Mittel / p99 (Effekte) | U2 Mittel / p99 (Effekte) |
|---|---|---|---|---|
| 1 | 17,5 / 21,6 (9,0) | 18,8 / 36,1 (8,5) | 17,7 / 42,8 (9,0) | 14,3 / 20,6 (6,2) |
| 2 | 12,6 / 21,0 (5,7) | 14,1 / 24,3 (5,6) | 12,8 / 43,7 (6,0) | 10,8 / 15,0 (4,1) |
| 3 | 11,1 / 14,0 (4,5) | 10,9 / 16,5 (3,7) | 10,5 / 22,8 (4,5) | 9,8 / 15,5 (3,5) |
| 4 | 11,7 / 24,7 (4,9) | 13,0 / 23,1 (4,6) | 12,3 / 25,8 (5,2) | 10,0 / 12,3 (3,5) |
| 5 | 13,2 / 27,3 (6,1) | 16,5 / 33,2 (7,0) | 14,4 / 35,2 (6,6) | 11,4 / 15,9 (4,5) |
| 6 | 23,4 / 36,1 (13,0) | 21,7 / 37,8 (10,5) | 23,3 / 77,6 (13,1) | 17,0 / 22,1 (8,3) |
| 7 | 22,5 / 34,6 (12,6) | 19,1 / 25,3 (9,2) | 23,0 / 49,0 (12,9) | 18,2 / 21,7 (8,8) |
| 8 | 17,2 / 19,6 (8,8) | 15,9 / 22,4 (7,0) | 16,4 / 23,3 (8,3) | 15,9 / 43,9 (6,9) |
| 9 | 13,4 / 20,3 (6,4) | 13,8 / 31,4 (5,8) | 13,6 / 46,6 (6,5) | 12,6 / 47,1 (5,2) |
| 10 | 13,0 / 31,0 (5,5) | 13,2 / 46,5 (4,6) | 13,6 / 26,6 (5,9) | 12,0 / 25,5 (4,2) |

- Effekte je Bild: in den ersten Sekunden (Runden 1-4) 4,5-9,0 -> 3,5-8,5 ms, in der dichtesten Blickrichtung (Runden 6-7)
  12,6-13,1 -> 8,3-10,5 ms (rund -25 %); der Bildabstand folgt nur zum Teil (das Zeichnen der Karte dominiert, Streuung durch den
  Rechner).
- Wenige Effekte (`fxwenig`, drei env/fire, 300 Bilder): Effekte je 100 Bilder V 0,26-0,70 ms, U 0,16-0,34 ms - kein messbarer Unterschied
  im Bildabstand (4,2-4,7 ms).
- Mission-Vorschau (`fxvorschau`, Netz von md_am_sith, Median aus 20): V 0,48-0,99 ms, U 0,51-0,68 ms je Netz - im Rauschen; gezogen
  2554-3162 -> 1422-1859 je Netz (= die lebenden). Die Vorschau zeichnet 240 Bilder mit 0,00 angelegten Ressourcen je Bild (V und U).
- Was der erste Stand zusaetzlich gewann (verworfen, siehe oben): Effekte Runde 7 ~6,8 ms statt ~9 ms, im Abgeber 88 % weniger frische
  Bloecke (2 114 521 -> 255 724 im Lauf der Welle).

## 13. Der Vorrat des Spiels: 1200 Effekt-Primitive (nicht gebaut, eigener Auftrag)

Laut main ein eigener Auftrag; hier, was ich dazu weiss.
- Das Spiel: hoechstens 1200 lebende Primitive aller Effekte zusammen (`MAX_EFFECTS`, OpenJK code/cgame/FxPrimitives.h:31, Movie
  Duels 9 code/cgame/FxPrimitives.h:31 ebenso). Ist der Vorrat voll, raeumt `FX_GetValidEffect` den ERSTEN Platz der Liste und gibt ihn
  dem neuen (OpenJK code/cgame/FxUtil.cpp:164-196, MD9 FxUtil.cpp:180-196, "just trashing the first effect in the list is a poor
  approach") - nicht den aeltesten. Bei vollem Vorrat ueberlebt also ein neues Teilchen nur bis zum naechsten neuen; frei werden Plaetze
  nur, wenn Teilchen regulaer sterben.
- Dazu: ein fx_runner (SP, code/game/g_fx.cpp:56-96 `fx_runner_think`) spielt seinen Effekt ueber ein Ereignis (`G_AddEvent
  EV_PLAY_EFFECT`), das der Client nur fuer Entities in seinem Schnappschuss sieht (PVS) - Laeufer ausserhalb des PVS erzeugen im Spiel
  gar keine Teilchen (ausser Portal-Entities nach dem ersten use: SVF_BROADCAST, g_fx.cpp:101-104).
- Die Vorschau: rechnet geschlossen zur Zeit, ohne Vorrat. Begrenzt wird nur je Laeufer auf 64 Durchgaenge (`durchgaenge`,
  src/efxdraw.cpp, kMaxDurchgaenge), je Effekt-Instanz auf 2000 Vierecke (`kMaxQuadsPerEffect`, include/bhed/efxdraw.h:303) und die
  Folgeeffekte auf 8 Stufen und 1200 Instanzen (`kMaxFolgeTiefe`, `kMaxFolgeEffekte`, efxdraw.h:339-340 - Effekte, nicht Teilchen).
  Ein PVS kennt der Karten-Editor nicht (keine .bsp); die Mission-Vorschau hat eines, nutzt es aber nur zum Weglassen beim Zeichnen
  (`EffectCull::sichtTabelle`, dort abgeschaltet), nicht dafuer, welche Laeufer ueberhaupt spielen.
- Die Mission-Vorschau ist genauso betroffen: dieselben Funktionen (`buildEffectMesh`, `effectFollowUpsAt`, gui/app_view3d_bedienung.inc),
  ebenso das Spielbild der Karte (gui/app_karte_spielbild.cpp `effektNetzBauen`) - aus dem Code geschlossen.
- duel_mos_espa, gemessen (`echtEffekteVorrat`: alle Laeufer, ohne Sichtkegel und Auge, Spieldaten JKA base wie im Lauf ke_licht;
  Effektzeit 30 s und 60 s): 6463 bzw. 6460 lebende Teilchen - env/fire 109 Laeufer 3528, volumetric/black_smoke2 35 Laeufer 2035,
  volumetric/pressurized_steam 19 Laeufer 832, volumetric/smoke 3 Laeufer 65 (env/flame_jet laeuft nicht: STARTOFF). Das Fuenffache des
  Vorrats; die 109 env/fire allein (3528) und die 35 black_smoke2 allein (2035) reissen die Grenze. Unter Movie Duels (black_smoke2:
  count 3-5, life 5300-6800; smoke: count 6-7, life 1100-1600) waeren es nach den .efx geschaetzt rund 8 400.
- Im Blick zeigt die Vorschau davon bis rund 3000 (Welle, Runde 6-7: "Teilchen" je Bild).
- Wie es nachzubilden waere: die Teilchen aller Laeufer in Bildschritten mit Geschichte simulieren (Vorrat, Platz 0 raeumen, Tod
  befreit Plaetze) - die Vorschau waere dann nicht mehr eine Funktion der Zeit allein (Zurueckspulen, feste Zeiten im Test), und welche
  Laeufer spielen, haengt am PVS des Spielers. Ein anderes Verfahren; Plan an main vor dem Bau.

## 14. Gemeinsame Dateien (Teil 2)

- Geaendert: `src/efxdraw.cpp` (fruehe Pruefung vor `ziehe`), `gui/app_karte_echtfx.inc` (Zeichenschleife, `echtEffekteVorrat`),
  `gui/karte_gpu.h` und `gui/karte_gpu_win32.cpp` (`dreiecke` mit Zeiger, 2D-Ring, Zaehler `EinmalZahlen` fuer 2D),
  `gui/karteneditor.h` (`EffektVorrat`, `echtEffekteVorrat`), `gui/backend.h`, `gui/backend_win32.cpp`, `gui/backend_d3d12.h`,
  `gui/backend_d3d12_win32.cpp` (`render::abgeberZahlen`, nur Selbsttest), `gui/selbsttest_karte7.inc` (zweid, Vorrat in fxwelle),
  `gui/selbsttest_karte9d.inc` (fxwenig), `gui/selbsttest_teil13c.inc` (fxvorschau, nur mit `BHED_TEIL13C_NUR=fxvorschau`).
- Keine neuen Texte, keine Handbuchbilder (das Bild bleibt gleich).

## 9. Changelog (Teil 1; Teil 2 darunter)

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

### Teil 2 - English
- Map editor, real-time light: effects are computed and drawn with less work at the same picture - a particle that is not alive is no longer computed in full (also in the mission preview and the built-map view), each shader is looked up once per frame instead of once per batch, and the 2D views no longer throw away their whole line buffer for every list after showing a long one (portals, plugin wireframes).

### Teil 2 - Deutsch
- Karten-Editor, Echtzeit-Licht: Effekte werden mit weniger Arbeit gerechnet und gezeichnet, bei gleichem Bild - ein Teilchen, das nicht lebt, wird nicht mehr ganz gerechnet (auch in der Mission-Vorschau und im Spielbild der Karte), jeder Shader wird einmal je Bild statt je Stapel nachgeschlagen, und die 2D-Ansichten verwerfen nach einer langen Linienliste (Portale, Plugin-Drahtmodelle) nicht mehr bei jeder Liste ihren ganzen Linienpuffer.

### Teil 2 - 中文
- 地图编辑器, 实时光照: 特效的计算和绘制工作量更少, 画面完全相同 - 不存活的粒子不再完整计算 (任务预览和地图游戏视图中也是如此), 每个着色器每帧只查找一次而不是每批一次, 2D 视图在显示过一个很长的线列表 (门户、插件线框) 之后不再为每个列表丢弃整个线缓冲区。

### Teil 2 - 日本語
- マップエディター、リアルタイムライト: エフェクトの計算と描画の手間を減らしました (画像は同じ) - 生存していないパーティクルを完全には計算しなくなり (ミッションプレビューとマップのゲーム表示でも)、シェーダーはバッチごとではなくフレームごとに 1 回だけ検索し、2D ビューは長い線リスト (ポータル、プラグインのワイヤーフレーム) を表示した後でもリストごとに線バッファ全体を破棄しなくなりました。

### Teil 2 - Español
- Editor de mapas, luz en tiempo real: los efectos se calculan y dibujan con menos trabajo y la misma imagen - una partícula que no está viva ya no se calcula por completo (también en la vista previa de misión y en la vista de juego del mapa), cada shader se busca una vez por fotograma en lugar de una vez por lote, y las vistas 2D ya no descartan todo su búfer de líneas en cada lista después de mostrar una lista larga (portales, mallas de plugins).

### Teil 2 - Čeština
- Editor map, světlo v reálném čase: efekty se počítají a kreslí s menší prací a se stejným obrazem - částice, která nežije, se už nepočítá celá (také v náhledu mise a v herním pohledu mapy), každý shader se hledá jednou za snímek místo jednou za dávku a 2D pohledy po zobrazení dlouhého seznamu čar (portály, drátové modely pluginů) už nezahazují u každého seznamu celý svůj buffer čar.
