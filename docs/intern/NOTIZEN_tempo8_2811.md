# TEMPO8 (28.11.): "Show All" im Texturbrowser haengt bis zu 45 s

Auftrag vom Hauptchat: TEMPO7 hatte im Selbsttest gemessen, dass das Bild der Handlung "Show All" (zuvor 12 Verzeichnisse der Karte, dann
Show All, 1381 Shader) 35-45 s im Hauptfaden dauert (`docs/intern/NOTIZEN_tempo7_2811.md` Abschnitt 5). Nachstellen wie beim Nutzer
(Karten-Editor mit den Jedi-Academy-Daten), Profil, beheben bei gleichem Ergebnis (gleiche Trefferliste, Reihenfolge, Vorschaubilder,
fertiges Bild), Vorbild NetRadiant-Custom, kein Bild ueber ~50 ms. Worktree `Y:\p_ap5`, Zweig `p_tempo8` (auf TEMPO7, umgesetzt auf
karte1 26447be65). Werkzeuge `Y:\werkzeuge\tempo` (Dateien `t8_*`, `UEBERGABE.md` Abschnitt "TEMPO8 ab 28.11."). Ein Agent (Opus 5.5)
von mehreren parallel.

| Massnahme | Ergebnis |
|---|---|
| c Bildgroesse ohne Bildpunkte (`image::mass`) | gebaut (Wahl des Hauptchats vor a): dieselben Leser mit Schalter, ok/Breite/Hoehe immer wie `decode` |
| a Verzeichnisse im Hintergrund | gebaut (Klicks blieben nach c bis 1,7 s): die Masse in Arbeitsfaeden, das Verzeichnis kommt mit dem Aufruf von bisher |
| b JPEG-Leser schneller | gebaut (freigegeben nach c): Byte fuer Byte gleich - Huffman, IDCT, Runden, Proben |

Schalter fuer rot im selben Programm: `BHED_TEMPO8_VORHER` mit den Buchstaben c (bildMass entpackt das ganze Bild), a (ein Verzeichnis
sofort im Hauptfaden), j (JPEG-Leser wie vorher); `gui/karte_tempo8.h`, im Kern `src/karte/texturen.cpp` (c) und `src/image_jpeg.cpp`
(j, dazu `image::tempo8JpegVorher` je Faden fuer den Vergleich). Selbsttest `ke_tempo5` (Karte aus `TR_TEMPO5_KARTE`, wie bei TEMPO5-7
die Ersatzkarte im Werkzeugordner, nie im Repo); neue Teile nur ausdruecklich: `BHED_TEMPO5=klicks` (wie ein Nutzer), `mass` und `jpeg`
(Gleichheit ueber alle Bilder der Spieldaten). Jedi-Academy-Originaldaten ueber `TR_CFG=...behaved_jaorig.cfg` (GameData\base).

## 1. Nachgestellt: wo die Zeit hingeht

### Profil (p2_, ke_tempo5 Teil texsuche, Ersatzkarte, Daten wie bei TEMPO7, Programm = TEMPO7, unter Last)
- Handlung texbrowser_showall 47,1 s Wanduhr, der Hauptfaden zu 95 % rechnend. Selbst: ~80 % JPEG (`src/image_jpeg.cpp`: inverseDct
  14,6 %, decodeJpeg 14,1 % (Farbumrechnung, Ablegen), `std::lround`/roundf/ftou32 ~28 % (IDCT und Farbumrechnung), decodeHuffman
  7,2 %, BitReader 6,7 %), ~9 % inflate (pk3), PNG 1,5 %.
- Kette (Stand TEMPO7, in karte1 26447be65): die Handlung ruft 12x `texturVerzeichnisZeigen` (= der Klick auf ein Verzeichnis im Baum,
  `gui/app_karte_texturen.cpp` baumAktivieren) und dann `ShowAllTextures`. `TexturBrowser::verzeichnisZeigen`
  (`src/karte/texturbrowser.cpp`) -> `AktiveShader::holen` je neuem Shader -> `Texturinventar::bildMass` (`src/karte/texturen.cpp`) ->
  `bildGroesse` entpackt fuer die Groesse jedes Editorbild ganz (`image::decode`), nacheinander im Hauptfaden: ~1300 Bilder, ~36 ms je Bild.
  Die Vorschaubilder der sichtbaren 40 entpackt das Bildlager danach noch einmal in seinen Faeden.
- `TexturBrowser::alleZeigen` (Show All) schaltet nur um: ~1 ms (Messung k1 unten), vor und nach den Verzeichnissen.

### Beim Nutzer (Teil klicks: Show All gleich nach dem Oeffnen, dann je Klick ein Verzeichnis, dann Show All; Jedi-Academy-Daten)
Dasselbe, aber je Klick: jeder Klick auf ein Verzeichnis steht so lange, wie seine neuen Bilder brauchen; Show All danach ist sofort da.
Im Selbsttest liegen die 12 Klicks in einem Bild, darum die 35-47 s auf einmal. Zahlen je Klick: Abschnitt 5 (rot).

### NetRadiant-Custom (Quelle 20260114)
- `TextureBrowser_ShowDirectory` (texwindow.cpp:708) fordert jeden Shader und jedes Bild des Verzeichnisses sofort an
  (`TextureCategoryLoadShader` :654, `TexturePath_loadTexture` :677 -> `QERApp_Shader_ForName` -> `CShader::realise`: das Bild wird
  ganz geladen und hochgeladen). Der Baum (:1203), der Doppelklick (:747) und die Startshader tun das hinter
  `ScopeDisableScreenUpdates( dir, "Loading Textures" )` - einem modalen Fenster (mainframe.cpp:757 create_wait_dialog,
  ApplicationModal): NRC laedt nicht nach und nach, das Programm steht, bis alles da ist.
- `TextureBrowser_showAll` (:1944) laedt nichts, es schaltet Hide Unused um.
- Uebernommen: dieselbe Folge, dieselben Shader und Bilder, dieselbe Anzeige danach. Nicht uebernommen: das Stehen (das modale Fenster);
  stattdessen bleibt das Fenster bedienbar und der Browser zeigt "Loading Textures" mit dem Verzeichnis, solange es dauert.

## 2. Massnahme c: die Groesse ohne Bildpunkte (`image::mass`)

- Vorschlag des Hauptchats: die Groesse aus dem Dateikopf. Allein ist das nicht genau: `bildGroesse` liefert heute 64x64 und "nicht
  gefunden" (notex), sobald `image::decode` scheitert - auch nach einem gueltigen Kopf (JPEG "bad AC/DC code" mitten in den Daten, PNG
  inflate-Fehler, zu kurze Daten oder ein Filterbyte > 4, TGA abgeschnittene RLE-Pakete); `Dateisystem::dateiLesen` nimmt bei einem
  kaputten pk3-Eintrag das naechste Archiv.
- Darum: die Datei wird wie bisher ganz gelesen, und dieselben Leser laufen mit dem Schalter `nurMass` (`include/bhed/image.h`
  `image::mass`, `decodeTga/decodePng/decodeJpeg(..., nurMass)`): alles, woran das Lesen scheitern kann, laeuft unveraendert (Kopf,
  Kennungen, Tabellen, alle Huffman-Daten auch progressiv mit den Koeffizienten, an denen die Verfeinerung haengt, inflate, die
  Filterbytes je Zeile, der Weg ueber die RLE-Pakete); weg bleibt nur, was nicht scheitern kann (IDCT, Hochrechnen, Farbumrechnung,
  Filter rechnen, Bildpunkte schreiben und ihre Puffer). Kein zweiter Parser, also keine zweite Fehlerlogik. Einzige Abweichung: die
  grossen Puffer werden nicht angelegt (anders nur bei Speichermangel).
- `Texturinventar::bildGroesse` nimmt `image::mass`; rot `BHED_TEMPO8_VORHER=c`. Zaehler `karte::bildMassZahlen()` (gelesen, Zeit).

## 3. Massnahme a: Verzeichnisse im Hintergrund

Nach c standen die Klicks noch bis 1,7 s (Messung k1, Abschnitt 5) - nach der Regel des Hauptchats (ueber ~100 ms) also a:
- `gui/app_karte_texturen.cpp`: `texturVerzeichnisZeigen` (Baum, "Recent", "-> system/", Startshader), der Doppelklick und
  "-> Shader's Folder" stellen einen Auftrag hinten an. Ein `MassLader` (2-8 Faeden, ein Viertel der Kerne) liest die Masse seiner Namen
  (`Texturinventar::bildMass`, gemerkt im Inventar). Sobald alle da sind, laeuft genau der Aufruf von bisher
  (`TexturBrowser::verzeichnisZeigen`/`verzeichnisDesShaders` finden die Masse gemerkt) - hoechstens ein Verzeichnis je Bild. Sind schon
  alle da und wartet nichts davor, sofort im selben Aufruf wie bisher.
- Die Befehle des Browsers (`texturBefehl`: Show All, Show In Use, Flush & Reload, die Schalter) stellen sich hinter wartende
  Verzeichnisse - in der Folge der Klicks, wie bei NRC, wo vor dem Ende des modalen Ladens nichts anderes drankam. Alles andere (Rollen,
  Filter, eine Textur waehlen) geht sofort.
- `src/karte/texturbrowser.cpp`: `TexturBrowser::verzeichnisTeile` - was ShowDirectory anfordert und nicht an den schon angeforderten
  Shadern haengt (die Definitionen mit dem Praefix, die Bilder je Bildmodul, die Warnungen), einmal je Auftrag gerechnet (die Suche im
  Dateisystem kostet ~15 ms je Verzeichnis); die angeforderten Namen ohne Definition kommen beim Aufruf dazu - dieselben Namen in
  derselben Folge wie bisher in einem Durchgang. `verzeichnisVon` wie `verzeichnisDesShaders`.
- Flush & Reload: der MassLader wird vorher geleert (kein Faden liest im Inventar, waehrend es neu laedt), wartende Auftraege rechnen
  ihre Teile neu. Wechsel des Spiels: was noch wartet, laeuft sofort zu Ende (mit dem bisherigen Spiel), dann das neue.
- Anzeige: oben links im Browser "Loading Textures: textures/<dir>  n / m  (+k)" (Bilder mit Mass / alle, weitere Verzeichnisse
  dahinter), neuer Text `KeTexLaden` in 6 Sprachen (`tools/i18n_tempo8.py`). `kameraBrauchtBilder` haelt die Hauptschleife wach,
  `kameraBilderFertig` (Selbsttests, Fotos) wartet mit, `texturenLaden()` fuer die Selbsttests.
- Rot: `BHED_TEMPO8_VORHER=a` (sofort im Hauptfaden wie bisher).

## 4. Massnahme b: der JPEG-Leser schneller, Byte fuer Byte gleich (`src/image_jpeg.cpp`)

- Huffman ohne Einzelbits: `BitReader::vorschau` liefert die naechsten 16 Bits genau so, wie 16 Aufrufe von `bit()` sie liefern wuerden -
  nur, wenn dabei nichts Besonderes geschieht (kein Ende der Daten, keine Kennung, kein frueherer Ueberlauf; schnell, wenn die Bits noch
  im Byte stehen oder die naechsten zwei Bytes kein 0xFF sind); die ersten 8 Bits gehen ueber
  eine Tabelle je Huffman-Tabelle (dieselbe Pruefung je Laenge wie bisher), dann verbraucht `ueberspringen` genau so viele Bits.
  Sonst Bit fuer Bit wie bisher - die Sonderfaelle (Ueberlauf an einer Kennung, Ende) bleiben auf dem alten Weg.
- IDCT: dieselben float-Schritte je Bildpunkt in derselben Folge (`sum = 0; sum += (scale * Wert) * cos; * 0.5`), nur je x eine
  SSE2-Spur (SSE2 rechnet je Spur wie skalar, ohne FMA); die Tabelle einmal (vorher je Aufruf die Pruefung, auch ein Wettlauf zwischen
  Faeden). Runden: `lroundGenau` = `std::lround(float)` ohne Sprung und ohne die Laufzeitbibliothek - in double ist x + 0.5 bzw. x - 0.5
  exakt (float hat 24 Bit, double 53), der Wandel nach long schneidet zum Nullpunkt hin ab, das ist Runden mit halben Werten vom
  Nullpunkt weg; ausserhalb von long, unendlich und NaN `std::lround` selbst. (Der erste Versuch mit Abschneiden und Rest war genau,
  aber mit Spruengen: im Profil p5 noch 22 % des Lesens.)
- Zusammensetzen: die Spalte und Zeile der Proben je Komponente einmal je Bildspalte/Bildzeile statt je Bildpunkt (dieselben Zahlen wie
  `sampleOf`), dieselbe Umrechnung.
- Rot: `BHED_TEMPO8_VORHER=j` bzw. `image::tempo8JpegVorher(true)` je Faden.

## 5. Messung (allein unter der Messsperre, im Wechsel n r n r)

### Je Klick wie ein Nutzer (Teil klicks, Jedi-Academy-Daten, Ersatzkarte; Schlussmessung s2 12:20-12:31, Programm b3 = Endstand)
rot = `BHED_TEMPO8_VORHER=acj` (alles wie vor TEMPO8) im selben Programm. "Klick" = das Bild des Klicks, "danach" = das laengste Bild
danach bis ruhig, "da" = bis das Verzeichnis und seine Vorschaubilder da sind (ruhig). Zwei Laeufe je Seite (n1/n2, r1/r2), ms.
| Verzeichnis (neue Bilder) | rot Klick | gruen Klick | gruen danach | gruen da | rot da |
|---|---|---|---|---|---|
| common/ (91) | 365 / 380 | 6,0 / 5,1 | 5,4 / 5,2 | 118 / 101 | 398 / 405 |
| hoth/ (152) | 2435 / 2322 | 5,7 / 5,3 | 4,1 / 21,6 | 476 / 463 | 2729 / 2584 |
| kejim/ (121) | 348 / 359 | 6,9 / 5,8 | 5,3 / 5,0 | 67 / 68 | 409 / 418 |
| korriban/ (67) | 1453 / 1374 | 5,9 / 5,5 | 3,8 / 3,7 | 247 / 247 | 1568 / 1484 |
| rift/ (82) | 1018 / 1023 | 5,1 / 5,5 | 19,9 / 12,7 | 176 / 179 | 1109 / 1109 |
| skies/ (145) | 4737 / 4722 | 5,6 / 5,1 | 26,3 / 8,6 | 801 / 762 | 5724 / 5698 |
| system/ (32) | 18 / 19 | 7,4 / 5,7 | 5,1 / 5,5 | 24 / 22 | 34 / 35 |
| vjun/ (163) | 2134 / 2177 | 7,8 / 5,4 | 3,6 / 5,8 | 231 / 224 | 2246 / 2272 |
| yavin/ (167) | 2214 / 2259 | 5,4 / 5,3 | 3,6 / 3,6 | 197 / 205 | 2324 / 2359 |
| drei Verzeichnisse ohne neue Bilder | 4,9-5,7 | 5,0-6,5 | <= 1,0 | 5-6 | 5-9 |
| Show All (vor und nach den Klicks) | 0,7-1,3 | 0,8-1,0 | <= 5,8 | 4-5 | 4-5 |
- Gruen steht kein Bild ueber 26,3 ms (vorher bis 4,7 s); das Verzeichnis ist 1,4- bis 12-mal frueher da (system/ mit 32 kleinen
  Bildern 1,4-mal, die grossen 3,4- bis 12-mal; Summe der neun 2,3 s gegen 16,5 s). Im Bild des Klicks steckt die Suche im Dateisystem (Teile 3,9-6,5 ms); das Zeigen selbst (der Aufruf von bisher mit
  gemerkten Massen) 0,3-1,8 ms.
- Nur c (Messung k1 10:45-10:49, Programm m2, ohne a und b, im Hauptfaden): je Klick schon 3- bis 5-mal schneller als rot (skies
  1670/1576 gegen 8267/5146 ms, hoth 1273/1183 gegen 3791/2549), aber noch bis 1,7 s in einem Bild - darum a.
- Lange Bilder unter Last (vor der Sperre, Laeufe fb1n/fb2n): bis 54-87 ms nach einzelnen Klicks, ohne dass der Browser, das Zeigen, die
  Teile oder das Anlegen der Vorschaubilder lang waren (Zaehler, Profil p4: der Hauptfaden zu ~50 % rechnend) - Verdraengung durch
  die Faeden des Programms (die Selbsttests laufen mit Leerlauf-Prioritaet) und andere Laeufe. Darum laufen die Faeden des MassLaders
  unter normal (`platform::fadenUnterNormal`).

### Der Fall aus dem Auftrag (Teil texsuche wie bei TEMPO7: 12 Verzeichnisse in einem Bild, dann Show All; Daten wie bei TEMPO7)
| | r1 | r2 | n1 | n2 |
|---|---|---|---|---|
| Bild der Handlung | 34 466 ms | 34 101 ms | 41,0 ms | 38,2 ms |
| laengstes Bild danach | 19,7 ms | 20,1 ms | 32,3 ms | 43,6 ms |
| bis alles da ist (ruhig) | 34 738 ms | 34 283 ms | 2 662 ms | 2 562 ms |
- Gruen kommen die 12 Verzeichnisse eines nach dem anderen (hoechstens eines je Bild); im Bild der Handlung stehen zwei Suchen im
  Dateisystem (mit den Daten von Movie Duels je 24-36 ms, 76 000 Dateien), die der anderen kommen je eine in den folgenden Bildern.
- Weil der Browser jedes Verzeichnis zeigt, sobald es da ist, legt das Bildlager auch die Vorschaubilder der Zwischenstaende an (223 statt
  40) - so wie bei einem Nutzer, der die Verzeichnisse nacheinander ansieht; das fertige Bild ist dasselbe (Abschnitt 6).

### Bildleser (Teile mass und jpeg ueber alle Bilder der Jedi-Academy-Daten, 8 Faeden, Summe der Faeden; Lauf mj2, Programm b3)
- Groesse: `image::decode` 76,8 s, `image::mass` 31,4 s fuer die 5875 Originale (mit b; vor b decode 128,2 s / mass 34,0 s, Lauf ms1).
- JPEG (4271): vorher 110,2 s, neu 54,9 s - der Leser ist doppelt so schnell. Das hilft ueberall, wo JPEG gelesen wird (Bildlager der
  Kamera und des Browsers, Spielbild, Karte oeffnen, Modelle).

## 6. Gleiches Ergebnis

- `image::mass` = `image::decode` (ok, und mit ok Breite und Hoehe): alle 5875 Bilder der Jedi-Academy-Daten (TGA 470, PNG 1134, JPEG
  4271) und je Bild 16 verfaelschte Fassungen, 99 875 Faelle, 0 Abweichungen (davon 69 539 verfaelschte lesbar, die anderen nicht -
  beide Seiten geprueft); imagetest: jede Laenge und jedes einzeln gekippte Byte (xor 0xFF, 0x01) von sechs Proben (TGA, TGA RLE,
  JPEG baseline und progressiv, PNG RGBA und mit Farbtabelle), 14 424 Faelle gleich; leserfuzz: 3000 Mutanten aus 36 Jedi-Academy-Saaten
  ohne Abbruch (der Test bricht ab, sobald mass abweicht).
- JPEG neu = vorher Byte fuer Byte (ok, Fehlertext, Breite, Hoehe, Alpha, alle Bildpunkte): 4271 JPEG und je 16 Fassungen, 72 607 Faelle,
  0 Abweichungen; imagetest jede Laenge und jedes gekippte Byte (xor 0xFF, 0x01, 0x80) beider JPEG-Proben, 17 722 Faelle gleich.
- Texturbrowser (klicks, alle Laeufe rot und gruen): 1092 aktive Shader, 302 ohne Bild, Pruefsumme der Liste (Name, Breite, Hoehe,
  notex, Art in ihrer Folge) 999916d1c5d5e3fe, Verzeichnis '', Hide Unused aus - gleich.
- texsuche (wie TEMPO7): Lage und alle Stufen aller sichtbaren Vorschaubilder von der Grafikkarte rot = gruen = TEMPO7: karte 'w'
  1cc463ca816c604c, karte 'wall' c4ef3282553db4ea / dfb21f929174a59b, viele ef92a8b10f33327d / 606096a6911e0c55, viele 'w'
  81d7c60805efc98a, viele 'wall' 781d225604099204 / c3cb7d08e4e19f4f.
- Bildmass gelesen gruen 1312/1313 statt 1309: zwei wartende Verzeichnisse fordern denselben Namen an, zwei Faeden lesen ihn - dasselbe
  Mass, gemerkt einmal.

## 7. Gegenprobe (Endstand auf karte1 26447be65; Programm b3, die Selbsttest-Korrektur unten in b4)

- D3D12 (`BHED_TEMPO5_PROBE=1`): ke_stufe8 48, ke_befehle 1667, ke_bau 624, ke_karte 397 (1 uebersprungen, Daten fehlen - wie bei
  TEMPO6/7), tutgeo 25, texturliste 10, ke_tester2111 44, grafik 22 - je 0 FEHLER. ke_tempo5 (Ersatzkarte, Probe, msaa1) 8 OK, rot
  (`BHED_TEMPO7_VORHER=am BHED_TEMPO8_VORHER=acj`) 3 OK, je 0 FEHLER; alle 22 Pruefsummen gruen = rot, Fotos = TEMPO5-7 (Kamera
  841d57dcb8eb4043 / 6681c9572d0fac97, 2D 89ccc133b72d6318 / 391afd6fd7503109, Modell-Browser 8436df538de9a703, Auswahl
  2ad9dffc1ff2ca71 / aa19e000d944d682). ke_tempo (SUMME, MSAA1, Probe) 2 OK, 31 Pruefsummen = Erwartung (TEMPO6).
- ke_grund war rot (1-2 FEHLER in beiden Versuchen): "Doppelklick: Verzeichnis gezeigt ..." und "Doppelklick: Verzeichnis des Shaders
  (common/)" (`gui/selbsttest_karte1bis2.inc`) pruefen 0,2 s nach einem Doppelklick im Baum bzw. auf eine Textur - mit a laedt das
  Verzeichnis dann noch. Behoben im Selbsttest (warten auf `texturenLaden()`, wie an den sieben Stellen mit `texturVerzeichnisZeigen`);
  ke_grund neu mit b4 (bd7a6acd6): 762 OK / 0 FEHLER (wie bei TEMPO7).
- D3D11 (`BHED_D3D12=0`): ke_tempo 1 OK (31 Pruefsummen = Erwartung), ke_tempo5 7 OK (22 Pruefsummen = D3D12 bis auf den
  Modell-Browser 2f54db788e02cf39, wie bei TEMPO6/7 unter D3D11), grafik_d3d11 21 OK - je 0 FEHLER.
- ctest -j8 im eigenen Bauordner (ALL_BUILD auf dem Endstand): 295 / 295 gruen. Lints 0 von 33 rot; gen_i18n.py (7171 Texte, einer
  neu) und gen_hilfe_orte.py ohne Unterschied.
- Gemeinsame Dateien: `include/bhed/image.h`, `src/image.cpp`, `src/image_jpeg.cpp`, `src/image_png.cpp` (alle Bildleser),
  `include/bhed/karte/texturen.h`, `src/karte/texturen.cpp`, `include/bhed/karte/texturbrowser.h`, `src/karte/texturbrowser.cpp`,
  `gui/app_karte_texturen.cpp`, `gui/app_karte_cam.cpp` (kameraBrauchtBilder, kameraBilderFertig, texturBilderAnhalten),
  `gui/karteneditor.h`, `gui/platform_win32.cpp`, i18n (`include/bhed/i18n.h`, `src/i18n.cpp`, `tools/gen_i18n.py`,
  `tools/i18n_sprache_es.py`, `_cs.py`, neu `tools/i18n_tempo8.py`), Selbsttests `gui/selbsttest.cpp`, `selbsttest_tempo5.inc`,
  `selbsttest_karte1bis2.inc`, `selbsttest_karte3bis5.inc`, `selbsttest_texturliste.inc`, Tests `tests/imagetest.cpp`,
  `tests/leserfuzz.cpp`; neu `gui/karte_tempo8.h`.

## 8. Offen / am Rand (nicht gebaut)
- Die Tag-Suche (Tags GUI, "Searching...") und die Texturliste lesen Masse weiter im Hauptfaden - jetzt ueber `image::mass`, also etwa ein
  Viertel der Zeit; selten viele auf einmal.
- inflate (pk3) liest Huffman Bit fuer Bit (~9 % beim Entpacken, im Pruefmodus mehr) - ein Thema des Kerns (`src/inflate.cpp`), wie b
  pruefbar (pk3-Inhalte alt = neu).
- Mit den Daten von Movie Duels kostet die Suche im Dateisystem je Verzeichnis 24-36 ms (`Dateisystem::dateien` geht ueber alle
  Eintraege aller Archive) - im Bild des Klicks; ein Verzeichnisindex im Dateisystem waere der Weg (Kern).
- Movie-Duels-Bilder sind nicht geprueft (shank: "erstmal nur JKA"); der Teil mass/jpeg prueft sie mit der Vorgabe-cfg genauso.
- Handbuch: kein Bild betroffen (die Anzeige "Loading Textures" steht nur waehrend des Ladens, Fotos warten auf `kameraBilderFertig`).
  Text nachgezogen (Auftrag main): Absatz "Einen Ordner oeffnen" im Abschnitt Texturen der Seite Karten-Editor in 6 Sprachen
  (`tools/handbuch/inhalt_tempo8.py`, eingehaengt in `inhalt_karteneditor.py`, `inhalt_es.py`, `inhalt_cs.py`); handbuch_sprachen,
  handbuch_suche, handbuch_bildlicht gruen, es/cs 0 Texte englisch.

## 9. Changelog (nur, was Nutzer merken)
- EN: Map editor: opening a texture folder in the texture browser (tree, Recent, Shader's Folder, double click) no longer freezes the
  editor - the sizes of its images are read in the background without unpacking the pictures, and the folder appears as soon as they are
  there, with the same textures, order and thumbnails; meanwhile the browser shows "Loading Textures" with the progress, and Show All,
  Show In Use and Flush & Reload wait their turn. A folder like skies/ appears after 0.8 s instead of freezing the editor for 4.7 s.
  JPEG images load twice as fast everywhere, byte for byte the same.
- DE: Karteneditor: einen Texturordner im Texturbrowser oeffnen (Baum, Recent, Ordner des Shaders, Doppelklick) laesst den Editor nicht
  mehr stehen - die Groessen seiner Bilder werden im Hintergrund gelesen, ohne die Bilder zu entpacken, und der Ordner erscheint, sobald
  sie da sind, mit denselben Texturen, derselben Reihenfolge und denselben Vorschaubildern; solange zeigt der Browser "Loading Textures"
  mit dem Fortschritt, und Show All, Show In Use und Flush & Reload kommen danach dran. Ein Ordner wie skies/ ist nach 0,8 s da, statt
  den Editor 4,7 s anzuhalten. JPEG-Bilder laden ueberall doppelt so schnell, Byte fuer Byte gleich.
- 中文：地图编辑器：在纹理浏览器中打开纹理文件夹（目录树、Recent、着色器所在文件夹、双击）不再让编辑器卡住——其图像的尺寸在后台读取，无需解压图像；尺寸齐全后文件夹即显示，纹理、顺序和缩略图都完全相同；在此期间浏览器显示“Loading Textures”及进度，Show All、Show In Use 和 Flush & Reload 依次排在其后执行。像 skies/ 这样的文件夹 0.8 秒后即可显示，而不再让编辑器停顿 4.7 秒。JPEG 图像在各处的加载速度提高一倍，逐字节完全相同。
- 日本語：マップエディター：テクスチャブラウザーでテクスチャフォルダーを開いても（ツリー、Recent、シェーダーのフォルダー、ダブルクリック）
  エディターが止まらなくなりました。画像を展開せずにサイズだけをバックグラウンドで読み込み、そろった時点でフォルダーが表示されます。テクスチャ、
  順序、サムネイルは同じです。その間ブラウザーには進捗付きで「Loading Textures」と表示され、Show All、Show In Use、Flush & Reload は
  その後に実行されます。skies/ のようなフォルダーはエディターを 4.7 秒止める代わりに 0.8 秒後に表示されます。JPEG 画像はどこでも
  2 倍の速さで読み込まれ、1 バイト単位で同じです。
- ES: Editor de mapas: abrir una carpeta de texturas en el navegador de texturas (árbol, Recent, carpeta del shader, doble clic) ya no
  congela el editor: los tamaños de sus imágenes se leen en segundo plano sin descomprimir las imágenes, y la carpeta aparece en cuanto
  están todos, con las mismas texturas, el mismo orden y las mismas miniaturas; mientras tanto el navegador muestra "Loading Textures" con
  el progreso, y Show All, Show In Use y Flush & Reload esperan su turno. Una carpeta como skies/ aparece a los 0,8 s en lugar de detener
  el editor 4,7 s. Las imágenes JPEG se cargan el doble de rápido en todas partes, byte a byte iguales.
- CS: Editor map: otevření složky textur v prohlížeči textur (strom, Recent, složka shaderu, dvojklik) už editor nezastaví - velikosti
  jejích obrázků se čtou na pozadí bez rozbalování obrázků a složka se zobrazí, jakmile jsou všechny k dispozici, se stejnými texturami,
  pořadím a náhledy; mezitím prohlížeč ukazuje "Loading Textures" s postupem a Show All, Show In Use a Flush & Reload počkají, až na ně
  přijde řada. Složka jako skies/ se zobrazí za 0,8 s, místo aby editor stál 4,7 s. Obrázky JPEG se všude načítají dvakrát rychleji,
  bajt po bajtu stejně.
