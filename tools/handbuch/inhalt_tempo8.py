"""TEMPO8 (28.11.): der Absatz "Einen Ordner oeffnen" im Abschnitt Texturen der Seite Karten-Editor - ein Ordner des Texturbrowsers
liest die Groessen seiner Bilder im Hintergrund, der Browser zeigt "Loading Textures" mit dem Fortschritt, Befehle warten dahinter.

Jeder Text einmal in allen sechs Sprachen (en, de, zh, ja, es, cs) wie in inhalt_klein.py. Notizen: docs/intern/NOTIZEN_tempo8_2811.md.
"""
from inhalt_basis import T

ORDNER = (
    "**Opening a folder.** A double click on a folder in the tree (likewise **{{KeTexRecent}}**, **-> system/**, "
    "**{{KeTexShaderFolder}}** in the menu of a texture and a double click on a texture) reads the sizes of the folder's images in the "
    "background - the editor stays usable. Until the folder appears, the browser shows its progress at the top left, for example "
    "**{{KeTexLaden}}: textures/hoth/ 12 / 152** (images read / all, in brackets how many more folders wait); commands of the browser "
    "such as **{{KeLShowAll}}** follow in the order of your clicks. The folder then shows the same textures in the same order as in "
    "NetRadiant-Custom, which loads them behind a waiting window.",
    "**Einen Ordner öffnen.** Ein Doppelklick auf einen Ordner im Baum (ebenso **{{KeTexRecent}}**, **-> system/**, "
    "**{{KeTexShaderFolder}}** im Menü einer Textur und ein Doppelklick auf eine Textur) liest die Größen der Bilder des Ordners im "
    "Hintergrund - der Editor bleibt bedienbar. Bis der Ordner erscheint, zeigt der Browser oben links den Fortschritt, zum Beispiel "
    "**{{KeTexLaden}}: textures/hoth/ 12 / 152** (gelesene / alle Bilder, in Klammern, wie viele Ordner noch warten); Befehle des "
    "Browsers wie **{{KeLShowAll}}** kommen in der Reihenfolge der Klicks danach dran. Der Ordner zeigt dann dieselben Texturen in "
    "derselben Reihenfolge wie in NetRadiant-Custom, das sie hinter einem Wartefenster lädt.",
    "**打开文件夹。** 双击目录树中的文件夹(**{{KeTexRecent}}**、**-> system/**、纹理菜单中的 **{{KeTexShaderFolder}}** 以及双击纹理"
    "也一样)会在后台读取该文件夹中图像的尺寸——编辑器保持可用。在文件夹出现之前,浏览器左上角显示进度,例如 "
    "**{{KeTexLaden}}: textures/hoth/ 12 / 152**(已读取 / 全部图像,括号中为还在等待的文件夹数);**{{KeLShowAll}}** 等浏览器命令"
    "按点击顺序在其后执行。文件夹随后显示的纹理及其顺序与 NetRadiant-Custom 相同,后者在等待窗口后面加载它们。",
    "**フォルダーを開く。** ツリーのフォルダーをダブルクリックすると(**{{KeTexRecent}}**、**-> system/**、テクスチャのメニューの "
    "**{{KeTexShaderFolder}}**、テクスチャのダブルクリックも同様)、フォルダー内の画像のサイズをバックグラウンドで読み込みます。その間も"
    "エディターは操作できます。フォルダーが表示されるまで、ブラウザーの左上に進捗が表示されます(例: "
    "**{{KeTexLaden}}: textures/hoth/ 12 / 152**。読み込んだ画像 / 全画像、かっこ内はまだ待っているフォルダーの数)。**{{KeLShowAll}}** "
    "などのブラウザーのコマンドは、クリックした順にその後で実行されます。表示されるテクスチャとその順序は NetRadiant-Custom と同じです。"
    "NetRadiant-Custom は待機ウィンドウの裏で読み込みます。",
    "**Abrir una carpeta.** Un doble clic en una carpeta del árbol (igual que **{{KeTexRecent}}**, **-> system/**, "
    "**{{KeTexShaderFolder}}** en el menú de una textura y un doble clic en una textura) lee en segundo plano los tamaños de las imágenes "
    "de la carpeta: el editor sigue utilizable. Hasta que aparece la carpeta, el navegador muestra el progreso arriba a la izquierda, por "
    "ejemplo **{{KeTexLaden}}: textures/hoth/ 12 / 152** (imágenes leídas / todas; entre paréntesis, cuántas carpetas más esperan); las "
    "órdenes del navegador como **{{KeLShowAll}}** llegan después, en el orden de los clics. La carpeta muestra entonces las mismas "
    "texturas en el mismo orden que en NetRadiant-Custom, que las carga detrás de una ventana de espera.",
    "**Otevření složky.** Dvojklik na složku ve stromu (stejně jako **{{KeTexRecent}}**, **-> system/**, **{{KeTexShaderFolder}}** "
    "v nabídce textury a dvojklik na texturu) načte na pozadí velikosti obrázků složky - editor zůstává ovladatelný. Dokud se složka "
    "neobjeví, ukazuje prohlížeč vlevo nahoře postup, například **{{KeTexLaden}}: textures/hoth/ 12 / 152** (načtené / všechny "
    "obrázky, v závorce kolik dalších složek čeká); příkazy prohlížeče jako **{{KeLShowAll}}** přijdou na řadu potom, v pořadí "
    "kliknutí. Složka pak ukáže stejné textury ve stejném pořadí jako NetRadiant-Custom, který je načítá za čekacím oknem.",
)


def ordner_oeffnen():
    """Der Absatz fuer inhalt_karteneditor.py (Abschnitt Texturen, nach dem ersten Absatz zum Texturbrowser)."""
    return [("p", T(*ORDNER[:4]))]


ES = {ORDNER[0]: ORDNER[4]}
CS = {ORDNER[0]: ORDNER[5]}
