# NOTIZEN GRAS (21./22.11.2026, Opus 5.5)

Auftrag: das Gras der Mission-Vorschau bewegt sich wie im Spiel (JKStudio_Uebergabe/auftraege/auftrag_gras.md).
Zweig p_gras von karte1 48576955e, Worktree Y:\p_ap8.

## Bestandsaufnahme

Die Vorschau zeichnet das Spielgras (surfaceSprites) mit `bhed/grasflaechen.h` (Rechnung) und `gui/app_gras.cpp` (Karte,
Bilder, Grafikkarte). Bewegung vorher: nur ssWindIdle (Wiegen aus der Zeit, `senkrecht`, :351-372 OpenJK) und ssWind mit dem
Wind des Wetters im **eingeschwungenen Zustand** (`windSetzen`: curWindSpeed = Ziel).

### OpenJK (code/rd-vanilla/tr_surfacesprites.cpp)
- R_SurfaceSpriteFrameUpdate :106-320: der Wind je Bild. curWindSpeed zieht nur nach, wenn |Ziel - cur| > ratio
  (ratio = (1 - r_windDampFactor 0,1)^(dt/50), bei 8 ms 0,983). Ab targetspeed >= 1 (Wind 50) Boeen: gustLeft =
  Q_flrand(0,75, 1,5), faellt um 1/2500 je ms, naechste nach curWindGust * 1000 * Q_flrand(1, 4) ms
  (curWindGust = 300 / targetspeed). r_windPointForce (Vorgabe 0) bleibt aus.
- Sonst keine Bewegung: kein Wegdruecken, keine Wellen, kein Schneiden.

### Movie Duels 9 (Jacesolaris/MovieDuels-SJE-SP-MP-master, code/rd-vanilla/tr_surfacesprites.cpp)
- R_SurfaceSpriteFrameUpdate :109-325 - dieselbe Rechnung wie OpenJK.
- RB_GrassBend :820-913 (aufgerufen aus RB_VerticalSurfaceSprite :1022 und der Windpunkt-Fassung :1122, nicht bei
  oriented/effect, nicht bei hangdown):
  - r_grassWind "1" (tr_init.cpp:1766): Wiegen h*0,12*w um (loc0+loc1)*0,02 + t*0,0015 und Boeen ueber das Feld
    (gust = 0,5 + 0,5 sin(t*0,0009 - (0,8 x + 0,6 y)*0,006), lean = h*w*gust^2*(0,45 + 0,06 sin(...))) - nur aus der Zeit.
  - r_grassPush "1", r_grassPushRadius "1" (:1767-1768): RB_GrassGatherPushers :688-764 (Ghoul2-Modelle der Szene ohne
    RF_FIRST_PERSON, bis 2048 von der Kamera, die 32 naechsten, Radius 32 * modelScale[0] (bis 4)), RB_GrassLocalPushers
    :766-818 (nur Weltflaechen), Biegen :856-913.
  - Wellen (grass_wave, r_grassForceWave "1") :491-686, cgame CG_GrassForceWave cg_players.cpp:5141-5183.
  - Schneiden (grass_wave Typ 3, rd-common/tr_grasscut.h), cgame CG_GrassCut cg_players.cpp:14614-14760.

## Teil 1: Wind Bild fuer Bild (OpenJK und Movie Duels)

Ursache: `windSetzen` setzte curWindSpeed, curWindGrassDir und curWindBlowVect auf ihr Ziel. Im Spiel laufen sie Bild fuer
Bild nach (R_SurfaceSpriteFrameUpdate), und wegen der Schwelle `|Ziel - cur| > ratio` (:282 MD9) bleibt curWindSpeed bei
einem Wind unter ~49 auf 0 - ssWind neigt die Halme dann gar nicht (:382 OJ). Ueber 50 kommen Boeen; nach der ersten Boee
bleibt curWindSpeed z. B. bei Wind 120 auf 3,378 haengen (Ziel 2,4, Unterschied unter ratio), bis zur naechsten Boee nach
125-500 s. Die Vorschau zeigte stattdessen bei jedem Wind die volle Neigung.

Umsetzung (`bhed/grasflaechen.h`): `WindStand` (die globalen Werte), `windBild` (ein Bild, 1:1 mit den float/double-Typen
der Quelle, AngleVectors/vectoangles aus q_math.c mit float-M_PI und sinf/cosf/atan2f, powf), `WindVerlauf::zu`: Bilder im
Raster 8 ms (com_maxfps 125) ab Zeit 0, dazu ein Bild bei der Zeit selbst - ohne Gedaechtnis aus der Zeit, Zwischenstaende
alle 1024 Bilder fuer Spruenge zurueck. Je Quelle (Vorschau, Spielbild des Karten-Editors) ein eigener Verlauf.
Abweichung: Q_flrand zieht im Spiel aus dem holdrand des Renderers, den auch die Wetterteilchen benutzen - nicht
nachzurechnen; die Vorschau nimmt den Anfangswert 0x89abcdef (q_math.c:223) als feste Saat, wie die anderen Effekte.
Ohne Wind ist alles 0 wie vorher: dasselbe Bild.

## Teil 2: RB_GrassBend - Wiegen und Wegdruecken (Movie Duels)

Ursache: der Renderer von Movie Duels 9 biegt jeden senkrechten Halm (vertical, flattened; nicht hangdown, nicht oriented
und effect) nach ssWind noch in RB_GrassBend (:820-913); die Vorschau rechnete nur wie OpenJK.

Umsetzung: `gras::grasBiegen` (Wiegen :828-844 und Figuren :856-913, float wie die Quelle), `drueckerDazu`
(RB_GrassGatherPushers :709-763: Abstand zur Kamera bis 2048, die 32 naechsten, Radius 32 * modelScale[0] bis 4),
`drueckerErreicht` (RB_GrassLocalPushers :785-796, nur Weltflaechen - die Auswahl aendert keinen Halm, sie spart Rechnung).
Die Figuren sind die ActorDraw dieses Bildes (wer gezeichnet wird: sichtbar, im PVS, nicht der versteckte Spieler in
Cutscenes), Ursprung + 24 * (modelScale[2] - 1) wie CG_Player (cg_players.cpp:17271-17274 MD9), Reihenfolge wie
refdef.entities (Spieler zuerst, dann nach Nummer). Dafuer baut app_view3d_bedienung.inc das Gras jetzt nach der
Figurenschleife (derselbe Block, verschoben; baueGrasNetz bekommt &gpuFiguren).
Nur unter Movie Duels (GrasQuelle::biegen = regelwerkMovieDuels()); OpenJK und Jedi Outcast bleiben bitgleich.
r_grassWind/r_grassPush/r_grassPushRadius haben ihre Vorgabe 1 (tr_init.cpp:1766-1768).

## Teil 3: Wellen bei Machtkraeften (Movie Duels) - Mechanik

`welleDazu` (R_GrassAddWave :515-558), `wellenSammeln` (RB_GrassGatherWaves :561-587), `welleErreicht` (:802-817),
Biegen in `grasBiegen` (RB_GrassWaveBend :590-686, zwischen Wiegen und Figuren wie :844-847). `wellenBefehl` formatiert wie
der Befehl der cgame ("%d %.0f %.0f %.0f %.3f %.3f %d %.0f", cg_players.cpp:5181) und liest mit atoi/atof zurueck - dieselben
Rundungen. `wellenZu`: der Stand zur Zeit aus der Liste der Ereignisse, ausgefuehrt im Clientbild nach dem Erkennen
(Cbuf_Execute), dazwischen RB_GrassGatherWaves in jedem Clientbild, solange Wellen laufen - Spulen gibt denselben Stand.
Ereignisse (`szenenWellen` in app_gras.cpp) aus den Machtstoessen der Szene (KAMPF a3, KampfPlan::stossBild =
ps.powerups[PW_FORCE_PUSH] von/bis): CG_GrassForceWave sieht den Stoss im ersten Clientbild ab dem Denkbild (ersterClient
wie die Brechung in app_macht.cpp), eine Welle nur an der Flanke (laeuft der vorige Stoss derselben Figur im Clientbild
davor noch: keine, pushWasOn), Typ 0, Reichweite 640, lerpOrigin = Ort der Figur, Richtung AngleVectors der Winkel der
Figur (ps.viewangles kennt die Vorschau nicht getrennt). Reihenfolge der Figuren wie CG_Player: Spieler zuerst.
Zwischengespeichert nach dem Stand der Plaene (wie szenenStand in app_macht.cpp). Dazu die Testliste (`grasWelleTest`).
Nicht in der Szene: FP_PULL (Typ 1), Repulse (Typ 2, PW_FORCE_REPULSE), PW_FORCE_PUSH_RHAND - kommen, sobald der Kampf der
Vorschau sie kennt (die Mechanik kann alle drei).

## Changelog (sechs Sprachen)
- en: Mission preview: the grass moves like in the game - the weather's wind builds up and gusts frame by frame as in the renderer (a light wind no longer bends it), and under Movie Duels the grass sways in its own breeze, bends away from figures walking through it and is flattened by the wave of a Force push.
- de: Mission-Vorschau: das Gras bewegt sich wie im Spiel - der Wind des Wetters baut sich Bild fuer Bild auf und kommt in Boeen wie im Renderer (leichter Wind neigt es nicht mehr), und unter Movie Duels wiegt sich das Gras in der eigenen Brise, weicht Figuren aus, die hindurchgehen, und legt sich unter der Welle eines Machtstosses flach.
- es: Vista previa de la mision: la hierba se mueve como en el juego - el viento del clima crece y sopla en rafagas fotograma a fotograma como en el renderizador (un viento suave ya no la inclina), y en Movie Duels la hierba se mece con su propia brisa, se aparta al paso de las figuras y se aplasta con la onda de un empujon de la Fuerza.
- cs: Nahled mise: trava se hybe jako ve hre - vitr pocasi sili a prichazi v narazech snimek po snimku jako v rendereru (slaby vitr ji uz neohyba) a v Movie Duels se trava kyva ve vlastnim vanku, uhyba postavam, ktere ji prochazeji, a vlna Siloveho odstrceni ji prilehne.
- ja: ミッションプレビュー: 草がゲームと同じように動きます。天候の風はレンダラーと同じくフレームごとに強まり突風になり(弱い風では傾かなくなりました)、Movie Duels では草が独自のそよ風に揺れ、中を歩くキャラクターをよけ、フォース・プッシュの波で倒れます。
- zh: 任务预览:草像游戏中一样运动——天气的风像渲染器中一样逐帧增强并形成阵风(微风不再使草倾斜);在 Movie Duels 下,草随自身的微风摆动,避让穿行其中的角色,并被原力推的冲击波压平。

## Rot/Gruen

Rot-Schalter `BHED_GRAS_BIEGEN=0`: der Wind wieder eingeschwungen (windSetzen), kein RB_GrassBend, keine Wellen.
Selbsttest Modus `gras` (gui/selbsttest_vorschau_gras.inc nach grasSchritte), auf 48576955e:

| Pruefung | gruen | rot (BHED_GRAS_BIEGEN=0) |
|---|---|---|
| Teil 1 Wind 30 (yavin1b, fx_rain "rain", fx_wind constantwind 30) bei 5 s: curWindSpeed | 0 | 0,6 (FEHLER) |
| Teil 1 Wind 120 bei 10 s (nach der ersten Boee) | 3,377850 | 2,4 (FEHLER) |
| Teil 1 Wind 120 bei 1 s (in der Boee) | 3,410836 | 2,4 (FEHLER) |
| Teil 1 Spulen 10 s -> 4 s -> 1 s -> 4 s | gleich | gleich |
| Teil 2 Wiegen (Movie Duels, 1,234 s): Ecken anders als ohne Biegen | 758 von 1516 | 0 (FEHLER) |
| Teil 2 Figur auf dem Gras: Drucker / Halme weg | 1 / 3 von 3 | 0 / 0 (FEHLER) |
| Teil 3 Welle (Stoss 300 vor dem Gras, 1,4 s): Wellen / Ecken anders | 1 / 400 | 0 / 0 (FEHLER) |
| Teil 3 Spulen 1,4 s -> 5 s -> 1,4 s: dieselben Halme | ja | (FEHLER) |
| OpenJK: kein RB_GrassBend | ja | ja |

Die Sollwerte der Windpruefungen sind dieselben wie die der unabhaengigen float32-Nachrechnung (ctest grasflaechen,
`Y:\werkzeuge\gras\skripte\wind_nachrechnung.py`) - in der App auf alle 6 Stellen gleich.
Gruen 27 OK / 0 FEHLER, rot 20 OK / 7 FEHLER.

Bildvergleich gruen gegen rot (Fotos desselben Laufs, `fotovergleich.py`, 2538x1472):
- `gras_oj_still` (OpenJK, ohne Wind): Gras Byte fuer Byte gleich; 93 Bildpunkte anders nur unten rechts
  (Zeilen 1442-1455, Spalten 2489-2497, die Zahl der Bildzeit in der Statuszeile).
- `gras_aus`, `gras_duel_kamino`, `gras_t2_trip`: Byte gleich.
- `gras_md_wiegen` 11,9 %, `gras_md_welle` 13,6 % anders; die Bilder von grasSchritte unter Movie Duels (Vorgabe Auto)
  `gras_an` 10,8 %, `gras_duel_yavin` 13,9 %, `gras_duel_dantooine_enclave` 10,6 %, `..._patch` 4,4 %, `gras_t2_rancor` 4,6 %.

Gegenprobe auf 48576955e: D3D12 gras, kampf (25 OK), mission (10 OK) gruen; D3D11 (BHED_D3D12=0) gras (26 OK), spulen (15 OK),
teil13c (7 OK, Gras im Spielbild des Karten-Editors), missionsbau (96 OK) gruen. ctest grasflaechen 68 OK.

Nach dem Umsetzen auf karte1 534fd4838 (mit KAMPF a3/a3b, OBJBRUSH2, ECHTRENNEN, TEMPO5): gras gruen 28 OK / 0 FEHLER
(dazu die Welle aus dem Machtstoss von md_tfu/cin1_jedi: 1 Ereignis bei 1552 ms, 200 ms danach laeuft sie), rot 20 OK /
8 FEHLER, kampf 37 OK gruen, ctest -j8 295/295, Lints 0/33, gen_i18n.py und gen_hilfe_orte.py ohne Unterschied (keine neuen
Texte).

## Kosten je Bau

Nur Protokoll im Selbsttest (unter Last, als Verhaeltnis): Median von 20 Bauen der Halme mit/ohne RB_GrassBend, weiter Blick.
yavin1b 141 Vierecke: 0,037 / 0,027 ms; duel_yavin 845 Vierecke: 0,213 / 0,150 ms - rund 0,07 us mehr je Halm (vier sin/cos
des Wiegens; Figuren und Wellen nur nahe an ihnen). Ohne Bewegung (OpenJK ohne Wind) derselbe Weg wie vorher. Eine Messung
unter Sperre steht aus; wird es auf sehr dichten Karten zu teuer: den Bau je Flaeche auf die Kerne verteilen (je()), dasselbe
Ergebnis.

## Handbuchbilder

Bilder der Mission-Vorschau mit Gras unter Movie Duels aendern sich (die Halme wiegen sich je nach Bildzeit), solche unter
OpenJK ohne Wind nicht. Der Bildlauf (1920) sollte die Vorschau-Bilder mit Gras unter Movie Duels neu aufnehmen;
handbuch_bildlicht pruefen. Aufgenommen wurde nichts. Bilder fuer den Nutzer: Y:\werkzeuge\gras\bilder
(gras_movieduels_wiegen.gif, gras_openjk_ohne_wind.gif, gras_movieduels_machtstoss_welle.gif, zwei Standbilder, 1920 breit).

## Gemeinsame Dateien

gui/app_internal.h (GrasQuelle::biegen/figuren, baueGrasNetz mit Figuren, Selbsttest-Abfragen), gui/app_view3d_bedienung.inc
(Grasblock hinter die Figurenschleife verschoben), gui/selbsttest.cpp (Einbindung nach selbsttest_kampf.inc, Modus gras),
tools/handbuch/inhalt_karte.py, inhalt_cs.py, inhalt_es.py (ein Satz, sechs Sprachen).

## Offen

- Teil 4 Schneiden mit dem Lichtschwert (rd-common/tr_grasscut.h, 839 Zeilen; CG_GrassCut cg_players.cpp:14614-14760): Gitter
  512x512 Zellen zu 4 Einheiten mit tiefstem Schnitt und Zeit, Stoppeln, fallende Spitzen (Clippings), Glut 2 s, Nachwachsen
  r_grassCutRegrow 60 s, Ton saber_strike_grass1-8, Rauch, Pflanzenmodelle (tr_grasscut_plant.h). Braucht die Klingen je
  Clientbild (app_saber.cpp, clientSchritt) und den Zustand ab Zeit 0 (Spulen: die Schnitte der Reihe nach nachspielen).
- Wellen fuer Machtziehen (Typ 1) und Repulse (Typ 2): die Mechanik kann beide, die Szene liefert sie noch nicht.
- Spielbild des Karten-Editors: dort bleibt das Gras wie bisher (biegen nur in der Mission-Vorschau); der Wind laeuft dort
  ebenfalls Bild fuer Bild.
