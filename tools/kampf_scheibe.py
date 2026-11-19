#!/usr/bin/env python3
"""kampf_scheibe.py - schneidet die Engine-Scheibe fuer den Kampf in Zwischensequenzen aus der Spielquelle.

Aufruf:  python -I tools/kampf_scheibe.py <ordner code/game[;weitere Ordner]> <liste.txt> <ausgabe.inc>

Warum: die Zugwahl des Lichtschwerts (PM_WeaponLightsaber, PM_SetSaberMove ...) ist in OpenJK rund 4000 und in
Movie Duels rund 9000 Zeilen mit Hunderten von Animationsnamen. Abgeschrieben waere das eine zweite Fassung, die
bei jeder neuen Fassung von Movie Duels von Hand nachgezogen werden muesste. Deshalb wird der Quelltext der
Funktionen, Aufzaehlungen und Tabellen WOERTLICH herausgeschnitten und gegen eine kleine eigene Umgebung
uebersetzt (src/kampf/kampf_*_umgebung.inc): was die Scheibe von der Welt wissen will, beantwortet dort eine
Funktion mit Datei und Zeile der Begruendung.

Die Liste nennt je Zeile, was geschnitten wird:
    enum   <ein Mitglied>              die Aufzaehlung, in der dieses Mitglied steht
    define <Name>                      ein #define (auch mehrzeilig)
    tabelle <Name>                     eine Variable mit Anfangswerten ("... Name[...] = { ... };")
    funktion <Name>                    eine Funktion (die Definition, nicht die Deklaration)
    kopf   <Name>                      nur die Vorausdeklaration einer Funktion - den Rumpf schreibt die Umgebung
    struct <Name>                      eine Struktur aus einer Kopfdatei
    namen  <ein Mitglied> <Feldname>   zusaetzlich eine Tabelle {"NAME", NAME} aller Mitglieder dieser Aufzaehlung
    quelle <Projekt> | <Adresse> | <Stand>   woher geschnitten ist (einmal je Liste) - steht im Kopf der Ausgabe
    abschnitt <Funktion> <Name> <Anker> [||| <Endanker>]
                                       ein Stueck aus dem Rumpf einer Funktion: ab der ersten Zeile mit dem Ankertext
                                       bis zur schliessenden Klammer ihres Blocks, oder (mit Endanker) bis vor die
                                       naechste Zeile mit dem Endanker. Steht in einem eigenen Teil
                                       KAMPF_SCHEIBE_ABSCHNITT_<Name>, den eine Funktion der Umgebung in ihren Rumpf
                                       einbindet (sie stellt die oertlichen Variablen der Quelle)
Leerzeilen und Zeilen mit # zaehlen nicht.

Herkunft: Der Kopf der Ausgabe nennt Projekt, Adresse und Stand aus der Zeile `quelle`, die Lizenz (GPL v2) und die
Urheberrechtszeilen samt Lizenzhinweis der Dateien, aus denen geschnitten ist (woertlich aus deren Dateikopf).

Die Ausgabe nennt zu jedem Stueck Datei und Zeile. Sie wird eingecheckt; tests/kampftest prueft, dass sie zur
Liste passt (Kopfzeile mit der Pruefsumme der Liste).
"""
import hashlib
import os
import re
import sys


def lies(ordner):
    dateien = {}
    for o in ordner.split(';'):
        for name in sorted(os.listdir(o)):
            if name.endswith(('.cpp', '.h')) and name not in dateien:
                with open(os.path.join(o, name), encoding='latin-1', newline='') as f:
                    dateien[name] = f.read().replace('\r\n', '\n').split('\n')
    return dateien


def ohne_kommentar(zeile):
    """Zeile ohne //-Kommentar und Zeichenketten (fuer die Klammerzaehlung)."""
    aus = []
    i = 0
    n = len(zeile)
    while i < n:
        c = zeile[i]
        if c == '"' or c == "'":
            j = i + 1
            while j < n and zeile[j] != c:
                j += 2 if zeile[j] == '\\' else 1
            i = j + 1
            continue
        if c == '/' and i + 1 < n and zeile[i + 1] == '/':
            break
        aus.append(c)
        i += 1
    return ''.join(aus)


def block_ende(zeilen, start):
    """Von der Zeile mit der ersten { bis zur passenden }: Index der letzten Zeile."""
    tiefe = 0
    offen = False
    im_kommentar = False
    for i in range(start, len(zeilen)):
        z = zeilen[i]
        k = 0
        n = len(z)
        while k < n:
            c = z[k]
            if im_kommentar:
                if c == '*' and k + 1 < n and z[k + 1] == '/':
                    im_kommentar = False
                    k += 2
                    continue
                k += 1
                continue
            if c == '/' and k + 1 < n and z[k + 1] == '/':
                break
            if c == '/' and k + 1 < n and z[k + 1] == '*':
                im_kommentar = True
                k += 2
                continue
            if c == '"' or c == "'":
                j = k + 1
                while j < n and z[j] != c:
                    j += 2 if z[j] == '\\' else 1
                k = j + 1
                continue
            if c == '{':
                tiefe += 1
                offen = True
            elif c == '}':
                tiefe -= 1
            k += 1
        if offen and tiefe <= 0:
            return i
    raise SystemExit('kein Blockende ab Zeile %d' % (start + 1))


def finde_enum(dateien, mitglied):
    muster = re.compile(r'^\s*' + re.escape(mitglied) + r'\b\s*(=[^,]*)?,?\s*(//.*)?$')
    for name, zeilen in dateien.items():
        if not name.endswith('.h'):
            continue
        for i, z in enumerate(zeilen):
            if muster.match(z):
                a = i
                while a >= 0 and not re.search(r'\benum\b', zeilen[a]):
                    a -= 1
                if a < 0:
                    continue
                e = block_ende(zeilen, a)
                return name, a, e
    raise SystemExit('Aufzaehlung mit %s nicht gefunden' % mitglied)


def enum_mitglieder(zeilen):
    aus = []
    innen = False
    for z in zeilen:
        z = ohne_kommentar(z)
        if not innen:
            if '{' in z:
                innen = True
                z = z.split('{', 1)[1]
            else:
                continue
        if '}' in z:
            z = z.split('}', 1)[0]
        for teil in z.split(','):
            m = re.match(r'^\s*([A-Za-z_][A-Za-z0-9_]*)\s*(=.*)?$', teil)
            if m:
                aus.append(m.group(1))
    return aus


def finde_define(dateien, name):
    muster = re.compile(r'^\s*#\s*define\s+' + re.escape(name) + r'\b')
    # Movie Duels schreibt Konstanten als "constexpr auto NAME = wert;"
    konstante = re.compile(r'^(static\s+)?(const|constexpr)\s+[A-Za-z_][A-Za-z0-9_ ]*\s+' + re.escape(name) + r'\s*=[^;]*;')
    for datei, zeilen in dateien.items():
        for i, z in enumerate(zeilen):
            if muster.match(z):
                e = i
                while zeilen[e].rstrip().endswith('\\'):
                    e += 1
                return datei, i, e
            if konstante.match(z):
                return datei, i, i
    raise SystemExit('#define %s nicht gefunden' % name)


def finde_tabelle(dateien, name):
    muster = re.compile(r'^[A-Za-z_][^;()]*\b' + re.escape(name) + r'\s*(\[[^\]]*\]\s*)+=')
    for datei, zeilen in dateien.items():
        if not datei.endswith('.cpp'):
            continue
        for i, z in enumerate(zeilen):
            if muster.match(z) and not z.lstrip().startswith('extern'):
                e = block_ende(zeilen, i)
                return datei, i, e
    raise SystemExit('Tabelle %s nicht gefunden' % name)


_IM_BLOCK = {}


def im_blockkommentar(datei, zeilen):
    """Je Zeile: beginnt sie in einem /* ... */-Kommentar? (einmal je Datei gerechnet)"""
    maske = _IM_BLOCK.get(datei)
    if maske is not None:
        return maske
    maske = []
    im_block = False
    for z in zeilen:
        maske.append(im_block)
        if '/*' not in z and '*/' not in z:
            continue
        rest = z
        while True:
            if im_block:
                if '*/' in rest:
                    rest = rest.split('*/', 1)[1]
                    im_block = False
                else:
                    break
            elif '/*' in ohne_kommentar(rest):
                rest = rest.split('/*', 1)[1]
                im_block = True
            else:
                break
    _IM_BLOCK[datei] = maske
    return maske


def finde_funktion(dateien, name):
    kopf = re.compile(r'^(?!\s)(?!extern\b)[A-Za-z_][A-Za-z0-9_ \t\*&:<>,]*[ \t\*&]' + re.escape(name) + r'\s*\(')
    # erst die .cpp-Dateien, dann die Kopfdateien (inline-Funktionen wie FP_TableLevel in wp_saber.h)
    reihenfolge = [d for d in dateien if d.endswith('.cpp')] + [d for d in dateien if not d.endswith('.cpp')]
    for datei in reihenfolge:
        zeilen = dateien[datei]
        maske = None
        for i, z in enumerate(zeilen):
            if name not in z or not kopf.match(z):
                continue
            # Zeilen in einem /* ... */-Kommentar zaehlen nicht (dort steht oft die Signatur noch einmal)
            if maske is None:
                maske = im_blockkommentar(datei, zeilen)
            if maske[i]:
                continue
            # Definition oder Deklaration? Bis zur ersten { oder ; lesen.
            j = i
            text = ''
            while j < len(zeilen):
                text += ohne_kommentar(zeilen[j]) + '\n'
                if '{' in text or ';' in text:
                    break
                j += 1
            if '{' not in text or (';' in text and text.index(';') < text.index('{')):
                continue
            e = block_ende(zeilen, i)
            return datei, i, e
    raise SystemExit('Funktion %s nicht gefunden' % name)


def finde_struct(dateien, name):
    """'typedef struct {...} Name;', 'struct Name {...};' oder 'using Name = struct ... {...};'."""
    ende = re.compile(r'^\}\s*' + re.escape(name) + r'\s*;')
    anfang = re.compile(r'^(using\s+' + re.escape(name) + r'\s*=\s*)?(typedef\s+)?struct\s+' + re.escape(name) + r'\b[^;]*$')
    for datei, zeilen in dateien.items():
        for i, z in enumerate(zeilen):
            if anfang.match(z):
                return datei, i, block_ende(zeilen, i)
            if ende.match(z):
                a = i - 1
                while a >= 0 and not re.match(r'^(typedef\s+)?struct\b', zeilen[a]):
                    a -= 1
                if a >= 0 and block_ende(zeilen, a) == i:
                    return datei, a, i
    raise SystemExit('struct %s nicht gefunden' % name)


def deklaration_mit_vorgabe(dateien, name):
    """Die Deklaration einer Funktion aus einer Kopfdatei, wenn sie Vorgabewerte traegt (sonst None)."""
    kopf = re.compile(r'^(extern\s+)?[A-Za-z_][A-Za-z0-9_ 	\*&:<>,]*[ 	\*&]' + re.escape(name) + r'\s*\(')
    for datei, zeilen in dateien.items():
        for i, z in enumerate(zeilen):
            if not kopf.match(z):
                continue
            text = ''
            j = i
            while j < len(zeilen) and j < i + 12:
                text += ohne_kommentar(zeilen[j]) + ' '
                if ';' in text or '{' in text:
                    break
                j += 1
            if '{' in text or ';' not in text:
                continue
            text = re.sub(r'\s+', ' ', text.split(';', 1)[0]).strip()
            if '=' in text[text.index('('):]:
                return re.sub(r'^extern\s+', '', text)
    return None


def kopf_der_funktion(zeilen):
    """Text bis vor die erste {, einzeilig."""
    text = ''
    for z in zeilen:
        z = ohne_kommentar(z)
        if '{' in z:
            text += z.split('{', 1)[0]
            break
        text += z + ' '
    return re.sub(r'\s+', ' ', text).strip()


def ohne_vorgaben(kopf):
    """Vorgabewerte der Parameter entfernen (sie stehen in der Vorausdeklaration)."""
    a = kopf.index('(')
    e = kopf.rindex(')')
    innen = kopf[a + 1:e]
    teile = []
    tiefe = 0
    akt = ''
    for c in innen:
        if c == ',' and tiefe == 0:
            teile.append(akt)
            akt = ''
            continue
        if c in '(<':
            tiefe += 1
        elif c in ')>':
            tiefe -= 1
        akt += c
    teile.append(akt)
    teile = [t.split('=', 1)[0].rstrip() for t in teile]
    return kopf[:a + 1] + ','.join(teile) + kopf[e:]


def herkunft(dateien, benutzt):
    """Urheberrechtszeilen und Lizenzhinweis aus den Dateikoepfen der benutzten Dateien, als Kommentarzeilen."""
    rechte = []
    hinweis = []
    ohne = []
    for name in sorted(benutzt):
        kopf = dateien[name][:30]
        letzte = -1
        for i, z in enumerate(kopf):
            if 'Copyright (C)' in z:
                t = ' '.join(z.strip().split())
                if t not in rechte:
                    rechte.append(t)
                letzte = i
        if letzte < 0:
            ohne.append(name)
            continue
        if not hinweis:
            for z in kopf[letzte + 1:]:
                if z.startswith('====') or z.strip() == '*/':
                    break
                hinweis.append(z.rstrip())
            while hinweis and not hinweis[0]:
                hinweis.pop(0)
            while hinweis and not hinweis[-1]:
                hinweis.pop()
    aus = []
    zeile = '// Geschnitten aus:'
    namen = sorted(benutzt)
    for i, name in enumerate(namen):
        stueck = ' ' + name + (',' if i + 1 < len(namen) else '.')
        if len(zeile) + len(stueck) > 118:
            aus.append(zeile)
            zeile = '//  '
        zeile += stueck
    aus.append(zeile)
    aus.append('// Urheberrechtszeilen und Lizenzhinweis dieser Dateien (woertlich aus ihrem Dateikopf):')
    aus.extend('//   ' + z for z in rechte)
    aus.append('//')
    aus.extend(('//   ' + z).rstrip() for z in hinweis)
    if ohne:
        aus.append('// Ohne eigenen Dateikopf in der Quelle (es gilt die Lizenz des Projekts): ' + ', '.join(ohne) + '.')
    return aus


def main():
    ordner, liste, ausgabe = sys.argv[1], sys.argv[2], sys.argv[3]
    dateien = lies(ordner)
    with open(liste, encoding='utf-8') as f:
        roh = f.read()
    auftraege = []
    abschnitte = []
    quelle = None
    for z in roh.replace('\r\n', '\n').split('\n'):
        if not z.strip() or z.lstrip().startswith('#'):
            continue
        if z.startswith('quelle '):
            quelle = [t.strip() for t in z[len('quelle '):].split('|')]
            if len(quelle) != 3:
                raise SystemExit('quelle braucht drei Teile: <Projekt> | <Adresse> | <Stand>')
            continue
        if z.startswith('abschnitt '):
            # abschnitt <Funktion> <Name> <Anker> [||| <Endanker>]
            teile = z.split(None, 3)
            if len(teile) != 4:
                raise SystemExit('abschnitt braucht <Funktion> <Name> <Anker>: ' + z)
            anker, _, bis = teile[3].partition('|||')
            abschnitte.append((teile[1], teile[2], anker.strip(), bis.strip()))
            continue
        auftraege.append(z.split())
    if quelle is None:
        raise SystemExit('die Liste nennt keine Herkunft (Zeile "quelle <Projekt> | <Adresse> | <Stand>")')
    summe = hashlib.sha256(roh.replace('\r\n', '\n').encode('utf-8')).hexdigest()[:16]
    aus = []
    aus.append('// ERZEUGT von tools/kampf_scheibe.py aus der Spielquelle - nicht von Hand aendern.')
    aus.append('// Liste: %s (Pruefsumme %s)' % (os.path.basename(liste), summe))
    aus.append('// Quelle: %s, %s' % (quelle[0], quelle[1]))
    aus.append('// Stand der Quelle: %s' % quelle[2])
    aus.append('// Lizenz: GNU General Public License, Version 2 (LICENSE im Wurzelordner, Eintrag in THIRD-PARTY.md).')
    aus.append('// Der Quelltext der Stuecke ist woertlich uebernommen; je Stueck Datei:Zeile.')
    herkunft_stelle = len(aus)   # hier kommen die Urheberrechtszeilen der benutzten Dateien hin
    aus.append('// clang-format off')
    aus.append('#ifdef KAMPF_SCHEIBE_TEIL_A   // Aufzaehlungen, #define und Namen - vor der Umgebung')
    vorab = []
    koerper = []
    teil_a = []   # (schluessel, kopfzeile, zeilen, definiert)
    gesehen = set()
    benutzt = set()   # Dateien, aus denen geschnitten ist (fuer die Herkunft im Kopf)
    for a in auftraege:
        art = a[0]
        if art == 'enum' or art == 'namen':
            datei, s, e = finde_enum(dateien, a[1])
            benutzt.add(datei)
            zeilen = dateien[datei][s:e + 1]
            if (art, datei, s) in gesehen:
                continue
            gesehen.add((art, datei, s))
            if art == 'enum':
                # "typedef enum {...} name_t;" und "using name_t = enum x {...};" bleiben, wie sie sind
                teil_a.append((('enum', datei, s), '// --- enum mit %s: %s:%d-%d' % (a[1], datei, s + 1, e + 1), list(zeilen),
                               set(enum_mitglieder(zeilen))))
            else:
                z2 = ['static const struct { const char* name; int wert; } %s[] = {' % a[2]]
                for m in enum_mitglieder(zeilen):
                    z2.append('	{"%s", %s},' % (m, m))
                z2.append('};')
                teil_a.append((('namen', datei, s), '// --- Namen der Aufzaehlung mit %s: %s:%d-%d' % (a[1], datei, s + 1, e + 1), z2,
                               {a[2]}))
        elif art == 'define':
            datei, s, e = finde_define(dateien, a[1])
            benutzt.add(datei)
            if ('define', datei, s) in gesehen:
                continue
            gesehen.add(('define', datei, s))
            teil_a.append((('define', datei, s), '// --- #define %s: %s:%d' % (a[1], datei, s + 1), dateien[datei][s:e + 1], {a[1]}))
        elif art == 'tabelle':
            datei, s, e = finde_tabelle(dateien, a[1])
            benutzt.add(datei)
            koerper.append('// --- Tabelle %s: %s:%d-%d' % (a[1], datei, s + 1, e + 1))
            koerper.extend(dateien[datei][s:e + 1])
        elif art == 'funktion':
            datei, s, e = finde_funktion(dateien, a[1])
            benutzt.add(datei)
            zeilen = list(dateien[datei][s:e + 1])
            kopf = kopf_der_funktion(zeilen)
            vorab.append('// %s:%d' % (datei, s + 1))
            vorab.append((deklaration_mit_vorgabe(dateien, a[1]) or kopf) + ';')
            if '=' in kopf[kopf.index('('):]:
                # Kopf ohne Vorgabewerte neu schreiben (nur dann; sonst bleibt der Text woertlich)
                k = 0
                while '{' not in ohne_kommentar(zeilen[k]):
                    k += 1
                rest = zeilen[k].split('{', 1)[1]
                zeilen = [ohne_vorgaben(kopf), '{' + rest] + zeilen[k + 1:]
            koerper.append('// --- Funktion %s: %s:%d-%d' % (a[1], datei, s + 1, e + 1))
            koerper.extend(zeilen)
        elif art == 'kopf':
            # nur die Vorausdeklaration: den Rumpf schreibt die Umgebung (mit Begruendung)
            datei, s, e = finde_funktion(dateien, a[1])
            benutzt.add(datei)
            vorab.append('// %s:%d (Rumpf in der Umgebung)' % (datei, s + 1))
            vorab.append((deklaration_mit_vorgabe(dateien, a[1]) or kopf_der_funktion(dateien[datei][s:e + 1])) + ';')
        elif art == 'struct':
            datei, s, e = finde_struct(dateien, a[1])
            benutzt.add(datei)
            if ('struct', datei, s) in gesehen:
                continue
            gesehen.add(('struct', datei, s))
            teil_a.append((('struct', datei, s), '// --- struct %s: %s:%d-%d' % (a[1], datei, s + 1, e + 1), dateien[datei][s:e + 1],
                           {a[1]}))
        else:
            raise SystemExit('unbekannte Art: ' + art)
    # Teil A so ordnen, dass jedes Stueck nach denen steht, deren Namen es benutzt (die Quelle verteilt sie auf Kopfdateien).
    wer = {}
    for i, st in enumerate(teil_a):
        for n in st[3]:
            wer.setdefault(n, i)
    wort = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
    braucht = []
    for i, st in enumerate(teil_a):
        text = ' '.join(ohne_kommentar(z) for z in st[2])
        braucht.append({wer[w] for w in set(wort.findall(text)) if w in wer and wer[w] != i})
    fertig = []
    drin = set()

    def setze(i, pfad):
        if i in drin or i in pfad:
            return
        for j in sorted(braucht[i]):
            setze(j, pfad | {i})
        drin.add(i)
        fertig.append(i)

    for i in range(len(teil_a)):
        setze(i, set())
    for i in fertig:
        aus.append(teil_a[i][1])
        aus.extend(teil_a[i][2])
    aus.append('#endif')
    aus.append('#ifdef KAMPF_SCHEIBE_TEIL_B   // Tabellen und Funktionen - nach der Umgebung')
    aus.append('// --- Vorausdeklarationen der geschnittenen Funktionen')
    aus.extend(vorab)
    aus.extend(koerper)
    aus.append('#endif')
    # Abschnitte: ein Stueck aus dem Rumpf einer Funktion. Die Umgebung bindet es in den Rumpf einer eigenen Funktion ein,
    # die die oertlichen Variablen der Quelle stellt (#define KAMPF_SCHEIBE_ABSCHNITT_<Name>, #include, #undef).
    for fn, name, anker, bis in abschnitte:
        datei, s, e = finde_funktion(dateien, fn)
        benutzt.add(datei)
        zeilen = dateien[datei]
        a = next((i for i in range(s, e + 1) if anker in zeilen[i]), None)
        if a is None:
            raise SystemExit('Abschnitt %s: Anker "%s" steht nicht in %s' % (name, anker, fn))
        if bis:
            b = next((i for i in range(a + 1, e + 1) if bis in zeilen[i]), None)
            if b is None:
                raise SystemExit('Abschnitt %s: Endanker "%s" steht nicht in %s' % (name, bis, fn))
            b -= 1
        else:
            b = block_ende(zeilen, a)
        aus.append('#ifdef KAMPF_SCHEIBE_ABSCHNITT_%s   // Stueck aus %s - in den Rumpf einer Funktion der Umgebung eingebunden' % (name, fn))
        aus.append('// --- Abschnitt %s aus %s: %s:%d-%d' % (name, fn, datei, a + 1, b + 1))
        aus.extend(zeilen[a:b + 1])
        aus.append('#endif')
    aus.append('// clang-format on')
    aus[herkunft_stelle:herkunft_stelle] = herkunft(dateien, benutzt)
    text ='\n'.join(z.rstrip() for z in aus) + '\n'
    with open(ausgabe, 'w', encoding='utf-8', newline='') as f:
        f.write(text)
    print('%d Stuecke, %d Zeilen -> %s' % (len(auftraege), text.count('\n'), ausgabe))


if __name__ == '__main__':
    main()
