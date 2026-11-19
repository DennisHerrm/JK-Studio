// selbsttest_modelltab.inc - MODELLTAB (18.11.2026): die Zeitleiste des Model-Tabs im Bedienmodus wie 3ds Max, Skin und LODs
// (BHED_EDITORTEST=modellblock, BHED_MODELL_NUR=modelltab; Teile mit BHED_MT1811=zustand,ziehen,... einzeln)
//
// shank 18.11.: "warum kann ich oben nicht den regler benutzen um die timeline nach links und rechts zu schieben wie in 3ds max?" -
// "ich sehe auch keine frames? beim animation wenn ich einen bone auswaehle" - "weil das im 3ds max modus so gar nicht funktioniert".
// Sein Zustand: Modell mit _humanoid.gla, KEINE Sequenz gewaehlt (so steht es nach jedem Laden), Bereich Animation, Knochen lradius
// gewaehlt, ein Klick in die Spurleiste hat das Bild 6380 der Datei gesetzt. Der Zeitschieber zeigte "0 / 0" und war grau, die
// Spurleiste leer, das Bildfeld 0, die Palette Frames "-".
//
//   zustand   shanks Zustand nachgestellt: so kommt man hin; Zeitschieber benutzbar, eine Wahrheit (Schieber, Zeiger der Spurleiste,
//             Bildfeld, Palette), Teilstriche und Bildnummern, die gebackenen Bilder des gewaehlten Knochens
//   ziehen    ohne Sequenz: Griff ziehen, Klick in die Bahn, < >, Bildfeld tippen, Tasten , . Pos1 Ende, Abspielen - das Bild aendert
//             sich in Schieber, Spurleiste, Bildfeld und Ansicht gleich
//   sequenz   mit gewaehlter Sequenz: das Segment ist die Sequenz (wie bisher), gebackene Bilder als ein Schluessel je Bild; waehlen
//             aendert nichts, der erste Eingriff (ziehen, loeschen) macht die Bilder des Knochens zu Schluesseln, rueckgaengig
//   segment   das aktive Zeitsegment umstellen: Strg+Alt+Ziehen an der Spurleiste (links Anfang, rechts Ende, Mitte beide),
//             Zeitkonfiguration (Start, Ende, Laenge, Aktuelle Zeit, Vorgabe); das Bild bleibt im Segment
//   menue     Rechtsklick in die Spurleiste: Delete Key, Delete Selected Keys, Go To Time; Create Key am Zeitschieber
//   selbstwahl ohne Sequenz: ein gebackenes Bild waehlen aendert nichts; der erste Eingriff waehlt die Sequenz des Bilds selbst, wenn sie
//             eindeutig ist (Statuszeile nennt sie) und klemmt an ihrer Grenze; liegt das Bild in mehreren Sequenzen: kein Eingriff
//   blender   dieselbe Luecke im Bedienmodus wie Blender: ohne Sequenz Knopfreihe, Feld Bild, Start/Ende, Abspielen
//   ohne      ein Modell ohne Animation: grau, der Tooltip sagt warum
//   skinlod   Teil B: "Skin" und "LODs" sind zwei Gruppen in dieser Reihenfolge, Skin ab Werk offen, LODs zu; Knoepfe nur je
//             vorhandenem LOD, bei einem LOD keine Knopfreihe; eine zu hohe Wahl klemmt sichtbar; Picmip in LODs; die Suche findet
//             LODs auch unter den alten Woertern
//   vergleich Bilder fuer den Vergleich mit dem laufenden 3ds Max 2027 (Segment 0-100 an Bild 20, ganze Datei an Bild 6380)
// Eingebunden in selbsttest.cpp (vor selbsttest_e2.inc).
namespace mt1811 {

ModellTab& mtab() { return g_app->mtab; }
std::size_t uz(int i) { return static_cast<std::size_t>(i); }

void melde(const std::string& z) { diag::detail("Knopftest: MT1811 " + z); }

bool abschnitt(const char* name) {
    const char* e = std::getenv("BHED_MT1811");
    if (e == nullptr || *e == '\0') { return true; }
    const std::string liste = std::string(",") + e + ",";
    return liste.find(std::string(",") + name + ",") != std::string::npos;
}

const ModellZeitProbe& zp() { return modellZeit().probe; }

int dateiLetztes() { return std::max(g_app->anim.bildZahl(), 1) - 1; }

int sequenz(const char* name) {
    for (std::size_t i = 0; i < g_app->animList.size(); ++i) {
        if (g_app->animList[i].name == name) { return static_cast<int>(i); }
    }
    return -1;
}

// Eine kurze Sequenz fuer die Pruefungen an einzelnen Schluesseln: BOTH_WALK1, sonst die erste mit 16 bis 40 Bildern
int kurzeSequenz() {
    const auto passt = [](int i) { return i >= 0 && g_app->animList[uz(i)].numFrames >= 16 && g_app->animList[uz(i)].numFrames <= 40; };
    const int q = sequenz("BOTH_WALK1");
    if (passt(q)) { return q; }
    for (std::size_t i = 0; i < g_app->animList.size(); ++i) {
        if (passt(static_cast<int>(i))) { return static_cast<int>(i); }
    }
    return q >= 0 ? q : (g_app->animList.empty() ? -1 : 0);
}

const AnimEntry* gewaehlt() {
    const int q = g_app->animIndex;
    return q >= 0 && uz(q) < g_app->animList.size() ? &g_app->animList[uz(q)] : nullptr;
}

ImVec2 ansichtMitte() {
    const ModellAnsicht& a = mtab().ansichten[mtab().aktiv];
    return ImVec2{std::floor(a.lo[0] + a.groesse[0] * 0.5F), std::floor(a.lo[1] + a.groesse[1] * 0.5F)};
}

// Ein Element der Leiste nach seiner Beschriftung, das im Rechteck r (x, y, Breite, Hoehe) der Probe liegt
const Element* inRechteck(const std::string& label, const float r[4]) {
    for (int n = 0; n < 8; ++n) {
        const Element* e = finde(label, "", n, false);
        if (e == nullptr) { return nullptr; }
        const ImVec2 m = e->rect.GetCenter();
        if (m.x >= r[0] - 1.0F && m.x <= r[0] + r[2] + 1.0F && m.y >= r[1] - 1.0F && m.y <= r[1] + r[3] + 1.0F) { return e; }
    }
    return nullptr;
}

// Die Lage eines Bilds (GLA-Frame, absolut) auf der Spurleiste: aus der Lage des ersten und letzten Bilds des Segments
float skalaX(int bild) {
    const ModellZeitProbe& p = zp();
    if (p.segLetztes <= p.segErstes) { return p.bildX0; }
    return std::floor(p.bildX0 + (p.bildX1 - p.bildX0) * static_cast<float>(bild - p.segErstes) / static_cast<float>(p.segLetztes - p.segErstes));
}
float pfeilBreite() {
    const Element* e = finde("<##mzschieber", "", 0, false);
    return e != nullptr ? e->rect.GetWidth() + 1.0F : 0.0F;
}
float schluesselY() { return modellZeitSchluesselY(zp().skala[1]); }
float zahlenY() { return std::floor(zp().skala[1] + zp().skala[3] * 0.85F); }

// Die Pose eines Knochens, wie die Ansicht sie zeichnet
struct Pose {
    float m[12]{};
    bool da = false;
};
Pose poseVon(int knochen) {
    Pose p;
    const std::vector<BoneMatrix>& k = modellBearbeitungsPose();
    if (knochen >= 0 && uz(knochen) < k.size()) {
        std::memcpy(p.m, k[uz(knochen)].m, sizeof p.m);
        p.da = true;
    }
    return p;
}
// Die Lage eines Knochens zu seinem Elternknochen, wie die Ansicht sie zeigt (Welt des Elternknochens^-1 * Welt)
Pose poseLokal(int knochen) {
    Pose p;
    const std::vector<BoneMatrix>& w = g_app->modellWelt;
    if (knochen < 0 || uz(knochen) >= w.size() || uz(knochen) >= g_app->anim.bones.size()) { return p; }
    const int par = g_app->anim.bones[uz(knochen)].parent;
    const BoneMatrix m = par >= 0 && uz(par) < w.size() ? modell::starrInvers(w[uz(par)]) * w[uz(knochen)] : w[uz(knochen)];
    std::memcpy(p.m, m.m, sizeof p.m);
    p.da = true;
    return p;
}
float abstand(const Pose& a, const Pose& b) {
    if (!a.da || !b.da) { return 1e9F; }
    float d = 0.0F;
    for (int i = 0; i < 12; ++i) { d = std::max(d, std::fabs(a.m[i] - b.m[i])); }
    return d;
}

const modell::RigSchicht* schichtDer(const AnimEntry* e) {
    const auto& sch = mtab().dok.inhalt().rig.schichten;
    const auto it = sch.find(e != nullptr ? e->name : std::string());
    return it != sch.end() ? &it->second : nullptr;
}
int schluesselZahl(int knochen) {
    const modell::RigSchicht* s = schichtDer(gewaehlt());
    return s != nullptr && knochen >= 0 && uz(knochen) < s->knochen.size() ? static_cast<int>(s->knochen[uz(knochen)].size()) : 0;
}
bool hatKey(int knochen, int rel) {
    const AnimEntry* e = gewaehlt();
    const modell::RigSchicht* s = schichtDer(e);
    return e != nullptr && s != nullptr && s->hatSchluessel(knochen, e->firstFrame + rel);
}
bool keyGewaehlt(int knochen, int rel) {
    const AnimEntry* e = gewaehlt();
    if (e == nullptr) { return false; }
    for (const auto& w : mtab().kvWahl) {
        if (w.knochen == knochen && w.bild == e->firstFrame + rel) { return true; }
    }
    return false;
}

// Ziehen von a nach b; taste 0 links, 1 rechts, 2 Mitte; mod 0 keine, 1 Umschalt, 2 Strg+Alt
Schritt ziehen(const std::string& was, std::function<ImVec2()> von, std::function<ImVec2()> nach, int taste = 0, int mod = 0) {
    auto a = std::make_shared<ImVec2>();
    auto b = std::make_shared<ImVec2>();
    return {"MT1811: ziehen " + was, [=](int i) {
                ImGuiIO& io = ImGui::GetIO();
                if (i == 0) {
                    *a = von();
                    *b = nach();
                    setzeMaus(*a);
                    if (mod == 1) { io.AddKeyEvent(ImGuiMod_Shift, true); }
                    if (mod == 2) {
                        io.AddKeyEvent(ImGuiMod_Ctrl, true);
                        io.AddKeyEvent(ImGuiMod_Alt, true);
                    }
                    return false;
                }
                if (i == 1) { return false; }
                if (i == 2) {
                    io.AddMouseButtonEvent(taste, true);
                    return false;
                }
                if (i < 14) {
                    const float t = static_cast<float>(i - 2) / 11.0F;
                    setzeMaus(ImVec2{a->x + (b->x - a->x) * t, a->y + (b->y - a->y) * t});
                    return false;
                }
                if (i == 14) {
                    setzeMaus(*b);
                    return false;
                }
                if (i == 15) {
                    io.AddMouseButtonEvent(taste, false);
                    return false;
                }
                if (i == 16) {
                    if (mod == 1) { io.AddKeyEvent(ImGuiMod_Shift, false); }
                    if (mod == 2) {
                        io.AddKeyEvent(ImGuiMod_Ctrl, false);
                        io.AddKeyEvent(ImGuiMod_Alt, false);
                    }
                    return false;
                }
                return i >= 19;
            }};
}

// Tippen in das Feld, das gerade den Fokus hat: alles markieren, Text, Enter
Schritt tippeZahl(const std::string& text) {
    return {"MT1811: tippe " + text + " und Enter", [=](int i) {
                ImGuiIO& io = ImGui::GetIO();
                if (i == 0) {
                    io.AddKeyEvent(ImGuiMod_Ctrl, true);
                    io.AddKeyEvent(ImGuiKey_A, true);
                    return false;
                }
                if (i == 1) {
                    io.AddKeyEvent(ImGuiKey_A, false);
                    io.AddKeyEvent(ImGuiMod_Ctrl, false);
                    return false;
                }
                if (i == 2) {
                    for (const char c : text) { io.AddInputCharacter(static_cast<unsigned>(c)); }
                    return false;
                }
                if (i == 3) {
                    io.AddKeyEvent(ImGuiKey_Enter, true);
                    return false;
                }
                if (i == 4) {
                    io.AddKeyEvent(ImGuiKey_Enter, false);
                    return false;
                }
                return i >= 7;
            }};
}

Schritt fokusAnsicht() {
    return klickAn("MT1811: in die Ansicht (Fokus fuer die Tasten)", [] { return ImVec2{mtab().ansichten[mtab().aktiv].lo[0] + 30.0F, mtab().ansichten[mtab().aktiv].lo[1] + 60.0F}; });
}

std::string lageText() {
    const ModellZeitProbe& p = zp();
    char z[400];
    std::snprintf(z, sizeof z,
                  "animIndex %d, animFrame %d von 0..%d; Segment %d..%d; Schieber '%s' (Bild %d, gesperrt %d), Zeiger '%s' (Bild %d), Bildfeld %d (gesperrt %d), "
                  "Abspielknoepfe gesperrt %d; Teilstriche %d, Frame-Striche %d, Schluessel %d, gebacken %d (Marken %d, Baender %d); Palette Bilder '%s'",
                  g_app->animIndex, g_app->animFrame, dateiLetztes(), p.segErstes, p.segLetztes, p.schieberText.c_str(), p.schieberBild, p.schieberGesperrt ? 1 : 0,
                  p.kopfText.c_str(), p.kopfBild, p.bildfeldBild, p.bildfeldGesperrt ? 1 : 0, p.transportGesperrt ? 1 : 0, p.teilstriche, p.frameStriche, p.striche,
                  p.gebacken, p.gebackenMarken, p.gebackenBaender, modellZeitBilderText().c_str());
    return z;
}

struct Stand {
    int knochen = -1;
    int nachLaden = -2;        // animIndex nach dem Laden
    int bildNachKlick = -1;    // nach dem Klick in die Spurleiste (ohne Sequenz)
    int letztes = 0;
    // ziehen
    Pose poseA;
    Pose poseB;
    int nachEnde = -1;
    int nachAnfang = -1;
    int nachBahn = -1;
    int bahnSoll = -1;
    int nachVor = -1;
    int nachZurueck = -1;
    int nachTippen = -1;
    int nachPunkt = -1;
    int nachKomma = -1;
    int nachPos1 = -1;
    int nachEndeTaste = -1;
    int spielStart = -1;
    int spielBild = -1;
    bool spielte = false;
    bool gleichBeimZiehen = true;   // waehrend des Ziehens nannten Schieber, Zeiger und Bildfeld in jedem Bild dasselbe
    int geprueft = 0;
};

bool eineWahrheit() {
    const ModellZeitProbe& p = zp();
    return p.schieberBild == g_app->animFrame && p.kopfBild == g_app->animFrame && p.bildfeldBild == g_app->animFrame;
}

// --- zustand: shanks Zustand ------------------------------------------------------------------------------------------------
void zustandSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& st) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("MT1811 zustand: wie 3ds Max, Bereich Animation, Knochen lradius - keine Sequenz gewaehlt", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        st->nachLaden = g_app->animIndex;
        st->letztes = dateiLetztes();
        ModellTab& t = mtab();
        t.rig = modell::Rig{};
        t.rigFuer.clear();
        t.griffWahl = -1;
        st->knochen = boneIndex(g_app->anim, "lradius");
        t.knochenWahl = st->knochen;
        g_app->modellKnochen = true;
        g_app->animPlaying = false;
        g_app->modelDirty = true;
    }));
    add(pause(0.5));
    add(pruefe("MT1811 zustand: nach dem Laden ist keine Sequenz gewaehlt, die Datei hat mehr als ein Bild (so steht jeder Anwender da)",
               [st] { return st->nachLaden < 0 && st->letztes > 1 && st->knochen >= 0; }));
    // woher Bild 6380 kommt: ein Klick in die Spurleiste - ohne Sequenz zeigt sie die ganze Datei
    add(klickAn("MT1811 zustand: in die Spurleiste bei 11,6 % ihrer Breite (wie in shanks Bild)", [] {
        const ModellZeitProbe& p = zp();
        return ImVec2{std::floor(p.skala[0] + p.skala[2] * 0.116F), zahlenY()};
    }));
    add(pause(0.4));
    add(tu("MT1811 zustand: Lage", [st] {
        st->bildNachKlick = g_app->animFrame;
        melde("zustand: " + lageText());
    }));
    add(foto("mt_zustand_ohne_sequenz"));
    add(pruefe("MT1811 zustand: ohne Sequenz setzt der Klick in die Spurleiste ein Bild der ganzen Datei (daher das Bild 6380)",
               [st] { return st->bildNachKlick > 0 && g_app->animIndex < 0; }));
    add(pruefe("MT1811 zustand: der Zeitschieber ist benutzbar, sobald die Animation mehr als ein Bild hat", [] {
        const Element* e = finde("##mzschieber", "", 0, false);
        return e != nullptr && !e->gesperrt && !zp().schieberGesperrt;
    }));
    add(pruefe("MT1811 zustand: Zeitschieber, Zeiger der Spurleiste und Bildfeld nennen dasselbe Bild (kein \"0 / 0\" ueber 6380)", [] { return eineWahrheit(); }));
    add(pruefe("MT1811 zustand: der Zeitschieber zeigt \"Bild / letztes Bild\" der Datei", [st] {
        return zp().schieberText == std::to_string(g_app->animFrame) + " / " + std::to_string(st->letztes);
    }));
    add(pruefe("MT1811 zustand: das aktive Zeitsegment ist ohne Sequenz die ganze Datei", [st] { return zp().segErstes == 0 && zp().segLetztes == st->letztes; }));
    add(pruefe("MT1811 zustand: die Spurleiste zeigt ohne Sequenz Teilstriche und Bildnummern", [] { return zp().teilstriche >= 2 && zp().frameStriche >= 2; }));
    add(pruefe("MT1811 zustand: die Spurleiste zeigt die gebackenen Bilder des gewaehlten Knochens (ein Schluessel je Bild, hier ein dichtes Band)",
               [st] { return zp().gebacken == st->letztes + 1 && zp().gebackenBaender >= 1; }));
    add(pruefe("MT1811 zustand: Abspielknoepfe und Bildfeld sind benutzbar", [] { return !zp().transportGesperrt && !zp().bildfeldGesperrt; }));
    add(pruefe("MT1811 zustand: die Palette nennt die Bilder der Datei statt \"-\"", [st] {
        const std::string b = modellZeitBilderText();
        return b != "-" && b.find(std::to_string(st->letztes)) != std::string::npos;
    }));
    add(tu("MT1811 zustand: ohne gewaehlten Knochen", [] { mtab().knochenWahl = -1; }));
    add(pause(0.3));
    add(pruefe("MT1811 zustand: ohne Auswahl zeigt die Spurleiste keine Schluessel (wie 3ds Max), Teilstriche bleiben",
               [] { return zp().gebacken == 0 && zp().striche == 0 && zp().teilstriche >= 2; }));
    add(tu("MT1811 zustand: lradius wieder gewaehlt", [st] { mtab().knochenWahl = st->knochen; }));
    add(pause(0.3));
}

// --- ziehen: ohne Sequenz durch die Datei fahren ---------------------------------------------------------------------------
void ziehSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& st) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    const auto bahn = [](float anteil) {
        return [anteil] {
            const Element* e = finde("##mzschieber", "", 0, false);
            return e != nullptr ? ImVec2{std::floor(e->rect.Min.x + e->rect.GetWidth() * anteil), e->rect.GetCenter().y} : ansichtMitte();
        };
    };
    const auto griff = [] {
        const ModellZeitProbe& p = zp();
        return ImVec2{std::floor(p.schieberGriff[0] + p.schieberGriff[2] * 0.5F), std::floor(p.schieberGriff[1] + p.schieberGriff[3] * 0.5F)};
    };
    add(tu("MT1811 ziehen: ohne Sequenz, Bild 100", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        mtab().knochenWahl = st->knochen;
        g_app->animFrame = std::min(100, dateiLetztes());
        g_app->animTime = 0.0F;
        g_app->animPlaying = false;
        g_app->modelDirty = true;
        st->gleichBeimZiehen = true;
        st->geprueft = 0;
    }));
    add(pause(0.4));
    add(tu("MT1811 ziehen: Pose vorher", [st] { st->poseA = poseVon(st->knochen); }));
    // den Griff ans rechte Ende; dabei in jedem Bild: Schieber, Zeiger und Bildfeld gleich
    {
        Schritt z = ziehen("den Griff des Zeitschiebers ans rechte Ende", griff, [] {
            const Element* e = finde("##mzschieber", "", 0, false);
            return e != nullptr ? ImVec2{e->rect.Max.x + ImGui::GetFontSize() * 2.0F, e->rect.GetCenter().y} : ansichtMitte();
        });
        auto innen = z.tun;
        z.tun = [innen, st](int i) {
            if (i > 3) {
                ++st->geprueft;
                st->gleichBeimZiehen = st->gleichBeimZiehen && eineWahrheit();
            }
            return innen(i);
        };
        add(std::move(z));
    }
    add(pause(0.3));
    add(tu("MT1811 ziehen: Bild und Pose am Ende", [st] {
        st->nachEnde = g_app->animFrame;
        st->poseB = poseVon(st->knochen);
        melde("ziehen ans Ende: " + lageText());
    }));
    add(pruefe("MT1811 ziehen: den Griff ziehen faehrt bis zum letzten Bild der Datei", [st] { return st->letztes > 1 && st->nachEnde == st->letztes; }));
    add(pruefe("MT1811 ziehen: beim Ziehen nennen Schieber, Zeiger der Spurleiste und Bildfeld in jedem Bild dasselbe",
               [st] { return st->geprueft >= 10 && st->gleichBeimZiehen && eineWahrheit(); }));
    add(pruefe("MT1811 ziehen: die Ansicht zeigt die Pose des neuen Bilds", [st] { return abstand(st->poseA, st->poseB) > 1e-3F; }));
    add(ziehen("den Griff ans linke Ende", griff, [] {
        const Element* e = finde("##mzschieber", "", 0, false);
        return e != nullptr ? ImVec2{e->rect.Min.x - ImGui::GetFontSize() * 2.0F, e->rect.GetCenter().y} : ansichtMitte();
    }));
    add(pause(0.2));
    add(tu("MT1811 ziehen: Bild am Anfang", [st] { st->nachAnfang = g_app->animFrame; }));
    add(pruefe("MT1811 ziehen: zurueck ans linke Ende ist Bild 0", [st] { return st->nachAnfang == 0 && eineWahrheit(); }));
    // Klick in die Bahn: der Griff springt mit seiner Mitte dorthin
    add(klickAn("MT1811 ziehen: in die Bahn bei 3/4", bahn(0.75F)));
    add(pause(0.3));
    add(tu("MT1811 ziehen: Bild nach dem Klick in die Bahn", [st] {
        st->nachBahn = g_app->animFrame;
        const ModellZeitProbe& p = zp();
        // < und > sitzen am Griff: die Einheit < Griff > faehrt in der Bahn
        const float spiel = std::max(p.schieber[2] - p.schieberGriff[2] - 2.0F * pfeilBreite(), 1.0F);
        const float x = p.schieber[0] + p.schieber[2] * 0.75F - p.schieberGriff[2] * 0.5F - pfeilBreite();
        st->bahnSoll = static_cast<int>(std::lround(std::clamp((x - p.schieber[0]) / spiel, 0.0F, 1.0F) * static_cast<float>(st->letztes)));
        melde("ziehen Klick in die Bahn: Bild " + std::to_string(st->nachBahn) + ", erwartet um " + std::to_string(st->bahnSoll));
    }));
    add(pruefe("MT1811 ziehen: ein Klick in die Bahn setzt den Griff dorthin",
               [st] { return std::abs(st->nachBahn - st->bahnSoll) <= std::max(st->letztes / 200, 2) && eineWahrheit(); }));
    add(klickAn("MT1811 ziehen: >", [] {
        const Element* e = finde(">##mzschieber", "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.2));
    add(tu("MT1811 ziehen: Bild nach >", [st] { st->nachVor = g_app->animFrame; }));
    add(klickAn("MT1811 ziehen: <", [] {
        const Element* e = finde("<##mzschieber", "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.2));
    add(tu("MT1811 ziehen: Bild nach <", [st] { st->nachZurueck = g_app->animFrame; }));
    add(pruefe("MT1811 ziehen: > und < gehen ein Bild vor und zurueck", [st] { return st->nachVor == st->nachBahn + 1 && st->nachZurueck == st->nachBahn && eineWahrheit(); }));
    add(pruefe("MT1811 ziehen: < und > sitzen wie in 3ds Max links und rechts direkt am Griff", [] {
        const ModellZeitProbe& p = zp();
        const Element* l = finde("<##mzschieber", "", 0, false);
        const Element* r = finde(">##mzschieber", "", 0, false);
        return l != nullptr && r != nullptr && std::fabs(l->rect.Max.x - p.schieberGriff[0]) <= 2.0F && std::fabs(r->rect.Min.x - (p.schieberGriff[0] + p.schieberGriff[2])) <= 2.0F;
    }));
    // Bildfeld
    add(klickAn("MT1811 ziehen: ins Bildfeld", [] {
        const Element* e = finde("##mzbildfeld", "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(tippeZahl("1234"));
    add(pause(0.2));
    add(tu("MT1811 ziehen: Bild nach dem Tippen", [st] { st->nachTippen = g_app->animFrame; }));
    add(pruefe("MT1811 ziehen: das Bildfeld eintippen springt (1234)", [st] { return st->nachTippen == std::min(1234, st->letztes) && eineWahrheit(); }));
    // Tasten
    add(fokusAnsicht());
    add(taste(ImGuiKey_Period, ". (Bild vor)"));
    add(tu("MT1811 ziehen: Bild nach .", [st] { st->nachPunkt = g_app->animFrame; }));
    add(taste(ImGuiKey_Comma, ", (Bild zurueck)"));
    add(tu("MT1811 ziehen: Bild nach ,", [st] { st->nachKomma = g_app->animFrame; }));
    add(taste(ImGuiKey_End, "Ende"));
    add(tu("MT1811 ziehen: Bild nach Ende", [st] { st->nachEndeTaste = g_app->animFrame; }));
    add(taste(ImGuiKey_Home, "Pos1"));
    add(tu("MT1811 ziehen: Bild nach Pos1", [st] { st->nachPos1 = g_app->animFrame; }));
    add(pruefe("MT1811 ziehen: die Tasten . und , gehen ein Bild weiter und zurueck", [st] { return st->nachPunkt == st->nachTippen + 1 && st->nachKomma == st->nachTippen; }));
    add(pruefe("MT1811 ziehen: Ende und Pos1 springen ans letzte und erste Bild des Segments", [st] { return st->nachEndeTaste == st->letztes && st->nachPos1 == 0 && eineWahrheit(); }));
    // Abspielen
    add(tu("MT1811 ziehen: Bild 200", [st] {
        g_app->animFrame = std::min(200, st->letztes);
        g_app->modelDirty = true;
        st->spielStart = g_app->animFrame;
    }));
    add(pause(0.2));
    add(klickAn("MT1811 ziehen: Abspielen (Statuszeile)", [] {
        const Element* e = inRechteck(tr(Str::ModelPlay), zp().status);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.8));
    add(tu("MT1811 ziehen: laeuft es?", [st] {
        st->spielte = g_app->animPlaying;
        st->spielBild = g_app->animFrame;
        st->gleichBeimZiehen = eineWahrheit();
        g_app->animPlaying = false;
        melde("ziehen Abspielen: laeuft " + std::to_string(st->spielte ? 1 : 0) + ", Bild " + std::to_string(st->spielStart) + " -> " + std::to_string(st->spielBild));
    }));
    add(pause(0.2));
    add(pruefe("MT1811 ziehen: Abspielen laeuft ohne Sequenz ueber die Datei, und alle Anzeigen laufen mit",
               [st] { return st->spielte && st->spielBild > st->spielStart && st->gleichBeimZiehen; }));
}

// --- sequenz: mit gewaehlter Sequenz ---------------------------------------------------------------------------------------
struct SeqStand {
    int knochen = -1;
    int n = 0;
    int erstes = 0;
    int vorBaked = -1;          // gebackene Schluessel in der Spurleiste, bevor etwas geschah
    int vorMarken = -1;
    int vorKeys = -1;           // echte Schluessel des Knochens vorher
    std::string schieber;
    bool segGleichSequenz = false;
    int standVorKlick = -1;
    int standNachKlick = -1;
    bool gewaehlt3 = false;
    int keysNachKlick = -1;
    Pose poseVor;
    Pose poseNach;
    int keysNachZiehen = -1;
    bool key6 = false;
    bool key3 = true;
    int umwandlungen = 0;
    std::string undoName;
    bool kopiert = false;
    bool geloescht = false;
    bool menueDa = false;
    int keysNachUndo = -1;
    int bakedNachUndo = -1;
    int bildVorKlick = -1;
    int bildNachKlick = -1;
    bool dreiZurueck = false;   // drei Rueckgaengig-Schritte gab es
};

void sequenzSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& st0) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<SeqStand>();
    add(tu("MT1811 sequenz: eine kurze Sequenz waehlen, lradius, Bild 0", [st, st0] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        const int q = kurzeSequenz();
        if (q >= 0) { animWaehlen(q, false); }
        ModellTab& t = mtab();
        t.rig = modell::Rig{};
        t.rigFuer.clear();
        t.griffWahl = -1;
        st->knochen = boneIndex(g_app->anim, "lradius");
        t.knochenWahl = st->knochen;
        t.kvWahl.clear();
        g_app->animPlaying = false;
        (void)st0;
    }));
    add(pause(0.5));
    add(tu("MT1811 sequenz: Lage", [st] {
        const AnimEntry* e = gewaehlt();
        st->n = e != nullptr ? e->numFrames : 0;
        st->erstes = e != nullptr ? e->firstFrame : 0;
        st->vorBaked = zp().gebacken;
        st->vorMarken = zp().gebackenMarken;
        st->vorKeys = schluesselZahl(st->knochen);
        st->schieber = zp().schieberText;
        st->segGleichSequenz = e != nullptr && zp().segErstes == e->firstFrame && zp().segLetztes == e->firstFrame + e->numFrames - 1;
        melde("sequenz " + (e != nullptr ? e->name : std::string("?")) + ": " + lageText());
    }));
    add(foto("mt_sequenz_knochen"));
    add(pruefe("MT1811 sequenz: mit gewaehlter Sequenz ist das aktive Zeitsegment die Sequenz, der Schieber zaehlt wie bisher \"0 / letztes\"",
               [st] { return st->n > 9 && st->segGleichSequenz && st->schieber == "0 / " + std::to_string(st->n - 1) && eineWahrheit(); }));
    add(pruefe("MT1811 sequenz: die Spurleiste zeigt je Bild der Sequenz einen gebackenen Schluessel des gewaehlten Knochens",
               [st] { return st->vorKeys == 0 && st->vorBaked == st->n && st->vorMarken == st->n; }));
    // waehlen aendert nichts am Dokument
    add(tu("MT1811 sequenz: Stand vor dem Klick", [st] {
        st->standVorKlick = mtab().dok.stand();
        st->bildVorKlick = g_app->animFrame;
    }));
    add(klickAn("MT1811 sequenz: auf den gebackenen Schluessel von Bild 3", [st] { return ImVec2{skalaX(st->erstes + 3), schluesselY()}; }));
    add(pause(0.3));
    add(tu("MT1811 sequenz: nach dem Klick", [st] {
        st->standNachKlick = mtab().dok.stand();
        st->gewaehlt3 = keyGewaehlt(st->knochen, 3);
        st->keysNachKlick = schluesselZahl(st->knochen);
        st->bildNachKlick = g_app->animFrame;
        st->poseVor = poseVon(st->knochen);
    }));
    add(pruefe("MT1811 sequenz: ein Klick auf einen gebackenen Schluessel waehlt ihn und aendert weder das Dokument noch das Bild",
               [st] { return st->gewaehlt3 && st->standNachKlick == st->standVorKlick && st->keysNachKlick == 0 && st->bildNachKlick == st->bildVorKlick; }));
    add(foto("mt_sequenz_schluessel_gewaehlt"));
    // der erste Eingriff: ziehen 3 -> 6 macht die Bilder des Knochens zu Schluesseln (ein Rueckgaengig-Schritt mit dem Verschieben)
    add(ziehen("den Schluessel von Bild 3 auf Bild 6", [st] { return ImVec2{skalaX(st->erstes + 3), schluesselY()}; },
               [st] { return ImVec2{skalaX(st->erstes + 6), schluesselY()}; }));
    add(pause(0.3));
    add(tu("MT1811 sequenz: nach dem Ziehen", [st] {
        st->keysNachZiehen = schluesselZahl(st->knochen);
        st->key6 = hatKey(st->knochen, 6);
        st->key3 = hatKey(st->knochen, 3);
        st->umwandlungen = modellZeit().zuSchluesseln;
        st->poseNach = poseVon(st->knochen);
        const modell::RigSchicht* sch = schichtDer(gewaehlt());
        melde("sequenz nach dem Ziehen 3 -> 6: Schluessel " + std::to_string(st->keysNachZiehen) + " von " + std::to_string(st->n) + " Bildern, 6 " + std::to_string(st->key6 ? 1 : 0) +
              ", 3 " + std::to_string(st->key3 ? 1 : 0) + ", Umwandlungen " + std::to_string(st->umwandlungen) + ", Bindebasis " +
              std::to_string(sch != nullptr && sch->bindeBasis ? 1 : 0) + ", Pose-Abstand am Bild 0: " + std::to_string(abstand(st->poseVor, st->poseNach)) + "; " + lageText());
    }));
    add(pruefe("MT1811 sequenz: der erste Eingriff macht die Bilder des Knochens zu Schluesseln (einer je Bild), das Ziehen verschiebt 3 auf 6",
               [st] { return st->umwandlungen >= 1 && st->keysNachZiehen == st->n - 1 && st->key6 && !st->key3; }));
    add(pruefe("MT1811 sequenz: die Pose am Bild davor bleibt beim Umwandeln, wie sie war", [st] { return abstand(st->poseVor, st->poseNach) < 0.02F; }));
    add(pruefe("MT1811 sequenz: nach dem Umwandeln zeigt die Spurleiste die echten Schluessel statt der gebackenen",
               [st] { return zp().gebacken == 0 && zp().striche == st->n - 1; }));
    add(foto("mt_sequenz_schluessel_verschoben"));
    // Umschalt-Ziehen kopiert
    add(ziehen("mit Umschalt den Schluessel von Bild 6 auf Bild 3 (kopieren)", [st] { return ImVec2{skalaX(st->erstes + 6), schluesselY()}; },
               [st] { return ImVec2{skalaX(st->erstes + 3), schluesselY()}; }, 0, 1));
    add(pause(0.3));
    add(tu("MT1811 sequenz: kopiert?", [st] { st->kopiert = hatKey(st->knochen, 6) && hatKey(st->knochen, 3) && schluesselZahl(st->knochen) == st->n; }));
    add(pruefe("MT1811 sequenz: Umschalt-Ziehen kopiert den Schluessel", [st] { return st->kopiert; }));
    // Rechtsklick: Delete Key
    add(klickAn("MT1811 sequenz: Rechtsklick auf den Schluessel von Bild 8", [st] { return ImVec2{skalaX(st->erstes + 8), schluesselY()}; }, 1));
    add(pause(0.3));
    add(tu("MT1811 sequenz: Menue?", [st] { st->menueDa = finde(tr(Str::MtKeyLoeschenHier), "", 0, false) != nullptr && finde(tr(Str::MtGeheZuBild), "", 0, false) != nullptr; }));
    add(klickAn("MT1811 sequenz: Delete Key", [] {
        const Element* e = finde(tr(Str::MtKeyLoeschenHier), "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.3));
    add(tu("MT1811 sequenz: geloescht?", [st] {
        st->geloescht = !hatKey(st->knochen, 8) && schluesselZahl(st->knochen) == st->n - 1;
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    }));
    add(tu("MT1811 sequenz: Esc los", [] { ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false); }));
    add(pause(0.2));
    add(pruefe("MT1811 sequenz: Rechtsklick auf einen Schluessel zeigt Delete Key und Go To Time, Delete Key loescht ihn", [st] { return st->menueDa && st->geloescht; }));
    // alles zurueck: die gebackenen Bilder stehen wieder da
    add(tu("MT1811 sequenz: dreimal Rueckgaengig (Loeschen, Kopieren, Umwandeln mit Verschieben)", [st] {
        ModellTab& t = mtab();
        st->dreiZurueck = true;
        for (int i = 0; i < 3; ++i) { st->dreiZurueck = t.dok.rueckgaengig() && st->dreiZurueck; }
        t.kvWahl.clear();
        g_app->modelDirty = true;
    }));
    add(pause(0.4));
    add(tu("MT1811 sequenz: nach Rueckgaengig", [st] {
        st->keysNachUndo = schluesselZahl(st->knochen);
        st->bakedNachUndo = zp().gebacken;
        melde("sequenz nach Rueckgaengig: Schluessel " + std::to_string(st->keysNachUndo) + ", gebacken " + std::to_string(st->bakedNachUndo) + ", Stand " +
              std::to_string(mtab().dok.stand()) + " (vorher " + std::to_string(st->standVorKlick) + ")");
    }));
    add(pruefe("MT1811 sequenz: Rueckgaengig nimmt Loeschen, Kopieren und Umwandeln samt Verschieben zurueck (drei Schritte)",
               [st] { return st->dreiZurueck && st->keysNachUndo == 0 && st->bakedNachUndo == st->n; }));
}

// --- segment: das aktive Zeitsegment umstellen -----------------------------------------------------------------------------
struct SegStand {
    int erstes = 0;
    int n = 0;
    int a1 = -1, b1 = -1;      // nach Strg+Alt+links (Anfang +5)
    int bild1 = -1;
    std::string schieber1;
    int a2 = -1, b2 = -1;      // nach Strg+Alt+rechts (Ende auf Bild 12)
    int a3 = -1, b3 = -1;      // nach Strg+Alt+Mitte (beide +2)
    int standVor = -1;
    int standNach = -1;
    bool konfigDa = false;
    int a4 = -1, b4 = -1;      // nach "Vorgabe"
    int a5 = -1, b5 = -1;      // ohne Sequenz: 100..300
    std::string schieber5;
    int bild5 = -1;
    int a6 = -1, b6 = -1;      // Sequenz gewaehlt: wieder die Sequenz
};

void segmentSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<SegStand>();
    add(tu("MT1811 segment: Sequenz, Bild 0", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        const int q = kurzeSequenz();
        if (q >= 0) { animWaehlen(q, false); }
        g_app->animPlaying = false;
        mtab().knochenWahl = boneIndex(g_app->anim, "lradius");
        mtab().kvWahl.clear();
    }));
    add(pause(0.5));
    add(tu("MT1811 segment: Lage", [st] {
        const AnimEntry* e = gewaehlt();
        st->erstes = e != nullptr ? e->firstFrame : 0;
        st->n = e != nullptr ? e->numFrames : 0;
        st->standVor = mtab().dok.stand();
    }));
    add(ziehen("mit Strg+Alt und der linken Taste Bild 5 an den linken Rand (das Ende bleibt stehen)", [st] { return ImVec2{skalaX(st->erstes + 5), zahlenY()}; },
               [st] { return ImVec2{skalaX(st->erstes), zahlenY()}; }, 0, 2));
    add(pause(0.4));
    add(tu("MT1811 segment: nach links", [st] {
        st->a1 = zp().segErstes - st->erstes;
        st->b1 = zp().segLetztes - st->erstes;
        st->bild1 = g_app->animFrame - st->erstes;
        st->schieber1 = zp().schieberText;
        melde("segment Strg+Alt+links: " + lageText());
    }));
    add(pruefe("MT1811 segment: Strg+Alt+Ziehen mit der linken Taste verschiebt den Anfang (5), das Bild kommt mit ins Segment",
               [st] { return st->n > 14 && st->a1 == 5 && st->b1 == st->n - 1 && st->bild1 == 5 && eineWahrheit(); }));
    add(pruefe("MT1811 segment: der Schieber zeigt wie 3ds Max \"Bild / Laenge des Segments\"", [st] { return st->schieber1 == "5 / " + std::to_string(st->n - 1 - 5); }));
    add(foto("mt_segment_umgestellt"));
    add(ziehen("mit Strg+Alt und der rechten Taste Bild 12 an den rechten Rand (der Anfang bleibt stehen)", [st] { return ImVec2{skalaX(st->erstes + 12), zahlenY()}; },
               [st] { return ImVec2{skalaX(st->erstes + st->n - 1), zahlenY()}; }, 1, 2));
    add(pause(0.4));
    add(tu("MT1811 segment: nach rechts", [st] {
        st->a2 = zp().segErstes - st->erstes;
        st->b2 = zp().segLetztes - st->erstes;
        melde("segment Strg+Alt+rechts: " + lageText());
    }));
    add(pruefe("MT1811 segment: Strg+Alt+Ziehen mit der rechten Taste verschiebt das Ende", [st] { return st->a2 == 5 && st->b2 >= 11 && st->b2 <= 13; }));
    add(tu("MT1811 segment: Ende gemerkt", [st] { st->b1 = st->b2; }));
    add(ziehen("mit Strg+Alt und der mittleren Taste beide um zwei Bilder nach links (das Segment wandert nach rechts)",
               [st] { return ImVec2{skalaX(st->erstes + 9), zahlenY()}; }, [st] { return ImVec2{skalaX(st->erstes + 7), zahlenY()}; }, 2, 2));
    add(pause(0.4));
    add(tu("MT1811 segment: nach Mitte", [st] {
        st->a3 = zp().segErstes - st->erstes;
        st->b3 = zp().segLetztes - st->erstes;
        st->standNach = mtab().dok.stand();
        melde("segment Strg+Alt+Mitte: " + lageText());
    }));
    add(pruefe("MT1811 segment: Strg+Alt+Ziehen mit der mittleren Taste verschiebt Anfang und Ende gemeinsam (zwei Bilder, gleiche Laenge)",
               [st] { return st->a3 == st->a2 + 2 && st->b3 == st->b1 + 2; }));
    add(pruefe("MT1811 segment: das Umstellen aendert kein Bild und keinen Schluessel (Stand des Dokuments gleich)", [st] { return st->standNach == st->standVor; }));
    // Zeitkonfiguration
    add(tu("MT1811 segment: Zeitkonfiguration oeffnen", [] { modellZeit().konfigOffen = true; }));
    add(pause(0.5));
    add(tu("MT1811 segment: Felder?", [st] {
        st->konfigDa = finde("##mtsegstart", "", 0, false) != nullptr && finde("##mtsegende", "", 0, false) != nullptr && finde("##mtseglaenge", "", 0, false) != nullptr &&
                       finde("##mtsegaktuell", "", 0, false) != nullptr && finde(tr(Str::MtSegVorgabe), "", 0, false) != nullptr;
    }));
    add(foto("mt_zeitkonfiguration"));
    add(pruefe("MT1811 segment: die Zeitkonfiguration hat Start Time, End Time, Length, Current Time und die Vorgabe", [st] { return st->konfigDa; }));
    add(klickAn("MT1811 segment: Vorgabe", [] {
        const Element* e = finde(tr(Str::MtSegVorgabe), "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.4));
    add(tu("MT1811 segment: nach Vorgabe", [st] {
        st->a4 = zp().segErstes - st->erstes;
        st->b4 = zp().segLetztes - st->erstes;
    }));
    add(pruefe("MT1811 segment: Vorgabe stellt das Segment wieder auf die Sequenz", [st] { return st->a4 == 0 && st->b4 == st->n - 1; }));
    // Start Time tippen
    add(klickAn("MT1811 segment: ins Feld Start Time", [] {
        const Element* e = finde("##mtsegstart", "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(tippeZahl("4"));
    add(pause(0.3));
    add(pruefe("MT1811 segment: Start Time 4 eintippen stellt den Anfang um", [st] { return zp().segErstes - st->erstes == 4 && zp().segLetztes - st->erstes == st->n - 1; }));
    add(tu("MT1811 segment: Zeitkonfiguration zu, Vorgabe", [] {
        modellZeit().konfigOffen = false;
        modellZeitSegmentVorgabe();
    }));
    add(pause(0.3));
    // ohne Sequenz
    add(tu("MT1811 segment: ohne Sequenz, Segment 100..300, Bild 50", [] {
        g_app->animIndex = -1;
        g_app->animFrame = 50;
        g_app->modelDirty = true;
    }));
    add(pause(0.3));
    add(tu("MT1811 segment: 100..300 setzen", [] { modellZeitSegmentSetzen(100, 300); }));
    add(pause(0.4));
    add(tu("MT1811 segment: Lage ohne Sequenz", [st] {
        st->a5 = zp().segErstes;
        st->b5 = zp().segLetztes;
        st->schieber5 = zp().schieberText;
        st->bild5 = g_app->animFrame;
        melde("segment ohne Sequenz 100..300: " + lageText());
    }));
    add(pruefe("MT1811 segment: ohne Sequenz laesst sich das Segment auf einen Teil der Datei stellen; das Bild kommt hinein (wie sliderTime in 3ds Max)",
               [st] { return st->a5 == 100 && st->b5 == 300 && st->bild5 == 100 && st->schieber5 == "100 / 200" && eineWahrheit(); }));
    add(tu("MT1811 segment: Sequenz waehlen", [] {
        const int q = kurzeSequenz();
        if (q >= 0) { animWaehlen(q, false); }
    }));
    add(pause(0.4));
    add(tu("MT1811 segment: Lage mit Sequenz", [st] {
        st->a6 = zp().segErstes - st->erstes;
        st->b6 = zp().segLetztes - st->erstes;
    }));
    add(pruefe("MT1811 segment: eine Sequenz waehlen stellt das Segment auf die Sequenz", [st] { return st->a6 == 0 && st->b6 == st->n - 1; }));
}

// --- menue: Go To Time, Create Key ------------------------------------------------------------------------------------------
struct MenueStand {
    int erstes = 0;
    int n = 0;
    int knochen = -1;
    int nachGehe = -1;
    bool dialog = false;
    int quelle = -1;
    int ziel = -1;
    Pose poseQuelle;
    Pose poseZielVor;
    Pose poseZielNach;
    int keysVor = 0;
    int keysNach = 0;
    int stand = -1;
};

void menueSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<MenueStand>();
    add(tu("MT1811 menue: Sequenz, lradius, Bild 0", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        const int q = kurzeSequenz();
        if (q >= 0) { animWaehlen(q, false); }
        g_app->animPlaying = false;
        st->knochen = boneIndex(g_app->anim, "lradius");
        mtab().knochenWahl = st->knochen;
        mtab().griffWahl = -1;
        mtab().kvWahl.clear();
        const AnimEntry* e = gewaehlt();
        st->erstes = e != nullptr ? e->firstFrame : 0;
        st->n = e != nullptr ? e->numFrames : 0;
        st->stand = mtab().dok.stand();
    }));
    add(pause(0.5));
    add(klickAn("MT1811 menue: Rechtsklick in die Spurleiste bei Bild 7", [st] { return ImVec2{skalaX(st->erstes + 7), zahlenY()}; }, 1));
    add(pause(0.3));
    add(klickAn("MT1811 menue: Go To Time", [] {
        const Element* e = finde(tr(Str::MtGeheZuBild), "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.3));
    add(tu("MT1811 menue: Bild nach Go To Time", [st] {
        st->nachGehe = g_app->animFrame - st->erstes;
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    }));
    add(tu("MT1811 menue: Esc los", [] { ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false); }));
    add(pause(0.2));
    add(pruefe("MT1811 menue: Go To Time setzt den Zeitschieber auf das Bild unter der Maus (7)", [st] { return st->nachGehe == 7 && eineWahrheit(); }));
    // Create Key: Rechtsziehen am Zeitschieber von Bild 2 nach Bild 10
    add(tu("MT1811 menue: Bild 2, Pose merken", [st] {
        modellZeitBildSetzen(st->erstes + 10);
    }));
    add(pause(0.3));
    add(tu("MT1811 menue: Pose am Ziel vorher", [st] {
        st->poseZielVor = poseLokal(st->knochen);
        modellZeitBildSetzen(st->erstes + 2);
    }));
    add(pause(0.3));
    add(tu("MT1811 menue: Pose an der Quelle", [st] {
        st->poseQuelle = poseLokal(st->knochen);
        st->keysVor = schluesselZahl(st->knochen);
    }));
    add(ziehen("mit der rechten Taste den Griff des Zeitschiebers von Bild 2 auf Bild 10", [] {
        const ModellZeitProbe& p = zp();
        return ImVec2{std::floor(p.schieberGriff[0] + p.schieberGriff[2] * 0.5F), std::floor(p.schieberGriff[1] + p.schieberGriff[3] * 0.5F)};
    }, [st] {
        const ModellZeitProbe& p = zp();
        const float spiel = std::max(p.schieber[2] - p.schieberGriff[2] - 2.0F * pfeilBreite(), 1.0F);
        const float d = spiel * 8.0F / static_cast<float>(std::max(st->n - 1, 1));
        return ImVec2{std::floor(p.schieberGriff[0] + p.schieberGriff[2] * 0.5F + d), std::floor(p.schieberGriff[1] + p.schieberGriff[3] * 0.5F)};
    }, 1, 0));
    add(pause(0.4));
    add(tu("MT1811 menue: Dialog?", [st] {
        st->dialog = finde("##mtkeyquelle", "", 0, false) != nullptr && finde("##mtkeyziel", "", 0, false) != nullptr;
        st->quelle = modellZeit().keyQuelle - st->erstes;
        st->ziel = modellZeit().keyZiel - st->erstes;
        melde("menue Create Key: Dialog " + std::to_string(st->dialog ? 1 : 0) + ", Quelle " + std::to_string(st->quelle) + ", Ziel " + std::to_string(st->ziel));
    }));
    add(foto("mt_create_key"));
    add(pruefe("MT1811 menue: Rechtsziehen am Zeitschieber oeffnet Create Key mit Quellzeit (2) und Zielzeit (10)", [st] { return st->dialog && st->quelle == 2 && st->ziel == 10; }));
    add(klickAn("MT1811 menue: OK", [] {
        const Element* e = finde(std::string(tr(Str::EditorOk)) + "##mtkey", "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.4));
    add(tu("MT1811 menue: zum Ziel", [st] { modellZeitBildSetzen(st->erstes + 10); }));
    add(pause(0.4));
    add(tu("MT1811 menue: Pose am Ziel nachher", [st] {
        st->poseZielNach = poseLokal(st->knochen);
        st->keysNach = schluesselZahl(st->knochen);
        melde("menue Create Key: Schluessel " + std::to_string(st->keysVor) + " -> " + std::to_string(st->keysNach) + ", Abstand Ziel vorher/Quelle " +
              std::to_string(abstand(st->poseZielVor, st->poseQuelle)) + ", Ziel nachher/Quelle " + std::to_string(abstand(st->poseZielNach, st->poseQuelle)));
    }));
    add(pruefe("MT1811 menue: Create Key setzt am Ziel einen Schluessel mit der Pose der Quelle (Lage des Knochens zu seinem Elternknochen)",
               [st] { return st->keysNach > st->keysVor && hatKey(st->knochen, 10) && modellZeit().keysErzeugt >= 1 && abstand(st->poseZielNach, st->poseQuelle) < 0.02F; }));
    add(tu("MT1811 menue: zurueck", [st] {
        ModellTab& t = mtab();
        (void)t.dok.rueckgaengig();   // der eine Schritt von Create Key
        t.kvWahl.clear();
        g_app->modelDirty = true;
    }));
    add(pause(0.3));
}

// --- selbstwahl: der erste Eingriff ohne Sequenz ---------------------------------------------------------------------------
struct SwStand {
    int knochen = -1;
    int seq = -1;            // eine Sequenz, deren Bilder in keiner anderen liegen
    int erstes = 0;
    int n = 0;
    int mehrfach = -1;       // ein Bild, das in mehreren Sequenzen liegt
    int standVor = -1;
    bool gewaehltOhne = false;
    int standNachKlick = -1;
    int indexNachKlick = -2;
    int indexNachZug = -2;
    bool key6 = false;
    bool key3 = true;
    int keys = 0;
    std::string meldung;
    bool randKey = false;    // nach dem Zug ueber das Ende hinaus: Schluessel am letzten Bild
    int indexMehrfach = -2;
    int standMehrfach = -1;
    std::string meldungMehrfach;
};

void selbstwahlSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<SwStand>();
    add(tu("MT1811 selbstwahl: keine Sequenz, lradius, Segment um eine Sequenz, deren Bilder in keiner anderen liegen", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        ModellTab& t = mtab();
        t.rig = modell::Rig{};
        t.rigFuer.clear();
        t.griffWahl = -1;
        st->knochen = boneIndex(g_app->anim, "lradius");
        t.knochenWahl = st->knochen;
        t.kvWahl.clear();
        for (std::size_t i = 0; i < g_app->animList.size() && (st->seq < 0 || st->mehrfach < 0); ++i) {
            const AnimEntry& a = g_app->animList[i];
            if (a.numFrames < 16 || a.numFrames > 60) { continue; }
            bool allein = true;
            for (int f = a.firstFrame; f < a.firstFrame + a.numFrames && allein; ++f) { allein = modellZeitSequenzenAm(f) == 1; }
            if (allein && st->seq < 0) { st->seq = static_cast<int>(i); }
            if (st->mehrfach < 0 && modellZeitSequenzenAm(a.firstFrame + 2) > 1) { st->mehrfach = a.firstFrame + 2; }
        }
        g_app->animIndex = -1;
        g_app->animPlaying = false;
        if (st->seq >= 0) {
            st->erstes = g_app->animList[uz(st->seq)].firstFrame;
            st->n = g_app->animList[uz(st->seq)].numFrames;
            modellZeitSegmentSetzen(st->erstes, st->erstes + st->n - 1);   // genau die Bilder der Sequenz: die Spurleiste aendert ihren Massstab beim Waehlen nicht
        }
        g_app->modelDirty = true;
    }));
    add(pause(0.5));
    add(tu("MT1811 selbstwahl: Stand", [st] {
        st->standVor = mtab().dok.stand();
        melde("selbstwahl: Sequenz " + (st->seq >= 0 ? g_app->animList[uz(st->seq)].name : std::string("-")) + " ab " + std::to_string(st->erstes) + ", " + std::to_string(st->n) +
              " Bilder; Bild in mehreren Sequenzen: " + std::to_string(st->mehrfach) + "; " + lageText());
    }));
    add(klickAn("MT1811 selbstwahl: auf das gebackene Bild 3 der Sequenz", [st] { return ImVec2{skalaX(st->erstes + 3), schluesselY()}; }));
    add(pause(0.3));
    add(tu("MT1811 selbstwahl: nach dem Klick", [st] {
        for (const auto& w : mtab().kvWahl) { st->gewaehltOhne = st->gewaehltOhne || (w.knochen == st->knochen && w.bild == st->erstes + 3); }
        st->standNachKlick = mtab().dok.stand();
        st->indexNachKlick = g_app->animIndex;
    }));
    add(foto("mt_selbstwahl_vorher"));
    add(pruefe("MT1811 selbstwahl: ohne Sequenz waehlt der Klick das gebackene Bild und aendert nichts (keine Sequenz, Dokument gleich)",
               [st] { return st->seq >= 0 && st->gewaehltOhne && st->standNachKlick == st->standVor && st->indexNachKlick < 0; }));
    add(ziehen("ohne Sequenz den Schluessel von Bild 3 auf Bild 6", [st] { return ImVec2{skalaX(st->erstes + 3), schluesselY()}; },
               [st] { return ImVec2{skalaX(st->erstes + 6), schluesselY()}; }));
    add(pause(0.4));
    add(tu("MT1811 selbstwahl: nach dem Zug", [st] {
        st->indexNachZug = g_app->animIndex;
        st->key6 = hatKey(st->knochen, 6);
        st->key3 = hatKey(st->knochen, 3);
        st->keys = schluesselZahl(st->knochen);
        for (const std::string& z : g_app->statusLines) {
            if (z.find(g_app->animList[uz(std::max(st->seq, 0))].name) != std::string::npos) { st->meldung = z; }
        }
        melde("selbstwahl nach dem Zug: animIndex " + std::to_string(st->indexNachZug) + " (erwartet " + std::to_string(st->seq) + "), Schluessel " + std::to_string(st->keys) +
              ", 6 " + std::to_string(st->key6 ? 1 : 0) + ", 3 " + std::to_string(st->key3 ? 1 : 0) + ", Meldung '" + st->meldung + "'; " + lageText());
    }));
    add(foto("mt_selbstwahl_nachher"));
    add(pruefe("MT1811 selbstwahl: der erste Eingriff waehlt die Sequenz des Bilds selbst und sagt es in der Statuszeile",
               [st] { return st->seq >= 0 && st->indexNachZug == st->seq && !st->meldung.empty(); }));
    add(pruefe("MT1811 selbstwahl: der Eingriff laeuft dann wie mit gewaehlter Sequenz (Bilder zu Schluesseln, 3 auf 6 verschoben)",
               [st] { return st->keys == st->n - 1 && st->key6 && !st->key3; }));
    // ueber das Ende der Sequenz hinaus: klemmt am letzten Bild
    add(tu("MT1811 selbstwahl: Bilder zu Schluesseln zuruecknehmen, Segment weiter als die Sequenz", [st] {
        ModellTab& t = mtab();
        (void)t.dok.rueckgaengig();   // der eine Schritt: Bilder zu Schluesseln mit dem Verschieben
        t.kvWahl.clear();
        modellZeitSegmentSetzen(std::max(st->erstes - 2, 0), st->erstes + st->n + 6);
        g_app->modelDirty = true;
    }));
    add(pause(0.4));
    add(klickAn("MT1811 selbstwahl: auf das gebackene Bild vor dem letzten", [st] { return ImVec2{skalaX(st->erstes + st->n - 2), schluesselY()}; }));
    add(pause(0.2));
    add(ziehen("den Schluessel sechs Bilder nach rechts ueber das Ende der Sequenz hinaus", [st] { return ImVec2{skalaX(st->erstes + st->n - 2), schluesselY()}; },
               [st] { return ImVec2{skalaX(st->erstes + st->n + 4), schluesselY()}; }));
    add(pause(0.4));
    add(tu("MT1811 selbstwahl: am Rand?", [st] {
        const modell::RigSchicht* sch = schichtDer(gewaehlt());
        st->randKey = sch != nullptr && sch->hatSchluessel(st->knochen, st->erstes + st->n - 1) && !sch->hatSchluessel(st->knochen, st->erstes + st->n - 2);
        bool draussen = false;
        if (sch != nullptr && uz(st->knochen) < sch->knochen.size()) {
            for (const auto& k : sch->knochen[uz(st->knochen)]) { draussen = draussen || k.bild >= st->erstes + st->n || k.bild < st->erstes; }
        }
        st->randKey = st->randKey && !draussen;
        ModellTab& t = mtab();
        (void)t.dok.rueckgaengig();   // der eine Schritt: Bilder zu Schluesseln mit dem Verschieben
        t.kvWahl.clear();
        g_app->modelDirty = true;
    }));
    add(pruefe("MT1811 selbstwahl: Ziehen ueber die Grenze der Sequenz hinaus klemmt an der Grenze", [st] { return st->randKey; }));
    // ein Bild in mehreren Sequenzen: kein Eingriff, die Statuszeile sagt warum
    add(tu("MT1811 selbstwahl: keine Sequenz, Segment um ein Bild, das in mehreren Sequenzen liegt", [st] {
        g_app->animIndex = -1;
        mtab().kvWahl.clear();
        if (st->mehrfach >= 0) { modellZeitSegmentSetzen(std::max(st->mehrfach - 6, 0), st->mehrfach + 10); }
        g_app->modelDirty = true;
    }));
    add(pause(0.5));
    add(tu("MT1811 selbstwahl: Stand vor dem Versuch", [st] { st->standMehrfach = mtab().dok.stand(); }));
    add(klickAn("MT1811 selbstwahl: Rechtsklick auf das Bild", [st] { return ImVec2{skalaX(st->mehrfach), schluesselY()}; }, 1));
    add(pause(0.3));
    add(klickAn("MT1811 selbstwahl: Delete Key", [] {
        const Element* e = finde(tr(Str::MtKeyLoeschenHier), "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.3));
    add(tu("MT1811 selbstwahl: nach dem Versuch", [st] {
        st->indexMehrfach = g_app->animIndex;
        st->meldungMehrfach = mtab().meldung;
        melde("selbstwahl mehrere Sequenzen am Bild " + std::to_string(st->mehrfach) + ": animIndex " + std::to_string(st->indexMehrfach) + ", Meldung '" + st->meldungMehrfach + "'");
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    }));
    add(tu("MT1811 selbstwahl: Esc los", [] { ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false); }));
    add(pause(0.2));
    add(pruefeMitDaten("MT1811 selbstwahl: liegt das Bild in mehreren Sequenzen, geschieht nichts, und die Statuszeile sagt warum und was zu tun ist",
                       [st] { return st->mehrfach >= 0 ? std::string() : std::string("die animation.cfg hat kein Bild in mehreren Sequenzen"); },
                       [st] { return st->indexMehrfach < 0 && mtab().dok.stand() == st->standMehrfach && st->meldungMehrfach.find(std::to_string(st->mehrfach)) != std::string::npos; }));
    add(tu("MT1811 selbstwahl: Vorgabe", [] {
        modellZeitSegmentVorgabe();
        mtab().kvWahl.clear();
    }));
    add(pause(0.3));
}

// --- skinlod (Teil B): Skin und LODs sind zwei Gruppen ----------------------------------------------------------------------
// shank 18.11. mit einem Bild der Gruppe "Level of detail and skin" (Modell mit 1 LOD, zehn Knoepfe, Tabelle, Picmip und erst ganz
// unten der Skin): "warum hab ich level of details im skin? das brauch ich doch gar nicht..." - "es gibt kein level of detail sondern
// nur skins. LODS gibt es aber kein level of detail".
struct SlStand {
    int stufen = 0;
    std::string gruppen;
    bool skinDa = false;
    bool lodDa = false;
    bool skinOffen = false;
    bool lodOffen = true;
    std::string skinInfo;
    std::string lodInfo;
    int knoepfeViele = -1;
    bool autoViele = false;
    bool picmipInLod = false;
    bool picmipInSkin = false;
    bool lodZeileViele = false;   // C1b: die Zeile "LODs" in Check for the game nur mit mehreren LODs
    bool lodZeileEins = true;
    bool skinInSkin = false;
    int wahlGeklemmt = -1;
    int knoepfeEins = -1;
    bool autoEins = true;
    bool erzeugenEins = false;
    std::string gruppenEins;
    bool lodGruppeEins = true;   // C1: mit einem LOD gibt es die Gruppe nicht
    int zahlenEins = -1;
    bool zurueck = false;
    bool erzeugt = false;   // die LODs hat dieser Teil erzeugt
};

bool imKasten(const ui::RolloutProbe* g, const Element* e) { return g != nullptr && e != nullptr && g->kasten.Contains(e->rect); }

// wie viele Knoepfe mit dieser Beschriftung in der Gruppe stehen
int knoepfeIn(const ui::RolloutProbe* k, const std::string& text) {
    int n = 0;
    for (int i = 0; i < 6; ++i) {
        if (imKasten(k, finde(text, "mtrollouts", i, false))) { ++n; }
    }
    return n;
}

// fuer die Fotos: eine Gruppe oben ins Befehlsfeld (wie Blender ist der Eigenschaften-Editor klein - dort steht je Foto eine Gruppe)
Schritt gruppeObenSchritt(Str gruppe) {
    return tu(std::string("MT1811 skinlod: ") + tr(gruppe) + " oben ins Feld (Foto)", [gruppe] {
        const ui::RolloutProbe* k = ap3::feldGruppe(gruppe);
        ImGuiWindow* w = mbefoto::kindFenster("mtrollouts");
        if (k != nullptr && w != nullptr) { ImGui::SetScrollY(w, std::clamp(w->Scroll.y + k->kopf.Min.y - w->InnerRect.Min.y - 4.0F, 0.0F, w->ScrollMax.y)); }
    });
}

// eine Gruppe mit ihrem unteren Ende ins Befehlsfeld (wie Blender ist der Eigenschaften-Editor niedrig; unten stehen Picmip und die Knoepfe)
Schritt gruppeUntenSchritt(Str gruppe) {
    return tu(std::string("MT1811 skinlod: ") + tr(gruppe) + " mit dem unteren Ende ins Feld", [gruppe] {
        const ui::RolloutProbe* k = ap3::feldGruppe(gruppe);
        ImGuiWindow* w = mbefoto::kindFenster("mtrollouts");
        if (k != nullptr && w != nullptr) { ImGui::SetScrollY(w, std::clamp(w->Scroll.y + k->kasten.Max.y - w->InnerRect.Max.y + 4.0F, 0.0F, w->ScrollMax.y)); }
    });
}

void skinlodSchritte(std::vector<Schritt>& s, int modus) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<SlStand>();
    const std::string name = modus == 0 ? "max" : "blender";
    add(tu("MT1811 skinlod: " + name + ", Bereich Ansehen/Pruefen, Reiter des Bereichs", [st, modus] {
        modellBedienungSetzen(modus);
        mtab().bereich = ModellBereich::Ansehen;
        // die Figur des Laufs kann ein LOD haben (Movie Duels kyle): dann zuerst LODs erzeugen (Generate LODs), am Ende zurueck
        st->erzeugt = mtab().dok.inhalt().stufenZahl < 2 && modellLodErzeugen();
        mtab().lodWahl = 0;
        g_app->settings.modellFeldBreite = 0.0F;
        st->stufen = mtab().dok.inhalt().stufenZahl;
        if (ImGuiWindow* w = mbefoto::kindFenster("mtrollouts")) { ImGui::SetScrollY(w, 0.0F); }
    }));
    add(pause(0.8));
    add(tu("MT1811 skinlod: Gruppen", [st] {
        st->gruppen = ap3::feldGruppen();
        const ui::RolloutProbe* sk = ap3::feldGruppe(Str::MbRSkin);
        const ui::RolloutProbe* l = ap3::feldGruppe(Str::MbRLod);
        st->skinDa = sk != nullptr;
        st->lodDa = l != nullptr;
        if (sk != nullptr) {
            st->skinOffen = sk->offen;
            st->skinInfo = sk->kurzinfo;
        }
        if (l != nullptr) {
            st->lodOffen = l->offen;
            st->lodInfo = l->kurzinfo;
        }
        melde("skinlod: Gruppen " + st->gruppen + "; Skin offen " + std::to_string(st->skinOffen ? 1 : 0) + " '" + st->skinInfo + "', LODs offen " + std::to_string(st->lodOffen ? 1 : 0) + " '" +
              st->lodInfo + "'; das Modell hat " + std::to_string(st->stufen) + " LODs, " + std::to_string(g_app->modelSkins.size()) + " Skins");
    }));
    add(pruefe("MT1811 skinlod " + name + ": es heisst LODs und Skin (nicht Level of detail and skin)",
               [] { return std::string(tr(Str::MbRLod)) == "LODs" && std::string(tr(Str::MbRSkin)) == "Skin"; }));
    add(pruefe("MT1811 skinlod " + name + ": zwei Gruppen in dieser Reihenfolge - Skin, dann LODs",
               [st] { return st->skinDa && st->lodDa && st->gruppen.find(std::string(tr(Str::MbRSkin)) + "|" + tr(Str::MbRLod)) != std::string::npos; }));
    add(pruefe("MT1811 skinlod " + name + ": Skin ist ab Werk offen und nennt den gewaehlten Skin; LODs ist zu und nennt das LOD und die Zahl der LODs", [st] {
        char lod[64];
        std::snprintf(lod, sizeof lod, tr(Str::SlInfoLodVon), mtab().lodJetzt + 1, st->stufen);
        const bool skinName = g_app->modelSkinIndex >= 0 && uz(g_app->modelSkinIndex) < g_app->modelSkins.size() && st->skinInfo == g_app->modelSkins[uz(g_app->modelSkinIndex)];
        return st->stufen >= 2 && st->skinOffen && skinName && !st->lodOffen && st->lodInfo == lod;
    }));
    // Foto des Zustands ab Werk: Skin offen, LODs zu
    add(gruppeObenSchritt(Str::MbRSkin));
    add(pause(0.3));
    add(foto("mt_skinlod_ab_werk_" + name));
    add(tu("MT1811 skinlod: LODs aufklappen", [] { ui::rolloutZeigen(tr(Str::MbRLod)); }));
    add(pause(0.5));
    add(tu("MT1811 skinlod: Inhalt mit mehreren LODs", [st] {
        const ui::RolloutProbe* l = ap3::feldGruppe(Str::MbRLod);
        st->knoepfeViele = modellPr().lodKnoepfe;
        st->autoViele = imKasten(l, finde(tr(Str::MbLodAuto), "mtrollouts", 0, false));
        st->picmipInLod = imKasten(l, finde("0##pm", "mtrollouts", 0, false));
        st->lodZeileViele = ("|" + modellPr().pruefWerte).find(std::string("|") + tr(Str::PqPrLods) + "=") != std::string::npos;
        // C1: Picmip (Knoepfe 0 bis 3) steht in der Gruppe Skin - in LODs gibt es keinen Knopf ueber dem letzten LOD
        const bool elf = knoepfeIn(l, std::to_string(st->stufen + 1)) > (st->picmipInLod && st->stufen + 1 <= 3 ? 1 : 0);
        melde("skinlod mehrere LODs: Knoepfe " + std::to_string(st->knoepfeViele) + ", Auto " + std::to_string(st->autoViele ? 1 : 0) + ", Picmip in LODs " + std::to_string(st->picmipInLod ? 1 : 0) +
              ", Knopf ueber dem letzten LOD " + std::to_string(elf ? 1 : 0));
        if (elf) { st->knoepfeViele = 99; }
    }));
    // die Gruppe Skin mit ihrem unteren Ende ins Feld: dort steht Picmip (C1)
    add(gruppeUntenSchritt(Str::MbRSkin));
    add(pause(0.3));
    add(tu("MT1811 skinlod: Inhalt der Gruppe Skin", [st] {
        const ui::RolloutProbe* sk = ap3::feldGruppe(Str::MbRSkin);
        st->picmipInSkin = imKasten(sk, finde("0##pm", "mtrollouts", 0, false));
        st->skinInSkin = !g_app->modelSkins.empty() && imKasten(sk, finde(g_app->modelSkins.back(), "mtrollouts", 0, false));
        melde("skinlod Gruppe Skin: Picmip " + std::to_string(st->picmipInSkin ? 1 : 0) + ", Skins " + std::to_string(st->skinInSkin ? 1 : 0));
    }));
    add(foto("mt_skinlod_picmip_" + name));
    add(gruppeObenSchritt(Str::MbRSkin));
    add(pause(0.3));
    add(foto("mt_skinlod_skin_" + name));
    add(gruppeObenSchritt(Str::MbRLod));
    add(pause(0.3));
    add(foto("mt_skinlod_mehrere_" + name));
    add(pruefe("MT1811 skinlod " + name + ": ein Modell mit mehreren LODs zeigt Auto und genau so viele Knoepfe, wie es LODs hat", [st] { return st->stufen >= 2 && st->autoViele && st->knoepfeViele == st->stufen; }));
    add(pruefe("MT1811 skinlod " + name + ": die Skins und Picmip stehen in der Gruppe Skin, nicht in LODs", [st] { return st->skinInSkin && st->picmipInSkin && !st->picmipInLod; }));
    add(tu("MT1811 skinlod: eine Wahl ueber dem letzten LOD (wie aus einer aelteren Szene)", [] { mtab().lodWahl = 10; }));
    add(pause(0.4));
    add(tu("MT1811 skinlod: geklemmt?", [st] {
        st->wahlGeklemmt = mtab().lodWahl;
        mtab().lodWahl = 0;
    }));
    add(pruefe("MT1811 skinlod " + name + ": eine zu hohe Wahl steht sichtbar auf dem letzten vorhandenen LOD", [st] { return st->stufen >= 2 && st->wahlGeklemmt == st->stufen; }));
    // ein LOD: keine Knopfreihe, kein Auto - die Zahlen des LODs und "Generate LODs ..."
    add(tu("MT1811 skinlod: die LODs entfernen (ein Modell mit einem LOD)", [] { (void)modellLodEntfernen(); }));
    add(pause(0.6));
    add(tu("MT1811 skinlod: Gruppen mit einem LOD", [st] {
        st->gruppenEins = ap3::feldGruppen();
        st->lodGruppeEins = ap3::feldGruppe(Str::MbRLod) != nullptr;
        st->knoepfeEins = modellPr().lodKnoepfe;
        st->autoEins = finde(tr(Str::MbLodAuto), "mtrollouts", 0, false) != nullptr;
        st->lodZeileEins = ("|" + modellPr().pruefWerte).find(std::string("|") + tr(Str::PqPrLods) + "=") != std::string::npos;
        melde("skinlod ein LOD, Check for the game: " + modellPr().pruefWerte);
    }));
    // die Gruppe "Check for the game" mit ihrem unteren Ende ins Feld: dort stehen die Zahlen des Modells und der Knopf
    add(gruppeUntenSchritt(Str::MbRPruefen));
    add(pause(0.3));
    add(tu("MT1811 skinlod: Ende der Gruppe Check for the game mit einem LOD", [st] {
        const ui::RolloutProbe* m = ap3::feldGruppe(Str::MbRPruefen);
        st->erzeugenEins = imKasten(m, finde(tr(Str::LodZumWerkzeug), "mtrollouts", 0, false));
        st->zahlenEins = static_cast<int>(modellLod().probeZeilen.size());
        melde("skinlod ein LOD: Gruppen " + st->gruppenEins + "; Gruppe LODs " + std::to_string(st->lodGruppeEins ? 1 : 0) + ", Knoepfe " + std::to_string(st->knoepfeEins) + ", Auto " +
              std::to_string(st->autoEins ? 1 : 0) + ", Generate LODs in Check for the game " + std::to_string(st->erzeugenEins ? 1 : 0) + ", Zeilen der Zahlen " + std::to_string(st->zahlenEins) +
              ", LODs " + std::to_string(mtab().dok.inhalt().stufenZahl));
    }));
    add(foto("mt_skinlod_zahlen_" + name));
    // Foto: die Gruppe Skin mit Picmip und was ihr folgt - keine Gruppe LODs (wie Blender ist das Feld niedrig: das Ende der Gruppe)
    add(modus == 0 ? gruppeObenSchritt(Str::MbRSkin) : gruppeUntenSchritt(Str::MbRSkin));
    add(pause(0.3));
    add(foto("mt_skinlod_ein_lod_" + name));
    add(pruefe("MT1811 skinlod " + name + ": ein Modell mit einem LOD hat keine Gruppe LODs (kein Auto, keine Knoepfe)", [st] {
        return mtab().dok.inhalt().stufenZahl == 1 && !st->lodGruppeEins && ("|" + st->gruppenEins + "|").find(std::string("|") + tr(Str::MbRLod) + "|") == std::string::npos &&
               st->knoepfeEins == 0 && !st->autoEins;
    }));
    // C1b: bei einem LOD waehlt das Spiel nichts aus - die Zeile "LODs n (the game picks the LOD by distance)" steht nur mit mehreren
    add(pruefe("MT1811 skinlod " + name + ": Check for the game nennt die Zeile LODs mit mehreren LODs, mit einem LOD nicht", [st] { return st->lodZeileViele && !st->lodZeileEins; }));
    add(pruefe("MT1811 skinlod " + name + ": mit einem LOD stehen die Zahlen des Modells und Generate LODs am Ende der Gruppe Check for the game",
               [st] { return st->erzeugenEins && st->zahlenEins == 1; }));
    add(tu("MT1811 skinlod: die LODs wieder (Rueckgaengig)", [st] {
        st->zurueck = mtab().dok.rueckgaengig();
        mtab().lodWahl = 0;
        g_app->modelDirty = true;
    }));
    add(pause(0.5));
    add(pruefe("MT1811 skinlod " + name + ": Rueckgaengig bringt die LODs und ihre Knoepfe wieder", [st] { return st->zurueck && mtab().dok.inhalt().stufenZahl == st->stufen && modellPr().lodKnoepfe == st->stufen; }));
    // die Suche findet beide Gruppen - LODs auch unter den alten Woertern
    if (modus == 0) {
        add(pruefe("MT1811 skinlod: die Suchwoerter der Gruppe LODs nennen die alten Namen (Level of detail)", [] {
            std::string w = tr(Str::SlSuchLod);
            for (char& c : w) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            return w.find("level of detail") != std::string::npos;
        }));
    }
    add(gruppeObenSchritt(Str::MbRLod));
    add(pause(0.3));
    add(klickAn("MT1811 skinlod: LODs wieder zuklappen (Klick auf die Ueberschrift)", [] {
        const ui::RolloutProbe* l = ap3::feldGruppe(Str::MbRLod);
        return l != nullptr && l->offen ? l->kopf.GetCenter() : ImVec2{-50.0F, -50.0F};
    }));
    add(pause(0.3));
    add(tu("MT1811 skinlod: erzeugte LODs zuruecknehmen", [st] {
        if (st->erzeugt) { (void)mtab().dok.rueckgaengig(); }
        mtab().lodWahl = 0;
        g_app->modelDirty = true;
        if (ImGuiWindow* w = mbefoto::kindFenster("mtrollouts")) { ImGui::SetScrollY(w, 0.0F); }
    }));
    add(pause(0.4));
    add(pruefe("MT1811 skinlod " + name + ": ohne die erzeugten LODs ist die Gruppe LODs wieder weg",
               [st] { return !st->erzeugt || (mtab().dok.inhalt().stufenZahl == 1 && ap3::feldGruppe(Str::MbRLod) == nullptr); }));
}

// --- vergleich: dieselben Zustaende wie die Fotos vom laufenden 3ds Max 2027 -------------------------------------------------
void vergleichSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("MT1811 vergleich: keine Sequenz, lradius, Segment 0-100, Bild 20 (wie max_zeitleisten.png oben)", [] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        g_app->animIndex = -1;
        g_app->animPlaying = false;
        mtab().griffWahl = -1;
        mtab().knochenWahl = boneIndex(g_app->anim, "lradius");
        mtab().kvWahl.clear();
        modellZeitSegmentSetzen(0, 100);
        g_app->modelDirty = true;
    }));
    add(pause(0.4));
    add(tu("MT1811 vergleich: Bild 20", [] { modellZeitBildSetzen(20); }));
    add(pause(0.4));
    add(foto("mt_vergleich_segment_0_100"));
    add(tu("MT1811 vergleich: Segment 50-150, Bild 60 (wie max_zeitleisten.png unten), kein Knochen gewaehlt", [] {
        mtab().knochenWahl = -1;
        modellZeitSegmentSetzen(50, 150);
    }));
    add(pause(0.4));
    add(tu("MT1811 vergleich: Bild 60", [] { modellZeitBildSetzen(60); }));
    add(pause(0.4));
    add(foto("mt_vergleich_segment_50_150"));
    add(pruefe("MT1811 vergleich: Segment 50-150 an Bild 60 zeigt wie 3ds Max \"60 / 100\"", [] { return zp().schieberText == "60 / 100"; }));
    add(tu("MT1811 vergleich: ganze Datei, Bild 6380, lradius (wie max_zeitleiste_lang.png)", [] {
        mtab().knochenWahl = boneIndex(g_app->anim, "lradius");
        modellZeitSegmentVorgabe();
    }));
    add(pause(0.4));
    add(tu("MT1811 vergleich: Bild 6380", [] { modellZeitBildSetzen(std::min(6380, dateiLetztes())); }));
    add(pause(0.4));
    add(foto("mt_vergleich_ganze_datei"));
}

// --- blender: dieselbe Luecke im Bedienmodus wie Blender -------------------------------------------------------------------
struct BlStand {
    int letztes = 0;
    bool transportDa = false;
    bool feldDa = false;
    int feldBild = -1;
    int nachTippen = -1;
    int spielStart = -1;
    int spielBild = -1;
    bool spielte = false;
    int gebacken = 0;
    int teilstriche = 0;
    int nachSkala = -1;
};

void blenderSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<BlStand>();
    add(tu("MT1811 blender: wie Blender, Bereich Animation, keine Sequenz, lradius, Bild 300", [st] {
        modellBedienungSetzen(1);
        mtab().bereich = ModellBereich::Animation;
        g_app->animIndex = -1;
        modellZeitSegmentVorgabe();
        g_app->animFrame = std::min(300, dateiLetztes());
        g_app->animPlaying = false;
        g_app->modelDirty = true;
        mtab().knochenWahl = boneIndex(g_app->anim, "lradius");
        mtab().griffWahl = -1;
        mtab().kvWahl.clear();
        st->letztes = dateiLetztes();
    }));
    add(pause(0.6));
    add(tu("MT1811 blender: Lage", [st] {
        const Element* play = finde(tr(Str::ModelPlay), "", 0, false);
        st->transportDa = play != nullptr && !play->gesperrt && !zp().transportGesperrt;
        const Element* feld = finde("##mzbild", "", 0, false);
        st->feldDa = feld != nullptr && !feld->gesperrt && !zp().bildfeldGesperrt;
        st->feldBild = zp().bildfeldBild;
        st->gebacken = zp().gebacken;
        st->teilstriche = zp().teilstriche;
        melde("blender ohne Sequenz: " + lageText());
    }));
    add(foto("mt_blender_ohne_sequenz"));
    add(pruefe("MT1811 blender: ohne Sequenz sind Abspielen und das Feld Bild benutzbar, das Feld nennt das Bild der Ansicht",
               [st] { return st->transportDa && st->feldDa && st->feldBild == g_app->animFrame && zp().kopfBild == g_app->animFrame; }));
    add(pruefe("MT1811 blender: die Timeline zeigt ohne Sequenz Teilstriche und die gebackenen Bilder des gewaehlten Knochens", [st] { return st->teilstriche >= 2 && st->gebacken == st->letztes + 1; }));
    add(klickAn("MT1811 blender: ins Feld Bild", [] {
        const Element* e = finde("##mzbild", "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    // (am 18.11. einmal rot, ohne dass das Protokoll den Grund nannte: was vor und nach dem Tippen gilt, steht jetzt dort)
    add(tu("MT1811 blender: Feld aktiv?", [] {
        const ImGuiContext& g = *GImGui;
        melde("blender vor dem Tippen: aktives Element " + std::to_string(g.ActiveId != 0 ? 1 : 0) + ", Texteingabe " + std::to_string(g.IO.WantTextInput ? 1 : 0) + ", Fenster " +
              std::string(g.ActiveIdWindow != nullptr ? g.ActiveIdWindow->Name : "-") + ", Bild " + std::to_string(g_app->animFrame));
    }));
    add(tippeZahl("501"));
    add(pause(0.3));
    add(tu("MT1811 blender: Bild nach dem Tippen", [st] {
        st->nachTippen = g_app->animFrame;
        melde("blender nach dem Tippen: Bild " + std::to_string(g_app->animFrame) + ", Bildfeld " + std::to_string(zp().bildfeldBild) + ", aktives Element " + std::to_string(GImGui->ActiveId != 0 ? 1 : 0));
    }));
    add(pruefe("MT1811 blender: 501 im Feld Bild springt auf das GLA-Bild 500 (wie Blender ab 1)", [st] { return st->nachTippen == std::min(500, st->letztes); }));
    add(klickAn("MT1811 blender: in die Skala bei der Haelfte", [] {
        const ModellZeitProbe& p = zp();
        return ImVec2{std::floor((p.bildX0 + p.bildX1) * 0.5F), zahlenY()};
    }));
    add(pause(0.3));
    add(tu("MT1811 blender: Bild nach dem Klick in die Skala", [st] { st->nachSkala = g_app->animFrame; }));
    add(pruefe("MT1811 blender: ein Klick in die Skala setzt das Bild (Mitte der Datei)", [st] { return std::abs(st->nachSkala - st->letztes / 2) <= std::max(st->letztes / 100, 2); }));
    add(tu("MT1811 blender: Bild 200", [st] {
        g_app->animFrame = std::min(200, st->letztes);
        g_app->modelDirty = true;
        st->spielStart = g_app->animFrame;
    }));
    add(pause(0.2));
    add(klickAn("MT1811 blender: Abspielen", [] {
        const Element* e = finde(tr(Str::ModelPlay), "", 0, false);
        return e != nullptr ? e->rect.GetCenter() : ansichtMitte();
    }));
    add(pause(0.8));
    add(tu("MT1811 blender: laeuft es?", [st] {
        st->spielte = g_app->animPlaying;
        st->spielBild = g_app->animFrame;
        g_app->animPlaying = false;
    }));
    add(pause(0.2));
    add(pruefe("MT1811 blender: Abspielen laeuft ohne Sequenz ueber die Datei", [st] { return st->spielte && st->spielBild > st->spielStart; }));
    add(tu("MT1811 blender: zurueck wie 3ds Max", [] { modellBedienungSetzen(0); }));
    add(pause(0.4));
}

// --- ohne: ein Modell ohne Animation ---------------------------------------------------------------------------------------
void ohneSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto bilder = std::make_shared<int>(-1);
    add(tu("MT1811 ohne: die Animation des Modells wegnehmen (wie ein Modell ohne Skelett)", [bilder] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        g_app->anim = GlaAnimation{};
        g_app->animList.clear();
        g_app->animIndex = -1;
        g_app->animFrame = 0;
        g_app->animPlaying = false;
        mtab().knochenWahl = -1;
        mtab().griffWahl = -1;
        mtab().kvWahl.clear();
        g_app->modelDirty = true;
        *bilder = g_app->anim.bildZahl();
    }));
    add(pause(0.5));
    add(tu("MT1811 ohne: Lage", [] { melde("ohne Animation: " + lageText() + "; Tooltip '" + zp().schieberTip + "'"); }));
    add(foto("mt_ohne_animation"));
    add(pruefe("MT1811 ohne: ohne Animation ist der Zeitschieber grau, und sein Tooltip sagt warum", [bilder] {
        const Element* e = finde("##mzschieber", "", 0, false);
        return *bilder <= 1 && e != nullptr && e->gesperrt && zp().schieberGesperrt && zp().schieberTip.find(tr(Str::MtKeineAnimation)) != std::string::npos;
    }));
    add(pruefe("MT1811 ohne: Abspielknoepfe und Bildfeld sind dann ebenfalls grau", [] { return zp().transportGesperrt && zp().bildfeldGesperrt; }));
}

std::vector<Schritt> schritte(const char* nur) {
    std::vector<Schritt> s;
    const std::string n = nur != nullptr ? nur : "";
    if (n != "modelltab") { return s; }
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    int b = 2560;
    int h = 1440;
    float z = 1.5F;
    if (const char* f = std::getenv("BHED_MT1811_FENSTER")) { (void)std::sscanf(f, "%dx%d@%f", &b, &h, &z); }
    auto skala = std::make_shared<float>(1.0F);
    auto teiler = std::make_shared<float>(0.0F);
    auto bedienung = std::make_shared<int>(0);
    add(tu("MT1811: Fenster, Skript fuer den Test", [=] {
        *skala = g_app->uiScale;
        (void)platform::hauptfensterGroesse(b, h);
        g_app->uiScale = z;
        openScriptFromMemory("//Generated by BehavEd\nwait ( 1000.000 );\n", "mt1811.txt");
    }));
    add(pause(0.8));
    const char* modell = std::getenv("BHED_MT1811_MODELL");
    const std::string pfad = modell != nullptr && *modell != '\0' ? modell : "models/players/kyle/model.glm";
    for (Schritt& x : mb1::laden(pfad)) { add(std::move(x)); }
    add(tu("MT1811: Aufteilung wie neue Einstellungen", [=] {
        *teiler = g_app->settings.splitModel;
        *bedienung = g_app->settings.modellBedienung;
        g_app->settings.splitModel = Settings{}.splitModel;
        g_app->settings.modellFeldBreite = 0.0F;
        g_app->settings.modellAnzeigeUmzugGesehen = true;
        g_app->mtab.vierAnsichten = false;
        melde(g_app->modelPath + ", " + std::to_string(g_app->anim.bones.size()) + " Knochen, " + std::to_string(g_app->anim.bildZahl()) + " Bilder, " +
              std::to_string(g_app->animList.size()) + " Sequenzen, animIndex " + std::to_string(g_app->animIndex));
    }));
    add(pause(1.0));
    auto st = std::make_shared<Stand>();
    if (abschnitt("zustand")) { zustandSchritte(s, st); }
    if (abschnitt("ziehen")) {
        if (!abschnitt("zustand") || std::getenv("BHED_MT1811") != nullptr) {
            add(tu("MT1811: Knochen fuer ziehen", [st] {
                st->knochen = boneIndex(g_app->anim, "lradius");
                st->letztes = dateiLetztes();
            }));
        }
        ziehSchritte(s, st);
    }
    if (abschnitt("sequenz")) { sequenzSchritte(s, st); }
    if (abschnitt("segment")) { segmentSchritte(s); }
    if (abschnitt("menue")) { menueSchritte(s); }
    if (abschnitt("selbstwahl")) { selbstwahlSchritte(s); }
    if (abschnitt("vergleich")) { vergleichSchritte(s); }
    if (abschnitt("skinlod")) {
        skinlodSchritte(s, 0);
        skinlodSchritte(s, 1);
    }
    if (abschnitt("blender")) { blenderSchritte(s); }
    if (abschnitt("ohne")) { ohneSchritte(s); }   // nimmt die Animation weg - als letzter Teil
    add(tu("MT1811: zurueck", [=] {
        modellBedienungSetzen(*bedienung);
        g_app->settings.splitModel = *teiler;
        g_app->mtab.bereich = ModellBereich::Ansehen;
        g_app->uiScale = *skala;
        g_app->leftMode = 1;
        g_app->doc.markSaved();
    }));
    add(pause(0.3));
    return s;
}

}  // namespace mt1811
