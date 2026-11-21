# ECHTRENNEN: ke_echtziehen ab und zu rot "nach dem Loslassen dasselbe Bild wie vor dem Ziehen" (21.11. abends)

Auftrag des Hauptchats (21.11.): ke_echtziehen war ab und zu rot mit "ECHTZIEHEN gross Pinsel|Licht|misc_model: nach dem Loslassen
dasselbe Bild wie vor dem Ziehen" (8 bis 24 Bildpunkte um hoechstens 1 Stufe; exe_t3d, exe_fix3b, exe_t3n4; unter Last oefter; mit
`BHED_TEMPO_BILDVERZUG` nicht nachgestellt; die Probe voller gegen Teil-Neubau ohne Abweichung). Worktree `Y:\p_ap7`, Zweig
`p_echtrennen` (von a3f7b6898 = TEMPO3, umgesetzt auf karte1 bd3a82a83), Werkzeuge `Y:\werkzeuge\echtrennen` (`UEBERGABE.md` dort).
Opus 5.5.

## 1. Ergebnis

- **Kein Rennen im Programm, ein Fehler des Pruefschritts.** Der Zustand ist nach dem Loslassen in jedem Lauf derselbe wie vor dem Ziehen,
  auch in allen roten: die Schattenwuerfel (Zahl, Ort, Weite, Platz im Atlas, fertig, Inhalt; Summe ueber alle), die Eimer der
  Schattengeometrie (Summe), die Sonnenkarten (duel_mos_espa hat keine), die Netze der Effekte (feste Effektuhr) und der Halme
  (Pruefsummen je Foto). Die verschiedenen Bildpunkte liegen auf Mehrfachabtastungs-Kanten (die Kante der gezogenen Saeule gegen die
  Wand, einzelne Punkte auf einer inneren Dreieckskante im Licht) und in schwachen Teilchen der Feuer, um 1-2 Stufen.
- Es ist die Rundung der Grafikkarte, die BILDSPEICHER beschrieben hat (`docs/intern/NOTIZEN_bildspeicher_2011.md` Abschnitte 3/4): die
  NVIDIA-Karte (GeForce RTX 4070 Laptop GPU) rundet mit Mehrfachabtastung (Kamera 8 Proben, `karte::KameraEinstellungen::msaa`,
  `include/bhed/karte/kamera.h`) je nach Befehlsfolge und Zeit anders. Andere Programme auf der Grafikkarte (Last) aendern die Zeitfolge
  - daher "unter Last oefter"; unter Direct3D 11 in 5 von 6 ganzen Laeufen. Ohne Mehrfachabtastung ist das Bild auf NVIDIA Byte fuer Byte
  gleich (auch mit anderer Befehlsfolge und unter Last), auf der Intel UHD Graphics auch mit 8 Proben.
- **Behoben im Pruefschritt** (`gui/selbsttest_echtziehen.inc`, wie BILDSPEICHER fuer die Effektbilder, Entscheidung main 20.11. ~20:55):
  er entscheidet mit je einem Bild der Kamera mit 1 Probe vor und nach dem Ziehen (Byte fuer Byte, keine Toleranz); die Bilder mit den 8
  Proben des Ziehens misst er nur (Zeile "Bild mit 8 Proben ... (misst nur)"). Gezogen wird weiter mit 8 Proben wie beim Nutzer. Am
  Programmverhalten nichts geaendert.

## 2. Nachgestellt

### Erst gesucht (exe_e1: Diagnose im Pruefschritt, entscheidet noch mit 8 Proben)
- Neu im Pruefschritt je Ziehen: der Zustand des Echtzeit-Lichts beim Bild vorher und nachher (`echtLichtZustandText`, neu in
  `gui/app_karte_echtlicht.cpp`/`gui/karte_echtlicht.h`, nur fuer den Selbsttest: Wuerfel frisch gezaehlt und ihre Summe, Eimer, Sonnenkarten),
  bei Abweichung die Bildpunkte (Kasten, die ersten 16 mit Farben) und beide Bilder als `ez_anders_*.png` in den Fotoordner; ab exe_e4 die
  Pruefsummen der Effekt- und Halmnetze je Foto.
- Ein Testschalter "hoechstens 1 Wuerfel je Aufruf" (Zeitbudget der Wuerfel wie unter Last, ohne Last) stellte nichts nach (2/2 gruen;
  nach dem Loslassen werden ohnehin nur 2 Wuerfel neu gerechnet) und ist wieder entfernt.
- Laeufe (Platz jk, neben den Laeufen und Baeuen der anderen Agenten):

| Stand, Grafik | Teil | Mehrfachabtastung | Laeufe | rot |
|---|---|---|---|---|
| exe_e1, NVIDIA D3D12 | gross | 8 | 4 | 0 |
| exe_e1, NVIDIA D3D12 | gross | 1 | 4 | 0 |
| exe_e1, NVIDIA D3D11 | ganz | 8 | 6 | **5** (klein Saeule (ECHTRUCKLER) 26 px/1; gross Pinsel 3, 1, 2 px; gross Pinsel (Uhr) 1, 3, 2 px; gross Licht 1 px; gross misc_model 9 px) |
| exe_e1, NVIDIA D3D11 | gross | 8 | 4 | 0 |
| exe_e1, Intel D3D11 | ganz | 8 | 4 | 0 |
| exe_e2, NVIDIA D3D11 | ganz | 1 | 4 | 0 |
| exe_e2, NVIDIA D3D12 | ganz | 8 / 1 | 3 / 3 | 0 / 0 |

  Dazu die Laeufe vor ECHTRENNEN: tempo p4 (D3D12, gross misc_model 24 px), pf (D3D12, gross Pinsel 8 px), d11g4/d11r1 (D3D11, 1-4 px).
  In den roten Laeufen war der Zustand des Echtzeit-Lichts vorher und nachher gleich.

### Rot ohne Zufall (exe_e3/exe_e4, im selben Programm)
- `BHED_EZ_MUSTER=1`: vom Bild vorher bis nach den Bildern nachher laedt die Kamera ihre Konstanten bei jedem Zeichenaufruf neu hoch
  (`kartegpu::konstantenImmerHochladen`, wie bis BILDSPEICHER; `gui/karte_gpu_win32.cpp` zustandSetzen :1357). Dieselbe Szene, dieselben
  Werte, nur eine andere Befehlsfolge - wie die Last sie zeitlich verschiebt. `BHED_EZ_BILD8=1`: der Pruefschritt entscheidet wie bis
  ECHTRENNEN mit den Bildern mit 8 Proben.
- NVIDIA D3D12, BILD8+MUSTER: r3_ 2/2 Laeufe je **4 FEHLER** (gross Pinsel (Uhr), Pinsel, Licht, misc_model je 56 Bildpunkte, hoechstens
  2 Stufen, in den Teilchen der Feuer) - in jedem Lauf dieselben; mit 1 Probe im selben Lauf je 0 Bildpunkte. NVIDIA D3D11: r3d11_ 4 FEHLER
  je 58 Bildpunkte.
- Intel D3D12 und D3D11, BILD8+MUSTER: mit 8 Proben je 0 Bildpunkte (i3_, i3d11_).

## 3. Ursache

- Der Pruefschritt (`gui/selbsttest_echtziehen.inc` bildGleichPruefen, bis ECHTRENNEN) verglich zwei Kamerabilder mit 8 Proben Byte fuer
  Byte. Die NVIDIA-Karte liefert fuer dieselbe Szene je nach Befehlsfolge und Zeitfolge an Mehrfachabtastungs-Kanten und in schwachen
  Teilchen um 1-2 Stufen andere Bildpunkte (BILDSPEICHER Abschnitt 4: Wackeln von Lauf zu Lauf mit demselben Programm, 1-37 Bildpunkte).
  Das Programm zeichnet vorher und nachher dasselbe (Zustand, Netze und Bild mit 1 Probe gleich).
- Am Rand: Intel D3D11 mit 1 Probe und MUSTER (nur mit dem kuenstlichen Schalter) in "gross Pinsel (Uhr)" 1 Bildpunkt (84 313, 203 84 32 ->
  203 84 33, in einem Feuer), in jedem Lauf derselbe (i3d11_, im3_ 2/2, im4_ mit gleichen Netz-Pruefsummen) - auch der Treiber der Intel-Karte
  rundet je nach Befehlsfolge, dort aber ohne Schalter nicht (i3d11b_ 3/3 gruen, i11_/i11b_ 4/4 gruen). Die Pruefungen laufen auf NVIDIA.

## 4. Behebung (`gui/selbsttest_echtziehen.inc`)

- ziehenFolge: nach "ruhig vor dem Ziehen" die Kamera mit 1 Probe (kameraProben, neues Ziel), ruhig, Bild vorher mit 1 Probe, zurueck zu
  den Proben des Teils, ruhig, Bild vorher (wie bisher); nach dem Ziehen ebenso das Bild nachher mit 1 Probe.
- bildGleichPruefen entscheidet mit den Bildern mit 1 Probe; meldet beide Vergleiche, den Zustand des Echtzeit-Lichts und die Netze; bei
  Abweichung Bildpunkte und PNG.
- `BHED_EZ_MSAA=<n>`: die Kamera der Teile klein und gross mit n Proben (Untersuchung). `BHED_EZ_BILD8=1`, `BHED_EZ_MUSTER=1` siehe oben.
- Stellen: ziehenFolge `gui/selbsttest_echtziehen.inc:660`, bildGleichPruefen `:763`, echtLichtZustandText `gui/app_karte_echtlicht.cpp:3611`,
  die 8 Proben `include/bhed/karte/kamera.h:80`, das Hochladen der Konstanten `gui/karte_gpu_win32.cpp:1357`.

## 5. Rot/Gruen (derselbe Pruefschritt, ke_echtziehen ganz, exe_e4 = Endstand auf 75f225c67)

| Lauf | Grafik | Schalter | Ergebnis |
|---|---|---|---|
| r4_ | NVIDIA D3D12 | BILD8 + MUSTER (wie bis ECHTRENNEN entschieden) | **17 OK, 4 FEHLER** (je 56 Bildpunkte, 2 Stufen) |
| gm4_ | NVIDIA D3D12 | MUSTER | 21 OK, 0 FEHLER (1 Probe 0 Bildpunkte; 8 Proben je 56 "misst nur") |
| g4_ 1-3 | NVIDIA D3D12 | ohne, unter Last | 3 x 21 OK, 0 FEHLER; in g4_3 mit 8 Proben "gross Pinsel" 4 Bildpunkte (misst nur) - der alte Pruefschritt waere rot gewesen |
| g4d11_ | NVIDIA D3D11 | ohne, unter Last | 20 OK, 0 FEHLER; mit 8 Proben "gross Pinsel" 1 Bildpunkt (misst nur) - ebenso |

Dazu mit exe_e3 (gleicher Pruefschritt, Basis a3f7b6898): r3_ 2/2 und r3d11_ 1/1 rot (4 FEHLER), g3_ 2/2, g3d11_ 1/1, n3_ 3/3, n3d11_ 3/3
gruen (n3d11_3 mit 8 Proben 1 Bildpunkt, misst nur), Intel i3d11b_ 3/3 gruen. Mit 1 Probe auf NVIDIA in keinem Lauf ein Bildpunkt anders.

## 6. Gegenprobe (exe_e4, umgesetzt auf karte1 75f225c67)

- Probe (`BHED_TEMPO_PROBE=1`, ke_echtziehen, pr4_): Kamera-Geometrie 428/0, Schattengeometrie 210/0, Lichter 210/0, Lauf 3 241/0, Halme 372/0,
  Nebel 372/0, 2D-Kanten 428/0 - 5 261 Vergleiche, 0 Abweichungen; 21 OK, 0 FEHLER.
- ke_tempo mit `BHED_TEMPO_SUMME=1 BHED_TEMPO_MSAA1=1`, D3D12 (s4_) und D3D11 (d11s4_): die 7 Fotos (ba144f90112b343e, e129ddc8c3811832 x3,
  d3bab1daf69c4042 x3) und die 12 Szene-Summen (d43de0c823d3bd86, 4f7ad0fd2a048fc7, c8dc922518c32d10, 7f66f11da9c1cbd8, 0001026a2c751f41,
  17a1bb8bb5c3eae8, f0cced9c77cfdd09, 883c8330647cb2a3 mit Wiederholungen) gleich der Erwartung von TEMPO/TEMPO3; 0 FEHLER.
- Lints (`hauptchat_lints.py`): 0 von 33 rot. ctest -j8 im eigenen Bauordner (ALL_BUILD e4): 295 von 295 bestanden.
- Nach dem Umsetzen auf karte1 8e9fe802b (PRUEF3, Menues; beruehrt die Dateien von ECHTRENNEN nicht), exe_e5: ke_echtziehen D3D12 g5_ 2/2
  gruen (21 OK), D3D11 g5d11_ gruen (20 OK; mit 8 Proben "gross Licht" 1 Bildpunkt, misst nur), rot r5_ (BILD8+MUSTER) 4 FEHLER je 56
  Bildpunkte; Probe pr5_ 5 260 Vergleiche, 0 Abweichungen; ke_tempo s5_ (D3D12) 7 Fotos und 12 Szene-Summen = Erwartung; Lints 0 von 33;
  ctest -j8 (ALL_BUILD e5): 295 von 295 bestanden.
- Zuletzt umgesetzt auf karte1 48576955e (PRUEF4: sicheres Schreiben; beruehrt weder die Dateien von ECHTRENNEN noch Kamera oder
  Echtzeit-Licht), ohne Konflikt; exe_e6 (Bau behaved): ke_echtziehen D3D12 g6_ 21 OK, 0 FEHLER; D3D11 g6d11_ 20 OK, 0 FEHLER (mit 8
  Proben "gross misc_model" 2 Bildpunkte, misst nur); Lints 0 von 33.
- Dann noch umgesetzt auf karte1 bd3a82a83 (KAMPF a3, Machtstoss in der Mission-Vorschau; beruehrt keine Datei von ECHTRENNEN, Kamera,
  Echtzeit-Licht oder Effekte der Karte), ohne Konflikt, nicht noch einmal gebaut.

## 7. Gemeinsame Dateien, Handbuch, Texte

- Geaendert: `gui/selbsttest_echtziehen.inc` (Pruefschritt, Schalter, Diagnose), `gui/app_karte_echtlicht.cpp` und `gui/karte_echtlicht.h`
  (nur die neue Funktion echtLichtZustandText fuer den Selbsttest, angehaengt nach echtLichtVeraltetZeigen), diese Notizen.
- Keine Handbuchbilder, keine Handbuchtexte, keine neuen Texte in i18n. Kein Changelog (der Nutzer merkt nichts: nur ein Pruefschritt).
- ke_echtziehen braucht je Ziehen einige Bilder mehr (zwei Wechsel der Proben, je zwei ruhige Bilder).

## 8. Am Rand

- Ab ECHTRENNEN fallen die zufaelligen Abweichungen mit 8 Proben seltener auf (n3d11_: 1 von 3 statt 5 von 6): vor dem Bild vorher mit 8
  Proben wechselt die Kamera jetzt zweimal das Ziel (8 -> 1 -> 8). Entschieden wird ohnehin mit 1 Probe.
- Andere Pruefschritte, die Kamerabilder mit 8 Proben Byte fuer Byte vergleichen, koennen ebenso unter Last wackeln (BILDSPEICHER stellte
  den Effekt-Pruefschritt in selbsttest_karte9d.inc schon auf 1 Probe; ke_tempo vergleicht mit BHED_TEMPO_MSAA1=1). Nicht gesucht (Auftrag).
