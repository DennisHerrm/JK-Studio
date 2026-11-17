#!/usr/bin/env python3
"""Licht der 3D-Ansicht in Handbuchbildern gegen die Werte des Programms (GESCHUETZHELL, ctest handbuch_bildlicht).

    python tools/handbuch/bildlicht.py                      jedes Bild aus bildlicht.txt in jeder Sprache von handbuch/bilder
    python tools/handbuch/bildlicht.py --messen <name> <bild>   die Felder von <name> in einer Datei (Foto .bmp oder .webp) messen

Warum: geschuetz_feuer zeigte von rc608 bis rc613 die Karte 2- bis 4-mal so hell wie das Programm - das Bild war eine Stunde vor der
Umstellung des Lichts auf das des Spiels entstanden und wurde danach nie neu aufgenommen. bildlicht.txt haelt die Werte, die das
Programm an festen Feldern zeichnet; der Selbsttest (Modus geschuetze, BHED_GESCHUETZ_BILD=1) prueft sein Foto dagegen, dieses
Skript die Handbuchbilder. Je Feld der Median je Kanal (die Funken des Geschuetzfeuers fallen dabei heraus).

Vor den echten Bildern prueft es sich selbst an zwei erzeugten Bildern: die Sollwerte muessen gruen sein, dieselben Werte doppelt so
hell (wie vor rc608 Teil 5) rot. Ohne Pillow: "uebersprungen" (Erfolg) wie handbuch_suche ohne Browser.
Rueckgabe 1 bei einer Abweichung ueber der Toleranz oder einem fehlenden Bild.
"""
import os
import sys

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(os.path.dirname(HIER))
SOLL = os.path.join(HIER, "bildlicht.txt")


def pillow():
    try:
        from PIL import Image
    except ImportError:
        # mit -I fehlt der Benutzerordner von Python, in dem Pillow oft liegt (wie tools/handbuch/bilder.py)
        import site
        sys.path.append(site.getusersitepackages())
        try:
            from PIL import Image
        except ImportError:
            return None
    return Image


def sollwerte(pfad=SOLL):
    """(toleranz, {bild: [(feld, (x0, y0, x1, y1), (r, g, b))]})"""
    toleranz, bilder = 3, {}
    with open(pfad, encoding="utf-8") as f:
        for nr, z in enumerate(f, 1):
            t = z.split("#", 1)[0].split()
            if not t:
                continue
            if t[0] == "toleranz" and len(t) == 2:
                toleranz = int(t[1])
            elif len(t) == 9:
                bilder.setdefault(t[0], []).append((t[1], tuple(int(v) for v in t[2:6]), tuple(int(v) for v in t[6:9])))
            else:
                raise SystemExit("bildlicht: %s Zeile %d nicht lesbar: %s" % (pfad, nr, z.strip()))
    return toleranz, bilder


def median(bild, r):
    """Median je Kanal im Rechteck [x0,x1) x [y0,y1) - wie messeFeld im Selbsttest (gui/selbsttest_geschuetze.inc)."""
    teil = bild.crop(r)
    n = teil.size[0] * teil.size[1]
    return tuple(sorted(teil.getchannel(k).tobytes())[n // 2] for k in range(3))


def vergleich(bild, felder, toleranz):
    """Liste der Abweichungen [(feld, ist, soll)] ueber der Toleranz."""
    aus = []
    for feld, r, soll in felder:
        ist = median(bild, r)
        if max(abs(a - b) for a, b in zip(ist, soll)) > toleranz:
            aus.append((feld, ist, soll))
    return aus


def selbstpruefung(Image, toleranz, bilder):
    """Die Sollwerte auf einem erzeugten Bild sind gruen, doppelt so hell rot - sonst misst dieses Skript nichts."""
    fehler = []
    for name, felder in bilder.items():
        breite = max(r[2] for _, r, _ in felder)
        hoehe = max(r[3] for _, r, _ in felder)
        for faktor in (1, 2):
            b = Image.new("RGB", (breite, hoehe), (0, 0, 0))
            for _, r, soll in felder:
                b.paste(tuple(min(255, faktor * v) for v in soll), r)
            ab = vergleich(b, felder, toleranz)
            if faktor == 1 and ab:
                fehler.append("Selbstpruefung %s: die Sollwerte selbst weichen ab: %s" % (name, ab))
            if faktor == 2 and not ab:
                fehler.append("Selbstpruefung %s: doppelt so hell faellt nicht auf" % name)
    return fehler


def main():
    Image = pillow()
    if Image is None:
        print("bildlicht: uebersprungen (Pillow fehlt)")
        return 0
    toleranz, bilder = sollwerte()
    if len(sys.argv) == 4 and sys.argv[1] == "--messen":
        name, datei = sys.argv[2], sys.argv[3]
        b = Image.open(datei).convert("RGB")
        for feld, r, soll in bilder.get(name, []):
            print("%s %s %d %d %d %d %d %d %d   (Soll %d %d %d)" % ((name, feld) + r + median(b, r) + soll))
        return 0
    fehler = selbstpruefung(Image, toleranz, bilder)
    ordner = os.path.join(WURZEL, "handbuch", "bilder")
    sprachen = sorted(d for d in os.listdir(ordner) if os.path.isdir(os.path.join(ordner, d))) if os.path.isdir(ordner) else []
    if not sprachen:
        print("bildlicht: uebersprungen (keine Handbuchbilder unter %s)" % ordner)
        return 1 if fehler else 0
    gezaehlt = 0
    for name, felder in bilder.items():
        for sp in sprachen:
            pfad = next((os.path.join(ordner, sp, name + e) for e in (".webp", ".png")
                         if os.path.isfile(os.path.join(ordner, sp, name + e))), None)
            if pfad is None:
                fehler.append("%s/%s: Bild fehlt" % (sp, name))
                continue
            gezaehlt += 1
            for feld, ist, soll in vergleich(Image.open(pfad).convert("RGB"), felder, toleranz):
                fehler.append("%s/%s: %s %d %d %d statt %d %d %d (Toleranz %d) - Bild neu aufnehmen" % ((sp, name, feld) + ist + soll + (toleranz,)))
    for z in fehler:
        print("FEHLER: " + z)
    print("bildlicht: %d Bilder, %d Felder je Bild, %d Abweichungen" % (gezaehlt, max((len(f) for f in bilder.values()), default=0), len(fehler)))
    return 1 if fehler else 0


if __name__ == "__main__":
    sys.exit(main())
