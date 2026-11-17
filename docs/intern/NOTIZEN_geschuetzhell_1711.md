# Notizen GESCHUETZHELL (17.11.): Handbuchbild geschuetz_feuer heller als die Vorschau

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_geschuetzhell.md`. Herkunft: OFFEN613 hat `geschuetz_feuer` neu aufgenommen und nicht
übernommen, weil die 3D-Ansicht deutlich dunkler war als im Handbuchbild von rc608 (Commit 11026bbcf, 02.11.). Basis karte1 =
e383bc622, Zweig `p_geschuetzhell`, Worktree `Y:\p_dx12`. Werkzeuge, Läufe, Fotos: `Y:\werkzeuge\geschuetzhell` (Übergabe
`UEBERGABE.md`).

## 1. Eingrenzen mit den Release-Paketen

Selbsttest-Gruppe `modus:geschuetze` mit `BHED_GESCHUETZ_BILD=1` (das Handbuchbild, `geschuetzBildSchritte`), aufgenommen mit
`tools/handbuch/bildlauf.py` aus den entpackten Paketen (`BHED_UPDATE_API=127.0.0.1`), Sprache en, Fenster 2538 x 1472, Karte
md_am_sith (Movie Duels), gleiche Kamera und Zeit (playMs 3040). Die Gruppe ist in rc611, rc612, rc613 und karte1 gleich (kein
Unterschied in `gui/selbsttest_geschuetze.inc` seit rc611). rc611 kennt nur Direct3D 11.

Messfelder (Fenster-Koordinaten): Felswand rechts 1830,330-1930,480; Geschütz (misc_turret) 1440,560-1520,640; Figur
1040,800-1090,880; Boden vorn 760,960-900,1040; Schiff 1660,800-1760,840. Werte: Median R G B je Feld (gegen die zufälligen
Funken), Werkzeug `Y:\werkzeuge\geschuetzhell\messen.py`.

| Stand | API | Felswand | Geschütz | Figur | Boden | Schiff | Eindruck |
|---|---|---|---|---|---|---|---|
| Handbuchbild (rc608 Teil 4, 11026bbcf) | D3D11 | 39 8 2 | 49 26 20 | 8 4 2 | 36 21 14 | 20 14 11 | hell |
| rc611 | D3D11 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |
| rc612 | D3D11 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |
| rc612 | D3D12 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |
| rc613 | D3D11 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |
| rc613 | D3D12 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |
| karte1 e383bc622 | D3D11 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |
| karte1 e383bc622 (OFFEN613 g4) | D3D12 | 17 2 0 | 11 4 2 | 10 2 0 | 18 9 6 | 8 5 3 | dunkel |

Alle Pakete und beide APIs geben an allen Feldern dieselben Werte; nur das Handbuchbild ist hell (Boden 2,0x, Felswand 2,3x,
Geschütz 4,5x). Der Unterschied liegt also vor rc611 (Bogen `s1_bogen.png`, Werte `s1_messung.txt`). Das Figurenfeld trennt
nicht (dunkler Umhang, Funken davor); für die Prüfung (Abschnitt 5) liegt das Geschützfeld später in der Mitte des Kopfs
(1460,590-1540,660: Pakete und karte1 8 4 3, Handbuchbild 46-51 / 32-39 / 25-31).

## 2. Bisect

Eigener Worktree `Y:\p_gh_bisect` (losgelöst), Bauordner `Y:\p_gh_bisect\build` (nur Ziel behaved, ohne Tests und q3map2,
`--parallel 2`, Leerlauf; Werkzeug `bisect_bau.sh`, Lauf `bisect_lauf.sh`). Zwischen 11026bbcf und rc611 (41bde01b8) liegen 320
Commits. Das Handbuchbild entstand in 11026bbcf; dessen direktes Kind 1f125e87a (rc608 Teil 5, 1,5 Stunden später) heißt „character
light as in the game“. Darum zuerst diese beiden geprüft, beide mit den heutigen Spieldaten (Movie Duels, Stand 17.11.):

| Stand | Felswand | Geschütz | Boden | Schiff | Eindruck |
|---|---|---|---|---|---|
| 11026bbcf (rc608 Teil 4) | 39 8 3 | 50 26 21 | 36 20 14 | 20 14 11 | hell, deckt sich mit dem Handbuchbild |
| 1f125e87a (rc608 Teil 5) | 17 2 0 | 11 4 2 | 19 9 5 | 8 5 3 | dunkel, wie rc611 bis karte1 |

`git bisect start --term-new=dunkel --term-old=hell 41bde01b8 11026bbcf`, `git bisect dunkel 1f125e87a` → „1f125e87a is the first
'dunkel' commit“ (zwei Bauten, `bisect_log.txt`, Bogen `s2_bisect.png`). Weil 11026bbcf mit den heutigen Daten das alte Bild
wiederholt, liegt der Unterschied im Programm und nicht in den Spieldaten.

1f125e87a stellte das Licht der Vorschau auf das des Spiels (rc608-Notizen, „Teil 5: Figurenlicht“):
- `App::mapBrightness` 2,0 → 1,0 und `App::mapMinLight` 0,10 → 0 (`gui/app_internal.h`; heute `kSpielLightmapFaktor` 1,0 in
  `include/bhed/gpushader.h:73`);
- `sampleLightGrid`: Umgebungslicht × r_ambientScale 0,5, Mindestzuschlag je Regelwerk (Movie Duels 8 bzw. 76, OpenJK 32 bzw. 96),
  auf 255 geklemmt (`src/bspgeo.cpp:1895`, `:2008`, `:2010`).

Damit war die Karte mit Lightmap (Boden, Felswand) vorher 2-mal und das Licht der Gegenstände aus dem Lichtgitter (Geschütz,
Schiff) etwa 4-mal so hell (2,0 × 2 für die fehlenden 0,5 plus Grundlicht) - genau die Verhältnisse aus Abschnitt 1.

## 3. Welches Bild stimmt: die Quelle

Das dunkle Bild ist richtig, das Programm ist seit rc608 Teil 5 richtig. Das Handbuchbild stammt aus der Stunde davor.

OpenJK (`Y:\werkzeuge\sp_654alt\ojk`, code/rd-vanilla):
- `tr_init.cpp:1539` `r_overBrightBits` "0", `:1540` `r_mapOverBrightBits` "0", `:1545` `r_intensity` "1", `:1571` `r_gamma` "1",
  `:1589` `r_ambientScale` "0.5", `:1590` `r_directedScale` "1". Movie Duels (md9, `code/rd-vanilla/tr_init.cpp:1727-1783`) gleich.
- `tr_image.cpp:1410-1428` `R_SetColorMappings`: im Fenster nie overbright (`tr.overbrightBits = 0`), `tr.identityLight = 1.0 / (1 << 0) = 1`.
- `tr_bsp.cpp:106-128` `R_ColorShiftLightingBytes`: `shift = max(0, r_mapOverBrightBits - tr.overbrightBits)` = 0 - die Lightmap
  bleibt, wie sie in der .bsp steht (Faktor 1, nicht 2).
- `tr_light.cpp:318-326` (`R_SetupEntityLightingGrid`): Umgebungslicht × r_ambientScale (0,5), gerichtet × 1; `:417-427`
  (`R_SetupEntityLighting`): Zuschlag `tr.identityLight * 32` (RF_MORELIGHT 96); `:450-455` Umgebungslicht auf
  `tr.identityLightByte` (255) geklemmt. Movie Duels (md9 `tr_light.cpp:411-433`): RF_MINLIGHT 76, sonst 8.

Gemessen im laufenden Spiel (rc608 Teil 5, Movie Duels, `r_debuglight 1`, LogLight): md_am_sith am Spielerstart amb 40 im Spiel,
Vorschau vorher 107,3, nachher 40,4 - Selbsttest `figurlicht` (Sollwerte aus dem Spiel). Ein neues Spielbild war nicht nötig und
wurde nicht gemacht (kein Spielstart).

## 4. Alle alten Handbuchbilder

Jede Datei unter `handbuch/bilder/<sprache>`, deren letzter Commit vor 1f125e87a liegt: 412 Dateien, 199 Namen (Listen
`alte_bilder_en.txt`, `alte_bilder_andere.txt`, Kontaktbögen `kb_teil_00..03.png`, `alte_kandidaten.png`). Vergleich frisch gegen
alt mit `hellvergleich.py` (mittlere Helligkeit, Median der Verhältnisse in 8 x 4 Kacheln; ungleiche Größe auf die alte gebracht).

| Bilder | alt in | Inhalt | Licht der Vorschau betroffen? |
|---|---|---|---|
| geschuetz_feuer | 6 Sprachen | 3D-Ansicht md_am_sith | **ja**: 2,0- bis 4,5-mal so hell (Abschnitt 1) |
| h_zl_aufnahme | 6 | 3D-Ansicht md_am_sith (Aufnahme) | **ja**: alt/frisch 1,40 (Kacheln 1,31) |
| h_zl_untertitel | 6 | 3D-Ansicht durch die Kamera mit Untertitel | **ja**: 1,88 (Kacheln 1,80); dazu andere Figuren und Kamera |
| h_zl_detail | 6 | Zeitleiste mit Filmstreifen (Bilder der Vorschau) | **ja**: Filmstreifen 1,32 |
| h_zl_erklaerung | 6 | Zeitleiste, Filmstreifen und kleine 3D-Ansicht | **ja**: 3D-Ansicht 1,62 |
| h_zl_probleme, h_zl_ziehen | 6 | nur Spuren der Zeitleiste | nein: 1,00 |
| h_karte8b_dichte, _kollision, _terrain | de, zh, cs (en erneuert am 03.11.) | 3D-Ansicht des Karten-Editors (Editorbild, kein Licht der Vorschau) | nein: gegen die erneuerte en-Fassung 0,99-1,00 |
| h_karte9d_nebel | 6 | Echtzeit-Licht des Karten-Editors mit Nebel | nicht dieser Fehler (kein Licht der Mission-Vorschau): frisch (OFFEN613 g3) 3-6 % dunkler, der Nebel deckt den Boden heute dichter - **offen**, nicht übernommen |
| i_* (62) | en | Symbole 56 x 56 | nein, keine 3D-Ansicht |
| b_* (46), c_ed_camera, k_* (5), l_aus, s_* (9), vg_* (8), vt_* (20), e_skripte | je nach Name | Skriptbaum, Befehlsdialoge, Graph, Spuren | nein, nur Oberfläche |
| h_tut_menue* (14), menue_palette | | Menü-Editor (2D) | nein |
| h_helfer* (3), h_ki_frage, h_einst_vorschau, h_dock_menue, h_dock_ecke, o_* (5), h_tut_karte_neu, h_karte4_plugins, h_karte8b_undo, h_karteneditor_* (5) | | Menüs, Dialoge, 2D-Raster, Startseite ohne Karte | nein, nur Oberfläche |

Betroffen sind 5 Bilder je Sprache (30 Dateien). Sie entstehen in zwei Gruppen: `modus:geschuetze` mit `BHED_GESCHUETZ_BILD=1`
und `hb:zeitleiste1`. „frisch“ ist bei den h_zl-Bildern die Aufnahme von OFFEN613 (`Y:\werkzeuge\offen613\hb\g1z`, karte1 ohne
diese Änderung), bei den übrigen die erneuerte Fassung bzw. OFFEN613 g3.

## 5. Prüfung: Programm und Bild an denselben Werten

Ursache war kein Rechenfehler, sondern ein Bild, das nach einer Änderung des Lichts nie neu aufgenommen wurde; nichts hätte es
gemeldet. Darum zwei Prüfungen an denselben Sollwerten, `tools/handbuch/bildlicht.txt` (Bild, Feld, Rechteck, Median R G B,
Toleranz 3):
- **Programm:** Selbsttest `geschuetze` mit `BHED_GESCHUETZ_BILD=1`, neuer Schritt „Geschuetze Bild: 3D-Ansicht so hell wie in
  tools/handbuch/bildlicht.txt“ (`gui/selbsttest_geschuetze.inc`, `geschuetze_probe::lichtWieHandbuch`): liest das eben
  geschriebene Foto (`<BHED_FOTOS>\geschuetz_feuer.bmp`) und die Sollwerte (`BHED_HANDBUCH\..\tools\handbuch\bildlicht.txt`),
  je Feld eine Zeile im Protokoll. Neuer Lauf `geschuetzbild` in `tools/testrunde.py` (Bereich vorschau): ändert sich das Licht
  der Vorschau, wird schon die Runde rot - nicht erst der nächste Bildlauf.
- **Bild:** ctest `handbuch_bildlicht` (`tools/handbuch/bildlicht.py`): dieselben Felder auf den Handbuchbildern aller Sprachen.
  Vorher eine Selbstprüfung an zwei erzeugten Bildern (Sollwerte grün, doppelt so hell rot). Ohne Pillow „übersprungen“ wie
  handbuch_suche ohne Browser. `--messen <bild> <datei>` gibt die Felder einer Datei aus (zum Nachziehen der Sollwerte).

Felder: Felswand rechts, Kopf des misc_turret, Boden vorn, Rumpf des Schiffs (Lightmap und Lichtgitter). Die 3D-Ansicht ist je
Sprache verschieden breit (unter ja steht das Bild rund 30 Punkte weiter rechts), darum liegen die Felder in gleichmäßigen
Flächen. Das erste Geschützfeld (1440,560-1520,640, Kante des Kopfs) wich unter ja um 5 ab (16 5 0 statt 11 4 2, Lauf
`b6_modus_geschuetze_ja` rot); das endgültige (1460,590-1540,660, Mitte des Kopfs) liegt in allen sechs Sprachen bei 8 4 3 bis
9 4 3 (`felder.py`), alt bei 46-51.

### Rot/Grün

| Prüfung | Stand | Ergebnis |
|---|---|---|
| ctest handbuch_bildlicht | karte1 (Handbuchbilder aus rc608) | **rot**: 24 Abweichungen, 4 Felder x 6 Sprachen (`rot_bildlicht_ctest.txt`, z. B. „en/geschuetz_feuer: felswand 39 8 2 statt 17 2 0“) |
| ctest handbuch_bildlicht | neue Bilder | **grün**: 6 Bilder, 0 Abweichungen |
| Selbsttest, Rot-Probe | Bau a1, D3D12, Sollwerte = Foto von 11026bbcf (`rot_hb`: so, als hätte die Prüfung in rc608 Teil 4 bestanden und Teil 5 hätte das Licht umgestellt) | **rot**: „felswand 17 2 0 (Soll 39 8 3)“, „geschuetz 8 4 3 (Soll 46 32 26)“, „boden 18 9 6 (Soll 36 20 14)“, „schiff 8 5 3 (Soll 20 14 11)“, Lauf `rg2_rot_d1` 2/1 |
| Selbsttest | Bau a1, D3D12, en de zh-Hans ja es cs (`g6_d1_*`) | **grün**: je 3/0, Abweichung höchstens 1 |
| Selbsttest | Bau a1, D3D11, en (`rg2_gruen_d0`) | **grün**: 2/0, alle Felder genau |

Die Rot-Probe zeigt den Fall, den es in rc608 gab: das Programm ändert sein Licht, die Sollwerte des Bilds bleiben - der
Selbsttest wird rot und verlangt neue Sollwerte, danach wird der ctest rot, bis das Bild neu aufgenommen ist.

## 6. Handbuchbilder

Werkzeug `tools/handbuch/bildlauf.py` (über `skripte/ab/bilder.sh`), Bau a1, Direct3D 12, je Lauf ein eigenes Laufwerk:
- geschuetz_feuer: `modus:geschuetze` mit `BHED_GESCHUETZ_BILD=1`, Läufe `g6_d1_*` (je 3/0), Ziel `hb\g6`;
- h_zl_aufnahme, h_zl_untertitel, h_zl_detail, h_zl_erklaerung: `hb:zeitleiste1`, Läufe `b6_hb_zeitleiste1_*` (je 5/0, mit
  `hb::bildOhneLaufpfad`), Ziel `hb\b6`. h_zl_probleme und h_zl_ziehen entstehen im selben Lauf, bleiben aber (nicht betroffen).

Alle 30 Bilder angesehen (`g6_bogen.png`, `zl6_*.png`): Oberfläche in der jeweiligen Sprache, kein Laufpfad, 3D-Ansicht dunkel
wie das Programm. h_zl_detail und h_zl_erklaerung sind jetzt 2508 statt 2200 breit (Fenster des Laufs), h_zl_aufnahme und
h_zl_untertitel 1171 wie bisher.

h_zl_untertitel zeigt heute andere Figuren und einen anderen Bildausschnitt (Kamera und Figuren der Vorschau haben sich seit
dem 30.10. geändert); der Untertitel steht wie vorher in allen Sprachen englisch im unteren Balken (die Vorschau liest wie das
Spiel `strings/english/<paket>.str`). Der Bildtext sagte „zwei Zeilen“, das Bild zeigt eine: jetzt „bis zu zwei Zeilen“ in allen
sechs Sprachen (`inhalt_szene.py`, `inhalt_es.py`, `inhalt_cs.py`) - das Spiel zeigt zwei Zeilen zugleich (OpenJK
`code/cgame/cg_text.cpp:392` CG_DrawCaptionText, `:413` `captionTextCurrentLine += 2`, `:446-450`). Die anderen Bildtexte
(Geschütz, Aufnahme, Detail, Erklärung) passen unverändert. `gen_handbuch.py` neu erzeugt, `--pruefen` ok.

## 7. Gegenprobe, Lints, ctest

`tools/test_betroffen.py e383bc622`: Bereiche handbuch und vorschau (wegen `gui/selbsttest_geschuetze.inc`; geändert ist dort nur
die Bildgruppe). Gegenprobe mit `tools/testrunde.py` (Pool 1, zwei Runden nebeneinander, Leerlauf; `gegenprobe.sh`):
- A, Direct3D 12: geschuetze 14/0, geschuetzbild 3/0 (neuer Lauf), figurlicht 10/0, handbuch 9/0 (2 übersprungen, Daten fehlen
  wie bei OFFEN613), zeitleiste1 101/1 - „academy1_intro - Filmdurchgang ohne laengere Bilder“, die Zeitprüfung, die OFFEN613
  schon mit 8f55cf4e3 rot sah. Allein wiederholt: 102/0, mit rc613 (Paket) 102/0.
- C, Direct3D 11: geschuetze 13/0, geschuetzbild 2/0, figurlicht 9/0, handbuch 8/0. zeitleiste1 allein 100/1 (dieselbe
  Zeitprüfung), wiederholt 101/0, rc613 unter Direct3D 11 101/0.
- Die Bildläufe der sechs Sprachen (Abschnitt 6) sind die Gegenprobe der Bildgruppen: geschuetze je 3/0, zeitleiste1 je 5/0.

Lints (`lints.py`): wie OFFEN613 - efxflags, fremdprogramm, portability 97, pruefcodes 11 schon vorher rot, keine neue Zeile.
`gen_handbuch.py --pruefen` ok. ctest -j32 mit Wächter (`ctest_waechter.py`, Bau aller Ziele, 0 Warnungen): 288/288 in 200 s, kein Hänger (neu: handbuch_bildlicht).

## Offen

- h_karte9d_nebel (6 Sprachen, Karten-Editor, Echtzeit-Licht mit Nebel): frisch 3-6 % dunkler als das Handbuchbild vom 29./30.10.,
  der Nebel deckt den Boden heute dichter. Nicht das Licht der Mission-Vorschau und nicht dieser Fehler; ob alt oder neu dem
  Spiel entspricht, ist nicht geprüft. Nicht übernommen.
- zeitleiste1 „academy1_intro - Filmdurchgang ohne laengere Bilder“ fällt ab und zu durch (hier 2 von 6 Läufen, je allein
  wiederholt grün; auch rc613 und OFFEN613 mit 8f55cf4e3) - eine Zeitprüfung, nicht von dieser Änderung.
- Die Lichtprüfung gilt nur geschuetz_feuer. Die h_zl-Bilder hätten dieselbe Prüfung im Modus handbuch (Gruppe zeitleiste1)
  gebraucht; ihr Ausschnitt ist die 3D-Ansicht (`.rect` nicht ab 0,0), dafür müsste bildlicht.txt den Ausschnitt kennen.

## Changelog

## English

- Guide: the pictures of firing turrets and of the timeline (recording, subtitles, detail, explanation) show the preview with its light as it is. They were taken before the preview's light was matched to the game and were up to four times too bright.

## Deutsch

- Handbuch: Die Bilder der feuernden Geschütze und der Zeitleiste (Aufnahme, Untertitel, Detail, Erklärung) zeigen die Vorschau mit ihrem heutigen Licht. Sie stammten aus der Zeit vor dem Abgleich des Lichts mit dem Spiel und waren bis zu viermal zu hell.

## 中文

- 手册:开火的炮塔和时间轴(录制、字幕、详细、说明)的图片现在显示预览当前的光照。这些图片拍摄于预览光照与游戏对齐之前,亮度最多高出四倍。

## 日本語

- ガイド: 発砲するタレットとタイムライン (記録、字幕、詳細、説明) の画像が、現在のプレビューの光で表示されます。プレビューの光をゲームに合わせる前に撮影されたもので、最大 4 倍明るすぎました。

## Español

- Guía: las imágenes de las torretas disparando y de la línea de tiempo (grabación, subtítulos, detalle, explicación) muestran la vista previa con su luz actual. Se tomaron antes de ajustar la luz de la vista previa a la del juego y eran hasta cuatro veces demasiado claras.

## Čeština

- Příručka: obrázky střílejících věží a časové osy (nahrávání, titulky, detail, vysvětlení) ukazují náhled s jeho současným světlem. Vznikly před sladěním světla náhledu se hrou a byly až čtyřikrát příliš světlé.
