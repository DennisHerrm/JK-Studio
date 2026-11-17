# Notizen E2 (17.11.): Werkzeugleiste im Model-Tab (Modus Blender) breiter ziehbar, zwei Spalten und Text wie Blender - nach rc613

Auftrag: `JKStudio_Uebergabe/auftraege/auftrag_e2_werkzeugleiste.md` (Herkunft `plaene/entscheidungen_1211.md` E2: „Werkzeugleiste zwei
Spalten 80-120 Punkte wie Blender? Nach rc612“). Basis karte1 = 914b8aa62 (rc613), Zweig `p_e2`, Worktree `Y:\p_dx12`.
Werkzeuge, Läufe und Fotos: `Y:\werkzeuge\e2` (Übergabe `UEBERGABE.md`).

## Vorbild Blender 5.0 und Belege

Gelesen aus dem öffentlichen Repo `github.com/blender/blender`, Tag **v5.0.0 = a37564c4df7a9b604809e5192918400e46a0205f** (Kopien in
`Y:\werkzeuge\e2\blender_quelle\v5.0.0`; v5.0.1 = a3db93c5b2595a79f65f304114c23aeef8c2139f hat dieselben Stellen, Dateien bytegleich bis
auf `screen_ops.cc`, dort nur Bildwechsel-Code außerhalb von region_scale). Die Python-Seite aus der installierten Fassung
`C:\Program Files\Blender Foundation\Blender 5.0\5.0\scripts\startup\bl_ui\space_toolsystem_common.py` (nur gelesen).

| Was | Stelle | Inhalt |
|---|---|---|
| Formen | `space_toolsystem_common.py` `_layout_generator_detect_from_region` (Z. 638-672) | `width_scale = region.width * view2d_scale / system.ui_scale`; `> 120.0`: eine Spalte mit Text; `> 80.0`: zwei Spalten; sonst eine Spalte. `system.ui_scale` ist `U.scale_factor` (`rna_userdef.cc` Z. 5983-5985), die Breite also in Punkten |
| Zwei Spalten | `_layout_generator_multi_columns` (Z. 600-635) | `scale_x = scale_y * 1.1`; ein Trenner (None) beginnt eine neue Spalte (Gruppe); eine angefangene Zeile bekommt vor dem Trenner und am Ende ein `row.label(text="")` - aber nur, wenn `column_index != column_last` bzw. `== column_last` (bei drei Spalten füllt der Generator nicht immer, siehe ctest) |
| Eine Spalte | `_layout_generator_single_column` (Z. 586-598) | eine `column(align=True)` je Gruppe |
| **Einrasten** | **`source/blender/editors/screen/area_utils.cc` Z. 40-69 `ED_region_generic_tools_region_snap_size`** | `column = UI_TOOLBAR_COLUMN / aspect`, `margin = UI_TOOLBAR_MARGIN / aspect`, `snap_units[] = {column + margin, 2*column + margin, 2.7*column + margin}`; nur `if (size <= snap_units[2])`; der nächste (bei Gleichstand der kleinere, `test_diff < best_diff`); `test_size` ist `int`. `aspect` aus der Y-Achse der View2D |
| Setzen | `space_view3d.cc` Z. 1665/1670 | `art->prefsizex = int(UI_TOOLBAR_WIDTH)`, `art->snap_size = ED_region_generic_tools_region_snap_size` - **Blender 5.0 hat kein `view3d_tools_region_snap_size` mehr** (der Name im Auftrag stammt aus älteren Fassungen) |
| Maße | `UI_interface_c.hh` Z. 308-312, `UI_interface_icons.hh` Z. 34 | `UI_TOOLBAR_COLUMN = 1.25 * ICON_DEFAULT_HEIGHT_TOOLBAR` (32) = 40, `UI_TOOLBAR_MARGIN = 0.5 * 32` = 16, `UI_TOOLBAR_WIDTH = MARGIN + COLUMN` = 56. Rastpunkte also **56, 96, 124** Punkte |
| Ziehen | `screen_ops.cc` Z. 2903-2981 `region_scale_invoke`, Z. 3028-3088 `region_scale_modal`, Z. 3153-3170 Loslassen | `delta /= UI_SCALE_FAC` (ganzzahlig); `sizex = clamp(origval + delta, 0, maxsize)`; einrasten, wenn `abs(sizex - test) < (U.widget_unit * 2) / aspect` und `test <= maxsize`; `size_no_snap < UI_UNIT_X / aspect` versteckt die Leiste (Breite bleibt `origval`), darüber wird sie wieder gezeigt (`region_scale_validate_size` Z. 2983-3001 begrenzt auf `maxsize - UI_UNIT_Y / UI_SCALE_FAC`); eine versteckte Leiste beginnt bei 0 („Reset our saved widths if the region is hidden“); Loslassen innerhalb der Ziehschwelle zeigt eine versteckte Leiste; Esc beendet ohne Zurücksetzen |
| Einheiten | `wm_window.cc` Z. 680-697, `userdef_default.c` Z. 68 | `U.dpi = auto_dpi * ui_scale * 72/96` (int), `pixelsize = max(1, dpi/64) + ui_line_width` (Vorgabe 0), `widget_unit = round(18 * scale_factor) + 2 * pixelsize` (20 bei 1x); `DNA_screen_types.h` Z. 531: `sizex` „in unscaled pixels“ |
| Kürzen | `interface_widgets.cc` Z. 1497-1670 (`ui_text_clip_right_ex`, `UI_text_clip_middle_ex`, `ui_text_clip_middle`), Z. 2557-2565 | Knöpfe kürzen in der Mitte mit „…“; sind links weniger als 10 Bytes oder ist der Überstand kleiner als `minwidth = 2 * UI_ICON_SIZE`, am Ende; `UI_TEXT_CLIP_MARGIN = 0.25 * widget_unit` |
| | `blf_font.cc` Z. 786-890 | `width_to_strlen`: bricht ab, sobald die Summe die Breite erreicht; `width_to_rstrlen`: das erste Zeichen zählt nie |
| | `DNA_theme_types.h` Z. 17, 23 | `UI_SCALE_FAC = U.scale_factor`, `UI_ICON_SIZE = 16 * U.scale_factor` |
| Rechtsklick | `interface_context_menu.cc` (Z. 1240-1260), `screen_ops.cc` `screen_context_menu_invoke` (Z. 5540-5585) | **Blender 5.0 hat für die Werkzeugleiste keinen Eintrag „Show Tool Names“** (nur Header, Fußzeile, Navigationsleiste; kein msgid „Tool Names“ in Blenders de-.mo). Der Eintrag „Werkzeugnamen zeigen“ ist unsere Ergänzung (ENTSCHEID1, shank 12.11.) und bleibt nach Auftrag (auffindbar) |

**Umrechnung auf unsere Leiste (belegt):** Blender baut die Breite aus Spalten und einem Rand (`UI_TOOLBAR_WIDTH = MARGIN + COLUMN`,
Rastpunkte 1, 2 und 2,7 Spalten + Rand). Unsere Spalte ist der Knopf: 2,6 Zeichenhöhen (Entwurf 34 px bei 13 px Schrift; die Spalte des
Entwurfs ist 44 px, der Rest ist der Zellabstand der Tabelle - unser Rand liegt außerhalb der Leiste). Eine Leiste von n Spalten entspricht
daher `16 + 40 n` Blender-Punkten. Damit ist die schmale Leiste ab Werk (eine Spalte) genau Blenders Vorgabe 56, zwei Spalten genau 96,
die Form mit Namen beginnt bei 2,6 Spalten (120) und rastet bei 2,7 Spalten (124) ein; das Einrasten, die Schwelle 2 * widget_unit und das
Verstecken unter UI_UNIT_X rechnen in denselben Punkten (bei unserer Oberflächengröße = Blenders scale_factor: `dpiScale * uiScale`).
Eine gleichmäßige Skalierung (Blender-Punkt = feste Pixelzahl) passte nicht: sie gibt entweder die schmale Leiste des Entwurfs auf
oder macht die Knöpfe in zwei Spalten kleiner als in einer (bei Blender sind sie gleich groß). Die Einstellung `modelBlenderToolbarWidth`
behält ihre Einheit von ENTSCHEID3A (Bildpunkte des Inhalts / Oberflächengröße; 0 = schmal) - umgerechnet wird nur in
`gui/app_modelltab_leiste.cpp`; gespeicherte Breiten aus rc612/rc613 bleiben gleich breit.

Bewusste Abweichungen: größte Breite ein Drittel des Fensters (ENTSCHEID3A; Blender: freier Platz im Bereich); Doppelklick auf die Kante
gibt die schmale Leiste (ENTSCHEID3A); „Werkzeugnamen zeigen“ (ENTSCHEID1) macht die Leiste so breit, dass der längste Name des Bereichs
ganz steht (mindestens 2,7 Spalten). Zwei Spalten: zwei quadratische Knöpfe mit derselben Lücke wie untereinander (Blender: aneinander,
`align=True`) - unser Aussehen wie im Entwurf.

Blender-Eigenheiten, bewusst übernommen (nicht geraten, siehe Tabelle): Die Schwellen zum Einrasten (`2 * widget_unit`) und zum Verstecken
(`UI_UNIT_X`) sind in Blender Bildpunkte, verglichen mit der Breite in Punkten - bei großer Oberfläche wird beides größer (bei
Bildschirm 150 % × Oberfläche 150 % = scale_factor 2,25: einrasten innerhalb 90 Punkten, verstecken unter 45 Punkten; bei scale_factor
3 versteckt schon ein Zug unter 60 Punkten die Leiste). Ein Klick auf den Pfeil der versteckten Leiste bringt sie in der Vorgabebreite
zurück (region_scale_invoke setzt die Breite einer versteckten Leiste auf 0); T (Ein/Aus) behält die Breite.

## Was sich ändert

- `include/bhed/modell/werkzeugleiste.h`, `src/modell/werkzeugleiste.cpp` (neu): die Rechnung ohne Oberfläche - Form nach der Breite,
  Rastpunkte und Einrasten, widget_unit, das Ziehen wie `region_scale_modal`, die Aufteilung in Gruppen/Zeilen wie Blenders Generatoren,
  das Kürzen der Namen wie `UI_text_clip_middle_ex`.
- `gui/app_modelltab_leiste.cpp` (neu): Kante (Griff ↔, Hervorhebung, Tooltip umbrochen), das laufende Ziehen (auch während die Leiste
  versteckt ist), Herausziehen aus dem Streifen, „Werkzeugnamen zeigen“ als Umschalter breit ↔ schmal, Umrechnung Einstellung ↔ Punkte.
  Die Teile von ENTSCHEID3A B8 (`modellEnt3aLeisteBreite/Namen/Kante`) sind darin aufgegangen.
- `gui/app_modelltab_blender.cpp`: `modellBlLeistenForm()` (Form, Breite), drei Formen in `drawModellWerkzeugleiste` über
  `leiste::aufteilen` (eine Spalte unverändert), Namen gekürzt mit „…“ und Probe je Text, über der Kante kein Knopf hervorgehoben,
  Menü und Aktionssuche über `modellBlLeisteNamenSchalten()`, Streifen mit Ziehen.
- Texte `tools/i18n_e2.py` (E2KanteHint, E2StreifenHint, E2NamenHint) statt EaLeisteKanteHint (ENT3A) und BeWerkzeugnamenHint (ENT1).
- Andere Modi: wie 3ds Max gibt es keine solche Leiste (linke Spalte bleibt der Szenen-Explorer, Selbsttest ENT3A B8 „wie 3ds Max“).
  Alle Bereiche (Ansehen/Prüfen, Modellieren, UV, Weights, Painting, Animation) zeichnen dieselbe Leiste (`drawModellWerkzeugleiste`
  mit `werkzeuge()` je Bereich) - der Selbsttest prüft jede Form in jedem Bereich.

## Selbsttest (rot -> grün)

Rot-Stand: die Oberfläche von 914b8aa62 (`Y:\werkzeuge\e2\rot_machen.py` ersetzt nur `app_modelltab_blender.cpp`,
`app_modelltab_ent3a.cpp`, `app_modelltab_leiste.cpp`; dazu nur die Probe-Felder und der Test), Bau `Y:\werkzeuge\e2\rot_exe`.

| Gruppe | rot (Stand vorher) | grün |
|---|---|---|
| `e2` (D3D12, 3840x2160, Bildschirm 150 % × Oberfläche 150 %) | 25 OK, 39 FEHLER (kein Einrasten, keine zwei Spalten, Schwellen, Verstecken/Herausziehen, Streifen, Menü-Rückweg, alle Bereiche) | 64 OK, 0 FEHLER |
| `e2neustart` (Einstellungen von e2) | 2 OK, 1 FEHLER (Breite da, aber eine Spalte) | 3 OK, 0 FEHLER |
| `e2sprache` de / ja / es | - | je 21 OK, 0 FEHLER (gekürzt mit „…“: de z. B. „Region ext…“, ja „押し出し…“, es „Selecciona…“) |
| `e2hb` en, de, zh-Hans, ja, es, cs | - | je 6 OK, 0 FEHLER |
| ctest `modell_werkzeugleiste` | (neue Rechnung) | 78 OK; Aufteilung: alle 36 Fälle gleich der Ausgabe von Blenders eigenen Generatoren (`generator_pruefen.py`) |

Funde im ersten grünen Lauf (behoben, im selben Test grün):
- Über der Kante standen der Tooltip der Kante und der des Knopfs darunter („Knife“) zusammen, der Knopf war hervorgehoben
  (`IsItemHovered` sieht das Überdecken nicht; vorhanden seit ENTSCHEID3A). Jetzt gehört die Maus über der Kante nur ihr
  (`leisteKanteUeber`). Der Tooltip der Kante war eine einzige lange Zeile - jetzt umbrochen wie die der Knöpfe.
- Kein Programmfehler, Test berichtigt: „auf 30 Punkte ziehen“ versteckte die Leiste - richtig nach Blender, denn bei scale_factor 2,25
  ist UI_UNIT_X 45. Der Test zieht jetzt knapp über und unter widget_unit.

## Angepasste vorhandene Selbsttests (nichts gelöscht, keine Prüfung abgeschwächt)

- `ent3a` B8: „auf 100 Punkte gezogen - frei, ohne Namen“ galt vor dem Einrasten. Jetzt „auf 70 Punkte gezogen - rastet auf zwei
  Spalten ein, ohne Namen“ (Breite = 2 Spalten auf 1,5 Punkte genau). 160 Punkte mit Namen, Doppelklick, 3ds-Max-Modus unverändert.
  Das Handbuchbild `h_ent3a_leiste` (ent3ahb) entfällt, an seiner Stelle stehen `h_e2_*`.
- Die Probe der Kante (`leisteKante`) steht jetzt in `ModellBlender` statt in `ModellEnt3a`.

## Gegenproben (Nachbargruppen, Endstand, je 0 FEHLER)

D3D12 (Vorgabe): e2 64, ent3a 56, ap1 134, ap2 68, ap3 106, ap4 106 (Bau vor dem Umbrechen der Tooltips), ap5 121, ap6 95, ap7 89, ap8 105, ap9 98, ap10 72, ap11 70,
ap12 36, ap13s 123, ap13k 66, ap14 45, kopf 117, funktionen 63, test1411 in drei Teilen 73 / 12 / 19 OK.
D3D11 (Zeichengruppen): e2 63, ap4 105, ent3a 55, kopf 116 OK (je eine Prüfzeile weniger als unter D3D12, wie vorher).
Prüfzeilen je Lauf `Y:\p_dx12\build\laeufe_e2\letzter_e2_nb2_*.txt` (Laufordner aufgeräumt), Summe `Y:\werkzeuge\e2\nachbarn_nb2.out`.
ctest -j32 mit Wächter (`Y:\werkzeuge\e2\ctest_waechter.py`): **286/286** in 301 s, kein Hänger.

## Ab Werk bitgleich

`ap4foto` (19 Fotos: schmale Leiste in allen Bereichen beider Modi, „Werkzeugnamen zeigen“, offene Gruppe, versteckte Leiste, Tooltip,
Seitenleiste) mit der exe von 914b8aa62 und mit der neuen: **19 von 19 Bildern bitgleich** (`Y:\werkzeuge\e2\bildgleich.py`).

## Fotos (angesehen)

`Y:\p_dx12\build\laeufe_e2\e2_g2_e2\fotos`: e2_schmal, e2_kante (Griff + Tooltip), e2_zwei, e2_namen (Rastpunkt 124, „Extrude R…“),
e2_namen_160, e2_versteckt, e2_menue (Rechtsklick mit „Show Tool Names“), e2_namen_tooltip (ganzer Name), e2_zwei_<bereich> (6),
e2_skala100_*/e2_skala200_*, e2_neustart; Sprachen `e2_s1_de|ja|es\fotos\e2_sprache_modell_*`. Ausschnitte zum Ansehen in
`Y:\werkzeuge\e2\ansicht`.

## Handbuch

`tools/handbuch/inhalt_e2.py` (6 Sprachen) hinter dem Absatz „gruppen“ von inhalt_ap4 (Seite modell-blender) statt des B8-Bausteins von
ENTSCHEID3A; Bilder `h_e2_schmal`, `h_e2_zwei`, `h_e2_namen` je Sprache (1920 x 1384, Ausschnitt 1920 breit aus 2560 x 1440 bei
Oberfläche 175 %, ungeskaliert, angesehen, ohne Laufpfade). `gen_handbuch.py` neu erzeugt (Seiten, Suchindex), `--pruefen` ok.

## Changelog

## English

- Toolbar like Blender (Model tab, Blender mode): dragged at its right edge it snaps like Blender 5.0 to one column of symbols, two columns and the width with the tool names; wider, it follows the mouse. Above 80 points (Blender's measure) it shows two columns, above 120 the names - a name that does not fit is shortened with … and stands complete in the tooltip. Dragged to the left edge the toolbar hides; a click on the arrow brings it back, dragging the arrow pulls it out. "Show Tool Names" in the right-click menu and in Search all actions switches between the wide and the narrow toolbar. The width is kept for the next start; all areas use the same toolbar.

## Deutsch

- Werkzeugleiste wie Blender (Model-Tab, Modus Blender): an der rechten Kante gezogen rastet sie wie Blender 5.0 bei einer Spalte Symbole, zwei Spalten und der Breite mit den Werkzeugnamen ein; breiter folgt sie der Maus. Über 80 Punkte (Blenders Maß) zeigt sie zwei Spalten, über 120 die Namen - ein Name, der nicht passt, wird mit … gekürzt und steht ganz im Tooltip. Bis an den linken Rand gezogen verschwindet die Leiste; ein Klick auf den Pfeil holt sie zurück, Ziehen am Pfeil zieht sie heraus. „Werkzeugnamen zeigen“ im Rechtsklick-Menü und in „Alle Aktionen suchen“ wechselt zwischen der breiten und der schmalen Leiste. Die Breite bleibt für den nächsten Start; alle Bereiche nutzen dieselbe Leiste.

## 中文

- 与 Blender 相同的工具栏 (模型选项卡, Blender 模式): 拖动右边缘时, 它像 Blender 5.0 一样吸附到一列图标、两列以及显示工具名称的宽度; 更宽时跟随鼠标。超过 80 点 (Blender 的单位) 显示两列, 超过 120 点显示名称 - 放不下的名称以 … 缩短, 完整名称显示在工具提示中。拖到左边缘时工具栏隐藏; 单击箭头可恢复, 拖动箭头可拉出。右键菜单和“搜索所有操作”中的“显示工具名称”在宽工具栏和窄工具栏之间切换。宽度保留到下次启动; 所有区域使用同一个工具栏。

## 日本語

- Blender と同じツールバー (モデルタブ、Blender 風): 右端をドラッグすると Blender 5.0 と同じくアイコン 1 列、2 列、ツール名を表示する幅にスナップし、それより広いとマウスに従います。80 ポイント (Blender の単位) を超えると 2 列、120 を超えると名前を表示し、収まらない名前は … で短縮され、ツールチップに全体が表示されます。左端までドラッグするとツールバーは隠れ、矢印のクリックで戻り、矢印のドラッグで引き出せます。右クリック メニューと「すべての操作を検索」の「ツール名を表示」で広いツールバーと細いツールバーを切り替えます。幅は次回の起動まで保たれ、すべての領域が同じツールバーを使います。

## Español

- Barra de herramientas como en Blender (pestaña Model, modo Blender): al arrastrar su borde derecho se ajusta como Blender 5.0 a una columna de símbolos, a dos columnas y al ancho con los nombres de las herramientas; más ancha, sigue al ratón. Con más de 80 puntos (la medida de Blender) muestra dos columnas y con más de 120 los nombres; un nombre que no cabe se acorta con … y aparece completo en la información emergente. Arrastrada hasta el borde izquierdo se oculta; un clic en la flecha la recupera y arrastrar la flecha la saca. «Mostrar nombres de herramientas» en el menú contextual y en «Buscar todas las acciones» alterna entre la barra ancha y la estrecha. El ancho se conserva para el próximo inicio; todas las áreas usan la misma barra.

## Čeština

- Panel nástrojů jako v Blenderu (karta Model, režim Blender): tažením za pravý okraj přichytí jako Blender 5.0 na jeden sloupec symbolů, dva sloupce a šířku s názvy nástrojů; širší sleduje myš. Nad 80 bodů (míra Blenderu) ukazuje dva sloupce, nad 120 názvy - název, který se nevejde, se zkrátí pomocí … a celý je v popisku. Tažením k levému okraji se panel skryje; kliknutí na šipku ho vrátí, tažení šipky ho vytáhne. „Zobrazit názvy nástrojů“ v nabídce pravého tlačítka a v „Hledat všechny akce“ přepíná mezi širokým a úzkým panelem. Šířka zůstane do dalšího spuštění; všechny oblasti používají stejný panel.
