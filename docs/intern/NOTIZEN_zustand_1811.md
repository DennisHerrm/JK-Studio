# Notizen ZUSTAND (18.11.): TEST1411 in einem Programm, rote Lints, Codeprüfung seit rc613

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_zustand.md`, Regeln `regeln_parallel_1811.md`. Basis karte1 = f2816494c, Zweig
`p_zustand`, Worktree `Y:\p_ap9`. Werkzeuge, Läufe und Belege: `Y:\werkzeuge\zustand` (Übergabe `UEBERGABE.md`).

Teil 1 (Punkte 1 bis 5 des Auftrags) ändert kein Verhalten des Programms. Punkt 0 (Testermeldung vom 18.11., nachgereicht und
vorgezogen: ein neues Befehlspaket des Build-Menüs war am nächsten Tag weg) steht hinter Teil 1. Punkt 6 (Codeprüfung seit rc613)
folgt als eigener Teil.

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

## Angefangen, nicht fertig: Codeprüfung seit rc613 (Punkt 6)

Der Hauptchat hat Punkt 6 hinter Punkt 0 gestellt und entscheidet neu. Stand: gelesen sind die Änderungen 914b8aa62..f2816494c
außerhalb des Nebels (E2, REST613, OFFEN613, GESCHUETZHELL; die Nebel-Dateien gehören NEBEL3) und aus 73c18113f..914b8aa62 (seit
der letzten Prüfung vom 12.11. ungeprüft: 182 Commits, rund 30 500 neue Zeilen ohne Selbsttests) der Updater mit Delta, der
Freigabefaden von Direct3D 12 und die Reiter des Model-Tabs gegen das, was nach ihnen dazukam. Arbeitsliste mit Stellen und
Proben: `Y:\werkzeuge\zustand\p6_funde.md`. Nichts davon ist behoben.

| Nr. | Stelle | Was | Stand |
|---|---|---|---|
| K1 | `gui/main_win32.cpp` `exeDirectory` (zweite Herleitung des Programmordners, von OFFEN613 nicht erfasst) | `jkstudio.exe` in der Wurzel eines Laufwerks: der Datenordner wird „X:data\base“, relativ zum Arbeitsordner. Mit einem anderen Arbeitsordner auf demselben Laufwerk findet das Programm `data\base` nicht und packt die eingebauten Daten in den Einstellungsordner | **rot bestätigt** (`k1_probe.py`, `k1_rot.txt`: „Daten: <Laufwerk>:data\base“ bzw. „eingebaute Daten, ausgepackt (57 Dateien …)“) |
| K2 | `gui/app_karte_cam.cpp` (NEBEL2 Punkt E) | gebackenes Licht: im durchscheinenden Durchgang ist `g_spielPatch` nicht ausgenommen wie im deckenden - Patchstücke im Nebel würden doppelt gezeichnet | Verdacht, Datei fachlich bei NEBEL3 |
| K3 | `gui/app_modelltab_cwskelett.cpp` `modellCwSkelettAbgleich` gegen `gui/app_modelltabs.cpp` | eigenes Skelett (CW-MODELL) und Reiter (AP11): der Zustand `g_cw` steht in keinem Fach. Nach Reiterwechsel hin und zurück hält „die GLA davor“ das eigene Skelett; Strg+Z bis vor „Neues Skelett“ stellt es statt der GLA der Datei wieder her | sicher gelesen |
| K4 | `gui/app_modelltab_malen.cpp` `bildUnter` (TEST1411 O) | der Merker „Bild je Fläche“ gilt je Strichnummer, die zählt je Reiter ab 0, der Merker ist für alle Reiter einer. Strich über zwei Bilder, Reiter schließen, Modell laden, wieder ein Strich über zwei Bilder: Zeiger auf eine gelöschte Leinwand | sicher gelesen, **wichtigster offener Punkt** (möglicher Absturz) |
| K5 | `gui/app_modelltab_cwskelett.cpp` `modellBoltAnlegen`, `src/modell/bolts.cpp` | die Knochenwahl der Bolt-Gruppe überlebt das Laden eines Modells mit weniger Knochen; `boltAnlegen` und `boltKnochenSetzen` prüfen die Nummer nicht gegen `knochenZahl` | sicher gelesen |
| K6 | `gui/app_modelltab_knochen.cpp` `kette` (TEST1411 H) | Schlüssel des Merkers ist Name, Skelettname, Knochenzahl - ein verschobener Knochen des eigenen Skeletts ändert die Kästen nicht | sicher gelesen, klein |

Der Selbsttest für K3 bis K6 ist geschrieben, aber nicht eingebunden und nie gelaufen; er liegt außerhalb des Zweigs in
`Y:\werkzeuge\zustand\selbsttest_zustand.inc`.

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
