# TEMPO7 (28.11.): kleine Tempo-Reste aus TEMPO6

Auftrag vom Hauptchat (von shank am 28.11. freigegeben: "Kleine Tempo-Reste"): die drei offenen Punkte aus TEMPO6
(`docs/intern/NOTIZEN_tempo5_2111.md`, Abschnitt 6.7), jeweils bei gleichem Bild und gleichen Dateien; lohnt ein Punkt nach der Messung
nicht, wird er nicht gebaut, sondern mit Zahlen begruendet. Worktree `Y:\p_ap5`, Zweig `p_tempo7`, Basis karte1 6bb18fc73, umgesetzt auf
6715cf08f und 097c8349d. Werkzeuge `Y:\werkzeuge\tempo` (Dateien `t7_*`, `UEBERGABE.md` Abschnitt "TEMPO7 ab 28.11."). Ein Agent (Opus 5.5) von
mehreren parallel.

| Punkt | Ergebnis |
|---|---|
| 1 Viele Vorschaubilder in einem Bild anlegen | gebaut: Zeitbudget je Bild (Frame) im Bildlager |
| 2 Bildlager::holen je Vorschaubild | gemessen, nicht gebaut: 3-10 us je Bild, unter der Messgenauigkeit |
| 3 Mission-Tab "Modelle" filtert jedes Bild | gebaut: Treffer bleiben, bis sich Liste oder Suche aendern |

Schalter fuer rot im selben Programm: `BHED_TEMPO7_VORHER` mit den Buchstaben a (Bildlager ohne Budget) und m (Mission filtert jedes
Bild), `gui/karte_tempo7.h`, Zaehler dort. Selbsttests: `ke_tempo5` (Zeilen "TEMPO7 ...", Karte aus `TR_TEMPO5_KARTE`, wie bei TEMPO5/6
die Ersatzkarte der Testerkarte im Werkzeugordner - nie im Repo) und `modellsetzen` (Teil TEMPO7, allein mit `BHED_M0_NUR=tempo7`; fuer
die Mission-Vorschau nur JKA: `TR_CFG=...behaved_jaorig.cfg`, `BHED_M0_KARTE=t1_inter`).

## 1. Viele neue Vorschaubilder in einem Bild anlegen (Punkt 1)

### Ursache (Datei:Zeile im Stand 6bb18fc73)
- `gui/app_karte_cam.cpp:410-481` Bildlager::abholen legt im Hauptfaden jedes Bild, das die Arbeitsfaeden fertig haben, sofort auf der
  Grafikkarte an (`kartegpu::bildAnlegenStufen`, CreateTexture2D mit allen Stufen; das Geraet ist im Hauptfaden zu Hause). Kommen viele
  zugleich - Show All im Texturbrowser, der erste Buchstabe im Filter, das Oeffnen einer Karte -, entstehen sie alle im selben Bild.

### Nachgestellt (rot = heute, `BHED_TEMPO7_VORHER=a` im selben Programm; Messung A unter der Messsperre 08:12-08:16, ke_tempo5 Teil
texsuche, Ersatzkarte, 1381 Shader, D3D12; n = gruen, r = rot, je zwei Laeufe im Wechsel)
| Stelle | r1 | r2 |
|---|---|---|
| Show All (40 neue Vorschaubilder): angelegt in Bildern / hoechstens je Bild | 40 in 1 / 23,5 ms | 40 in 1 / 29,5 ms |
| ... Prozessor der Bilder nach dem Tastendruck (das erste ist Show All selbst) | 21,7 24,9 1,1 | 19,7 31,4 1,1 |
| erster Buchstabe 'w' (31 neue): angelegt in Bildern / hoechstens je Bild | 31 in 7 / 89,0 ms | 31 in 13 / 13,1 ms |
| ... laengstes Bild | 91,2 ms | 15,8 ms |
Das Anlegen eines Bildes kostet 0,2-1 ms, das erste in einem Bild oft 1,6-3,2 ms, einzelne bis ~4,7 ms (Protokoll je Bild mit
`BHED_TEMPO7_ANLEGEN_LOG=1`); wie viele zugleich fertig werden, haengt vom Tempo der Arbeitsfaeden ab - daher die Streuung von r1/r2.

### Behebung (`gui/app_karte_cam.cpp` Bildlager::abholen, `gui/karte_tempo7.h`)
- Fertige Bilder warten in `m_bereit` in der Folge, in der sie fertig wurden. Je Bild (ImGui::GetFrameCount) wird ueber alle Aufrufe
  von abholen hoechstens ein Zeitbudget lang angelegt und mindestens eines; der Rest kommt im naechsten Bild dran. Bis dahin bleibt
  `fertig()` falsch - die Hauptschleife bleibt wach, Wartende (Selbsttests, Fotos) warten wie bisher, bis alles da ist. Jeder Aufrufer
  von abholen ruft je Bild (Texturbrowser, Kamera, Texturliste, Modell-Browser, Selbsttests) - keiner wartet innerhalb eines Bilds.
- Das Budget: ein halbes Bild des Bildschirms, zwischen 4 und 8 ms (60 Hz: 8 ms, ab 120 Hz: 4 ms). Als Abstand des Bildschirms gilt das
  kuerzeste der letzten 120 Bilder (ImGuiIO::DeltaTime). Erster Versuch mit dem Abstand des letzten Bilds: in den langen Bildern des
  Anlegens hob sich das Budget selbst auf 8 ms (Protokoll d4g_). `BHED_TEMPO7_ANLEGEN_MS` setzt es fest.
- Was gleich bleibt: dieselbe Rechnung, dieselben Daten, dieselbe Folge des Anlegens; nur einige Bilder erscheinen ein paar Bilder
  spaeter (wie bisher, wenn die Arbeitsfaeden langsamer sind). Wer auf ein angekommenes Bild reagiert (3b-Fix der Lichtfarben,
  Modell-Browser), sieht die Ankuenfte ueber mehr Bilder verteilt: "Lichter neu gesammelt nach Bildern" im Teil echt (Messung B) 0 rot und gruen.
- Was es kostet: das erste Anlegen eines Bilds ist teurer als die folgenden (oben), verteilt auf mehr Bilder steigt die Summe des
  Anlegens (Show All in Messung C: 24,4/32,3 ms in einem Bild gegen 31,7/38,1 ms verteilt).

### Messung C (Endstand exe_neu6 auf karte1 097c8349d; allein unter der Messsperre 09:24-09:28, im Wechsel n r n r, rot = a)
| Stelle | n1 | r1 | n2 | r2 |
|---|---|---|---|---|
| Show All (40 neue): angelegt in Bildern / hoechstens je Bild | 40 in 8 / 8,1 ms | 40 in 1 / 32,3 ms | 40 in 7 / 7,9 ms | 40 in 1 / 24,4 ms |
| ... Prozessor der Bilder 2-4 nach der Handlung (2: Lage der 1381 Shader) | 19,2 5,7 6,3 | 18,6 34,9 1,6 | 32,9 5,3 5,3 | 18,9 25,8 1,3 |
| ... Anlegen zusammen | 38,1 ms | 32,3 ms | 31,7 ms | 24,4 ms |
| erster Buchstabe 'w' (31 neue): angelegt in Bildern / hoechstens je Bild | 31 in 12 / 5,6 ms | 31 in 14 / 4,4 ms | 31 in 12 / 5,6 ms | 31 in 10 / 64,3 ms |
| ... laengstes Bild / ruhig nach | 30,9 / 239 ms | 7,0 / 254 ms | 16,5 / 217 ms | 65,8 / 184 ms |
| Bilder mit mehr als 4 / 8 / 16 ms Anlegen (Show All + 'w') | 13 / 1 / 0 | 4 / 1 / 1 | 10 / 0 / 0 | 2 / 2 / 2 |
- Das Anlegen je Bild bleibt beim Budget (4 ms) plus hoechstens einem Bild: gruen hoechstens 5,6-8,1 ms, rot bis 24-64 ms in einem Bild.
  Die laengsten Bilder gruen (30,9 / 16,5 ms bei 'w') hatten 5,6 ms Anlegen - der Rest ist anderes (Last der anderen Agenten, die Lage
  der Shader); rot hatte das Anlegen selbst 64 ms in einem Bild.
- Bis alles da ist (ruhig) dauert es gleich lang (217-254 ms gegen 184-254 ms); das Anlegen zusammen kostet verteilt 3-14 ms mehr (das
  erste Anlegen je Bild ist teurer).
- Bei 240 Hz (dieser Rechner) gilt 4 ms; bei 60 Hz waeren es 8 ms je Bild.

### Gleiches Bild
- Texturbrowser: Lage (TEMPO5-Pruefsumme) und alle Stufen aller sichtbaren Vorschaubilder von der Grafikkarte (TEMPO7-Pruefsumme) rot =
  gruen in allen Laeufen: karte 'w' 27 Bilder 1cc463ca816c604c, karte 'wall' 13 dfb21f929174a59b, viele 42 Bilder 329 Stufen
  606096a6911e0c55, viele 'w' 32 Bilder 81d7c60805efc98a, viele 'wall' 21 Bilder c3cb7d08e4e19f4f; Lage c4ef3282553db4ea /
  ef92a8b10f33327d / 781d225604099204 wie bei TEMPO5/6.
- Kamera, 2D, Modell-Browser, Auswahl (ke_tempo5 mit Probe und msaa1, Endstand): Fotos = TEMPO5/6 (Kamera 841d57dcb8eb4043 /
  6681c9572d0fac97, 2D 89ccc133b72d6318 / 391afd6fd7503109, Modell-Browser 8436df538de9a703, Auswahl 2ad9dffc1ff2ca71 / aa19e000d944d682);
  alle 22 Pruefsummen des Laufs gruen = rot (BHED_TEMPO7_VORHER=am). Die Summen des Asset-Browsers sind andere als bei TEMPO6, weil
  seine Liste jetzt 27 545 statt 27 267 Eintraege hat - rot = gruen.
- ke_tempo (Echtzeit-Licht, BHED_TEMPO_SUMME=1, BHED_TEMPO_MSAA1=1) unter D3D12 und D3D11: alle 31 Pruefsummen = Erwartung (TEMPO5/6).
- D3D11 ke_tempo5: Vorschaubilder aller Stufen, Lage, Auswahl und Fotos wie unter D3D12; Modell-Browser 2f54db788e02cf39 (D3D11 mit
  Mehrfachabtastung 8, wie bei TEMPO6).

## 2. Bildlager::holen je Vorschaubild (Punkt 2) - gemessen, nicht gebaut

- TEMPO6 sah `Bildlager::holen` mit ~2,5 % beim Rollen (Profil vor TEMPO6). Darin waren die Aufrufe der Kamera je Stapel und Bild, die
  TEMPO6 (Massnahme k) seitdem merkt. Heute ruft beim Rollen nur noch der Texturbrowser holen je sichtbarem Vorschaubild.
- Messung (Schritt "TEMPO7 holen je Vorschaubild": texturBild fuer alle 39 sichtbaren, 2000 Runden; Messung A unter der Sperre):
  0,075-0,267 us je Aufruf, also 3-10 us je Bild bei einem Bild von ~0,9-1,4 ms Prozessor (p50 beim Rollen) - 0,3-1 %.
- Probe einer Behebung (gebaut und gemessen, dann wieder entfernt): der Schluessel in einem bleibenden Puffer statt klein() mit den
  Endungen, Suche ueber eine Streutabelle auf die Eintraege von m_bilder (Probe: 329 708 Vergleiche, 0 Abweichungen). Je Aufruf
  0,075/0,103 us statt 0,162/0,267 us - je Bild 3-7 us weniger. Prozessor beim Rollen p50 n 0,94/0,89 ms, r 0,89/1,42 ms: das Rauschen
  zwischen zwei Laeufen (bis 0,5 ms) ist hundertmal groesser.
- Im Echtzeit-Licht (Teil `echt`, Kamera wie das Spiel, ~242 holen je Bild ueber die Fassung des Spiels; Messung B 08:21-08:25):
  Prozessor p50 n 2,29 ms, r 2,16 ms - auch dort nicht messbar (rechnerisch 20-40 us je Bild).
- Darum nicht gebaut: `holen` steht Zeichen fuer Zeichen wie in karte1. Die Messung "TEMPO7 holen je Vorschaubild" bleibt im Selbsttest.

## 3. Mission-Tab, Fenster "Modelle" (Punkt 3)

### Ursache (Datei:Zeile im Stand 6bb18fc73)
- `gui/app_modellsetzen.cpp:282` drawModellFenster: jedes Bild `modellBrowserTreffer(g_app->modellSuche)` - `modellsetzen::modellSuche`
  (`src/modellsetzen.cpp:295`) geht ueber alle .md3 der Spielordner und macht fuer jedes eine Kopie des Pfads in Kleinbuchstaben, auch
  ohne Tastendruck.

### Behebung
- Die Treffer bleiben, bis die Liste neu gebaut wird (`modellBrowserListe` zaehlt jeden Neubau) oder die Suche sich aendert - dann derselbe
  Filterlauf wie bisher. Zuerst die Liste, dann die Treffer (ein Neubau im selben Bild gilt wie bisher sofort). `BHED_TEMPO7_VORHER=m`
  filtert wie bisher jedes Bild.

### Rot/Gruen und Messung (Messung B unter der Sperre 08:21-08:25, modellsetzen Teil TEMPO7, JKA t1_inter, 595 .md3)
| | n1 | r1 | n2 | r2 |
|---|---|---|---|---|
| Fenster offen, still (128 Bilder mit dem Schritt davor): Filterlaeufe / gemerkt | 0 / 128 | 128 / 0 | 0 / 128 | 128 / 0 |
| ... Prozessor je Bild p50 / Mittel | 0,776 / 0,851 | 0,880 / 0,928 | 0,615 / 0,680 | 0,678 / 0,738 ms |
| 13 Tastendruecke "factory crate" (186 Bilder): Filterlaeufe | 13 | 186 | 13 | 186 |
| ein Filterlauf: Suche leer / "factory crate" | 45,6 / 94,5 us | 47,5 / 59,9 us | 43,8 / 58,7 us | 40,7 / 56,9 us |
| Treffer (Pruefsumme der Pfade): leer / "factory crate" | 595 023e0b0e3ae78cf1 / 7 5214ddb78f83380e | gleich | gleich | gleich |
- Je Bild spart das Fenster einen Filterlauf: unter JKA ~45-95 us (6-12 % eines Bilds des Mission-Tabs von ~0,7 ms), mit Movie Duels
  (1253 .md3 dazu) etwa das Dreifache. Im Selbsttest: das Fenster zeigt in jedem Stand dieselben Treffer wie ein neuer Filterlauf.

## 4. Gegenprobe (Endstand exe_neu6 = 3 Themen-Commits auf karte1 097c8349d)
- D3D12: ke_stufe8 48, ke_befehle 1667, ke_licht 162, ke_bau 624, ke_karte 397 (1 uebersprungen, Daten fehlen - wie bei TEMPO6), ke_grund
  762, kemd 14, texturliste 10, ke_echtziehen 21, grafik 22 - je 0 FEHLER; ke_tempo5 (Probe, msaa1) 8 OK, rot (BHED_TEMPO7_VORHER=am) 3 OK,
  je 0 FEHLER; ke_tempo (SUMME, MSAA1, Probe) 2 OK / 0 FEHLER, 31 Pruefsummen = Erwartung.
- D3D11 (BHED_D3D12=0): ke_tempo 1 OK (31 Pruefsummen = Erwartung), ke_tempo5 7 OK, grafik_d3d11 21 OK - je 0 FEHLER.
- Mission-Vorschau nur JKA (TR_CFG=behaved_jaorig.cfg, BHED_M0_KARTE=t1_inter): modellsetzen ganze Gruppe mit Teil TEMPO7 24 OK / 0 FEHLER.
- ctest -j8 im eigenen Bauordner (ALL_BUILD auf dem Endstand): 295 / 295 gruen. Lints 0 von 33 rot; gen_i18n.py und gen_hilfe_orte.py ohne
  Unterschied (keine neuen Texte).
- Handbuchbilder: keine betroffen (das Bild des Texturbrowsers ist dasselbe, sobald die Bilder da sind; das Fenster "Modelle" zeigt
  dasselbe).

## 5. Offen / Befunde am Rand (nicht gebaut)
- Show All im Selbsttest (12 Verzeichnisse der Karte, dann Show All, 1381 Shader): das Bild der Handlung selbst dauert 35-45 s im
  Hauptfaden (Laeufe t7m*, rot und gruen gleich) - nicht Teil dieses Auftrags, gemeldet.
- Das erste Anlegen eines Bilds je Bild kostet im Abgeber von Direct3D 12 1,6-3,2 ms statt 0,2-1 ms (Protokoll d4g_) - ein Thema des
  Abgebers (gui/abgeber12_*), nicht des Bildlagers.
- Bildlager::holen im Echtzeit-Licht: ~242 Aufrufe je Bild ueber die Fassung des Spiels (spielLaden, spielGrundBild je Stapel und Bild) -
  einzeln nicht messbar (Abschnitt 2); ein Merken je Stapel wie TEMPO6 k fuer die Fassung des Spiels waere der Weg, wenn es je zaehlt.

## 6. Changelog (nur, was Nutzer merken)
- EN: Map editor: when many texture thumbnails arrive at once (Show All, the first letter in the texture filter), they go to the
  graphics card a few per frame instead of all in one frame - the editor no longer stalls for a moment, the thumbnails look the same.
  Mission tab: the Models window filters the model list only when the search or the list changes.
- DE: Karteneditor: kommen viele Vorschaubilder auf einmal (Show All, der erste Buchstabe im Texturfilter), gehen sie zu wenigen je Bild
  auf die Grafikkarte statt alle in einem Bild - der Editor stockt nicht mehr kurz, die Vorschaubilder sehen gleich aus. Mission-Tab: das
  Fenster "Modelle" filtert die Modellliste nur noch, wenn sich Suche oder Liste aendern.
- 中文：地图编辑器：当许多纹理缩略图同时到达时（Show All、纹理筛选中的第一个字母），它们会每帧少量地上传到显卡，而不是在一帧内全部上传——编辑器不再短暂卡顿，缩略图看起来完全相同。任务标签页：“模型”窗口只在搜索内容或列表变化时才筛选模型列表。
- 日本語：マップエディター：多数のテクスチャサムネイルが一度に届くとき（Show All、テクスチャフィルターの最初の1文字）、1フレームですべてではなく
  1フレームに数枚ずつグラフィックカードへ送られます。エディターが一瞬止まることはなくなり、サムネイルの見た目は同じです。ミッションタブ：「モデル」
  ウィンドウは検索内容かリストが変わったときだけモデル一覧を絞り込みます。
- ES: Editor de mapas: cuando llegan muchas miniaturas de texturas a la vez (Show All, la primera letra en el filtro de texturas), pasan a
  la tarjeta gráfica unas pocas por fotograma en lugar de todas en un solo fotograma: el editor ya no se detiene un instante y las
  miniaturas se ven igual. Pestaña Misión: la ventana Modelos solo filtra la lista de modelos cuando cambia la búsqueda o la lista.
- CS: Editor map: když najednou dorazí mnoho náhledů textur (Show All, první písmeno ve filtru textur), jdou na grafickou kartu po
  několika v každém snímku místo všech v jednom snímku - editor se už na okamžik nezasekne a náhledy vypadají stejně. Karta Mise: okno
  Modely filtruje seznam modelů jen tehdy, když se změní hledání nebo seznam.
