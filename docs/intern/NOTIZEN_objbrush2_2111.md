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

# OBJBRUSH3 (22.11.2026): Teil 2 - Deckel fuer ebene Oeffnungen (T2a) und gekruemmte Flaechen vereinfachen (T2b)

Entscheidungen von main (22.11.): T2a exakt und ab Werk an (ebene, konvexe Oeffnungen mit unsichtbaren Deckeln schliessen, von aussen
darf sich im Bild der gebauten Karte nichts aendern); T2b als Naeherung ab Werk aus. Mit "Fill volumes" aus aendert sich nichts.
Zweig `p_objbrush3`. Messweg wie Teil 1, dazu `karteobjbrush messen ... --t1` (ohne Deckel), `--raum <rand>` (caulk-Raum fuer Kameras).

## T2a: Deckel fuer ebene Oeffnungen
Verfahren (`deckelSuchen`, `Bauer`, `teilUmwandeln` in `src/karte/geometrieimport.cpp`, `ZerlegOptionen::deckel`):
1. Raender eines offenen Teils: Schleifen aus Kanten mit nur einem Dreieck (geschweisst, ohne Gegenkante). Laeuft durch einen Punkt mehr
   als ein Rand oder hat eine Kante mehrere Dreiecke, bleibt die Stelle offen.
2. Liegt ein Rand in einer Ebene (hoechstens 0,05 daneben) und ist er konvex (jede Ecke knickt gleich herum, zusammen eine Umdrehung),
   schliesst ihn ein Faecher mit umgekehrtem Umlauf (Richtung nach aussen wie das Netz). Die Deckel-Dreiecke sind unsichtbar: Seiten auf
   ihnen bleiben caulk, sie bekommen nie ein Prisma, eine Zelle wird an der Grenze Deckel/Netzflaeche geteilt.
3. Mit Deckeln wird der Teil noch einmal in Zellen gerechnet. Genommen nur, wenn
   - es nicht mehr Brushes ergibt (Splitter doppelt wie in Teil 1),
   - keine sichtbare Seite ueber dem Deckel laege (jede Probe einer sichtbaren Seite liegt auf einem Netzdreieck oder ist verdeckt) und
     keine Seite Deckel und Netzflaeche zugleich zeigt,
   - kein Dreieck neu verdeckt wird, das vorher von aussen zu sehen war (`vonAussenSichtbar`: 64 Strahlen je Probe; ein Blick endet nur
     an einer Flaeche, die ihm entgegen schaut).
   Sonst bleibt es beim Ergebnis ohne Deckel (`TeilErgebnis::Zellen::deckelNicht` 1 bis 4 sagt warum).

Befund beim Bau: pillar/pillar_base liefen in Teil 1 nicht wegen der Oeffnung aus, sondern wegen fast gleicher Ebenen. Das Raster 1/64 der
md3 macht aus einer ebenen Flaeche Dreiecke mit leicht verschiedenen Ebenen; eine Zellseite lag auf Ebene A, das Netz dort auf Ebene B
0,001 daneben - `bedeckt` fand kein Dreieck, die Probe 0,03 jenseits sprang ueber die hauchduenne Zelle nach draussen, und das ganze Innere
lief aus. Abhilfen (nur im Zellweg, also nur mit "Fill volumes"):
- die Probe jenseits einer Seite beim Auslaufen 0,001 statt 0,03 (`kAuslaufProbe`),
- `bedeckt` und `sichtbareDreiecke` kennen Dreiecke anderer Ebenen, die fast in der Ebene liegen (Normale bis 0,999, jede Ecke hoechstens
  0,06 daneben; `naheTri`, nur offene Teile, `sichtbareDreiecke` nur als Ersatz, wenn kein Dreieck der eigenen Ebene zu sehen ist),
- verworfen: fast gleiche Ebenen beim Vorbereiten zusammenlegen (jede Ecke bis 0,03 von der Ebene). Das gab weniger Brushes (hall
  1635 -> 1321), aber Seiten bis 0,03 neben dem Netz - im Bild der gebauten Karte feine Haarrisse zwischen Nachbarflaechen (pillar_base)
  und bei geschlossenen Teilen Brushes vor der Flaeche (atst). Exaktheit geht vor; gekruemmte Flaechen sind Sache von T2b.
- mit Deckeln entscheiden 28 Proben je Dreieck statt 4, ob es ein Prisma braucht (crate: eine Zelle trug ein Dreieck nur zum Teil,
  Strahlen-Loch 0,30 %).

Rot/Gruen:
- `karteobjbrush` (ctest karte_objbrush), neu: Saeule mit offenem Fuss ueber der Unterkante des Teils (daneben ein Wuerfel am Boden),
  Rohr mit Wandstaerke ohne Stirnflaechen, Saeule mit einer Flaeche innen, die man durch die Oeffnung sieht (kein Deckel).
  `karteobjbrush t1` (ohne Deckel): 5 FEHL (18 statt 2 Brushes, Achse nicht im Brush; 9 statt hoechstens 5, Wand hohl; die Pruefung
  "kein Deckel" kennt ohne Deckel keinen Grund); neu: 0 Fehler. `karteobjbrush alt` (bis rc613): 14 FEHL (9 aus Teil 1 und diese 5).
- Selbsttest objbrush (Teil eigen): schwebende Kiste ohne Boden neben einem Wuerfel - zwei Brushes, ein Deckel, unter der Kiste nichts.

### Messung Teil 1 gegen T2a (Modelle wie "Convert model to brushes", Raster 100, gleiche Strahlen)
| Modell | Art | Brushes Teil 1 | Brushes T2a | innen | Strahlen Loch % | heraus % |
|---|---|---|---|---|---|---|
| crate | pinsel | 48 | 51 | 1 -> 1 | 0,01 -> 0,00 | 0,80 -> 0,78 |
| crate | clip | 35 | 27 | 1 -> 2 | 0,00 -> 0,01 | 0,80 -> 0,80 |
| s_crate_01 | pinsel | 115 | 105 | 8 -> 8 | 0,00 -> 0,00 | 2,31 -> 2,31 |
| s_crate_01 | clip | 79 | 46 | 2 -> 2 | 0,00 -> 0,00 | 2,31 -> 0,00 |
| pillar | pinsel | 158 | 158 | 0 -> 0 | 0,00 -> 0,00 | 0,00 -> 0,00 |
| pillar | clip | 120 | 55 | 0 -> 0 | 0,00 -> 0,00 | 0,00 -> 0,00 |
| pillar_base | pinsel | 139 | 139 | 0 -> 0 | 0,00 -> 0,00 | 1,33 -> 1,33 |
| pillar_base | clip | 137 | 44 | 0 -> 0 | 0,00 -> 0,00 | 1,33 -> 0,01 |
| cave_pillar | pinsel | 170 | 160 | 0 -> 0 | 0,00 -> 0,00 | 0,41 -> 0,41 |
| cave_pillar | clip | 145 | 117 | 0 -> 0 | 0,00 -> 0,00 | 0,41 -> 0,66 |
| rock | pinsel | 36 | 36 | 0 -> 0 | 0,00 -> 0,00 | 0,00 -> 0,00 |
| rock | clip | 36 | 36 | 0 -> 0 | 0,00 -> 0,00 | 0,00 -> 0,00 |
| cell_wall | pinsel | 26 | 26 | 0 -> 0 | 0,00 -> 0,00 | 8,57 -> 8,57 |
| cell_wall | clip | 25 | 18 | 0 -> 0 | 0,00 -> 0,00 | 8,57 -> 8,30 |
| hall | pinsel | 1635 | 1635 | 261 -> 261 | 0,00 -> 0,00 | 0,72 -> 0,72 |
| hall | clip | 1635 | 1635 | 261 -> 261 | 0,00 -> 0,00 | 0,72 -> 0,72 |
| x_wing_nogear | pinsel | 252 | 221 | 2 -> 2 | 0,00 -> 0,00 | 20,09 -> 10,05 |
| x_wing_nogear | clip | 227 | 180 | 1 -> 3 | 0,00 -> 0,00 | 20,10 -> 0,02 |
| tie_fighter | pinsel | 828 | 731 | 41 -> 44 | 0,00 -> 0,00 | 3,90 -> 0,27 |
| tie_fighter | clip | 658 | 497 | 23 -> 24 | 0,00 -> 0,00 | 2,00 -> 0,27 |
| atst | pinsel | 469 | 341 | 17 -> 10 | 0,03 -> 0,04 | 0,54 -> 0,12 |
| atst | clip | 386 | 226 | 11 -> 2 | 0,00 -> 0,01 | 0,54 -> 0,12 |
| statue_sith_lord | pinsel | 1469 | 1399 | 423 -> 385 | 0,02 -> 0,02 | 5,16 -> 5,15 |
| statue_sith_lord | clip | 1467 | 1351 | 422 -> 345 | 0,02 -> 0,02 | 5,16 -> 5,07 |
| treppe_offen | pinsel | 8 | 8 | 0 -> 0 | 0,00 -> 0,00 | 0,00 -> 0,00 |
| treppe_offen | clip | 8 | 8 | 0 -> 0 | 0,00 -> 0,00 | 0,00 -> 0,00 |

Als Clip-Brushes (unsichtbar, nur Kollision) deutlich weniger: pillar 120 -> 55, pillar_base 137 -> 44, tie 658 -> 497, atst 386 -> 226,
x_wing 227 -> 180. Als sichtbare Brushes nur dort, wo sich von aussen nichts aendert: atst 469 -> 341, tie 828 -> 731, x_wing 252 -> 221,
statue 1469 -> 1399; pillar, pillar_base, cell_wall, hall bleiben bei einem Prisma je Flaeche. Grund (Bildbeleg): die gefuellten Zellen
von pillar_base haben ihre Unterseite in der Ebene der Fussflaechen - deren Textur laege dann auch ueber dem offenen Boden, von unten
saehe man eine Flaeche, die das Modell nicht hat. Darum gilt fuer offene Teile: liegt eine sichtbare Seite an einer Probe ueber keinem
Netzdreieck (und ist nicht verdeckt), bleibt es bei Prismen (`ueberLeer`); fuer Deckel genauso. Dasselbe verhindert Deckel bei pillar
(mit Deckel 140 Brushes, aber 20 Splitter - mehr als die Prismen). crate als Brushes 48 -> 51 (Zellen, die vorher ueber fast gleiche
Ebenen ausliefen, bleiben; heraus 0,80 -> 0,78, Strahlen-Loch 0,01 -> 0,00). x_wing als Brushes heraus 20 % -> 10 %, als Clip 0,02 %.
"innen" (kein Strahl von aussen trifft den Brush zuerst): tie 41 -> 44, weil Brushes nicht mehr aus dem Netz ragen (heraus 3,9 % ->
0,27 %) und dahinter liegende Teile verdeckt sind.

Offen (Vorschlag): eine Zelle an der Grenze zwischen Netzdreiecken und Oeffnung teilen (wie bei zwei Atlasfeldern), statt ganz auf
Prismen zurueckzugehen - dann wuerden pillar/pillar_base auch als sichtbare Brushes gefuellt.

### Belege
- Bild von aussen (gebaute Karte): je Modell und Stand eine Karte (Brushes, caulk-Raum, info_player_start), bhed_q3map2 -meta, die .bsp als
  Vorlage im Spielbild des Karten-Editors (`BHED_P_SPIEL` mit Pfad, `BHED_P_MSAA=1`, 1920 x 1440, cg_fov 80), 14 Kameras je Modell
  (8 rundum von schraeg oben, 4 von schraeg unten, oben, unten), Teil 1 gegen T2a Bildpunkt fuer Bildpunkt: Bildpunkt fuer Bildpunkt
  gleich bei cell_wall, hall, pillar, pillar_base, rock, s_crate_01, Treppe; abweichende Bildpunkte statue 0,001 %, cave_pillar 0,016 %,
  crate 0,020 %, atst 0,030 %, x_wing 0,063 %, tie 0,59 %. Angesehen: tie und die anderen nur Schattierungsverlaeufe entlang anders
  zerlegter Flaechen (Form und Sichtbarkeit gleich), crate dazu ein Fleck an einer Ecke, wo in Teil 1 ein Brush herausragte.
  Vorher (Zwischenstaende): mit Deckel und ohne die Pruefung `ueberLeer` sah man bei pillar_base von unten eine Flaeche ueber dem
  offenen Boden (2,4 % der Bildpunkte), mit zusammengelegten Ebenen Haarrisse - beides behoben bzw. verworfen.
- Spielkollision von aussen (`--kollision`, 2000 Spuren, gegen Teil 1): Loch (mehr als 1 hinter dem Netz) 0 bis 7 Spuren je Modell wie
  in Teil 1; spaeter als Teil 1 vor allem pillar_base Clip (23 Punkt, 566 Figur) und x_wing (66 bis 125) - dort ragten die Brushes in Teil 1
  heraus; frueher pillar_base Clip 181 (der Deckel am offenen Fuss).
- bhed_q3map2 -meta: 13 Modelle als Brushes und als Clip = 26 Karten, alle Rueckgabe 0, keine Zeile mit error, leaked, exceeded oder
  "Backwards tree volume"; dazu die 26 Karten des Bildbelegs ebenso.
- Unit-Tests: karteobjbrush 0 Fehler (t1: 5 FEHL, alt: 14 FEHL), Selbsttests siehe Gegenprobe.

### Changelog (T2a)
- en: Convert model to brushes / Import geometry as brushes (with Fill volumes): a flat, convex opening of a part (the open foot of a pillar,
  the ends of a pipe) gets an invisible lid, so the part is filled behind it - only where nothing visible changes. Faces of models that
  are almost but not exactly in one plane no longer let parts run empty: far fewer brushes for
  many game models (for example an AT-ST 469 -> 341, an X-wing 252 -> 221, as clip brushes often half), and far fewer brushes stick out
  of the model.
- de: Modell in Brushes umwandeln / Geometrie als Brushes importieren (mit „Volumen füllen“): eine ebene, konvexe Öffnung eines Teils (der
  offene Fuß einer Säule, die Enden eines Rohrs) bekommt einen unsichtbaren Deckel, damit der Teil auch dahinter gefüllt wird - nur wo sich
  sichtbar nichts ändert. Flächen von Modellen, die fast, aber nicht genau in einer Ebene liegen, lassen Teile nicht mehr
  leerlaufen: deutlich weniger Brushes bei vielen Modellen des Spiels (etwa ein AT-ST 469 -> 341, ein X-Wing 252 -> 221,
  als Clip-Brushes oft die Hälfte), und viel weniger Brushes ragen aus dem Modell.
- zh: 将模型转换为画刷 / 将几何体导入为画刷(打开“填充体积”时): 部件上平坦的凸开口(柱子敞开的底部、管子的两端)会得到一个不可见的盖子,
  使部件在其后面也被填充 - 仅在外观不变的地方。几乎但不完全在同一平面上的模型面不再使部件完全变空: 许多游戏模型的画刷
  明显减少(例如 AT-ST 469 -> 341, X 翼战机 252 -> 221, 作为 clip 画刷常减少一半), 伸出模型的画刷也少得多。
- ja: モデルをブラシに変換 / ジオメトリをブラシとして読み込む(「体積を埋める」がオンのとき): 部品の平らな凸の開口部(柱の開いた足元、
  管の両端)に見えないふたを付け、その奥も埋めます - 見た目が変わらない場合だけです。ほぼ同じ平面にあるが完全には一致しないモデルの面が、
  部品を空にしなくなりました: 多くのゲームモデルでブラシが大幅に減り(たとえば AT-ST 469 -> 341、
  X ウイング 252 -> 221、clip ブラシではしばしば半分)、モデルからはみ出すブラシも大幅に減りました。
- es: Convertir modelo en brushes / Importar geometría como brushes (con "Rellenar volúmenes"): una abertura plana y convexa de una parte
  (el pie abierto de una columna, los extremos de un tubo) recibe una tapa invisible para que la parte también se rellene detrás, solo
  donde no cambia nada visible. Las caras de modelos que están casi, pero no exactamente, en un plano ya no vacían las partes
  por completo: muchos menos brushes en muchos modelos del juego (por ejemplo un AT-ST 469 -> 341, un X-wing
  252 -> 221, como brushes de colisión a menudo la mitad), y sobresalen muchos menos brushes del modelo.
- cs: Převést model na brushe / Import geometrie jako brushů (se zapnutým "Vyplnit objemy"): rovný konvexní otvor části (otevřená pata
  sloupu, konce trubky) dostane neviditelné víko, aby se část vyplnila i za ním - jen tam, kde se viditelně nic nezmění. Plochy modelů,
  které leží téměř, ale ne přesně v jedné rovině, už části zcela nevyprázdní: u mnoha modelů ze hry
  výrazně méně brushů (třeba AT-ST 469 -> 341, X-wing 252 -> 221, jako clip brushe často polovina) a z modelu vyčnívá mnohem méně brushů.

### Geänderte gemeinsame Dateien (T2a)
`gui/selbsttest_teil13b.inc` (`teil13b::vorlage`: endet der Name auf .bsp, wird die Karte von der Platte gelesen),
`gui/selbsttest_editorportal.inc` (`BHED_P_SPIEL` nimmt einen .bsp-Pfad, `BHED_P_MSAA`), `tools/handbuch/inhalt_karte9.py`, `inhalt_es.py`,
`inhalt_cs.py` (ein Satz im Punkt "Open parts"; die HTML-Seiten erzeugt der Hauptchat). Keine neuen Oberflaechentexte.

### Handbuchbilder (T2a)
Keine: das Fenster aendert sich nicht.

### Gegenprobe (T2a, nach dem Umsetzen auf karte1 d77a3c278)
- Selbsttests Direct3D 12: objbrush 38 OK (dazu der Schritt OBJBRUSH3), tutgeo 25 OK, ke_karte 397 OK, ke_bau 624 OK; Direct3D 11: objbrush
  37 OK. Keiner rot.
- karteobjbrush 0 Fehler (t1: 5 FEHL). ctest -j8 im eigenen Bauordner: 295 von 295. Lints 0 von 33. `tools/gen_i18n.py` und
  `tools/gen_hilfe_orte.py` ohne Unterschied.

## T2b: "Simplify curved surfaces" (Naeherung, ab Werk aus)
Verfahren (`vereinfachen`, `Vereinfacher` in `src/karte/geometrieimport.cpp`, `ZerlegOptionen::naeherung`, Fenster "Geometry to brushes":
Auswahl 0 (genau, Vorgabe), 1, 2, 4, 8 Einheiten, Einstellung `BhedImportSimplify`, nur mit "Fill volumes"): ein offener Teil wird vor dem
Zerlegen vereinfacht - Halbkanten zusammenlegen (ein Punkt faellt auf einen Nachbarn, die uebrigen behalten Lage und uv), der Reihe nach
nach dem Fehler der Quadriken (Garland/Heckbert 1997), aber nur, wenn
- der Punkt im Inneren liegt (jede Kante mit zwei Dreiecken, ein Faecher), keine Naht hat (ein uv, ein Shader) und keine Nachbarschaft
  doppelt entsteht (Link-Bedingung) - Raender, Naehte und Atlasgrenzen bleiben genau,
- kein neues Dreieck mehr als 60 Grad kippt,
- kein Punkt der neuen Dreiecke weiter als die Abweichung vom Netz liegt: Proben im Abstand h (hoechstens 64 je Kante), der Abstand zum Netz
  ist 1-lipschitz, also gilt zwischen den Proben hoechstens Probe + 0,58 h - genommen nur, wenn das unter der Abweichung bleibt,
- Punkte, Kantenmitten und Schwerpunkte des Netzes unter dem Faecher hoechstens die Abweichung von den neuen Dreiecken liegen,
- die Textur an jeder Probe hoechstens die Abweichung (in Einheiten auf der Flaeche) verschoben ist.
Danach wie bisher (Zellen, Deckel, Prismen). Geschlossene Teile bleiben genau; Teile ueber 20 000 Dreiecken werden nicht vereinfacht.
0: der Weg wird nicht betreten - Ergebnis Bit fuer Bit wie ohne die Einstellung (Unit-Test).

Rot/Gruen:
- `karteobjbrush`: Gewoelbe (Kugelkappe von innen, 992 Dreiecke, je Viereck eine Ebene): 0 = 512 Brushes und Bit fuer Bit wie die Vorgabe;
  1: 334, 2: 172, 4: 96, 8: 56 Brushes; groesste Abweichung sichtbare Seiten -> Netz 0,64 / 1,38 / 2,83 / 5,49, Netz -> Seiten 0,64 / 1,38 /
  2,83 / 5,50 (gemessen alle 0,25, `mess::abweichung`), je unter der Stufe. Ohne den Weg (vor T2b) gab es die Einstellung nicht: die
  Pruefungen "weniger Brushes" scheitern mit 0.
- Selbsttest objbrush: dasselbe Gewoelbe aus einer .obj ueber das Fenster - mit 4 weniger Dreiecke, nicht mehr Brushes, zurueck auf 0
  dieselbe Zahl.

### Brushes je Stufe (als Brushes; `karteobjbrush messen ... --naeherung d --abweichung`)
| Modell (Dreiecke) | 0 (genau) | 1 | 2 | 4 | 8 | groesste Abweichung Seiten -> Netz bei 1 / 2 / 4 / 8 |
|---|---|---|---|---|---|---|
| hoth/hall (1637) | 1635 | 1519 | 1333 | 1207 | 1107 | 0,69 / 1,39 / 2,74 / 5,76 (genau: 0,002) |
| korriban/statue_sith_lord (1554) | 1399 | 1352 | 1324 | 1272 | 1232 | 17,0 schon genau (siehe unten) |
| ships/tie_fighter (960) | 731 | 731 | 727 | 663 | 529 | 10,4 genau; bei 4 / 8: 2,70 / 5,40 |
Als Clip-Brushes: hall wie oben; statue 1351 / 1331 / 1292 / 1240 / 1200; tie 497 / 497 / 493 / 286 / 400 (bei 8 waehlt ein Teil
Prismen statt Zellen - die Wahl Zellen/Prismen bleibt je Teil die mit weniger Brushes).
Die Vereinfachung kommt nur an Punkten an, die weder am Rand noch an einer Naht liegen; die Modelle des Spiels haben viele Naehte (je
Flaeche eigene Texturinseln) - darum weniger als beim Gewoelbe. "Strahlen Loch/heraus" (Abweichung ueber 0,5) steigen mit der Stufe
erwartungsgemaess (hall bei 8: 22 % / 27 %).

Fund (offen, auch genau): bei statue und tie liegen schon ohne Naeherung Punkte sichtbarer Seiten bis 17 bzw. 10 Einheiten vom Netz (nicht
in einem anderen Brush) - in Teil 1 genauso (der Bildbeleg Teil 1 gegen T2a ist dort fast gleich). Vermutlich Seiten von Zellen, die
teils ueber Flaechen anderer Teile liegen; pruefen.

Belege: bhed_q3map2 -meta mit Stufe 8: 13 Modelle als Brushes und als Clip = 26 Karten, alle Rueckgabe 0, keine Zeile mit error, leaked, exceeded oder "Backwards tree volume". Gegenprobe siehe unten.

Fund (offen, Zeit): dasselbe Gewoelbe mit je Viereck einem eigenen Atlasfeld (wie `Schreiber::viereck`, jeder Punkt eine Naht) brauchte im
Fenster rund 100 s je Rechnung (Selbsttest objbrush 218 s statt 20 s) - vermutlich das Teilen einer grossen Zelle nach Abbildungen
(`zelleAusgeben`, bis 24 tief, je Seite `sichtbareDreiecke`); mit durchgehender Abbildung 28 s. Pruefen, ob schon in Teil 1.

### Geänderte gemeinsame Dateien (T2b)
`tools/i18n_objbrush.py` (drei Texte KeOb3Naeherung, KeOb3NaeherungGenau, KeOb3NaeherungTip), `include/bhed/i18n.h`, `src/i18n.cpp`
(erzeugt), `gui/karteneditor.h` (GeoImportZustand::naeherung), `gui/app_karte_menue.cpp` (Einstellung BhedImportSimplify),
`gui/app_karte_geoimport.cpp`, `tools/handbuch/inhalt_karte9.py`, `inhalt_es.py`, `inhalt_cs.py` (ein Listenpunkt).

### Handbuchbilder (T2b)
`h_aseb_fenster`, `h_tut_geo_3`, `h_tut_geo_4` zeigen das Fenster "Geometry to brushes": neben "Fill volumes" steht jetzt die Auswahl
"Simplify curved surfaces" (0 (exact)). Der Bildlauf braucht nichts Neues.

### Gegenprobe (T2b, nach dem Umsetzen auf karte1 4af97508a)
- Selbsttests Direct3D 12: objbrush 40 OK (dazu die Schritte OBJBRUSH3 T2a und T2b), tutgeo 25 OK, ke_karte 397 OK, ke_bau 624 OK;
  Direct3D 11: objbrush 39 OK. Keiner rot (ein frueherer ke_bau-Lauf war rot: "Port 41286 nicht belegt: bind/listen 10048" - Port
  belegt durch parallele Laeufe; wiederholt gruen).
- karteobjbrush 0 Fehler (t1: 5 FEHL). ctest -j8 im eigenen Bauordner: 295 von 295. Lints 0 von 33. `tools/gen_i18n.py` und
  `tools/gen_hilfe_orte.py` ohne Unterschied (7170 Texte).

### Changelog (T2b)
- en: Geometry to brushes window: new choice "Simplify curved surfaces" (0 = exact, the default, or 1, 2, 4, 8 units, with Fill volumes).
  Curved open surfaces (vaults, statues, hulls) become one brush per triangle; above 0 they are first made of fewer, larger triangles -
  fewer brushes for a small change of shape, no point of the new surface further from the model than the chosen units, edges, seams and
  atlas borders stay exact.
- de: Fenster "Geometry to brushes": neue Auswahl „Gekrümmte Flächen vereinfachen“ (0 = genau, Vorgabe, oder 1, 2, 4, 8 Einheiten, mit
  „Volumen füllen“). Gekrümmte offene Flächen (Gewölbe, Statuen, Rümpfe) werden ein Brush je Dreieck; über 0 werden sie vorher aus weniger,
  größeren Dreiecken gebaut - weniger Brushes gegen eine kleine Formabweichung, kein Punkt der neuen Fläche weiter vom Modell als die
  gewählten Einheiten, Ränder, Nähte und Atlasgrenzen bleiben genau.
- zh: "Geometry to brushes" 窗口: 新增选项“简化曲面”(0 = 精确, 默认; 或 1、2、4、8 个单位, 需打开“填充体积”)。弯曲的开放表面(拱顶、雕像、
  船体)每个三角形成为一个画刷; 大于 0 时先用更少、更大的三角形重建 - 以很小的形状偏差换取更少的画刷, 新表面上没有任何点离模型超过所选单位,
  边缘、接缝和图集边界保持精确。
- ja: 「Geometry to brushes」ウィンドウ: 新しい選択肢「曲面を簡略化」(0 = 正確、既定、または 1、2、4、8 単位。「体積を埋める」と併用)。
  曲がった開いた面(ヴォールト、彫像、船体)は三角形ごとに 1 つのブラシになります。0 より大きいと、先に少数の大きな三角形で作り直します -
  わずかな形状のずれでブラシが減り、新しい面のどの点もモデルから選んだ単位より離れず、縁、継ぎ目、アトラスの境界は正確なままです。
- es: Ventana "Geometry to brushes": nueva opción "Simplificar superficies curvas" (0 = exacto, predeterminado, o 1, 2, 4, 8 unidades, con
  "Rellenar volúmenes"). Las superficies curvas abiertas (bóvedas, estatuas, cascos) se convierten en un brush por triángulo; por encima de
  0 se rehacen antes con menos triángulos más grandes: menos brushes a cambio de un pequeño cambio de forma, ningún punto de la nueva
  superficie más lejos del modelo que las unidades elegidas, y bordes, costuras y límites del atlas exactos.
- cs: Okno "Geometry to brushes": nová volba "Zjednodušit zakřivené plochy" (0 = přesně, výchozí, nebo 1, 2, 4, 8 jednotek, se zapnutým
  "Vyplnit objemy"). Zakřivené otevřené plochy (klenby, sochy, trupy) se stanou jedním brushem na trojúhelník; nad 0 se nejprve postaví z
  menšího počtu větších trojúhelníků - méně brushů za malou odchylku tvaru, žádný bod nové plochy dál od modelu než zvolené jednotky,
  okraje, švy a hranice atlasu zůstanou přesné.

# OBJBRUSH4 und OBJBRUSH5 (22.11.2026): Teil 1 - Formtreue im exakten Modus, jeder Brush kommt in der Karte an

Auftrag (main): Formtreue im exakten Modus (statue/tie: sichtbare Seiten bis 17/10 vom Netz), dann Tempo. OBJBRUSH4 fand mit einem
genaueren Messweg echte Fehler, die es seit Teil 1 gibt (schon in karte1); OBJBRUSH5 fand, warum die neuen Karten im Bildlauf "leaked"
meldeten und q3map2 "ignoring malformed structural brush: sides < 4" schrieb, und dass Brushes zwischen Rechnung und Karte verloren gingen.
Alles in `src/karte/geometrieimport.cpp`; Messweg `tests/karteobjbrush_messen.inc`.

## Messweg (OBJBRUSH4, OBJBRUSH5)
- Fehler des alten Messwegs: `abweichung()` zaehlte Seiten, an denen ein anderer Brush Seite an Seite anliegt, als sichtbar - die "17/10
  vom Netz" bei statue/tie waren solche verdeckten Seiten. Neu: der sichtbare Teil jeder Seite genau als Vielecke (Seite minus anliegende
  Gegenseiten).
- BILDSTRAHLEN: je Strahl von aussen die erste Vorderseite des Netzes gegen die erste gezeichnete Brush-Seite (caulk durchsichtig wie im
  Spiel): "Brush spaeter" (mehr als 0,5 hinter dem Netz: Loch oder Blick durch caulk), "nur Netz" (keine gezeichnete Seite: Loch),
  "frueher" / "nur Brushes" (eine Seite vor dem Netz oder wo das Netz nichts zeigt: Klappe, Keil); getrennt "hinter einem Brush".
  ABWEICHUNG_SICHTBAR, ABWEICHUNG_VORN, `--wo n` (Brush/Teil/Seite der groessten Abweichungen).
- EINFUEGEN (OBJBRUSH5): je Brush wie `importEinfuegen` ein Pinsel des Editors - fehlt er dort (unter 4 Seiten, entartet), Seiten ohne
  Wicklung; die genauen Seiten mit Kanten unter 0,1 verschweisst wie q3map2 (strukturell unter 4 Seiten = "malformed"), strukturelle
  duenner als 0,1, Ebenenpunkte jenseits 65536; die Zaehler des Imports (weggelassen, verdickt, detail). Damit misst die Messung, was in
  der Karte ankommt. Die Zahlen von "vor" unten zaehlen noch alle gerechneten Brushes, auch die, die der Editor verwarf.

## Ursachen und Abhilfen
- R1 `volumen()`: `naheTri` nur fuer offene Teile - bei geschlossenen blieb eine sichtbare Seite caulk, wenn nur ein fast gleiches Dreieck
  sie traegt (md3-Raster 1/64): Loch im Bild. Jetzt `naheBerechnen()` immer (wirkt nur in `sichtbareDreiecke`).
- R2 `blattNeu()`: `aufteilen` legt Flaechen bis kEps jenseits des Teilers ganz auf eine Seite; in Zellen duenner als 2 kZellProbe liegt
  dann noch Netz, und eine einzige Probe ordnete einen Splitter halb ausserhalb des Netzes fest ein (atst: 0,011 duenn, mit Textur bis 3,5
  neben dem Netz; x_wing 3,4). Nur geschlossene Teile: so eine Zelle an Schwerpunkt und Ecken (ein Viertel zur Mitte) pruefen, uneinig -
  leer. (Fuer alle Teile verworfen: offene Netze haben eine stetige Windungszahl, treppe 8 -> 32 Brushes, 3-5mal langsamer.)
- R4 `volumen()`: ein Dreieck gilt nur dann als ganz in anderen Teilen, wenn auch 28 Rasterproben bis an die Kanten darin liegen (statue
  Teil 2: Loch).
- R6 `hinten()` schneidet mit kEps - an fast parallelen Ebenen fiel eine Seite leer oder winzig weg, der Brush bzw. die vereinte Zelle
  (`zelleAus`) wurde groesser als die Zelle (Keile bis 32 Einheiten, einer bis an den Weltrand) oder verworfen (Loch). Jetzt genaue Ecken
  (`hintenGenau`, `eckenGenau`, `ueberragt`); ueberragte Ebenen der Zelle werden als Seite erzwungen (`pinselAusEbenen(..., muss)`,
  `zelleAusMit`).
- R7 (OBJBRUSH5, "leaked"): R6 nahm fuer die Punkte winziger Seiten die Ecken der Grundwindung (bis 131072). Die .map ist damit richtig,
  aber das Werkzeug des Bildlaufs nahm den Kasten aller Ebenenpunkte als Netzgrenze und legte den Raum bei +-630000 jenseits der Welt -
  q3map2 verwirft ihn (BoundBrush, brush.cpp :48: map 346, bsp 340 Brushes) und meldet "leaked". Abhilfe am Werkzeug (Raum aus den
  Raum-Brushes) und am Import: `punkteNah` - die Richtungen der Grundwindung, 64 Einheiten um den Fusspunkt der Zellmitte (q3map2 liest die
  Punkte als float).
- R8 (OBJBRUSH5, Messung ungleich Karte): `importEinfuegen` verwarf Pinsel, die der Editor nicht anlegen kann, wortlos (unter 4 Seiten,
  entartet - eine Seite bleibt offen). Das sind Splitter mit fast parallelen Seiten, duenner als die Genauigkeit des Editors
  (c_PLANE_DIST_EPSILON 0,02, c_PLANE_NORMAL_EPSILON 0,0001, ON_EPSILON 1/256): gewackelte Kiste vor 3 bis 14 je Kiste, Spielmodelle 0.
  Jetzt prueft `pinselAusEbenen`, durch das jeder Brush kommt, mit dem Editor selbst (`editorBaut`: Pinsel aus den drei Punkten,
  buildBRep). Kann er ihn nicht anlegen, wird er bei geschlossenen Teilen verdickt (`verdicken`: die breiten caulk-Seiten um 0,5, 0,25
  oder 0,1 nach aussen in die feste Nachbarzelle, der Kasten des Splitters als caulk; nur wenn jede Ecke im Netz liegt und der Editor ihn
  anlegt - schmale caulk-Streifen an Kanten bleiben, sonst ragte er heraus), sonst weggelassen (Zaehler `unbaubar`).
- R9 (OBJBRUSH5, "malformed"): q3map2 verschweisst in CreateBrushWindings Kanten unter 0,1 (brush.cpp :387 FixWindingAccu,
  DEGENERATE_EPSILON :159); bleiben einem strukturellen Brush weniger als 4 Seiten, meldet es "ignoring malformed structural brush: sides
  < 4" und macht ihn detail (facebsp.cpp :361-366). Ebenso bricht ein struktureller Brush duenner als ON_EPSILON 0,1 den Baum, auch wenn
  seine Seiten gross sind (ein flaches Tetraeder 0,02 dick ueber einer gewackelten Kistenseite: "Entity in solid", "leaked", obwohl kein
  Brush den Startpunkt enthaelt). `haltbarMachen` macht beide schon beim Import detail (dieselbe .bsp wie q3map2 sie baut, ohne Meldung);
  bleibt keine Seite, verwirft q3map2 ihn ohne Meldung (BoundBrush) - dann der Import auch. Die Nachbildung stimmt mit q3map2 ueberein
  (vor: atst 7/7, statue 5/5, cave_pillar 2/2, x_wing 1/1 Meldungen; detail-Brushes prueft q3map2 nicht - Teile unter 64 sind detail).
  Spielmodelle: atst 6, statue 6, cave_pillar 1 Brush detail (genau die, die q3map2 meldete); gewackelte Kisten 42 bis 69 (fast alle
  Zellen sind dort Scheiben duenner als 0,1 - siehe Offen).

## Messung vorher (karte1, T2b) / nachher (als Brushes, Raster 100; q3map2 -meta mit caulk-Raum 64)
| Modell | Brushes | davon in der Karte | q3map2-Fehlerzeilen | Loch im Bild (Brush spaeter / nur Netz) | Klappe (frueher / nur Brushes) | sichtbare Seiten -> Netz |
|---|---|---|---|---|---|---|
| atst | 341 -> 340 | 341 -> 340 | 7 -> 0 | 168/96 -> 1/0 | 5/3 -> 0/0 | 3,546 -> 0,170 |
| cave_pillar | 160 -> 159 | 160 -> 159 | 2 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,007 -> 0,012 |
| cell_wall | 26 -> 19 | 26 -> 19 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,000 -> 0,004 |
| crate | 51 -> 51 | 51 -> 51 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,000 -> 0,000 |
| hall | 1635 -> 1635 | 1635 -> 1635 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,002 -> 0,002 |
| kiste_w1 | 75 -> 77 | 68 -> 77 | 6 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,051 -> 0,059 |
| kiste_w2 | 64 -> 58 | 57 -> 58 | - -> - | 0/2 -> 0/1 | 164/273 -> 0/0 | 16,000 -> 0,062 |
| kiste_w3 | 74 -> 61 | 64 -> 61 | - -> - | 0/833 -> 0/0 | 86/166 -> 0/0 | 8,000 -> 0,047 |
| kiste_w4 | 65 -> 58 | 58 -> 58 | - -> - | 0/0 -> 0/1 | 79/189 -> 0/0 | 8,000 -> 0,045 |
| kiste_w5 | 73 -> 59 | 59 -> 59 | 3 -> 0 | 0/9 -> 0/2 | 186/314 -> 0/1 | 16,000 -> 0,070 |
| kiste_w6 | 82 -> 76 | 72 -> 76 | - -> - | 0/1 -> 0/1 | 282/740 -> 0/0 | 99967,971 -> 0,047 |
| kiste_w7 | 84 -> 79 | 81 -> 79 | - -> - | 19/6 -> 0/3 | 60/116 -> 0/0 | 8,000 -> 0,109 |
| kiste_w8 | 79 -> 73 | 74 -> 73 | 7 -> 0 | 0/10 -> 0/3 | 41/67 -> 0/0 | 5,333 -> 0,063 |
| pillar | 158 -> 158 | 158 -> 158 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,000 -> 0,000 |
| pillar_base | 139 -> 139 | 139 -> 139 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,000 -> 0,000 |
| rock | 36 -> 36 | 36 -> 36 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,002 -> 0,002 |
| s_crate_01 | 105 -> 105 | 105 -> 105 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,000 -> 0,000 |
| statue_sith_lord | 1399 -> 1404 | 1399 -> 1404 | 5 -> 0 | 220/245 -> 0/0 | 0/0 -> 0/0 | 0,075 -> 0,059 |
| tie_fighter | 731 -> 731 | 731 -> 731 | 0 -> 0 | 0/0 -> 0/0 | 1/0 -> 1/0 | 1,564 -> 1,564 |
| treppe_offen | 8 -> 8 | 8 -> 8 | 0 -> 0 | 0/0 -> 0/0 | 0/0 -> 0/0 | 0,000 -> 0,000 |
| x_wing_nogear | 221 -> 248 | 221 -> 248 | 1 -> 0 | 5/10 -> 0/0 | 5/5 -> 0/0 | 3,426 -> 0,013 |

- kiste_w1..w8: Wuerfel 64 mit 4 x 4 Vierecken je Seite, jeder innere Punkt um -2..2 x 1/64 entlang der Normalen gewackelt (wie das
  Raster der md3), acht Saaten. "vor" zaehlte dort Brushes, die nie in die Karte kamen; die Loecher und Keile darin waren echt.
- Uebrig (nachher): gewackelte Kisten 1 bis 3 Strahlen "nur Netz" von 205 480 (wo ein Splitter weder anzulegen noch zu verdicken war,
  0 bis 3 je Kiste weggelassen), atst 1 Strahl "spaeter", tie 1 "frueher" (wie vorher).
- Kollision (`--kollision`, 2000 Spuren als Punkt und Figur, CM_BoxTrace an der Karte; je Modell als Brushes und als Clip): "Loch" gegen
  das Netz bei allen 16 Modellen wie vorher; "frueher" (Brush ragt heraus) weniger: kiste_w5 158 -> 140, kiste_w8 115 -> 70, cell_wall
  74 -> 71. Spaeter als vorher trifft die Figur bei atst (15), x_wing (5) und den Kisten - dort, wo vorher Keile und Klappen herausragten.
- q3map2: 16 Modelle als Brushes und als Clip = 32 Karten, alle Rueckgabe 0, keine Zeile mit error, leaked, exceeded, backwards,
  malformed, mirrored/duplicate/degenerate plane; jede Karte hat in der .bsp so viele Brushes wie in der .map.
- Zeit (unter Last, nur Hinweis): rock 57 -> 139 ms, statue 116 -> 169 ms, hall 217 -> 278 ms (blattNeu rechnet bei geschlossenen
  Teilen die Ecken jedes Blatts, dazu die Pruefung je Brush) - Teil 2.

## Rot/Gruen
- `karteobjbrush` (Unit), Block "Formtreue: geschlossene Kiste mit fast gleichen Ebenen" (6 Saaten): gegen den Code von karte1 14 FEHL
  (Strahlen vor/hinter dem Netz, Seiten bis 32 vom Netz, "jeder Brush kommt im Editor an": 57 von 72, 63 von 71, ...; q3map2 strukturell
  unter 4 Seiten 1 bis 7; Ebenenpunkte jenseits 65536 bis 18); jetzt 0 Fehler. Modi: t1 5 FEHL (wie bisher), alt 27 FEHL.
- q3map2-Laeufe: vor 7/5/2/1 Meldungen (atst/statue/cave_pillar/x_wing), gewackelte Kisten 3 bis 7; neu 0.
- Bildlauf (gebaute Karte von aussen, msaa 1, 14 Kameras je Modell, vorher gegen nachher, 7 Modelle):
  crate, cave_pillar Bildpunkt fuer Bildpunkt gleich; atst 0,038 %, statue 0,096 %, x_wing 0,006 %, cell_wall 0,012 % der Bildpunkte anders
  - angesehen: vorher ein schwarzer Spalt (Blick durch caulk ins Leere) neben dem linken Bein des atst, nachher dort die Flaeche des Modells.
  kiste_w5 17,8 %: vorher ragte ein Keil bis z 32736 durch den Raum (q3map2 "Size: ... to 202, 202, 32736"), die Kameras standen in ihm und
  sahen schwarz; nachher die Kiste mit ihrer Textur. Alle Karten des Bildlaufs ohne Fehlerzeile.

## Offen
- Gewackelte Kisten: fast jede Zelle ist eine Scheibe duenner als 0,1 (jede fast gleiche Ebene teilt den ganzen Wuerfel) - als detail
  baut q3map2 sie sicher, aber die Kiste dichtet die Karte dann kaum ab. Besser: fast gleiche Ebenen (bis 2/64) vor dem Teilen zu einer
  zusammenlegen - weniger Brushes, keine Scheiben. Bei den Modellen des Spiels kommt das nicht vor (keine Scheiben ausser den gemeldeten).
- 0 bis 3 Splitter je gewackelter Kiste lassen sich weder anlegen noch verdicken (eine Ecke laege ausserhalb des Netzes): 1 bis 3 Strahlen
  "nur Netz" von 205 480.

## Geänderte gemeinsame Dateien (Teil 1)
`include/bhed/karte/geometrieimport.h` (TeilErgebnis::Zellen: unbaubar, verdickt, q3detail). Keine Texte, kein Handbuch.

## Handbuchbilder (Teil 1)
Keine (die Bilder zeigen Fenster und Ablauf, nicht die einzelnen Brushes).

## Gegenprobe (Teil 1, auf karte1 2b471d82b)
- Selbsttests Direct3D 12: objbrush 40 OK, tutgeo 25 OK, ke_karte 397 OK, ke_bau 624 OK, teil13b 7 OK, editorportal 21 OK;
  Direct3D 11: objbrush 39 OK. Keiner rot.
- Lints 0 von 33. `tools/gen_i18n.py` und `tools/gen_hilfe_orte.py` ohne Unterschied.
- karteobjbrush 0 Fehler; ctest -j8 im eigenen Bauordner: 295 von 295.

## Changelog (Teil 1)
- en: Import geometry as brushes / Convert model to brushes, exact mode: the brushes follow the model exactly - no holes, no textured flaps
  beside the model and no wedges sticking out where faces are almost in the same plane (models on the md3 grid); every computed brush now
  arrives in the map (thin splinters the editor cannot build are thickened into the solid instead of silently missing), and q3map2 no
  longer reports "ignoring malformed structural brush" or a leak for imported models (brushes thinner than q3map2 can use are detail).
- de: Import geometry as brushes / Convert model to brushes, genauer Modus: die Brushes folgen dem Modell genau - keine Löcher, keine
  texturierten Klappen neben dem Modell und keine herausragenden Keile, wo Flächen fast in einer Ebene liegen (Modelle im md3-Raster);
  jeder gerechnete Brush kommt jetzt in der Karte an (dünne Splitter, die der Editor nicht anlegen kann, werden ins Volumen verdickt statt
  wortlos zu fehlen), und q3map2 meldet bei importierten Modellen kein "ignoring malformed structural brush" und kein Leck mehr (Brushes,
  die für q3map2 zu dünn sind, werden detail).
- zh: Import geometry as brushes / Convert model to brushes 精确模式: 画刷精确贴合模型 - 不再有孔洞, 模型旁不再有带纹理的翻片, 在几乎共面的
  表面处不再有突出的楔形(md3 网格上的模型); 每个计算出的画刷现在都会进入地图(编辑器无法建立的细碎片会向实体内部加厚, 而不是悄悄缺失),
  q3map2 对导入的模型不再报告 "ignoring malformed structural brush" 或泄漏(对 q3map2 来说太薄的画刷设为 detail)。
- ja: Import geometry as brushes / Convert model to brushes の正確モード: ブラシがモデルに正確に沿うようになりました - 穴、モデル横の
  テクスチャ付きのフラップ、ほぼ同一平面の面で突き出るくさびがなくなりました(md3 グリッド上のモデル)。計算したブラシはすべてマップに
  入ります(エディタが作れない薄い破片は黙って欠けるのではなく内部へ厚くします)。インポートしたモデルで q3map2 が "ignoring malformed
  structural brush" やリークを報告することもなくなりました(q3map2 には薄すぎるブラシは detail になります)。
- es: Import geometry as brushes / Convert model to brushes, modo exacto: los brushes siguen exactamente al modelo - sin agujeros, sin
  solapas con textura junto al modelo y sin cuñas que sobresalen donde las caras están casi en el mismo plano (modelos en la rejilla md3);
  cada brush calculado llega ahora al mapa (las astillas finas que el editor no puede crear se engrosan hacia el sólido en lugar de faltar
  sin aviso), y q3map2 ya no informa "ignoring malformed structural brush" ni una fuga con modelos importados (los brushes demasiado finos
  para q3map2 pasan a detail).
- cs: Import geometry as brushes / Convert model to brushes, přesný režim: brushe přesně sledují model - žádné díry, žádné otexturované
  klapky vedle modelu a žádné vyčnívající klíny tam, kde plochy leží téměř v jedné rovině (modely v mřížce md3); každý spočítaný brush se
  nyní dostane do mapy (tenké třísky, které editor nedokáže vytvořit, se zesílí dovnitř tělesa, místo aby potichu chyběly), a q3map2 u
  importovaných modelů už nehlásí "ignoring malformed structural brush" ani únik (brushe příliš tenké pro q3map2 jsou detail).

# OBJBRUSH6 (28.11.2026): "Modell zu Brush" schneller, Bit fuer Bit dasselbe Ergebnis

Auftrag (shank 28.11., "Modell zu Brush schneller"): der exakte Modus von Convert model to brushes / Import geometry as brushes
(`src/karte/geometrieimport.cpp`) soll schneller werden, bei Byte fuer Byte gleichem Ergebnis - gleiche Brushes, gleiche .map, gleiche
Kartenpruefung. OBJBRUSH5 hatte gemessen: Gewoelbe mit Atlas je Viereck (457 Brushes) 42,6 s, davon 27 s in `pinselAusEbenen`
(18 ms je Brush) und rund 18 s in `zelleAusgeben`; der Stein (rock) 57 -> 139 ms (`blattNeu`).

## Ursache
Jede Stelle, die einen konvexen Koerper aus Halbraeumen braucht, rechnet die Windungen wie CreateBrushWindings: je Ebene die Grundwindung
(131072 gross), der Reihe nach an jeder anderen Ebene geschnitten - n mal n Schnitte. Das geschah fuer dieselben Ebenen immer wieder:
- `zelleAusgeben` teilt eine feste Zelle, deren sichtbare Seite Dreiecke mit verschiedener Abbildung zeigt, an einer Kante und ruft sich
  fuer beide Haelften selbst auf (bis 24 tief). Jede Stufe rechnete alle Windungen neu, dann `pinselAusEbenen` fuer das Blatt noch zweimal
  (Seiten, Kasten) und beim zweiten Versuch (ergaenzt) noch einmal. Das Gewoelbe (528 Dreiecke, 296 Ebenen) hat eine einzige feste Zelle
  mit Hunderten Ebenen; jedes Viereck zeigt zwei Atlasfelder, also wird sie hunderte Male geteilt, und jede Haelfte schleppt alle Ebenen
  mit (die meisten beruehren sie nicht mehr, kosten aber in jeder Kette).
- `blattNeu` (OBJBRUSH4: bei geschlossenen Teilen jedes Blatt, bei offenen jedes, dessen Probe nicht in der Zelle liegt) rechnete die
  Windungen des ganzen Pfads von der Wurzel - der Pfad ist so tief wie der Baum.
- `zelleAus` (zellenVereinen) rechnete in bis zu fuenf Runden dieselben Windungen und die doppelten Ebenen (n mal n Paare) neu, `auslaufen`
  in jedem Durchgang die Windungen jeder festen Zelle.
- jeder Schnitt legte eine neue Windung an (Speicher je Schnitt).

## Der Ansatz der Uebergabe, geprueft und verworfen
Vorschlag (OBJBRUSH5): Ebenen weglassen, hinter denen alle genauen Ecken der Zelle deutlich liegen (abst < -10 kEps). Das ist nicht
dieselbe Rechnung: die Ketten beginnen mit der Grundwindung, und eine fuer die fertige Zelle ueberfluessige Ebene schneidet die
Zwischenwindungen trotzdem - ohne sie entstehen die Ecken auf anderem Weg (andere Rundung, anderer erster Punkt, damit andere drei Punkte
je Seite in der .map), und die Entscheidungen mit Schwellen (Flaeche unter 0,01, ueberragt, Kasten, Splitter) fallen anders. Nachgebaut
als Versuch (Stand "weg", nie committet: in `zelleAusgeben` vor jeder Stufe die Ebenen weg, hinter denen alle Ecken aus `eckenGenau`
weiter als 10 kEps liegen) und gegen karte1 verglichen (o6_gleich g1, 23 Modelle als Brushes und als Clip): 16 von 46 Karten anders,
darunter mit anderer Zahl der Brushes x_wing_nogear 248 -> 244, atst 340 -> 341, gewoelbe_atlas 457 -> 431; dazu crate, s_crate_01,
cave_pillar, cell_wall, tie_fighter (andere Punkte in der .map) und die gewackelten Kisten w2, w5, w6, w8 (je als Brushes und als
Clip). Verworfen.

## Verfahren: dieselbe Rechnung, nur einmal
Alle Schnitte bleiben dieselben, in derselben Reihenfolge, mit denselben Zahlen - nur wird nichts mehr doppelt gerechnet:
- (A) `windungenMit`: eine Teilung in `zelleAusgeben` haengt ihre Ebene hinten an die Ebenen der Zelle. Die Kette jeder alten Ebene ist
  dann die alte, um genau einen Schnitt verlaengert (endete sie schon, bleibt sie), die der neuen laeuft ueber alle alten. Statt n mal n
  Schnitten je Stufe n + n. `zelleAusgeben` bekommt die Windungen der Zelle mit und reicht sie an `pinselAusEbenen` weiter.
- (B) `pinselAusEbenen(..., fertig)`: nimmt die mitgebrachten Windungen fuer die Seiten, den Kasten und den zweiten Versuch.
- (C) `PfadSeiten`: `zellen` haelt je Stufe des Pfads die Seiten der Zelle (nur Windungen mit drei Punkten - eine kuerzere Kette bleibt
  leer), aber erst, wenn ein Blatt sie braucht, dann aus der tiefsten Stufe darueber (`seitenMit`). `blattNeu` nimmt sie von dort; die
  festen Zellen bekommen sie mit (`festeSeiten`), `auslaufen` und `zelleAus` rechnen sie nicht neu.
- (D) `zelleAus`: Windungen und doppelte Ebenen einmal fuer alle Runden; doppelte nur unter Ebenen mit Abstaenden bis 2e-6 auseinander
  gesucht (nach d geordnet - alle anderen Paare verfehlen die Bedingung 1e-6 ohnehin, das Ergebnis haengt nicht von der Reihenfolge ab).
- (E) `hintenIn`/`kette`/`hintenGenauIn`: die Ketten wechseln zwischen zwei Puffern statt fuer jeden Schnitt neuen Speicher anzulegen.
Kein Schwellwert, keine Naeherung, keine andere Reihenfolge.

## Belege
Messweg neu: `karteobjbrush messen <datei> --roh <datei>` schreibt alles, was `teilUmwandeln` liefert, ohne Rundung (Zaehler je Teil,
je Brush detail und jede Seite: Shader, die drei Punkte und st als %a) - die .map rundet auf 10 Stellen und wuerde eine Abweichung im
letzten Bit verschweigen. Verglichen wird je Modell und Art (Brushes, Clip) mit `cmp`: die .map (`--map`, mit caulk-Raum und
info_player_start), die Rohausgabe und die Zeilen der Messung (MESSUNG, EINFUEGEN, ohne Zeitangabe). Stand "vor" = karte1-Code mit dem
neuen Messweg.
- Modelle des bisherigen Messwegs (OBJBRUSH5: 12 Spielmodelle, treppe_offen, gewackelte Kisten w1-w8, dazu gewoelbe_durch wie im
  Selbsttest objbrush und gewoelbe_atlas, dasselbe mit eigenem Atlasfeld je Viereck): 46 von 46 Karten, Rohausgaben und Messzeilen gleich (Zwischenstaende neu2,
  neu3, neu4 je 46/46).
- Alle 431 Modelle unter models/map_objects/ der assets*.pk3, als Brushes und als Clip: 862 von 862 gleich, keins nicht lesbar.
- Unit-Test `karteobjbrush` in allen drei Modi (neu, t1, alt): Ausgabe ohne Zeitangaben gleich; neu 0 Fehler, t1 5, alt 27 wie bisher.
- q3map2 -meta: die 32 Karten von OBJBRUSH5 (16 Modelle als Brushes und als Clip) Rueckgabe 0, keine Fehlerzeile, in der .bsp so viele
  Brushes wie in der .map. Dazu erstmals gebaut kiste_w2/w3/w4/w6/w7 und die Gewoelbe (46 Karten): kiste_w4 als Brushes "Entity in
  solid ... leaked", .bsp 63 statt 64 Brushes (als Clip 59 statt 60) - die .map ist byte-gleich zu der aus karte1 (kein Folgefehler,
  siehe Offen).
- Selbsttests (auf karte1 097c8349d): Direct3D 12 objbrush 40 OK, tutgeo 25 OK, ke_bau 624 OK, teil13b 7 OK, editorportal 21 OK;
  Direct3D 11 objbrush 39 OK - wie bei OBJBRUSH5. Die Dateien, die diese Selbsttests schreiben (strasse.obj mit Atlas, kiste_offen,
  kiste_schwebend, gewoelbe, beispiel_geo von TUT-GEO, der Export aus ke_bau), alt gegen neu: 12 von 12 gleich.
- Lints 0 von 33, `tools/gen_i18n.py` und `tools/gen_hilfe_orte.py` ohne Unterschied, ctest -j8 im eigenen Bauordner: 295 von 295.

## Zeiten vorher/nachher
Unter der Messsperre (28.11. 09:37-09:41, je ein Prozess, `karteobjbrush messen <modell> --art pinsel --raster 16`, gemessen wird nur
`teilUmwandeln` aller Teile), je Modell drei Durchgaenge abwechselnd karte1 und neu, Median; "T2b" = der Stand vor den Formtreue-Fixes
von OBJBRUSH4/5 (o5_exe/vor.exe), nur fuer rock, statue_sith_lord, hall (dort hatte OBJBRUSH5 den Rueckschritt gesehen) und atst:

| Modell | karte1 (ms) | neu (ms) | Faktor | T2b vor den Formtreue-Fixes (ms) |
|---|---|---|---|---|
| crate | 7 | 5 | 1,4 | - |
| s_crate_01 | 46 | 19 | 2,4 | - |
| pillar | 154 | 47 | 3,3 | - |
| pillar_base | 54 | 21 | 2,6 | - |
| cave_pillar | 35 | 13 | 2,7 | - |
| rock | 146 | 27 | 5,4 | 52 |
| cell_wall | 8 | 5 | 1,6 | - |
| hall | 282 | 117 | 2,4 | 209 |
| x_wing_nogear | 84 | 54 | 1,6 | - |
| tie_fighter | 418 | 99 | 4,2 | - |
| atst | 122 | 71 | 1,7 | 78 |
| statue_sith_lord | 157 | 81 | 1,9 | 109 |
| treppe_offen | 2 | 2 | 1,0 | - |
| kiste_w1 | 51 | 23 | 2,2 | - |
| kiste_w2 | 52 | 22 | 2,4 | - |
| kiste_w3 | 44 | 22 | 2,0 | - |
| kiste_w4 | 42 | 21 | 2,0 | - |
| kiste_w5 | 79 | 28 | 2,8 | - |
| kiste_w6 | 59 | 26 | 2,3 | - |
| kiste_w7 | 55 | 27 | 2,0 | - |
| kiste_w8 | 97 | 32 | 3,0 | - |
| gewoelbe_durch | 941 | 159 | 5,9 | - |
| gewoelbe_atlas | 35401 | 185 | 191,4 | - |
| Summe 23 Modelle | 38336 | 1106 | 35 | - |
| Summe ohne gewoelbe_atlas | 2935 | 921 | 3,2 | - |

- Das Gewoelbe mit eigenem Atlasfeld je Viereck (der Fall der Uebergabe, dort 42,6 s unter Last): 35,4 s -> 0,19 s.
- Der Stein: 146 -> 27 ms, schneller als vor den Formtreue-Fixes (52 ms); ebenso hall, statue_sith_lord, atst.
- Alle 431 Modelle aus models/map_objects (unter Last, zwei Prozesse, nur Hinweis): als Brushes zusammen 36,8 -> 11,5 s, als Clip
  31,0 -> 9,4 s; das langsamste (mp_sphere) 2,7 -> 0,16 s.
- Profil des Gewoelbes (Zeitnahme o6_patch_zeit.py, unter Last; die Uhren selbst verlangsamen, zusammen 89,7 s): vorher die Windungen
  je Stufe in `zelleAusgeben` 35,1 s, in `pinselAusEbenen` die der Seiten 26,7 s und die des Kastens 26,3 s (1487 Aufrufe). Nachher
  (0,3 s mit Uhren) sind die groessten Reste `windungenMit` (die Kette der neuen Ebene ueber alle Ebenen der Zelle - gehoert zur
  Rechnung) und `zellen`; beim Stein die Vereinigungsversuche in `zellenVereinen` (je Versuch `zelleAus` mit eigenen Windungen).

## Offen
- Gewackelte Kisten (fast gleiche Ebenen vor dem Teilen zusammenlegen) - aendert das Ergebnis, nicht in diesem Auftrag (Offen OBJBRUSH5).
- Der Ansatz "Ebenen weglassen" gaebe beim Gewoelbe weniger Brushes (457 -> 431) - eine Aenderung des Ergebnisses, nur mit Auftrag und
  Formtreue-Messung.
- kiste_w4 (gewackelte Kiste, Saat 4): q3map2 meldet "Entity in solid", "leaked" und "node without a volume ... tiny portals" und laesst
  einen Brush weg - schon mit dem Code von karte1 (dieselbe .map). Vermutlich wie R9 ein struktureller Splitter, den `haltbarMachen` nicht
  als zu duenn erkennt. Gehoert zu den gewackelten Kisten (OBJBRUSH5 Offen); bei den 431 Spielmodellen nicht geprueft (q3map2 nur fuer
  die 46 Karten).

## Geaenderte gemeinsame Dateien
Keine (nur `src/karte/geometrieimport.cpp`, `tests/karteobjbrush_messen.inc` (--roh), diese Notizen). Keine Texte, kein Handbuch, keine
Handbuchbilder.

## Changelog
- en: Import geometry as brushes / Convert model to brushes, exact mode: much faster with exactly the same brushes - curved models with
  many faces and atlas textures gain the most (a vault with its own atlas field on every quad: 35 s before, 0.2 s now), rocks and
  other closed models are now faster than before the last accuracy fixes.
- de: Import geometry as brushes / Convert model to brushes, genauer Modus: deutlich schneller bei genau denselben Brushes - am meisten
  bei gekruemmten Modellen mit vielen Flaechen und Atlas-Texturen (ein Gewoelbe mit eigenem Atlasfeld auf jedem Viereck: vorher
  35 s, jetzt 0,2 s), Steine und andere geschlossene Modelle sind jetzt schneller als vor den letzten Genauigkeitskorrekturen.
- zh: Import geometry as brushes / Convert model to brushes 精确模式: 速度大幅提升, 生成的画刷完全相同 - 对面数多且使用图集纹理的曲面
  模型提升最大(每个四边形都有自己图集区域的穹顶: 以前 35 秒, 现在 0.2 秒), 岩石等封闭模型现在比上次精度修正之前还快。
- ja: Import geometry as brushes / Convert model to brushes の正確モード: ブラシはまったく同じまま大幅に高速化しました - 面が多く
  アトラステクスチャを使う曲面モデルほど効果が大きく(四角形ごとに別のアトラス領域を持つドーム: 以前は 35 秒、現在は
  0.2 秒)、岩などの閉じたモデルは前回の精度修正より前よりも速くなりました。
- es: Import geometry as brushes / Convert model to brushes, modo exacto: mucho más rápido con exactamente los mismos brushes - lo que
  más gana son los modelos curvos con muchas caras y texturas de atlas (una bóveda con su propio campo de atlas en cada cuadrilátero:
  antes 35 s, ahora 0,2 s); las rocas y otros modelos cerrados son ahora más rápidos que antes de las últimas correcciones de precisión.
- cs: Import geometry as brushes / Convert model to brushes, přesný režim: výrazně rychlejší se zcela stejnými brushi - nejvíce získají
  zakřivené modely s mnoha plochami a atlasovými texturami (klenba s vlastním polem atlasu na každém čtyřúhelníku: dříve 35 s, nyní
  0,2 s), kameny a jiné uzavřené modely jsou nyní rychlejší než před posledními opravami přesnosti.

# OBJBRUSH7 (28.11.2026): jeder Brush kommt so in die .map und durch q3map2, wie er gerechnet ist

Auftrag (main, Fund von OBJBRUSH6): die gewackelte Kiste kiste_w4 (Saat 4) baut q3map2 mit "Entity in solid ... leaked" und laesst einen
Brush weg (map 64, bsp 63). Vermutung von OBJBRUSH6: ein Splitter, den `haltbarMachen` nicht als zu duenn erkennt - pruefen, nicht
uebernehmen. Ziel: dicht und vollstaendig in der .bsp, so wie q3map2 die Brushes sieht; Regeln wie R7 bis R9.

## Befund
q3map2 (-meta, ein Faden) ueber 896 Karten - 448 Modelle (Messweg, gewackelte Kisten w1-w8, Gewoelbe, die Dateien der Selbsttests, die
431 map_objects der assets*.pk3), je als Brushes und als Clip -, Stand OBJBRUSH6: Rueckgabe ueberall 0, aber 7 Karten fehlerhaft, mit
5 Ursachen. Die Vermutung stimmt nur halb: kiste_w4 hat zwei voneinander unabhaengige Fehler, keiner ist ein Splitter unter 0,1.
1. kiste_w4 (Brushes und Clip), Brush 4: der Editor gibt 2 seiner 7 Seiten keine Wicklung, und die .map schreibt nur Seiten mit Wicklung
   (kartenformat.cpp `pinselSchreiben`, wie NRCs BrushTokenExporter). Ohne die beiden reicht der Brush in der .map bis y = 8,35 Mio.;
   q3map2 verwirft ihn ohne Meldung (CreateBrushWindings/BoundBrush, brush.cpp :318, :48). Daher map 64 / bsp 63.
2. desert_crawler_junk5 (Brushes und Clip): ein Pinsel mit weniger als 4 beitragenden Seiten - `bRepBauen` leert dann alle Wicklungen,
   `editorBaut` (nur anzahl >= 4 und nicht entartet) nahm ihn trotzdem an; in der .map steht nur "// brush n".
3. taspir_floor_joist (Brushes und Clip): eine Platte 0,012 dick. q3map2 macht die eine Normale achsgerade (SnapNormal, map.cpp :154,
   zwei Komponenten unter 0,00025) und findet zur Gegenseite dann dieselbe Ebene umgedreht (PlaneEqual mit distanceEpsilon 0,005):
   "mirrored plane", der Brush faellt weg (RemoveDuplicateBrushPlanes :1128).
4. hoth_window (Brushes): "Entity in solid" im zweiten Durchgang - ein Fehler im M3-Vermerk der q3map2-Portierung (unten), offen.
5. kiste_w4 (Brushes), Brush 3: ein flaches Tetraeder 47 x 47, hoechstens 0,14 dick (Breite nach R9 0,14, aber 91 % der groessten
   Flaeche duenner als 0,1). SplitBrush (brush.cpp :703: vorn weniger als 0,1 -> ganz nach hinten, so auch im Original) legt an der Ebene
   y = -32 von Brush 26 das Stueck x < 0, z < 0 (vorn hoechstens 0,024) ganz nach hinten, in das Aussenblatt (-96..0, -96..-32, -96..0),
   das damit fest wird: "Entity in solid", "leaked". Nachgestellt: nur Brush 3 und 26 mit dem Raum lecken, ohne einen von beiden nicht
   (o7_suche.py, das Blatt aus der .bsp mit o7_bspblatt.py). Offen.

Fund P (Ursache 1 im Grossen, `o7_export.py`: .map gegen Rohausgabe): die geschriebenen Brushes waren oft groesser als die gerechneten
- ueber 0,01 bei 1059 Brushes in 252 Karten, ueber 0,1 bei 145 in 84, ueber 0,5 bei 57 in 41, ueber 4 bei 27 in 21 (kiste_w5 63,9;
roof_top_podbod 14,5; imperial_crate_02 11,5; taspir_floor_joist 11,4). q3map2 baut sie ohne Meldung; im Bild sah man sie (unten).

## Messweg (tests/karteobjbrush_messen.inc)
- `--editorgrund`: je Seite ohne Wicklung im Editor der Grund (wie `Pinsel::wicklungenBauen`/`bRepBauen`, NRC brush.h buildWindings/
  buildBRep) und ob der Brush sie braucht (ohne genau diese Seite mehr als 0,01 groesser), dazu wie viel groesser der geschriebene Brush
  ist (EDITORGRUND; mit O7_GRUND=1 je Seite eine Zeile). Stand OBJBRUSH6, 862 lesbare Karten: fast gleiche Normale (plane_unique) 1044
  Seiten, davon 477 noetig; Schnitt leer (Splitterseiten) 856, davon 94; Aufraeumen (Kanten unter 1/256) 284, davon 184; Pinsel leer
  28, davon 6.
- `--wieder`: dieselbe Messung an der geschriebenen und wieder gelesenen .map (`wiederGelesen`: Einfuegen wie Insert, karteSchreiben,
  karteLesen) - so sieht q3map2 die Brushes. `--bild`: die Strahlen wie im Bild (BILDSTRAHLEN) ohne die teure Abweichung.

## Ursache und Abhilfe (R10, src/karte/geometrieimport.cpp)
Der Editor (NRC 1:1) laesst eine Seite ohne Wicklung, wenn eine andere fast dieselbe Normale hat (`plane_unique`/`plane3_inside`: jede
Komponente bis 0,001 gleich - die mit dem groesseren Abstand faellt weg, auch als Schnittebene), wenn die Schnitte sie zu einem Splitter
machen oder die Aufraeumschritte (Kanten unter 1/256) sie auf zwei Punkte bringen; die .map schreibt sie dann nicht. Bei Modellen im
md3-Raster liegen nebeneinander fast gleiche Ebenen, ein Zellbrush hat oft zwei oder mehr davon als aeussere Seiten (die Kappe einer
gewackelten Seite aus bis zu 16 leicht geneigten Flaechen). Abhilfe an der Ursache, sonst wie R8:
- `editorUrteil` (ersetzt `editorBaut`): legt der Editor ihn an, schreibt er mindestens 4 Seiten, behaelt q3map2 den so geschriebenen
  Brush (`q3::behaelt`), und ist er nicht groesser als gerechnet (kEps 0,01)? Fehlt ihm eine Seite wegen fast gleicher Normale, die er
  braucht: aufteilen.
- `q3::behaelt` rechnet wie q3map2 (NRC 20260114): die Punkte, wie q3map2 sie aus der .map liest; MapPlaneFromPoints (PlaneFromPoints in
  double), FindFloatPlane (Plane3f, SnapPlaneImproved mit SnapNormal, PlaneEqual mit normalEpsilon 0,00005 und distanceEpsilon 0,005,
  die drei Punkte naeher als distanceEpsilon) und RemoveDuplicateBrushPlanes innerhalb des Brushs (keine Ebene, doppelt, gespiegelt);
  CreateBrushWindings mit brushMinMaxFromPlanes, solve3Planes, BaseWindingForPlaneAccu, ChopWindingInPlaceAccu, FixWindingAccu/
  SnapWeldVectorAccu, float-Windungen und BoundBrush. Die Zahl aus der .map (`gelesen`) ohne Text: v * 10^10 auf die naechste ganze Zahl
  (fma gibt den Rest des Produkts genau), durch 10^10 - geprueft gegen strtod(dezimal(v)) an allen Punkten aller 896 Laeufe:
  0 Abweichungen. Bei mehr als 12 Seiten ueberspringt brushMinMaxFromPlanes Paare von Ebenen, deren Gerade nirgends in allen um
  ON_EPSILON erweiterten Halbraeumen liegt, und dritte Ebenen, die sie ausserhalb davon schneiden (mit Spielraum fuer die Rundung) -
  dieselben Ecken; die Windungen wechseln zwischen zwei Puffern.
- `aufteilen`: je Seite k der Gruppe (alle ueber "fast gleiche Normale" verbundenen Seiten) der Teil, in dem k begrenzt
  (n_k . p - d_k >= n_j . p - d_j fuer jede andere Seite j der Gruppe, als Halbraum (n_j - n_k) . p <= d_j - d_k); dort liegen die
  anderen Seiten der Gruppe ausserhalb. Die Seiten bleiben, wie sie sind (Shader, Punkte, st), die Teilungsseiten sind caulk zwischen
  den Teilen. Jeder Teil muss selbst so in die .map kommen (sonst weiter geteilt, bis 8 Stufen); einen Teil, den der Editor nicht
  anlegt oder q3map2 verwirft, wie R8 (verdicken, sonst faellt er weg - wie er auch in der .map bzw. bei q3map2 wegfiele).
- `nurInnen`: ragt der geschriebene Brush nur ins Innere eines geschlossenen Teils (jede ueberstehende Ecke, ein Hundertstel zur Mitte,
  im Netz - wie verdicken prueft), bleibt er, wie er ist.
- sonst R8: verdicken (geschlossene Teile; auch der verdickte Brush muss so in die .map kommen, sonst aufgeteilt). Geht das nicht und legt
  der Editor ihn gar nicht an bzw. verwirft q3map2 ihn, wird er weggelassen wie bisher; ragt er nur hinaus, bleibt er (weggelassen gaebe
  er ein Loch).

## q3map2: M3-Vermerk (Ursache 4) - offen
BuildFaceTree_r (facebsp.cpp, BehavEd Stufe 6 aus PR #316, M3 sliver) vermerkt Seiten ANDERER Ebenen, die innerhalb ON_EPSILON auf der
Knotenebene liegen (coplanarBrushes); FilterBrushIntoTree_r schickt den Brush dann ganz auf die vermerkte Seite. Eine Seite auf der
eigenen Ebene des Knotens wird nicht vermerkt. Hat ein duenner Keil eine Seite auf der Knotenebene und die fast gegenueberliegende
innerhalb 0,1, ist nur diese vermerkt - der Brush geht ganz nach vorn, vor seine eigene Seite (hoth/window als Brushes: Brush 222 im
Aussenblatt, "Entity in solid"). Probe (nicht uebernommen, Patch Y:\werkzeuge\objbrush\o7_q3map2_m3vermerk.patch): die eigene Seite
zaehlt nur, wenn schon ein Vermerk anderer Ebenen da ist, bei Widerspruch SplitBrush. hoth_window baut dann ohne Fehler, aber von 992
Karten (ctest, die 81 Faelle von PR #316, bm_duel1, duel_mos_espa, 896 Importkarten) sind 249 .bsp ungleich (19 mit anderer Groesse;
markendecal und markenmeta schwanken auch mit derselben exe), und yavin_trunk2 (Brushes) bekommt neu "Entity in solid". Grund: ein
Splitter duenner als 0,1, dessen beide Seiten an diesem Knoten verbraucht werden, wird darunter von keiner Ebene mehr begrenzt und macht
auf jeder Seite ein fremdes Blatt fest - vorn (wie bisher) war hoth falsch, hinten (SplitBrush, wie q3map2 ohne M3) yavin_trunk2.
NRC: PR #316 ist offen und nicht in NRC master (dort gibt es den Vermerk nicht); im Kopf des PR (auto-pigeon/q3map2, af15db071b vom
17.11.) steht dieselbe Ausnahme `( split.planenum | 1 ) != ( node->planenum | 1 )`. q3map2 bleibt unveraendert (main), ein eigener
Auftrag nur auf Wort.

## Belege
Stand "vor" = OBJBRUSH6 (der Code von karte1, mit dem neuen Messweg gebaut: o7_exe/rot.exe), "neu" = OBJBRUSH7; die 896 Karten wie
oben (`o7_lauf.py g3`, `o7_auswertung.py`, `o7_q3alle.sh`, `o7_ausdehnung.py`, `o7_ueberschuss.py`, Werkzeuge in Y:\werkzeuge\objbrush).
- Rot/Gruen q3map2: vor 7 Karten mit Befund (kiste_w4 Brushes: leaked und map 64 / bsp 63; kiste_w4 Clip 60/59; junk5 Brushes und Clip
  map/bsp um 1 verschieden; taspir_floor_joist Brushes und Clip "mirrored plane", map/bsp um 1; hoth_window "Entity in solid"). Neu: in
  allen 896 Karten Rueckgabe 0 und so viele Brushes in der .bsp wie in der .map; Fehlerzeilen nur noch kiste_w4 als Brushes (Ursache 5)
  und hoth_window (Ursache 4), beide offen.
- Rot/Gruen Unit-Test `karteobjbrush`, Block "Formtreue: geschlossene Kiste mit fast gleichen Ebenen" (6 Saaten), neue Pruefung "die
  wieder gelesene .map hat jeden Brush, keinen bis an den Weltrand und keine Seite vor dem Netz": mit dem Code von karte1 6 FEHL (Saat 4:
  frueher 97, nur Brushes 546 von 13 586 Strahlen), neu 0 Fehler. Modi: t1 5 FEHL (wie vorher); alt (Fill volumes aus, Prismen wie bis
  rc613) 34 (vorher 27 + die neue Pruefung): Saat 1, 2, 5, 6 der neuen Pruefung und neu "Saat 2: Loch" - dort verwirft q3map2 drei Prismen
  ohnehin (vorher map 62 / bsp 59), der Import laesst sie jetzt weg (59 / 59); die Prismen werden nicht aufgeteilt (nur R8 fuer das, was
  der Editor nicht anlegt oder q3map2 verwirft).
- Ausdehnung (genaue Ecken der Brushes der .map): vor reichten 18 Brushes in 14 Karten (alle gewackelten Kisten) ueber den Raum hinaus
  (mehr als 64 ueber das Netz), 2 davon bis jenseits 65536; neu 0.
- Geschriebener Brush groesser als gerechnet (EDITORGRUND, 896 Karten): ueber 0,01 1061 -> 602 Brushes, ueber 0,1 147 -> 116, ueber 0,5
  59 -> 39, ueber 4 29 -> 12. Die uebrigen ragen nur ins Innere eines geschlossenen Teils (nurInnen) oder ihnen fehlen Splitterseiten,
  von denen keine allein noetig ist (offen).
- Formtreue der wieder gelesenen .map (Strahlen wie im Bild, Raster 24, die Karten als Brushes): was sie mehr zeigt als die gerechneten
  Brushes - frueher (eine gezeichnete Seite mehr als 0,5 vor dem Netz) 211 -> 18 Strahlen, nur Brushes (eine Flaeche, die das Modell nicht
  hat) 703 -> 42, Karten mit Unterschied 19 -> 7 (Reste: imperial_crate_02 16/22, kiste_w8 1/11, roof_top_junkpile2 0/5,
  danger_ship_item01 0/2, imperial_crate_01 0/2, desert_crawler_junk2 1/0; taspir_floor_joist "nur Netz"/"spaeter" wie vorher).
  Die gerechneten Brushes selbst: frueher 58 -> 29, nur Brushes 130 -> 89, nur Netz und spaeter gleich.
- Gleichheit (cmp gegen vor): 734 von 896 Karten mit .map, Rohausgabe und Messzeilen Byte fuer Byte gleich. 137 mit anderer .map - jede
  hatte vorher einen geschriebenen Brush mehr als kEps 0,01 groesser als gerechnet (bis 0,1: 81, darunter imperial_junction mit 0,0100,
  bis 0,5: 24, bis 4: 11, ueber 4: 19; darunter junk5 mit dem Pinsel ohne Seiten und taspir_floor_joist). 11 nur mit anderer Rohausgabe
  (Seiten ohne Wicklung, die die .map nicht schreibt, und Zaehler), 14 nur mit anderen Messzeilen (Zaehler einer verworfenen Variante,
  Prismen gegen Zellen). Liste mit dem Mass vorher/nachher: Y:\werkzeuge\objbrush\o7_auswertung_g3_liste.txt.
- Die Dateien der Selbsttests (strasse.obj mit Atlas, kiste_offen, kiste_schwebend, gewoelbe, beispiel_geo, der Export aus ke_bau), je
  als Brushes und als Clip: 12 von 12 gleich (.map und Rohausgabe).
- `q3::gelesen` gegen strtod(dezimal(v)) an allen Punkten aller 896 Laeufe: 0 Abweichungen.
- Gegenprobe (auf karte1 26447be65): Direct3D 12 objbrush 40 OK, tutgeo 25 OK, ke_bau 624 OK, teil13b 7 OK, editorportal 21 OK;
  Direct3D 11 objbrush 39 OK.
- Lints 0 von 33, `tools/gen_i18n.py` und `tools/gen_hilfe_orte.py` ohne Unterschied, ctest -j8 im eigenen Bauordner: 295 von 295 (Stand vor der Vorpruefung der Ebenenpaare, deren Ergebnis in allen 896 Karten Byte fuer Byte gleich ist); auf dem Endstand 294 von 295 - q3map2_visfest (Anhalten/Fortsetzen von -vis, kein Bezug zu dieser Aenderung, q3map2 unveraendert) unter Last rot, allein gruen.

Die Modelle des Messwegs und die Karten mit einem q3map2-Befund, als Brushes (q3map2: Fehlerzeilen, Brushes map/bsp mit dem Raum):

| Modell | Brushes | geschrieben groesser als gerechnet (groesste) | .map wieder gelesen: Strahlen frueher / nur Brushes mehr als gerechnet | q3map2 Fehlerzeilen, map/bsp |
|---|---|---|---|---|
| imperial_crate | 51 -> 51 | 0 -> 0 | 0/0 -> 0/0 | 0, 57/57 -> 0, 57/57 |
| factory_s_crate_01 | 105 -> 105 | 0 -> 0 | 0/0 -> 0/0 | 0, 111/111 -> 0, 111/111 |
| bounty_pillar | 158 -> 158 | 0 -> 0 | 0/0 -> 0/0 | 0, 164/164 -> 0, 164/164 |
| korriban_pillar_base | 139 -> 139 | 0 -> 0 | 0/0 -> 0/0 | 0, 145/145 -> 0, 145/145 |
| desert_cave_pillar | 159 -> 159 | 0 -> 0 | 0/0 -> 0/0 | 0, 165/165 -> 0, 165/165 |
| desert_rock | 36 -> 36 | 0 -> 0 | 0/0 -> 0/0 | 0, 42/42 -> 0, 42/42 |
| rocky_ruins_cell_wall | 19 -> 19 | 0 -> 0 | 0/0 -> 0/0 | 0, 25/25 -> 0, 25/25 |
| hoth_hall | 1635 -> 1635 | 0 -> 0 | 0/0 -> 0/0 | 0, 1641/1641 -> 0, 1641/1641 |
| ships_x_wing_nogear | 248 -> 248 | 1,64e-11 -> 1,64e-11 | 0/0 -> 0/0 | 0, 254/254 -> 0, 254/254 |
| ships_tie_fighter | 731 -> 735 | 0,019 -> 0,0139 | 0/0 -> 0/0 | 0, 737/737 -> 0, 741/741 |
| imp_detention_atst | 340 -> 340 | 0,0443 -> 0,0443 | 0/0 -> 0/0 | 0, 346/346 -> 0, 346/346 |
| korriban_statue_sith_lord | 1404 -> 1405 | 0,0484 -> 0,0484 | 4/0 -> 0/0 | 0, 1410/1410 -> 0, 1411/1411 |
| treppe_offen | 8 -> 8 | 0 -> 0 | 0/0 -> 0/0 | 0, 14/14 -> 0, 14/14 |
| kiste_w1 | 77 -> 93 | 15,9 -> 0,0625 | 0/1 -> 0/0 | 0, 83/83 -> 0, 99/99 |
| kiste_w2 | 58 -> 85 | 15,9 -> 0,0938 | 0/1 -> 0/0 | 0, 64/64 -> 0, 91/91 |
| kiste_w3 | 61 -> 86 | 0,0625 -> 0,125 | 36/93 -> 0/0 | 0, 67/67 -> 0, 92/92 |
| kiste_w4 | 58 -> 80 | offen -> 0,125 | 81/248 -> 0/0 | 2, 64/63 -> 2, 86/86 |
| kiste_w5 | 59 -> 90 | offen -> 0,0938 | 0/0 -> 0/0 | 0, 65/65 -> 0, 96/96 |
| kiste_w6 | 76 -> 92 | 7,94 -> 0,0625 | 0/2 -> 0/0 | 0, 82/82 -> 0, 98/98 |
| kiste_w7 | 79 -> 107 | 5,32 -> 0,125 | 0/4 -> 0/0 | 0, 85/85 -> 0, 113/113 |
| kiste_w8 | 73 -> 95 | 0,219 -> 0,125 | 64/318 -> 1/11 | 0, 79/79 -> 0, 101/101 |
| gewoelbe_durch | 1 -> 1 | 0 -> 0 | 0/0 -> 0/0 | 0, 7/7 -> 0, 7/7 |
| gewoelbe_atlas | 457 -> 457 | 0 -> 0 | 0/0 -> 0/0 | 0, 463/463 -> 0, 463/463 |
| hoth_window | 242 -> 242 | 0,634 -> 0,634 | 0/0 -> 0/0 | 1, 248/248 -> 1, 248/248 |
| desert_crawler_junk5 | 1038 -> 1037 | 0,206 -> 0,206 | 0/0 -> 0/0 | 0, 1044/1043 -> 0, 1043/1043 |
| taspir_floor_joist | 39 -> 38 | 11,4 -> 0,00909 | -3/4 -> 0/0 | 1, 45/44 -> 0, 44/44 |
| imperial_crate_02 | 59 -> 62 | 11,5 -> 11,5 | 16/22 -> 16/22 | 0, 65/65 -> 0, 68/68 |
| roof_top_podbod | 208 -> 208 | 0,0129 -> 0,0129 | 0/0 -> 0/0 | 0, 214/214 -> 0, 214/214 |

Zeiten unter der Messsperre (28.11. 13:06-13:07, ein Prozess, `karteobjbrush messen <modell> --art pinsel --raster 16`, gemessen wird
nur `teilUmwandeln` aller Teile), je Modell drei Durchgaenge abwechselnd, Median; OBJBRUSH6 = der Code von karte1:

| Modell | OBJBRUSH6 (ms) | OBJBRUSH7 (ms) |
|---|---|---|
| crate | 4 | 5 |
| s_crate_01 | 18 | 19 |
| pillar | 41 | 44 |
| pillar_base | 19 | 20 |
| cave_pillar | 13 | 15 |
| rock | 23 | 24 |
| cell_wall | 4 | 5 |
| hall | 114 | 123 |
| x_wing_nogear | 50 | 53 |
| tie_fighter | 99 | 114 |
| atst | 81 | 76 |
| statue_sith_lord | 84 | 85 |
| treppe_offen | 1 | 1 |
| kiste_w1 | 22 | 23 |
| kiste_w2 | 22 | 24 |
| kiste_w3 | 22 | 24 |
| kiste_w4 | 20 | 24 |
| kiste_w5 | 26 | 29 |
| kiste_w6 | 25 | 27 |
| kiste_w7 | 27 | 27 |
| kiste_w8 | 29 | 40 |
| gewoelbe_durch | 187 | 210 |
| gewoelbe_atlas | 207 | 219 |
| Summe 23 Modelle | 1138 | 1231 |

- Zusammen 8 % mehr: die Pruefung je Brush, wie q3map2 ihn liest und baut (`q3::behaelt`), und bei den gewackelten Kisten die Teile
  (kiste_w8 73 -> 95 Brushes). Ohne die schnelle Rueckrechnung der Zahlen aus der .map (vorher printf/strtod) war hall unter Last
  180 -> 330 ms, ohne die Vorpruefung der Ebenenpaare das Gewoelbe aus einem Brush mit 266 Seiten 176 -> 289 ms (jetzt 197; dieselben
  Ergebnisse: 896 von 896 Karten, Rohausgaben und Messzeilen gleich). Mit main abgesprochen (die Richtigkeit geht vor, die Kosten hier
  genannt).

## Offen
- Ursache 5 (kiste_w4 Brush 3, Leck): aus SplitBrush (vorn weniger als 0,1) laesst sich kein Kriterium je Brush ableiten, das nur
  fehlerhafte Karten trifft - ob ein Stueck falsch einsortiert wird, haengt von den Knotenebenen anderer Brushes ab (hier y = -32 von
  Brush 26, der der Keil in 0,024 fast parallel folgt). "detail unter 0,2" traefe 127 strukturelle Brushes in etwa 40 Karten, die heute
  ohne Meldung bauen; "mehr als die Haelfte duenner als 0,1" 48 Karten. Das Zusammenlegen fast gleicher Ebenen vor dem Teilen bleibt offen.
- Ursache 4 (hoth_window): q3map2, siehe oben.
- Seiten ohne Wicklung, von denen keine allein noetig ist: fehlen einem Brush mehrere Splitterseiten zugleich (Schnitt leer, Aufraeumen),
  findet `editorUrteil` keine Gruppe; bei offenen Teilen (kein Inneres zum Pruefen, kein verdicken) bleibt er, wie er ist - nach dem Mass
  oben 39 Brushes ueber 0,5 und 12 ueber 4, sichtbar in 7 Karten (imperial_crate_02 11,5; roof_top_junkpile2 1,7). Abhilfe waere, die
  Splitterseite selbst zu vermeiden (Zellen, die dort duenner als 1/4096 werden, mit der Nachbarzelle vereinen) - eigener Auftrag.
- Die Prismen (Fill volumes aus, wie bis rc613; Notfall; offene Teile mit Prismen) werden nicht aufgeteilt; dort gilt nur R8 fuer das, was
  der Editor nicht anlegt oder q3map2 verwirft.

## Geaenderte gemeinsame Dateien
`include/bhed/karte/geometrieimport.h` (TeilErgebnis::Zellen::geteilt). Keine Texte, kein Handbuch, keine Handbuchbilder (die Bilder
zeigen Fenster und Ablauf, nicht einzelne Brushes); q3map2 unveraendert.

## Changelog
- en: Import geometry as brushes / Convert model to brushes, exact mode: the saved map now holds the brushes as they were computed. When
  writing the map the editor leaves out a side whose normal almost equals that of another side (models on the md3 grid have many of
  these), so such brushes stuck out of the model in the map - up to the edge of the world, where q3map2 then dropped them. These brushes
  are now split along those sides. A brush the editor would write without sides, or that q3map2 would reject (a plate thinner than
  q3map2 can tell apart), is thickened or left out as before, so q3map2 builds every brush of the map.
- de: Import geometry as brushes / Convert model to brushes, genauer Modus: die gespeicherte Karte enthält die Brushes jetzt so, wie sie
  gerechnet sind. Der Editor lässt beim Schreiben eine Seite weg, deren Normale fast der einer anderen Seite gleicht (Modelle im
  md3-Raster haben viele davon), dadurch ragten solche Brushes in der Karte aus dem Modell - bis an den Rand der Welt, wo q3map2 sie dann
  verwarf. Diese Brushes werden jetzt an diesen Seiten geteilt. Ein Brush, den der Editor ohne Seiten schreiben würde oder den q3map2
  verwerfen würde (eine Platte, dünner als q3map2 unterscheiden kann), wird wie bisher verdickt oder weggelassen - so baut q3map2 jeden
  Brush der Karte.
- zh: Import geometry as brushes / Convert model to brushes 精确模式: 保存的地图现在包含与计算结果一致的画刷。编辑器写入地图时会省略法线与另一面几乎相同的面
  (md3 网格上的模型有很多这样的面), 因此这类画刷在地图中会突出模型之外 - 甚至延伸到世界边缘, 随后被 q3map2 丢弃。现在这些画刷会沿这些面拆分。
  编辑器会写成没有面的画刷, 或 q3map2 会拒绝的画刷(比 q3map2 能分辨的更薄的板), 照旧加厚或省略, 因此 q3map2 会构建地图中的每个画刷。
- ja: Import geometry as brushes / Convert model to brushes の正確モード: 保存したマップに、計算どおりのブラシが入るようになりました。
  エディタはマップを書き出すとき、法線が他の面とほぼ同じ面を省きます(md3 グリッド上のモデルにはこうした面が多くあります)。そのため
  こうしたブラシはマップ内でモデルから突き出し、ワールドの端まで達して q3map2 に捨てられることもありました。これらのブラシは今後
  その面に沿って分割されます。エディタが面なしで書き出すブラシや q3map2 が拒否するブラシ(q3map2 が区別できないほど薄い板)は、
  これまでどおり厚くするか省くので、q3map2 はマップのすべてのブラシをビルドします。
- es: Import geometry as brushes / Convert model to brushes, modo exacto: el mapa guardado contiene ahora los brushes tal como se
  calcularon. Al escribir el mapa, el editor omite una cara cuya normal es casi igual a la de otra (los modelos en la rejilla md3 tienen
  muchas), por lo que esos brushes sobresalían del modelo en el mapa, hasta el borde del mundo, donde q3map2 los descartaba. Ahora esos
  brushes se dividen a lo largo de esas caras. Un brush que el editor escribiría sin caras o que q3map2 rechazaría (una placa más fina
  de lo que q3map2 distingue) se engrosa u omite como antes, de modo que q3map2 construye cada brush del mapa.
- cs: Import geometry as brushes / Convert model to brushes, přesný režim: uložená mapa nyní obsahuje brushe tak, jak byly spočítány.
  Editor při zápisu mapy vynechá stěnu, jejíž normála je téměř stejná jako u jiné stěny (modely v mřížce md3 jich mají mnoho), proto
  takové brushe v mapě vyčnívaly z modelu - až na okraj světa, kde je q3map2 zahodil. Tyto brushe se nyní podél těchto stěn rozdělí.
  Brush, který by editor zapsal bez stěn nebo který by q3map2 odmítl (deska tenčí, než q3map2 rozliší), se jako dosud zesílí nebo
  vynechá, takže q3map2 sestaví každý brush mapy.
