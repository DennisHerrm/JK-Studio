# TESTER1811: Echtzeit-Ansicht des Karten-Editors – Himmel, Schnee, bewegte Entities

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_tester1811.md` (18.11.2026), Worktree `Y:\p_ap5`, Zweig `p_tester1811`, Basis
karte1 f2816494c, am 18./19.11. umgesetzt auf karte1 1ee916558, 5baff037d, 3bfd1fcca, ea86e2434 und zuletzt 748e28386 (darin NEBEL3 Teil 1 und 2:
Gamma-Durchgang unter Movie Duels im Echtzeit-Licht). Werkzeuge `Y:\werkzeuge\tester1811` (`UEBERGABE.md` dort). Meldung eines Testers (über shank):

> in real time something is wrong with the skyboxes and the lights of it
> plus i checked a snowy map what i do and the program did not show the snow on the map in the editor
> the func_bobbing entities if they have moving implented, they should move in real time render

Die Karte des Testers liegt nicht vor; Bilder `bild1_texturansicht.png`, `bild2_echtzeitlicht.png`, `bild3_func_bobbing.png`.
Gemessen wird unter den Regeln von OpenJK; die Sollwerte unter Movie Duels (nach NEBEL3 Teil 1) stehen in Abschnitt 2.

## 1. Was die Bilder des Testers hergeben (gemessen)

Werkzeuge: `py/himmelfarbe.py`, `py/himmelgesetz.py`, `py/dunkelste.py`, `py/ausschnitt.py`.

- **Der Himmel im Echtzeit-Licht ist der Himmel der Texturansicht hoch 4.** Über 5970 Himmelspunkte (Bild 1 gegen Bild 2, ohne
  die Sonne): Potenz ohne Faktor, Exponent R 4,003 / G 3,996, Rest 4,2 / 0,8 Stufen; ein lineares Gesetz (Faktor, Nebel)
  passt schlechter (Rest 9,0 / 1,7, Achsenabschnitt negativ). Beispiel: 211 128 78 wird 119 16 2 (0,828⁴ = 0,470 → 120;
  0,501⁴ = 0,063 → 16; 0,305⁴ = 0,0086 → 2).
- Die Texturansicht ist nicht aufgehellt (dunkelste Kästchen 11 bis 15 von 255) – das Gamma der Editor-Texturen scheidet aus.
- Aufgehellt (`aus/b2_oben_hell.png`) zeigt Bild 2 im Himmel große dunkle Rundbauten mit hellen Fenstern, die Bild 1 dort nicht
  hat: das Bild des Himmelsportals, ebenfalls stark abgedunkelt.
- Die oberen Teile der Bauten sind schwarz, der Boden nahe der Kamera hell.

## 2. Punkt 1: Himmel, Portalhimmel und deren Licht

### Ursache A (Himmel hoch 4, Portalbild fast schwarz) – Fehler
- Basis: Hat ein Himmelsshader Bildstufen, zeichnete `shaderZiehen` (gui/app_karte_cam.cpp) jede Stufe nach der ersten als
  „weitere Stufe“ über die Himmelsfläche – der Zeichner (ps3, gui/karte_gpu_win32.cpp) nimmt bei gesetztem Himmel aber immer den
  Himmelswürfel bzw. das Portalbild, nie das Bild der Stufe. Eine Stufe `GL_DST_COLOR GL_ZERO` gab Himmel × Himmel; mit
  misc_skyportal einmal in der Portalszene und einmal im Hauptbild: hoch 4. Die erste Stufe fehlte ganz.
- Spiel: RB_StageIteratorSky (code/rd-vanilla/tr_sky.cpp:798-849): DrawSkyBox, dann R_BuildCloudData und RB_StageIteratorGeneric –
  **jede** Bildstufe ist eine Wolkenschicht auf der Kuppel (R_InitSkyTexCoords :638-700, FillCloudBox :516-560 ohne Unterseite,
  Seiten nur über dem Horizont). Mit Himmelsportal kehrt die Hauptszene um (:803-806, `skyboxportal` ohne RDF_SKYBOXPORTAL):
  kein eigener Himmel, die Portalszene (CG_DrawSkyBoxPortal, cg_view.cpp:1791-1935) trägt Box und Wolken.
- Jetzt: `SpielDarstellung::wolken` / `wolkenHoehe` (alle darstellbaren Stufen eines Shaders mit skyParms; `weitere`/`glueh` bleiben
  dann leer), gezeichnet nach der Box mit dem blendFunc der Stufe, ohne Tiefe zu schreiben (`Zustand3::wolkenHoehe`, ps3-Zweig
  `augeHimmel.w > 2.5`). Im Hauptbild mit Portal nur das Portalbild. Ein Himmelsshader, dessen erste Stufe mischt, zählt nicht
  mehr als durchscheinend (SS_ENVIRONMENT).
- Grenzen: Wolkenstufen mit rgbGen vertex/entity, Video o. ä. (`stufeDarstellbar`) bleiben weg; `glow` an Wolkenstufen glüht
  nicht; Himmelsshader ohne Box (`skyParms - 512 -`) ohne Portal zeichnet weiter das Editorbild; die Koordinaten je Bildpunkt
  statt je Gitterecke (8 × 8 je Seite) – im Test 0,3 Stufen neben dem Gitterwert.

### Ursache B (Wolken zu klein gekachelt in Vorschau und Spielbild) – Fehler, Entscheidung main 18.11.: korrigieren
- `radiusWorld` in R_InitSkyTexCoords: OpenJK-Einzelspieler und Jedi Outcast (derselbe Renderer, JK2_MODE)
  `MAX_WORLD_COORD` = 64 × 1024 (code/rd-vanilla/tr_sky.cpp:641, code/qcommon/q_shared.h:802); Movie Duels 9 ebenso
  (code/rd-vanilla/tr_sky.cpp:602, q_shared.h:926). Nur der Mehrspieler-Renderer nimmt 4096 (codemp/rd-vanilla/tr_sky.cpp:635);
  ein Regelwerk für den Mehrspieler hat das Programm nicht (bhed/regelwerk.h: OpenJK, Movie Duels, Jedi Outcast).
- Die Vorschau (und damit das Spielbild) rechnete seit rc592 mit 4096 (src/gpushader.cpp): die Wolken rund 3,8-mal zu klein.
- Jetzt: `bhed::himmelWolkenRadius()` (include/bhed/himmelbox.h, nach dem Regelwerk; heute überall 65536). Die Koordinaten hängen
  nur von cloudHeight / radiusWorld ab – die Zeichner bekommen dieses Verhältnis (src/gpuconst.cpp `kWolkenAt`, src/gpushader.cpp
  `R = 1.0`; Echtzeit-Licht `Zustand3::wolkenHoehe`). Geänderte Dateien von NEBEL3: src/gpushader.cpp (2 Zeilen),
  gui/karte_gpu_win32.cpp, gui/app_karte_echtlicht.cpp.

### Ursache C (obere Teile hoher Bauten schwarz, Boden hell) – Fehler
- Das Echtzeit-Licht prüft die Sonne mit zwei Karten je Sonne: S = tiefste von der Sonne abgewandte Himmelsfläche der
  Sonnenspalte, O = erster Verdecker darunter (Stufe 9c). Trägt ein Himmelspinsel ringsum den Himmelsshader, ist die
  **Außenseite der gegenüberliegenden Himmelswand** auch eine abgewandte Himmelsfläche – tiefer als jede Stelle, deren
  Sonnenspalte bis dorthin reicht. Bei tiefer Sonne (Test: 20°) trifft das alle hohen Stellen; nur wo die Spalte vorher im Boden
  verschwindet, kam Sonne an. Genau das Bild des Testers.
- q3map2: Die Außenseite gibt es in der gebauten Karte nicht (FloodEntities portals.cpp:529, FillOutside :787,
  ClipSidesIntoTree surface.cpp:1378); der Sonnenstrahl läuft von der Stelle zur Sonne (light_trace.cpp TraceLine).
- Jetzt (schattenGeoBauen, gui/app_karte_echtlicht.cpp): Eine Himmelsseite, vor deren Mitte Leere liegt, zählt nicht als Himmel
  und steht nicht mehr in der Schattengeometrie (siehe Abschnitt 5, ke_licht). Leere = von der Stelle 1 Einheit vor der Seite trifft ein Strahl entlang mindestens
  einer der sechs Achsen keinen Pinselkasten mehr. Das ist der Ersatz für das Füllen von q3map2 ohne BSP-Baum, keine Abschrift:
  eine Tasche in der Leere, die in allen sechs Richtungen Pinsel sieht, gilt als innen (dann wie bisher).
- Offen (bekannte Grenze aus Stufe 9c, nicht neu): liegt hinter der Stelle in derselben Sonnenspalte eine echte innere
  Himmelsfläche (zweiter Hof), gilt die Stelle weiter als dunkel.

### d) Flüssigkeit im Becken
Eine **fehlende** Flüssigkeit ließ sich nicht nachstellen (Testkarte, Shader der Daten von Jedi Academy, eigene Shader); dafür
braucht es die .map und den Shader des Testers. Gefunden und behoben sind drei Abweichungen in der Helligkeit – alle bei Shadern,
deren **erste Stufe mischt** (das Spiel zeichnet sie ohne Lightmap-Paar, RB_StageIteratorGeneric, tr_shade.cpp):
- **Feste Farbe der ersten Stufe** (`rgbGen const`, `alphaGen const`; ComputeColors): die Echtzeit-Ansicht zeichnete die Stufe mit
  Farbe 1 und Alpha 1 – eine Flüssigkeit mit `alphaGen const 0.5` deckte ganz. Jetzt `SpielDarstellung::ersteFarbe`.
- **Späte Lightmap-Stufe** (textures/common/water2: zwei Wasserstufen `GL_ONE GL_SRC_ALPHA`, dann `map $lightmap` mit
  `GL_DST_COLOR GL_ZERO` über allem, dann Sterne): stand irgendwo außer im ersten Paar eine Lightmap-Stufe, blieb es bei der ersten
  Stufe ohne Licht (rc610 R3, `basisStufen` 0) – das Wasser war mehrfach zu hell. Jetzt zeichnet ein solcher Shader alle
  darstellbaren Stufen; die Lightmap-Stufe ist ein Durchgang ohne Bild mit dem Licht je Bildpunkt und ihrem blendFunc
  (`SpielStufe::lichtkarte`), ohne Nebel (FinishShader: `GL_DST_COLOR GL_ZERO` bekommt ACFF_NONE).
- **Eckfarbe** (`rgbGen vertex` / `exactVertex`, textures/bespin/water2 mit `q3map_nolightmap`): im Spiel Bild mal Eckfarbe – das
  Licht, das q3map2 an den Ecken ablegt. Die Echtzeit-Ansicht zeichnete voll hell bzw. ließ weitere solche Stufen weg. Jetzt Bild
  mal Licht je Bildpunkt (`SpielDarstellung::ersteEckFarbe`, `SpielStufe::eckFarbe`). Grenze: Das Spiel kennt das Licht nur an den
  Ecken der Fläche und mischt dazwischen; das Echtzeit-Licht rechnet je Bildpunkt.
- Unverändert bleiben Shader, deren erste Stufe nicht mischt, und Portalflächen.

### Messung Echtzeit-Licht gegen gebaute Karte (Testkarte „Hof“)
Testkarte (gui/selbsttest_tester1811.inc): Hof 4096², Himmelspinsel ringsum mit dem Himmelsshader auf allen Seiten, Turm, Becken,
wahlweise Portalraum mit misc_skyportal. Je Messstelle das Mittel eines Bildfelds im Echtzeit-Licht und in der gebauten Karte
(Schnell-Backen mit bhed_q3map2, „Gebaute Karte wie im Spiel“); „vorher“ = dasselbe Programm mit `BHED_T1811_VORHER=1`.
Direct3D 12; Direct3D 11 liefert dieselben Messzeilen (Vergleich der Protokolle ohne Unterschied).

| Fall | Stelle | vorher: Echtzeit / gebaut (Abw.) | jetzt: Echtzeit / gebaut (Abw.) |
|---|---|---|---|
| Himmelsbox ohne Stufen (Kontrolle) | frei | 214 130 82 / 214 130 82 (0,0) | 214 130 82 / 214 130 82 (0,0) |
| eine Stufe `GL_DST_COLOR GL_ZERO` (w1) | frei | 214 130 82 / 111 66 42 (103) | 111 66 42 / 111 66 42 (0,0) |
| zwei solche Stufen (w2) | frei | 180 66 26 / 57 34 22 (123) | 57 34 22 / 57 34 22 (0,0) |
| additive Stufe (wa) | frei | 255 255 164 / 255 227 205 (41) | 255 227 205 / 255 227 205 (0,0) |
| w2 mit misc_skyportal (pw2) | frei | 127 17 3 / 57 34 22 (70) | 57 34 22 / 57 34 22 (0,0) |
| w2 mit misc_skyportal (pw2) | Block im Portalraum | 0,7 / 12,9 (12,1) | 12,9 / 12,9 (0,1) |
| Musterwolke (wm), Ursache B | frei | 214 130 82 / 215,5 88,7 | 64,0 176,0 / 64,0 176,0 |
| Sonne 20° über dem Horizont | Turm oben, Sonnenseite | 0,0 / 25,1 (25,1) | 25,3 / 25,1 (0,2) |
| Sonne | Turm unten, Boden, Schatten | – | Abw. ≤ 0,15 |
| q3map_skylight | Turm oben | 4,1 / 8,6 (4,5) | 9,3 / 8,6 (0,7) |
| q3map_skylight | übrige fünf Stellen | – | Abw. ≤ 1,0 |
| q3map_surfacelight am Himmel | Boden | 28–32 / 37–41 (7,1–9,9) | unverändert (offen, siehe unten) |
| leeres Becken (Kontrolle) | Becken | 3,4 3,0 2,6 / 3,3 2,9 2,5 (0,1) | gleich |
| Flüssigkeit `GL_ONE GL_ONE` (Kontrolle) | Becken | 36,4 133,0 35,6 / 36,3 132,9 35,5 (0,1) | gleich |
| Flüssigkeit `alphaGen const 0.5` | Becken | 33 130 33 / 17,9 66,2 17,5 (63,8) | 17,9 66,2 17,5 / 17,9 66,2 17,5 (0,05) |
| textures/common/water2 | Becken | 134,7 173,3 222,0 / 23,1 29,9 35,0 (187) | 23,1 29,9 35,0 / 23,1 29,9 35,0 (0,01) |
| textures/bespin/water2 | Becken | 80,6 105,7 137,4 / 8,6 10,7 16,2 (121) | 15,8 20,3 30,4 / 8,6 10,7 16,2 (14,1) |

textures/bespin/water2 bleibt rund doppelt so hell wie gebaut: das Spiel mischt das Licht der vier Ecken der Wasserfläche (am
Beckenrand dunkel), das Echtzeit-Licht rechnet an der Messstelle in der Mitte. Der Test lässt für Flüssigkeiten 16 Stufen zu.
textures/imp_mine/slime und textures/yavin/slime haben in den Daten von Jedi Academy kein Bild (beide Ansichten zeigen ihr
Ersatzbild) und sind kein Messfall.

Musterwolke: Sollwert aus R_InitSkyTexCoords nachgerechnet (Gitter des Spiels, Radius 65536) 63,7 176,1; am Strahl genau
63,9 176,3; mit Radius 4096 wären es 214,2 87,8. Die Mission-Vorschau zeigt jetzt 63,9 176,1.

### Unter Movie Duels (nach NEBEL3 Teil 1, Teil `md` der Gruppe)
Movie Duels schickt das fertige Bild durch die Tabelle von r_gammaShaders (RB_GammaCorrectRender, md9 tr_backend.cpp:1650-1727;
Tabelle R_SetGammaCorrectionLUT, tr_image.cpp:1534-1578, mit r_gamma 1 und r_overBrightBits 0: 64 Stufen, linear gelesen –
`spielgamma::wert`, gui/selbsttest_spielgamma.inc). Der Himmel, seine Wolkenschichten und der Portalhimmel gehen genau einmal
hindurch (die Portalszene steht im Hauptbild, das Hauptbild geht am Ende durch die Tabelle). Sollwert = Tabelle(Wert unter OpenJK):

| Fall | ohne Tabelle (OpenJK) | Soll (einmal) | zweimal wäre | Echtzeit | gebaut |
|---|---|---|---|---|---|
| Himmelsbox | 214 130 82 | 215,8 130,5 81,3 | 217,8 131,5 80,3 | 216 130 81 | 216 130 81 |
| zwei Wolkenstufen (w2) | 57 34 22 | 56,2 32,1 20,1 | 55,2 30,1 18,1 | 56 32 20 | 56 32 20 |
| w2 mit misc_skyportal | 57 34 22 | 56,2 32,1 20,1 | 55,2 30,1 18,1 | 56 32 20 | 56 32 20 |

Block im Portalraum unter Movie Duels: Echtzeit 10,9 10,0 8,6, gebaut 10,9 9,9 8,6 (0,06). Der Test lässt eine Stufe zu – der
rohe Wert und zwei Durchgänge liegen je zwei Stufen daneben. Das Wetter wird vor dem Durchgang gezeichnet (wie im Spiel).

Offen (nicht neu): **Flächenlicht des Himmels** (`q3map_surfacelight` am Himmelsshader) kommt im Echtzeit-Licht am Boden 7 bis 10
Stufen dunkler an als in der gebauten Karte; die Abweichung besteht auf der Basis genauso. Der Test lässt dort 12 Stufen zu.

## 3. Punkt 3: bewegte Entities im Echtzeit-Licht

- **Kern:** `bhed::MoverSim` (include/bhed/mover.h, der Kern der Mission-Vorschau) über die Brücke `bhed/karte/bewegung.h`
  (`kartenBewegungBauen`): jede Brush-Entity der Karte wird ein Modell `*N` mit dem Kasten ihrer Pinsel im Modellraum, der
  Ursprung wie q3map2 ihn setzt (Mitte des Pinsels mit `surfaceparm origin`, sonst der Schlüssel `origin`), niemand löst etwas aus.
- **Was sich von selbst bewegt** (g_mover.cpp OpenJK, Movie Duels gleich): func_bobbing ohne START_OFF (SP_func_bobbing
  :2406-2450, TR_SINE), func_rotating mit START_ON (:2314-2350; Movie Duels auch mit `spinangles` ohne targetname), func_pendulum
  (:2477-2511, **neu im Kern**: apos TR_SINE um ROLL, Periode 1000 / freq als int, freq = 1/(2π)·√(g_gravity/(3·|mins[2]|)),
  g_gravity 800), func_train ohne targetname oder mit START_ON (Think_SetupTrainTargets :2008-2016). Türen, Knöpfe, Platten
  und alles mit Auslöser bleibt in Ruhe (keine uses, keine Figur im Feld).
- **Zeit:** level.time ab 0 beim Einschalten (Echtzeit-Licht an, Schalter an); Bahnen von Zügen sind 10 Minuten vorausgerechnet
  und werden bei Bedarf verdoppelt.
- **Zeichnen:** Die Pinsel (und das model2) jeder bewegten Entity stehen in einer eigenen Szene (`gui/app_karte_bewegt.inc`,
  `KameraSzenenOptionen::entitaetWahl`) statt in der Geometrie; je Bild Sicht × Lage (T(currentOrigin)·R(currentAngles)·T(−Ursprung),
  R wie AnglesToAxis). Hauptbild, Spiegel-/Portalsicht, Himmelsportal und Glühen.
- **Licht wie im Spiel:** Die Ecken bleiben am Platz der Karte, der Shader rechnet das Licht dort – das Teil trägt sein Licht mit
  wie im Spiel seine Lightmap (q3map2 beleuchtet Brush-Modelle an ihrem Platz in der .map). Weil der Bildpunkt woanders steht,
  gelten Kachel und Tiefenstufe des Bildpunkts nicht: ps4 nimmt für solche Teile aus der Lichtliste des Bilds die Lichter, deren
  Hülle den Kasten des Teils am Platz der Karte trifft (`Zustand3::alleLichter`, `lichtKasten`; je Zeichenaufruf eine Maske für die
  ersten 256 Lichter, dahinter die ganze Liste – `lichtVon` endet an derselben Hülle, das Ergebnis ist dasselbe wie mit der ganzen
  Liste: alle 74 Messzeilen der Gruppe unverändert). Der Schatten eines bewegten Teils
  auf der Welt: die Schattengeometrie kommt weiter aus der Karte – wie in der Lightmap der Welt bleibt der Schatten der Ruhelage,
  und den gibt es nur mit `_castShadows`/`_cs` (q3map2: Entities werfen ab Werk keinen).
- **Bearbeiten:** Eine gewählte Entity (sie selbst, einer ihrer Pinsel, eine Fläche) steht am Platz der Karte; Auswahl, Griffe,
  Maße und Fang rechnen nur mit der Karte (die Lage gibt es nur beim Zeichnen); Speichern schreibt die Karte.
- **Schalter:** View > Show motion (auch im Rechtsklick-Menü mit Echtzeit-Licht), `BhedRealtimeMotion`, ab Werk an. Die Kamera
  zeichnet nur weiter, solange sich ein Teil bewegt (ZeichenAnlass Bit 1024); ohne bewegte Klassen kostet es einen Vergleich je Bild.
- Grenzen: Lichter, deren Hülle das Bild nicht trifft, fehlen einem weit gewanderten Teil (Zug fern seiner Ruhelage); Nebel am
  bewegten Teil wie am Platz der Karte; func_pendulum reagiert nicht auf use (Use_BinaryMover bewegt nur pos); eine Entity mit
  `angles` steht bewegt gedreht wie im Spiel, in Ruhe (nicht bewegt) wie in NetRadiant-Custom ungedreht; func_wall/func_usable
  START_OFF bleiben sichtbar.
- **Gemessen** (Testkarte: func_bobbing `height 64 speed 4`, func_rotating START_ON `speed 100` mit Ursprungs-Pinsel; weißer
  Shader, feste Zeit über `bewegungZeitFest`): Wippe bei 0 ms am Platz der Karte 127,6, 64 darüber Hintergrund 14,4; bei 1000 ms
  (Viertelperiode, +64) am Platz 14,4, oben 126,5 – das Licht reist mit (Abweichung 1,0 gegen den Platz der Karte). Balken von
  oben: bei 0 ms 81,4 an der Ruhelage / 18,3 an der um 90° gedrehten, bei 900 ms 19,0 / 81,3. Gewählt bei 1000 ms: oben 14,4
  (steht am Platz). Schalter aus: 127,6 / 14,4; danach zeichnet die Kamera mit „Zeichnen nach Bedarf“ 0 Bilder, ZeichenAnlass
  `laeuft` 0. Schalter wieder an: die Uhr läuft (262 ms nach 35 Bildern). Gespeicherte Karte = Karte vor der Bewegung.
  Kern-Test `karte_bewegung` (ctest): func_bobbing, func_rotating, func_pendulum, func_train gegen die Formeln, 0 Fehler.

## 4. Punkt 2: Wetter im Echtzeit-Licht

### Prüfung der Wege, auf denen eine Karte Wetter bekommt (g_fx.cpp, g_spawn.cpp, tr_WorldEffects.cpp)
| Weg | Quelle | Stand |
|---|---|---|
| fx_snow (LIGHT, MEDIUM, HEAVY, MISTY_FOG) | SP_CreateSnow g_fx.cpp:278-312: lightsnow / snow / heavysnow, sonst snow + fog; 8: fog. Der Renderer kennt nur `snow` (tr_WorldEffects.cpp:1964) | erkannt |
| fx_rain (LIGHT, MEDIUM, HEAVY, ACID, OUTSIDE_SHAKE, MISTY_FOG) | SP_CreateRain :537-590: lightrain / rain / heavyrain + heavyrainfog / acidrain, sonst lightrain + wind; 32: fog | erkannt (outsideShake und Blitze: keine Teilchen) |
| fx_wind NORMAL, CONSTANT, FOG, LIGHT_FOG | SP_CreateWind :327-380: wind, constantwind, fog, light_fog | erkannt |
| fx_wind GUSTING | `gustingwind` (tr_WorldEffects.cpp:1799) | **fehlt** (Böen) |
| fx_wind SWIRLING | `swirlingwind`: der Renderer kennt es nicht | richtig: nichts |
| fx_wind_zone | SP_CreateWindZone :393-410: `windzone ( mins ) ( maxs ) ( richtung )` (tr_WorldEffects.cpp:1825) | **fehlt** (örtlicher Wind) |
| fx_puff | SP_CreatePuffSystem :681: `puff%i init %i` – der Renderer kennt es nicht | richtig: nichts |
| fx_spacedust | kein Eintrag in g_spawn.cpp von OpenJK-SP (:844-852) und MD9 (:975-984); nur der Mehrspieler spawnt es | das Programm zeigt Staub (wie bisher, für Mehrspieler-Karten richtig, im Einzelspieler zu viel) |
| misc_weather_zone | SP_misc_weather_zone g_misc.cpp:3142: `zone ( mins ) ( maxs )` – begrenzt, wo Innen-/Außen-Pinsel zählen (COutside, tr_WorldEffects.cpp:587-900) | **fehlt**; wirkt nur zusammen mit Innen-/Außen-Pinseln |
| worldspawn | kein Wetter-Schlüssel in SP_worldspawn (OpenJK, MD9) | – |
| Movie Duels: fx_lava | SP_CreateLava (MD9 g_fx.cpp) | erkannt |
| Movie Duels: Weather/<karte>.cfg | IT_LoadWeatherParms (MD9 g_main.cpp:1119, cg_main.cpp:3436), `r_weather <n>` | erkannt; behoben: der Kartenname mit Endung .map fand die Datei nicht |
| r_weatherScale 0 | SP_CreateSnow/Wind: kein Wetter | Vorgabe 1, nicht einstellbar |

Die drei fehlenden Wege ändern nicht, **ob** es schneit, sondern wie der Wind die Teilchen treibt bzw. wo Innen/Außen gilt; sie
sind nicht nachgebaut (offen, mit Quelle oben).

### Umsetzung
- Die Teilchen rechnet weiter `wetterTeilchenFuer` (gui/app_wetter.cpp, derselbe Kern wie Vorschau und Spielbild) – neu mit
  `WetterQuelle::echtzeit`: die Entities der offenen Karte (`karte::mapEntitaeten`) statt einer .bsp, eigener Satz.
  Innen/Außen (ContentsOutside) aus der Kollision der Karte des Editors (`karte::kollisionAusKarte`, wie „Im Editor spielen“),
  erst gebaut, wenn die Karte Wetter hat, und nach einer Geometrieänderung erst nach 400 ms Ruhe. Eine Karte ohne
  Wetter-Entities (und unter Movie Duels ohne `Weather/<karte>.cfg`, je Kartenname einmal gefragt) kostet je Bild nur die
  Schleife über die Klassennamen.
- Zeichnen im Hauptbild nach allem anderen (`gui/app_karte_echtwetter.inc`): additiv bzw. gemischt wie zeichneKlingen, Bilder ohne
  Mipmaps und Kompression (CWeatherParticleCloud::Initialize). Ändert der Nutzer eine Wetter-Entity, folgt das nächste Bild.
- Schalter View > Show weather (auch Rechtsklick), `BhedRealtimeWeather`, ab Werk an; die Kamera zeichnet weiter, solange
  Teilchen im Bild sind (Bit 2048). Die Texturansicht ohne Echtzeit-Licht bleibt.
- Grenzen: Wind am Gras der Echtzeit-Ansicht weiter windstill (R2a); im Himmelsportal kein Wetter (wie das Spielbild).

### Fehler in Vorschau und Spielbild, dabei gefunden
- **Bild der Teilchen:** CWeatherParticleCloud::Initialize lädt es mit `R_FindImageFile( texturePath, qfalse, qfalse, qfalse,
  GL_CLAMP )` (OpenJK code/rd-vanilla/tr_WorldEffects.cpp:1035, Movie Duels 9 :1042) – ohne Mipmaps, ohne picmip, ohne Kompression.
  Die Vorschau lud es mit Bildpyramide und unter Jedi Academy als DXT5; ferne Flocken (wenige Bildpunkte groß) kamen aus einer
  kleinen Stufe, flächig grau statt mit hellem Kern. Jetzt `keinMip`/`keinTc` (gui/app_wetter.cpp `bild`, eigener Schlüssel im
  Bildspeicher).
- **Zellmitte:** COutside::Cache fragt die Mitte jeder 32er-Zelle (tr_WorldEffects.cpp:693-760); die Echtzeit-Ansicht fragt
  deshalb die Mitte (an der Ecke galt die unterste Zelle über einem Boden in der Kollision der Karte des Editors als fest).

### Gemessen (Testkarte Hof mit fx_snow, spawnflags 2, feste Zeit 5 s)
| | Teilchen Echtzeit / gebaut | hellere Bildpunkte Echtzeit / gebaut | an derselben Stelle |
|---|---|---|---|
| vorher (Bild der Vorschau mit Mipmaps) | 983 / 1000 | 1808 / 2302 | 1804 |
| jetzt | 983 / 1000 | 1808 / 1820 | 1804 |

Schalter aus: 0 Teilchen; fx_snow auf LIGHT (`lightsnow` kennt der Renderer nicht): 0 Teilchen ohne Bau; Texturansicht ohne
Echtzeit-Licht: 0 Teilchen. Die 17 Teilchen Unterschied: die Kollision der Karte des Editors und die der .bsp
grenzen einzelne Zellen am Rand verschieden ab (der Test lässt 5 % zu und vergleicht die Bildstellen).

## 5. Rot/Grün

Stand: Zweig auf karte1 748e28386 (mit NEBEL3 Teil 2). Rot = dasselbe Programm mit `BHED_T1811_VORHER=1`, Grün ohne. Die
Werte der Tabelle stammen vom 19.11. (Läufe `u_`, `ur_`, `ud11_` auf 5baff037d: Direct3D 12 und 11 mit denselben 74
Messzeilen) und sind auf dem Endstand bestätigt: Lauf `a_` (Direct3D 12, 748e28386) 71 OK, 0 FEHLER mit denselben Messzeilen,
dazu der Prüfschritt für func_pendulum; Rot-Lauf `ar_` (Teile himmel, licht) 26 OK, 12 FEHLER – die Prüfungen der Tabelle.
Die Schalter gibt es auch je Teil (`BHED_T1811_OHNE=wolken,stufen,sonne,bewegung,wetter`, im Test `t1811VorherSetzen`).

| Punkt | Prüfung | Rot | Grün |
|---|---|---|---|
| 1a Himmel dunkler/roter | Himmelsshader mit Stufen: Echtzeit gegen gebaut (w1, w2, wa) | Abw. 103 / 123 / 41 | 0,0 |
| 1b Portalhimmel | pw2 frei / Block im Portalraum | 70 / 12,1 | 0,0 / 0,1 |
| 1 (Ursache B) Wolkengröße | Musterwolke gegen R_InitSkyTexCoords (Soll 63,7 176,1) | gebaut 215,5 88,7, Vorschau 215,6 88,8 | Echtzeit und gebaut 64,0 176,0, Vorschau 63,9 176,1 |
| 1c Sonne an hohen Teilen | Turm oben, Sonnenseite | 0,0 statt 25,1 | 25,3 / 25,1 |
| 1c Himmelslicht | Turm oben | 4,1 statt 8,6 | 9,3 / 8,6 |
| 1d Flüssigkeit | alphaGen const / common/water2 / bespin/water2 | Abw. 63,8 / 187 / 121 | 0,05 / 0,01 / 14,1 |
| 1 unter Movie Duels | Himmel, w2, Portalhimmel einmal durch die Tabelle | (Teil `md` läuft nur grün; ohne Tabelle 57 34 22) | 56 32 20 in beiden Ansichten |
| 2 Wetter | Schnee ohne Bau, Schalter, gegen gebaut | Funktion gab es nicht; Vorschaubild: 2302 statt 1820 Bildpunkte | 983 Teilchen, 1804 von 1808 Bildpunkten an derselben Stelle |
| 3 Bewegung | Wippe, Balken, Auswahl, Speichern, Ruhe | Funktion gab es nicht | siehe Abschnitt 3 |

Nicht nachgestellt: eine ganz fehlende Flüssigkeit (1d) – dafür braucht es Karte und Shader des Testers.

### Gegenprobe (19.11.; Tabelle: Programm `exe_g8` auf 5baff037d, danach auf dem Endstand siehe unten)

| Lauf | Direct3D 12 | Direct3D 11 |
|---|---|---|
| ke_karte | 346 OK, 0 FEHLER | 330 OK, 0 FEHLER |
| ke_licht | 153 OK, 1 FEHLER (Zeitmessung) | 153 OK, 0 FEHLER |
| editorportal | 21 OK, 0 FEHLER | 20 OK, 0 FEHLER |
| patchlicht | 13 OK, 0 FEHLER | 12 OK, 0 FEHLER |
| teil11 | 5 OK, 0 FEHLER | 4 OK, 0 FEHLER |
| teil13 / teil13c | 3 / 8 OK, 0 FEHLER | 2 / 7 OK, 0 FEHLER |
| Gruppe nebel2 (mit NEBEL3) | 36 OK, 0 FEHLER | – |

- **ke_licht**, „Stufe 7: große Karte – keine Ruckler, 99. Perzentil unter 50 ms“ (duel_mos_espa, 172 Lichter, darin ein
  func_bobbing aus 213 Pinseln und Patches). In der Gegenprobe vom 19.11. mittags unter Direct3D 12 rot, unter Direct3D 11
  grün; abwechselnd gemessen lag der damalige Stand 4,4 ms über der Basis (28,2 / 27,0 gegen 23,5 / 22,6 ms; mit
  `BHED_T1811_VORHER=1` 23,2 ms).
  - **Aufteilung auf dieser Karte:** Wolkenschichten kosten dort nichts – ihr Himmel (textures/skies/desert) hat keine
    Stufen. Stufen gemischter Shader: 22 Flächen bekommen jetzt Licht (factory/cat_floor2 14, drei Decals und bounty/flag
    8), common/dark_dust (1160 Flächen) nur seine Farbe 0,14 statt 1 – gemessen 20,2 ms ohne gegen 19,9 ms mit, nicht
    messbar. Sonne: die Karte hat weder Sonne noch Himmelslicht; der Auftrag hatte aber die Himmelsseiten zur Leere als
    Volumen in die Schattengeometrie der Punktlichter gelegt.
  - **Herausgenommen (gleiches Bild, alle Messzeilen der Gruppe unverändert):** Eine Himmelsseite zur Leere steht nicht mehr
    in der Schattengeometrie (für Punkt- und Flächenlichter zählte eine Himmelsseite auch vorher nicht; im Inneren der Karte
    kann sie nichts verschatten). Die Wolkenschichten zeichnet die Kamera erst nach allem Deckenden des Durchgangs – ein
    Himmelsbildpunkt, den später etwas Deckendes verdeckt, kostet keine Stufe mehr (gleiche Tiefe, `wolkenZiehen`). Ein
    bewegtes Teil nimmt nur die Lichter, deren Hülle seinen Kasten trifft; eine Karte ohne Wetter rechnet je Bild nichts.
  - **Jetzt, abwechselnd in eigenen kurzen Läufen** (nur die Gruppe stufe7, `tempo3.sh` und `abgabe.sh`; B = Basis-Bau von
    1ee916558, N = dieser Stand, V = N mit den Seiten zur Leere wieder als Volumen, A = N mit allem wie vorher; Mittel /
    p99 in ms):

    | Zeit (19.11.) | B | N | V | A |
    |---|---|---|---|---|
    | 18:15–18:20, ruhig | 20,5 / 42,8 | 19,9 / 31,5 | – | – |
    | 18:22–18:31, Last steigt | – | – | 26,5 / 71,4 | 33,6 / 58,2 |
    | 19:29–19:44 | 21,3 / 44,4 | 15,4 / 35,3 | 16,0 / 35,1 | 30,5 / 56,6 |
    | 19:45–19:53 | 26,1 / 43,8 | 25,9 / 41,8 | 22,8 / 42,8 | 23,9 / 41,8 |

    In keinem Paar ist der Stand langsamer als die Basis; die Unterschiede zwischen N, V und A gehen in der Streuung unter
    (dieselbe Fassung streut zwischen den Durchgängen um bis zu 10 ms). Der volle Lauf ke_licht auf dem Endstand ist grün:
    154 OK, 0 FEHLER, große Karte 17,8 ms im Mittel, p99 47,5 ms. Dass die 4,4 ms vom Mittag an den Seiten zur Leere
    hingen, ist damit **nicht bewiesen** (V ist nicht langsamer als N); fest steht nur, dass sie jetzt nicht mehr da sind.
  - **Die Messung hängt an der Last.** Um 18:35, als andere Agenten wieder bauten, brauchte die Basis selbst 73,4 ms im
    Mittel (p99 1343 ms, ein Bild 5,3 s). Dazu passt eine Stelle der Basis (nicht von diesem Auftrag, nicht geändert): die
    Schattenwürfel bekommen je Bild 8 ms (`kBildMs`), nach einer Lücke von mehr als 0,25 s aber 1500 ms (`kErstesBildMs`,
    gedacht für das erste Bild nach dem Einschalten; gui/app_karte_echtlicht.cpp). Dauert ein Bild unter Last länger als
    0,25 s, bekommt auch das nächste 1500 ms, solange Würfel ausstehen – vermutlich die Ausreißer von 1 bis 5 s. Ein
    Vergleich mehrerer Fassungen im selben Programm (Teil `tempo` der Gruppe, nur mit `BHED_T1811=tempo`) lief deshalb nach
    der ersten Kameradrehung in jedem Versuch dauerhaft mit 0,5 bis 1,4 s je Bild und taugt so nicht als Messung.
- **Fotos gegen die Basis**, gleiche Gruppenwahl (stufe9c, stufe9d, r3; 19 Fotos; Basis = Bau von 1ee916558): 15 Byte für Byte
  gleich. Die übrigen 4 unterscheiden sich auch ohne diesen Auftrag von Lauf zu Lauf: Sekunden des Backens
  (s9c_himmel_gebacken), Pfad des Laufordners (s9d_shaderlive), Feuer zu anderer Zeit (s9d_effekt) und s9d_modellschatten.
- **s9d_modellschatten geklärt (19.11.): kein Unterschied durch diesen Auftrag.** Das Modell der Szene (light_base, dreifach
  vergrößert) trägt einen Lichtkegel mit dem Shader models/map_objects/imp_mine/minelamp_on: `blendFunc GL_ONE GL_ONE`,
  `rgbGen wave sin 0.5 0.05 0 50` – er flackert mit 50 Hz zwischen 0,45 und 0,55. Das Foto trifft je Lauf eine andere Phase; das
  „Band im Halbschatten“ ist der Kegel auf dem Boden (die Kamera blickt von oben). Beleg mit festgehaltener Stufenzeit
  (`BHED_SPIELBILD_ZEIT`, nur dieses Programm, Summe RGB im Band): Welle 0,45 → Mittel 80,9; 0,5 → 84,7; 0,55 → 88,0. Die Welle
  allein ändert 247 917 von 300 080 Bildpunkten des Bands um bis zu 7 Stufen je Kanal – mehr als der Abstand Basis/neu (bis 6).
  Das Foto der Basis (Mittel 82,3) und das neue (86,8) liegen beide an jedem Bildpunkt zwischen den Fotos mit 0,45 und 0,55
  (0 Bildpunkte mehr als eine Stufe außerhalb). Auch die Vorzeichen passen nicht zu einer Wirkung des Auftrags: am 18.11. war
  die Basis im Band heller als neu (92,3 gegen 89,1), am 19.11. dunkler (82,3 gegen 86,8). Zwei Läufe desselben Programms
  kurz nacheinander treffen fast dieselbe Phase (bis 2 Stufen) - vermutlich, weil der Test bis zum Foto fast gleich lange braucht.
  „Näher an gebaut“ stellt sich damit nicht: es ist dasselbe Bild zu einer anderen Zeit, im Spiel flackert der Kegel genauso.
  Werkzeuge: `py/bandvergleich.py`, `py/phasenfit.py`, `py/fotolauf.py`, Läufe `p0_`, `p1_`, `p2_`.
- **Fotos ke_licht** gegen die Basis (18.11., 38 Fotos): 12 gleich; anders sind die 13 Bilder des View-Menüs (zwei Zeilen mehr,
  alle Sprachen und beide Farbschemata), dazu Bilder mit Text, der je Lauf anders ist (Konsole, Mauskoordinate, „BSP: 1,3 s“) und
  fünf Bilder mit 1 bis 19 Bildpunkten Unterschied.
- **teil11** fiel am 18.11. auf der alten Basis genauso wie mit diesem Auftrag (Zeichner des Editors, Boden 52,1); seit 224b3874c
  wartet der Test auf seine Texturen und ist grün.
- **Lints** (`python -I Y:/werkzeuge/rel613/hauptchat_lints.py Y:\p_ap5 tester1811`): 0 von 33 rot.
- **ctest -j8** (19.11., Zweig auf karte1 3bfd1fcca, voller Bau davor): 292 von 292 bestanden. Nach dem Umsetzen auf
  748e28386 fährt main den vollen ctest in der Abnahme.
- **Endstand auf 748e28386** (Programm `exe_g15`, Direct3D 12): eigene Gruppe 71 OK, 0 FEHLER; Selbsttest nebel2 ganz
  (mit NEBEL3 Teil 2) 55 OK, 0 FEHLER; ke_licht 154 OK, 0 FEHLER; Lints 0 von 33 rot. Beim Umsetzen galt an den
  gemeinsamen Stellen beides: der Durchgang der späten Lightmap-Stufe bleibt ohne Nebel (`nebelSpaeter` aus,
  `glNebelStufe` 0), die Stufennummer von NEBEL3 zählt auch sie. Der Quelltext von kShader4 steht jetzt in einem Literal
  mehr (MSVC C2026: mit beiden Aufträgen war ein Stück länger als 16380 Zeichen).

## 6. Handbuch, Bilder, gemeinsame Dateien

- **Handbuchtext** (nur Text, kein Bild, HTML nicht neu erzeugt): zwei Absätze „Motion“ und „Weather“ im Kapitel Echtzeit-Licht
  des Karten-Editors – `tools/handbuch/inhalt_karte7.py` (English, Deutsch, 中文, 日本語), `inhalt_es.py`, `inhalt_cs.py`.
- **Handbuchbilder, die sich ändern können** (keins aufgenommen):
  - Bilder mit offenem View-Menü der Kamera bzw. dem Rechtsklick-Menü im Echtzeit-Licht: zwei Zeilen mehr (Show motion,
    Show weather).
  - Vorschau/Spielbild mit Wolkenschichten am Himmel (Ursache B): Karten mit solchen Himmeln in den Daten sind duel_calodan,
    duel_coruscantcity, duel_jedi_battleground, duel_tower, duel_utapau, duel_utapau_lp, md_egg2_jedi, md_egg2_sith, md_egg_bonus,
    md_egg_jedi, md_egg_sith, md_toaj_jedi, siege_hoth (`Y:\werkzeuge\tester1811\wolkenkarten.txt`). Keine Handbuchszene
    (`gui/selbsttest_handbuch.inc`) lädt eine davon; Selbsttests mit diesen Karten: editorportal (duel_calodan), leistung
    (md_toaj_jedi), vorschau_b (duel_utapau).
  - Vorschau/Spielbild mit Wetter (Schnee, Regen): das Bild der Teilchen ohne Mipmaps – ferne Teilchen fallen anders aus.
  - Echtzeit-Licht mit Flüssigkeiten/Gläsern, deren erste Stufe mischt und eine feste Farbe, eine späte Lightmap-Stufe oder
    Eckfarbe trägt; Echtzeit-Licht mit Himmelsshadern mit Bildstufen; Sonne bei ringsum belegten Himmelspinseln.
- **Gemeinsame Dateien** (auch von anderen Aufträgen berührt): `src/gpushader.cpp` (1 Zeile: `R = 1.0`), `src/gpuconst.cpp`
  (`kWolkenAt` als Verhältnis) – beides Dateien von NEBEL3; `gui/karte_gpu_win32.cpp`, `gui/karte_gpu.h`,
  `gui/app_karte_echtlicht.cpp`, `gui/karte_echtlicht.h`, `gui/app_karte_cam.cpp`, `gui/app_karte_spielbild.cpp`,
  `gui/app_wetter.cpp`, `gui/app_internal.h`, `gui/karteneditor.h`, `gui/app_karte_bau.cpp`, `gui/app_karte_menue.cpp`,
  `gui/app_karte_entitaeten.cpp`, `include/bhed/mover.h`, `src/mover.cpp`, `include/bhed/karte/kameraszene.h`,
  `src/karte/kameraszene.cpp`, `gui/selbsttest.cpp`, `gui/selbsttest_karte3bis5.inc` (Höhe des View-Menüs),
  `tools/testrunde.py`, `tools/gen_i18n.py`, `tools/i18n_sprache_es.py`, `tools/i18n_sprache_cs.py`, erzeugt
  `include/bhed/i18n.h`, `src/i18n.cpp`, `CMakeLists.txt`.
- **func_pendulum in der Mission-Vorschau:** `MoverSim` kennt jetzt func_pendulum, die Vorschau stellt es damit wie im Spiel
  (vorher stand es still). Prüfschritt im Teil `pendel` der Gruppe: die gebaute Testkarte in der Mission-Vorschau,
  `brushModelleImSpiel` gegen SP_func_pendulum (g_mover.cpp:2477-2511) – Modell *1, Länge 128, Periode 4353 ms, Roll bei 0, 1/4,
  1/2, 3/4 der Periode 0 / 40 / 0 / −40 Grad (Soll 0 / 40 / 0 / −40).
- **Selbsttest:** Gruppe `ke_tester1811` (`BHED_KARTE_NUR=tester1811`, tools/testrunde.py; Teile über
  `BHED_T1811=himmel,licht,fluessig,bewegung,pendel,wetter,md`, dazu nur auf Wunsch `tempo`); `BHED_T1811_OHNE=<teil>` nimmt
  einzelne Teile zurück, `BHED_SPIELBILD_ZEIT=<s>` hält die Zeit der Stufen fest (Fotos mit flackernden Shadern); `BHED_T1811_VORHER=1` stellt für den Rot-Lauf im selben Programm das
  Verhalten vor diesem Auftrag her (Himmelsstufen, Wolkenradius 4096, Himmelsseiten zur Leere, Flüssigkeiten, Wetterbild).

## 7. Changelog

## English

- Map editor, real-time light: a sky whose shader has image stages (cloud layers) looks as in the game. Each stage is drawn as a cloud layer over the sky box; before, such a sky came out far too dark and red, and with a sky portal the portal room was almost black.
- Map editor, real-time light: the sun now reaches the upper parts of tall buildings when the sky brushes carry the sky shader on all their sides. Before, a low sun left everything above the ground black.
- Map editor, real-time light: liquids and glass whose first shader stage is blended are closer to the game - the fixed colour and transparency of that stage, a lightmap stage that follows the image stages (for example textures/common/water2) and vertex colours now count. Such water was several times too bright.
- Map editor, real-time light: the weather of the open map (snow, rain and the other fx_ entities, under Movie Duels also the Weather file of the map) is shown straight from its entities, without building the map. Switch: View > Show weather, also in the right-click menu of the camera.
- Map editor, real-time light: entities that the game moves by itself move in the camera - func_bobbing, func_rotating with START_ON, func_pendulum and a func_train without targetname, with the formulas of the game. A selected entity stays at its place in the map, handles, sizes and snapping always use the map, and saving never writes a moved position. Switch: View > Show motion.
- Mission preview and "Built map as in the game": the cloud layers of a sky have the size they have in the game (they were tiled about 3.8 times too small), and weather particles use their image the way the game loads it, without mipmaps.
- Mission preview: a func_pendulum swings as in the game (it stood still before).

## Deutsch

- Karten-Editor, Echtzeit-Licht: Ein Himmel, dessen Shader Bildstufen hat (Wolkenschichten), sieht aus wie im Spiel. Jede Stufe wird als Wolkenschicht über der Himmelsbox gezeichnet; vorher kam ein solcher Himmel viel zu dunkel und rot heraus, und mit Himmelsportal war der Portalraum fast schwarz.
- Karten-Editor, Echtzeit-Licht: Die Sonne erreicht jetzt die oberen Teile hoher Bauten, wenn die Himmelspinsel den Himmelsshader auf allen Seiten tragen. Vorher blieb bei tiefer Sonne alles über dem Boden schwarz.
- Karten-Editor, Echtzeit-Licht: Flüssigkeiten und Gläser, deren erste Shader-Stufe mischt, sind näher am Spiel - die feste Farbe und Durchsichtigkeit dieser Stufe, eine Lightmap-Stufe hinter den Bildstufen (etwa textures/common/water2) und Eckfarben zählen jetzt. Solches Wasser war mehrfach zu hell.
- Karten-Editor, Echtzeit-Licht: Das Wetter der offenen Karte (Schnee, Regen und die übrigen fx_-Entities, unter Movie Duels auch die Weather-Datei der Karte) erscheint direkt aus ihren Entities, ohne die Karte zu bauen. Schalter: View > Show weather, auch im Rechtsklick-Menü der Kamera.
- Karten-Editor, Echtzeit-Licht: Entities, die das Spiel von selbst bewegt, bewegen sich in der Kamera - func_bobbing, func_rotating mit START_ON, func_pendulum und ein func_train ohne targetname, mit den Formeln des Spiels. Eine gewählte Entity bleibt an ihrem Platz in der Karte, Griffe, Maße und Fang rechnen immer mit der Karte, und Speichern schreibt nie eine bewegte Lage. Schalter: View > Show motion.
- Mission-Vorschau und "Gebaute Karte wie im Spiel": Die Wolkenschichten eines Himmels haben die Größe wie im Spiel (sie waren rund 3,8-mal zu klein gekachelt), und Wetterteilchen nehmen ihr Bild so, wie das Spiel es lädt, ohne Mipmaps.
- Mission-Vorschau: Ein func_pendulum pendelt wie im Spiel (vorher stand es still).

## 中文

- 地图编辑器, 实时光照: 着色器带有图像阶段 (云层) 的天空现在与游戏中一致。每个阶段都作为云层绘制在天空盒之上; 以前这样的天空过暗、偏红, 使用天空传送门时传送门房间几乎全黑。
- 地图编辑器, 实时光照: 当天空笔刷的所有面都使用天空着色器时, 阳光现在可以照到高大建筑的上部。以前太阳较低时, 地面以上的部分全是黑的。
- 地图编辑器, 实时光照: 第一个着色器阶段为混合的液体和玻璃更接近游戏 - 该阶段的固定颜色和透明度、位于图像阶段之后的光照贴图阶段 (例如 textures/common/water2) 以及顶点颜色现在都会生效。这类水面以前亮了好几倍。
- 地图编辑器, 实时光照: 已打开地图的天气 (雪、雨及其他 fx_ 实体, 在 Movie Duels 下还包括地图的 Weather 文件) 直接根据实体显示, 无需构建地图。开关: View > Show weather, 摄像机的右键菜单中也有。
- 地图编辑器, 实时光照: 游戏中会自行运动的实体在摄像机中运动 - func_bobbing、带 START_ON 的 func_rotating、func_pendulum 以及没有 targetname 的 func_train, 使用游戏的公式。被选中的实体停留在它在地图中的位置, 手柄、尺寸和吸附始终以地图为准, 保存时绝不会写入运动后的位置。开关: View > Show motion。
- 任务预览和"按游戏效果显示已构建的地图": 天空云层的大小与游戏一致 (以前平铺得小了约 3.8 倍), 天气粒子按游戏加载的方式使用图像, 不使用 mipmap。
- 任务预览: func_pendulum 现在像游戏中一样摆动 (以前静止不动)。

## 日本語

- マップエディター、リアルタイムライト: シェーダーに画像ステージ (雲の層) がある空が、ゲームと同じ見た目になりました。各ステージはスカイボックスの上に雲の層として描かれます。以前はこのような空が暗く赤くなりすぎ、スカイポータルがあるとポータルの部屋がほぼ真っ黒でした。
- マップエディター、リアルタイムライト: 空のブラシの全面にスカイシェーダーが貼られている場合でも、太陽の光が高い建物の上部に届くようになりました。以前は太陽が低いと、地面より上がすべて黒くなっていました。
- マップエディター、リアルタイムライト: 最初のシェーダーステージがブレンドである液体やガラスがゲームに近づきました。そのステージの固定色と透明度、画像ステージの後に続くライトマップステージ (例: textures/common/water2)、頂点カラーが反映されます。このような水は以前、数倍明るすぎました。
- マップエディター、リアルタイムライト: 開いているマップの天候 (雪、雨、その他の fx_ エンティティ、Movie Duels ではマップの Weather ファイルも) を、マップをビルドせずにエンティティから直接表示します。スイッチ: View > Show weather (カメラの右クリックメニューにもあります)。
- マップエディター、リアルタイムライト: ゲームがひとりでに動かすエンティティがカメラ内で動きます - func_bobbing、START_ON 付きの func_rotating、func_pendulum、targetname のない func_train を、ゲームと同じ式で動かします。選択中のエンティティはマップ上の位置に止まり、ハンドル、寸法、スナップは常にマップを基準にし、保存で動いた位置が書き込まれることはありません。スイッチ: View > Show motion。
- ミッションプレビューと「ビルドしたマップをゲームと同じに表示」: 空の雲の層がゲームと同じ大きさになりました (以前は約 3.8 倍細かくタイルされていました)。天候のパーティクルは、ゲームが読み込むのと同じくミップマップなしの画像を使います。
- ミッションプレビュー: func_pendulum がゲームと同じように揺れるようになりました (以前は止まったままでした)。

## Español

- Editor de mapas, luz en tiempo real: un cielo cuyo shader tiene etapas de imagen (capas de nubes) se ve como en el juego. Cada etapa se dibuja como una capa de nubes sobre la caja del cielo; antes un cielo así salía demasiado oscuro y rojo, y con un portal de cielo la sala del portal quedaba casi negra.
- Editor de mapas, luz en tiempo real: el sol llega ahora a las partes altas de los edificios cuando los pinceles del cielo llevan el shader del cielo en todas sus caras. Antes, con el sol bajo, todo lo que quedaba por encima del suelo era negro.
- Editor de mapas, luz en tiempo real: los líquidos y cristales cuya primera etapa del shader mezcla se acercan más al juego - ahora cuentan el color fijo y la transparencia de esa etapa, una etapa de lightmap que sigue a las etapas de imagen (por ejemplo textures/common/water2) y los colores de vértice. Esa agua era varias veces demasiado clara.
- Editor de mapas, luz en tiempo real: el clima del mapa abierto (nieve, lluvia y las demás entidades fx_, en Movie Duels también el archivo Weather del mapa) se muestra directamente desde sus entidades, sin compilar el mapa. Interruptor: View > Show weather, también en el menú contextual de la cámara.
- Editor de mapas, luz en tiempo real: las entidades que el juego mueve por sí solo se mueven en la cámara - func_bobbing, func_rotating con START_ON, func_pendulum y un func_train sin targetname, con las fórmulas del juego. Una entidad seleccionada se queda en su sitio en el mapa, los tiradores, las medidas y el ajuste usan siempre el mapa, y al guardar nunca se escribe una posición movida. Interruptor: View > Show motion.
- Vista previa de misión y "Mapa compilado como en el juego": las capas de nubes de un cielo tienen el tamaño que tienen en el juego (se repetían unas 3,8 veces más pequeñas), y las partículas del clima usan su imagen tal como la carga el juego, sin mipmaps.
- Vista previa de misión: un func_pendulum oscila como en el juego (antes se quedaba quieto).

## Čeština

- Editor map, světlo v reálném čase: obloha, jejíž shader má obrazové stupně (vrstvy mraků), vypadá jako ve hře. Každý stupeň se kreslí jako vrstva mraků nad skyboxem; dříve taková obloha vycházela příliš tmavá a červená a s portálem oblohy byla místnost portálu téměř černá.
- Editor map, světlo v reálném čase: slunce nyní dosáhne na horní části vysokých staveb, když štětce oblohy nesou shader oblohy na všech stranách. Dříve při nízkém slunci zůstalo vše nad zemí černé.
- Editor map, světlo v reálném čase: kapaliny a skla, jejichž první stupeň shaderu se míchá, jsou blíže hře - nyní se počítá pevná barva a průhlednost tohoto stupně, stupeň lightmapy za obrazovými stupni (například textures/common/water2) a barvy vrcholů. Taková voda byla několikrát příliš světlá.
- Editor map, světlo v reálném čase: počasí otevřené mapy (sníh, déšť a ostatní entity fx_, v Movie Duels také soubor Weather mapy) se zobrazuje přímo z jejích entit, bez sestavení mapy. Přepínač: View > Show weather, také v nabídce pravého tlačítka kamery.
- Editor map, světlo v reálném čase: entity, kterými hra hýbe sama, se v kameře pohybují - func_bobbing, func_rotating se START_ON, func_pendulum a func_train bez targetname, podle vzorců hry. Vybraná entita zůstává na svém místě v mapě, úchyty, rozměry a přichytávání počítají vždy s mapou a uložení nikdy nezapíše posunutou polohu. Přepínač: View > Show motion.
- Náhled mise a „Sestavená mapa jako ve hře“: vrstvy mraků na obloze mají velikost jako ve hře (byly dlaždicovány asi 3,8krát menší) a částice počasí používají svůj obrázek tak, jak ho načítá hra, bez mipmap.
- Náhled mise: func_pendulum se kývá jako ve hře (dříve stál na místě).
