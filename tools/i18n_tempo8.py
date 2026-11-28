# -*- coding: utf-8 -*-
"""Oberflaechentexte von TEMPO8 (28.11.: ein Verzeichnis des Texturbrowsers liest die Masse seiner Bilder in Arbeitsfaeden).

Solange das dauert, zeigt der Browser oben links, was er liest - wie das Fenster "Loading Textures" von NetRadiant-Custom
(texwindow.cpp:1203, ScopeDisableScreenUpdates( dirName, "Loading Textures" )), aber ohne das Fenster zu sperren.
Je Zeile: Kennung, English, Deutsch, 中文, 日本語, Español, Čeština.
"""

ZEILEN = [
    ("KeTexLaden", "Loading Textures", "Lade Texturen", "正在加载纹理", "テクスチャを読み込み中", "Cargando texturas", "Načítání textur"),
]


def zeilen_vier():
    """(Kennung, en, de, zh, ja) fuer tools/gen_i18n.py"""
    return [z[:5] for z in ZEILEN]


def texte(sprache):
    """Kennung -> Text fuer tools/i18n_sprache_es.py und _cs.py"""
    nr = {"es": 5, "cs": 6}[sprache]
    return {z[0]: z[nr] for z in ZEILEN}
