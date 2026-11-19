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
