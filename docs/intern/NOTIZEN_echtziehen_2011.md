# ECHTZIEHEN: Verschieben im Echtzeit-Licht, die Pfeile des Verschiebe-Griffs beim Kameradrehen

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_echtziehen.md` (20.11.2026), Worktree `Y:\p_ap7`, Zweig `p_echtziehen`, begonnen auf
karte1 bb8e2f256, umgesetzt auf karte1 c02f58ee7 (ECHTFX Teil 2). Werkzeuge `Y:\werkzeuge\echtziehen` (`UEBERGABE.md` dort; Laufordner
`laeufe\`, Programme `exe_*`). Ein Agent (Opus 5.5). Sicherungszweig `p_echtziehen_sicherung` (alle WIP-Staende).
Entscheidung von main (20.11.): Variante 2 (das Echtzeit-Licht bleibt waehrend des Ziehens an, neu gebaut wird nach dem Loslassen),
dazu Schritt 2 (der Schatten des Gezogenen laeuft mit), wenn er je Mausschritt hoechstens rund 10 ms kostet.

Meldung des Testers (rc613, 20.11.):
> sometimes when we are in real time, moving things in the editor is much slower idk if its possible to fix
> sometimes that 3 arrow moves to left and right for no reason when i move the camera

## Punkt B: die Pfeile springen beim Kameradrehen

### Ursache
- `src/karte/manipulator.cpp`, `pivotMassstab` (NRC `pivot_scale`, `libs/pivot.h:139-151`): S = Inverse(A * D) * A mit
  A = Object2Screen und D = Laengen der drei Achsen im Bild. Das ist genau D^-1, eine Diagonale. NRC rechnet es ueber
  `matrix4_full_inverse` (Kofaktoren in float, `libs/math/matrix.h:494-559`); in der w-Zeile von S bleibt Rauschen (in der Kamera
  um 1e-7 bei einer Diagonale um 1,5e-3, nachgerechnet mit `Y:\werkzeuge\echtziehen\py\pivot_sim.py`).
- `Pivot2World_worldSpace` (`libs/pivot.h:173-182`) = p2w * S * Perspektive: die Verschiebung von p2w (der Pivot in Welt-
  koordinaten) mischt das Rauschen der w-Zeile in die drei Achsen.
- NRC zeichnet den Griff mit der vollen 4x4-Matrix in OpenGL (`selection_mtor_translate.cpp:78-120`, `renderer.addRenderable(...,
  m_pivot.m_worldSpace)`); OpenGL teilt durch w, das Rauschen aendert dort nur die Laenge um Promille. Unser Port rechnet die Punkte
  des Griffs affin in Weltkoordinaten (`src/karte/bearbeitung.cpp`, `linieDazu`/`dreieckeDazu` mit `transformierterPunkt`, ohne w):
  jeder Pfeil bekommt Pivot * (w - 1) dazu. Weit weg vom Ursprung kippen die Pfeile um viele Grad, und weil das Rauschen mit jeder
  Kamerastellung anders ist, springen sie beim Drehen und Verschieben der Kamera hin und her.
- NRC kennt das Rauschen selbst: `selection_mtor_skew.cpp:120` ("no shaking in cam due to low precision"), dort wird die Matrix
  "affin gemacht, um die Genauigkeit zu erhoehen" (`:122-124`).
- Absicht von NRC: die Pfeile liegen auf den Weltachsen (keine Achse dreht sich zum Betrachter; `manipulator_show_axis` blendet nur
  eine Achse aus, die fast zum Betrachter zeigt). Das Springen ist ein Fehler unseres Ports, kein Verhalten von NRC.
- Behebung: `pivotMassstab` gibt D^-1 direkt - dieselbe Formel ohne den Umweg ueber die Inverse. Pivot2World_worldSpace ist damit
  affin (w-Zeile 0 0 0 1), Zeichnung und Treffertest stimmen ueberein (der Treffertest rechnete schon projektiv wie NRC). Dieselbe
  Rechnung nutzen der Dreh-, Skalier- und Verzerr-Griff, das Bildviereck und der Pivot des misc_model (`app_karte_cam.cpp`).
  Damit ist auch `manipulator_show_axis` richtig: NRC normiert dort die Spalte von m_worldSpace samt Rauschen - weit weg vom
  Ursprung konnte NRC eine Achse aus- oder einblenden, die nicht zum Betrachter zeigt (nicht uebernommen).

### Rot/Gruen
- Selbsttest `ke_echtziehen`, Teil Pfeile (`gui/selbsttest_echtziehen.inc`, `pfeile()`): misc_model bei (5000 -3000 200), Pinsel bei
  (-6000 7000 64), Werkzeug Translate; die Kamera kreist im Abstand 256 je Bild 3 Grad weiter (120 Bilder, Neigung -30 und -10). Je Bild
  die drei Pfeile aus `manipulatorZeichnung(3)`: Abweichung von der Weltachse (Grad) und Sprung der Pfeilenden gegen das vorige Bild
  (Bildpunkte, ohne die Bewegung der Mitte). Pruefung: jede Abweichung unter 0,1 Grad. Rot mit `BHED_EZ_VORHER=1` (dieselbe Rechnung wie
  bis ECHTZIEHEN, `karte::pivotMassstabWieNrc`), gruen ohne.

| Lauf | misc_model, Neigung -30 | misc_model, Neigung -10 | Pinsel, Neigung -30 |
|---|---|---|---|
| rot (r4_vorher) | 11,168 Grad, Sprung bis 19,4 px | 16,830 Grad, bis 23,2 px | 27,331 Grad, bis 25,7 px - FEHLER |
| gruen (g4) | 0,000 Grad, Sprung bis 2,7 px | 0,000 Grad, bis 2,5 px | 0,000 Grad, bis 2,7 px - OK |

  (2,5 bis 2,7 Bildpunkte sind die Drehung der Pfeile um 3 Grad selbst.) Bei Neigung -10 blendet NRCs `manipulator_show_axis` in 44 bzw.
  46 von 120 Bildern eine Achse aus, die fast zum Betrachter zeigt - wie NRC.
- ctest `karte_bearbeitung`, neuer Teil `pfeileFern` (`tests/kartebearbeitung.cpp`): rot 9,3707 Grad (und Pivot2World_worldSpace nicht
  affin), gruen 0,0122 Grad (Rundung der Weltkoordinaten in float); alle anderen Teile gruen.

## Punkt A: Verschieben im Echtzeit-Licht

### Wie gemessen wird
Selbsttest `ke_echtziehen` (Teile klein und gross): Ziehen in der XY-Ansicht wie mit einer Maus - gedrueckt auf dem Gezogenen, je zweites
Bild eine neue Stelle (4 Einheiten weiter, Raster 8; im Bild dazwischen steht die Maus), erst hin, dann zurueck zum Anfang, loslassen,
warten bis alle Wuerfel fertig sind. Je Bild: Bildabstand (Wanduhr), Kamera (Prozessor), Neubau der Kamera-Szene und ihre Teile, die
Teile von `echtLichtBildVorbereiten`, Budget und gerechnete Wuerfel, Neubauten der Schattengeometrie samt Teilen. Nach dem Loslassen das
Bild der Kamera gegen das vor dem Ziehen, Byte fuer Byte.
- klein: Raum 1024 x 1024 x 384 mit 16 Punktlichtern (light 300, jede Huelle deckt den Raum), acht Saeulen, misc_model, ein Licht
  zum Ziehen. Gezogen: eine Saeule (40 Stellen), das Licht, das misc_model.
- gross: `duel_mos_espa.map` (31 671 Pinsel, 6 820 Patches, 172 Lichter aus Shadern), dazu ein Licht und ein misc_model am ersten
  `info_player_deathmatch`; gezogen: der Pinsel dort (24 Stellen), das Licht, das misc_model; Uhren fest (Shader, Effekte, Bewegung).
- Je Ziehen auch die alten Rechnungen im selben Programm: "Uhr" (Budget nach der Uhr und Ziehen wie bis ECHTZIEHEN = rc613),
  "ECHTRUCKLER" (karte1 bis ECHTZIEHEN). `BHED_EZ_VORHER=1` macht alle Pruefungen mit den alten Rechnungen (rot).

### Befund (gemessen)
1. Der Verdacht des Auftrags stimmt: seit ECHTRUCKLER bekam im kleinen Raum jedes Bild ohne neue Stelle 1500 ms Budget
   (`alleWuerfelUngueltig`, ein Ziehschritt machte jeden Wuerfel ungueltig) - 10 von 79 Bildern des Ziehens, je alle 17 Wuerfel.
   rc613 (Uhr): 0.
2. Der eigentliche Grund fuer "much slower" (schon in rc613): in jedem Bild ohne neue Stelle baute das Echtzeit-Licht die Lichter der
   ganzen Karte (`weltAktualisieren`: Flaechenlichter und Himmel aus allen Pinselflaechen, auf duel_mos_espa rund 65 ms) und die ganze
   Schattengeometrie (`schattenGeoBauen`, 258 734 Dreiecke, rund 98 ms) neu und machte alle Wuerfel in der Huelle ungueltig. Dazu baute
   die Kamera ihre Szene mit Echtzeit-Licht rund 17 ms laenger (Nebel teilen ~13 ms, Bewegtes ~4 ms).
3. Was man waehrend des Ziehens sah: in jedem Bild mit neuer Geometrie setzte das Echtzeit-Licht aus (`app_karte_cam.cpp`, Bedingung
   `g_geo.gpuAktuell` aus Stufe 7 - damals wurden die Wuerfel aus g_geo gezeichnet; seit Stufe 9c hat die Schattengeometrie einen
   eigenen Puffer). Die Kamera wechselte beim Ziehen Bild fuer Bild zwischen Echtzeit-Licht und Editor-Schattierung.

### Behebung
- A1 (`gui/app_karte_echtlicht.cpp`, `alleWuerfelUngueltig`): das grosse Budget nur, wenn alle Wuerfel NEU sind - kein Platz traegt
  schon Schatten (`Wuerfel::inhalt`: neues Grafikgeraet, zurueck von den Schattenstrahlen, neu verteilt). Eine Aenderung der Karte, die
  jeden Wuerfel ungueltig macht, ist kein neuer Anfang (8 ms je Bild wie rc613).
- Ohne andere Bilder schneller (Gegenprobe `BHED_EZ_PROBE=1`, siehe unten): Shader-Antworten beim Sammeln der Lichter und der Nebel je
  Shader einmal (`weltAktualisieren`, `nebelListe`, `himmelPruefen` in `src/karte/echtlicht.cpp`); `skript()` ueber eine Hashtabelle mit
  dem zuletzt gefragten vorweg; die Eimer der Schattengeometrie ueber eine Hashtabelle, ausgegeben in der Reihenfolge von std::map; die
  Pruefung zur Leere (TESTER1811) ueber ein Raster der Pinselkaesten statt aller Kaesten je Himmelsseite.
- Variante 2 (Entscheidung main 20.11.): waehrend eines Ziehens (ein Befehl bleibt ueber Bilder offen, `undo.befehlOffen()`) bleibt das
  Echtzeit-Licht in jedem Bild an (auch im Bild mit neuer Geometrie), die Lichter aus der Geometrie und die Schattengeometrie bleiben auf
  dem Stand vor dem Ziehen; neu gebaut wird nach dem Loslassen. Lichter mit veraltetem Wuerfel zeigen ihren alten Schatten, statt zu
  fehlen (`echtLichtVeraltetZeigen`, Vorgabe an). Ein gezogenes Licht bekommt seinen Wuerfel sofort.
- Schritt 2 (main: "wenn hoechstens rund 10 ms je Mausschritt mehr"): der Schatten des Gezogenen laeuft mit - beim Beginn des Ziehens
  einmal die Schattengeometrie der Karte ohne das Gezogene, je neuer Stelle die des Gezogenen; ungueltig nur die Wuerfel, deren Huelle
  seine alte oder neue Lage trifft, gerechnet im Budget von 8 ms. Nach dem Loslassen werden diese Wuerfel mit der ganzen Karte neu
  gerechnet. Sonnenkarten und Schattenstrahlen bleiben bis zum Loslassen. (Messung und Entscheidung siehe unten.)

### Rot/Gruen (derselbe Pruefschritt; rot mit `BHED_EZ_VORHER=1` = die Rechnungen bis ECHTZIEHEN im selben Programm)
| Pruefung (ke_echtziehen) | rot | gruen |
|---|---|---|
| klein Saeule: kein Bild des Ziehens bekommt 1500 ms | 10 Bilder mit 1500 ms (je alle 17 Wuerfel) - FEHLER | 0 - OK |
| klein Saeule/Licht/misc_model, gross Pinsel/Licht/misc_model: Echtzeit-Licht in jedem Bild, kein Neubau waehrend des Ziehens, kein Licht fehlt | klein 36 von 79 Bildern ohne Echtzeit-Licht, 36 Neubauten; gross 20 von 47, 20 Neubauten - 6 FEHLER | 0, 0, 0 - OK |
| nach dem Loslassen dasselbe Bild wie vor dem Ziehen (je Ziehen) | gleich | gleich (0 Bildpunkte anders) |
| Pfeile (Punkt B) | FEHLER | OK |

Gesamt: rot 13 OK, 8 FEHLER; gruen 21 OK, 0 FEHLER (Laeufe `g8_vorher_ke_echtziehen`, `g8_ke_echtziehen`).

Gegenproben der schnelleren Wege (`BHED_EZ_PROBE=1`, Lauf `g8_probe_ke_echtziehen`): je Himmelsseite das Raster gegen alle Kaesten, je
Flaeche die gemerkte Shader-Antwort gegen die neu gefragte: 11 456 361 verglichen, 0 Abweichungen (22 OK, 0 FEHLER). Die Pruefsummen
der Schattengeometrie und der Lichter je Neubau sind zwischen den Regeln (Uhr, ECHTRUCKLER, jetzt) gleich. Die Eimer werden in der
Reihenfolge von std::map ausgegeben (Sortierung mit demselben Vergleich, Schluessel eindeutig); `himmelPruefen` fragt je Shader einmal -
ohne Sonne und Himmelslicht entsteht bei keinem Aufruf ein Licht, mit wurde der Shader schon bisher nur einmal genommen.

### Messung (Wanduhr je Mausschritt = zwei Bilder: eine neue Stelle, ein Bild Ruhe; D3D12, Kamera in Fenstergroesse)
Vorher = Programm mit den Rechnungen von karte1 bb8e2f256 (Lauf `g4_ke_echtziehen`, Arten "Uhr" = rc613 und "ECHTRUCKLER" = karte1);
nachher = Endstand (Lauf `g8_ke_echtziehen`). Der Rechner wurde dabei vom Nutzer benutzt; Einzelmessungen, die Unterschiede liegen
weit ueber der Streuung zwischen den Laeufen (r4/g4/g7/g8: je Art etwa +-10 %).

| Ziehen | rc613 (g4 Uhr) | karte1 (g4 ECHTRUCKLER) | nachher (g8) | ohne Echtzeit-Licht (g8) |
|---|---|---|---|---|
| gross, Pinsel | 348,2 ms | 343,4 ms | **171,8 ms** | 104,4 ms |
| gross, Licht | - | 339,6 ms (g4, Regel jetzt) | **175,3 ms** | - |
| gross, misc_model | - | 333,5 ms (g4, Regel jetzt) | **173,5 ms** | - |
| klein, Saeule | 10,7 ms | 9,7 ms | 12,2 ms (davon Mitlaufen ~3 ms) | 8,3 ms |

Teile eines Bilds mit neuer Stelle auf der grossen Karte (g8, gezogener Pinsel): Szene der Kamera 111-118 ms (davon Geometrie 89-94,
Nebel teilen 17-19, Bewegtes 2-3), Halme 22-25 ms, Echtzeit-Licht 3,3 ms (Wuerfel des Gezogenen 2,7-2,9 ms), Effekte 4-6 ms; das Bild
ohne neue Stelle 26 ms. Vorher kam in jedem Bild ohne neue Stelle der Neubau dazu (g4: Lichter der Karte 63-73 ms, Schattengeometrie
95-100 ms; mit den Wegen ohne Bildaenderung allein (g5): 17-20 ms und ~45 ms).

Schritt 2 (Mitlaufen) je Mausschritt (gleiche Laeufe mit und ohne): gross +3,7 ms (g7) bzw. im Rauschen (g8), klein +3 ms; dazu einmal
beim Beginn des Ziehens die Schattengeometrie ohne das Gezogene (gross ~50-60 ms). Eingebaut (main: "hoechstens rund 10 ms je
Mausschritt mehr").

### Bilder (Kamera 1920 x 1080, Lauf `g8_ke_echtziehen/fotos`)
- `ez_klein_rc613_vorher/mitte/nachher.png` - wie rc613: mitten im Ziehen (ein Bild mit neuer Stelle) ohne Echtzeit-Licht.
- `ez_klein_jetzt_vorher/mitte/nachher.png` - jetzt: mitten im Ziehen mit Echtzeit-Licht; am alten Ort der Saeule noch der alte
  Schatten der Lichter, deren Wuerfel nachkommen; nach dem Loslassen dasselbe Bild wie vorher.
- `ez_gross_rc613_*`, `ez_gross_jetzt_*` - dasselbe auf duel_mos_espa.

### Was auffiel (nicht gebaut)
- Auf der grossen Karte kosten in jedem Bild mit neuer Geometrie noch die Halme (`echtGrasZeichnen`/`grasFlaechenSammeln`, ~22-25 ms) und
  das Teilen an den Nebeln (`nebelTeilerFuer` -> `echtNebelSammeln` ueber alle Pinsel, ~17-19 ms) - beide nur mit Echtzeit-Licht; dazu
  der Neubau der Kamera-Szene selbst (~90 ms, auch ohne Echtzeit-Licht; OBJBRUSH mass 248 ms bei 47 652 Pinseln). Kandidaten fuer einen
  eigenen Auftrag (nur das Geaenderte neu).
- Ausserhalb eines Ziehens setzt das Echtzeit-Licht im Bild mit neuer Geometrie weiter ein Bild lang aus (Bedingung `g_geo.gpuAktuell`
  aus Stufe 7, seit Stufe 9c ueberholt); nicht geaendert, weil ausserhalb des Auftrags.
- NRC `manipulator_show_axis` normiert die Spalte von m_worldSpace samt Rauschen (Punkt B) - mit der genauen Diagonale richtig.

## Gegenprobe (Endstand auf c02f58ee7, Programm `exe_g8`, Laeufe `g8_*`)
- Direct3D 12: ke_echtziehen 21 OK / 0 FEHLER (mit `BHED_EZ_PROBE=1` 22 OK), ke_licht 159 OK, ke_karte 347 OK (1 uebersprungen: Daten
  fehlen), ke_tester1811 71 OK, ke_grund 760 OK, ke_befehle 1667 OK, ke_stufe8 46 OK, ke_bau 622 OK - je 0 FEHLER.
- Direct3D 11: ke_echtziehen 20 OK, ke_licht 158 OK - je 0 FEHLER (je eine Pruefzeile weniger: die Zusammenfassung des D3D12-Abgebers).
- ctest kartebearbeitung (`build/bin/Release/kartebearbeitung.exe`): 0 Fehlschlaege. Lints (`hauptchat_lints.py`): 0 von 33 rot.
- `tools/test_betroffen.py c02f58ee7`: ALLES (wegen `gui/selbsttest.cpp`: nur Einbinden und Auswahl der Gruppe fuer den Modus
  karteneditor), sonst karteneditor. Den vollen ctest faehrt der Hauptchat.

## Gemeinsame Dateien, Handbuch, Texte
- Geaendert: `gui/app_karte_echtlicht.cpp`, `gui/app_karte_cam.cpp`, `gui/karte_echtlicht.h`, `gui/karteneditor.h`, `gui/selbsttest.cpp`
  (Einbinden, Auswahl der Gruppe), `include/bhed/karte/echtlicht.h`, `src/karte/echtlicht.cpp`, `include/bhed/karte/manipulator.h`,
  `src/karte/manipulator.cpp`, `tests/kartebearbeitung.cpp`, `tools/testrunde.py` (Lauf ke_echtziehen), `tools/test_betroffen.py`.
- Neu: `gui/selbsttest_echtziehen.inc`, `tools/handbuch/inhalt_echtziehen.py`.
- Handbuch: ein Schritt auf "Map editor: speed and real-time light" (`tools/handbuch/inhalt_karte7.py`, es/cs ueber
  `inhalt_echtziehen.py`, eingebunden am Ende von `inhalt_es.py`/`inhalt_cs.py`). Keine neuen Programmtexte, keine Handbuchbilder.
  Bilder, die sich aendern koennen: die mit dem Verschiebe-Griff in der Kamera weit weg vom Ursprung (die Pfeile liegen jetzt auf den
  Achsen); `handbuch_bildlicht` beim Bildlauf von 1920 zeigt es.

## Changelog

### English
- Map editor, real-time light: moving things with the mouse is much faster on large maps (on duel_mos_espa about half the time per mouse step). While you drag, the real-time light now stays on in every frame instead of flickering to the editor shading; the shadow of the dragged part follows step by step, and after you release the mouse button the picture is exactly the same as before.
- Map editor: the three arrows of the translate handle no longer jump left and right when the camera moves; far from the map origin they could tilt by many degrees.

### Deutsch
- Karten-Editor, Echtzeit-Licht: Dinge mit der Maus verschieben geht auf großen Karten viel schneller (auf duel_mos_espa etwa die halbe Zeit je Mausschritt). Während des Ziehens bleibt das Echtzeit-Licht jetzt in jedem Bild an, statt zur Editor-Schattierung zu flackern; der Schatten des gezogenen Teils folgt nach und nach, und nach dem Loslassen ist das Bild genau dasselbe wie vorher.
- Karten-Editor: Die drei Pfeile des Verschiebe-Griffs springen beim Bewegen der Kamera nicht mehr nach links und rechts; weit weg vom Ursprung der Karte konnten sie um viele Grad kippen.

### 中文
- 地图编辑器,实时光照:在大地图上用鼠标移动物体快了很多(在 duel_mos_espa 上每一步鼠标移动约为原来的一半时间)。拖动时实时光照现在在每一帧都保持开启,不再闪回编辑器着色;被拖动部分的阴影会逐步跟上,松开鼠标键后画面与之前完全相同。
- 地图编辑器:移动手柄的三个箭头在移动摄像机时不再左右跳动;远离地图原点时它们以前可能倾斜很多度。

### 日本語
- マップエディター、リアルタイムライト:大きなマップでマウスで物を動かすのがずっと速くなりました(duel_mos_espa ではマウス 1 ステップあたり約半分の時間)。ドラッグ中もリアルタイムライトはすべてのフレームで有効のままになり、エディターのシェーディングにちらつくことはなくなりました。ドラッグしている部分の影は少しずつ追従し、マウスボタンを離すと画面は以前とまったく同じになります。
- マップエディター:移動ハンドルの 3 本の矢印が、カメラを動かしたときに左右に跳ねなくなりました。マップの原点から遠い場所では、以前は大きく傾くことがありました。

### Español
- Editor de mapas, luz en tiempo real: mover cosas con el ratón es mucho más rápido en mapas grandes (en duel_mos_espa, aproximadamente la mitad del tiempo por paso del ratón). Mientras arrastras, la luz en tiempo real ahora sigue activa en cada fotograma en lugar de parpadear hacia el sombreado del editor; la sombra de la parte arrastrada la sigue poco a poco y, al soltar el botón del ratón, la imagen es exactamente la misma que antes.
- Editor de mapas: las tres flechas del manipulador de traslación ya no saltan a izquierda y derecha al mover la cámara; lejos del origen del mapa podían inclinarse muchos grados.

### Čeština
- Editor map, světlo v reálném čase: přesouvání věcí myší je na velkých mapách mnohem rychlejší (na duel_mos_espa zhruba poloviční čas na jeden krok myši). Během tažení teď světlo v reálném čase zůstává zapnuté v každém snímku, místo aby problikávalo stínováním editoru; stín taženého dílu postupně následuje a po puštění tlačítka myši je obraz přesně stejný jako předtím.
- Editor map: tři šipky úchytu pro posun už při pohybu kamery neskáčou doleva a doprava; daleko od počátku mapy se dříve mohly naklonit o mnoho stupňů.
