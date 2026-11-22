# -*- coding: utf-8 -*-
"""Oberflaechentexte von OBJBRUSH (19.11.2026: "Import geometry as brushes" an einer ganzen Karte geprueft).

Das Fenster "Geometry to brushes": die Bilder der Datei als Texturen, der erkannte Umlauf, alle Teile auf einmal waehlen,
die Summe; OBJBRUSH2 (21.11.2026): "Fill volumes". Begriffe wie die vorhandenen Texte des Fensters (KeGi*: Brushes,
Model + clip, Shader prefix).
Je Zeile: Kennung, English, Deutsch, 中文, 日本語, Español, Čeština.
"""

ZEILEN = [
    ("KeObBilder",
     "Textures from the file: %d - Insert stores them as %s",
     "Texturen aus der Datei: %d - Einfügen legt sie ab als %s",
     "文件中的纹理: %d - 插入时保存为 %s",
     "ファイルのテクスチャ: %d - 挿入時に %s として保存します",
     "Texturas del archivo: %d - Insertar las guarda como %s",
     "Textury ze souboru: %d - Vložit je uloží jako %s"),
    ("KeObBilderTip",
     "The images the file names (.mtl of an .obj, embedded in .glb/.fbx) are copied into the import folder of the program under their shader "
     "name - the editor, q3map2 and the map package find them there. An image with cut-outs (alpha) that a face really uses gets a shader "
     "with alphaFunc. Nothing is written into a game folder.",
     "Die Bilder, die die Datei nennt (.mtl einer .obj, eingebettet in .glb/.fbx), werden unter ihrem Shadernamen in den Import-Ordner des "
     "Programms kopiert - dort finden sie Editor, q3map2 und das Kartenpaket. Ein Bild mit Ausschnitten (Alpha), die eine Fläche wirklich "
     "nutzt, bekommt einen Shader mit alphaFunc. In einen Spielordner wird nichts geschrieben.",
     "文件引用的图像 (.obj 的 .mtl、嵌入 .glb/.fbx 的图像) 会以其着色器名称复制到程序的导入文件夹 - 编辑器、q3map2 和地图包都能在那里找到。"
     "带镂空 (Alpha) 且确实被某个面用到的图像会得到带 alphaFunc 的着色器。不会向游戏文件夹写入任何内容。",
     "ファイルが指定する画像 (.obj の .mtl、.glb/.fbx に埋め込まれた画像) は、シェーダー名でプログラムのインポートフォルダーにコピーされます - "
     "エディター、q3map2、マップパッケージはそこから見つけます。切り抜き (アルファ) があり、面が実際に使っている画像には alphaFunc 付きの"
     "シェーダーが作られます。ゲームフォルダーには何も書き込みません。",
     "Las imágenes que nombra el archivo (.mtl de un .obj, incrustadas en .glb/.fbx) se copian a la carpeta de importación del programa con "
     "su nombre de shader; allí las encuentran el editor, q3map2 y el paquete del mapa. Una imagen con recortes (alfa) que una cara usa de "
     "verdad recibe un shader con alphaFunc. No se escribe nada en una carpeta de juego.",
     "Obrázky, které soubor uvádí (.mtl u .obj, vložené v .glb/.fbx), se zkopírují do importní složky programu pod názvem svého shaderu - "
     "tam je najde editor, q3map2 i balíček mapy. Obrázek s výřezy (alfa), které některá plocha opravdu používá, dostane shader s alphaFunc. "
     "Do složky hry se nic nezapisuje."),
    ("KeObBilderFehlen",
     "Images named by the file but not found: %d (those parts use shader prefix + material name)",
     "Von der Datei genannte, aber nicht gefundene Bilder: %d (diese Teile nehmen Shader-Vorsatz + Materialname)",
     "文件引用但未找到的图像: %d (这些部件使用着色器前缀 + 材质名称)",
     "ファイルが指定しているが見つからない画像: %d (その部品はシェーダーの接頭辞 + マテリアル名を使います)",
     "Imágenes nombradas por el archivo pero no encontradas: %d (esas partes usan prefijo de shader + nombre del material)",
     "Obrázky uvedené v souboru, ale nenalezené: %d (tyto části použijí předponu shaderu + název materiálu)"),
    ("KeObUmlauf",
     "Winding flipped automatically: the floors pointed down (typical for geometry ripped from a game).",
     "Umlauf automatisch umgedreht: die Böden zeigten nach unten (typisch für Geometrie, die aus einem Spiel geholt wurde).",
     "已自动翻转环绕方向: 地面原本朝下 (从游戏中提取的几何体常见)。",
     "巻き方向を自動で反転しました: 床が下を向いていました (ゲームから抜き出したジオメトリによくあります)。",
     "Sentido invertido automáticamente: los suelos miraban hacia abajo (típico de geometría extraída de un juego).",
     "Směr vinutí byl automaticky obrácen: podlahy mířily dolů (typické pro geometrii vytaženou ze hry)."),
    ("KeObAlle", "All parts as", "Alle Teile als", "所有部件作为", "すべての部品を", "Todas las partes como", "Všechny části jako"),
    ("KeObAlleTip",
     "Sets the choice of every row at once - a whole map has dozens of parts.",
     "Setzt die Wahl aller Zeilen auf einmal - eine ganze Karte hat Dutzende Teile.",
     "一次设置所有行的选择 - 整张地图有几十个部件。",
     "すべての行の選択を一度に設定します - マップ全体には数十の部品があります。",
     "Fija la elección de todas las filas a la vez: un mapa entero tiene decenas de partes.",
     "Nastaví volbu všech řádků najednou - celá mapa má desítky částí."),
    ("KeObSumme",
     "Result: %d brushes, %d parts as model + clip",
     "Ergebnis: %d Brushes, %d Teile als Modell + Clip",
     "结果: %d 个画刷, %d 个部件作为模型 + 碰撞",
     "結果: ブラシ %d 個、モデル + クリップの部品 %d 個",
     "Resultado: %d brushes, %d partes como modelo + colisión",
     "Výsledek: %d brushů, %d částí jako model + clip"),
    ("KeObSkalaTip",
     "Units of the map per unit of the file. A whole level from another game is usually far too small at 1: the player is 64 units tall, "
     "a door about 100 - compare with the test figure in the preview.",
     "Karteneinheiten je Einheit der Datei. Ein ganzes Level aus einem anderen Spiel ist mit 1 meist viel zu klein: die Spielfigur ist 64 "
     "Einheiten hoch, eine Tür rund 100 - mit der Testfigur in der Vorschau vergleichen.",
     "文件每个单位对应的地图单位。来自其他游戏的整个关卡用 1 通常太小: 玩家高 64 单位, 门约 100 - 请与预览中的测试人物比较。",
     "ファイルの 1 単位あたりのマップ単位です。他のゲームのレベル全体は 1 のままだと小さすぎることが多いです: プレイヤーの高さは 64 単位、"
     "ドアは約 100 - プレビューのテスト人物と比べてください。",
     "Unidades del mapa por unidad del archivo. Un nivel entero de otro juego suele quedar demasiado pequeño con 1: el jugador mide 64 "
     "unidades de alto y una puerta unas 100; compare con la figura de prueba de la vista previa.",
     "Jednotky mapy na jednotku souboru. Celá úroveň z jiné hry je s hodnotou 1 obvykle příliš malá: hráč je vysoký 64 jednotek, dveře "
     "asi 100 - porovnejte s testovací figurou v náhledu."),
    ("KeObLaengste", "Longest side", "Längste Seite", "最长边", "最長辺", "Lado más largo", "Nejdelší strana"),
    ("KeObLaengsteTip",
     "Type the length the longest side should have in map units and press Enter - the scale follows. For a whole level: a street tile "
     "of the level should end up around 64 to 128 units wide.",
     "Die Länge eintippen, die die längste Seite in Karteneinheiten haben soll, und Enter drücken - der Maßstab folgt. Für ein ganzes "
     "Level: eine Straßenkachel des Levels sollte am Ende etwa 64 bis 128 Einheiten breit sein.",
     "输入最长边应有的地图单位长度并按 Enter - 缩放随之改变。对于整个关卡: 关卡中的一块街道地砖最终应约 64 到 128 单位宽。",
     "最長辺をマップ単位でどの長さにするかを入力して Enter を押します - スケールがそれに合わせて変わります。レベル全体の場合: "
     "通りのタイル 1 枚が最終的に 64 から 128 単位ほどの幅になるのが目安です。",
     "Escriba la longitud que debe tener el lado más largo en unidades del mapa y pulse Intro: la escala se ajusta. Para un nivel entero: "
     "una baldosa de la calle debería quedar entre 64 y 128 unidades de ancho.",
     "Zadejte délku, kterou má mít nejdelší strana v jednotkách mapy, a stiskněte Enter - měřítko se přizpůsobí. U celé úrovně: jedna "
     "dlaždice ulice by nakonec měla být široká asi 64 až 128 jednotek."),
    ("KeObVorschauOben",
     "Top view (X to the right, Y up): the model is flat like a map. The bar shows a length in map units, the small orange square is "
     "the test figure (32 x 32).",
     "Draufsicht (X nach rechts, Y nach oben): das Modell ist flach wie eine Karte. Der Balken zeigt eine Länge in Karteneinheiten, "
     "das kleine orange Quadrat ist die Testfigur (32 x 32).",
     "俯视图 (X 向右, Y 向上): 模型像地图一样扁平。横条表示以地图单位计的长度, 橙色小方块是测试人物 (32 x 32)。",
     "上面図 (X が右、Y が上): モデルはマップのように平らです。バーはマップ単位での長さ、小さなオレンジ色の四角はテスト人物 (32 x 32) です。",
     "Vista superior (X a la derecha, Y arriba): el modelo es plano como un mapa. La barra muestra una longitud en unidades del mapa; "
     "el pequeño cuadrado naranja es la figura de prueba (32 x 32).",
     "Pohled shora (X doprava, Y nahoru): model je plochý jako mapa. Pruh ukazuje délku v jednotkách mapy, malý oranžový čtverec je "
     "testovací figura (32 x 32)."),
    # OBJBRUSH2 (21.11.2026): Volumen statt einer Platte je Flaeche
    ("KeOb2Volumen",
     "Fill volumes",
     "Volumen füllen",
     "填充体积",
     "体積を埋める",
     "Rellenar volúmenes",
     "Vyplnit objemy"),
    ("KeOb2VolumenTip",
     "Each part becomes as few brushes as possible that fill the space its surface encloses - also models without a bottom or with "
     "gaps. Faces inside (hidden behind other faces) get no brush. Only surfaces that enclose nothing (a single wall, a fence, a leaf) "
     "become a slab behind the face. Off: as before, every flat face of an open part becomes its own slab (many brushes).",
     "Jeder Teil wird zu möglichst wenigen Brushes, die den Raum füllen, den seine Oberfläche umschließt - auch Modelle ohne Boden oder "
     "mit Lücken. Flächen im Inneren (hinter anderen verborgen) bekommen keinen Brush. Nur Flächen, die nichts umschließen (eine einzelne "
     "Wand, ein Zaun, ein Blatt), werden eine Platte hinter der Fläche. Aus: wie bisher wird jede ebene Fläche eines offenen Teils eine "
     "eigene Platte (viele Brushes).",
     "每个部件变成尽可能少的画刷, 填满其表面所包围的空间 - 没有底面或有缝隙的模型也一样。内部的面 (被其他面遮住) 不生成画刷。只有不包围"
     "任何空间的面 (单面墙、栅栏、叶片) 才在面后生成一块板。关闭: 与以前一样, 开放部件的每个平面都生成自己的板 (画刷很多)。",
     "各部品を、その表面が囲む空間を埋めるできるだけ少ないブラシにします - 底面のないモデルや隙間のあるモデルも同様です。内側の面 "
     "(他の面に隠れた面) にはブラシを作りません。何も囲まない面 (一枚の壁、柵、葉) だけが面の裏に板になります。オフ: 従来どおり、開いた"
     "部品の平らな面ごとに板を作ります (ブラシが多くなります)。",
     "Cada parte se convierte en el menor número posible de brushes que llenan el espacio que encierra su superficie, también modelos "
     "sin base o con huecos. Las caras interiores (ocultas tras otras caras) no reciben brush. Solo las superficies que no encierran nada "
     "(una pared suelta, una valla, una hoja) se convierten en una placa detrás de la cara. Desactivado: como antes, cada cara plana de "
     "una parte abierta se convierte en su propia placa (muchos brushes).",
     "Každá část se změní na co nejméně brushů, které vyplní prostor uzavřený jejím povrchem - i modely bez dna nebo s mezerami. Plochy "
     "uvnitř (skryté za jinými plochami) nedostanou žádný brush. Jen plochy, které nic neuzavírají (samostatná stěna, plot, list), se "
     "stanou deskou za plochou. Vypnuto: jako dříve se každá rovná plocha otevřené části stane vlastní deskou (mnoho brushů)."),
    # OBJBRUSH3 (22.11.2026): gekruemmte offene Flaechen vereinfachen
    ("KeOb3Naeherung",
     "Simplify curved surfaces",
     "Gekrümmte Flächen vereinfachen",
     "简化曲面",
     "曲面を簡略化",
     "Simplificar superficies curvas",
     "Zjednodušit zakřivené plochy"),
    ("KeOb3NaeherungGenau",
     "0 (exact)",
     "0 (genau)",
     "0 (精确)",
     "0 (正確)",
     "0 (exacto)",
     "0 (přesně)"),
    ("KeOb3NaeherungTip",
     "Fewer brushes for a small change of shape. A curved open surface (a vault, a statue, a hull) has its own plane for every triangle and "
     "therefore becomes one brush per triangle. With a deviation above 0 such surfaces are first made of fewer, larger triangles: no point of "
     "the new surface lies further from the model than the chosen number of units, the texture moves at most as far, edges, seams and atlas "
     "borders stay exact. 0 (the default) converts exactly. Only with Fill volumes; closed parts stay exact.",
     "Weniger Brushes gegen eine kleine Formabweichung. Eine gekrümmte offene Fläche (ein Gewölbe, eine Statue, ein Rumpf) hat für jedes "
     "Dreieck eine eigene Ebene und wird darum ein Brush je Dreieck. Mit einer Abweichung über 0 werden solche Flächen vorher aus weniger, "
     "größeren Dreiecken gebaut: kein Punkt der neuen Fläche liegt weiter vom Modell als die gewählte Zahl Einheiten, die Textur verschiebt "
     "sich höchstens so weit, Ränder, Nähte und Atlasgrenzen bleiben genau. 0 (Vorgabe) wandelt genau um. Nur mit „Volumen füllen“; "
     "geschlossene Teile bleiben genau.",
     "用很小的形状偏差换取更少的画刷。弯曲的开放表面(拱顶、雕像、船体)每个三角形都有自己的平面, 因此每个三角形变成一个画刷。偏差大于 0 时, "
     "这类表面会先用更少、更大的三角形重建: 新表面上没有任何点离模型超过所选的单位数, 纹理最多移动同样的距离, 边缘、接缝和图集边界保持精确。"
     "0(默认)精确转换。仅在“填充体积”打开时有效; 封闭部件保持精确。",
     "わずかな形状のずれと引き換えにブラシを減らします。曲がった開いた面(ヴォールト、彫像、船体)は三角形ごとに平面が異なるため、"
     "三角形ごとに 1 つのブラシになります。ずれを 0 より大きくすると、そのような面を先に少数の大きな三角形で作り直します: 新しい面の"
     "どの点もモデルから選んだ単位数より離れず、テクスチャもそれ以上ずれず、縁、継ぎ目、アトラスの境界は正確なままです。0(既定)は"
     "正確に変換します。「体積を埋める」がオンのときだけ有効で、閉じた部品は正確なままです。",
     "Menos brushes a cambio de un pequeño cambio de forma. Una superficie curva abierta (una bóveda, una estatua, un casco) tiene un plano "
     "propio para cada triángulo y por eso se convierte en un brush por triángulo. Con una desviación mayor que 0, esas superficies se "
     "rehacen antes con menos triángulos más grandes: ningún punto de la nueva superficie queda más lejos del modelo que las unidades "
     "elegidas, la textura se desplaza como mucho lo mismo y los bordes, costuras y límites del atlas quedan exactos. 0 (predeterminado) "
     "convierte de forma exacta. Solo con \"Rellenar volúmenes\"; las partes cerradas quedan exactas.",
     "Méně brushů za cenu malé odchylky tvaru. Zakřivená otevřená plocha (klenba, socha, trup) má pro každý trojúhelník vlastní rovinu, a "
     "proto se z každého trojúhelníku stane brush. S odchylkou nad 0 se takové plochy nejprve postaví z menšího počtu větších trojúhelníků: "
     "žádný bod nové plochy neleží dál od modelu než zvolený počet jednotek, textura se posune nejvýš stejně a okraje, švy a hranice atlasu "
     "zůstanou přesné. 0 (výchozí) převádí přesně. Jen se zapnutým \"Vyplnit objemy\"; uzavřené části zůstanou přesné."),
]


def zeilen_vier():
    """(Kennung, en, de, zh, ja) fuer tools/gen_i18n.py"""
    return [z[:5] for z in ZEILEN]


def texte(sprache):
    """Kennung -> Text fuer tools/i18n_sprache_es.py und _cs.py"""
    nr = {"es": 5, "cs": 6}[sprache]
    return {z[0]: z[nr] for z in ZEILEN}
