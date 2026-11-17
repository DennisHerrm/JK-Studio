# Handbuch pflegen

Das Handbuch (Ordner `handbuch/`, wird neben `behaved.exe` ausgeliefert und über
**Help → Guide and tutorials** bzw. den Knopf **Guide** im About-Fenster
geöffnet) entsteht vollständig aus diesem Ordner. Nichts unter `handbuch/` von
Hand ändern – es wird überschrieben.

**Regel:** Jede Änderung an einer Funktion zieht die betroffene Seite mit –
Text in den vier ersten Sprachen und, wenn sich das Bild ändert, die Bilder.

**Weitere Sprachen** (Spanisch `es`, Tschechisch `cs`; Liste in
`tools/sprachen.py`): ihre Texte stehen nicht im `T(...)`-Aufruf, sondern je
Sprache in `inhalt_<sprache>.py` (`TEXTE = {englischer Text: Übersetzung}`,
dazu optional `TASTEN` für Tastennamen). Fehlt dort ein Text oder ein Bild,
zeigt die Seite das Englische (das Bild mit dem Hinweis „Bild noch auf
Englisch“) – kein Abbruch; der Bau nennt am Ende je Sprache, was noch
englisch ist. `--pflicht=es` macht das für eine Sprache zum Fehler (am Ende
ihrer Stufe). Die Suche (`assets/handbuch.js`) faltet Akzente; der ctest
`handbuch_suche` prüft sie im Browser ohne Fenster.

## Aufbau

| Datei | Inhalt |
|---|---|
| `inhalt_basis.py` | `T(en, de, zh, ja)` – jeder Text in allen vier Sprachen (fehlt einer, bricht der Bau ab); feste Beschriftungen des Handbuchs |
| `uebersetzung/<sprache>/*.json` | Übersetzungen der Texte, die aus Daten oder Schleifen entstehen (Befehlsseiten, Knopftabellen, Tutorial-Schritte, die Beschreibungen aus `Q3_Interface.h`/`behaved.bhc` …): `{englischer Text: Übersetzung}`. `T("…")` ohne Übersetzung im Aufruf nimmt sie von dort; `Tf(vorlage, werte…)` übersetzt eine Vorlage mit `%s`/`%d`. Texte ohne Wörter (nur `Code`, `{{Kennung}}`, `[[Seite]]`, Zahlen) gelten in jeder Sprache gleich |
| `inhalt.py` | Gruppen (Seitenleiste) und Reihenfolge der Seiten |
| `inhalt_start.py`, `inhalt_skript.py`, `inhalt_karte.py`, `inhalt_szene.py`, `inhalt_mission.py`, `inhalt_tutorials.py`, `inhalt_referenz.py` | die Seiten |
| `gen_handbuch.py` | baut `handbuch/<sprache>/*.html`, den Suchindex `suche.js` je Sprache, kopiert `assets/` |
| `bilder.py` | Fotos des Selbsttests → `handbuch/bilder/<sprache>/*.webp` (Ausschnitt, Größe, Bildfolgen als bewegtes WebP) |
| `assets/` | Stil, Suche/Hell-Dunkel/Bildvergrößerung (`handbuch.js`), Logo |

### Bausteine einer Seite

`("p", T)`, `("h2", "anker", T)` (erscheint in der Seitenleiste und als
Suchtreffer), `("h3", T)`, `("list", [T…])`, `("steps", [T | (T, bild, T)…])`,
`("img", name, T[, "breit"])`, `("imgs", [(name, T)…])`, `("anim", name, T)`,
`("note", T)`, `("warn", T)`, `("keys", [(taste, T)…])`,
`("table", [kopf…], [[zelle…]…])`, `("cards", [seiten-id…])`.

Im Text: `**fett**`, `` `code` ``, `[[seite]]`, `[[seite#anker]]`,
`[[seite#anker|Text]]`, `<kbd>Strg</kbd>` und **`{{Kennung}}`** – eine
Beschriftung des Programms aus `tools/gen_i18n.py`. Sie erscheint in jeder
Sprache genau so wie im Programm; benennt man einen Knopf um, zieht das
Handbuch beim nächsten Bau mit. Eine unbekannte Kennung bricht den Bau ab.

## Bauen

```
python tools/handbuch/gen_handbuch.py            # -> handbuch/
python tools/handbuch/gen_handbuch.py <ordner>   # -> <ordner>/handbuch/
```

Am Ende nennt der Bau fehlende Bilder. Fehlt einer Seite eine Sprache – ein Text
ohne Übersetzung (weder im Aufruf noch in `uebersetzung/`), ein Bild, oder ein
Bild mit Oberfläche nur auf Englisch –, nennt er sie und endet mit Fehler.
`python tools/handbuch/gen_handbuch.py --pruefen` baut nur zur Probe (ctest
`handbuch_sprachen`). Ändert man einen englischen Text, der in `uebersetzung/`
steht, den Eintrag dort mitziehen (der Bau meldet nicht mehr gebrauchte Einträge).

## Bilder neu aufnehmen

Der Selbsttest `BHED_EDITORTEST=handbuch` (gui/selbsttest.cpp,
`handbuchSchritte`) legt die Übungsmission `taspir_tut` auf `taspir1` aus
`assets0.pk3` der eingerichteten Spielordner an, stellt jede Szene ein und fotografiert **nur das eigene Fenster**; neben jedes Foto
schreibt er den Ausschnitt (`<name>.rect`). Umgebung:

- `BHED_FOTOS` – Zielordner, `BHED_SPRACHE` – en / de / zh-Hans / ja / es / cs (Kennungen wie in der Einstellungsdatei)
- `BHED_MISSION_ARCHIV`, `BHED_MISSION_NAME` – Archiv und Karte der Übungsmission (ohne: `assets0.pk3` aus den Spielordnern, `taspir1`)
- `BHED_HB_FENSTER=3840x2160@2` – Fenster x Höhe @ Oberfläche für große Bilder (wird auf den Schirm begrenzt), `BHED_FOTO_NUR=a_` – nur Bilder mit diesem Anfang (die bewegten). Die Bilder des Menü-Editors nimmt `BHED_EDITORTEST=menueeditor BHED_MENUE_BILDER=1` auf (Fenster 2560 x 1500, schmale Spalten, das Menü groß), das Datapad von Jedi Academy `BHED_MENUE_NUR=m7` mit den Original-Spieldaten.
- `BHED_MISSIONEN`, `BHED_HB_ZIEL` – die Übungsmission und ihr Archiv. Beim
  Aufnehmen auf ein Laufwerk aus `subst` legen (z. B. `X:\missionen`), damit
  kein Benutzerpfad im Bild steht; danach `subst X: /d`.
- Laufordner (REST613): Jeder Bildlauf startet das Programm von einem Laufwerk aus `subst`, das auf seinen
  Laufordner zeigt (`subst X: <Laufordner>`, Programm `X:\jkstudio.exe`, Arbeitsordner `X:\`, `BHED_EINSTELLUNGEN=X:\einst`,
  `BHED_FOTOS=X:\fotos`, `BHED_Q3MAP2=X:\bhed_q3map2.exe`). Dann zeigen die Bilder Karten, Bauten, Beispieldateien und
  gespeicherte Stände als `X:\…` statt als Pfad des Arbeitsbereichs. `BHED_MISSIONEN=X:\missionen` gilt für **jeden**
  Bildlauf (auch dock1, tabfenster und Menü-Editor): ohne die Variable zeigt die Startseite unter „Recent missions“ die
  Missionen aus dem echten Dokumente-Ordner. Jedes Handbuchbild liest nach dem Foto seinen Text (`hb::bildOhneLaufpfad`,
  `gui/bildtext.h`: im Modus `handbuch` und `menueeditor` jedes Foto, sonst die `h_*`-Bilder und - seit OFFEN613 - jedes
  Foto, das es unter `handbuch/bilder/en` als Bild gibt, etwa `menue_start_oeffnen` aus dem Modus `menueloeschen`) und
  meldet einen Pfad des Laufs (`Y:\`, `laeufe`, `Users\`) als FEHLER.
- Eigene Fenster (OFFEN613): Steht im Ausschnitt eines Bilds ein Fenster, das ImGui als eigenes Windows-Fenster zeigt (es
  ragt über den Rand des Hauptfensters, etwa der Shader-Editor bei 2538 x 1472), nimmt `hb::fotoTeil` es aus seinem
  eigenen Grafikpuffer an seiner Stelle mit ins Bild (`render::fotoMitFensternAnfordern`); das Protokoll nennt es.
- **Werkzeug (OFFEN613):** `python -I tools/handbuch/bildlauf.py --exe <build\bin\Release> --laeufe <Ordner> --cfg
  <behaved.cfg> --sprachen en de zh-Hans ja es cs --ziel <Ordner> <gruppe> …` macht genau das: je Lauf ein eigener
  Laufordner als eigenes Laufwerk (`--laufwerke X: W:`, je Laufwerk ein Lauf zur Zeit, höchstens zwei), `BHED_MISSIONEN`
  und `BHED_HB_ZIEL` auf diesem Laufwerk in **jedem** Lauf, Leerlauf-Priorität, danach `bilder.py` je Sprache in
  `<ziel>/bilder/<sprache>` (zum Ansehen; übernommen wird von Hand). Gruppen: `handbuch` (der große Lauf),
  `hb:<name>` (`BHED_HB_NUR`), `mb:<name>` (Modell-Block, `BHED_MODELL_NUR`), `menue` (`BHED_MENUE_BILDER=1`), `m7`
  (`--cfg-m7` mit den Original-Spieldaten), `dock1`, `tabfenster`, `modus:<modus>` (ein anderer Selbsttest mit Fotos,
  etwa `modus:menueloeschen`). Spiel- und Testdaten (`BHED_JKA_BASIS`, `BHED_RT_GLA`, `BHED_MB7_BSP` …) kommen aus der
  Umgebung oder aus `--var NAME=wert` (`<LW>` im Wert = Laufwerk des Laufs) - private Pfade stehen nicht im Werkzeug.

Die Bilder des Karten-Editors (`h_karteneditor*`, `h_kartebauen*`) nimmt
`BHED_HB_NUR=karteneditor` auf, nur die der Seite „Karte bauen“
`BHED_HB_NUR=kartebauen` (baut die Testkarten mit `bhed_q3map2.exe`, das der
Lauf wie der Selbsttest der Stufe 3 aus der Arbeitskopie holt), die der
Seiten „Fertige Karten öffnen und ändern“ und „Plugins“ (`h_karte4_*`)
`BHED_HB_NUR=karte4` (öffnet mp/duel1 aus den .pk3 des Spiels), die der
Seite „Optimierer und Grenzen“ (`h_karte5_*`) `BHED_HB_NUR=karte5` (ebenfalls
mp/duel1), die der Seite „Bau-Fortschritt und Teil-Kompilierungen“ und der
Stufe-8a-Abschnitte von „Fertige Karten öffnen und ändern“ (`h_karte8_*`)
`BHED_HB_NUR=karte8` (baut die Testkarten mit `bhed_q3map2.exe`). Die Bilder des Abschnitts „Einen Bau anhalten und fortsetzen“ (`h_vis2c_*`) nimmt `BHED_HB_NUR=vis2c` auf (baut eine Gitterkarte, hält im VIS an, setzt fort). Die Bilder der Seite „Terrain, Spielen, Logik, Spiegel und mehr“ (`h_karte8b_*`) nimmt
`BHED_HB_NUR=karte8b` auf (eine eigene Testkarte mit Hof, Säule, Auslöser, Tür und NPC_spawner). Die Bilder des Tutorials „Deine erste Karte“ (`h_tut_karte_*`) nimmt `BHED_HB_NUR=tutorial` auf: der Lauf führt jeden Schritt in der Oberfläche aus (neue Karte, Brush ziehen, Höhe, Textur, CSG Tool, Licht, info_player_start, AutoCaulk, Optimizer, [Final] Fast, F6, Pack map as .pk3) und prüft das Ergebnis (gui/selbsttest_karte8c.inc). Die Bilder der Seite „GPU-Backen“ (`h_karte_gpubacken_*`) nimmt `BHED_HB_NUR=gpubacken` auf: das Tutorial baut die Karte, dann schaltet der Lauf Build > GPU bake ein, baut noch einmal und prüft Bericht und Lumps (gui/selbsttest_karte8g.inc); die Messtabelle steht in `messung8g.py`. Die Tabellen der Grenzen auf dieser Seite kommen aus
`grenzen.json`, die `kartegrenzen --json tools/handbuch/grenzen.json` aus
der Tabelle im Code schreibt (der ctest `karte_grenzen` vergleicht). Chinesisch:
`BHED_SPRACHE=zh-Hans`, aber `bilder.py … zh`.

Je Sprache ein Lauf, dann

```
python tools/handbuch/bilder.py <fotoordner> <sprache>
```

Ein neues Bild: im Selbsttest einen Schritt `hb::fotoTeil("name", ausschnitt)`
an passender Stelle, im Inhalt `("img", "name", T(...))`. Bildfolgen heißen
`a_<name>_00 … _NN` und werden zu einem bewegten Bild `a_<name>.webp`.

## Prüfen

- Suche: im Browser `…/en/index.html`, `/` drücken, einen Begriff tippen –
  der Treffer springt an den Abschnitt und markiert den Begriff.
- Alle vier Sprachen ansehen (Sprachwahl oben rechts).
- Kein Pfad mit Benutzernamen in den Bildern.
