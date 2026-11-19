"""Prueft die Suche des Handbuchs (assets/handbuch.js) in einem echten Browser.

Aufruf:  python tools/handbuch/suche_pruefen.py [handbuch.js]

Die Suche faltet Gross/Klein und Akzente ("animacion" findet "animación",
"cestina" findet "čeština", "uber" findet "über"), laesst japanische Dakuten
stehen und markiert die Treffer im Original. Das laeuft nur im Browser
(String.normalize); darum oeffnet dieses Skript eine Probeseite mit dem echten
handbuch.js und einem kleinen Suchindex in Edge oder Chrome ohne Fenster
(--headless, eigener Wegwerf-Profilordner, per CreateProcess). Ohne Browser:
"uebersprungen" (Erfolg).

Das Ergebnis kommt auf zwei Wegen zurueck, der erste zaehlt:
  1. Die Seite meldet es an einen Empfaenger in diesem Skript (ein Bild von
     http://127.0.0.1:<Port>/ergebnis?d=..., nur Loopback).
  2. Der Browser schreibt das DOM auf die Standardausgabe (--dump-dom).
Weg 1 ist seit dem 19.11.2026 noetig: Edge 157 startete an diesem Tag den
eigentlichen Browser als eigenen Prozess, der Aufruf kehrte sofort mit leerer
Ausgabe zurueck (--print-to-pdf schrieb weiter, Chrome 157 lieferte das DOM
weiter) - der Test war auf jedem Stand rot, ohne dass sich an der Suche etwas
geaendert haette. BHED_SUCHE_BROWSER=<pfad> waehlt den Browser fest.
"""
import http.server
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import urllib.parse

HIER = os.path.dirname(os.path.abspath(__file__))
BROWSER = [r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
           r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
           r"C:\Program Files\Google\Chrome\Application\chrome.exe"]
WARTEN_S = 60

# (Suche, erwartete Seite des ersten Treffers, erwartete Markierung im Original)
FAELLE = [
    ("animacion", "es1", "Animación"),
    ("ANIMACIÓN", "es1", "Animación"),
    ("cestina", "cs1", "Čeština"),
    ("pruvodce", "cs1", "průvodce"),
    ("uber", "de1", "Über"),
    ("ñandu", "es2", "Ñandú"),
    ("ガイド", "ja1", "ガイド"),
]

SEITE = """<!doctype html><html><head><meta charset="utf-8"></head><body>
<input id="suchfeld"><div id="treffer" hidden></div><article><p>x</p></article>
<pre id="ergebnis"></pre>
<script>
window.HANDBUCH_INDEX = [
  {"p": "es1.html", "a": "", "s": "Animación de la cámara", "t": "Guía", "x": "La animación mueve la cámara."},
  {"p": "es2.html", "a": "", "s": "Ñandú", "t": "Guía", "x": "Un ave."},
  {"p": "cs1.html", "a": "", "s": "Čeština", "t": "Nápověda", "x": "Jazyk průvodce."},
  {"p": "de1.html", "a": "", "s": "Über das Programm", "t": "Handbuch", "x": "Fassung und Lizenz."},
  {"p": "ja1.html", "a": "", "s": "ガイド", "t": "ヘルプ", "x": "ガイドの使い方。"}
];
window.HANDBUCH_TEXTE = {"keine_treffer": "-", "treffer_auf": "en"};
</script>
<script src="handbuch.js"></script>
<script>
var faelle = __FAELLE__, aus = [];
var feld = document.getElementById("suchfeld");
faelle.forEach(function (f) {
  feld.value = f[0];
  feld.dispatchEvent(new Event("input"));
  var a = document.querySelector("#treffer a");
  var seite = a ? a.getAttribute("href").split("?")[0] : "-";
  var mark = a ? a.querySelector("mark") : null;
  aus.push(f[0] + "|" + seite + "|" + (mark ? mark.textContent : "-"));
});
var text = "ERGEBNIS[" + aus.join(";") + "]";
document.getElementById("ergebnis").textContent = text;
// an den Empfaenger des Pruefskripts: ein Bild im Dokument haelt das Laden offen, bis die Anfrage beantwortet ist
var bild = document.createElement("img");
bild.src = "http://127.0.0.1:__PORT__/ergebnis?d=" + encodeURIComponent(text);
document.body.appendChild(bild);
</script></body></html>
"""


class _Empfang(http.server.BaseHTTPRequestHandler):
    def do_GET(self):   # noqa: N802 (Name von http.server vorgegeben)
        teile = urllib.parse.urlparse(self.path)
        if teile.path == "/ergebnis":
            self.server.ergebnis = urllib.parse.parse_qs(teile.query).get("d", [""])[0]
        self.send_response(204)
        self.end_headers()

    def log_message(self, *args):   # still
        pass


def _browser_des_profils_beenden(profil):
    """Beendet nur Prozesse, deren Kommandozeile den eigenen Wegwerf-Profilordner nennt."""
    befehl = ("Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -and $_.CommandLine.Contains('%s') } | "
              "ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }" % profil.replace("'", "''"))
    subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", befehl], capture_output=True, timeout=60)


def _ordner_weg(ordner, profil):
    for versuch in range(12):
        shutil.rmtree(ordner, ignore_errors=True)
        if not os.path.exists(ordner):
            return
        if versuch == 5:   # der Browser haelt den Profilordner noch: nur die eigenen Prozesse beenden
            try:
                _browser_des_profils_beenden(profil)
            except (OSError, subprocess.SubprocessError):
                pass
        time.sleep(0.5)


def main():
    fest = os.environ.get("BHED_SUCHE_BROWSER", "")
    browser = fest if fest and os.path.exists(fest) else next((b for b in BROWSER if os.path.exists(b)), None)
    if browser is None:
        print("handbuch_suche: uebersprungen (kein Edge/Chrome)")
        return 0
    ordner = tempfile.mkdtemp(prefix="bhed_suche_")
    profil = os.path.join(ordner, "profil")
    empfang = http.server.HTTPServer(("127.0.0.1", 0), _Empfang)
    empfang.ergebnis = None
    threading.Thread(target=empfang.serve_forever, daemon=True).start()
    lauf = None
    ausgabe = None
    try:
        quelle = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HIER, "assets", "handbuch.js")
        shutil.copyfile(quelle, os.path.join(ordner, "handbuch.js"))
        seite = SEITE.replace("__FAELLE__", json.dumps([list(x) for x in FAELLE], ensure_ascii=False))
        seite = seite.replace("__PORT__", str(empfang.server_address[1]))
        with open(os.path.join(ordner, "probe.html"), "w", encoding="utf-8", newline="\n") as f:
            f.write(seite)
        url = "file:///" + os.path.join(ordner, "probe.html").replace("\\", "/")
        dom_datei = os.path.join(ordner, "dom.txt")
        ausgabe = open(dom_datei, "wb")
        lauf = subprocess.Popen([browser, "--headless", "--disable-gpu", "--no-first-run", "--no-default-browser-check",
                                 "--disable-extensions", "--user-data-dir=" + profil, "--allow-file-access-from-files",
                                 "--dump-dom", url], stdout=ausgabe, stderr=subprocess.DEVNULL)
        text = None
        weg = ""
        ende = time.time() + WARTEN_S
        while time.time() < ende:
            if empfang.ergebnis is not None:
                text, weg = empfang.ergebnis, "Empfaenger"
                break
            if lauf.poll() is not None:   # der Aufruf ist zurueck: steht das DOM in der Ausgabe?
                try:
                    with open(dom_datei, "rb") as f:
                        dom = f.read().decode("utf-8", "replace")
                except OSError:
                    dom = ""
                if "ERGEBNIS[" in dom:
                    text, weg = dom, "DOM"
                    break
            time.sleep(0.1)
        if text is None:
            print("handbuch_suche: FEHLER (kein Ergebnis vom Browser in %d s, weder ueber den Empfaenger noch im DOM)" % WARTEN_S)
            return 1
        m = re.search(r"ERGEBNIS\[(.*?)\]", text)
        if m is None:
            print("handbuch_suche: FEHLER (Ergebnis nicht lesbar)")
            return 1
        ist = {z.split("|")[0]: z.split("|")[1:] for z in m.group(1).split(";")}
        fehler = 0
        for frage, seite_soll, mark in FAELLE:
            ok = ist.get(frage) == [seite_soll + ".html", mark]
            fehler += 0 if ok else 1
            print("  %s  %s -> %s" % ("ok  " if ok else "FEHL", frage.encode("ascii", "replace").decode(),
                                      "|".join(ist.get(frage, ["-"])).encode("ascii", "replace").decode()))
        print("handbuch_suche: " + ("ok" if fehler == 0 else "FEHLER (%d)" % fehler) + " (%s, %s)" % (os.path.basename(browser), weg))
        return 1 if fehler else 0
    finally:
        empfang.shutdown()
        empfang.server_close()
        if lauf is not None and lauf.poll() is None:
            subprocess.run(["taskkill", "/PID", str(lauf.pid), "/T", "/F"], capture_output=True)
        if ausgabe is not None:
            ausgabe.close()
        _ordner_weg(ordner, profil)


if __name__ == "__main__":
    sys.exit(main())
