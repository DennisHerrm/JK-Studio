"""E2 (17.11., nach rc613): die Werkzeugleiste im Bedienmodus wie Blender breiter ziehen - Handbuch des Model-Tabs.

Baustein hinter einem Absatz einer anderen Quelle (Register von AP14, tools/handbuch/inhalt_modell.py, eine Zeile in QUELLEN):
    Hinter("inhalt_e2", "bloecke_leiste", "modell-blender", "inhalt_ap4", "gruppen"),   # Leiste breiter ziehen, drei Formen
Er ersetzt den Baustein "leiste" von ENTSCHEID3A (B8, "bis 120 Punkte nur Symbole") und dessen Bild h_ent3a_leiste.
Die Oberflaechentexte ({{...}}) kommen aus tools/i18n_ent1.py, tools/i18n_mb*.py und tools/i18n_e2.py. Jeder Text in sechs Sprachen
(en, de, zh, ja, es, cs). Bilder: handbuch/bilder/<sprache>/h_e2_schmal.webp, h_e2_zwei.webp, h_e2_namen.webp (Selbsttest
BHED_EDITORTEST=modellblock, BHED_MODELL_NUR=e2hb, je Sprache; Y:\\werkzeuge\\e2\\hb.sh).
"""

_BEREICHE = "{{MbBereichAnsehen}}, {{MbBereichModellieren}}, {{MbBereichUv}}, {{MbBereichWeights}}, {{MbBereichPainting}}, {{MbBereichAnimation}}"

X = {
    "leiste": (
        "**Wider toolbar:** like in Blender the toolbar can be dragged wider or narrower at its right edge; there the pointer becomes a "
        "double arrow. Like Blender it snaps to three widths - one column of symbols (the narrow toolbar, the default), two columns of "
        "symbols and the width with the tool names next to the symbols; wider than that it follows the mouse. Up to 80 points (Blender's "
        "measure: one column is 40 points) the toolbar has one column, above 80 two, above 120 it shows the names; a name that does not "
        "fit is shortened with … and stands complete in the tooltip. Dragged almost to the left edge the toolbar hides; a click on the "
        "arrow brings it back in the narrow width, dragging from the arrow pulls it out to the width you want. **{{BeWerkzeugnamen}}** in "
        "the right-click menu of the toolbar (and in Search all actions) switches between the wide toolbar with names and the narrow "
        "one; a double-click on the edge also brings back the narrow toolbar. The width stays for the next start. All areas (" + _BEREICHE +
        ") use the same toolbar.",
        "**Breitere Werkzeugleiste:** Wie in Blender lässt sich die Werkzeugleiste an ihrer rechten Kante breiter oder schmaler ziehen; "
        "der Mauszeiger wird dort zum Doppelpfeil. Wie Blender rastet sie bei drei Breiten ein - eine Spalte Symbole (die schmale Leiste, "
        "ab Werk), zwei Spalten Symbole und die Breite mit den Werkzeugnamen neben den Symbolen; breiter folgt sie der Maus. Bis 80 Punkte "
        "(Blenders Maß: eine Spalte sind 40 Punkte) hat die Leiste eine Spalte, über 80 zwei, über 120 zeigt sie die Namen; ein Name, der "
        "nicht passt, wird mit … gekürzt und steht ganz im Tooltip. Fast bis an den linken Rand gezogen, verschwindet die Leiste; ein "
        "Klick auf den Pfeil holt sie in der schmalen Breite zurück, Ziehen am Pfeil zieht sie in der gewünschten Breite heraus. "
        "**{{BeWerkzeugnamen}}** im Rechtsklick-Menü der Leiste (und in „Alle Aktionen suchen“) wechselt zwischen der breiten Leiste mit "
        "Namen und der schmalen; auch ein Doppelklick auf die Kante bringt die schmale Leiste zurück. Die Breite bleibt für den nächsten "
        "Start. Alle Bereiche (" + _BEREICHE + ") nutzen dieselbe Leiste.",
        "**更宽的工具栏:** 与 Blender 一样, 可以在工具栏右边缘拖动使其变宽或变窄; 鼠标指针在那里变为双向箭头。它像 Blender 一样吸附到三种宽度 - "
        "一列图标 (窄工具栏, 默认)、两列图标以及在图标旁显示工具名称的宽度; 更宽时跟随鼠标。宽度不超过 80 点 (Blender 的单位: 一列为 40 点) "
        "时工具栏为一列, 超过 80 点为两列, 超过 120 点显示名称; 放不下的名称以 … 缩短, 完整名称显示在工具提示中。拖到接近左边缘时工具栏隐藏; "
        "单击箭头以窄宽度恢复, 从箭头拖动可按所需宽度拉出。工具栏右键菜单 (以及“搜索所有操作”) 中的 **{{BeWerkzeugnamen}}** 在带名称的宽工具栏"
        "和窄工具栏之间切换; 双击边缘也会恢复窄工具栏。宽度会保留到下次启动。所有区域 (" + _BEREICHE + ") 使用同一个工具栏。",
        "**ツールバーを広げる:** Blender と同じく、ツールバーは右端をドラッグして広げたり狭めたりできます。そこでマウス ポインターは両方向の"
        "矢印になります。Blender と同じく 3 つの幅にスナップします - アイコン 1 列 (細いツールバー、既定)、アイコン 2 列、アイコンの横にツール名を"
        "表示する幅。それより広いとマウスに従います。80 ポイントまで (Blender の単位: 1 列は 40 ポイント) は 1 列、80 を超えると 2 列、120 を超える"
        "と名前を表示します。収まらない名前は … で短縮され、ツールチップに全体が表示されます。左端近くまでドラッグするとツールバーは隠れます。"
        "矢印をクリックすると細い幅で戻り、矢印からドラッグすると好きな幅で引き出せます。ツールバーの右クリック メニュー (と「すべての操作を検索」) "
        "の **{{BeWerkzeugnamen}}** で、名前付きの広いツールバーと細いツールバーを切り替えます。端のダブルクリックでも細いツールバーに戻ります。"
        "幅は次回の起動まで保たれます。すべての領域 (" + _BEREICHE + ") が同じツールバーを使います。",
        "**Barra de herramientas más ancha:** como en Blender, la barra de herramientas se puede ensanchar o estrechar arrastrando su "
        "borde derecho; allí el puntero se convierte en una doble flecha. Como Blender, se ajusta a tres anchos: una columna de símbolos "
        "(la barra estrecha, por defecto), dos columnas de símbolos y el ancho con los nombres de las herramientas junto a los símbolos; "
        "más ancha, sigue al ratón. Hasta 80 puntos (la medida de Blender: una columna son 40 puntos) la barra tiene una columna, con más "
        "de 80 dos y con más de 120 muestra los nombres; un nombre que no cabe se acorta con … y aparece completo en la información "
        "emergente. Arrastrada casi hasta el borde izquierdo, la barra se oculta; un clic en la flecha la recupera con el ancho estrecho, "
        "arrastrar desde la flecha la saca con el ancho deseado. **{{BeWerkzeugnamen}}** en el menú contextual de la barra (y en «Buscar "
        "todas las acciones») alterna entre la barra ancha con nombres y la estrecha; un doble clic en el borde también recupera la barra "
        "estrecha. El ancho se conserva para el próximo inicio. Todas las áreas (" + _BEREICHE + ") usan la misma barra.",
        "**Širší panel nástrojů:** jako v Blenderu lze panel nástrojů rozšířit nebo zúžit tažením za pravý okraj; ukazatel myši se tam "
        "změní na dvojitou šipku. Jako Blender přichytí na tři šířky - jeden sloupec symbolů (úzký panel, výchozí), dva sloupce symbolů a "
        "šířku s názvy nástrojů vedle symbolů; širší sleduje myš. Do 80 bodů (míra Blenderu: jeden sloupec je 40 bodů) má panel jeden "
        "sloupec, nad 80 dva, nad 120 ukazuje názvy; název, který se nevejde, se zkrátí pomocí … a celý je v popisku. Tažením téměř k "
        "levému okraji se panel skryje; kliknutí na šipku ho vrátí v úzké šířce, tažením ze šipky ho vytáhnete v požadované šířce. "
        "**{{BeWerkzeugnamen}}** v nabídce pravého tlačítka panelu (a v „Hledat všechny akce“) přepíná mezi širokým panelem s názvy a "
        "úzkým; úzký panel vrátí i dvojklik na okraj. Šířka zůstane do dalšího spuštění. Všechny oblasti (" + _BEREICHE + ") používají "
        "stejný panel."),
    "bild_schmal": (
        "Blender mode, Modeling: the narrow toolbar - one column of symbols (the default)",
        "Blender-Modus, Modellieren: die schmale Werkzeugleiste - eine Spalte Symbole (ab Werk)",
        "Blender 模式, 建模: 窄工具栏 - 一列图标 (默认)",
        "Blender 風、モデリング: 細いツールバー - アイコン 1 列 (既定)",
        "Modo Blender, Modelado: la barra estrecha, una columna de símbolos (por defecto)",
        "Režim Blender, Modelování: úzký panel nástrojů - jeden sloupec symbolů (výchozí)"),
    "bild_zwei": (
        "Blender mode, Modeling: the toolbar dragged to two columns of symbols",
        "Blender-Modus, Modellieren: die Werkzeugleiste auf zwei Spalten Symbole gezogen",
        "Blender 模式, 建模: 拖成两列图标的工具栏",
        "Blender 風、モデリング: アイコン 2 列に広げたツールバー",
        "Modo Blender, Modelado: la barra ensanchada a dos columnas de símbolos",
        "Režim Blender, Modelování: panel nástrojů roztažený na dva sloupce symbolů"),
    "bild_namen": (
        "Blender mode, Modeling: the toolbar with the tool names (Show Tool Names)",
        "Blender-Modus, Modellieren: die Werkzeugleiste mit den Werkzeugnamen (Werkzeugnamen zeigen)",
        "Blender 模式, 建模: 显示工具名称的工具栏 (显示工具名称)",
        "Blender 風、モデリング: ツール名を表示したツールバー (ツール名を表示)",
        "Modo Blender, Modelado: la barra con los nombres de las herramientas (Mostrar nombres de herramientas)",
        "Režim Blender, Modelování: panel nástrojů s názvy nástrojů (Zobrazit názvy nástrojů)"),
}

ES = {X[k][0]: X[k][4] for k in X}
CS = {X[k][0]: X[k][5] for k in X}


def _t(schluessel):
    from inhalt_basis import T
    t = X[schluessel]
    return T(t[0], t[1], t[2], t[3])


def bloecke_leiste():
    """Hinter den Absatz "gruppen" von inhalt_ap4 (Seite modell-blender): Ziehen, drei Formen, Einrasten, Werkzeugnamen zeigen."""
    return [("p", _t("leiste")), ("img", "h_e2_schmal", _t("bild_schmal"), "breit"), ("img", "h_e2_zwei", _t("bild_zwei"), "breit"),
            ("img", "h_e2_namen", _t("bild_namen"), "breit")]
