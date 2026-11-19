# -*- coding: utf-8 -*-
"""Oberflaechentexte von KAMPF (19.11.2026: Kaempfe in Zwischensequenzen der Mission-Vorschau wie im Spiel).

Gemeldet von shank: "die Cutscenes stimmen nicht, wenn es fight scenes gibt ... Laufen die nur entlang statt zu
kaempfen." Das Spiel wuerfelt die Zuege (SET_FIRE_WEAPON im Kinomodus, PM_WeaponLightsaber); die Vorschau tut es
jetzt auch - wiederholbar ueber eine Saat. Begriffe wie die vorhandenen Texte der Vorschau (MapAnimStyle,
MapTurnAnims: "like in the game").
Je Zeile: Kennung, English, Deutsch, 中文, 日本語, Español, Čeština.
"""

ZEILEN = [
    ("KampfSaat", "Fight seed", "Kampf-Saat", "战斗种子", "戦闘シード", "Semilla del combate", "Semínko souboje"),
    ("KampfSaatHint",
     "Lightsaber fights in cutscenes are rolled like in the game (SET_FIRE_WEAPON in cinematic mode: the engine picks the strikes). "
     "The same scene with the same seed always gives the same fight, so jumping back and forth on the timeline stays stable. "
     "Another number gives another fight.",
     "Lichtschwertkämpfe in Zwischensequenzen werden gewürfelt wie im Spiel (SET_FIRE_WEAPON im Kinomodus: die Engine wählt die Schläge). "
     "Dieselbe Szene mit derselben Saat ergibt immer denselben Kampf, damit Vor- und Zurückspringen auf der Zeitleiste stabil bleibt. "
     "Eine andere Zahl ergibt einen anderen Kampf.",
     "过场动画中的光剑战斗与游戏中一样随机生成 (电影模式下的 SET_FIRE_WEAPON: 由引擎选择招式)。"
     "同一场景使用同一种子总是得到相同的战斗, 因此在时间轴上前后跳转保持稳定。换一个数字就得到另一场战斗。",
     "カットシーンのライトセーバー戦はゲームと同じく乱数で決まります (シネマティックモードの SET_FIRE_WEAPON: エンジンが技を選びます)。"
     "同じシーンと同じシードなら常に同じ戦闘になるため、タイムライン上で前後にジャンプしても安定しています。別の数値にすると別の戦闘になります。",
     "Los combates con sable de luz de las escenas se sortean como en el juego (SET_FIRE_WEAPON en modo cinemático: el motor elige los golpes). "
     "La misma escena con la misma semilla da siempre el mismo combate, así que saltar adelante y atrás en la línea de tiempo se mantiene estable. "
     "Otro número da otro combate.",
     "Souboje se světelnými meči ve filmových scénách se losují jako ve hře (SET_FIRE_WEAPON ve filmovém režimu: údery vybírá engine). "
     "Stejná scéna se stejným semínkem dá vždy stejný souboj, takže skoky vpřed a vzad na časové ose zůstávají stabilní. "
     "Jiné číslo dá jiný souboj."),
    ("KampfVariante", "Another variant", "Andere Variante", "换一种打法", "別のバリエーション", "Otra variante", "Jiná varianta"),
    ("KampfVarianteHint",
     "Rolls the lightsaber fights of this scene again (next fight seed). In the game every run is different too.",
     "Würfelt die Lichtschwertkämpfe dieser Szene neu (nächste Kampf-Saat). Auch im Spiel ist jeder Durchlauf anders.",
     "重新随机生成此场景的光剑战斗 (下一个战斗种子)。在游戏中每次播放也都不同。",
     "このシーンのライトセーバー戦を振り直します (次の戦闘シード)。ゲームでも毎回違う展開になります。",
     "Vuelve a sortear los combates con sable de luz de esta escena (siguiente semilla del combate). En el juego cada pasada también es distinta.",
     "Znovu vylosuje souboje se světelnými meči v této scéně (další semínko souboje). I ve hře je každý průběh jiný."),
]


def zeilen_vier():
    """(Kennung, en, de, zh, ja) fuer tools/gen_i18n.py"""
    return [z[:5] for z in ZEILEN]


def texte(sprache):
    """Kennung -> Text fuer tools/i18n_sprache_es.py und _cs.py"""
    nr = {"es": 5, "cs": 6}[sprache]
    return {z[0]: z[nr] for z in ZEILEN}
