# TEMPO5 (21.11.): grosse Karte des Testers - alles langsam, auch ohne Echtzeit-Licht

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_tempo5.md` (21.11.2026), Worktree `Y:\p_ap5`, Zweig `p_tempo5`, Basis karte1 8e9fe802b.
Werkzeuge `Y:\werkzeuge\tempo5` (`UEBERGABE.md`, Laufordner `laeufe\`, Profiler `prof.py`, Messlauf `mess_runde.sh`). Ein Agent (Opus 5.5).

Meldung des Testers (woertlich): "atm working on a big map, sadly for some reason the program start to work slowly, even when i am not in
real time renderer, like when i searching in the models or textures it have delays etc" - "in netradiant custom it works nicely".

## 1. Messung zuerst (D3D12, Debugschicht aus)

Messteil `ke_tempo5` (neu, `gui/selbsttest_tempo5.inc`, Modus karteneditor, `BHED_KARTE_NUR=tempo5`): die Karte aus `BHED_TEMPO5_KARTE`
(testrunde: aus `TR_TEMPO5_KARTE`; ohne sie uebersprungen - die Karte des Testers liegt nie im Repo). Je Stelle Bild fuer Bild Prozessor
und Grafikkarte (`render::bildZeiten` wie der Selbsttest leistung): Stillstand (immer zeichnen und nur bei Bedarf), Kamera drehen und
fahren, 2D verschieben und zoomen, je Tastendruck im Filter des Texturbrowsers (Karte; dann 12 Verzeichnisse und Show All, 1381 Shader),
Rollen im Texturbrowser, Asset-Browser (27 267 Eintraege) still und je Tastendruck in der Suche, Shift+M1 in Kamera und 2D, Entity-Liste
oeffnen, aufklappen, filtern, Modell-Browser (Ordner models/map_objects/imperial/, 47 Modelle) oeffnen und still; Speicher. Teile mit
`BHED_TEMPO5=ruhe,texsuche,asset,auswahl,liste,modelle`. Profil: `Y:\werkzeuge\tempo5\prof.py` zwischen "TEMPO-PROFIL an/aus".

Karte des Testers: 9379 Pinsel, 53 525 Flaechen, 4 Patches, 476 Entities (248 misc_model, 133 light), 70 Shader, ausgedehnt ueber
x -36 000..91 000. 178 der 248 misc_model (models/e/...) fehlen hier; eine Ersatzkarte im Werkzeugordner setzt fuer sie
korriban/statue_sith_lord.md3 (1565 Dreiecke) - nur dort, nie im Repo. Vergleich: tests/karte/q3map2/spielraum.map (10 Pinsel).

| Stelle (Prozessor je Bild, p50, unter Last der anderen Agenten) | kleine Karte | Testerkarte (Ersatz) |
|---|---|---|
| Stillstand, jedes Bild gezeichnet | 1,1 ms | 2,1-2,3 ms (Grafikkarte 1,2-1,8 statt 0,3) |
| Stillstand nur bei Bedarf | - | 1,4-1,5 ms |
| Kamera drehen / 2D verschieben | 0,7 / 1,0 ms | 1,8-2,0 / 1,9-2,2 ms |
| Modell-Browser sichtbar (47 Modelle) | - | 6,4 ms (jedes Bild alles neu) |
| Klick Shift+M1 (Bild der Auswahl) | 2-4 ms | 55-70 ms |

Im Stillstand waechst nichts mit der Karte ueber alle Pinsel je Bild. Was mit der Karte waechst, sind die Kosten je Klick und je Aenderung;
dazu zwei Fenster, die jedes Bild alles neu rechnen, solange sie offen sind (Modell-Browser, Texturbrowser).

## 2. Teil 1: Modell-Browser, Texturbrowser, Auswahl

### Ursachen (Datei:Zeile im Stand 8e9fe802b)
- M `gui/app_karte_modellbrowser.cpp:282-330` ansichtZeichnen: jedes Bild alle Modelle des Ordners neu gezeichnet, dabei jede Ecke mit
  ihrer Zellenlage multipliziert und je Flaeche ein neuer Eckpuffer hochgeladen (47 Modelle: 25 500 Ecken je Bild, auch im Stillstand).
  NRC zeichnet die Ansicht nur bei Bedarf (queueDraw).
- T `src/karte/texturbrowser.cpp:251-255` sichtbare: jedes Bild `anordnen()` ueber alle aktiven Shader (gezeigt() mit Kopien der Namen,
  Vergleich ohne Gross/Klein) - mit 1381 Shadern 12 % des Hauptfadens.
- A `src/karte/auswahlsystem.cpp:207-227` szeneTestenPrimitive (und :295 Entitaeten): jeder Klick testete alle Flaechen aller Pinsel und
  alle Dreiecke aller Kartenmodelle. NRC (`radiant/selection.cpp:1941-1957`) geht ueber `Scene_forEachVisible`: was ganz ausserhalb des
  Auswahlvolumens liegt (TestAABB, frustum_test_aabb mit aabb_classify_plane), wird nicht getestet.

### Behebung
- M: die Ansicht zeichnet nur neu, wenn sich etwas aendert, das sie zeigt (Groesse, Rollen, Hintergrund, Ordner, Zellenlagen = das
  gedrehte Modell, fertige Bilder `kameraBildAnkuenfte`, neu geladene Shader/Modelle `neuGeladen`, Geraet, Bildeinstellungen, Spiel) -
  sonst bleibt das letzte Bild (wie die 2D-Ansichten mit ZeichenAnlass). Die Ecken je Modell und Flaeche werden einmal in die Zelle
  gerechnet (gleiche Rechnung) und gemerkt, bis Ordner, Lagen oder Modelle wechseln.
- T: die Anordnung bleibt, bis sich der Stand der aktiven Shader (zaehlt auch den Gebrauch) oder etwas aendert, das gezeigt(),
  texturMass() und die Anordnung lesen (Einstellungen, Breite, Schrift, Verzeichnis, Filter, Common-Verzeichnis, Hide Unused, Tags).
- A: vor dem Test eines Pinsels, Patches oder Kartenmodells der Kasten gegen das Auswahlvolumen (`kastenAusserhalb`, die sechs Ebenen des
  Frustums aus `Blick`); ganz ausserhalb wird ausgelassen. testPolygon/testDreiecke schneiden ohnehin am Volumen ab - die Auswahl bleibt.
- Schalter fuer rot im selben Programm: `BHED_TEMPO5_VORHER` mit den Buchstaben m, t, a (`gui/karte_tempo5.h`); Probe
  `BHED_TEMPO5_PROBE=1` testet das Ausgelassene trotzdem und zaehlt Treffer.

### Rot/Gruen (Zaehler ohne Uhr, ke_tempo5 auf der Ersatzkarte, dasselbe Programm; rot = BHED_TEMPO5_VORHER=mta)
| Zaehler | rot | gruen |
|---|---|---|
| Modell-Browser still, 145 Bilder: neu gezeichnet / stehen gelassen / Ecken gerechnet | 145 / 0 / 3 708 375 | 0 / 145 / 0 |
| Texturbrowser still, 145 Bilder: Anordnungen | 145 | 0 |
| Klick in die Kamera: Primitive und Modelle getestet / ausgelassen | 28 893 / 0 | 138 / 28 755 |
| Klick in die 2D-Ansicht: getestet / ausgelassen | 10 375 / 0 | 7 / 10 368 |
| Probe: Treffer im Ausgelassenen | - | 0 |

### Gleiches Bild, gleiche Auswahl
- Modell-Browser: Foto des Zielbilds (kartegpu 300, 658 x 1378) gleich rot und gruen und nach 145 stillen Bildern: 8436df538de9a703.
- Texturbrowser: Pruefsumme dessen, was sichtbare() zeigt (Lage, Groesse, Rahmen, Strichel, Name, Gesamthoehe), rot = gruen: nach "wall" auf
  der Karte c4ef3282553db4ea (13 sichtbar), mit 1381 Shadern ef92a8b10f33327d (42) auch nach 120 stillen Bildern, nach "wall" 781d225604099204 (21).
- Auswahl: dieselben Elemente rot = gruen (Kamera 2ad9dffc1ff2ca71: Entities 102 und 133; 2D aa19e000d944d682), Fotos von Kamera und 2D nach
  jedem Klick gleich (msaa1: xy 89ccc133b72d6318 / 391afd6fd7503109, Kamera 841d57dcb8eb4043 / 6681c9572d0fac97).

### Gegenprobe Teil 1 (exe_t1a = 8e9fe802b + Teil 1)
- D3D12: ke_stufe8 46, ke_befehle 1667, ke_licht 160, ke_bau 622, ke_grund 761, ke_karte 393 (1 uebersprungen, Daten fehlen), ke_echtziehen 21 -
  je 0 FEHLER. ke_tempo5 (Ersatzkarte, Probe, msaa1) 3 OK / 0 FEHLER, rot (BHED_TEMPO5_VORHER=mta) 2 / 0 mit denselben Pruefsummen und Fotos.
- ke_tempo mit BHED_TEMPO_SUMME=1 BHED_TEMPO_MSAA1=1 unter D3D12 und D3D11 (BHED_D3D12=0): die 7 Fotos (ba144f90112b343e, e129ddc8c3811832 x3,
  d3bab1daf69c4042 x3) und die 12 Szene-Summen gleich der Erwartung (Notizen TEMPO3).
- D3D11 ke_tempo5: Kamera, 2D, Texturbrowser und Auswahl wie unter D3D12; das Foto des Modell-Browsers (Mehrfachabtastung 8, im Code fest) ist
  unter D3D11 ein anderes als unter D3D12 (4f316dc2a957c802), vor und nach 145 stillen Bildern gleich.
- Lints 0 von 33 rot.

## 3. Teil 2: der Rest der 2D-Ansichten bei Auswahl und Aenderung

### Ursache (Datei:Zeile im Stand 8e9fe802b)
- `gui/app_karte_xy.cpp:377-512` szeneBauen: der Rest jeder 2D-Ansicht (Kartenmodelle als Drahtgitter, Punktentitaeten, Gruppenpfeile,
  Verbindungen, Namen) wurde bei JEDER Aenderung von szeneStand neu gebaut - jede Auswahl, jeder Befehl. Dabei jede Ecke jedes Kartenmodells
  neu in die Welt gerechnet (:425-440, drei Linien je Dreieck) und die ganze Liste neu hochgeladen (:850). Ersatzkarte: 882 509 Linien je
  Ansicht und Klick, das Bild des Klicks ~55-70 ms (Profil: szeneBauen + Puffer::setzen), bei vier Ansichten dreimal.

### Behebung (`gui/app_karte_xy.cpp`, `gui/karte_gpu.h`, `gui/karte_gpu_win32.cpp`)
- Der Rest in zwei Teilen: der Grund (alle sichtbaren Entities, als waere nichts ausgewaehlt) mit dem Bereich jeder Entity - neu nur, wenn
  sich ausser der Auswahl etwas aendert (xyGrundStand = szeneStand ohne die Auswahl); je Auswahl nur die betroffenen Entities (selbst oder
  ein Kind ausgewaehlt): ihre Linien der Breite 1 ersetzen beim Zeichnen ihren Bereich im Grund (kartegpu::zeichnenBereich, mehrere
  Bereiche nacheinander = dieselben Linien in derselben Folge wie ein Aufruf). Ab 65 Betroffenen wird s.welt wie bisher am Stueck gebaut.
- Die Ecken der Kartenmodelle je Entity gemerkt, solange Modell, sichtbare Flaechen und Matrix dieselben sind (auch fuer den Grund nach
  einer Aenderung).
- Die Linien einer Entity entstehen in einer Funktion (entitaetRest, der Schleifenkoerper von bisher) - fuer Grund, Betroffene und den
  Weg wie bisher (BHED_TEMPO5_VORHER=z). Probe (BHED_TEMPO5_PROBE=1): nach jedem Bau der volle Rest wie bisher und Linie fuer Linie,
  Auswahl und Namen verglichen.

### Rot/Gruen (Zaehler ohne Uhr, ke_tempo5 Ersatzkarte, exe_t2a; rot = BHED_TEMPO5_VORHER=z im selben Programm)
| Zaehler (zwei Klicks, Kamera und 2D, je Druck zwei Auswahlaenderungen) | rot | gruen |
|---|---|---|
| Grund neu gebaut / nur die Auswahl | - (5 volle Neubauten) | 0 / 5 |
| Dreiecke der Kartenmodelle in die Welt gerechnet | 1 464 065 | 0 |
| Probe: Vergleiche mit dem vollen Neubau / Abweichungen | - | 8 / 0 (Linien, Auswahl, Namen) |

### Gleiches Bild
Fotos (msaa1) nach beiden Klicks rot = gruen = exe_t1a (Teil 1): 2D 89ccc133b72d6318 / 391afd6fd7503109, Kamera 841d57dcb8eb4043 /
6681c9572d0fac97, Auswahl 2ad9dffc1ff2ca71 / aa19e000d944d682 - unter D3D12 und D3D11.

### Messung (allein unter der Messsperre, im Wechsel n r n r, Ersatzkarte, Prozessor der Bilder des Klicks / Wanduhr bis ruhig)
| | gruen z1 | rot z1 | gruen z2 | rot z2 |
|---|---|---|---|---|
| Shift+M1 Kamera | 13,6 / 39 ms | 30,6 / 66 ms | 12,0 / 38 ms | 46,3 / 79 ms |
| Shift+M1 2D | 20,8 / 31 ms | 44,4 / 73 ms | 18,0 / 28 ms | 121,7 / 154 ms |
| Stillstand (p50 je Bild) | 1,35 ms | 1,94 ms | 1,53 ms | 1,34 ms |
(rot hier mit Teil 1; eine Ansicht 2D - bei vier Ansichten dreimal so viel Rest.)

### Gegenprobe Teil 2 + 3a (exe_t2a, alle Laeufe mit BHED_TEMPO5_PROBE=1)
- D3D12: ke_stufe8 46, ke_befehle 1667, ke_licht 160, ke_bau 622, ke_grund 761, ke_karte 393 (1 uebersprungen), ke_echtziehen 21, ke_tempo5 4 -
  je 0 FEHLER; ke_tempo (SUMME, MSAA1) 7 Fotos und 12 Szene-Summen = Erwartung, ebenso unter D3D11; D3D11 ke_tempo5 3 OK / 0 FEHLER.
- Das Foto des Modell-Browsers unter D3D11 (Mehrfachabtastung 8) war in zwei Laeufen verschieden (4f316dc2a957c802, 2f54db788e02cf39), je
  Lauf vor und nach 145 Bildern gleich; unter D3D12 immer 8436df538de9a703.

## 4. Teil 3a: spielPruefen nicht mehr jedes Bild am Dateisystem

- `gui/app_karte.cpp:466-487` spielPruefen lief jedes Bild ganz: Import-Ordner (is_directory), Suchpfade und Shaderquellen (fs::status) -
  ~0,4 ms je Bild (Profil kamera_dreht: spielPruefen 3,3 %). Jetzt im Bild hoechstens alle 250 ms (spielPruefenJeBild), solange ein Spiel
  laedt oder keins da ist jedes Bild; wer Einstellungen aendert, ruft spielPruefen selbst. NRC fragt nur bei einer Aenderung der
  Einstellungen. Ein neuer Import-Ordner wird damit hoechstens 250 ms spaeter bemerkt; das Bild bleibt dasselbe (BHED_TEMPO5_VORHER=s).
- Rot/Gruen (Zaehler, 145 stille Bilder): rot (VORHER=s) 145 Pruefungen, gruen 2 (143 ausgelassen); Bilder und Gruppen siehe Teil 2.

## 5. Offen / am Rand (nicht gebaut)
- Bildlager: die Stufen (mipsWieSpiel, TextureSet::Tex::buildMips) und das Anlegen der Texturen laufen im Hauptfaden (Bildlager::abholen,
  gui/app_karte_cam.cpp; Profil texsuche: 10 % des Hauptfadens beim Laden vieler Vorschaubilder) - die Stufen koennten im Arbeitsfaden
  entstehen (Gamma vorher, gleiche Funktion); Teil 3b, nicht begonnen.
- Entity-Liste: baut je Bild alle Zeilen neu (sortiert) - an TESTER2111 gegeben.
- Asset-Browser: filtert je Bild alle 27 267 Eintraege (klein() je Eintrag) und liest die Vorschau-MD3 im Hauptfaden.
- Kamera: shaderFinden (Vergleich ohne Gross/Klein in der std::map) je Stapel und Durchgang je Bild (~0,5 ms).
- Modell-Browser: das Oeffnen eines Ordners laedt alle Modelle nacheinander im Hauptfaden (imperial, 47 Modelle: 0,6-2 s) - wie NRC.

## 6. TEMPO6 (22.11.): Suchen und Vorschauen - Asset-Browser, Bildlager, Kamera, Modell-Browser

Nachfolger von TEMPO5 im selben Worktree (Zweig `p_tempo6`), Auftrag vom Hauptchat: die offenen Punkte aus Abschnitt 5 nach Nutzen fuer
den Tester. Schalter fuer rot im selben Programm: `BHED_TEMPO6_VORHER` mit den Buchstaben f, v, b, k, o (`gui/karte_tempo6.h`), Zaehler
ohne Uhr dort; Selbsttest weiter `ke_tempo5` (Zeilen "TEMPO6 ..."), Probe weiter `BHED_TEMPO5_PROBE=1`.

Profil vorher (exe_t2a = TEMPO5 Teil 2, Ersatzkarte, Anteil an der Wanduhr des Fensters): asset_ruhe `karte::assetsFiltern` 12,4 %
(je Bild alle 27 267 Eintraege mit klein()); texsuche_viele `kartegpu::bildAnlegen` 8,6 % (darin `TextureSet::Tex::buildMips` 4,1 %,
`CreateTexture2D` 3,0 %), Kamera `Texturinventar::shaderFinden` 4,6 %, `Bildlager::holen` 2,5 %.

### 6.1 Ursachen (Datei:Zeile im Stand 0cf922e14)
- F `gui/app_karte_assets.cpp:279` assetBrowserZeichnen: jedes Bild `karte::assetsFiltern` ueber alle Eintraege (Kopie jedes Pfads in
  Kleinbuchstaben), auch ohne Tastendruck.
- V `gui/app_karte_assets.cpp:102-147` vorschau: jede neu sichtbare Zelle las im Hauptfaden die Datei aus den Archiven und rechnete -
  MD3 (`md3ErsterShader`), Klang (`sound::decode` + `wellenform`, auch mp3), Prefab (`.map` lesen, `prefabUmriss`): beim Tippen und
  Rollen Stockungen bis ~20-60 ms je Bild.
- B `gui/app_karte_cam.cpp:414-424` Bildlager::abholen: die Fassung des Editors bekam Gamma und (mit mipsWieSpiel, ab Werk an) alle
  Stufen im Hauptfaden (`kartegpu::bildAnlegen`: Kopie des Bilds, `buildMips`, Anlegen) - beim Laden vieler Vorschaubilder.
- K `gui/app_karte_cam.cpp:2030/2047` shaderZiehen: je Stapel, Durchgang und Bild `shaderFinden` (std::map ohne Gross/Klein) und
  `Bildlager::holen` (klein() + Suche) - ~174 Suchen je Bild auf der Ersatzkarte.
- O `gui/app_karte_modellbrowser.cpp:150-161` ordnerAktivieren: das Oeffnen eines Ordners laedt alle Modelle nacheinander im Hauptfaden,
  erst danach zeichnet die Ansicht (wie NRC).

### 6.2 Behebung
- F: die Treffer bleiben, bis sich Liste (Stand je neuer Sammlung), Art oder Suchtext aendern (`trefferJetzt`). Probe: gemerkte Treffer
  gegen einen neuen Filterlauf.
- V: ein Arbeitsfaden fuer die Vorschauen (wie das Bildlager): dieselbe Rechnung (`vorschauRechnen`, auch fuer den Weg wie bisher), das
  Spiel beim Anfordern wie bisher `lesen()`; fertige holt der Hauptfaden je Bild ab (auch bei geschlossenem Browser). Bis dahin der
  Rahmen (ein Modell zeigt "MD3" wie solange sein Bild laedt). Ein gespeichertes Prefab macht Ergebnisse von davor ungueltig. Die
  Hauptschleife bleibt wach, solange Vorschauen unterwegs sind (`kameraBrauchtBilder`); der Faden endet in `texturBilderAnhalten`.
- B: der Arbeitsfaden des Bildlagers bereitet die Fassung des Editors vor wie bisher abholen - Gamma mit der Einstellung beim Anfordern,
  mit mipsWieSpiel die Stufen (`TextureSet::Tex::buildMips`); abholen legt nur noch an (`kartegpu::bildAnlegenStufen`, der Teil von
  `bildAnlegen`, der die fertigen Stufen hochlaedt - bildAnlegen nutzt ihn selbst). Haben sich Gamma oder mipsWieSpiel inzwischen
  geaendert, wird neu angefordert (dann gilt wie bisher die Einstellung beim Anlegen). Das Anlegen selbst bleibt im Hauptfaden (Geraet).
  Probe: die ersten 48 Bilder zusaetzlich auf dem alten Weg angelegt und jede Stufe von der Grafikkarte gelesen und verglichen.
- K: Shaderdefinition und Bild des Editors je Stapel gemerkt (`Stapel3::merk*`), solange Spiel, Generation des Bildlagers (anderes Spiel,
  Geraet, RefreshShaders) und `neuGeladen` dieselben sind; der Stapel lebt bis zum naechsten Neubau der Szene. Probe: Gemerktes gegen
  neues Suchen (Zeiger gleich).

### 6.3 Rot/Gruen Teil 1 (Zaehler ohne Uhr, ke_tempo5 Ersatzkarte, exe_t6a; rot = BHED_TEMPO6_VORHER=fvbk im selben Programm)
| Zaehler | rot | gruen |
|---|---|---|
| Asset-Browser still, 145 Bilder: Filterlaeufe / gemerkt | 145 / 0 | 0 / 145 |
| Asset-Browser ganzer Teil: Filterlaeufe | 1231 | 15 (je Aenderung einer) |
| Vorschauen im Hauptfaden / im Arbeitsfaden | 67 / 0 | 0 / 67 |
| Bildlager: Stufen der Editorbilder im Hauptfaden / im Arbeitsfaden | 318 / 0 | 0 / 317 |
| Kamera still, 145 Bilder: Shader gesucht / gemerkt | 25 230 / 0 | 0 / 25 230 |
| Probe: Filter / Bildlager (48 Bilder, alle Stufen) / Kamera (1 745 046 Vergleiche) | - | je 0 Abweichungen |
| Modell-Browser Ordner imperial: Modelle im Hauptfaden / im Arbeitsfaden gelesen und eingesetzt (exe_t6c, rot fvbko) | 47 / 0 | 0 / 47 |
Nach dem Umsetzen auf karte1 (exe_t6c) dieselben Zaehler (Kamera still 25 230 / 0 gegen 0 / 25 230).

### 6.4 Gleiches Bild, gleiche Anzeige (Teil 1)
- Asset-Browser (Treffer, sichtbare Zellen mit Pfad und Vorschau: Shader, Wellenform, Grundriss) rot = gruen: Modelle leer
  05454e200d249375 (2560 Treffer), 'crate' df5b4ab3c8d7459b (47), Klaenge 'saber' cd06c2f95314116b (632), Klaenge leer 6a9a7e4da25c8977.
- Fotos (msaa1) rot = gruen = TEMPO5: Kamera 841d57dcb8eb4043 / 6681c9572d0fac97 (mit den Bildern aus dem Arbeitsfaden), 2D
  89ccc133b72d6318 / 391afd6fd7503109, Modell-Browser 8436df538de9a703; Texturbrowser c4ef3282553db4ea / ef92a8b10f33327d /
  781d225604099204; Auswahl 2ad9dffc1ff2ca71 / aa19e000d944d682.
- Nach Punkt 5 und dem Umsetzen (exe_t6c, gruen mit Probe, rot fvbko): alle Pruefsummen und Fotos wie oben, auch der Modell-Browser
  8436df538de9a703 mit den Modellen aus dem Arbeitsfaden.

### 6.5 Modell-Browser: ein Ordner zeigt sofort seine Zellen (Punkt 5)
- `ordnerAktivieren` gibt die Modelle, die noch nicht in der Ablage sind, einem Arbeitsfaden (`ModellLader`); er liest sie mit
  `kartenModellVorlesen` - denselben Lesern wie das Laden selbst, ohne Ablage (`app_karte_modelle.cpp`: `lesen`, `ghoul2Lesen`, von
  `modell()` / `ghoul2ImSpiel()` mitbenutzt). Der Hauptfaden setzt sie je Bild in die Ablage (`kartenModellEinsetzen`, mit denselben
  Meldungen "Loaded Model: ..." in derselben Folge; ein inzwischen geladenes bleibt) und gibt ihnen Grenzen und Lage. Ein anderer Ordner,
  ein neuer Baum oder ein anderes Spiel verwerfen, was noch aussteht. Die Ansicht zeichnet ein Modell erst, wenn es da ist; die Namen der
  Zellen stehen sofort. BHED_TEMPO6_VORHER=o laedt wie bisher (und wie NRC) alle nacheinander.
- Fund beim Fotovergleich: die Lage eines spaet kommenden Modells muss aus den Zellen des letzten `lagenSetzen` kommen (Schrifthoehe aus
  dem ImGui-Zusammenhang dort), nicht aus denen im Bild der Ankunft - sonst lag jedes Modell anders (Foto 519c5a39b1923d84 statt
  8436df538de9a703). Jetzt merkt `lagenSetzen` seine Zellen (`lagenZellen`), `lageSetzen(i)` rechnet damit; ein schon gedrehtes Modell
  bleibt gedreht.

### 6.6 Messung (allein unter der Messsperre 02:57-03:02, im Wechsel n r n r, Ersatzkarte, exe_t6c auf karte1 eab03e39a)
rot = BHED_TEMPO6_VORHER=fvbko im selben Programm. Je Tastendruck: Prozessor aller Bilder bis ruhig (keine Bilder, Vorschauen, Modelle
mehr unterwegs) / laengstes Bild, in ms. Die Werte schwanken mit der Last der anderen Agenten (Stillstand 1,1-1,9 ms je Bild in allen vier).
| Stelle | gruen n1 | rot r1 | gruen n2 | rot r2 |
|---|---|---|---|---|
| Asset-Browser Modelle 'c' | 21,4 / 1,3 | 117,2 / 16,4 | 37,7 / 2,0 | 31,9 / 1,6 |
| ... 'cr' | 27,1 / 4,6 | 92,6 / 23,6 | 47,4 / 4,3 | 58,7 / 13,8 |
| Asset-Browser Klaenge 's' | 25,9 / 2,7 | 172,8 / 44,0 | 40,9 / 4,1 | 96,2 / 28,7 |
| ... 'sa' | 24,6 / 3,2 | 136,5 / 38,7 | 44,0 / 6,7 | 115,5 / 37,6 |
| ... 'sab' | 23,7 / 3,0 | 96,7 / 15,2 | 49,2 / 6,6 | 87,7 / 16,0 |
| Texturbrowser 1381 Shader 'w' (~40 neue Vorschaubilder) | 133 / 33,2 | 113 / 40,5 | 161 / 27,1 | 115 / 40,1 |
| ... 'wal' | 36,9 / 2,9 | 53,4 / 8,7 | 77,9 / 6,8 | 94,9 / 33,0 |
| Modell-Browser Ordner imperial (47 Modelle): laengster Bildabstand / bis alles da | 23,5 / 503 | 122,4 / 582 | 11,9 / 774 | 30,4 / 488 |
- Profil (gruen, exe_t6b): asset_ruhe ohne `assetsFiltern` (vorher 12,4 %), assetsuche `assetBrowserZeichnen` 1,8 % (vorher 16,3 %).
- Der Ordner im Modell-Browser braucht bis alles da ist so lange wie vorher (dieselbe Arbeit, jetzt neben dem Zeichnen); die Dateien lagen
  im Zwischenspeicher von Windows - kalt dauerte das Oeffnen bei TEMPO5 0,6-2 s im Hauptfaden, jetzt bleibt das Fenster bedienbar.
- Was beim ersten Tastendruck im Texturbrowser bleibt: das Anlegen vieler Texturen in einem Bild (`CreateTexture2D` im Hauptfaden, das
  Geraet des Abgebers ist dort zu Hause) - siehe Offen.

### 6.8 B23 (Befund PRUEF6): das gemerkte Drahtgitter der 2D-Ansicht am rohen Zeiger des Modells
- `gui/app_karte_xy.cpp` ModellLinien (TEMPO5 Teil 2) erkannte das Modell einer Entity am rohen Zeiger. Nach RefreshReferences bzw.
  `modellVergessen` kann ein neu geladenes Modell an derselben Adresse liegen - dann blieb das alte Drahtgitter. Jetzt merkt der Eintrag
  einen `std::weak_ptr` (haelt das Modell nicht fest, ein freigegebenes ist abgelaufen) und vergleicht `lock()` mit dem Modell der Ansicht.
  Der Schluessel der Entity (roher Zeiger) bleibt: eine neue Entity an derselben Adresse nimmt die Ecken nur bei gleichem Modell, gleichen
  Flaechen und gleicher Matrix - dann sind sie dieselben.
- Rot/Gruen (ke_tempo5 Teil `zeiger`, `BHED_TEMPO6_VORHER=p` = am rohen Zeiger): ein misc_model mit Modell A (1 Dreieck) in einem festen
  Speicher, `modellVergessen` gibt A frei, Modell B (2 Dreiecke) entsteht im selben Speicher (nur wenn A wirklich frei ist; die Zeile
  sagt "gleiche Adresse"). Bilder: die 2D-Fotos von ke_tempo5 (89ccc133b72d6318 / 391afd6fd7503109) bleiben.
- exe_t6e, B an derselben Adresse wie A: rot (p) gemerkte Ecken mit A 3, mit B 3 -> FEHLER (das Gitter von A bleibt); gruen 3 und 6 -> OK.

### 6.9 Gegenprobe
- exe_t6a (1-4) und exe_t6c (1-5, karte1 eab03e39a), D3D12: ke_stufe8 47, ke_befehle 1667, ke_licht 160, ke_bau 623, ke_grund 761, ke_karte
  397 (1 uebersprungen, Daten fehlen), kemd 14, grafik 22, ke_echtziehen 21 - je 0 FEHLER. Zeitpruefungen unter Last: ke_bau war in einer
  Runde einmal rot (ein Bild 326 ms, davon 308 ms im Abgeber fuer 16 Texturen / 27,8 MB bei ausgelagertem Speicher - Last der anderen),
  allein wiederholt gruen 623 / 0; ke_licht "Stufe 7 grosse Karte - keine Ruckler" und einmal ke_grund F9 nur mit Pausen nach Bildern rot,
  die Wiederholung nach der Wanduhr gruen.
- ke_tempo (BHED_TEMPO_SUMME=1, BHED_TEMPO_MSAA1=1) unter D3D12 und D3D11: 31 Pruefsummen (7 Fotos, Szene-Summen) = TEMPO5.
- D3D11: grafik_d3d11 21, ke_tempo5 6 OK - Pruefsummen wie D3D12, Modell-Browser 2f54db788e02cf39 (D3D11 mit Mehrfachabtastung 8, bekannt).
- Endstand exe_t6e (karte1 f05dd9ea6 + TEMPO6 + B23): ke_tempo5 gruen mit Probe 8 OK / 0 FEHLER, alle Pruefsummen und Fotos wie oben;
  rot (p) im Teil zeiger 1 FEHLER wie erwartet; ke_karte 397 OK / 0 FEHLER (1 uebersprungen). ctest -j8 im eigenen Bauordner: t6d 295 / 295,
  t6e (Endstand) 295 / 295 gruen. Lints 0 von 33 rot.

### 6.7 Offen nach TEMPO6
- Texturbrowser: viele neue Vorschaubilder in einem Bild anlegen kostet weiter ~30 ms (Anlegen im Hauptfaden). Moeglich: je Bild
  hoechstens ein Zeitbudget anlegen (am Ende dasselbe Bild, die Bilder kommen ein paar Bilder spaeter) - nicht gebaut.
- `Bildlager::holen` je sichtbarem Vorschaubild und Bild (klein() + Suche, ~2,5 % beim Rollen) - nicht gebaut.
- Mission-Tab, Fenster "Modelle" (rc609 M0, `app_modellsetzen.cpp:282`): filtert je Bild alle Modelle - nicht im Karteneditor, nicht gebaut.

## 9. Changelog (nur, was Nutzer merken)

### English
- Map editor, large maps: the model browser no longer draws every model again in every frame, the texture browser no longer arranges all
  loaded textures again in every frame, and a click to select skips everything outside the click - the editor stays responsive, the
  pictures and the selection stay the same.

### Deutsch
- Karteneditor, grosse Karten: der Modell-Browser zeichnet nicht mehr jedes Bild alle Modelle neu, der Texturbrowser ordnet nicht mehr
  jedes Bild alle geladenen Texturen neu an, und ein Klick zum Auswaehlen laesst alles ausserhalb des Klicks aus - der Editor bleibt
  fluessig, Bilder und Auswahl bleiben gleich.

### 中文
- 地图编辑器，大地图：模型浏览器不再每一帧重绘所有模型，纹理浏览器不再每一帧重新排列所有已加载的纹理，点击选择时跳过点击范围之外的一切——
  编辑器保持流畅，画面和选择保持不变。

### 日本語
- マップエディター（大きなマップ）：モデルブラウザーは毎フレームすべてのモデルを描き直さなくなり、テクスチャブラウザーは毎フレーム読み込み済みの
  全テクスチャを並べ直さなくなりました。クリックによる選択はクリック範囲の外をすべて飛ばします。エディターは軽快なままで、画面と選択は同じです。

### Español
- Editor de mapas, mapas grandes: el explorador de modelos ya no vuelve a dibujar todos los modelos en cada fotograma, el explorador de
  texturas ya no vuelve a ordenar todas las texturas cargadas en cada fotograma y un clic para seleccionar omite todo lo que queda fuera
  del clic: el editor sigue fluido y las imágenes y la selección no cambian.

### Čeština
- Editor map, velké mapy: prohlížeč modelů už v každém snímku znovu nekreslí všechny modely, prohlížeč textur už v každém snímku znovu
  nerovná všechny načtené textury a kliknutí pro výběr přeskočí vše mimo kliknutí - editor zůstává plynulý, obraz i výběr zůstávají stejné.

### TEMPO6 (alle Sprachen)
- EN: Map editor, large maps: the asset browser filters only when the search changes and reads its previews in the background, texture
  thumbnails are prepared in the background, the camera no longer looks up every shader in every frame, and opening a model browser
  folder shows it at once while the models load one by one - typing and browsing stay smooth, everything looks the same.
- DE: Karteneditor, grosse Karten: der Asset-Browser filtert nur noch, wenn sich die Suche aendert, und liest seine Vorschauen im
  Hintergrund, die Vorschaubilder der Texturen entstehen im Hintergrund, die Kamera sucht nicht mehr jedes Bild jeden Shader, und ein
  Ordner im Modell-Browser steht sofort da, waehrend die Modelle nach und nach laden - Tippen und Blaettern bleiben fluessig, alles sieht
  gleich aus.
- 中文：地图编辑器，大地图：资源浏览器只在搜索内容变化时才重新筛选，并在后台读取预览；纹理缩略图在后台准备；摄像机不再每一帧查找所有着色器；
  在模型浏览器中打开文件夹会立即显示，模型随后逐个加载——输入和浏览保持流畅，显示效果不变。
- 日本語：マップエディター（大きなマップ）：アセットブラウザーは検索が変わったときだけ絞り込み、プレビューをバックグラウンドで読み込みます。
  テクスチャのサムネイルはバックグラウンドで準備され、カメラは毎フレームすべてのシェーダーを探さなくなりました。モデルブラウザーのフォルダーは
  すぐに表示され、モデルは順に読み込まれます。入力も閲覧も軽快なままで、見た目は同じです。
- ES: Editor de mapas, mapas grandes: el explorador de recursos solo filtra cuando cambia la búsqueda y lee sus vistas previas en segundo
  plano, las miniaturas de texturas se preparan en segundo plano, la cámara ya no busca cada shader en cada fotograma y una carpeta del
  explorador de modelos aparece al instante mientras los modelos se cargan uno a uno: escribir y explorar sigue siendo fluido y todo se ve igual.
- CS: Editor map, velké mapy: prohlížeč assetů filtruje jen při změně hledání a náhledy čte na pozadí, náhledy textur se připravují na
  pozadí, kamera už v každém snímku nehledá každý shader a složka v prohlížeči modelů se zobrazí hned, zatímco se modely postupně načítají -
  psaní i procházení zůstává plynulé a vše vypadá stejně.

### Teil 2 (alle Sprachen)
- EN: Map editor, large maps: selecting something no longer rebuilds and uploads the wireframes of all map models in the 2D views - a
  click reacts faster, the 2D views look the same.
- DE: Karteneditor, grosse Karten: eine Auswahl baut die Drahtgitter aller Kartenmodelle in den 2D-Ansichten nicht mehr neu und laedt sie
  nicht mehr hoch - ein Klick reagiert schneller, die 2D-Ansichten sehen gleich aus.
- 中文：地图编辑器，大地图：选择物体时不再重建并上传 2D 视图中所有地图模型的线框——点击响应更快，2D 视图外观不变。
- 日本語：マップエディター（大きなマップ）：選択のたびに 2D ビューの全マップモデルのワイヤーフレームを作り直して転送しなくなりました。クリックの反応が
  速くなり、2D ビューの見た目は同じです。
- ES: Editor de mapas, mapas grandes: seleccionar algo ya no reconstruye ni vuelve a subir las mallas de alambre de todos los modelos del
  mapa en las vistas 2D: el clic responde más rápido y las vistas 2D se ven igual.
- CS: Editor map, velké mapy: výběr už znovu nestaví a nenahrává drátové modely všech modelů mapy ve 2D pohledech - kliknutí reaguje
  rychleji, 2D pohledy vypadají stejně.
