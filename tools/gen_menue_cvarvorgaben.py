# -*- coding: utf-8 -*-
"""Erzeugt src/menue/cvarvorgaben.inc: die Start-Cvars der SP-Oberflaeche wie die Engine sie
anlegt - UI_Init (code/ui/ui_atoms.cpp: ui.Cvar_Create) und die cvarTable von
code/ui/ui_main.cpp, je fuer OpenJK (Jedi Academy) und Movie Duels; fuer den Mehrspieler
(M5) CL_Init (codemp/client/cl_main.cpp) und codemp/ui/ui_xcvar.h aus OpenJK (Movie Duels hat
keine Mehrspieler-Quellen veroeffentlicht - MD-MP nimmt dieselben Vorgaben).
Aufruf: python tools/gen_menue_cvarvorgaben.py <OpenJK-Quellen> <MovieDuels-Quellen>"""
import os, re, sys

# NEBEL2: Zweige des Praeprozessors wie im gebauten Spiel. Vorher las der Erzeuger beide Zweige und nahm
# den ersten Treffer - bei "#ifdef JK2_MODE ... #else ..." also den Wert von Jedi Outcast (OpenJK
# code/rd-vanilla/tr_init.cpp:1603-1607 r_drawfog "1" statt "2", code/client/cl_main.cpp:1287-1302 name
# "Kyle" statt "Jaden"). Jedi Academy (SP und MP) und Movie Duels: JK2_MODE fehlt (OpenJK
# code/CMakeLists.txt:451 setzt es nur fuer das JK2-Ziel); Windows-Client in der Release-Fassung:
# _WIN32 gesetzt, MACOS_X/__APPLE__, DEDICATED, _DEBUG und G2_PERFORMANCE_ANALYSIS nicht. Unbekannte
# Bedingungen (USE_OPENAL, FINAL_BUILD, NEW_FEEDER ..., "#if" mit Ausdruck) bleiben wie bisher: beide Zweige.
GESETZT = {"_WIN32"}
NICHT_GESETZT = {"JK2_MODE", "MACOS_X", "__APPLE__", "DEDICATED", "_DEBUG", "G2_PERFORMANCE_ANALYSIS"}

def ohne_tote_zweige(t):
    """Leert die Zeilen der Zweige, die der Compiler mit GESETZT/NICHT_GESETZT verwirft."""
    aus = []
    stapel = []   # je Ebene: [Eltern aktiv, Zweig aktiv, bekannt, schon ein Zweig genommen]
    def aktiv():
        return all(e[0] and e[1] for e in stapel)
    for zeile in t.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)", zeile)
        if m:
            art, rest = m.group(1), re.sub(r"//.*|/\*.*", "", m.group(2)).strip()
            if art in ("ifdef", "ifndef", "if"):
                eltern = aktiv()
                bekannt, wahr = False, True
                if art in ("ifdef", "ifndef") and (rest in GESETZT or rest in NICHT_GESETZT):
                    bekannt, wahr = True, (rest in GESETZT) == (art == "ifdef")
                elif art == "if" and rest in ("0", "1"):
                    bekannt, wahr = True, rest == "1"
                stapel.append([eltern, wahr, bekannt, wahr])
            elif art == "elif" and stapel:
                e = stapel[-1]
                if e[2] and e[3]:
                    e[1] = False
                else:   # Ausdruck unbekannt: wie bisher mitlesen
                    e[1], e[2] = True, False
            elif art == "else" and stapel:
                e = stapel[-1]
                e[1] = (not e[3]) if e[2] else True
                e[3] = True
            elif art == "endif" and stapel:
                stapel.pop()
            aus.append("")
            continue
        aus.append(zeile if aktiv() else "")
    return "\n".join(aus)

def quelle(pfad):
    return ohne_tote_zweige(open(pfad, encoding="latin-1").read())

def lies(wurzel):
    werte = {}
    t = quelle(os.path.join(wurzel, "code", "ui", "ui_main.cpp"))
    for name, wert in re.findall(r'\{\s*&\w+\s*,\s*"(\w+)"\s*,\s*"([^"]*)"', t):
        werte.setdefault(name.lower(), wert)
    t = quelle(os.path.join(wurzel, "code", "ui", "ui_atoms.cpp"))
    for name, wert in re.findall(r'ui\.Cvar_Create\s*\(\s*"(\w+)"\s*,\s*"([^"]*)"', t):
        werte[name.lower()] = wert   # UI_Init nach der Tabelle: gewinnt
    return werte

def lies_mp(wurzel):
    # M5: Mehrspieler - die Cvars, die der Server (sv_hostname, sv_maxclients, fraglimit ...) und der
    # Client anlegen (codemp/client/cl_main.cpp CL_Init: Cvar_Get
    # "model" DEFAULT_MODEL"/default", char_color_* ...) und die UI-Tabelle codemp/ui/ui_xcvar.h
    # (XCVAR_DEF); der Client legt sie zuerst an, Cvar_Register aendert vorhandene Werte nicht.
    bg = open(os.path.join(wurzel, "codemp", "game", "bg_public.h"), encoding="latin-1").read()
    makros = dict(re.findall(r'#define\s+(DEFAULT_MODEL\w*)\s+"([^"]*)"', bg))
    werte = {}
    # Com_Init: SV_Init (sv_init.cpp, darin SV_BotInitCvars aus sv_bot.cpp) vor CL_Init
    for datei in (("server", "sv_init.cpp"), ("server", "sv_bot.cpp"), ("client", "cl_main.cpp")):
        t = quelle(os.path.join(wurzel, "codemp", *datei))
        for name, makro, wert in re.findall(r'Cvar_Get\s*\(\s*"(\w+)"\s*,\s*(\w*)\s*"([^"]*)"', t):
            werte.setdefault(name.lower(), makros.get(makro, "") + wert)
    t = quelle(os.path.join(wurzel, "codemp", "ui", "ui_xcvar.h"))
    for name, wert in re.findall(r'XCVAR_DEF\(\s*(\w+)\s*,\s*"([^"]*)"', t):
        werte.setdefault(name.lower(), wert)
    return werte
def lies_engine(wurzel, teil, sdl):
    # M7: was die Engine vor der Oberflaeche anlegt (Com_Init, Fenster, CL_Init, S_Init, R_Register) -
    # u. a. die Renderer-Cvars der Setup-Menues (r_textureMode, r_picmip, r_detailtextures ...).
    # Das erste Cvar_Get legt den Wert fest; spaetere (auch die der Oberflaeche) aendern ihn nicht.
    werte = {}
    dateien = [os.path.join(teil, "qcommon", "common.cpp")]
    if sdl:
        dateien.append(os.path.join("shared", "sdl", "sdl_window.cpp"))
    dateien += [os.path.join(teil, "client", "cl_main.cpp"), os.path.join(teil, "client", "snd_dma.cpp"),
                os.path.join(teil, "rd-vanilla", "tr_init.cpp")]
    for d in dateien:
        pfad = os.path.join(wurzel, d)
        if not os.path.isfile(pfad):
            continue
        t = re.sub(r"//[^\n]*", "", quelle(pfad))
        for name, wert in re.findall(r'Cvar_Get\s*\(\s*"(\w+)"\s*,\s*"([^"]*)"', t):
            werte.setdefault(name.lower(), wert)
    return werte


oj, md, mp = lies(sys.argv[1]), lies(sys.argv[2]), lies_mp(sys.argv[1])
# Movie Duels: <code> liegt direkt unter dem Ordner (code/client ... ohne shared/sdl)
md_wurzel = os.path.dirname(os.path.normpath(sys.argv[2])) if os.path.basename(os.path.normpath(sys.argv[2])) == "code" else sys.argv[2]
eja, emd, emp = lies_engine(sys.argv[1], "code", True), lies_engine(md_wurzel, "code", False), lies_engine(sys.argv[1], "codemp", True)
zeilen = ["// cvarvorgaben.inc - erzeugt von tools/gen_menue_cvarvorgaben.py, nicht von Hand aendern.",
          "// Portiert aus OpenJK code/ui/ui_atoms.cpp (UI_Init) und code/ui/ui_main.cpp (cvarTable)",
          "// sowie den gleichen Dateien von Movie Duels (GPL v2, siehe LICENSE); M7: kEngine* aus",
          "// qcommon/common.cpp, shared/sdl/sdl_window.cpp, client/cl_main.cpp, client/snd_dma.cpp, rd-vanilla/tr_init.cpp.",
          "struct CvarVorgabe {", "    const char* name;", "    const char* wert;", "};"]
for titel, w in (("kVorgabenJa", oj), ("kVorgabenMd", md), ("kVorgabenMp", mp), ("kEngineJa", eja), ("kEngineMd", emd), ("kEngineMp", emp)):
    zeilen.append("const CvarVorgabe %s[] = {" % titel)
    for k in sorted(w):
        zeilen.append('    {"%s", "%s"},' % (k, w[k].replace("\\", "\\\\")))
    zeilen.append("};")
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "menue", "cvarvorgaben.inc"), "w", encoding="utf-8", newline="\n").write("\n".join(zeilen) + "\n")
print("cvarvorgaben:", len(oj), "JA,", len(md), "MD,", len(mp), "MP; Engine", len(eja), "JA,", len(emd), "MD,", len(emp), "MP")
