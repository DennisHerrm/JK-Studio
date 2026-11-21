# -*- coding: utf-8 -*-
"""Oberflaechentexte von EFXGRENZE (20.11.2026: Effekte wie im Spiel - der Vorrat MAX_EFFECTS 1200, PVS und cullrange).

Das Spiel hat fuer alle Effekte zusammen hoechstens 1200 lebende Primitive und raeumt bei vollem Vorrat den ersten Platz; ein
fx_runner spielt nur, wenn er im PVS ist; cullrange laesst Teile weit entfernter Effekte weg. Der Schalter stellt das in der
Mission-Vorschau und im Spielbild der Karte her (ab Werk an); aus zeigt alle Laeufer ohne Vorrat wie bisher.
Begriffe wie die vorhandenen Texte der Vorschau (MapShowPlayer: "exactly like the game").
Je Zeile: Kennung, English, Deutsch, 中文, 日本語, Español, Čeština.
"""

ZEILEN = [
    ("MapEffectsAsGame", "Effects as in game", "Effekte wie im Spiel", "特效与游戏一致", "エフェクトをゲーム通りに", "Efectos como en el juego",
     "Efekty jako ve hře"),
    ("MapEffectsAsGameHint",
     "On (default): effects like the game. The game keeps at most 1200 living effect particles of all effects together "
     "(MAX_EFFECTS); when they are used up, every new particle clears the first slot, so long-lived smoke keeps its place and "
     "short fire and sparks get thin. An fx_runner only plays while it is in the PVS of the camera (or of the player when the "
     "camera is off), and parts with cullrange stay away from distant effects. Off: every fx_runner plays everywhere without "
     "the limit - to look at an effect the game is hiding right now.",
     "An (Vorgabe): Effekte wie im Spiel. Das Spiel hält für alle Effekte zusammen höchstens 1200 lebende Teilchen "
     "(MAX_EFFECTS); ist der Vorrat verbraucht, räumt jedes neue Teilchen den ersten Platz - langlebiger Rauch behält seinen "
     "Platz, kurzes Feuer und Funken werden dünn. Ein fx_runner spielt nur, solange er im PVS der Kamera ist (bzw. des Spielers, "
     "wenn die Kamera aus ist), und Teile mit cullrange fehlen bei fernen Effekten. Aus: jeder fx_runner spielt überall ohne die "
     "Grenze - um einen Effekt anzusehen, den das Spiel gerade ausblendet.",
     "开启(默认):特效与游戏一致。游戏中所有特效合计最多保留 1200 个存活的特效粒子(MAX_EFFECTS);用尽后,每个新粒子都会清除第一个位置,"
     "因此寿命长的烟雾保住位置,短暂的火焰和火花变得稀疏。fx_runner 只有在摄像机(摄像机关闭时为玩家)的 PVS 内才播放,带有 cullrange "
     "的部分在远处的特效上不出现。关闭:每个 fx_runner 在任何地方都播放且不受限制 - 用于查看游戏当前隐藏的特效。",
     "オン(既定):ゲームと同じエフェクト。ゲームはすべてのエフェクト合計で最大 1200 個の生存パーティクルしか保持しません(MAX_EFFECTS)。"
     "使い切ると新しいパーティクルが毎回最初のスロットを消すため、寿命の長い煙は場所を保ち、短い炎や火花は薄くなります。fx_runner は"
     "カメラ(カメラがオフのときはプレイヤー)の PVS 内にある間だけ再生され、cullrange のある部分は遠くのエフェクトでは出ません。"
     "オフ:すべての fx_runner が制限なしにどこでも再生されます - ゲームが今隠しているエフェクトを見るためです。",
     "Activado (predeterminado): efectos como en el juego. El juego mantiene como máximo 1200 partículas de efecto vivas de "
     "todos los efectos juntos (MAX_EFFECTS); cuando se agotan, cada partícula nueva vacía la primera plaza, así que el humo "
     "de larga vida conserva su sitio y el fuego y las chispas breves se vuelven escasos. Un fx_runner solo se reproduce "
     "mientras está en el PVS de la cámara (o del jugador cuando la cámara está apagada), y las partes con cullrange faltan en "
     "los efectos lejanos. Desactivado: cada fx_runner se reproduce en todas partes sin el límite - para ver un efecto que el "
     "juego oculta en este momento.",
     "Zapnuto (výchozí): efekty jako ve hře. Hra drží pro všechny efekty dohromady nejvýše 1200 živých částic (MAX_EFFECTS); "
     "když dojdou, každá nová částice uvolní první místo, takže dlouho žijící kouř si místo podrží a krátký oheň a jiskry "
     "prořídnou. fx_runner hraje jen, dokud je v PVS kamery (nebo hráče, když je kamera vypnutá), a části s cullrange u "
     "vzdálených efektů chybí. Vypnuto: každý fx_runner hraje všude bez omezení - k prohlédnutí efektu, který hra právě "
     "skrývá."),
    ("KeEffekteVorrat",
     "Effects: %d at once - the game keeps at most 1200, about %d %% would stay (without PVS); most: %s (%d fx_runner)",
     "Effekte: %d gleichzeitig - das Spiel hält höchstens 1200, rund %d %% blieben (ohne PVS); am meisten: %s (%d fx_runner)",
     "特效:同时 %d 个 - 游戏最多保留 1200 个,约 %d %% 会保留(不含 PVS);最多:%s(%d 个 fx_runner)",
     "エフェクト:同時に %d 個 - ゲームは最大 1200 個まで保持し、約 %d %% が残ります(PVS なし);最多:%s(fx_runner %d 個)",
     "Efectos: %d a la vez - el juego mantiene como máximo 1200, quedaría un %d %% aproximadamente (sin PVS); más: %s (%d fx_runner)",
     "Efekty: %d najednou - hra drží nejvýše 1200, zůstalo by asi %d %% (bez PVS); nejvíc: %s (%d fx_runner)"),
]


def zeilen_vier():
    """(Kennung, en, de, zh, ja) fuer tools/gen_i18n.py"""
    return [z[:5] for z in ZEILEN]


def texte(sprache):
    """Kennung -> Text fuer tools/i18n_sprache_es.py und _cs.py"""
    nr = {"es": 5, "cs": 6}[sprache]
    return {z[0]: z[nr] for z in ZEILEN}
