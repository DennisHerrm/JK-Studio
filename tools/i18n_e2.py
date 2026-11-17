# -*- coding: utf-8 -*-
"""Oberflaechentexte von E2 (17.11., nach rc613): die Werkzeugleiste im Model-Tab (Bedienmodus wie Blender) breiter ziehen - Kante mit
Einrasten wie Blender 5.0 (eine Spalte Symbole, zwei Spalten, mit Namen), Streifen der versteckten Leiste, "Werkzeugnamen zeigen" -
fuer tools/gen_i18n.py und die weiteren Sprachen. Sie ersetzen EaLeisteKanteHint (ENTSCHEID3A) und BeWerkzeugnamenHint (ENTSCHEID1).

Je Zeile: Kennung, English, Deutsch, 中文, 日本語, Español, Čeština.
"""

ZEILEN = [
    ("E2KanteHint",
     "Drag to make the toolbar wider or narrower. Like Blender it snaps to one column of symbols, two columns and the width with tool names; wider, it follows the mouse. Dragged to the left edge it hides (the arrow brings it back). Double-click: back to the narrow toolbar.",
     "Ziehen macht die Werkzeugleiste breiter oder schmaler. Wie Blender rastet sie bei einer Spalte Symbole, zwei Spalten und der Breite mit Werkzeugnamen ein; breiter folgt sie der Maus. Bis an den linken Rand gezogen, verschwindet sie (der Pfeil holt sie zurück). Doppelklick: zurück zur schmalen Leiste.",
     "拖动可加宽或缩窄工具栏。与 Blender 相同, 它会吸附到一列图标、两列以及显示工具名称的宽度; 更宽时跟随鼠标。拖到左边缘时工具栏隐藏 (箭头可将其恢复)。双击: 恢复窄工具栏。",
     "ドラッグでツールバーの幅を変えます。Blender と同じく、アイコン 1 列、2 列、ツール名を表示する幅にスナップし、それより広いとマウスに従います。左端までドラッグすると隠れます (矢印で戻せます)。ダブルクリック: 細いツールバーに戻します。",
     "Arrastra para ensanchar o estrechar la barra de herramientas. Como en Blender, se ajusta a una columna de símbolos, a dos columnas y al ancho con nombres; más ancha, sigue al ratón. Arrastrada hasta el borde izquierdo se oculta (la flecha la recupera). Doble clic: vuelve a la barra estrecha.",
     "Tažením se panel nástrojů rozšíří nebo zúží. Jako v Blenderu přichytí na jeden sloupec symbolů, dva sloupce a šířku s názvy nástrojů; širší sleduje myš. Tažením k levému okraji se skryje (šipka ho vrátí). Dvojklik: zpět na úzký panel."),
    ("E2StreifenHint",
     "Click: show the toolbar (T). Drag to the right: pull it out to the width you want.",
     "Klick: Werkzeugleiste zeigen (T). Nach rechts ziehen: in der gewünschten Breite herausziehen.",
     "单击: 显示工具栏 (T)。向右拖动: 以所需宽度拉出工具栏。",
     "クリック: ツールバーを表示 (T)。右へドラッグ: 好きな幅で引き出します。",
     "Clic: mostrar la barra de herramientas (T). Arrastrar a la derecha: sacarla con el ancho deseado.",
     "Klik: zobrazit panel nástrojů (T). Tažením doprava: vytáhnout ho v požadované šířce."),
    ("E2NamenHint",
     "On: the wide toolbar with the name next to each tool. Off: back to the narrow toolbar with symbols only. The program remembers the choice; the edge of the toolbar also sets the width.",
     "An: die breite Werkzeugleiste mit dem Namen neben jedem Werkzeug. Aus: zurück zur schmalen Leiste nur mit Symbolen. Das Programm merkt sich die Wahl; auch die Kante der Leiste stellt die Breite ein.",
     "开: 宽工具栏, 每个工具旁显示名称。关: 恢复只有图标的窄工具栏。程序会记住此选择; 也可拖动工具栏边缘设置宽度。",
     "オン: 各ツールの横に名前を表示する幅の広いツールバー。オフ: アイコンだけの細いツールバーに戻します。選択は記憶されます。ツールバーの端でも幅を変えられます。",
     "Activado: la barra ancha con el nombre junto a cada herramienta. Desactivado: vuelve a la barra estrecha solo con símbolos. El programa recuerda la elección; el borde de la barra también ajusta el ancho.",
     "Zapnuto: široký panel nástrojů s názvem vedle každého nástroje. Vypnuto: zpět na úzký panel jen se symboly. Program si volbu zapamatuje; šířku nastaví i okraj panelu."),
]


def zeilen_vier():
    """(Kennung, en, de, zh, ja) fuer tools/gen_i18n.py"""
    return [z[:5] for z in ZEILEN]


def texte(sprache):
    """Kennung -> Text fuer tools/i18n_sprache_es.py und _cs.py"""
    nr = {"es": 5, "cs": 6}[sprache]
    return {z[0]: z[nr] for z in ZEILEN}
