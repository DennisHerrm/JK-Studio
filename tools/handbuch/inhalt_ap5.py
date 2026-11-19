"""AP5 (MBENTWURF Teil B): die Seite "Model-Tab: Ansehen und Pruefen" - alles, was ModView kann, im Startbereich des Model-Tabs:
Gruppen Modell (Importieren), Auswahl, LOD und Skin, Boden und Kamera, Anbauten, Pruefung fuer das Spiel, Szene (.mvs); die
Pruefanzeigen von ModView in den Menues der Kopfzeile; der Hinweis "LOD - Dreiecke" in der Ansicht; vier Ansichten wie 3ds Max;
Overlays und Schattierung wie Blender.

Eigene Quelle des Pakets, eingehaengt im Register tools/handbuch/inhalt_modell.py (Zeile `Seite("inhalt_ap5")`). Die Bilder h_ap5_max,
h_ap5_blender und h_ap5_pruefen nimmt der Selbsttest auf (BHED_EDITORTEST=handbuch, BHED_HB_NUR=ap5). Jeder Text einmal in allen
sechs Sprachen (en, de, zh, ja, es, cs); {{Kennung}} setzt den Text der Oberflaeche ein.
"""

X = {
    "titel": ("Model tab: view and check", "Model-Tab: Ansehen und Prüfen", "模型选项卡: 查看与检查", "モデルタブ: 表示とチェック",
              "Pestaña Model: ver y comprobar", "Karta Model: prohlížení a kontrola"),
    "kurz": (
        "The area View/Check is where a model opens: everything ModView can do - LODs, skins, attachments, floor and camera, the check against the limits of the game and scenes as ModView scripts - drawn as in the game.",
        "Der Bereich Ansehen/Prüfen ist der Startbereich eines Modells: alles, was ModView kann - LODs, Skins, Anbauten, Boden und Kamera, die Prüfung gegen die Grenzen des Spiels und Szenen als ModView-Skript - gezeichnet wie im Spiel.",
        "“查看/检查”区域是打开模型时的起始区域: ModView 能做的一切 - LODs、皮肤、附件、地面和相机、按游戏上限检查, 以及以 ModView 脚本保存的场景 - 均按游戏中的方式绘制。",
        "表示/チェックはモデルを開いたときの開始エリアです。ModView でできること (LODs、スキン、アタッチメント、床とカメラ、ゲームの上限によるチェック、ModView スクリプトとしてのシーン) をゲームと同じ描画で行えます。",
        "El área Ver/Comprobar es donde se abre un modelo: todo lo que hace ModView - LODs, skins, acoplados, suelo y cámara, la comprobación frente a los límites del juego y escenas como scripts de ModView - dibujado como en el juego.",
        "Oblast Prohlížení/Kontrola je výchozí oblastí modelu: vše, co umí ModView - LODs, skiny, připojené modely, podlaha a kamera, kontrola proti limitům hry a scény jako skripty ModView - vykresleno jako ve hře."),
    "bild_max": (
        "Like 3ds Max: the command panel on the tab Display holds the groups Model, Selection, Skin, LODs (with more than one LOD), Floor and camera, Attachments, Check for the game and Scene; bottom right in the view the LOD and the triangles.",
        "Wie 3ds Max: das Befehlsfeld im Reiter Anzeige mit den Gruppen Modell, Auswahl, Skin, LODs (bei mehr als einem LOD), Boden und Kamera, Anbauten, Prüfung für das Spiel und Szene; unten rechts in der Ansicht LOD und Dreiecke.",
        "像 3ds Max: “显示”选项卡中的命令面板含模型、所选内容、皮肤、LODs (有多个 LOD 时)、地面和相机、附件、针对游戏检查和场景各组; 视图右下角显示 LODs 和三角形数。",
        "3ds Max 風: 表示タブのコマンドパネルにモデル、選択、スキン、LODs (LOD が複数あるとき)、床とカメラ、アタッチメント、ゲーム向けチェック、シーンのグループ。ビューの右下に LODs と三角形数。",
        "Como 3ds Max: el panel de comandos en la pestaña Mostrar con los grupos Modelo, Selección, Skin, LODs (con más de un LOD), Suelo y cámara, Acoplados, Comprobar para el juego y Escena; abajo a la derecha en la vista el LOD y los triángulos.",
        "Jako 3ds Max: příkazový panel na kartě Zobrazení se skupinami Model, Výběr, Skin, LODs (s více než jedním LOD), Podlaha a kamera, Připojené modely, Kontrola pro hru a Scéna; vpravo dole v pohledu LOD a trojúhelníky."),
    "bild_blender": (
        "The same area like Blender: the same groups in the properties editor (tab Object) below the outliner, the toolbar with Measure, Select surface, Select bone and Photo on the left.",
        "Derselbe Bereich wie Blender: dieselben Gruppen im Eigenschaften-Editor (Reiter Objekt) unter dem Outliner, links die Werkzeugleiste mit Messen, Fläche wählen, Knochen wählen und Foto.",
        "同一区域像 Blender 时: 相同的各组位于大纲视图下方的属性编辑器 (物体选项卡) 中, 左侧是含测量、选择面、选择骨骼和照片的工具栏。",
        "同じエリアの Blender 風: アウトライナーの下のプロパティエディター (オブジェクトタブ) に同じグループ、左にメジャー、サーフェスを選択、ボーンを選択、写真のツールバー。",
        "La misma área como Blender: los mismos grupos en el editor de propiedades (pestaña Objeto) bajo el Outliner; a la izquierda la barra de herramientas con Medir, Seleccionar superficie, Seleccionar hueso y Foto.",
        "Stejná oblast jako Blender: stejné skupiny v editoru vlastností (karta Objekt) pod Outlinerem, vlevo panel nástrojů s Měřit, Vybrat plochu, Vybrat kost a Fotka."),
    "h_gruppen": ("The groups", "Die Gruppen", "各组", "グループ", "Los grupos", "Skupiny"),
    "gruppen": (
        "**{{MbRModell}}** shows file and skeleton and opens a model with **{{PqImport}}** (from the disk or from the .pk3 of the game); **{{MbTexNeu}}** has Alt+R in both control modes - except like 3ds Max in Modelling (Alt+R selects a ring) and like Blender in Animation (Alt+R clears the rotation); there the action search shows it without the key. "
        "**{{PqRAuswahl}}** lists the values of the selected surface, tag or bone (vertices, triangles, bone references, shader, parent, state). "
        "**{{MbRSkin}}**: the skins of the model in two columns with the surface counter, below them **{{MbPicmip}}** 0 to 3. **{{MbRLod}}** is there only when the model has more than one LOD (closed at first): **{{MbLodAuto}}**, one button per LOD and the numbers of every LOD. With a single LOD the vertices and triangles drawn and **{{LodZumWerkzeug}}** are in the group **{{MbRPruefen}}**. "
        "**{{PqRBoden}}**: floor at -24 or under the lowest point of the pose, field of view 10°, 80° or 90°, a plain background, the weight threshold, **{{PqAnsichtZurueck}}** and **{{PqFoto}}**.",
        "**{{MbRModell}}** zeigt Datei und Skelett und öffnet mit **{{PqImport}}** ein Modell (von der Platte oder aus den .pk3 des Spiels); **{{MbTexNeu}}** hat in beiden Bedienmodi Alt+R - außer wie 3ds Max im Modellieren (Alt+R wählt einen Ring) und wie Blender in der Animation (Alt+R setzt die Drehung zurück); dort nennt die Aktionssuche es ohne Taste. "
        "**{{PqRAuswahl}}** nennt die Werte der gewählten Fläche, des Tags oder Knochens (Ecken, Dreiecke, Knochenbezüge, Shader, Eltern, Status). "
        "**{{MbRSkin}}**: die Skins des Modells in zwei Spalten mit dem Flächenzähler, darunter **{{MbPicmip}}** 0 bis 3. **{{MbRLod}}** gibt es nur, wenn das Modell mehr als ein LOD hat (zunächst zugeklappt): **{{MbLodAuto}}**, je LOD ein Knopf und die Zahlen jedes LODs. Mit einem LOD stehen die gezeichneten Ecken und Dreiecke und **{{LodZumWerkzeug}}** in der Gruppe **{{MbRPruefen}}**. "
        "**{{PqRBoden}}**: Boden auf -24 oder unter dem tiefsten Punkt der Pose, Sichtfeld 10°, 80° oder 90°, ein einfarbiger Hintergrund, die Gewicht-Schwelle, **{{PqAnsichtZurueck}}** und **{{PqFoto}}**.",
        "**{{MbRModell}}** 显示文件和骨骼, 并可用 **{{PqImport}}** 打开模型 (从磁盘或游戏的 .pk3); **{{MbTexNeu}}** 在两种操作模式下都可按 Alt+R——但 3ds Max 方式的建模中(Alt+R 选择环)和 Blender 方式的动画中(Alt+R 清除旋转)除外;那里的动作搜索不显示该按键。"
        "**{{PqRAuswahl}}** 列出所选面、标签或骨骼的数值 (顶点、三角形、骨骼引用、着色器、父级、状态)。"
        "**{{MbRSkin}}**: 模型的皮肤分两列显示, 并带表面计数器, 其下是 **{{MbPicmip}}** 0 到 3。只有模型有多个 LOD 时才有 **{{MbRLod}}** (默认折叠): **{{MbLodAuto}}**、每个 LOD 一个按钮以及每个 LOD 的数值。只有一个 LOD 时, 绘制的顶点和三角形以及 **{{LodZumWerkzeug}}** 位于 **{{MbRPruefen}}** 组中。"
        "**{{PqRBoden}}**: 地面位于 -24 或姿势最低点之下, 视野 10°、80° 或 90°, 纯色背景, 权重阈值, **{{PqAnsichtZurueck}}** 和 **{{PqFoto}}**。",
        "**{{MbRModell}}** はファイルと骨格を表示し、**{{PqImport}}** でモデルを開きます (ディスクから、またはゲームの .pk3 から)。**{{MbTexNeu}}** はどちらの操作モードでも Alt+R です。ただし 3ds Max 方式のモデリング(Alt+R はリングを選択)と Blender 方式のアニメーション(Alt+R は回転をクリア)は除きます。そこではアクション検索にキーなしで表示されます。"
        "**{{PqRAuswahl}}** は選択したサーフェス、タグ、ボーンの値 (頂点、三角形、ボーン参照、シェーダー、親、状態) を示します。"
        "**{{MbRSkin}}**: モデルのスキンを 2 列で表示し、サーフェス カウンターが付きます。その下に **{{MbPicmip}}** 0 から 3 があります。**{{MbRLod}}** はモデルに LOD が複数あるときだけ表示されます (最初は閉じています): **{{MbLodAuto}}**、LOD ごとのボタン、各 LOD の数値。LOD が 1 つだけのときは、描画頂点と描画三角形、**{{LodZumWerkzeug}}** がグループ **{{MbRPruefen}}** にあります。"
        "**{{PqRBoden}}**: 床を -24 またはポーズの最低点の下に、視野角 10°/80°/90°、単色の背景、ウェイトしきい値、**{{PqAnsichtZurueck}}** と **{{PqFoto}}**。",
        "**{{MbRModell}}** muestra el archivo y el esqueleto y abre un modelo con **{{PqImport}}** (desde el disco o desde los .pk3 del juego); **{{MbTexNeu}}** tiene Alt+R en ambos modos de control, salvo como 3ds Max en Modelado (Alt+R selecciona un anillo) y como Blender en Animación (Alt+R borra la rotación); allí la búsqueda de acciones lo muestra sin la tecla. "
        "**{{PqRAuswahl}}** enumera los valores de la superficie, el tag o el hueso elegido (vértices, triángulos, referencias de huesos, shader, padre, estado). "
        "**{{MbRSkin}}**: los skins del modelo en dos columnas con el contador de superficies y, debajo, **{{MbPicmip}}** de 0 a 3. **{{MbRLod}}** solo existe cuando el modelo tiene más de un LOD (plegado al principio): **{{MbLodAuto}}**, un botón por LOD y las cifras de cada LOD. Con un solo LOD, los vértices y triángulos dibujados y **{{LodZumWerkzeug}}** están en el grupo **{{MbRPruefen}}**. "
        "**{{PqRBoden}}**: suelo a -24 o bajo el punto más bajo de la pose, campo de visión de 10°, 80° o 90°, un fondo liso, el umbral de peso, **{{PqAnsichtZurueck}}** y **{{PqFoto}}**.",
        "**{{MbRModell}}** ukazuje soubor a kostru a tlačítkem **{{PqImport}}** otevře model (z disku nebo z .pk3 hry); **{{MbTexNeu}}** má v obou režimech ovládání Alt+R - kromě režimu jako 3ds Max v modelování (Alt+R vybírá prstenec) a jako Blender v animaci (Alt+R ruší rotaci); tam ho hledání akcí ukazuje bez klávesy. "
        "**{{PqRAuswahl}}** uvádí hodnoty vybrané plochy, tagu nebo kosti (vrcholy, trojúhelníky, odkazy kostí, shader, rodič, stav). "
        "**{{MbRSkin}}**: skiny modelu ve dvou sloupcích s počítadlem povrchů, pod nimi **{{MbPicmip}}** 0 až 3. **{{MbRLod}}** je tu jen tehdy, má-li model více než jeden LOD (zpočátku sbalená): **{{MbLodAuto}}**, tlačítko pro každý LOD a čísla každého LOD. S jedním LOD jsou vykreslené vrcholy a trojúhelníky a **{{LodZumWerkzeug}}** ve skupině **{{MbRPruefen}}**. "
        "**{{PqRBoden}}**: podlaha na -24 nebo pod nejnižším bodem pózy, zorné pole 10°, 80° nebo 90°, jednobarevné pozadí, práh váhy, **{{PqAnsichtZurueck}}** a **{{PqFoto}}**."),
    "gruppen2": (
        "**{{MbAndereGla}}** in the group **{{MbRModell}}** loads another skeleton from the game archives (GLA override, like ModView). With **{{MbLodAuto}}** the distance picks the LOD as in the game (single player: radius 40, r_lodscale 10; multiplayer: radius 64, r_lodscale 5).",
        "**{{MbAndereGla}}** in der Gruppe **{{MbRModell}}** lädt ein anderes Skelett aus den Archiven des Spiels (GLA-Override, wie ModView). Mit **{{MbLodAuto}}** wählt wie im Spiel der Abstand das LOD (Einzelspieler: Radius 40, r_lodscale 10; Mehrspieler: Radius 64, r_lodscale 5).",
        "**{{MbRModell}}** 分组中的 **{{MbAndereGla}}** 从游戏存档载入另一个骨骼 (GLA 覆盖, 与 ModView 相同)。使用 **{{MbLodAuto}}** 时, 与游戏一样由距离选择 LOD (单人: 半径 40, r_lodscale 10; 多人: 半径 64, r_lodscale 5)。",
        "グループ **{{MbRModell}}** の **{{MbAndereGla}}** は、ゲームのアーカイブから別の骨格を読み込みます (ModView と同じ GLA オーバーライド)。**{{MbLodAuto}}** では、ゲームと同じく距離が LOD を選びます (シングルプレイヤー: 半径 40、r_lodscale 10。マルチプレイヤー: 半径 64、r_lodscale 5)。",
        "**{{MbAndereGla}}**, en el grupo **{{MbRModell}}**, carga otro esqueleto desde los archivos del juego (GLA override, como ModView). Con **{{MbLodAuto}}** la distancia elige el LOD como en el juego (un jugador: radio 40, r_lodscale 10; multijugador: radio 64, r_lodscale 5).",
        "**{{MbAndereGla}}** ve skupině **{{MbRModell}}** načte jinou kostru z archivů hry (přepsání GLA, jako ModView). S **{{MbLodAuto}}** volí LOD vzdálenost jako ve hře (jeden hráč: poloměr 40, r_lodscale 10; více hráčů: poloměr 64, r_lodscale 5).",
    ),
    "bild_pruefen": (
        "The check for the game: bars of the selected surface against the limits of the target game, the rows of the design; in the view red dashes on surfaces without their own shadow and the highlighted surface with its bone references.",
        "Die Prüfung für das Spiel: Balken der gewählten Fläche gegen die Grenzen des Zielspiels, die Zeilen des Entwurfs; in der Ansicht rote Striche auf Flächen ohne eigenen Schatten und die hervorgehobene Fläche mit ihren Knochenbezügen.",
        "针对游戏的检查: 所选面相对于目标游戏上限的进度条以及设计中的各行; 视图中无自身阴影的面显示红色虚线, 高亮的面显示其骨骼引用。",
        "ゲーム向けチェック: 選択したサーフェスの対象ゲーム上限に対するバーとデザインの各行。ビューでは自前の影を落とさないサーフェスに赤い破線、強調したサーフェスとそのボーン参照。",
        "La comprobación para el juego: barras de la superficie elegida frente a los límites del juego de destino y las filas del diseño; en la vista, trazos rojos en superficies sin sombra propia y la superficie resaltada con sus referencias de huesos.",
        "Kontrola pro hru: pruhy vybrané plochy proti limitům cílové hry a řádky návrhu; v pohledu červené čárky na plochách bez vlastního stínu a zvýrazněná plocha s odkazy kostí."),
    "h_pruefen": ("Check for the game", "Prüfung für das Spiel", "针对游戏检查", "ゲーム向けチェック", "Comprobar para el juego", "Kontrola pro hru"),
    "pruefen": (
        "**{{MbRPruefen}}** measures the selected surface (without a selection the one closest to a limit) against the target game: vertices and bones per surface, weights per vertex. "
        "Below stand **{{PqPrFlaechen}}**, **{{PqPrSequenzen}}** (sequences of the animation.cfg that end after the GLA), **{{PqPrTags}}** (the tags the player code bolts to - SP only for a standard skeleton), "
        "**{{PqPrShader}}**, **{{PqPrLods}}** and **{{PqPrSchatten}}**: a surface with half of SHADER_MAX_VERTEXES or more vertices does not cast its own stencil shadow; the game takes the same surface of the last LOD.",
        "**{{MbRPruefen}}** misst die gewählte Fläche (ohne Auswahl die, die einer Grenze am nächsten ist) gegen das Zielspiel: Ecken und Knochen je Fläche, Gewichte je Ecke. "
        "Darunter stehen **{{PqPrFlaechen}}**, **{{PqPrSequenzen}}** (Sequenzen der animation.cfg, die hinter der GLA enden), **{{PqPrTags}}** (die Tags, an die der Spielercode anbaut - im SP nur für ein Standard-Skelett), "
        "**{{PqPrShader}}**, **{{PqPrLods}}** und **{{PqPrSchatten}}**: eine Fläche mit der Hälfte von SHADER_MAX_VERTEXES oder mehr Ecken wirft keinen eigenen Stencil-Schatten; das Spiel nimmt dieselbe Fläche der letzten LOD.",
        "**{{MbRPruefen}}** 按目标游戏测量所选面 (未选择时取最接近上限的面): 每个面的顶点和骨骼, 每个顶点的权重。"
        "下方是 **{{PqPrFlaechen}}**、**{{PqPrSequenzen}}** (animation.cfg 中结束于 GLA 之后的序列)、**{{PqPrTags}}** (玩家代码挂载的标签 - 单人模式仅限标准骨骼)、"
        "**{{PqPrShader}}**、**{{PqPrLods}}** 和 **{{PqPrSchatten}}**: 顶点数达到 SHADER_MAX_VERTEXES 一半或更多的面不投射自身的模板阴影; 游戏改用最后一级 LOD 的同一面。",
        "**{{MbRPruefen}}** は選択したサーフェス (未選択なら上限に最も近いもの) を対象ゲームで測ります: サーフェスごとの頂点とボーン、頂点ごとのウェイト。"
        "その下に **{{PqPrFlaechen}}**、**{{PqPrSequenzen}}** (GLA より後で終わる animation.cfg のシーケンス)、**{{PqPrTags}}** (プレイヤーコードが取り付けるタグ。SP では標準骨格のみ)、"
        "**{{PqPrShader}}**、**{{PqPrLods}}**、**{{PqPrSchatten}}** があります。頂点が SHADER_MAX_VERTEXES の半分以上のサーフェスは自前のステンシル影を落とさず、ゲームは最後の LOD の同じサーフェスを使います。",
        "**{{MbRPruefen}}** mide la superficie elegida (sin selección, la más cercana a un límite) frente al juego de destino: vértices y huesos por superficie, pesos por vértice. "
        "Debajo están **{{PqPrFlaechen}}**, **{{PqPrSequenzen}}** (secuencias de animation.cfg que terminan después de la GLA), **{{PqPrTags}}** (los tags en los que el código del jugador acopla - en SP solo para un esqueleto estándar), "
        "**{{PqPrShader}}**, **{{PqPrLods}}** y **{{PqPrSchatten}}**: una superficie con la mitad de SHADER_MAX_VERTEXES o más vértices no proyecta su propia sombra de stencil; el juego usa la misma superficie del último LOD.",
        "**{{MbRPruefen}}** měří vybranou plochu (bez výběru tu nejblíž limitu) proti cílové hře: vrcholy a kosti na plochu, váhy na vrchol. "
        "Pod tím jsou **{{PqPrFlaechen}}**, **{{PqPrSequenzen}}** (sekvence animation.cfg, které končí za GLA), **{{PqPrTags}}** (tagy, na které kód hráče připojuje - v SP jen pro standardní kostru), "
        "**{{PqPrShader}}**, **{{PqPrLods}}** a **{{PqPrSchatten}}**: plocha s polovinou SHADER_MAX_VERTEXES nebo více vrcholy nevrhá vlastní stencilový stín; hra vezme stejnou plochu poslední LOD."),
    "grenzen": (
        "The limits in numbers stand as a table below the rows: Jedi Academy and Jedi Outcast stop with an error at 1000 vertices per surface, Movie Duels at 4000; a surface refers to at most 32 bones, a vertex carries at most 4 weights, and **{{MfPrInstanzen}}** counts against `MAX_G2_MODELS` (a figure with its attachments is one instance). Behind the end of the GLA a sequence shows the figure in T-pose in OpenJK-based games, the original keeps it standing.",
        "Die Grenzen in Zahlen stehen als Tabelle unter den Zeilen: Jedi Academy und Jedi Outcast brechen bei 1000 Ecken je Fläche mit einem Fehler ab, Movie Duels bei 4000; eine Fläche bezieht sich auf höchstens 32 Knochen, eine Ecke trägt höchstens 4 Gewichte, und **{{MfPrInstanzen}}** zählt gegen `MAX_G2_MODELS` (eine Figur samt Anbauten ist eine Instanz). Hinter dem Ende der GLA zeigt eine Sequenz die Figur in Spielen auf OpenJK-Basis in T-Pose, das Original lässt sie stehen.",
        "上限的具体数值以表格形式列在这些行的下方: Jedi Academy 和 Jedi Outcast 在每个面 1000 个顶点时报错停止, Movie Duels 为 4000; 一个面最多引用 32 根骨骼, 一个顶点最多 4 个权重, **{{MfPrInstanzen}}** 按 `MAX_G2_MODELS` 计数 (角色连同其附件算一个实例)。超出 GLA 末尾的序列, 在基于 OpenJK 的游戏中会让角色呈 T 姿势, 原版则保持站立。",
        "上限の数値は行の下に表で並びます: Jedi Academy と Jedi Outcast はサーフェスあたり 1000 頂点でエラー停止し、Movie Duels は 4000 です。1 つのサーフェスが参照できるボーンは 32 本まで、1 つの頂点のウェイトは 4 つまでで、**{{MfPrInstanzen}}** は `MAX_G2_MODELS` に照らして数えます (アタッチを含むフィギュアが 1 インスタンス)。GLA の終わりより後のシーケンスでは、OpenJK ベースのゲームではフィギュアが T ポーズになり、オリジナルでは立ったままです。",
        "Los límites en cifras están en una tabla bajo las filas: Jedi Academy y Jedi Outcast se detienen con un error a los 1000 vértices por superficie, Movie Duels a los 4000; una superficie hace referencia a 32 huesos como máximo, un vértice lleva como máximo 4 pesos y **{{MfPrInstanzen}}** cuenta frente a `MAX_G2_MODELS` (una figura con sus acoplados es una instancia). Más allá del final de la GLA, una secuencia deja la figura en pose T en los juegos basados en OpenJK; el original la deja de pie.",
        "Limity v číslech jsou v tabulce pod řádky: Jedi Academy a Jedi Outcast skončí chybou při 1000 vrcholech na plochu, Movie Duels při 4000; plocha odkazuje nejvýše na 32 kostí, vrchol nese nejvýše 4 váhy a **{{MfPrInstanzen}}** se počítá proti `MAX_G2_MODELS` (postava s přídavky je jedna instance). Za koncem GLA ukáže sekvence postavu ve hrách založených na OpenJK v pozici T, originál ji nechá stát.",
    ),
    "h_anzeige": ("Check displays of ModView", "Prüfanzeigen von ModView", "ModView 的检查显示", "ModView のチェック表示", "Indicadores de ModView", "Kontrolní zobrazení ModView"),
    "anzeige": (
        "All display switches of ModView stand in the menus of the header of the view (like 3ds Max [Standard] and [+] > Bones and checks, like Blender Viewport Shading and Overlays), in Search all actions and in the context menu: **{{PqAlpha}}** off draws everything opaque, **{{PqFilter}}** off shows every pixel of the textures, **{{PqSchwelle}}** leaves out small weights when posing, **{{PqHervor}}** outlines the selected surface in yellow and names the bones it references, **{{PqSchatten}}** draws red dashes on surfaces without their own shadow. Like Blender Z chooses the shading and Shift+Alt+Z hides all overlays.",
        "Alle Anzeige-Schalter von ModView stehen in den Menüs der Kopfzeile der Ansicht (wie 3ds Max [Standard] und [+] > Knochen und Prüfen, wie Blender Viewport Shading und Überlagerungen), in Alle Aktionen suchen und im Rechtsklick: **{{PqAlpha}}** aus zeichnet alles deckend, **{{PqFilter}}** aus zeigt jeden Bildpunkt der Texturen, **{{PqSchwelle}}** lässt beim Posieren kleine Gewichte weg, **{{PqHervor}}** umrandet die gewählte Fläche gelb und nennt die Knochen, auf die sie sich bezieht, **{{PqSchatten}}** zeichnet rote Striche auf Flächen ohne eigenen Schatten. Wie Blender wählt Z die Schattierung, und Umschalt+Alt+Z blendet alle Überlagerungen aus.",
        "ModView 的所有显示开关都位于视图标题栏的菜单中 (像 3ds Max 的 [标准] 和 [+] > 骨骼与检查, 像 Blender 的视图着色和叠加层), 也在“搜索所有操作”和右键菜单中: 关闭 **{{PqAlpha}}** 时全部不透明绘制, 关闭 **{{PqFilter}}** 时可看到纹理的每个像素, **{{PqSchwelle}}** 在摆姿势时略去小权重, **{{PqHervor}}** 用黄色勾勒所选面并标出其引用的骨骼, **{{PqSchatten}}** 在无自身阴影的面上画红色虚线。像 Blender 一样, Z 选择着色, Shift+Alt+Z 隐藏所有叠加层。",
        "ModView のすべての表示スイッチは、ビューのヘッダーのメニュー (3ds Max 風は [標準] と [+] > ボーンとチェック、Blender 風はビューポートシェーディングとオーバーレイ)、「すべてのアクションを検索」、右クリックメニューにあります: **{{PqAlpha}}** をオフにするとすべて不透明、**{{PqFilter}}** をオフにするとテクスチャのピクセルが見え、**{{PqSchwelle}}** はポーズ時に小さなウェイトを省き、**{{PqHervor}}** は選択したサーフェスを黄色で囲み参照ボーンを示し、**{{PqSchatten}}** は自前の影を落とさないサーフェスに赤い破線を描きます。Blender と同じく Z でシェーディングを選び、Shift+Alt+Z ですべてのオーバーレイを隠します。",
        "Todos los interruptores de visualización de ModView están en los menús de la cabecera de la vista (como 3ds Max [Estándar] y [+] > Huesos y comprobación, como Blender Sombreado de la vista y Superposiciones), en Buscar todas las acciones y en el menú contextual: **{{PqAlpha}}** desactivado dibuja todo opaco, **{{PqFilter}}** desactivado muestra cada píxel de las texturas, **{{PqSchwelle}}** omite pesos pequeños al posar, **{{PqHervor}}** rodea de amarillo la superficie elegida y nombra los huesos a los que hace referencia, **{{PqSchatten}}** dibuja trazos rojos en superficies sin sombra propia. Como Blender, Z elige el sombreado y Mayús+Alt+Z oculta todas las superposiciones.",
        "Všechny přepínače zobrazení ModView jsou v nabídkách záhlaví pohledu (jako 3ds Max [Standard] a [+] > Kosti a kontrola, jako Blender Stínování pohledu a Překryvy), ve Vyhledat všechny akce a v místní nabídce: vypnuté **{{PqAlpha}}** kreslí vše neprůhledně, vypnuté **{{PqFilter}}** ukazuje každý pixel textur, **{{PqSchwelle}}** při pózování vynechá malé váhy, **{{PqHervor}}** žlutě orámuje vybranou plochu a pojmenuje kosti, na které odkazuje, **{{PqSchatten}}** kreslí červené čárky na plochách bez vlastního stínu. Jako v Blenderu volí Z stínování a Shift+Alt+Z skryje všechny překryvy.",
    ),
    "h_szene": ("Scene and views", "Szene und Ansichten", "场景与视图", "シーンとビュー", "Escena y vistas", "Scéna a pohledy"),
    "szene": (
        "**{{PqSzeneSpeichern}}** writes model, skin, attachments, primary and secondary sequence, surfaces on and off, root, LOD and view as a ModView script (.mvs) - ModView reads it too; **{{PqMvsLesen}}** reads such a script and names what it does not take over. "
        "Like 3ds Max the areas Modeling, Weights, Painting and Animation start with four views (Top, Front, Left, Perspective); Alt+W maximizes, and every area keeps its choice. A .glm always opens in View/Check.",
        "**{{PqSzeneSpeichern}}** schreibt Modell, Skin, Anbauten, Primär- und Sekundärsequenz, Flächen an und aus, Wurzel, LOD und Ansicht als ModView-Skript (.mvs) - ModView liest es auch; **{{PqMvsLesen}}** liest ein solches Skript und nennt, was es nicht übernimmt. "
        "Wie 3ds Max beginnen die Bereiche Modellieren, Weights, Painting und Animation mit vier Ansichten (Oben, Vorne, Links, Perspektive); Alt+W maximiert, und jeder Bereich behält seine Wahl. Eine .glm öffnet immer in Ansehen/Prüfen.",
        "**{{PqSzeneSpeichern}}** 将模型、皮肤、附件、主/次序列、面的开关、根、LOD 和视图写成 ModView 脚本 (.mvs) - ModView 也能读取; **{{PqMvsLesen}}** 读取这样的脚本, 并列出未采用的内容。"
        "像 3ds Max 一样, 建模、权重、绘制和动画区域以四个视图 (顶、前、左、透视) 开始; Alt+W 最大化, 每个区域会记住自己的选择。打开 .glm 时总是进入“查看/检查”。",
        "**{{PqSzeneSpeichern}}** はモデル、スキン、アタッチメント、プライマリ/セカンダリシーケンス、サーフェスのオン/オフ、ルート、LOD、ビューを ModView スクリプト (.mvs) として書き出します (ModView でも読めます)。**{{PqMvsLesen}}** はそのスクリプトを読み、取り込まなかったものを示します。"
        "3ds Max と同じく、モデリング、ウェイト、ペイント、アニメーションのエリアは 4 つのビュー (上、前、左、パース) で始まります。Alt+W で最大化し、各エリアが選択を記憶します。.glm は常に表示/チェックで開きます。",
        "**{{PqSzeneSpeichern}}** escribe modelo, skin, acoplados, secuencia primaria y secundaria, superficies encendidas y apagadas, raíz, LOD y vista como script de ModView (.mvs) - ModView también lo lee; **{{PqMvsLesen}}** lee un script así y nombra lo que no toma. "
        "Como 3ds Max, las áreas Modelado, Weights, Painting y Animación empiezan con cuatro vistas (Arriba, Frente, Izquierda, Perspectiva); Alt+W maximiza y cada área conserva su elección. Un .glm siempre se abre en Ver/Comprobar.",
        "**{{PqSzeneSpeichern}}** zapíše model, skin, připojené modely, primární a sekundární sekvenci, plochy zapnuté a vypnuté, kořen, LOD a pohled jako skript ModView (.mvs) - ModView ho přečte také; **{{PqMvsLesen}}** takový skript načte a uvede, co nepřevzal. "
        "Jako 3ds Max začínají oblasti Modelování, Weights, Painting a Animace se čtyřmi pohledy (Shora, Zepředu, Zleva, Perspektiva); Alt+W maximalizuje a každá oblast si pamatuje svou volbu. Soubor .glm se vždy otevře v Prohlížení/Kontrola."),
}

ES = {t[0]: t[4] for t in X.values()}
CS = {t[0]: t[5] for t in X.values()}


def _t(schluessel):
    from inhalt_basis import T
    z = X[schluessel]
    return T(z[0], z[1], z[2], z[3])


def seite():
    """Die Seite modell-pruefen (Gruppe Missionen, hinter modell-bedienung)."""
    return {
        "id": "modell-pruefen",
        "gruppe": "mission",
        "titel": _t("titel"),
        "kurz": _t("kurz"),
        "bloecke": [
            ("img", "h_ap5_max", _t("bild_max"), "breit"),
            ("img", "h_ap5_blender", _t("bild_blender"), "breit"),
            ("h2", "gruppen", _t("h_gruppen")),
            ("p", _t("gruppen")),
            ("p", _t("gruppen2")),
            ("img", "h_ap5_pruefen", _t("bild_pruefen"), "breit"),
            ("h2", "pruefen", _t("h_pruefen")),
            ("p", _t("pruefen")),
            ("p", _t("grenzen")),
            ("h2", "anzeige", _t("h_anzeige")),
            ("p", _t("anzeige")),
            ("h2", "szene", _t("h_szene")),
            ("p", _t("szene")),
        ],
    }
