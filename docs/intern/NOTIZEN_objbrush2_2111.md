# OBJBRUSH2 (21.11.2026): "Convert model to brushes" - weniger Brushes, keine Innenteile

Auftrag: `auftrag_objbrush2.md` (Hauptchat). Zweig `p_objbrush2`, Basis karte1 75f225c67. Vorgaenger: `NOTIZEN_objbrush_1911.md`.

Testermeldung (woertlich): "the model to brush will need more edit. it do a lot of brushes like sometimes it do like 2000 brushes and it
have inside parts".

## Messweg
`karteobjbrush messen <datei> [--basis <ordner>] [--skala s] [--art auto|pinsel|clip] [--raster n] [--teile] [--alt] [--kollision <datei>
[--gegen <datei>]] [--map <datei>]` (`tests/karteobjbrush_messen.inc`): liest ein Modell des Spiels wie "Convert model to brushes"
(`modellWieQ3map2`, `netzVonModell`, `nachKoerpern`, Gehrung ueber `importUmgebung`) bzw. eine .obj/.fbx/.glb wie "Import geometry as
brushes" (mit erkanntem Umlauf) und misst:
- Brushes und Seiten, Teile (geschlossen, Brushes, Modell+Clip)
- Innenbrushes: aus 42 Richtungen je 400 x 400 Strahlen von aussen; ein Brush, den kein Strahl zuerst trifft, ist innen
- duenne (schmalste Breite unter 1) und winzige (Volumen unter 1) Brushes
- je Dreieck vier Proben knapp vor und hinter der Flaeche: Loch (kein Brush dahinter), vergraben (Brush davor), caulk (die Seite auf der
  Flaeche ist caulk - im Spiel unsichtbar), st falsch (die Seite zeigt eine andere Abbildung als die Datei, mehr als 0,01)
- Strahlen: trifft das Netz, aber den Brush mehr als 0,5 spaeter (Loch der Kollision) bzw. frueher (Brush ragt heraus)
- Netz innen: Netzflaeche, die kein Strahl von aussen sieht (Innenflaechen der Datei); doppelte Dreiecke
- `--kollision`: die Spielkollision (`kollisionAusKarte`, `kollisionsSpur` = CM_BoxTrace) von aussen, 2000 Spuren als Punkt und als
  Figur; `--gegen` vergleicht mit einer frueheren Messung
- `--map`: die Karte mit einem strukturellen caulk-Raum und info_player_start fuer bhed_q3map2
- `--alt`: das Verfahren bis rc613 (`ZerlegOptionen::volumen` aus)

## Verfahren: Zellen statt Prismen (Teil 1)
`Bauer::volumen` in `src/karte/geometrieimport.cpp`, fuer jeden Teil bis 6000 Dreiecke (`kZellenHoechstens`; groessere wie bisher):
1. Der Kasten des Teils (Huellquader) begrenzt den Raum - ein Modell ohne Boden endet an seiner Unterkante.
2. Der Raum wird an den Ebenen der Dreiecke geteilt wie bisher bei geschlossenen Teilen (`bsp`: SelectSplitPlaneNum, axial bevorzugt),
   bis in keiner Zelle mehr eine Flaeche liegt. Ohne Rekursion (ein Stapel), weil ein runder Stein Tausende Ebenen tief teilt.
3. Jede Zelle ist leer oder fest nach der verallgemeinerten Windungszahl des Netzes (Raumwinkel der Dreiecke, van Oosterom/Strackee;
   Jacobson et al. 2013) an einer Probe knapp vor bzw. hinter der Teilungsflaeche: 1 innen, 0 aussen, ein Modell mit Luecken liegt
   dazwischen (fest ab einhalb). Schnell ueber einen Baum (Barill et al. 2018, erste Ordnung: ferne Gruppen als Dipol). Ein Raum, dessen
   Waende nach innen zeigen, zaehlt -1 und bleibt leer.
4. Zwei feste Haelften eines Knotens bleiben eine Zelle; jede feste Zelle wird ein Brush (`pinselAusEbenen`). Seiten auf einer Flaeche
   des Netzes tragen deren Shader und Abbildung, liegt dahinter wieder eine feste Zelle, sind sie innen und werden caulk.
5. Eine Seite kann nur eine Abbildung zeigen: ueberdeckt eine sichtbare Seite Dreiecke mit verschiedener Abbildung (Atlas), wird die
   Zelle an einer Kante geteilt, die zwei solche Dreiecke trennt (`zelleAusgeben`).
6. Dreiecke ohne feste Zelle dahinter und davor (eine einzelne Wand, ein Zaun, ein Blatt - was nichts umschliesst) werden wie bisher
   Prismen (`prismen` mit Maske). Dreiecke mit fester Zelle davor liegen innen und bekommen keinen Brush.
7. Bricht das Teilen ab (zu viele Brushes), Prismen wie bisher; nur der Versuch von Auto (hoechstens 256) faellt auf Modell + Clip.
Schalter "Fill volumes" im Fenster (`ZerlegOptionen::volumen`, Einstellung `BhedImportSolid`, ab Werk an); aus: wie bis rc613.

## Befunde (Bestandsaufnahme, Modelle aus assets*.pk3 wie "Convert model to brushes")
- Ein offener Teil (kein Boden, offene Enden, Naehte) wurde je ebene Flaeche ein 8 tiefes Prisma; gekruemmte Flaechen haben je Dreieck eine
  Ebene - darum fast ein Brush je Dreieck (hoth/hall 1637 Dreiecke -> 1635 Brushes, statue_sith_lord 1554 -> 1484). Geschlossen war in den
  Modellen kaum ein Teil (rock: ja, dort war bsp schon gut).
- Innenteile: (1) Prismen duenner Teile ragen auf der Gegenseite heraus (vergraben: 39 % der Netzflaeche bei crate, 24 % cell_wall,
  19 % statue); (2) Teile ineinander und Flaechen im Inneren bekommen eigene Brushes (innen: atst 302 von 464, x_wing 242 von 375,
  statue 502 von 1484); (3) Splitter-Prismen, deren Seiten unter 0,01 Flaeche wegfielen, schlossen den Brush nicht mehr - er reichte bis an
  den Rand der Welt (x_wing 29, atst 7 solche Brushes).
- Doppelte Dreiecke gab es in keinem der Modelle; Netzflaeche, die von aussen nie zu sehen ist: 0 bis 0,4 %.

## Rot/Gruen
- `karteobjbrush` (ctest karte_objbrush), neue Faelle: Kiste ohne Boden, duenne Platte ohne Unterseite, beidseitiger Regalboden innen,
  Saeule ohne Boden, zwei Atlasfelder auf dem Deckel, einzelne Flaeche. `karteobjbrush alt` (dieselben Pruefungen, Verfahren bis rc613):
  9 FEHL (5/5/7/17/6 Brushes, Kiste hohl, Prisma ragt 4 unter die Platte, Regal sichtbar); neu: 0 Fehler (je 1 Brush, Atlas 2).
- Selbsttest objbrush (Teil eigen): Kiste ohne Boden mit "Fill volumes" 1 Brush, Schalter aus 5, wieder an 1.

## Messung vorher/nachher (Teil 1)
`karteobjbrush messen ... --art pinsel|clip`, vorher = `--alt` (Verfahren bis rc613), gleiche Datei, gleiche Strahlen (42 Richtungen x
400 x 400). Brushes, offen (Seiten schliessen den Brush nicht: reicht bis an den Weltrand), innen (kein Strahl von aussen trifft ihn),
duenn (schmaler als 1), heraus (Strahl trifft den Brush mehr als 0,5 vor der Vorderseite des Netzes). Loch der Strahlen ueberall 0,00
bis 0,02 % (vorher 0,00 %).

| Modell (Dreiecke) | Brushes vorher -> nachher | Modell+Clip vorher -> nachher | offen | innen | heraus |
|---|---|---|---|---|---|
| imperial/crate (90) | 57 -> 48 | 47 -> 35 | 0 -> 0 | 1 -> 1 | 0,75 -> 0,75 % |
| factory/s_crate_01 (164) | 123 -> 115 | 95 -> 79 | 0 -> 0 | 4 -> 8 | 2,35 -> 2,35 % |
| bounty/pillar (176) | 158 -> 158 | 120 -> 120 | 0 | 0 | 0 |
| korriban/pillar_base (142) | 139 -> 139 | 137 -> 137 | 0 | 0 | 1,32 % |
| desert/cave_pillar (204) | 167 -> 170 | 145 -> 145 | 0 | 0 | 0,43 % |
| desert/rock (100, geschlossen) | 36 -> 36 | 36 -> 36 | 0 | 0 | 0 |
| rocky_ruins/cell_wall (126) | 63 -> 26 | 63 -> 25 | 0 | 0 | 7,6 -> 8,3 % |
| hoth/hall (1637) | 1635 -> 1635 | 1635 -> 1635 | 0 | 26 -> 26 | 0,72 % |
| ships/x_wing_nogear (1116) | 375 -> 252 | 367 -> 227 | 29 -> 0 | 242 -> 0 | 44 -> 20 % |
| ships/tie_fighter (960) | 842 -> 828 | 678 -> 658 | 0 | 18 -> 18 | 3,5 -> 3,4 % |
| imp_detention/atst (1044) | 464 -> 469 | 453 -> 386 | 7 -> 0 | 302 -> 3 | 1,5 -> 0,5 % |
| korriban/statue_sith_lord (1554) | 1484 -> 1469 | 1482 -> 1467 | 0 | 502 -> 163 | 10,6 -> 5,3 % |
| eigene offene Treppe (64) | 32 -> 8 | 32 -> 8 | 0 | 0 | 0 |
| Stadtkarte (Werkzeugordner, 65 427, Massstab 48) | 47 621 -> 47 553 | - | 0 | 18 671 -> 18 627 | 0,53 -> 0,54 % |

Spielkollision von aussen (`--kollision`, 2000 Punktspuren gegen das Netz, Vorderseite): Loch (Kollision mehr als 1 hinter dem Netz)
vorher und nachher gleich (0 bis 7 Spuren je Modell, Streifschuesse an Kanten), frueher (Kollision vor dem Netz) x_wing 312 -> 131,
atst 35 -> 16, sonst gleich. Gegen vorher spaeter: nur x_wing (647) und atst (48/212 als Figur) - dort trafen die Spuren vorher die
Brushes bis an den Weltrand.

Noch nicht besser (Teil 2): Teile, deren offene Stelle nicht am Kasten liegt (pillar, pillar_base: alle Zellen laufen aus, dann bleibt
es bei Prismen), und gekruemmte offene Flaechen ohne Volumen (hall: ein Prisma je Dreieck). Vorschlag: ebene Oeffnungen (Randschleifen
in einer Ebene, konvex) mit unsichtbaren Deckeln schliessen, dann wird der Teil geschlossen und eine Zelle; fuer gekruemmte Flaechen nur
mit Naeherung weniger Brushes (Entscheidung von shank noetig).

## Changelog (Teil 1)
- en: Convert model to brushes / Import geometry as brushes: parts are filled with brushes instead of one slab per face - models without a
  bottom become solid brushes, faces inside and parts hidden in other parts get no brushes, broken splinter brushes that reached the edge
  of the world are gone. New switch "Fill volumes" in the window (on by default); off brings back the old behaviour.
- de: Modell in Brushes umwandeln / Geometrie als Brushes importieren: die Teile werden mit Brushes gefüllt statt mit einer Platte je
  Fläche - Modelle ohne Boden werden volle Brushes, Flächen im Inneren und Teile, die in anderen stecken, bekommen keine Brushes, kaputte
  Splitter-Brushes bis an den Rand der Welt gibt es nicht mehr. Neuer Schalter „Volumen füllen“ im Fenster (ab Werk an); aus stellt das
  alte Verhalten her.
- zh: 将模型转换为画刷 / 将几何体导入为画刷: 部件用画刷填充, 不再每个面生成一块板 - 没有底面的模型变成实心画刷, 内部的面和藏在其他部件中的部件
  不再生成画刷, 延伸到世界边缘的损坏碎片画刷已消失。窗口中新增开关“填充体积”(默认打开), 关闭即恢复旧行为。
- ja: モデルをブラシに変換 / ジオメトリをブラシとして読み込む: 部品は面ごとの板ではなくブラシで埋められます - 底面のないモデルは中身の
  詰まったブラシになり、内側の面や他の部品に埋もれた部品にはブラシを作りません。ワールドの端まで伸びる壊れた破片ブラシもなくなりました。
  ウィンドウに新しいスイッチ「体積を埋める」(既定でオン) を追加し、オフで従来の動作に戻ります。
- es: Convertir modelo en brushes / Importar geometría como brushes: las partes se rellenan con brushes en lugar de una placa por cara -
  los modelos sin base se convierten en brushes macizos, las caras interiores y las partes ocultas dentro de otras ya no reciben brushes,
  y desaparecen los brushes astilla rotos que llegaban hasta el borde del mundo. Nuevo interruptor "Rellenar volúmenes" en la ventana
  (activado por defecto); desactivado recupera el comportamiento anterior.
- cs: Převést model na brushe / Import geometrie jako brushů: části se vyplní brushi místo jedné desky na každou plochu - modely bez dna se
  stanou plnými brushi, plochy uvnitř a části schované v jiných nedostanou žádné brushe a zmizely poškozené třískové brushe sahající až
  na okraj světa. Nový přepínač "Vyplnit objemy" v okně (ve výchozím stavu zapnutý); vypnutím se vrátí původní chování.

## Geänderte gemeinsame Dateien
`tools/i18n_objbrush.py` (zwei Texte, keine neue Einhaengung), `include/bhed/i18n.h`, `src/i18n.cpp` (erzeugt), `gui/karteneditor.h`
(GeoImportZustand::volumen), `gui/app_karte_menue.cpp` (Einstellung BhedImportSolid), `tools/handbuch/inhalt_karte9.py`, `inhalt_es.py`,
`inhalt_cs.py` (ein Listenpunkt "Offene Teile"; die HTML-Seiten erzeugt der Hauptchat).

## Handbuchbilder
`h_aseb_fenster`, `h_tut_geo_3`, `h_tut_geo_4` zeigen das Fenster "Geometry to brushes": neben "Optimierer" steht jetzt das Kaestchen
"Fill volumes". Der Bildlauf braucht nichts Neues.

## Gegenprobe (Stand nach dem Umsetzen auf karte1 32c05b7cf)
- Selbsttests Direct3D 12: objbrush 37 OK (dazu die drei Schritte OBJBRUSH2), tutgeo 25 OK, ke_karte 397 OK, ke_bau 623 OK; Direct3D 11:
  objbrush 36 OK. Keiner rot.
- karteobjbrush 0 Fehler (alt: 9 FEHL), karte_geoimport 0 Fehler, kartemodellrueck 19 Pruefungen 0 Fehlschlaege.
- Lints 0 von 33. `tools/gen_i18n.py` und `tools/gen_hilfe_orte.py` ohne Unterschied.
- bhed_q3map2 -meta (Karte mit strukturellem caulk-Raum und info_player_start, `--map`): 8 Modelle (crate, pillar, rock, cell_wall,
  x_wing, atst, statue, Treppe) je Brushes und Modell+Clip, vorher und nachher = 32 Karten: alle Rueckgabe 0, keine Zeile mit error,
  leaked, exceeded oder "Backwards tree volume".
- ctest -j8 im eigenen Bauordner: 295 von 295.
