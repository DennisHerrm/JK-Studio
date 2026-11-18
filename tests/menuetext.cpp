// menuetext.cpp - Menue-Editor M1 Punkt 3: der Textpuffer des Code-Editors.
//
// Mehrfachcursor, Rueckgaengig (Tippen zusammengefasst), CRLF bleibt,
// Suchen mit Regex/Wort/Gross-Klein, Ersetzen mit $1, Klammerpaare ueber
// Strings und Kommentare hinweg, Falten mit Namen, Aenderungsrand,
// Vervollstaendigung, Syntaxfarben.
#include "bhed/menue/textpuffer.h"

#include <cstddef>
#include <cstdio>
#include <string>

using namespace bhed::menue;

namespace {
int g_fehler = 0;
void pruefe(bool ok, const std::string& was) {
    if (!ok) {
        ++g_fehler;
        std::printf("FEHL  %s\n", was.c_str());
    }
}
}  // namespace

int main() {
    const std::string t0 = "menuDef\r\n{\r\n\tname \"a{b\" // }\r\n\titemDef\r\n\t{\r\n\t\tname knopf\r\n\t}\r\n}\r\n";
    Textpuffer p(t0);
    pruefe(p.text() == t0 && p.zeilen() == 9, "Text und Zeilen");
    pruefe(p.zeile(2) == "\tname \"a{b\" // }", "Zeile ohne CRLF");
    pruefe(p.zeilenUmbruch() == "\r\n", "CRLF erkannt");

    {   // rc608: was der Besitzer mit jedem Schritt festhaelt (Menue-Editor: Seite und Auswahl)
        Textpuffer b("abc");
        b.beiwerkFesthalten({0, 2});
        b.ersetze(0, 1, "X");
        b.beiwerkFesthalten({0, 5});
        b.ersetze(1, 2, "Y");
        b.beiwerkFesthalten({1, 7});
        b.beiwerkFesthalten({1, 8});   // nur eine andere Auswahl: der Stand nach dem Schritt bleibt
        const auto ist = [&b](std::initializer_list<int> w) { return b.beiwerk() == std::vector<int>(w); };
        pruefe(b.rueckgaengig() && ist({0, 5}) && b.text() == "Xbc", "Beiwerk: Rueckgaengig bringt den Stand vor dem Schritt");
        pruefe(b.rueckgaengig() && ist({0, 2}) && b.text() == "abc", "Beiwerk: zweites Rueckgaengig ebenso");
        pruefe(b.wiederholen() && ist({0, 5}), "Beiwerk: Wiederholen bringt den Stand nach dem Schritt");
        pruefe(b.wiederholen() && ist({1, 7}) && b.text() == "XYc", "Beiwerk: zweites Wiederholen ebenso");
    }
    {   // rc609 ME1: zwei geloeschte Nachbarn kommen mit Rueckgaengig in ihrer Folge zurueck; Stellen wandern mit
        Textpuffer b("A1B2C3");
        b.ersetzeViele({Ersetzung{2, 4, ""}, Ersetzung{4, 6, ""}});
        pruefe(b.text() == "A1", "Nachbarn: geloescht");
        pruefe(b.rueckgaengig() && b.text() == "A1B2C3", "Nachbarn: Rueckgaengig in der alten Folge");
        pruefe(b.wiederholen() && b.text() == "A1", "Nachbarn: Wiederholen");
        Textpuffer c("x itemDef a itemDef b itemDef c");
        const int w0 = c.version();
        c.ersetze(2, 12, "");   // das erste itemDef weg
        std::uint32_t erstes = 2, zweites = 12, drittes = 22;
        pruefe(c.stelleSeit(w0, erstes) == Textpuffer::Stelle::Weg, "Stelle: das geloeschte ist weg");
        pruefe(c.stelleSeit(w0, zweites) == Textpuffer::Stelle::Da && zweites == 2 && c.stelleSeit(w0, drittes) == Textpuffer::Stelle::Da && drittes == 12,
               "Stelle: die folgenden ruecken nach vorn");
        const int w1 = c.version();
        std::uint32_t nachher = 2;
        pruefe(c.rueckgaengig() && c.stelleSeit(w1, nachher) == Textpuffer::Stelle::Da && nachher == 12, "Stelle: Rueckgaengig schiebt zurueck");
        std::uint32_t frueh = 0;
        pruefe(c.stelleSeit(w0 - 1, frueh) == Textpuffer::Stelle::Unbekannt, "Stelle: vor setzeText unbekannt");
    }
    // Mehrfachcursor tippen
    p.einCursor(p.off(Pos{5, 2}));
    p.cursorDazu(p.off(Pos{2, 1}));
    p.tippe("X");
    p.tippe("Y");
    pruefe(p.zeile(5) == "\t\tXYname knopf" && p.zeile(2) == "\tXYname \"a{b\" // }", "zwei Cursor tippen");
    pruefe(p.rueckgaengig() && p.rueckgaengig() && p.text() == t0, "Rueckgaengig mit zwei Cursorn");
    pruefe(p.wiederholen() && p.wiederholen() && p.zeile(2) == "\tXYname \"a{b\" // }", "Wiederholen");
    p.rueckgaengig();
    p.rueckgaengig();
    p.einCursor(p.off(Pos{5, 2}));
    p.tippe("a");
    p.tippe("b");
    p.tippe("c");
    pruefe(p.rueckgaengig() && p.text() == t0 && !p.kannRueckgaengig(), "Tippen ist EIN Rueckgaengig-Schritt");

    // Ruecktaste an einem Zeilenanfang nimmt \r\n zusammen weg
    p.einCursor(p.zeilenAnfang(1));
    p.loescheZurueck();
    pruefe(p.zeile(0) == "menuDef{", "Ruecktaste loescht CRLF als eins");
    p.rueckgaengig();

    // neue Zeile mit Einrueckung, nach { eine Stufe tiefer
    p.einCursor(p.zeilenEnde(4));
    p.neueZeile();
    pruefe(p.zeile(5) == "\t\t" && p.pos(p.cursor[0].pos).zeile == 5, "neue Zeile nach { eingerueckt");
    p.rueckgaengig();

    // Suchen
    SuchOptionen o;
    pruefe(p.suche("name", o).size() == 2, "suche 'name' 2x");
    o.wort = true;
    pruefe(p.suche("item", o).empty(), "ganzes Wort: 'item' nicht in itemDef");
    o.wort = false;
    o.gross = true;
    pruefe(p.suche("MENUDEF", o).empty(), "Gross/Klein beachten");
    o.gross = false;
    o.regex = true;
    std::string fehler;
    pruefe(p.suche("(", o, &fehler).empty() && !fehler.empty(), "ungueltiger Regex meldet Fehler");
    pruefe(p.ersetzeAlle("name (\\w+)", "name \"$1\"", o) == 1 && p.zeile(5) == "\t\tname \"knopf\"", "Regex-Ersetzen mit $1");
    p.rueckgaengig();

    // Klammerpaare: die { im String und die } im Kommentar zaehlen nicht
    const std::uint32_t auf = p.zeilenAnfang(1);
    const auto zu = p.partnerKlammer(auf);
    pruefe(zu.has_value() && p.pos(*zu).zeile == 7, "Klammerpaar ueber String und Kommentar");
    // Falten
    const auto f = p.falten();
    pruefe(f.size() == 2 && f[0].kopf == "menuDef" && f[0].von == 0 && f[0].bis == 7 && f[1].kopf == "itemDef" &&
               f[1].name == "knopf",
           "Falten: menuDef 0-7, itemDef mit Namen");

    // Strg+D
    p.einCursor(p.off(Pos{2, 2}));
    pruefe(p.naechstesVorkommenDazu() && p.auswahlText() == "name", "Strg+D waehlt das Wort");
    pruefe(p.naechstesVorkommenDazu() && p.cursor.size() == 2, "Strg+D: naechstes Vorkommen");

    // Aenderungsrand
    const ZeilenDiff d = zeilenDiff("a\nb\nc\nd\n", "a\nB\nc\nx\nd\n");
    pruefe(d.geaendert.size() == 6 && d.geaendert[0] == 0 && d.geaendert[1] == 1 && d.geaendert[2] == 0 &&
               d.geaendert[3] == 1 && d.geaendert[4] == 0,
           "Aenderungsrand: geaendert/neu");
    const ZeilenDiff d2 = zeilenDiff("a\nb\nc\n", "a\nc\n");
    pruefe(d2.geloeschtVor.size() == 1 && d2.geloeschtVor[0] == 1, "Aenderungsrand: geloescht vor Zeile 1");

    // Vervollstaendigung
    const auto v = vorschlaege("back", {"background", "backcolor", "cvar", "outlinecolor", "Backcolor"});
    pruefe(v.size() == 2 && v[0] == "backcolor" && v[1] == "background", "Vorschlaege mit Praefix, ohne Doppelte");

    // Farben
    const std::string m = "#include \"x.h\"\nitemDef { name \"a\" type ITEM_TYPE_BUTTON rect 1 2 3 4 text @MENUS_X action { open main } } // k\n";
    const auto fa = faerbe(m, Dialekt::MP, Spiel::JA);
    auto klasse = [&](const std::string& w) {
        const std::size_t a = m.find(w);
        for (const Farbstueck& s : fa) {
            if (s.anfang == a) { return s.klasse; }
        }
        return Farbklasse::Text;
    };
    pruefe(klasse("#include") == Farbklasse::Praeprozessor, "Farbe: Praeprozessor");
    pruefe(klasse("itemDef") == Farbklasse::Block, "Farbe: Block");
    pruefe(klasse("rect") == Farbklasse::MenuWort || klasse("rect") == Farbklasse::ItemWort, "Farbe: Schluesselwort");
    pruefe(klasse("ITEM_TYPE_BUTTON") == Farbklasse::Konstante, "Farbe: Konstante");
    pruefe(klasse("@MENUS_X") == Farbklasse::MenuText, "Farbe: @MENUS");
    pruefe(klasse("open") == Farbklasse::Skript, "Farbe: Skriptbefehl");
    pruefe(klasse("// k") == Farbklasse::Kommentar, "Farbe: Kommentar");
    pruefe(klasse("1 2") == Farbklasse::Zahl, "Farbe: Zahl");

    std::printf("menuetext: %s (%d Fehler)\n", g_fehler == 0 ? "OK" : "FEHLER", g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
