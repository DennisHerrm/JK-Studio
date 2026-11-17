"""Bildlauf: Handbuchbilder einer oder mehrerer Gruppen je Sprache aufnehmen (OFFEN613, Verfahren aus REST613).

Jeder Lauf bekommt einen eigenen Laufordner (Programm, data, Einstellungen), und der Laufordner wird fuer die Dauer des Laufs ein
eigenes Laufwerk (subst X: <Laufordner>): Programm X:\\jkstudio.exe, Arbeitsordner X:\\, Einstellungen X:\\einst, Fotos X:\\fotos,
BHED_MISSIONEN=X:\\missionen, BHED_HB_ZIEL=X:\\zz_taspir_tut.pk3. So zeigen die Bilder Karten, Bauten, Beispieldateien und
gespeicherte Staende als X:\\... und nie einen Pfad des Arbeitsbereichs oder des Benutzers (tools/handbuch/LIESMICH.md,
"Laufordner"; jedes Foto prueft das selbst, hb::bildOhneLaufpfad). Das Programm laeuft mit Leerlauf-Prioritaet, je Laufwerk ein
Lauf zur Zeit - mit zwei Laufwerken hoechstens zwei Programme nebeneinander.

Aufruf (Python mit -I):
  python -I tools/handbuch/bildlauf.py --exe <Ordner mit jkstudio.exe und data> --laeufe <Ordner fuer die Laufordner>
         --cfg <behaved.cfg> [--laufwerke X: W:] [--sprachen en de zh-Hans ja es cs] [--ziel <Ordner>] [--praefix hb]
         [--sekunden N] [--cfg-m7 <behaved.cfg mit den Original-Spieldaten>] [--var NAME=wert ...] [--] <gruppe> [<gruppe> ...]
  (--laufwerke und --sprachen nehmen mehrere Werte: danach "--" vor die Gruppen setzen)

Gruppen:
  handbuch      der grosse Lauf (BHED_EDITORTEST=handbuch ohne BHED_HB_NUR)
  hb:<name>     eine Gruppe des Handbuch-Laufs (BHED_HB_NUR=<name>, etwa hb:karte9d; kampfpunkte und wegmalen in 3840x2160@2)
  mb:<name>     eine Bildgruppe des Modell-Blocks (BHED_EDITORTEST=modellblock, BHED_MODELL_NUR=<name>, etwa mb:ap6hb)
  menue         die Bilder des Menue-Editors (BHED_EDITORTEST=menueeditor, BHED_MENUE_BILDER=1)
  m7            das Datapad von Jedi Academy (BHED_MENUE_NUR=m7, Einstellungen aus --cfg-m7)
  dock1         die Fensteranordnung (BHED_EDITORTEST=dock1, BHED_DOCK_NUR=fotos)
  tabfenster    Tabs als eigene Fenster (BHED_EDITORTEST=tabfenster, BHED_TF_NUR=fotos, 2560x1440@1.5)
  modus:<m>     ein anderer Selbsttest, der Handbuchbilder fotografiert (BHED_EDITORTEST=<m>, etwa modus:menueloeschen fuer
                menue_start_oeffnen, modus:geschuetze fuer geschuetz_feuer)

Spieldaten und Testdaten kommen aus der Umgebung des Aufrufers (BHED_JKA_BASIS, BHED_RT_GLA, BHED_MB_BELEGE, BHED_MB7_BSP ...)
oder aus --var; private Pfade stehen nur dort, nicht in diesem Werkzeug. --var NAME=wert gilt fuer jeden Lauf; <LW> im Wert ist
das Laufwerk des Laufs.

Ergebnis: je Lauf der Laufordner <laeufe>/<praefix>_<gruppe>_<sprache> (fotos/, jkstudio-detail.log) und eine Zeile mit
"Knopftest fertig" und den FEHLER-Zeilen; mit --ziel danach tools/handbuch/bilder.py <fotos> <sprache> <ziel> (zh-Hans -> zh).
Bilder werden nicht ins Handbuch kopiert: ansehen und von Hand uebernehmen. Rueckgabe 1, wenn ein Lauf FEHLER meldet oder nicht
fertig wird.
"""
import argparse
import concurrent.futures
import ctypes
import ctypes.wintypes
import os
import queue
import random
import shutil
import socket
import subprocess
import sys
import threading
import time

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(os.path.dirname(HIER))
LEERLAUF = 0x40   # IDLE_PRIORITY_CLASS: die Kindprozesse (bhed_q3map2) erben sie
GRENZE_KB = 8 * 1024 * 1024   # ueber 8 GB Arbeitsspeicher wird der Lauf beendet


def gruppe_variablen(gruppe):
    """(modus, Variablen, Sekunden) einer Gruppe."""
    if gruppe == "handbuch":
        return "handbuch", [], 3600
    if gruppe.startswith("hb:"):
        name = gruppe[3:]
        v = ["BHED_HB_NUR=" + name]
        if name in ("kampfpunkte", "wegmalen"):
            v.append("BHED_HB_FENSTER=3840x2160@2")
        return "handbuch", v, 2400
    if gruppe.startswith("mb:"):
        return "modellblock", ["BHED_MODELL_NUR=" + gruppe[3:]], 2400
    if gruppe == "menue":
        return "menueeditor", ["BHED_MENUE_BILDER=1"], 3600
    if gruppe == "m7":
        return "menueeditor", ["BHED_MENUE_NUR=m7"], 1800
    if gruppe == "dock1":
        return "dock1", ["BHED_DOCK_NUR=fotos"], 1800
    if gruppe == "tabfenster":
        return "tabfenster", ["BHED_TF_NUR=fotos", "BHED_HB_FENSTER=2560x1440@1.5"], 1800
    if gruppe.startswith("modus:") and len(gruppe) > 6:
        return gruppe[6:], [], 2400
    raise SystemExit("bildlauf: unbekannte Gruppe %r (handbuch, hb:<name>, mb:<name>, menue, m7, dock1, tabfenster, modus:<modus>)" % gruppe)


_SPERRE = threading.Lock()


def portbereich():
    """(erster Port, Handle) eines freien Bereichs von 64 Ports fuer BHED_BAU_PORT - wie tools/testrunde.py (_portbereich,
    _reservieren): dasselbe Raster 40000 + 64 k und derselbe benannte Mutex, so stoeren sich zwei Bildlaeufe, die Karten bauen,
    weder untereinander noch mit einer Testrunde nebenan ("Port nicht belegt"). (0, 0), wenn keiner frei ist."""
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateMutexW.restype = ctypes.wintypes.HANDLE
    k.CreateMutexW.argtypes = [ctypes.c_void_p, ctypes.wintypes.BOOL, ctypes.wintypes.LPCWSTR]
    k.CloseHandle.argtypes = [ctypes.wintypes.HANDLE]
    with _SPERRE:
        for _ in range(600):
            basis = 40000 + 64 * random.randrange(140)
            ctypes.set_last_error(0)
            h = k.CreateMutexW(None, False, "Local\\bhed_testrunde_bauport_%d" % basis)
            if not h:
                continue
            if ctypes.get_last_error() == 183:   # ERROR_ALREADY_EXISTS: ein anderer Lauf haelt ihn
                k.CloseHandle(h)
                continue
            frei = True
            for port in (basis, basis + 1, basis + 63):
                s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                try:
                    s.bind(("127.0.0.1", port))
                except OSError:
                    frei = False
                finally:
                    s.close()
                if not frei:
                    break
            if frei:
                return basis, h
            k.CloseHandle(h)
    return 0, 0


def portbereich_freigeben(h):
    if h:
        k = ctypes.WinDLL("kernel32", use_last_error=True)
        k.CloseHandle.argtypes = [ctypes.wintypes.HANDLE]
        k.CloseHandle(h)


def laufordner_anlegen(a, d, cfg, sprache):
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(os.path.join(d, "einst"))
    os.makedirs(os.path.join(d, "fotos"))
    shutil.copy(os.path.join(a.exe, "jkstudio.exe"), d)
    if os.path.exists(os.path.join(a.exe, "bhed_q3map2.exe")):
        shutil.copy(os.path.join(a.exe, "bhed_q3map2.exe"), d)
    shutil.copytree(os.path.join(a.exe, "data"), os.path.join(d, "data"))
    ziel = os.path.join(d, "einst", "behaved.cfg")
    zeilen = open(cfg, encoding="utf-8", errors="replace").read().splitlines()
    zeilen = [("language=" + sprache) if z.startswith("language=") else z for z in zeilen]
    open(ziel, "w", encoding="utf-8", newline="\n").write("\n".join(zeilen) + "\n")


def speicher_kb(pid):
    z = subprocess.run(["tasklist", "/FI", "PID eq %d" % pid, "/FO", "CSV", "/NH"], capture_output=True, encoding="cp850",
                       errors="replace").stdout
    ziffern = "".join(c for c in z.strip().split('","')[-1] if c.isdigit()) if '","' in z else ""
    return int(ziffern) if ziffern else 0


def ein_lauf(a, frei, auftrag):
    gruppe, sprache = auftrag
    modus, gv, sek = gruppe_variablen(gruppe)
    sek = a.sekunden or sek
    name = "%s_%s_%s" % (a.praefix, gruppe.replace(":", "_"), sprache.replace("-", ""))
    d = os.path.join(a.laeufe, name)
    laufordner_anlegen(a, d, a.cfg_m7 if gruppe == "m7" and a.cfg_m7 else a.cfg, sprache)
    lw = frei.get()
    angelegt = False
    port, handle = 0, 0
    try:
        if os.path.isdir(lw + "\\"):
            return name, "Laufwerk %s ist belegt" % lw, []
        r = subprocess.run(["cmd", "/c", "subst", lw, d], capture_output=True, encoding="cp850", errors="replace")
        angelegt = r.returncode == 0 and os.path.isdir(lw + "\\")
        if not angelegt:
            return name, "subst %s: %s" % (lw, (r.stdout + r.stderr).strip()), []
        b = lw + "\\"
        env = dict(os.environ)
        env.update({"BHED_EDITORTEST": modus, "BHED_EINSTELLUNGEN": b + "einst", "BHED_FOTOS": b + "fotos",
                    "BHED_Q3MAP2": b + "bhed_q3map2.exe", "BHED_HANDBUCH": os.path.join(WURZEL, "handbuch"), "BHED_SPRACHE": sprache,
                    "BHED_MISSIONEN": b + "missionen", "BHED_HB_ZIEL": b + "zz_taspir_tut.pk3"})
        port, handle = portbereich()
        if port:
            env["BHED_BAU_PORT"] = str(port)
        for x in gv + a.var:
            k, v = x.split("=", 1)
            env[k] = v.replace("<LW>", lw)
        p = subprocess.Popen([b + "jkstudio.exe"], cwd=b, env=env, creationflags=LEERLAUF)
        open(os.path.join(d, "pid.txt"), "w").write(str(p.pid))
        ende = time.time() + sek
        grund = ""
        while p.poll() is None:
            time.sleep(5)
            kb = speicher_kb(p.pid)
            if kb > GRENZE_KB or time.time() > ende:
                grund = "ueber 8 GB" if kb > GRENZE_KB else "Zeitgrenze %d s" % sek
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(p.pid)], capture_output=True)   # nur der eigene Prozessbaum
                p.wait(timeout=60)
    finally:
        if angelegt:   # nur das eigene Laufwerk wieder loesen
            subprocess.run(["cmd", "/c", "subst", lw, "/d"], capture_output=True)
        portbereich_freigeben(handle)
        frei.put(lw)
    log = os.path.join(d, "jkstudio-detail.log")
    zeilen = open(log, encoding="utf-8", errors="replace").read().splitlines() if os.path.exists(log) else []
    fertig = next((z for z in reversed(zeilen) if "Knopftest fertig" in z), "kein 'Knopftest fertig'")
    fehler = [z for z in zeilen if z.startswith("Knopftest FEHLER")]
    if a.ziel and os.path.isdir(os.path.join(d, "fotos")):
        kurz = "zh" if sprache == "zh-Hans" else sprache
        # ohne -I: bilder.py braucht Pillow, das oft im Benutzerordner von Python liegt (-I liesse ihn aus)
        r = subprocess.run([sys.executable, os.path.join(HIER, "bilder.py"), os.path.join(d, "fotos"), kurz, a.ziel], cwd=WURZEL,
                           stdout=subprocess.DEVNULL, creationflags=LEERLAUF)
        if r.returncode != 0:
            fehler = fehler + ["bilder.py: Rueckgabe %d" % r.returncode]
    return name, (grund + ": " if grund else "") + fertig.strip(), fehler


def main():
    ap = argparse.ArgumentParser(description="Handbuchbilder aufnehmen - jeder Lauf von einem eigenen Laufwerk aus")
    ap.add_argument("--exe", required=True, help="Ordner mit jkstudio.exe, bhed_q3map2.exe und data")
    ap.add_argument("--laeufe", required=True, help="Ordner, in dem die Laufordner entstehen")
    ap.add_argument("--cfg", required=True, help="Einstellungen (behaved.cfg) fuer jeden Lauf")
    ap.add_argument("--cfg-m7", default="", help="Einstellungen fuer m7 (Original-Spieldaten von Jedi Academy)")
    ap.add_argument("--laufwerke", nargs="+", default=["X:", "W:"], help="freie Laufwerksbuchstaben, je einer fuer einen Lauf zur Zeit")
    ap.add_argument("--sprachen", nargs="+", default=["en"], help="en de zh-Hans ja es cs")
    ap.add_argument("--ziel", default="", help="Handbuchordner fuer bilder.py (bilder/<sprache> darin); leer: nicht umwandeln")
    ap.add_argument("--praefix", default="hb")
    ap.add_argument("--sekunden", type=int, default=0, help="Zeitgrenze je Lauf (0: je Gruppe)")
    ap.add_argument("--var", action="append", default=[], help="NAME=wert fuer jeden Lauf (<LW> = Laufwerk des Laufs)")
    ap.add_argument("gruppen", nargs="+")
    a = ap.parse_args()
    for g in a.gruppen:
        gruppe_variablen(g)
    fehlt = [p for p in ("cmd", "subst", "tasklist", "taskkill") if shutil.which(p) is None]
    if fehlt:
        sys.exit("bildlauf: braucht Windows (%s fehlt)" % ", ".join(fehlt))
    if not os.path.isfile(os.path.join(a.exe, "jkstudio.exe")):
        sys.exit("bildlauf: %s\\jkstudio.exe fehlt" % a.exe)
    besetzt = [lw for lw in a.laufwerke if os.path.isdir(lw + "\\")]
    if besetzt:
        sys.exit("bildlauf: Laufwerk %s ist belegt" % " ".join(besetzt))
    a.laufwerke = a.laufwerke[:2]   # hoechstens zwei Programme nebeneinander
    os.makedirs(a.laeufe, exist_ok=True)
    frei = queue.Queue()
    for lw in a.laufwerke:
        frei.put(lw)
    auftraege = [(g, s) for g in a.gruppen for s in a.sprachen]
    schlecht = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=len(a.laufwerke)) as pool:
        for name, fertig, fehler in pool.map(lambda x: ein_lauf(a, frei, x), auftraege):
            print("%s: %s" % (name, fertig), flush=True)
            for z in fehler[:20]:
                print("   " + z[:260], flush=True)
            if fehler or "Knopftest fertig" not in fertig:
                schlecht += 1
    print("bildlauf: %d Laeufe, %d mit FEHLER oder nicht fertig" % (len(auftraege), schlecht))
    return 1 if schlecht else 0


if __name__ == "__main__":
    sys.exit(main())
