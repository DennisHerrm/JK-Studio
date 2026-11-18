# MODELLTAB (18.11.2026): Zeitleiste des Model-Tabs im Bedienmodus wie 3ds Max; Skin und LODs

Zweig `p_modelltab`, Basis karte1 = f2816494c. Selbsttest: `gui/selbsttest_modelltab.inc` (Lauf `mb_modelltab`,
`BHED_EDITORTEST=modellblock`, `BHED_MODELL_NUR=modelltab`; einzelne Teile mit `BHED_MT1811=zustand,ziehen,...`).

## Teil A: Zeitleiste

### Was gemeldet wurde (18.11.)
- „warum kann ich oben nicht den regler benutzen um die timeline nach links und rechts zu schieben wie in 3ds max?“
- „ich sehe auch keine frames? beim animation wenn ich einen bone auswähle. Hast du dir mal 3ds max aufgerufen und rum probiert?“
- „weil das im 3ds max modus so gar nicht funktioniert“

Zustand im Bild: Bereich Animation, `_humanoid.gla`, keine Sequenz gewählt, Knochen `lradius` gewählt. Zeitschieber „0 / 0“ und grau,
Spurleiste leer mit dem Bildzeiger auf 6380, Bildfeld 0, Palette „Frames -“.

### Wie man in den Zustand kommt, woher Bild 6380 kommt
- Nach **jedem** Laden eines Modells ist keine Sequenz gewählt (`animIndex = -1`, `gui/app.cpp` beim Laden aus dem Archiv,
  `gui/app_view3d.cpp` beim Laden von der Platte, `modellGlaLaden`). Eine Sequenz wählt erst ein Klick in die Liste; abwählen lässt sie
  sich nicht. Der Zustand ist also der Anfangszustand jedes Anwenders, kein Sonderfall.
- Die Spurleiste (`drawDopesheet`, `gui/app_modelltab_kurven.cpp`) nahm ohne Sequenz schon die ganze Datei als Bereich (`bereich()`:
  0 bis `bildZahl()`), ein Klick hinein setzte das Bild der Datei (`bildSetzen`). Der Klick bei 11,6 % der Breite ergibt in der
  Movie-Duels-`_humanoid.gla` das Bild 6380.
- Zeitschieber, Abspielknöpfe, Bildfeld und die Tasten hingen dagegen an der gewählten Sequenz (`sequenz() == nullptr`:
  `BeginDisabled`, „0 / 0“, Bildfeld 0). Die Skala bekam ohne Sequenz die Bildzahl 0 (`zeitLineal`), deshalb keine Teilstriche.
- Schlüssel zeigte die Spurleiste nur aus der Schlüssel-Schicht des Rigs. Die Bilder der `.gla` sind gebacken (je Knochen und Bild eine
  Pose) und erschienen nie. Ein gewählter Knochen zeigte deshalb nichts.

### Vorbild 3ds Max
Quellen: Autodesk-Hilfe 3ds Max 2026 (öffentlich): „Time Slider“ (GUID-A612A8B5-5F68-4B8F-9A4C-4E60A746E1CB), „Track Bar“
(GUID-A55E4702-263E-4768-9964-5866698784DA), „Time Controls“ (GUID-818205DD-D58A-495E-BD0C-DC69BDE8DAC2), „Time Configuration“
(GUID-9473CAF3-AF73-4127-A98C-58ACEF01ACAC), „Set Key Animation Mode“ (GUID-99745DB9-C1A9-47B2-8481-91975FC3A399).
Dazu 3ds Max 2027 (29.0.0.3590) ohne Fenster befragt (3dsmaxbatch, MaxScript, nichts gespeichert; Skript und Ergebnis im Werkzeugordner
`modelltab/max/fakten.ms`, `fakten.txt`).

Aus der Hilfe:
- **Aktives Zeitsegment:** ein Fenster auf die Animation, ab Werk 0 bis 100. Zeitschieber und Abspielknöpfe sind darauf begrenzt.
  Umstellen ändert keine Keys; Keys außerhalb sind nur nicht zu sehen. Negative Startzeiten sind erlaubt.
- **Zeitschieber:** zeigt das aktuelle Bild und lässt sich auf jedes Bild des Segments ziehen. Anzeige „aktuelles Bild / Bilder des
  Segments“ (z. B. 25/100). Ein Klick in die leere Bahn springt dorthin. `<` `>` gehen ein Bild, im Key Mode zum vorigen/nächsten Key.
  Rechtsklick öffnet „Create Key“ (Source Time, Destination Time, Position, Rotation, Scale); Rechtsziehen nimmt die Pose von der
  Stelle des Drückens zur Stelle des Loslassens mit. Im Set-Key-Modus behält Rechtsziehen die noch nicht gesetzte Pose.
- **Spurleiste:** Zeitlinie mit Bildnummern, zeigt die Keys der **gewählten** Objekte. Position rot, Drehung grün, Skalierung blau,
  anderes grau, gewählte Keys weiß. Klick wählt, Rahmen ziehen wählt mehrere, Ziehen verschiebt, Umschalt+Ziehen kopiert, Rechtsklick
  bricht ein Ziehen ab, Entf löscht. Rechtsklickmenü: die Keys an dieser Stelle (Key Properties), Controller Properties,
  Delete Key (eine Art oder alle an dieser Stelle), Delete Selected Keys, Filter (All Keys, All Transform Keys, Current Transform …),
  Configure (Show Frame Numbers, Show Selection Range, Show Sound Track, Snap to Frames), Go To Time.
  **Strg+Alt+Ziehen** stellt das aktive Zeitsegment um: linke Taste den Anfang, rechte das Ende, mittlere beide.
- **Zeitsteuerung:** Go To Start/End (des aktiven Segments), Previous/Next Frame (im Key Mode Key), Play/Stop, Bildfeld (eintippen
  springt), Key Mode, Time Configuration.
- **Time Configuration:** Frame Rate, Time Display, Playback (Real Time, Active Viewport Only, Loop, Speed, Direction), Animation
  (Start Time, End Time, Length, Frame Count, Current Time, Re-scale Time), Key Steps.
- **Set Key:** eine Pose ohne Set Keys geht beim Bildwechsel verloren (im Programm seit AP1 so).

Aus 3ds Max 2027 ohne Fenster:
- `animationRange` ab Werk 0f bis 100f, 30 Bilder je Sekunde.
- `sliderTime` klemmt auf das Segment: Segment 10..50, `sliderTime = 5` ergibt 10, `= 80` ergibt 50. Wird das Segment umgestellt, kommt
  der Schieber mit hinein (30, dann Segment 40..60: 40).
- Ein Segment der Länge 0 gibt es nicht („animationRange cannot be set to a zero-length interval“). -50 bis 250 geht.
- Spurleiste ab Werk: Filter `#all`, Bildnummern an, Auswahlbereich an, Ton aus. Key Mode nimmt ab Werk die Keys der Spurleiste.
- Ein Knochen ohne Animation hat 0 Keys; `trackbar.getNextKeyTime()` bleibt dann stehen.
- Auto Key an Bild 20 legt zwei Keys an (Bild 0 und Bild 20).
- **Gebackene Animation:** eine Drehung über 21 Bilder als FBX mit „Bake Animation“ ausgegeben und wieder eingelesen ergibt 21
  Positions- und 21 Drehkeys, einen je Bild (0f 1f 2f …). So sieht eine importierte, gebackene Animation in der Spurleiste aus:
  auf jedem Bild ein Key.

### Lücken: 3ds Max – JK Studio heute – Lücke
| Nr. | 3ds Max | JK Studio heute (f2816494c) | Lücke |
|---|---|---|---|
| 1 | Es gibt immer ein aktives Zeitsegment (ab Werk 0–100); Schieber, Spurleiste und Abspielen laufen darüber | Kein Segment. Alles hängt an der gewählten Sequenz; ohne Sequenz ist die Zeitsteuerung aus | Segment fehlt |
| 2 | Zeitschieber immer ziehbar, Klick in die Bahn springt, `<` `>` ein Bild, Anzeige „Bild / Bilder des Segments“ | Ohne Sequenz grau, „0 / 0“ | ohne Sequenz unbenutzbar |
| 3 | Spurleiste: Bildnummern und Teilstriche über das Segment | Ohne Sequenz leer (Bildzahl 0 an die Skala) | fehlt |
| 4 | Spurleiste zeigt die Keys der gewählten Objekte; importierte gebackene Animation: ein Key je Bild | Nur Keys der Rig-Schicht. Die gebackenen Bilder der .gla erscheinen nie; ein gewählter Knochen zeigt nichts | fehlt |
| 5 | Keys wählen, ziehen, kopieren (Umschalt), löschen | Geht für Keys der Schicht; gebackene Bilder lassen sich nicht anfassen | fehlt für gebackene |
| 6 | Schieber, Spurleiste, Bildfeld zeigen dasselbe Bild | Ohne Sequenz: Schieber 0, Bildfeld 0, Zeiger 6380, Palette „Frames -“ | Widerspruch |
| 7 | Abspielen, Go To Start/End, Bild vor/zurück, Bildfeld, Tasten: immer, über das Segment | Nur mit Sequenz | ohne Sequenz aus |
| 8 | Strg+Alt+Ziehen an der Spurleiste stellt das Segment um (links Anfang, rechts Ende, Mitte beide) | gibt es nicht | fehlt |
| 9 | Time Configuration: Start Time, End Time, Length, Frame Count, Current Time | Zeitkonfiguration ohne diese Felder | fehlt |
| 10 | Rechtsklick Spurleiste: Delete Key, Delete Selected Keys, Go To Time, Filter, Configure | Rechtsklick zeigt alle Animationswerkzeuge, diese drei nicht | fehlt |
| 11 | Rechtsklick/Rechtsziehen am Schieber: Create Key (Pose von Quellzeit auf Zielzeit) | Rechtsklick öffnet das Menü der Zeitleiste | fehlt |
| 12 | Entf löscht gewählte Keys | Nur über das Menü (wie Blender: X) | fehlt im Max-Modus |
| 13 | Ohne Animation: Segment bleibt 0–100, nichts zu sehen | Grau ohne Erklärung | Tooltip fehlt |

Bewusst nicht wie 3ds Max (Entscheidungen früherer Aufträge, bleiben):
- Ein Klick in den unteren Teil der Spurleiste (bei den Zahlen) setzt das Bild. In 3ds Max setzt nur der Schieber das Bild
  (TEST1411 G, von shank so abgenommen).
- Mausrad und mittlere Taste in der Spurleiste zoomen und schieben die Ansicht (3ds Max: nur im Mini Curve Editor).
- Skalierungs-Keys (blau) gibt es nicht: JKA speichert keine Skalierung.

### Ohne ein sichtbares 3ds Max nicht geklärt
- Die genaue Anzeige des Schiebers bei einem Segment, das nicht bei 0 beginnt. Die Hilfe sagt „aktuelles Bild / Bilder des Segments“;
  umgesetzt ist deshalb „Bild / Länge“ (Segment 100..300 an Bild 100: „100 / 200“). Am Fenster wäre das in einer Minute zu prüfen.
- Aussehen des dichten Bands bei sehr vielen Keys (ein Key je Bild über tausende Bilder), Mauszeiger über Keys (Kreuz, Doppelpfeil),
  die Auswahlbereichsleiste unter der Spurleiste („Show Selection Range“).
- Ob ein Klick in die leere Spurleiste das Bild setzt (laut Hilfe nicht; nur „Go To Time“ im Rechtsklickmenü).

### Am laufenden 3ds Max 2027 geprüft (Hauptchat, 18.11., eigene Instanz; Fotos im Werkzeugordner `hauptchat_max`, nicht im Repo)
- Schieber-Text bei einem Segment, das nicht bei 0 beginnt: Segment 50–150 an Bild 60 zeigt „60 / 100“, Segment 0–21000 an Bild 6380
  „6380 / 21000“. Also „Bild / Länge des Segments“ – so umgesetzt.
- `<` und `>` sitzen links und rechts direkt am Griff und wandern mit ihm; die Bahn geht über die ganze Breite. Umgebaut (bis dahin an
  den Enden der Bahn).
- Der Knopf des Mini Curve Editors sitzt links vor der Spurleiste, nicht vor dem Schieber. Umgebaut.
- Spurleiste: Keys als Kästchen mit dunklem Rand in einer Reihe über den Zahlen; ein Key je Bild ergibt eine lückenlose Reihe; mehr Keys
  als Bildpunkte ergeben ein durchgehend dunkles Band. So umgesetzt (Farben: oben Rot für Position, unten Grün für Drehung).
- **Noch gegen ein sichtbares Max zu prüfen:** die Zugrichtung bei Strg+Alt+Ziehen (ohne echte Maus nicht zu prüfen). Umgesetzt: das Bild
  unter der Maus folgt der Maus – linke Taste hält das Ende fest (nach rechts gezogen kommen frühere Bilder herein), rechte Taste hält
  den Anfang fest, mittlere verschiebt beide. Die Stelle ist `segmentZug` in `gui/app_modelltab_zeit.cpp`.

### Umsetzung
- **Aktives Zeitsegment** (`ModellSegment`, `modellZeitSegment()` in `gui/app_modelltab_zeit.cpp`): mit gewählter Sequenz die Sequenz
  (wie bisher), ohne Sequenz die ganze Datei. Umgestellt mit Strg+Alt+Ziehen an der Spurleiste oder in der Zeitkonfiguration (Start Time,
  End Time, Length, Frame Count, Current Time, „Reset to default“); die Umstellung gilt, bis GLA oder Sequenz wechseln. Mindestens zwei
  Bilder (wie 3ds Max: kein Segment der Länge 0). Ändert sich das Segment, kommt das Bild hinein (wie `sliderTime`).
- Zeitschieber, Abspielknöpfe, Bildfeld, Tasten (`,` `.` Pos1 Ende `/`), die Uhr des Abspielens (`modellZeitUhr`, bis dahin in
  `drawModelPanel`), die Knopfreihe wie Blender und die Palette („Frames“) rechnen alle mit dem Segment. Die Zählung bleibt: Bild 0
  (wie Blender 1) ist der Anfang der Sequenz, ohne Sequenz das Bild 0 der Datei.
- Ohne Animation (kein Skelett oder ein Bild): grau, Tooltip „No animation loaded …“.
- **Gebackene Bilder** (`modellZeitGebacken`, `gebacken*` in `gui/app_modelltab_kurven.cpp`): für die gewählten Knochen ein Schlüssel je
  Bild in der Zeile der Auswahl (Spurleiste) und in den Knochenzeilen des Dope Sheets, solange der Knochen keine eigenen Schlüssel hat
  (in der Zeile der Auswahl: solange kein gewählter Knochen welche hat - mit Schlüsseln zeigt sie wie bisher genau diese). Wählen (Klick, Rahmen) ändert das Dokument nicht. Der erste Eingriff (Ziehen, Umschalt-Ziehen, Entf, Delete Key,
  Interpolation, Tangenten, Werkzeuge der Auswahl) macht die Bilder des Knochens in der Sequenz zu Schlüsseln
  (`modell::rigBilderZuSchluesseln`, ein Schlüssel je Bild, Bindebasis; über `rigReduzieren` mit `ReduzierAuswahl::jedesBild`), im selben
  Rückgängig-Schritt wie der Eingriff. ctest: `modell_ik` („Bilder zu Schluesseln“).
- **Ohne gewählte Sequenz** (Entscheidung Hauptchat 18.11.): Liegen die Bilder des Eingriffs in genau einer Sequenz der animation.cfg,
  wählt das Programm sie selbst (`modellZeitSequenzFuerEingriff`; die Statuszeile sagt „Sequence … selected for editing.“), das Bild
  bleibt. In keiner oder in mehreren: kein Eingriff, die Statuszeile und der Tooltip sagen warum. Ein Zug, der so begann, klemmt an den
  Grenzen der Sequenz. Bei Set Key (K) und beim Ziehen an einem Griff oder Knochen (Auto Key) wählt das Programm die Sequenz ebenso,
  wenn sie eindeutig ist; ist sie es nicht, bleibt es dort wie bisher (Schlüssel in der Schicht ohne Sequenz) – diese beiden Wege sind
  nicht gesperrt worden, weil vorhandene Abläufe und Tests ohne Sequenz posieren.
- Rechtsklick in die Spurleiste (wie 3ds Max): Delete Key, Delete Selected Keys, Go To Time, darunter die Animationswerkzeuge wie bisher.
  Entf löscht die gewählten Schlüssel, wenn die Maus über der Spurleiste steht.
- **Create Key** (`createKeyFenster`, `modellKvCreateKey`): Rechtsklick auf den Zeitschieber öffnet das Fenster (Source Time,
  Destination Time, Position, Rotation); Rechtsziehen trägt Quelle und Ziel ein, die Ansicht bleibt dabei am Bild der Quelle.
- Wie Blender: ohne Sequenz sind Knopfreihe und Feld „Bild“ benutzbar; Start und Ende stellen dann das Segment ein (mit Sequenz wie
  bisher die Zeile der animation.cfg).
- Nicht umgesetzt (gemeldet): Filter- und Configure-Untermenü der Spurleiste, Key Properties, Re-scale Time, die Auswahlbereichsleiste;
  im Set-Key-Zustand nimmt Rechtsziehen eine noch nicht gesetzte Pose mit, weil die Ansicht beim Rechtsziehen stehen bleibt und Create
  Key die Pose der Quelle ans Ziel setzt.

### Rot/Grün Teil A (Lauf `mb_modelltab`, Movie-Duels-Daten: kyle, `_humanoid.gla` mit 60861 Bildern, 2635 Sequenzen)
- **Rot** (Stand vor der Umsetzung: Basis f2816494c + Selbsttest + Proben, Bau `bau_rot1`): 10 OK, 42 FEHLER. Die beiden Prüfungen, die
  zeigen, wie man in den Zustand kommt, sind auch dort grün (nach dem Laden keine Sequenz; ein Klick bei 11,6 % der Spurleiste setzt
  Bild 7055). Rot waren u. a.: Zeitschieber benutzbar, eine Wahrheit (Schieber „0 / 0“, Bildfeld 0, Zeiger 7055), Teilstriche und
  Bildnummern, gebackene Bilder, Abspielknöpfe, Palette „-“, Ziehen/Klick/`<` `>`/Bildfeld/Tasten/Abspielen ohne Sequenz.
- **Grün** (Bau `bau_gruen4`): 59 OK, 0 FEHLER. Der Selbsttest wurde nach dem Rot-Lauf an zwei Stellen berichtigt, nicht abgeschwächt:
  Zugrichtung bei Strg+Alt+Ziehen (das Bild unter der Maus folgt der Maus), Create Key vergleicht die Lage des Knochens zu seinem
  Elternknochen (wie 3ds Max die Werte der Spur kopiert), Rückgängig wird an der Schrittzahl geprüft. Dazugekommen: `selbstwahl`,
  `vergleich`, „`<` und `>` am Griff“.

| Punkt | Rot | Grün |
|---|---|---|
| Zustand ohne Sequenz: Schieber benutzbar, eine Wahrheit, Segment = ganze Datei, Teilstriche, gebackene Bilder, Palette | rot | grün |
| Ziehen, Klick in die Bahn, `<` `>`, Bildfeld, Tasten `,` `.` Pos1 Ende, Abspielen ohne Sequenz | rot | grün |
| Mit Sequenz: Segment = Sequenz, ein Key je Bild, Wählen ändert nichts, erster Eingriff macht Keys, Umschalt kopiert, Delete Key, Rückgängig | rot | grün |
| Segment umstellen (Strg+Alt+Ziehen links/rechts/Mitte, Zeitkonfiguration, Vorgabe, ohne Sequenz 100..300) | rot | grün |
| Go To Time, Create Key | rot | grün |
| Selbstwahl der Sequenz, Klemmen an der Grenze, Bild in mehreren Sequenzen | (im Rot-Lauf noch nicht enthalten) | grün |
| Wie Blender ohne Sequenz | rot | grün |
| Ohne Animation grau mit Tooltip | rot (kein Tooltip) | grün |

### Gegenprobe Teil A (Direct3D 12, je Lauf ein jkstudio über `platz.py jk`)
30 Läufe: mb_ap1, mb_test1411, mb_ap10, mb_ap14, mb_tasten, mb_funktionen, mb_blender, mb_rig, mb_mb3, mb_mb5, mb_mb6, mb_ph, mb_ent2,
mb_ent3a, mb_ent3b, mb_klein, mb_klein2, mb_fix612, mb_fix612b, mb_fix612c, mb_ap4, mb_ap5, mb_ap3, mb_ap11, mb_ap2, mb_rt, mb_ai,
mb_mbv, mb_pfix, mb_modelltab.
- Erster Durchgang: 27 grün, 3 rot.
  - mb_mb5 (Rahmen über der Zusammenfassung) und mb_ap1 (Key-Modus, Klick auf einen Schlüssel): echte Rückschritte – ein Knochen mit
    eigenen Schlüsseln zeigte zusätzlich seine gebackenen Bilder, Rahmen und Key-Modus nahmen sie mit. Behoben: gebackene Bilder nur,
    solange der Knochen keine eigenen Schlüssel hat (in der Zeile der Auswahl: solange kein gewählter Knochen welche hat).
  - mb_ai: „tests/animimport nicht gefunden (vom Laufordner aufwärts)“ – der Laufordner lag außerhalb des Quellbaums; kein Fehler des
    Programms. Wiederholt mit dem Laufordner unter `build/`.

### Changelog (nur Notiz, sechs Sprachen)
- en: Model tab, timeline like 3ds Max: the time slider, the play buttons and the frame field work right after loading a model, without
  choosing a sequence first - the active time segment is then the whole file. For the selected bones the track bar shows the baked frames
  of the .gla as keys, one per frame; the first edit turns them into keys. New: Ctrl+Alt+drag on the track bar and Start/End/Length in
  the time configuration change the active time segment, Delete Key and Go To Time in the right-click menu, Create Key with a right-click
  on the time slider; < and > sit at the slider handle.
- de: Model-Tab, Zeitleiste wie 3ds Max: Zeitschieber, Abspielknöpfe und Bildfeld funktionieren gleich nach dem Laden eines Modells, ohne
  erst eine Sequenz zu wählen – das aktive Zeitsegment ist dann die ganze Datei. Für die gewählten Knochen zeigt die Spurleiste die
  gebackenen Bilder der .gla als Schlüssel, einen je Bild; der erste Eingriff macht daraus Schlüssel. Neu: Strg+Alt+Ziehen an der
  Spurleiste und Start/Ende/Länge in der Zeitkonfiguration stellen das aktive Zeitsegment um, Delete Key und Go To Time im
  Rechtsklickmenü, Create Key per Rechtsklick auf den Zeitschieber; < und > sitzen am Griff des Schiebers.
- zh: 模型选项卡, 时间轴与 3ds Max 相同: 加载模型后无需先选择序列, 时间滑块、播放按钮和帧字段即可使用 - 此时活动时间段为整个文件。
  对于所选骨骼, 轨迹栏把 .gla 的烘焙帧显示为关键帧 (每帧一个); 第一次编辑会把它们变为关键帧。新增: 在轨迹栏上按住 Ctrl+Alt 拖动以及
  时间配置中的开始/结束/长度可更改活动时间段, 右键菜单中的 Delete Key 和 Go To Time, 右键单击时间滑块的 Create Key; < 和 > 位于滑块两侧。
- ja: モデルタブのタイムライン (3ds Max 風): モデルを読み込んだ直後、シーケンスを選ばなくてもタイムスライダー、再生ボタン、フレーム欄が使えます
  (アクティブ タイム セグメントはファイル全体)。選択したボーンについて、トラックバーは .gla のベイク済みフレームを 1 フレームに 1 つのキーとして
  表示し、最初の編集でキーになります。新機能: トラックバーでの Ctrl+Alt+ドラッグと時間設定の開始/終了/長さでアクティブ タイム セグメントを変更、
  右クリック メニューの Delete Key と Go To Time、タイムスライダーの右クリックで Create Key。< と > はスライダーのつまみの両脇にあります。
- es: Pestaña Model, línea de tiempo como 3ds Max: el control de tiempo, los botones de reproducción y el campo de fotograma funcionan
  nada más cargar un modelo, sin elegir antes una secuencia; el segmento de tiempo activo es entonces el archivo completo. Para los huesos
  seleccionados la barra de pistas muestra los fotogramas horneados del .gla como claves, una por fotograma; la primera edición los
  convierte en claves. Nuevo: Ctrl+Alt+arrastrar en la barra de pistas e Inicio/Fin/Duración en la configuración de tiempo cambian el
  segmento activo, Delete Key y Go To Time en el menú del clic derecho, Create Key con clic derecho en el control de tiempo; < y > están
  junto al tirador.
- cs: Karta Model, časová osa jako 3ds Max: časový posuvník, tlačítka přehrávání a pole snímku fungují hned po načtení modelu, bez
  výběru sekvence - aktivní časový úsek je pak celý soubor. Pro vybrané kosti ukazuje lišta stop zapečené snímky souboru .gla jako klíče,
  jeden na snímek; první úprava z nich udělá klíče. Nově: Ctrl+Alt+tažení na liště stop a Začátek/Konec/Délka v nastavení času mění
  aktivní časový úsek, Delete Key a Go To Time v nabídce pravého tlačítka, Create Key pravým klepnutím na časový posuvník; < a > jsou
  přímo u úchytu posuvníku.

### Abschluss Teil A
- Zweiter Durchgang der drei roten Läufe: mb_mb5 166 OK, mb_ap1 134 OK, mb_ai 33 OK, mb_modelltab 59 OK – alle grün.
  mb_mb5 meldet „mit Pausen nach Bildern ROT“ (die Runde wiederholt dann nach der Wanduhr, das zählt): das ist auch mit dem Stand vor
  der Umsetzung so (Vergleichslauf mit dem Rot-Stand: 160 OK, 6 FEHLER nach Bildern, 166 OK nach der Wanduhr) – kein Rückschritt.
- Direct3D 11 (`BHED_D3D12=0`): mb_modelltab 58 OK, mb_ap1 133 OK, mb_test1411 100 OK, alle grün (je eine Prüfung weniger als unter
  Direct3D 12, in allen drei Läufen gleich).
- Lints (alle `tools/lint_*.py`): wie die Basis (Zeile für Zeile gleich mit dem Basislauf von NEBEL3; rot schon vorher: efxflags,
  fremdprogramm, portability 96, pruefcodes 11).
- ctest `-j8` (alle Ziele gebaut, 288 Tests): 286 bestanden, 2 rot, beide geklärt und danach grün:
  - `hilfe_orte`: `src/hilfe_orte.inc` war veraltet – mit `tools/gen_hilfe_orte.py` neu erzeugt.
  - `karte_grenzen`: der Bauordner dieses Worktrees zeigte noch auf die alte Movie-Duels-Quelle (`BEHAVED_MD_QUELLEN` = mdgit statt
    Update 9); auf `Y:/werkzeuge/sp_654alt/md9` gestellt wie bei den anderen Agenten. Kein Fehler dieses Zweigs.
  - Wiederholt: `hilfe_orte`, `karte_grenzen`, `modell_ik` (mit den neuen Prüfungen zu `rigBilderZuSchluesseln`) bestanden.
- Betroffene Handbuchbilder (nicht neu aufgenommen): alle Bilder, die den Model-Tab im Bedienmodus wie 3ds Max mit der Zeitleiste zeigen –
  in der Zeile des Zeitschiebers sitzen `<` `>` jetzt am Griff, der Knopf des Mini Curve Editors steht links vor der Spurleiste, die
  Bahn geht über die ganze Breite; ohne gewählte Sequenz zeigt der Schieber „Bild / letztes Bild“ statt „0 / 0“ und die Spurleiste
  Teilstriche. Namentlich die Bilder der Seite „Model-Tab: die Zeitleiste“ (`h_ap1_max`, `h_ap1_pruefen`; Bildlauf `BHED_HB_NUR=ap1`)
  und die Bilder aus TEST1411 G. Wie Blender ändert sich nur etwas, wenn ein Knochen ohne eigene Schlüssel gewählt ist (Band bzw. Rauten).
