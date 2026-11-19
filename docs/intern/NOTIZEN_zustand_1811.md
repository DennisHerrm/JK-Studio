# Notizen ZUSTAND (18.11.): TEST1411 in einem Programm, rote Lints, Codeprüfung seit rc613

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_zustand.md`, Regeln `regeln_parallel_1811.md`. Basis karte1 = f2816494c, Zweig
`p_zustand`, Worktree `Y:\p_ap9`. Werkzeuge, Läufe und Belege: `Y:\werkzeuge\zustand` (Übergabe `UEBERGABE.md`).

Teil 1 (Punkte 1 bis 5 des Auftrags) ändert kein Verhalten des Programms. Punkt 0 (Testermeldung vom 18.11., nachgereicht und
vorgezogen: ein neues Befehlspaket des Build-Menüs war am nächsten Tag weg) steht hinter Teil 1. Teil 2 (Zweig `p_zustand2`, auf
karte1 1ee916558) behebt fünf Funde der angefangenen Codeprüfung und einen roten Selbsttest (K7); die Codeprüfung seit rc613
selbst (Punkt 6) ist zurückgestellt. Teil 3 (Zweig `p_zustand3`) zieht eine Meldung nach: „Add bolt“ und „Apply“ sagen, wenn
das Modell den gewählten Knochen nicht hat.

## Vorab: vier der fünf Punkte waren schon erledigt

Der Auftrag stammt aus der Offen-Liste vom 17.11. früh. REST613 (17.11., in karte1 seit 8f55cf4e3) hat die Punkte 1, 3, 4 und 5
schon bearbeitet (`NOTIZEN_rest613_1711.md`, Abschnitte 3, 1, 5, 6). Dem Hauptchat gemeldet; Absprache: Punkt 1 nachmessen, Punkt 2
machen, 3 bis 5 nur gegenprüfen, danach Punkt 6 (Codeprüfung).

## 1. TEST1411 in einem Programm: nachgemessen

**Stand der Basis.** `tools/testrunde.py` fährt `mb_test1411` seit REST613 (bf5e1db47) wieder als einen Lauf. Die Ursachen dort:
drei Testreste (P ließ einen Knochen gewählt, E die Sequenz laufen, O die Malerei ungespeichert) und ein Programmfehler, den Nutzer
trafen (Leinwände eines vorigen Ladens zählten als ungespeichert; steht im Changelog von REST613).

**Nachmessung** auf diesem Zweig (Bau b1 = Basis + die Lint-Arbeit unten, die kein Verhalten ändert), jeder Lauf EIN Programm,
Leerlauf-Priorität, daneben die Läufe der anderen Agenten (`Y:\werkzeuge\zustand\t1411.sh`, Laufordner
`build\laeufe_zustand\<präfix>mb_test1411`):

| Lauf | Abschnitte | Ergebnis |
|---|---|---|
| z1a_ | alle, Direct3D 12 | 101 OK, 0 FEHLER (198 s) |
| z1b_ | alle, Direct3D 12 | 101 OK, 0 FEHLER (242 s) |
| zgA_ (Gegenprobe) | alle, Direct3D 12 | 101 OK, 0 FEHLER (212 s) |
| zgC11_ (Gegenprobe) | alle, Direct3D 11 | 100 OK, 0 FEHLER (198 s) |
| z1pxb_ | p,x,b (in REST613 rot: x) | 21 OK, 0 FEHLER |
| z1opxb_ | o,p,x,b (in REST613 rot: x, B, Beenden) | 28 OK, 0 FEHLER |
| z1ex_ | e,x (E ließ die Sequenz laufen) | 12 OK, 0 FEHLER |

Kein Flatterer in diesen Läufen. TEST1411 bleibt ein Lauf.

**Antwort auf die Frage des Auftrags** (Zustandsleck im Programm oder im Test?): Für die Zeilen der Release-Runde rc613 beides, wie
REST613 es beschreibt - drei Reste des Tests und ein Programmfehler. Beim Lesen für die angefangene Codeprüfung fielen an derselben
Naht - was ein Modell dem nächsten hinterlässt - vier weitere Stellen auf, die kein Abschnitt von TEST1411 berührt (K3 bis K6 im
letzten Abschnitt; gelesen, noch nicht im Programm rot gesehen).

## 2. Rote Lints der Basis

Stand der Basis (`Y:\werkzeuge\nebel2\lints.txt`): `lint_efxflags` rc 1, `lint_fremdprogramm` 1, `lint_portability` 96,
`lint_pruefcodes` 11. Jede Beanstandung angesehen:

| Lint | Beanstandung | Befund | Was geschah |
|---|---|---|---|
| efxflags | „keine Flagtabelle gefunden“ | falscher Treffer seit 28.10. (31bc17209 teilte die großen GUI-Dateien; die Tabelle steht seitdem in `gui/app_view3d_spiel.inc`, der Lint las nur `app_view3d.cpp`) | Der Lint liest die Datei samt der Teile, die sie einbindet (`#include "….inc"` im selben Ordner) - genau diese, nicht jede .inc. Ergebnis: 12 Flags, 11 gebaut, 1 ohne Wirkung, keine Beanstandung |
| pruefcodes | V001 … V012 „hat keine Übersetzung“ (11) | falscher Treffer, dieselbe Ursache (die Zweige stehen in `gui/app_anordnung.inc`) | wie oben für `gui/app.cpp`. Ergebnis: 11 Codes, jeder mit passender Übersetzung |
| fremdprogramm | `tools/kartenpruefung.py:61` startet „taskkill“ ungeschützt | echt, aber nur außerhalb von Windows erreichbar (unter Windows findet CreateProcess taskkill im Systemordner auch ohne Suchpfad) | `beende()` fängt `FileNotFoundError` und beendet dann den eigenen Prozess mit `kill()`, statt mit einem Rückverfolg abzubrechen und ihn laufen zu lassen |
| portability | 88 × „std::x ohne <kopf>“ in 65 Dateien (10 in `src`, 1 Kopfdatei, 54 in `tests`) | echt im Sinn des Lints (die Datei verlässt sich auf eine durchgereichte Kopfdatei) | 85 fehlende Standard-Kopfdateien eingebunden, alphabetisch einsortiert (`Y:\werkzeuge\zustand\portab_patch.py`); nichts sonst angefasst |
| portability | Nicht-ASCII (8): `include/bhed/regelwerk.h` Zeile 13, `tests/bewegungtest.cpp` 7 Zeilen | echt: „§“ in zwei Kommentaren, der Name `grösste` (ö) einer Variablen | „Abschnitt“ statt „§“, `groesste` |

**Rot/Grün.**
- efxflags, pruefcodes: vorher rc 1 (oben), nachher ok. Dass die Lints weiter prüfen, einmal rot gesehen ohne den Quelltext
  anzufassen (Kopie mit Sabotage): `efx_sabotage.py` - useBBox als „Fehlt“ eingetragen -> „wird aber in efxdraw.cpp ausgewertet“,
  rc 1; `pruefcodes_sabotage.py` - Zweig V011 entfernt, V007 auf VmsgV009 -> 2 Beanstandungen, rc 1.
- fremdprogramm (Verhalten): `beende_probe.py` lässt den Start von taskkill `FileNotFoundError` werfen. Vorher: Rückverfolg, das
  Kind läuft weiter (`beende_rot.txt`). Nachher: kein Rückverfolg, das Kind ist beendet (`beende_gruen.txt`). `--gegentest` 6 von 6.
- portability: 96 -> 0. Der Bau ist der Beleg, dass nichts fehlt oder doppelt ist (/W4 /WX, 0 Warnungen).

Nichts bleibt bewusst rot. Keine Beanstandung lag in `gui/selbsttest_handbuch.inc` oder `tools/handbuch/*`.

## 3. Release-Text und Signatur: gegengeprüft, stimmt

REST613 (525111dd0). `python -I tools/release_paket.py selbsttest`: 70 von 70. Im Programm nennt nur die Fehlermeldung des Updaters
eine Signatur („The signature of SHA256SUMS.txt is missing or invalid“, `src/i18n.cpp`, `starter/starter_texte.inc`); sie erscheint
nur mit eingebautem Schlüssel (`pruefeSumme`, `src/update_einspielen.cpp`). README, SECURITY.md, TESTING.md und der Changelog
sprechen von der Signatur nur bedingt („once enabled“, „sobald eingeschaltet“). Ob signiert wird, entscheidet shank.

## 4. m_npc 367/397: gegengeprüft, stimmt

REST613 (bc8aa8694): Datenstand, kein Filter, kein Fehler - die Zahl des NPC-Browsers ist die der NPC-Namen der Spielordner mit
`playerModel`. Die Prüfung im Modus `modell` zählt sie unabhängig nach den Regeln des Spiels, heute (Lauf `zgA_modell`): „1369
NPC-Typen im Browser, unabhängig gezählt 1369 aus 192 .npc-Dateien“.

## 5. Ausnahmen in bilder_gleich_erlaubt.txt: gegengeprüft, stimmt

REST613 hat jeden Eintrag angesehen und sieben falsche zh-Bilder neu aufgenommen. Stand heute
(`Y:\werkzeuge\zustand\gleich_pruefen.py`, nur gelesen): 32 Einträge, jeder noch Byte für Byte gleich, keine Gleichheit außerhalb
der Liste. Stichprobe angesehen: `t3_5` (Vorschau, Reiter „intro.txt“, Symbolleiste, kein übersetzter Text), `h_zl_untertitel`
(Untertitel aus den Spieldaten). Paket 1920 nimmt die Bilder gerade neu auf; die Liste folgt dort.

## Teil 1: Gegenprobe, Lints

Gegenprobe mit dem Bau b1 (`Y:\werkzeuge\zustand\gegenprobe.sh`, `tools/testrunde.py --pool 1 --leerlauf`, Laufordner
`build\laeufe_zustand\zg*`). Gewählt sind TEST1411 mit den Nachbargruppen des Model-Tabs und die Läufe, die die angefassten Quellen
ausführen (Vorschau: Gegenstände, Kollision, Figurstufen, Schattenatlas; Halme):

| Teil | Läufe | Ergebnis |
|---|---|---|
| A, Direct3D 12 | mission1 100/0, mb_pt 43/0, gras 16/0, karte 235/0, modell 16/0, mb_ap11 70/0, mb_test1411 101/0, mb_cwmodell 32/0 | 8 grün |
| C, Direct3D 11 (`BHED_D3D12=0`) | mb_pt 42/0, gras 15/0, karte 234/0, modell 15/0, mb_test1411 100/0 | 5 grün |

Lints (`Y:\werkzeuge\zustand\lints_teil1.txt`, auf dem Stand fc1a0fccf ohne die Dateien von Teil 2): alle 33 `tools/lint_*.py`
rc 0. Den vollen ctest -j8 gibt es einmal für Teil 1 und Punkt 0 zusammen (ein Bau-Platz für alle Agenten, Lastgrenze 80 %), er
steht am Ende von Punkt 0.

## Punkt 0: Was der Nutzer anlegt, geht nicht mehr verloren, wenn das Programm nicht sauber endet

**Meldung** (Tester, 18.11.): „yesterday i saved a new compile command pack in the build place but now i opened JK studio and its
not there“ - ein neuer Eintrag im Build-Menü des Karten-Editors (Build > Customize...).

### Ursache

- Das Build-Menü (`<Einstellungen>\karte_ja_build_menu.xml` bzw. `karte_jk2_…`) schrieb nur `beimBeenden`
  (`gui/app_karte.cpp`, wie NRC `BuildMenu_Destroy`) und der Spielwechsel. OK im Dialog setzte nur `bauGeaendert`
  (`gui/app_karte_bau.cpp`, `dialogErgebnis`). `bauMenueSpeichern` setzte das Merkmal vor dem Schreiben zurück, schrieb mit
  `trunc` in die echte Datei und meldete einen Fehler nirgends.
- **Die Klasse ist größer:** `saveSettings` hatte genau drei Aufrufer - der Start (legalExit = false), `destroyApp` und der
  Grafik-Rückfall (`gui/app_ablage.inc`). Die ganze `behaved.cfg` kam also nur beim sauberen Beenden auf die Platte: eingerichtete
  Spielordner, die Einstellungen des Karten-Editors (`settings.karte`, dazu LastMap), eigene Tasten (`settings.karteTasten`),
  gespeicherte Fensteranordnungen (`settings.fenster`), die Zuletzt-Listen. Der Karten-Editor trägt jede Änderung sofort in die
  Einstellungen ein (`einstellungenSpeichern`, 68 Aufrufer) - im Speicher.
- **Windows fährt herunter oder meldet ab:** `WM_ENDSESSION` (`gui/main_win32.cpp`) löschte nur die Startmarke von Direct3D 12.
  Windows beendet den Prozess danach, `destroyApp` läuft nie. Das ist der wahrscheinlichste Weg des Testers (Rechner abends aus,
  JK Studio noch offen); Absturz und Task-Manager wirken genauso.
- Nicht die Ursache: „Neu starten“ nach einem Update und der Starter laufen über das saubere Ende (`destroyApp` vor
  `neustartWennVorgemerkt`, `gui/main_win32.cpp`). `beimBeenden` kehrt ohne `belegungGeladen` früh zurück - dann lief der Editor
  nicht, und es gab kein Build-Menü zu sichern.
- **Lesen:** Der Leser nahm eine abgeschnittene `build_menu.xml` als gültig (`src/karte/bau.cpp` `lesen`: „passt“ entschied allein
  die Wurzel `<project version>`, XML-Fehler wurden nur gemeldet, offene Elemente still geschlossen). Geladen war dann, was bis zum
  Abbruch kam; das nächste Speichern hätte den Rest der Datei des Nutzers verworfen. War die Datei gar nicht lesbar, fiel
  `menueLaden` still auf die Vorgabe zurück (nur eine Zeile in der Konsole des Editors), und das nächste Speichern überschrieb sie.
  Sonderzeichen sind kein Fehler: Name, Befehl und Werkzeug mit Anführungszeichen, Apostroph, &, <, >, Umlauten und einem Pfad mit
  Leerzeichen kommen Zeichen für Zeichen zurück (neue Prüfung im ctest karte_bau, von Anfang an grün).
- Wie NRC bleibt: Abbrechen, Esc und das X des Dialogs verwerfen die Änderungen (QDialog reject, `d.sicherung`).

### Was jetzt gilt

1. **Build-Menü bei OK:** `dialogErgebnis` ruft `bauMenueSpeichern`. Geschrieben wird über eine Nachbardatei, die die alte
   ersetzt (`sicherSchreiben`); ein Abbruch mitten im Schreiben lässt die alte Datei ganz. Schlägt es fehl, sagt es ein
   Meldungsfenster („Could not write … - the old file is unchanged.“ mit dem Grund), das Menü bleibt „geändert“ und das Beenden
   versucht es noch einmal. Beim Beenden und beim Spielwechsel wird weiter gespeichert.
2. **Unlesbare Datei:** Eine `build_menu.xml`, die abgeschnitten ist, kein XML ist oder eine andere Fassung hat, wird als
   `build_menu.xml.bak` beiseitegelegt (bei mehreren `.bak2` … `.bak9`), ein Meldungsfenster nennt Datei und Kopie, geladen wird
   die Vorgabe ohne Reste des halb Gelesenen. Lässt sie sich nicht beiseitelegen (gesperrt), wird sie nicht überschrieben.
3. **Abmelden und Herunterfahren:** `WM_ENDSESSION` sichert, was sonst erst `destroyApp` schreibt (`gui::sitzungsEndeSichern`:
   `karteneditor::beiSitzungsEnde` mit LastMap, Build-Menü und Portal-Einstellungen, die Sicherung des Menü-Editors, die
   `behaved.cfg`). Was „sauber beendet“ heißt, bleibt dabei aus: `legalExit` bleibt false, und die Sitzungsdatei des Karten-Editors
   bleibt liegen - der nächste Start bietet das Autosave einer ungespeicherten Karte an.
4. **behaved.cfg bei Änderung** (Entscheidung Hauptchat, Variante b): `einstellungenZwischensichern` läuft jedes Bild aus `draw`,
   prüft höchstens alle 2 Sekunden und nur in Ruhe (keine Maustaste gedrückt, kein Feld aktiv), ob der Text von `writeSettings`
   von dem abweicht, der zuletzt geschrieben wurde. Nur dann wird geschrieben, wieder über eine Nachbardatei.
   - Nicht während des Starts: erst nach den ersten zehn Bildern. Den Stand „legalExit = false“ schreibt der Start wie bisher.
   - **Eine Generation Sicherung:** Vor dem ersten Schreiben einer Sitzung, das mehr ändert als die Zeile `legalExit`, bleibt die
     Datei, wie der Start sie vorfand, als `behaved.cfg.vorher` daneben. Ein Start, der abstürzt, bevor etwas geändert ist, rührt
     sie nicht an - macht eine eben gespeicherte Einstellung beim nächsten Start Ärger, liegt der Stand davor noch da.
   - Fehler: einmal je Sitzung in der Statuszeile, der nächste Versuch erst nach einer Minute; das Beenden versucht es noch einmal.
   - Grafik-Rückfall: `grafikRueckfallMelden` schreibt über denselben Weg. Nach einem abgestürzten Start mit Direct3D 12 sagt
     die Datei Direct3D 11 und bleibt dabei, auch nach den Prüfungen des Zwischensicherns; `behaved.cfg.vorher` hält den Stand
     davor (neue Prüfung im Lauf grafik_f_absturz).
   - Zwei Programme mit demselben Einstellungsordner: wie bisher gewinnt, wer zuletzt schreibt. Nicht umgebaut.
5. **karte_prtview.ini** (Farben, Breiten, 2D/3D des Portal Viewers): schrieb nur das Beenden, mit `trunc`. Jetzt im selben Takt,
   wenn sich der Text geändert hat, und über eine Nachbardatei (`portalEinstellungenZwischensichern`).

Keine neuen Oberflächentexte: Die Meldungen nehmen vorhandene Übersetzungen (`DoNichtGeschrieben`, `PtBildFehler` „%s cannot be
read: %s“) mit dem englischen Grund dahinter, wie die Meldungen von `sicherSchreiben` überall. So bleibt `i18n.h` unberührt.

### Dieselbe Klasse: was nur das saubere Beenden schrieb

| Was | Wo | Vorher | Jetzt |
|---|---|---|---|
| Build-Menü (eigene Befehlspakete) | `gui/app_karte_bau.cpp` `bauMenueSpeichern`, Aufruf `gui/app_karte.cpp` `beimBeenden` | nur Beenden und Spielwechsel | bei OK, Beenden, Abmelden |
| `behaved.cfg`: Spielordner, Sprache, Thema | `gui/app_ablage.inc` `saveSettings` (Aufrufer: Start, `destroyApp`, Grafik-Rückfall) | nur Beenden | bei Änderung (2 s, in Ruhe), Beenden, Abmelden |
| … Einstellungen des Karten-Editors (`settings.karte`: Preferences, Leisten, Raster, BuildMenu, LastMap) | `gui/app_karte_menue.cpp` `einstellungenSpeichern` trägt sie sofort ein - in den Speicher | nur Beenden | wie `behaved.cfg`; LastMap beim Beenden und Abmelden |
| … eigene Tasten (`settings.karteTasten`) | ebenda, aus `Belegung::abweichende` | nur Beenden | wie `behaved.cfg` |
| … gespeicherte Fensteranordnungen (`settings.fenster`) | `bhed/fensteranordnung.h` | nur Beenden | wie `behaved.cfg` |
| … Zuletzt-Listen (Skripte, Missionen, Karten) | `Settings::noteRecent…` | nur Beenden | wie `behaved.cfg` |
| Portal-Einstellungen `karte_prtview.ini` | `gui/app_karte_portale.cpp` `portalEinstellungenSchreiben`, Aufruf `beimBeenden` | nur Beenden, `trunc` | bei Änderung, Beenden, Abmelden; Nachbardatei |
| Fensterlage und -größe (`windowPlacement`) | `gui/main_win32.cpp` `WM_CLOSE` | nur Beenden | bleibt (Bequemlichkeit; die Größe des Dialogs Build Menu steht in `settings.karte`) |
| Sicherung des Menü-Editors (`menue_autosave`) | `gui/app_menue_projekt.inc` `sicherungPflegen` | schon im Takt und beim Beenden | dazu beim Abmelden |
| Autosave der Karte, Sitzungsdatei | `gui/app_karte.cpp` | schon im Takt | unverändert; beim Abmelden bleibt die Sitzungsdatei liegen |
| Bauzeiten, Tags, Wegbereiche, Missionsliste, Modell-Tab (Posen, Begleitdatei, Bilder) | je bei der Aktion | schon bei der Aktion | unverändert |

Nicht geprüft: jede einzelne Einstellung des Mission-Tabs und des Model-Tabs darauf, ob sie in `Settings` oder in einem eigenen
Zustand steht, der erst beim Beenden nach `Settings` kommt (`einstellungenAbgleichen` trägt die bekannten Felder vor jedem
Vergleich ein: Sprache, Thema, Größe der Oberfläche, Baum-Schalter, Zeitleiste, Seitenleiste, Schatten, Nebel, Raster).

### Handbuch

Die Seite „Karte bauen“ sagt „The menu is saved when the map editor closes.“ (`tools/handbuch/inhalt_kartebauen.py` Zeilen 21-24,
`inhalt_es.py` 2283 f., `inhalt_cs.py` 2280 f.). Das stimmt nicht mehr. **Nicht geändert** (`tools/handbuch` gehört in dieser Runde
dem Paket 1920); die sechs Sätze zum Eintragen, der englische auch als Schlüssel in `inhalt_es.py` und `inhalt_cs.py`:

- en: The menu is saved as soon as you confirm the dialog with OK.
- de: Das Menü wird gespeichert, sobald der Dialog mit OK bestätigt wird.
- zh: 用 OK 确认对话框后立即保存菜单。
- ja: メニューはダイアログを OK で確定した時点で保存されます。
- es: El menú se guarda en cuanto se confirma el diálogo con OK.
- cs: Nabídka se uloží, jakmile dialog potvrdíte tlačítkem OK.

### Rot/Grün

Neuer Selbsttest `BHED_EDITORTEST=sofortsichern` (`gui/selbsttest_sofort.inc`), drei Starts mit EINEM Einstellungsordner
(`tools/testrunde.py`: sofort1 -> sofort2 -> sofort3):
1. Eintrag mit Sonderzeichen und Befehl anlegen, OK, eine eigene Taste setzen, vier Sekunden Ruhe - dann endet der Prozess **hart**
   (`_Exit`, kein `destroyApp`: wie Absturz oder Task-Manager).
2. Neustart: Eintrag und Einstellungen sind da. Dann die Fehlerwege (abgeschnittene Datei, gesperrte `build_menu.xml`, gesperrte
   `behaved.cfg`), ein zweiter Eintrag, eine Karte - und **Windows meldet ab** (`WM_QUERYENDSESSION`, `WM_ENDSESSION`, Prozessende).
3. Neustart: beide Einträge, LastMap und die zuletzt gesetzte Taste sind da.

Rot ist das Programm ohne die Behebung mit denselben Tests (`Y:\werkzeuge\zustand\exe_rot`, Bau `bau_rot1`), Grün der Bau mit der
Behebung; beide in einem Aufruf (`punkt0_laeufe.sh`, Protokolle `punkt0_rot.out`, `punkt0_gruen.out`, Laufordner
`build\laeufe_zustand\p0rot_*`, `p0gr_*`):

| Lauf | Rot (ohne Behebung) | Grün |
|---|---|---|
| sofort1 | 3 OK, **3 FEHLER**: „nach OK steht die Datei des Build-Menues SOFORT im Einstellungsordner“, „die behaved.cfg auf der Platte kennt die neue Taste schon, waehrend das Programm laeuft“, „behaved.cfg.vorher daneben ist der Stand vom Start“ | 6 OK, 0 FEHLER |
| sofort2 | 0 OK, **8 FEHLER**: u. a. „nach dem harten Ende von Lauf 1 ist der Eintrag beim naechsten Start da“, „… hat der Start die Einstellungen der Sitzung gelesen“, „eine unlesbare build_menu.xml wird gemeldet“, „die unlesbare Datei des Nutzers bleibt als Kopie daneben erhalten“ | 9 OK, 0 FEHLER |
| sofort3 | 2 OK, **2 FEHLER**: „Windows hat in Lauf 2 abgemeldet - die behaved.cfg ist trotzdem geschrieben (LastMap …)“, „beide Eintraege des Build-Menues sind nach dem Abmelden da“ | 5 OK, 0 FEHLER |
| ctest karte_bau | 127 Prüfungen, **3 Fehlschläge**: „abgeschnittene Datei (12 / 40 / 215 Bytes fehlen): failed to parse, nicht still ein halbes Menue“ (`kartebau_rot.txt`) | 127 Prüfungen, 0 Fehlschläge |

Aus den grünen Läufen: „… karte_ja_build_menu.xml cannot be read: failed to parse build menu. The default build menu is used; your
file is kept as karte_ja_build_menu.xml.bak.“ (17 Einträge geladen, Kopie Byte für Byte gleich); „Could not write …
karte_ja_build_menu.xml - the old file is unchanged.“; gesperrte `behaved.cfg`: „1 Meldung(en) in der Statuszeile, Datei die alte“,
nach dem Abmelden steht die Taste trotzdem in der Datei („Ctrl+Alt+F12“).

Ehrlich dazu: Zwei Prüfzeilen kamen nach dem Rot-Bau dazu und sind nicht einzeln rot gesehen (gesperrte `behaved.cfg`: einmal
gemeldet; sofort3: das Ende der Sitzung holt das Schreiben nach) - sie hängen an denselben Wegen wie die roten Zeilen daneben
(Zwischensichern, Sichern beim Abmelden). Im Rot-Bau setzte sofort1 die Taste direkt in `settings.karteTasten`, im Bau über
`Belegung::laden` und `einstellungenSpeichern` wie der Dialog; die Prüfzeilen sind dieselben. Die Prüfung im Lauf
`grafik_f_absturz` (Rückfall und Zwischensichern) ist ebenfalls nur grün gelaufen. Die vorhandene Zeile der Stufe 3 („OK: zu, Test
OK bleibt, g_build_changed“) prüfte das alte Verhalten und heißt jetzt „… bleibt und ist gespeichert“.

### Messung: was der Vergleich kostet

Jede Sitzung schreibt am Ende eine Zeile ins Protokoll („Einstellungen: N Pruefungen im Zwischensichern, im Mittel … ms“). Aus den
grünen Läufen (Leerlauf-Priorität, neben den Läufen und Bauten der anderen Agenten - ein Richtwert, keine Messung im Ruhefenster):

| Lauf | Prüfungen | im Mittel | höchstens | geschrieben |
|---|---|---|---|---|
| ke_bau | 119 | 0,055 ms | 0,315 ms | 50 |
| ke_befehle | 103 | 0,052 ms | 0,247 ms | 56 |
| ke_grund | 52 | 0,058 ms | 0,347 ms | 29 |
| grafik / grafik_f_absturz | 13 / 17 | 0,032 / 0,034 ms | 0,052 / 0,063 ms | 5 / 6 |
| dock1 / dock1neustart | 12 / 2 | 0,032 / 0,029 ms | 0,037 / 0,032 ms | 12 / 2 |
| letzte, sofort2, sofort3 | 5, 4, 2 | 0,027-0,063 ms | 0,068 ms | 3, 0, 1 |

Eine Prüfung (Abgleich, `writeSettings`, Vergleich; rund 9,5 KB Text) kostet im Mittel 0,03 bis 0,06 ms, alle 2 Sekunden - unter
den 0,2 ms der Auflage; einzelne Ausreißer bis 0,35 ms in den Läufen des Karten-Editors unter Last. Es bleibt beim Vergleich des
Textes. Geschrieben wird nur bei einer Änderung: die Selbsttests ändern Einstellungen fast ununterbrochen (dock1 12 von 12), ein
Lauf ohne Änderungen schreibt nicht (sofort2: 4 Prüfungen, 0 mal geschrieben).

### Gegenprobe, Lints, ctest (Teil 1 und Punkt 0 zusammen)

Gegenprobe mit dem Bau `alle1` (Vollbau, 259 Projekte, 0 Warnungen), Direct3D 12, ein Aufruf über den gemeinsamen Platz
(`python -I Y:\werkzeuge\platz.py jk -- …`), Pool 1, Leerlauf:

| Lauf | Was er prüft | Ergebnis |
|---|---|---|
| sofort1, sofort2, sofort3 | Punkt 0 | 6/0, 9/0, 5/0 |
| ke_bau (stufe3, stufe4, stufe5) | Build-Menü, Bauen, Portal Viewer | 622/0 (der erste Durchgang mit Pausen nach Bildern hatte eine Zeitprüfung rot: „Grosse Karte … das Programm bleibt waehrend der Pruefung bedienbar“; die Runde wiederholt solche Läufe selbst mit Pausen nach der Uhr) |
| ke_befehle (befehle, stufe6) | Befehle, Preferences | 1667/0 |
| ke_grund (u. a. tasten) | Rahmen, Tasten, Ansichten | 760/0 |
| letzte | LastMap über einen Neustart | 6/0 |
| grafik, grafik_f_absturz | Wahl der Grafikschnittstelle, Rückfall nach abgestürztem Start | 22/0, 25/0 |
| dock1, dock1neustart | Fensteranordnung über einen Neustart | 100/0, 20/0 |

Unter Direct3D 11 ist nichts davon gelaufen: Punkt 0 zeichnet nichts.

**Nicht geprüft** (für den vollen Lauf beim Zusammenführen): alle übrigen Selbsttest-Gruppen mit dem Zwischensichern - gesucht
habe ich nach Tests, die sich darauf verlassen, dass die Einstellungsdatei während des Laufs unberührt bleibt (`git grep` nach
behaved.cfg, saveSettings, „beim Beenden“ in `gui/selbsttest*`), und keinen gefunden; die Läufe mit zweitem Start, die ich nicht
gefahren habe, sind updateleiste/updateleiste2, tabfenster/tabfensterneustart, mb_klein/mb_kleinneustart, mb_e2/mb_e2neustart,
dazu der Hauptlauf 1, menueeditor und die Gruppen von Mission und Model-Tab. Nicht nachgestellt: ein echtes Herunterfahren von
Windows (gespielt wird es wie im Lauf zu R5 mit `render::abmeldenSpielen`), zwei Programme zugleich im selben Einstellungsordner.

Lints (`Y:\werkzeuge\zustand\lints_p0.txt`): alle 33 `tools/lint_*.py` rc 0.

ctest einmal voll mit Wächter (`ctest_waechter.py`: Bau aller Ziele RC 0, dann `ctest -j8`, über `platz.py bau`): **288 von 288
bestanden**, 287 s, kein Hänger (Log `Y:\werkzeuge\zustand\ctest_j8_p0.log`). Er gilt für Teil 1 und Punkt 0 zusammen.

## Teil 2: fünf Funde der angefangenen Codeprüfung behoben (K1, K3 bis K6), dazu K7 (Selbsttest `teil11`)

Zweig `p_zustand2`, begonnen auf d26dcadf3, vor der Abgabe auf karte1 umgesetzt (erst c1cbb59ce, dann 1ee916558). Die allgemeine Codeprüfung seit rc613
(Punkt 6) bleibt zurückgestellt. Gelesen sind die Änderungen 914b8aa62..f2816494c (26 Commits) außerhalb des Nebels (E2, REST613,
OFFEN613, GESCHUETZHELL; die Nebel-Dateien gehören NEBEL3) und aus 73c18113f..914b8aa62 (seit der letzten Prüfung vom 12.11.
ungeprüft: 182 Commits, rund 30 500 neue Zeilen ohne Selbsttests) der Updater mit Delta, der Freigabefaden von Direct3D 12 und die
Reiter des Model-Tabs gegen das, was nach ihnen dazukam; der Rest dieser 182 Commits, der Nebel und alles nach f2816494c sind
ungelesen. Arbeitsliste mit Stellen: `Y:\werkzeuge\zustand\p6_funde.md`.

Aus dem Gelesenen stammen sechs Funde. Fünf sind hier behoben, jeder erst rot gesehen. K2 ist ein Verdacht in einer Datei von
NEBEL3 und nicht angefasst. K7 kam als Nachtrag des Hauptchats dazu: ein roter Schritt der Gruppe `teil11`.

| Nr. | Stelle | Was war falsch | Behebung |
|---|---|---|---|
| K4 | `gui/app_modelltab_malen.cpp` `bildUnter` (TEST1411 O) | Painting: der Merker „Leinwand je Fläche“ galt je Strichnummer. Die Nummer zählt in jedem Reiter ab 0, der Merker ist einer für alle Reiter - der erste Strich über zwei Bilder in einem neuen Reiter bekam die Leinwände des vorigen Modells, nach dem Schließen seines Reiters gelöschte (Zugriff nach Freigabe) | der Merker hängt zusätzlich an `g_bilderGeneration` (zählt jedes Verwerfen der Leinwände und jeden Tausch der Reiter) |
| K1 | `gui/main_win32.cpp` `exeDirectory`, `einzelName` | zweite, eigene Herleitung des Programmordners (Schnitt am letzten Trenner): für `X:\jkstudio.exe` kam „X:“ heraus, der Datenordner wurde „X:data\base“ - relativ zum Arbeitsordner auf X: | beide über die eine Herleitung (`bhed::ordnerVon`, `platform::executableDirectory`); der ctest `programmordner` sucht eigene Herleitungen im Quelltext |
| K3 | `gui/app_modelltab_cwskelett.cpp`, `gui/app_modelltabs.cpp` | eigenes Skelett (CW-MODELL) und Reiter (AP11): der Zustand `g_cw` stand in keinem Fach. Nach einem Reiterwechsel hin und zurück hielt „die GLA davor“ das eigene Skelett; Strg+Z bis vor „New skeleton“ stellte es statt der GLA der Datei wieder her | `modellCwTauschen` in der Liste der Fächer (`kTausch`), dazu eine Zeile in `gui/modelltab.h` |
| K5 | `gui/app_modelltab_cwskelett.cpp`, `src/modell/bolts.cpp` | die Knochenwahl der Gruppe Bolts (eine Nummer) überlebte das Laden eines Modells mit weniger Knochen; `boltAnlegen` und `boltKnochenSetzen` prüften die Nummer nicht - ein Bolt an einem Knochen, den das Modell nicht hat, kam in die Anzeige und in die gespeicherte .glm | die Wahl (Bolts: Knochen, Skelett: Eltern) wird je Bild auf das Skelett der Anzeige begrenzt; die Bibliothek weist Nummern außerhalb der Knochenzahl ab |
| K6 | `gui/app_modelltab_knochen.cpp` `kette` (TEST1411 H) | der Merker der Knochenkette galt für Name, Skelettname und Knochenzahl. Ein verschobener oder umgehängter Knochen des eigenen Skeletts (und Strg+Z) änderte Kästen, Folgegelenke und Verbindungslinien nicht | Eltern und Grundstellung jedes Knochens stehen als Prüfsumme (FNV-1a) im Schlüssel |
| K2 | `gui/app_karte_cam.cpp` (NEBEL2 Punkt E) | gebackenes Licht: im durchscheinenden Durchgang ist `g_spielPatch` nicht ausgenommen wie im deckenden - Patchstücke im Nebel würden doppelt gezeichnet. Verdacht, nicht rot gesehen | **nicht angefasst**, die Datei gehört NEBEL3 (weitergegeben) |

### K4 genauer: wie man hinkommt und was passierte

Painting, ein Strich, der von einer Textur in eine andere läuft (bei alora vom Rumpf über den Hals ins Gesicht: drei Bilder).
Der Strich hat die Nr. 1; `bildUnter` merkt sich für die Flächen unter dem Pinsel die Leinwand. Dann den Reiter schließen - der
letzte Reiter wird durch einen leeren ersetzt, der alte samt Leinwänden gelöscht - und ein Modell laden. Der erste Strich dort hat
wieder die Nr. 1, der Merker blieb also stehen: für die Flächen, die nicht das Bild unter dem Mauszeiger tragen, kam die Leinwand
des geschlossenen Reiters zurück. Das Programm malte in freigegebenen Speicher, das Bild des geladenen Modells blieb an der Stelle
unbemalt. Derselbe Weg mit zwei Reitern: Strich im ersten, vom zweiten aus den ersten schließen, im zweiten laden und malen (k4b).
Zwei offene Reiter mit verschiedenen Modellen teilen sich den Merker ebenfalls (dann zeigt er auf lebende Leinwände des anderen
Modells); das trifft nur, wo die Flächennummern beider Modelle zufällig übereinstimmen, und ist deshalb nicht als Probe gebaut.

Rot gesehen auf beide Arten, mit demselben Schritt (zweiter Strich von k4). Im ersten Rot-Lauf war der freigegebene Speicher noch
beschreibbar: der Strich zählte drei Bilder, vom geladenen Modell waren aber nur zwei bemalt (das Kopfbild fehlte). Im zweiten
Rot-Lauf **stürzte das Programm an dieser Stelle ab**: Zugriffsverletzung 0xC0000005, `ABSTURZ` im Protokoll, Abbild
`behaved-absturz.dmp` (`build\laeufe_zustand\t2brot_mb_zustand`). Einen Stapel dazu gibt es nicht - die .pdb des Rot-Programms hat
der nächste Bau überschrieben.

### K1 genauer: weitere Herleitungen des Programmordners

Gesucht in `gui`, `starter`, `src`, `include` und `tools/*.cpp` nach jedem Aufruf von `GetModuleFileName` (elf Stellen) und danach,
was aus dem Pfad wird. Einen Ordner am letzten Trenner schnitten genau zwei Stellen selbst ab, beide in `gui/main_win32.cpp`:
`exeDirectory` (Datenordner beim Start, `--pruefe-daten`) und `einzelName` (Kennung der einen Instanz). Beide gehen jetzt über
`bhed::ordnerVon` (`include/bhed/programmordner.h`). Die übrigen geben den ganzen Pfad der .exe weiter oder nehmen
`std::filesystem::path::parent_path()`, das in der Wurzel den Trenner behält („X:\“): `gui/platform_win32.cpp` (die eine
Herleitung selbst, zweite Instanz, `executablePath`), `gui/update_win32.cpp`, `gui/ki.cpp`, `starter/starter_win32.cpp`,
`tools/bhed_cli.cpp`, die Stellen :506 und :1298 in `gui/main_win32.cpp`.

Damit keine dritte dazukommt, liest der ctest `programmordner` jetzt den Quelltext (`gui`, `starter`, `src`; Kommentare zählen
nicht) und meldet jeden eigenen Schnitt eines breiten Pfads am letzten Trenner mit Datei und Zeile. `einzelName` liefert für jeden
Ordner denselben Text wie bisher; nur in der Wurzel eines Laufwerks „x:\“ statt „x:“.

### Rot/Grün je Punkt

Selbsttest `gui/selbsttest_zustand.inc` (neu; Modus `modellblock`, `BHED_MODELL_NUR=zustand`, Lauf `mb_zustand` in
`tools/testrunde.py`; `BHED_ZUSTAND=<k4,k4b,k3,k5,k6>` wählt einzelne Punkte). Rot mit dem Programm ohne die Behebungen
(`Y:\werkzeuge\zustand\exe_rot2`), Grün mit dem Bau, derselbe Test.

| Punkt | Probe | Rot | Grün |
|---|---|---|---|
| K4 | k4: Strich Rumpf-Gesicht in alora, Reiter schließen, alora laden, derselbe Strich | erster Gang: zweiter Strich Nr. 1 bemalt Rumpf und Gesicht, das Kopfbild fehlt, „Bilder im Strich 3“ - FEHLER; zweiter Gang: **Absturz** (0xC0000005) im zweiten Strich | beide Striche bemalen Rumpf, Kopf, Gesicht; 3 Bilder im Strich |
| K4 | k4b: Strich in alora, kyle in einem zweiten Reiter, von dort den ersten schließen, alora in den verbliebenen laden, derselbe Strich | zweiter Strich (wieder Nr. 1) bemalt Rumpf und Gesicht, das Kopfbild fehlt, „Bilder im Strich 3“ - FEHLER | beide Striche bemalen Rumpf, Kopf, Gesicht; 3 Bilder im Strich |
| K1 | `k1_probe.py`: `jkstudio.exe --pruefe-daten` aus der Wurzel eines subst-Laufwerks, Arbeitsordner Wurzel und Unterordner | „Daten: <Laufwerk>:data\base“; aus dem Unterordner die eingebauten Daten, in den Einstellungsordner ausgepackt (57 Dateien) | beide Male „Daten: <Laufwerk>:\data\base (neben der .exe)“, nichts ausgepackt |
| K1 | ctest `programmordner` (eigene Herleitungen im Quelltext) | 2 FEHLER: `gui/main_win32.cpp:181` und `:416` | bestanden |
| K3 | k3: Blaster, New skeleton, kyle in einem neuen Reiter, zurück, Strg+Z | Anzeige nach Strg+Z weiter das eigene Skelett (cw_zustand, 1 Knochen), das Dokument hat keines mehr - FEHLER | Anzeige wie geladen |
| K5 | ctest `modell_cwskelett`: `boltAnlegen`/`boltKnochenSetzen` mit einer Nummer außerhalb | 2 Fehlschläge | bestanden |
| K5 | k5: kyle (53 Knochen), in der Gruppe Bolts den letzten Knochen wählen, Blaster laden (Dokument: 1 Knochen), Bolt anlegen | Wahl nach dem Laden 52 - FEHLER; ganz ohne Behebungen (erster Gang) Bolt angelegt an Knochen 52, mit behobener Bibliothek (dritter Gang) nicht angelegt - FEHLER | Wahl nach dem Laden 0, Bolt an Knochen 0 |
| K6 | k6: eigenes Skelett model_root, body, barrel in der Achse von body; barrel aus der Achse schieben, Strg+Z | Folgegelenk von body bleibt barrel (2) - FEHLER | nach dem Verschieben keins (-1), nach Strg+Z wieder barrel |

Die Läufe dazu, in dieser Reihenfolge (Protokolle in `Y:\werkzeuge\zustand`):

1. Erster Gang (`teil2_laeufe.out`), Rot-Programm ganz ohne Behebungen: k4, k3, k6 rot wie in der Tabelle. Zwei Proben waren
   falsch gebaut und blieben auch mit den Behebungen rot: k4b strich im zweiten Modell (kyle) von `torso` nach `head_face` - die
   Fläche hat der kyle der Testumgebung nicht, und zwei verschiedene Modelle zeigen den Fehler ohnehin nur bei zufällig gleichen
   Flächennummern; k5 maß die Knochenwahl am Skelett der Anzeige - der Blaster hat dort keines (0 Knochen), im Dokument einen
   Knochen. Berichtigt: k4b lädt dasselbe Modell in den verbliebenen Reiter, k5 misst an der Knochenzahl des Dokuments (sie steht
   in der .glm).
2. Zweiter Gang (`teil2b_laeufe.out`), der berichtigte Test: Grün unter Direct3D 12 und 11. Das Rot-Programm dazu (`rot3.sh`: die
   vier Dateien der Oberfläche - malen, cwskelett, modelltabs, knochen - für einen Bau auf dem Stand der Basis) stürzte in k4 ab,
   die Punkte danach liefen nicht. Die Behebung der Bibliothek (`src/modell/bolts.cpp`, rot und grün im ctest) hat dieses
   Rot-Programm schon, damit nicht alle Testprogramme neu gebunden werden.
3. Dritter Gang (`teil2c_laeufe.out`), dasselbe Rot-Programm mit `BHED_ZUSTAND=k4b` und `BHED_ZUSTAND=k3,k5,k6`: rot wie in der
   Tabelle.

### K7 (Nachtrag): Gruppe `teil11`, Schritt „Zeichner des Editors - Lightmap mal 1“ rot - ein Fehler des Tests

Gemeldet von NEBEL3: der Schritt ist rot (Boden 52,1 52,1 52,1 statt rund 26,8 20,6 8,7), inzwischen auch allein. Frage des
Hauptchats: Testfehler oder zeichnet der Editor vor dem Laden falsch und holt es nicht nach?

Rot nachgestellt mit dem Bau vor der Behebung, allein, `k7_rot.sh`: Direct3D 12 und Direct3D 11 je 1 FEHLER, beide Male Boden
52,1 52,1 52,1. Dann ohne Bau gemessen (`k7_mess.sh`: der Messmodus der Gruppe, `BHED_K11_PAARE` mit `BHED_K11_NUR_VORLAGE`,
sichert das Spielbild und das Bild des Editor-Zeichners 0,5 s nach dem Umschalten): das Bild des Editor-Zeichners zeigt die ganze
Halle in einem Grau um 50, ohne Texturen - die Flächen in der Ersatzfarbe. Im Protokoll lädt der Abgeber in der Sekunde nach dem
Umschalten 1 und 3 Texturen, von 290 Shadern der Karte.

Ursache: Der Zeichner des Editors nimmt die Bilder des Editors, nicht die des Spiels - eigene Einträge im Bildlager (MR7
P40/P57); seit d7efd8cf9 (08.11., REST2 P3) lädt das Spielbild die Fassung des Editors nicht mehr mit. Sie werden erst
angefordert, wenn der Zeichner des Editors zeichnet, und laden nebenher. Der Schritt (rc608) schaltete das Spielbild aus, wartete
1 s auf die Uhr und las das Bild; das Warten auf die Texturen davor („Texturen duel_jeditemple“) galt einem Lager, das noch
nichts zu laden hatte. Auf dem ruhigen Rechner reichte 1 s, mit Leerlauf-Priorität neben den Läufen der anderen Agenten nicht -
deshalb erst „nur in der Runde rot“, jetzt auch allein. `gui/selbsttest_leistung.inc` (Messrunde 09.11.) wartet aus demselben
Grund schon auf das Lager, `selbsttest_editorportal.inc` ebenso; `teil11` war die eine Stelle mit fester Pause.

Behebung im Test (`gui/selbsttest_teil11.inc`): nach dem Umschalten auf das Lager warten (`ke::kameraBilderFertig()`), dann lesen;
der Stand 1 s nach dem Umschalten wird weiter gemessen und gemeldet, aber nicht geprüft. Der Messmodus der Gruppe wartet an
seinen zwei Stellen genauso. Am Programm ist nichts geändert.

Grün mit dem Bau der Behebung auf c1cbb59ce, derselbe Schritt (`k7_gruen.sh`, `k7_gruen.out`). Direct3D 12: 5 OK, 0 FEHLER - 1 s nach dem Umschalten Boden 52,1 52,1 52,1 („Texturen laden noch“), das Lager fertig nach 163 Bildern, danach Boden 26,8 20,6 8,7. Direct3D 11: 4 OK, 0 FEHLER - nach 1 s 41,2 38,8 37,8 („laden noch“), fertig nach 177 Bildern, danach 26,8 20,6 8,7. Das ist genau der Wert, der im Test als gemessen steht: der Editor holt das Bild nach, sobald die Texturen da sind. Antwort auf die Frage: **Testfehler**, kein Programmfehler.

### Gegenprobe, Lints, ctest

Gegenprobe in einem Platz (`teil2_laeufe.sh`, Direct3D 12): `mb_test1411` 101 OK (Malen über zwei Bilder, Knochendarstellung),
`mb_cwmodell` 32 OK (Bolts, eigenes Skelett), `mb_ap11` 70 OK (Reiter), `mb_pt` 43 OK (Painting), `mb_ap13k` 66 OK
(Knochendarstellung), `modell` 16 OK, `einzel` 8 OK (Kennung der Instanz aus dem Programmordner), `eigenstaendig` 9 OK
(Datenordner) - alle 0 FEHLER. Direct3D 11 (Zeichengruppen): `mb_pt` 42 OK, `mb_ap13k` 65 OK, 0 FEHLER. `mb_zustand`:
Direct3D 12 14 OK, Direct3D 11 13 OK (eine Prüfung der Gruppe gilt nur Direct3D 12), 0 FEHLER.

Die Gegenprobe lief auf der Basis d26dcadf3. Danach kam das Umsetzen auf karte1 c1cbb59ce (MD9OD: Menü-Editor, `pk3`; ohne
Konflikt) und K7. Auf der neuen Basis nach einem Vollbau noch einmal: `mb_zustand` 14 OK, 0 FEHLER (Direct3D 12) und `teil11` grün unter Direct3D 12 und 11 (`k7_gruen.out`). Die übrigen Gruppen der Gegenprobe liefen auf der neuen Basis nicht noch einmal.

Endstand: karte1 stand bei der Abgabe schon auf 1ee916558 (MODELLTAB Teil A, NEBEL3 Teil 1). Noch einmal umgesetzt; ein Konflikt
in `gui/selbsttest.cpp`, wo MODELLTAB und ich an derselben Stelle der Kette von `modellblock` je eine Zeile angefügt haben - beide
behalten (erst `mt1811`, dann `zustand`). `gui/modelltab.h` und `tools/testrunde.py` fügten sich von selbst. Nach einem Vollbau
(0 Warnungen) auf diesem Stand (`ende_laeufe.out`): Direct3D 12 `mb_zustand` 14 OK, `mb_modelltab` 59 OK (die Gruppe von
MODELLTAB neben meiner Zeile), `teil11` 5 OK; Direct3D 11 `teil11` 4 OK, `mb_zustand` 13 OK - alle 0 FEHLER.

Lints: alle 33 `tools/lint_*.py` rc 0 auf jedem der drei Stände (`lints_t2.txt`, `lints_t2b.txt`, `lints_t2c.txt`).

ctest voll mit Wächter (über `platz.py bau`), je Stand einmal: auf d26dcadf3 mit den Behebungen **288 von 288 bestanden**, 313 s
(`ctest_j8_t2.log`); auf c1cbb59ce mit K7 **291 von 291**, 383 s (`ctest_j8_t2b.log`; MD9OD bringt drei Tests mit); auf dem
Endstand 1ee916558 **291 von 291 bestanden**, 363 s, kein Hänger (`ctest_j8_t2c.log`).

### Geänderte gemeinsame Dateien, Handbuch

- `gui/modelltab.h`: **eine Zeile** (Deklaration `modellCwTauschen`) - die Datei bearbeitet zur selben Zeit MODELLTAB.
- `gui/app_modelltabs.cpp`: ein Eintrag in `kTausch`.
- `gui/selbsttest.cpp`: zwei Includes, eine Zeile in der Kette von `modellblock`.
- `tools/testrunde.py`: der Lauf `mb_zustand`.
- `gui/selbsttest_teil11.inc` (K7): der Schritt wartet auf die Texturen, der Messmodus ebenso.
- `CMakeLists.txt`: der ctest `programmordner` bekommt den Quellordner als Argument.

Handbuch: keine Seite und kein Bild betroffen - nichts ändert, was man sieht oder bedient, solange nichts schiefging.

Nicht geprüft: K4 mit zwei gleichzeitig offenen Reitern verschiedener Modelle (siehe oben); die Kennung der einen Instanz in der
Wurzel eines Laufwerks (der Selbsttest `einzel` läuft aus dem Bauordner).

Offen blieb in Teil 2: Hat die GLA der Anzeige mehr Knochen, als die .glm nennt (falsche GLA zum Modell), lässt die Klappliste
einen Knochen jenseits der Zahl wählen. „Add bolt“ legte dann nichts an und meldete nichts (vor K5 entstand ein Bolt mit einer
Knochennummer außerhalb). Das ist Teil 3.

## Teil 3: „Add bolt“ und „Apply“ melden einen Knochen, den das Modell nicht hat

Zweig `p_zustand3` auf karte1 5baff037d, auf Zuruf des Hauptchats nachgezogen.

Die Bibliothek weist seit K5 einen Knochen jenseits der Knochenzahl der .glm ab. Die Oberfläche hatte dafür keinen Text: „Add
bolt“ tat still nichts, „Apply“ (Knochen eines Bolts setzen) meldete „the name is taken or not a bolt name“. Jetzt fragen beide
vorher dieselbe Regel und melden die Absage dort, wo die Gruppe ihre Meldungen zeigt (Meldungszeile des Model-Tabs und
Statuszeile):

- `modell::boltKnochenImModell` (`include/bhed/modell/bolts.h`): die Regel von `boltAnlegen` und `boltKnochenSetzen`, bisher
  eine Hilfsfunktion in `src/modell/bolts.cpp`, jetzt öffentlich - eine Stelle für Bibliothek und Oberfläche.
- Neuer Text `CwBoltKnochenFehlt` in sechs Sprachen über `tools/i18n_cwmodell.py`; `include/bhed/i18n.h` und `src/i18n.cpp` mit
  `tools/gen_i18n.py` neu erzeugt (ein Wert, zwei Zeilen). Englisch: „Bolt %s: the model does not have bone %s (bones in its
  .glm: %d).“ Ohne Mehrzahl gesetzt, weil der häufigste Fall eine Waffe mit einem Knochen ist.
- `gui/app_modelltab_cwskelett.cpp`: `modellBoltAnlegen` und `modellBoltUebernehmen`.

Rot/Grün im Selbsttest `zustand`, neuer Abschnitt `k5m`: der Blaster (die .glm nennt 1 Knochen), für die Dauer eines Schritts ein
Skelett mit fünf Knochen in der Anzeige, Wahl Knochen 4. Rot mit dem Programm ohne die Meldung, aber mit Text und Test
(`exe_rot2`): „Add bolt“ Meldung leer, „Apply“ meldet den Namen - 2 FEHLER. Grün: beide melden den neuen Text, kein Bolt
entsteht, der vorhandene bleibt an Knochen 0 (`teil3_laeufe.out`). Der ctest `modell_cwskelett` prüft die Regel als Frage.

Endstand (Vollbau RC 0, 0 Warnungen): `mb_zustand` 17 OK, 0 FEHLER (Direct3D 12, `teil3_ende.out`). Gezielter ctest über
`platz.py bau`: `-R "i18n|modell"` trifft 33 Tests (alle `modell*`), 33 bestanden; einen ctest mit i18n im Namen gibt es nicht, die
Übersetzungen prüfen `sprache`, `starter_texte` und `changelog_sprachen` - 3 von 3 bestanden. Lints: alle 33 rc 0
(`hauptchat_lints.py`, `lint_i18n` darunter). Kein voller ctest - der läuft bei der Abnahme.

Handbuch: keine Seite und kein Bild betroffen.

## Changelog

Teil 1 ändert nichts, was Nutzer merken. Punkt 0:

## English

- Settings, keyboard shortcuts, window layouts and the build menu are no longer lost when Windows shuts down or the program crashes. The build menu (Build > Customize...) is written as soon as you confirm with OK, and the settings file is written whenever something changes instead of only on exit; before the first change of a session the previous settings are kept as behaved.cfg.vorher.
- Build menu: a build_menu.xml that cannot be read (cut off, not XML, another version) is kept as build_menu.xml.bak and reported, instead of being replaced by the default silently. If the build menu cannot be written, a message says so.

## Deutsch

- Einstellungen, Tastenkürzel, Fensteranordnungen und das Build-Menü gehen nicht mehr verloren, wenn Windows herunterfährt oder das Programm abstürzt. Das Build-Menü (Build > Customize...) wird geschrieben, sobald man mit OK bestätigt, und die Einstellungsdatei, sobald sich etwas ändert, statt erst beim Beenden; vor der ersten Änderung einer Sitzung bleibt der Stand davor als behaved.cfg.vorher erhalten.
- Build-Menü: Eine build_menu.xml, die sich nicht lesen lässt (abgeschnitten, kein XML, andere Fassung), bleibt als build_menu.xml.bak erhalten und wird gemeldet, statt still durch die Vorgabe ersetzt zu werden. Lässt sich das Build-Menü nicht schreiben, sagt es eine Meldung.

## 中文

- 设置、键盘快捷键、窗口布局和构建菜单在 Windows 关机或程序崩溃时不再丢失。构建菜单（Build > Customize...）在用 OK 确认后立即写入，设置文件在内容发生变化时即写入，而不是只在退出时写入；每次会话第一次更改之前，原先的设置会保留为 behaved.cfg.vorher。
- 构建菜单：无法读取的 build_menu.xml（被截断、不是 XML 或版本不同）会保留为 build_menu.xml.bak 并给出提示，而不是被默认菜单悄悄替换。构建菜单无法写入时会显示提示。

## 日本語

- 設定、キーボードショートカット、ウィンドウ配置、ビルドメニューは、Windows のシャットダウンやプログラムのクラッシュで失われなくなりました。ビルドメニュー (Build > Customize...) は OK で確定した時点で書き込まれ、設定ファイルは終了時だけでなく変更があるたびに書き込まれます。セッションで最初に変更する前の設定は behaved.cfg.vorher として残ります。
- ビルドメニュー: 読み込めない build_menu.xml (途中で切れている、XML でない、バージョンが異なる) は、既定のメニューで黙って置き換えられる代わりに build_menu.xml.bak として残され、メッセージで知らされます。ビルドメニューを書き込めない場合もメッセージが表示されます。

## Español

- Los ajustes, los atajos de teclado, las disposiciones de ventanas y el menú de compilación ya no se pierden cuando Windows se apaga o el programa se bloquea. El menú de compilación (Build > Customize...) se escribe en cuanto se confirma con OK, y el archivo de ajustes se escribe cada vez que algo cambia, no solo al salir; antes del primer cambio de una sesión, los ajustes anteriores se conservan como behaved.cfg.vorher.
- Menú de compilación: un build_menu.xml que no se puede leer (cortado, no es XML, otra versión) se conserva como build_menu.xml.bak y se avisa, en lugar de sustituirse en silencio por el predeterminado. Si el menú de compilación no se puede escribir, un mensaje lo indica.

## Čeština

- Nastavení, klávesové zkratky, rozložení oken a nabídka sestavení se už neztratí, když se Windows vypnou nebo program spadne. Nabídka sestavení (Build > Customize...) se zapíše, jakmile ji potvrdíte tlačítkem OK, a soubor nastavení se zapíše při každé změně, ne až při ukončení; před první změnou v relaci zůstane předchozí nastavení zachováno jako behaved.cfg.vorher.
- Nabídka sestavení: soubor build_menu.xml, který nelze přečíst (useknutý, není XML, jiná verze), zůstane zachován jako build_menu.xml.bak a program to oznámí, místo aby ho potichu nahradil výchozí nabídkou. Pokud nabídku sestavení nelze zapsat, program zobrazí zprávu.

## Changelog Teil 2

K4 und K1 merken Nutzer; K3, K5 und K6 betreffen die Clone-Wars-Werkzeuge (ab Werk aus) und stehen zusammen in einer Zeile. K7
ändert nur einen Selbsttest - keine Zeile.

### English

- Model tab, Painting: a stroke that runs from one texture into another no longer reaches the textures of a model whose tab has been closed. Before, the first such stroke after closing a model's tab and loading a model wrote into memory that was already released - a texture stayed unpainted, and the program could crash.
- JK Studio placed directly in the root of a drive (for example X:\jkstudio.exe) finds the data folder next to the program also when it is started from another folder on that drive (shortcut, double click on an associated file). Before, it used the built-in data unpacked into the settings folder.
- Clone Wars tools (off by default), own skeleton and bolts: after switching between the tabs of two models, undoing "New skeleton" shows the skeleton of the file again; after loading a model with fewer bones, a new bolt no longer hangs on a bone the model does not have; the bones drawn in the view follow a bone that is moved or gets another parent.

### Deutsch

- Model-Tab, Painting: Ein Strich, der von einer Textur in eine andere läuft, erreicht nicht mehr die Texturen eines Modells, dessen Reiter geschlossen wurde. Bisher schrieb der erste solche Strich nach dem Schließen eines Modell-Reiters und dem Laden eines Modells in schon freigegebenen Speicher - eine Textur blieb unbemalt, das Programm konnte abstürzen.
- JK Studio direkt in der Wurzel eines Laufwerks (zum Beispiel X:\jkstudio.exe) findet den Datenordner neben dem Programm auch dann, wenn es aus einem anderen Ordner dieses Laufwerks gestartet wird (Verknüpfung, Doppelklick auf eine zugeordnete Datei). Bisher nahm es die eingebauten Daten, ausgepackt in den Einstellungsordner.
- Clone-Wars-Werkzeuge (ab Werk aus), eigenes Skelett und Bolts: Nach einem Wechsel zwischen den Reitern zweier Modelle zeigt das Rückgängigmachen von „Neues Skelett“ wieder das Skelett der Datei; nach dem Laden eines Modells mit weniger Knochen hängt ein neuer Bolt nicht mehr an einem Knochen, den das Modell nicht hat; die gezeichneten Knochen folgen einem Knochen, der verschoben oder umgehängt wird.

### 中文

- Model 选项卡，Painting：从一张贴图画到另一张贴图的笔画不再触及标签页已关闭的模型的贴图。以前，关闭某个模型的标签页并加载模型后，第一笔这样的笔画会写入已经释放的内存——有一张贴图不会被画上，程序还可能崩溃。
- JK Studio 直接放在驱动器根目录（例如 X:\jkstudio.exe）时，即使从该驱动器的其他文件夹启动（快捷方式、双击关联的文件），也能找到程序旁边的数据文件夹。以前它会改用解压到设置文件夹中的内置数据。
- Clone Wars 工具（默认关闭），自建骨架和 bolt：在两个模型的标签页之间切换后，撤销“新建骨架”会重新显示文件自带的骨架；加载骨骼更少的模型后，新建的 bolt 不再挂在模型没有的骨骼上；视图中绘制的骨骼会跟随被移动或更换父骨骼的骨骼。

### 日本語

- Model タブ、Painting: あるテクスチャから別のテクスチャへまたがるストロークが、タブを閉じたモデルのテクスチャに届くことはなくなりました。これまでは、モデルのタブを閉じてモデルを読み込んだ後の最初のそのようなストロークが解放済みのメモリに書き込み、テクスチャの一つが塗られず、プログラムがクラッシュすることがありました。
- JK Studio をドライブのルートに直接置いた場合 (例: X:\jkstudio.exe)、そのドライブの別のフォルダーから起動しても (ショートカット、関連付けられたファイルのダブルクリック)、プログラムの隣のデータフォルダーが見つかります。これまでは、設定フォルダーに展開された組み込みデータが使われていました。
- Clone Wars ツール (既定でオフ)、独自スケルトンとボルト: 二つのモデルのタブを切り替えた後に「新しいスケルトン」を元に戻すと、ファイルのスケルトンが再び表示されます。ボーンの少ないモデルを読み込んだ後、新しいボルトがモデルにないボーンに付くことはなくなりました。ビューに描かれるボーンは、移動または親を変更したボーンに追従します。

### Español

- Pestaña Model, Painting: un trazo que pasa de una textura a otra ya no alcanza las texturas de un modelo cuya pestaña se ha cerrado. Antes, el primer trazo de este tipo después de cerrar la pestaña de un modelo y cargar un modelo escribía en memoria ya liberada: una textura quedaba sin pintar y el programa podía bloquearse.
- JK Studio situado directamente en la raíz de una unidad (por ejemplo X:\jkstudio.exe) encuentra la carpeta de datos junto al programa también cuando se inicia desde otra carpeta de esa unidad (acceso directo, doble clic en un archivo asociado). Antes usaba los datos integrados, extraídos en la carpeta de ajustes.
- Herramientas de Clone Wars (desactivadas de fábrica), esqueleto propio y bolts: después de cambiar entre las pestañas de dos modelos, deshacer «Esqueleto nuevo» vuelve a mostrar el esqueleto del archivo; después de cargar un modelo con menos huesos, un bolt nuevo ya no queda en un hueso que el modelo no tiene; los huesos dibujados en la vista siguen a un hueso que se mueve o cambia de padre.

### Čeština

- Karta Model, Painting: tah, který přechází z jedné textury do druhé, už nezasáhne textury modelu, jehož karta byla zavřena. Dříve první takový tah po zavření karty modelu a načtení modelu zapisoval do již uvolněné paměti - jedna textura zůstala nepomalovaná a program mohl spadnout.
- JK Studio umístěné přímo v kořeni disku (například X:\jkstudio.exe) najde složku s daty vedle programu i tehdy, když se spustí z jiné složky na tomto disku (zástupce, dvojklik na přiřazený soubor). Dříve použilo vestavěná data rozbalená do složky nastavení.
- Nástroje Clone Wars (ve výchozím stavu vypnuté), vlastní kostra a bolty: po přepnutí mezi kartami dvou modelů vrácení kroku „Nová kostra“ zpět znovu zobrazí kostru ze souboru; po načtení modelu s méně kostmi už nový bolt nevisí na kosti, kterou model nemá; kosti kreslené v pohledu následují kost, která se přesune nebo dostane jiného rodiče.

## Changelog Teil 3

### English

- Clone Wars tools (off by default), bolts: if the skeleton shown has more bones than the model's .glm contains and one of the extra bones is chosen, "Add bolt" and "Apply" now say that the model does not have this bone. Before, "Add bolt" did nothing and "Apply" reported the name as taken.

### Deutsch

- Clone-Wars-Werkzeuge (ab Werk aus), Bolts: Hat das angezeigte Skelett mehr Knochen, als die .glm des Modells enthält, und wählt man einen der überzähligen, sagen „Bolt anlegen“ und „Übernehmen“ jetzt, dass das Modell diesen Knochen nicht hat. Bisher tat „Bolt anlegen“ nichts, und „Übernehmen“ meldete den Namen als vergeben.

### 中文

- Clone Wars 工具（默认关闭），挂点：如果显示的骨架比模型的 .glm 包含的骨骼多，并且选择了多出的骨骼，“添加挂点”和“应用”现在会提示模型没有这根骨骼。以前“添加挂点”什么也不做，“应用”则提示名称已被占用。

### 日本語

- Clone Wars ツール (既定でオフ)、ボルト: 表示中のスケルトンのボーンがモデルの .glm より多く、その余分なボーンを選んだ場合、「ボルトを追加」と「適用」は、モデルにそのボーンがないことを知らせるようになりました。これまでは「ボルトを追加」は何もせず、「適用」は名前が使用済みだと表示していました。

### Español

- Herramientas de Clone Wars (desactivadas de fábrica), bolts: si el esqueleto mostrado tiene más huesos que el .glm del modelo y se elige uno de los huesos sobrantes, «Añadir bolt» y «Aplicar» indican ahora que el modelo no tiene ese hueso. Antes, «Añadir bolt» no hacía nada y «Aplicar» decía que el nombre estaba ocupado.

### Čeština

- Nástroje Clone Wars (ve výchozím stavu vypnuté), bolty: má-li zobrazená kostra více kostí, než obsahuje .glm modelu, a vybere se některá z kostí navíc, „Přidat bolt“ a „Použít“ nyní oznámí, že model tuto kost nemá. Dříve „Přidat bolt“ neudělalo nic a „Použít“ hlásilo, že je název obsazen.
