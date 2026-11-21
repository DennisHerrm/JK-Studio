# Notizen PRUEF2111 - Codepruefung S1-S7, B und C (21.11.2026)

Agent PRUEF (Opus 5.5), Worktree `Y:\p_ap9`, Zweig `p_pruef2111` von karte1 a31779d56. Plan und Befundliste (ausserhalb des Repos):
`JKStudio_Uebergabe\plaene\codepruefung_seit_rc613.md`. Zeilen beziehen sich auf a31779d56.

## Teil 0: Absturz im Selbsttest ke_grund

**Beleg.** Lauf `g2_ke_grund` von TEMPO (21.11. 11:05, nur gelesen): `jkstudio.log` "ABSTURZ code 0xC0000005 ... lesend an Adresse
0x0000000000000040", letzter Schritt im Detailprotokoll "Pruefe Return: Ebene 3x3 statt des Zylinders" (Stufe 2/6, `patches()`).

**Ursache, Kette.**
1. Das View-Menue des Karten-Editors ist bei DPI 144 1546 Bildpunkte hoch, die Arbeitsflaeche des Laptop-Bildschirms 1480. ImGui legt das
   Popup darum ueber die Menueleiste; der Klick auf "Modify" traf das View-Popup ("Klick kam nicht an ... Fenster View###menue46###Menu_00"),
   danach blieben Menues offen und Tasten kamen nicht an (244 FEHLER im Lauf). Die Sitzung war nicht gesperrt - es ist die Hoehe des
   Bildschirms (heute nur der Laptop-Schirm).
2. In `patches()` gab es darum keinen Zylinder. `tu("nur den Zylinder waehlen")` rief `auswahl.waehlen(welt, patchNr(0))` mit
   `patchNr(0) == nullptr` - das waehlt die ganze worldspawn als Entitaet.
3. Return im Patch-Dialog (`patchCreatePlane`) loeschte die gewaehlte worldspawn; `welt()` liefert danach `nullptr`.
4. `patchNr` las `w->kinder()` ohne Pruefung (Versatz 0x40 = `kinder()` in `Entitaet`) - Absturz.

**Behebung (nur Testcode).** `gui/selbsttest_karte1bis2.inc`: `patchNr`/`patchZahl` pruefen `welt()`; "nur den Zylinder waehlen",
"nur den Schneider waehlen", `nurPinselWaehlen` waehlen nur, was da ist (sonst FEHLER); jede Pruefung nach einem Klick, die einen Pinsel, ein
Patch oder das Licht liest, prueft erst, dass es da ist (`patchNr(0)->`, `pinsel()->` in Stufe 1b, Texturen, Filter, Ebenen;
`lichtEntitaet()->` ueber `lichtSichtbar`/`lichtSchicht`); `pinselSichtbar(i)` meldet einen fehlenden Pinsel als FEHLER (auch fuer
`!pinselSichtbar`); `grenzenVon`/`pinselGrenzen`/`flaechenVon` nehmen an der Stelle eines Patches keinen Pinsel an (static_pointer_cast).
Dasselbe Muster: `gui/selbsttest_karte9.inc` (Verbund: `vbGruppe(0)->` nach drei Menueklicks), `gui/selbsttest_ent2.inc` (`aendern` ohne
Sequenz).

**Teil 0b (PRUEF2).** `gui/selbsttest_vorschau_b.inc` `antworteNein`: die Notbremse (200 Versuche, dann ohne Speichern beenden) zaehlte
nur die Fragen des Programms. Im Rot-Stand (Teil 0 drin, View-Menue noch zu hoch) kam beim Beenden der Klick auf "Discard" der Frage
"Exit Radiant" des Karten-Editors nicht an, der Test klickte 18 889 Mal ins Leere bis zur Zeitgrenze. Jetzt zaehlt die Frage mit
(schliesst sie und setzt `beendenBeantwortet`).

**Rot/Gruen.** Siehe Tabelle "Rot/Gruen" unten.

## Funde der Pruefung (S1-S7, B, C)

Die Liste mit Datei:Zeile (Stand a31779d56), Schwere und Stand steht im Plan `JKStudio_Uebergabe\plaene\codepruefung_seit_rc613.md`,
Abschnitt "PRUEF2111". Kurz: behoben F1-F5 (unten), an main U1 (View-Menue hoeher als der Laptop-Schirm, Entscheidung) und U2 (Abriss
wird in jedem Bild verkleinert: Protokollzeile und Zwischensichern je Bild), Befunde B1-B12 (N bzw. M ohne roten Beleg).

Gelesen: S1 Rest (Fenster des Starters, nachplatz.h, update.h); S2 (cwwerkzeuge, cwimport, Optimierer-Oberflaeche und -Faden, optimierer_cw
in Teilen, Diffs von optimierer_pruefen, dialoge, geoimport, bau, baupause); S3 Stichprobe; S4 Zustand und Merker je Modul; S5 ganz;
S6/S7 Stichprobe; B Stichprobe MD9OD und Zeitleiste; C alle freien Dateien (Tabelle im Plan), die Dateien von TEMPO und KAMPF nur
Stichprobe. Schreibstellen in allen seit 73c18113f geaenderten Dateien: daher F3-F5 und B1/B12.

## F1 - stand.json ohne gueltiges UTF-8 (Karten-Editor, angehaltener Bau)

`src/karte/baupause.cpp:188-218` `bauPauseAusText` nahm Stamm, Karte, Kartendatei und Befehle ungeprueft; sie werden Pfade (`pfadAus`, :36,
`fs::path` aus `std::u8string`). Ein Text, der kein gueltiges UTF-8 ist (ein halbes Ersatzpaar, wie es `"\ud800"` im JSON ergibt; eine
ueberlange Form; ein abgeschnittenes Zeichen), liess `bauPausePruefen` (:335-347, `pfadGleich`/`bauBefehlProgramm`) und `pauseAlterOrt`
(`gui/app_karte_bau.cpp:2674-2678`) im Hauptfaden `std::system_error` werfen, sobald das Fenster "Bauen fortsetzen" aufging. Behebung:
`gueltigesUtf8` (RFC 3629) in `bauPauseAusText` - sonst ist es kein Stand. Probe: ctest karte_bau, neuer Fall (drei Bytefolgen in Befehl,
Stamm und Karte).

## F2 - utf8Pfad liess Folgen durch, die nur wie UTF-8 aussehen

`include/bhed/utf8pfad.h:16-30`: die Pruefung kannte nur die Laenge der Folge, nicht den Bereich des zweiten Bytes. ED A0 80 (halbes
Ersatzpaar), E0 80 AF und F0 80 80 AF (ueberlang), F4 90 80 80 (ueber U+10FFFF) galten als UTF-8, `std::filesystem` warf beim Umwandeln.
Behebung: zweites Byte nach E0 (A0..BF), ED (80..9F), F0 (90..BF), F4 (80..8F) - sonst Latin-1 wie bisher. Gueltiges UTF-8 gibt denselben
Pfad wie vorher. Probe: ctest programmordner, sechs neue Faelle.

## F3 - Karte speichern (karteSpeichern)

`src/karte/kartenformat.cpp:990-1012`: wie NRC (.map -> .bak umbenennen, neue Karte direkt schreiben), Ergebnis der Zustand des Stroms VOR
dem Schliessen. Ein Fehler beim Leeren des Puffers (volles Laufwerk, Netzlaufwerk weg) blieb "success" mit halber Karte, ein Fehler mitten im
Schreiben liess eine halbe Karte zurueck (die vorige nur als .bak). Behebung (Abweichung von NRC, Memory "keine NRC-Fehler uebernehmen"):
.bak als Kopie der bisherigen Karte (dasselbe Ergebnis wie das Umbenennen), dann `bhed::sicherSchreiben`. Eine Verknuepfung bekommt wie
bisher keine .bak, geschrieben wird ihr Ziel. Probe: ctest karte_rundlauf mit `sicherSchreibenFehlerEinbauen` 1/2/3.

## F4 - Menue-Editor speichern (schreibeDatei)

`gui/app_menue.cpp:1107-1116`: dasselbe Muster wie spew/schreibe bis rc608 (Fund F5): Speichern, Projekt, Sicherung, Paketdateien. Das
Menue galt danach als gespeichert. Behebung: `sicherSchreiben`. Probe: Selbsttest menueloeschen (ME2), neuer Schritt mit Fehler beim
Schliessen.

## F5 - Save selected, Save region, Autosave (dateiSchreibenMitMeldung)

`gui/app_karte.cpp:304-316`: wie NRC direkt geschrieben, Ergebnis vor dem Schliessen. Behebung: `sicherSchreiben`, die Konsolenzeilen wie
NRC. Probe: Selbsttest ke_grund (Stufe 2, Save selected), neuer Schritt mit Fehler beim Schliessen.

## Menue (Entscheidung main 21.11.): M1 Untermenue, M2 Hoehe begrenzt, M3 Protokoll

- **M1** `gui/app_karte_menue.cpp` (View, nach Undo history): Show motion, Show weather, Glow und Effects as in game im Untermenue
  "Real-time view" (`KeEchtMenue`, neuer Text in sechs Sprachen, `tools/i18n_tester1811.py`, `gen_i18n.py`); das Rechtsklick-Menue der
  Kamera behaelt sie direkt. Helfer: `src/hilfe.cpp` nennt alle vier unter `KeLView>KeEchtMenue>...` (bisher nur Glow und Effekte, ohne
  Untermenue). Handbuch: 28 Stellen in `inhalt_karte7.py`, `inhalt_r3.py`, `inhalt_es.py`, `inhalt_cs.py` ("{{KeLView}} > {{KeEchtMenue}} >
  ..."). Selbsttest: `selbsttest_echtglow.inc` klickt erst ins Untermenue; Fotos: View 292 x 683 (bisher 755).
- **M2** `gui/ui_menue.cpp` `ui::hoeheBegrenzen` (vor `ui::menue`, `ui::popup*`, `qtPopupAnfang`, `qtMenueAnfang` im Stil von NRC und
  vor dem Abriss): hoechstens die Arbeitsflaeche (unter der Leiste fuer ein Menue der Leiste), der Rest rollt; Abrisse ohne
  `NoScrollbar`/`NoScrollWithMouse`. Stil von NRC: `arbeitsHoehe` in `gui/app_karte_qtmenue.cpp` - QMenu-Spalten bis zur Arbeitsflaeche
  unter der Leiste statt bis zur ganzen Bildschirmhoehe (Abweichung von Qt: ImGui laesst Popups nur in der Arbeitsflaeche zu).
  Selbsttest (Fotos, Lauf ke_karte Gruppe fotos): jedes der 38 Menues ganz in der Arbeitsflaeche, ein Menue der Leiste darunter.
- **M3** `gui/fenster_dock.cpp:129-190`: dieselbe Korrektur eines Fensters wird nur einmal gemeldet und gemerkt.
- **M4** (PRUEF2, Auftrag main 21.11.: "das View-Menue passt ganz auf 1920x1080 bei 125 %"): nur die eigenen Eintraege am Ende von View
  weiter zusammengefasst - NRCs Teil bleibt wie NRC (shank 21.10.: Reihenfolge und Gruppierung aller Menues wie NRC; "Toggle" und
  "Hide/Show" gibt es nur im alten NetRadiant/GtkRadiant, NRC hat sie flach). Target game, Theme, Language, Interface Scale, Toolbar
  Button Size im Untermenue "Program settings" (`KeProgMenue`, neuer Text in sechs Sprachen, `tools/i18n_tester1811.py`); das
  Untermenue "Test figure" am Ende von "Map tools (JK Studio)" neben der Sprung- und Platzpruefung. View: 333 + 7 + 8 * 24 + 7 + 24 =
  **563** logische Punkte (nach M1 683, davor 755). Hinweis zur Rechnung: bei 125 % rundet Qt den Massstab auf 1 (QHighDpiScaling,
  Round; `ke::massstab()`), View ist dort also 563 Bildpunkte hoch (nach M1 schon 683 < 1040); bei 150 % ist der Massstab 2: 1126
  Bildpunkte, passt jetzt auf den 1600 Punkte hohen Laptop-Schirm (Arbeitsflaeche 1480) ohne Spalten. Rechnet man linear (1,25/0,75),
  waeren es 938 + Leiste - passt auch. Handbuch: `inhalt_karte6.py` (Abschnitt Programm-Einstellungen in View, Knopfgroesse,
  Skalierung, je vier Sprachen), `inhalt_es.py`, `inhalt_cs.py`, `inhalt_cwimport.py` (sechs Sprachen); Selbsttests: `selbsttest_karte7.inc`
  (Stufe 7/6b oeffnet Program settings), `selbsttest_cwimport.inc` (View > Map tools > Testfigur), Hoehe von View in `selbsttest_karte3bis5.inc`.
  Helfer: die verschobenen Eintraege standen nicht im Ortskatalog (nur die Echtzeit-Schalter, M1) - unveraendert.
- Betroffene Handbuchbilder (nicht neu aufgenommen): `karteneditor_menu_View` (Foto des View-Menues), dazu jedes Bild mit offenem
  View-Menue des Karten-Editors: in `gui/selbsttest_handbuch.inc` `h_karteneditor_menue`, `h_karte7_view` ("View mit den
  Programm-Einstellungen" - fuer das Bild jetzt zusaetzlich "Program settings" oeffnen), `h_karte8b_menue`.

## Rot/Gruen (PRUEF2, 21.11., D3D12 wenn nicht anders genannt; Laufordner `Y:\werkzeuge\pruef2111\laeufe`)

| Punkt | Rot | Gruen |
|---|---|---|
| Teil 0 | `rot0` ke_grund (a31779d56): Absturz 0xC0000005 nach "Pruefe Return: Ebene 3x3 statt des Zylinders", 281 OK, 11 707 von 15 214 Zeilen "verkleinert" | `rot2a` ke_grund (Rot-Stand mit Teil 0): kein Absturz, Return-Pruefung ueberstanden, FEHLER-Zeilen statt Absturz |
| Teil 0b | `rot2a` ke_grund: 18 889 Zeilen "Klick Discard kam nicht an" beim Beenden, bis zur Zeitgrenze (von Hand beendet) | nur mittelbar: im Gruen-Stand kommt der Klick an (ke_grund 761 OK); der Notfallweg ist dieselbe Notbremse wie bei den Fragen des Programms |
| F1 | ctest karte_bau: 1 FEHL ("bauPausePruefen warf No mapping for the Unicode character") | ctest karte_bau gruen |
| F2 | ctest programmordner: 56 OK, 4 FEHLER (ED A0 80, E0 80 AF, F0 80 80 AF, F4 90 80 80 warfen) | gruen |
| F3 | ctest karte_rundlauf: 4 FEHL (Fehler beim Schreiben/Schliessen/Ersetzen meldet Erfolg, Karte veraendert; danach .bak/.tmp) | gruen |
| F4 | menueloeschen: 109 OK, 1 FEHLER ("Fehler beim Schliessen - Meldung 'nicht gespeichert', die Datei bleibt die alte") | menueloeschen 110 OK, 0 FEHLER |
| F5 | ke_grund: "Save selected mit Fehler - Datei veraendert, Konsole success" | ke_grund 761 OK, 0 FEHLER; unter D3D11 760 OK, 0 FEHLER |
| M1-M4 (U1) | ke_karte Gruppe fotos: 115 OK, 3 FEHLER - View 292 x 683 (war 755), View y 14..1524 und Build y 4..1596 nicht in der Arbeitsflaeche (erlaubt 37..1528) | ke_karte Gruppen cwimport,fotos: 141 OK, 0 FEHLER - View y 42..1168 (563 x 2), Build zweispaltig y 42..1490; ke_licht Gruppe stufe7 (Program settings) 86 OK; mb_klein2 27 OK; ke_echtglow (Glow-Schalter ueber das Untermenue Real-time view) 36 OK, 0 FEHLER |
| M3 (U2) | rot0: 11 707 Zeilen "verkleinert" | ke_grund: 0 Zeilen "verkleinert" (9 148 Zeilen im ganzen Detailprotokoll) |

Lints (`hauptchat_lints.py`): 0 von 33 rot. ctest -j8 im eigenen Bauordner: 295 von 295 gruen (Stand e5aaf984b auf a31779d56; nach dem Umsetzen auf karte1 siehe unten). `gen_i18n.py` und `gen_hilfe_orte.py` ein
zweites Mal: ohne Unterschied (7165 Texte, 472 Orte).

Nach dem Umsetzen auf karte1 7f233427b (TEMPO; keine gemeinsame Datei): Vollbau ohne Warnung, ctest -j8 295 von 295 gruen, ke_grund
761 OK, menueloeschen 110 OK, ke_karte Gruppen cwimport,fotos 141 OK (je 0 FEHLER), Lints 0 von 33, `gen_i18n.py`/`gen_hilfe_orte.py`
ohne Unterschied. Menuefotos gegen den Rot-Lauf: im Rechteck jedes Menues bitgleich (Edit, Modify geprueft), nur View und seine
Untermenues sitzen tiefer (unter der Leiste statt darueber).

## Changelog

#### English
- Map editor and menu editor: when saving fails (for example on a full drive), the program says so and the file on disk stays as it was. Before, a failure while closing the file still said "saved" and left half a map or menu behind.
- Map editor: Show motion, Show weather, Glow and Effects as in game are now in the submenu View > Real-time view, Target game, Theme, Language, Interface Scale and Toolbar Button Size in View > Program settings, and the test figure in View > Map tools (JK Studio) - the View menu fits on a 1920 x 1080 screen again. Menus and popups taller than the screen stay on it and scroll instead of covering the menu bar.
- A paused build or a file name that is not valid UTF-8 no longer crashes the program.

#### Deutsch
- Karten-Editor und Menü-Editor: Scheitert das Speichern (etwa bei vollem Laufwerk), sagt das Programm es, und die Datei auf der Platte bleibt, wie sie war. Bisher hieß ein Fehler beim Schließen der Datei trotzdem „gespeichert“, und eine halbe Karte bzw. ein halbes Menü blieb zurück.
- Karten-Editor: „Bewegung zeigen“, „Wetter zeigen“, „Glow“ und „Effekte wie im Spiel“ stehen jetzt im Untermenü View > Echtzeit-Ansicht, Zielspiel, Farbgebung, Sprache, Bedienoberfläche skalieren und Knopfgröße der Werkzeugleisten in View > Programm-Einstellungen und die Testfigur in View > Karten-Werkzeuge (JK Studio) - das View-Menü passt wieder auf einen Bildschirm mit 1920 x 1080. Menüs und Popups, die höher als der Bildschirm sind, bleiben darauf und rollen, statt die Menüleiste zu verdecken.
- Ein angehaltener Bau oder ein Dateiname, der kein gültiges UTF-8 ist, bringt das Programm nicht mehr zum Absturz.

#### 中文
- 地图编辑器和菜单编辑器:保存失败时(例如磁盘已满),程序会提示,磁盘上的文件保持原样。此前关闭文件时出错仍显示“已保存”,并留下半个地图或菜单。
- 地图编辑器:“显示运动”“显示天气”“Glow”和“效果如游戏中”现在位于子菜单“视图 > 实时视图”中;目标游戏、主题、语言、界面缩放和工具栏按钮大小位于“视图 > 程序设置”,测试人物位于“视图 > 地图工具(JK Studio)”——视图菜单又能完整显示在 1920 x 1080 的屏幕上。比屏幕更高的菜单和弹出窗口会留在屏幕内并可滚动,不再遮住菜单栏。
- 已暂停的编译或不是有效 UTF-8 的文件名不再导致程序崩溃。

#### 日本語
- マップエディターとメニューエディター: 保存に失敗したとき(ドライブがいっぱいの場合など)、プログラムがそれを知らせ、ディスク上のファイルは元のままです。これまではファイルを閉じる際のエラーでも「保存しました」と表示され、半分のマップやメニューが残っていました。
- マップエディター: 「動きを表示」「天候を表示」「Glow」「ゲームと同じエフェクト」はサブメニュー「表示 > リアルタイムビュー」に、対象ゲーム・テーマ・言語・UI の拡大率・ツールバーのボタンサイズは「表示 > プログラム設定」に、テストフィギュアは「表示 > マップツール(JK Studio)」に移りました。表示メニューは 1920 x 1080 の画面に再び収まります。画面より高いメニューやポップアップは画面内に収まってスクロールし、メニューバーを覆いません。
- 一時停止したビルドや、有効な UTF-8 でないファイル名でプログラムがクラッシュすることはなくなりました。

#### Español
- Editor de mapas y editor de menús: si falla el guardado (por ejemplo, con el disco lleno), el programa lo indica y el archivo en el disco queda como estaba. Antes, un error al cerrar el archivo seguía diciendo «guardado» y dejaba medio mapa o medio menú.
- Editor de mapas: «Mostrar movimiento», «Mostrar el tiempo», «Glow» y «Efectos como en el juego» están ahora en el submenú Vista > Vista en tiempo real; Juego de destino, Tema, Idioma, Escala de la interfaz y Tamaño de los botones de las barras en Vista > Ajustes del programa, y la figura de prueba en Vista > Herramientas de mapa (JK Studio): el menú Vista vuelve a caber en una pantalla de 1920 x 1080. Los menús y ventanas emergentes más altos que la pantalla se quedan en ella y se desplazan en lugar de tapar la barra de menús.
- Una compilación en pausa o un nombre de archivo que no es UTF-8 válido ya no bloquean el programa.

#### Čeština
- Editor map a editor menu: když se uložení nepodaří (například na plném disku), program to oznámí a soubor na disku zůstane, jaký byl. Dříve chyba při zavírání souboru přesto hlásila „uloženo“ a zůstala polovina mapy či menu.
- Editor map: „Zobrazit pohyb“, „Zobrazit počasí“, „Glow“ a „Efekty jako ve hře“ jsou nyní v podnabídce Zobrazení > Pohled v reálném čase, cílová hra, motiv, jazyk, měřítko rozhraní a velikost tlačítek panelů nástrojů v Zobrazení > Nastavení programu a testovací postava v Zobrazení > Nástroje map (JK Studio) - nabídka Zobrazení se opět vejde na obrazovku 1920 x 1080. Nabídky a vyskakovací okna vyšší než obrazovka na ní zůstanou a posouvají se, místo aby zakryla řádek nabídek.
- Pozastavené sestavení nebo název souboru, který není platné UTF-8, už program neshodí.
