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

## Teil 2: ein Modell, ein misc_model (shank: "fix das auch noch")

Auftrag: der offene Punkt unten - findet der erste Durchgang einen Teil eines Modells und der zweite (forcemeta) die übrigen,
entstehen zwei misc_model an derselben Stelle. Ziel: genau ein misc_model je echtem Modell, kein Netz doppelt, keine echten Treffer
verloren.

### Nachgestellt

- Prüfkriterium 4 (`deckungPruefen` im Test, `rueckDeckung` im Selbsttest): zwei misc_model desselben Modells, deren Ecken (alle
  Netze, auch versteckte) sich gegenseitig decken - dieselbe Lage oder eine Symmetrie des Modells. Auf den 57 Karten von Jedi
  Academy mit dem Kern von karte1 (97f690bd1): **44 Paare** auf 7 Karten - mp/ffa3 cache.md3 1, mp/duel4 vjun/window.md3 4, mp/ffa1
  3, vjun3 20 (das Glas als Dreiecksfläche im ersten Durchgang, der Rahmen verschmolzen im zweiten), kor1 beam_statue 1, mp/duel8
  weapons_cache_new 2, mp/ffa4 13 (rift/statue 4; crystal_blue 9 - zwei Gruppen aus dem ersten Durchgang, die zweite in der um 180
  Grad gedrehten Lage, in der das symmetrische Modell dieselben Ecken hat).
- Prüfkriterium 5: kein nicht erkanntes Dreieck (wird ein dünner Pinsel) ist ein Dreieck eines sichtbaren Netzes eines Treffers -
  sonst steht es zweimal da. Mit dem Kern von karte1: **435** solche Dreiecke (mp/ffa4 274: crystal_blue, 5 der 18 Vierecke mit
  gedrehter Eckenfolge - die Signatur des ersten Durchgangs passt nicht, die Netze teilen ihren Shader und lassen sich nicht
  verstecken; yavin1 111: cinematics/table; t3_hevil 48: rocky_ruins/switch mit `switch_broken` in der .bsp).

### Ursache

1. Der zweite Durchgang (forcemeta) sucht ein Modell in den Dreiecken, die der erste nicht genommen hat, und setzt dafür einen
   eigenen misc_model mit spawnflags 4 - auch wenn der erste Durchgang dasselbe Modell an derselben Stelle schon gesetzt hat
   (mit `_remap` auf nodraw für die Netze, die er nicht fand). Im neuen Bau stehen die Netze des ersten Teils doppelt.
2. Im ersten Durchgang zerfiel crystal_blue (18 Netze aus je einem Dreieck oder Viereck) in Gruppen; eine davon fand zwei Netze in
   einer gedrehten Lage, in der das symmetrische Modell dieselben Ecken hat - zwei misc_model an einer Stelle.
3. Steht ein Netz mit denselben Ecken und Dreiecken, aber anderer Eckenfolge in der .bsp, findet es keiner der beiden Durchgänge.
   Teilt es seinen Shader mit einem gefundenen Netz, zeigt der misc_model es trotzdem, und die Fläche kommt als nicht erkannte Fläche
   ein zweites Mal; sonst blieb das Netz mit `_remap` auf nodraw versteckt.

### Behebung (`src/karte/modellrueck.cpp`)

- **Zusammenlegen** nach beiden Durchgängen: zwei Treffer desselben Modells im selben BSP-Modell, deren Ecken an ihren Lagen sich
  decken (Toleranz wie die Schlüssel), werden einer - die einfachere Lage (wie der zweite Durchgang wählt), die Flächen beider,
  gefunden die Netze auf den Ecken dieser Flächen (90 %), spawnflags 4, wenn ein Teil verschmolzen war (q3map2 setzt dann alle Netze
  als Meta-Dreiecke: dieselben Dreiecke, kein Netz doppelt), `_remap` auf nodraw nur für Netze, die keiner fand, die übrigen
  `_remap` beider bleiben; Untermodelle bekommen den Ursprung der Brush-Entity wie im ersten Durchgang.
- **Nachlese** (vor dem zweiten Durchgang und nach dem Zusammenlegen): eine freie Dreiecksfläche, die genau ein Netz eines Treffers
  ist (dieselben Ecken an denselben Stellen und dieselben Dreiecke, verglichen über die Lage der Ecken - md3-Netze haben an Nähten
  mehrere Ecken an einer Stelle), gehört zu ihm; ein `_remap` auf nodraw für sein Netz fällt weg, wenn das Netz seinen Shader allein
  hat (sonst kämen andere, nicht gefundene Netze zum Vorschein: tree_sidehill_b); ein anderer Shader in der .bsp wird ein `_remap`
  wie im ersten Durchgang, nur für ein Netz mit eigenem Shader (switch -> switch_broken).

### Rot/Grün

Rot mit dem Kern von karte1 97f690bd1 (Teil 1) und den neuen Tests, Grün mit Teil 2 (auf karte1 80d84d420 umgesetzt).

| Test | Rot | Grün |
|---|---|---|
| ctest `karte_modellrueck` (neu `einModellEinTreffer`: fenster.md3 - Glas als Dreiecksfläche, Rahmen mit einem fremden Dreieck verschmolzen; kristall2.md3 - Viereck mit gedrehter Eckenfolge, teilt den Shader der Spitze) | 31 Prüfungen, 3 Fehlschläge: zwei fenster.md3 an einer Stelle (einer mit `_remap fenster_rahmen;nodraw`, einer mit spawnflags 4), DOPPELT; kristall2 1/2 Netze, 2 nicht erkannte Dreiecke auf seinem sichtbaren Netz | 31 / 0 (ein fenster.md3 mit spawnflags 4 und 2/2 Netzen; kristall2 2/2, keine nicht erkannten Dreiecke) |
| Selbsttest `BHED_KARTE_NUR=stufe8b BHED_STUFE8B_NUR=bsprueck` (neu mp/ffa3, mp/duel4, mp/ffa1, Prüfung "keiner doppelt") | 16 OK, 4 FEHLER: ffa4 67 misc_model / 13 doppelt, ffa3 42 / 1, duel4 8 / 4, ffa1 23 / 3 | 20 OK, 0 FEHLER: ffa4 54 / 0 doppelt (crystal_blue 9), duel9 2, hoth2 5, ffa3 41 (cache.md3 einmal), duel4 4 (vjun/window.md3, ohne spawnflags 4), ffa1 20 |
| Selbsttest `BHED_STUFE8B_NUR=modellindex` | - | 18 OK, 0 FEHLER |
| Selbsttest `BHED_KARTE_NUR=stufe8 BHED_STUFE8_NUR=modelle` (pillar.md3) | - | 19 OK, 0 FEHLER |
| Messung 57 Karten von Jedi Academy | 782 misc_model, 0 verletzt, 44 doppelt, 435 nicht erkannte Dreiecke auf sichtbaren Netzen, 79979 nicht erkannte Dreiecke | 738 misc_model, 0 verletzt, 0 doppelt, 5 (mp/ffa3 pipe_corner 2, yavin1 ship_item04 3), 77799 nicht erkannte Dreiecke; kein Ort verloren, keiner neu; die 44 Paare je ein misc_model (42 ohne spawnflags 4 - die Nachlese fand das zweite Netz als Dreiecksfläche mit gedrehter Eckenfolge -, mp/duel8 weapons_cache_new zweimal mit spawnflags 4); 56 weitere vollständiger, ohne `_remap` auf nodraw (crystal_pilar 20/21 -> 21/21, crystal_pilar_b 61/62 -> 62/62, crystal_wall 5/6 -> 6/6, crystal_wall_lamp 11/12 -> 12/12, t1_fatal vjun/window 1/2 -> 2/2, yavin1 cinematics/table 1/8 -> 8/8, t3_hevil rocky_ruins/switch 1/2 -> 2/2 mit `_remap switch;switch_broken`) |
| Movie-Duels-Modelle, jeditemple_garden | 265 / 0 verletzt / 0 doppelt, 1 nicht erkanntes Dreieck auf einem sichtbaren Netz | unverändert |

Weitere Prüfungen: ctest `handbuch_sprachen` grün, alle 33 `tools/lint_*.py` 0. Die Selbsttest-Gruppe bsprueck erwartet auf
mp/ffa4 jetzt mindestens 50 statt 60 misc_model (54 nach dem Zusammenlegen; in den 67 steckten 13 Doppel).

### Offen

- 6 nicht erkannte Dreiecke liegen noch auf sichtbaren Netzen (mp/ffa3 pipe_corner 2, yavin1 ship_item04 3, jeditemple_garden
  TempleTower 1): einzelne Dreiecke verschmolzener Flächen, die der zweite Durchgang nicht beansprucht (vor Teil 2 dieselben).
- Der zweite Durchgang rechnete in Untermodellen den Ursprung der Brush-Entity nicht zur Lage und setzte kein `target`: in Teil 3
  behoben.

## Teil 3: misc_model in Brush-Entities (shank: "Mit beheben")

Auftrag: der offene Punkt aus Teil 2 - der zweite Durchgang (forcemeta) rechnete in Untermodellen (*N, Brush-Entities) den origin
der Entität nicht mit und setzte kein `target` (seit 8a, rc605).

### Nachgestellt

- q3map2 backt einen misc_model mit `target` in die Brush-Entity mit diesem `targetname` ein, mit origin minus deren origin
  (model.cpp AddTriangleModels: `targetName` der Brush-Entity, `origin = e.vectorForKey("origin") - origin`); in der .bsp stehen
  seine Dreiecke im Untermodell der Entität, in deren Koordinaten. Der erste Durchgang rechnet den origin dazu und setzt `target`,
  der zweite tat es nicht: der misc_model stand um den origin der Entität versetzt in der Welt, ohne `target` - der Editor zeigte
  ihn an der falschen Stelle, und ein neuer Bau hätte ihn in die Welt gebacken.
- Auf den 57 Karten von Jedi Academy kein Fall (dort liegt kein Treffer des zweiten Durchgangs in einem Untermodell; jeditemple_garden
  hat zwei Treffer in Untermodellen, beide aus dem ersten Durchgang und richtig). Darum:
  - Unit-Test `untermodell` (ctest karte_modellrueck): eine kleine RBSP mit Modell 0 und *1 (func_door, origin 300 -40 64,
    targetname tuer1), darin tuergriff.md3 mit einem fremden Dreieck verschmolzen (zweiter Durchgang) und tuerschild.md3 als
    Dreiecksfläche (erster Durchgang).
  - Selbsttest stufe8b/bsprueck, neuer Schritt: eine Testkarte (Raum, func_door mit targetname bsprueck_tuer und origin 192 0 64,
    pillar.md3 bei 120 0 0, angle 30, target bsprueck_tuer, spawnflags 4) mit bhed_q3map2 -meta gebaut und mit File > Open .bsp
    geöffnet - der echte Weg durch q3map2.
- Prüfkriterium 6: ein Treffer in einem Untermodell trägt `target` = targetname der Brush-Entity; die Kriterien 1 bis 3 rechnen
  deren origin heraus wie q3map2 (Test `deckungPruefen`; im Selbsttest `rueckDeckung` mit dem BSP-Modell jeder getroffenen Ecke
  und origin/targetname aus dem Entity-Lump der .bsp).

### Behebung

`src/karte/modellrueck.cpp`, zweiter Durchgang: liegt der Treffer in einem Untermodell, kommt wie im ersten Durchgang der origin der
Entität mit `"model" "*N"` dazu und `target` = ihr targetname. Das Zusammenlegen (Teil 2) rechnet die Lage beider Durchgänge damit
gleich zurück.

### Rot/Grün

Rot mit dem Kern von karte1 d051a5368 (Teil 2) und den neuen Tests, Grün mit Teil 3.

| Test | Rot | Grün |
|---|---|---|
| ctest `karte_modellrueck` (neu `untermodell`) | 34 Prüfungen, 2 Fehlschläge: tuergriff.md3 (zweiter Durchgang) mit `origin 10 0 16`, ohne target - VERLETZT: 8 von 8 sichtbaren Ecken nicht in der .bsp, 62 Einheiten außerhalb, target "" statt "tuer1"; tuerschild.md3 (erster Durchgang) richtig | 34 / 0: `origin 310 -40 80 angle 90 target tuer1 spawnflags 4` |
| Selbsttest stufe8b/bsprueck (neu: Tuer-Karte, mit bhed_q3map2 -meta gebaut) | 20 OK, 1 FEHLER: pillar.md3 mit `origin -72 0 -64`, ohne target, "liegt in *1, target \"\" statt \"bsprueck_tuer\"" | 21 OK, 0 FEHLER: `origin 120 0 0 angle 30 target bsprueck_tuer spawnflags 4`, deckt die .bsp |
| Selbsttest stufe8b/modellindex | - | 18 OK, 0 FEHLER |
| Selbsttest stufe8/modelle (pillar.md3) | - | 19 OK, 0 FEHLER |
| Messung 57 Karten von Jedi Academy und jeditemple_garden | 738 misc_model, 0 verletzt, 0 doppelt; garden 265 | gleich, jeder misc_model unverändert (kein Fall in den Karten) |

Weitere Prüfungen: ctest `handbuch_sprachen` grün, alle 33 `tools/lint_*.py` 0. Handbuch: kein Text falsch geworden, kein Bild
betroffen (das Foto `karteneditor_s8b_bsprueck_tuer` ist kein Handbuchbild).

## Changelog (6 Sprachen)

- en: Map editor, Open .bsp: recovering misc_model no longer spawns huge, distorted or wrong models - a model now counts only if the meshes found fix its position, size and rotation and every other mesh of it is in the .bsp (a single triangle or a flat quad fits anywhere; a model that only shares one mesh with the real one is not set); the real models come back, also where a wrong one used to take their place; and each model comes back once - when part of it stood as its own triangle surface and the rest merged into others, or with its corners in another order, it came as two misc_model in one place, or one of its meshes came a second time as an extra brush; a model in a brush entity that the compiler merged into other surfaces comes back where the entity shows it, with target on the entity - before it stood in the world at the wrong place (reported for rc614).
- de: Karten-Editor, Open .bsp: die Rückgewinnung der misc_model setzt keine riesigen, verzerrten oder falschen Modelle mehr - ein Modell zählt nur, wenn die gefundenen Netze Lage, Größe und Drehung festlegen und jedes andere Netz von ihm in der .bsp steht (ein einzelnes Dreieck oder ein flaches Viereck passt überall; ein Modell, das mit dem echten nur ein Netz teilt, kommt nicht); die echten Modelle kommen zurück, auch dort, wo bisher ein falsches ihren Platz nahm; und jedes Modell kommt einmal - stand ein Teil als eigene Dreiecksfläche und der Rest mit anderen verschmolzen, oder mit anders geordneten Ecken, kamen zwei misc_model an eine Stelle oder ein Netz ein zweites Mal als zusätzlicher Brush; ein Modell in einer Brush-Entity, das der Compiler mit anderen Flächen verschmolzen hat, kommt dort zurück, wo die Entity es zeigt, mit target auf die Entity - bisher stand es an falscher Stelle in der Welt (gemeldet zu rc614).
- zh: 地图编辑器,Open .bsp:恢复 misc_model 时不再生成巨大、变形或错误的模型——只有当找到的网格能确定位置、大小和旋转,并且模型的其他每个网格都在 .bsp 中时,才算作该模型(单个三角形或平面四边形到处都能对上;只与真实模型共用一个网格的模型不会被放置);真实的模型会回来,包括以前被错误模型占据位置的地方;并且每个模型只回来一次——如果模型的一部分是单独的三角形表面而其余部分与其他表面合并,或者顶点顺序不同,以前会在同一位置出现两个 misc_model,或者某个网格作为额外的画刷再出现一次;位于画刷实体中、被编译器与其他表面合并的模型会回到该实体显示它的位置,并带有指向该实体的 target——以前它位于世界中的错误位置(针对 rc614 的报告)。
- ja: マップエディター、Open .bsp:misc_model の復元で、巨大な・ゆがんだ・間違ったモデルが置かれなくなりました。見つかったメッシュが位置・大きさ・回転を決め、モデルのほかのメッシュもすべて .bsp にある場合だけモデルとして数えます(三角形 1 つや平らな四角形はどこにでも合います。本物とメッシュを 1 つ共有するだけのモデルは置きません)。本物のモデルは、これまで間違ったモデルに場所を取られていた所でも戻ります。また、各モデルは 1 回だけ戻ります。一部が独立した三角形面で残りがほかの面と統合されていたり、頂点の順序が違ったりすると、同じ場所に misc_model が 2 つ置かれたり、メッシュが追加のブラシとしてもう一度現れたりしていました。ブラシエンティティの中でコンパイラーがほかの面と統合したモデルも、エンティティが示す位置に、そのエンティティへの target 付きで戻ります。これまではワールドの間違った位置にありました(rc614 への報告)。
- es: Editor de mapas, Open .bsp: al recuperar misc_model ya no aparecen modelos enormes, deformados o equivocados: un modelo solo cuenta si las mallas encontradas fijan su posición, tamaño y rotación y todas sus demás mallas están en el .bsp (un solo triángulo o un cuadrilátero plano encaja en cualquier sitio; no se coloca un modelo que solo comparte una malla con el verdadero); los modelos verdaderos vuelven, también donde antes uno equivocado ocupaba su lugar; y cada modelo vuelve una sola vez: si una parte estaba como superficie de triángulos propia y el resto fusionado con otras, o con los vértices en otro orden, aparecían dos misc_model en el mismo sitio o una malla una segunda vez como brush adicional; un modelo dentro de una entidad de brushes que el compilador fusionó con otras superficies vuelve donde la entidad lo muestra, con target hacia la entidad; antes quedaba en un lugar equivocado del mundo (informado sobre rc614).
- cs: Editor map, Open .bsp: obnova misc_model už nevytváří obří, zkreslené ani chybné modely - model se počítá jen tehdy, když nalezené sítě určí jeho polohu, velikost i natočení a každá další jeho síť je v .bsp (jediný trojúhelník nebo plochý čtyřúhelník pasuje kamkoli; model, který se skutečným sdílí jen jednu síť, se nepostaví); skutečné modely se vracejí, i tam, kde dosud jejich místo zabral chybný; a každý model se vrací jen jednou - když část stála jako samostatná trojúhelníková plocha a zbytek byl sloučen s jinými, nebo s vrcholy v jiném pořadí, objevily se na jednom místě dva misc_model nebo se síť objevila podruhé jako další brush; model v brush entitě, který překladač sloučil s jinými plochami, se vrací tam, kde ho entita ukazuje, s target na entitu - dříve stál ve světě na špatném místě (hlášeno k rc614).

## Offen (Teil 1)

- Doppelte Entitäten für ein Modell (der erste Durchgang ein Netz, der zweite die übrigen): in Teil 2 behoben.
