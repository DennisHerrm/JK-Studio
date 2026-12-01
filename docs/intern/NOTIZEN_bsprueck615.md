# BSPRUECK (rc615): Open .bsp setzte riesige, zufällige Modelle

Testermeldung zu rc614 (wörtlich): "when i open a bsp and it u know auto convert to map it spawns huge huge random models from the
library". Zweig `p_bsprueck` auf karte1 = 2ceb86927, Werkzeugordner `Y:\werkzeuge\bsprueck615`.

## Nachgestellt

- **Im laufenden Programm, Paket rc614 und rc613** (nur gelesen, `BHED_UPDATE_API=127.0.0.1`, eigener Einstellungsordner, reines
  Jedi Academy `GameData\base`): Selbsttest `karteneditor` mit `BHED_KARTE_NUR=stufe8b BHED_STUFE8B_NUR=modellindex` öffnet
  t2_trip mit frischem und dann mit vorhandenem Index. Beide Pakete gleich: 1 Treffer, `raven_cockpit.md3` mit
  `modelscale_vec 8952 2140 11127` bei `origin 342729 -414338 -15592` (weit außerhalb der Welt), aus dem Bildschirm-Viereck,
  einem seiner 24 Netze. Das Kamerabild nach der Rückgewinnung ist eine Wand aus "SHADER MISSING" (`bsprueck615\r614_mi_foto.png`).
  Der alte Test erwartete dort mindestens 13 Treffer (Daten von Movie Duels) - mit den Modellen von Movie Duels sind es 13, alle 13
  falsch (Prüfkriterium unten).
- **Kein Rückschritt von rc614:** `git log 914b8aa62..karte1` ändert an der Rückgewinnung nur die Texturlage der Vieleck-Pinsel
  (0bb87cddb) und das sichere Schreiben des Index (90e365b81); bhed_q3map2 `-bhedmodels` unverändert. Der Fehler steckt seit 8a
  (rc605) im ersten Durchgang; der Modell-Index (8b, rc605) machte jedes Modell mit einem kleinen Netz auf jeder Karte zum Kandidaten.
- **Alle 57 Karten von Jedi Academy** (`kartemodellrueck --alle <karte.bsp> <alle.bhmd>`, Dump aller 595 Modelle mit
  bhed_q3map2 aus rc614, Kandidaten wie im Editor über Ordnerregel und Index): 1305 Treffer, davon 563 verletzen das Prüfkriterium -
  mp/ffa4 439 Treffer (398 verletzt, darunter 348 `beam_statue.md3`), mp/duel9 34 (32), hoth2 18 (13), mp/ctf2 82 (33) ...

## Prüfkriterium (Test, unabhängig vom Kern)

`deckungPruefen` in `tests/kartemodellrueck.cpp` (und für das laufende Programm `rueckDeckung` in `gui/selbsttest_karte8b.inc`),
für jeden misc_model so, wie er in der Karte steht (Schlüssel, gerundet) und q3map2 ihn einbackt (ModelGetTransform; `_remap` auf
nodraw = nicht gesetzt):

1. erster Durchgang: jede Ecke der ersetzten Flächen liegt auf einer Ecke eines sichtbaren Netzes;
2. jede Ecke jedes sichtbaren Netzes liegt auf einer Ecke der .bsp (forcemeta: mindestens 90 %);
3. das ganze Modell, auch versteckte Netze (der Editor zeichnet sie), liegt in den Grenzen der gezeichneten Geometrie der .bsp.
   Nicht Modell 0: das hat nur die Grenzen der Pinsel (jeditemple_garden: die Tempel mit `modelscale_vec -500 500 500` liegen
   39000 Einheiten darüber hinaus und sind echt).

Toleranz 0,25 Einheiten + 2e-4 je Einheit Ausdehnung.

## Ursache

1. **Unbestimmte Abbildung im ersten Durchgang** (`modelleZurueckgewinnen`, Dreiecksflächen): Netze werden über Eckenzahl,
   Dreiecksmenge und eine affine Ausgleichsrechnung gepaart. Ein Netz aus einem Dreieck passt affin auf jedes Dreieck, ein flaches
   Viereck auf jedes Parallelogramm (Rest 0), senkrecht zu einem ebenen Netz misst die Rechnung nichts (die Skalierung dort ist das
   Mittel der Skalierung in der Ebene), und `lageAusMatrix` zerlegt auch eine Scherung in Winkel und modelscale. Die Gruppe mit dem
   größten Anteil gefundener Netze bekommt die Fläche; Netze, deren Shader die .bsp nicht hat, zählen dabei nicht - ein Modell mit
   einem von 14 Netzen hatte so 100 %. Das ganze Modell kam aus diesem einen Netz an seinen Platz: riesig, verzerrt, oft weit
   außerhalb der Welt. Stufe 9d versteckte die übrigen Netze mit `_remap` auf nodraw (Bau richtig), der Editor zeichnet sie aber -
   als riesige Klötze. Netze, die ihren Shader mit dem gefundenen teilen (die 13 Kristalle der beam_statue), blieben sichtbar.
   Nebenwirkung: so eine falsche Gruppe nahm echten Modellen die Fläche (mp/ffa4: crystal_pilar kam nur noch als forcemeta, mit
   falschem `spawnflags 4`; tree_sidehill_b, crystal_blue, rift/statue fehlten).
2. **Modelle, die mit dem echten nur ein Netz teilen** (beide Durchgänge): `b_flag_ysal.md3` (Fahnenstange, Fahne, Ysalamiri)
   stand, wo t2_rogue `ysalimari.md3` hat - im zweiten Durchgang kam die Flagge alphabetisch zuerst; `crawler_junk1/3` (Haufen aus
   Droiden-Teilen) aus dem Netz eines `ground_transformer`; `x_wing_nogear` aus der Kanzel des X-Wing von imp_mine, dessen Datei
   Jedi Academy nicht mitbringt. Ihre übrigen Netze haben Shader, die die .bsp nicht hat, und zählten als "nodraw".

## Behebung (`src/karte/modellrueck.cpp`, `RueckOptionen::nichtGesetzt`)

- **Bestimmt** (erster Durchgang, vor der Verteilung der Flächen): eine Gruppe braucht mindestens 5 verschiedene Ecken mit
  mittlerem Abstand >= 0,25 Einheiten zur Ausgleichsebene; ein ganz flaches Modell nur mit allen Netzen und den Shadern der .bsp.
- **Schlüssel decken die Ecken** (beide Durchgänge): die Lage, wie `lageSchluessel` sie schreibt, setzt jede gepaarte Ecke in die
  Toleranz (keine Scherung, die Rundung verschiebt nichts). Zweiter Durchgang erst ab 5 verschiedenen Ecken.
- **Kein fehlendes Netz** (`netzFehlt`, beide Durchgänge): jedes andere Netz steht an dieser Lage in der .bsp (mindestens 90 % der
  Ecken auf Ecken der .bsp, auch in anderen Flächen) oder hat einen Shader, den q3map2 nicht setzt. Diese Shader gibt der Editor
  mit (`gui/app_karte_rueck.cpp`: `surfaceparm nodraw` aus den Skripten, die bhed_q3map2 liest, `ShaderSkript::nichtZeichnen`).
- Fällt eine Gruppe weg, bleiben ihre Flächen für die echten Modelle, den zweiten Durchgang und die nicht erkannten Flächen.

## Rot/Grün

Rot jeweils mit dem alten `src/karte/modellrueck.cpp` (Stand 2ceb86927) und den neuen Tests, Grün mit der Behebung.

| Test | Rot | Grün |
|---|---|---|
| ctest `karte_modellrueck` (neu `falscheTreffer`: kleine RBSP im Speicher mit echter kiste.md3, statue.md3 aus einem Dreieck, cockpit.md3 aus einem Viereck, flagge.md3/ysal.md3, flachem schild.md3, Hülle mit/ohne nodraw) | 28 Prüfungen, 9 Fehlschläge: statue `modelscale_vec 63.6 47.5 54.9` 5250 Einheiten außerhalb, cockpit dreimal (eins auf der kiste mit `_remap cockpit_innen;kiste`, die echte kiste nur noch forcemeta 1/2), flagge statt ysal, schild verdrängt | 28 / 0 |
| Selbsttest `karteneditor` `BHED_KARTE_NUR=stufe8b BHED_STUFE8B_NUR=modellindex` (t2_trip, frischer und vorhandener Index) | 17 OK, 1 FEHLER: raven_cockpit, 4 von 4 sichtbaren Ecken nicht in der .bsp, 1264297 Einheiten außerhalb | 18 OK, 0 FEHLER (0 Treffer, 56 Kandidaten über den Index) |
| Selbsttest `BHED_STUFE8B_NUR=bsprueck` (neu: mp/ffa4 mit frischem Index, mp/duel9, hoth2) | 14 OK, 3 FEHLER: ffa4 439 misc_model / 398 verletzt, duel9 34 / 32, hoth2 18 / 13 | 17 OK, 0 FEHLER: ffa4 67 / 0 (darunter 18 crystal_blue nur über den Index), duel9 2 / 0, hoth2 5 / 0 |
| Selbsttest `BHED_KARTE_NUR=stufe8 BHED_STUFE8_NUR=modelle` (pillar.md3, angle 45, modelscale 1.5) | - | 19 OK, 0 FEHLER (Treffer 1, Fehler 0,00001) |
| Messung 57 Karten von Jedi Academy (`kartemodellrueck --alle`, ohne jeditemple_garden) | 1305 Treffer, 563 verletzt, 742 gute | 782 Treffer, 0 verletzt; von den 742 guten fehlen 9: 7 crystal_pilar jetzt an derselben Stelle im ersten Durchgang (ohne falsches `spawnflags 4`), 2 datapad (falsch, dort steht jetzt rift/statue); 40 neu (tree_sidehill_b, crystal_blue, crystal_pilar_b, rift/statue, beam_statue auf kor1, ground_transformer statt crawler_junk, ysalimari.md3 statt b_flag_ysal, weapons_cache_new an der richtigen Stelle) |
| Messung mit den Modellen von Movie Duels (1623) | jeditemple_garden 265 / 0 verletzt, t2_trip 13 / 13, hoth2 32 / 27, yavin1 32 / 15, kor1 52 / 12 | jeditemple_garden 265 / 0 (alle echten bleiben), t2_trip 0, hoth2 5 / 0, yavin1 18 / 0, kor1 41 / 0 |

Bilder: `bsprueck615\rot_ffa4.png` / `gruen_ffa4.png` (Kamerabild nach Open .bsp von mp/ffa4: rote, riesig verzerrte beam_statue und
Kristalle, danach die Karte, wie sie ist), `r614_mi_foto.png` (Paket rc614, t2_trip). Suche: Zeit gleich im Rahmen (keine Messung,
andere Agenten liefen; mp/ffa4 8,1 s -> 6,1 s, jeditemple_garden 1,03 -> 1,10 s).

Weitere Prüfungen: ctest `handbuch_sprachen` grün (es/cs: 0 Texte noch englisch), alle 33 `tools/lint_*.py` 0.

## Handbuch

- Text: `tools/handbuch/inhalt_karte4.py` (Seite "Karten-Editor: fertige Karten öffnen", Abschnitt "misc_model aus der Geometrie
  zurückgewinnen", Schritte 2 und 3, en/de/zh/ja) und dieselben zwei Texte in `inhalt_es.py`, `inhalt_cs.py`. Schritt 3 war falsch
  geworden ("Netze, die die .bsp nicht hat, ... bekommen einen _remap auf nodraw" - ein solches Netz ohne nodraw-Shader verwirft
  jetzt den Treffer). `handbuch/*.html` nicht neu erzeugt.
- Bilder: keins betroffen. `h_karte8_modelle` (Testkarte mit pillar.md3) bleibt gleich (Selbsttest stufe8/modelle: derselbe
  misc_model). Die Fotos `karteneditor_s8b_modellindex` und neu `karteneditor_s8b_bsprueck_*` sind keine Handbuchbilder.

## Changelog (6 Sprachen)

- en: Map editor, Open .bsp: recovering misc_model no longer spawns huge, distorted or wrong models - a model now counts only if the meshes found fix its position, size and rotation and every other mesh of it is in the .bsp (a single triangle or a flat quad fits anywhere; a model that only shares one mesh with the real one is not set); the real models come back, also where a wrong one used to take their place (reported for rc614).
- de: Karten-Editor, Open .bsp: die Rückgewinnung der misc_model setzt keine riesigen, verzerrten oder falschen Modelle mehr - ein Modell zählt nur, wenn die gefundenen Netze Lage, Größe und Drehung festlegen und jedes andere Netz von ihm in der .bsp steht (ein einzelnes Dreieck oder ein flaches Viereck passt überall; ein Modell, das mit dem echten nur ein Netz teilt, kommt nicht); die echten Modelle kommen zurück, auch dort, wo bisher ein falsches ihren Platz nahm (gemeldet zu rc614).
- zh: 地图编辑器,Open .bsp:恢复 misc_model 时不再生成巨大、变形或错误的模型——只有当找到的网格能确定位置、大小和旋转,并且模型的其他每个网格都在 .bsp 中时,才算作该模型(单个三角形或平面四边形到处都能对上;只与真实模型共用一个网格的模型不会被放置);真实的模型会回来,包括以前被错误模型占据位置的地方(针对 rc614 的报告)。
- ja: マップエディター、Open .bsp:misc_model の復元で、巨大な・ゆがんだ・間違ったモデルが置かれなくなりました。見つかったメッシュが位置・大きさ・回転を決め、モデルのほかのメッシュもすべて .bsp にある場合だけモデルとして数えます(三角形 1 つや平らな四角形はどこにでも合います。本物とメッシュを 1 つ共有するだけのモデルは置きません)。本物のモデルは、これまで間違ったモデルに場所を取られていた所でも戻ります(rc614 への報告)。
- es: Editor de mapas, Open .bsp: al recuperar misc_model ya no aparecen modelos enormes, deformados o equivocados: un modelo solo cuenta si las mallas encontradas fijan su posición, tamaño y rotación y todas sus demás mallas están en el .bsp (un solo triángulo o un cuadrilátero plano encaja en cualquier sitio; no se coloca un modelo que solo comparte una malla con el verdadero); los modelos verdaderos vuelven, también donde antes uno equivocado ocupaba su lugar (informado sobre rc614).
- cs: Editor map, Open .bsp: obnova misc_model už nevytváří obří, zkreslené ani chybné modely - model se počítá jen tehdy, když nalezené sítě určí jeho polohu, velikost i natočení a každá další jeho síť je v .bsp (jediný trojúhelník nebo plochý čtyřúhelník pasuje kamkoli; model, který se skutečným sdílí jen jednu síť, se nepostaví); skutečné modely se vracejí, i tam, kde dosud jejich místo zabral chybný (hlášeno k rc614).

## Offen (nicht Teil dieses Auftrags)

- Doppelte Entitäten für ein Modell: findet der erste Durchgang ein Netz und der zweite (forcemeta) die übrigen, entstehen zwei
  misc_model an derselben Stelle (mp/ffa3 `cache.md3`, mp/duel4 und mp/ffa1 `vjun/window.md3`); die Geometrie deckt sich, im
  neuen Bau doppelt sich ein Netz. Unverändert seit 8a.
