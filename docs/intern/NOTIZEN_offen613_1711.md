# Notizen OFFEN613 (17.11.): offene Funde aus REST613

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_offen613.md` (Herkunft: Abschnitt „Offen“ der Meldung von REST613,
`NOTIZEN_rest613_1711.md`, dazu ein Fund des Hauptchats zu Punkt 2). Basis karte1 = 8f55cf4e3 (rc613 + E2 + REST613), Zweig
`p_offen613`, Worktree `Y:\p_dx12`. Werkzeuge, Läufe, Fotos: `Y:\werkzeuge\offen613` (Übergabe `UEBERGABE.md`), Laufordner
`Y:\p_dx12\build\laeufe_offen613`. Das alte Programm (8f55cf4e3) für die Rot-Läufe: `Y:\werkzeuge\offen613\alt_8f55`.

Bauten: A = nur die neuen Prüfungen und Diagnosen (Rot-Stand für Punkt 1 und 2), B = alle Behebungen.

## 1. h_karte9d_shader: Shader-Editor im Foto leer

**Befund: Fotofehler, kein Programmfehler.** Der Shader-Editor (live) öffnet beim ersten Mal bei 60,60 in 640 x 720 mal
Oberflächenmaßstab (`shaderEditorZeichnen`, `ImGuiCond_FirstUseEver`). Im Bildlauf (Hauptfenster 2538 x 1472, Oberfläche 2) ist er
1280 x 1440 groß und reicht bis 1500, über den unteren Rand des Hauptfensters. Seit dock1 (`ImGuiConfigFlags_ViewportsEnable`) gibt
ImGui einem Fenster, das nicht ganz im Hauptfenster liegt, ein eigenes Windows-Fenster. Das Foto (`render::fotoAnfordern`) liest
nur den Grafikpuffer des Hauptfensters - an der Stelle des Editors stand dort der Karten-Editor. `hb::fensterRect` gab das Rechteck
richtig zurück (auf das Hauptfenster beschnitten: 60,60-1340,1472, darum 1280 x 1412 wie im alten Bild).

**Sieht der Nutzer ihn?** Ja. Neue Prüfung `hb::fensterZeichnet` (im Bildlauf karte9d und in der Stufe 9d/4 des Karten-Editors,
`ke_karte`): Liegt das Fenster in einem eigenen Windows-Fenster, wird dessen fertiges Bild aus der Swapchain gelesen
(`render::viewportBild`). Bau A, Lauf `p1_rot_karte9d_en`: „Shader-Editor (live) - Fenster 60,60 1280x1440, eigenes Fenster
(Windows-Fenster sichtbar), Hauptfenster 2538x1472 … eigenes Windows-Fenster 1280x1440 (ImGui 1280x1440), 1522 Farben - zeichnet“.
Ein Nutzer mit kleinerem Fenster sieht den Editor also als eigenes Fenster über dem Hauptfenster, mit Inhalt; mit größerem Fenster
im Hauptfenster.

**Behebung (Foto).**
- `hb::fotoTeil`: Steht im Ausschnitt ein eigenes Windows-Fenster (`hb::eigeneFensterIm`), entsteht das Bild mit
  `render::fotoMitFensternAnfordern` (rc609 T1, die Bilder der Tabs als Fenster): die eigenen Fenster aus ihren eigenen
  Grafikpuffern an ihrer Stelle über dem Hauptfenster - so, wie der Nutzer sie sieht. Das Protokoll nennt sie („Foto … mit den
  eigenen Fenstern im Ausschnitt: [Shader editor (live) …]“).
- Der Text eines Fotos (`render::fotoText`, REST613) enthält nur noch die Glyphen der Fenster, die im Foto stehen
  (`bildtext::lesen(nurHaupt)`): ohne eigene Fenster nur das Hauptfenster. So liest `hb::bildOhneLaufpfad` genau den Text des Bilds.
- Neue Prüfung `hb::bildZeigt`: h_karte9d_shader zeigt den Editor - im Text des Bilds stehen „Saves to:“ (übersetzt),
  „textures/bhed9d/nebel“ und „fogparms“.

**Rot/Grün.** Rot (Bau A, `p1_rot_karte9d_en` 3/2): „Handbuch: h_karte9d_shader zeigt den Shader-Editor (live)“ FEHLER, im Bild
stand der Karten-Editor („Events|ission|Model|p Editor|…|X:/s…“), es fehlten „Saves to:“, „textures/bhed9d/nebel“, „fogparms“.
Grün (Bau B, `g1_hb_karte9d_en` 5/0): „Foto h_karte9d_shader mit den eigenen Fenstern im Ausschnitt: [Shader editor (live) …]“,
„zeigt den Shader-Editor (live)“ OK; das Bild zeigt den Editor mit „Saves to: W:/einst/import/shaders/bhed9d_test.shader“
(Laufwerk des Laufs statt `Y:/licht/laeufe/…`), 1280 x 1412 wie bisher (`Y:\werkzeuge\offen613\p1_gruen_en.png`).

**Bild.** h_karte9d_shader neu in 6 Sprachen (Bau C, `g3_hb_karte9d_<sprache>` je 5/0, Werkzeug `bildlauf.py`), angesehen
(`Y:\werkzeuge\offen613\p1_bogen_6.png`: Titel und Knöpfe übersetzt, „Saves to / Speichert nach / 保存到 / 保存先 / Guarda en /
Ukládá do: X:/ bzw. W:/einst/import/shaders/bhed9d_test.shader“), übernommen. Breite 1280 wie bisher - bleibt auf der Liste für das
1920-Paket.

**Lücke der Prüfung.** Abgleich der 863 Namen in `handbuch/bilder/en` gegen alle Fotos der 76 Läufe von REST613, Durchgang 2
(`build\laeufe_rest613\scan2_*\fotos`, Bildfolgen `a_<name>_NN` als `a_<name>`): 73 Bilder entstehen in keinem dieser Läufe
(`Y:\werkzeuge\offen613\p1_ohne_lauf.txt`).

| Bild | Herkunft | Ergebnis |
|---|---|---|
| i_* (62 Symbole) | Ausschnitte aus `ikonen.bmp` des großen Laufs (`bilder.py`, Liste `ikonen.txt`); der Bogen ist ein Foto des Laufs `handbuch` und wird dort geprüft | kein Text: je ein Symbol 56 x 56 |
| a_k_pilot_stand, a_k_setzen_stand, a_k_timen_stand, a_kamera_stand, a_roff_stand | das mittlere Bild der Bildfolge `a_<name>_NN` des großen Laufs (`bilder.py`, Zeile 250); jedes Bild der Folge prüft der Lauf | aus geprüften Fotos |
| h_patchlicht_an, h_patchlicht_aus | Modus patchlicht, `fotoSichern` des Kamerabilds (`gen_handbuch.py`: `NEUTRALE_BILDER`, „Kamerabilder ohne Oberfläche“) | kein Text: nur die 3D-Ansicht, angesehen |
| h_starter_laden, h_starter_delta | `tools/handbuch/starter_bilder.py`: der Starter im Fotomodus bei 40 % des Ladens gegen einen Testserver | zeigt nur Fassung und Megabyte („Downloading the update to rc614 …“, „62.9 / 131.0 MB“, „Start without updating“), kein Feld mit Pfad; angesehen |
| geschuetz_feuer | Modus geschuetze mit `BHED_GESCHUETZ_BILD=1`, `hb::fotoTeil` (prüft seit REST613 jedes Bild) - aber in keinem Bildlauf, also nie vom Laufwerk aus | **neu aufgenommen** in 6 Sprachen (Werkzeug, `modus:geschuetze`, Laufwerk; `g4_modus_geschuetze_*` je 2/0, kein Pfad). Der Ausschnitt (oberste 1150 Punkte) zeigt Reiter mit Dateinamen, Entity-Liste, 3D-Ansicht, Skriptablauf - kein Feld mit Ordner. **Nicht übernommen:** die neuen Bilder sind in der 3D-Ansicht deutlich dunkler als die alten (rc608, Licht der Szene; nicht Gegenstand dieses Auftrags, Bögen `p1_geschuetz_bogen.png`, `p1_geschuetz_alt_neu.png`) - offen für den Hauptchat |
| menue_start_oeffnen | Modus menueloeschen, `foto()` - las bis jetzt keine Prüfung (nur Modus handbuch/menueeditor und h_*) | **neu aufgenommen und übernommen** in 6 Sprachen (`modus:menueloeschen`, je 109/0; Inhalt wie bisher, 2538 x 1472 statt 1444 hoch - Fenster des Modus); `hb::handbuchBild` prüft jetzt in jedem Modus jedes Foto, das es unter `handbuch/bilder/en` gibt |

## 2. Programm in der Wurzel eines Laufwerks

**Ursache.** `platform::executableDirectory()` schnitt den Pfad der .exe beim letzten Trenner ab: für `X:\jkstudio.exe` „X:“.
Ohne Trenner ist das der aktuelle Ordner auf X:; `std::filesystem` macht aus „X:“ / „datei“ den laufwerksrelativen Pfad „X:datei“.

Alle Aufrufer (`git grep -n "executableDirectory()"`, 98 Stellen):

| Art | Stellen | mit „X:“ (bis OFFEN613) | mit „X:\“ |
|---|---|---|---|
| `fs::path` / `utf8Pfad(…) / name` | `ke::ordnerAbsolut` (app_karte.cpp), Marke `neustart_angekommen.txt` (main_win32.cpp), `tempOrdner` (app_karte_echtlicht.cpp, Rückfall), Selbsttests (Menü-Editor, karte3bis5, karte6, fix612) | **falsch**: „X:../../Academy“, „X:neustart_angekommen.txt“, „X:projekt_probe“ (REST613, M5b) | richtig |
| `mitSchraeg(…)` + „/“ falls fehlt | q3map2-Aufruf, Bauvariablen (app_karte_bau/bsp/rueck/zusammen), `q3map2Pfad` (echtlicht) | richtig („X:/“) | richtig („X:/“, kein zweiter Trenner) |
| Text + `"\\datei"` / `"/datei"` im Programm | `handbuchOeffnen`, Sicherungsordner (app.cpp), Protokoll (main_win32.cpp), `handbuchOrdner` (tour.cpp) | zufällig richtig | doppelter Trenner, steht in Meldung, Protokoll und Browser-Aufruf - **umgestellt auf `bhed::imOrdner`** |
| Text + `"\\datei"` in Selbsttests, `wache_win32.cpp` | 70 Stellen, nur Dateizugriffe | zufällig richtig | doppelter Trenner, nur an Windows-Dateifunktionen: Windows liest „X:\\datei“ als „X:\datei“ (Normalisierung der Pfade; ctest: dieselbe Datei) |

**Behebung an einer Stelle.** Die Regel steht in `include/bhed/programmordner.h` (ohne Windows-Aufruf, ctest):
`bhed::ordnerVon(pfad)` - alles vor dem letzten Trenner; bleibt davor nur eine Laufwerksangabe („X:“, „\\?\X:“), gehört der Trenner
dazu („X:\“, wie `fs::path::parent_path`; „\\?\X:“ allein wäre das Gerät). `executableDirectory()` nimmt sie. Für die vier Aufrufer
im Programm, die Text verbinden und deren Pfad jemand sieht oder ein anderes Programm bekommt: `bhed::imOrdner(ordner, name)` (genau
ein Trenner). Der Umweg von REST613 im Selbsttest M5b (`executablePath().parent_path()`) ist wieder `executableDirectory()`.

**Rot/Grün.**
- ctest `programmordner` (neu, `tests/programmordnertest.cpp`): Wurzel (\ und /), normaler Ordner, tief, langer Pfad über
  MAX_PATH mit \\?\, Wurzel mit \\?\, UNC (Freigabe, Ordner, \\?\UNC), ohne Trenner; je Fall der Ordner, `ordner / datei` absolut und
  neben der .exe, Spielordner `../../Academy` absolut, `ordner + "\\datei"` dieselbe Datei; dazu `imOrdner`. Rot (Regel bis
  OFFEN613): **36 OK, 11 FEHLER** (`Y:\werkzeuge\offen613\p2_ctest_rot.txt`: „X:\jkstudio.exe -> "X:"“, „X:neustart_angekommen.txt
  ist absolut“, „X:..\..\Academy ist absolut“, „\\?\X:\jkstudio.exe -> "\\?\X:"“). Grün (Bau B): **53 OK, 0 FEHLER**
  (`p2_ctest_gruen.txt`, dazu 6 Fälle `imOrdner`).
- Selbsttest vom Laufwerk aus: jeder Bildlauf im Modus handbuch beginnt mit „Programmordner: Pfade daneben sind absolut, auch in der
  Wurzel eines Laufwerks“ (`programmordnerAbsolut`, prüft die Marke und `ke::ordnerAbsolut("../../Academy")`). Rot (Bau A,
  `p1_rot_karte9d_en`, X:\jkstudio.exe): „Programmordner "X:" (Wurzel eines Laufwerks), daneben "X:neustart_angekommen.txt",
  Spielordner ../../Academy -> "X:../../Academy/"“ FEHLER. Grün (Bau B/C): jeder Bildlauf dieses Auftrags, etwa
  `g1_hb_karte9d_en`: „Programmordner "W:\" (Wurzel eines Laufwerks), daneben "W:\neustart_angekommen.txt", Spielordner
  ../../Academy -> "W:/Academy/"“ OK; `g1_hb_zeitleiste1_en` ebenso mit X:\.
- Doppelte Trenner, belegt mit Läufen aus der Wurzel eines Laufwerks: alle Bildläufe dieses Auftrags (Handbuch-Gruppen, Menü-Editor
  mit M5b und dem Umweg von REST613 zurückgenommen, menueloeschen, geschuetze, je bis zu 6 Sprachen) starten `X:\jkstudio.exe` bzw.
  `W:\jkstudio.exe`; keiner meldet einen FEHLER (Abschnitt Gegenprobe).

## 3. hb_zeitleiste1: md_am_sith nicht anklickbar

**Befund: Fehler im Testablauf, kein Datenstand, kein Filter.** md_am_sith gibt es (`MD\MD_Missions_Ep3.pk3`,
`maps/md_am_sith.bsp`, unabhängig mit Python aus dem Archiv gelesen); im Foto des roten Laufs steht es in der Liste. Die Gruppe öffnet
„Load mission“ mit `assets1.pk3` des eingerichteten Spielordners: die Missionen des ganzen Spiels (base und MD, 285 Karten), die die
Hintergrundsuche nach und nach liest. Der Schritt wartete nur, bis md_am_sith in `g_app->missions` stand, und rollte dann mit der Maus
über der Liste zehnmal je drei Rasten (`waehleInListe`). Neue Karten stehen bis zum Ende der Suche in der Reihenfolge des Lesens unten,
und mit der Maus über der Liste ordnet sie sich auch danach nicht (TEST1411e, damit nichts unter der Maus springt). md_am_sith lag
weiter unten als zehn Rollschritte („auch nach dem Rollen nicht da“); erst nach dem Fehlschlag (Maus weg) ordnete sich die Liste.
Seit TEST1411e (15.11.) so, darum schon vor REST613. Dasselbe Muster hatten mission1 („Drehen“: neun der zehn Versuche nötig),
zeitleiste0 und zeitleiste1.

**Behebung (Test).** `missionsliste::waehle` (selbsttest_programm.inc): die Maus weg von der Liste, warten bis die Suche fertig und
die Liste geordnet ist, den Namen ins Filterfeld (wie ein Nutzer, der eine Karte unter 285 sucht), dann klicken. Genommen in
hb_zeitleiste1, mission1 („Drehen“), zeitleiste0, zeitleiste1.

**Rot/Grün.** Rot (altes Programm 8f55cf4e3, `p3_rot_zeitleiste1_en`): 2 OK, 6 FEHLER („Liste: "md_am_sith" auch nach dem Rollen
nicht da“, danach geladen/Figuren/Kamerabilder/Aufnahme-Hinweis/Laufanimation). Grün (Bau B, `g1_hb_zeitleiste1_en`): **5 OK,
0 FEHLER** - „md_am_sith in der Auswahl, Suche fertig und geordnet nach 501 Bildern“, Filter, Klick, „geladen nach 0 Bildern“.
mission1, zeitleiste0 und zeitleiste1 laufen in der Gegenprobe.

Die Bilder h_zeitleiste, h_zl_* bleiben (der Fund betrifft nur den Weg zur Szene; REST613 hat sie angesehen, kein Pfad).

## 4. Menü-Editor-Bildlauf: Layout-FEHLER in de (3), es (2), cs (1)

Rot = die Läufe aus REST613 mit demselben Programm (`build\laeufe_rest613\p4_menue_de|es|cs`). Ursachen aus den Fotos und den
Zeilen „… ist N Punkte zu schmal“ (jkstudio.log):

| Sprache | Fund | Ursache | Art |
|---|---|---|---|
| de | „M2 Layout: Reiter Text mit Suchzeile - keine Spalte abgeschnitten“ (`##textseite` 5 Punkte zu schmal) | Filterzeile der Probleme „Fehler 0 / Warnungen 0 / Hinweise 0“ fest in einer Zeile (`SameLine`) - „Hinweise 0“ läuft über den Rand | läuft über |
| es | dieselbe Prüfung (`##textseite` 48, `##codeBereich` 19 zu schmal) | dieselbe Filterzeile („Sugerencias 0“, 48); der Knopf „Reemplazar todo en todos los documentos abiertos“ ist allein in seiner Zeile breiter als die Spalte (19) | läuft über |
| de | „rc608 Leiste: immer nur ein Schritt offen“, danach „Diesen Schritt probieren“ nicht gefunden | Der geöffnete Schritt 3 („Bewegen und skalieren“) reicht unter den Rand der Spalte: die Auslöser brechen in drei Zeilen um, „Dann, von oben nach unten / Auf der Fläche probieren“ in zwei; seine letzten Felder und der Knopf liegen unter dem sichtbaren Teil | abgeschnitten (unten) |
| es, cs | „Probar este paso“ / „Vyzkoušet tento krok“ nicht ganz sichtbar | dasselbe, der Knopf halb unter dem Rand | abgeschnitten (unten) |

(Im Bildlauf zählen Prüfungen nicht - aber das nächste Bild „nach einem Fehlschlag im selben Teil“: menue_reiter_properties,
menue_leiste_transition, menue_leiste_probe.)

**Behebung (wie die Oberfläche es sonst macht).**
- Filterzeile der Probleme: bricht um wie die Suchzeile darüber (`daneben`, seit uebersetzung1/rc608).
- Knopf „Replace All in All Opened Documents“: `knopfInZeile` - passt er auch allein nicht in die Zeile, so breit wie die Zeile, Text
  mit „…“ gekürzt (`RenderTextEllipsis`, wie die Zusammenfassung zugeklappter Gruppen), der Tooltip nennt ihn ganz; der Selbsttest
  findet ihn weiter unter dem ganzen Text.
- Ein eben geöffneter Schritt (Klick auf seinen Kopf) rollt ganz ins Bild (`ScrollToRect`, wie die Liste „Add step“ beim Öffnen);
  passt er nicht ganz, steht sein Kopf oben.
- `spaltenGanz` nennt zusätzlich, was über den Rand ragt (Beschriftungen der Elemente).

**Rot/Grün im Bildlauf je Sprache** (Werkzeug `bildlauf.py`, Gruppe `menue`, Laufwerk X:/W:):

| Sprache | Rot (REST613, 8f55cf4e3) | Bau B (Schritt einmal gerollt) | Bau C (Endstand) |
|---|---|---|---|
| de | 579/3 | 580/2 - Filterzeile grün; Schritt nur 8 Punkte gerollt, „Diesen Schritt probieren“ weiter unter dem Rand | **582/0** („Liste 287..1234, gerollt 70 von 208, Knopf bei 1181..1213“) |
| es | 581/2 | - (abgebrochen) | **582/0** (gerollt 32 von 170) |
| cs | 582/1 | - | **582/0** |
| en, zh-Hans, ja | 582/0 | **582/0** (der Schritt passt, nichts gerollt) | - |

Warum einmal Rollen nicht reichte: Im ersten Bild nach dem Öffnen ist die Karte noch nicht so hoch wie danach; `ScrollToRect` rollte
nur bis zu ihrem damaligen Ende (8 von gut 70 Punkten). Jetzt rollt die Liste Bild für Bild, bis die Karte ganz zu sehen ist
(höchstens 20 Bilder, das Mausrad bricht ab).

**Bilder.** Betroffen ist im Handbuch nur `menue_reiter_text` in de und es (Filterzeile umgebrochen, es: Knopf mit „…“); neu
übernommen und angesehen. In cs, en, zh, ja unverändert (Unterschied nur die Statuszeile). `menue_leiste_transition` und
`menue_leiste_probe` sind keine Handbuchbilder. Andere Menü-Bilder weichen in **allen** Sprachen gleich ab (Videobild der Fläche,
z. B. `menue_leiste_text`, `menue_video_dialog`) - unabhängig von diesem Fund, nicht übernommen.

## 5. Reste aus E2 (Lints)

- `lint_i18n`: `BzLeisteAufHint` („Show the toolbar (T)“) war der Tooltip des eingeklappten Streifens der Werkzeugleiste (AP4). E2
  (e1ad84874) ersetzte ihn durch `E2StreifenHint` („Click: show the toolbar (T). Drag to the right: pull it out …“) - der neue Text
  enthält den alten ganz, der Selbsttest E2 prüft ihn. Keine andere Stelle zeigt die Leiste (Menü View: `BzWerkzeugleiste` mit eigenem
  Hinweis). Entfernt aus `tools/i18n_ap4.py`, `include/bhed/i18n.h` und `src/i18n.cpp` neu erzeugt (`gen_i18n.py`).
- `lint_portability`: `tests/modell_werkzeugleiste.cpp` bindet `<cstddef>` ein (`std::size_t`), der Kommentar in Zeile 202 nennt das
  japanische Beispiel in ASCII statt in den Schriftzeichen (der Text selbst steht als `\x`-Folge im Code).
- Lint-Stand (`Y:\werkzeuge\offen613\lints.txt`): wie in rc613 bzw. REST613 bis auf diese Funde - `lint_i18n` ok (vorher 1),
  `lint_portability` 97 (REST613: 99, die zwei E2-Stellen weg); unverändert aus rc613: `lint_efxflags` (keine Flagtabelle),
  `lint_fremdprogramm` (tools/kartenpruefung.py taskkill), `lint_pruefcodes` 11. Rot: REST613 `lints.txt` (i18n 1, portability 99).

## 6. Bildlauf-Skript nachziehen

`JKStudio_Uebergabe\skripte\ab\bilder.sh` (rc607) lief mit einem Laufordner unter `Y:\karte\laeufe` ohne eigenes Laufwerk, setzte
`BHED_MISSIONEN` nur im großen Lauf und verwies auf das Scratchpad `af9c…` unter %TEMP% (`lauf.py`, `auswahl.py`, `namen_*.txt`,
`behaved_jaorig.cfg`; Speicheroptimierung leert TEMP).

**Neu: Werkzeug im Repo `tools/handbuch/bildlauf.py`** (ohne private Pfade): je Lauf ein Laufordner, der für die Dauer des Laufs ein
eigenes Laufwerk ist (`subst`, `--laufwerke X: W:`, je Laufwerk ein Lauf zur Zeit, höchstens zwei Programme), `BHED_MISSIONEN` und
`BHED_HB_ZIEL` in **jedem** Lauf auf diesem Laufwerk, Leerlauf-Priorität (Kindprozesse erben sie), Speichergrenze 8 GB und Zeitgrenze
(beendet nur den eigenen Prozessbaum), ein eigener Portbereich der Bau-Überwachung je Lauf (`BHED_BAU_PORT`, derselbe Mutex wie
`tools/testrunde.py` - zwei Läufe, die Karten bauen, stören sich nicht), danach `bilder.py` je Sprache. Gruppen `handbuch`,
`hb:<name>`, `mb:<name>`, `menue`, `m7`, `dock1`, `tabfenster`, `modus:<modus>`. Spiel- und Testdaten aus der Umgebung oder `--var`.
Ein belegtes Laufwerk wird nicht angefasst (nur das selbst angelegte wird wieder gelöst).

`skripte\ab\bilder.sh` ist jetzt ein dünner Aufruf des Werkzeugs mit den Pfaden dieses Rechners (Spielordner, Testdaten,
Einstellungen unter `Y:\werkzeuge`); die alte Fassung liegt in `Y:\werkzeuge\offen613\bilder_alt_rc607.sh`. `tools/handbuch/LIESMICH.md`
(„Laufordner“) beschreibt das Werkzeug; ein `skripte\ab\LIESMICH` gibt es nicht. Alle Bildläufe dieses Auftrags liefen über
`bilder.sh` und das Werkzeug (g1, g2, g3, g4, g11: 37 Läufe). Beim Benutzen gefunden und behoben: `bilder.py` braucht Pillow aus dem
Benutzerordner von Python (ohne `-I` aufrufen); `--laufwerke`/`--sprachen` nehmen mehrere Werte, darum `--` vor den Gruppen.

## Gegenprobe, Lints, ctest

Bildläufe (Laufwerk, über das Werkzeug), Endstand Bau C wenn nicht anders genannt:

| Lauf | Ergebnis |
|---|---|
| hb:karte9d, 6 Sprachen (D3D12) | je 5/0 |
| hb:karte9d en unter Direct3D 11 (`BHED_D3D12=0`, `g11_…`) | 4/0 - Editor als eigenes Fenster im Bild (D3D11-Weg von `fensterInsFoto`), 1522 Farben |
| hb:zeitleiste1 en (Bau B) | 5/0 |
| menue de, es, cs | je 582/0; en, zh-Hans, ja (Bau B) je 582/0 |
| modus:menueloeschen, 6 Sprachen | je 109/0 |
| modus:geschuetze, 6 Sprachen (mit und ohne `BHED_GESCHUETZ_BILD`) | je 14/0 bzw. 2/0 |

Gegenprobe `tools/testrunde.py --leerlauf` (`Y:\werkzeuge\offen613\gegenprobe.sh`, Teile A und B nebeneinander, je Pool 1;
Laufordner `build\laeufe_offen613\rg*`):

| Teil | Läufe | Ergebnis |
|---|---|---|
| A, Direct3D 12 | ke_karte 344/0 (neu: Shader-Editor zeichnet), menueeditor 2788/0, handbuch 9/0, hilfe1 61/0, hilfe2 57/0, tutgeo 25/0, dock1 100/0 | 7 grün |
| B, Direct3D 12 | mission1 100/0, 1 2639/0, zeitleiste0 6/0, menueloeschen 109/0, tabfenster 23/0, pruefung 25/0; zeitleiste1 101/1 | 6 grün, 1 rot (s. u.) |
| C, Direct3D 11 (`BHED_D3D12=0`) | ke_karte 328/0, menueeditor 2787/0, handbuch 8/0, dock1 99/0, tabfenster 22/0, mission1 99/0 | 6 grün |

zeitleiste1 rot: „academy1_intro - Filmdurchgang ohne längere Bilder“ (Zeitprüfung: Bildzeit beim Filmdurchgang höchstens 1,5-mal
+ 4 ms der ruhigen). Nicht aus OFFEN613: allein wiederholt ebenso rot (`rgZ_`, 13,3 gegen 5,3 ms), und das alte Programm 8f55cf4e3
ist allein genauso rot (`rgZalt_`, 25,9 gegen 10,5 ms) - die Prüfung hängt an der Last des Rechners (fremde MSBuild-Knoten, der Rechner
wird nebenher benutzt). Der Teil md_am_sith (Punkt 3) lief in allen drei Läufen durch („Suche fertig und geordnet nach 0 Bildern“). Offen für den
Hauptchat (Zeitmessung in Ruhe).

Lints (`Y:\werkzeuge\offen613\lints.txt`, Endstand): gegen REST613 nur `lint_i18n` ok (vorher 1) und `lint_portability` 97 (vorher
99), sonst gleich (Punkt 5). `gen_handbuch.py --pruefen` ok, `lint_bildvergleich` ok.

ctest einmal voll mit Wächter (`Y:\werkzeuge\offen613\ctest_waechter.py`: Bau aller Ziele, 0 Warnungen, dann `ctest -j32`):
**287/287 bestanden** (REST613 286 + `programmordner`), 199 s, kein Hänger (Log `Y:\werkzeuge\offen613\ctest_j32.log`).

## Changelog

## English

- JK Studio directly in the root of a drive (for example unpacked onto a USB stick): paths next to the program are now complete - a relative game folder of the map editor (such as `../../Academy`), the log and the backups no longer depend on the current folder of that drive ("X:../../Academy" before).
- Menu editor: in a narrow column the problem filters (Errors, Warnings, Hints) wrap to the next line instead of running over the edge, and "Replace All in All Opened Documents" is shortened with "…" (the tooltip shows the whole text). A step you open in the Events tab scrolls fully into view.
- Guide: the picture of the live shader editor shows the editor again; its "Saves to" line no longer shows a folder of the test run.

## Deutsch

- JK Studio direkt in der Wurzel eines Laufwerks (etwa auf einen USB-Stick entpackt): Pfade neben dem Programm sind jetzt vollständig - ein relativer Spielordner des Karten-Editors (wie `../../Academy`), das Protokoll und die Sicherungen hängen nicht mehr vom aktuellen Ordner dieses Laufwerks ab (vorher „X:../../Academy“).
- Menü-Editor: In einer schmalen Spalte brechen die Filter der Probleme (Fehler, Warnungen, Hinweise) in die nächste Zeile um, statt über den Rand zu laufen, und „Alle ersetzen in allen offenen Dokumenten“ wird mit „…“ gekürzt (der Tooltip zeigt den ganzen Text). Ein Schritt, den man im Reiter Ereignisse öffnet, rollt ganz ins Bild.
- Handbuch: Das Bild des Shader-Editors (live) zeigt wieder den Editor; seine Zeile „Speichert nach“ zeigt keinen Ordner des Testlaufs mehr.

## 中文

- 将 JK Studio 直接放在驱动器根目录(例如解压到 U 盘)时:程序旁的路径现在是完整的——地图编辑器的相对游戏文件夹(如 `../../Academy`)、日志和备份不再取决于该驱动器的当前文件夹(此前为“X:../../Academy”)。
- 菜单编辑器:在较窄的栏中,问题筛选(错误、警告、提示)会换到下一行,而不再超出边缘;“在所有打开的文档中全部替换”会用“…”缩短(工具提示显示完整文字)。在“事件”选项卡中打开的步骤会完整滚动到视图内。
- 手册:实时着色器编辑器的图片重新显示编辑器;其“保存到”一行不再显示测试运行的文件夹。

## 日本語

- JK Studio をドライブのルートに直接置いた場合 (USB メモリに展開した場合など): プログラムの隣のパスが完全になりました - マップエディターの相対ゲームフォルダー (`../../Academy` など)、ログ、バックアップがそのドライブの現在のフォルダーに左右されなくなりました (以前は「X:../../Academy」)。
- メニューエディター: 狭い列では問題のフィルター (エラー、警告、ヒント) が端からはみ出さずに次の行へ折り返し、「開いているすべての文書で置換」は「…」で短縮されます (ツールチップに全文を表示)。イベントタブで開いたステップは全体が見えるまでスクロールします。
- ガイド: ライブシェーダーエディターの画像に再びエディターが表示され、「保存先」の行にテスト実行のフォルダーが表示されなくなりました。

## Español

- JK Studio directamente en la raíz de una unidad (por ejemplo, descomprimido en una memoria USB): las rutas junto al programa ahora son completas; una carpeta de juego relativa del editor de mapas (como `../../Academy`), el registro y las copias de seguridad ya no dependen de la carpeta actual de esa unidad (antes «X:../../Academy»).
- Editor de menús: en una columna estrecha, los filtros de problemas (Errores, Advertencias, Sugerencias) pasan a la línea siguiente en lugar de salirse del borde, y «Reemplazar todo en todos los documentos abiertos» se acorta con «…» (la información emergente muestra el texto completo). Un paso que se abre en la pestaña Eventos se desplaza hasta verse entero.
- Guía: la imagen del editor de shaders (en vivo) vuelve a mostrar el editor; su línea «Guarda en» ya no muestra una carpeta de la ejecución de prueba.

## Čeština

- JK Studio přímo v kořeni jednotky (například rozbalené na USB disk): cesty vedle programu jsou nyní úplné - relativní herní složka editoru map (například `../../Academy`), protokol a zálohy už nezávisí na aktuální složce této jednotky (dříve „X:../../Academy“).
- Editor menu: v úzkém sloupci se filtry problémů (Chyby, Varování, Tipy) zalomí na další řádek, místo aby přetekly přes okraj, a „Nahradit vše ve všech otevřených dokumentech“ se zkrátí pomocí „…“ (nápověda ukáže celý text). Krok, který otevřete na kartě Události, se posune celý do zobrazení.
- Příručka: obrázek editoru shaderů (živě) opět ukazuje editor; jeho řádek „Ukládá do“ už neukazuje složku testovacího běhu.
