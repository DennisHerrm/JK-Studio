# Notizen NEBEL2 (18.11.): Nebel in allen spielnahen Ansichten wie im Spiel

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_nebel2.md`. Herkunft: NEBEL613 (`NOTIZEN_nebel613_1711.md`, "Offen fuer NEBEL2" und
"Offen"). Basis karte1 = 80db6a1e5, Zweig `p_nebel2`, Worktree `Y:\p_dx12`. Werkzeuge, Laeufe, Fotos: `Y:\werkzeuge\nebel2`
(Uebergabe `UEBERGABE.md`).

Quellen: OpenJK `code/rd-vanilla` (Jedi Academy SP, Lesekopie `<altesSP>\m3\ojq\src`), Movie Duels Update 9
(`Y:\werkzeuge\sp_654alt\md9`, Stand cb841d7, SP `code/` und MP `codemp/`). Zeilen unten ohne Pfad: OpenJK `code/rd-vanilla`.

## 1. Punkt B, zuerst: welcher r_drawfog gilt

| Spiel | Quelle | Vorgabe |
|---|---|---|
| Jedi Academy SP (OpenJK, wie das Original) | `tr_init.cpp:1603-1607`: `#ifdef JK2_MODE` "1" `#else` "2" (CVAR_CHEAT) | **2** |
| Jedi Outcast (OpenJK, Ziel mit JK2_MODE) | dieselbe Stelle; `code/CMakeLists.txt:451` setzt JK2_MODE nur fuer das JK2-Ziel | **1** (ohne GL-Nebel: der Block in RB_IterateStagesGeneric steht unter `#ifndef JK2_MODE`) |
| Jedi Academy MP (OpenJK) | `codemp/rd-vanilla/tr_init.cpp:1645` | 2 |
| Movie Duels 9 SP | md9 `code/rd-vanilla/tr_init.cpp:1796` (CVAR_ARCHIVE) | **1** |
| Movie Duels 9 MP | md9 `codemp/rd-vanilla/tr_init.cpp:1743` | 3 (MD-MP ist nicht Teil des Programms) |

Der Widerspruch: `tools/gen_menue_cvarvorgaben.py` las beide Zweige des Praeprozessors und nahm den ersten Treffer - bei
`#ifdef JK2_MODE ... #else ...` den Wert von Jedi Outcast. Behoben im Erzeuger (`ohne_tote_zweige`: Zweige wie im gebauten
Windows-Client: JK2_MODE, MACOS_X/__APPLE__, DEDICATED, _DEBUG, G2_PERFORMANCE_ANALYSIS nicht gesetzt, _WIN32 gesetzt; Unbekanntes
wie bisher beide Zweige), `.inc` neu erzeugt mit denselben Quellen wie bisher (OpenJK `<altesSP>\m3\ojq\src`, Movie Duels
`<altesSP>\mdgit` - mit md9 aenderten sich viele MD-Werte, das ist ein eigenes Thema). Geaendert:

- kEngineJa: r_drawfog 1 -> **2**, name "Kyle" -> "Jaden", sex "male" -> "f", snaps (nur JK2) und com_g2report weg.
- kVorgabenJa: cg_hudfiles "ui/jk2hud.txt" -> "ui/jahud.txt" (`code/ui/ui_main.cpp:445-449`).
- kEngineMp und kVorgabenMp: m_filter 1 -> 0 (der Wert "1" steht unter MACOS_X, `codemp/client/cl_main.cpp:2806-2811`);
  dedicated (nur im DEDICATED-Bau, der Client legt `_dedicated` an, `codemp/qcommon/common.cpp:1222-1234`), com_ansicolor,
  com_g2report, r_noprecachegla weg.
- kEngineMd: com_g2report weg.

Benutzt werden die Tabellen nur von der Menue-Vorschau (`src/menue/vorschau.cpp`). Sichtbar? Geprueft an den Menues der Spieldaten
(alle ui/*.menu der pk3 von base und MD nach den geaenderten Namen durchsucht):
- Jedi Academy SP: name, sex, cg_hudfiles, snaps, com_g2report und r_drawfog nennt kein Menue von base. Das HUD waehlt die Vorschau
  ohnehin selbst (`src/vorwelt.cpp:366-367`: ui/jahud.txt bzw. ui/jk2hud.txt fuer Jedi Outcast), nicht ueber die Tabelle.
- Jedi Academy MP: m_filter steht in ui/jamp/controls.menu und ui/jamp/ingame_controls.menu (Maus glaetten) - dort zeigt die Vorschau
  jetzt "Nein" wie der Windows-Client von OpenJK. Kein Handbuchbild und kein Selbsttest zeigt diese Menues. dedicated nennt kein
  Menue (create server nimmt ui_dedicated), com_ansicolor, com_g2report, r_noprecachegla auch nicht.
- Movie Duels: nur com_g2report, von keinem Menue genannt (r_drawfog in den MD-Menues bleibt 1).
- Die Vorschau-Cvars des Menue-Editors (menue_leiste_cvars) sind nur ein Foto des Selbsttests, kein Handbuchbild.
Ergebnis: in Menue-Vorschau und Handbuchbildern aendert sich nichts Sichtbares.

## 2. Punkt A: ein Skript ohne Stufe

Regel aus der Quelle (gilt fuer jedes Skript, nicht nur fuer Nebel):
- R_FindShader (`tr_shader.cpp:3433-3510`) sucht zuerst das Skript (FindShaderInShaderText). Gibt es eines und ParseShader gelingt,
  macht FinishShader daraus den Shader - auch ohne Stufe: `stage == 0` -> `shader.sort = SS_FOG` ("fogonly shaders don't have any
  normal passes", `:3265-3270`, MD9 `:3224-3227`). RB_IterateStagesGeneric zeichnet keine Stufe; GeneratePermanentShader gibt ihm
  fogPass FP_LE nur mit CONTENTS_FOG (`:2811-2815`, SS_FOG liegt hinter SS_SEE_THROUGH), sonst FP_NONE - er zeichnet gar nichts.
- Ein Skript nur mit `map $lightmap` zeichnet die Lightmap (ParseStage bindet tr.lightmaps, ohne Lightmap tr.whiteImage; rgbGen ohne
  Angabe CGEN_IDENTITY, `:1749-1756`).
- tr.defaultShader (das Kastenbild, R_CreateDefaultImage) gilt nur ohne Skript und ohne Bild (`:3500-3509`) oder bei einem Fehler
  im Skript (ParseShader scheitert, z. B. ein Stufenbild fehlt) - ShaderForShaderNum gibt dann tr.defaultShader (`tr_bsp.cpp:352`).
- Ausnahme Himmel: skyParms ohne Stufe zeichnet die Himmelsbox (RB_StageIteratorSky), war schon richtig.

Ursache bei uns: `parseShaderScript` (src/shaderscript.cpp) legt nur Skripte mit Bild, Himmel, videoMap oder $whiteimage in die
Shadertabelle. Ein Skript ohne Bildstufe fehlte dort, der Lader (`loadMapTextures`, gemeinsam fuer Mission-Vorschau und Spielbild)
hielt es fuer "kein Skript" und gab tr.defaultShader - das Gitter. Neu: `parseShaderTextWieSpiel` fuehrt die geltenden Skripte ohne
Bildstufe in einer eigenen Tabelle (`SkriptOhneBild`: Zahl der Stufen, davon $lightmap); der Lader gibt ihnen "ohne Stufe" (zeichnet
nichts) bzw. Weiss mal Lightmap, vor der Suche nach einer gleichnamigen Datei (das Skript geht vor, wie R_FindShader). Die
Innenseite eines Nebelpinsels (fogNum, CONTENTS_FOG) zeichnet zeichneNebel nur mit dem Nebel: tr.fogImage, LEQUAL, ohne Tiefe zu
schreiben, zwischen Deckendem und Gemischtem (SS_FOG). Die Editor-Ansichten (Gitter, Texturansicht) bleiben, wie sie sind.

Weitere Stellen aus echten Karten (`py/ohnestufe_karten.py`, Ergebnisse `ohnestufe_ja.txt`, `ohnestufe_md.txt`; Klassen nach den
Stufen des geltenden Skripts, Flaechen ohne SURF_NODRAW):
- Jedi Academy (61 Karten): nur Nebelshader ohne Stufe - textures/fogs/fog_black (8 Karten), mp/s_black_fog (4), fogs/lava (4:
  kor1, kor2, taspir1, taspir2), fog_black_reverse (2), mp/s_kor_fog, s_duel3_fog, s_hothpit_fog, s_vjun_fog; 110 Flaechen.
- Movie Duels (295 Karten): 21 Nebelshader ohne Stufe auf rund 60 Karten (627 Flaechen), dazu **textures/colors/white2 nur mit
  $lightmap** auf 9 Karten (818 Flaechen, u. a. duel_lars_homestead_day/_night/_sunset mit je rund 265) - auch dort lag bisher das
  Gitter statt der Lightmap.
- Skripte nur mit $whiteimage (textures/colors/white, black, black_nomarks ...) waren schon richtig (REST3 Punkt 6).

## 3. Punkt B: r_drawfog 2 - der globale Nebel als GL-Nebel

Quelle (OpenJK, Jedi Academy SP; MD9 hat denselben Code, gilt dort aber nicht, r_drawfog 1):
- RB_IterateStagesGeneric (`tr_shade.cpp:1800-1863`): nur wenn `tess.fogNum` der globale Nebel ist (oder der "special fog"),
  der Shader einen fogPass hat und `r_drawfog == 2`: `GL_EXP2`, Dichte `logtestExp2 / depthForOpaque` mit
  `logtestExp2 = sqrt(-log(1/255))` (`:1798`, = 2.35385), Farbe die des Nebels; im Gluehdurchgang (g_bRenderGlowingObjects)
  beginnt die Farbe schwarz (`:1852-1856`).
- Je Stufe (`:1928-1943`): `mGLFogColorOverride` aus FinishShader (`tr_shader.cpp:3184-3229`) setzt Schwarz oder Weiss
  (z. B. GL_ONE/GL_ONE schwarz, GL_DST_COLOR/GL_ZERO und GL_ZERO/GL_SRC_COLOR weiss, lightmap- und glanzstufen nach den Regeln
  dort); `FogColorChange` stellt die Nebelfarbe danach zurueck - im Gluehdurchgang auf die Farbe des Nebels, nicht auf Schwarz.
  Das bildet `glNebelFarbe` (src/shaderscript.cpp) mit dem Zustand je Stufe nach (`Tex::glNebel`, `Tex::glNebelGlueh`).
- RB_StageIteratorGeneric (`tr_shade.cpp:2148-2154`): im globalen Nebel mit r_drawfog 2 kein RB_FogPass; alle anderen Nebel
  (Pinsel) bleiben RB_FogPass. Mit r_drawfog 0 weder RB_FogPass noch GL-Nebel.
- Abstand: weder OpenJK noch MD9 rufen GL_NV_fog_distance (git grep `fog_distance`/`EYE_RADIAL`: in MD9 nur die Konstanten in
  `glext.h`; `fog_distance_vector` in `tr_shade_calc.cpp` ist RB_CalcFogTexCoords). Es gilt also die Voreinstellung der
  Treiber, NV_fog_distance: `EYE_PLANE_ABSOLUTE_NV` = |z im Augenraum|, der Abstand zur Bildebene, nicht zum Auge. Bei uns: w nach
  der Projektion (= z im Augenraum), je Ecke interpoliert wie die Nebelkoordinate von GL.
- GL wendet den Nebel nach der Texturumgebung und vor dem Mischen an: `c = f * c + (1 - f) * Nebelfarbe`, `f = exp(-(dz)^2)`.
  Bei uns im Pixelshader nach dem Zusammensetzen der Stufe (nach der Begrenzung auf 0..1), vor dem Mischen.

Umsetzung:
- `drawfogJetzt()` (gui/app_regelwerk.cpp): der Nebelschalter der Ansicht ist der cvar - aus = 0, Movie Duels und Jedi Outcast 1,
  OpenJK (Jedi Academy) 2. Gilt fuer alle drei Ansichten.
- Mission-Vorschau und Spielbild (gpumap): `NebelStufen` je Bild; `zeichneAufrufe` teilt jeden Aufruf in Abschnitte gleichen
  Nebels (fogNum der Flaechen) und zeichnet die im globalen Nebel mit der Fassung `_gn` der Shader (kGlNebel); `zeichneNebel`
  laesst unter r_drawfog 2 den globalen Nebel aus. Mover und Kartenmodelle: ein Nebel fuer das ganze Objekt (R_ComputeFogNum).
- Echtzeit-Licht (D3D12, D3D11, DXR aus demselben kShader4): ps4 bekommt drawfog und die Dichte (`nebelSetzen`), GL_EXP2 mit
  `i.tiefe`, ps4Nebel faellt unter r_drawfog 2 fuer den globalen Nebel und unter 0 ganz weg.
- Figuren (Ghoul2) im globalen Nebel: der Durchgang der Figur legt den GL-Nebel als Nebelfarbe mit Alpha `1 - exp(-(dz)^2)`
  ueber die Figur (`packeNebel`, glDichte). Fuer eine deckende Stufe ist das dasselbe; fuer gemischte Stufen einer Figur nicht
  ganz (siehe Offen).

## 4. Punkt C: durchscheinende Flaechen im Nebel (adjustColorsForFog)

Quelle: FinishShader (`tr_shader.cpp:3133-3160`) - nur wenn die Stufe und Stufe 0 mischen: GL_ONE/GL_ONE und
GL_ZERO/GL_ONE_MINUS_SRC_COLOR -> ACFF_MODULATE_RGB, GL_SRC_ALPHA/GL_ONE_MINUS_SRC_ALPHA -> ACFF_MODULATE_ALPHA,
GL_ONE/GL_ONE_MINUS_SRC_ALPHA -> ACFF_MODULATE_RGBA, sonst nichts. ParseStage: `blendFunc GL_ONE GL_ZERO` setzt keine Mischbits.
ComputeColors (`tr_shade.cpp:1628-1650`) fragt nur `tess.fogNum` - es gilt also auch mit r_drawfog 0 und unter Movie Duels.
RB_CalcModulate*ByFog (`tr_shade_calc.cpp:743-800`): je Ecke `f = 1 - R_FogFactor(s, t)` mit s und t aus RB_CalcFogTexCoords,
die Bytes der Farbe mal f (abgeschnitten). RB_FogPass zeichnet danach ueber den gemischten Shader trotzdem (FP_EQUAL).

Umsetzung: `nebelAnpassung` (src/shaderscript.cpp) nach FinishShader, je Stufe in `Tex::nebelAnpassung`; Vorschau und Spielbild:
die Fassung `_ne` (kNebelEcke) rechnet s, t und f je Ecke im Vertexshader und `floor(255 * c * f) / 255` vor dem Zusammensetzen;
Echtzeit-Licht: `ps4Durch` (Fassung `ps4DurchEcke`) fuer gemischte Stufen mit Anpassung, dieselbe Rechnung (`nebelFaktor`).

## 5. Punkt D: q3map_noFog

q3map2 FogDrawSurfaces (`fog.cpp:395-398`, `si.noFog` aus `shaders.cpp:1635`): Flaechen eines Shaders mit `q3map_noFog`
werden uebersprungen, fogNum bleibt -1 - im Spiel weder RB_FogPass noch GL-Nebel noch adjustColorsForFog. Die gebaute Karte (Spielbild, Vorschau) hatte das schon. Das
Echtzeit-Licht rechnete den Nebel nach dem Ort und fragte den Shader nicht: neu `Zustand3::keinNebel` aus `q3KeinNebel` des
Shaders (`linie.y`), ps4 und ps4Nebel lassen den Nebel dann weg.

## 6. Punkt E: Patches und Modelle, die aus dem Nebel ragen

Quelle:
- Im Spiel gilt der Nebel je Ecke: RB_CalcFogTexCoords (`tr_shade_calc.cpp:818`) rechnet s und t an den Ecken, dazwischen
  interpoliert GL; tr.fogImage liest je Pixel. Eine Flaeche, die aus dem Nebel ragt, bekommt also den Nebel ihrer Ecken - nicht
  den genauen Rand.
- q3map2 FogDrawSurfaces (`fog.cpp:370-460`): Brushflaechen werden am ganzen Pinsel geteilt (ChopFaceSurfaceByBrush, schon in
  NEBEL613), Patches nur an der Ober- und Unterseite (ChopPatchSurfaceByBrush `:198-250`, `b->sides[4..5]` nach AddBrushBevels =
  z min und z max, SplitMeshByPlane), Dreiecksflaechen (misc_model, Meta) gar nicht ("fixme: split triangle surfaces") - sie
  bekommen den Nebel ganz, sobald sich die Kaesten schneiden; schneiden mehrere Nebel, gilt der letzte.
- Das Gitter eines Patches im Spiel: R_SubdividePatchToGrid (`tr_curve.cpp:302`, r_subdivisions 4) und je Bild RB_SurfaceGrid
  (`tr_surface.cpp:1428-1449`) mit LodErrorForVolume (r_lodCurveError 250) - Spalten und Zeilen fallen mit dem Abstand weg.

Gemessen (rot): Patch 10,5 Stufen, Modell 10,3 Stufen Unterschied zur gebauten Karte - ueber der Grenze von 2, also gebaut.

Umsetzung (Entscheidung main: 1:1):
- `kameraSzeneBauen` (src/karte/kameraszene.cpp): Patches, deren Kasten einen Nebelpinsel beruehrt, teilt
  `NebelTeiler::patchTeilen` wie ChopPatchSurfaceByBrush (dieselbe `netzTeilen` wie der Bau, src/karte/metaflaechen.inc); die
  Stuecke gehen als `KameraSpielPatch` mit ihrem Nebel an das Echtzeit-Licht.
- `app_karte_cam.cpp`: daraus das Spiel-Gitter mit `spielPatchGitter` (include/bhed/bspgeo.h - derselbe Kern wie die Vorschau,
  `unterteilePatch` ruft ihn jetzt auch) und je Bild die Wahl von RB_SurfaceGrid (`patchLodWahl`, `patchLodTabellen`,
  `patchLodIndizes`); neue Dreiecke nur, wenn sich eine Wahl aendert. Normalen und Umlauf wie die Tessellierung des Editors.
  Patches ohne Nebel behalten die Tessellierung von NRC.
- misc_model: die Flaechen bekommen den Nebel ganz (`KameraStapel::nebelZwang`, vs4 `linie.w`), s und t je Ecke.

Nebenmessung ohne Nebel (Selbsttest nebel2, nur Protokoll; Viertelzylinder, 3 x 3 Kontrollpunkte, Radius R und R hoch): die
Tessellierung des Editors (NRC, Schwelle der Vorgabe) gegen R_SubdividePatchToGrid (r_subdivisions 4) und das LOD von RB_SurfaceGrid
aus 300 und 1500 Einheiten.

| R | Editor | Spiel-Gitter voll | aus 300 | aus 1500 | Ecke des Spiels von der Flaeche des Editors |
|---|---|---|---|---|---|
| 64 | 8 Dreiecke (5 x 2) | 16 (9 x 2) | 16 | 4 | 1,37 Einheiten |
| 128 | 16 | 16 (9 x 2) | 16 | 8 | 0 |
| 512 | 32 | 32 (17 x 2) | 32 | 16 | 0 |
| 2048 | 64 | 64 (33 x 2) | 64 | 64 | 0 |

Die Ecken des Editors liegen immer auf der Flaeche des Spiels (Abstand 0). Ohne Nebel unterscheiden sich die beiden Gitter also nur
bei kleinen, stark gebogenen Patches (R 64: der Editor halb so fein, bis 1,4 Einheiten) und im LOD (das Spiel nimmt mit dem Abstand
Spalten weg, der Editor nicht). Nicht umgebaut (Entscheidung main).

## 7. Rot/Gruen

Selbsttest `BHED_KARTE_NUR=nebel2` (Modus karteneditor, `rotgruen.sh`), Toleranz 2 Stufen. Rot: Bau r2 = der Code der Basis (alle
Dateien der Behebung auf 80db6a1e5, `rot2.sh`) mit den Selbsttests von heute; gruen: Bau b8. Werte unter Direct3D 12 und
Direct3D 11 gleich (r2: 18 OK / 12 FEHLER und 17 / 12; b8: 30 / 0 und 29 / 0 - der eine Schritt mehr unter D3D12 ist die
Pruefung des Abgebers).

| Punkt | Pruefung | Ansicht | rot | gruen |
|---|---|---|---|---|
| A | Skript ohne Stufe vor der Wand | Spielbild | 89,7 | 0 |
| A | Skript nur mit $lightmap (je Bildpunkt) | Spielbild | 86,2 | 0 |
| A | Nebelpinsel von oben (Aussenseite nichts, Boden mit RB_FogPass) | Spielbild | 108,3 | 0,30 |
| A | Innenseite des Nebelpinsels (nur FP_LE) | Spielbild | 146,5 | 0,12 |
| B | globaler Nebel OpenJK (r_drawfog 2, GL_EXP2) | Spielbild | 24,6 | 0,04 |
| B | dito | Echtzeit-Licht | 24,9 | 0,04 |
| B | dito | Mission-Vorschau | 24,5 | 0,03 |
| B | globaler Nebel Movie Duels (bleibt r_drawfog 1) | Spielbild / Echtzeit / Vorschau | 1,70 / 0,03 / 1,70 | 1,70 / 0,03 / 1,70 |
| C | Glas im Nebel (adjustColorsForFog) | Spielbild | 34,6 | 1,63 |
| C | dito | Echtzeit-Licht | 32,6 | 0,37 |
| D | q3map_noFog (je Bildpunkt) | Echtzeit-Licht | 116 | 0 |
| D | dito | Spielbild | 0 | 0 |
| E | Patch aus dem Nebel ragend, gegen die gebaute Karte | Echtzeit-Licht | 107,2 (10,5) | 0,81 |
| E | Modell (misc_model) aus dem Nebel ragend | Echtzeit-Licht | 96,3 (10,3) | 0,83 |

Mission-Vorschau und Spielbild teilen Lader (`loadMapTextures`) und Zeichner (gpumap); A und C gelten dort mit demselben Weg,
gemessen sind sie im Spielbild, B in allen drei Ansichten. E rot: im Bau r2 hat auch die gebaute Karte (die Vergleichsseite) noch
Punkt A (die Aussenseite des Nebelpinsels als Kastenbild) - daher die grossen Werte; gegen die richtige gebaute Karte waren es
10,5 und 10,3 Stufen (Klammer, Lauf b6 vor dem Einbau von E). D im Spielbild war schon richtig (q3map2 schreibt fogNum -1).

## 8. Ohne Nebel: dasselbe Bild, dieselbe Zeit

Selbsttest `leistung` mit `BHED_LEISTUNG_NUR=ke` (Mission-Vorschau mp/duel1 und md_toaj_jedi ruhend und im Flug; Karten-Editor:
Vorlage wie im Spiel, duel_yavin, md_am_sith, Echtzeit-Licht auf md_rev_TarisUpper2_converted.map ruhend und drehend),
BHED_D3D_DEBUG=0, Direct3D 12, allein, Basis = karte1 80db6a1e5 (`exe_basis`), neu = Bau b8 (`exe_neu`), `zeit.sh`, zwei Runden
(z1 Basis zuerst, z2 neu zuerst). GPU-Mittel in ms (Basis / neu):

| Ansicht | z1 | z2 |
|---|---|---|
| Mission mp/duel1 ruhend | 0,155 / 0,156 | 0,156 / 0,155 |
| Mission md_toaj_jedi ruhend | 0,174 / 0,202 | 0,206 / 0,185 |
| Mission md_toaj_jedi Flug | 1,792 / 1,228 | 1,506 / 1,238 |
| Editor Vorlage wie im Spiel ruhend | 2,502 / 2,508 | 2,493 / 2,519 |
| Editor Vorlage wie im Spiel dreht | 2,025 / 2,042 | 2,045 / 2,030 |
| Editor duel_yavin ohne / mit Halmen | 3,005 / 3,012 ; 3,278 / 3,250 | 3,005 / 2,994 ; 3,267 / 3,252 |
| Editor md_am_sith ohne / mit Effekten | 2,707 / 2,669 ; 2,739 / 2,721 | 2,636 / 2,671 ; 2,726 / 2,731 |
| Echtzeit-Licht ruhend | 21,947 / 21,899 | 22,055 / 21,876 |
| Echtzeit-Licht dreht | 11,844 / 11,776 | 11,816 / 11,915 |

Ohne Nebel sind mp/duel1, duel_yavin, md_am_sith und die Taris-Karte (`py/bspfognum.py`: keine Nebel, alle Flaechen fogNum -1).
md_toaj_jedi hat Nebel (globaler textures/md_dagobah/DAGfog fuer 7133 Flaechen, zwei Nebelpinsel) - unter Movie Duels (r_drawfog 1)
ist sie die Probe "Nebel, aber nichts von B": auch dort gleich.

Die Unterschiede wechseln das Vorzeichen zwischen den Runden (Rauschen); der Flug ist in beiden Runden mit dem neuen Bau kuerzer, mit
der Basis aber auch von Runde zu Runde 1,5 bis 1,8 ms (p99 bis 3 ms) - kein Gewinn, den NEBEL2 erklaeren koennte. Die fuenf Fotos
der Laeufe (leistung_toaj, editor, editor_echtlicht, editor_vorlage, editor_vorlage_spiel) sind in allen vier Laeufen Byte fuer Byte
gleich. Ohne Nebel nimmt der Zeichner denselben Weg wie vorher: NebelStufen nur, wenn die Karte Nebel hat, die Fassungen `_gn`,
`_ne` und `ps4DurchEcke` nur mit Nebel, keine Spiel-Patches ohne Nebelpinsel.

## 9. Handbuchbilder

Die Bilder des Handbuchs entstehen unter dem Regelwerk der Einstellungen `behaved.cfg.sicher` (auto: Movie Duels, also
r_drawfog 1 - Punkt B aendert dort nichts). Verglichen: Bildlauf (tools/handbuch/bildlauf.py) mit der Basis gegen den neuen Bau,
nacheinander auf demselben Laufwerk X: (die Laufwerksbuchstaben stehen in einigen Bildern), Direct3D 12, en, dazu ein zweiter Lauf
der Basis als Rauschen (`bilder_t2.sh`, `bilder_t3.sh`, `py/hbvergleich.py`):

- Gruppe handbuch (543 Bilder, taspir1): 12 Bilder aendern sich durch NEBEL2; Basis gegen Basis nur c_blick_merken, h_mission_wahl
  und vt_liste (Rauschen).
- Ursache allein Punkt A (Diagnosebau mit Pruefschaltern, danach entfernt: A aus = Basis Byte fuer Byte, C aus = neu): der
  Lava-Nebelpinsel von taspir1 (textures/fogs/lava, Skript ohne Stufe; Kasten x -6072..3576, y -4784..3512, z -576..-8). Seine Seiten
  lagen bisher als undurchsichtiges Kastenbild (tr.defaultShader) unter dem globalen Nebel; jetzt zeichnen sie wie im Spiel nichts,
  die Innenseite nur den Lava-Nebel.
- Sichtbar in t3_5 und t3_ergebnis (zwei bis drei Lichtpunkte flare_white mehr, das Kastenbild hatte sie verdeckt) und damit in der
  Bildfolge a_roff. Neu aufgenommen (Entscheidung main: nur die sichtbaren): t3_5 und a_roff in sechs Sprachen; t3_ergebnis steht in
  keiner Seite des Handbuchs.
- Aendern sich unsichtbar durch A, im Paket 1920 mitnehmen (en, Basis gegen neu; mittlere Abweichung je Punkt, groesste, Anteil
  ueber 8 Stufen):

  | Bild | mittel | groesste | ueber 8 |
  |---|---|---|---|
  | t1_1 | 0,14 | 23 | 0,039 % |
  | t1_3 | 0,39 | 27 | 0,080 % |
  | t1_5 | 0,50 | 18 | 0,134 % |
  | t3_1 | 0,14 | 16 | 0,011 % |
  | h_karte | 0,50 | 18 | 0,134 % |
  | h_fenster | 0,16 | 21 | 0,038 % |
  | h_willkommen | 0,14 | 23 | 0,039 % |
  | a_roff_stand | 0,21 | 34 | 0,058 % |
  | a_kamera | 0,00 | 7 | 0 |

- Neu aufgenommen mit dem Bau b8 (Zeichner wie am Ende), Gruppe handbuch mit `BHED_FOTO_NUR=t3_5,a_roff_`, sechs Sprachen
  (`bilder_neu6.sh`), angesehen (alle sechs t3_5 nebeneinander, a_roff Bild 0, 13, 22, 26, 39; keine Laufpfade): a_roff 1920 x 1305
  (vorher 1920 x 1261), t3_5 so breit wie die 3D-Ansicht heute ist (en 1144, de 1131, zh 1146, ja 1052, es 1102, cs 1144; vorher
  en 1171 - die Oberflaeche ist seither schmaler; das Paket 1920 nimmt die schmalen Bilder ohnehin neu auf). Die Seite karte_tempo
  (Absatz Nebel) ist mit gen_handbuch.py neu erzeugt.
- bildlicht.txt: keine neuen Felder. Licht und Nebel der 3D-Ansicht aendert NEBEL2 hier nicht (nur die Flaechen des Lava-Pinsels,
  die nicht im Bild liegen); das Sichtbare sind zwei bis drei kleine Lichtpunkte, deren Lage mit der je Sprache verschieden breiten
  3D-Ansicht um bis zu 45 Punkte wandert - ein gemeinsames Feld fuer alle sechs Sprachen gibt es dafuer nicht. Punkt A bewacht der
  Selbsttest nebel2.
- Gruppe hb:karte9d: h_karte9d_nebel Byte fuer Byte gleich. Gruppen hb:helfer und hb:hilfe2 (taspir1): nur Rauschen (Basis gegen
  Basis dieselben Bilder mit denselben Werten).
- Die uebrigen Gruppen zeigen Karten ohne Nebel (mp/duel1, md_am_sith, academy1, duel_jeditemple ...); Zeitleiste und
  geschuetz_feuer prueft die Gegenprobe mit bildlicht.txt.

## 10. Gegenprobe, Lints, ctest

`tools/test_betroffen.py 80db6a1e5`: ALLES (gpumap, app_ablage, gpushader ...), dazu karteneditor, vorschau, menue, handbuch.
Gewaehlt die Laeufe, die das Geaenderte zeichnen oder pruefen (`gegenprobe.sh`, Bau b9, testrunde mit Pool 1, A und C nebeneinander):

- A, Direct3D 12: ke_licht 154/0, ke_karte 346/0 (1 uebersprungen, Daten fehlen), menueeditor 2788/0 (2 uebersprungen),
  editorportal 21/0, gras 16/0, jk2 17/0, karte 235/0, lava 7/0, teil11 5/0, teil13 3/0, teil13c 8/0, zeitleiste1 102/0,
  patchlicht 13/0, handbuch 9/0 (2 uebersprungen), geschuetzbild 3/0 - **15 Laeufe, 0 rot** (1718 s).
- C, Direct3D 11: ke_licht 153/0, ke_karte 330/0 (1 uebersprungen), editorportal 20/0, gras 15/0, karte 234/0, lava 6/0,
  teil11 4/0, teil13 2/0, teil13c 7/0, patchlicht 12/0, geschuetzbild 2/0 - **11 Laeufe, 0 rot** (698 s).
- teil11 und zeitleiste1 (in NEBEL613 rot) sind hier gruen - kein Einzellauf noetig.
- Beide Regelwerke: der Selbsttest nebel2 prueft B unter OpenJK und Movie Duels, jk2 das Regelwerk Jedi Outcast; die Laeufe der
  Runde stehen unter dem Regelwerk ihrer Einstellungen (auto: Movie Duels).

Lints (`lints.py`, alle tools/lint_*.py): wie die Basis - rot schon vorher efxflags (Aufbau), fremdprogramm
(tools/kartenpruefung.py), portability 96 und pruefcodes 11 (NEBEL613 dieselben Zahlen); eine neue Beanstandung
(tests/shadervorrang.cpp: std::size_t ohne <cstddef>) behoben. lint_merkmalsbits: 30 Bits (kGlNebel, kNebelEcke neu), ok.
`gen_handbuch.py --pruefen`: ok.

ctest mit Waechter (`ctest_waechter.py`, Vorlage rel613: erst der ganze Bau --parallel 2, dann `ctest -C Release -j32`): Bau
Rueckgabe 0 ohne Warnung, **288/288 in 187 s**, kein Haenger. Darin shadervorrang mit den neuen Faellen NEBEL2 A/B/C ("alles
richtig"), gpushader, handbuch_bildlicht und handbuch_sprachen gruen.

## Offen / Grenzen

- Sichtbare Huelle und T-Kreuzungen im Echtzeit-Licht (NEBEL613 Abschnitt 5): bleibt dokumentierte Grenze.
- "special fog" (`tr.world->numfogs`, RE_LAGoggles) und der Entfernungsnebel des Scharfschuetzenzooms (tr.rangedFog): gibt es in den
  Ansichten des Programms nicht.
- Figuren im globalen Nebel unter r_drawfog 2: der GL-Nebel liegt als ein Durchgang ueber der ganzen Figur (Farbe des Nebels, Alpha
  `1 - exp(-(dz)^2)`); fuer eine deckende Stufe ist das gleich, die Farbe je Stufe nach mGLFogColorOverride und adjustColorsForFog
  gemischter Stufen einer Figur sind nicht nachgebaut. Kein eigener Selbsttest fuer die Figur.
- Effekte (efx-Netz) bekommen keinen Nebel, Laufzeitmodelle von misc_model_static den Nebel nach ihrem Ort (wie bisher).
- Zusatzstufen im Echtzeit-Licht: der Nebel liegt vor den Zusatzstufen eines Shaders (so schon vor NEBEL2).
- Offen, nicht gesucht: Movie Duels, Punkt B - Spielbild und Mission-Vorschau weichen um 1,70 Stufen vom Sollwert ab (Spielbild
  "mit 207,1 120,5 83,8, erwartet 205,4 121,0 84,3", Vorschau 207,2 120,7 83,9 gegen 205,5 121,1 84,4; Echtzeit-Licht 0,03; unter
  OpenJK alle drei unter 0,05). Schon in der Basis genau so (Lauf r2: 1,703 / 1,696), also nicht durch NEBEL2; unter der Grenze
  von 2. Die Wand ohne Nebel ist in Spielbild und Vorschau unter Movie Duels 10,4 bzw. 11,2 statt 12,5 im Echtzeit-Licht.

## Changelog

## English

- Mission preview and "Built map as in the game": shaders whose script has no image stage no longer show the checkered default image. A fog brush shows only its fog, a shader with only `$lightmap` (for example textures/colors/white2 on nine Movie Duels maps) shows the lightmap.
- Fog in the Mission preview, in "Built map as in the game" and in the map editor's real-time light follows the game's `r_drawfog`: under OpenJK (Jedi Academy) the global fog is hardware fog as with `r_drawfog 2`, under Movie Duels and Jedi Outcast it is `r_drawfog 1`. Switching Fog off is like `r_drawfog 0`, now also in the map editor.
- Translucent surfaces in fog fade out as in the game instead of taking the fog's colour.
- Map editor real-time light: shaders with `q3map_noFog` stay clear, and patches and models that reach out of a fog get it at their corners as in the game (patches with the game's grid and level of detail).
- Menu editor: the preview of Jedi Academy menus starts from Jedi Academy's own settings, not from those of Jedi Outcast.

## Deutsch

- Mission-Vorschau und "Gebaute Karte wie im Spiel": Shader, deren Skript keine Bildstufe hat, zeigen nicht mehr das karierte Ersatzbild. Ein Nebel-Brush zeigt nur seinen Nebel, ein Shader nur mit `$lightmap` (etwa textures/colors/white2 auf neun Movie-Duels-Karten) die Lightmap.
- Der Nebel in der Mission-Vorschau, in "Gebaute Karte wie im Spiel" und im Echtzeit-Licht des Karten-Editors folgt dem `r_drawfog` des Spiels: unter OpenJK (Jedi Academy) ist der globale Nebel Hardware-Nebel wie mit `r_drawfog 2`, unter Movie Duels und Jedi Outcast gilt `r_drawfog 1`. Nebel aus ist wie `r_drawfog 0`, jetzt auch im Karten-Editor.
- Durchscheinende Flächen blenden im Nebel aus wie im Spiel, statt seine Farbe anzunehmen.
- Echtzeit-Licht des Karten-Editors: Shader mit `q3map_noFog` bleiben klar, und Patches und Modelle, die aus einem Nebel ragen, bekommen ihn wie im Spiel an ihren Ecken (Patches mit dem Gitter und der Detailstufe des Spiels).
- Menü-Editor: Die Vorschau der Jedi-Academy-Menüs beginnt mit den Einstellungen von Jedi Academy, nicht mit denen von Jedi Outcast.

## 中文

- 任务预览和"已构建的地图如游戏中显示":脚本中没有图像阶段的着色器不再显示方格默认图像。雾画刷只显示它的雾,只有 `$lightmap` 的着色器(例如九张 Movie Duels 地图上的 textures/colors/white2)显示光照贴图。
- 任务预览、"已构建的地图如游戏中显示"和地图编辑器实时光照中的雾遵循游戏的 `r_drawfog`:在 OpenJK(Jedi Academy)下全局雾是硬件雾,与 `r_drawfog 2` 相同;在 Movie Duels 和 Jedi Outcast 下为 `r_drawfog 1`。关闭雾相当于 `r_drawfog 0`,现在地图编辑器中也是如此。
- 雾中的半透明表面像游戏中一样淡出,而不是染上雾的颜色。
- 地图编辑器实时光照:带 `q3map_noFog` 的着色器保持清晰,伸出雾外的面片和模型像游戏中一样在其顶点处获得雾(面片使用游戏的网格和细节级别)。
- 菜单编辑器:Jedi Academy 菜单的预览从 Jedi Academy 自己的设置开始,而不是 Jedi Outcast 的设置。

## 日本語

- ミッションプレビューと「ビルドしたマップをゲームと同じ表示に」: スクリプトに画像ステージのないシェーダーは、チェック柄の既定画像を表示しなくなりました。フォグブラシはフォグだけを、`$lightmap` だけのシェーダー (たとえば Movie Duels の 9 マップの textures/colors/white2) はライトマップを表示します。
- ミッションプレビュー、「ビルドしたマップをゲームと同じ表示に」、マップエディターのリアルタイムライトのフォグは、ゲームの `r_drawfog` に従います。OpenJK (Jedi Academy) ではグローバルフォグは `r_drawfog 2` と同じハードウェアフォグ、Movie Duels と Jedi Outcast では `r_drawfog 1` です。フォグをオフにすると `r_drawfog 0` と同じで、マップエディターでもそうなりました。
- フォグの中の半透明の面は、フォグの色に染まらずにゲームと同じく薄れます。
- マップエディターのリアルタイムライト: `q3map_noFog` のシェーダーは透明のまま、フォグからはみ出したパッチとモデルはゲームと同じく頂点でフォグを受けます (パッチはゲームのグリッドと詳細レベルで描かれます)。
- メニューエディター: Jedi Academy のメニューのプレビューは、Jedi Outcast ではなく Jedi Academy 自身の設定から始まります。

## Español

- Vista previa de la misión y "Mapa compilado como en el juego": los shaders cuyo script no tiene ninguna etapa con imagen ya no muestran la imagen a cuadros por defecto. Un brush de niebla muestra solo su niebla; un shader solo con `$lightmap` (por ejemplo textures/colors/white2 en nueve mapas de Movie Duels) muestra el lightmap.
- La niebla de la vista previa de la misión, de "Mapa compilado como en el juego" y de la luz en tiempo real del editor de mapas sigue el `r_drawfog` del juego: con OpenJK (Jedi Academy) la niebla global es niebla por hardware como con `r_drawfog 2`; con Movie Duels y Jedi Outcast vale `r_drawfog 1`. Desactivar la niebla equivale a `r_drawfog 0`, ahora también en el editor de mapas.
- Las superficies translúcidas en la niebla se desvanecen como en el juego en lugar de tomar el color de la niebla.
- Luz en tiempo real del editor de mapas: los shaders con `q3map_noFog` quedan limpios, y los patches y modelos que salen de una niebla la reciben en sus vértices como en el juego (los patches con la malla y el nivel de detalle del juego).
- Editor de menús: la vista previa de los menús de Jedi Academy parte de los ajustes propios de Jedi Academy, no de los de Jedi Outcast.

## Čeština

- Náhled mise a „Sestavená mapa jako ve hře“: shadery, jejichž skript nemá žádnou fázi s obrázkem, už neukazují kostkovaný náhradní obrázek. Mlhový brush ukazuje jen svou mlhu, shader jen s `$lightmap` (například textures/colors/white2 na devíti mapách Movie Duels) ukazuje lightmapu.
- Mlha v náhledu mise, v „Sestavená mapa jako ve hře“ a ve světle v reálném čase editoru map se řídí `r_drawfog` hry: pod OpenJK (Jedi Academy) je globální mlha hardwarová mlha jako s `r_drawfog 2`, pod Movie Duels a Jedi Outcast platí `r_drawfog 1`. Vypnutá mlha odpovídá `r_drawfog 0`, nyní i v editoru map.
- Průsvitné plochy v mlze blednou jako ve hře, místo aby přijaly barvu mlhy.
- Světlo v reálném čase editoru map: shadery s `q3map_noFog` zůstanou čisté a patche a modely, které z mlhy vyčnívají, ji dostanou jako ve hře ve svých vrcholech (patche s mřížkou a úrovní detailů hry).
- Editor menu: náhled menu Jedi Academy začíná s vlastním nastavením Jedi Academy, ne s nastavením Jedi Outcast.
