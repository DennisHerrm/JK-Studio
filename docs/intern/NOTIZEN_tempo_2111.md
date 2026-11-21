# TEMPO (21.11.): Rundgang ueber die Hauptansichten - so schnell wie moeglich bei gleichem Bild

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_tempo.md` (21.11.2026), Worktree `Y:\p_ap7`, Zweig `p_tempo2111`, Basis karte1 a31779d56
(EFXGRENZE Teile 2-4). Werkzeuge `Y:\werkzeuge\tempo` (`UEBERGABE.md` dort; Laufordner `laeufe\`, Programme `exe_*`, Stichproben-Profiler
`prof.py`, Messlauf mit Profil `mess.sh`). Ein Agent (Opus 5.5).

## 1. Messung zuerst (Basis a31779d56 + nur Testcode, D3D12 ohne Debugschicht, allein)

Messteile (nur Selbsttest, `gui/selbsttest_tempo.inc`):
- `ke_tempo` (Modus karteneditor, `BHED_KARTE_NUR=tempo`): duel_mos_espa (31 671 Pinsel, 6 820 Patches, 577 670 Dreiecke in 277 Stapeln
  der Kamera), der Pinsel am ersten info_player_deathmatch gewaehlt; sechs Befehle wie Klicks (SelectNudgeRight/Left, TexRotateClock/
  Counter, SelectNudgeUp/Down), je Befehl Bild fuer Bild bis ruhig (Echtzeit-Licht zweimal gelaufen, kein Wuerfel aus, zwei Bilder
  Ruhe), mit und ohne Echtzeit-Licht. Fotos der Kamera 1920 x 1080 nach jedem Paar (die Karte ist dann wieder wie am Anfang). Mit
  `BHED_TEMPO_SUMME=1` Pruefsummen der Kamera-Geometrie je Neubau, mit `BHED_TEMPO_MSAA1=1` ohne Mehrfachabtastung (Byte-Vergleich).
  Zaehler ohne Uhr: `Editor::TempoZahlen` (gui/karteneditor.h).
- `tempospeicher` (Modus teil13c, `BHED_TEIL13C_NUR=tempospeicher`): md_ga_jedi, dann scripts/md_ga/intro_jedi; Speicher und Inventur der
  Zwischenspeicher je Station, Bildzeit beim Abspielen (20 s und 49 s, Gefecht) wie der Selbsttest leistung.
- Model-Tab: der vorhandene Lauf `modellleistung` (vier Figuren, ruhig/Animation/Drehteller/Knochen/NPC-Browser).
- Profil: `Y:\werkzeuge\tempo\prof.py` (Stichproben des Hauptfadens, Gewicht nur rechnende Stichproben, Namen inline-genau aus der PDB,
  Pfade der eigenen Rahmen) zwischen den Zeilen `TEMPO-PROFIL an/aus` bzw. je Schritt.

| Ansicht | gemessen | groesste Kosten |
|---|---|---|
| Karteneditor, je Klick auf duel_mos_espa | mit Echtzeit-Licht 296-342 ms bis ruhig (4 Bilder), ohne 173-190 ms | texturenAktualisieren ~50 ms, Umkopieren der Kamera-Szene ohne Reserve ~25-40 ms, kameraSzeneBauen ~40 ms, Nebel ~20 ms, Halme ~22 ms, Lichter der Karte ~19 ms, Schattengeometrie ~42 ms, 2D-Ansichten ~10-15 ms; das Echtzeit-Licht setzt je Klick 1 Bild aus |
| Mission-Vorschau md_ga_jedi + intro_jedi, Speicher | privat 6783 MB, Arbeitssatz 5423 MB, Heaps 5039 MB | Bilder der 25 Figurenmodelle 2502 MB (2526 Kopien aus texCache je Flaeche), texCache 1009 MB (366 Bilder), Stufenpixel 527 MB, Skelette 256 MB, Netze 26 MB |
| Mission-Vorschau, Bildzeit | 20 s: Prozessor 3,2 ms / GPU 1,0 ms; 49 s (Gefecht): 5,7 / 1,0 ms | Effektnetz (Flugbahnen, Spuren) 23 % des Hauptfadens |
| Model-Tab | Prozessor 0,9-2,4 ms je Bild, GPU < 0,1 ms | im Stillstand pruefeModell (Befunde) je Bild zweimal, ~0,5 ms |

Reihenfolge nach Nutzen (an main 21.11. ~10:20, angenommen): Teil 1 Karteneditor je Klick (klein, kein Verfahrenswechsel), Teil 2 Speicher
der Vorschau (Bildpunkte geteilt, freigegeben mit Bedingungen), Teil 3 nur Geaendertes neu bauen (Plan an main vorher), Teil 4 Model-Tab.

## 2. Teil 1: Karteneditor, jeder Klick auf grossen Karten

### Ursachen (Datei:Zeile im Stand a31779d56)
- F1 `gui/app_karte_texturen.cpp:845-856` texturenAktualisieren: nach jedem Befehl jeder Shadername jeder Flaeche in eine
  `std::set<std::string, karte::ShaderKleiner>` (Vergleich ohne Gross/Klein mit tolower je Zeichen) - 173 455 Einfuegungen fuer 280 Namen.
- F2 `gui/app_karte_cam.cpp:847-848` szeneBauen: die Ecken der Geometrie (1,7 Mio. Punkt3) ohne Reserve umkopiert - 36 Umzuege, 170 MB
  kopiert je Neubau.
- F3 `src/karte/echtlicht.cpp:1052-1070` echtNebelSammeln: die deckenden Pinsel fuer jede Karte (auch ohne Nebel) - je Flaeche zwei
  Fragen nach dem Shader, jede ueber den Hash des Namens (`gui/app_karte_echtlicht.cpp:1936`): 330 669 Fragen je Neubau.
- F4 `gui/app_karte_echtgras.inc:94-97` grasStufen: je Flaeche Kleinschreiben (Kopie des Namens) und Suche in einer std::map - 173 437 je
  Neubau.
- F5 `gui/app_karte_cam.cpp:1598/1619`: die Bedingung `g_geo.gpuAktuell` aus Stufe 7 (die Wuerfel wurden damals aus g_geo gezeichnet; seit
  9c hat die Schattengeometrie einen eigenen Puffer) liess das Echtzeit-Licht im Bild mit neuer Geometrie aus - Editor-Schattierung fuer
  ein Bild, Lichter und Schatten erst im Bild danach (ECHTZIEHEN hatte es nur fuers Ziehen umgangen).

### Behebung
- F1: jeden genauen Namen nur einmal einfuegen (erst der Name davor, dann eine Menge der schon gesehenen genauen Namen). Dieselbe Menge:
  ein schon enthaltener Name aendert eine std::set nicht, und der erste eines Vergleichs ohne Gross/Klein bleibt derselbe.
- F2: Ziel der Ecken und Linien vorab in voller Groesse (reserve).
- F3: die letzte Antwort vorweg (Flaechen eines Pinsels haben meist denselben Shader); die deckenden Pinsel erst, wenn ein Nebelpinsel
  da ist (dieselbe Liste: sie haengt nur an Karte und Shadern).
- F4: grasStufen kennt jeden schon gefragten genauen Namen (Zeiger auf den Eintrag der std::map, geleert mit ihr) und den letzten vorweg.
- F5: das Echtzeit-Licht laeuft auch im Bild mit neuer Geometrie, wenn es eine Aenderung derselben geladenen Karte ist und alle
  angeforderten Bilder fertig sind (`echtMitNeuerGeometrie`, gui/app_karte_cam.cpp). Nicht im ersten Bild einer neu geladenen Karte und
  nicht, solange Bilder laden: die Farbe eines Flaechenlichts kommt aus dem geladenen Bild (`kameraLichtFarbe`) und gilt bis zur
  naechsten Aenderung. Erster Versuch ohne diese Bedingung: ke_tester1811 rot (4 Flaechenlichter weiss statt orange - die Lichter wurden
  im ersten Bild nach dem Laden gerechnet, bevor die Bilder da waren); mit ihr dieselben Werte wie ECHTZIEHEN (0,71 / 2,45 / 7,10 / 3,12 /
  9,92 / 8,78).

### Rot/Gruen (Zaehler ohne Uhr, derselbe Lauf ke_tempo; rot = `exe_rot1` = Basis + Zaehler und Test, gruen = `exe_gruen1`)
| Zaehler je Klick | rot | gruen |
|---|---|---|
| Einfuegungen in die Shader-Menge | 173 455 | 280 |
| Umzuege beim Umkopieren der Szene | 36 (170 079 300 Bytes) | 0 |
| Fragen nach dem Nebel-Shader (davon nachgeschlagen) | 330 669 (330 669) | 166 635 (16 427) |
| Halme: nachgeschlagen | 173 437 | 0 |
| Bilder ohne Echtzeit-Licht je Klick | 1 | 0 |

### Gleiches Bild
Lauf mit `BHED_TEMPO_SUMME=1 BHED_TEMPO_MSAA1=1` (s_rot1 / s_gruen1): je Klick dieselbe Pruefsumme der Kamera-Geometrie (12 von 12), dieselbe
Pruefsumme der Shader-Menge, die 7 Fotos der Kamera Byte fuer Byte gleich (kante_start ba144f90112b343e, nach jedem Paar mit Echtzeit-Licht
e129ddc8c3811832, ohne d3bab1daf69c4042).

### Messung (D3D12, Debugschicht aus, allein, im Wechsel rot gruen rot gruen; ms je Klick bis ruhig)
| Klick | rot z1 | gruen z1 | rot z2 | gruen z2 |
|---|---|---|---|---|
| mit Echtzeit-Licht 1-6 | 304,8 312,5 312,6 312,2 316,9 302,6 | 208,1 208,4 208,5 192,6 209,1 191,9 | 312,9 308,4 296,3 311,2 341,9 317,1 | 222,9 196,0 204,4 200,2 216,7 197,2 |
| ohne Echtzeit-Licht 1-6 | 178,9 174,5 180,1 173,0 178,9 183,2 | 90,7 106,2 100,2 92,9 93,2 93,3 | 179,3 184,1 189,6 180,5 183,2 178,0 | 91,1 97,0 95,4 93,5 96,0 93,3 |

Endstand (exe_gruen4 mit der Bedingung in F5, Laeufe zk1/zk2, allein im Wechsel), ms je Klick bis ruhig:
| Klick | rot zk1 | gruen zk1 | rot zk2 | gruen zk2 |
|---|---|---|---|---|
| mit Echtzeit-Licht 1-6 | 364,3 341,4 341,5 325,7 329,7 362,9 | 228,1 220,3 229,8 223,2 247,7 221,5 | 386,9 358,3 342,1 350,1 358,7 350,5 | 220,8 212,9 217,0 220,2 216,7 220,6 |
| ohne Echtzeit-Licht 1-6 | 184,3 190,3 221,4 195,7 189,4 200,3 | 101,2 112,3 100,4 101,1 108,4 105,3 | 195,4 195,4 200,5 206,1 195,5 198,6 | 119,0 101,0 112,5 106,5 104,2 105,8 |

Mit Echtzeit-Licht 4 -> 3 Bilder bis ruhig, ~310-350 -> ~205-225 ms je Klick (-35 %); ohne ~180-200 -> ~95-105 ms (-47 %). Teile des ersten Bilds (gruen):
Szene 65-73 ms (Nebel 5-6 statt 18-22, Geometrie 57-61 statt 78-87), Halme 5-7 statt 21-24 ms.

### Gegenprobe Teil 1
- exe_gruen1 (D3D12, Debugschicht an): ke_stufe8 46, ke_befehle 1667, ke_licht 159, ke_bau 622, ke_karte 351, ke_echtziehen 21, ke_echtglow 36,
  ke_fix612 7 - je 0 FEHLER; ke_tester1811 67 OK / 4 FEHLER (vor der Bedingung "gleiche Ladung, Bilder fertig" in F5, siehe oben) ->
  exe_gruen2: ke_tester1811 71 / 0 mit denselben Werten wie ECHTZIEHEN.
- ke_grund: an diesem Tag auf JEDEM Stand rot, auch mit exe_rot1 (Basis + Zaehler): "Klick Modify kam nicht an", danach Absturz
  0xC0000005 im Selbsttest selbst - `gui/selbsttest_karte1bis2.inc:4318` (patchNr: `c->art()` auf einem Kind, nachdem der Schritt davor
  nicht ankam); vermutlich gesperrte Sitzung/Bildschirm aus (Fenster "verkleinert - Bildschirm zu klein"). Fund fuer den Hauptchat, fuer
  die Gegenproben ausgelassen.
- Direct3D 11 (exe_gruen4): ke_tempo mit Summen und msaa1 - alle Pruefsummen und Fotos gleich exe_rot1; ke_licht 158 / 0.

## 3. Teil 2: Bildpunkte geteilt zwischen Kopien (Speicher der Mission-Vorschau)

### Ursache
- `gui/app_view3d.cpp:2517` (texturesFor, `out.bySurface[i] = imCache->second`, ebenso :2577): jedes Bild einer Figur ist eine KOPIE des
  Eintrags in App::texCache samt Pyramide - je Flaeche, je Modell. md_ga_jedi + intro_jedi: 2526 Kopien mit 2502 MB neben 1009 MB in texCache;
  die Stufenbilder (ModelTextures::FigurStufe::pixel, App::figurStufenBilder) noch einmal 527 MB. Dieselben Bytes.

### Behebung
- `include/bhed/mapview.h` Klasse `Bildpunkte` fuer TextureSet::Tex::rgba und Tex::Mip::rgba: Kopien teilen den Puffer (std::shared_ptr,
  Zaehler atomar), Lesen wie ein const std::vector (data, size, [], begin/end, Umwandlung in const std::vector&), Schreiben NUR ueber
  `schreiben()` - trennt den Puffer von allen anderen Kopien. Es gibt keinen schreibenden operator[] und kein data() ohne const: jede
  schreibende Stelle muss schreiben() rufen, sonst uebersetzt sie nicht. So gefunden und umgestellt (Uebersetzer, alle Ziele samt Tests):
  src/mapview.cpp (buildMips, stufenWieUpload32: die DXT-Rundreise schreibt in die Bildpunkte), gui/app_ablage.inc (7 Stellen),
  gui/app_modelltab_malen.cpp (Malen: bildNachfuehren), gui/app_modelltab_ansicht.cpp (Gewichts-Rampe), gui/gpumap_win32.cpp (Pyramide
  eines bemalten Bilds, Himmelsprobe), gui/karte_gpu_win32.cpp, gui/app_view3d.cpp (shrink, Ersatzbilder), gui/app_view3d_spiel.inc,
  Tests (gui/selbsttest_rd.inc, tests/mapviewtest.cpp, tests/gpudraw.cpp). Kein const_cast auf Bildpunkte (git grep).
- Faeden: Bilder werden in Arbeitsfaeden gelesen (bildVorratFuellen) und im Hauptfaden kopiert; geteilt ist ein Puffer, solange ein zweiter
  Besitzer ihn haelt (dessen Kopie kann nur von einem lebenden Besitzer kommen) - use_count() faellt nicht auf 1, solange ein anderer ihn sieht.

### Rot/Gruen und Messung (tempospeicher, md_ga_jedi + scripts/md_ga/intro_jedi, D3D12, allein)
| Lauf (allein, im Wechsel) | nach dem Skript: Arbeitssatz / privat / Heaps belegt | bei 52 s: Arbeitssatz / privat |
|---|---|---|
| sp1 rot (exe_rot1) | 5427 / 6781 / 5067 MB | 5444 / 6866 MB |
| sp1 gruen (exe_gruen4) | 2019 / 3364 / 1659 MB | 2028 / 3451 MB |
| sp2 rot | 5425 / 6773 / 5067 MB | 5441 / 6864 MB |
| sp2 gruen | 2013 / 3362 / 1658 MB | 2035 / 3456 MB |

Zaehler ohne Uhr (Inventur der Zwischenspeicher, Bytes in Bildpunkten, die nicht schon texCache haelt): Bilder der Figurenmodelle
rot 2526 Puffer / 2502 MB, gruen 0 MB (alle mit texCache geteilt); Stufenpixel rot 180 / 527 MB, gruen 0 MB. Nach der Karte allein
(ohne Skript) privat 2026 -> 1647 MB. Grafikspeicher unveraendert (1327 / 1493 MB). Bildzeit beim Abspielen gleich (20 s: 3,2 / 2,8 ms
Prozessor, 49 s: 5,7 / 5,7 ms; GPU ~1,0 / 1,1 ms).

### Gleiches Bild, gleiche Dateien
- Vorschau: leistung (Abschnitte k und s) mit Fotos aus dem Ziel der Vorschau (mission, toaj, szene40, mustafar): D3D12 4 von 4 Byte fuer
  Byte gleich (exe_rot1 gegen exe_gruen4). D3D11: toaj, szene40, mustafar gleich; mission ist unter D3D11 schon zwischen zwei Laeufen von exe_rot1 verschieden (Wackeln der Vorschau mit Mehrfachabtastung), daher nicht entscheidend.
- Model-Tab, Dateien aus Bildern (Fotos, gespeicherte/ausgegebene Bilder) der Laeufe mb_ap5, mb_modelltab, mb_test1411, mb_pt, mb_ptfix,
  mb_ptfix3, mb_ptstufen, mb_uv, mb_ap3, mb_zustand: 88 von 90 Dateien gleich; anders nur zwei Fensterbilder von mb_test1411
  (t1411_a_missionen_gruppen.bmp, t1411_a_nichts_eingerichtet.bmp) in einem Feld von 27 x 20 Bildpunkten unten rechts im Fenster
  (x 3730-3756, y 2060-2079) - die Statuszeile, nicht ein Bild.
- Pruefschritt `mb_tempomal` (gui/selbsttest_tempo_mal.inc): alora (Reiter 1) und alora2 (Reiter 2) tragen dasselbe Gesichtsbild
  (models/players/alora2/alora2_face), beide teilen es mit texCache; ein Strich in alora2 malt nur dort (eigene Bildpunkte), texCache und
  alora bleiben Byte fuer Byte (Pruefsumme a0777ec7c4bc04d8), Strg+Z stellt alora2 wieder her: 5 OK / 0 FEHLER (D3D12), 4 / 0 (D3D11).

### Gegenprobe Teil 2
- exe_gruen3 (D3D12): mb_modelltab 82, mb_ap3 108, mb_ap5 121, mb_test1411 101, mb_zustand 17, mb_pt 43, mb_ptfix 7, mb_ptfix3 14,
  mb_ptstufen 6, mb_uv 52, missionsbau 97, spulen 16, teil13c 8, efxvorrat 7, mission 10, karte 235, teil13 3, teil13b 7, teil13d 7,
  figurlicht 10, gegenstaende 56, figurstufen 10 - je 0 FEHLER.
- Direct3D 11 (exe_gruen4): efxvorrat 6, teil13c 7, missionsbau 96, mb_tempomal 4 - je 0 FEHLER; ke_echtziehen 18 / 2 (nach dem Loslassen auf der grossen Karte 1 bzw. 4 Bildpunkte um 1 Stufe, mit 8 Proben) - exe_rot1 unter D3D11 ebenso rot (19 / 1, gross Pinsel): das bekannte Wackeln mit Mehrfachabtastung (BILDSPEICHER), nicht diese Arbeit.
- ctest (alle 295, -j16): 295 bestanden.

## 4. Teil 4: Model-Tab - die Pruefung des Modells einmal je Bild
- Ursache: `gui/app_modelltab.cpp:468` modellBefunde (pruefeModell) lief je Bild zweimal (rolloutPruefen und modellPrPruefZeilen im
  Befehlsfeld; Profil m6_modellleistung: ~0,25 ms je Aufruf mit clonetrooper_p2).
- Behebung: im selben Bild mit denselben Eingaben (Inhalt und Stand des Dokuments, Zielspiel, Abschnitte, Bilder der GLA, hatBild,
  gezeichnete Flaechen) dasselbe Ergebnis wie eben.
- Rot/Gruen (Zaehler, modellleistung, je 120 Bilder): rot (BHED_TEMPO_VORHER=1) 240 gerechnet, gruen 120 gerechnet + 120 gemerkt; das
  Ergebnis (Befunde) ist dasselbe Objekt. modellleistung 12 OK / 0 FEHLER.

## 9. Changelog (nur, was Nutzer merken)

### English
- Map editor: edits on large maps are much faster - on duel_mos_espa a click (move, texture) settles in about two thirds of the time with real-time light and in about half without; after each edit the real-time light now stays on instead of showing one frame of editor shading. The picture is the same.
- Mission preview: scenes with many figures need far less memory (md_ga_jedi with intro_jedi: about 3.4 GB instead of 6.8 GB) - figures no longer keep their own copy of every image. The picture is the same.
- Model tab: a little less work per frame (the model checks run once per frame instead of twice).
- Map editor with real-time light: after an edit only the shadow geometry and the lights of the changed brushes and patches are rebuilt instead of those of the whole map - on duel_mos_espa the light part of a click drops from about 60-90 ms to under 10 ms. The picture is the same.
- Map editor with real-time light: a surface light whose image was still loading when the lights were gathered no longer stays white until the next edit - the lights are gathered again as soon as the image arrives.
- Map editor: after an edit only the changed brushes and patches are looked at again for grass, fog and the 2D views, and all parts share one check of what changed - on duel_mos_espa a click settles in about 45 instead of 75 ms with real-time light and in about 26 instead of 39 ms without. The picture is the same.

### Deutsch
- Karten-Editor: Aenderungen auf grossen Karten gehen viel schneller - auf duel_mos_espa ist ein Klick (Verschieben, Textur) mit Echtzeit-Licht in etwa zwei Dritteln der Zeit fertig, ohne in etwa der Haelfte; nach jeder Aenderung bleibt das Echtzeit-Licht jetzt an, statt ein Bild lang die Editor-Schattierung zu zeigen. Das Bild bleibt dasselbe.
- Mission-Vorschau: Szenen mit vielen Figuren brauchen weit weniger Speicher (md_ga_jedi mit intro_jedi: rund 3,4 GB statt 6,8 GB) - Figuren halten keine eigene Kopie jedes Bilds mehr. Das Bild bleibt dasselbe.
- Model-Tab: etwas weniger Arbeit je Bild (die Pruefung des Modells laeuft einmal statt zweimal je Bild).
- Karten-Editor mit Echtzeit-Licht: nach einer Aenderung werden nur noch Schattengeometrie und Lichter der geaenderten Pinsel und Patches neu gebaut statt die der ganzen Karte - auf duel_mos_espa sinkt der Licht-Anteil eines Klicks von etwa 60-90 ms auf unter 10 ms. Das Bild bleibt dasselbe.
- Karten-Editor mit Echtzeit-Licht: ein Flaechenlicht, dessen Bild beim Sammeln der Lichter noch lud, bleibt nicht mehr bis zur naechsten Aenderung weiss - die Lichter werden neu gesammelt, sobald das Bild da ist.
- Karten-Editor: nach einer Aenderung werden fuer Halme, Nebel und die 2D-Ansichten nur noch die geaenderten Pinsel und Patches neu angesehen, und alle Teile teilen sich eine Pruefung, was sich geaendert hat - auf duel_mos_espa ist ein Klick mit Echtzeit-Licht in rund 45 statt 75 ms fertig, ohne in rund 26 statt 39 ms. Das Bild bleibt gleich.

### 中文
- 地图编辑器：大地图上的编辑快了很多——在 duel_mos_espa 上，一次点击（移动、纹理）开启实时光照时约用原来三分之二的时间完成，不开启时约一半；每次编辑后实时光照现在保持开启，不再闪现一帧编辑器着色。画面不变。
- 任务预览：人物众多的场景所需内存大大减少（md_ga_jedi 配合 intro_jedi：约 3.4 GB 而不是 6.8 GB）——人物不再为每张图像保留自己的副本。画面不变。
- 模型选项卡：每帧工作量略少（模型检查每帧只运行一次而不是两次）。
- 地图编辑器（实时光照）：编辑后只重建已更改的笔刷和面片的阴影几何与光源，而不是整张地图的——在 duel_mos_espa 上，一次点击中光照部分从约 60-90 毫秒降到 10 毫秒以下。画面不变。
- 地图编辑器（实时光照）：收集光源时图像仍在加载的面光源不再在下次编辑前一直显示为白色——图像一到就重新收集光源。
- 地图编辑器：编辑后，草、雾和 2D 视图只重新检查已更改的笔刷和面片，所有部分共用一次变更检查——在 duel_mos_espa 上，开启实时光照时一次点击约 45 毫秒完成（原来约 75 毫秒），不开启时约 26 毫秒（原来约 39 毫秒）。画面不变。

### 日本語
- マップエディター：大きなマップでの編集が大幅に速くなりました。duel_mos_espa では 1 回のクリック（移動、テクスチャ）がリアルタイムライトありで約 3 分の 2、なしで約半分の時間で落ち着きます。編集のたびにリアルタイムライトは有効のままとなり、エディターのシェーディングが 1 フレーム表示されることはなくなりました。画像は同じです。
- ミッションプレビュー：人物の多いシーンで必要なメモリが大幅に減りました（md_ga_jedi と intro_jedi：6.8 GB ではなく約 3.4 GB）。人物がすべての画像の自分用コピーを持たなくなりました。画像は同じです。
- Model タブ：フレームごとの処理が少し減りました（モデルのチェックが 1 フレームに 2 回ではなく 1 回）。
- マップエディター（リアルタイムライト）：編集後は、マップ全体ではなく変更されたブラシとパッチの影ジオメトリとライトだけを再構築します。duel_mos_espa では 1 回のクリックのライト部分が約 60-90 ms から 10 ms 未満になりました。画像は同じです。
- マップエディター（リアルタイムライト）：ライトの収集時に画像がまだ読み込み中だった面光源が、次の編集まで白いままになることはなくなりました。画像が届くとすぐにライトを収集し直します。
- マップエディター：編集後、草・フォグ・2D ビューでは変更されたブラシとパッチだけを見直し、すべての部分が変更の確認を 1 回で共有します。duel_mos_espa では 1 回のクリックがリアルタイムライトありで約 75 ms から約 45 ms、なしで約 39 ms から約 26 ms で完了します。画像は同じです。

### Español
- Editor de mapas: las ediciones en mapas grandes son mucho más rápidas; en duel_mos_espa un clic (mover, textura) termina en unos dos tercios del tiempo con luz en tiempo real y en aproximadamente la mitad sin ella; tras cada edición la luz en tiempo real sigue activa en lugar de mostrar un fotograma con el sombreado del editor. La imagen es la misma.
- Vista previa de misión: las escenas con muchos personajes necesitan mucha menos memoria (md_ga_jedi con intro_jedi: unos 3,4 GB en lugar de 6,8 GB); los personajes ya no guardan su propia copia de cada imagen. La imagen es la misma.
- Pestaña Model: algo menos de trabajo por fotograma (la comprobación del modelo se ejecuta una vez por fotograma en lugar de dos).
- Editor de mapas con luz en tiempo real: tras una edición solo se reconstruyen la geometría de sombras y las luces de los pinceles y parches modificados, no las de todo el mapa; en duel_mos_espa la parte de luz de un clic baja de unos 60-90 ms a menos de 10 ms. La imagen es la misma.
- Editor de mapas con luz en tiempo real: una luz de superficie cuya imagen aún se estaba cargando al reunir las luces ya no queda blanca hasta la siguiente edición; las luces se vuelven a reunir en cuanto llega la imagen.
- Editor de mapas: tras una edición, la hierba, la niebla y las vistas 2D solo vuelven a mirar los pinceles y parches modificados, y todas las partes comparten una sola comprobación de lo que cambió; en duel_mos_espa un clic termina en unos 45 ms en lugar de 75 con luz en tiempo real y en unos 26 en lugar de 39 sin ella. La imagen es la misma.

### Čeština
- Editor map: úpravy na velkých mapách jsou mnohem rychlejší – na duel_mos_espa se kliknutí (posun, textura) se světlem v reálném čase dokončí zhruba za dvě třetiny času a bez něj zhruba za polovinu; po každé úpravě teď světlo v reálném čase zůstává zapnuté, místo aby na jeden snímek ukázalo stínování editoru. Obraz zůstává stejný.
- Náhled mise: scény s mnoha postavami potřebují mnohem méně paměti (md_ga_jedi s intro_jedi: asi 3,4 GB místo 6,8 GB) – postavy už nedrží vlastní kopii každého obrázku. Obraz zůstává stejný.
- Karta Model: o něco méně práce za snímek (kontrola modelu běží jednou za snímek místo dvakrát).
- Editor map se světlem v reálném čase: po úpravě se znovu sestavuje jen stínová geometrie a světla změněných štětců a patchů místo celé mapy – na duel_mos_espa klesne světelná část kliknutí zhruba z 60–90 ms pod 10 ms. Obraz zůstává stejný.
- Editor map se světlem v reálném čase: plošné světlo, jehož obrázek se při sběru světel ještě načítal, už nezůstává bílé až do další úpravy – světla se sesbírají znovu, jakmile obrázek dorazí.
- Editor map: po úpravě se pro trávu, mlhu a 2D pohledy znovu prochází jen změněné štětce a patche a všechny části sdílejí jednu kontrolu toho, co se změnilo – na duel_mos_espa je kliknutí se světlem v reálném čase hotové zhruba za 45 místo 75 ms, bez něj zhruba za 26 místo 39 ms. Obraz zůstává stejný.

## 5. Am Rand (gefunden, nicht gebaut)
- ke_grund: am 21.11. auf jedem Stand rot (auch exe_rot1 = Basis + Zaehler), vermutlich gesperrte Sitzung/Bildschirm aus. Danach stuerzt der
  Selbsttest selbst ab statt FEHLER zu melden: `gui/selbsttest_karte1bis2.inc:4318` (patchNr, `c->art()` nach "Klick Modify kam nicht an")
  - Fund fuer den Hauptchat.
- Model-Tab im Stillstand: ausser den Befunden sortiert die Sequenzliste des Explorers je Bild stabil (std::stable_sort in sequenzListe,
  ~0,2 ms) - nicht gebaut (unter 1 ms je Bild, der Nutzer merkt es nicht).
- Mission-Vorschau im Gefecht (md_ga 49 s): das Effektnetz mit Flugbahnen und Spuren (buildEffectMesh, efx::sim::flugbahnWeiter,
  kollisionsSpur) ist ein Viertel des Hauptfadens (~1,3 ms je Bild) - nicht gebaut (Bildzeit 5,7 ms, unkritisch).

## 6. Teil 3: nur Geaendertes neu (Schritt 1+2 und 3a; Plan an main 21.11. mittags, freigegeben in Schritten mit Probe)

### Schritt 1: Aenderungsstand je Objekt
- `include/bhed/karte/rueckgaengig.h` / `src/karte/rueckgaengig.cpp`: Rueckgaengigbar::aenderungsStand() - ein Wert aus einem Zaehler fuer alle
  Objekte (std::atomic, nie zweimal derselbe), neu bei jedem sichern() (vor jeder Aenderung, auch ohne Undo) und bei aenderungZaehlen().
- `include/bhed/karte/pinsel.h` Pinsel::geaendert() (jede Aenderung einer Flaeche ueber ebeneGeaendert, revertTransform) und
  `src/karte/patch.cpp` Patch::punkteGeaendert() (neue Tessellierung, auch nach punkteRoh) zaehlen ihn.

### Schritt 2: Kamera-Geometrie
- `src/karte/kameraszene.cpp`: kameraSzeneBauen zeichnet in KameraTeil::Geometrie (ohne Kanten) einen Plan auf (KameraPlan: je Pinsel/Patch und
  je Entity der Aenderungsstand - Pinsel samt Flaechen und ihrem Filter, Klasse der Entity - und je Flaeche bzw. Modellflaeche Stapel, erste
  Ecke, Zahl). `kameraSzeneTeil` rechnet nur die Geaenderten neu: dieselben Primitive in derselben Folge, jedes Geaenderte fuellt dieselben
  Stapel mit denselben Zahlen - sonst voller Neubau (Patch im Nebel, Modell einer Entity geaendert, andere Zahlen, Primitive dazu/weg).
  Nebelpinsel (ihre verdeckten Seiten haengen an anderen Pinseln) werden immer neu gerechnet (`EchtNebel::pinsel`, `nebelPinselIst`).
- `gui/app_karte_cam.cpp` geoTeilErsetzen: die neuen Ecken nur in ihren Bereich des Puffers (Puffer3::teilSetzen, UpdateSubresource mit
  Box); alles Globale (Laden, Sicht/Filter, Farbe, Nebel, Bewegtes, Kanten, Shader neu) baut weiter voll neu (geoGlobal).
- Probe `BHED_TEMPO_PROBE=1`: nach JEDEM Teil-Neubau ein voller Neubau im selben Programm und die Pruefsumme der ganzen Geometrie (Ecken,
  Stapel, Bereiche) verglichen; die Ecken bleiben dafuer im Speicher.

### Schritt 3a (gleiches Ergebnis, weniger Fragen je Flaeche)
- `gui/app_karte_spielbild.cpp` echtPortalSicht: spielDarstellung je genauem Shadernamen einmal (vorher je Flaeche eine Suche in einer
  std::map): 247 Fragen je Neubau statt eine je Flaeche (~166 000; geschlossen aus dem Code, nicht gezaehlt).
- `gui/app_karte_echtlicht.cpp` schattenGeoBauen: skript() je Flaeche einmal (166 635 Fragen je Neubau; vorher zweimal je Flaeche - geschlossen).
- `src/karte/echtlicht.cpp` echtLichterSammeln: himmelPruefen mit dem zuletzt geprueften Namen vorweg; weltAktualisieren: die letzte
  Antwort des Flaechen-Shaders vorweg (die Gegenprobe g_summen fragt weiter jedes Mal).

### Rot/Gruen und Probe
- ke_tempo, Zaehler ohne Uhr: je Klick 1 Primitiv mit 48 Ecken neu gerechnet (vorher die ganze Geometrie, 577 670 Dreiecke); rot mit
  BHED_TEMPO_VORHER=1 (kameraGeometrieTeilAus: voll wie bis Teil 3).
- Probe (exe_t3c, D3D12, BHED_TEMPO_PROBE=1), Vergleiche je Gruppe, jeweils 0 Abweichungen und 0 FEHLER: ke_echtziehen 428, ke_befehle 314,
  ke_bau 74, ke_karte 20, ke_tempo 12, ke_licht 9, ke_stufe8 2, kartemission 1; ohne Teil-Neubau (0 Vergleiche, gruen): ke_tester1811 71 OK,
  ke_echtglow 36, ke_fix612 7, bspmerge 27, editorportal 21, objbrush 34, lumpedit 20, patchlicht 13, texturliste 10. Zusammen 860 Vergleiche.
- Gleiches Bild: ke_tempo mit Summen, msaa1 und Probe (exe_t3b = Schritt 1+2) - alle 12 Szene-Pruefsummen und die 7 Fotos gleich exe_rot1 (D3D12).
- ctest 295/295 mit den Zielen dieses Stands.

### Messung (je Klick bis ruhig, ms; vorher = exe_gruen4 (Teile 1, 2, 4), nachher = exe_t3d; unter der Messsperre, im Wechsel; neben den
### Laeufen der anderen Agenten - die absoluten Zahlen streuen, der Abstand nicht)
| Klick | vorher zt1 | nachher zt1 | vorher zt2 | nachher zt2 |
|---|---|---|---|---|
| mit Echtzeit-Licht 1-6 | 316,9 306,0 323,6 382,3 350,5 407,2 | 185,1 152,2 162,0 154,6 154,5 175,2 | 253,8 277,5 330,9 292,7 263,1 254,7 | 167,2 144,5 143,9 195,4 137,1 149,1 |
| ohne Echtzeit-Licht 1-6 | 140,3 151,7 141,7 182,1 172,8 180,8 | 57,9 76,6 74,8 72,0 72,3 72,7 | 112,7 108,5 100,1 95,2 99,8 97,1 | 55,0 41,8 51,7 43,1 39,0 42,0 |
Teile des ersten Bilds (exe_t3b, ruhiger Rechner): Geometrie der Szene 57-61 -> 2,0-2,9 ms; ohne Echtzeit-Licht ~37 ms je Klick.
Ab Basis (exe_rot1) zusammen: mit Echtzeit-Licht ~310-350 -> ~145-175 ms, ohne ~180-200 -> ~40-75 ms.

### Offen (nicht gebaut)
- Schritt 3b: die Schattengeometrie (schattenGeoBauen ~30-40 ms je Klick: Kaesten 7, Flaechen 31, Eimer 15) und die Lichter der Karte
  (~11-18 ms) je Pinsel - Eimer nach Zelle und Shader, Wuerfel nur, wo die Geometrie sich aenderte; geplant wie Schritt 2 mit Probe.
- Schritt 4: die 2D-Ansichten (geoBauen/pinselKanten ~7 ms je Klick).

## 7. TEMPO2 Schritt 3b: Schattengeometrie und Lichter des Echtzeit-Lichts nur fuer Geaendertes (21.11. nachmittags, Nachfolger TEMPO2)

Basis 7f233427b (= karte1 seit 21.11. ~15:30). Plan aus Abschnitt 6 ("Offen"), freigegeben von main.

### Messung vorher (exe_t3d bzw. exe_t2a mit BHED_TEMPO_VORHER=3b, ke_tempo, duel_mos_espa, erstes Bild nach einem Klick)
- Licht 64-91 ms: Schattengeometrie (schattenGeoBauen, `gui/app_karte_echtlicht.cpp`) 52-73 ms - Kaesten aller Pinsel 7, Flaechen 20-31, Eimer 15,
  Hochladen 2-8; je Klick 258 612 Dreiecke in Eimer gelegt. Lichter der Karte (weltAktualisieren) 12-31 ms - Flaechen 10-25 (echtLichterSammeln mit
  den Shadern ueber alle 166 635 Flaechen und die misc_model), Entities 4-10 (echtLichterSammeln ohne Rueckrufe: lief ebenso ueber alle Flaechen,
  ohne etwas zu ergeben).

### Schattengeometrie (`gui/app_karte_echtlicht.cpp`: SchattenPlan, schattenGeoBauen mit teilErlaubt/probe, schattenVergleich)
- Der volle Bau der ganzen Karte zeichnet einen Plan auf: je Entity ihr Aenderungsstand (entitaetAenderung: Schluessel und Klasse), je Primitiv sein
  Stand (primitivAenderung: Pinsel samt Flaechen, Patch) und seine Beitraege je Eimer (erste Ecke, Zahl, Pruefsumme, Grenzen). Die Dreiecke eines
  Primitivs liegen in einem Eimer am Stueck, dahinter die der misc_model. Dazu die Kaesten aller Pinsel und das Raster der Leere.
- Teil-Neubau (nur wenn sich hoechstens die Geometrie aenderte, keine Schattenstrahlen): dieselben Entities (unveraendert) und Primitive in derselben
  Folge, dieselben Bilder der alphashadow-Eimer (kameraTexturBild); die geaenderten Primitive neu (dieselbe Funktion primitivDreiecke wie der volle
  Bau) - und hat sich ein Pinselkasten geaendert, alle Pinsel mit Himmelsseiten (ihre Pruefung zur Leere haengt an allen Kaesten; das Raster nimmt
  den alten Kasten heraus und legt den neuen hinein). Jedes muss dieselben Eimer mit denselben Zahlen fuellen, sonst voll. Die neuen Ecken gehen in
  ihren Bereich des Puffers (Puffer3::teilSetzen); Grenzen und Pruefsumme der geaenderten Eimer aus denen ihrer Beitraege, sg.geaendert wie beim
  vollen Bau (dieselben Wuerfel werden ungueltig - wuerfelPruefen tat schon "nur ueber geaenderten Eimern").
- Die Pruefsumme eines Eimers ist jetzt die Folge der Pruefsummen seiner Beitraege (mit ihrer Zahl) statt der Ecken am Stueck. Sie ist nur intern
  (Vergleich zweier Baue: Wuerfel ungueltig, ECHTZIEHEN-Vergleich mit der Karte ohne das Gezogene, DXR-Strukturen behalten) und aendert sich wie
  vorher, wenn sich eine Ecke aendert. Die Grenzen aus den Beitraegen sind Bit fuer Bit die ueber die Ecken (std::min/max ab 1e30 in derselben Folge).
- Voll bleiben: Entity geaendert (Wurf _castShadows, misc_model, Klasse), Primitive dazu/weg/umgeordnet, andere Eimer oder Zahlen (ein Dreieck wechselt
  die 512er-Zelle oder die Art), Himmelsseite dazu/weg, Patch-Schatten umgeschaltet, Shader neu geladen, neues Geraet, Schattenstrahlen (DXR), ein
  Bild eines alphashadow-Shaders kam an, BHED_TEMPO_VORHER=3b (Selbsttest).

### Lichter der Karte (`src/karte/echtlicht.cpp`, `include/bhed/karte/echtlicht.h`, `gui/app_karte_echtlicht.cpp`: LichtPlan, lichterVoll, lichterTeil)
- Kern: die Rechnung je Primitiv als primitivLichter (echtLichterSammeln und das neue echtPrimitivLichter rechnen dort, also gleich); Haken
  nachPrimitiv; ohne beide Rueckrufe (die Lichter der Entities) keine Schleife ueber die Flaechen mehr - sie ergab nichts (die Pruefung des Himmels
  kehrt ohne `sonne` sofort zurueck); der Zaehler der Sonnengruppen (bisher static in sonnenLichter) mit echtSonnenGruppen/-Setzen.
  `include/bhed/karte/pinsel.h`: Pinsel::bRepVeraltet().
- Teil-Neubau der Lichter aus der Geometrie: dieselben Entities und Primitive; die Antworten aller Shader mit Flaechenlicht und die Farben der
  Himmelslichter wie beim letzten Sammeln (sie haengen am Laden der Bilder: kameraLichtFarbe gibt Weiss, solange das Bild fehlt - so holt ein volles
  Sammeln die richtige Farbe nach, sobald das Bild da ist); in keinem geaenderten Primitiv trat ein Shader mit Sonne oder Himmelslicht zum ersten Mal
  auf oder tritt jetzt zum ersten Mal auf (dort entstehen die Sonnen, mit dem Zufall von q3map2 in ihrer Folge); kein geaenderter Pinsel mit altem
  B-Rep (das volle Sammeln liest die Wicklungen ohne Neubau - ein Pinsel, der beim Sammeln noch alt war, rechnet beim naechsten Mal neu). Dann nur
  die Lichter der geaenderten Primitive neu an ihre Stelle, die Grenzen der Welt aus den gemerkten Kaesten, und die Sonnengruppen so umnummeriert,
  wie ein volles Sammeln sie vergaebe (es finge beim jetzigen Zaehler an und legte ebenso viele an) - EchtLicht::sonnenGruppe und die
  Pruefsumme der Lichter (lichterSumme) sind dieselben wie bisher.

### Rot/Gruen (Zaehler ohne Uhr, ke_tempo, exe_t2b; rot = BHED_TEMPO_VORHER=3b im selben Programm)
| je Klick mit Echtzeit-Licht | rot | gruen |
|---|---|---|
| Schattengeometrie: Dreiecke in Eimer gelegt (verschieben) | 258 612 | 1 474 (129 Primitive: der Pinsel und 128 mit Himmelsseiten) |
| Schattengeometrie: Dreiecke in Eimer gelegt (Textur drehen) | 258 612 | 16 (1 Primitiv) |
| Lichter aus der Geometrie: Teil-Neubauten (6 Klicks) | 0 (alle voll) | 5 (der erste voll: Bilder kamen seit dem Laden an, Farben anders) |
| Lichter der Entities: Schleife ueber alle Flaechen | je Neusammeln | keine (Entities 4-10 -> 0,1-0,3 ms) |

### Gleiches Bild
- ke_tempo mit BHED_TEMPO_SUMME=1, BHED_TEMPO_MSAA1=1: rot und gruen (D3D12) und gruen unter D3D11 (BHED_D3D12=0) - die 7 Fotos (kante_start
  ba144f90112b343e, kante_echt_1-3 e129ddc8c3811832, kante_ohne_1-3 d3bab1daf69c4042) und die 12 Szene-Summen gleich exe_t3d (D3D11, d11t3d_)
  und gleich der Erwartung aus exe_rot1. Damit ist auch die offene D3D11-Identitaet von Teil 3 (exe_t3d) belegt.

### Probe (BHED_TEMPO_PROBE=1: nach jedem Teil-Neubau ein voller Bau im selben Programm, Vergleich von Ecken, Eimern, Inhalt, geaenderten Eimern,
### Plan und Raster bzw. Lichtern, Grenzen und Plan)
- exe_t2a (nur Schattengeometrie), 17 Gruppen (ke_echtziehen, ke_befehle, ke_bau, ke_karte, ke_licht, ke_tempo, ke_stufe8, kartemission,
  ke_tester1811, ke_echtglow, ke_fix612, bspmerge, editorportal, objbrush, lumpedit, patchlicht, texturliste), alle gruen: Schatten 220 Vergleiche
  (ke_echtziehen 210, ke_tempo 6, ke_karte 4), 0 Abweichungen; Kamera 860/0.
- exe_t2b (Schattengeometrie und Lichter), dieselben 17 Gruppen, alle gruen (0 FEHLER): Schatten 220/0, Lichter 218/0 (ke_echtziehen 209,
  ke_tempo 5, ke_karte 4), Kamera 860/0. Die uebrigen Gruppen bauen ohne Echtzeit-Licht oder aendern Entities (dann voll).
- ctest 295/295 (-j8, eigener Bauordner); Lints 33/0.

### Messung (je Klick bis ruhig, ms, ke_tempo; vorher exe_t3d = Teil 3, nachher exe_t2b; unter der Messsperre im Wechsel zz1/zz2, D3D12 ohne
### Debugschicht; neben den Laeufen der anderen Agenten - die absoluten Zahlen streuen, der Abstand nicht)
| Klick | vorher zz1 | nachher zz1 | vorher zz2 | nachher zz2 |
|---|---|---|---|---|
| mit Echtzeit-Licht 1-6 | 282,6 270,5 271,1 255,6 342,0 278,1 | 225,7 176,2 141,6 166,5 126,2 144,3 | 301,3 307,6 298,1 322,5 320,0 330,2 | 190,2 168,2 131,2 151,8 95,7 87,0 |
| Licht im ersten Bild 1-6 | 139,0 132,2 127,5 102,4 168,6 127,9 | 65,3 15,5 6,6 10,3 7,5 11,7 | 148,5 147,9 142,9 155,2 153,0 164,2 | 42,8 9,4 5,0 7,5 8,8 6,8 |
| ohne Echtzeit-Licht 1-6 | 84,4 76,3 79,2 80,6 73,5 63,7 | 66,1 52,4 72,6 76,1 76,6 65,2 | 101,5 96,5 89,3 88,1 103,0 104,9 | 45,6 39,0 79,0 64,3 87,0 119,4 |
- Klick 1 sammelt die Lichter noch voll: seit dem Laden kamen Bilder an, die Farben einiger Flaechenlichter sind andere (so verlangt es das Spiel -
  bis TEMPO2 holte jede Aenderung das nach). Ab Klick 2: Licht im ersten Bild ~5-15 ms statt ~100-165 ms (auf dem ruhigeren Rechner vorher 64-91);
  davon Schattengeometrie 2-9 ms (Pruefung von Entities, Primitiven und alphashadow-Bildern 3-5, die Himmelspinsel 1-2), Lichter 2-5 ms.
- Ohne Echtzeit-Licht unveraendert (nur Streuung).
- Groesste Teile eines Klicks danach (erstes Bild, q4_): Halme 17-20 ms, Nebel teilen 15 ms, Kamera-Rest; ausserhalb der Kamera ~70 ms (2D-Ansichten
  u. a.).

### Am Rand (gefunden, nicht gebaut)
- Flaechenlicht mit autosprite (CreateSurfaceLights: "autosprite shaders become point lights", echtlicht.cpp autospriteLicht) erreicht das
  Echtzeit-Licht nicht: weltAktualisieren nimmt aus der Geometrie nur Flaechenlichter und Sonnen ohne Quelle (lichtAusGeometrie), das Punktlicht
  hat Art Punkt und eine Quelle; die Lichter der Entities sammeln keine Flaechen. Wie im Spiel waere es dabei - Bildaenderung, deshalb nur Fund.
- Je Klick laufen Kamera, Schattengeometrie und Lichter je einmal ueber alle Primitive und Flaechen (Aenderungsstand, je ~2-4 ms): zaehlte eine
  Aenderung einer Flaeche den Aenderungsstand ihres Pinsels mit, reichten die Pinsel (Kern, beruehrt das Undo) - nicht gebaut.

### Offen (nicht gebaut)
- Schritt 4 (2D-Ansichten, geoBauen/pinselKanten ~7 ms je Klick und Ansicht): gleiches Muster wie die Kamera (Plan je Primitiv, Bereich im
  Linienpuffer, Teil-Hochladen) - nicht mehr in diesem Auftrag.
- Halme (echtGrasZeichnen/grasFlaechenSammeln) und Nebel teilen (nebelTeilerFuer) je Pinsel - die naechsten grossen Teile.

## 7b. 3b-Fix: Flaechenlicht weiss, wenn sein Bild nach dem Sammeln der Lichter ankommt (21.11. abends, TEMPO3)

Befund des Hauptchats (Abnahme von 3b unter Last): ke_tester1811 4 FEHLER "q3map_surfacelight 400 - turm_sonne_oben/boden_sonne/
turm_schatten_oben/boden_seite im Echtzeit-Licht wie in der gebauten Karte" - das Echtzeit-Licht fast weiss (32,4 30,1 27,1 statt 32,4 18,3 10,4),
auf 3b und exe_t3d bei Wiederholung gruen.

### Rot ohne Zufall
- Neuer Testschalter `BHED_TEMPO_BILDVERZUG=<ms>` (`gui/app_karte_cam.cpp` Bildlager::abholen): fertige Bilder der Kamera erst so viel spaeter
  abholen. Dazu `BHED_TEMPO_LICHTLOG=1` (jedes Sammeln der Lichter aus der Geometrie ins Protokoll) und `BHED_TEMPO_LICHTVOLL=1` (immer voll
  sammeln wie bis TEMPO2, in jedem Selbsttest).
- ke_tester1811 mit `BHED_T1811=licht BHED_TEMPO_BILDVERZUG=1500`: 4 FEHLER (dieselben vier), **auch mit BHED_TEMPO_LICHTVOLL=1** - also kein Fehler
  des Teil-Neubaus. Das Protokoll zeigt den Ablauf: nach dem Laden werden die Lichter einmal gesammelt (voll), danach nie wieder (keine Aenderung
  der Karte). Die Farbe des Flaechenlichts des Himmelsshaders kommt aus seinem Bild (`kameraLichtFarbe`, q3map2 si.color); fehlt es beim Sammeln
  noch, gilt Weiss - bis zur naechsten Aenderung der Karte. Das ist das alte Rennen "Licht vor den Bildern" (TEMPO Teil 1); 3b macht das Sammeln
  schneller und das Fenster damit nur wahrscheinlicher.

### Ursache und Behebung (`gui/app_karte_echtlicht.cpp`, `gui/app_karte_cam.cpp`, `gui/karteneditor.h`)
- `shaderFarbe` merkt sich jeden Shader, dessen Farbe beim Fragen noch aus keinem fertigen Bild kam (`g_farbeWartet`).
- Das Bildlager zaehlt die fertig gewordenen Bilder (`kameraBildAnkuenfte`). Hat sich die Zahl geaendert und ist das Bild eines gemerkten Shaders
  jetzt da, sammelt `weltAktualisieren` die Lichter voll neu (der LichtPlan gilt nicht mehr) - nicht waehrend eines Ziehens, danach. Zaehler
  `Editor::TempoZahlen::lichtBildNachgeholt`.
- Ohne fehlendes Bild aendert sich nichts (keine gemerkten Shader, kein Neusammeln) - die Bilder von ke_tempo bleiben Byte fuer Byte gleich.

### Gruen
- ke_tester1811 mit `BHED_T1811=licht BHED_TEMPO_BILDVERZUG=1500`: 27 OK, 0 FEHLER (flaeche turm_sonne_oben Echtzeit 41,2 23,4 13,5 gegen gebaut
  41,9 23,8 13,6).
- ke_echtziehen "gross Licht: nach dem Loslassen dasselbe Bild wie vor dem Ziehen" (1 FEHLER beim Hauptchat, auch einmal auf exe_t3d): mit
  `BHED_TEMPO_BILDVERZUG=1500` auf dem Stand ohne Fix nicht nachgestellt (21 OK, 0 FEHLER) - ein anderes, aelteres Rennen; offen.

## 8. TEMPO3: Halme, Nebel, ein gemeinsamer Lauf ueber alle Flaechen, 2D-Kanten - nur Geaendertes neu (21.11. abends, Nachfolger TEMPO3)

Basis p_3bfix (6b856add7 = TEMPO2 3b + 3b-Fix, Abschnitt 7b). Auftrag von main: Halme (a), Nebel teilen (b), Pruefung aller Flaechen (c),
Schritt 4 2D-Ansichten (d); je Teil rot (Zaehler), beheben, gruen, Probe, gleiches Bild.

### Messung vorher (exe_t2b bzw. BHED_TEMPO_VORHER=t3, ke_tempo, duel_mos_espa, erstes Bild nach einem Klick mit Echtzeit-Licht)
- Halme 13-20 ms: `grasFlaechenSammeln` (`gui/app_karte_echtgras.inc`) lief nach jeder Aenderung ueber alle 38 491 sichtbaren Primitive (B-Rep,
  Shader je Flaeche, neue Liste mit Wiederverwendung ueber den Schluessel), das Netz der Halme hing am Stand der Geometrie.
- Nebel teilen 10-15 ms: `nebelListe` -> `karte::echtNebelSammeln` fragte je Flaeche den Shader (166 635 Fragen) - duel_mos_espa hat keinen
  Nebelpinsel, das Ergebnis war jedes Mal dasselbe.
- Pruefung aller Flaechen: Kamera (kameraSzeneTeil), Schattengeometrie, Lichter, dazu jetzt Halme, Nebel und 2D lasen je fuer sich nach jeder
  Aenderung den Aenderungsstand aller Flaechen - 865 646 bis 1 039 101 gelesene Flaechen je Klick (ohne Echtzeit-Licht 173 455).
- 2D-Kanten: `geoBauen` (`gui/app_karte_xy.cpp`) baute je Ansicht alle Kanten neu (~7 ms je Klick und Ansicht).

### (c) Ein gemeinsamer Lauf (`gui/app_karte_echtlicht.cpp` aenderungsLauf, `gui/karte_echtlicht.h` AenderungsLauf)
- Die Aenderungsstaende aller Entities und Primitive in ihrer Folge, je Primitiv der Stand fuer Schatten/Lichter/Halme/Nebel/2D und der der
  Kamera (mit Klasse und Filter, `karte::kameraPrimitivStand`). Er gilt, solange der Zaehler aller Aenderungsstaende (`karte::aenderungenGesamt`,
  neu in `include/bhed/karte/rueckgaengig.h`), die Zahl der zerstoerten Objekte und der Stand der Geometrie gleich sind - jede Aenderung eines
  Objekts zaehlt diesen Zaehler (sichern, aenderungZaehlen). Wer an Stelle i ein anderes Primitiv findet, rechnet selbst (standVon).
- Kamera: `KameraSzenenOptionen::primitivStand` (`include/bhed/karte/kameraszene.h`), der Stand fuer den Plan nur noch mit Plan (vorher lief
  jeder Bau ohne Plan - Rest, Bewegtes - einmal ueber alle Flaechen).
- Kein Umbau von Kern oder Undo (der Pinsel zaehlt seine Flaechen nicht mit; das waere der naechste Schritt, nur als Befund).
- Probe: der behaltene Lauf gegen einen neu gerechneten.

### (a) Halme (`gui/app_karte_echtgras.inc`: GrasPlan, grasTeil, grasAlleFlaechen, grasVergleich)
- Der volle Bau zeichnet je sichtbarer Entity ihren Stand und je sichtbarem Primitiv seinen Stand und Bereich in g_gras.flaechen auf (dahinter
  die misc_model). Teil-Neubau: dieselben sichtbaren Entities (unveraendert) und Primitive in derselben Folge, Laden/Sicht/Shader/Karte gleich;
  die geaenderten Primitive neu (dieselbe Funktion grasPrimitivFlaechen wie der volle Bau), ihre Flaechen an ihre Stelle, gebaute Halme bleiben
  ueber den Schluessel wie bisher. Hatte und hat keines Halme, bleibt die Liste.
- Das Netz der Halme haengt an einem Stand der Liste (g_gras.inhalt) statt am Stand der Geometrie: es entsteht aus den Flaechen und der Sicht,
  bleibt die Liste, ist es dasselbe.
- Probe: voll gesammelt (ohne gebaute Halme) und verglichen - Schluessel, Shader, Mindestlicht, Art, Dreiecke bzw. Gitter, Kasten, Plan.

### (b) Nebel (`src/karte/echtlicht.cpp` echtNebelSammeln mit EchtNebelProben, echtNebelInPinsel; `gui/app_karte_echtlicht.cpp` NebelPlan, nebelTeil)
- Der Kern schreibt beim vollen Sammeln die Pruefpunkte auf (wo er prueft, ob eine Seite eines Nebelpinsels sichtbar ist - dieselbe Rechnung,
  herausgezogen als probenVon) und die deckenden Pinsel, die einen davon enthalten. Die Liste des Nebels bleibt Bit fuer Bit dieselbe, wenn
  kein geaendertes Primitiv ein Nebelpinsel der Liste war oder einen Pruefpunkt enthielt (Plan) und keiner der geaenderten Pinsel jetzt einen
  Nebel-Shader traegt oder - deckend - einen Pruefpunkt enthaelt. Dann wird nicht gesammelt; nebelTeilerFuer und damit nebelStand (geoGlobal der
  Kamera) bleiben, wie sie waren. Ein Nebelpinsel mit altem B-Rep beim Sammeln: beim naechsten Mal voll.
- Probe: voll gesammelt und alles verglichen, was echtNebelSammeln liefert (dazu die Pruefpunkte).

### (d) 2D-Kanten (`gui/app_karte_xy.cpp`: Plan je Szene, geoTeil)
- Je sichtbarer Entity ihr Stand (Klasse: die Farbe), je sichtbarem Primitiv Stand und Bereich in geo; Sicht, Filter, Laden, Pinselfarbe und
  Karte gleich. Die geaenderten Primitive neu (primitivKanten), gleich viele Linien: an ihre Stelle, sonst geo neu in Folge. Hochgeladen wird
  weiter alles (der Linienpuffer ist DYNAMIC/WRITE_DISCARD; Teil-Hochladen waere ein eigener Umbau).
- Probe: alles neu und die Linien Byte fuer Byte und der Plan verglichen.

### Rot/Gruen (Zaehler ohne Uhr, ke_tempo, je Klick bis ruhig; rot = BHED_TEMPO_VORHER=t3 im selben Programm, t3a/t3b/t3c/t3d einzeln)
| je Klick | rot | gruen |
|---|---|---|
| Flaechen fuer Aenderungsstaende gelesen (mit Echtzeit-Licht) | 865 646 - 1 039 101 | 173 455 (ein Lauf, 7 mal genutzt) |
| Halme: Primitive gelesen | 38 491 | 1 |
| Nebel: Fragen nach Shadern | 166 635 | 7 (die Flaechen des geaenderten Pinsels) |
| 2D-Kanten: Primitive neu (eine Ansicht) | 38 491 | 1 |

### Gleiches Bild
- ke_tempo mit BHED_TEMPO_SUMME=1, BHED_TEMPO_MSAA1=1 (exe_t3n4): rot (BHED_TEMPO_VORHER=t3), gruen unter D3D12 und gruen unter D3D11 - die 7 Fotos
  (ba144f90112b343e, e129ddc8c3811832 x3, d3bab1daf69c4042 x3) und die 12 Szene-Summen gleich der Erwartung aus exe_rot1 und exe_fix3b.

### Probe (BHED_TEMPO_PROBE=1, exe_t3n4, die 17 Gruppen wie in Abschnitt 7)
- Kamera 860/0, Schattengeometrie 220/0, Lichter 220/0, Lauf 8 177/0, Halme 378/0, Nebel 382/0, 2D-Kanten 932/0 (Vergleiche/Abweichungen) -
  zusammen 11 169 Vergleiche, 0 Abweichungen. Halme und Nebel kommen in ke_echtziehen (372), ke_karte (Nebel 4) und ke_tempo vor, die 2D-Kanten
  in ke_befehle (365), ke_echtziehen (428), ke_bau (88), ke_karte, ke_licht, kartemission.
- 1 FEHLER in ke_echtziehen: "gross misc_model: nach dem Loslassen dasselbe Bild wie vor dem Ziehen", 24 Bildpunkte um hoechstens 1 Stufe. Gleich
  einmal auf exe_fix3b ohne TEMPO3 ("gross Pinsel", 8 Bildpunkte) und beim Hauptchat auf exe_t3d ("gross misc_model") und auf 3b ("gross Licht")
  - ein aelteres Rennen unter Last, nicht von TEMPO3 (die Probe ist ohne Abweichung). Mit BHED_TEMPO_BILDVERZUG=1500 nicht nachgestellt. Offen.
- ctest siehe Abgabe; Lints 33/0.

### Messung (je Klick bis ruhig, ms, ke_tempo; vorher exe_fix3b = 3b + 3b-Fix, nachher exe_t3n4; unter der Messsperre im Wechsel zt1/zt2,
### D3D12 ohne Debugschicht; neben den Laeufen der anderen Agenten - die absoluten Zahlen streuen, der Abstand nicht)
| Klick | vorher zt1 | nachher zt1 | vorher zt2 | nachher zt2 |
|---|---|---|---|---|
| mit Echtzeit-Licht 1-6 | 99,3 110,2 130,3 137,2 136,1 84,1 | 74,1 63,0 52,9 49,9 49,7 51,4 | 75,4 70,7 70,1 74,7 74,1 73,8 | 46,0 45,9 42,4 41,9 45,8 45,9 |
| ohne Echtzeit-Licht 1-6 | 56,3 65,5 82,2 78,5 45,3 43,4 | 37,7 26,3 29,2 29,3 26,0 30,2 | 40,2 39,5 39,8 37,4 37,7 39,5 | 31,4 25,1 25,0 26,7 26,2 26,2 |
| Bild 0 mit: Kamera | 46,7-67,5 | 18,2-28,7 | 30,6-34,1 | 14,7-19,6 |
| Bild 0 mit: Nebel teilen | 5,8-15,1 | 0,1-0,2 | 5,1-6,3 | 0,1 |
| Bild 0 mit: Halme | 6,6-16,4 | 0,4 | 5,2-6,0 | 0,3-1,0 |
- Mit Echtzeit-Licht ~70-75 -> ~42-46 ms je Klick (ruhigerer Lauf zt2), ohne ~38-40 -> ~25-27 ms. Ab Basis von TEMPO (exe_rot1: ~310-350 bzw.
  ~180-200 ms) zusammen etwa ein Siebtel.
- Der gemeinsame Lauf kostet nach einer Aenderung einmal ~3-6 ms (er steht jetzt im ersten, der fragt - meist in den 2D-Ansichten).

### Offen (nicht gebaut)
- Pinsel-Stand im Kern (die Flaeche zaehlt beim sichern() ihren Pinsel mit): dann muesste auch der eine Lauf nicht mehr alle Flaechen lesen -
  beruehrt Undo (Rueckgaengigbar), nur Befund.
- 2D: Teil-Hochladen des Linienpuffers (DYNAMIC mit WRITE_DISCARD -> eigener Umbau).
- Im ersten Bild danach bleiben: Bewegtes (bewegungPflegen, 4-8 ms), Rest der Kamera-Szene (Auswahl, 4-9 ms), Effekte.
- autosprite-Fund (Abschnitt 7): nicht gebaut (Auftrag).
