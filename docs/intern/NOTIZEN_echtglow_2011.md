# ECHTGLOW: Modell-Shader im Echtzeit-Licht wie im Spiel (leuchtende Kristalle)

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_echtglow.md` (20.11.2026), Worktree `Y:\p_ap8`, Zweig `p_echtglow` auf karte1 36b204159
(ECHTZIEHEN). Werkzeuge `Y:\werkzeuge\echtglow` (`UEBERGABE.md`, Laufordner `laeufe\`, Programme `exe_*`, Skripte `py\`). Ein Agent
(Opus 5.5).

Meldung des Testers (rc613, 20.11.):
> model shader need update too, cause ingame my crystals are glowing but in real time it do not show

Sein Bild (`Y:\werkzeuge\tester2011\kristalle_programm.png`): misc_model-Kristalle im Nebel, dunkelblau mit ihrem Bild, ohne Leuchten.
Modell und Shader haben wir nicht.

## Nachgestellt ohne die Dateien des Testers

- Spieldaten nur gelesen (`py/glowsuche.py`, `py/glowformen.py`, `py/md3shader.py`, zipfile im Speicher): in JKA base 217 leuchtende
  Modell-Shader, ihre Stufenformen in `formen_base.txt`. Kristalle z. B. models/map_objects/rift/crystal_floor
  ({ $lightmap } { Bild GL_DST_COLOR GL_ZERO } { _glow GL_ONE GL_ONE glow }), textures/rift/env_crystal_blue (mp/crystal_blue.md3:
  eine Stufe GL_ONE GL_ONE glow tcGen environment), models/map_objects/imp_mine/crystal_slag (lightingDiffuse, glow mit rgbGen wave).
- Testgruppe `echtglow` (`gui/selbsttest_echtglow.inc`, Lauf `ke_echtglow`, eigene Daten im pk3 des Laufs, keine Spieldaten): ein
  Kristall als .md3 je Form (acht Formen der Spieldaten, Liste im Kopf der Datei), jeder Shader heisst wie sein Grundbild (wie
  models/map_objects/rift/crystal_floor mit crystal_floor.tga), als misc_model in einem dunklen Raum; der Ordner des Tests liegt im
  Spiel wie das Paket eines Mappers (eingerichteter Spielordner). Echtzeit-Licht gegen "Built map as in the game" (Spielbild, der
  Zeichner der Vorschau) an derselben Kamera: je Kristall Koerper, Schein daneben und leuchtende Bildpunkte. Teile `kristalle`,
  `nebel` (Nebelpinsel textures/fogs/hoth ueber den ganzen Raum wie im Bild des Testers), `md` (beides unter Movie Duels), `zeit`
  (480 Kristalle und 60 dichte Kugeln: Bildzeit, Gegenprobe der Kamera-Szene). BHED_EG_VORHER=1 zeichnet im selben Programm wie bis
  ECHTGLOW (Rot im selben Pruefschritt).

## Ursache 1 (die des Testers unter OpenJK): Shader-Dateien, die bhed_q3map2 nicht liest

- Jedi Academy bringt eine lose `base/shaders/shaderlist.txt` mit (40 Dateien). Gibt es sie, liest q3map2 nur die dort genannten
  .shader-Dateien (LoadShaderInfo, q3map2/shaders.cpp:1806-1856 NetRadiant-Custom; `src/karte/q3map2shader.cpp`), das Inventar des
  Editors ebenso. Das Spiel liest jede `shaders/*.shader` (ScanAndLoadShaderFiles, OpenJK code/rd-vanilla/tr_shader.cpp:3760-3770
  `ri.FS_ListFiles( "shaders", ".shader", ... )`, MD9 code/rd-vanilla/tr_shader.cpp:3715-3727) - die Shader-Datei eines eigenen
  Pakets also immer, q3map2 nicht.
- Seit REST8 nimmt das Echtzeit-Licht die Stufen aus dem Eintrag, den bhed_q3map2 nimmt (`echtShaderInfo`, `skript()` in
  `gui/app_karte_echtlicht.cpp`). Kennt q3map2 den Shader nicht, hatte das Echtzeit-Licht keine Stufen: kein Leuchten, keine weiteren
  Stufen; heisst der Shader wie sein Bild, zeigt der Editor die Kristalle mit diesem Bild (das Bild des Testers), sonst "SHADER NOT
  FOUND". q3map2 baut die Flaeche wie eine Textur ohne Skript (mit Lightmap), das Spiel zeichnet sie mit den Stufen seines Eintrags.
- Behebung: `spielEintragOhneQ3map2` - kennt q3map2 einen Shader nicht, das Spiel aber schon (`Spielkontext::spielShader`), nehmen
  `echtShaderInfo` und die Zeichenfelder von `spielDarstellung` (erste Stufe: blendFunc, alphaFunc, Bild; Himmel, Portal; cull) den
  Eintrag des Spiels. Was der Bau aus dem Skript liest (Flaechenlicht, Sonne, nodraw, Ecklicht, Nebelflaeche), bleibt bei q3map2.
  Doppelte Namen, die q3map2 kennt, bleiben wie REST8 entschieden.

## Ursache 2: Stufenformen, die das Echtzeit-Licht wegliess oder anders zeichnete (OpenJK und Movie Duels)

`stufeDarstellbar` (`gui/app_karte_echtlicht.cpp`) liess jede Stufe weg, deren Farbe am Ort haengt, und mit ihr ihr glow: rgbGen
vertex / exactVertex (ausser in Shadern mit gemischter erster Stufe, TESTER1811 - z. B. models/map_objects/factory/s_light_bulbs:
Leuchten mit rgbGen vertex, gar kein Leuchten), rgbGen lightingDiffuse / lightingDiffuseEntity / entity und alphaGen
lightingSpecular. Die Grundstufe eines Shaders ohne Lightmap bekam immer das Licht je Bildpunkt wie eine Lightmap.

Das Spiel (ComputeColors, OpenJK code/rd-vanilla/tr_shade.cpp:1369-1600, MD9 gleich) zeichnet die eingebackene Welt (Pinsel, Patches,
misc_model) mit backEnd.currentEntity = &tr.worldEntity (tr_backend.cpp:671/:799 OpenJK), dessen Licht und shaderRGBA null sind:
- rgbGen identity / identityLighting / keins: voll hell (ParseStage tr_shader.cpp:1748-1756), const und wave ihre Farbe - ohne Licht.
- rgbGen vertex / exactVertex: die Eckfarbe aus q3map2 (das Licht an der Ecke) - im Echtzeit-Licht das Licht je Bildpunkt.
- rgbGen lightingDiffuse auf der Welt: schwarz, Alpha 0 (RB_CalcDiffuseColor tr_shade_calc.cpp:1106ff, alphaGen identity wird
  AGEN_SKIP tr_shader.cpp:1770-1776); lightingDiffuseEntity und entity: schwarz, Alpha 1 (tr_shade.cpp:1438-1475, :1529-1537). So
  zeichnen Spielbild und Vorschau seit REST6 (`gpustate.h` weltDiffus). Eine Entity des Spiels (misc_model_static, Brush-Entities)
  bekommt bei lightingDiffuse das Licht ihres Orts - im Echtzeit-Licht das Licht je Bildpunkt; rgbGen entity und alphaGen
  lightingSpecular an Entities (shaderRGBA, lightDir) kennt der Editor nicht, sie bleiben dort weg wie bisher.
- alphaGen lightingSpecular auf der Welt: RB_CalcSpecularAlpha (tr_shade_calc.cpp:1044-1099 OpenJK, MD9 :993-1043) mit dem festen
  lightOrigin (-960 1980 96), Q_rsqrt, hoch 4, als Byte.
- Im Gluehdurchgang laeuft RB_StageIteratorGeneric ganz (g_bRenderGlowingObjects laesst nur Stufen ohne glow weg, tr_shade.cpp:
  1876-1880): dieselben Farben, adjustColorsForFog, im globalen Nebel mit r_drawfog 2 der GL-Nebel schwarz bzw. nach
  mGLFogColorOverride (:1852-1856), danach RB_FogPass mit der Nebelfarbe (:2142-2147). Das Echtzeit-Licht zeichnete die Leuchtstufen
  ohne Nebel.

Behebung: `stufenFarbe` (Fest, Licht, Null, Weg) je Stufe nach Welt/Entity; die Kamera legt Flaechen von Entities, die das Spiel zur
Laufzeit zeichnet, bei solchen Shadern in eigene Stapel (`KameraStapel::laufzeit`, `shaderWeltEigen`, `src/karte/kameraszene.cpp`);
die erste Stufe ohne Lightmap mit ihrer Farbquelle (`SpielDarstellung::erste`; ohne Licht folgt RB_FogPass als eigener Durchgang);
alphaGen lightingSpecular im Zeichner (`glanzAlpha` in vs3/vs4, `Zustand3::glanz`, `gui/karte_gpu_win32.cpp`); der Gluehdurchgang
mit Farbquelle, Nebel der Flaeche, adjustColorsForFog, GL-Nebel (`stufenNebel`) und RB_FogPass; eine weitere Stufe mit Licht je
Bildpunkt bekommt den Nebel der Pinsel erst im Nebeldurchgang und im globalen Nebel die Farbe nach mGLFogColorOverride (ps4). Stufen
mit Farbe 0, die mit GL_ONE mischen und keine Tiefe schreiben, aendern das Bild nicht und bleiben weg.

## Ursache 3: das Gluehen ohne r_DynamicGlow

RB_DrawSurfs zeichnet den Gluehdurchgang nur mit r_DynamicGlow (tr_backend.cpp:1335 OpenJK); die Vorgabe ist unter OpenJK 0
(tr_init.cpp:1525), unter Movie Duels 1 (MD9 tr_init.cpp:1706). Spielbild und Vorschau folgen dem (`g_app->showGlow`, Vorgabe des
Regelwerks, Schalter **Glow** im Mission-Tab), das Echtzeit-Licht legte den Schein seit rc610 R3 immer darueber. Jetzt wie das
Spielbild. Unter OpenJK zeigt das Echtzeit-Licht damit ab Werk keinen weichen Schein mehr (die Leuchtstufen selbst schon).
Nachtrag (Hauptchat): derselbe Schalter steht jetzt auch im Karten-Editor - **View > Glow** und im Rechtsklick-Menue des
Echtzeit-Lichts neben Show motion und Show weather (`echtAnsichtSchalter`, `gui/app_karte_bau.cpp`), mit den Texten der Vorschau
(MapGlow, MapGlowHint: r_DynamicGlow, Vorgabe Movie Duels an, OpenJK und Jedi Outcast aus), in der Suche des Helfers als Ort
KeLView > MapGlow (`src/hilfe.cpp`). Kein zweiter Wert: g_app->showGlow wie im Mission-Tab, nicht gespeichert (wie dort).

## Ein Fehler des Massstabs (nicht behoben, nur gemessen)

Das Spielbild rechnet alphaGen lightingSpecular der Welt nicht (`src/gpushader.cpp`, `(void)kSpecular`: das Alpha bleibt 1, die ganze
Umgebung kommt dazu). Im Test ist das Glanzlicht deshalb gegen RB_CalcSpecularAlpha selbst geprueft: an den Ecken der drei sichtbaren
Seiten 5, 30 und 0 von 255 (nachgerechnet mit Q_rsqrt wie im Spiel), im Mittel des Koerpers rund 2 bis 4 Stufen Rot mehr als ohne
die Stufe; das Spielbild zeigt rund 46 Stufen mehr. Behebung gehoert zur Vorschau (nicht dieser Auftrag).

## Rot/Gruen (dieselben Pruefschritte)

Selbsttest `ke_echtglow` (Programm `exe_gruen4` = cdbc88559, Direct3D 12). Gruen ohne Schalter, Rot mit BHED_EG_VORHER=1 im selben
Programm (dieselben Pruefschritte). Werte: groesste Abweichung je Farbe Echtzeit-Licht gegen gebaute Karte (Koerper, Schein) und
leuchtende Bildpunkte Echtzeit/gebaut; Grenze je Farbe 15 % bzw. mindestens 12 Stufen (Koerper), 25 % bzw. 8 (Schein), Bildpunkte bis
auf ein Viertel (wie R3 Glow).

| Teil | gruen | rot (BHED_EG_VORHER=1) |
|---|---|---|
| OpenJK kristalle + nebel (`g4_`, `g4v_`) | 18 OK 0 FEHLER | 4 OK 14 FEHLER |
| Movie Duels kristalle + nebel (`g4md_`, `g4mdv_`) | 18 OK 0 FEHLER | 9 OK 9 FEHLER |

- OpenJK (q3map2 kennt 0 der 8 Kristall-Shader, das Spiel 8; "q3map2 liest shaderlist.txt"): rot Gluehaufrufe 0, weitere Stufen 0,
  Koerper 39 bis 229 Stufen daneben (lm 223,8, diffus 217,2, env 198,4, ecke 39,0, ldglow 123,5), 0 leuchtende Bildpunkte gegen
  10 566 bis 13 243 - die Kristalle blau mit ihrem Bild, ohne Leuchten wie im Bild des Testers (`fotos/kamera_openjk_*_vorher.png`).
  Gruen: Koerper hoechstens 0,1, Schein hoechstens 0,4, Bildpunkte bis auf 1 %. Im Nebel (textures/fogs/hoth) rot 15,9 bis 116,8,
  gruen hoechstens 0,6.
- Movie Duels (q3map2 kennt alle 8): rot ecke 75,0 (Leuchten mit rgbGen vertex fehlte), ldglow 77,4 (lightingDiffuse auf der Welt
  voll hell statt schwarz), glanz ohne Glanzlicht; im Nebel lm 53,2, diffus 47,1, ecke 88,9, ldglow 64,3 (Gluehen ohne Nebel).
  Gruen: hoechstens 0,4.
- glanz (alphaGen lightingSpecular) gegen RB_CalcSpecularAlpha: gruen Rot 4,0 (OpenJK) bzw. 3,1 (MD) Stufen ueber diffus, rot 0,0.
- Erster Rot-Lauf mit dem alten Programm (`exe_rot` = 966dce919, `r1_kn_`): alle 8 Formen FEHLER, Gluehaufrufe 0, weitere Stufen 0,
  die Kristalle "SHADER NOT FOUND" (die Testshader hiessen damals noch nicht wie ihr Bild); Teil nebel abgebrochen (eigener
  Nebel-Shader, den q3map2 unter OpenJK nicht kennt - daher jetzt textures/fogs/hoth).

## Tempo

Teil `zeit` (480 Kristalle aller acht Formen und 60 Kugeln mit je 4000 Dreiecken, 746 136 Ecken; Echtzeit-Licht unter OpenJK, 240
Bilder mit drehender Kamera, 1920 x 1080). Gemessen am 20.11. ~18:50 mit `exe_gruen3` (561cab864, Zeichnen gleich dem Endstand),
im Wechsel A B A B (A = BHED_EG_VORHER=1, B = jetzt; einziger Agent, der Nutzer arbeitete am Rechner - deshalb im Wechsel):

| Lauf | Bild Mittel | Bild p99 | Kamera (Prozessor) Mittel | p99 |
|---|---|---|---|---|
| A1 vorher | 4,37 ms | 8,37 ms | 0,15 ms | 0,26 ms |
| B1 jetzt | 4,39 ms | 11,14 ms | 0,25 ms | 0,66 ms |
| A2 vorher | 4,20 ms | 8,50 ms | 0,15 ms | 0,23 ms |
| B2 jetzt | 4,34 ms | 11,28 ms | 0,21 ms | 0,49 ms |

- Das Neue kostet im Mittel rund 0,1 ms je Bild (Prozessor +0,08 ms): vorher zeichnete das Echtzeit-Licht unter OpenJK von diesen
  Shadern gar keine weiteren Stufen (0), jetzt 8 Stufen mehr ueber alle Kristalle und Kugeln - das ist die Arbeit, die das Spiel
  auch macht. p99 +2,8 ms (Grafikkarte: die Leuchtstufen ueber 240 000 Dreiecke der Kugeln).
- Herausgenommen bei gleichem Bild: (1) die Kamera-Szene rechnet die Ecken einer Modellflaeche einmal statt je Dreieck neu (und ohne
  std::vector je Dreieck): je Ecke 40,8 / 44,5 / 40,9 / 39,3 ms gegen je Dreieck 49,1 / 54,7 / 50,8 / 50,6 ms (bestes von 5), also
  rund 20 % weniger bei jedem Neubau mit vielen Modellen; Gegenprobe 9 Stapel, 746 136 Ecken, 746 064 Kanten Bit fuer Bit gleich (in
  allen vier Laeufen 0 Abweichungen). (2) Stufen mit Farbe 0 (lightingDiffuse auf der Welt), die mit GL_ONE mischen und keine Tiefe
  schreiben, zeichnen nicht (im Hauptbild und im Gluehen). (3) Eine Grundstufe ohne Licht (identity, const, wave, lightingDiffuse auf
  der Welt) zeichnet ohne die Lichtschleifen des Echtzeit-Licht-Shaders.
- Gemessen, nicht nur geschlossen: die Zeilen oben (`zeit_z1.txt`, Laeufe `laeufe/z1{a,b}{1,2}_ke_echtglow`). Geschlossen: dass (2)
  und (3) dasselbe Bild geben (GL_ONE mit Farbe 0 aendert kein Ziel; die Gruen-Laeufe vergleichen gegen das Spielbild).

## Gegenprobe

Programm `exe_gruen4` (cdbc88559 - Code und Test wie der Endstand; danach nur zwei Kommentare in `gui/karte_echtlicht.h` und
diese Notizen), nacheinander ueber den Platz jk (`gegenprobe.sh`, Laeufe `laeufe/q*`):

| Lauf | Schnittstelle | Ergebnis |
|---|---|---|
| ke_licht | Direct3D 12 | 159 OK 0 FEHLER |
| ke_karte | Direct3D 12 | 347 OK 0 FEHLER |
| ke_tester1811 | Direct3D 12 | 71 OK 0 FEHLER |
| nebel2 (BHED_KARTE_NUR=nebel2) | Direct3D 12 | 55 OK 0 FEHLER |
| ke_echtglow (kristalle, nebel, md) | Direct3D 11 | 33 OK 0 FEHLER |
| ke_licht | Direct3D 11 | 158 OK 0 FEHLER |
| ke_karte | Direct3D 11 | 331 OK 0 FEHLER |

ke_echtglow unter Direct3D 12 siehe Rot/Gruen (g4_, g4md_). Lints (`hauptchat_lints.py Y:\p_ap8 echtglow`): 0 von 33 rot.
`tools/test_betroffen.py 36b204159`: ALLES (gui/selbsttest.cpp) - den vollen ctest faehrt der Hauptchat; ctest karte_kamera (die
Kamera-Szene, Bau des Endstands): 1 von 1 bestanden. Handbuchbilder: keins neu aufgenommen; betroffen sein koennen Bilder mit Echtzeit-Licht unter OpenJK
(ohne weichen Schein, siehe Ursache 3) und mit Shadern, die q3map2 nicht liest - die Gruppen der Gegenprobe (Bildvergleiche von R3,
RD, stufe9c/9d) blieben gruen.

## Nicht gebaut, aufgefallen

- Ein misc_model mit `target`/`_target` backt q3map2 in eine Brush-Entity (AddTriangleModels) - das Spiel zeichnet es dann als
  Entity; die Kamera haelt es weiter fuer Welt (lightingDiffuse schwarz statt beleuchtet). Selten.
- ps4Durch (weitere Stufen ohne Licht, NEBEL3 Punkt 4) legt den GL-Nebel im globalen Nebel ueber jeden Bildpunkt, auch in einem
  anderen Nebelpinsel (das Spiel nur fuer tess.fogNum == globalFog). Unveraendert, auch fuer die neue Grundstufe ohne Licht.
- Das Spielbild rechnet alphaGen lightingSpecular der Welt nicht (siehe oben).

## Changelog (6 Sprachen)

- en: Map editor, real-time light: models glow as in the game - shaders from your own .shader files that q3map2 does not read
  (shaderlist.txt, as in Jedi Academy's base) are drawn with all their stages, stages with rgbGen vertex, lightingDiffuse or alphaGen
  lightingSpecular as in the game, glow in fog as in the game; the soft glow follows r_DynamicGlow of the rule set like "Built map as
  in the game". The camera builds scenes with many models faster.
- de: Karten-Editor, Echtzeit-Licht: Modelle leuchten wie im Spiel - Shader aus eigenen .shader-Dateien, die q3map2 nicht liest
  (shaderlist.txt, wie in base von Jedi Academy), zeichnet es mit allen Stufen, Stufen mit rgbGen vertex, lightingDiffuse oder
  alphaGen lightingSpecular wie im Spiel, Leuchten im Nebel wie im Spiel; der weiche Schein folgt r_DynamicGlow des Regelwerks wie
  "Gebaute Karte wie im Spiel". Die Kamera baut Szenen mit vielen Modellen schneller.
- zh: 地图编辑器实时光照:模型像游戏中一样发光——q3map2 不读取的自定义 .shader 文件(shaderlist.txt,如 Jedi Academy 的 base)中的着色器以全部阶段
  绘制,带 rgbGen vertex、lightingDiffuse 或 alphaGen lightingSpecular 的阶段与游戏一致,雾中的发光也与游戏一致;柔和光晕像"按游戏方式显示构建的地图"
  一样遵循规则集的 r_DynamicGlow。相机构建含大量模型的场景更快。
- ja: マップエディターのリアルタイムライト: モデルがゲームと同じように光ります。q3map2 が読まない独自の .shader ファイル(shaderlist.txt、Jedi
  Academy の base など)のシェーダーも全ステージで描き、rgbGen vertex、lightingDiffuse、alphaGen lightingSpecular のステージ、霧の中のグローも
  ゲームどおりです。柔らかな光は「ゲームどおりのビルド済みマップ」と同じくルールセットの r_DynamicGlow に従います。モデルの多いシーンをカメラがより速く
  組み立てます。
- es: Editor de mapas, luz en tiempo real: los modelos brillan como en el juego: los shaders de archivos .shader propios que q3map2 no
  lee (shaderlist.txt, como en la base de Jedi Academy) se dibujan con todas sus etapas, las etapas con rgbGen vertex, lightingDiffuse
  o alphaGen lightingSpecular como en el juego y el brillo en la niebla como en el juego; el resplandor suave sigue r_DynamicGlow del
  conjunto de reglas como "Mapa compilado como en el juego". La cámara monta más rápido las escenas con muchos modelos.
- cs: Editor map, světlo v reálném čase: modely září jako ve hře - shadery z vlastních souborů .shader, které q3map2 nečte
  (shaderlist.txt, jako v base hry Jedi Academy), se kreslí se všemi fázemi, fáze s rgbGen vertex, lightingDiffuse nebo alphaGen
  lightingSpecular a záře v mlze jako ve hře; měkká záře se řídí r_DynamicGlow sady pravidel jako "Sestavená mapa jako ve hře".
  Kamera sestavuje scény s mnoha modely rychleji.
