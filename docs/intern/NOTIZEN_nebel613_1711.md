# Notizen NEBEL613 (17./18.11.): Nebel im Echtzeit-Licht des Karten-Editors

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_nebel613.md`. Herkunft: GESCHUETZHELL (Notizen `NOTIZEN_geschuetzhell_1711.md`,
Zeilen 93 und 170): `h_karte9d_nebel` frisch 3-6 % dunkler als das Handbuchbild vom 29./30.10., der Nebel scheint den Boden dichter
zu decken. Basis karte1 = f2703ac6f, Zweig `p_nebel613`, Worktree `Y:\p_dx12`. Werkzeuge, Laeufe, Fotos: `Y:\werkzeuge\nebel613`
(Uebergabe `UEBERGABE.md`).

## 1. Eingrenzen mit den Release-Paketen

Gruppe `hb:karte9d` (das Handbuchbild, `karte9dHandbuchSchritte`: Raum 1024 x 1024 x 512 mit Nebelpinsel z 0..128, fogParms
( 0.1 0.9 0.1 ) 256, Kamera -440 -440 300 / -30 45, Echtzeit-Licht), aufgenommen mit `tools/handbuch/bildlauf.py` aus den
entpackten Paketen (`BHED_UPDATE_API=127.0.0.1`) und karte1, Sprache en, Ausschnitt der Kamera 1364 x 786 (`pakete.sh`).

Messfelder im Ausschnitt (`messen.py`, Median R G B): Wand ueber dem Nebel 150,20-350,70; hintere Wand knapp unter der
Nebelgrenze 600,178-760,200; Boden im Nebel hinten 620,260-760,320 und vorn 620,620-760,700; linke Wand im Nebel vorn
40,520-90,640. Einen Boden ausserhalb des Nebels gibt es im Bild nicht (der Nebelpinsel fuellt den ganzen Raum ueber dem
Boden); dafuer steht die Wand ueber dem Nebel.

| Stand | API | Wand oben (ohne Nebel) | Nebelgrenze | Boden hinten | Boden vorn | Wand im Nebel |
|---|---|---|---|---|---|---|
| Handbuchbild en/de (29.10., 1f14bff9e) | D3D11 | 28 26 23 | 25 228 25 | 25 228 25 | 26 178 24 | 27 117 24 |
| Handbuchbild es (30.10., 092b19b9e) | D3D11 | 28 26 23 | 25 228 25 | 25 228 25 | 26 177 24 | 27 117 24 |
| rc611 | D3D11 | 14 13 11 | 25 229 25 | 25 229 25 | 22 174 22 | 19 109 18 |
| rc612 | D3D11 / D3D12 | 14 13 11 | 25 229 25 | 25 229 25 | 22 174 22 | 19 109 18 |
| rc613 | D3D11 / D3D12 | 14 13 11 | 25 229 25 | 25 229 25 | 22 174 22 | 19 109 18 |
| karte1 f2703ac6f | D3D11 / D3D12 | 14 13 11 | 25 229 25 | 25 229 25 | 22 174 22 | 19 109 18 |

Alle Pakete und beide APIs sind gleich. Die Wand ohne Nebel ist genau halb so hell wie im Handbuchbild; wo der Nebel deckt
(Boden hinten, Nebelgrenze), sind beide gleich. Am Boden vorn ist die Dichte in beiden Bildern dieselbe: aus R und G
22 = 4 + 25.5 d, 174 = 4 + 229.5 d bzw. 26/178 mit dem doppelten Boden darunter ergibt d = 0.71-0.74 in beiden. Der Nebel ist also
nicht dichter geworden - der Boden darunter ist halb so hell, darum wirkt er dichter (Bogen `s1_vier.png`, Werte `s1_messung.txt`).

## 2. Bisect

Eigener Worktree `Y:\p_nb_bisect` (losgeloest, Bauordner darin, nur Ziel behaved, `--parallel 2`, Leerlauf; `bisect_bau.sh`,
`bisect_lauf.sh`), danach wieder entfernt; die beiden Programme liegen in `exe_5a96` und `exe_8b51`. Kandidat aus der Wand
(genau Faktor 2): rc608 Teil 11 (8b51bde6c, 02.11.), laut Commit "lightmap and real-time light times gpu::kSpielLightmapFaktor (1)
instead of 2".

| Stand | Wand oben | Nebelgrenze | Boden hinten | Boden vorn | Wand im Nebel | Eindruck |
|---|---|---|---|---|---|---|
| 5a96aaa2e (rc608 Teil 10b) | 28 26 23 | 25 229 25 | 25 229 25 | 26 177 25 | 27 116 24 | wie das Handbuchbild |
| 8b51bde6c (rc608 Teil 11) | 14 13 11 | 25 229 25 | 25 229 25 | 22 174 22 | 19 109 18 | wie rc611 bis karte1 |

`git bisect start --term-new=dunkel --term-old=hell 41bde01b8 1f14bff9e`, `dunkel 8b51bde6c`, `hell 5a96aaa2e` -> "8b51bde6c is the
first 'dunkel' commit" (zwei Bauten, `bisect_log.txt`). Beide mit den heutigen Spieldaten und Einstellungen: der Unterschied liegt
im Programm.

## 3. Welches Bild stimmt: die Quelle

Das dunkle Bild ist richtig, das Programm ist seit rc608 Teil 11 richtig; das Handbuchbild stammt aus der Zeit davor.

- OpenJK `code/rd-vanilla/tr_init.cpp:1539` `r_overBrightBits` "0", `:1540` `r_mapOverBrightBits` "0"; Movie Duels (md9
  `code/rd-vanilla/tr_init.cpp:1727`) gleich. `tr_bsp.cpp:106-128` `R_ColorShiftLightingBytes`: `shift = max(0,
  r_mapOverBrightBits - tr.overbrightBits)` = 0 - die Lightmap geht so, wie q3map2 sie schreibt, mal der Textur ins Bild. Das
  Echtzeit-Licht rechnet das Licht, das q3map2 in die Lightmap schreiben wuerde; mal 2 hat im Spiel kein Gegenstueck.
- rc608 Teil 11 (`NOTIZEN_rc608.md:681-713`): der Faktor 2 stand als "wie r_mapOverBrightBits" im Zeichner des Editors; im Spiel
  gemessen (duel_jeditemple, Spielbild gegen das Spiel 32,0 25,8 13,9 / 32,1 25,8 13,9), seitdem `gpu::kSpielLightmapFaktor` 1
  (`include/bhed/gpushader.h`) fuer Lightmap und Echtzeit-Licht, dieselbe Zahl wie die Mission-Vorschau.

Ursache des Unterschieds ist also wie bei GESCHUETZHELL ein Bild, das nach einer Aenderung des Lichts nicht neu aufgenommen wurde.
Betroffen ist nur `h_karte9d_nebel` (6 Sprachen): alle anderen Handbuchbilder, deren letzter Commit vor 8b51bde6c liegt, zeigen
keine 3D-Ansicht des Karten-Editors (Liste `alt_vor_teil11_en.txt` und je Sprache; h_karteneditor_ebenen/_surface, k_makro,
k_sperren_aus: Dialoge und Skriptbaum, `k_alt4.png`; h_karte8b_*: Editorbild ohne Echtzeit-Licht, schon von GESCHUETZHELL
gegen die erneuerte en-Fassung geprueft).

## 4. Der Nebel selbst gegen OpenJK: zwei Abweichungen (Fund, vom Hauptchat in NEBEL613 genommen)

Die Dichte war vor und nach rc608 Teil 11 dieselbe - aber nicht die des Spiels. Quelle OpenJK `code/rd-vanilla` (MD9 gleich bis
auf die Schreibweise, md9 `tr_shade_calc.cpp:782`, `tr_image.cpp:1238-1295`, `tr_shade.cpp:1329`):
- `tr_shade_calc.cpp:818-893` `RB_CalcFogTexCoords`: s = Abstand entlang `viewParms.ori.axis[0]` mal `tcScale` + 1/512; t aus der
  Tiefe unter `fog->surface` - Auge draussen (`eyeT < 0`): t < 1 -> 1/32, sonst 1/32 + 30/32 t / (t - eyeT); Auge drinnen: t < 0 ->
  1/32, sonst 31/32. **Je Ecke** (`tess.xyz`), GL mischt die Koordinaten im Dreieck linear.
- `tr_image.cpp:1187-1199` `R_InitFogTable` (pow( i/255, 0.5 ), 256 Stufen), `:1210-1234` `R_FogFactor` (Index abgeschnitten),
  `:1243-1274` `R_CreateFogImage`: **256 x 32 Texel**, Alpha `(byte)(255 * R_FogFactor( (x+0.5)/256, (y+0.5)/32 ))`, ohne Mipmap
  `GL_LINEAR` (`:747-750`), `GL_CLAMP` -> `GL_CLAMP_TO_EDGE` (`:992-994`).
- `tr_shade.cpp:1333-1361` `RB_FogPass`: Farbe `fog->colorInt`, Mischung `GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA`; `:2150` nur mit
  `tess.fogNum` (= dsurface fogNum + 1, `tr_bsp.cpp:382`).
- `tr_bsp.cpp:1102-1119` `R_LoadFogs`: `tcScale = 1 / (max(1, depthForOpaque) * 8)`, `surface` = -Normale, `-dist` der sichtbaren Seite.

Das Echtzeit-Licht (Stufe 9d, 29.10.) rechnete:
- **(a)** ohne tr.fogImage: `sqrt(min(8 s', 1))` analytisch - nahe am Auge und an der Nebelgrenze ist die Wurzel steil, das Bild
  liest dort Texel 0 und 1 (0 und 42 von 255) linear gemischt. Derselbe Fehler, den rc608 Teil 7 in der Mission-Vorschau behoben hat
  (`NOTIZEN_rc608.md:541`, `gpushader.cpp` nebelTexel). Zu dicht um bis zu 12 Alpha-Stufen (`spielnebel.py`).
- **(b)** t je Bildpunkt statt je Ecke. Bei Auge draussen ist t in der Tiefe nicht linear; das Spiel mischt die Werte der Ecken.
  An Waenden im Nebel war der Nebel im Programm dichter, im Bild h_karte9d_nebel bis gut 20 Stufen Gruen (`wandprobe.py`).

Die Mission-Vorschau rechnet s und t schon je Ecke (`src/gpushader.cpp` `nebelVertexShaderHlsl`, `nebelST` im Vertexshader, aus den
Ecken der .bsp) und liest tr.fogImage (`nebelBildHlsl`) - dort ist fuer (a) und (b) nichts zu tun.

### Behebung
- `gpu::nebelBildHlsl()` (`src/gpushader.cpp`): nebelTexel und nebelBild - ein Text fuer die Vorschau und das Echtzeit-Licht
  (`gui/karte_gpu_win32.cpp` kShader4, zur Laufzeit davor gesetzt; DXR: `tools/dxr/dxr_quelle.cpp`).
- `vs4` rechnet s, t je Ecke fuer den Nebel der Ecke (`nebelFuer`, Abstand 1); `ps4`/`ps4Nebel` nehmen das gemischte st, wenn alle
  drei Ecken im selben Nebel liegen (die Nummer streut nicht), sonst st am Bildpunkt (Patches, Modelle, die aus dem Nebel ragen).
- Damit die Ecken wie im Spiel liegen, teilt `kameraSzeneBauen` (Echtzeit-Licht an, Karte mit Nebelpinseln) die Pinselflaechen wie
  q3map2 `FogDrawSurfaces`/`ChopFaceSurfaceByBrush` - derselbe Kern wie die Marken-Welt (`metaflaechen.inc`
  `nebelWicklungTeilen`, oeffentlich als `karte::NebelTeiler`, `spielkollision.h`): Ebenentabelle wie FindFloatPlane,
  "coplanar outfacing (don't fog)", "coplanar infacing (keep inside)", ClipWindingEpsilonStrict mit ON_EPSILON. Die Stuecke im
  Nebel werden wie q3map2 -meta in Dreiecke geteilt (`NebelTeiler::streifen` = portierte StripFaceSurface, FanFaceSurface als
  Rueckfall). Der Umriss bleibt die ganze Flaeche.
- Die Seiten des Nebelpinsels: q3map2 legt zu jeder sichtbaren Seite eine umgedrehte an (`surface.cpp:1421-1430`, "make a back side
  for fog"); nur sie liegt im Nebel (fogNum), die Seite nach aussen hat keinen Nebel und keine Stufe (OpenJK `tr_shader.cpp:3266-3268`
  "fogonly shaders": SS_FOG) - das Spiel zeichnet sie nicht. Seiten ohne sichtbaren Teil legt q3map2 gar nicht an. Der Editor zeichnete
  die Aussenseiten (mit tr.fogImage gaebe das bei t = 1/32 einen Hauch) und auch verdeckte Seiten. Jetzt: nur die Innenseiten
  (umgekehrter Umlauf, `app_karte_cam.cpp`), verdeckte Seiten ohne Dreiecke (`EchtNebel::verdeckt`, Pruefung wie EmitFogs).
  Geprueft an `rampe.bsp` aus bhed_q3map2: vom Nebelpinsel gibt es nur die Oberseite, aussen fogNum -1, innen fogNum 0.
- Ohne Nebel: dieselben Dreiecke (kein NebelTeiler), dasselbe Bild und dieselbe Bildzeit - s und t je Ecke stehen nur in einer
  zweiten Fassung der Shader (`NEBEL_ECKE`: vs4, ps4, ps4Nebel; D3DCompile und dxc fuer DXR, `CMakeLists.txt`), die nur gilt, wenn die
  Karte Nebel hat (`kartegpu::nebelJeEcke`). Mit einer Fassung fuer alles kostete das zusaetzliche Interpolat ohne Nebel 1 bis 2 %
  GPU-Zeit (Abschnitt 10).
- Nebenbei: `nebelListe` fragt die Shader-Skripte jetzt vor `weltAktualisieren` (die Geometrie der Kamera braucht die Nebel vor dem
  Bild); dafuer leert `shaderSpeicherPruefen` die Zwischenspeicher zuerst - sonst lag nach "Shader speichern" ein Bild lang der alte
  Nebel (Selbsttest 9d/4 war im ersten Bau rot).

## 5. Schraege Flaechen und die Grenze der Echtzeit-Ansicht

Gemessen statt geschaetzt: die Rampe der Selbsttests (in x und y geneigt, Ecken 8 38 98 68 unter der Nebelflaeche z 128) mit
bhed_q3map2 -meta gebaut (`bsp/rampe.map`, `bsp/rampe.bsp`, `bspfog.py`): q3map2 teilt das Viereck an der Diagonale 8-98
(StripFaceSurface beginnt an der Ecke mit dem kleinsten x, dann y), der Faecher des Editors an 38-68. Unterschied auf der Rampe
(`diagonale.py`): hoechstens 4,2 Stufen Rot, im Mittel 1,5 (je Bildpunkt waeren es 5,3). Seit `NebelTeiler::streifen` 0,0 bis 0,2.

Das Spielbild ("Built map as in the game") taugt fuer den Vergleich nicht: es zeichnet die Aussenseite des Nebelpinsels als
Gitterbild (Offen fuer NEBEL2, A). Darum misst der Selbsttest gegen die Dreiecke aus rampe.bsp.

**Bekannte Grenze** (bewusst nicht gebaut, Hauptchat): die Echtzeit-Ansicht nimmt die Wicklung der Editorflaeche. q3map2 nimmt die
sichtbare Huelle (ClipSidesIntoTree, ohne verdeckte Teile) und fuegt an T-Kreuzungen Ecken ein (FixTJunctions). Neue Ecken an Kanten,
deren Tiefe sich aendert, bekommen im Spiel ihr genaues t. Gemessen mit `bsp/tkreuz.map` (ein Block 64 x 64 x 64 in der Ecke vor der
Wand im Nebel): q3map2 schneidet die Wand an der Ecke (-512 -512 64) ab; Unterschied bis 18,7 Stufen Rot genau an dieser Ecke, im
Mittel 2,95 ueber die Wand (`huelle.py`). Das gilt ebenso fuer Ecken aus FixTJunctions. Die gebaute Karte (Schnell-Backen, Bau) hat
diese Ecken und ist darin exakt (bis auf Fund A, Offen fuer NEBEL2); waagrechte Flaechen und senkrechte Flaechen ohne solche Ecken
unter achsparallelem Nebel sind es auch in der Echtzeit-Ansicht.

## 6. Rot/Gruen

Selbsttest `BHED_KARTE_NUR=nebel613` (neu: nur der Nebel der Stufe 9d; die Schritte stehen auch im vollen Lauf stufe9d), Laeufe
`laeufe/<name>_d1|d0_modus_karteneditor_en` (`rotgruen.sh`), Sollwerte aus `karte::echtNebelSt`/`echtNebelBild` (C++-Abschrift von
RB_CalcFogTexCoords, R_InitFogTable, R_FogFactor, R_CreateFogImage mit GL_LINEAR) bzw. aus den Dreiecken von rampe.bsp, nicht aus
einem Bild. Abweichung = groesste Abweichung je Kanal in Stufen (0..255), Toleranz 2.

| Pruefung | Bau | D3D12 | D3D11 |
|---|---|---|---|
| (a) Nebelbild: Auge im Nebel (Tiefe 4096), 48 vor der Wand - Alpha 0,0618 statt der Wurzel 0,1083 | r3 (vorher) | **rot** 10,05 | **rot** 10,05 |
| | a1 (tr.fogImage) | gruen 0,09 | gruen 0,09 |
| (b) Wand im Nebel, Auge draussen: t je Ecke (z 0 und 128) - Alpha 0,647 statt je Bildpunkt 0,788 | r3 | **rot** 31,3 | **rot** 31,3 |
| | a1 | **rot** 32,8 | **rot** 32,8 |
| | c1 (t je Ecke, Stuecke geteilt) | gruen 0,08 | gruen 0,08 |
| Boden von oben (alter Schritt, Toleranz 12) | b2 (Aussenseiten umgedreht, verdeckte noch da) | **rot** 43,5 | **rot** 43,5 |
| | c1 | 0,02 | 0,02 |
| Rampe, schraeg (Mitte und je zwei Punkte auf beiden Diagonalen, Boden davor), gegen die Dreiecke der .bsp | b3 (Faecher des Editors) | **rot** Mitte 4,1 (Lauf gc, gleicher Punkt) | wie D3D12 |
| | c1 (StripFaceSurface) | gruen hoechstens 0,20 | gruen hoechstens 0,20 |
| 9d/4 Shader live (gruen - rot - blau) | r3 (nebelListe vor den Skripten) | **rot** | **rot** |
| | ab a1 (shaderSpeicherPruefen) | gruen | gruen |
| alle Schritte oben | e1 (Endstand: zwei Fassungen der Shader) | gruen, dieselben Werte wie c1 | gruen, dieselben Werte wie c1 |

DXR: die DXIL-Fassung von vs4/ps4/ps4Nebel ist in jedem Bau neu entstanden (dxc g_karte_dxr_*), dieselben Texte.

ctest: `karte_echtlicht` (Sollwerte von Hand aus den Texeln: Zeile 31 von tr.fogImage 0 42 61 76 88 ... 246 250 255, Boden aus
300 179,6/255 statt der Wurzel 0,70711, nahe am Auge 15,75/255 statt 0,1083), `kartekamera` (die Innenseite der Wand an z 128
geteilt, st der neuen Ecken auf der Abbildung, Umriss unveraendert; Rampe im Nebel an der Diagonale 8-98 wie rampe.bsp, ohne Nebel
der Faecher 38-68 wie bisher). Beide gruen.

## 7. Handbuchbilder

h_karte9d_nebel in sechs Sprachen neu (`bilder6.sh`, Bau c2, Direct3D 12, Laeufe `n6_hb_karte9d_*`, Ziel `hb\n6`), angesehen
(`n6_bogen.png`, `n6_alt_neu.png`): Oberflaeche je Sprache, kein Laufpfad, Wand ueber dem Nebel halb so hell wie im alten Bild, die
Waende im Nebel mit t je Ecke (der Nebel steigt an den Waenden von unten weicher auf). Der Bildtext ("ein Nebel-Brush ueber dem
Boden ... der Boden bekommt die Nebelfarbe des Spiels") passt unveraendert. h_karte9d_shader aus demselben Lauf ist gleich (en
bitgleich, ja Mittel 0,2 - WebP), bleibt.

Weitere Bilder mit Nebel im Echtzeit-Licht des Karten-Editors gibt es nicht (Stufe 9d ist die einzige Gruppe mit Nebelpinsel im
Echtzeit-Licht; die anderen Bilder des Karten-Editors, die vor 8b51bde6c entstanden, zeigen keine 3D-Ansicht, Abschnitt 3).

## 8. Lichtpruefung (Nebenpunkt)

`tools/handbuch/bildlicht.txt` (ctest `handbuch_bildlicht`) kennt jetzt neben geschuetz_feuer h_zl_aufnahme, h_zl_untertitel,
h_zl_detail, h_zl_erklaerung und h_karte9d_nebel - je 2 bis 4 Felder, gewaehlt mit `felder.py` dort, wo alle sechs Sprachen
hoechstens um 1 auseinanderliegen (h_zl_aufnahme/_untertitel: die 3D-Ansicht ist je Sprache 1079 bis 1173 breit; h_zl_detail/
_erklaerung: im Filmstreifen; h_karte9d_nebel: Wand oben, Boden vorn, linke Wand im Nebel - nicht die Nebelgrenze, die wandert je
Sprache um bis zu 28).
- Selbsttest: `geschuetze_probe::lichtWieHandbuch` verschiebt die Felder um die Ecke aus `<bild>.rect` (die Handbuchbilder sind
  Ausschnitte) und gilt nach diesen Fotos (Gruppen hb:zeitleiste1 und hb:karte9d); mit BHED_FOTO_NUR ohne dieses Bild:
  uebersprungen statt rot. Nicht nach h_zl_aufnahme: das Foto entsteht waehrend einer Aufnahme (die Figur geht), die 3D-Ansicht
  weicht von Lauf zu Lauf um bis zu 7 ab (`zl1_d1`: boden 13 11 10, `zl1_d0`: 19 16 14 gegen 11 9 7 im Handbuchbild). Dort prueft nur
  der ctest das Handbuchbild; seine Felder liegen, wo das Handbuchbild und ein frischer Lauf hoechstens um 1 auseinanderliegen
  (`felder2.py`).
- Rot mit den alten Bildern (`rot_bildlicht.sh`, eigener Baum mit `git show <stand>:handbuch/bilder/...`): h_zl_* aus 354e89216^
  66 Abweichungen in 24 Bildern (`rot_bildlicht_zl.txt`, z. B. "en/h_zl_untertitel: oben 111 96 83 statt 19 15 12"; h_zl_detail und
  _erklaerung waren damals 2200 breit, dort traegt auch die Lage bei); h_karte9d_nebel aus f2703ac6f 24 Abweichungen in 6 Bildern
  (`rot_bildlicht_nebel.txt`, "en/h_karte9d_nebel: wand 28 26 23 statt 14 13 11", "wandnebel 27 110 25 statt 18 85 16").
- Gruen: ctest-Skript 36 Bilder, 0 Abweichungen; Selbsttest hb:karte9d en unter D3D12 und D3D11 (`k1_d1`, `k1_d0`): je Feld
  hoechstens 1 daneben (wandnebel 18 85 17, Soll 18 85 16); hb:zeitleiste1 en unter D3D12 und D3D11 (`zl1_d1`, `zl1_d0`): h_zl_detail,
  _erklaerung, _untertitel je Feld hoechstens 2 daneben (Toleranz 3).

## Offen fuer NEBEL2 (vom Hauptchat als naechster Auftrag vorgesehen)

### A: Aussenseite eines Nebelpinsels im Spielbild als Gitterbild
- Gemessen: Schnell-Backen der Rampenkarte mit Nebelpinsel textures/fogs/bespin, "Built map as in the game": ueber dem ganzen Raum
  liegt in z 128 ein weisses Gitter, Rampe und Nebel sind nicht zu sehen (`laeufe/ga_d1_modus_karteneditor_en/fotos/
  karteneditor_s9d_rampe_gebaut.bmp`, `ga_rampe.png`). bhed_q3map2 meldet "Couldn't find image for shader textures/fogs/bespin".
- In rampe.bsp: Flaeche 0 textures/fogs/bespin fogNum -1 (Seite nach aussen), Flaeche 1 fogNum 0 (die umgedrehte Seite,
  q3map2 `surface.cpp:1421-1430`).
- Spiel (OpenJK): `tr_shader.cpp:3266-3268` ein Shader ohne Stufe ("fogonly") bekommt SS_FOG und keine Stufe, `:2812-2814` fogPass
  FP_EQUAL bzw. FP_LE; `tr_shade.cpp:2150` RB_FogPass nur mit tess.fogNum; `tr_bsp.cpp:382` fogIndex = fogNum + 1 - die Aussenseite
  (fogNum -1) zeichnet nichts, die Innenseite nur den Nebel.
- Bei uns: das Spielbild laedt die Bilder mit `loadMapTexturesFuer` (`gui/app_karte_spielbild.cpp:256`, `gui/app_ablage.inc:3684`),
  derselbe Lader wie die Mission-Vorschau - ein Skript ohne Stufe wird dort offenbar wie ein fehlendes Bild behandelt (Ersatzbild).
  Vermutlich ebenso in der Mission-Vorschau (nicht geprueft).
- Handbuchbilder, vermutlich betroffen (Nebelpinsel sichtbar): die Karten der Bildlaeufe haben fast keine Nebelpinsel
  (md_am_sith, academy1, duel_jeditemple, mp/duel1, mp/duel8: keine, `bspnebel_suche.py`); taspir1 (Grundlage von taspir_tut der
  Tutorial-Bilder t1_* bis t4_*) hat einen Lava-Nebelpinsel (textures/fogs/lava) - in den angesehenen Bildern t1_1, t1_3,
  t1_ergebnis, t2_2, t2_5, t3_5, t4_2, t4_3 ist kein Gitter zu sehen (`tut_bilder.png`).

### B: Globaler Nebel unter OpenJK SP mit r_drawfog 2 (GL_EXP2)
- OpenJK SP: `tr_init.cpp:1603-1607` r_drawfog Vorgabe "2" (JK2_MODE "1"); `tr_shade.cpp:1798` logtestExp2 = sqrt(-ln(1/255)),
  `:1809-1857` der globale Nebel (und der "special fog") als Hardware-Nebel GL_EXP2 mit Dichte logtestExp2 / depthForOpaque auf alle
  Stufen, `:2150` dafuer kein RB_FogPass. Movie Duels (md9 `tr_init.cpp:1796`): r_drawfog "1" (CVAR_ARCHIVE) - RB_FogPass wie bisher.
- Bei uns: Vorschau und Spielbild zeichnen den globalen Nebel immer wie r_drawfog 1 (`src/gpushader.cpp` "Nebel (r_drawfog 1)",
  `gui/gpumap.h:576`, `gui/app_internal.h:777`, Hinweis MapFogHint in `src/i18n.cpp`), das Echtzeit-Licht des Editors ebenso
  (`nebelDichte` mit t = 31/32 fuer den globalen Nebel).
- Gerechnet (OpenJK-Formeln, Tiefe 4000, Auge im globalen Nebel): Abstand 200 RB_FogPass-Alpha 0,209 gegen EXP2 0,014; 500: 0,345
  gegen 0,083; 1000: 0,492 gegen 0,293; 2000: 0,700 gegen 0,750. Unter OpenJK-Regeln ist der nahe globale Nebel also viel duenner.
- Karten der Handbuchlaeufe mit globalem Nebel: taspir1 (textures/fogs/taspir1_fog, 0.8 0.7 0.4, 4096) - die Tutorial-Bilder mit
  der 3D-Ansicht von taspir_tut (t1_1, t1_3, t1_ergebnis, t2_2, t2_5, t3_5, t4_2, t4_3 und die uebrigen t*-Bilder mit Vorschau),
  betroffen nur, wenn sie unter OpenJK-Regeln entstehen (mit Movie Duels: r_drawfog 1, kein Unterschied). Weitere Karten mit
  globalem Nebel in den Selbsttests: hoth2, t2_trip, duel_kamino (keine Handbuchbilder).

## Offen

- Echtzeit-Licht: sichtbare Huelle und T-Kreuzungen (Abschnitt 5), Ecken mit genauem t fehlen - gemessen bis 18,7 Stufen an der Ecke.
- Durchscheinende Flaechen im Nebel: das Spiel mischt sie nicht mit RB_FogPass (fogPass nur bis SS_SEE_THROUGH), sondern stellt die
  Farben ihrer Stufen nach (adjustColorsForFog, RB_CalcModulate*ByFog); der Editor mischt sie wie deckende. Nicht geprueft, nicht
  geaendert.
- q3map_noFog: der Editor teilt solche Flaechen nicht, mischt sie aber weiter nach dem Ort (im Spiel: kein Nebel). Selten.
- Patches und Modelle, die aus dem Nebel ragen: st je Bildpunkt (q3map2 teilt Patches nur an Ober- und Unterseite des Nebels,
  Dreiecksflaechen gar nicht - "fixme: split triangle surfaces").

## 9. Gegenprobe, Lints, ctest

`tools/test_betroffen.py f2703ac6f`: ALLES (gpushader.h/.cpp), karteneditor, vorschau (selbsttest_geschuetze.inc), handbuch. Gegenprobe
mit `tools/testrunde.py` (Pool 1, zwei Runden nebeneinander, Leerlauf; `gegenprobe.sh`), Bau c2:
- A, Direct3D 12: ke_karte 346/0 (mit stufe9d und den neuen Nebelschritten), ke_licht 154/0, editorportal 21/0, teil13 3/0 (Decal-Welt
  mit FogDrawSurfaces), geschuetzbild 3/0, handbuch 9/0 (2 uebersprungen, Daten fehlen), teil11 4/1, zeitleiste1 101/1.
- C, Direct3D 11: ke_karte 330/0, ke_licht 153/0, editorportal 20/0, teil13 2/0, geschuetzbild 2/0, teil11 3/1.
- teil11 "Zeichner des Editors - Lightmap mal 1" war nur in der Runde rot (Boden 52,1 52,1 52,1 bzw. 41,2 38,8 37,8: das Bild kam,
  bevor die Bilder geladen waren - die Probe wartet nach dem Umschalten nur 1 s). Allein wiederholt: D3D11 und D3D12 gruen, Boden
  26,8 20,6 8,7 wie in den rc608-Notizen; rc613 (Paket) ebenso gruen. Ohne Echtzeit-Licht laeuft dort nichts von diesem Paket.
- zeitleiste1 "academy1_intro - Filmdurchgang ohne laengere Bilder" (die Zeitpruefung, die GESCHUETZHELL und OFFEN613 ab und zu rot
  sahen): in der Runde und neben einem Bildlauf rot, allein wiederholt 102/0.
- Bildlaeufe als Gegenprobe der Bildgruppen: hb:karte9d in sechs Sprachen (D3D12) und en (D3D11), hb:zeitleiste1 en (beide APIs).
- Nach dem Umbau auf zwei Fassungen der Shader (Bau e1) wiederholt: ke_karte D3D12 346/0 (mit DXR), D3D11 330/0, ke_licht D3D11
  153/0, nebel613 beide APIs gruen mit denselben Werten, hb:karte9d en D3D12 6/0 (h_karte9d_nebel bytegleich mit dem Handbuchbild).

Lints (`lints.py`, `lints.txt`): wie GESCHUETZHELL - efxflags, fremdprogramm, portability, pruefcodes schon vorher rot, keine neue
Zeile; portability 96 statt 97 (tests/kartekamera.cpp hat jetzt `<algorithm>`). `gen_handbuch.py --pruefen` ok.

ctest -j32 mit Waechter (`ctest_waechter.py`, Bau aller Ziele, 0 Warnungen): erster Lauf 287/288 - `gpushader` suchte den alten Text
des Nebel-Pixel-Shaders (`ein.st * float2(256.0, 32.0)`, jetzt in `nebelBildHlsl`); der Test prueft jetzt nebelBildHlsl und dass der
Nebel-Pixel-Shader es enthaelt und liest (`ctest_j32_lauf1.log`). Zweiter Lauf: **288/288 in 149 s**, kein Haenger (`ctest_j32.log`).

## 10. Tempo ohne Nebel

Selbsttest `leistung` mit `BHED_LEISTUNG_NUR=e` (Karten-Editor, Echtzeit-Licht ruhend und drehend, 240 Bilder), Karte
md_rev_TarisUpper2_converted.map (ohne Nebel), BHED_D3D_DEBUG=0, Direct3D 12, allein, Basis = karte1 f2703ac6f (eigener Worktree
`Y:\p_nb_basis`, danach entfernt), `zeit.sh`. GPU-Mittel in ms:

| Lauf | Bau | ruhend | dreht |
|---|---|---|---|
| z1 | Basis / eine Fassung der Shader (c2) | 21,971 / 22,164 (+0,9 %) | 11,944 / 11,919 |
| z2 | Basis / eine Fassung (c2) | 22,005 / 22,315 (+1,4 %) | 11,803 / 12,075 (+2,3 %) |
| z3 | Basis / zwei Fassungen (e1, NEBEL_ECKE nur mit Nebel) | 22,288 / 22,298 (+0,04 %) | 12,182 / 11,924 |

Mit einer Fassung fuer alles kostete das Interpolat nebelSt ohne Nebel 1 bis 2 %; mit zwei Fassungen gleich (Unterschied im
Rauschen). Die vier Fotos des Laufs (Editor, Echtzeit-Licht, Vorlage, Vorlage im Spielbild) sind in z3 bytegleich mit der Basis.
h_karte9d_nebel (mit Nebel, Fassung NEBEL_ECKE) ist mit e1 bytegleich mit dem Bild aus c2 (`k2_d1`).

## Changelog

## English

- Map editor: the fog in the real-time light now looks as in the game. Its density comes from the game's fog image, and it is worked out at the corners of the surfaces like the game does (surfaces are split at fog brushes the way q3map2 splits them). Only the inner side of a fog brush draws fog. Before, walls inside fog and fog close to the camera were too dense.
- Guide: the picture of the fog brush shows the editor's light of today.

## Deutsch

- Karten-Editor: Der Nebel im Echtzeit-Licht sieht jetzt aus wie im Spiel. Seine Dichte kommt aus dem Nebelbild des Spiels und wird wie im Spiel an den Ecken der Flächen gerechnet (die Flächen werden an Nebel-Brushes geteilt wie von q3map2). Nur die Innenseite eines Nebel-Brushes zeichnet Nebel. Vorher waren Wände im Nebel und Nebel nahe an der Kamera zu dicht.
- Handbuch: Das Bild des Nebel-Brushes zeigt das heutige Licht des Editors.

## 中文

- 地图编辑器:实时光照中的雾现在与游戏中一样。雾的浓度取自游戏的雾图像,并像游戏一样在表面的顶点计算(表面像 q3map2 一样在雾画刷处被切分)。只有雾画刷的内侧绘制雾。此前雾中的墙壁和靠近摄像机的雾过浓。
- 手册:雾画刷的图片显示编辑器当前的光照。

## 日本語

- マップエディター: リアルタイムライトのフォグがゲームと同じ見た目になりました。濃さはゲームのフォグ画像から取り、ゲームと同じく面の頂点で計算します (面は q3map2 と同じようにフォグブラシで分割されます)。フォグを描くのはフォグブラシの内側だけです。以前はフォグの中の壁とカメラに近いフォグが濃すぎました。
- ガイド: フォグブラシの画像がエディターの現在の光を示します。

## Español

- Editor de mapas: la niebla de la luz en tiempo real ahora se ve como en el juego. Su densidad sale de la imagen de niebla del juego y se calcula en los vértices de las superficies como en el juego (las superficies se dividen en los brushes de niebla como lo hace q3map2). Solo la cara interior de un brush de niebla dibuja niebla. Antes, las paredes dentro de la niebla y la niebla cercana a la cámara eran demasiado densas.
- Guía: la imagen del brush de niebla muestra la luz actual del editor.

## Čeština

- Editor map: mlha ve světle v reálném čase teď vypadá jako ve hře. Její hustota pochází z obrázku mlhy hry a počítá se jako ve hře ve vrcholech ploch (plochy se dělí na mlhových brushích jako v q3map2). Mlhu kreslí jen vnitřní strana mlhového brushe. Dříve byly stěny v mlze a mlha blízko kamery příliš husté.
- Příručka: obrázek mlhového brushe ukazuje dnešní světlo editoru.
