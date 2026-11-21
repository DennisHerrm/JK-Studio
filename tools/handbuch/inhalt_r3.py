"""rc610 R3: weitere Shaderstufen und Glow im Echtzeit-Licht, gespiegelte Modelle (Tester 06.11.).

Tester: "glow texture should be seeable too" und "some models randomly renders inside (... when i flip the model vertically or
horizontal)". Haengt einen Absatz und ein Bild an die Seite karte_tempo (inhalt_karte7.py, nach dem Gras-Bild von R2a) und eine
Notiz zu gespiegelten Modellen an dieselbe Seite.

Jeder Text einmal in allen sechs Sprachen (en, de, zh, ja, es, cs) wie in inhalt_r2a.py.
"""

X = {
    "glow": (
        "**Further stages and glow:** besides the first stage with its light, the real-time light draws the further stages of a shader "
        "like the game (RB_StageIteratorGeneric) - for example `{ map $lightmap } { map texture blendFunc GL_DST_COLOR GL_ZERO } "
        "{ map texture_glw blendFunc GL_ONE GL_ONE glow }`: the first two become the lit texture, the third is added on top. Stages with "
        "`glow` also glow like in the game: they go into a glow buffer with the depth of the scene, which is blurred and laid over the "
        "picture with the same code as **{{KeSpielbildMenue}}**. Stages with tcMod, tcGen environment/vector, rgbGen/alphaGen wave or animMap "
        "move as in the game (at the shader time of **{{KeSpielbildMenue}}**), and glow also shows in mirrors, portals and on effects; video "
        "stages stay away until the build. Stages with rgbGen vertex take the light per pixel instead of the vertex colours, rgbGen "
        "lightingDiffuse is black on the world (brushes, patches, misc_model) as in the game and lit on entities the game draws at run "
        "time, alphaGen lightingSpecular uses the game's fixed light position. The soft glow follows `r_DynamicGlow` of the rule set like "
        "**{{KeSpielbildMenue}}** (on under Movie Duels, off under OpenJK); switch it with **{{KeLView}} > {{KeEchtMenue}} > {{MapGlow}}** or in the right-click menu of the "
        "real-time light - the same switch as **{{MapGlow}}** in the Mission tab. The editor light (without real-time light) shows only the editor image, like NetRadiant-Custom.",
        "**Weitere Stufen und Glow:** neben der ersten Stufe mit ihrem Licht zeichnet das Echtzeit-Licht die weiteren Stufen eines Shaders "
        "wie das Spiel (RB_StageIteratorGeneric) - zum Beispiel `{ map $lightmap } { map textur blendFunc GL_DST_COLOR GL_ZERO } "
        "{ map textur_glw blendFunc GL_ONE GL_ONE glow }`: die ersten beiden werden die beleuchtete Textur, die dritte kommt obendrauf. "
        "Stufen mit `glow` leuchten auch wie im Spiel: sie gehen mit der Tiefe der Szene in einen Leuchtpuffer, der mit demselben Code wie "
        "**{{KeSpielbildMenue}}** weichgezeichnet und über das Bild gelegt wird. Stufen mit tcMod, tcGen environment/vector, rgbGen/alphaGen "
        "wave oder animMap bewegen sich wie im Spiel (zur Shaderzeit von **{{KeSpielbildMenue}}**), und das Leuchten zeigt sich auch im "
        "Spiegel, im Portal und an Effekten; Videostufen fehlen bis zum Bau. Stufen mit rgbGen vertex nehmen das Licht je Bildpunkt statt der Eckfarben, rgbGen "
        "lightingDiffuse ist auf der Welt (Pinsel, Patches, misc_model) schwarz wie im Spiel und an Entities, die das Spiel zur "
        "Laufzeit zeichnet, beleuchtet, alphaGen lightingSpecular rechnet mit der festen Lichtposition des Spiels. Der weiche Schein "
        "folgt `r_DynamicGlow` des Regelwerks wie **{{KeSpielbildMenue}}** (unter Movie Duels an, unter OpenJK aus); umschalten mit "
        "**{{KeLView}} > {{KeEchtMenue}} > {{MapGlow}}** oder im Rechtsklick-Menü des Echtzeit-Lichts - derselbe Schalter wie **{{MapGlow}}** im Mission-Tab. Das Editor-Licht (ohne Echtzeit-Licht) zeigt nur das Editorbild, wie NetRadiant-Custom.",
        "**后续阶段和发光:**除了带光照的第一阶段,实时光照还会像游戏一样(RB_StageIteratorGeneric)绘制着色器的后续阶段——例如 "
        "`{ map $lightmap } { map texture blendFunc GL_DST_COLOR GL_ZERO } { map texture_glw blendFunc GL_ONE GL_ONE glow }`:前两个阶段成为受光照的纹理,"
        "第三个叠加在上面。带 `glow` 的阶段也像游戏中一样发光:它们带着场景深度进入发光缓冲区,再用与 **{{KeSpielbildMenue}}** 相同的代码模糊并叠加到画面上。"
        "带 tcMod、tcGen environment/vector、rgbGen/alphaGen wave 或 animMap 的阶段会像游戏中一样运动(使用 **{{KeSpielbildMenue}}** 的着色器时间),发光在镜子、传送门中和特效上也会显示;视频阶段要到构建后才显示。rgbGen vertex 的阶段用逐像素光照代替顶点颜色,rgbGen lightingDiffuse 在世界几何(画刷、面片、misc_model)上"
        "像游戏中一样为黑色,在游戏运行时绘制的实体上则受光照,alphaGen lightingSpecular 使用游戏固定的光源位置。柔和光晕像 **{{KeSpielbildMenue}}** "
        "一样遵循规则集的 `r_DynamicGlow`(Movie Duels 下开启,OpenJK 下关闭);可用 **{{KeLView}} > {{KeEchtMenue}} > {{MapGlow}}** 或实时光照的右键菜单切换——与 Mission 选项卡中的 **{{MapGlow}}** 是同一个开关。编辑器光照(不开实时光照)只显示编辑器图像,与 NetRadiant-Custom 相同。",
        "**後続ステージとグロー:**リアルタイムライトは、光を受ける最初のステージに加えて、シェーダーの後続ステージもゲームと同じように"
        "(RB_StageIteratorGeneric)描きます。たとえば `{ map $lightmap } { map texture blendFunc GL_DST_COLOR GL_ZERO } "
        "{ map texture_glw blendFunc GL_ONE GL_ONE glow }` では、最初の 2 つが照らされたテクスチャになり、3 つ目が上に加わります。`glow` 付きのステージも"
        "ゲームと同じように光ります。シーンの深度を使ってグローバッファーに描かれ、**{{KeSpielbildMenue}}** と同じコードでぼかされて画面に重ねられます。"
        "tcMod、tcGen environment/vector、rgbGen/alphaGen wave、animMap のステージもゲームと同じように動き (**{{KeSpielbildMenue}}** のシェーダー時間)、グローは鏡やポータルの中、エフェクトでも表示されます。ビデオステージはビルドまで表示されません。rgbGen vertex のステージは頂点カラーの代わりにピクセルごとの光を使い、rgbGen lightingDiffuse は"
        "ワールド(ブラシ、パッチ、misc_model)ではゲームと同じく黒、ゲームが実行時に描くエンティティでは照らされます。alphaGen lightingSpecular は"
        "ゲームの固定の光源位置で計算します。柔らかな光は **{{KeSpielbildMenue}}** と同じくルールセットの `r_DynamicGlow` に従います(Movie Duels "
        "ではオン、OpenJK ではオフ)。**{{KeLView}} > {{KeEchtMenue}} > {{MapGlow}}** またはリアルタイムライトの右クリックメニューで切り替えられ、ミッションタブの **{{MapGlow}}** と同じスイッチです。エディターライト(リアルタイムライトなし)は"
        "NetRadiant-Custom と同じくエディター画像だけを表示します。",
        "**Etapas siguientes y glow:** además de la primera etapa con su luz, la luz en tiempo real dibuja las etapas siguientes de un shader "
        "como el juego (RB_StageIteratorGeneric); por ejemplo `{ map $lightmap } { map textura blendFunc GL_DST_COLOR GL_ZERO } "
        "{ map textura_glw blendFunc GL_ONE GL_ONE glow }`: las dos primeras forman la textura iluminada y la tercera se suma encima. Las "
        "etapas con `glow` también brillan como en el juego: van con la profundidad de la escena a un búfer de brillo que se desenfoca y se "
        "superpone a la imagen con el mismo código que **{{KeSpielbildMenue}}**. Las etapas con tcMod, tcGen environment/vector, rgbGen/alphaGen "
        "wave o animMap se mueven como en el juego (con el tiempo de shader de **{{KeSpielbildMenue}}**), y el brillo también se ve en "
        "espejos, portales y efectos; las etapas de vídeo faltan hasta compilar. Las etapas con rgbGen vertex toman la luz por píxel en lugar de los colores de "
        "vértice, rgbGen lightingDiffuse es negro en el mundo (brushes, patches, misc_model) como en el juego e iluminado en las entidades "
        "que el juego dibuja en tiempo de ejecución, y alphaGen lightingSpecular usa la posición de luz fija del juego. El resplandor suave "
        "sigue `r_DynamicGlow` del conjunto de reglas como **{{KeSpielbildMenue}}** (activado en Movie Duels, desactivado en OpenJK); se cambia con "
        "**{{KeLView}} > {{KeEchtMenue}} > {{MapGlow}}** o en el menú contextual de la luz en tiempo real, el mismo interruptor que **{{MapGlow}}** en la pestaña Mission. La luz del editor (sin luz en tiempo real) muestra solo la imagen del editor, como NetRadiant-Custom.",
        "**Další fáze a glow:** kromě první fáze s jejím světlem kreslí světlo v reálném čase další fáze shaderu jako hra "
        "(RB_StageIteratorGeneric) - například `{ map $lightmap } { map textura blendFunc GL_DST_COLOR GL_ZERO } "
        "{ map textura_glw blendFunc GL_ONE GL_ONE glow }`: první dvě tvoří osvětlenou texturu, třetí se přidá navrch. Fáze s `glow` také "
        "září jako ve hře: jdou s hloubkou scény do zářícího bufferu, který se rozmaže a položí přes obraz stejným kódem jako "
        "**{{KeSpielbildMenue}}**. Fáze s tcMod, tcGen environment/vector, rgbGen/alphaGen wave nebo animMap se "
        "pohybují jako ve hře (v čase shaderu z **{{KeSpielbildMenue}}**) a záře je vidět i v zrcadle, v portálu a na efektech; video fáze "
        "chybí až do sestavení. Fáze s rgbGen vertex berou světlo po pixelech místo barev vrcholů, rgbGen lightingDiffuse je na "
        "světě (brushe, patche, misc_model) černé jako ve hře a na entitách, které hra kreslí za běhu, osvětlené, alphaGen "
        "lightingSpecular počítá s pevnou polohou světla hry. Měkká záře se řídí `r_DynamicGlow` sady pravidel jako "
        "**{{KeSpielbildMenue}}** (v Movie Duels zapnuto, v OpenJK vypnuto); přepíná se přes **{{KeLView}} > {{KeEchtMenue}} > {{MapGlow}}** nebo v kontextové nabídce "
        "světla v reálném čase - stejný přepínač jako **{{MapGlow}}** na kartě Mission. Světlo editoru (bez "
        "světla v reálném čase) ukazuje jen obrázek editoru, jako NetRadiant-Custom."),
    "glow_bild": (
        "A panel with a glow shader in real-time light: the added glow texture and the soft glow around it.",
        "Eine Platte mit Glow-Shader im Echtzeit-Licht: die aufaddierte Leuchttextur und der weiche Schein darum.",
        "实时光照中使用发光着色器的面板:叠加的发光纹理及其周围柔和的光晕。",
        "リアルタイムライトでグローシェーダーを使ったパネル:加算されたグローテクスチャと、その周りの柔らかな光。",
        "Un panel con un shader de glow en la luz en tiempo real: la textura de brillo sumada y el resplandor suave alrededor.",
        "Deska se shaderem glow ve světle v reálném čase: přičtená zářící textura a měkká záře kolem ní."),
    "spiegeln": (
        "**Mirrored models:** after **Flip X/Y/Z** a model gets `modelscale_vec` with negative axes. A `misc_model` is turned around by "
        "q3map2 when it bakes it in, so the camera shows its outside in every view. Models the game loads at run time "
        "(`misc_model_static`, `misc_model_breakable`) are drawn by the game without turning them around - you see their inside; the camera "
        "shows them the same way, and the map check warns about them. Two mirrored axes are a rotation and look right everywhere.",
        "**Gespiegelte Modelle:** nach **Flip X/Y/Z** bekommt ein Modell `modelscale_vec` mit negativen Achsen. Ein `misc_model` dreht "
        "q3map2 beim Einbacken um, die Kamera zeigt es darum in jeder Ansicht von außen. Modelle, die das Spiel zur Laufzeit lädt "
        "(`misc_model_static`, `misc_model_breakable`), zeichnet das Spiel ohne Umdrehen - man sieht ihr Inneres; die Kamera zeigt sie "
        "ebenso, und die Kartenprüfung warnt davor. Zwei gespiegelte Achsen sind eine Drehung und sehen überall richtig aus.",
        "**镜像模型:**执行 **Flip X/Y/Z** 后,模型会得到带负轴的 `modelscale_vec`。q3map2 在烘焙 `misc_model` 时会把它翻转过来,因此摄像机在每个视图中"
        "都显示其外侧。游戏在运行时加载的模型(`misc_model_static`、`misc_model_breakable`)由游戏直接绘制而不翻转——会看到其内侧;摄像机也同样显示,"
        "地图检查会对此发出警告。两个镜像轴等于一次旋转,在任何地方看起来都正确。",
        "**反転したモデル:****Flip X/Y/Z** の後、モデルには負の軸を持つ `modelscale_vec` が付きます。`misc_model` は q3map2 が焼き込むときに裏返すので、"
        "カメラはどのビューでも外側を表示します。ゲームが実行時に読み込むモデル(`misc_model_static`、`misc_model_breakable`)は、ゲームが裏返さずに描くため"
        "内側が見えます。カメラも同じように表示し、マップチェックが警告します。反転した軸が 2 つなら回転と同じで、どこでも正しく見えます。",
        "**Modelos reflejados:** tras **Flip X/Y/Z** un modelo recibe `modelscale_vec` con ejes negativos. q3map2 da la vuelta a un "
        "`misc_model` al integrarlo, así que la cámara muestra su exterior en todas las vistas. Los modelos que el juego carga en tiempo de "
        "ejecución (`misc_model_static`, `misc_model_breakable`) los dibuja el juego sin darles la vuelta: se ve su interior; la cámara los "
        "muestra igual y la comprobación del mapa avisa de ellos. Dos ejes reflejados son un giro y se ven bien en todas partes.",
        "**Zrcadlené modely:** po **Flip X/Y/Z** dostane model `modelscale_vec` se zápornými osami. `misc_model` při zapečení otočí "
        "q3map2, kamera ho proto v každém pohledu ukazuje zvenku. Modely, které hra načítá za běhu (`misc_model_static`, "
        "`misc_model_breakable`), kreslí hra bez otočení - je vidět jejich vnitřek; kamera je ukazuje stejně a kontrola mapy na ně upozorní. "
        "Dvě zrcadlené osy jsou otočení a vypadají všude správně."),
    "effekte": (
        "**Effects as in the game:** the game keeps at most 1200 living effect particles of all effects together and plays an `fx_runner` only while it is in the PVS of the player. **{{KeSpielbildMenue}}** shows exactly that (the built map has the visibility table). The real-time light has no visibility table, so it keeps drawing every effect and only reports it: when the game would hold more particles at once than fit, a line at the top right says how many it would want, how many would stay (without PVS) and which effect wants the most. Switch it with **{{KeLView}} > {{KeEchtMenue}} > {{MapEffectsAsGame}}** or in the right-click menu of the real-time light - the same switch as **{{MapEffectsAsGame}}** in the view settings of the Mission tab.",
        "**Effekte wie im Spiel:** Das Spiel hält für alle Effekte zusammen höchstens 1200 lebende Teilchen und spielt einen `fx_runner` nur, solange er im PVS des Spielers ist. **{{KeSpielbildMenue}}** zeigt genau das (die gebaute Karte hat die Sichttabelle). Das Echtzeit-Licht hat keine Sichttabelle; es zeichnet deshalb weiter jeden Effekt und meldet es nur: Hielte das Spiel mehr Teilchen gleichzeitig, als Platz haben, sagt eine Zeile oben rechts, wie viele es wollte, wie viele blieben (ohne PVS) und welcher Effekt am meisten will. Umschalten mit **{{KeLView}} > {{KeEchtMenue}} > {{MapEffectsAsGame}}** oder im Rechtsklick-Menü des Echtzeit-Lichts - derselbe Schalter wie **{{MapEffectsAsGame}}** in den Ansichtseinstellungen des Mission-Tabs.",
        "**特效与游戏一致:**游戏中所有特效合计最多保留 1200 个存活粒子,`fx_runner` 只有在玩家的 PVS 内才播放。**{{KeSpielbildMenue}}** 正是如此显示(编译后的地图带有可见性表)。实时光照没有可见性表,因此仍绘制所有特效,只做提示:当游戏同时需要的粒子超过容量时,右上角的一行会说明游戏想要多少、会保留多少(不含 PVS)以及哪个特效需要最多。可用 **{{KeLView}} > {{KeEchtMenue}} > {{MapEffectsAsGame}}** 或实时光照的右键菜单切换——与任务选项卡视图设置中的 **{{MapEffectsAsGame}}** 是同一个开关。",
        "**ゲーム通りのエフェクト:**ゲームはすべてのエフェクト合計で最大 1200 個の生存パーティクルしか保持せず、`fx_runner` はプレイヤーの PVS 内にある間だけ再生します。**{{KeSpielbildMenue}}** はそのとおりに表示します(ビルドしたマップには可視性テーブルがあります)。リアルタイムライトには可視性テーブルがないため、すべてのエフェクトを描画し続け、知らせるだけです:ゲームが同時に収まる以上のパーティクルを必要とするとき、右上の 1 行に、ゲームが求める数、残る数(PVS なし)、最も多く求めるエフェクトが表示されます。**{{KeLView}} > {{KeEchtMenue}} > {{MapEffectsAsGame}}** またはリアルタイムライトの右クリックメニューで切り替えます - ミッションタブの表示設定の **{{MapEffectsAsGame}}** と同じスイッチです。",
        "**Efectos como en el juego:** el juego mantiene como máximo 1200 partículas de efecto vivas de todos los efectos juntos y solo reproduce un `fx_runner` mientras está en el PVS del jugador. **{{KeSpielbildMenue}}** muestra exactamente eso (el mapa compilado tiene la tabla de visibilidad). La luz en tiempo real no tiene tabla de visibilidad, así que sigue dibujando todos los efectos y solo lo avisa: si el juego necesitara a la vez más partículas de las que caben, una línea arriba a la derecha dice cuántas querría, cuántas quedarían (sin PVS) y qué efecto pide más. Se cambia con **{{KeLView}} > {{KeEchtMenue}} > {{MapEffectsAsGame}}** o en el menú contextual de la luz en tiempo real - el mismo interruptor que **{{MapEffectsAsGame}}** en los ajustes de la vista de la pestaña Mission.",
        "**Efekty jako ve hře:** hra drží pro všechny efekty dohromady nejvýše 1200 živých částic a `fx_runner` přehrává jen, dokud je v PVS hráče. **{{KeSpielbildMenue}}** ukazuje přesně to (sestavená mapa má tabulku viditelnosti). Světlo v reálném čase tabulku viditelnosti nemá, proto dál kreslí každý efekt a jen na to upozorní: kdyby hra potřebovala najednou víc částic, než se vejde, řádek vpravo nahoře řekne, kolik by chtěla, kolik by zůstalo (bez PVS) a který efekt chce nejvíc. Přepíná se přes **{{KeLView}} > {{KeEchtMenue}} > {{MapEffectsAsGame}}** nebo v kontextové nabídce světla v reálném čase - stejný přepínač jako **{{MapEffectsAsGame}}** v nastavení zobrazení na kartě Mission."),
}

ES = {t[0]: t[4] for t in X.values()}
CS = {t[0]: t[5] for t in X.values()}


def _t(schluessel):
    from inhalt_basis import T
    t = X[schluessel]
    return T(t[0], t[1], t[2], t[3])


def einhaengen(tempo):
    """Glow (mit Bild) und gespiegelte Modelle nach dem Gras-Bild h_r2a_gras (karte_tempo)."""
    b = tempo["bloecke"]
    i = next(n for n, x in enumerate(b) if x[0] == "img" and x[1] == "h_r2a_gras")
    b.insert(i + 1, ("p", _t("glow")))
    b.insert(i + 2, ("img", "h_r3_glow", _t("glow_bild")))
    b.insert(i + 3, ("note", _t("spiegeln")))
    b.insert(i + 4, ("note", _t("effekte")))   # EFXGRENZE: Effects as in game
