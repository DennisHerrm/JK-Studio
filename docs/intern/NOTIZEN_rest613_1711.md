# Notizen REST613 (17.11.): kleine Reste nach rc613

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_rest613.md` (Herkunft `naechste_auftraege.md` ab „17.11. 05:20“, „17.11. ~08:55“, Zeilen
1153/1168/1181). Basis karte1 = 49feba89a (rc613 + E2), Zweig `p_rest613`, Worktree `Y:\p_dx12`. Werkzeuge, Läufe, Fotos:
`Y:\werkzeuge\rest613` (Übergabe `UEBERGABE.md`).

## 1. Release-Text ohne falsche Signatur-Aussage

**Ursache.** `tools/release_paket.py notizen` hatte die Signatur fest im Kopf: „checks the download (SHA-256 and signature)“ und
„(signed: `SHA256SUMS.txt.sig`)“. rc612 und rc613 wurden nicht signiert: Das Geheimnis `RELEASE_SIGNING_KEY` ist im Runner nicht
gesetzt (release.yml, Schritt „Sign checksums“: ohne `SIGNING_KEY_SET` kein .sig), und `kSignaturSchluessel` in
`include/bhed/update.h` ist leer. Der Starter prüft eine Signatur nur mit eingebautem Schlüssel: `starter/starter_win32.cpp:520` gibt
`bhed::update::kSignaturSchluessel` an `aktualisieren`, `src/update_einspielen.cpp:385` (`pruefeSumme`) verlangt die Signatur nur
`if (!schluesselHex.empty())`. Dieselbe falsche Aussage stand im Handbuch (Seite „Installieren und aktualisieren“, 6 Sprachen:
„(and its signature)“, „signed list“) und in der README („the signed manifest“, „when a release also carries .sig, the updater checks
that signature“).

**Neu.**
- `notizen` liest dasselbe Merkmal wie der Signierschritt: `SIGNING_KEY_SET` (für den ganzen Lauf in der Umgebung, release.yml Z. 65).
  Nur mit `true` steht „(signed: `SHA256SUMS.txt.sig`)“ im Text. „SHA-256 and signature“ steht nur, wenn `kSignaturSchluessel`
  gesetzt ist (dann prüft der Starter sie). Schlüssel gesetzt, aber nicht signiert: `notizen` bricht ab (wie release.yml).
- release.yml prüft vor `notizen`, dass `SIGNING_KEY_SET` und das Vorhandensein von `SHA256SUMS.txt.sig` übereinstimmen.
- Handbuch: der Satz „Geprüft“ hat zwei Fassungen in 6 Sprachen; `inhalt_installation.py` wählt nach `kSignaturSchluessel`. Der
  Satz zu den Deltas sagt neutral „gegen die Liste (…-manifest.txt), die selbst gegen SHA256SUMS.txt geprüft wird“ (stimmt mit und
  ohne Signatur). README ebenso.
- Release-Text wird nicht übersetzt (nur Englisch); die 6 Sprachen betreffen das Handbuch.

**Rot/Grün.** `python -I tools/release_paket.py selbsttest` (ctest release_paket): neu 6 Fälle. Vorher **5 von 70 FALSCH**
(ohne Signatur zweimal, signiert ohne Schlüssel, Schlüssel ohne Signatur, Handbuch in 6 Sprachen); der Fall mit Signatur und
Schlüssel war schon vorher grün. Nachher **70 von 70 richtig**. Belege `Y:\werkzeuge\rest613\p1_rot.txt`, `p1_gruen2.txt`.

## 2. Herkunft und Lizenzen

**Ursache.** `tests/kartelizenz.cpp` (ctest karte_lizenz) prüfte nur `src/karte`, `include/bhed/karte`, `src/menue`,
`include/bhed/menue`. Der Modell-Block (ab 06.11.) stand in keiner Liste. meshoptimizer (CW-MODELL) fehlte in den Listen der Probe
und in der README; G2C (`third_party/g2c`) fehlte in THIRD-PARTY.md.

**Neu.**
- Abschnitt 3b: jede `.cpp`/`.h` in `src/modell` und `include/bhed/modell` nennt im Kopf `// Herkunft: ` mit „eigener Code“,
  „portiert aus …“ (dann mit Copyright-Zeile und Lizenz der Quelle) oder „Formeln aus …“. Die Dateien aus WhiteoutFlakes
  (`src/modell/wof`, `include/bhed/modell/wof`) tragen SPDX-Kennung und Copyright.
- Herkunftszeilen in 62 Dateien, belegt aus den Dateiköpfen (zur Entstehung geschrieben), `git log` (alle ab 06.11.2026 in diesem
  Repo entstanden) und den Quellen auf der Platte: OpenJK 260c59c2 (`werkzeuge/sp_654alt/ojk`, `sp_af9c/m3/ojq/src`), Movie Duels
  Update 9 cb841d7 (`werkzeuge/sp_654alt/md9`), G2C 0b00bf40c (`werkzeuge/g2c/G2C-toolkit`), ModView aus JACoders/OpenJK-tools
  (script.cpp zuletzt geändert in 486e5bac, 2018; ohne eigene Copyright-Zeile, README: „released by Raven Software, under the GNU
  GPLv2 license“), Blender 792201f4 / 67e5a5f8 / v5.0.0.
  - portiert: animcfg, g2, gewichte (OpenJK/MD9; gewichte dazu Blender), glmdatei (G2C writeMdxm, mdx_format.h), animkurven,
    drehmodus, werkzeugleiste (Blender), szene (ModView).
  - eigener Code: die übrigen (Bibliotheken: assimp, meshoptimizer, G2C; Formeln aus Veröffentlichungen: malen_datei ITU-T T.81,
    physik Winter 2009, stapel Catmull/Clark 1978).
  - Offen gelassen statt geraten: die Blender-Fassung des ersten Ports in gewichte (06.11.) ist nirgends festgehalten.
- Abschnitt 4b: meshoptimizer - MIT-Lizenz (Arseny Kapoulkine), Fassung 1.3 (`MESHOPTIMIZER_VERSION 1030`), README und
  THIRD-PARTY.md nennen es, `tools/release_paket.py` legt `licenses/meshoptimizer-MIT.txt` ins Zip, `.gitattributes` -text; dazu
  steht jeder Ordner unter `third_party` in THIRD-PARTY.md (fand G2C).

**Rot/Grün.** karte_lizenz vorher **64 Fehlschläge** (62 Dateien ohne Herkunft, README ohne meshoptimizer 1.3, THIRD-PARTY.md ohne
g2c), nachher **0** (237 portierte Dateien und 79 des Modell-Blocks). Die schon erfüllten meshoptimizer-Zeilen und die
Portierungs-Regeln per Sabotage einmal rot (`p2_sabotage.txt`: 5 bzw. 2 Fehlschläge), danach zurückgesetzt.

## 3. TEST1411 in einem Programm

**Befund: drei Testreste und dabei ein Programmfehler.** Eingegrenzt mit Teil-Läufen (`BHED_T1411=<Abschnitte>`, Laufordner
`Y:\p_dx12\build\laeufe_rest613\r3_*`): a,x,b / z,x,b / a,z,x,b grün; p,x,b rot (x), o,p,x,b rot (x, B, Beenden); alle Abschnitte
94/7 wie in der Release-Runde.
- **P** wählt per Klick in die Liste des Weight Tools einen Knochen und ließ ihn gewählt. Die Statuszeile zeigt dann richtig
  „Bone … Selected“ und keinen Mauspunkt - x prüft aber den Zustand „nichts gewählt“. Kein Programmfehler (die Auswahl ist sichtbar
  und gewollt). P setzt beim Aufräumen `knochenWahl = -1`; x stellt „nichts gewählt“ jetzt selbst ganz her (auch den Knochen).
- **E** spielt per Klick eine Sequenz ab und ließ sie laufen. x passt die Ansichten auf die Pose ein; mit laufender Animation lag der
  feste Rasterpunkt der Ansicht „oben“ außerhalb (Bildpunkt 2440/2053 bzw. 2552/2350 statt 2371/1647 im frischen Programm). E hält
  beim Aufräumen an und kehrt zur Pose nach dem Laden zurück; x setzt diese Pose als Vorbedingung.
- **O** malt, baut und nimmt danach mit Strg+Z zurück - das Modell ist danach zu Recht ungespeichert (die Leinwand weicht vom
  gebauten Stand ab). In EINEM Programm fragte darum das Schließen des letzten Reiters in B („unsaved changes“, Frage offen ->
  NPC-Browser-Klick, leerer Model-Tab, Gruppen zu, Explorer-Hinweis rot) und das Beenden blieb stehen. O räumt auf wie ein Nutzer:
  Modell neu laden (verwirft die Leinwände, PTFIX3 P23).
- **Programmfehler beim Aufräumen von O** (auch für Nutzer): `modellMalenUngespeichert` zählte die Leinwände eines vorigen
  Ladens, bis der Bereich Painting wieder gezeichnet wurde (erst dort verwirft `bilderPruefen` sie). Nach „Verwerfen“ und neuem
  Laden in View/Check trug das neue Modell den Punkt „ungespeichert“; Schließen des Reiters und Beenden fragten noch einmal.
  Behoben in `gui/app_modelltab_malen.cpp`: nur Leinwände des geladenen Stands zählen (derselbe Vergleich wie in
  `modellMalenVorschauAbgleich`).

**Rot/Grün.** Neue Prüfzeile „T1411 O: nach Strg+Z ungespeichert; neu geladen (außerhalb von Painting) meldet das Modell keine
ungespeicherten Änderungen mehr“: rot `r4_alle_rot` (99/2: „vor dem Neuladen 1, danach 1“, dazu x mit laufender Animation),
grün `r6_alle` **101/0** in EINEM Programm (O „vor dem Neuladen 1, danach 0“, x 7 von 7 Fällen, Beenden ohne Rest). Zwischenstand
`r5_alle` 100/1: das Aufräumen von E stand vor seiner Prüfung „Klick spielt die Sequenz“ - jetzt danach.

**Ein Teil oder drei?** Wanduhr (Leerlauf-Priorität, daneben ein zweiter Selbsttest): ein Programm **166 s**, die drei Teile der
Runde 82 + 45 + 66 = **193 s** (dreimal Programmstart und Modell laden). `tools/testrunde.py` fährt TEST1411 wieder als einen Lauf
`mb_test1411`.

## 4. h_mb7-Bilder ohne Laufordner

**Ursache.** `selbsttest_mb7.inc` (Stufe 7, 07.11.) setzt das Feld „Output folder“ auf `<Laufordner>\mb7_bau\hb` (bzw.
`BHED_FIGUR_BAU`), und „Für das Spiel bauen“ nennt den Pfad in seiner Meldung. Nur `h_mb7_bauen` zeigt das Feld (die Prüfung unten
fand den Pfad nur dort; `h_mb7_posieren` und `h_mb7_mehrere` kamen bytegleich wieder heraus).

**Warum fand die Laufpfad-Prüfung des Bildlaufs es nicht?** Sie gab es nur als `hb::keinLaufpfad(bild, pfad)` - je Bild von Hand
aufgerufen, mit dem Pfad, den der Aufrufer im Bild vermutete (TEST1411e für h_mission_neu/_speichern, CW-MODELL für seine Bilder).
Die Bilder der Stufe 7 entstanden vorher und hatten keinen Aufruf; was im Bild steht, sah niemand an.

**Neu.** Jedes Handbuchbild (`hb::fotoTeil`) liest nach dem Foto, was darin steht: `gui/bildtext.{h,cpp}` holt aus den
Zeichenlisten des fotografierten Bilds jede Glyphe (vier Ecken mit genau den UV eines Glyphen des Schriftatlas, Format von
`ImFont::RenderText`), `hb::bildOhneLaufpfad` setzt den Text des Bildausschnitts zusammen und meldet einen Pfad des Laufs
(`Y:\`, `laeufe`, `p_ap6`, `Users\`) als FEHLER - auch im Bildlauf (`g_bildlauf`). Die volle Testrunde
(`BHED_HB_TESTRUNDE=1`, Lauf handbuch ohne Laufwerk X:) nennt den Fund nur als übersprungen. Das Backend hält die Glyphen beim
Foto fest (`render::fotoText`, D3D11 und D3D12).

**Rot/Grün.** `BHED_EDITORTEST=handbuch BHED_HB_NUR=mb7` (en): rot `r4_mb7_rot` 3/1 - „h_mb7_bauen … im Bild: Output folder
Y:\p_dx12\build\laeufe_rest613\r4_mb7_rot\mb7_bau\hb | Build for the game | 3 figures built: Y:\p_dx12\…“. Neu aufgenommen mit
Laufwerk X: wie die Missionsbilder (`subst X:` auf `Y:\werkzeuge\rest613\x`, `BHED_FIGUR_BAU=X:\mb7_bau`, ohne `BHED_MB7_BSP`
wie bisher auf md_am_sith): 6 Sprachen je 3/0, Feld und Meldung zeigen `X:\mb7_bau\hb`, 2538 breit, angesehen
(`Y:\werkzeuge\rest613\p4_bauen_sprachen.png`, `p4_uebersicht.png`).
- Die Prüfung fand dabei auch in Bildern anderer Gruppen Laufpfade: `h_tour_spielordner`/`h_tour_update` zeigten die Meldung
  „Exported <Laufordner>\menue_h2\zz_menu_h2.pk3“ des Menü-Teils (jetzt leert der Bildlauf die Statuszeile vor diesen Bildern).
  `h_karte_portale` sah zuerst den Kartenpfad des ganzen Fensters - das Bild ist aber nur das Kamerafeld; die Prüfung liest
  seitdem nur den Ausschnitt.

### Alle Bildlauf-Gruppen (Entscheidung Hauptchat: Vorschlag A)

**Durchgang 1** (`scan_`, en, 75 Läufe: der große Lauf `handbuch`, 63 `BHED_HB_NUR`-Gruppen, 6 Modell-Block-Gruppen `*hb`,
Menü-Editor-Bilder, dock1- und tabfenster-Fotos; Weg wie bisher: Laufordner unter `Y:\p_dx12\build\laeufe_rest613\<lauf>`,
X: nur für Missionen und Zielarchiv). `<Lauf>` = der Laufordner.

| Bild | Pfad im Bild | Ursache |
|---|---|---|
| h_bspmerge_fertig, h_bspmerge_tuer | „Inserted … into `<Lauf>\bspmerge\mod\maps\mp\bm_duel1.bsp`“ | Mod-Ordner der Gruppe im Laufordner |
| h_cwimport_figur, h_cwimport_import | `<Lauf>\cw_treppe.map` (Kopf der Karte) | Testkarte im Laufordner |
| h_dxr_karten, h_dxr_strahlen, h_dxr_menue | `<Lauf>\dxr_raum.map` | Testkarte im Laufordner |
| h_karte7_hangar | `<Lauf>\li1_hangar.map` | Testkarte im Laufordner |
| h_karte8_fortschritt | „Writing `<Lauf>\…`“ (Bau-Fortschritt) | Bau im Laufordner |
| h_karte8_zusammen, h_karte8_zusammen_fertig | „Template: `<Lauf>\s8ed\ed.bsp`“ | Vorlage im Laufordner |
| h_karte9c_leisten | `<Lauf>\s9c_himmel.map` | Testkarte im Laufordner |
| h_karte9d_shader | `<Lauf>\s9d_raum.map` | Testkarte im Laufordner |
| h_kartebauen_prtladen | Dialog „Load .prt“ mit `<Lauf>\…` | Bau im Laufordner |
| h_kartebauen_portale | „Loading portal file `<Lauf>\s3bau\raum.prt`“ | Bau im Laufordner |
| h_kartebauen_status (Gruppe karteneditor) | `-meta "<Lauf>\s3bau\raum.map"` (Baubefehl) | Bau im Laufordner |
| h_kartemission_menue | Zuletzt-Liste „1- `<Lauf>\kartemission\GameData\MD\maps\b2raum.map`“ | Spielordner der Gruppe im Laufordner |
| h_karteneditor | `<Lauf>\handbuch.map` | Testkarte im Laufordner |
| h_karteneditor_ecken, _clipper, _patch | „Writing the command list to `<Lauf>\einst\karte_commandlist.txt`“ | Einstellungsordner im Laufordner |
| h_mb3_speichern (Gruppe mb2) | `<Lauf>\mb3_hb.glm` (Frage beim Speichern) | Datei im Laufordner |
| h_tut_geo_2, _3, _4 | `<Lauf>\karte_kopie.map`; in den Bildern des Handbuchs _3/_4 dazu `<Lauf>\einst\beispiel_geo.obj` | Karte und Beispiel im Laufordner |
| h_tut_karte_gespeichert, h_tut_karte_pk3 (Gruppen tutorial, gpubacken) | `<Lauf>\tutorial\maps\meinekarte.map` / `.pk3` | Mod-Ordner des Tutorials im Laufordner |
| h_tut_karte_tuer_2 (hilfe2) | `<Lauf>\karte_kopie.map` | Karte im Laufordner |
| h_tut_spielordner_3 (hilfe2) | Spielordner `<Lauf>\spielordner_h2` | Beispiel-Spielordner im Laufordner |
| h_tour_menue (hilfe2) | „Exported `<Lauf>\menue_h2\zz…`“ (Meldung des Menü-Editors) | Menü-Export in den Laufordner |
| h_vis2c_fortsetzen, h_vis2c_fortschritt | `<Lauf>\vis2c\gitter.bhedpause` | gesicherter Bau im Laufordner |
| h_dock_fenster, h_dock_zurueck | „Recent missions: md_academy1_jedi `C:\Users\…\Dokumente\behaved\missions\…`“ | Lauf ohne `BHED_MISSIONEN`: die Startseite liest den echten Dokumente-Ordner |

Dazu aus den Bildern im Handbuch (ältere Läufe): h_tut_karte_tuer_1..7, h_tut_update_2..4, h_tut_spielordner_1/3/4/5 zeigen
in der Statuszeile „Exported `<Lauf>\menue_h2\zz_menu_h2.pk3`“ (wie h_tour_spielordner/update, siehe oben) - seit bau5 leert
hilfe2 die Statuszeile nach dem Menü-Export, Durchgang 1 fand dort nur noch die drei hilfe2-Zeilen der Tabelle.
Nicht gelaufen bis zu ihren Bildern: `hb_ph` (2 FEHLER „PH Mission: kein Flug“ - ohne `BHED_MB7_BSP`, wie in
NOTIZEN_test1411), `hb_zeitleiste1` (siehe unten).

**Lücke der Prüfung.** `foto()` las nur Bilder mit `h_` - der große Lauf (`BHED_EDITORTEST=handbuch` ohne `BHED_HB_NUR`) nimmt
aber b_, s_, e_, k_, c_, vt_, vg_, t1.._, o_, g_, m_ und die Bildfolgen a_*_NN auf, der Menü-Editor menue_*; `bilder.py` macht aus
jedem Foto eines Bildlaufs ein Handbuchbild. Seitdem liest `foto()` im Modus `handbuch` und `menueeditor` jedes Foto
(`hb::handbuchBild`), sonst die `h_*`-Bilder.

**Ursache und Behebung an der Quelle.** Gemeinsame Ursache aller Zeilen: Der Bildlauf läuft in einem Laufordner des
Arbeitsbereichs; alles, was eine Gruppe anlegt (Testkarten, Bauten, Vorlagen, Befehlslisten, Beispiele, Mod- und
Spielordner), liegt dort und steht mit vollem Pfad in Titel, Meldung, Dialog oder Liste. Behebung: Der Laufordner wird für die
Dauer des Laufs zum Laufwerk (`subst X: <Laufordner>`, Programm `X:\jkstudio.exe`, Arbeitsordner `X:\`, Einstellungen
`X:\einst`; Werkzeug `Y:\werkzeuge\rest613\lauf.py` `LAUFWERK=X:`), und jeder Bildlauf setzt `BHED_MISSIONEN=X:\missionen`
(dock1: Startseite). Dann zeigen die Bilder `X:\…` wie die Missionsbilder seit TEST1411e. Beschrieben in
`tools/handbuch/LIESMICH.md` („Laufordner“). hilfe2 leert zusätzlich die Statuszeile nach dem Menü-Export. tutgeo legt
beispiel_geo.obj wieder in den Einstellungsordner (= `X:\einst`). Keine Ausnahme in der Prüfung.

**Durchgang 1b** (`scan1b_`, alter Weg, mit der Prüfung aller Fotos; nur die vier Läufe, die andere als h_-Fotos aufnehmen:
handbuch 1333 Fotos, hilfe, Menü-Editor-Bilder, M7): ein Fund mehr - `menue_fremd` „Another program changed this file on disk:
`<Lauf>\einst\3b_drei.menu`“ (Einstellungsordner im Laufordner). Der große Lauf und M7 zeigen keinen Pfad. M7 lief mit den
Einstellungen von `skripte/ab/bilder.sh` (`behaved_jaorig.cfg`) noch auf „GameData original“ (5 FEHLER „wie im Spiel“) - mit
„GameData“ (Ordner seit 11.11.) 13/0.

**Durchgang 2** (`scan2_`, alle 76 Läufe, Laufordner als Laufwerk X:/W:, `BHED_MISSIONEN` überall, ph mit `BHED_MB7_BSP`): keine
Gruppe meldet einen Pfad (grün); der große Lauf 10/0, hilfe2 14/0, tutgeo 13/0, tutorial 25/0, kartemission 16/0, ph 15/0,
dock1 8/0, M7 13/0. Zwei FEHLER, keiner ein Pfad:
- `menue_bilder` 580/1: „M5b Projekt: Wiederherstellen … Sicherung weg“ - „2 Dokument(e)“. Ursache: Liegt die .exe in der Wurzel
  eines Laufwerks, gibt `platform::executableDirectory()` „X:“ zurück; der Selbsttest baute daraus mit `fs::path` den
  laufwerksrelativen Projektpfad „X:projekt_probe\probe.jksmenu“. Das neue Projekt behielt ihn, das wieder geöffnete hieß
  „X:\projekt_probe\…“ (`fs::absolute`), und Wiederherstellen öffnete dasselbe Menü ein zweites Mal. Im Programm kommt der Pfad
  aus dem Dateidialog (immer voll); behoben im Selbsttest (Ordner aus `executablePath().parent_path()`). Rot `scan2_menue_bilder`,
  grün siehe unten.
- `hb_zeitleiste1` 2/6 (wie in Durchgang 1): „Liste: "md_am_sith" auch nach dem Rollen nicht da“ - die Gruppe erreicht ihre
  Szene nicht, ihre Fotos zeigen die offene Missionsauswahl. Nicht aus REST613 (in allen drei Durchgängen gleich, auch ohne
  Laufwerk). Die fünf Bilder im Handbuch (h_zeitleiste, h_zl_*) habe ich angesehen: kein Pfad. Offen für den Hauptchat.

**Rot/Grün.** Rot: Durchgang 1 und 1b (alle Zeilen der Tabelle, Läufe `scan_*`, `scan1b_menue_bilder`) und unter Direct3D 11
`r7_mb7_d3d11_rot` (2/1, „h_mb7_bauen … Output folder Y:\p_dx12\build\laeufe_rest613\r7_mb7_d3d11_rot\mb7_bau\hb“). Grün:
Durchgang 2 (`scan2_*`, alle 76 Läufe ohne Fund), jede Neuaufnahme unten (je Lauf 0 Funde) und `r7_mb7_d3d11_gruen` (2/0, Laufwerk
X:). Der Menü-Editor-Bildlauf mit Laufwerk und neuem Selbsttest: `p4_menue_en` 582/0 (M5b grün).

**Neu aufgenommen** (`Y:\werkzeuge\rest613\p4_neu.sh`, zwei Schlangen X: und W:, je Gruppe alle sechs Sprachen, 102 Läufe,
15:05-16:00): 46 Bilder × 6 Sprachen = 276 Dateien, angesehen als Bögen je Bild (`Y:\werkzeuge\rest613\p4\bogen\<bild>.png`, alle
sechs Sprachen nebeneinander) und für die Hälfte der Bilder neben dem alten Bild. Die Bilder zeigen `X:\…` oder `W:\…` - das
Laufwerk der Schlange, in der die Gruppe lief (je Gruppe in allen Sprachen dasselbe). Gruppen und Bilder:
bspmerge (fertig, tuer), cwimport (figur, import), dxr (karten, strahlen, menue), karte7 (hangar), karte8 (fortschritt, zusammen,
zusammen_fertig), karte9c (leisten), kartebauen (prtladen, portale), karteneditor (karteneditor, ecken, clipper, patch,
h_kartebauen_status), kartemission (menue), mb2 (h_mb3_speichern), tutgeo (geo_2/3/4), tutorial (h_tut_karte_gespeichert, _pk3),
hilfe2 (h_tut_karte_tuer_1..7, h_tut_update_2..4, h_tut_spielordner_1/3/4/5, h_tour_menue), vis2c (fortsetzen, fortschritt),
dock1 (h_dock_fenster, h_dock_zurueck), Menü-Editor (menue_fremd). Alle Läufe 0 FEHLER bis auf den Menü-Editor-Bildlauf in de
(3), es (2), cs (1): Layout der Sprache („M2 Layout: Reiter Text mit Suchzeile“, „rc608 Leiste: immer nur ein Schritt offen“,
„Diesen Schritt probieren“ nicht ganz sichtbar) - nicht in menue_fremd, nur Bilder dieser Teile; übernommen ist nur menue_fremd.

Breiten: wie bisher, 2526/2538 - bis auf h_tut_karte_tuer_1..7 und h_tut_spielordner_1/3/4/5, die jetzt 2538 statt 2200 breit
sind (die Gruppe nimmt das ganze Fenster auf; die alten Bilder kamen aus einem anderen Lauf mit schwarzem Rand unten). Unter 1920
wie bisher, **Liste für das 1920-Paket**: h_karte8_zusammen_fertig (1120, Fenster „Zur fertigen Karte hinzufügen“),
h_kartebauen_prtladen (376, Dialog „Load .prt“), h_karte9d_shader (1280, siehe unten); h_kartemission_menue genau 1920.

**Nicht übernommen: h_karte9d_shader.** Der Bildlauf karte9d zeigt den Shader-Editor nicht mehr: `fotoTeil` schneidet auf das
Rechteck von `###shaderlive` (60,60-1340,1472), im Foto steht dort aber nur der Karten-Editor (schon in Durchgang 1; die
Glyphen-Prüfung fand dort den Kartenkopf statt „Saves to:“). Das Bild im Handbuch (aus der Arbeitskopie licht, Stufe 9d) zeigt
den Editor - mit „Saves to: Y:/licht/laeufe/hb9d_karte9d_en/einst/import/shaders/bhed9d_test.shader“, also einem Laufpfad. Es
bleibt, bis die Gruppe den Editor wieder ins Bild bringt (vermutlich ein eigenes Fenster/Viewport seit dock1/rc609 T1) - offen für
den Hauptchat. Ebenso h_karte9c_leisten und h_tut_karte_tuer_*: der Tooltip des Knopfs „Menu Editor“ steht im Bild (war schon so).

## 5. m_npc: 367 oder 397 Figuren?

**Befund: Datenstand, kein Filter, kein Fehler.** Die Zahl im NPC-Browser ist die Zahl der NPC-Namen der Spielordner (base und MD
von Movie Duels), deren erster Block ein `playerModel` setzt. Das Handbuchbild `m_npc` zeigte am 03.11. **1262**, am 13.11. **1367**
Figuren (aus git, `979df2fd5` und `91450be56`; 15.11. unverändert). Die Spieldaten von Movie Duels änderten sich dazwischen (pk3 vom
06.-11.11., `Update9.pk3` am 15.11. neu gepackt; darin u. a. `ext_data/npcs/pazaak.npc` vom 09.11.). Heute, unabhängig gezählt:
- `Y:\werkzeuge\rest613\npc_zaehlen.py` (Python, eigene Suchreihenfolge nach FS_PathCmp, COM_ParseExt mit Kommentaren, erster
  Block je Name wie NPC_ParseParms): 35 Archive, 192 .npc-Dateien, 1407 Blöcke, **1369 Figuren mit playerModel**.
- `npc_vergleich.py` bildet daneben die zeilenweise Regel von `parseNpcFile` nach: ebenfalls 1369, keine Namen verschieden.
- Programm (Modus modell, Lauf `r5_modell`): „1369 NPC-Typen im Browser, unabhängig gezählt 1369 aus 192 .npc-Dateien“.
Die „397“ aus der Bildprüfung von TEST1411e ließ sich mit den heutigen Daten und `behaved.cfg.sicher` nicht nachstellen; die
Zahl folgt den installierten Daten und ändert sich mit ihnen.

**Test.** Die Prüfung im Modus modell (`gui/selbsttest_werkzeuge.inc`) verlangte nur „mehr als 20“. Jetzt zählt sie die Figuren
selbst nach den Regeln des Spiels (eigener Tokenizer, nicht `parseNpcFile`) und verlangt Gleichheit mit dem Browser: 16/0 in
`r5_modell`. Das Bild `m_npc` wurde nicht neu aufgenommen (es gehört zum großen Bildlauf; die Zahl hängt an den installierten
Daten).

## 6. Ausnahmen in tools/handbuch/bilder_gleich_erlaubt.txt

Jeder Eintrag angesehen (Bögen `Y:\werkzeuge\rest613\p6\bogen_1..7.png`: das gleiche Bild neben einer abweichenden Sprache;
`gleich_liste.txt`). Erlaubt bleibt nur, was keinen übersetzten Oberflächentext zeigt.

| Datei | gleich | Inhalt | Ergebnis |
|---|---|---|---|
| b_cam_disable_c, b_do_c, b_dowait_c, b_else_c, b_free_c, b_set_c, b_sound_c, b_wait_task_c | je 2-6 Sprachen | Ausschnitt des Skriptbaums: ICARUS-Befehle und Werte (werden nicht übersetzt) | bleibt |
| e_musik_baum, e_use_fx, e_use_level, f_gruppe, g_gang_baum | je 2-5 | Skriptbaum | bleibt |
| k_kampf_an, k_kampf_ende, k_kampf_run, k_sperren_aus, l_aus, p6_pan | je 2-6 | Skriptbaum | bleibt |
| s_lese_gesetzt, s_task_affects, s_task_do (2 Gruppen), s_task_dowait, s_task_task, s_var_free, s_var_set | je 2-5 | Skriptbaum | bleibt |
| h_karte8b_terrain | cs=en | 3D-Ansicht; „SHADER MISSING“ ist die Ersatztextur, die Beschriftung im Bild der Name einer Entity | bleibt |
| h_zl_untertitel | cs=en | Vorschaubild; der Untertitel kommt aus den Spieldaten (englisch in jeder Sprache des Programms) | bleibt |
| k_folgen_blick, t1_ergebnis | cs=en | Vorschaubild ohne Text | bleibt |
| t3_5 | cs=en | Vorschau mit Skript-Reiter „intro.txt“ und Symbolleiste, kein übersetzter Text | bleibt |
| **h_karte_portale** | en=zh | Kamerafeld mit der Zeile „Real-time light: preview (no bounce, no filter)“ - zh hat eine eigene Übersetzung | neu in 6 Sprachen, Eintrag weg |
| **h_tour_spielordner**, **h_tour_update** | en=zh | ganzes Fenster mit Tour - zh zeigte Englisch | neu in 6 Sprachen, Einträge weg |
| **h_weg_abdeckung**, **h_weg_route** | de=zh | Fenster NPC-Wegpunkte - zh zeigte Deutsch | neu in 6 Sprachen, Einträge weg |
| **h_weg_bereich**, **h_weg_pfad** | en=zh | Fenster NPC-Wegpunkte - zh zeigte Englisch | neu in 6 Sprachen, Einträge weg |

Ursache der falschen zh-Bilder: dieselbe wie bei CW-MODELL (der Bildlauf setzte `language=zh` statt `zh-Hans`, das Programm nahm
die Sprache des Systems). Neu mit `SPRACHE=zh-Hans BHED_SPRACHE=zh-Hans`, alle 6 Sprachen, damit die Bilder einer Seite zueinander
passen (die alten zeigten die Oberfläche von vor dem 04.11., z. B. ohne „fs_dirbeforepak“ im Fenster Spielordner).

## Gegenprobe, Lints, ctest

Gegenprobe mit dem Endstand (bau7), `tools/testrunde.py --leerlauf`, Laufordner `build\laeufe_rest613\rg*`
(`Y:\werkzeuge\rest613\gegenprobe2.sh`, je Teil Pool 1, zwei Teile nebeneinander):

| Teil | Läufe | Ergebnis |
|---|---|---|
| A, Direct3D 12 | handbuch 8/0, menueeditor 2788/0, mission1 100/0, modell 16/0, hilfe1 61/0, hilfe2 57/0, tutgeo 25/0, ke_karte 343/0 | 8 grün |
| B, Direct3D 12 | mb_test1411 101/0, mb_ptfix3 14/0, mb_ptstufen 6/0, mb_ptsprung 5/0, mb_ptfix2 7/0, mb_ap9 98/0, mb_ap11 70/0 | 7 grün |
| C, Direct3D 11 (`BHED_D3D12=0`) | modell 15/0, mb_test1411 100/0, mb_pt 42/0, ke_karte 327/0, mission1 99/0 | 5 grün |
| ke_licht allein (Zeitmessung) | 154/0 | grün (unter Last zuvor p99 91 ms) |

Vor der Entscheidung A schon grün (bau5, Gruppen ohne Handbuch- oder Menü-Editor-Fotos, seitdem unverändert): ke_stufe8,
ke_befehle, ke_bau, ke_grund, ruhen, editorportal_tester, mb_pt, mb_ptfix. In der Runde stehen Pfade in Bildern nur als
übersprungen (`BHED_HB_TESTRUNDE=1`, z. B. hilfe2 20) - ihre Bilder gehen nicht ins Handbuch.

Lints (`Y:\werkzeuge\rest613\lints.txt`): wie in rc613 bis auf die Reste aus E2 in der Basis 49feba89a (lint_i18n 1:
`BzLeisteAufHint` unbenutzt; lint_portability: zwei Stellen in `tests/modell_werkzeugleiste.cpp`) - nur gemeldet. Mein Fund
`tests/kartelizenz.cpp` (`<cstddef>`) behoben (100 -> 99). `gen_handbuch.py --pruefen` ok, lint_bildvergleich ok.

ctest einmal voll mit Wächter (`Y:\werkzeuge\rest613\ctest_waechter.py`: Bau aller Ziele, 0 Warnungen, dann `ctest -j32`):
**286/286 bestanden**, 230 s, kein Hänger (Log `Y:\werkzeuge\rest613\ctest_j32.log`).

## Changelog

## English

- Painting: after discarding painted changes and loading a model again outside the Painting area, the model no longer counts as unsaved - closing its tab or quitting asked again, and the tab showed the unsaved dot.
- Release page and guide ("Install and update"): the download is described as checked against SHA256SUMS.txt; a signature is only mentioned when the release is really signed and the starter checks it.
- Guide: the Chinese pictures of the waypoint window, the portal camera and two tutorials show the Chinese interface; the picture of "Build for the game" (Animate figure) no longer shows a folder of the test run. 46 further pictures of the map editor, the tutorials, the window layout and the menu editor no longer show folders of the test run or of the user (for example under "Recent missions" on the start page).
- Third-party list: meshoptimizer 1.3 (MIT) and G2C (GPL v2) are named in the README and in THIRD-PARTY.md.

## Deutsch

- Painting: Nach dem Verwerfen gemalter Änderungen und erneutem Laden eines Modells außerhalb des Bereichs Painting gilt das Modell nicht mehr als ungespeichert - Schließen des Reiters und Beenden fragten noch einmal, und der Reiter zeigte den Punkt für Ungespeichertes.
- Release-Seite und Handbuch („Installieren und aktualisieren“): Der Download wird als gegen SHA256SUMS.txt geprüft beschrieben; eine Signatur wird nur genannt, wenn das Release wirklich signiert ist und der Starter sie prüft.
- Handbuch: Die chinesischen Bilder des Wegpunkte-Fensters, der Portalkamera und zweier Tutorials zeigen die chinesische Oberfläche; das Bild zu „Für das Spiel bauen“ (Figur animieren) zeigt keinen Ordner des Testlaufs mehr. 46 weitere Bilder des Karten-Editors, der Tutorials, der Fensteranordnung und des Menü-Editors zeigen keine Ordner des Testlaufs oder des Benutzers mehr (etwa unter „Zuletzt bearbeitet“ auf der Startseite).
- Fremdsoftware: meshoptimizer 1.3 (MIT) und G2C (GPL v2) stehen in der README und in THIRD-PARTY.md.

## 中文

- 绘制:在放弃绘制的更改并在“绘制”区域之外重新加载模型后,模型不再被视为未保存——此前关闭其选项卡或退出时会再次询问,选项卡也会显示未保存的圆点。
- 发布页面和手册(“安装与更新”):下载被描述为根据 SHA256SUMS.txt 进行校验;只有当发布确实已签名且启动器会校验签名时,才会提到签名。
- 手册:路径点窗口、传送门摄像机和两个教程的中文图片现在显示中文界面;“为游戏生成”(角色动画)的图片不再显示测试运行的文件夹。另有 46 张地图编辑器、教程、窗口布局和菜单编辑器的图片不再显示测试运行或用户的文件夹(例如起始页“最近的任务”中)。
- 第三方软件:README 和 THIRD-PARTY.md 中列出了 meshoptimizer 1.3 (MIT) 和 G2C (GPL v2)。

## 日本語

- ペイント: ペイントの変更を破棄し、ペイント領域以外でモデルを再度読み込んだ後、そのモデルは未保存とは見なされなくなりました - これまではタブを閉じるときや終了時に再度確認され、タブに未保存の点が表示されていました。
- リリースページとガイド (「インストールと更新」): ダウンロードは SHA256SUMS.txt で確認されると説明され、署名はリリースが実際に署名され、スターターがそれを確認する場合にのみ記載されます。
- ガイド: ウェイポイント ウィンドウ、ポータル カメラ、2 つのチュートリアルの中国語の画像が中国語の画面を表示するようになりました。「ゲーム用にビルド」(フィギュアをアニメート) の画像にテスト実行のフォルダーが表示されなくなりました。さらにマップエディター、チュートリアル、ウィンドウ配置、メニューエディターの画像 46 枚にも、テスト実行やユーザーのフォルダー (スタートページの「最近のミッション」など) が表示されなくなりました。
- サードパーティ: meshoptimizer 1.3 (MIT) と G2C (GPL v2) を README と THIRD-PARTY.md に記載しました。

## Español

- Pintura: tras descartar los cambios pintados y volver a cargar un modelo fuera del área Painting, el modelo ya no cuenta como no guardado; antes, cerrar su pestaña o salir volvía a preguntar y la pestaña mostraba el punto de cambios sin guardar.
- Página de la versión y guía («Instalar y actualizar»): la descarga se describe como comprobada con SHA256SUMS.txt; la firma solo se menciona cuando la versión está realmente firmada y el iniciador la comprueba.
- Guía: las imágenes en chino de la ventana de waypoints, de la cámara de portal y de dos tutoriales muestran la interfaz en chino; la imagen de «Crear para el juego» (Animar figura) ya no muestra una carpeta de la ejecución de prueba. Otras 46 imágenes del editor de mapas, los tutoriales, la disposición de ventanas y el editor de menús ya no muestran carpetas de la ejecución de prueba ni del usuario (por ejemplo, en «Misiones recientes» de la página de inicio).
- Software de terceros: meshoptimizer 1.3 (MIT) y G2C (GPL v2) figuran en el README y en THIRD-PARTY.md.

## Čeština

- Malování: po zahození namalovaných změn a novém načtení modelu mimo oblast Painting už model neplatí za neuložený - zavření jeho karty a ukončení se dříve ptaly znovu a karta ukazovala tečku neuložených změn.
- Stránka vydání a příručka („Instalace a aktualizace“): stažení je popsáno jako ověřené proti SHA256SUMS.txt; podpis se zmiňuje jen tehdy, když je vydání skutečně podepsané a spouštěč ho ověřuje.
- Příručka: čínské obrázky okna navigačních bodů, kamery portálu a dvou tutoriálů ukazují čínské rozhraní; obrázek „Sestavit pro hru“ (Animovat postavu) už neukazuje složku testovacího běhu. Dalších 46 obrázků editoru map, tutoriálů, rozložení oken a editoru menu už neukazuje složky testovacího běhu ani uživatele (například v „Poslední mise“ na úvodní stránce).
- Software třetích stran: meshoptimizer 1.3 (MIT) a G2C (GPL v2) jsou uvedeny v README a v THIRD-PARTY.md.
