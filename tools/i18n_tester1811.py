# -*- coding: utf-8 -*-
"""Oberflaechentexte von TESTER1811 (18.11.: Meldung eines Testers zur Echtzeit-Ansicht des Karten-Editors).

Zwei Schalter der Echtzeit-Ansicht (View-Menue und Rechtsklick in der Kamera): was sich im Spiel von selbst bewegt, und das
Wetter der Karte. Begriffe wie die vorhandenen Texte (Stufe 7 "Real-time light", Stufe 9d "Real-time effects").
Je Zeile: Kennung, English, Deutsch, 中文, 日本語, Español, Čeština.
"""

ZEILEN = [
    ("KeEchtBewegung", "Show motion", "Bewegung zeigen", "显示运动", "動きを表示", "Mostrar movimiento", "Zobrazit pohyb"),
    ("KeEchtBewegungTip",
     "With the real-time light on, the camera moves what the game moves by itself when the map starts: func_bobbing, func_rotating with "
     "START_ON, func_pendulum and a func_train without targetname - with the formulas of the game, time starting at 0 when switched on. "
     "Doors, buttons and everything that waits for a trigger stay at rest. A selected entity stands at its place in the map; selection, "
     "handles, sizes and snapping always use the map, and saving never writes a moved position. The light is the light of the place in the "
     "map: in the game the part carries its lightmap along.",
     "Mit Echtzeit-Licht bewegt die Kamera, was das Spiel beim Start der Karte von selbst bewegt: func_bobbing, func_rotating mit START_ON, "
     "func_pendulum und ein func_train ohne targetname - mit den Formeln des Spiels, die Zeit beginnt beim Einschalten bei 0. Türen, Knöpfe "
     "und alles, was auf einen Auslöser wartet, bleibt in Ruhe. Eine gewählte Entity steht an ihrem Platz in der Karte; Auswahl, Griffe, "
     "Maße und Fang rechnen immer mit der Karte, und Speichern schreibt nie eine bewegte Lage. Das Licht ist das des Platzes in der Karte: "
     "im Spiel trägt das Teil seine Lightmap mit.",
     "开启实时光照后, 摄像机会让游戏在地图开始时自行运动的物体动起来: func_bobbing、带 START_ON 的 func_rotating、func_pendulum 以及没有 "
     "targetname 的 func_train - 使用游戏的公式, 时间从开启时的 0 开始。门、按钮和所有等待触发的物体保持静止。被选中的实体停在它在地图中的位置; "
     "选择、手柄、尺寸和吸附始终以地图为准, 保存时绝不会写入运动后的位置。光照取自地图中的位置: 在游戏中, 物体会带着自己的光照贴图一起移动。",
     "リアルタイムライトがオンのとき、マップ開始時にゲームがひとりでに動かすものをカメラ内で動かします: func_bobbing、START_ON 付きの "
     "func_rotating、func_pendulum、targetname のない func_train - ゲームと同じ式で、時間はオンにした時点の 0 から始まります。ドアやボタンなど、"
     "トリガーを待つものは静止したままです。選択中のエンティティはマップ上の位置に止まります。選択、ハンドル、寸法、スナップは常にマップを基準にし、"
     "保存で動いた位置が書き込まれることはありません。ライトはマップ上の位置のものです: ゲームではパーツが自分のライトマップを持ったまま動きます。",
     "Con la luz en tiempo real activada, la cámara mueve lo que el juego mueve por sí solo al empezar el mapa: func_bobbing, func_rotating con "
     "START_ON, func_pendulum y un func_train sin targetname - con las fórmulas del juego, el tiempo empieza en 0 al activarlo. Puertas, botones "
     "y todo lo que espera un disparador permanecen en reposo. Una entidad seleccionada se queda en su sitio en el mapa; la selección, los "
     "tiradores, las medidas y el ajuste usan siempre el mapa, y al guardar nunca se escribe una posición movida. La luz es la del sitio en el "
     "mapa: en el juego la pieza lleva consigo su lightmap.",
     "Se zapnutým světlem v reálném čase kamera hýbe tím, čím hra hýbe sama od startu mapy: func_bobbing, func_rotating se START_ON, "
     "func_pendulum a func_train bez targetname - podle vzorců hry, čas začíná při zapnutí od 0. Dveře, tlačítka a vše, co čeká na spouštěč, "
     "zůstává v klidu. Vybraná entita stojí na svém místě v mapě; výběr, úchyty, rozměry a přichytávání vždy počítají s mapou a uložení nikdy "
     "nezapíše posunutou polohu. Světlo je světlo místa v mapě: ve hře si díl nese svou lightmapu s sebou."),
    ("KeEchtWetter", "Show weather", "Wetter zeigen", "显示天气", "天候を表示", "Mostrar el tiempo", "Zobrazit počasí"),
    ("KeEchtWetterTip",
     "With the real-time light on, the camera shows the weather of the map as the game does: snow, rain, acid rain, fog clouds, space dust and "
     "wind from fx_snow, fx_rain, fx_wind and fx_spacedust (under Movie Duels also fx_lava and the Weather file of the map) - straight from the "
     "entities of the open map, without building. Change an entity and the picture follows. The textured view without real-time light stays as "
     "it is.",
     "Mit Echtzeit-Licht zeigt die Kamera das Wetter der Karte wie das Spiel: Schnee, Regen, Säureregen, Nebelwolken, Raumstaub und Wind aus "
     "fx_snow, fx_rain, fx_wind und fx_spacedust (unter Movie Duels auch fx_lava und die Weather-Datei der Karte) - direkt aus den Entities der "
     "offenen Karte, ohne Bauen. Ändert man eine Entity, folgt das Bild. Die Texturansicht ohne Echtzeit-Licht bleibt, wie sie ist.",
     "开启实时光照后, 摄像机会像游戏一样显示地图的天气: 来自 fx_snow、fx_rain、fx_wind 和 fx_spacedust 的雪、雨、酸雨、雾团、太空尘埃和风 "
     "(在 Movie Duels 下还包括 fx_lava 和地图的 Weather 文件) - 直接取自当前地图的实体, 无需编译。修改实体后画面随之变化。"
     "没有实时光照的纹理视图保持不变。",
     "リアルタイムライトがオンのとき、カメラはマップの天候をゲームと同じように表示します: fx_snow、fx_rain、fx_wind、fx_spacedust による雪、雨、"
     "酸性雨、霧の雲、宇宙塵、風 (Movie Duels では fx_lava とマップの Weather ファイルも) - 開いているマップのエンティティから直接、ビルドなしで。"
     "エンティティを変更すると画面も追従します。リアルタイムライトなしのテクスチャ表示はそのままです。",
     "Con la luz en tiempo real activada, la cámara muestra el tiempo del mapa como el juego: nieve, lluvia, lluvia ácida, nubes de niebla, "
     "polvo espacial y viento de fx_snow, fx_rain, fx_wind y fx_spacedust (con Movie Duels también fx_lava y el archivo Weather del mapa) - "
     "directamente de las entidades del mapa abierto, sin compilar. Si cambia una entidad, la imagen la sigue. La vista con texturas sin luz en "
     "tiempo real queda como está.",
     "Se zapnutým světlem v reálném čase kamera ukazuje počasí mapy jako hra: sníh, déšť, kyselý déšť, oblaka mlhy, vesmírný prach a vítr z "
     "fx_snow, fx_rain, fx_wind a fx_spacedust (v Movie Duels také fx_lava a soubor Weather mapy) - přímo z entit otevřené mapy, bez sestavení. "
     "Změníte-li entitu, obraz ji následuje. Texturovaný pohled bez světla v reálném čase zůstává, jak je."),
    # PRUEF2111 (Entscheidung main 21.11.): die vier Schalter der Echtzeit-Ansicht stehen im View-Menue in einem Untermenue
    ("KeEchtMenue", "Real-time view", "Echtzeit-Ansicht", "实时视图", "リアルタイムビュー", "Vista en tiempo real", "Pohled v reálném čase"),
    # PRUEF2 (Auftrag main 21.11.): die Programm-Einstellungen am Ende des View-Menues des Karten-Editors in einem Untermenue
    ("KeProgMenue", "Program settings", "Programm-Einstellungen", "程序设置", "プログラム設定", "Ajustes del programa", "Nastavení programu"),
]


def zeilen_vier():
    """(Kennung, en, de, zh, ja) fuer tools/gen_i18n.py"""
    return [z[:5] for z in ZEILEN]


def texte(sprache):
    """Kennung -> Text fuer tools/i18n_sprache_es.py und _cs.py"""
    nr = {"es": 5, "cs": 6}[sprache]
    return {z[0]: z[nr] for z in ZEILEN}
