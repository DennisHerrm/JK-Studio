# OBJBRUSH (19.11.2026): „Import geometry as brushes“ an einer ganzen Karte

Auftrag: `auftrag_objbrush.md` (Hauptchat). Zweig `p_objbrush`, Basis karte1 9aa04d261.

## Die Testdaten (nicht im Repo)
Eine aus einem Spiel geholte Stadtkarte als .obj mit .mtl und neun Bildern. Sie und alles daraus Abgeleitete (Texturen, .map, Fotos)
liegen nur im Werkzeugordner und kommen nie ins Repo, ins Handbuch oder in ein Paket. Die Tests des Repos bauen ihre Fälle selbst.

Gezählt (Werkzeugordner, `analyse.py`):
- 41 369 Ecken, 65 427 Dreiecke, 50 Objekte, 6 Linienelemente, 10 Materialien, Y oben.
- Ausdehnung 256 × 22 × 300 Einheiten: ein Kachelraster von 2 Einheiten, Türen 1,3 × 2,1. Für Jedi Academy (Figur 64, Tür rund 100)
  passt ein Maßstab um 48 (Kachel 96, Tür 100).
- Kein Objekt ist ein geschlossenes Netz. Das Hauptnetz hat 63 702 Dreiecke; 57 Dreiecke liegen doppelt deckungsgleich.
- Die Bilder sind Atlanten (256 × 256, RGBA, Alpha nur 0 oder 255), die Texturkoordinaten liegen in 0..1; benachbarte Kacheln nutzen
  Felder des Atlas, an der Kachelkante springt die Abbildung.
- Die Dreiecke laufen verkehrt herum (im Uhrzeigersinn von außen): 99,97 % der waagerechten Fläche zeigt nach unten, obwohl Kisten
  auf dem Boden stehen und Decken darüber liegen (Y ist oben). Die Normalen der Datei sind aus dem Umlauf gerechnet und sagen nichts.

## Prüfweg
- `gui/selbsttest_objbrush.inc`, `BHED_EDITORTEST=objbrush` (Lauf `objbrush` in `tools/testrunde.py`):
  - Teil `eigen` (läuft immer): eine kleine Straße, die der Test selbst schreibt (.obj, .mtl, Atlas als .tga) - Umlauf verkehrt
    herum, Kacheln mit wechselnden Atlasfeldern, Zaun mit Löchern im Bild, geschlossene Kiste. Geprüft: Umlauf erkannt, Bild im
    Import-Ordner unter dem Shadernamen, Skript mit alphaFunc, 16 Kacheln = 16 Brushes, Texturkoordinaten des Editors gegen die
    Datei in Brush Primitives, axial und Valve 220, Farbe der Kachelmitte (Feld A, B, C), Rundlauf über die .map, ein Undo,
    „Alle Teile als“, „Längste Seite“.
  - Teil `aussen`: `BHED_OBJBRUSH_DATEI=<Pfad>` nimmt eine beliebige Datei von außen (kein Test hängt an ihr): Fenster mit seinen
    Vorgaben, Maßstab getippt, Vorschau, Insert, Optimierer, Bilder aus festen Kameras, Messung nach `<Lauf>/objbrush_bericht.txt`:
    Netz → Brushes (je Dreieck vier Proben: Loch, Abstand, Shader, Texturkoordinaten der Seite gegen die der Datei), Brushes → Netz,
    Anteil der Netzfläche in einem fremden Brush, Rundlauf, Bildzeit (auch ohne caulk, als Drahtmodell, mit Blick ins Leere).
- `kartegeoimport <datei> [skala] [auto|pinsel|clip]`: das Testprogramm von ctest karte_geoimport mit Argumenten liest eine Datei wie
  der Import und nennt je Teil Dreiecke, Ebenen, Brushes und Zeit - ohne Oberfläche.
- `karteobjbrush` (ctest karte_objbrush) stellt die Befunde mit eigenen kleinen Netzen nach; `karteobjbrush tempo <n> [loecher]` misst
  einen Boden aus n × n Kacheln. `kartemodellrueck` (ctest karte_modellrueck) prüft den Vieleck-Brush von Open .bsp.

## Befunde und Behebung

### B1 Laden blockierte die Oberfläche minutenlang
- Vorher (Fenster, Maßstab 48): Laden 479,5 s, alle Teile auf Brushes 292 s; Konsole 222,7 s, davon 218,5 s ein Teil mit einer
  Bodenebene aus 8 075 Dreiecken. Kein Fortschritt, kein Abbrechen.
- Ursache: `Bauer::prismen` ging je Ebene alle Paare von Vielecken durch und begann nach jedem Treffer von vorn. Ein Boden mit
  Lücken lässt sich nicht zu einem Rechteck zusammenlegen, dann wuchs die Zeit mit der dritten Potenz: 256 / 576 / 1 024 / 1 600 /
  2 304 Dreiecke → 4 / 35 / 181 / 681 / 2 004 ms. „Auto“ rechnete jeden offenen Teil doppelt (erst Brushes, dann Clip).
- Behebung: Nachbar je Kante aus einer Tabelle, jedes Vieleck wächst über seine Kanten; Auto rechnet offene Teile einmal; eine
  Klappliste rechnet nur ihre Zeile neu.
- Rot/Grün: `karteobjbrush` Boden 80 × 80: 1 662 ms → 28 ms; Boden 60 × 60 mit Löchern (6 400 Dreiecke): hochgerechnet 43 s → 18 ms.
  Die Karte in der Konsole: 222,7 s → 0,68 s.

### B2 Atlas: zusammengelegte Flächen zeigten das falsche Feld
- `prismen` legte Dreiecke einer Ebene zusammen, ohne auf die Texturkoordinaten zu sehen; die Seite bekam die Abbildung EINES
  Dreiecks.
- Behebung: zusammen kommt nur, was eine Brush-Seite zeigen kann - derselbe Shader und dieselbe affine Abbildung (`kStGleich`, ein
  Achtel Texel bei 256). Clip-Brushes tragen keine Textur, dort zählt nur die Form.
- Rot/Grün: `karteobjbrush` zwei Kacheln mit demselben Feld: 1 Brush, Fehler 0,5 → 2 Brushes, Fehler 0.
- Folge: die Karte hat 47 621 statt 24 152 Brushes (jede Kachel ihr eigener). Weniger ginge nur, wenn der Import den Atlas in
  Einzelbilder zerlegte (Vorschlag, nicht umgesetzt).

### B3 Texturmatrix in Brush Primitives und Valve 220 falsch
- `importEinfuegen` (und `vieleckPinsel` von Open .bsp) gaben die Projektion aus `texdefAusSt` an
  `Flaeche(p0, p1, p2, shader, projektion)`. Die erwartet die Brush-Primitives-Matrix im Maßstab der Texturgröße und teilt sie durch
  Breite und Höhe (`addScale`), und sie setzt die Achsen von Valve 220 zurück. Brush Primitives ist die Vorgabe neuer Karten: jede
  importierte Textur lag um die Bildgröße zu klein.
- Behebung: `Pinsel::ebeneAusSt` legt die Seite an und setzt die fertige Projektion danach (wie `eckenModusHuelle`). `texdefAusSt`
  und `Flaeche()` sind unverändert.
- Rot/Grün: `karteobjbrush` Fehler der st nach dem Einfügen axial / Brush Primitives / Valve 220: 0,0 / 0,498 / 0,5 → 0 / 0 / 0.
  Open .bsp: siehe `kartemodellrueck` (Werte im Abschnitt Messungen).

### B4 Keine Textur kam an
- `geoImportLaden` las die Datei aus dem Speicher: ohne .mtl, ohne Bilder. Der Import-Ordner blieb leer, alle Seiten zeigten das
  Ersatzbild.
- Behebung: Lesen von der Platte (`netzLesenDatei`); `karte::importBilder` benennt die Bilder (`<Vorsatz><datei>/<bild>`), liest
  Größe und Alpha; Insert legt sie unter dem Shadernamen in den Import-Ordner der Einstellungen (nie in einen Spielordner), gibt die
  Bildgrößen an `importEinfuegen` und liest den Suchpfad neu. Nutzt ein Dreieck Bildpunkte mit Alpha unter 128, bekommt der Shader
  einen Eintrag in `shaders/<datei>_import.shader` (alphaFunc GE128 mit Lightmap, alphashadow, trans).
- Nennt die Datei eine Textur, die fehlt, bleibt es bei Vorsatz + Materialname (wie bisher), das Fenster nennt die Zahl.

### B5 Umlauf verkehrt herum
- Behebung: `karte::umlaufRichtung` (geschlossene Teile: Vorzeichen des Volumens; offene: waagerechte Flächen, Böden zeigen nach
  oben). Beim Öffnen einer Datei setzt das Fenster „Flip winding“ selbst und sagt es. Ein geschlossenes Netz wird in jedem Fall
  nach seinem Volumen gerichtet (vorher: Brushes ohne Seiten).

### B6 Fenster für ganze Karten
- „Alle Teile als“, Summe der Brushes, Zeilen gleichen Namens mit Bild bzw. Material, kleinere Vorschau bei vielen Teilen,
  Draufsicht mit Maßbalken für flache Karten, „Längste Seite“ setzt den Maßstab, Tooltip am Maßstab.

### B7 Überlappungen
- Prismen zweier Flächen schnitten sich an jeder Außenkante im Eck (Optimierer: 54 923 Paare bei 24 152 Brushes).
- Behebung: Gehrung - mit der Umgebung (`karte::importUmgebung`: die Kanten aller Dreiecke des Netzes über die Teile hinweg)
  steht die Seite des Prismas an einer Außenkante auf der Winkelhalbierenden. Innenkanten, offene Ränder, Nachbarn derselben Ebene
  bleiben senkrecht.
- Rot/Grün: `karteobjbrush` Dach und Wand: ein Punkt im Eck lag in 2 Brushes → in genau einem. Karte: 25 721 Paare bei 47 652
  Brushes. Der Rest sind dünne Bauteile (beide Seiten modelliert, dünner als die Prismendicke 8) und Kanten, deren Nachbar anders
  unterteilt ist.

### B8 Bildzeit
- Die erste Messung (152 ms bei 24 152 Brushes, im Zwischenbericht) zählte in jedem Bild den Neuaufbau der Szene mit: der Prüfweg
  meldete die Karte je Bild als geändert. Getrennt gemessen (Lauf n6, 47 652 Brushes, 443 646 Dreiecke in 19 Stapeln):
  - Kamera drehen, nichts gewählt: 4,4 ms je Bild; ohne caulk, als Drahtmodell, einfarbig, mit Blick ins Leere je 4,1 bis 4,3 ms.
  - Neuaufbau der Szene, wie nach jeder Bearbeitung: 248 ms.
  - alles gewählt: 159 ms je Bild; alles wählen 8 ms, um einen Rasterschritt schieben 0,5 s, Undo 0,9 s.
- Das Zeichnen ist also nicht das Thema. Der Neuaufbau nach einer Änderung wächst mit der Zahl der Seiten (253 883, davon 206 231
  caulk: Rückseite und Ränder jedes Prismas) - das ist der Editor allgemein, nicht umgebaut. Der Import trägt die Seitenzahl bei;
  weniger ginge nur über weniger Brushes (Atlas zerlegen, siehe Offen).

### B9 q3map2 (-meta, ohne Licht)
- Eine Karte nur aus Detail-Brushes bricht q3map2 mit „Backwards tree volume“ ab (keine strukturelle Fläche). Jeder Import offener
  Netze ist ganz detail: die Karte braucht einen strukturellen Rahmen, bevor sie baut (ein Mapper setzt ohnehin einen Himmelskasten).
- Mit einem caulk-Kasten um die Karte, ohne Entity: Leck, die .bsp hat keine Zeichenflächen. Mit Kasten und info_player_start:
  21 bis 31 s (zwei Threads, unter Last), kein Leck, 47 658 Brushes, 551 367 Brushsides, 416 330 Ebenen, 19 952 Zeichenflächen,
  158 993 Ecken, .bsp 30 MB. Der Optimierer meldet keine Grenze als überschritten.
- q3map2 liest nur Skripte, die eine shaderlist.txt nennt (Jedi Academy bringt eine mit): das Skript des Imports kennt es nicht,
  alphashadow und trans der Shader `<shader>_a` wirken beim Bau nicht (im Spiel schon, es lädt alle Skripte). Eine eigene
  shaderlist.txt im Import-Ordner ist keine Lösung - der Editor lädt alle Skripte nur, solange es keine Liste gibt (im Lauf n6 zeigte
  das Modell damit „SHADER NOT FOUND“). Der Import legt das Bild deshalb ein zweites Mal als `<shader>_a.<endung>` ab; q3map2 findet es
  am Namen (vorher neun Warnungen „Couldn't find image for shader“, jetzt keine).

## Messungen
Vorher: Lauf v1 am Stand karte1 9aa04d261 (Maßstab 48, alle Teile als Brushes). Nachher: Lauf n6/n7 auf karte1 748e28386 (gleiche
Datei, gleiche Kameras). Zeiten sind unter Last gemessen (andere Agenten liefen) und nur der Größenordnung nach zu lesen.

| | vorher | nachher |
|---|---|---|
| Laden im Fenster (Oberfläche steht) | 479,5 s | 1,3 bis 1,5 s |
| alle Teile als Brushes (Vorschau) | 292 s | 1,0 s |
| Umrechnung in der Konsole | 222,7 s | 0,5 s |
| Umlauf | von Hand umzudrehen | erkannt |
| Bilder im Import-Ordner | 0 (alle Seiten Ersatzbild) | 9, alle Shader mit Bild |
| Brushes | 24 152 | 47 652 (jede Kachel mit eigener Abbildung) |
| entartete Brushes (Maßstab 1) | - | 0 (vor der Behebung 94) |
| Texturkoordinaten über 1 Texel daneben | 99,99 % der Fläche | 0,19 % (doppelt liegende Flächen der Datei) |
| Löcher | 0,00 % | 0,00 % |
| größter Abstand Netz - Seite | 0,125 | 0,125 |
| Netzfläche in fremdem Brush | 1,77 % | 1,41 % |
| Überlappungen (Optimierer, Paare) | 54 923 (2,3 je Brush) | 25 721 (0,5 je Brush) |
| Insert | 0,9 s | 2,1 s |
| Speichern / neu laden | 1,2 s (31 MB) / 1,75 s | 2,3 s (59 MB) / 2,8 s |
| Rundlauf je Seite | - | Ecken 0,00000, Texturkoordinaten höchstens 0,58 Texel (eine Seite über 0,5) |
| Neuaufbau der Szene | 152 ms (24 152 Brushes) | 248 ms (47 652 Brushes) |
| Kamera drehen | nicht getrennt gemessen | 4,4 ms je Bild |
| Open .bsp, st des Vieleck-Brushs in Brush Primitives | Fehler 0,0078 | 0 |

Vergleich Original (das Netz als misc_model, vom Editor gezeichnet) gegen Brushes (caulk ausgeblendet) aus acht Kameras:
`Y:\werkzeuge\objbrush\nachher\`.

Gegenprobe auf dem Endstand (Direct3D 12): objbrush, tutgeo, ke_karte grün; objbrush auch unter Direct3D 11. Lints 0 von 33.
ctest -j8 vor dem Umsetzen auf karte1 748e28386: 292 von 292 (karte_grenzen braucht BEHAVED_MD_QUELLEN auf dem Stand Update 9).

## Geänderte gemeinsame Dateien
`tools/gen_i18n.py`, `tools/i18n_sprache_es.py`, `tools/i18n_sprache_cs.py` (je zwei Zeilen: `tools/i18n_objbrush.py` eingehängt),
`include/bhed/i18n.h`, `src/i18n.cpp` (erzeugt), `tools/testrunde.py`, `tools/test_betroffen.py` (Lauf `objbrush`),
`gui/selbsttest.cpp` (Einbindung, Modus `objbrush`), `CMakeLists.txt` (Test `karte_objbrush`),
`tools/handbuch/inhalt_tutgeo.py` (ein Tipp im Tutorial k-geometrie; die HTML-Seiten erzeugt der Hauptchat).

## Handbuchbilder
`h_tut_geo_3`, `h_tut_geo_4` und `h_aseb_fenster` zeigen das Fenster „Geometry to brushes“: es hat jetzt die Zeile „Längste Seite“,
bei mehreren Teilen „Alle Teile als“ mit der Summe. Der Bildlauf braucht dafür nichts Neues (BHED_HB_NUR=tutgeo, aseb).

## Changelog (nur was Nutzer merken)
- en: Import geometry as brushes now works for whole levels: loading takes seconds instead of minutes, the textures of the file come
  along, texture alignment is right in every map format (it was wrong with Brush Primitives, the default), reversed winding is
  detected, and the window got "All parts as", "Longest side" and a top view. Open .bsp: texture alignment of recovered model
  faces fixed for Brush Primitives and Valve 220.
- de: „Geometrie als Brushes importieren“ taugt jetzt für ganze Level: Laden in Sekunden statt Minuten, die Texturen der Datei
  kommen mit, die Texturlage stimmt in jedem Kartenformat (mit Brush Primitives, der Vorgabe, war sie falsch), ein verkehrter Umlauf
  wird erkannt, und das Fenster hat „Alle Teile als“, „Längste Seite“ und eine Draufsicht. Open .bsp: Texturlage zurückgewonnener
  Modellflächen in Brush Primitives und Valve 220 behoben.
- zh: “将几何体导入为画刷”现在可用于整个关卡: 加载只需几秒而不是几分钟, 文件的纹理一并导入, 纹理对齐在每种地图格式下都正确
  (默认的 Brush Primitives 之前是错的), 能识别反向的环绕方向, 窗口新增“所有部件作为”“最长边”和俯视图。Open .bsp: 修复了
  Brush Primitives 和 Valve 220 下恢复的模型面的纹理对齐。
- ja: 「ジオメトリをブラシとして読み込む」がレベル全体で使えるようになりました: 読み込みは数分ではなく数秒、ファイルのテクスチャも
  一緒に取り込み、テクスチャの位置はどのマップ形式でも正しくなり (既定の Brush Primitives では誤っていました)、逆向きの巻き方向を
  検出し、ウィンドウに「すべての部品を」「最長辺」と上面図が加わりました。Open .bsp: 復元したモデル面のテクスチャ位置を
  Brush Primitives と Valve 220 で修正しました。
- es: Importar geometría como brushes sirve ahora para niveles enteros: carga en segundos en lugar de minutos, las texturas del
  archivo se importan, la alineación de texturas es correcta en todos los formatos de mapa (con Brush Primitives, el predeterminado,
  era errónea), se detecta el sentido invertido y la ventana tiene "Todas las partes como", "Lado más largo" y una vista superior.
  Open .bsp: corregida la alineación de texturas de las caras de modelo recuperadas en Brush Primitives y Valve 220.
- cs: Import geometrie jako brushů teď funguje i pro celé úrovně: načtení trvá sekundy místo minut, textury ze souboru se převezmou,
  zarovnání textur je správné v každém formátu mapy (s výchozím Brush Primitives bylo chybné), obrácený směr vinutí se rozpozná a
  okno má "Všechny části jako", "Nejdelší strana" a pohled shora. Open .bsp: opraveno zarovnání textur obnovených ploch modelů
  v Brush Primitives a Valve 220.

## Offen / Vorschläge
- Atlas zerlegen: je genutztem Feld ein eigenes Bild, dann lassen sich gleiche Kacheln zu großen Flächen zusammenlegen (Boden:
  tausende Brushes weniger). Anderes Texturverfahren - nur mit Plan.
- Fortschritt und Abbrechen beim Laden sind nach B1 nicht mehr nötig (unter einer Sekunde Rechenzeit), wären bei viel größeren
  Dateien aber wieder Thema.
