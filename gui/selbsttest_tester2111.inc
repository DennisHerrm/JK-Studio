// selbsttest_tester2111.inc - TESTER2111 (21.11.2026): zwei Meldungen eines Testers vom 21.11. abends (Karten-Editor).
//
// Teil "sonnen": zwei (und drei) Himmelsshader in einer Karte, jeder Hof unter seinem eigenen Himmel. q3map2 -light legt die Sonnen
// ALLER benutzten Himmelsshader an (CreateSurfaceLights light.cpp:614-623, je Shader einmal) und gibt jedem Shader mit Sonne oder
// Himmelslicht eine eigene Nummer (assign_sky_index :604-611). Eine Sonne leuchtet nur, wenn der Strahl zu ihr eine Himmelsflaeche
// IHRES Shaders kreuzt (LightContributionToSample :1123-1125, TraceTriangle light_trace.cpp:1305-1309; ohne -onesky). Gemessen wird
// der Boden jedes Hofs im Echtzeit-Licht (Schattenkarten, mit DXR auch Schattenstrahlen) gegen das Schnell-Backen.
//
// Teil "gruppe": Entity List (Umschalt+L), Klick auf die Zeile einer Brush-Entity (func_breakable), dann eine Textur im
// Texturbrowser - alle Pinsel der Entity bekommen sie, Strg+Z nimmt alles in einem Schritt zurueck. Dazu die Werkzeuge der Textur
// (Verschieben, Drehen, Skalieren, Fit) mit derselben Auswahl.
//
// Teil "schalter" (Nachtrag): die Schalter, die NRC dauerhaft speichert (Texture Lock, Texture Vertex Lock, View > Show ...), ueber einen
// Neustart - Lauf 1 stellt sie um, Lauf 2 (BHED_T2111_NEUSTART=1, ke_tester2111neu) prueft sie.
//
// Teil "liste" (Befund TEMPO5): die offene Entity List baut ihre Zeilen im Stillstand nicht neu, nur bei Aenderung.
//
// Gruppe ke_tester2111 (BHED_KARTE_NUR=tester2111, tools/testrunde.py); Teile ueber BHED_T2111=sonnen,gruppe,liste,schalter (ohne: alle).

namespace tester2111 {

namespace ke = karteneditor;

bool teilGewaehlt(const char* name) {
    const char* t = std::getenv("BHED_T2111");
    if (t == nullptr || t[0] == '\0') { return true; }
    return ("," + std::string(t) + ",").find("," + std::string(name) + ",") != std::string::npos;
}

constexpr const char* kRot = "textures/t2111/himmel_rot";     // q3map_sun, rot, aus Osten
constexpr const char* kBlau = "textures/t2111/himmel_blau";   // q3map_sunExt, blau, aus Westen, 4 Proben
constexpr const char* kLeer = "textures/t2111/himmel_leer";   // Himmel ohne Sonne
constexpr const char* kKiste = "textures/t2111/kiste";        // die neue Textur der Gruppe
constexpr const char* kStein = "textures/yavin/temple_stone2";

std::string karte() { return karteTestPfad("t2111_himmel.map"); }
std::string gruppenKarte() { return karteTestPfad("t2111_gruppe.map"); }

// Shader und Bilder als zweites Archiv im Extra Resource Path von TESTER1811 (tester1811::quelleEinrichten liest den Ordner)
void quelleSchreiben() {
    std::vector<Pk3Datei> pk3;
    const std::string kopf = "\n{\n\tqer_editorimage textures/t2111/himmel_up\n\tsurfaceparm sky\n\tsurfaceparm noimpact\n\tsurfaceparm nolightmap\n"
                             "\tskyParms textures/t2111/himmel 512 -\n";
    std::string sh;
    sh += std::string(kRot) + kopf + "\tq3map_sun 1 0.25 0.2 150 0 55\n}\n";
    sh += std::string(kBlau) + kopf + "\tq3map_sunExt 0.2 0.4 1 150 180 55 2 4\n}\n";
    sh += std::string(kLeer) + kopf + "}\n";
    sh += std::string(kKiste) + "\n{\n\tqer_editorimage textures/t2111/kiste\n\t{\n\t\tmap $lightmap\n\t}\n\t{\n\t\tmap textures/t2111/kiste\n"
                                "\t\tblendFunc GL_DST_COLOR GL_ZERO\n\t}\n}\n";
    pk3.push_back({"shaders/t2111.shader", sh});
    pk3.push_back({"shaders/shaderlist.txt", "t2111\n"});
    const auto einfarbig = [](int r, int g, int b) {
        return editorportal::tga32(64, 64, [=](int, int) {
            return std::array<unsigned char, 4>{static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b), 255};
        });
    };
    for (const char* seite : {"_rt", "_lf", "_ft", "_bk", "_up", "_dn"}) {
        pk3.push_back({std::string("textures/t2111/himmel") + seite + ".tga", einfarbig(120, 130, 140)});
    }
    pk3.push_back({"textures/t2111/kiste.tga", einfarbig(200, 160, 90)});
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(tester1811::quelle()), ec);
    std::string err;
    if (!writePk3(tester1811::quelle() + "\\t2111.pk3", pk3, &err)) { meldeFehler("T2111: .pk3 nicht geschrieben: " + err); }
}

// --- Teil "sonnen" -----------------------------------------------------------------------------------------------------------------
// Drei Hoefe nebeneinander (je 1280 x 1280, 768 hoch: Steinboden, vier Waende und Decke aus Himmelspinseln ihres Shaders), dazwischen
// Leere: A unter dem roten Himmel, B unter dem blauen, C unter dem Himmel ohne Sonne.
struct Hof {
    const char* name;
    float x;
    const char* himmel;
};
const Hof kHoefe[] = {{"a_rot", 0.0F, kRot}, {"b_blau", 2560.0F, kBlau}, {"c_leer", 5120.0F, kLeer}};
constexpr float kHalb = 640.0F;
constexpr float kHoehe = 768.0F;

void hoefeSchreiben() {
    karte::Karte k;
    k.klassen = &ke::editor().spiel->klassen;
    auto welt = k.weltHolenOderAnlegen();
    karte::TexturProjektion proj;
    karte::texdefStandard(karte::TexdefArt::Quake, proj);
    const auto quader = [&](const karte::Vektor3f& mitte, const karte::Vektor3f& halb, const std::string& shader) {
        auto p = std::make_shared<karte::Pinsel>();
        p->quaderBauen(karte::Kasten(mitte, halb), shader.c_str(), proj, k.kontext);
        welt->kindEinfuegen(p);
    };
    for (const Hof& h : kHoefe) {
        const float x = h.x;
        quader(karte::Vektor3f(x, 0, -8), karte::Vektor3f(kHalb + 16, kHalb + 16, 8), kStein);
        quader(karte::Vektor3f(x, 0, kHoehe + 8), karte::Vektor3f(kHalb + 16, kHalb + 16, 8), h.himmel);
        quader(karte::Vektor3f(x - kHalb - 8, 0, kHoehe / 2), karte::Vektor3f(8, kHalb, kHoehe / 2), h.himmel);
        quader(karte::Vektor3f(x + kHalb + 8, 0, kHoehe / 2), karte::Vektor3f(8, kHalb, kHoehe / 2), h.himmel);
        quader(karte::Vektor3f(x, -kHalb - 8, kHoehe / 2), karte::Vektor3f(kHalb, 8, kHoehe / 2), h.himmel);
        quader(karte::Vektor3f(x, kHalb + 8, kHoehe / 2), karte::Vektor3f(kHalb, 8, kHoehe / 2), h.himmel);
    }
    auto start = k.neueEntitaet("info_player_start", false);
    start->setzen("origin", "-300 0 24");
    k.entitaetEinfuegen(start);
    // in jedem Hof ein Punkt-Entity: q3map2 fuellt jeden Raum, den kein Entity erreicht, als Leere (FloodEntities portals.cpp:529,
    // FillOutside) - ohne sie hatte die gebaute Karte nur Hof A (Rot-Lauf am 21.11.: 6 Flaechen, B und C schwarz)
    for (const Hof& h : kHoefe) {
        auto n = k.neueEntitaet("info_notnull", false);
        char z[64];
        std::snprintf(z, sizeof(z), "%g 0 64", static_cast<double>(h.x + 300.0F));
        n->setzen("origin", z);
        k.entitaetEinfuegen(n);
    }
    (void)karte::karteSpeichern(karte(), k, false);
}

struct Messung {
    std::vector<tester1811::Stelle> stellen;
    std::vector<std::array<double, 3>> echt;      // Schattenkarten
    std::vector<std::array<double, 3>> strahlen;  // Schattenstrahlen (DXR); leer: DXR geht hier nicht
    std::vector<std::array<double, 3>> gebaut;
    bool dxr = false;
};

// Je Stelle erst das Echtzeit-Licht mit Schattenkarten, dann (wenn das Geraet es kann) mit Schattenstrahlen, dann nach dem
// Schnell-Backen das Spielbild. Fotos t2111_<stelle>_echt / _dxr / _gebaut.
std::vector<Schritt> messen(const std::shared_ptr<Messung>& m) {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto vorher = std::make_shared<std::uint64_t>(0);
    add(tu("T2111 Sonnen: Karte mit drei Hoefen, Echtzeit-Licht", [m, vorher] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
        e.echtLicht.schattenStrahlen = false;
        e.karte.undo.alsGespeichertMarkieren();
        hoefeSchreiben();
        (void)ke::karteOeffnen(karte());
        *vorher = ke::spielbildStand().nummer;
        e.kamFenster.messBreite = 1920;
        e.kamFenster.messHoehe = 1080;
        e.kameraE.sichtfeld = 90.0F;
        e.kameraE.modus = karte::KameraModus::Textur;
        e.filterMaske = karte::EXCLUDE_LIGHTS | karte::EXCLUDE_POINT_ENT;
        e.echtLicht.an = true;
        e.kamera.ursprung = m->stellen.front().auge;
        e.kamera.winkel = tester1811::blick(m->stellen.front().auge, m->stellen.front().ziel);
        ke::spielbildZeitFest(0.0);
        m->echt.assign(m->stellen.size(), {-1.0, -1.0, -1.0});
        m->strahlen.assign(m->stellen.size(), {-1.0, -1.0, -1.0});
        m->gebaut.assign(m->stellen.size(), {-1.0, -1.0, -1.0});
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("T2111 Sonnen: Echtzeit-Licht gerechnet", [] {
        const ke::Editor& e = ke::editor();
        return e.echtLicht.gezeichnet > 0 && e.echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
    }, 20000));
    add(tester1811::bilder("T2111 Sonnenkarten", 40));
    const auto stellenMessen = [&](const std::string& art, std::vector<std::array<double, 3>> Messung::* ziel) {
        for (std::size_t i = 0; i < m->stellen.size(); ++i) {
            const std::string sn = m->stellen[i].name + " (" + art + ")";
            add(tu("T2111 " + sn + ": Kamera", [m, i] {
                ke::Editor& e = ke::editor();
                e.kamera.ursprung = m->stellen[i].auge;
                e.kamera.winkel = tester1811::blick(m->stellen[i].auge, m->stellen[i].ziel);
                ke::neuZeichnen();
            }));
            add(tester1811::bilder(sn, 12));
            add(stufe9c::langeWarten("T2111 " + sn + ": Schatten", [] {
                return ke::editor().echtLicht.wuerfelAusstehend == 0 && ke::kameraBilderFertig();
            }, 20000));
            add(tester1811::bilder(sn, 6));
            add(tu("T2111 " + sn + ": Bild", [m, i, art, ziel] {
                if (art == "dxr" && !m->dxr) { return; }
                // das Bild mit Schattenstrahlen muss auch so gerechnet sein (sonst zeigte es die Schattenkarten noch einmal)
                if (art == "dxr" && !ke::editor().echtLicht.strahlenAktiv) {
                    meldeFehler("T2111: Bild " + m->stellen[i].name + " mit Schattenstrahlen gewaehlt, gerechnet aber mit Schattenkarten");
                    return;
                }
                ((*m).*ziel)[i] = tester1811::mitte("t2111_" + m->stellen[i].name + "_" + art);
            }));
        }
    };
    stellenMessen("echt", &Messung::echt);
    // Schattenstrahlen (Build > Ray-traced shadows): nur, wenn das Geraet DXR 1.1 kann - sonst ohne diese Pruefungen
    add(tu("T2111 Sonnen: Schattenart Raytracing", [] {
        ke::editor().echtLicht.schattenStrahlen = true;
        ke::neuZeichnen();
    }));
    add({"T2111 Sonnen: Schattenstrahlen aktiv (oder das Geraet kann es nicht)", [m](int b) {
             if (ke::editor().echtLicht.strahlenAktiv) {
                 m->dxr = true;
                 return true;
             }
             if (b < 600) { return false; }
             diag::detail("Knopftest: T2111 - ohne Schattenstrahlen (" + ke::strahlenGrundText() + "), die Pruefungen mit DXR entfallen");
             return true;
         }});
    stellenMessen("dxr", &Messung::strahlen);
    add(tu("T2111 Sonnen: wieder Schattenkarten", [] {
        ke::editor().echtLicht.schattenStrahlen = false;
        ke::neuZeichnen();
    }));
    add(warteBis("T2111 Sonnen: Schattenkarten aktiv", [] { return !ke::editor().echtLicht.strahlenAktiv; }, 600));
    add(tu("T2111 Sonnen: Schnell-Backen mit Spielbild", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.pauseSekunden = 0.2;
        e.echtLicht.backen = true;
        e.echtLicht.spielbild = true;
        ke::neuZeichnen();
    }));
    add(stufe9c::langeWarten("T2111 Sonnen: gebacken", [] {
        const ke::Editor& e = ke::editor();
        if (e.echtLicht.bauStand == 5) {
            meldeFehler("T2111: Schnell-Backen gescheitert");
            return true;
        }
        return e.echtLicht.gebackenZeigen;
    }, 400000));
    add(stufe9c::langeWarten("T2111 Sonnen: Spielbild da", [vorher] {
        return ke::editor().echtLicht.spielbildGezeigt && ke::spielbildStand().nummer != *vorher;
    }, 20000));
    add(warteBis("T2111 Sonnen: Texturen", [] { return ke::kameraBilderFertig(); }, 20000));
    add(pause(1.0));
    for (std::size_t i = 0; i < m->stellen.size(); ++i) {
        const std::string sn = m->stellen[i].name + " (gebaut)";
        add(tu("T2111 " + sn + ": Kamera", [m, i] {
            ke::Editor& e = ke::editor();
            e.kamera.ursprung = m->stellen[i].auge;
            e.kamera.winkel = tester1811::blick(m->stellen[i].auge, m->stellen[i].ziel);
            ke::neuZeichnen();
        }));
        add(tester1811::bilder(sn, 12));
        add(warteBis("T2111 " + sn + ": Texturen", [] { return ke::kameraBilderFertig(); }, 20000));
        add(tester1811::bilder(sn, 6));
        add(tu("T2111 " + sn + ": Bild", [m, i] {
            m->gebaut[i] = tester1811::mitte("t2111_" + m->stellen[i].name + "_gebaut");
            diag::detail("Knopftest: T2111 " + m->stellen[i].name + " - Schattenkarten " + stufe9d::farbText(m->echt[i]) +
                         (m->dxr ? ", Schattenstrahlen " + stufe9d::farbText(m->strahlen[i]) : std::string()) + ", gebaut " +
                         stufe9d::farbText(m->gebaut[i]) + ", Abweichung " + std::to_string(tester1811::abweichung(m->echt[i], m->gebaut[i])));
        }));
    }
    add(tu("T2111 Sonnen: Backen aus", [] {
        ke::Editor& e = ke::editor();
        e.echtLicht.backen = false;
        e.echtLicht.spielbild = false;
    }));
    return s;
}

std::vector<Schritt> sonnen() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<Messung>();
    // je Hof der Boden schraeg von oben, weit genug von den Waenden: jede Sonne (Hoehe 55 Grad) kommt dort durch die Decke
    for (const Hof& h : kHoefe) { m->stellen.push_back({h.name, karte::Vektor3f(h.x - 350.0F, 0, 260), karte::Vektor3f(h.x + 80.0F, 0, 0)}); }
    for (Schritt& x : messen(m)) { s.push_back(std::move(x)); }
    const char* was[] = {"Hof unter dem roten Himmel (q3map_sun): nur die rote Sonne", "Hof unter dem blauen Himmel (q3map_sunExt, 4 Proben): nur die blaue Sonne",
                         "Hof unter dem Himmel ohne Sonne: keine Sonne"};
    for (std::size_t i = 0; i < m->stellen.size(); ++i) {
        const std::string name = m->stellen[i].name;
        add(pruefe("T2111 Sonnen: " + std::string(was[i]) + " - Schattenkarten wie in der gebauten Karte (light.cpp:1123-1125)", [m, i] {
            return m->gebaut[i][0] >= 0.0 && m->echt[i][0] >= 0.0 && tester1811::abweichung(m->echt[i], m->gebaut[i]) <= 4.0;
        }));
        add(pruefe("T2111 Sonnen: " + std::string(was[i]) + " - Schattenstrahlen (DXR) wie in der gebauten Karte", [m, i] {
            if (!m->dxr) { return true; }
            return m->gebaut[i][0] >= 0.0 && m->strahlen[i][0] >= 0.0 && tester1811::abweichung(m->strahlen[i], m->gebaut[i]) <= 4.0;
        }));
    }
    return s;
}

// --- Teil "gruppe" -----------------------------------------------------------------------------------------------------------------
// Ein Welt-Pinsel (Boden) und ein func_breakable aus drei Pinseln, alle mit Stein.
struct Gruppe {
    std::shared_ptr<karte::Entitaet> ent;
    std::vector<std::shared_ptr<karte::Pinsel>> pinsel;
    std::shared_ptr<karte::Pinsel> boden;
    std::vector<std::uint64_t> vorher;   // je Pinsel (erst die drei, dann der Boden) Shader und Texturkoordinaten
};

std::uint64_t abdruck(const karte::Pinsel& p) {
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const void* d, std::size_t n) {
        const auto* b = static_cast<const unsigned char*>(d);
        for (std::size_t i = 0; i < n; ++i) { h = (h ^ b[i]) * 1099511628211ULL; }
    };
    for (const auto& f : p.flaechen()) {
        dazu(f->shader().data(), f->shader().size());
        const karte::Wicklung& w = f->wicklung();
        for (std::size_t i = 0; i < w.numpoints; ++i) {
            const float st[2] = {static_cast<float>(w[i].texcoord[0]), static_cast<float>(w[i].texcoord[1])};
            dazu(st, sizeof(st));
        }
    }
    return h;
}
std::vector<std::uint64_t> abdruecke(const Gruppe& g) {
    std::vector<std::uint64_t> v;
    for (const auto& p : g.pinsel) { v.push_back(abdruck(*p)); }
    v.push_back(abdruck(*g.boden));
    return v;
}
// Wie viele der drei Pinsel sich gegen vorher geaendert haben; der Boden darf es nie
int geaendert(const Gruppe& g) {
    const std::vector<std::uint64_t> jetzt = abdruecke(g);
    if (jetzt.size() != g.vorher.size() || jetzt.back() != g.vorher.back()) { return -1; }
    int n = 0;
    for (std::size_t i = 0; i + 1 < jetzt.size(); ++i) { n += jetzt[i] != g.vorher[i] ? 1 : 0; }
    return n;
}

std::string zeigerText(const void* p) {
    char k[32];
    std::snprintf(k, sizeof(k), "%p", p);
    return k;
}

std::vector<Schritt> gruppe() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto g = std::make_shared<Gruppe>();
    add(tu("T2111 Gruppe: Karte mit einem func_breakable aus drei Pinseln und einem Welt-Pinsel", [g] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.karte.undo.alsGespeichertMarkieren();
        {
            karte::Karte k;
            k.klassen = &e.spiel->klassen;
            auto welt = k.weltHolenOderAnlegen();
            karte::TexturProjektion proj;
            karte::texdefStandard(karte::TexdefArt::Quake, proj);
            auto boden = std::make_shared<karte::Pinsel>();
            boden->quaderBauen(karte::Kasten(karte::Vektor3f(0, 0, -8), karte::Vektor3f(512, 512, 8)), kStein, proj, k.kontext);
            welt->kindEinfuegen(boden);
            auto fb = k.neueEntitaet("func_breakable", false);
            for (const float x : {-200.0F, 0.0F, 200.0F}) {
                auto p = std::make_shared<karte::Pinsel>();
                p->quaderBauen(karte::Kasten(karte::Vektor3f(x, 0, 64), karte::Vektor3f(48, 48, 64)), kStein, proj, k.kontext);
                fb->kindEinfuegen(p);
            }
            k.entitaetEinfuegen(fb);
            (void)karte::karteSpeichern(gruppenKarte(), k, false);
        }
        (void)ke::karteOeffnen(gruppenKarte());
        g->ent = nullptr;
        g->pinsel.clear();
        g->boden = nullptr;
        for (const auto& ent : e.karte.entitaeten()) {
            if (ent->klassenname() == "func_breakable" && !g->ent) {
                g->ent = ent;
                for (const auto& p : ent->kinder()) { g->pinsel.push_back(std::dynamic_pointer_cast<karte::Pinsel>(p)); }
            }
        }
        if (const auto w = e.karte.welt(); w && !w->kinder().empty()) { g->boden = std::dynamic_pointer_cast<karte::Pinsel>(w->kinder().front()); }
        if (!g->ent || g->pinsel.size() != 3 || !g->boden || std::find(g->pinsel.begin(), g->pinsel.end(), nullptr) != g->pinsel.end()) {
            meldeFehler("T2111 Gruppe: die Karte hat nicht den func_breakable mit drei Pinseln und den Boden");
            g->pinsel.clear();
        }
        e.karte.auswahl.leeren();
        e.ent.listeOffen = false;
        ke::texturVerzeichnisZeigen("t2111/");
        ke::neuZeichnen();
    }));
    add(warteBis("T2111 Gruppe: Bilder von t2111/ geladen", [] { return ke::kameraBilderFertig(); }, 2000));
    add(tasteKombi(ImGuiMod_Shift | ImGuiKey_L, "Umschalt+L"));
    add(pause(0.4));
    add(tu("T2111 Gruppe: Gruppendialog zu", [] { ke::editor().gruppenDialogOffen = false; }));
    add(pruefe("T2111 Gruppe: Umschalt+L - Entity List offen, die Zeile func_breakable da", [g] {
        return ke::editor().ent.listeOffen && g->ent && finde("##el" + zeigerText(g->ent.get()), "", 0, true) != nullptr;
    }));
    add(klickAn("T2111 Gruppe: Klick auf den Titel func_breakable", [g] {
        const Element* el = g->ent ? finde("##el" + zeigerText(g->ent.get()), "", 0, true) : nullptr;
        if (el == nullptr) {
            meldeFehler("T2111 Gruppe: Zeile func_breakable nicht gefunden");
            return ImVec2{0.0F, 0.0F};
        }
        ImRect r = el->rect;
        r.ClipWithFull(el->clip);
        return r.GetCenter();
    }));
    add(pause(0.2));
    add(pruefe("T2111 Gruppe: der Klick waehlt die Entity als Ganzes (entitylist.cpp:253-263, ihre Pinsel erscheinen gewaehlt)", [g] {
        const ke::Editor& e = ke::editor();
        return e.karte.auswahl.anzahl() == 1 && g->ent && e.karte.auswahl.gewaehlt(g->ent.get());
    }));
    // die Liste schliessen (sie kann mitten im Fenster ueber dem Texturbrowser liegen) - die Auswahl bleibt
    add(tu("T2111 Gruppe: Entity List zu, Stand vorher", [g] {
        ke::editor().ent.listeOffen = false;
        if (!g->pinsel.empty()) { g->vorher = abdruecke(*g); }
    }));
    add(pause(0.2));
    add(klickAn("T2111 Gruppe: M1 auf t2111/kiste im Texturbrowser", [] {
        ImVec2 p{0, 0};
        if (!ke::texturMitte(kKiste, p)) { meldeFehler("T2111 Gruppe: t2111/kiste nicht im Texturbrowser"); }
        return p;
    }));
    add(pause(0.2));
    add(pruefe("T2111 Gruppe: die Textur liegt auf allen Flaechen der drei Pinsel, der Welt-Pinsel bleibt (ein Schritt textureNameSetSelected)", [g] {
        const ke::Editor& e = ke::editor();
        if (g->pinsel.empty() || g->vorher.empty()) { return false; }
        bool alle = true;
        for (const auto& p : g->pinsel) {
            for (const auto& f : p->flaechen()) { alle = alle && f->shader() == kKiste; }
        }
        diag::detail("Knopftest: T2111 Gruppe - Textur: " + std::to_string(geaendert(*g)) + " von 3 Pinseln geaendert, Rueckgaengig \"" + e.karte.undo.undoName() + "\"");
        return alle && geaendert(*g) == 3 && e.karte.undo.undoName() == "textureNameSetSelected" && e.karte.auswahl.gewaehlt(g->ent.get());
    }));
    add(tasteKombi(ImGuiMod_Ctrl | ImGuiKey_Z, "Strg+Z"));
    add(pause(0.2));
    add(pruefe("T2111 Gruppe: Strg+Z - alle drei Pinsel in einem Schritt wie vorher", [g] { return !g->vorher.empty() && geaendert(*g) == 0; }));
    // dieselbe Auswahl mit den Werkzeugen der Textur (Tasten des Surface Inspectors, Fit)
    const char* werkzeuge[][2] = {{"TexShiftLeft", "Textur verschieben"}, {"TexRotateClock", "Textur drehen"}, {"TexScaleUp", "Textur skalieren"},
                                  {"FitTexture", "Fit"}};
    for (const auto& w : werkzeuge) {
        const std::string befehl = w[0];
        const std::string name = w[1];
        add(tu("T2111 Gruppe: " + name + " (" + befehl + ")", [befehl] {
            (void)ke::ausfuehren(befehl);
            ke::neuZeichnen();
        }));
        add(pause(0.2));
        add(pruefe("T2111 Gruppe: " + name + " wirkt auf alle drei Pinsel, nicht auf den Welt-Pinsel", [g, name] {
            diag::detail("Knopftest: T2111 Gruppe - " + name + ": " + std::to_string(geaendert(*g)) + " von 3 Pinseln geaendert, Rueckgaengig \"" +
                         ke::editor().karte.undo.undoName() + "\"");
            return !g->vorher.empty() && geaendert(*g) == 3;
        }));
        add(tasteKombi(ImGuiMod_Ctrl | ImGuiKey_Z, "Strg+Z"));
        add(pause(0.2));
        add(pruefe("T2111 Gruppe: Strg+Z nach " + name + " - wieder wie vorher", [g] { return !g->vorher.empty() && geaendert(*g) == 0; }));
    }
    add(tu("T2111 Gruppe: Entity List zu, nichts gewaehlt", [] {
        ke::Editor& e = ke::editor();
        e.ent.listeOffen = false;
        e.karte.auswahl.leeren();
        e.karte.undo.alsGespeichertMarkieren();
    }));
    return s;
}

// --- Teil "liste" (Befund TEMPO5 ueber main, 21.11.): die offene Entity List baute in jedem Bild alle Zeilen neu (auf der Karte des
// Testers mit 8900 Pinseln je Bild sortiert und vermessen). Jetzt nur bei Aenderung der Karte, der aufgeklappten Knoten, des
// Namensschluessels oder des Filters (tempo.entListeNeubauten, tempo.entListeZeilen); die Auswahl baut nichts neu. Die gemerkten Zeilen
// gleichen nach jedem Schritt frisch gebauten (ke::entitaetenListeProbe: Namen, Instanzen, Tiefe, Kinder, Filter).
std::string listenKarte() { return karteTestPfad("t2111_liste.map"); }

struct ListenStand {
    std::shared_ptr<karte::Entitaet> ent;   // der func_breakable
    std::size_t neubauten = 0;
    std::size_t zeilen = 0;
};

std::vector<Schritt> liste() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<ListenStand>();
    add(tu("T2111 Liste: Karte mit 400 Punkt-Entities und einem func_breakable, Entity List offen", [st] {
        karteDialogeZu();
        ke::Editor& e = ke::editor();
        e.echtLicht.an = false;
        e.karte.undo.alsGespeichertMarkieren();
        {
            karte::Karte k;
            k.klassen = &e.spiel->klassen;
            auto welt = k.weltHolenOderAnlegen();
            karte::TexturProjektion proj;
            karte::texdefStandard(karte::TexdefArt::Quake, proj);
            auto boden = std::make_shared<karte::Pinsel>();
            boden->quaderBauen(karte::Kasten(karte::Vektor3f(0, 0, -8), karte::Vektor3f(1024, 1024, 8)), kStein, proj, k.kontext);
            welt->kindEinfuegen(boden);
            auto fb = k.neueEntitaet("func_breakable", false);
            for (const float x : {-200.0F, 0.0F, 200.0F}) {
                auto p = std::make_shared<karte::Pinsel>();
                p->quaderBauen(karte::Kasten(karte::Vektor3f(x, 0, 64), karte::Vektor3f(48, 48, 64)), kStein, proj, k.kontext);
                fb->kindEinfuegen(p);
            }
            k.entitaetEinfuegen(fb);
            for (int i = 0; i < 400; ++i) {
                auto n = k.neueEntitaet("info_notnull", false);
                char z[64];
                std::snprintf(z, sizeof(z), "%d %d 32", (i % 20) * 96 - 960, (i / 20) * 96 - 960);
                n->setzen("origin", z);
                k.entitaetEinfuegen(n);
            }
            (void)karte::karteSpeichern(listenKarte(), k, false);
        }
        (void)ke::karteOeffnen(listenKarte());
        st->ent = nullptr;
        for (const auto& ent : e.karte.entitaeten()) {
            if (ent->klassenname() == "func_breakable") { st->ent = ent; }
        }
        if (!st->ent) { meldeFehler("T2111 Liste: kein func_breakable in der Karte"); }
        e.karte.auswahl.leeren();
        e.ent.zielnamen = false;
        e.ent.listeFilter.clear();
        e.ent.listeOffeneKnoten.insert("karte");
        e.ent.listeOffen = true;
        ke::neuZeichnen();
    }));
    add(tester1811::bilder("T2111 Liste offen", 10));
    add(tu("T2111 Liste: Zaehler merken", [st] {
        st->neubauten = ke::editor().tempo.entListeNeubauten;
        st->zeilen = ke::editor().tempo.entListeZeilen;
    }));
    add(tester1811::bilder("T2111 Liste im Stillstand", 30));
    add(pruefe("T2111 Liste: im Stillstand (30 Bilder) keine Zeile neu gebaut", [st] {
        const auto& t = ke::editor().tempo;
        diag::detail("Knopftest: T2111 Liste - Stillstand 30 Bilder: " + std::to_string(t.entListeNeubauten - st->neubauten) + " Neubauten, " +
                     std::to_string(t.entListeZeilen - st->zeilen) + " Zeilen gebaut (" + std::to_string((t.entListeZeilen - st->zeilen) / 30) + " je Bild)");
        return t.entListeNeubauten == st->neubauten;
    }));
    add(pruefe("T2111 Liste: die gemerkten Zeilen gleichen frisch gebauten", [] { return ke::entitaetenListeProbe(); }));
    // je Aenderung genau ein Neubau, danach gleichen die Zeilen wieder frisch gebauten; die Auswahl baut nichts neu
    const auto schritt = [&](const std::string& was, std::size_t soll, std::function<void(ListenStand&)> tun) {
        add(tu("T2111 Liste: " + was, [st, tun] {
            st->neubauten = ke::editor().tempo.entListeNeubauten;
            if (st->ent) { tun(*st); }
            ke::neuZeichnen();
        }));
        add(tester1811::bilder("T2111 Liste: " + was, 12));
        add(pruefe("T2111 Liste: " + was + " - " + std::to_string(soll) + " Neubau, die Zeilen gleichen frisch gebauten", [st, was, soll] {
            const std::size_t n = ke::editor().tempo.entListeNeubauten - st->neubauten;
            diag::detail("Knopftest: T2111 Liste - " + was + ": " + std::to_string(n) + " Neubauten (soll " + std::to_string(soll) + ")");
            return n == soll && ke::entitaetenListeProbe();
        }));
    };
    schritt("func_breakable aufgeklappt", 1, [](ListenStand& x) { ke::editor().ent.listeOffeneKnoten.insert(zeigerText(x.ent.get())); });
    schritt("func_breakable gewaehlt (nur die Auswahl)", 0, [](ListenStand& x) { ke::editor().karte.auswahl.waehlen(x.ent); });
    schritt("targetname gesetzt, Entity Names = Targetnames", 1, [](ListenStand& x) {
        x.ent->setzen("targetname", "kiste_t2111");
        ke::editor().ent.zielnamen = true;
    });
    schritt("Filter \"kiste\"", 1, [](ListenStand&) { ke::editor().ent.listeFilter = "kiste"; });
    add(pruefe("T2111 Liste: mit dem Filter steht die Zeile kiste_t2111 im Bild", [st] {
        return st->ent && finde("##el" + zeigerText(st->ent.get()), "", 0, true) != nullptr;
    }));
    add(tu("T2111 Liste: aufraeumen", [] {
        ke::Editor& e = ke::editor();
        e.ent.listeFilter.clear();
        e.ent.zielnamen = false;
        e.ent.listeOffen = false;
        e.karte.auswahl.leeren();
        e.karte.undo.alsGespeichertMarkieren();
    }));
    return s;
}

// --- Teil "schalter" (Nachtrag main 21.11.): "when i click on something like texture lock and vertex lock when i quit and come back it
// should be the same" - die Schalter, die NRC dauerhaft speichert (GlobalPreferenceSystem().registerPreference: brushmodule.cpp:179-180,
// xywindow.cpp, entity-Plugin), ueber einen Neustart. Lauf 1 (ke_tester2111): jeden Schalter umstellen; sofort danach steht er in
// den Einstellungen (settings.karte), nach dem Zwischensichern in der behaved.cfg auf der Platte. Lauf 2 (ke_tester2111neu,
// BHED_T2111_NEUSTART=1, mit den Einstellungen von Lauf 1): jeder Schalter steht so, wie Lauf 1 ihn liess.
struct Schalter {
    const char* befehl;       // Befehl des Editors (Menue, Knopf, Taste)
    const char* schluessel;   // Name der Einstellung in NRC (preferences.xml) und in settings.karte
};
const Schalter kSchalter[] = {
    {"TogTexLock", "TextureLock"},           {"TogTexVertexLock", "TextureVertexLock"}, {"ShowSize2d", "ShowSize2d"},
    {"ToggleCrosshairs", "ShowCrosshair"},   {"ShowCoordinates", "SI_ShowCoords"},      {"ShowWindowOutline", "SI_ShowOutlines"},
    {"ShowAxes", "SI_ShowAxis"},             {"ShowWorkzone2d", "ShowWorkzone2d"},      {"ShowAngles", "SI_ShowAngles"},
    {"ShowNames", "SI_ShowNames"},           {"ShowBboxes", "SI_ShowBboxes"},           {"ShowConnections", "SI_ShowConnections"},
    {"ShowLightRadiuses", "LightRadiuses"},  {"ToggleView", "XYVIS"},                   {"ToggleFrontView", "XZVIS"},
    {"ToggleSideView", "YZVIS"},
};
// je Schalter der Zustand, den Lauf 1 hinterlaesst: das Gegenteil der Vorgabe (eine frische Einstellung)
struct SchalterStand {
    std::vector<bool> vorgabe;
};

std::string erwartetDatei() { return platform::executableDirectory() + "\\t2111_erwartet.txt"; }

Schritt warteEchtZeit(const std::string& was, double sekunden) {
    auto ab = std::make_shared<std::chrono::steady_clock::time_point>();
    return Schritt{was, [=](int b) {
                       if (b == 0) { *ab = std::chrono::steady_clock::now(); }
                       return std::chrono::duration<double>(std::chrono::steady_clock::now() - *ab).count() >= sekunden;
                   }};
}

std::vector<Schritt> schalterUmstellen() {
    std::vector<Schritt> s;
    auto add = [&s](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<SchalterStand>();
    add(tu("T2111 Schalter: Vorgaben merken, jeden Schalter umstellen", [st] {
        karteDialogeZu();
        st->vorgabe.clear();
        std::string erwartet;
        for (const Schalter& x : kSchalter) {
            st->vorgabe.push_back(ke::angehakt(x.befehl));
            (void)ke::ausfuehren(x.befehl);
            erwartet += std::string(x.schluessel) + "=" + (st->vorgabe.back() ? "0" : "1") + "\n";
        }
        // fuer Lauf 2 neben dem Programm (tools/testrunde.py kopiert *_erwartet.txt mit den Einstellungen)
        std::ofstream o(::bhed::utf8Pfad(erwartetDatei()), std::ios::binary);
        o << erwartet;
        ke::neuZeichnen();
    }));
    add(pause(0.3));
    for (std::size_t i = 0; i < std::size(kSchalter); ++i) {
        const Schalter x = kSchalter[i];
        add(pruefe(std::string("T2111 Schalter: ") + x.befehl + " umgestellt und sofort in den Einstellungen (" + x.schluessel + ")", [st, i, x] {
            if (i >= st->vorgabe.size()) { return false; }
            const bool soll = !st->vorgabe[i];
            const auto& k = g_app->settings.karte;
            const auto it = k.find(x.schluessel);
            diag::detail(std::string("Knopftest: T2111 Schalter ") + x.befehl + " - Vorgabe " + (st->vorgabe[i] ? "an" : "aus") + ", jetzt " +
                         (ke::angehakt(x.befehl) ? "an" : "aus") + ", Einstellung " + x.schluessel + "=" + (it != k.end() ? it->second : std::string("(fehlt)")));
            return ke::angehakt(x.befehl) == soll && it != k.end() && it->second == (soll ? "1" : "0");
        }));
    }
    add(warteEchtZeit("T2111 Schalter: fuenf Sekunden Ruhe (das Zwischensichern der behaved.cfg)", 5.0));
    add(pruefe("T2111 Schalter: alle umgestellten Schalter stehen in der behaved.cfg auf der Platte", [st] {
        const std::string cfg = dateiInhalt(g_app->settingsFile);
        int fehlt = 0;
        for (std::size_t i = 0; i < std::size(kSchalter) && i < st->vorgabe.size(); ++i) {
            const std::string zeile = std::string("karte=") + kSchalter[i].schluessel + "=" + (st->vorgabe[i] ? "0" : "1");
            if (cfg.find(zeile) == std::string::npos) {
                diag::detail("Knopftest: T2111 Schalter - fehlt in der behaved.cfg: " + zeile);
                ++fehlt;
            }
        }
        return !cfg.empty() && fehlt == 0;
    }));
    return s;
}

// Lauf 2: jeder Schalter steht so, wie Lauf 1 ihn liess (t2111_erwartet.txt von Lauf 1: das Gegenteil seiner Vorgabe)
std::vector<Schritt> schalterNachNeustart() {
    std::vector<Schritt> s;
    auto soll = std::make_shared<std::map<std::string, std::string>>();
    s.push_back(tu("T2111 Schalter nach dem Neustart: die Erwartung von Lauf 1 lesen", [soll] {
        std::ifstream f(::bhed::utf8Pfad(erwartetDatei()));
        std::string z;
        while (std::getline(f, z)) {
            const std::size_t g = z.find('=');
            if (g != std::string::npos) { (*soll)[z.substr(0, g)] = z.substr(g + 1); }
        }
        if (soll->size() != std::size(kSchalter)) { meldeFehler("T2111 Schalter: t2111_erwartet.txt von Lauf 1 fehlt oder ist unvollstaendig"); }
    }));
    for (const Schalter& x : kSchalter) {
        s.push_back(pruefe(std::string("T2111 Schalter nach dem Neustart: ") + x.befehl + " steht wie vor dem Beenden (" + x.schluessel + ")", [x, soll] {
            const auto it = soll->find(x.schluessel);
            diag::detail(std::string("Knopftest: T2111 Neustart ") + x.befehl + " - " + (ke::angehakt(x.befehl) ? "an" : "aus") + ", erwartet " +
                         (it != soll->end() ? it->second : std::string("?")));
            return it != soll->end() && ke::angehakt(x.befehl) == (it->second == "1");
        }));
    }
    return s;
}

std::vector<Schritt> schritte() {
    std::vector<Schritt> s = stufe9c::einrichten();
    const auto dazu = [&s](std::vector<Schritt> v) {
        for (Schritt& x : v) { s.push_back(std::move(x)); }
    };
    if (const char* n = std::getenv("BHED_T2111_NEUSTART"); n != nullptr && n[0] == '1') {
        dazu(schalterNachNeustart());
        return s;
    }
    auto regelVorher = std::make_shared<int>(-1);
    s.push_back(tu("T2111: Shader und Bilder des Tests", [] { quelleSchreiben(); }));
    dazu(tester1811::quelleEinrichten());
    dazu(tester1811::regelwerk(kRegelwerkOpenJK, regelVorher));
    s.push_back(warteBis("T2111: die Shader des Tests im Inventar", [] {
        const ke::Editor& e = ke::editor();
        return e.karteSpiel && e.karteSpiel->inventar.shaderFinden(kBlau) != nullptr && e.karteSpiel->inventar.shaderFinden(kKiste) != nullptr;
    }, 2000));
    if (teilGewaehlt("sonnen")) { dazu(sonnen()); }
    if (teilGewaehlt("gruppe")) { dazu(gruppe()); }
    if (teilGewaehlt("liste")) { dazu(liste()); }   // Befund TEMPO5: Zeilen der Entity List im Stillstand
    dazu(tester1811::aufraeumen(regelVorher));
    if (teilGewaehlt("schalter")) { dazu(schalterUmstellen()); }   // zuletzt: Lauf 2 (ke_tester2111neu) findet sie so vor
    return s;
}

}  // namespace tester2111
