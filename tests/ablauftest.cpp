// ablauftest.cpp - Proben fuer den ICARUS-Nachbau (bhed/ablauf.h)
//
// Ohne Argumente: feste Faelle, jeder aus einer Stelle im Engine-Quelltext.
// Mit Argumenten ein Werkzeug:
//
//   ablauftest <skriptordner> <startpfad> [spielordner...]
//
// fuehrt scripts/<startpfad>.txt aus dem Ordner aus (dekompilierte Skripte)
// und schreibt das flache Skript samt Zeiten. Die Karte wird ueber die
// Skriptverweise in den .bsp der Spielordner gesucht.
#include "bhed/ablauf.h"
#include "bhed/bsp.h"
#include "bhed/pk3.h"
#include "bhed/regelwerk.h"
#include "bhed/script.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace bhed;

namespace {

int fehler = 0;

void pruefe(bool ok, const char* was) {
    if (!ok) {
        std::printf("FEHLER: %s\n", was);
        ++fehler;
    } else {
        std::printf("ok: %s\n", was);
    }
}

Script lies(const std::string& text) {
    Script s;
    std::vector<Diag> d;
    (void)readScript(text, s, d);
    return s;
}

// Die Zeit, zu der der n-te Befehl namens `name` (mit erstem Argument
// `arg`, falls nicht leer) in der Spur `spur` liegt ("" = oben).
double zeitVon(const Ablauf& a, const std::string& spur, const std::string& name, const std::string& arg) {
    const auto such = [&](const std::vector<Node>& ns) -> double {
        double t = 0.0;
        for (const Node& n : ns) {
            if (n.name == "wait") {
                t += std::atof(n.args[0].text.c_str());
                continue;
            }
            if (n.name == name && (arg.empty() || (!n.args.empty() && n.args.back().text == arg) ||
                                   (!n.args.empty() && n.args[0].text == arg))) {
                return t;
            }
        }
        return -1.0;
    };
    if (spur.empty()) {
        return such(a.flach.nodes);
    }
    for (const Node& n : a.flach.nodes) {
        if (n.name == "affect" && !n.args.empty() && n.args[0].text == spur) {
            return such(n.children);
        }
    }
    return -1.0;
}

void feste() {
    AblaufWelt w;
    // 1. wait ( 1000 ) dauert 1050 ms: stempel + d < jetzt (TaskManager.cpp:1100)
    {
        const Script s = lies("wait ( 1000.000 );\ncamera ( ENABLE );\nwait ( 100.000 );\ncamera ( DISABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        pruefe(std::fabs(zeitVon(a, "", "camera", "ENABLE") - 1050.0) < 0.5, "wait 1000 -> 1050 ms (Takt 50)");
        pruefe(std::fabs(zeitVon(a, "", "camera", "DISABLE") - 1200.0) < 0.5, "wait 100 -> 150 ms");
    }
    // 2. do laeuft eingereiht: die Kamera im Task kommt, der Aufrufer wartet
    //    auf die waits im Task (CheckDo setzt m_curSequence).
    {
        const Script s = lies(
            "task ( \"t\" )\n{\n\twait ( 1000.000 );\n\tcamera ( ENABLE );\n}\n"
            "do ( \"t\" );\ncamera ( DISABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        pruefe(std::fabs(zeitVon(a, "", "camera", "ENABLE") - 1050.0) < 0.5, "Kamera im Task laeuft");
        pruefe(std::fabs(zeitVon(a, "", "camera", "DISABLE") - 1050.0) < 0.5, "do haelt den Aufrufer bis zum Task-Ende");
    }
    // 3. affect laeuft nebenher: das wait im Block haelt oben nichts an.
    {
        const Script s = lies(
            "affect ( \"a\", FLUSH )\n{\n\twait ( 2000.000 );\n\tset ( \"SET_ANIM_BOTH\", \"BOTH_STAND1\" );\n}\n"
            "wait ( 500.000 );\ncamera ( ENABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        pruefe(std::fabs(zeitVon(a, "", "camera", "ENABLE") - 550.0) < 0.5, "affect blockiert den Aufrufer nicht");
        pruefe(std::fabs(zeitVon(a, "a", "set", "BOTH_STAND1") - 2050.0) < 0.5, "affect-Block laeuft eigenstaendig");
    }
    // 4. dowait wartet auf die Stimme (TID_CHAN_VOICE)
    {
        AblaufWelt w2;
        w2.klangDauer = [](const std::string&) { return 2345.0; };
        const Script s = lies(
            "affect ( \"a\", FLUSH )\n{\n\ttask ( \"sag\" )\n\t{\n\t\tsound ( CHAN_VOICE, \"sound/x.mp3\" );\n\t}\n"
            "\tdowait ( \"sag\" );\n\tset ( \"SET_ANIM_BOTH\", \"BOTH_STAND1\" );\n}\n");
        const Ablauf a = simuliereAblauf(s, "", w2);
        const double t = zeitVon(a, "a", "set", "BOTH_STAND1");
        pruefe(t >= 2345.0 && t <= 2400.0, "dowait wartet auf CHAN_VOICE");
    }
    // 5. signal / waitsignal ueber Entities
    {
        const Script s = lies(
            "affect ( \"a\", FLUSH )\n{\n\twaitsignal ( \"go\" );\n\tset ( \"SET_ANIM_BOTH\", \"BOTH_STAND1\" );\n}\n"
            "wait ( 3000.000 );\nsignal ( \"go\" );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        const double t = zeitVon(a, "a", "set", "BOTH_STAND1");
        pruefe(t >= 3050.0 && t <= 3100.0, "waitsignal wartet auf das Signal");
    }
    // 6. loop ( 3 ) dreimal, loop ( -1 ) bis zur Grenze
    {
        const Script s = lies("loop ( 3.000 )\n{\n\twait ( 100.000 );\n\tprint ( \"x\" );\n}\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        int n = 0;
        for (const Node& k : a.flach.nodes) { n += (k.name == "print") ? 1 : 0; }
        pruefe(n == 3, "loop ( 3 ) laeuft dreimal");
    }
    // 7. INSERT holt ein laufendes wait zurueck, es beginnt von vorn
    {
        const Script s = lies(
            "affect ( \"a\", FLUSH )\n{\n\twait ( 1000.000 );\n\tprint ( \"nach\" );\n}\n"
            "wait ( 500.000 );\naffect ( \"a\", INSERT )\n{\n\tprint ( \"dazwischen\" );\n}\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        const double t = zeitVon(a, "a", "print", "nach");
        pruefe(t >= 1550.0 && t <= 1650.0, "INSERT: wait beginnt von vorn");
    }
    // 8. Herkunft zeigt auf die Zeile im Startskript
    {
        const Script s = lies("wait ( 100.000 );\ncamera ( ENABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        bool gefunden = false;
        for (std::size_t i = 0; i < a.flach.nodes.size(); ++i) {
            if (a.flach.nodes[i].name == "camera") {
                const AblaufHerkunft* h = a.woher(Path{i});
                gefunden = h != nullptr && h->skript == 0 && h->path == Path{1};
            }
        }
        pruefe(gefunden, "Herkunft der Kamerazeile");
    }
    // 9. ohne Takt (bildMs 0) genau die Summe
    {
        AblaufWelt w0;
        w0.bildMs = 0.0;
        const Script s = lies("wait ( 1000.000 );\ncamera ( ENABLE );\nwait ( 250.000 );\ncamera ( DISABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w0);
        pruefe(std::fabs(zeitVon(a, "", "camera", "DISABLE") - 1250.0) < 0.5, "ohne Takt: Summe der waits");
    }
    // 10. use auf target_scriptrunner startet dessen Skript, Spawner mit delay
    {
        MapData m;
        MapEntity r;
        r.classname = "target_scriptrunner";
        r.targetname = "runner";
        r.keys = {{"classname", "target_scriptrunner"}, {"targetname", "runner"}, {"usescript", "x/zwei"}};
        MapEntity sp;
        sp.classname = "NPC_spawner";
        sp.targetname = "sp1";
        sp.origin = "10 0 0";
        sp.keys = {{"classname", "NPC_spawner"}, {"targetname", "sp1"}, {"NPC_targetname", "bob"},
                   {"delay", "1"}, {"spawnscript", "x/bob"}};
        m.entities = {r, sp};
        auto zwei = std::make_shared<Script>(lies("wait ( 200.000 );\nprint ( \"zwei\" );\n"));
        auto bob = std::make_shared<Script>(lies("set ( \"SET_ANIM_BOTH\", \"BOTH_SIT1\" );\n"));
        AblaufWelt w3;
        w3.karte = &m;
        w3.skript = [zwei, bob](const std::string& p) -> const Script* {
            if (p == "x/zwei") { return zwei.get(); }
            if (p == "x/bob") { return bob.get(); }
            return nullptr;
        };
        const Script s = lies("use ( \"runner\" );\nuse ( \"sp1\" );\nwait ( 3000.000 );\n");
        const Ablauf a = simuliereAblauf(s, "", w3);
        pruefe(zeitVon(a, "runner", "print", "zwei") >= 250.0, "target_scriptrunner startet usescript");
        const auto it = a.erscheint.find("bob");
        pruefe(it != a.erscheint.end() && std::fabs(it->second - 1100.0) < 51.0, "NPC_spawner mit delay 1 s (+100 ms NPC_Begin)");
        pruefe(zeitVon(a, "bob", "set", "BOTH_SIT1") >= 1000.0, "spawnscript laeuft auf der Figur");
    }
    // 10b. rc604: CSequencer::Run (Sequencer.cpp:383-411 OpenJK) legt den
    //      neuen Ablauf nur an (Route -> Prime -> SetCommand -> PushTask,
    //      TaskManager.cpp:857-878) - kein Go(). Er laeuft erst beim naechsten
    //      Update der Entity (G_RunThink, g_main.cpp:1077-1086). Der Runner
    //      (Entity 1) ist in diesem Bild schon dran gewesen: ein Bild spaeter.
    {
        MapData m;
        MapEntity r;
        r.classname = "target_scriptrunner";
        r.targetname = "runner";
        r.keys = {{"classname", "target_scriptrunner"}, {"targetname", "runner"}, {"usescript", "x/jetzt"}};
        m.entities = {r};
        auto jetzt = std::make_shared<Script>(lies("print ( \"jetzt\" );\n"));
        AblaufWelt w3;
        w3.karte = &m;
        w3.skript = [jetzt](const std::string& p) -> const Script* { return p == "x/jetzt" ? jetzt.get() : nullptr; };
        const Script s = lies("use ( \"runner\" );\nwait ( 500.000 );\n");
        const Ablauf a = simuliereAblauf(s, "", w3);
        const double t = zeitVon(a, "runner", "print", "jetzt");
        std::printf("   run: print bei %.1f ms\n", t);
        pruefe(std::fabs(t - 50.0) < 0.5, "Run ohne Go: das Skript beginnt beim naechsten Update der Entity");
    }
    // 11. play ( "PLAY_ROFF" ) haelt TID_MOVE_NAV bis zum letzten Bild
    //     (Q3_Interface.cpp:10698, g_roff.cpp:626). Fehlt die Datei, ruft
    //     niemand Completed (TaskManager.cpp:1603): dowait haengt.
    {
        const Script s = lies(
            "affect ( \"a\", FLUSH )\n{\n\ttask ( \"flug\" )\n\t{\n\t\tplay ( \"PLAY_ROFF\", \"x/bahn\" );\n\t}\n"
            "\tdowait ( \"flug\" );\n\tset ( \"SET_ANIM_BOTH\", \"BOTH_STAND1\" );\n}\n");
        AblaufWelt w4;
        w4.roffDauer = [](const std::string& n) { return n == "x/bahn" ? 1750.0 : kRoffFehlt; };
        const Ablauf a = simuliereAblauf(s, "", w4);
        const double t = zeitVon(a, "a", "set", "BOTH_STAND1");
        pruefe(t >= 1750.0 && t <= 1800.0, "dowait wartet auf die ROFF-Bahn");
        const Ablauf b = simuliereAblauf(s, "", w);
        pruefe(std::fabs(zeitVon(b, "a", "set", "BOTH_STAND1")) < 0.5, "ROFF ohne Angabe: sofort fertig");
        AblaufWelt w5;
        w5.roffDauer = [](const std::string&) { return kRoffFehlt; };
        const Ablauf c = simuliereAblauf(s, "", w5);
        pruefe(zeitVon(c, "a", "set", "BOTH_STAND1") < 0.0, "ROFF fehlt: dowait haengt wie im Spiel");
    }
    // 12. Zerbrechliches feuert seine Ziele im Nachbau (MoverSim bekommt
    //     sie einzeln): func_breakable nach "delay" (F_INT, ganze Sekunden),
    //     misc_model_breakable beim Bruch und target3 beim use danach.
    //     Und jede Benutzung weiss, wer ausgeloest hat.
    {
        MapData m;
        const auto ent = [](const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
            MapEntity e;
            e.classname = k;
            for (const auto& [a, b] : keys) {
                if (a == "targetname") { e.targetname = b; }
            }
            keys.emplace_back("classname", k);
            e.keys = std::move(keys);
            return e;
        };
        m.entities = {ent("func_breakable", {{"targetname", "fels"}, {"target", "runner"}, {"delay", "1.9"},
                                             {"model", "*1"}}),
                      ent("target_scriptrunner", {{"targetname", "runner"}, {"usescript", "x/drei"}}),
                      ent("misc_model_breakable", {{"targetname", "kiste"}, {"health", "5"}, {"target", "t1"},
                                                   {"target3", "t3"}, {"model", "models/k.md3"}}),
                      ent("func_breakable", {{"targetname", "knopf"}, {"spawnflags", "64"}, {"target", "t2"},
                                             {"model", "*2"}})};
        auto drei = std::make_shared<Script>(lies("print ( \"drei\" );\n"));
        AblaufWelt w4;
        w4.karte = &m;
        w4.skript = [drei](const std::string& p) -> const Script* { return p == "x/drei" ? drei.get() : nullptr; };
        const Script s = lies(
            "affect ( \"player\", FLUSH )\n{\n\tuse ( \"fels\" );\n}\n"
            "use ( \"kiste\" );\nwait ( 500.000 );\nuse ( \"kiste\" );\nuse ( \"knopf\" );\nuse ( \"knopf\" );\n"
            "use ( \"fels\" );\nwait ( 3000.000 );\n");
        const Ablauf a = simuliereAblauf(s, "", w4);
        double fels = -1.0;
        double felsLetzt = -1.0;
        double runner = -1.0;
        std::string felsWer;
        int t1 = 0;
        int t2 = 0;
        int t3 = 0;
        int runnerZahl = 0;
        for (const Ablauf::Benutzung& b : a.benutzt) {
            if (b.name == "fels" && fels < 0.0) { fels = b.ms; felsWer = b.ausloeser; }
            if (b.name == "fels") { felsLetzt = b.ms; }
            if (b.name == "runner") { runner = b.ms; ++runnerZahl; }
            t1 += (b.name == "t1") ? 1 : 0;
            t2 += (b.name == "t2") ? 1 : 0;
            t3 += (b.name == "t3") ? 1 : 0;
        }
        pruefe(felsWer == "player", "Benutzung kennt den Ausloeser (affect player)");
        // Pruefung 4b: das zweite use (nach dem wait 500 im Bild 550) stellt
        // nextthink neu (funcBBrushDie, g_breakable.cpp:185-198) - der Bruch
        // kommt 1 s danach, nicht 1 s nach dem ersten.
        pruefe(fels >= 0.0 && felsLetzt > fels + 499.0 && std::fabs(runner - felsLetzt - 1000.0) < 0.5 && runnerZahl == 1,
               ("func_breakable feuert sein target nach delay 1.9 -> 1 s ab dem letzten use, und nur einmal (uses " +
                std::to_string(fels) + " und " + std::to_string(felsLetzt) + ", runner " + std::to_string(runner) +
                " x" + std::to_string(runnerZahl) + ")")
                   .c_str());
        pruefe(zeitVon(a, "runner", "print", "drei") >= felsLetzt + 1000.0, "... und startet damit ein Skript");
        pruefe(t1 == 1 && t3 == 1, "misc_model_breakable: target beim Bruch, target3 beim use danach");
        pruefe(t2 == 2, "USE_NOT_BREAK: jedes use feuert das target");
    }
}

// rc603: der Kartenstart (simuliereKartenstart) und die Reihenfolge der
// Skripte einer Mission (skripteNachStart). Jede Zeit aus dem Quelltext der
// Engine: spawnscript beim Spawnen 0 (g_spawn.cpp:1114-1124), worldspawn 100
// (:1660-1676), trigger_always 300 (g_trigger.cpp:620-624), NPC-Spawner ohne
// targetname 350 -> NPC_Begin 500 -> erstes Bild 550 (NPC_spawn.cpp:2049),
// ClientSpawn am Ende dieses Bildes (g_client.cpp:2432-2434; die Intros
// sprechen dort schon Figuren an, die NPC_Begin erst bei 550 anmeldet).
void kartenstart() {
    MapData m;
    const auto ent = [](const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
        MapEntity e;
        e.classname = k;
        for (const auto& [a, b] : keys) {
            if (a == "targetname") { e.targetname = b; }
            if (a == "origin") { e.origin = b; }
        }
        keys.emplace_back("classname", k);
        e.keys = std::move(keys);
        return e;
    };
    m.entities = {
        ent("worldspawn", {{"spawnscript", "k/welt"}}),
        ent("trigger_multiple", {{"usescript", "k/nie"}, {"model", "*1"}}),   // nur der Spieler beim Betreten
        ent("target_scriptrunner", {{"targetname", "zweit"}, {"usescript", "k/zweit"}}),
        ent("NPC_spawner", {{"targetname", "spawnwache2"}, {"NPC_targetname", "w2"}, {"NPC_type", "stormtrooper"},
                            {"deathscript", "k/tod"}, {"origin", "0 0 0"}}),
        ent("NPC_spawner", {{"NPC_targetname", "wache"}, {"NPC_type", "stormtrooper"}, {"spawnscript", "k/wache"},
                            {"origin", "64 0 0"}}),
        ent("info_player_start", {{"target", "start"}, {"origin", "0 0 0"}}),
        ent("target_scriptrunner", {{"targetname", "start"}, {"usescript", "k/intro"}}),
        ent("target_scriptrunner", {{"targetname", "start"}, {"usescript", "k/spieler"}}),
        ent("trigger_always", {{"target", "immer"}}),
        ent("target_scriptrunner", {{"targetname", "immer"}, {"usescript", "k/immer"}}),
        ent("func_static", {{"spawnscript", "k/statisch"}, {"model", "*2"}}),
        ent("func_static", {{"spawnscript", "k/schwer"}, {"spawnflags", "256"}, {"model", "*3"}}),
        // Ohne NPC_targetname: fuer ICARUS namenlos, das spawnscript laeuft doch.
        ent("NPC_spawner", {{"NPC_type", "stormtrooper"}, {"spawnscript", "k/namenlos"}, {"origin", "0 64 0"}}),
        ent("NPC_spawner", {{"targetname", "spn"}, {"NPC_type", "stormtrooper"}, {"spawnscript", "k/spaeter"},
                            {"origin", "0 128 0"}}),
    };
    std::map<std::string, std::shared_ptr<Script>> skripte;
    skripte["k/intro"] = std::make_shared<Script>(
        lies("wait ( 2000.000 );\nuse ( \"zweit\" );\nuse ( \"spawnwache2\" );\n"));
    skripte["k/zweit"] = std::make_shared<Script>(lies("use ( \"spn\" );\nwait ( 500.000 );\nkill ( \"w2\" );\n"));
    for (const char* n : {"k/welt", "k/nie", "k/tod", "k/wache", "k/spieler", "k/immer", "k/statisch", "k/schwer",
                          "k/namenlos", "k/spaeter"}) {
        skripte[n] = std::make_shared<Script>(lies("wait ( 1.000 );\n"));
    }
    AblaufWelt w;
    w.karte = &m;
    w.skript = [skripte](const std::string& p) -> const Script* {
        const auto it = skripte.find(p);
        return it == skripte.end() ? nullptr : it->second.get();
    };
    w.spielstufe = 0;   // leicht: spawnflags 256 (NOT_EASY) spawnt nicht
    const Ablauf a = simuliereKartenstart(w);
    const auto beginn = [&a](const std::string& p) {
        for (std::size_t i = 0; i < a.skripte.size(); ++i) {
            if (a.skripte[i] == p) { return a.skriptBeginn[i]; }
        }
        return -2.0;
    };
    for (std::size_t i = 0; i < a.skripte.size(); ++i) {
        std::printf("  Kartenstart: %s ab %.0f ms (Folge %d)\n", a.skripte[i].c_str(), a.skriptBeginn[i], a.skriptFolge[i]);
    }
    pruefe(beginn("k/statisch") == 0.0, "Kartenstart: spawnscript einer Entity beim Spawnen (0 ms)");
    pruefe(beginn("k/welt") == 100.0, "Kartenstart: spawnscript von worldspawn ueber den Skriptstarter (100 ms)");
    pruefe(beginn("k/immer") == 300.0, "Kartenstart: trigger_always (300 ms)");
    pruefe(beginn("k/intro") == 550.0 && beginn("k/spieler") == 550.0,
           "Kartenstart: die Ziele der Startposition beim ClientSpawn (Ende des Bildes 550)");
    pruefe(beginn("k/wache") == 550.0, "Kartenstart: NPC-Spawner ohne targetname - spawnscript im ersten Bild nach NPC_Begin (550 ms)");
    // rc604: Run ohne Go - das Intro (Run bei 550, ClientSpawn) laeuft erst
    // im Bild 600 los, sein wait endet bei 2650; k/zweit (Entity 3, vor dem
    // Runner 7) laeuft ab 2700, sein wait 500 endet bei 3250.
    pruefe(beginn("k/zweit") == 2650.0, "Kartenstart: use aus dem Intro nach wait ( 2000 ) (2650 ms)");
    pruefe(beginn("k/tod") == 3250.0, "Kartenstart: kill nach wait ( 500 ) startet das deathscript der gespawnten Figur (3250 ms)");
    pruefe(beginn("k/namenlos") == 550.0, "Kartenstart: Spawner ohne NPC_targetname - spawnscript trotzdem (550 ms)");
    pruefe(beginn("k/spaeter") == 2800.0,
           "Kartenstart: Spawner ohne NPC_targetname per use - spawnscript nach NPC_Begin (use 2700 + 100)");
    pruefe(beginn("k/nie") == -2.0 && beginn("k/schwer") == -2.0,
           "Kartenstart: Trigger beim Betreten und eine Entity, die bei dieser Schwierigkeit nicht spawnt, starten nichts");
    const std::vector<std::string> pfade = {"k/nie", "K/Zweit", "scripts/k/tod.IBI", "k/wache", "k/spieler",
                                            "k/intro", "k/immer", "k/welt", "k/statisch", "k/schwer"};
    const std::vector<std::size_t> folge = skripteNachStart(pfade, a);
    std::string text;
    for (const std::size_t i : folge) { text += " " + pfade[i]; }
    std::printf("  Reihenfolge:%s\n", text.c_str());
    pruefe(folge == std::vector<std::size_t>{8, 7, 6, 3, 5, 4, 1, 2, 0, 9},
           "Reihenfolge: nach dem ersten Start, bei gleicher Zeit nach der Folge (wache, dann intro vor spieler), nie gestartete hinten");
    // Mittlere Schwierigkeit: dann spawnt die Entity mit NOT_EASY.
    w.spielstufe = 1;
    const Ablauf b = simuliereKartenstart(w);
    bool schwer = false;
    for (std::size_t i = 0; i < b.skripte.size(); ++i) { schwer = schwer || (b.skripte[i] == "k/schwer" && b.skriptBeginn[i] == 0.0); }
    pruefe(schwer, "Kartenstart: bei g_spskill 1 spawnt die Entity mit spawnflags 256 und startet ihr spawnscript");
    // Ein gewoehnlicher Ablauf: das Startskript beginnt bei 0, was es per
    // use startet, zur Zeit des use.
    const Ablauf c = simuliereAblauf(*skripte["k/intro"], "k/intro", w);
    pruefe(!c.skriptBeginn.empty() && c.skriptBeginn[0] == 0.0, "Ablauf: das Startskript beginnt bei 0");
}

// rc603 (Durchsicht): Spawner ohne targetname im Kartenstart, wie die Engine
// sie behandelt.
//   * Jeder Spawner erzeugt SEINE Figur mit SEINEM spawnscript, auch wenn
//     mehrere denselben NPC_targetname tragen (t1_fatal: drei NPC_ImpWorker
//     "npc_corpse1" mit spawncorpse, spawncorpse2, spawncorpse3) - NPC_Begin
//     ruft G_ActivateBehavior( ent, BSET_SPAWN ) fuer jede Figur.
//   * NPC_Spawn_Do benutzt die Ziele eines Spawners ohne use-Funktion
//     (e_UseFunc == useF_NULL, also ohne targetname) gleich beim Spawnen:
//     G_UseTargets( ent, ent ) (NPC_spawn.cpp:1762-1766 OpenJK, :2805-2811
//     Movie Duels) - im Bild 400, in dem NPC_Spawn_Go laeuft.
void kartenstartSpawner() {
    MapData m;
    const auto ent = [](const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
        MapEntity e;
        e.classname = k;
        for (const auto& [a, b] : keys) {
            if (a == "targetname") { e.targetname = b; }
            if (a == "origin") { e.origin = b; }
        }
        keys.emplace_back("classname", k);
        e.keys = std::move(keys);
        return e;
    };
    m.entities = {
        ent("worldspawn", {}),
        ent("info_player_start", {{"origin", "0 0 0"}}),
        ent("NPC_ImpWorker", {{"NPC_targetname", "leiche"}, {"spawnscript", "k/leiche1"}, {"origin", "0 256 0"}}),
        ent("NPC_ImpWorker", {{"NPC_targetname", "leiche"}, {"spawnscript", "k/leiche2"}, {"origin", "64 256 0"}}),
        ent("NPC_ImpWorker", {{"NPC_targetname", "leiche"}, {"spawnscript", "k/leiche3"}, {"origin", "128 256 0"}}),
        ent("NPC_spawner", {{"NPC_type", "stormtrooper"}, {"target", "autoziel"}, {"origin", "0 384 0"}}),
        ent("target_scriptrunner", {{"targetname", "autoziel"}, {"usescript", "k/auto"}}),
        ent("NPC_spawner", {{"NPC_type", "stormtrooper"}, {"NPC_targetname", "mitziel"}, {"spawnscript", "k/mitziel"},
                            {"target", "autoziel2"}, {"origin", "0 512 0"}}),
        ent("target_scriptrunner", {{"targetname", "autoziel2"}, {"usescript", "k/auto2"}}),
    };
    std::map<std::string, std::shared_ptr<Script>> skripte;
    for (const char* n : {"k/leiche1", "k/leiche2", "k/leiche3", "k/auto", "k/mitziel", "k/auto2"}) {
        skripte[n] = std::make_shared<Script>(lies("wait ( 1.000 );\n"));
    }
    AblaufWelt w;
    w.karte = &m;
    w.skript = [skripte](const std::string& p) -> const Script* {
        const auto it = skripte.find(p);
        return it == skripte.end() ? nullptr : it->second.get();
    };
    w.spielstufe = 1;
    const Ablauf a = simuliereKartenstart(w);
    const auto beginn = [&a](const std::string& p) {
        for (std::size_t i = 0; i < a.skripte.size(); ++i) {
            if (a.skripte[i] == p) { return a.skriptBeginn[i]; }
        }
        return -2.0;
    };
    for (std::size_t i = 0; i < a.skripte.size(); ++i) {
        std::printf("  Kartenstart (Spawner): %s ab %.0f ms\n", a.skripte[i].c_str(), a.skriptBeginn[i]);
    }
    pruefe(beginn("k/leiche1") == 550.0 && beginn("k/leiche2") == 550.0 && beginn("k/leiche3") == 550.0,
           "Kartenstart: drei Spawner mit demselben NPC_targetname - jedes spawnscript im Bild 550 (t1_fatal npc_corpse1)");
    pruefe(beginn("k/auto") == 400.0,
           "Kartenstart: Spawner ohne targetname benutzt sein target beim Spawnen (NPC_Spawn_Do, Bild 400)");
    pruefe(beginn("k/auto2") == 400.0 && beginn("k/mitziel") == 550.0,
           "Kartenstart: Spawner mit NPC_targetname und target - Ziel bei 400, spawnscript bei 550");
}

// rc603 (Durchsicht): Entities, deren Spawnfunktion sie gleich wieder
// freigibt, starten kein spawnscript. G_SpawnGEntityFromSpawnVars fragt
// ValidEntity NACH G_CallSpawn (g_spawn.cpp:1108-1114 OpenJK); G_FreeEntity
// hat die Entity da schon geleert (memset, g_utils.cpp:988), behaviorSet ist
// leer. SP_waypoint / SP_waypoint_small / SP_waypoint_navgoal geben immer
// frei (g_nav.cpp:172-300 OpenJK, :162-283 Movie Duels), SP_info_null (auch
// func_group) mit spawnflags 1, sonst erst bei START_TIME_REMOVE_ENTS
// (g_misc.cpp:54-65), SP_light ohne targetname (g_misc.cpp:164-169).
// t1_fatal: der waypoint_navgoal "riposte1" mit spawnscript
// t1_fatal/riposte1 stand als erster Reiter vorn (@0); vjun1 ebenso
// common/nav_goto (waypoint_navgoal "haztroopernav").
void kartenstartFreigegeben() {
    MapData m;
    const auto ent = [](const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
        MapEntity e;
        e.classname = k;
        for (const auto& [a, b] : keys) {
            if (a == "targetname") { e.targetname = b; }
            if (a == "origin") { e.origin = b; }
        }
        keys.emplace_back("classname", k);
        e.keys = std::move(keys);
        return e;
    };
    m.entities = {
        ent("worldspawn", {}),
        ent("info_player_start", {{"origin", "0 0 0"}}),
        ent("waypoint_navgoal", {{"targetname", "riposte1"}, {"spawnscript", "k/navziel"}, {"origin", "0 64 0"}}),
        ent("waypoint", {{"spawnscript", "k/wegpunkt"}, {"origin", "0 128 0"}}),
        ent("waypoint_small", {{"spawnscript", "k/wegpunktklein"}, {"origin", "0 192 0"}}),
        ent("info_null", {{"spawnflags", "1"}, {"spawnscript", "k/nullweg"}, {"origin", "0 256 0"}}),
        ent("func_group", {{"spawnflags", "1"}, {"spawnscript", "k/gruppeweg"}}),
        ent("info_null", {{"targetname", "bleibt"}, {"spawnscript", "k/nullbleibt"}, {"origin", "0 320 0"}}),
        ent("light", {{"spawnscript", "k/lichtweg"}, {"origin", "0 384 0"}}),
        ent("light", {{"targetname", "lampe"}, {"spawnscript", "k/licht"}, {"origin", "0 448 0"}}),
        ent("func_static", {{"spawnscript", "k/statisch"}, {"model", "*1"}}),
    };
    std::map<std::string, std::shared_ptr<Script>> skripte;
    for (const char* n : {"k/navziel", "k/wegpunkt", "k/wegpunktklein", "k/nullweg", "k/gruppeweg", "k/nullbleibt",
                          "k/lichtweg", "k/licht", "k/statisch"}) {
        skripte[n] = std::make_shared<Script>(lies("wait ( 1.000 );\n"));
    }
    AblaufWelt w;
    w.karte = &m;
    w.skript = [skripte](const std::string& p) -> const Script* {
        const auto it = skripte.find(p);
        return it == skripte.end() ? nullptr : it->second.get();
    };
    w.spielstufe = 1;
    const Ablauf a = simuliereKartenstart(w);
    const auto beginn = [&a](const std::string& p) {
        for (std::size_t i = 0; i < a.skripte.size(); ++i) {
            if (a.skripte[i] == p) { return a.skriptBeginn[i]; }
        }
        return -2.0;
    };
    for (std::size_t i = 0; i < a.skripte.size(); ++i) {
        std::printf("  Kartenstart (freigegeben): %s ab %.0f ms\n", a.skripte[i].c_str(), a.skriptBeginn[i]);
    }
    pruefe(beginn("k/navziel") < 0.0 && beginn("k/wegpunkt") < 0.0 && beginn("k/wegpunktklein") < 0.0,
           "Kartenstart: waypoint, waypoint_small, waypoint_navgoal geben sich beim Spawnen frei - kein spawnscript");
    pruefe(beginn("k/nullweg") < 0.0 && beginn("k/gruppeweg") < 0.0 && beginn("k/lichtweg") < 0.0,
           "Kartenstart: info_null/func_group mit spawnflags 1 und light ohne targetname - kein spawnscript");
    pruefe(beginn("k/nullbleibt") == 0.0 && beginn("k/licht") == 0.0 && beginn("k/statisch") == 0.0,
           "Kartenstart: info_null ohne spawnflags 1, light mit targetname, func_static - spawnscript bei 0");
}

std::string slurp(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

void schreibe(const std::vector<Node>& ns, int tiefe, double t0, const Ablauf& a, const Path& basis,
              const std::string& wer) {
    double t = t0;
    for (std::size_t i = 0; i < ns.size(); ++i) {
        const Node& n = ns[i];
        Path p = basis;
        p.push_back(i);
        if (n.name == "wait") {
            t += std::atof(n.args[0].text.c_str());
            continue;
        }
        std::string args;
        for (const Arg& x : n.args) {
            args += (args.empty() ? "" : ", ") + x.text;
        }
        const AblaufHerkunft* h = a.woher(p);
        const std::string von = (h != nullptr && h->skript >= 0) ? a.skripte[static_cast<std::size_t>(h->skript)] : "";
        if (n.name == "affect") {
            schreibe(n.children, tiefe + 1, t, a, p, n.args.empty() ? std::string{} : n.args[0].text);
            continue;
        }
        // "@wer zeit befehl ( ... ) [skript]" - eindeutig fuer den Vergleich
        // mit dem Spielprotokoll (behaved_ingame/vergleich.py).
        std::printf("@%s %.0f %s ( %s )   [%s]\n", wer.empty() ? a.traeger.c_str() : wer.c_str(), t,
                    n.name.c_str(), args.c_str(), von.c_str());
    }
}

int werkzeug(int argc, char** argv) {
    const std::filesystem::path ordner = argv[1];
    const std::string start = argv[2];
    std::map<std::string, std::unique_ptr<Script>> cache;
    const auto laden = [&](const std::string& pfad) -> const Script* {
        auto it = cache.find(pfad);
        if (it != cache.end()) {
            return it->second.get();
        }
        const std::filesystem::path f = ordner / "scripts" / (pfad + ".txt");
        if (!std::filesystem::exists(f)) {
            cache[pfad] = nullptr;
            return nullptr;
        }
        auto s = std::make_unique<Script>(lies(slurp(f)));
        const Script* r = s.get();
        cache[pfad] = std::move(s);
        return r;
    };
    MapData karte;
    // --npc <datei>: je Zeile "<npc_type> <walkSpeed> <runSpeed>" - die
    // Tempi aus den .npc-Dateien, damit Gehzeiten wie in der App rechnen.
    std::map<std::string, std::pair<float, float>> tempi;
    for (int i = 3; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--npc") {
            std::ifstream f(argv[i + 1]);
            std::string typ;
            float geh = 0.0F;
            float lauf = 0.0F;
            while (f >> typ >> geh >> lauf) {
                for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                tempi[typ] = {geh, lauf};
            }
        }
    }
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a.size() > 4 && a.substr(a.size() - 4) == ".bsp") {
            // Karte direkt aus einer Datei
            (void)readBsp(slurp(a), karte);
            continue;
        }
    }
    const Script* s = laden(start);
    if (s == nullptr) {
        std::printf("Skript %s fehlt\n", start.c_str());
        return 2;
    }
    AblaufWelt w;
    w.karte = karte.empty() ? nullptr : &karte;
    w.skript = laden;
    if (!tempi.empty()) {
        w.tempo = [&karte, &tempi](const std::string& figur, bool gehen) -> float {
            for (const MapEntity& e : karte.entities) {
                const std::string* n = e.find("NPC_targetname");
                if (n == nullptr || *n != figur) {
                    continue;
                }
                std::string typ;
                if (const std::string* ty = e.find("NPC_type")) {
                    typ = *ty;
                } else if (e.classname.size() > 4) {
                    typ = e.classname.substr(4);
                }
                for (char& c : typ) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                const auto it = tempi.find(typ);
                if (it != tempi.end()) {
                    return gehen ? it->second.first : it->second.second;
                }
            }
            return -1.0F;
        };
    }
    const Ablauf a = simuliereAblauf(*s, start, w);
    std::printf("Traeger: %s%s  Ende %.0f ms, simuliert bis %.0f, %d Befehle, %zu Skripte\n",
                a.traeger.c_str(), a.traegerIstFigur ? " (Figur)" : "", a.endeMs, a.laufMs, a.befehle,
                a.skripte.size());
    for (const auto& [n, t] : a.erscheint) {
        std::printf("  erscheint %s bei %.0f\n", n.c_str(), t);
    }
    for (const std::string& h : a.hinweise) {
        std::printf("  Hinweis: %s\n", h.c_str());
    }
    schreibe(a.flach.nodes, 0, 0.0, a, Path{}, std::string{});
    return 0;
}

}  // namespace

// rc604: ein Skriptname, dessen Spawner G_SpawnGEntityFromSpawnVars wegen der
// Schwierigkeit freigibt (code/game/g_spawn.cpp:1064-1075 OpenJK): affect findet
// niemanden, der Block laeuft nicht.
void entfernterSpawner() {
    MapData m;
    MapEntity sp;
    sp.classname = "NPC_spawner";
    sp.origin = "0 0 0";
    sp.keys = {{"classname", "NPC_spawner"}, {"NPC_targetname", "wache"}, {"NPC_type", "stormtrooper"},
               {"spawnflags", "1024"}, {"origin", "0 0 0"}};
    m.entities = {sp};
    MapEntity welt;
    welt.classname = "worldspawn";
    welt.keys = {{"classname", "worldspawn"}};
    m.entities.insert(m.entities.begin(), welt);
    const Script s = lies("affect ( \"wache\", FLUSH )\n{\n\tprint ( \"da\" );\n}\n");
    const auto drucke = [&](int stufe) {
        AblaufWelt w;
        w.karte = &m;
        w.spielstufe = stufe;
        const Ablauf a = simuliereAblauf(s, "", w);
        return zeitVon(a, "wache", "print", "da") >= 0.0 ? 1 : 0;
    };
    const int schwer = drucke(2);
    const int leicht = drucke(0);
    std::printf("  entfernter Spawner: print schwer %d, leicht %d\n", schwer, leicht);
    pruefe(schwer == 0 && leicht == 1, "affect auf eine Figur, deren Spawner die Schwierigkeit entfernt: laeuft nicht");
}

// rc605: eine explodierende misc_trip_mine benutzt ihr target (WP_Explode ->
// G_UseTargets) - der Nachbau rechnet den target_counter dahinter (count 2:
// erst die zweite Explosion feuert usescript und target) und gibt die
// Benutzung der Wand an MoverSim weiter.
void fallenZiele() {
    MapData m;
    const auto ent = [](const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
        MapEntity e;
        e.classname = k;
        for (const auto& [a, b] : keys) {
            if (a == "targetname") { e.targetname = b; }
            if (a == "origin") { e.origin = b; }
        }
        keys.emplace_back("classname", k);
        e.keys = std::move(keys);
        return e;
    };
    m.entities = {
        ent("worldspawn", {}),
        ent("misc_trip_mine", {{"target", "zaehler"}, {"origin", "0 0 0"}}),
        ent("misc_trip_mine", {{"target", "zaehler"}, {"origin", "64 0 0"}}),
        ent("target_counter", {{"targetname", "zaehler"}, {"count", "2"}, {"usescript", "f/zaehler"}, {"target", "wand"}}),
        ent("func_usable", {{"targetname", "wand"}, {"model", "*1"}}),
    };
    std::map<std::string, std::shared_ptr<Script>> skripte;
    skripte["f/zaehler"] = std::make_shared<Script>(lies("print ( \"zaehler\" );\n"));
    AblaufWelt w;
    w.karte = &m;
    w.skript = [skripte](const std::string& p) -> const Script* {
        const auto it = skripte.find(p);
        return it == skripte.end() ? nullptr : it->second.get();
    };
    w.fallenUses = {{600.0, "zaehler", 1}, {1200.0, "zaehler", 2}};
    const Script s = lies("wait ( 2000.000 );\n");
    const Ablauf a = simuliereAblauf(s, "", w);
    const double druck = zeitVon(a, "zaehler", "print", "zaehler");
    int wand = 0;
    double wandMs = -1.0;
    for (const Ablauf::Benutzung& b : a.benutzt) {
        if (b.name == "wand") {
            ++wand;
            wandMs = b.ms;
        }
    }
    std::printf("  Fallenziele: usescript bei %.0f, Wand %d mal (bei %.0f)\n", druck, wand, wandMs);
    pruefe(druck >= 1200.0 && druck < 1300.0, "zweite Explosion: target_counter feuert usescript (count 2)");
    pruefe(wand == 1 && std::fabs(wandMs - 1200.0) < 0.5, "zweite Explosion: target des Zaehlers einmal benutzt, bei 1200 ms");
}

// rc605 (fix605): Parameter eines Ausloesers. vjun3 elevator_up laeuft auf dem
// target_scriptrunner t133 (parm1 "first_elevator"); affect ( $get( STRING,
// "SET_PARM1" )$ ) liest dessen parm1, und im Block liest der move
// $tag( get( STRING, "SET_PARM1" ), ORIGIN )$ den parm1 des Aufzugs
// ("first_tag"). Dieselbe targetname haben dort auch NPCs - der Traeger ist
// der Scriptrunner mit dem usescript.
void ausloeserParms() {
    MapData m;
    const auto ent = [](const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
        MapEntity e;
        e.classname = k;
        for (const auto& [a, b] : keys) {
            if (a == "targetname") { e.targetname = b; }
            if (a == "origin") { e.origin = b; }
        }
        keys.emplace_back("classname", k);
        e.keys = std::move(keys);
        return e;
    };
    m.entities = {
        ent("worldspawn", {}),
        ent("NPC_Imperial", {{"targetname", "t133"}, {"origin", "0 0 0"}}),
        ent("target_scriptrunner", {{"targetname", "t133"}, {"parm1", "first_elevator"}, {"usescript", "v/up"}, {"origin", "8 0 0"}}),
        ent("func_static", {{"script_targetname", "first_elevator"}, {"parm1", "first_tag"}, {"origin", "0 0 100"}, {"model", "*1"}}),
        ent("ref_tag", {{"targetname", "first_tag"}, {"origin", "0 0 500"}}),
    };
    const Script s = lies(
        "affect ( $get( STRING, \"SET_PARM1\" )$, FLUSH )\n{\n"
        "\ttask ( \"lift_move_up\" )\n\t{\n\t\twait ( 300.000 );\n"
        "\t\tmove ( $tag( get( STRING, \"SET_PARM1\" ), ORIGIN )$, < 0.000 0.000 0.000 >, 10000.000 );\n\t}\n"
        "\tdo ( \"lift_move_up\" );\n\twait ( \"lift_move_up\" );\n}\n"
        "wait ( 500.000 );\n");
    AblaufWelt w;
    w.karte = &m;
    const Ablauf a = simuliereAblauf(s, "v/up", w);
    const Node* mv = nullptr;
    for (const Node& n : a.flach.nodes) {
        if (n.name != "affect" || n.args.empty() || n.args[0].text != "first_elevator") { continue; }
        for (const Node& c : n.children) {
            if (c.name == "move") { mv = &c; }
        }
    }
    const double t = zeitVon(a, "first_elevator", "move", "");
    std::printf("  Ausloeser-Parameter: Traeger %s, move %s bei %.0f\n", a.traeger.c_str(),
                mv != nullptr && !mv->args.empty() ? mv->args[0].text.c_str() : "-", t);
    pruefe(mv != nullptr, "affect ( $get( STRING, SET_PARM1 )$ ) trifft den Aufzug aus parm1 des Scriptrunners");
    pruefe(mv != nullptr && !mv->args.empty() && mv->args[0].text.find("\"first_tag\"") != std::string::npos &&
               mv->args[0].text.find("get") == std::string::npos,
           "im Block liest get( STRING, SET_PARM1 ) den parm1 des Aufzugs (first_tag)");
    // Dieselbe Zeit wie mit festen Namen (die Parameter aendern den Takt nicht).
    const Script s2 = lies(
        "affect ( \"first_elevator\", FLUSH )\n{\n"
        "\ttask ( \"lift_move_up\" )\n\t{\n\t\twait ( 300.000 );\n"
        "\t\tmove ( < 0.000 0.000 500.000 >, < 0.000 0.000 0.000 >, 10000.000 );\n\t}\n"
        "\tdo ( \"lift_move_up\" );\n\twait ( \"lift_move_up\" );\n}\n"
        "wait ( 500.000 );\n");
    const double t2 = zeitVon(simuliereAblauf(s2, "v/up", w), "first_elevator", "move", "");
    std::printf("  mit festen Namen: move bei %.0f\n", t2);
    pruefe(t2 > 0.0 && std::fabs(t - t2) < 0.5, "der move kommt zur selben Zeit wie mit festen Namen");
}

// Zeitleiste 4 Punkt 4: wait ( "name" ) wartet auf die Taskgruppe "name"
// desselben Traegers (CTaskManager::Wait, code/icarus/TaskManager.cpp, OpenJK
// und Movie Duels gleich). Die Gruppe entsteht beim Laden des Skripts
// (CSequencer::Route -> ParseTask -> AddTaskGroup); vor dem ersten do hat sie
// keine Aufgabe und gilt als fertig (CTaskGroup::Complete: m_numCompleted ==
// m_completedTasks.size(), taskmanager.h). Ohne task dieses Namens liefert
// GetTaskGroup NULL, completed bleibt false - der wait kommt jedes Bild
// wieder (PushTask PUSH_BACK) und haengt.
void wartenAufNamen() {
    // Die Aufgabe in der Gruppe endet erst mit der Stimme (CHAN_VOICE haelt sie,
    // G_CheckTasksCompleted) - do laeuft danach sofort weiter.
    AblaufWelt w;
    w.klangDauer = [](const std::string&) { return 1500.0; };
    const auto zeit = [&w](const std::string& rumpf) {
        return zeitVon(simuliereAblauf(lies("affect ( \"a\", FLUSH )\n{\n" + rumpf + "\tprint ( \"da\" );\n}\n"), "", w), "a",
                       "print", "da");
    };
    const std::string task = "\ttask ( \"rede\" )\n\t{\n\t\tsound ( CHAN_VOICE, \"sound/x.mp3\" );\n\t}\n";
    const double nurDo = zeit(task + "\tdo ( \"rede\" );\n");
    const double nachDo = zeit(task + "\tdo ( \"rede\" );\n\twait ( \"rede\" );\n");
    const double vorDo = zeit(task + "\twait ( \"rede\" );\n");
    const double fremd = zeit(task + "\twait ( \"gibtsnicht\" );\n");
    const double ohne = zeit(task + "\tdo ( \"rede\" );\n\twait ( 2000.000 );\n");
    const double danach = zeit(task + "\tdo ( \"rede\" );\n\twait ( 2000.000 );\n\twait ( \"rede\" );\n");
    std::printf("  wait ( \"name\" ): nur do %.0f, nach do %.0f, vor do %.0f, ohne task %.0f, nach dem Ende %.0f (ohne wait %.0f)\n",
                nurDo, nachDo, vorDo, fremd, danach, ohne);
    pruefe(nurDo >= 0.0 && nurDo < 60.0 && nachDo >= 1500.0 && nachDo < 1600.0,
           "wait ( \"rede\" ) nach do: bis die Gruppe fertig ist (do allein laeuft weiter)");
    pruefe(vorDo >= 0.0 && vorDo < 60.0, "wait ( \"rede\" ) vor dem ersten do: die leere Gruppe ist fertig");
    pruefe(fremd < 0.0, "wait ( \"gibtsnicht\" ) ohne task: haengt wie im Spiel");
    pruefe(ohne > 0.0 && danach == ohne, "wait ( \"rede\" ) nach dem Ende der Gruppe: sofort");
}

// rc605 (Ende): SET_MISSIONFAILED - stop_icarus nach dem Bild, wenn keine Kamera
// laeuft (g_active.cpp:4855-4865 OpenJK); in einer Kamerafahrt erst nach DISABLE.
void missionGescheitert() {
    AblaufWelt w;
    {
        const Script s = lies(
            "affect ( \"a\", FLUSH )\n{\n\twait ( 2000.000 );\n\tset ( \"SET_ANIM_BOTH\", \"BOTH_STAND1\" );\n}\n"
            "wait ( 500.000 );\nset ( \"SET_MISSIONFAILED\", \"MISSIONFAILED_JAN\" );\nwait ( 1000.000 );\ncamera ( ENABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        std::printf("  Mission gescheitert: bei %.0f (%s), Skripte bis %.0f, ENABLE %.0f, a %.0f\n", a.missionFailedMs,
                    a.missionFailedText.c_str(), a.skripteStoppMs, zeitVon(a, "", "camera", "ENABLE"),
                    zeitVon(a, "a", "set", "BOTH_STAND1"));
        pruefe(std::fabs(a.missionFailedMs - 550.0) < 0.5 && a.missionFailedText == "MISSIONFAILED_JAN",
               "SET_MISSIONFAILED bei 550 gemerkt");
        pruefe(std::fabs(a.skripteStoppMs - 550.0) < 0.5, "ohne Kamera halten die Skripte nach diesem Bild an (stop_icarus)");
        pruefe(zeitVon(a, "", "camera", "ENABLE") < 0.0, "der Befehl nach dem wait laeuft nicht mehr");
        pruefe(zeitVon(a, "a", "set", "BOTH_STAND1") < 0.0, "auch andere Skripte (affect) laufen nicht weiter");
    }
    {
        // G_PlayerGuiltDeath: der Spieler (hier per affect bekannt) haelt BOTH_FORCEHEAL_START.
        const Script s = lies(
            "affect ( \"player\", FLUSH )\n{\n\twait ( 100.000 );\n}\n"
            "wait ( 500.000 );\nset ( \"SET_MISSIONFAILED\", \"MISSIONFAILED_JAN\" );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        pruefe(std::fabs(zeitVon(a, "player", "set", "BOTH_FORCEHEAL_START") - 550.0) < 0.5 &&
                   std::fabs(zeitVon(a, "player", "set", "-1") - 550.0) < 0.5,
               "der Spieler spielt BOTH_FORCEHEAL_START gehalten (G_PlayerGuiltDeath)");
    }
    {
        const Script s = lies(
            "camera ( ENABLE );\nwait ( 500.000 );\nset ( \"SET_MISSIONFAILED\", \"MISSIONFAILED_JAN\" );\n"
            "wait ( 500.000 );\ncamera ( DISABLE );\nwait ( 500.000 );\ncamera ( ENABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        std::printf("  Mission gescheitert in der Kamerafahrt: Skripte bis %.0f, DISABLE %.0f\n", a.skripteStoppMs,
                    zeitVon(a, "", "camera", "DISABLE"));
        pruefe(std::fabs(zeitVon(a, "", "camera", "DISABLE") - 1100.0) < 0.5, "in der Kamerafahrt laufen die Skripte weiter");
        pruefe(std::fabs(a.skripteStoppMs - 1100.0) < 0.5, "nach DISABLE halten sie an");
    }
    // rc605 (Ende): SET_HEALTH 0 auf den Spieler - Q3_SetHealth setzt stop_icarus
    // sofort, auch in einer Kamerafahrt (Q3_Interface.cpp:2310-2321 OpenJK).
    {
        const Script s = lies(
            "camera ( ENABLE );\n"
            "affect ( \"player\", FLUSH )\n{\n\twait ( 500.000 );\n\tset ( \"SET_HEALTH\", \"0\" );\n}\n"
            "wait ( 1000.000 );\ncamera ( DISABLE );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        std::printf("  SET_HEALTH 0 auf den Spieler: Skripte bis %.0f (Spieler %d), DISABLE %.0f\n", a.skripteStoppMs,
                    a.skripteStoppSpieler ? 1 : 0, zeitVon(a, "", "camera", "DISABLE"));
        pruefe(a.skripteStoppSpieler && std::fabs(a.skripteStoppMs - 550.0) < 0.5 && zeitVon(a, "", "camera", "DISABLE") < 0.0,
               "SET_HEALTH 0 auf den Spieler haelt alle Skripte an (stop_icarus), auch in der Kamerafahrt");
    }
}

// rc605 (Schlussrunde): G_ChangeMap (code/game/g_utils.cpp:1847-1877 OpenJK,
// g_utils.cpp:2320-2352 MD; codeJK2/game/g_utils.cpp:1339-1361): ein mapname mit
// '+' oeffnet unter OpenJK/Movie Duels nur ein Menue (uimenu, academy: +saberMenu) -
// die Karte laeuft weiter; ist der Spieler tot (PM_DEAD nach SET_MISSIONFAILED),
// wechselt nichts. Jedi Outcast kennt den '+'-Zweig nicht.
void kartenwechsel() {
    MapData m;
    const auto ent = [](const std::string& k, const std::string& tn, const std::string& karte) {
        MapEntity e;
        e.classname = k;
        e.targetname = tn;
        e.keys = {{"classname", k}, {"targetname", tn}, {"mapname", karte}};
        return e;
    };
    m.entities = {ent("worldspawn", "", ""), ent("target_level_change", "menu", "+saberMenu"),
                  ent("target_level_change", "weiter", "md_naechste")};
    AblaufWelt w;
    w.karte = &m;
    const Script menue = lies("wait ( 500.000 );\nuse ( \"menu\" );\nwait ( 500.000 );\ncamera ( ENABLE );\n");
    const Script karte = lies("wait ( 500.000 );\nuse ( \"weiter\" );\nwait ( 500.000 );\ncamera ( ENABLE );\n");
    const Script tot = lies(
        "camera ( ENABLE );\nwait ( 500.000 );\nset ( \"SET_MISSIONFAILED\", \"MISSIONFAILED_JAN\" );\n"
        "wait ( 500.000 );\nuse ( \"weiter\" );\nwait ( 100.000 );\ncamera ( DISABLE );\n");
    regelwerkAnwendenSpiel(kRegelwerkMovieDuels, -1);
    {
        const Ablauf a = simuliereAblauf(menue, "", w);
        std::printf("  Kartenwechsel +saberMenu (MD): bei %.0f, ENABLE %.0f\n", a.kartenwechselMs,
                    zeitVon(a, "", "camera", "ENABLE"));
        pruefe(a.kartenwechselMs < 0.0 && zeitVon(a, "", "camera", "ENABLE") > 1000.0 && std::fabs(a.menueMs - 550.0) < 0.5 &&
                   a.menueName == "saberMenu",
               "mapname mit '+' oeffnet nur ein Menue, die Karte laeuft weiter (Movie Duels)");
        const Ablauf b = simuliereAblauf(karte, "", w);
        pruefe(std::fabs(b.kartenwechselMs - 550.0) < 0.5 && b.kartenwechselKarte == "md_naechste" &&
                   zeitVon(b, "", "camera", "ENABLE") < 0.0,
               "eine echte Karte beendet die Vorschau nach dem Bild");
        const Ablauf c = simuliereAblauf(tot, "", w);
        std::printf("  Kartenwechsel nach SET_MISSIONFAILED: bei %.0f, DISABLE %.0f\n", c.kartenwechselMs,
                    zeitVon(c, "", "camera", "DISABLE"));
        pruefe(c.kartenwechselMs < 0.0 && zeitVon(c, "", "camera", "DISABLE") > 1000.0,
               "der tote Spieler (PM_DEAD) wechselt die Karte nicht");
    }
    regelwerkAnwendenSpiel(kRegelwerkOpenJK, -1);
    pruefe(simuliereAblauf(menue, "", w).kartenwechselMs < 0.0, "OpenJK: '+' oeffnet nur ein Menue");
    regelwerkAnwendenSpiel(kRegelwerkJediOutcast, -1);
    pruefe(std::fabs(simuliereAblauf(menue, "", w).kartenwechselMs - 550.0) < 0.5,
           "Jedi Outcast: kein '+'-Zweig, die Karte endet");
    regelwerkAnwendenSpiel(kRegelwerkMovieDuels, -1);
}

// F4b: die target-Kette wie im Spiel (B4b-8 bis B4b-14). Jede Zeit aus g_target.cpp/g_trigger.cpp (OpenJK, MD gleich):
// "delay" ist F_INT (g_spawn.cpp:302), target_relay_use/target_relay_use_go (g_target.cpp:404-466), Use_Target_Delay
// (:78-85), target_counter_use (:579-626), scriptrunner_run/target_scriptrunner_use (:722-815), target_random_use
// (:649-713), GEntity_UseFunc (g_functions.cpp:243-248).
namespace f4b {

MapEntity ent(const std::string& k, std::vector<std::pair<std::string, std::string>> keys) {
    MapEntity e;
    e.classname = k;
    for (const auto& [a, b] : keys) {
        if (a == "targetname") { e.targetname = b; }
        if (a == "origin") { e.origin = b; }
    }
    keys.emplace_back("classname", k);
    e.keys = std::move(keys);
    return e;
}

// Die Skripte der Starter: jedes benutzt eine Marke, an der man die Laeufe zaehlt.
Ablauf lauf(const MapData& m, const std::string& start) {
    static std::map<std::string, std::shared_ptr<Script>> skripte;
    for (const char* n : {"m1", "m2", "m3", "rs"}) {
        skripte[std::string("f/") + n] = std::make_shared<Script>(lies("use ( \"marke_" + std::string(n) + "\" );\n"));
    }
    AblaufWelt w;
    w.karte = &m;
    w.skript = [](const std::string& pfad) -> const Script* {
        const auto it = skripte.find(pfad);
        return it == skripte.end() ? nullptr : it->second.get();
    };
    return simuliereAblauf(lies(start), "", w);
}

std::vector<double> zeiten(const Ablauf& a, const std::string& name) {
    std::vector<double> out;
    for (const Ablauf::Benutzung& b : a.benutzt) {
        if (b.name == name) { out.push_back(b.ms); }
    }
    return out;
}

std::string liste(const std::vector<double>& v) {
    std::string t;
    for (const double x : v) { t += " " + std::to_string(static_cast<long>(x)); }
    return t.empty() ? " -" : t;
}

void pruefeZeiten(const Ablauf& a, const std::string& name, const std::vector<double>& soll, const std::string& was) {
    const std::vector<double> ist = zeiten(a, name);
    bool ok = ist.size() == soll.size();
    for (std::size_t i = 0; ok && i < ist.size(); ++i) { ok = std::fabs(ist[i] - soll[i]) < 0.5; }
    pruefe(ok, (was + ": " + name + " bei" + liste(ist) + " (soll" + liste(soll) + ")").c_str());
}

}  // namespace f4b

void zielKette() {
    using namespace f4b;
    std::printf("F4b: target-Kette\n");
    // B4b-8: trigger_multiple "delay" "0.5" -> 0 s, target_relay "delay" "1.5" -> 1 s.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}),
                      ent("trigger_multiple", {{"targetname", "trig"}, {"delay", "0.5"}, {"target", "nach_trig"}}),
                      ent("target_relay", {{"targetname", "rel"}, {"delay", "1.5"}, {"target", "nach_rel"}})};
        const Ablauf a = lauf(m, "use ( \"trig\" );\nuse ( \"rel\" );\nwait ( 3000.000 );\n");
        pruefeZeiten(a, "nach_trig", {zeiten(a, "trig").at(0)}, "B4b-8 trigger_multiple delay 0.5 ist F_INT 0");
        pruefeZeiten(a, "nach_rel", {zeiten(a, "rel").at(0) + 1000.0}, "B4b-8 target_relay delay 1.5 ist F_INT 1 s");
    }
    // B4b-9 a/b: target_relay delay 1, wait -1: ein delay-Relais sperrt nie, ein zweites use verschiebt.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}),
                      ent("target_relay", {{"targetname", "rel"}, {"delay", "1"}, {"wait", "-1"}, {"target", "ziel"}})};
        const Ablauf a = lauf(m, "use ( \"rel\" );\nwait ( 5000.000 );\nuse ( \"rel\" );\nwait ( 2000.000 );\n");
        const std::vector<double> ua = zeiten(a, "rel");
        pruefeZeiten(a, "ziel", {ua.at(0) + 1000.0, ua.at(1) + 1000.0}, "B4b-9a Relais delay 1 wait -1, uses 0 und 5000");
        const Ablauf b = lauf(m, "use ( \"rel\" );\nwait ( 500.000 );\nuse ( \"rel\" );\nwait ( 2000.000 );\n");
        pruefeZeiten(b, "ziel", {zeiten(b, "rel").at(1) + 1000.0}, "B4b-9b dasselbe, uses 0 und 500");
    }
    // B4b-9 c: RANDOM (4) benutzt EIN Ziel (G_PickTarget).
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_relay", {{"targetname", "rel"}, {"spawnflags", "4"}, {"target", "welle"}})};
        for (const char* n : {"w1", "w2", "w3"}) {
            m.entities.push_back(ent("NPC_spawner", {{"targetname", "welle"}, {"NPC_targetname", n}, {"NPC_type", "stormtrooper"}}));
        }
        const Ablauf a = lauf(m, "use ( \"rel\" );\nwait ( 1000.000 );\n");
        pruefe(a.erscheint.size() == 1U, ("B4b-9c RANDOM: " + std::to_string(a.erscheint.size()) + " von 3 Spawnern (soll 1)").c_str());
    }
    // B4b-9 d: das usescript laeuft erst in target_relay_use_go, nach dem delay.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}),
                      ent("target_relay", {{"targetname", "rel"}, {"delay", "2"}, {"usescript", "f/rs"}, {"target", "ziel"}})};
        const Ablauf a = lauf(m, "use ( \"rel\" );\nwait ( 3000.000 );\n");
        const std::vector<double> t = zeiten(a, "marke_rs");
        pruefe(t.size() == 1U && t[0] >= 2000.0 && t[0] <= 2050.0,
               ("B4b-9d usescript nach dem delay: marke_rs bei" + liste(t) + " (soll 2000..2050)").c_str());
    }
    // B4b-9 e: spawnflags 1, vom Spieler benutzt ("activator->client"): nichts.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_relay", {{"targetname", "rel"}, {"spawnflags", "1"}, {"target", "ziel"}})};
        const Ablauf a = lauf(m, "affect ( \"player\", FLUSH )\n{\n\tuse ( \"rel\" );\n}\nwait ( 500.000 );\n");
        pruefeZeiten(a, "ziel", {}, "B4b-9e Relais 1 vom Spieler");
    }
    // B4b-10: target_delay wait 3, uses 0 und 1000 -> einmal bei 4000.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_delay", {{"targetname", "verz"}, {"wait", "3"}, {"target", "ziel"}})};
        const Ablauf a = lauf(m, "use ( \"verz\" );\nwait ( 1000.000 );\nuse ( \"verz\" );\nwait ( 5000.000 );\n");
        pruefeZeiten(a, "ziel", {zeiten(a, "verz").at(1) + 3000.0}, "B4b-10 target_delay zweimal benutzt");
    }
    // B4b-11: target_counter count 3, bounceCount -1: feuert beim 3. und 6. use.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}),
                      ent("target_counter", {{"targetname", "zahl"}, {"count", "3"}, {"bounceCount", "-1"}, {"target", "ziel"}})};
        std::string s;
        for (int i = 0; i < 6; ++i) { s += "use ( \"zahl\" );\nwait ( 100.000 );\n"; }
        const Ablauf a = lauf(m, s);
        const std::vector<double> u = zeiten(a, "zahl");
        pruefeZeiten(a, "ziel", {u.at(2), u.at(5)}, "B4b-11 target_counter bounceCount -1");
    }
    // B4b-12: target_scriptrunner - count und wait erst im Lauf nach dem delay.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}),
                      ent("target_scriptrunner", {{"targetname", "sa"}, {"count", "-1"}, {"delay", "2"}, {"usescript", "f/m1"}}),
                      ent("target_scriptrunner",
                          {{"targetname", "sb"}, {"count", "-1"}, {"delay", "2"}, {"wait", "5"}, {"usescript", "f/m2"}})};
        const Ablauf a = lauf(m, "use ( \"sa\" );\nuse ( \"sb\" );\nwait ( 1000.000 );\nuse ( \"sa\" );\nwait ( 5000.000 );\n"
                                 "use ( \"sb\" );\nwait ( 4000.000 );\n");
        const std::vector<double> ta = zeiten(a, "marke_m1");
        const std::vector<double> tb = zeiten(a, "marke_m2");
        pruefe(ta.size() == 1U && ta[0] >= 2000.0 && ta[0] <= 2050.0,
               ("B4b-12a delay 2, uses 0 und 1000: ein Lauf bei 2000 (marke_m1 bei" + liste(ta) + ")").c_str());
        pruefe(tb.size() == 1U && tb[0] >= 2000.0 && tb[0] <= 2050.0,
               ("B4b-12b delay 2 wait 5, uses 0 und 6000: ein Lauf, gesperrt bis 7000 (marke_m2 bei" + liste(tb) + ")").c_str());
    }
    // B4b-13: SVF_INACTIVE blockt jedes use - target_deactivate auf einen NPC_spawner, SET_INACTIVE auf ein target_delay.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_deactivate", {{"targetname", "aus"}, {"target", "welle2"}}),
                      ent("NPC_spawner", {{"targetname", "welle2"}, {"NPC_targetname", "w9"}, {"NPC_type", "stormtrooper"},
                                          {"spawnscript", "f/m3"}}),
                      ent("target_delay", {{"targetname", "verz"}, {"script_targetname", "verz"}, {"wait", "1"}, {"target", "ziel"}})};
        const Ablauf a = lauf(m, "use ( \"aus\" );\nuse ( \"welle2\" );\naffect ( \"verz\", FLUSH )\n{\n"
                                 "\tset ( \"SET_INACTIVE\", \"true\" );\n}\nwait ( 100.000 );\nuse ( \"verz\" );\nwait ( 2000.000 );\n");
        pruefe(a.erscheint.empty() && zeiten(a, "marke_m3").empty(),
               ("B4b-13 target_deactivate -> NPC_spawner: " + std::to_string(a.erscheint.size()) + " Spawns (soll 0)").c_str());
        pruefeZeiten(a, "ziel", {}, "B4b-13 SET_INACTIVE -> target_delay");
    }
    // B4b-14: target_random - mit einem Ziel immer dieses, mit zweien genau eins.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_random", {{"targetname", "zz"}, {"target", "eins"}}),
                      ent("target_scriptrunner", {{"targetname", "eins"}, {"usescript", "f/m1"}}),
                      ent("target_random", {{"targetname", "zw"}, {"target", "zwei"}}),
                      ent("target_scriptrunner", {{"targetname", "zwei"}, {"usescript", "f/m2"}}),
                      ent("target_scriptrunner", {{"targetname", "zwei"}, {"usescript", "f/m3"}})};
        const Ablauf a = lauf(m, "use ( \"zz\" );\nuse ( \"zw\" );\nwait ( 500.000 );\n");
        const std::size_t eins = zeiten(a, "marke_m1").size();
        const std::size_t zwei = zeiten(a, "marke_m2").size() + zeiten(a, "marke_m3").size();
        pruefe(eins == 1U, ("B4b-14 target_random mit einem Ziel: " + std::to_string(eins) + " Lauf (soll 1)").c_str());
        pruefe(zwei == 1U, ("B4b-14 target_random mit zwei Zielen: " + std::to_string(zwei) + " Laeufe (soll 1)").c_str());
    }
}


// F6b: Tueren im Nachbau (UnLockDoors, G_FindTeams), target_delay "random", target_change_parm, Movie Duels func_rotating
// mit health.
void f6bKette() {
    using namespace f4b;
    std::printf("F6b: Nachbau\n");
    // (6) LOCKED: das erste use entsperrt nur (kein usescript), ohne TOGGLE ist der Name danach weg; mit TOGGLE (24)
    // laeuft das usescript beim zweiten use.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("func_door", {{"targetname", "ld"}, {"spawnflags", "16"}, {"usescript", "f/m3"}}),
                      ent("func_door", {{"targetname", "lt"}, {"spawnflags", "24"}, {"usescript", "f/rs"}})};
        const Ablauf a = lauf(m, "use ( \"ld\" );\nuse ( \"lt\" );\nwait ( 500.000 );\nuse ( \"ld\" );\nuse ( \"lt\" );\nwait ( 500.000 );\n");
        pruefe(zeiten(a, "marke_m3").empty(), ("(6) LOCKED ohne TOGGLE: usescript nie (marke_m3 bei" + liste(zeiten(a, "marke_m3")) + ")").c_str());
        pruefe(zeiten(a, "marke_rs").size() == 1U,
               ("(6) LOCKED+TOGGLE: usescript beim zweiten use (marke_rs bei" + liste(zeiten(a, "marke_rs")) + ")").c_str());
    }
    // (8) Team: der Name gehoert dem Meister - sein usescript laeuft, das des Slaves nie.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("func_door", {{"team", "tt"}, {"script_targetname", "meister"}, {"usescript", "f/m1"}}),
                      ent("func_door", {{"team", "tt"}, {"targetname", "paar"}, {"usescript", "f/m2"}})};
        const Ablauf a = lauf(m, "use ( \"paar\" );\nwait ( 500.000 );\n");
        pruefe(zeiten(a, "marke_m1").size() == 1U && zeiten(a, "marke_m2").empty(),
               ("(8) Team: usescript des Meisters (m1 bei" + liste(zeiten(a, "marke_m1")) + ", m2 bei" + liste(zeiten(a, "marke_m2")) + ")")
                   .c_str());
    }
    // (9) target_delay wait 2 random 1: Q_flrand(-1, 1) ab holdrand 0x89abcdef = (14289 * 2 / 32768) - 1 = -0.12787,
    // nextthink = (2 - 0.12787) * 1000 = 1872 -> im Bild 1900.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_delay", {{"targetname", "verz"}, {"wait", "2"}, {"random", "1"}, {"target", "ziel"}})};
        const Ablauf a = lauf(m, "use ( \"verz\" );\nwait ( 3000.000 );\n");
        const double u = zeiten(a, "verz").at(0);
        pruefeZeiten(a, "ziel", {std::ceil((u + 1872.0) / 50.0) * 50.0}, "(9) target_delay random 1");
    }
    // (10) target_change_parm: parm1 kommt an den, der benutzt - affect ( $get( STRING, "SET_PARM1" )$ ) trifft dann
    // die Entity aus parm1.
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("target_change_parm", {{"targetname", "cp"}, {"parm1", "geaendert"}}),
                      ent("func_static", {{"script_targetname", "geaendert"}, {"origin", "0 0 0"}})};
        const Ablauf a = lauf(m, "use ( \"cp\" );\nwait ( 100.000 );\naffect ( $get( STRING, \"SET_PARM1\" )$, FLUSH )\n{\n"
                                 "\tuse ( \"marke_parm\" );\n}\nwait ( 200.000 );\n");
        pruefe(zeiten(a, "marke_parm").size() == 1U, ("(10) target_change_parm: marke_parm bei" + liste(zeiten(a, "marke_parm"))).c_str());
    }
    // (11) Movie Duels: func_rotating mit health ist ein func_breakable - use bricht es und feuert target.
    regelwerkAnwendenSpiel(kRegelwerkMovieDuels, -1);
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("func_rotating", {{"targetname", "r"}, {"health", "5"}, {"target", "ziel"}, {"model", "*1"}})};
        const Ablauf a = lauf(m, "use ( \"r\" );\nwait ( 500.000 );\n");
        pruefeZeiten(a, "ziel", {zeiten(a, "r").at(0)}, "(11) MD func_rotating health: funcBBrushUse feuert target");
    }
    regelwerkAnwendenSpiel(kRegelwerkOpenJK, -1);
}

// rc610 R2b: ICARUS - (3) ValidEntity ohne Namen, (4) $get$ in jedem Befehl, der Get/GetFloat nimmt.
void r2bIcarus() {
    using namespace f4b;
    std::printf("R2b: ICARUS\n");
    // (3) Ein namenloser Teammeister mit usescript: ValidEntity gibt ihm ICARUS (behaviorSet), G_FindTeams den Namen
    // des Slaves - use "paar" laeuft sein usescript (Q3_Interface.cpp:7572-7592 OpenJK, :8105-8123 MD).
    {
        MapData m;
        m.entities = {ent("worldspawn", {}), ent("func_door", {{"team", "tt"}, {"usescript", "f/m1"}}),
                      ent("func_door", {{"team", "tt"}, {"targetname", "paar"}})};
        const Ablauf a = lauf(m, "use ( \"paar\" );\nwait ( 500.000 );\n");
        pruefe(zeiten(a, "marke_m1").size() == 1U, ("(3) usescript ohne Namen: marke_m1 bei" + liste(zeiten(a, "marke_m1"))).c_str());
    }
    // (4) $get$ in use, signal/waitsignal, wait (GetFloat), kill (CTaskManager::Use/Signal/WaitSignal/Wait/Kill,
    // TaskManager.cpp:1078-1530 OpenJK - jedes Argument ueber Get mit ID_GET).
    {
        MapData m;
        m.entities = {ent("worldspawn", {})};
        const Ablauf a = lauf(m, "set ( \"SET_PARM1\", \"marke_get\" );\nuse ( $get( STRING, \"SET_PARM1\" )$ );\n"
                                 "set ( \"SET_PARM2\", \"sig\" );\nsignal ( $get( STRING, \"SET_PARM2\" )$ );\n"
                                 "waitsignal ( \"sig\" );\nuse ( \"marke_sig\" );\nwait ( 100.000 );\n");
        // wait fuer sich (ohne waitsignal davor): mit $get( FLOAT )$ wie mit der Zahl
        const std::string vorn = "declare ( FLOAT, \"dauer\" );\nset ( \"dauer\", \"500\" );\n";
        const Ablauf w = lauf(m, vorn + "wait ( $get( FLOAT, \"dauer\" )$ );\nuse ( \"marke_wait\" );\nwait ( 100.000 );\n");
        const Ablauf b = lauf(m, vorn + "wait ( 500.000 );\nuse ( \"marke_wait\" );\nwait ( 100.000 );\n");   // dasselbe mit der Zahl
        pruefeZeiten(a, "marke_get", {0.0}, "(4) use ( $get( STRING, \"SET_PARM1\" )$ )");
        pruefe(zeiten(a, "marke_sig").size() == 1U, ("(4) signal ( $get$ ): waitsignal kommt durch, marke_sig bei" + liste(zeiten(a, "marke_sig"))).c_str());
        pruefeZeiten(w, "marke_wait", zeiten(b, "marke_wait"), "(4) wait ( $get( FLOAT, \"dauer\" )$ ) wie wait ( 500.000 )");
        pruefe(zeiten(b, "marke_wait").size() == 1U, "(4) Gegenprobe wait ( 500.000 ): marke_wait einmal");
    }
}

// KAMPF12 (e0-Fix): Zaehler in ICARUS-Variablen. CQuake3GameInterface::SetVar, VTYPE_FLOAT (Q3_Interface.cpp:7025-7062 OpenJK,
// :7542-7580 MD, codeJK2 :6477-6515): beginnt der Wert mit '+' oder '-' und folgt etwas, zaehlt Q3_CheckStringCounterIncrement
// (:650-673 OpenJK, :870-895 MD, codeJK2 :622-645) um atof(Rest) hoch bzw. herunter; ist das 0, gilt atof(Wert). STRING und VECTOR
// nehmen den Text. DeclareVariable (:11120-11154): ein zweites declare aendert nichts, FLOAT beginnt bei 0.0f, STRING bei "NULL".
// $get( FLOAT )$ liefert den Wert mit "%f" (TaskManager.cpp:581-596). Die Probe liest ihn ueber use ( $get$ ) (Marke = Wert).
void zaehlerVariablen() {
    using namespace f4b;
    std::printf("KAMPF12: Zaehler in Variablen\n");
    MapData m;
    m.entities = {ent("worldspawn", {})};
    const std::string zeig = "use ( $get( FLOAT, \"n\" )$ );\n";
    const auto wert = [&](const std::string& vorn, const std::string& marke, const std::string& was) {
        const Ablauf a = lauf(m, "declare ( FLOAT, \"n\" );\n" + vorn + zeig + "wait ( 100.000 );\n");
        std::string ist;
        for (const Ablauf::Benutzung& b : a.benutzt) { ist += " " + b.name; }
        pruefe(zeiten(a, marke).size() == 1U, (was + ": use ( $get( FLOAT, \"n\" )$ ) =" + (ist.empty() ? " -" : ist) + " (soll " + marke + ")").c_str());
    };
    // (1) wie t2_wedge/beacon1: zweimal "+1" -> 2, und das if am Wert
    wert("set ( \"n\", \"+1\" );\nset ( \"n\", \"+1\" );\n", "2.000000", "(1) zweimal \"+1\" zaehlt auf 2");
    {
        const Ablauf a = lauf(m, "declare ( FLOAT, \"n\" );\nset ( \"n\", \"0\" );\nset ( \"n\", \"+1\" );\n"
                                 "if ( $get( FLOAT, \"n\" )$, $=$, 1.000 )\n{\n\tuse ( \"marke_eins\" );\n}\n"
                                 "set ( \"n\", \"+1\" );\n"
                                 "if ( $get( FLOAT, \"n\" )$, $=$, 2.000 )\n{\n\tuse ( \"marke_zwei\" );\n}\nwait ( 100.000 );\n");
        pruefeZeiten(a, "marke_eins", {0.0}, "(1) if nach dem ersten \"+1\" (Wert 1)");
        pruefeZeiten(a, "marke_zwei", {0.0}, "(1) if nach dem zweiten \"+1\" (Wert 2)");
    }
    // (2) "-": herunterzaehlen, auch mit Nachkommastellen
    wert("set ( \"n\", \"5\" );\nset ( \"n\", \"-1\" );\n", "4.000000", "(2) \"5\", dann \"-1\" zaehlt auf 4");
    wert("set ( \"n\", \"5\" );\nset ( \"n\", \"-1\" );\nset ( \"n\", \"-0.5\" );\n", "3.500000", "(2) danach \"-0.5\" auf 3,5");
    wert("set ( \"n\", \"+2.25\" );\nset ( \"n\", \"+2.25\" );\n", "4.500000", "(2) zweimal \"+2.25\" auf 4,5");
    // (3) was sonst atof nimmt: "+"/"-" allein, "+0" (Zuwachs 0), Text, Zahl mit Rest
    wert("set ( \"n\", \"7\" );\nset ( \"n\", \"+\" );\n", "0.000000", "(3) \"+\" allein: atof(\"+\") = 0");
    wert("set ( \"n\", \"7\" );\nset ( \"n\", \"-\" );\n", "0.000000", "(3) \"-\" allein: atof(\"-\") = 0");
    wert("set ( \"n\", \"7\" );\nset ( \"n\", \"+0\" );\n", "0.000000", "(3) \"+0\": Zuwachs 0, also atof(\"+0\") = 0");
    wert("set ( \"n\", \"abc\" );\n", "0.000000", "(3) \"abc\": atof = 0");
    wert("set ( \"n\", \"3x\" );\n", "3.000000", "(3) \"3x\": atof = 3");
    wert("", "0.000000", "(3) nur declare: 0.0f");
    // (4) DeclareVariable: ein zweites declare setzt den Zaehler nicht zurueck
    wert("set ( \"n\", \"+1\" );\ndeclare ( FLOAT, \"n\" );\nset ( \"n\", \"+1\" );\n", "2.000000",
         "(4) declare, \"+1\", declare, \"+1\": 2");
    // (5) STRING nimmt den Text ("+1" bleibt "+1"), beginnt bei "NULL"
    {
        const Ablauf a = lauf(m, "declare ( STRING, \"s\" );\n"
                                 "if ( $get( STRING, \"s\" )$, $=$, \"NULL\" )\n{\n\tuse ( \"marke_null\" );\n}\n"
                                 "set ( \"s\", \"+1\" );\nset ( \"s\", \"+1\" );\nuse ( $get( STRING, \"s\" )$ );\nwait ( 100.000 );\n");
        pruefeZeiten(a, "marke_null", {0.0}, "(5) STRING beginnt bei \"NULL\"");
        pruefeZeiten(a, "+1", {0.0}, "(5) STRING: \"+1\" bleibt Text");
    }
    // (6) ohne declare: set legt nichts ab, get liefert nichts (wie vorher)
    {
        const Ablauf a = lauf(m, "set ( \"u\", \"+1\" );\nif ( $get( FLOAT, \"u\" )$, $=$, 1.000 )\n{\n\tuse ( \"marke_u\" );\n}\nwait ( 100.000 );\n");
        pruefeZeiten(a, "marke_u", {}, "(6) ohne declare kein Wert");
    }
}

// mb7 (Fund 1): NPC_Begin spawnt nicht in einen anderen Koerper. SpotWouldTelefrag( ent, TEAM_FREE ) ueber den Kasten der
// neuen Figur (NPC_spawn.cpp:1727-1752 MD / 999-1020 OpenJK, g_client.cpp:284-316 MD / 120-152 OpenJK): trifft er einen
// lebenden Client mit CONTENTS_BODY, versucht NPC_Begin es ent->wait spaeter wieder (Spawner "wait", Vorgabe 500 ms, sonst
// wait * 1000, NPC_spawn.cpp:3062-3069 MD); wait < 0 gibt die Figur frei und benutzt target3. SFB_NOTSOLID prueft nicht.
// Im Spiel (Movie Duels, mb7raum, 28 Einheiten Abstand) erschien die Figur erst, als die andere per SET_ORIGIN wegging.
void spawnBlockiert() {
    using namespace f4b;
    std::printf("mb7: blockierter Spawn\n");
    const auto karte = [](const std::string& waitC, const std::string& flagsC, const std::string& typC = "kyle") {
        MapData m;
        std::vector<std::pair<std::string, std::string>> c = {{"NPC_type", typC}, {"NPC_targetname", "c"}, {"origin", "528 0 24"},
                                                              {"target3", "marke_weg"}};
        if (!waitC.empty()) { c.emplace_back("wait", waitC); }
        if (!flagsC.empty()) { c.emplace_back("spawnflags", flagsC); }
        m.entities = {ent("worldspawn", {}), ent("info_player_start", {{"origin", "0 0 24"}}),
                      ent("NPC_spawner", {{"NPC_type", "kyle"}, {"NPC_targetname", "b"}, {"spawnscript", "k/b"}, {"origin", "500 0 24"}}),
                      ent("NPC_spawner", c), ent("target_scriptrunner", {{"targetname", "marke_weg"}, {"usescript", "k/weg"}})};
        return m;
    };
    const auto lauf2 = [](const MapData& m) {
        static std::map<std::string, std::shared_ptr<Script>> sk;
        sk["k/b"] = std::make_shared<Script>(lies("wait ( 2000.000 );\nset ( \"SET_ORIGIN\", \"500 200 24\" );\nwait ( 5000.000 );\n"));
        sk["k/weg"] = std::make_shared<Script>(lies("wait ( 1.000 );\n"));
        AblaufWelt w;
        w.karte = &m;
        w.skript = [](const std::string& p) -> const Script* {
            const auto it = sk.find(p);
            return it == sk.end() ? nullptr : it->second.get();
        };
        w.spielstufe = 1;
        return simuliereKartenstart(w);
    };
    const auto erst = [](const Ablauf& a, const std::string& n) {
        const auto it = a.erscheint.find(n);
        return it == a.erscheint.end() ? -1.0 : it->second;
    };
    const MapData m1 = karte("", "");
    const Ablauf a1 = lauf2(m1);
    std::printf("  b ab %.0f, c ab %.0f ms\n", erst(a1, "b"), erst(a1, "c"));
    // b: NPC_Begin und spawnscript im Bild 550, SET_ORIGIN nach dem wait (nach 2550); c: 550 blockiert, je 500 ms wieder - 3050 frei
    pruefe(erst(a1, "b") == 550.0 && erst(a1, "c") == 3050.0,
           "Spawn 28 Einheiten neben b: c erst, wenn b weg ist (550 + 5 x 500 ms)");
    const MapData m2 = karte("0.3", "");
    const Ablauf a2 = lauf2(m2);
    pruefe(erst(a2, "c") == 2650.0, "Spawner wait 0.3: Wiederholung alle 300 ms (2650)");
    const MapData m3 = karte("", "64");
    const Ablauf a3 = lauf2(m3);
    pruefe(erst(a3, "c") == 550.0, "SFB_NOTSOLID: keine Pruefung, c bei 550");
    const MapData m4 = karte("-1", "");
    const Ablauf a4 = lauf2(m4);
    bool weg = false;
    for (std::size_t i = 0; i < a4.skripte.size(); ++i) { weg = weg || (a4.skripte[i] == "k/weg" && a4.skriptBeginn[i] >= 550.0); }
    pruefe(erst(a4, "c") < 0.0 && weg, "wait -1: c spawnt nie, target3 wird benutzt");
    // pfix N8: NPC_type nullDriver prueft nicht (OpenJK code/game/NPC_spawn.cpp:996-999, MD9 :1723-1727, Q_stricmp)
    const MapData m5 = karte("", "", "NullDriver");
    const Ablauf a5 = lauf2(m5);
    std::printf("  nullDriver: c ab %.0f ms\n", erst(a5, "c"));
    pruefe(erst(a5, "c") == 550.0, "NPC_type nullDriver: keine Telefrag-Pruefung, c bei 550");
    // Die Zwischensequenz (Startskript beginnt im Spiel bei 550): b und c vom Laden, c blockiert - affect auf c entfaellt,
    // c kommt bei der ersten Wiederholung nach dem SET_ORIGIN von b (Skriptzeit 2000 -> 550 + 5 x 500 - 550 = 2500).
    {
        static std::map<std::string, std::shared_ptr<Script>> sk;
        sk["k/weg"] = std::make_shared<Script>(lies("wait ( 1.000 );\n"));
        AblaufWelt w;
        w.karte = &m1;
        w.skript = [](const std::string& p) -> const Script* {
            const auto it = sk.find(p);
            return it == sk.end() ? nullptr : it->second.get();
        };
        w.startImSpielMs = 550.0;
        const Script s = lies("affect ( \"b\", FLUSH )\n{\n\twait ( 2000.000 );\n\tset ( \"SET_ORIGIN\", \"500 200 24\" );\n}\n"
                              "affect ( \"c\", FLUSH )\n{\n\tset ( \"SET_ANIM_BOTH\", \"BOTH_SIT1\" );\n}\nwait ( 6000.000 );\n");
        const Ablauf a = simuliereAblauf(s, "", w);
        std::printf("  Zwischensequenz: c ab %.0f ms\n", erst(a, "c"));
        bool ohneAffect = false;
        for (const std::string& h : a.hinweise) { ohneAffect = ohneAffect || h.find("affect \"c\"") != std::string::npos; }
        pruefe(erst(a, "c") == 2500.0 && ohneAffect,
               "Zwischensequenz: c beim Laden blockiert - kein affect, erscheint bei der ersten Wiederholung nach b (2500)");
    }
}

int main(int argc, char** argv) {
    if (argc >= 3) {
        return werkzeug(argc, argv);
    }
    feste();
    kartenstart();   // rc603
    kartenstartSpawner();   // rc603 (Durchsicht)
    kartenstartFreigegeben();   // rc603 (Durchsicht)
    entfernterSpawner();   // rc604
    fallenZiele();         // rc605
    ausloeserParms();      // rc605 (fix605)
    missionGescheitert();  // rc605 (Ende)
    kartenwechsel();       // rc605 (Schlussrunde)
    wartenAufNamen();      // Zeitleiste 4
    zielKette();           // F4b
    f6bKette();            // F6b
    r2bIcarus();           // rc610 R2b
    spawnBlockiert();      // mb7
    zaehlerVariablen();    // KAMPF12 e0-Fix
    std::printf("%s\n", fehler == 0 ? "alle Proben bestanden" : "FEHLGESCHLAGEN");
    return fehler == 0 ? 0 : 1;
}
