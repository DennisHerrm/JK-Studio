# WETTER615: das Wetter folgt der offenen Karte (Testermeldung zu rc614)

Auftrag des Hauptchats vom 01.12.2026 (Agent WETTER, Worktree `Y:\p_ap7`, Zweig `p_wetter`, Basis karte1 2ceb86927, umgesetzt auf
97f690bd1). Werkzeuge und Laufprotokolle: `Y:\werkzeuge\wetter615`. Meldung eines Testers zu rc614 (wortwoertlich):

> when a map opens a weather in the next update the program do not update the weather

rc614 brachte das Wetter der offenen Karte in die Echtzeit-Ansicht des Karten-Editors (TESTER1811 Punkt 2,
`docs/intern/NOTIZEN_tester1811_1811.md` Abschnitt 4). Die Meldung ist mehrdeutig; geprueft wurden alle Lesarten am laufenden Programm
(Selbsttest `ke_tester1811`, neue Teile `wetterfolgt` und `wettermd`, gui/selbsttest_tester1811.inc).

## Lesarten und Befund

| # | Lesart | Befund vorher (rc614-Stand) |
|---|---|---|
| 1 | Das Wetter bewegt sich ohne Maus und Tastatur weiter | **falsch**: nach einer Sekunde ohne Eingabe ruht die Hauptschleife (vier Bilder je Sekunde, `darfRuhen`); die Kamera zeichnete das Wetter dann nur noch alle 250 ms |
| 2 | Kartenwechsel (Open, zuletzt geoeffnete Karten, New map; Open .bsp laeuft ueber karteOeffnen): das Wetter der neuen Karte | **falsch**: Zellen draussen/drinnen der vorigen Karte blieben; nach einer Karte, deren Kollision keine Teilchen liess, schneite die neue gar nicht; ohne ladende Bilder kam nach dem Oeffnen kein Bild mit Echtzeit-Licht (und Wetter) mehr |
| 2 MD | Movie Duels: Weather/<karte>.cfg der offenen Karte | **falsch**: gefragt wurde nach der Karte aus "LastMap" (beim letzten Beenden offen) - die Weather-Datei der offenen Karte wirkte nicht, ein Wechsel aenderte nichts |
| 3 | Entity anlegen, Schluessel, loeschen, Rueckgaengig/Wiederholen, worldspawn | richtig (das Bild folgte) |
| 3 | Geometrie aendern (Pinsel setzen, Rueckgaengig, Wiederholen) | **falsch**: die neue Geometrie zaehlte nicht (Flocken im neuen Stein, keine nach dem Loeschen); stand die Kamera nach der Aenderung ohne Teilchen da, kam kein Bild mehr |
| 4 | Schalter Show weather, Echtzeit-Licht aus/ein | richtig |

## Ursachen

1. **Draussen-Speicher** (`wetterBauen`, gui/app_wetter.cpp): Die Echtzeit-Ansicht merkt sich je 32er-Zelle, ob sie draussen ist
   (COutside, aus der Kollision der Karte des Editors). Geleert wurde er nur, wenn sich zugleich der Schluessel des Wetters
   (Entities) aenderte. Die Kollision baut aber 400 ms NACH einer Aenderung der Geometrie neu (mit laufender Uhr), der Schluessel
   aendert sich sofort - die neue Kollision kam also immer mit unveraendertem Schluessel, und die Zellen behielten den Stand der
   vorigen Geometrie bzw. der vorigen Karte. Der Selbsttest von TESTER1811 sah das nicht: mit fester Zeit baut die Kollision im
   selben Bild wie der Schluessel.
2. **Kollision einer anderen Karte** (`echtWetterTeilchen`, gui/app_karte_spielbild.cpp): nach dem Oeffnen galt 400 ms lang die
   Kollision der vorigen Karte.
3. **Name der Karte fuer Weather/<karte>.cfg**: `Editor::letzteKarte` ist "LastMap" (wird nur beim Beenden gesetzt), nicht die offene
   Karte - in der Echtzeit-Ansicht und im Spielbild des Schnell-Backens (gui/app_karte_echtlicht.cpp).
4. **Leerlauf** (`kameraBrauchtBilder`, gui/app_karte_cam.cpp): ZeichenAnlass 2048 (Wetter im Bild) liess die Kamera in jedem Bild
   der Hauptschleife zeichnen, hielt aber die Hauptschleife nicht wach.
5. **Ausstehende Kollision ohne Teilchen**: die Kamera zeichnet nach Bedarf nur weiter, solange Teilchen im Bild sind; liess die alte
   Kollision keine (Kamera in Stein, der dann geloescht wird), kam nach den 400 ms kein Bild mehr.
6. **Erstes Bild einer neuen Karte**: es zeichnet ohne Echtzeit-Licht (`echtMitNeuerGeometrie`, die Geometrie geht darin erst hoch).
   Luden keine Bilder mehr (dieselben Texturen wie die vorige Karte), kam kein zweites Bild - weder Echtzeit-Licht noch Wetter.

## Behebung

- gui/app_wetter.cpp `wetterBauen`: in der Echtzeit-Ansicht leert eine neue Kollision (`WetterQuelle::geoNummer`) den
  Draussen-Speicher vor dem Vergleich des Schluessels. Vorschau und Spielbild unveraendert.
- gui/app_karte_spielbild.cpp `echtWetterTeilchen`: die Kollision merkt sich `Editor::ladeZaehler`; eine neu geladene Karte baut ihre
  sofort (die 400 ms gelten nur fuer Aenderungen derselben Karte). Ohne Wetter werden Kollision und Entity-Liste einer anderen Karte
  freigegeben. `wartet`: die Kollision passt noch nicht zur Geometrie.
- `wetterKarte()` (neu, gui/karte_echtlicht.h): die offene Karte (`Editor::name`, unbenannt: keine) fuer Weather/<karte>.cfg - in
  der Echtzeit-Ansicht und im Spielbild des Schnell-Backens.
- gui/app_karte_cam.cpp: `kameraBrauchtBilder` haelt die Hauptschleife wach, solange die zuletzt gezeigte Kamera Wetter zeigt
  (ZeichenAnlass 2048, nur wenn die Kamera im letzten Programmbild an der Reihe war). ZeichenAnlass 2048 auch, solange die Kollision
  aussteht (`g_wetterWartet`, gui/app_karte_echtwetter.inc). Neu ZeichenAnlass 4096: das Bild nach dem ersten Bild einer neu
  geladenen Karte (genau eines).
- Ohne Wetter in der Karte: keine Aenderung am Bild (dieselben Zeichenwege), und das Programm ruht wie bisher.

## Rot/Gruen

Selbsttest `ke_tester1811` mit `BHED_T1811=wetterfolgt,wettermd` (Jedi Academy, Einstellungen `behaved_jaorig.cfg`, Direct3D 12).
Gezaehlt wird zur festen Zeit 5 s; Kartenwechsel und Aenderungen der Geometrie mit laufender Uhr wie im Programm. Rot = dasselbe
Testprogramm ohne die Behebung (`Y:\werkzeuge\wetter615\exe_rot`, Lauf wr1: 27 OK, 11 FEHLER). Die Ursachen 5 und 6 zeigen sich
erst mit Karten ohne Punktlicht (sonst zeichnen ausstehende Schattenwuerfel nach einer Aenderung weiter): rot im Zwischenstand mit
den Behebungen 1-4 (`exe_zw`, Lauf wz3: 32 OK, 3 FEHLER). Gruen = Endstand (`exe_gruen`, Lauf wg1: 38 OK, 0 FEHLER). Protokolle in
`Y:\werkzeuge\wetter615\belege`.

| Lesart | Pruefung | Rot | Gruen |
|---|---|---|---|
| 1 | Leerlauf mit Wetter (Ruhe erlaubt, 2 s) | 3,9 Bilder/s, Kamera 3,9/s, nichts haelt wach | 227,6 Bilder/s, Kamera 227,6/s, Grund "Kamera der Karte" |
| 1 | Leerlauf ohne Wetter (Schalter aus / Karte ohne Wetter) | 3,9 / 3,9 Bilder/s (ruht) | 3,8 / 3,8 Bilder/s (ruht wie bisher) |
| 2 | B (Schnee) -> A (Klotz im Bild): Teilchen wie A frisch (789) | 983 (das Draussen von B) | 789, Bild gleich |
| 2 | A -> B ueber "zuletzt geoeffnete Karten": wie B frisch (983) | 972, 36 Bildpunkte anders | 983, 0 anders |
| 2 | I (Kamera in Stein) -> B ohne Eingabe | nie Teilchen, auch danach 0 | sofort 966 (laufende Uhr), zur festen Zeit 983 |
| 2 | New map -> C ohne Eingabe: Echtzeit-Licht im Bild (Ursache 6) | nicht in 4 s, Kamera 0 Bilder (Zwischenstand) | im naechsten Bild (Grund 4096) |
| 2 | B -> C (ohne Wetter), New map | 0 Teilchen, kein Anlass 2048 | gleich |
| 2 MD | M mit Weather/t1811_wm.cfg (r_weather 2), M -> C -> M | 0 / 0 / 0 | 973 / 0 / 973 |
| 3 | Klotz in B setzen / Rueckgaengig / Wiederholen (Soll 789 / 983 / 789) | 806 / 970 / 815 | 789 / 983 / 789 |
| 3 | Steinhuelle um die Kamera setzen (Soll 0) | Teilchen (Draussen der alten Geometrie) | 0 |
| 3 | Steinhuelle rueckgaengig ohne Eingabe (Ursache 5) | nie Teilchen, Kamera 0 Bilder (Zwischenstand) | nach 94 Bildern (400 ms Ruhe), dann 983 |
| 3 | fx_snow LIGHT / Rueckgaengig / Wiederholen / loeschen / Rueckgaengig / Wiederholen, worldspawn `_ambient`, neue fx_snow (snow + fog 1041, MEDIUM 983) | gruen | gruen |
| 4 | Show weather aus/an, Echtzeit-Licht aus/an (Bild gleich) | gruen | gruen |

Ohne Wetter bleibt das Bild bitgleich: Teil `wetter` von TESTER1811 mit beiden Programmen (Laeufe wrw/wgw, je 8 OK, 0 FEHLER): die
Kamerabilder `t1811_wetter_echt_ohne`, `_echt_mit`, `_gebaut_ohne`, `_gebaut_mit` sind Byte fuer Byte gleich (SHA-256); das
Fensterfoto `t1811_nutzer_schnee` unterscheidet sich nur im unteren Streifen der Oberflaeche (2538 x 1472, Zeilen 1313-1450 von
oben: Konsole und Statuszeile), nicht im Kamerabild.

## Gegenprobe (Endstand auf karte1 97f690bd1, Programm `exe_gruen`, Jedi Academy)

Nach Auftrag nur die betroffenen Gruppen und ctest-Ziele, keine volle Runde.

| Lauf | Direct3D 12 | Direct3D 11 |
|---|---|---|
| ke_tester1811 (ganze Gruppe, mit wetterfolgt und wettermd) | 120 OK, 0 FEHLER | 119 OK, 0 FEHLER |
| reiter (Map-Tab ohne Karte ruht, reste1/5) | 94 OK, 0 FEHLER | - |
| teil6, lava, teil13b, gras (Wetter der Vorschau) | gruen, Pruefungen mit Movie-Duels-Karten uebersprungen (Daten fehlen; nach Auftrag nur Jedi Academy) | teil13b ebenso |

- ctest `-R "^(lint_|hilfe_orte)"`: 7 von 7 gruen. Die Aenderung liegt nur in gui/ (keine Kern-Tests betroffen).
- Lints (`tools/lint_*.py`, hauptchat_lints.py): 0 von 33 rot.
- Handbuch: kein Bild aendert sich (Kamerabilder ohne Wetter und frisch geoeffnet mit Wetter bitgleich); der Text in
  tools/handbuch/inhalt_karte7.py ("change an entity and the picture follows", "the Weather file of the map") bleibt richtig.

## Nicht Teil des Auftrags (gefunden)

Die Effekte (fx_runner, ZeichenAnlass 32), die Halme mit Wind (512) und die bewegten Entities (1024) der Echtzeit-Ansicht halten die
Hauptschleife ebenso wenig wach wie bis rc614 das Wetter: ohne Eingabe laufen sie nach einer Sekunde mit vier Bildern je Sekunde.
Fuer 512 und 1024 waere es dieselbe eine Zeile in `kameraBrauchtBilder`; 32 ist auch ohne fx_runner gesetzt und braucht erst die Zahl
der laufenden Effekte. Nicht geprueft, nicht geaendert.

## Changelog (6 Sprachen)

- en: Map editor, real-time light: the weather follows the open map - opening another map (Open, recent files, New map, Open .bsp) shows its weather and nothing of the previous map, new or deleted brushes count right away, the weather keeps moving without mouse or keyboard, and after opening a map the real-time view appears without any input; under Movie Duels the Weather file of the open map is used (it was the one of the map open at the last exit).
- de: Karten-Editor, Echtzeit-Licht: Das Wetter folgt der offenen Karte - nach dem Öffnen einer anderen Karte (Open, zuletzt geöffnete Karten, New map, Open .bsp) zeigt es ihr Wetter und nichts von der vorigen, neue oder gelöschte Pinsel zählen sofort, es bewegt sich ohne Maus und Tastatur weiter, und nach dem Öffnen erscheint die Echtzeit-Ansicht ohne Eingabe; unter Movie Duels gilt die Weather-Datei der offenen Karte (bisher die der beim letzten Beenden offenen).
- zh: 地图编辑器，实时光照：天气跟随当前打开的地图——打开另一张地图（Open、最近打开的地图、New map、Open .bsp）后显示该地图的天气，不再残留上一张地图的天气；新建或删除的画刷立即生效；没有鼠标和键盘输入时天气也会继续运动；打开地图后无需任何输入即可显示实时视图。在 Movie Duels 下使用当前地图的 Weather 文件（此前使用的是上次退出时打开的地图的文件）。
- ja: マップエディター、リアルタイムライト: 天候が開いているマップに従うようになりました。別のマップを開くと(Open、最近使ったマップ、New map、Open .bsp)そのマップの天候が表示され、前のマップのものは残りません。追加・削除したブラシはすぐに反映され、マウスやキーボードを操作しなくても天候は動き続け、マップを開いた後は操作なしでリアルタイムビューが表示されます。Movie Duels では開いているマップの Weather ファイルが使われます(これまでは前回終了時に開いていたマップのもの)。
- es: Editor de mapas, luz en tiempo real: el tiempo sigue al mapa abierto - al abrir otro mapa (Open, mapas recientes, New map, Open .bsp) muestra su tiempo y nada del anterior, los brushes nuevos o borrados cuentan al instante, el tiempo sigue moviéndose sin ratón ni teclado y, tras abrir un mapa, la vista en tiempo real aparece sin ninguna entrada; con Movie Duels se usa el archivo Weather del mapa abierto (antes, el del mapa abierto al cerrar el programa por última vez).
- cs: Editor map, světlo v reálném čase: počasí sleduje otevřenou mapu - po otevření jiné mapy (Open, naposledy otevřené mapy, New map, Open .bsp) ukazuje její počasí a nic z předchozí, nové nebo smazané brushe platí hned, počasí se pohybuje i bez myši a klávesnice a po otevření mapy se pohled v reálném čase objeví bez jakéhokoli vstupu; v Movie Duels platí soubor Weather otevřené mapy (dosud ten mapy otevřené při posledním ukončení).
