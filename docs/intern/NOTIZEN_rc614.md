# Notizen rc614: Release-Runde (Changelog, Handbuch, voller Lauf, Workflow-Gegenpruefung, Version rc614)

Auftrag `auftrag_rc614_release.md`. Direkt in `Y:\karte` auf `karte1` ab c56e38c4a (306 Commits seit rc613 = 914b8aa62, keine
WIP-Commits, alle DennisHerrm als Autor und Committer, Trailer in jedem), Build `build-test` (`--parallel 2 -- /nodeReuse:false` ueber
`platz.py bau`, Leerlauf-Prioritaet), Laeufe `laeufe/rel614*_`, Skripte `Y:\werkzeuge\rel614\`. Last 80 % (shank arbeitet am PC):
Selbsttest-Pool 2, ctest `-j8`, Zeitpruefungen, Fotos und Bilder allein unter der Messsperre. Entscheidung shank 29.11.: "Nur JKA
pruefen" - FEHLER, die an den seit 23.11. geaenderten Movie-Duels-Daten des Pruefrechners liegen, zaehlen belegt als Umgebung; MD-Bilder
bleiben; im MD-Spielordner nichts angefasst. Kein Spiel gestartet.

## Version und Changelog
- `kFassung` rc614. EIN rc614-Eintrag in 6 Sprachen aus allen Changelog-Abschnitten der 30 seit rc613 neuen Notizen (52 Abschnitte:
  KAMPF 1-c2 und e0, EFXGRENZE, NEBEL613/2/3, GRAS, TESTER1811, TESTER2111, AUTOSPRITE, ECHTFX, ECHTGLOW, ECHTRUCKLER, ECHTZIEHEN,
  BILDSPEICHER, TEMPO/TEMPO5/7/8, OBJBRUSH/OBJBRUSH2-7, MODELLTAB, E2, MD9OD, PRUEF 19.11./21.11., ZUSTAND, OFFEN613, REST613,
  GESCHUETZHELL): Uebersicht oben (zwei Zeilen), dann Mission-Vorschau: Kaempfe in Zwischensequenzen, Mission-Vorschau und gebaute
  Karte, Karten-Editor: Echtzeit-Licht, Karten-Editor: Texturen/grosse Karten/Menues, Karten-Editor: Modell in Brushes, Model-Tab,
  Menue-Editor, Zuverlaessigkeit/Starter/Updater, Handbuch - 33 Punkte je Sprache (der 33. ist die Behebung "Ordner der geladenen
  Mission" aus dieser Runde, unten). Interne Lauf-, Pruefungs- und Agentennamen,
  Pfade und Testerkarten nicht genannt; Clone-Wars-Teile mit "ab Werk aus".
- Gewichtet statt Zeile fuer Zeile: die zwoelf KAMPF-Teile zu fuenf Punkten (Machtkraefte, Lichtschwertkaempfe, Schuesse, Schaden,
  FLOAT-Variablen), die sechs Tempo-Pakete des Karten-Editors zu zwei Punkten, die PRUEF/ZUSTAND-Behebungen (sicheres Schreiben an
  ueber 20 Stellen, Starter/Updater) zu vier Punkten. Zahlen aus den Messungen der Notizen, gerundet: duel_mos_espa je Klick mit
  Echtzeit-Licht etwa die halbe Zeit (TEMPO 1-3: ~310-350 -> ~145-175 ms), ohne etwa ein Drittel (~180-200 -> ~40-75 ms); Ziehen
  je Mausschritt halbiert (ECHTZIEHEN 343-348 -> 172 ms); skies/ 0,8 s statt 4,7 s Stillstand; JPEG doppelt so schnell; Gewoelbe
  35 s -> 0,2 s; AT-ST 469 -> 341 Brushes; md_ga_jedi 6,8 -> 3,4 GB.
- Nicht genannt, weil nicht neu: BSP-Merge und Wegpunkte (rc609; seit rc613 kein Commit dazu).
- `tools/changelog.txt`, `AENDERUNGEN.md` (Kopf und "Gewuenscht"), `gen_changelog.py` (43 Fassungen x 6 Sprachen), lint_fassung ok (rc614).
- Die Fassung steht sonst nirgends fest: der Starter liest `kFassung` (User-Agent) und `version.txt` im Paket, das `release_paket.py
  zip` aus `kFassung` schreibt; die uebrigen "rc613" im Code sind Kommentare zur Geschichte.

## Starter und Release-Text
- **Starter-Bilder** (`tools/handbuch/starter_bilder.py`): h_starter_laden zeigte "Downloading JK Studio rc613"; jetzt bildet das
  Werkzeug fuer beide Bilder das Release rc614 mit seinem Delta von rc613 nach (rc613 hat als erstes Release ein Manifest, das Delta
  rc613 -> rc614 gibt es also wirklich). 6 Bilder h_starter_laden neu (1944 breit, angesehen: en/cs "rc614", kein Pfad); die
  Delta-Bilder zeigten schon "Update auf rc614" und bleiben (neu aufgenommen wichen sie nur im Fortschritt ab).
- **Release-Text ohne Signatur-Aussage** (offen aus rc613): schon mit REST613 (525111dd0, nach rc613) behoben - `release_paket.py
  notizen` nennt "SHA-256 and signature" nur mit eingebautem `kSignaturSchluessel` und `SHA256SUMS.txt.sig` nur mit
  `SIGNING_KEY_SET=true` (dasselbe Merkmal wie der Schritt "Sign checksums" in release.yml, der Entwurfsschritt prueft die
  Uebereinstimmung). Rot/gruen in dieser Runde nachgestellt: das Werkzeug von 914b8aa62 schreibt auf dem rc614-Stand "signature" und
  "SHA256SUMS.txt.sig" (rot), das heutige keins von beiden (gruen); ctest release_paket mit den REST613-Pruefungen gruen.

## Handbuch
- Keine "Was ist neu"-Seite mit Fassung im Handbuch (die Neuerungen zeigt Hilfe -> Changelog); die Fassungsnummern im Handbuch sind
  Geschichte und stimmen weiter (bis rc611 in der Zeitleiste, seit rc612 Dopesheet/Kurveneditor, Beispiel rc611 -> rc612 auf der Seite
  "Installieren und aktualisieren", "bis rc612 das ganze Paket"), in allen 6 Sprachen gleich.
- Bilder neu, nur die mit dem Verfahren der Bildlaeufe (`tools/handbuch/bildlauf.py`, je Lauf ein eigenes Laufwerk X:/W:, allein
  unter der Messsperre, Einstellungen wie `skripte/ab/bilder.sh`), die sich seit rc613 sichtbar geaendert haben - je 6 Sprachen:
  - h_karte7_view: das View-Menue des Karten-Editors mit den Untermenues Real-time view und Program settings (PRUEF 21.11.; das alte
    Bild hatte Target game, Theme, Language ... direkt im Menue).
  - h_aseb_fenster und h_tut_geo_3/4: das Fenster "Geometry to brushes" mit Fill volumes, Simplify curved surfaces, All parts as,
    Longest side und der Zeile Result (OBJBRUSH/OBJBRUSH2/3); h_tut_geo_3/4 zeigen den Pfad des Beispiels als X:\einst\... (Laufwerk
    des Bildlaufs, kein Pfad des Arbeitsbereichs).
  - Aufgenommen, aber nicht uebernommen: h_karte7_menue (das Build-Menue) - im neuen Bild deckt der Tooltip von "Real-time light" die
    untere Haelfte des Menues; das alte Bild bleibt (ihm fehlen Pause/Resume build, Insert into compiled map und der Eintrag der
    Clone-Wars-Pruefung). Die uebrigen Bilder der Gruppen karte7, aseb, tutgeo wichen nur im Rauschen (mittlere Abweichung unter 1,1
    Stufen) oder nur in der Fensterhoehe ab.
  - Nicht neu: h_ansicht_einst (das Klappfenster fehlt im Bild - bekannt seit dem 18.11., Behebung im Paket 1920, nicht in rc614),
    die Bilder des Model-Tabs mit Figuren (die Movie-Duels-Daten des Pruefrechners sind im Umbau, MD-Bilder bleiben), die
    Texturbrowser-Ladeanzeige (zeigt sich nur waehrend des Ladens, in keinem Bild).
- `gen_handbuch.py`: 187 Seiten x 6 Sprachen, `suche.js` neu; `--pruefen` ok (es/cs 0 Texte und 0 Bilder noch englisch). **Fund:** das
  erzeugte Handbuch im Repo lag hinter seinen Quellen zurueck - die Texte der Pakete seit rc613 (Machtkraefte und Kaempfe in
  Zwischensequenzen, Effekte wie im Spiel, set mit FLOAT-Variable, Testfigur unter Map tools, LOD/LODs ...) standen in
  `tools/handbuch/`, aber nicht in `handbuch/` (die Abnahmen pruefen `--pruefen` in einem Arbeitsordner). Jetzt erzeugt: 1158 Dateien
  geaendert, fast alle nur die Navigation (Titel "LODs").

## Voller Lauf
Englisch (Sprachlaeufe entfallen, Entscheidung 11.11.), Direct3D 12 (Vorgabe), Pool 2, Leerlauf-Prioritaet, eigene Laufordner.

| Teil | Stand | Ergebnis |
|---|---|---|
| Neubau `--clean-first` (n1) | c56e38c4a | exit 0, 1467 s, 0 Fehler, 0 Warnungen (mit JK-Studio-Starter.exe) |
| Bau n2 - n7 inkrementell | Fassung / Testfixes / spielHatDatei, modell / DAMAGE_HEAVY_WEAP_CLASS / missionsbau / Ordner der Mission | je exit 0, 0 Fehler, 0 Warnungen (408 / 312 / 387 / 1031 / 332 / 105 s) |
| ctest c1 `-j8` (Waechter: Stapel bei Haenger) | n2 | 295/295, 313 s, kein Haenger |
| ctest c2 `-j8` | Endstand (n7) | 295/295, 237 s, kein Haenger |
| Lints | Endstand | 33 von 33 ohne Befund (rc613: portability 97, pruefcodes 11, fremdprogramm 1, efxflags - jetzt alle 0); Erzeuger (i18n, hilfe_orte, changelog) ohne Unterschied |
| JKA-Runde (`rel614j_`, 59 Laeufe Mission-Vorschau, `behaved_jaorig.cfg`) | n2 | 17 gruen, 42 rot (2576 s Wanduhr) - geklaert unten |
| JKA-Wiederholung (`rel614j2_`, die 42) | n3 | 40 gruen (davon 38 mit "uebersprungen"), rot zeitleiste1 (Zeit unter Last), missionsbau 2 |
| volle Runde D3D12 (`rel614_`, 213 Laeufe) | n3 | 198 gruen, 15 rot, 8903 s Wanduhr, 17 772 s Summe; darin 1 2639/0, allekarten 288/0, menueeditor 2794/0, kartenpruefung 4 x 2/0, ke_bau 624/0, ke_licht 162/0, grafik 22/0 |
| D3D11-Zeichengruppen (`rel614d11_`, 62 Laeufe) | n4 | 52 gruen, 10 rot (dieselben MD-Umgebungen) |
| ke_tempo5 mit Ersatzkarte (D3D12 / D3D11) | n4 | 8/0, 7/0 |
| Wiederholungen D3D12 (`rel614b_`, `rel614c_`, `rel614e_`, `rel614f_`) | n4 - n7 | geschuetze 14/0, geschuetzbild 3/0, missionsbau 97/0, mission 10/0, missionsliste 13/0, zeitleiste0 6/0, laserfalle 11/0, modellsetzen 24/0, teil13 3/0, 1 2639/0; rot nur MD-Umgebung (kampf, gegenstaende, jk2, teil6, zeitleiste1 Aufnahme mini/Hang, mission1 mini, modell) |
| Wiederholungen D3D11 (`rel614cd11_`, `rel614ed11_`, `rel614fd11_`) | n5 - n7 | geschuetze 13/0, laserfalle 10/0, missionsbau 96/0, mission 9/0; kampf, gegenstaende MD-Umgebung |
| Wiederholungen JKA (`rel614j3_` - `rel614j6_`) | n4 - n7 | alle gruen (mit "uebersprungen"), missionsbau 97/0 erst mit n7 (rot 96/1 auf n6: Ordner der Mission "academy1") |
| Belege rc613-Paket, Vorgabe-Einstellungen (`rel614v613_`) | rc613 | 11 von 12 rot mit denselben FEHLER-Zeilen wie rc614; geschuetze 14/0 (-> Programmfehler unten) |
| allein unter der Messsperre | n6 | zeitleiste1 academy1_intro "Filmdurchgang": JKA 13,51 ms (Grenze 15,93), Vorgabe 13,10 ms (14,65) - gruen |

### Volle Runde Direct3D 12 und Zeichengruppen Direct3D 11 (Vorgabe-Einstellungen, Movie Duels eingerichtet)
Jede FEHLER-Zeile geklaert:
- **Programmfehler geschuetze** "Geschuetze 3: Movie Duels - misc_turretG2 ist dabei und schiesst, die Figur stirbt" (G2 77 Schuesse,
  Tod -1): das rc613-Paket auf denselben Daten ist gruen (Tod bei 2450 ms nach 15 Schuessen) - also kein Datenproblem. Das Protokoll
  zeigt die Figur bei jedem Treffer ab "5 -> 1" auf 1 Lebenspunkt: `kSchadenSchwereWaffe` (include/bhed/geschuetz.h, seit 30.10.)
  war 0x800, das ist DAMAGE_NO_KILL; DAMAGE_HEAVY_WEAP_CLASS ist 0x1000 (g_local.h:480 OpenJK, :510 MD9, codeJK2 :426, codemp
  :1178; src/kampf/kampf_flug.cpp hatte schon 0x1000). Seit KAMPF c2 wertet G_Damage DAMAGE_NO_KILL aus (die Klinge im Kinoschwert) -
  seitdem toetete der Bolzen eines misc_turretG2 (dflags DAMAGE_NO_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS) keine Figur mehr. Die
  Abnahme von c2 lief nur mit dem reinen JKA, wo die Gruppe (md_am_sith) nicht laeuft. Jetzt 0x1000; nebenbei passen damit die
  "nur schwere Waffen"-Bruchstuecke und die Raketen der Kampf-Geschosse zusammen. Rot in Runde 1 (D3D12 und D3D11), gruen auf Bau n5: geschuetze 14/0 (G2 15 Schuesse, Tod bei 2450 ms -
  wie rc613), D3D11 13/0, geschuetzbild 3/0, laserfalle 11/0 und 10/0, teil13 3/0.
- **Testfehler modell** (Absturz 0xC0000005 im Testcode, Stapel: modellSchritte, "Auf das dritte Bild, merken"): der NPC kam ohne
  Animationen (Umgebung, unten) und der Schritt las animList[0] einer leeren Liste. Jetzt bleibt der Schritt stehen; die FEHLER-Zeilen
  davor nennen den Grund. D3D11 und D3D12 danach ohne Absturz (14 FEHLER, alle Umgebung).
- **Umgebung - Movie-Duels-Daten des Pruefrechners** (seit dem 23.11. im Umbau: in den MD-Archiven gibt es von den Skeletten der
  Figuren nur noch `_humanoid/_humanoid.gla` (Master-Satz, 83 MB, 3285 Sequenzen, 181 061 Bilder; rc613 lief mit 2434 Sequenzen /
  60 861 Bildern) und die von deka, sbd, jabba, cloudy - `_humanoid_md`, `_humanoid_clo`, `_humanoid_ani`, `_humanoid_bdroid`,
  `_humanoid_maul` u. a. fehlen):
  - mit dem **rc613-Paket auf denselben Daten dieselben FEHLER-Zeilen** (Laeufe `rel614v613_`, Zeilen verglichen): mb_mb3 (4799
    Namen der animation.cfg, die das Spiel nicht kennt, statt 7), mb_mb6, mb_ap8, mb_ap13k (Posen aus dem Master-Satz), pruefung3,
    gegenstaende, teil10b, teil6, spulen, modellleistung (clonetrooper_p2 auf `_humanoid_clo`: 0 Animationen), modell (cal_kestis_jedi:
    0 Animationen; das rc613-Paket stuerzt dort ebenso ab).
  - Teile, die es in rc613 noch nicht gab, belegt mit "KEIN Skelett" im Protokoll: kampf (80 Zeilen; 52 FEHLER, alle Szenen von
    Movie Duels), gras Teil 3 (Machtstoss einer MD-Figur, 10), jk2 "JKA danach" (35 menschliche Figuren, 8 mit Skelett; 24), zeitleiste1
    Aufnahme mini/Hang (17), mission1 mini (anakin auf `_humanoid_ani`, Kino-Skelett; 9).
  - mb_kr_md: Zeitgrenze 3000 s - der Rundlauf ueber jede Sequenz des MD-Skeletts hat jetzt 3285 Sequenzen / 181 061 Bilder statt
    2434 / 60 861 (rc613: 710 s); mb_irl_md auf denselben Daten gruen in 1751 s (rc613: 263 s).
- **Falsch "uebersprungen" in Runde 1 (eigener Fehler, behoben):** auf Bau n3 sah `spielHatDatei` nur die Spielordner der Sitzung;
  mission1, zeitleiste0/1, jk2, missionsliste schalten vorher auf das reine JKA oder Jedi Outcast und liessen ihre Teile mit md_am_sith
  deshalb auch MIT Movie Duels aus. Seit Bau n4 sucht die Pruefung auch in den eingerichteten Ordnern; die Gruppen liefen danach unter
  Direct3D 12 noch einmal (`rel614b_`) mit ihren MD-Teilen (Ergebnis oben bzw. gruen) und mit dem reinen JKA (`rel614j3_`, sauber
  uebersprungen).
- Uebersprungen wie bisher: die Mehrspieler-Menues von Movie Duels (Daten bewusst geloescht, 05.11.), die Handbuchbilder der Runde
  (Laufpfade, BHED_HB_TESTRUNDE), ke_tempo5 ohne Karte in der vollen Runde (laeuft extra mit der Ersatzkarte: D3D12 8/0, D3D11 7/0).

### Mission-Vorschau mit dem reinen JKA (`TR_CFG=behaved_jaorig.cfg`)
Alle 56 Laeufe des Bereichs "vorschau" in `tools/testrunde.py` und dazu szenen, geschuetzanim, effektgrund (Doppel), Direct3D 12,
Pool 2 (`Y:\werkzeuge\rel614\runde_jka.sh`, Laeufe `rel614j_`). Runde 1 (Bau n2): 59 Laeufe, 17 gruen, 42 rot, 2576 s Wanduhr. Die
Frage aus dem Auftrag ("setzen die Tests MD-Daten voraus oder weicht JKA ab?") je roter Zeile geklaert:

- **Umgebung - Daten von Movie Duels (37 Laeufe):** die Gruppen spielen auf Karten, Missionen oder Effekten, die es nur in Movie Duels
  gibt (md_am_sith aus MD_Missions_Ep3.pk3 in karteSchritte und damit karte, lava, holo, ort, umriss, roff, gras, spulen, tuerlauf,
  wegpunkte, wegpunkte2; duel_jeditemple in teil10/10b/11/13; duel_mustafar in teil6/teil9; duel_deathstar u. a. in teil13b/13c,
  efxvorrat; duel_tatooine_outpost teil13d; duel_carbon/md_ga_jedi in ablauf; md_gd_jedi im Teil SET_UNDYING von laserfalle;
  md_am_sith in figurleistung, gegenstaende, geschuetze, geschuetzbild, pruefung3, mission, modellsetzen (M0 im Mission-Tab),
  enttext, dateiort, jk2 (Reiter Jedi Academy), missionsliste (Teil 2), mission1 (drehen, undo am Schiff, mini), zeitleiste0/1
  (Teil md_am_sith); duel_jedi_battleground u. a. in rest605). Die Gruppen schrieben FEHLER-Zeilen und warteten jede Zeitgrenze ab; in
  umriss, roff, mission1, wegpunkte, wegpunkte2 und enttext stuerzte **der Testcode** ab (Stapel aus `behaved-absturz.dmp`: Lambdas in
  folgeSchritte, roffSchritte, mission1DrehSchritte - Zugriff auf ein Objekt der fehlenden Karte; `bhed::Actor::at` mit Laengenfehler),
  nicht das Programm. Jetzt **uebersprungen statt FEHLER**: `datenNoetig` (eine Zeile "uebersprungen (Daten fehlen)", der Rest der
  Gruppe entfaellt mit `restAuslassen`), `nurMitDaten` (ein Teil mitten in der Gruppe), `mdNoetig`, die Tabelle `mdGruppenDaten`
  fuer Modi ganz auf Karten von Movie Duels (Pruefung vor dem ersten Schritt) und die Pruefung im Schritt "Archiv mit md_am_sith suchen"
  (nicht als eigener Schritt: die Gruppen der Karte nehmen die ersten acht Schritte, `a.schritte.resize(8)`). Teile davor mit dem
  reinen JKA laufen weiter (laserfalle t3_byss/t2_rancor, jk2, missionsliste 1/3/4, mission1 JKA-Teile, zeitleiste0/1 academy1,
  modellsetzen TEMPO7 und Karten-Editor, teil6 bis duel_mustafar).
- **Umgebung - Sollwerte aus dem laufenden Movie Duels (figurlicht):** academy1 und t3_byss (dieselbe .bsp wie JKA, academy1 in
  MD_Assets.pk3 eine andere Datei) ergeben unter OpenJK amb 94,1 / 115,7 gegen 52 / 74 im Spiel - genau 24 x Wurzel 3 = 41,6 mehr,
  der Unterschied des Mindestzuschlags (OpenJK 32, Movie Duels 8, `sampleLightGrid`, tr_light.cpp); dir und Richtung gleich. Die
  Sollwerte gelten also nur unter Movie Duels -> `mdNoetig`; JKA weicht nicht ab.
- **Testfehler (Wettlauf):** zeitleiste0, zeitleiste1, mission1 klickten academy1 sofort, sobald es in der Liste stand - mit dem
  reinen JKA ordnet die Suche die Liste danach noch um ("Klick kam nicht an, unter der Maus: -"). Jetzt `missionsliste::waehle` wie
  bei md_am_sith (OFFEN613 Punkt 3: Maus weg, Suche fertig und geordnet, Filter, Klick). Rot in Runde 1, gruen in Runde 2.
- **Testfehler (Daten):** effektgrund nahm den Shader fire_radial aus blaster/wall_impact.efx - das nennt ihn nur die Fassung aus
  MD_Weapons.pk3; die von Jedi Academy (assets1.pk3) nur gfx/damage/burnmark4. Jetzt ships/jet.efx (nennt ihn in beiden). Rot -> gruen.
- **Testfehler (Regelwerk):** szenen "Regelwerk: automatisch mit Movie-Duels-Ordner = Movie Duels" galt nur mit Movie-Duels-Ordner -
  jetzt "= Movie Duels mit Movie-Duels-Ordner, sonst OpenJK"; "der Wechsel baut die Szene neu" ohne Movie-Duels-Ordner uebersprungen
  (kein Wechsel). Bewegung: die Sollwerte sind die von Movie Duels (Steuertakt 50 ms: dowait SET_DYAW 1050 ms, Watchtarget 45 Grad bei
  136 ms); unter OpenJK (100 ms) 2050 ms und 28 Grad - der Teil waehlt jetzt das Regelwerk Movie Duels selbst (erfundene Karte und
  .npc, keine Daten noetig) und stellt es danach zurueck. OpenJK pruefen die Drehraten in regelwerkSchritte.
- **Programmfehler (nur mit Jedi-Academy-Karten sichtbar) - Ordner der geladenen Mission:** missionsbau baut die Mission auf
  duel_mandalore, ohne Movie Duels auf der ersten Karte (academy1). Nach "Load mission" der gespeicherten .pk3 stand
  `g_app->mission.ordner` auf "academy1" (Protokoll Bau n6: 'Ordner der Mission "academy1"', runner1.txt 0 mal im Ordner der Mission):
  `missionAusGeladener` (gui/app_mission.cpp) nahm den Ordner des ERSTEN Skriptverweises, und auf einer Karte der Geschichte stehen
  deren eigene Verweise (academy1/intro, academy1/teacherSpawn2 ...) vorn. Folgen fuer Nutzer: neue Script-Runner zeigten in den
  Ordner der Karte, und geaenderte Skripte der Mission galten nicht als ungespeichert (`missionUngespeichert` prueft den Ordner).
  Jetzt der Reihe nach: Ordner wie New mission ihn fuer den Namen anlegt (`ordnerAusName`), dann ein Ordner, unter dem das Archiv der
  Mission Skripte hat, dann wie bisher der erste Verweis - Missionen aus den Archiven des Spiels behalten ihren Ordner. Rot (n6, JKA
  96/1), gruen (n7: Ordner "md_academy1", JKA 97/0, D3D12 97/0, D3D11 96/0); mission, missionsliste, mission1, zeitleiste0/1, jk2 und
  1 mit unveraenderten Ergebnissen (FEHLER-Zeilen gleich). Changelog-Zeile in 6 Sprachen.
- **Testfehler (Grundkarte):** daneben in missionsbau: "andere Karte" war fest duel_mandalore (jetzt eine, die es gibt; die Leiste
  muss deren Namen zeigen), "kein Skript doppelt" zaehlte academy1/intro.txt der Grundkarte mit (jetzt nach dem Ordner ueber der Datei,
  bei einem Skript aus dem Archiv - Pfad leer - nach dem ICARUS-Pfad), die Graph-Verbindung zog ueber die Zeitleiste (39 Knoten passen
  nicht ganz in die Flaeche - der Test schiebt den Graphen jetzt, bis beide Knoten darin liegen), "Ueberfahren" nahm die erste Marke,
  auch ausserhalb der Ansicht (jetzt eine in der Ansicht: Entity 45 bei 1276/558, hervorgehoben 45).
- **Zeitpruefung unter Last:** zeitleiste1 "academy1_intro - Filmdurchgang ohne laengere Bilder" (bekannt) - allein wiederholt, siehe
  unten.

## Workflow-Gegenpruefung (release.yml lokal)
`Y:\werkzeuge\rel614\workflow_lokal.py` stellt die Schritte von release.yml gegen den lokalen Bau nach (Python statt PowerShell,
Programme per subprocess ohne Fenster), dist in `Y:\werkzeuge\rel614\dist`: **0 FEHLER** (eine Pruefzeile des Skripts selbst war
falsch - sie hielt "not code-signed:" der SmartScreen-Zeile fuer eine Signatur-Aussage; korrigiert, nachgeprueft).
- Version: `release_paket.py fassung` rc614, `--marke v1.0.0-rc614` ok, Gegenprobe `--marke v1.0.0-rc613` abgewiesen; lint_fassung,
  lint_sources ok.
- Paket: `zip` (6072 Eintraege, 488,3 MB), `pruefe --fassung rc614 --q3map2 --starter` ok (version.txt rc614, 28 Lizenztexte),
  `manifest`, check_exe_resources ok, `bhed.exe info --data data/base` ok.
- Eigenstaendige exe `--pruefe-daten` in leerem Ordner: exit 0, kein data neben der exe, eingebaute Daten ausgepackt.
- **Deltas:** zum ersten Mal ein echtes - rc613 hat ein Manifest (rc612, rc611 nicht: "no delta"). Mit dem heruntergeladenen
  rc613-Manifest (`Y:\werkzeuge\rel613\dl`): `delta` rc613 -> rc614 441 Inhalte, 6 weg, 91,9 MB = 19 % des Pakets (behalten),
  `delta-pruefen` ok. Im Runner entsteht es aus dessen Bau - Groesse aehnlich, Bytes anders.
- Pruefsummen: `pruefsummen` ueber alle Dateien von dist (Starter 667 648, Delta 91 937 277, Manifest 648 250, Zip 488 297 904 Bytes),
  genau ein Zip, Starter da; jede Summe nachgerechnet.
- Notizen (`notizen rc614` ohne SIGNING_KEY_SET): Starter zuerst mit festem Link, Zip als Weg ohne Starter, "checks the download
  (SHA-256)", kein "signature", kein ".sig", "What's new in rc614" aus dem [en]-Block.
- Nicht nachstellbar: gh release list/download, Signatur (kein Geheimnis; `kSignaturSchluessel` leer), Hochladen, Entwurf, ccache.

## Messungen der Pakete seit rc613 (Kurzfassung)
Zahlen aus den Paket-Notizen, nicht neu gemessen. Wo nicht anders genannt: Direct3D 12 ohne Debugschicht, unter der Messsperre im
Wechsel vorher/nachher, neben den Laeufen anderer Agenten bzw. mit shank am Rechner - die absoluten Zahlen streuen, der Abstand nicht.

| Paket (Notiz) | Was | vorher | nachher |
|---|---|---|---|
| TEMPO Teil 1 (`NOTIZEN_tempo_2111.md`) | Klick auf duel_mos_espa bis ruhig, mit / ohne Echtzeit-Licht | ~310-350 / ~180-200 ms | ~205-225 / ~95-105 ms |
| TEMPO Teile 1-3 | dasselbe, zusammen ab Basis | ~310-350 / ~180-200 ms | ~145-175 / ~40-75 ms |
| TEMPO Teil 3 | Licht im ersten Bild nach einem Klick (ab Klick 2) | ~100-165 ms | ~5-15 ms |
| TEMPO Teil 2 | Speicher Mission-Vorschau md_ga_jedi + intro_jedi (privat / Arbeitssatz) | 6781 / 5427 MB | 3364 / 2019 MB |
| ECHTZIEHEN (`NOTIZEN_echtziehen_2011.md`) | Ziehen auf der grossen Karte je Mausschritt (Pinsel / Licht / misc_model) | 343-348 / 340 / 334 ms | 172 / 175 / 174 ms |
| ECHTRUCKLER (`NOTIZEN_echtruckler_1911.md`) | Bild nach einem gestellten langen Bild (Halle) | 192-415 ms (Budget 1500 ms) | Budget 8 ms, Rest in 17-18 Bildern |
| ECHTFX (`NOTIZEN_echtfx_2011.md`) | Effektwelle duel_mos_espa ab ~10 s, Bildabstand Mittel / p99 | bis 894 / 1676 ms | hoechstens 24 / 60 ms |
| BILDSPEICHER (`NOTIZEN_bildspeicher_2011.md`) | Effekte je Bild (Runde 7) / frische Bloecke D3D12 im ganzen Lauf | 8,9-12,9 ms / 2,13 Mio. | 7,0-7,3 ms / 0,26 Mio. (-88 %) |
| TEMPO5 (`NOTIZEN_tempo5_2111.md`) | grosse Testerkarte (Ersatzkarte), Shift+M1 in der 2D-Ansicht, Prozessor / Wanduhr | 44-122 / 73-154 ms | 18-21 / 28-31 ms |
| TEMPO7 (`NOTIZEN_tempo7_2811.md`) | Show All, 40 neue Vorschaubilder: Anlegen hoechstens je Bild | 24-32 ms in 1 Bild | 8 ms je Bild (7-8 Bilder) |
| TEMPO8 (`NOTIZEN_tempo8_2811.md`) | Texturbrowser Klick auf skies/ (Bild des Klicks / bis da) | 4,7 s / 5,7 s | 5-8 ms / 0,8 s |
| TEMPO8 | 12 Verzeichnisse + Show All in einem Bild (Bild / bis alles da) | 34,1-34,5 s / 34,3-34,7 s | 38-41 ms / 2,6 s |
| TEMPO8 | JPEG ueber 4271 JKA-Bilder (Summe der Faeden) | 110,2 s | 54,9 s (Byte fuer Byte gleich) |
| OBJBRUSH6 (`NOTIZEN_objbrush2_2111.md`) | Modell zu Brush, 23 Modelle (Median aus 3) | 38 336 ms | 1 106 ms |
| OBJBRUSH6 | Gewoelbe mit Atlasfeld je Viereck | 35,4 s | 0,19 s |
| OBJBRUSH7 | dasselbe nach der Behebung "geschrieben = gerechnet" (23 Modelle) | 1 138 ms | 1 231 ms (+8 %, fuer die Richtigkeit) |

- Gleichheit: TEMPO/TEMPO5/7/8, ECHTFX, BILDSPEICHER, ECHTZIEHEN je mit Bildvergleich bzw. Pruefsummen (Byte fuer Byte gleich ohne
  Mehrfachabtastung); OBJBRUSH6 bytegleich 46/46 Karten, 862/862 und 12/12; TEMPO8 image::mass = decode in 99 875 Faellen, JPEG neu =
  vorher in 72 607 Faellen.
- Nicht gemessen in dieser Runde: Direct3D 12 gegen 11 (Speicher, GPU) - der Stand ist die Endmessung D3D12-5 von rc613; seither nur
  weniger frische Bloecke (BILDSPEICHER) und das Zeitbudget fuer neue Vorschaubilder (TEMPO7).
- Ruhige Messungen (Fremdlast 0) gab es in diesem Abschnitt keine; die Zahlen sind Richtwerte unter der Messsperre.

## CI nach dem Push (Hauptchat, 29.11.)
CI-Lauf 46282394334 auf 0cb04e4b5 rot: 283 von 286 Unit-Tests gruen, Bau und Lint gruen.
- **bewegung (Pa1) und karte_spielen (Patch-Bogen): Fehler im Compiler.** Der Runner hat seit rc613 MSVC 19.52.37029 (rc613: 19.51.36260,
  hier lokal 19.50.35728). 19.52 laesst in `patchAusGitter` (src/kollision.cpp, CM_PatchCollideFromGrid) im Viereck-Zweig die vier Kopien
  `f.raender[k] = r[...]` / `f.nichtAnpassen[k] = na[...]` ganz weg (im Listing /FAs folgt auf `f.zahl = 4` direkt der Aufruf von
  randInnen; der Dreiecks-Zweig hat seine Kopien). Jede flache Patch-Zelle bekam Raender 0 (= die eigene Ebene), randInnen setzte sie
  auf -1, facetteGueltig verwarf sie: 0 Facetten, die Spur fiel durch den Patch. Der Release-Bau laeuft auf demselben Runner - das
  Paket haette es gehabt.
  - Nachgestellt mit demselben Compiler ohne Installation: MSVC 14.52.37029 aus dem VS-Manifest (Kanal 18 stable, Pakete mit SHA-256
    geprueft) nach `Y:\werkzeuge\msvc1452`, Ninja-Bau der beiden Tests (`bau1452.py`), dazu `diag.py`/`bisekt.py` (kollision.cpp in
    Varianten): /O2 rot, -Od gruen, -Ob0/-d2SSAOptimizer-/-fp:strict rot; `#pragma optimize("", off)` nur um patchAusGitter gruen, um
    randInnen/facetteGueltig/facettenKanten rot; Ausgabe vor randInnen: raender 0 0 0 0 bei r = 1 4 2 3.
  - Behebung: `r[4]`/`na[4]` als acht einzelne Variablen (gleiche Logik). Mit 14.52: bewegung 0 Fehlschlaege, karte_spielen 31/0
    (vorher je 1 FEHL); mit 14.50 der volle ctest.
- **q3map2_teilbau_geometrie_3: Zeitgrenze 3600 s.** Reihe 3 ([Final] Fast mit GPU-Backen) laeuft im Runner ohne Grafikkarte in
  Software: rc613 3550 s, jetzt knapp darueber. Grenze 5400 s, gemessene Kosten (31/108/140/3550 s), damit sie zuerst startet.
- **Nebenbefund LLVM:** `LLVM-23.1.4-win64.exe` gibt es nicht mehr (404) - seit mindestens rc613 baute die CI (und release.yml)
  bhed_q3map2.exe mit MSVC ("LLVM 23.1.4 not available"). Jetzt `clang+llvm-23.1.4-x86_64-pc-windows-msvc.tar.xz` (SHA-256 fest;
  die .tar.zst kann bsdtar nicht lesen: "Frame requires too much memory"), entpackt mit tar; clang-cl.exe daraus ist Byte fuer Byte die
  lokale. Scheitert es, baut MSVC wie bisher.
- Zweiter CI-Lauf auf 737a868d3 gruen: 286/286, bhed_q3map2 mit clang-cl 23.1.4.

## Veroeffentlicht (Hauptchat, 29.11.)
- Tag v1.0.0-rc614 auf 737a868d3, release.yml 39 min (MSVC 19.52.37029, bhed_q3map2 clang-cl 23.1.4, ohne zweiten Bauversuch,
  Unit-Tests 286/286); Assets per `sha256sum -c` geprueft; veroeffentlicht 21:01 als Latest.
- Abnahme mit dem Paket (also dem Runner-Bau): Modus 1 2639/0, allekarten 288/0 (Speicher: nichts liegen geblieben, Spitze 2980 MB).
- Starter gegen das echte GitHub: frisch (volles Zip, 6072 Dateien) und von rc613 (Delta, 1560 Dateien neu, 6 weg) - beide
  Datei fuer Datei gleich dem Zip. Updater im Programm aus einer ganzen rc613-Kopie: Delta, 6/0, danach gleich dem Zip.
- Das Delta rc613 -> rc614 ist im Release 101,5 MB (lokal 92 MB: dort baute bhed_q3map2 noch MSVC wie in rc613, und der Runner
  uebersetzt mit 19.52) - in den Known limits "about 100 MB".

## Dem Nutzer nennen
- Updates: rc613 aktualisiert auf rc614 mit einem Delta (nur Geaendertes, im Release 101,5 MB); rc612 und aelter laden einmal das ganze
  Paket (rund 490 MB).
- Windows SmartScreen kann beim ersten Start von JK-Studio-Starter.exe warnen (nicht codesigniert).
- Kaempfe in Zwischensequenzen: Saber-Sperre, Kampf ueber die KI (Feindwahl), Abwehr von Bolzen mit dem Lichtschwert und Abtrennen
  kommen spaeter. Unter Movie Duels sind Schwerttreffer und Schaden in Zwischensequenzen seit dem 23.11. nur im Unit-Test geprueft (die
  Movie-Duels-Daten des Pruefrechners waren im Umbau); im Programm geprueft mit Jedi-Academy-Daten.
- Modell zu Brush: sehr duenne, fast ebene Keile koennen in q3map2 noch ein Leck melden (kiste_w4); ein q3map2-Sonderfall bei
  hauchduennen Splittern (M3-Vermerk, hoth_window) ist offen.
- Direct3D 12 (Stand D3D12-5, rc613, seither nicht neu gemessen): duel_yavin auf der Grafikkarte teils etwas langsamer als Direct3D
  11; rund 20-60 MB mehr Arbeitsspeicher als Direct3D 11.
- Clone-Wars-Werkzeuge ab Werk aus; die Testfigur steht jetzt unter View > Map tools (JK Studio) > Test figure (F7).
- Model-Tab: Import von .xsi/.fbx/.obj/.glb als Modell kommt spaeter. (Die zweispaltige Werkzeugleiste wie Blender aus den
  rc613-Limits ist mit E2 da.)
- Handbuch: ein Teil der Bilder ist noch schmaler als 1920 (Paket 1920 nicht in rc614); das Bild h_ansicht_einst zeigt das
  Klappfenster der Ansichtseinstellungen nicht (Behebung im Paket 1920).
- Aus den rc613-Limits nicht mehr: "erstes Release mit Starter, Deltas erst ab dem naechsten" (jetzt gibt es eins), "animation.cfg
  von Movie Duels mit 7 unbekannten Namen" (die Movie-Duels-Daten des Pruefrechners sind seit dem 23.11. ein anderer Stand - nicht neu
  belegt, nicht mehr genannt).

## Changelog

### English
- Version rc614 with the changelog of all rc614 parts. Fixed: a mission of your own loaded on a map with scripts of its own keeps its own script folder.

### Deutsch
- Version rc614 mit dem Changelog aller rc614-Teile. Behoben: Eine eigene Mission auf einer Karte mit eigenen Skripten behält nach dem Laden ihren Skriptordner.

### 中文
- 版本 rc614,包含所有 rc614 部分的更新日志。修复:在自带脚本的地图上制作的自定义任务加载后保留自己的脚本文件夹。

### 日本語
- バージョン rc614。rc614 の全パートの変更履歴を収録。修正: 独自スクリプトを持つマップ上の自作ミッションが、読み込み後も自分のスクリプトフォルダーを保ちます。

### Español
- Versión rc614 con el registro de cambios de todas las partes de rc614. Corregido: una misión propia sobre un mapa con scripts propios conserva su carpeta de scripts al cargarla.

### Čeština
- Verze rc614 se seznamem změn všech částí rc614. Opraveno: vlastní mise na mapě s vlastními skripty si po načtení ponechá svou složku skriptů.
