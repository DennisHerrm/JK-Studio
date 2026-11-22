# Notizen PRUEF2111 - Codepruefung S1-S7, B und C (21.11.2026)

Agent PRUEF (Opus 5.5), Worktree `Y:\p_ap9`, Zweig `p_pruef2111` von karte1 a31779d56. Plan und Befundliste (ausserhalb des Repos):
`JKStudio_Uebergabe\plaene\codepruefung_seit_rc613.md`. Zeilen beziehen sich auf a31779d56.

## Teil 0: Absturz im Selbsttest ke_grund

**Beleg.** Lauf `g2_ke_grund` von TEMPO (21.11. 11:05, nur gelesen): `jkstudio.log` "ABSTURZ code 0xC0000005 ... lesend an Adresse
0x0000000000000040", letzter Schritt im Detailprotokoll "Pruefe Return: Ebene 3x3 statt des Zylinders" (Stufe 2/6, `patches()`).

**Ursache, Kette.**
1. Das View-Menue des Karten-Editors ist bei DPI 144 1546 Bildpunkte hoch, die Arbeitsflaeche des Laptop-Bildschirms 1480. ImGui legt das
   Popup darum ueber die Menueleiste; der Klick auf "Modify" traf das View-Popup ("Klick kam nicht an ... Fenster View###menue46###Menu_00"),
   danach blieben Menues offen und Tasten kamen nicht an (244 FEHLER im Lauf). Die Sitzung war nicht gesperrt - es ist die Hoehe des
   Bildschirms (heute nur der Laptop-Schirm).
2. In `patches()` gab es darum keinen Zylinder. `tu("nur den Zylinder waehlen")` rief `auswahl.waehlen(welt, patchNr(0))` mit
   `patchNr(0) == nullptr` - das waehlt die ganze worldspawn als Entitaet.
3. Return im Patch-Dialog (`patchCreatePlane`) loeschte die gewaehlte worldspawn; `welt()` liefert danach `nullptr`.
4. `patchNr` las `w->kinder()` ohne Pruefung (Versatz 0x40 = `kinder()` in `Entitaet`) - Absturz.

**Behebung (nur Testcode).** `gui/selbsttest_karte1bis2.inc`: `patchNr`/`patchZahl` pruefen `welt()`; "nur den Zylinder waehlen",
"nur den Schneider waehlen", `nurPinselWaehlen` waehlen nur, was da ist (sonst FEHLER); jede Pruefung nach einem Klick, die einen Pinsel, ein
Patch oder das Licht liest, prueft erst, dass es da ist (`patchNr(0)->`, `pinsel()->` in Stufe 1b, Texturen, Filter, Ebenen;
`lichtEntitaet()->` ueber `lichtSichtbar`/`lichtSchicht`); `pinselSichtbar(i)` meldet einen fehlenden Pinsel als FEHLER (auch fuer
`!pinselSichtbar`); `grenzenVon`/`pinselGrenzen`/`flaechenVon` nehmen an der Stelle eines Patches keinen Pinsel an (static_pointer_cast).
Dasselbe Muster: `gui/selbsttest_karte9.inc` (Verbund: `vbGruppe(0)->` nach drei Menueklicks), `gui/selbsttest_ent2.inc` (`aendern` ohne
Sequenz).

**Teil 0b (PRUEF2).** `gui/selbsttest_vorschau_b.inc` `antworteNein`: die Notbremse (200 Versuche, dann ohne Speichern beenden) zaehlte
nur die Fragen des Programms. Im Rot-Stand (Teil 0 drin, View-Menue noch zu hoch) kam beim Beenden der Klick auf "Discard" der Frage
"Exit Radiant" des Karten-Editors nicht an, der Test klickte 18 889 Mal ins Leere bis zur Zeitgrenze. Jetzt zaehlt die Frage mit
(schliesst sie und setzt `beendenBeantwortet`).

**Rot/Gruen.** Siehe Tabelle "Rot/Gruen" unten.

## Funde der Pruefung (S1-S7, B, C)

Die Liste mit Datei:Zeile (Stand a31779d56), Schwere und Stand steht im Plan `JKStudio_Uebergabe\plaene\codepruefung_seit_rc613.md`,
Abschnitt "PRUEF2111". Kurz: behoben F1-F5 (unten), an main U1 (View-Menue hoeher als der Laptop-Schirm, Entscheidung) und U2 (Abriss
wird in jedem Bild verkleinert: Protokollzeile und Zwischensichern je Bild), Befunde B1-B12 (N bzw. M ohne roten Beleg).

Gelesen: S1 Rest (Fenster des Starters, nachplatz.h, update.h); S2 (cwwerkzeuge, cwimport, Optimierer-Oberflaeche und -Faden, optimierer_cw
in Teilen, Diffs von optimierer_pruefen, dialoge, geoimport, bau, baupause); S3 Stichprobe; S4 Zustand und Merker je Modul; S5 ganz;
S6/S7 Stichprobe; B Stichprobe MD9OD und Zeitleiste; C alle freien Dateien (Tabelle im Plan), die Dateien von TEMPO und KAMPF nur
Stichprobe. Schreibstellen in allen seit 73c18113f geaenderten Dateien: daher F3-F5 und B1/B12.

## F1 - stand.json ohne gueltiges UTF-8 (Karten-Editor, angehaltener Bau)

`src/karte/baupause.cpp:188-218` `bauPauseAusText` nahm Stamm, Karte, Kartendatei und Befehle ungeprueft; sie werden Pfade (`pfadAus`, :36,
`fs::path` aus `std::u8string`). Ein Text, der kein gueltiges UTF-8 ist (ein halbes Ersatzpaar, wie es `"\ud800"` im JSON ergibt; eine
ueberlange Form; ein abgeschnittenes Zeichen), liess `bauPausePruefen` (:335-347, `pfadGleich`/`bauBefehlProgramm`) und `pauseAlterOrt`
(`gui/app_karte_bau.cpp:2674-2678`) im Hauptfaden `std::system_error` werfen, sobald das Fenster "Bauen fortsetzen" aufging. Behebung:
`gueltigesUtf8` (RFC 3629) in `bauPauseAusText` - sonst ist es kein Stand. Probe: ctest karte_bau, neuer Fall (drei Bytefolgen in Befehl,
Stamm und Karte).

## F2 - utf8Pfad liess Folgen durch, die nur wie UTF-8 aussehen

`include/bhed/utf8pfad.h:16-30`: die Pruefung kannte nur die Laenge der Folge, nicht den Bereich des zweiten Bytes. ED A0 80 (halbes
Ersatzpaar), E0 80 AF und F0 80 80 AF (ueberlang), F4 90 80 80 (ueber U+10FFFF) galten als UTF-8, `std::filesystem` warf beim Umwandeln.
Behebung: zweites Byte nach E0 (A0..BF), ED (80..9F), F0 (90..BF), F4 (80..8F) - sonst Latin-1 wie bisher. Gueltiges UTF-8 gibt denselben
Pfad wie vorher. Probe: ctest programmordner, sechs neue Faelle.

## F3 - Karte speichern (karteSpeichern)

`src/karte/kartenformat.cpp:990-1012`: wie NRC (.map -> .bak umbenennen, neue Karte direkt schreiben), Ergebnis der Zustand des Stroms VOR
dem Schliessen. Ein Fehler beim Leeren des Puffers (volles Laufwerk, Netzlaufwerk weg) blieb "success" mit halber Karte, ein Fehler mitten im
Schreiben liess eine halbe Karte zurueck (die vorige nur als .bak). Behebung (Abweichung von NRC, Memory "keine NRC-Fehler uebernehmen"):
.bak als Kopie der bisherigen Karte (dasselbe Ergebnis wie das Umbenennen), dann `bhed::sicherSchreiben`. Eine Verknuepfung bekommt wie
bisher keine .bak, geschrieben wird ihr Ziel. Probe: ctest karte_rundlauf mit `sicherSchreibenFehlerEinbauen` 1/2/3.

## F4 - Menue-Editor speichern (schreibeDatei)

`gui/app_menue.cpp:1107-1116`: dasselbe Muster wie spew/schreibe bis rc608 (Fund F5): Speichern, Projekt, Sicherung, Paketdateien. Das
Menue galt danach als gespeichert. Behebung: `sicherSchreiben`. Probe: Selbsttest menueloeschen (ME2), neuer Schritt mit Fehler beim
Schliessen.

## F5 - Save selected, Save region, Autosave (dateiSchreibenMitMeldung)

`gui/app_karte.cpp:304-316`: wie NRC direkt geschrieben, Ergebnis vor dem Schliessen. Behebung: `sicherSchreiben`, die Konsolenzeilen wie
NRC. Probe: Selbsttest ke_grund (Stufe 2, Save selected), neuer Schritt mit Fehler beim Schliessen.

## Menue (Entscheidung main 21.11.): M1 Untermenue, M2 Hoehe begrenzt, M3 Protokoll

- **M1** `gui/app_karte_menue.cpp` (View, nach Undo history): Show motion, Show weather, Glow und Effects as in game im Untermenue
  "Real-time view" (`KeEchtMenue`, neuer Text in sechs Sprachen, `tools/i18n_tester1811.py`, `gen_i18n.py`); das Rechtsklick-Menue der
  Kamera behaelt sie direkt. Helfer: `src/hilfe.cpp` nennt alle vier unter `KeLView>KeEchtMenue>...` (bisher nur Glow und Effekte, ohne
  Untermenue). Handbuch: 28 Stellen in `inhalt_karte7.py`, `inhalt_r3.py`, `inhalt_es.py`, `inhalt_cs.py` ("{{KeLView}} > {{KeEchtMenue}} >
  ..."). Selbsttest: `selbsttest_echtglow.inc` klickt erst ins Untermenue; Fotos: View 292 x 683 (bisher 755).
- **M2** `gui/ui_menue.cpp` `ui::hoeheBegrenzen` (vor `ui::menue`, `ui::popup*`, `qtPopupAnfang`, `qtMenueAnfang` im Stil von NRC und
  vor dem Abriss): hoechstens die Arbeitsflaeche (unter der Leiste fuer ein Menue der Leiste), der Rest rollt; Abrisse ohne
  `NoScrollbar`/`NoScrollWithMouse`. Stil von NRC: `arbeitsHoehe` in `gui/app_karte_qtmenue.cpp` - QMenu-Spalten bis zur Arbeitsflaeche
  unter der Leiste statt bis zur ganzen Bildschirmhoehe (Abweichung von Qt: ImGui laesst Popups nur in der Arbeitsflaeche zu).
  Selbsttest (Fotos, Lauf ke_karte Gruppe fotos): jedes der 38 Menues ganz in der Arbeitsflaeche, ein Menue der Leiste darunter.
- **M3** `gui/fenster_dock.cpp:129-190`: dieselbe Korrektur eines Fensters wird nur einmal gemeldet und gemerkt.
- **M4** (PRUEF2, Auftrag main 21.11.: "das View-Menue passt ganz auf 1920x1080 bei 125 %"): nur die eigenen Eintraege am Ende von View
  weiter zusammengefasst - NRCs Teil bleibt wie NRC (shank 21.10.: Reihenfolge und Gruppierung aller Menues wie NRC; "Toggle" und
  "Hide/Show" gibt es nur im alten NetRadiant/GtkRadiant, NRC hat sie flach). Target game, Theme, Language, Interface Scale, Toolbar
  Button Size im Untermenue "Program settings" (`KeProgMenue`, neuer Text in sechs Sprachen, `tools/i18n_tester1811.py`); das
  Untermenue "Test figure" am Ende von "Map tools (JK Studio)" neben der Sprung- und Platzpruefung. View: 333 + 7 + 8 * 24 + 7 + 24 =
  **563** logische Punkte (nach M1 683, davor 755). Hinweis zur Rechnung: bei 125 % rundet Qt den Massstab auf 1 (QHighDpiScaling,
  Round; `ke::massstab()`), View ist dort also 563 Bildpunkte hoch (nach M1 schon 683 < 1040); bei 150 % ist der Massstab 2: 1126
  Bildpunkte, passt jetzt auf den 1600 Punkte hohen Laptop-Schirm (Arbeitsflaeche 1480) ohne Spalten. Rechnet man linear (1,25/0,75),
  waeren es 938 + Leiste - passt auch. Handbuch: `inhalt_karte6.py` (Abschnitt Programm-Einstellungen in View, Knopfgroesse,
  Skalierung, je vier Sprachen), `inhalt_es.py`, `inhalt_cs.py`, `inhalt_cwimport.py` (sechs Sprachen); Selbsttests: `selbsttest_karte7.inc`
  (Stufe 7/6b oeffnet Program settings), `selbsttest_cwimport.inc` (View > Map tools > Testfigur), Hoehe von View in `selbsttest_karte3bis5.inc`.
  Helfer: die verschobenen Eintraege standen nicht im Ortskatalog (nur die Echtzeit-Schalter, M1) - unveraendert.
- Betroffene Handbuchbilder (nicht neu aufgenommen): `karteneditor_menu_View` (Foto des View-Menues), dazu jedes Bild mit offenem
  View-Menue des Karten-Editors: in `gui/selbsttest_handbuch.inc` `h_karteneditor_menue`, `h_karte7_view` ("View mit den
  Programm-Einstellungen" - fuer das Bild jetzt zusaetzlich "Program settings" oeffnen), `h_karte8b_menue`.

## Rot/Gruen (PRUEF2, 21.11., D3D12 wenn nicht anders genannt; Laufordner `Y:\werkzeuge\pruef2111\laeufe`)

| Punkt | Rot | Gruen |
|---|---|---|
| Teil 0 | `rot0` ke_grund (a31779d56): Absturz 0xC0000005 nach "Pruefe Return: Ebene 3x3 statt des Zylinders", 281 OK, 11 707 von 15 214 Zeilen "verkleinert" | `rot2a` ke_grund (Rot-Stand mit Teil 0): kein Absturz, Return-Pruefung ueberstanden, FEHLER-Zeilen statt Absturz |
| Teil 0b | `rot2a` ke_grund: 18 889 Zeilen "Klick Discard kam nicht an" beim Beenden, bis zur Zeitgrenze (von Hand beendet) | nur mittelbar: im Gruen-Stand kommt der Klick an (ke_grund 761 OK); der Notfallweg ist dieselbe Notbremse wie bei den Fragen des Programms |
| F1 | ctest karte_bau: 1 FEHL ("bauPausePruefen warf No mapping for the Unicode character") | ctest karte_bau gruen |
| F2 | ctest programmordner: 56 OK, 4 FEHLER (ED A0 80, E0 80 AF, F0 80 80 AF, F4 90 80 80 warfen) | gruen |
| F3 | ctest karte_rundlauf: 4 FEHL (Fehler beim Schreiben/Schliessen/Ersetzen meldet Erfolg, Karte veraendert; danach .bak/.tmp) | gruen |
| F4 | menueloeschen: 109 OK, 1 FEHLER ("Fehler beim Schliessen - Meldung 'nicht gespeichert', die Datei bleibt die alte") | menueloeschen 110 OK, 0 FEHLER |
| F5 | ke_grund: "Save selected mit Fehler - Datei veraendert, Konsole success" | ke_grund 761 OK, 0 FEHLER; unter D3D11 760 OK, 0 FEHLER |
| M1-M4 (U1) | ke_karte Gruppe fotos: 115 OK, 3 FEHLER - View 292 x 683 (war 755), View y 14..1524 und Build y 4..1596 nicht in der Arbeitsflaeche (erlaubt 37..1528) | ke_karte Gruppen cwimport,fotos: 141 OK, 0 FEHLER - View y 42..1168 (563 x 2), Build zweispaltig y 42..1490; ke_licht Gruppe stufe7 (Program settings) 86 OK; mb_klein2 27 OK; ke_echtglow (Glow-Schalter ueber das Untermenue Real-time view) 36 OK, 0 FEHLER |
| M3 (U2) | rot0: 11 707 Zeilen "verkleinert" | ke_grund: 0 Zeilen "verkleinert" (9 148 Zeilen im ganzen Detailprotokoll) |

Lints (`hauptchat_lints.py`): 0 von 33 rot. ctest -j8 im eigenen Bauordner: 295 von 295 gruen (Stand e5aaf984b auf a31779d56; nach dem Umsetzen auf karte1 siehe unten). `gen_i18n.py` und `gen_hilfe_orte.py` ein
zweites Mal: ohne Unterschied (7165 Texte, 472 Orte).

Nach dem Umsetzen auf karte1 7f233427b (TEMPO; keine gemeinsame Datei): Vollbau ohne Warnung, ctest -j8 295 von 295 gruen, ke_grund
761 OK, menueloeschen 110 OK, ke_karte Gruppen cwimport,fotos 141 OK (je 0 FEHLER), Lints 0 von 33, `gen_i18n.py`/`gen_hilfe_orte.py`
ohne Unterschied. Menuefotos gegen den Rot-Lauf: im Rechteck jedes Menues bitgleich (Edit, Modify geprueft), nur View und seine
Untermenues sitzen tiefer (unter der Leiste statt darueber).

## PRUEF3 (21.11. abends): weitere unsichere Schreibstellen (B12, B14, B15) und Lesen S3-Rest, S4, S6, S7, C (TEMPO)

Muster wie F3-F5: eine Datei mit `ofstream` (trunc) direkt geschrieben und der Zustand des Stroms VOR dem Schliessen zurueckgegeben bzw.
gar nicht geprueft. Ein Fehler beim Leeren des Puffers (volles Laufwerk, Netzlaufwerk weg) hiess "gespeichert", die Datei war halb, und
bei einem Fehler mitten im Schreiben war die alte Datei schon abgeschnitten. Behebung je Stelle: `bhed::sicherSchreiben` (Temp-Datei,
Schreiben und Schliessen geprueft, atomar ersetzt; scheitert ein Schritt, bleibt die alte Datei). Rot/Gruen je Stelle mit
`sicherSchreibenFehlerEinbauen` (1 Schreiben, 2 Schliessen, 3 Ersetzen) - rot, weil die alte Stelle den Fehler nicht bemerkt.

| Nr. | Stelle (karte1 7f233427b) | Was der Nutzer sah | Probe |
|---|---|---|---|
| B14 | `gui/app_modelltab_pruefen.cpp:345-351` (`modellSzeneSpeichern`, .mvs) | "Szene gespeichert", die Szene halb | Selbsttest mb_ap5 (P7) |
| B12a | `gui/app_karte_ueberblenden.cpp:77-85` (`tgaSchreiben`, gemalte Index-Karte) | nichts (keine Meldung), die Index-Karte halb, das Gemalte beim naechsten Aufnehmen weg; jetzt "Could not write" | Selbsttest ke_karte (stufe9) |
| B12b | `gui/app_karte_shadereditor.cpp:271-281` (`shaderEditorSpeichern`) | "gespeichert", die .shader-Datei halb | Selbsttest ke_karte (stufe9d) |
| B15 | `gui/app_karte_texturen.cpp:1207-1214, 1271-1273` (Fenster Shader-Text: Save, "Yes" beim Schliessen) | Save: ohne Pruefung nach dem Schreiben, Aenderungsmarke weg; "Yes" schloss auch, wenn die Datei nicht aufging (Aenderungen weg) | Selbsttest ke_karte (stufe9d), Klick auf Save |
| B12c | `gui/app_karte_optimierer.cpp:860-866, 1009-1015` (Text- und JSON-Bericht) | "Exported", der Bericht halb; Text ohne Meldung beim Fehler | Selbsttest ke_karte (cwpruef) |
| B12d | `src/karte/texturtags.cpp:482-488` (shadertags.xml) | gespeichert, die Tags halb | ctest karte_texturtags |
| B12e | `src/menue/bauteile.cpp:247-255` (eigene Menue-Vorlagen) | gespeichert, die Vorlage halb | ctest menue_bauteile |

Nicht behoben (Befund, nicht rot gezeigt): `gui/ki.cpp:183-192` (schreibeGeheim: Schluessel, Verlauf - ohne Selbsttest),
`gui/app_karte_brushexport.cpp:56-61` (OBJ-Export, wiederholbar), `gui/app_karte_bau.cpp:1564, 1638` (B1), `gui/app_animation.cpp:557`
(ROFF-Export), `gui/app_karte_geoimport.cpp:270, 309, 438-447, 510, 592` (erzeugte Dateien des Imports; dort meldet KeGiFehler einen
Schreibfehler als "Cannot read %s: write").

Rot/Gruen (PRUEF3, D3D12 wenn nicht anders genannt; Laufordner `Y:\werkzeuge\pruef2111\laeufe`, Praefixe p3rot_*, p3gruen_*):

| Probe | Rot (ohne Behebung) | Gruen |
|---|---|---|
| ctest menue_bauteile / karte_texturtags | je 3 FEHL (Schreiben, Schliessen, Ersetzen: Ergebnis true, Datei neu) | 2/2 bestanden |
| mb_ap5 (B14) | 120 OK / 2 FEHLER (B14 und die Folgezeile "Szene lesen stellt alles wieder her": die halbe/neue Szene) | 122 OK / 0; unter D3D11 121 OK / 0 |
| ke_karte stufe9 (Blend-TGA) | FEHLER: Datei veraendert, Konsole "gespeichert" | OK: Datei die alte, "Could not write" |
| ke_karte stufe9d (Shader-Editor) | FEHLER: Ergebnis true, Datei veraendert | OK: false, Datei die alte, "Error saving file" |
| ke_karte stufe9d (B15 Shader-Text, Klick auf Save) | FEHLER: Datei veraendert, Text nicht mehr geaendert, keine Meldung (eigener Bau ohne die Behebung in `app_karte_texturen.cpp`, Gruppe stufe9d; der erste Rot-Bau hatte den Schritt noch vor "Shader-Editor zu": Klick kam nicht an) | OK: Datei die alte, Text geaendert, "Error saving file" |
| ke_karte stufe9,stufe9d gesamt | - | 113 OK / 0 |
| ke_karte cwpruef allein (Berichte) | 26 OK / 1 FEHLER (Text true und neu) | 27 OK / 0 |
| menueeditor BHED_MENUE_NUR=leiste (Vorlage speichern im Programm) | - | 106 OK / 0 |

Beobachtungen: ke_karte mit `BHED_KARTE_GRUPPEN=stufe9,stufe9d,cwpruef` (Rot-Lauf) - cwpruef direkt nach stufe9d findet das Build-Menue
nicht ("Klick Build kam nicht an", 13 Folgefehler); allein ist cwpruef gruen. Ein Lauf, der mit stufe9d endet, findet beim Beenden
"Discard" in der Speichernfrage des Karten-Editors nicht (200 Versuche, dann die Notbremse von Teil 0b: "beende ohne Speichern"); der
Lauf zaehlt gruen; ebenso im Rot-Lauf ohne die Behebung (p3rot3). Beides haengt an der Reihenfolge der Gruppen, nicht an PRUEF3 (im vollen ke_karte folgen andere Gruppen).

Nach den Behebungen: Vollbau ohne Warnung, ctest -j8 295/295 bestanden, Lints 0/33. Betroffen laut test_betroffen: karteneditor,
menue, modell (gelaufen: die Laeufe oben; die volle Runde faehrt main). Keine Handbuchbilder betroffen (keine sichtbare Aenderung
ausser der neuen Konsolenzeile beim Fehler).

## PRUEF4 (21.11. abends): M2-Fix - Menues im Stil von NRC wieder ueber den ganzen Bildschirm wie Qt

Auftrag main (Abnahme von PRUEF2 74533d607, ke_stufe8 rot): "Stil wie NRC: das Menue bricht in Spalten um, jeder Eintrag liegt auf
dem Bildschirm" - Log: "Build-Menue wie NRC: 91 Eintraege, 4 Spalten, 4 ausserhalb von 0..1600 (Fenster 42..1502)" und
"Untermenue 2954..3604, Spalte 2218..2956, Menue 4..3694".

- **Ursache:** M2 (`5cc2fe347`) liess die QMenu-Spalten im Stil von NRC schon an der Arbeitsflaeche unter der Leiste umbrechen
  (`arbeitsHoehe`, 1600-Punkte-Schirm: rund 1460 statt 1592). 91 Eintraege brauchten so 4 statt 3 Spalten zu je 738 Punkten - die
  vierte (4 Eintraege) lag rechts neben dem 2560 Punkte breiten Schirm (x bis 3694). Nicht die Hoehe war falsch, sondern die Spaltenzahl.
- **Entscheidung main:** wie NRC/Qt - im Stil von NRC gilt fuer Menues der ganze Bildschirm (Windows: `UseFullScreenForPopupMenu`),
  Spaltenumbruch und Fensterbegrenzung nehmen dieselbe Hoehe; im Programmstil bleibt die Arbeitsflaeche mit Rollen (M2 unveraendert).
- **Umsetzung** (`gui/app_karte_qtmenue.cpp`, `gui/ui_menue.cpp/.h`): `column_max_y` wieder die Bildschirmhoehe abzueglich des Rands
  (wie vor M2); `ui::hoeheBegrenzen(true)` vor `BeginMenuEx`/`BeginPopup`/Abriss im Stil von NRC (der ganze Bildschirm, keine
  Untergrenze an der Leiste); `GanzerBildschirm`: fuer die Dauer von `Begin` gilt die Arbeitsflaeche jedes Bildschirms als der ganze
  Bildschirm - ImGui legt das Popup sonst nur in die Arbeitsflaeche (`GetPopupAllowedExtentRect`) und schob ein Menue, das unter der Leiste
  nur bis in die Taskleiste passt, ueber die Leiste (Qt laesst es unter der Leiste). Wie `QMenu::popup`: passt es unter der Leiste nicht
  auf den Bildschirm, rueckt es hoch.
- **Selbsttest** (aus `3bc5f72a3`, `gui/selbsttest_karte3bis5.inc`, Fotos im Stil von NRC): "38 Menues ganz in der Arbeitsflaeche" ist
  jetzt "ganz auf dem Bildschirm, ein Menue der Leiste darunter, wenn es dort passt" (mit x); die Groessenpruefung wieder mit
  `column_max_y` = Bildschirmhoehe.
- **Rot/Gruen** (exe von 14ab488ba = `Y:\werkzeuge\pruef2111\exe_p4m2`, 2560 x 1600, Massstab 2): rot bei main (74533d607, hc27_ke_stufe8)
  45 OK / 1 FEHLER ("4 Spalten, 4 ausserhalb"); gruen D3D12: ke_stufe8 46/0 ("91 Eintraege, 3 Spalten, 0 ausserhalb von 0..1600, Fenster
  18..1596" - rueckt wie QMenu hoch, weil es unter der Leiste nicht passt), ke_grund 761/0, menueeditor 2794/0 (2 uebersprungen: Daten
  fehlen), ke_karte (cwimport, fotos) 141/0 - alle 38 Menues "ganz auf dem Bildschirm" (Build 2 Spalten 738 x 796, y 4..1596; View
  42..1168 unter der Leiste; View > Filter 410..1596, wie Qt bis in die Taskleiste); D3D11 (`--var BHED_D3D12=0`): ke_stufe8 45/0 (dieselbe Zeile: 3 Spalten, 0 ausserhalb), ke_grund 760/0, menueeditor 2793/0, ke_karte 140/0
  (38 Menues auf dem Bildschirm; je ein Punkt weniger als unter D3D12, wie bisher). ctest -j8 295/295, Bau ohne
  Warnung, Lints 0/33.
- Umgesetzt mit PRUEF2 und PRUEF3 auf karte1 6319c2dd1 (ohne Konflikt, Erzeuger ohne Unterschied): Vollbau ohne Warnung, D3D12
  ke_stufe8 46/0, ke_grund 761/0, menueeditor 2794/0, ke_karte (cwimport, fotos) 141/0, ctest -j8 295/295, Lints 0/33.
- Handbuchbilder: keine neuen; die Fotos der Menues im Stil von NRC sehen aus wie vor M2 (bei Bildschirmen, auf denen ein Menue unter der
  Leiste nur bis in die Taskleiste passt, liegt es jetzt dort statt ueber der Leiste).

## PRUEF4 Teil 2 (21.11. abends): die uebrigen Schreibstellen aus PRUEF3 (ki, brushexport, B1, ROFF, Geometrie-Import)

Dasselbe Muster wie B12-B15 (siehe PRUEF3): `ofstream` mit trunc, der Zustand des Stroms VOR dem Schliessen bzw. gar nicht geprueft.
Behebung je Stelle `bhed::sicherSchreiben`; scheitert ein Schritt, bleibt die alte Datei. Rot/Gruen mit `sicherSchreibenFehlerEinbauen`.

- **Testhaken:** `sicherSchreibenFehlerEinbauen(stufe, endung)` trifft nur den naechsten Aufruf, dessen Pfad so endet (mehrere Eintraege,
  0 loescht alle, unter einer Sperre). Im laufenden Selbsttest schreibt das Programm nebenher andere Dateien (Einstellungen) - der alte
  Haken (naechster Aufruf, egal welche Datei) konnte die falsche treffen. ctest sicherschreiben: neuer Fall.
- **ki:** `schreibeGeheim` (`gui/ki.cpp:183-192`, karte1 7f233427b) ist jetzt `bhed::ki::geheimSchreiben` in `src/ki_win32.cpp` (DPAPI,
  dann sicherSchreiben), damit ctest ki es ohne Oberflaeche pruefen kann. Rot-Stand: die Funktion dort mit dem ALTEN Code.

| Stelle (karte1 7f233427b) | Probe | Rot (ohne Behebung) | Gruen |
|---|---|---|---|
| `gui/ki.cpp:183-192` (API-Schluessel, MCP-Token, Verlauf) | ctest ki (Fehler 1 Schreiben, 2 Schliessen, 3 Ersetzen) | 3 FEHL: Rueckgabe true, Inhalt der neue Schluessel | bestanden: false, der alte Schluessel bleibt |
| `gui/app_karte_brushexport.cpp:56-61` (.obj/.mtl) | ke_karte stufe4, `BHED_STUFE4_NUR=brushexport`, Fehler beim Schliessen von export.obj | FEHLER: keine Meldung, export.obj neu | OK: "Unable to open file", export.obj die alte, keine .tmp |
| `gui/app_karte_bau.cpp:1564, 1638` (B1: .bhed, karte_bauzeiten.json) | ke_karte stufe8, `BHED_STUFE8_NUR=editordaten`, Bau mit Fehler beim Schliessen beider Dateien | FEHLER: .bhed geschrieben, Bauzeiten 3392 -> 3384 Byte (still neu) | OK: keine .bhed und keine .tmp, Bauzeiten unveraendert, Konsole "writing ... failure" / "Could not write" |
| `gui/app_animation.cpp:557` (ROFF) | Lauf roff, Fehler beim Schliessen der .rof | 25 OK / 1 FEHLER: .rof da, "ROFF saved" | 26 OK / 0: keine .rof, "ROFF could not be written" |
| `gui/app_karte_geoimport.cpp:270, 309` (Einfuegen: Modell-.obj, Bilder) | ke_karte stufe9, Fehler beim Schliessen von geo_test.obj | FEHLER: 3 Teile eingefuegt (ohne Modell), Dialog zu, keine Meldung | OK: nichts eingefuegt, Dialog offen, "Could not write" |
| `gui/app_karte_geoimport.cpp:510` (Modell ablegen, MD3-Paket) | ke_karte stufe9, geo_wuerfel.md3 | FEHLER: true, misc_model angelegt | OK: false, kein misc_model, "Could not write" statt "Cannot read" |
| `gui/app_karte_geoimport.cpp:438-447` (Export for Blender, .glb/.obj/.mtl) | ke_karte stufe9, blender_test.glb | FEHLER: true | OK: false, "Could not write", keine .tmp |
| `gui/app_karte_geoimport.cpp:592` (Modell umwandeln) | dieselbe Hilfsfunktion `importSchreiben` wie oben (kein eigener Schritt) | - | - |

Laeufe (D3D12, exe 220a943e3 rot / 8dbda9c8b gruen, Laufordner `Y:\werkzeuge\pruef2111\laeufe`, Praefixe p4rot*, p4gruen*):
ke_karte (stufe4, stufe8, stufe8c, stufe8g, stufe9) rot 102 OK / 5 FEHLER, gruen 107 OK / 0 (1 uebersprungen: Handbuch-Daten fehlen, wie
vorher); roff rot 25/1, gruen 26/0; ctest ki rot 3 FEHL, gruen ki und sicherschreiben 2/2. D3D11 (`--var BHED_D3D12=0`): ke_karte 106 OK / 0 (1 uebersprungen; wie bisher ein Punkt weniger als unter D3D12).
Vollbau ohne Warnung (/W4 /WX), ctest -j8 295/295, Lints 0/33. Keine Handbuchbilder betroffen (sichtbar nur die Meldung beim Fehler).

Befunde ohne Behebung (N):
- `gui/ki.cpp:873`: scheitert "Save" des Schluessels, setzt das Panel `schluesselDa = false` ("kein Schluessel"), obwohl der alte Schluessel
  jetzt auf der Platte bleibt und benutzt wird (bis zum Neustart; der Knopf Delete fehlt so lange). Vorschlag: `schreibeGeheim(...) ||
  s.schluesselDa`; rot/gruen braeuchte einen Selbsttest im KI-Fenster.
- Weitere Stellen desselben Musters (git grep, nicht rot gezeigt): `gui/app_karte_zusammen.cpp:61` (Arbeitskopien fuer q3map2),
  `gui/app_karte_rueck.cpp:283` (Modellindex-Zwischenspeicher), `gui/app_karte_bau.cpp:3398` (autocaulk-.map),
  `gui/app_karte_dialoge.cpp:2115` (commandlist.txt wie NRC), `src/karte/wiederherstellen.cpp:46` (Sitzungsmarke),
  `src/update_einspielen.cpp:225` (neu_angelegt.txt).
- S4 gelesen ohne Fehler (knochen, stapel, lod, gewichte, modelltabs, ent3a, Diff A von anim und rig); N: gewichte `modellUebernehmen`
  legt bei n == 0 einen leeren Rueckgaengig-Schritt an (verwirft das Wiederholen).

## PRUEF5 (22.11.): Schreibstellen-Rest, Gewichte n == 0, wacklige Bildvergleiche

Worktree `Y:\p_ap7`, Zweig `p_pruef5` von karte1 bd3a82a83, Werkzeuge `Y:\werkzeuge\pruef2111` (Dateien `p5_*`, `UEBERGABE.md` Abschnitt
PRUEF5). Muster wie PRUEF3/PRUEF4: `ofstream` mit trunc, Schliessen ungeprueft -> `bhed::sicherSchreiben` (alte Datei bleibt, Fehler
gemeldet). Rot mit `sicherSchreibenFehlerEinbauen(2, endung)` (Fehler beim Schliessen; der alte Code geht nicht durch sicherSchreiben, er
schreibt still weiter) bzw. mit einem echten Hindernis (Sitzungsdatei: ein Ordner an ihrer Stelle), gruen im selben Pruefschritt.

### Teil 1: Schreibstellen-Rest und Gewichte (Zeilen: karte1 bd3a82a83)

| Stelle | Was war | Behebung | Probe | Rot (exe_p5rot = 0fd9be9f4) | Gruen (exe_p5gruen) |
|---|---|---|---|---|---|
| `gui/ki.cpp:873` (Save key) | scheitert das Speichern, `schluesselDa = false`: "No key stored", Delete key weg - obwohl der alte Schluessel (seit PRUEF4) auf der Platte bleibt und benutzt wird | `schreibeGeheim(...) \|\| schluesselDa`, Protokoll nach dem Ergebnis | hilfe2 `BHED_H2_NUR=schluessel` (neu): Schluessel speichern, Fehler beim Schliessen von ki_schluessel.bin, noch einmal speichern | hilfe2 15/1: "H2 Schluessel: Speichern scheitert - der alte Schluessel bleibt ..." FEHLER | hilfe2 16/0 |
| `gui/app_karte_zusammen.cpp:61` (Arbeitskopien .bsp/_teil.map fuer Update entities only) | halbe Arbeitskopie fuer bhed_q3map2; Schreibfehler der Ebene hiess "Ebene leer" | sicherSchreiben; `teilKarteSchreiben` 0/1/2, Befund "writing ..._teil.map failure" | ke stufe8 `BHED_STUFE8_NUR=teilbau`: Fehler beim Schliessen von _teil.map vor "Bauen und hinzufuegen" | FEHLER "Schreibfehler: Stand Fehler, Befund ..., kein Bau" | OK |
| `gui/app_karte_rueck.cpp:283` (Modell-Index), `:293` und `:208` (Listen fuer bhed_q3map2) | Index mit trunc ungeprueft (halbe letzte Zeile mit abgeschnittenem Shader galt als gueltig); Listen ungeprueft (bhed_q3map2 lud still weniger Modelle) | Index ueber sicherSchreiben, Warnung "writing ... failure", Rueckgewinnung laeuft weiter; Listen ueber sicherSchreiben, sonst Fehler und Abbruch | ke stufe8b `BHED_STUFE8B_NUR=modellindex`: Index ohne das letzte Modell, Fehler beim Schliessen des Index; danach Fehler beim Schliessen von t2_trip_modelle.txt | 2 FEHLER ("Index nicht schreibbar ...", "Kandidatenliste nicht schreibbar ...") | OK |
| `gui/app_karte_bau.cpp:3398` (AutoCaulk, raum_ac.map) | wie NRC nur das Oeffnen geprueft - q3map2 caulkte nach einer halben .map | sicherSchreiben, "writing ... failure" wie beim Oeffnen | ke stufe3 `BHED_STUFE3_NUR=caulk`: F4 mit Fehler beim Schliessen von raum_ac.map | FEHLER "F4 mit Schreibfehler ..." | OK |
| `gui/app_karte_dialoge.cpp:2115` (karte_commandlist.txt) | still eine halbe Liste (NRC ebenso) | sicherSchreiben (CRLF wie bisher), rote Zeile "writing ... failure" | ke tasten: alte Datei, Fehler beim Schliessen, Dialog oeffnen | FEHLER "Befehlsliste mit Schreibfehler ..." | OK |
| `src/karte/wiederherstellen.cpp:46` (Sitzungsdatei), `gui/app_karte_datei.cpp:500` | trunc ungeprueft; der Editor trug die Karte als geschrieben ein und versuchte es nie wieder - nach einem Absturz keine Frage | sicherSchreiben, Rueckgabe bool; der Editor traegt erst nach Erfolg ein, sonst nach 1 s noch einmal | ctest karte_wiederherstellen (Fehler beim Schliessen: false, alte Datei); ke stufe9 (ein Ordner an der Stelle der Datei, dann weg) | ctest 1 FEHL ("Schreibfehler beim Schliessen: false, ..."); ke stufe9 FEHLER "nicht nach 5 s" | ctest gruen; ke stufe9 nach 0,25 s |
| `src/update_einspielen.cpp:225` (neu_angelegt.txt) | trunc ungeprueft - endete das Programm mitten im Tausch, blieben neu angelegte Dateien im alten Ordner | sicherSchreiben; laesst sich die Liste nicht schreiben, wird nicht getauscht ("neu_angelegt.txt cannot be written", nichts geaendert) | ctest update (einspielenDelta mit Fehler beim Schliessen von neu_angelegt.txt) | ctest 1 FEHL ("neu_angelegt.txt nicht schreibbar -> kein Tausch, nichts geaendert") | ctest gruen |
| `gui/app_modelltab_gewichte.cpp:1337` (modellUebernehmen) | ohne Malliste (n == 0) ein leerer Rueckgaengig-Schritt "apply weights" - das Wiederholen war weg | `abbrechen(schritt)` bei n <= 0 (wie `befehl()`) | mb_mb2: nach "Rueckgaengig bis zur Datei" Uebernehmen | mb_mb2 39/1 | mb_mb2 40/0 |

Laeufe: rot mit exe_p5rot (0fd9be9f4, nur die Pruefpunkte): ke_karte (Gruppen tasten, stufe3 caulk, stufe8 teilbau, stufe8b modellindex,
stufe9) 131 OK / 6 FEHLER (genau die sechs neuen), hilfe2 15/1, mb_mb2 39/1, ctest update und karte_wiederherstellen je 1 FEHL.
Gruen mit exe_p5gruen (b7ee7b3c3): ke_karte 136 OK / 0 FEHLER (ein Warteschritt zaehlt nur, wenn er scheitert: Sitzungsdatei nach
0,25 s), D3D11 ke_karte 135/0, hilfe2 16/0, mb_mb2 40/0, ctest update/ki/sicherschreiben/karte_wiederherstellen 4/4. Bau ohne Fehler
und ohne Warnung, Lints 0/33.

### Teil 3: wacklige Bildvergleiche mit 8 Proben (kartenruhe, dxr) - zurueckgenommen

Probe wie ECHTRENNEN (ke_echtziehen): die Pruefschritte "Ruhe: das stehende Kamerabild ist Punkt fuer Punkt das neu gezeichnete"
(`gui/selbsttest_kartenruhe.inc`) und "DXR - verschiedene Bildpunkte" (`gui/selbsttest_dxr.inc`) entschieden zur Probe mit Bildern der
Kamera mit 1 Probe und massen die mit 8 Proben nur; Schalter BILD8 (mit 8 Proben entscheiden wie bisher) und MUSTER (zweites Bild mit
anderer Befehlsfolge, `kartegpu::konstantenImmerHochladen`). Ergebnis mit exe_p5gruen: ruhen NVIDIA D3D12 vier Laeufe (ohne,
BILD8+MUSTER, MUSTER, ohne) je 34/0, D3D11 (ohne, BILD8, BILD8+MUSTER) je 33/0, Intel D3D12 BILD8+MUSTER 34/0 - mit 8 Proben jedes Mal
0 Bytes anders; ke_karte dxr (BHED_D3D12=0; ohne, BILD8+MUSTER, BILD8) je 20/0, Schattengrenze und Uebersicht mit 8 Proben je 0
Bildpunkte. Kein Rot: die Umstellung wird nicht gebraucht (Regel "Nur was gebraucht wird") und ist zurueckgenommen, beide Dateien wie
karte1.

### Befunde (N, nicht behoben)

- B19 `gui/app_modelltab_cwskelett.cpp:259` modellBoltEntfernen zieht die Zustaende je Flaechenindex nicht nach (verstecktTeil, frostTeil
  im Explorer, polyAus ENT3A) - nach dem Entfernen eines Bolts gelten sie der Nachbarflaeche.
- B20 `gui/app_modelltab_lod.cpp:112` md3DateienAbgleichen: Schluessel ohne Spielstand und ohne neu geschriebene name_1.md3 (wie B17).

## PRUEF6 (22.11.): Weights Paste nach Knochennamen, S4 und neue Arbeiten in karte1 gelesen

Worktree `Y:\p_ap7`, Zweig `p_pruef5` (Nachfolger von PRUEF5), Werkzeuge `Y:\werkzeuge\pruef2111` (Dateien `p6_*`).

### F: Weights, Paste in ein Modell mit anderem Skelett (`gui/app_modelltab_gewichte.cpp:1029`, Zeilen karte1 eab03e39a)

- Was war: Copy legt je kopiertem Punkt Ort und Gewichtsliste mit Knochennummern ab (`ModellGewichte::kopie`). Die Ablage gilt allen Reitern
  und bleibt beim Laden eines anderen Modells (sie wurde nie geleert). Paste in einem Modell mit anderem Skelett setzte die Nummern
  unveraendert: die Ecke hing an fremden Knochen oder an Nummern ueber die Zahl der Knochen hinaus (die gespeicherte .glm verwies dann auf
  Knochen, die die GLA nicht hat).
- Behebung: Copy merkt die Knochennamen des Skeletts; Paste (beide Arten) setzt die Gewichte nach dem Namen (wie Blender die Vertex Groups
  nach dem Namen zuordnet, ohne Gross-/Kleinschreibung), Knochen ohne Namensgleichen fallen weg. Dasselbe Skelett: die Nummern gelten wie
  bisher (Byte fuer Byte dasselbe Ergebnis).
- Probe: mb2 (Lauf mb_mb2), neuer Teil am Ende: Copy an einer Ecke der Figur (Stormtrooper, _humanoid) nur an ltibia/ltalus/rtibia/rtalus,
  den Gonk laden (gonk.gla: 6 Knochen, ltibia an Stelle 4 statt 5, rtibia an 2 statt 9), Paste an seiner ersten Ecke; Pruefschritt "Paste in
  ein anderes Skelett: dieselben Knochen nach dem Namen, keine fremden Nummern".
- Rot mit exe_p6rot (d522c9d6f, nur der Pruefteil): mb_mb2 40 OK / 1 FEHLER - kopiert 5 ltibia 1,0, im Gonk danach 5 ltalus 1,0 (ein
  fremder Knochen); gruen mit exe_p6gruen (330044ea5): mb_mb2 41/0 - im Gonk 4 ltibia 1,0. Gegenprobe gleiches Skelett mb_test1411
  Teil P (Copy/Paste, Mirror Paste) 11/0 (exe_p6gruen).

### Befunde (nicht behoben)

- B21 (N) `gui/app_modelltab_knochen.cpp:593` rigFuerSkelett: Schluessel nur Skelettname, Knochenzahl, Modellpfad - die Erkennung (Seite der
  Knochen in der Mitte aus den Ecken der LOD-Stufe, `src/modell/rig.cpp:342`) wird nach einem LOD-Wechsel, nach Aenderungen der Gewichte und
  nach "Knochen aendern" am eigenen Skelett nicht neu gerechnet; ebenso `stilFormenHolen` (:604) ohne Stand des Dokuments (rigFormenGriffe
  liest den Inhalt). Folge: Kaesten des Stils CAT bzw. Griffe mit alter Seite/Groesse bis zum naechsten Wechsel von Rig/LOD. Vorschlag:
  Schluessel wie `kette()` (K6) um Pruefsumme der Grundstellung, LOD und dok.stand() bzw. netzStand ergaenzen.
- B22 (N) `gui/app_modelltab_gewichte.cpp:631/640` knochenPaare: `g.paarNeu` (Knochennummer des ersten Knochens eines neuen Paars) bleibt
  ueber Laden und Reiterwechsel stehen; die Anzeige klemmt sie, das Paar wird mit dem Knochen dieser Nummer im neuen Skelett gebildet.
  Vorschlag: in modellGewichteTauschen und beim Laden auf -1.
- B23 (N) `gui/app_karte_xy.cpp` (TEMPO5 f57b56414) g_modellLinien: der Merker der Drahtgitter je Entity vergleicht das Modell als rohen
  Zeiger (`ml.modell != a.modell.get()`). Nach RefreshReferences (`modelleLeeren`) oder `modellVergessen` wird das alte Modell frei; bekommt
  das neu geladene dieselbe Adresse (gleiche Groesse, gleiche Flaechen und Matrix), zeigt die 2D-Ansicht das alte Drahtgitter. Nicht rot
  nachgestellt (haengt an der Wiederverwendung der Adresse). Vorschlag: `std::shared_ptr<const karte::Modell>` im Merker halten (dann kann
  die Adresse nicht wiederverwendet werden, solange er gilt).
- B24 (N) `gui/app_modelltab_ansicht.cpp:3268` modellBmp (Model-Tab, Menue Foto, Blender-Modus fotoSpeichern): `fopen`/`fwrite`, `fclose`
  ungeprueft, schreibt direkt in die Zieldatei - bei vollem Laufwerk eine halbe .bmp und eine alte Datei ueberschrieben; die Aufrufer melden
  ein Scheitern nicht (nur der Erfolg hat eine Meldung). Vorschlag: ueber `bhed::sicherSchreiben` wie die anderen Schreibstellen, bei Fehler
  eine Meldung. (Datei von TEMPO bis 21.11.; heute frei.)

### Gelesen ohne Fund

- S4 Zeile fuer Zeile: `app_modelltab_stapel.cpp` ganz, `app_modelltab_knochen.cpp` (Kette, Szene, Schluessel, Treffen, Bedienung,
  Selbsttest-Schnittstelle; die Zeichenrechnung 820-980 nur ueberflogen), `app_modelltab_gewichte.cpp` ganz, Tauschen der Reiter (Explorer,
  Gewichte, Stapel, Knochen), `app_modelltabs.cpp` Schliessen/Wechseln.
- Neu in karte1: TESTER2111 (Entity-Liste nur bei Aenderung, Sonnen je Himmel, hauptHimmelRechnen, sonnenTeile), ECHTRENNEN (Zustandstext),
  TEMPO5 (Auswahlvolumen/kastenAusserhalb, spielPruefen alle 250 ms, Drahtgitter-Merker -> B23).
- Nicht gelesen: der Rest von S4 (rig, explorer, blender, anim, lod, cwskelett Zeile fuer Zeile), TEMPO5 2D-Rest ausser dem Merker, die
  KAMPF-Dateien (KAMPF4 arbeitet dort).

## PRUEF7 (22.11.): Model-Foto sicher, Teile nach "Remove bolt" nach dem Namen, LOD-Dateien nach dem Speichern, erster Knochen eines neuen Paars

Worktree `Y:\p_ap7`, Zweig `p_pruef7` (Nachfolger von PRUEF6), Werkzeuge `Y:\werkzeuge\pruef2111` (Dateien `p7_*`; B24 aus PRUEF6
`p6_foto_*`).

### F: B24 Model-Foto (`gui/app_modelltab_ansicht.cpp:3268` modellBmp, Menue Foto, Blender-Modus fotoSpeichern)

- Was war: `fopen` direkt auf die Zieldatei, `fclose` ungeprueft - ein Fehler beim Schreiben oder Schliessen (volles Laufwerk) liess eine
  halbe .bmp an der Stelle der alten, und die Meldung sagte "Photo saved".
- Behebung (PRUEF6): ueber `bhed::sicherSchreiben` (daneben schreiben, dann umbenennen), dieselben Bytes; scheitert es, bleibt die alte
  Datei und die Meldung sagt "Could not save: <Pfad>".
- Probe mb1a1 (Lauf mb_funktionen): Fehler beim Schliessen (sicherSchreibenFehlerEinbauen Stufe 2). Rot exe_p6frot (c2b54a60e): 63 OK / 1
  FEHLER (Rueckgabe 1, Datei ersetzt 12,4 MB, "Photo saved"); gruen exe_p6fgruen (f8d3a36a6): 64 OK / 0 FEHLER (Rueckgabe 0, die alte Datei,
  "Could not save").

### F: B19 + B25 "Remove bolt" an einem Tag aus der Mitte (`gui/wof/app_modelltab_mesh.cpp:483` modellFlaechenAbgleichen, `gui/app_modelltab_cwskelett.cpp:259`)

- Was war: Remove bolt nimmt einen Teil aus der Mitte der Teilliste (ein Tag der Datei; neue Bolts haengen hinten an).
  modellFlaechenAbgleichen schnitt die Flaechen des gezeichneten Modells hinten ab (B25, M): jede Flaeche nach dem Tag zeigte Bild und Haut
  ihres Vorgaengers (die gespeicherte Datei war richtig). Rueckgaengig haengte hinten an. Die Zustaende je Teilnummer (B19) - Auge und
  Auswahl (ModellTab), Schneeflocke (Explorer), Edit-Poly-Auge (ENT3A) - galten danach dem Nachbarn.
- Behebung: die Flaechen gehoeren den Teilen nach dem Namen (gleiche Namen der Reihe nach); neue Teile wie bisher (Haut-Bild bzw. das Bild
  der Flaeche mit dem laengsten Namensanfang). Dieselbe Zuordnung zieht Auge, Auswahl, Schneeflocke und Edit-Poly-Auge nach
  (modellTeileUmordnen, modellExplorerTeileUmordnen, modellEnt3aTeileUmordnen). Remove bolt, Strg+Z und Strg+Y gleichen sofort ab (nicht
  erst im naechsten Bild - der Explorer kuerzt seine Listen sonst vorher hinten). Neue Teile hinten (Detach, Grundkoerper) und ihr
  Rueckgaengig ergeben dasselbe wie bisher.
- Probe cwmodell Teil Bolts (Lauf mb_cwmodell): kyle, der erste Tag mit Flaechen dahinter, eine Flaeche dahinter ausgeblendet; Remove bolt,
  dann Rueckgaengig - je Name dieselben Bilder, dieselben ausgeblendeten und eingefrorenen Teile. Rot exe_p7rot (f8d3a36a6): mb_cwmodell 33
  OK / 2 FEHLER (B19 und B20) - nach Remove bolt *hip_bl (Teil 2 von 83) 24 Flaechen mit fremdem Bild (zuerst hips_belt ohne Bild statt
  belt.tga), das Auge auf hips_cap_l_leg_off statt hips_belt, die Schneeflocken verschoben; nach Rueckgaengig stimmte es wieder (hinten
  angehaengt); gruen gruen exe_p7gruen: Bilder anders 0, das Auge bleibt auf hips_belt, die Schneeflocken gleich, ebenso nach Rueckgaengig
  (mb_cwmodell 35/0); auf karte1 fc874baf7 (exe_p7ums) 35/0, D3D11 34/0. Die erste Fassung zog die Zustaende auch im Abgleich des naechsten
  Bilds nach: mb_ap11 X19 rot (Einfuegen als Kind waehlt den neuen Teil schon mit seiner neuen Nummer, die Auswahl fiel weg; mit exe_p7rot
  70/0) - jetzt nur gleich nach Remove bolt, Strg+Z und Strg+Y, mb_ap11 70/0.

### F: B20 LOD-Dateien nach dem Speichern (`gui/app_modelltab_lod.cpp:112` md3DateienAbgleichen)

- Was war: die Dateien name_1.md3 / name_2.md3 neben einer .md3 von der Platte merkte sich die Anzeige je Modellpfad und Ladestand.
  Speichern mit erzeugten LODs schreibt sie neu; nach "Remove LODs" zeigten Gruppe und Tabelle den Stand von vor dem Speichern (ohne
  Dateien: keine Gruppe LODs), bis das Modell neu geladen wurde.
- Behebung: modellLodMd3Schreiben verwirft den Merker nach jeder geschriebenen Datei.
- Probe cwmodell Teil md3: ship_part03.md3 von der Platte, Erzeugen, Speichern, Remove LODs. Rot exe_p7rot: Gruppe LODs nach Remove LODs
  "nein", keine Dateien in der Tabelle, obwohl _1/_2 daneben liegen; gruen gruen: Gruppe LODs da, in der Tabelle ship_part03_1.md3 und
  ship_part03_2.md3 (mb_cwmodell 35/0).
- Offen (Befund wie B17): der Schluessel kennt die Spielordner nicht (ein Spielwechsel bei einer .md3 aus den Archiven).

### F: B22 erster Knochen eines neuen Paars (`gui/app_modelltab_gewichte.cpp:661` knochenPaare)

- Was war: g.paarNeu (Weights, Mirror, letzte Zeile der Paartabelle) ist eine Knochennummer und blieb ueber das Laden eines anderen Modells,
  den Reiterwechsel und eine andere GLA stehen - die Klappliste zeigte und paarte dann den Knochen dieser Nummer im neuen Skelett.
- Behebung: der Name wird mit gemerkt; die Nummer gilt nur, solange dort derselbe Knochen steht.
- Probe test1411 Teil w (Lauf mb_test1411, BHED_T1411=w): ltibia waehlen (alora, _humanoid: 5), den Gonk laden (an 5 ltalus). Rot exe_p7rot:
  mb_test1411 (w) 6 OK / 1 FEHLER - vorher ltibia (5), im Gonk erster Knochen 5 = ltalus; gruen gruen: im Gonk erster Knochen -1
  (mb_test1411 w 7/0, D3D11 6/0).

### Gegenprobe

- exe_p7ums (2be4ec4bf auf karte1 fc874baf7), D3D12: mb_cwmodell 35/0, mb_ap11 70/0, mb_pfix 19/0, mb_pt 43/0, mb_ap2 68/0, mb_fix612b 39/0,
  mb_ent3a 56/0, mb_zustand 17/0, mb_fix612c 36/0, mb_mbv 217/0, mb_md 88/0, mb_funktionen 64/0, mb_test1411 w 7/0; D3D11 mb_cwmodell 34/0;
  vorher mit exe_p7gruen D3D11 mb_funktionen 63/0 und mb_test1411 w 6/0, D3D12 mb_mb2 41/0 und mb_test1411 p 11/0. ctest -j8 295/295, Lints
  0/33.

### Befunde (nicht behoben)

- B21 bleibt (N, nicht rot gezeigt): wirkt nur im Knochenstil CAT ohne Control Rig (Seite der Mittelknochen aus den Ecken); Vorschlag wie
  PRUEF6. Dazu `gui/app_modelltab_anim.cpp:85` skelettSchluessel (Name, Skelett, Knochenzahl): nach "Knochen aendern" am eigenen Skelett
  (Umbenennen) bleibt die erkannte Rig-Vorlage alt.
- B26 (N) `gui/app_modelltab_rig.cpp:183` schichtAendern legt den Schritt an, bevor feststeht, ob sich etwas aendert: Hand pose ohne
  Handknochen (n == 0, Meldung "keine Hand"), Paste pose ohne gleichnamige Knochen (n == 0) und Delete key an einem Bild ohne Schluessel
  legen einen leeren Rueckgaengig-Schritt an und verwerfen das Wiederholen (wie PRUEF5 bei Apply weights). Vorschlag: schichtAendern gibt
  die Kennung zurueck, bei n == 0 `dok.abbrechen()` (nur wenn `dok.obenIst(kennung)`).
- B27 (N, KAMPF4) `gui/app_macht.cpp:66` szenenStand: Hash aus den rohen Zeigern a.kampf/a.machtFolge - neue Plaene nach einem Neuaufbau
  koennen dieselben Adressen bekommen; dann bleiben die Handorte (haendeSpeicher je Figur und Bild) vom alten Aufbau. Vorschlag: ein
  Aufbauzaehler der Szene oder die shared_ptr selbst (weak_ptr) im Merker. Ebenso `:292` machtHuellenTexturen: Schluessel roher
  GlmModel-Zeiger, die Liste waechst ohne Grenze.

### Gelesen ohne Fund

- S4 Zeile fuer Zeile: `app_modelltab_lod.cpp` ganz (Pfade: activeCodePage UTF-8 im Manifest, std::string-Pfade sind gueltig),
  `app_modelltab_cwskelett.cpp` ganz (Euler wie 3ds Max, Knochenwahl, Sequenzen), `app_modelltab_anim.cpp` (Vorlage, Rig erstellen mit
  zusammenlegen - modellRigAnlegen legt keinen Schritt an, Wurzelweg), `app_modelltab_rig.cpp` (Schluessel, Griffe, Zug, Posen, Fussplatte),
  `app_modelltab_explorer.cpp` (Hilfen, Gruppen, Auge/Schneeflocke, Sequenzzeilen), `app_modelltab_blender.cpp` (Messen: perspektivisch
  richtige Baryzentrik, Knochen unter der Maus, Kuerzen nach UTF-8), `app_modelltab_knochen.cpp` Zeichenrechnung (Kappen an der nahen Ebene,
  gestrichelt perspektivisch richtig geteilt, Scheiben, Treffer).
- Neu nach karte1: GRAS (`src/grasflaechen.cpp` Wind gegen MD9 tr_surfacesprites.cpp:202-302, Grenzen der Druecker/Wellen), KAMPF a3b
  (`gui/gpumap_brechung.inc`: Stufen 256/128/64/32, Freigabe setzt die letzte Stufe zurueck), OBJBRUSH2 (`src/karte/geometrieimport.cpp`
  Windungszahl, Zellbaum: Muster), TEMPO5 Teil 2 (`app_karte_xy.cpp` Drahtgitter je Entity: der Merker vergleicht Modell, Flaechen und
  Matrix, eine wiederverwendete Entity-Adresse ist harmlos).

## PRUEF8 (22.11.): Befehle ohne Wirkung ohne leeren Rueckgaengig-Schritt, voller Verlauf, Bewegungspfade, Abschluss der Pruefung

Worktree `Y:\p_ap7`, Zweig `p_pruef8` (Nachfolger von PRUEF7) auf karte1 d77a3c278, Werkzeuge `Y:\werkzeuge\pruef2111` (Dateien `p8_*`).
Probe im Model-Tab: Selbsttest test1411 Teil r (`BHED_T1411=r`, Lauf mb_test1411).

### F: B26 und dasselbe Muster - ein Befehl ohne Wirkung legte einen leeren Rueckgaengig-Schritt an

- Was war: `schichtAendern` (`gui/app_modelltab_rig.cpp:183`) legte den Schritt an, bevor feststand, ob sich etwas aendert; aendern()
  legt das Wiederholen beiseite, erst abbrechen() gibt es zurueck. Paste pose (auch gespiegelt) ohne gleichnamige Knochen, Delete key an
  einem Bild ohne Schluessel (Knochen und Griff der Wurzel) und Hand pose ohne Handknochen hinterliessen einen leeren Schritt, das
  Wiederholen war weg. Dasselbe Muster (git grep `dok.aendern`, die Huellen je Datei): Rolle zuordnen, die der Knochen schon hat
  (`modellRigZuordnen` :547, Rig-Uebersicht), IK Delete key ohne IK-Schluessel (`ikAendern`, `gui/app_modelltab_ik.cpp:96`), im Curve
  Editor Remove redundant keys, Remove static channels und Quaternion filter ohne Wirkung (`aendern` `gui/app_modelltab_kurven.cpp:185`,
  `aufraeumen` :754).
- Behebung: `schichtAendern` und `ikAendern` fragen den Aufrufer, ob sich etwas geaendert hat, und verwerfen sonst den Schritt
  (`abbrechen(schritt)`, das Wiederholen bleibt); `modell::rigSchluesselLoeschen` gibt die Zahl der geloeschten Schluessel; die
  Aufraeum-Werkzeuge geben ihre Zahl an `aendern` (0 und nichts umgewandelt: kein Schritt); dieselbe Zuordnung legt keinen Schritt an.
  Meldungen unveraendert.
- Probe test1411 r: ein echter Schritt (Bindepose der ganzen Figur) wird zurueckgenommen; nach jedem Befehl ohne Wirkung muessen
  Rueckgaengig-Name und Wiederholen gleich bleiben (alora; Hand pose im Gonk). Marker keys / Close loop ohne Schluessel waren im Rot-Lauf
  schon ohne Schritt (ohne gewaehlte Sequenz bricht das Werkzeug vorher ab) - nicht geaendert, siehe B30.

### F: voller Verlauf - ein Befehl ohne Wirkung nahm den aeltesten Schritt weg (`src/modell/dokument.cpp:386`)

- Was war: bei 32 Schritten schob aendern() den aeltesten hinaus; abbrechen() legte das Wiederholen zurueck, den aeltesten nicht - nach
  jedem Befehl ohne Wirkung (alle Stellen mit abbrechen, auch die bisherigen: Esc nach G/R/S, Regler, Gewichte n == 0) reichte
  Rueckgaengig einen Schritt weniger weit.
- Behebung: der hinausgeschobene Schritt liegt wie das Wiederholen beiseite (`untenWeg_`), bis feststeht, dass der neue bleibt.
- Probe: ctest modell_dokument, 32 Schritte, dann aendern + abbrechen, Rueckgaengig bis zum Anfang.

### F: B28 Bewegungspfade nach dem Laden eines anderen Modells (`gui/app_modelltab.cpp:172` modellDokumentLaden)

- Was war: Motion paths merken Knochen- bzw. Tag-Nummern (`ModellPfad`); beim Laden eines anderen Modells blieben sie stehen - die Liste
  zeigte und zeichnete den Knochen dieser Nummer im neuen Skelett (bzw. "-", wenn es ihn nicht gibt).
- Behebung: modellDokumentLaden leert die Pfade wie Anbauten und Auswahl (Blender: Pfade gehoeren der Armatur).
- Probe test1411 r: Pfad an lhumerus (alora), den Gonk laden.

### Rot/Gruen

- Rot exe_p8rot (f03bf23f9, nur die Proben): mb_test1411 r 2 OK / 3 FEHLER - leerer Schritt bei Paste pose, Paste pose flipped,
  Zuordnen gleich, Delete key lhumerus, Delete key root, Hand pose (Gonk), IK Delete key, Remove redundant keys, Remove static channels,
  Quaternion filter; im Gonk 1 Pfad [Knochen 38]. ctest modell_dokument FEHL: 31 Schritte zurueck statt 32, Name 'n0'.
- Gruen exe_p8g3 (ec2b41fd6): mb_test1411 ganz 105 OK / 0 FEHLER (Teil r: kein leerer Schritt bei 6 Befehlen des Rigs und 4 von IK/Kurven,
  im Gonk 0 Pfade), D3D11 mb_test1411 r 4/0; modell_dokument OK (32 Schritte, erster Stand).
- Gegenprobe exe_p8g3: D3D12 mb_mb3 24/0, mb_rig 28/0, mb_mb5 166/0, mb_pfix 19/0, mb_ent2 23/0, mb_ent3b 38/0, mb_mb2 41/0, mb_mb6 39/0,
  mb_ph 31/0, mb_ap1 134/0, mb_ap10 72/0, mb_fix612b 39/0, mb_fix612c 36/0; D3D11 mb_mb3 23/0 (mb_mb5 mit Pausen nach Bildern 4 FEHLER bei
  den Reglern - wie in fremden Laeufen vorher, nicht von hier). ctest -j8 295/295, Lints 0/33, Bau ohne Fehler und Warnung.

### Befunde (nicht behoben)

- B29 (N, nicht rot gezeigt) `gui/app_modelltab_blender.cpp:873-891, 983, 1026, 1133, 1149` Seitenleiste wie Blender: das Loslassen eines
  angefassten Felds kommt nur aus dem Feld selbst (`s.ende`). Wird es nicht mehr gezeichnet, solange es angefasst ist (Auswahl weg,
  Panel zu), bleibt `g_zug` und beim Griff der Zug des Rigs (`rigZieht`) offen; Strg+Z bzw. ein Reiterwechsel (`modellOffenesAbbrechen`)
  verwirft dann den eingegebenen Wert ohne Wiederholen. Wechselt die Auswahl vom Griff zur Flaeche, beendet das Flaechenfeld gleicher
  Kennung ("ort0") den Zug der Flaeche statt des Rigs. Der Versuch, es im Selbsttest nachzustellen (Feld anklicken, tippen, Auswahl weg),
  kam nicht bis zum offenen Zug (das Feld war nach dem Klick nicht aktiv) - darum nur Befund. Vorschlag: das Feld merkt seine Art,
  ein Loslassen nach der Art, und am Ende von `drawModellSeitenleiste` endet ein angefasstes Feld, das im Bild nicht gezeichnet wurde.
- B30 (N, nicht rot gezeigt) dasselbe Muster wie B26 ohne Probe: `gui/app_modelltab_kurven.cpp` poseAnwenden (:799, Pose aus der
  Bibliothek ohne gleichnamige Knochen), modellKvCreateKey (:2147, n == 0), Marker keys/Close loop (:936/:949, ohne Schluessel bei gewaehlter
  Sequenz), zeitenTeilen (:671; mit "vom letzten" zaehlt n die geloeschten Schluessel nicht - dort darf n == 0 nicht "nichts" heissen),
  `gui/app_modelltab_mb3.cpp:343` belegen. Vorschlag: wie aufraeumen die Zahl an `aendern` geben, je mit Probe.
- B21 bleibt (N), B27 bei KAMPF5.

### Gelesen ohne Fund (S4, Bedienteile)

- `app_modelltab_explorer.cpp` zeichneZeile (1157-1563: Zustand der Zeile, Auge/Schneeflocke beider Bedienmodi, Klick/Tooltip/Menue, die
  Probe hinter dem Ende bei Anbau/Griff, Loesen eines Anbaus mitten in der Schleife) und sequenzListe (1643-1770: Suche, Gruppe, Sortieren,
  Clipper mit Zielzeile, Menue; die Zeilen sind eine Kopie, animWaehlen prueft die Nummer).
- `app_modelltab_rig.cpp` Rig-Uebersicht (1656-1832: Flecken, Zuordnen, Liste unklar - die Erkennung wird vorher aktualisiert, alle
  Indizes aus ihr), Gruppen Rig/Pose/Ghosts/Pfade (1490-1654).
- `app_modelltab_blender.cpp` Seitenleiste (666-1189, 1385-1425: Kuerzen nach UTF-8, Zahlenfelder, Knochen lokal wie Blender, Drehmodi,
  Flaechenkasten) - ausser B29 kein Fund.

## Changelog

#### English
- Map editor and menu editor: when saving fails (for example on a full drive), the program says so and the file on disk stays as it was. Before, a failure while closing the file still said "saved" and left half a map or menu behind.
- Map editor: Show motion, Show weather, Glow and Effects as in game are now in the submenu View > Real-time view, Target game, Theme, Language, Interface Scale and Toolbar Button Size in View > Program settings, and the test figure in View > Map tools (JK Studio) - the View menu fits on a 1920 x 1080 screen again. Menus and popups taller than the screen stay on it and scroll instead of covering the menu bar; in the NetRadiant style menus break into columns over the whole screen as in NetRadiant.
- A paused build or a file name that is not valid UTF-8 no longer crashes the program.
- Model tab (Save scene), map editor (shader editor, shader text window, painted texture blending, optimizer reports), texture tags and own menu templates: when saving fails (for example on a full drive), the program says so and the file on disk stays as it was. Before, a failure while closing the file still counted as saved and left half a file behind; the shader text window could even lose the changes when closing.
- AI connection (API key, MCP token, chat history), map editor (brush export to .obj, editor data and build times after a build, geometry import, dropping a model, Export for Blender) and animation (ROFF files): when writing fails (for example on a full drive), the file on disk stays as it was, and the map editor and the animation say so. Before, a failure while closing the file still counted as written and left half a file behind - the stored API key could be lost; the geometry import reported a write error as "Cannot read".
- AI connection: if saving a new API key fails, the panel keeps showing the stored key (which still works) instead of "No key stored". Map editor (AutoCaulk Selected, Update entities only, the model index when opening a .bsp, the command list of the shortcuts dialog, the crash-recovery file) and the updater: when writing fails (for example on a full drive), the file on disk stays as it was and the program says so - AutoCaulk and merging no longer work from half a file, the crash-recovery file is tried again until it can be written, and an update replaces nothing. Model tab, Weights: Apply with nothing painted no longer adds an empty undo step that dropped Redo.
- Model tab, Weights: Paste after copying in a model with another skeleton (another tab or a model loaded later) puts the weights on the bones of the same name; before, the vertices hung on the bone numbers of the old skeleton.
- Model tab: if saving a photo fails (for example on a full drive), the old file stays and the program says so, instead of "Photo saved" with half a picture. Remove bolt on a tag in the middle of the list keeps every surface on its own picture, and the eye, the selection and the freeze stay on the same parts. After saving an .md3 with generated LODs and Remove LODs, the LODs group shows the new name_1.md3 / name_2.md3 next to it. Weights mirror: after loading another model, the last row of the pair table no longer shows a bone of the old skeleton.
- Model tab, Animation: a command that changes nothing (Paste pose without bones of the same name, Delete key on a frame without a key, Hand pose without a hand bone, assigning a bone the role it already has, IK Delete key without a key, cleaning up curves with nothing to remove) no longer adds an empty undo step and keeps Redo; with a full undo history such a command no longer drops the oldest step. Loading another model clears the motion paths instead of showing them on a different bone.

#### Deutsch
- Karten-Editor und Menü-Editor: Scheitert das Speichern (etwa bei vollem Laufwerk), sagt das Programm es, und die Datei auf der Platte bleibt, wie sie war. Bisher hieß ein Fehler beim Schließen der Datei trotzdem „gespeichert“, und eine halbe Karte bzw. ein halbes Menü blieb zurück.
- Karten-Editor: „Bewegung zeigen“, „Wetter zeigen“, „Glow“ und „Effekte wie im Spiel“ stehen jetzt im Untermenü View > Echtzeit-Ansicht, Zielspiel, Farbgebung, Sprache, Bedienoberfläche skalieren und Knopfgröße der Werkzeugleisten in View > Programm-Einstellungen und die Testfigur in View > Karten-Werkzeuge (JK Studio) - das View-Menü passt wieder auf einen Bildschirm mit 1920 x 1080. Menüs und Popups, die höher als der Bildschirm sind, bleiben darauf und rollen, statt die Menüleiste zu verdecken; im Stil von NetRadiant brechen Menüs wie dort über den ganzen Bildschirm in Spalten um.
- Ein angehaltener Bau oder ein Dateiname, der kein gültiges UTF-8 ist, bringt das Programm nicht mehr zum Absturz.
- Model-Tab (Szene speichern), Karten-Editor (Shader-Editor, Fenster Shader-Text, gemalte Texturüberblendung, Berichte des Optimierers), Textur-Tags und eigene Menü-Vorlagen: Scheitert das Speichern (etwa bei vollem Laufwerk), sagt das Programm es, und die Datei auf der Platte bleibt, wie sie war. Bisher galt ein Fehler beim Schliessen der Datei trotzdem als gespeichert, und eine halbe Datei blieb zurueck; das Fenster Shader-Text konnte beim Schliessen sogar die Änderungen verlieren.
- KI-Verbindung (API-Schlüssel, MCP-Token, Chatverlauf), Karten-Editor (Brush-Export als .obj, Editordaten und Bauzeiten nach einem Bau, Geometrie-Import, Modell ablegen, Export for Blender) und Animation (ROFF-Dateien): Scheitert das Schreiben (etwa bei vollem Laufwerk), bleibt die Datei auf der Platte, wie sie war, und Karten-Editor und Animation sagen es. Bisher galt ein Fehler beim Schließen der Datei trotzdem als geschrieben, und eine halbe Datei blieb zurück - der gespeicherte API-Schlüssel konnte verloren gehen; der Geometrie-Import meldete einen Schreibfehler als „Cannot read“.
- KI-Verbindung: Scheitert das Speichern eines neuen API-Schlüssels, zeigt das Feld weiter den gespeicherten Schlüssel (er funktioniert weiter) statt „Kein Schlüssel gespeichert“. Karten-Editor (AutoCaulk Selected, Update entities only, der Modell-Index beim Öffnen einer .bsp, die Befehlsliste des Tastendialogs, die Datei für die Wiederherstellung nach einem Absturz) und Updater: Scheitert das Schreiben (etwa bei vollem Laufwerk), bleibt die Datei auf der Platte, wie sie war, und das Programm sagt es - AutoCaulk und das Zusammenführen arbeiten nicht mehr mit einer halben Datei, die Datei für die Wiederherstellung wird erneut versucht, bis sie sich schreiben lässt, und ein Update ersetzt nichts. Model-Tab, Weights: „Übernehmen“ ohne Gemaltes legt keinen leeren Rückgängig-Schritt mehr an, der das Wiederholen löschte.
- Model-Tab, Weights: „Einfügen“ nach dem Kopieren in einem Modell mit anderem Skelett (anderer Reiter oder später geladen) setzt die Gewichte auf die Knochen gleichen Namens; bisher hingen die Ecken an den Knochennummern des alten Skeletts.
- Model-Tab: Scheitert das Speichern eines Fotos (etwa bei vollem Laufwerk), bleibt die alte Datei und das Programm sagt es, statt „Foto gespeichert“ mit einem halben Bild. „Remove bolt“ an einem Tag in der Mitte der Liste lässt jede Fläche bei ihrem eigenen Bild, Auge, Auswahl und Schneeflocke bleiben an denselben Teilen. Nach dem Speichern einer .md3 mit erzeugten LODs und „Remove LODs“ zeigt die Gruppe LODs die neuen name_1.md3 / name_2.md3 daneben. Weights, Spiegeln: Nach dem Laden eines anderen Modells zeigt die letzte Zeile der Paartabelle keinen Knochen des alten Skeletts mehr.
- Model-Tab, Animation: Ein Befehl ohne Wirkung (Pose einfügen ohne gleichnamige Knochen, Schlüssel löschen an einem Bild ohne Schlüssel, Handpose ohne Handknochen, einem Knochen die Rolle zuordnen, die er schon hat, IK-Schlüssel löschen ohne Schlüssel, Kurven aufräumen, ohne dass etwas wegfällt) legt keinen leeren Rückgängig-Schritt mehr an, und Wiederholen bleibt; bei vollem Verlauf nimmt ein solcher Befehl nicht mehr den ältesten Schritt weg. Beim Laden eines anderen Modells verschwinden die Bewegungspfade, statt an einem anderen Knochen zu erscheinen.

#### 中文
- 地图编辑器和菜单编辑器:保存失败时(例如磁盘已满),程序会提示,磁盘上的文件保持原样。此前关闭文件时出错仍显示“已保存”,并留下半个地图或菜单。
- 地图编辑器:“显示运动”“显示天气”“Glow”和“效果如游戏中”现在位于子菜单“视图 > 实时视图”中;目标游戏、主题、语言、界面缩放和工具栏按钮大小位于“视图 > 程序设置”,测试人物位于“视图 > 地图工具(JK Studio)”——视图菜单又能完整显示在 1920 x 1080 的屏幕上。比屏幕更高的菜单和弹出窗口会留在屏幕内并可滚动,不再遮住菜单栏;在 NetRadiant 风格下,菜单与 NetRadiant 一样在整个屏幕上分栏显示。
- 已暂停的编译或不是有效 UTF-8 的文件名不再导致程序崩溃。
- 模型标签页(保存场景)、地图编辑器(着色器编辑器、着色器文本窗口、绘制的纹理混合、优化器报告)、纹理标签和自定义菜单模板:保存失败时(例如磁盘已满),程序会提示,磁盘上的文件保持原样。此前关闭文件时出错仍被视为已保存,并留下半个文件;着色器文本窗口在关闭时甚至可能丢失更改。
- AI 连接(API 密钥、MCP 令牌、聊天记录)、地图编辑器(将笔刷导出为 .obj、编译后的编辑器数据和编译时间、几何导入、放置模型、Export for Blender)和动画(ROFF 文件):写入失败时(例如磁盘已满),磁盘上的文件保持原样,地图编辑器和动画会给出提示。此前关闭文件时出错仍被视为已写入,并留下半个文件——已保存的 API 密钥可能丢失;几何导入会把写入错误报告为“Cannot read”。
- AI 连接:保存新的 API 密钥失败时,面板会继续显示已保存的密钥(它仍然可用),而不是“未保存密钥”。地图编辑器(AutoCaulk Selected、Update entities only、打开 .bsp 时的模型索引、快捷键对话框的命令列表、崩溃后恢复用的文件)和更新程序:写入失败时(例如磁盘已满),磁盘上的文件保持原样,程序会给出提示——AutoCaulk 和合并不再使用半个文件,崩溃恢复文件会反复尝试直到写入成功,更新不会替换任何文件。模型标签页“权重”:未绘制任何内容时“应用”不再添加一个会清除重做的空撤销步骤。
- 模型标签页“权重”:在骨架不同的模型中复制后再“粘贴”(其他标签页或之后加载的模型),权重会放到同名的骨骼上;此前顶点会挂在旧骨架的骨骼编号上。
- 模型选项卡：保存照片失败时（例如磁盘已满），旧文件保持不变，程序会给出提示，而不再显示“照片已保存”并留下半张图片。对列表中间的标签执行 Remove bolt 后，每个表面保留自己的贴图，眼睛、选择和冻结状态仍留在相同的部件上。保存带有生成 LOD 的 .md3 并执行 Remove LODs 后，LODs 组会显示旁边新的 name_1.md3 / name_2.md3。权重镜像：加载另一个模型后，配对表的最后一行不再显示旧骨架的骨骼。
- 模型选项卡、动画：不产生任何变化的命令（粘贴姿势时没有同名骨骼、在没有关键帧的帧上删除关键帧、没有手部骨骼时的手部姿势、为骨骼分配它已有的角色、没有关键帧时删除 IK 关键帧、清理曲线时没有可删除的内容）不再添加空的撤销步骤，并保留重做；撤销历史已满时，这类命令也不再丢掉最早的一步。加载另一个模型时会清除运动路径，而不是把它们显示在另一根骨骼上。

#### 日本語
- マップエディターとメニューエディター: 保存に失敗したとき(ドライブがいっぱいの場合など)、プログラムがそれを知らせ、ディスク上のファイルは元のままです。これまではファイルを閉じる際のエラーでも「保存しました」と表示され、半分のマップやメニューが残っていました。
- マップエディター: 「動きを表示」「天候を表示」「Glow」「ゲームと同じエフェクト」はサブメニュー「表示 > リアルタイムビュー」に、対象ゲーム・テーマ・言語・UI の拡大率・ツールバーのボタンサイズは「表示 > プログラム設定」に、テストフィギュアは「表示 > マップツール(JK Studio)」に移りました。表示メニューは 1920 x 1080 の画面に再び収まります。画面より高いメニューやポップアップは画面内に収まってスクロールし、メニューバーを覆いません。NetRadiant スタイルでは、メニューは NetRadiant と同じく画面全体を使って列に分かれます。
- 一時停止したビルドや、有効な UTF-8 でないファイル名でプログラムがクラッシュすることはなくなりました。
- モデルタブ(シーンの保存)、マップエディター(シェーダーエディター、シェーダーテキストウィンドウ、ペイントしたテクスチャブレンド、オプティマイザーのレポート)、テクスチャタグ、独自のメニューテンプレート: 保存に失敗したとき(ドライブがいっぱいの場合など)、プログラムがそれを知らせ、ディスク上のファイルは元のままです。これまではファイルを閉じる際のエラーでも保存済みとみなされ、半分のファイルが残りました。シェーダーテキストウィンドウでは閉じるときに変更が失われることもありました。
- AI 接続(API キー、MCP トークン、チャット履歴)、マップエディター(ブラシの .obj エクスポート、ビルド後のエディターデータとビルド時間、ジオメトリのインポート、モデルの配置、Export for Blender)とアニメーション(ROFF ファイル): 書き込みに失敗したとき(ドライブがいっぱいの場合など)、ディスク上のファイルは元のままで、マップエディターとアニメーションがそれを知らせます。これまではファイルを閉じる際のエラーでも書き込み済みとみなされ、半分のファイルが残りました。保存した API キーが失われることもありました。ジオメトリのインポートは書き込みエラーを「Cannot read」と報告していました。
- AI 接続: 新しい API キーの保存に失敗しても、パネルは「キーは保存されていません」ではなく保存済みのキー(引き続き使えます)を表示します。マップエディター(AutoCaulk Selected、Update entities only、.bsp を開くときのモデルインデックス、ショートカットダイアログのコマンド一覧、クラッシュ後の復元用ファイル)とアップデーター: 書き込みに失敗したとき(ドライブがいっぱいの場合など)、ディスク上のファイルは元のままで、プログラムがそれを知らせます。AutoCaulk と統合が半分のファイルで動くことはなくなり、復元用ファイルは書き込めるまで再試行され、アップデートは何も置き換えません。モデルタブ「ウェイト」: 何も塗っていないときの「適用」が、やり直しを消す空の元に戻すステップを追加しなくなりました。
- モデルタブ「ウェイト」: 別のスケルトンのモデル(別のタブ、または後から読み込んだモデル)でコピーしたウェイトを「貼り付け」ると、同じ名前のボーンに設定されます。これまでは頂点が古いスケルトンのボーン番号に割り当てられていました。
- モデルタブ：写真の保存に失敗したとき（ドライブがいっぱいなど）、古いファイルはそのまま残り、プログラムがそれを伝えます。以前は半分の画像のまま「写真を保存しました」と表示されていました。リストの途中にあるタグに Remove bolt を使っても、各サーフェスは自分のテクスチャのままで、目・選択・フリーズも同じパーツに残ります。生成した LOD 付きの .md3 を保存して Remove LODs を実行すると、LODs グループに隣の新しい name_1.md3 / name_2.md3 が表示されます。ウェイトのミラー：別のモデルを読み込んだ後、ペア表の最後の行に古いスケルトンのボーンが表示されなくなりました。
- モデルタブ・アニメーション：何も変更しないコマンド（同名のボーンがない状態でのポーズの貼り付け、キーのないフレームでのキー削除、手のボーンがないときのハンドポーズ、ボーンがすでに持っている役割の割り当て、キーがないときの IK キー削除、削除するものがないカーブの整理）は空の元に戻すステップを追加しなくなり、やり直しも残ります。元に戻す履歴がいっぱいのときに、このようなコマンドで最も古いステップが失われることもなくなりました。別のモデルを読み込むとモーションパスは消え、別のボーンに表示されなくなりました。

#### Español
- Editor de mapas y editor de menús: si falla el guardado (por ejemplo, con el disco lleno), el programa lo indica y el archivo en el disco queda como estaba. Antes, un error al cerrar el archivo seguía diciendo «guardado» y dejaba medio mapa o medio menú.
- Editor de mapas: «Mostrar movimiento», «Mostrar el tiempo», «Glow» y «Efectos como en el juego» están ahora en el submenú Vista > Vista en tiempo real; Juego de destino, Tema, Idioma, Escala de la interfaz y Tamaño de los botones de las barras en Vista > Ajustes del programa, y la figura de prueba en Vista > Herramientas de mapa (JK Studio): el menú Vista vuelve a caber en una pantalla de 1920 x 1080. Los menús y ventanas emergentes más altos que la pantalla se quedan en ella y se desplazan en lugar de tapar la barra de menús; en el estilo NetRadiant los menús se dividen en columnas en toda la pantalla, como en NetRadiant.
- Una compilación en pausa o un nombre de archivo que no es UTF-8 válido ya no bloquean el programa.
- Pestaña Modelo (Guardar escena), editor de mapas (editor de shaders, ventana de texto del shader, mezcla de texturas pintada, informes del optimizador), etiquetas de texturas y plantillas de menú propias: si falla el guardado (por ejemplo, con el disco lleno), el programa lo indica y el archivo en el disco queda como estaba. Antes, un error al cerrar el archivo seguía contando como guardado y dejaba medio archivo; la ventana de texto del shader incluso podía perder los cambios al cerrarse.
- Conexión de IA (clave de API, token MCP, historial del chat), editor de mapas (exportación de brushes a .obj, datos del editor y tiempos de compilación tras compilar, importación de geometría, soltar un modelo, Export for Blender) y animación (archivos ROFF): si falla la escritura (por ejemplo, con el disco lleno), el archivo en el disco queda como estaba y el editor de mapas y la animación lo indican. Antes, un error al cerrar el archivo seguía contando como escrito y dejaba medio archivo; la clave de API guardada podía perderse, y la importación de geometría informaba de un error de escritura como «Cannot read».
- Conexión de IA: si falla el guardado de una clave de API nueva, el panel sigue mostrando la clave guardada (que sigue funcionando) en lugar de «No hay ninguna clave guardada». Editor de mapas (AutoCaulk Selected, Update entities only, el índice de modelos al abrir un .bsp, la lista de comandos del diálogo de atajos, el archivo de recuperación tras un cierre inesperado) y actualizador: si falla la escritura (por ejemplo, con el disco lleno), el archivo en el disco queda como estaba y el programa lo indica; AutoCaulk y la fusión ya no trabajan con medio archivo, el archivo de recuperación se vuelve a intentar hasta que se puede escribir y una actualización no reemplaza nada. Pestaña Modelo, Pesos: «Aplicar» sin nada pintado ya no añade un paso de deshacer vacío que borraba el rehacer.
- Pestaña Modelo, Pesos: «Pegar» tras copiar en un modelo con otro esqueleto (otra pestaña o un modelo cargado después) pone los pesos en los huesos del mismo nombre; antes, los vértices quedaban asignados a los números de hueso del esqueleto anterior.
- Pestaña de modelo: si falla el guardado de una foto (por ejemplo, con el disco lleno), el archivo anterior se conserva y el programa lo indica, en lugar de «Foto guardada» con media imagen. Remove bolt sobre una etiqueta en medio de la lista mantiene cada superficie con su propia imagen, y el ojo, la selección y la congelación siguen en las mismas partes. Tras guardar un .md3 con LOD generados y usar Remove LODs, el grupo LODs muestra los nuevos name_1.md3 / name_2.md3 junto a él. Espejo de pesos: tras cargar otro modelo, la última fila de la tabla de pares ya no muestra un hueso del esqueleto anterior.
- Pestaña Modelo, Animación: un comando que no cambia nada (pegar pose sin huesos del mismo nombre, borrar clave en un fotograma sin clave, pose de mano sin hueso de mano, asignar a un hueso el papel que ya tiene, borrar clave IK sin clave, limpiar curvas sin nada que quitar) ya no añade un paso de deshacer vacío y conserva Rehacer; con el historial lleno, un comando así ya no elimina el paso más antiguo. Al cargar otro modelo se borran las trayectorias de movimiento en lugar de mostrarse en otro hueso.

#### Čeština
- Editor map a editor menu: když se uložení nepodaří (například na plném disku), program to oznámí a soubor na disku zůstane, jaký byl. Dříve chyba při zavírání souboru přesto hlásila „uloženo“ a zůstala polovina mapy či menu.
- Editor map: „Zobrazit pohyb“, „Zobrazit počasí“, „Glow“ a „Efekty jako ve hře“ jsou nyní v podnabídce Zobrazení > Pohled v reálném čase, cílová hra, motiv, jazyk, měřítko rozhraní a velikost tlačítek panelů nástrojů v Zobrazení > Nastavení programu a testovací postava v Zobrazení > Nástroje map (JK Studio) - nabídka Zobrazení se opět vejde na obrazovku 1920 x 1080. Nabídky a vyskakovací okna vyšší než obrazovka na ní zůstanou a posouvají se, místo aby zakryla řádek nabídek; ve stylu NetRadiant se nabídky jako v NetRadiantu dělí do sloupců přes celou obrazovku.
- Pozastavené sestavení nebo název souboru, který není platné UTF-8, už program neshodí.
- Karta Model (Uložit scénu), editor map (editor shaderů, okno textu shaderu, malované prolínání textur, zprávy optimalizátoru), štítky textur a vlastní šablony menu: když se uložení nepodaří (například na plném disku), program to oznámí a soubor na disku zůstane, jaký byl. Dříve se chyba při zavírání souboru přesto počítala jako uloženo a zůstala polovina souboru; okno textu shaderu mohlo při zavření dokonce ztratit změny.
- Připojení AI (klíč API, token MCP, historie chatu), editor map (export brushů do .obj, data editoru a časy sestavení po sestavení, import geometrie, vložení modelu přetažením, Export for Blender) a animace (soubory ROFF): když se zápis nepodaří (například na plném disku), soubor na disku zůstane, jaký byl, a editor map i animace to oznámí. Dříve se chyba při zavírání souboru přesto počítala jako zapsáno a zůstala polovina souboru – uložený klíč API se mohl ztratit; import geometrie hlásil chybu zápisu jako „Cannot read“.
- Připojení AI: když se nepodaří uložit nový klíč API, panel dál ukazuje uložený klíč (ten stále funguje) místo „Není uložen žádný klíč“. Editor map (AutoCaulk Selected, Update entities only, index modelů při otevření .bsp, seznam příkazů dialogu zkratek, soubor pro obnovení po pádu) a aktualizátor: když se zápis nepodaří (například na plném disku), soubor na disku zůstane, jaký byl, a program to oznámí – AutoCaulk a slučování už nepracují s polovinou souboru, soubor pro obnovení se zkouší znovu, dokud se nepodaří zapsat, a aktualizace nic nenahradí. Karta Model, Váhy: „Použít“ bez namalovaného obsahu už nepřidává prázdný krok zpět, který mazal krok znovu.
- Karta Model, Váhy: „Vložit“ po kopírování v modelu s jinou kostrou (jiná karta nebo později načtený model) přiřadí váhy kostem stejného jména; dříve vrcholy visely na číslech kostí staré kostry.
- Karta modelu: když se uložení fotky nezdaří (například při plném disku), starý soubor zůstane a program to oznámí, místo „Fotka uložena“ s polovinou obrázku. Remove bolt na tagu uprostřed seznamu ponechá každé ploše její vlastní texturu a oko, výběr i zmrazení zůstanou u stejných částí. Po uložení .md3 s vygenerovanými LOD a Remove LODs ukáže skupina LODs nové name_1.md3 / name_2.md3 vedle něj. Zrcadlení vah: po načtení jiného modelu už poslední řádek tabulky párů neukazuje kost starého skeletu.
- Karta Model, Animace: příkaz, který nic nezmění (vložení pózy bez kostí stejného jména, smazání klíče na snímku bez klíče, póza ruky bez kosti ruky, přiřazení role, kterou kost už má, smazání klíče IK bez klíče, úklid křivek, když není co odstranit), už nepřidá prázdný krok zpět a Znovu zůstane; při plné historii už takový příkaz neodstraní nejstarší krok. Načtení jiného modelu smaže dráhy pohybu, místo aby se zobrazily na jiné kosti.
