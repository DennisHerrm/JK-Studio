# Notizen PRÜF (19.11.): Code-Prüfung seit rc613 und des ungeprüften Rests davor - angefangen

Auftrag des Hauptchats (19.11.): die zurückgestellte Codeprüfung. Zweig `p_pruef` auf karte1 9aa04d261, Worktree `Y:\p_ap9`,
Agent ZUSTAND. **Angefangen, nicht fertig** - die Befundliste mit allen Stellen und die Arbeitsliste stehen ausführlich in
`JKStudio_Uebergabe/plaene/codepruefung_seit_rc613.md`, der Stand für einen Nachfolger in `Y:\werkzeuge\zustand\UEBERGABE.md`.
Bis hierher änderte der Zweig keinen Code. Seit dem Nachtrag STARTER (unten) sind P1 und P2 behoben und P3 ist abgehakt.

## Umfang

- A `73c18113f..914b8aa62`: 182 Commits seit der letzten allgemeinen Prüfung (12.11.) bis rc613, 28 539 neue Zeilen in `src`,
  `gui`, `include`, `starter` ohne Selbsttests und erzeugte i18n-Dateien.
- B `914b8aa62..9aa04d261`: 50 Commits seit rc613, 9 277 neue Zeilen.

## Funde bisher

Behoben und in karte1 (Einzelheiten in `NOTIZEN_zustand_1811.md`, Teil 2 und 3): K4 (H, Malen: Zugriff auf gelöschte Leinwände
nach dem Schließen eines Reiters, im Rot-Lauf Absturz), K1 (M, Programmordner in der Wurzel eines Laufwerks), K3 (M, eigenes
Skelett und Reiter), K5 (M, Bolt an einem Knochen außerhalb), K6 (N, Merker der Knochenkette), K7 (Fehler des Tests `teil11`),
Teil 3 (N, fehlende Meldung bei „Add bolt“).

Offen, nur gelesen, nicht rot gesehen (Stand vormittags - P1 und P2 sind inzwischen behoben, P3 ist abgehakt, siehe Nachtrag
STARTER unten; K2 bleibt offen):

| Nr. | Schwere | Stelle | Was | Probe |
|---|---|---|---|---|
| P1 | N | `starter/starter_win32.cpp:219`, `:239-250`, `:275-284` | Lässt sich die Zieldatei beim Laden nicht anlegen (Ordner in TEMP fehlt oder ist nicht beschreibbar; `src/update_delta.cpp:337` übergeht den Fehler von `create_directories`), hängt der Starter das ganze Paket an den Speicher und meldet Erfolg; das Einspielen scheitert danach mit einem anderen Grund. `gui/update_win32.cpp:443-449` prüft dieselbe Stelle richtig | `tools/karte/starter_test.py`: TEMP zeigt auf eine Datei - erwartet `UpdErrWrite`, kein vollständiger Download |
| P2 | N | `starter/starter_win32.cpp:450`, `:552` | `fs::exists(o.exe)` ohne Fehlercode im Arbeitsfaden (`std::thread` ohne `try`): wirft es (Zugriff verweigert, getrenntes Netzlaufwerk), endet der Starter mit `std::terminate` - im Fall „offline“ oder „Fehler“ | Überladung mit `std::error_code`; Auslöser nicht nachgestellt |
| P3 | N, Verdacht | `gui/app_modelltab_lod.cpp:246-248`, `:395` | Der Bericht des letzten „Generate“ ist nach Pfad und `dok.stand()` gemerkt und steht in keinem Fach der Reiter: dasselbe Modell neu geladen mit gleichem Stand zeigt die „vorher“-Zahlen des alten Laufs. Nur Anzeige; ob der Stand zusammenfallen kann, ist nicht geprüft | Selbsttest: Generate, Reiter schließen, dasselbe Modell laden, `probeZeilen` lesen |
| K2 | N, Verdacht | `gui/app_karte_cam.cpp` (gebackenes Licht) | Im durchscheinenden Durchgang ist `g_spielPatch` nicht ausgenommen wie im deckenden: Patchstücke im Nebel würden doppelt gezeichnet. Datei von NEBEL3/TESTER1811 - nur Befund | Karte mit Patch und durchscheinendem Shader im Nebel, Schnell-Backen, gegen das Spielbild |

## Gelesen, kein Fund

- Updater mit Delta (`src/update_delta.cpp`, `src/update_einspielen.cpp`), Freigabefaden von Direct3D 12 (`gui/abgeber12_*`),
  E2 `src/modell/werkzeugleiste.cpp` gegen Blender v5.0.0, `src/shaderscript.cpp` Nebelfarbe gegen OpenJK,
  `include/bhed/programmordner.h`, `gui/bildtext.cpp`.
- Starter `starter/starter_win32.cpp:145-558` (Netz, Ort, Start, Ablauf) außer P1 und P2.
- Model-Tab, Zustand je Reiter: alle Module mit Zustand auf Dateiebene gegen `kTausch` und `modellNebenTauschen` abgeglichen;
  ohne Fach bleiben `g_lod` (P3) und `g_feld` (nur Oberfläche), `modellRetargetTauschen` tauscht das gebackene Ergebnis mit.
- `gui/app_modelltab_lod.cpp:213-310` (Erzeugen, Entfernen, .md3 daneben schreiben).

## Noch zu lesen

F = bestätigte Fehler dürfen behoben werden, B = nur Befund (dort arbeiten andere).

- A, S1 Starter und Updater (F): Fenster des Starters `starter/starter_win32.cpp:560-931`, `include/bhed/nachplatz.h`,
  `include/bhed/update.h`.
- A, S2 Clone-Wars-Kartenwerkzeuge (F): `src/karte/optimierer_cw.cpp` (1830 neue Zeilen), `src/karte/cwwerkzeuge.cpp`,
  `gui/app_karte_cwimport.cpp`, `gui/app_karte_optimierer.cpp`, `gui/app_karte_bau.cpp`, `gui/app_karte_geoimport.cpp`,
  `src/karte/optimierer_pruefen.cpp`, `gui/app_karte_dialoge.cpp`, `src/karte/baupause.cpp`.
- A, S3 Modellbibliothek (F): `src/modell/rigformen.cpp`, `detailstufen.cpp`, `stapel.cpp`, `ablage.cpp`, `drehmodus.cpp`,
  `stapelbegleit.cpp`, `gewichte.cpp`, `ik.cpp`, `rig.cpp`; `bolts.cpp` und `skelett.cpp` nur teilweise gelesen.
- A, S4 Model-Tab, Oberfläche (F): `gui/app_modelltab_knochen.cpp`, `_stapel.cpp`, `app_modelltabs.cpp`, `_cwskelett.cpp`,
  `app_modelltab.cpp`, `_lod.cpp`, `_gewichte.cpp`, `_ansicht.cpp`, `_ent3a.cpp`, `_malen.cpp`, `_rig.cpp`, `_explorer.cpp`,
  `_blender.cpp`, `_anim.cpp` - je nur die Stellen der Funde gelesen. Zeitleiste `_zeit.cpp` (B, MODELLTAB).
- A, S5 Einstellungen, Plattform, Oberfläche (F): `src/settings.cpp`, `gui/backend_win32.cpp`, `gui/ui_menue.cpp`,
  `gui/ui_rollout.cpp`.
- A, S6 Direct3D 12, DXR, Echtzeit-Licht (B, TESTER1811/NEBEL3): `gui/karte_dxr_win32.cpp`, `gui/backend_d3d12_win32.cpp`,
  `gui/abgeber12_geraet_win32.cpp`, `gui/abgeber12_kontext_win32.cpp`, `gui/app_karte_echtlicht.cpp`, `gui/gpumap_formen.inc`.
- A, S7 Mission-Vorschau (B, KAMPF): `gui/app_view3d_spiel.inc`.
- B: Nebel (B) `src/karte/kameraszene.cpp`, `gui/karte_gpu_win32.cpp`, `gui/gpumap_win32.cpp`, `gui/app_karte_cam.cpp`,
  `src/gpushader.cpp`, `src/karte/echtlicht.cpp`; MD9OD (B) `src/menue/*`; MODELLTAB (B) `gui/app_modelltab_zeit.cpp`,
  `gui/app_modelltab_kurven.cpp`; `gui/app_ablage.inc` (F) noch einmal ansehen.

## Nachtrag STARTER (19.11. nachmittags): P1 und P2 behoben, P3 abgehakt

Auftrag des Hauptchats an den Nachfolger (Agent STARTER, derselbe Zweig und Worktree, Werkzeugordner `Y:\werkzeuge\starterfix`):
nur P1, P2 und P3 - der Rest der Arbeitsliste kommt später. Geändert sind `starter/starter_win32.cpp` und
`tools/karte/starter_test.py`; kein neuer Text, keine gemeinsame Datei, kein Handbuchbild.

### P1 - Starter: die Zieldatei des Downloads lässt sich nicht anlegen

**Ursache.** `holen` öffnete die Zieldatei bei Status 200 und prüfte das Öffnen nicht. War sie nicht offen, hängte die
Leseschleife jedes Stück an `a.body`, und `StarterQuelle::laden` gab `true` zurück. `aktualisieren` (`src/update_delta.cpp`) ging
weiter: `fs::file_size` mit Fehlercode liefert für die fehlende Datei -1 als vorzeichenlose Zahl, die Prüfung „kleiner als 22“
greift nicht; SHA256SUMS.txt wurde noch geholt (ebenfalls in den Speicher), und `einspielen` meldete „The downloaded .zip cannot
be read: <Pfad>“.

**Behebung** (nur `holen`): Ist bei Status 200 die Zieldatei nicht offen, ist das der Fehler `UpdErrWrite` („%s cannot be
written“ - derselbe vorhandene Text, den das Programm an dieser Stelle zeigt, `gui/update_win32.cpp` `GitHubQuelle::laden`); die
Leseschleife läuft nicht an, die Anfrage wird geschlossen. Scheitert später ein `write` (Platte voll), bricht das Laden dort ab
statt den Rest zu holen. Der Nutzer sieht „The update did not work: <Datei> cannot be written“ mit „Try again“ und, wenn eine
Fassung installiert ist, „Start JK Studio“.

**Probe** (Fall J in `tools/karte/starter_test.py`): leerer Ordner, `TEMP` und `TMP` zeigen auf eine Datei, der Testserver schickt
das volle Paket langsam und zählt, wie viele Bytes je Anfrage hinausgingen.

| | Rot (Starter vor der Behebung) | Grün |
|---|---|---|
| Rückgabe | 1 | 1 |
| Anfragen | latest, das .zip, SHA256SUMS.txt | latest, das .zip - sonst nichts |
| vom Paket gingen hinaus | 1 295 676 von 1 295 676 Bytes | 4 096 von 1 295 676 Bytes (das erste Stück, dann ist die Anfrage zu) |
| Protokoll | „Problem: The downloaded .zip cannot be read: <TEMP>\behaved_update\<pid>\JK-Studio-rc9002-windows-x64.zip“ | „Laden: <TEMP>\behaved_update\<pid>\JK-Studio-rc9002-windows-x64.zip cannot be written“, „Fehler, angeboten: Schliessen“ |

Nicht nachgestellt: der Schreibfehler mitten im Laden (bräuchte ein volles Laufwerk) - gelesen, dieselbe Meldung.

### P2 - Starter: `fs::exists` ohne Fehlercode, und alles andere, was im Arbeitsfaden werfen kann

**Ursache.** `ablauf` läuft in `std::thread` ohne `try`. An zwei Stellen stand `fs::exists(o.exe)` ohne `std::error_code`: im
Fall „offline“ (keine gültige version.txt) und im Fall „Update gescheitert“ (für den Knopf „Start JK Studio“). Meldet Windows für
jkstudio.exe weder „nicht gefunden“ noch einen Inhalt, wirft `exists`, und der Starter endet mit `std::terminate`.

**Behebung.** Beide Stellen nehmen die Fassung mit `std::error_code`: nicht prüfbar zählt als nicht da, wie schon in
`installiert()` und `ortWaehlen()` - ohne Verbindung also die Meldung „No connection to GitHub ... not installed yet“ (dazu
im Protokoll „jkstudio.exe nicht pruefbar: <Grund>“), nach einem gescheiterten Update nur „Close“ statt „Start JK Studio“. Die
Anzeige des Fehlers steht jetzt in `zeigeFehler` (schreibt ins Protokoll, was angeboten wird).

**Durchsicht des ganzen Arbeitsfadens** (`ablauf` und alles, was er ruft: `holen`, `StarterQuelle::laden`, `protokoll`,
`beschreibbar`, `installiert`, `programmStarten`; `bhed::diag`; `resteAufraeumen`, `parseRelease` mit dem JSON-Leser,
`aktualisieren`, `einspielenDelta`, `einspielen`, `intern::tauschen`, `parseManifest`, `parseDeltaKopf`, der Zip-Leser
`src/pk3.cpp` mit `src/inflate.cpp`):

- `std::filesystem` ohne Fehlercode: nur die zwei Stellen oben. Alle anderen Aufrufe in `starter/` und `src/update*.cpp` (auch
  `recursive_directory_iterator`, `increment`, `is_regular_file` des Eintrags, `relative`) nehmen `ec`.
- Pfade aus fremdem Text: `utf8Pfad` (`fs::path` aus `std::u8string`) wirft `std::system_error`, wenn der Text kein gültiges UTF-8
  ist. Das trifft den Namen des Pakets aus der Antwort des Servers (`src/update_delta.cpp:342`, ungeprüft - neuer Befund P4),
  eine Zeile aus `neu_angelegt.txt` (`resteAufraeumen`, eigene Datei, nur wenn sie beschädigt ist) und Namen aus dem geprüften
  Paket (`tauschFuer`, `einspielenDelta`).
- Fehlender Speicher (`std::bad_alloc`): überall, wo Text oder Puffer wachsen; vor P1 vor allem das ganze Paket in `a.body`.
- Nichts gefunden: `std::stoi` und Verwandte, `.at()`, `substr` mit Stellen hinter dem Ende (alle Stellen vorher geprüft),
  Ströme mit eingeschalteten Ausnahmen, leere `std::function` (vor jedem Aufruf geprüft).

Weil sich Pfadumwandlung und Speicher nicht an jeder Stelle einzeln abfangen lassen, fängt der Faden jetzt jede Ausnahme
(`arbeitsfaden`): Protokollzeile „Ausnahme: <Grund>“, Meldung „The update did not work: <Grund>“ mit „Try again“ und, wenn eine
Fassung installiert ist, „Start JK Studio“. Wirft `aktualisieren`, wird die Ablage in TEMP trotzdem weggeräumt. Geht nicht einmal
die Meldung (kein Speicher), schließt der Starter mit Rückgabe 1.

**Proben** (`tools/karte/starter_test.py`). „Nicht prüfbar“ ist dort eine Verzeichnisverknüpfung im Kreis an der Stelle von
jkstudio.exe (jkstudio.exe -> kreis_zurueck -> jkstudio.exe, ohne besondere Rechte anzulegen): Windows meldet Fehler 1921, wie bei
einem Ordner ohne Zugriff oder einem getrennten Netzlaufwerk weder „nicht gefunden“ noch eine Datei.

- K: ohne Server, jkstudio.exe nicht prüfbar (erste Stelle).
- L: jeder Download antwortet 404. Erst mit heiler Installation (sie bleibt und wird angeboten), dann tauscht der Testserver vor
  der Antwort auf den ersten Download jkstudio.exe gegen die Verknüpfung im Kreis (zweite Stelle).
- M: installiert rc9001, das Delta ist kaputt, und der Name des vollen Pakets in der Antwort trägt ein halbes Ersatzpaar
  (`\ud800`, kein gültiges UTF-8) - `utf8Pfad` wirft in `aktualisieren`.

| Fall | Rot (Starter vor der Behebung) | Grün |
|---|---|---|
| K | Rückgabe 3221226505 (0xC0000409, `std::terminate`), letzte Protokollzeile „offline: No answer from 127.0.0.1 (error 12029)“ | Rückgabe 1, danach „jkstudio.exe nicht pruefbar: The name of the file cannot be resolved by the system.“ |
| L, heile Installation | Rückgabe 1, „Laden: HTTP 404“ - das Verhalten stimmte schon; rot nur, weil die Protokollzeile „Fehler, angeboten: ...“ neu ist | Rückgabe 1, „Fehler, angeboten: Starten“, die Installation Byte für Byte wie vorher |
| L, jkstudio.exe nicht prüfbar | Rückgabe 3221226505 nach „Ergebnis: ... Laden: HTTP 404“ | Rückgabe 1, „Fehler, angeboten: Schliessen“ |
| M | Rückgabe 3221226505 nach „laden SHA256SUMS.txt“ (das kaputte Delta ist abgelehnt, das volle Paket wäre an der Reihe); die Ablage in TEMP bleibt liegen | Rückgabe 1, „Ausnahme: No mapping for the Unicode character exists in the target multi-byte code page.“, „Fehler, angeboten: Starten“, die Installation wie vorher, die Ablage leer |

### P3 - Model-Tab, LODs: der Bericht des letzten „Generate LODs“ - kein Fehler, abgehakt

Der Verdacht: Der Bericht ist für Pfad und `dok.stand()` gemerkt (`gui/app_modelltab_lod.cpp:246-248`), `g_lod` liegt in keinem
Fach der Reiter - dasselbe Modell, neu geladen, könnte bei gleichem Stand die „vorher“-Zahlen des alten Laufs zeigen (`:395`).

Das kann nicht eintreten. `Dokument::stand()` kommt aus einem Zähler für alle Dokumente des Prozesses (`g_stand`,
`src/modell/dokument.cpp:16-24`; der Kommentar dort: „zwei Dokumente haben nie denselben Stand“). `laden()` (Z. 372-382) holt eine
neue Nummer, ebenso `aendern`, `vorschau`, `rueckgaengig`, `abbrechen`, `zusammenlegen` und `wiederholen`. Ein neu geladenes
Modell - auch dieselbe Datei, auch nach dem Schließen des Reiters - hat also nie den Stand, den `berichtStand` hält; die Bedingung
gilt nur für genau den Zustand des Dokuments direkt nach „Generate LODs“. Beim Reiterwechsel wandert das Dokument samt Stand mit
(`appTauschen`: `swap(a.mtab, p.mtab)`, `gui/app_modelltabs.cpp`); der Bericht erscheint dann wieder beim selben, unveränderten
Dokument, und das ist richtig. Der Pfad im Schlüssel trägt nichts mehr bei, schadet aber nicht.

Folge der Bauart, kein Fehler: Nach Rückgängig und Wiederholen oder nach „Generate LODs“ in einem anderen Reiter zeigt die Tabelle
die „vorher“-Zahlen nicht mehr - gemerkt wird nur das letzte Erzeugen. `gui/app_modelltab_lod.cpp` ist nicht geändert (dort
arbeitet MODELLTAB), kein Selbsttest dafür angelegt. Geprüft durch Lesen, nicht durch einen Lauf.

### Neue Befunde aus der Durchsicht (nicht behoben - nicht Teil des Auftrags)

In der Befundliste (`plaene/codepruefung_seit_rc613.md`) mit Stelle und Vorschlag:

- **P4 [M, Härtung]** Der Name einer Release-Datei wird ungeprüft zum Pfad in der Ablage (`src/update_delta.cpp:342`): (a) kein
  UTF-8 -> Ausnahme; im Starter jetzt eine Meldung (Fall M), im Programm läuft derselbe Aufruf im Faden von `starten`
  (`gui/update_win32.cpp:530-535`) ohne `try`. (b) Ein Name mit `..\` oder Laufwerk verlässt die Ablage, der Download wird vor
  jeder Prüfung dorthin geschrieben. Braucht eine gefälschte Antwort der GitHub-API. (b) nur gelesen.
- **P5 [N]** `fmt(T::StStartFehler, {}, fehler)`: der Text hat nur `%d` und bekommt als erstes Argument den Zeiger auf den leeren
  Text - die angezeigte Fehlernummer bei „JK Studio could not be started“ ist falsch (im Protokoll steht die richtige). Nur gelesen.
- **P6 [N]** Lässt sich SHA256SUMS.txt nicht laden oder schreiben, meldet der Updater „The release has no SHA256SUMS.txt“
  (`kleine` in `src/update_delta.cpp` verwirft den Fehler). Nur gelesen.

### Läufe

Protokolle in `Y:\werkzeuge\starterfix`.

- **Rot:** `tools/karte/starter_test.py` (Stand dieses Zweigs) gegen den Starter vor der Behebung (Bau vom 18.11.; die Quellen des
  Starters waren seit 433a0a71c unverändert): 16 ok (A bis I wie bisher), 7 FEHL - J zweimal, K, L zweimal, M zweimal (`rot1.txt`).
- **Grün:** derselbe Test gegen den neuen Bau: 23 ok, 0 Fehler (ctest `starter`, 16 s; `gruen_a1.txt`). `starter_texte` und
  `starter_importe` bestanden.
- Bau: alles, Rückgabe 0, keine Warnung (der Starter baut mit /W4 /WX).
- ctest -j8, voll, einmal: 291 von 291 bestanden, 355 s (`ctest_j8_a1.log`), auf karte1 9aa04d261.
- Lints (`hauptchat_lints.py Y:\p_ap9 starterfix`): 0 von 33 rot.
- Kein Lauf mit jkstudio: der Starter und sein Test brauchen das Programm nicht (im Test steht eine Attrappe an seiner Stelle),
  am Programm ist nichts geändert - eine Gegenprobe unter Direct3D 12 und 11 entfällt.

Handbuch: keine Seite und kein Bild betroffen (die Seite „Installieren und aktualisieren“ beschreibt die Fälle so, wie sie jetzt
sind). Gemeinsame Dateien: keine.

### Changelog (P1 und P2)

#### English

- Starter: if the download cannot be saved in the temporary folder (the folder cannot be created, is write-protected, or the disk is full), the starter now says which file cannot be written and stops downloading. Before, it loaded the whole package into memory and then reported that the downloaded .zip could not be read.
- Starter: it no longer closes without a message when jkstudio.exe cannot be checked (no access, a disconnected network drive) while there is no connection or after a failed update, or when something unexpected happens during an update. It shows a message and offers "Try again" and, if a version is installed, "Start JK Studio".

#### Deutsch

- Starter: Lässt sich der Download nicht im temporären Ordner ablegen (der Ordner lässt sich nicht anlegen, ist schreibgeschützt oder die Platte ist voll), sagt der Starter jetzt, welche Datei sich nicht schreiben lässt, und lädt nicht weiter. Bisher lud er das ganze Paket in den Arbeitsspeicher und meldete danach, das geladene .zip sei nicht lesbar.
- Starter: Er schließt sich nicht mehr ohne Meldung, wenn sich jkstudio.exe nicht prüfen lässt (kein Zugriff, getrenntes Netzlaufwerk), während keine Verbindung besteht oder ein Update gescheitert ist, oder wenn beim Update etwas Unerwartetes geschieht. Er zeigt eine Meldung und bietet „Noch einmal“ und, wenn eine Version installiert ist, „JK Studio starten“ an.

#### 中文

- 启动器: 如果下载内容无法保存到临时文件夹(无法创建文件夹、文件夹被写保护或磁盘已满), 启动器现在会说明哪个文件无法写入, 并停止下载。此前它会把整个安装包读入内存, 然后提示下载的 .zip 无法读取。
- 启动器: 在没有网络连接或更新失败时, 如果无法检查 jkstudio.exe(没有访问权限、网络驱动器已断开), 或者更新过程中发生意外情况, 启动器不再不作任何提示就关闭。它会显示提示, 并提供“重试”; 如果已安装某个版本, 还提供“启动 JK Studio”。

#### 日本語

- スターター: ダウンロードを一時フォルダーに保存できない場合 (フォルダーを作成できない、書き込み禁止になっている、ディスクがいっぱい)、どのファイルを書き込めないかを表示してダウンロードを止めるようになりました。これまではパッケージ全体をメモリに読み込み、そのあとでダウンロードした .zip を読み込めないと表示していました。
- スターター: 接続がないとき、またはアップデートに失敗したあとに jkstudio.exe を確認できない場合 (アクセス権がない、ネットワークドライブが切断されている)、あるいはアップデート中に予期しないことが起きた場合でも、メッセージなしで閉じなくなりました。メッセージを表示し、「再試行」と、インストール済みのバージョンがあれば「JK Studio を起動」を提示します。

#### Español

- Iniciador: si la descarga no se puede guardar en la carpeta temporal (no se puede crear la carpeta, está protegida contra escritura o el disco está lleno), el iniciador dice ahora qué archivo no se puede escribir y deja de descargar. Antes cargaba el paquete entero en la memoria y después indicaba que el .zip descargado no se podía leer.
- Iniciador: ya no se cierra sin mensaje cuando no se puede comprobar jkstudio.exe (sin acceso, unidad de red desconectada) estando sin conexión o tras una actualización fallida, ni cuando ocurre algo inesperado durante una actualización. Muestra un mensaje y ofrece «Reintentar» y, si hay una versión instalada, «Iniciar JK Studio».

#### Čeština

- Spouštěč: nelze-li stažený soubor uložit do dočasné složky (složku nelze vytvořit, je chráněná proti zápisu nebo je disk plný), spouštěč nyní řekne, který soubor nelze zapsat, a přestane stahovat. Dříve načetl celý balíček do paměti a potom hlásil, že stažený .zip nelze přečíst.
- Spouštěč: už se nezavře bez hlášení, když nelze ověřit jkstudio.exe (chybí přístup, odpojená síťová jednotka) a zároveň není připojení nebo se aktualizace nepovedla, ani když se při aktualizaci stane něco neočekávaného. Zobrazí hlášení a nabídne „Zkusit znovu“ a, je-li nainstalována nějaká verze, „Spustit JK Studio“.

## STARTER Teil 2 (19.11. nachmittags): P4, P5 und P6 behoben

Auftrag des Hauptchats nach der Abnahme von Teil 1 (karte1 ea86e2434): die drei Befunde aus der Durchsicht beheben, P4 im
gemeinsamen Kern, damit Starter und Programm beide geschützt sind. Zweig `p_starter2`, Worktree `Y:\p_ap9`, Werkzeugordner
`Y:\werkzeuge\starterfix`. Kein neuer Text (UpdErrBadAnswer und UpdErrZip gibt es schon), kein Handbuchbild, keine Handbuchseite.

### P4 - Namen werden geprüft, bevor sie Pfade werden

**Ursache.** Ein Name aus der Antwort des Servers oder aus einem Paket wurde mit `utf8Pfad` (`fs::path` aus `std::u8string`) zum
Pfad, ohne Prüfung oder nur mit der von `zielImOrdner` („..“, absolut). Die Stellen, alle im Kern:

| Stelle | Woher der Name kommt | Bis rc613 |
|---|---|---|
| `aktualisieren`, `laden` (`src/update_delta.cpp`) | Name der Release-Datei aus `/releases/latest`; beim vollen Paket der erste, der auf `.zip` endet | `..\x.zip`, `../x.zip` oder ein Name mit Laufwerk: der Download wurde außerhalb der Ablage geschrieben, vor jeder Prüfung. Unterordner, Datenstrom (`a.zip:b`), Steuerzeichen: wurde geladen. Kein UTF-8: `std::system_error` |
| `einspielen` (`src/update_einspielen.cpp`) | Einträge des geprüften Pakets | „..“ und absolute Namen wurden übergangen, der Rest trotzdem eingespielt; kein UTF-8 warf |
| `einspielenDelta`, `tauschFuer` | Pfade aus Manifest und delta.txt | `parseManifest` und `parseDeltaKopf` wiesen „..“ und absolute Pfade schon ab; kein UTF-8 warf |
| `resteAufraeumen` | Zeilen von `neu_angelegt.txt` im Zwischenordner | `../x` löschte eine Datei neben dem Programmordner; kein UTF-8 warf |

**Behebung.** Drei kleine Funktionen in `bhed/update.h`: `nameSauber` (nicht leer, gültiges UTF-8 so streng wie
`MultiByteToWideChar` mit `MB_ERR_INVALID_CHARS` - keine überlangen Formen, keine Hälften von Ersatzpaaren -, keine
Steuerzeichen, kein `:`), `istDateiName` (dazu kein `/`, kein `\`, nicht `.` und `..`) und `nameZumZeigen` (für Meldung und
Protokoll: nur druckbares ASCII, sonst `?`).

- `laden` in `aktualisieren` nimmt nur einen reinen Dateinamen. Sonst wird nichts geladen und nichts geschrieben, und die Meldung
  ist die vorhandene „Unexpected answer from GitHub: <Name> (HTTP 200)“ (neu `Meldung::Antwort`, im Programm `UpdErrBadAnswer`,
  im Starter derselbe Text aus der kleinen Tabelle).
- `zielImOrdner` weist zusätzlich alles ab, was `nameSauber` abweist, und `.` als Teil. Damit sind auch Manifest, delta.txt und
  `tauschFuer` gedeckt (ein solches Manifest ist ungültig, das volle Paket kommt).
- `einspielen` prüft alle Einträge, bevor es entpackt: ein Eintrag ohne sicheres Ziel macht das ganze Paket ungültig („The
  downloaded .zip cannot be read: <Eintrag>“), geändert ist nichts. Vorher wurde er übergangen - ein Update kommt aber ganz oder
  gar nicht.
- `resteAufraeumen` löscht nur für Zeilen, wie `tauschen` sie schreibt; jede andere steht im Protokoll und bewirkt nichts.
- Das Programm: `starten` (`gui/update_win32.cpp`) fängt jede Ausnahme eines Auftrags und setzt sie als Fehler des
  Update-Fensters und der Leiste (wie `arbeitsfaden` im Starter). Bis rc613 lief der Faden ohne `try`.

**Proben, Kern** (`tests/updatetest_delta.cpp` `namenproben`, `tests/updatetest.cpp`; ctest `update`). Eine gefälschte Quelle
nennt das Paket unter acht Namen; die Ablage liegt zwei Ordner tief, „außerhalb“ ist alles unter der Testwurzel, das weder in der
Ablage noch in der Installation liegt.

| Name der Release-Datei | Rot (Kern vor der Behebung) | Grün |
|---|---|---|
| `..\..\nach_oben.zip`, `../../nach_oben2.zip`, absolut mit Laufwerk | geladen, die Datei liegt außerhalb der Ablage | abgelehnt („Unexpected answer from GitHub: ..\..\nach_oben.zip (HTTP 200)“), 0 Anfragen, nichts außerhalb |
| `unter/ordner.zip`, `paket.zip:strom.zip`, `steuer<01>zeichen.zip` | geladen (2 Anfragen), mit Unterordner auch eingespielt | abgelehnt, 0 Anfragen |
| kein UTF-8 (`FF FE`), halbes Ersatzpaar (`ED A0 80`) | Ausnahme „No mapping for the Unicode character exists in the target multi-byte code page.“ | abgelehnt („... kein??utf8.zip ...“), keine Ausnahme |

| Sonst | Rot | Grün |
|---|---|---|
| Eintrag im Paket `JK-Studio/../nach_oben.txt` | übergangen, die drei anderen Dateien eingespielt, keine Meldung | „The downloaded .zip cannot be read: JK-Studio/../nach_oben.txt“, nichts geändert |
| Eintrag im Paket ohne UTF-8 | Ausnahme | Meldung, nichts geändert |
| Eintrag mit Datenstrom, mit Steuerzeichen | scheiterte schon vorher sicher, aber spät („cannot be replaced (error 2)“, „cannot be written“) - nicht rot | dieselbe Meldung wie oben, vor dem Entpacken |
| `neu_angelegt.txt` mit `../nachbar.txt`, einer Zeile ohne UTF-8, einer mit Steuerzeichen und `neu.txt` | Ausnahme (und die Zeile davor löscht neben dem Programmordner) | nachbar.txt bleibt, neu.txt ist weg, keine Ausnahme |
| `zielImOrdner`: kein UTF-8, überlange Form, Steuerzeichen, `:`, `.` als Teil | durchgelassen (2 Proben rot) | abgewiesen; Umlaute, CJK und Leerzeichen bleiben |

Gegenprobe: ein reiner Dateiname mit Leerzeichen wird geladen und eingespielt (rot und grün gleich).

**Proben, Starter** (`tools/karte/starter_test.py`): M (Name mit halbem Ersatzpaar) - rot „Ausnahme: No mapping ...“ (seit Teil 1
immerhin eine Meldung), grün „Laden: Unexpected answer from GitHub ...“, das Paket wird nicht angefragt. M2 (Name mit `..\..\`) -
rot liegt `JK-Studio-rc9002-windows-x64.zip` in TEMP außerhalb der Ablage, grün liegt dort nichts. Weil nach der Behebung im
Ablauf nichts mehr von selbst wirft, gibt es für das Netz aus Teil 1 den Testschalter `BHED_STARTER_AUSNAHME` (nur mit
`BHED_STARTER_TEST`): Fall W, „Ausnahme: Probe“, die Installation wird angeboten.

**Probe, Programm** (`gui/selbsttest_rest9.inc`, Lauf `updateleiste`): das simulierte Netz wirft im Faden des Updaters eine
Ausnahme. Rot (Programm vor der Behebung, Direct3D 12): der Lauf endet beim Schritt „REST9: nachsehen - Ausnahme im Faden“ mit
3221226505 (0xC0000409), kein „Knopftest fertig“. Grün: „P4: eine Ausnahme im Faden des Updaters wird die Fehlermeldung, das
Programm laeuft weiter“ - Stand Fehler, Meldung „Knopftest: Ausnahme im Netz: ...“; der ganze Lauf 76 OK, 0 FEHLER.

### P5 - die Fehlernummer in „JK Studio could not be started (error %d)“

Der Text hat nur `%d`; über `fmt()` bekam er als erstes Argument den Zeiger auf den leeren Text. Jetzt ein eigener `snprintf`
mit der Nummer. Damit ein Test die Anzeige sieht, schreibt `programmStarten` den gezeigten Text ins Protokoll („Meldung: ...“).
Fall N (installiert, jkstudio.exe ist keine Programmdatei, ohne Server): rot „Start fehlgeschlagen 216“ und „Meldung: JK Studio
could not be started (error 157280992).“, grün „(error 216).“.

### P6 - SHA256SUMS.txt steht im Release, kommt aber nicht an

`kleine` in `aktualisieren` verwarf den Fehler der Quelle; `einspielen` meldete danach „The release has no SHA256SUMS.txt“. Jetzt
merkt `kleine` den Grund (`SHA256SUMS.txt: <Fehler der Quelle>`, also den vorhandenen Text für Netz oder Schreiben). Beim vollen
Paket ist er der Ladefehler, eingespielt wird nichts. Kam die Datei beim Delta nicht an, ist das der Grund, warum das Delta nicht
ging, und das volle Paket holt sie noch einmal. Für die Signaturdatei gilt dasselbe, wenn ein Schlüssel im Programm steht (ohne
Schlüssel bleibt sie wie bisher freiwillig). „has no SHA256SUMS.txt“ heißt es nur noch, wenn sie im Release wirklich fehlt.

| Probe | Rot | Grün |
|---|---|---|
| Kern: Quelle scheitert an SHA256SUMS.txt („cannot be written“), mit Delta und beim vollen Paket | „The release has no SHA256SUMS.txt - the download cannot be checked, nothing was changed“ | Ladefehler „SHA256SUMS.txt: ablage/SHA256SUMS.txt cannot be written“, nichts geändert |
| Kern: scheitert einmal (HTTP 500 beim Delta) | wie oben, 1 Versuch, nichts eingespielt | Delta ging nicht: „SHA256SUMS.txt: HTTP 500“, 2 Versuche, das volle Paket ist eingespielt |
| Kern: fehlt im Release | „has no SHA256SUMS.txt“ | unverändert „has no SHA256SUMS.txt“ |
| Starter, Fall O: der Server antwortet 500 für SHA256SUMS.txt | „Problem: The release has no SHA256SUMS.txt ...“ | „Laden: SHA256SUMS.txt: HTTP 500“ |

### Läufe Teil 2

Protokolle in `Y:\werkzeuge\starterfix`. Rot heißt hier: die neuen Tests gegen den Stand ohne die Behebung, in einem Bau aus den
Quellen von karte1 ea86e2434 (plus Protokollzeile und Testschalter im Starter).

- **Rot:** ctest `update` (updatetest.exe) 109 ok, 16 FEHL (`rot2_update.txt`); `starter_test.py` 23 ok, 5 FEHL - M, M2 zweimal,
  N, O (`rot2_starter.txt`).
- **Grün:** `update` 128 ok, 0 FEHL (drei Proben zu `istDateiName` und `nameZumZeigen` kamen mit der Behebung dazu); `starter` 28 ok,
  0 FEHL (`gruen2_update.txt`, `gruen2_starter.txt`).
- **jkstudio, Lauf `updateleiste`** (die Gruppe des Bereichs `update`, den `tools/test_betroffen.py` für `gui/update*` und
  `src/update*` nennt), Direct3D 12, über `platz.py jk`: rot „ROT, exit 3221226505, kein 'Knopftest fertig'“ (`lauf2_rot.out`),
  grün 76 OK, 0 FEHLER (`lauf2_gruen.out`). `test_betroffen` nennt wegen `include/bhed/update.h` und des Starters (keine Regel)
  zusätzlich ALLES; gefahren ist, wie beauftragt, die Gruppe des Update-Fensters. Direct3D 11 entfällt: keine Zeichengruppe.
- Bau: alles, Rückgabe 0, keine Warnung. ctest -j8, voll, einmal: 291 von 291 bestanden, 355 s (`ctest_j8_t2.log`), auf karte1
  ea86e2434.
- Lints (`hauptchat_lints.py Y:\p_ap9 starterfix`): 0 von 33 rot.

Geänderte gemeinsame Dateien: `include/bhed/update.h`, `src/update.cpp`, `src/update_delta.cpp`, `src/update_einspielen.cpp`,
`gui/update_win32.cpp`, `gui/selbsttest_rest9.inc` (ein Schalter im simulierten Netz, drei Schritte), `tests/updatetest.cpp`,
`tests/updatetest_delta.cpp`. Nicht geändert: i18n, CMakeLists.txt, Handbuch.

Was sich für einen bestehenden Ablauf ändert: Ein Paket mit einem Eintrag ohne sicheres Ziel wird jetzt ganz abgelehnt statt
ohne diesen Eintrag eingespielt. Die Pakete aus `tools/release_paket.py` haben solche Einträge nicht (ctest `updater_uebergang`
und `release_paket` bestanden).

### Changelog Teil 2 (P4, P5, P6)

#### English

- Updater and starter: file names from the release and inside the package are checked before they are used. A release that names a file with a path, a drive letter, control characters or invalid text is rejected with a message, and nothing is downloaded or written; before, such a download could be written outside the temporary folder. A package with such an entry is rejected as a whole instead of installing the rest.
- Updater: an unexpected error while checking or installing an update is shown as an error in the update bar; the program keeps running.
- Updater and starter: if SHA256SUMS.txt is part of the release but cannot be downloaded or saved, the message gives that reason (for example "SHA256SUMS.txt: HTTP 500") instead of "The release has no SHA256SUMS.txt". If this happens while loading the small update, the full package tries again.
- Starter: "JK Studio could not be started (error ...)" now shows the error number Windows reported. Before, the number was arbitrary.

#### Deutsch

- Updater und Starter: Dateinamen aus dem Release und im Paket werden geprüft, bevor sie benutzt werden. Ein Release, das eine Datei mit Pfad, Laufwerksbuchstaben, Steuerzeichen oder ungültigem Text nennt, wird mit einer Meldung abgelehnt, und es wird nichts geladen oder geschrieben; bisher konnte ein solcher Download außerhalb des temporären Ordners landen. Ein Paket mit einem solchen Eintrag wird als Ganzes abgelehnt, statt den Rest einzuspielen.
- Updater: Ein unerwarteter Fehler beim Suchen oder Installieren eines Updates erscheint als Fehler in der Update-Leiste; das Programm läuft weiter.
- Updater und Starter: Steht SHA256SUMS.txt im Release, lässt sich aber nicht laden oder speichern, nennt die Meldung diesen Grund (zum Beispiel „SHA256SUMS.txt: HTTP 500“) statt „Das Release hat keine SHA256SUMS.txt“. Passiert das beim Laden des kleinen Updates, versucht es das volle Paket noch einmal.
- Starter: „JK Studio ließ sich nicht starten (Fehler ...)“ zeigt jetzt die Fehlernummer, die Windows gemeldet hat. Bisher war die Zahl beliebig.

#### 中文

- 更新程序和启动器: 发布中的文件名以及安装包内的文件名在使用前都会经过检查。如果某个发布给出的文件名带有路径、盘符、控制字符或无效文本, 会给出提示并拒绝, 不会下载或写入任何内容; 此前这样的下载可能被写到临时文件夹之外。含有此类条目的安装包会被整体拒绝, 而不是安装其余部分。
- 更新程序: 检查或安装更新时出现的意外错误会显示在更新栏中; 程序继续运行。
- 更新程序和启动器: 如果 SHA256SUMS.txt 在发布中存在, 但无法下载或保存, 提示会给出这个原因(例如“SHA256SUMS.txt: HTTP 500”), 而不是“该版本没有 SHA256SUMS.txt”。如果这发生在下载小更新包时, 完整安装包会再试一次。
- 启动器: “无法启动 JK Studio (错误 ...)”现在显示 Windows 报告的错误号。此前这个数字是任意的。

#### 日本語

- アップデーターとスターター: リリースのファイル名とパッケージ内のファイル名を、使う前に確認するようになりました。パス、ドライブ文字、制御文字、無効な文字列を含むファイル名を示すリリースはメッセージを表示して拒否し、何もダウンロードせず、何も書き込みません。これまでは、そのようなダウンロードが一時フォルダーの外に書き込まれることがありました。そのような項目を含むパッケージは、残りをインストールせずに全体を拒否します。
- アップデーター: アップデートの確認中またはインストール中の予期しないエラーは、アップデートバーにエラーとして表示されます。プログラムは動作を続けます。
- アップデーターとスターター: SHA256SUMS.txt がリリースにあるのにダウンロードまたは保存できない場合、「このリリースには SHA256SUMS.txt がありません」ではなく、その理由 (例: 「SHA256SUMS.txt: HTTP 500」) を表示します。小さなアップデートの読み込み中に起きた場合は、完全なパッケージでもう一度試します。
- スターター: 「JK Studio を起動できませんでした (エラー ...)」に、Windows が報告したエラー番号を表示するようになりました。これまでは意味のない数値でした。

#### Español

- Actualizador e iniciador: los nombres de archivo de la versión publicada y los del paquete se comprueban antes de usarlos. Una versión que nombra un archivo con ruta, letra de unidad, caracteres de control o texto no válido se rechaza con un mensaje, y no se descarga ni se escribe nada; antes, una descarga así podía escribirse fuera de la carpeta temporal. Un paquete con una entrada así se rechaza entero en lugar de instalar el resto.
- Actualizador: un error inesperado al buscar o instalar una actualización se muestra como error en la barra de actualización; el programa sigue funcionando.
- Actualizador e iniciador: si SHA256SUMS.txt forma parte de la versión pero no se puede descargar o guardar, el mensaje indica ese motivo (por ejemplo «SHA256SUMS.txt: HTTP 500») en lugar de «La versión no tiene SHA256SUMS.txt». Si ocurre al cargar la actualización pequeña, el paquete completo lo intenta de nuevo.
- Iniciador: «No se pudo iniciar JK Studio (error ...)» muestra ahora el número de error que indicó Windows. Antes el número era arbitrario.

#### Čeština

- Aktualizace a spouštěč: názvy souborů z vydání i uvnitř balíčku se před použitím kontrolují. Vydání, které uvádí soubor s cestou, písmenem jednotky, řídicími znaky nebo neplatným textem, se odmítne s hlášením a nic se nestáhne ani nezapíše; dříve se takové stahování mohlo zapsat mimo dočasnou složku. Balíček s takovou položkou se odmítne celý, místo aby se nainstaloval zbytek.
- Aktualizace: neočekávaná chyba při hledání nebo instalaci aktualizace se zobrazí jako chyba v liště aktualizací; program běží dál.
- Aktualizace a spouštěč: je-li SHA256SUMS.txt součástí vydání, ale nelze ho stáhnout nebo uložit, hlášení uvede tento důvod (například „SHA256SUMS.txt: HTTP 500“) místo „Vydání nemá SHA256SUMS.txt“. Stane-li se to při načítání malé aktualizace, zkusí to plný balíček znovu.
- Spouštěč: „JK Studio se nepodařilo spustit (chyba ...)“ nyní ukazuje číslo chyby, které ohlásil systém Windows. Dříve bylo číslo libovolné.
