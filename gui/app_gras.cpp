// app_gras.cpp - surfaceSprites in der Vorschau wie im Spiel (rc604)
//
// Gras, Buesche, Blumen und Regenspritzer: eine Shaderstufe mit
// `surfaceSprites` zeichnet die Engine NICHT als Schicht (tr_shade.cpp:1888
// MD, "continue"), sondern nach den anderen Stufen als viele kleine Vierecke
// auf jedem Dreieck der Flaeche (RB_DrawSurfaceSprites,
// tr_surfacesprites.cpp:1440). Die Rechnung steht in bhed/grasflaechen.h;
// hier kommen Karte, Bilder und Grafikkarte dazu:
//
//   - beim Laden (app.cpp, loadMapTextures) wird jede solche Stufe ein
//     eigener Textureintrag mit Eckenfarbe statt einer Schicht
//     (grasStufeLaden) - SQuickSprite (tr_quicksprite.cpp) bindet das Bild
//     der Stufe (R_BindAnimatedImage), setzt ihre stateBits (Mischart,
//     Alphatest, depthWrite), schaltet das Wegschneiden der Rueckseite ab
//     und nimmt als Farbe (licht, licht, licht, alpha) - rgbGen, alphaGen
//     und tcMod der Stufe gelten dabei NICHT;
//   - in jedem Bild baut baueGrasNetz die Vierecke aller Flaechen in
//     Reichweite, wie die Engine je Bild auf der CPU. Was nur von den Ecken
//     abhaengt (Stelle, Groesse, Spiegelung, Licht je Halm), rechnet es je
//     Flaeche EINMAL (gras::kandidaten) - das Ergebnis ist dasselbe, die
//     Zufallstabelle wird nur nicht in jedem Bild neu durchlaufen. Flaechen,
//     deren naechster Punkt weiter als fadeMax weg ist, und solche ganz
//     hinter der Kamera fallen vorher weg (die Engine laesst dort jedes
//     Dreieck an "a1 <= 0 && a2 <= 0 && a3 <= 0" fallen, :705 - dasselbe Bild).
#include "app_internal.h"
#include "bhed/grasflaechen.h"
#include "bhed/kampf.h"
#include "bhed/gpuskin.h"
#include "bhed/messpunkt.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace bhed::gui {

namespace {

struct GrasFlaeche {
    int shader = 0;                 // Platz in geo.shaders / textures.byShader
    std::uint32_t surface = 0;      // Nummer in geo.surfaces (fuer den Nebel)
    int nebel = -1;                 // dsurface_t.fogNum - tess.fogNum der Halme
    std::uint32_t firstIndex = 0;   // Abschnitt im Netz der Welt (BspMesh::Run)
    std::uint32_t numIndexes = 0;
    float mins[3]{};
    float maxs[3]{};
    // je Stufe (App::grasStufen[shader]) die festen Halme; erst gebaut,
    // wenn die Flaeche zum ersten Mal in Reichweite kommt.
    std::vector<std::vector<gras::Kandidat>> kandidaten;
    std::vector<char> gebaut;
    // Ein Patch: die Dreiecke der ENGINE (R_SubdividePatchToGrid, je Bild
    // RB_SurfaceGrid mit LOD), nicht die, mit denen behaved zeichnet.
    bool patch = false;
    gras::PatchGitter gitter;
    std::vector<int> lodSpalten;
    std::vector<int> lodZeilen;
    std::vector<gras::Ecke> dreiecke;   // je drei Ecken
};

struct GrasStand {
    const std::uint32_t* idx = nullptr;
    std::size_t nIdx = 0;
    int stand = -1;
    std::vector<GrasFlaeche> flaechen;
};
std::string g_grasZielShader;   // Selbsttest: Shader der gefundenen Flaeche
float g_grasWindTempo = 0.0F;   // Selbsttest: curWindSpeed des letzten Baus der Vorschau (auch grasNetzProbe)
int g_grasPatchZahl = 0;        // Patches mit Halmen beim letzten Bau

// Die Ecke i des Netzes als Ecke von tess: xyz, normal[2] und die BLAUE
// Eckenfarbe (input->vertexColors[..][2], :649).
gras::Ecke ecke(const BspVertex& v) {
    gras::Ecke e;
    for (int k = 0; k < 3; ++k) { e.xyz[k] = v.xyz[k]; }
    e.normalZ = v.normal[2];
    e.licht = static_cast<float>(v.colour[2]);
    return e;
}

// Die Flaechen eines Netzes mit surfaceSprites-Stufen - die Welt oder ein
// Brush-Modell (rc605, brushMeshes: Ecken im Raum des Modells).
void flaechenAus(const GrasQuelle& gq, const BspMesh& m, std::vector<GrasFlaeche>& aus) {
    const std::vector<std::vector<App::GrasStufe>>& grasStufen = *gq.stufen;
    const BspGeometry& geo = *gq.geo;
    for (const BspMesh::Batch& b : m.batches) {
        if (b.shader < 0 || static_cast<std::size_t>(b.shader) >= grasStufen.size() ||
            grasStufen[static_cast<std::size_t>(b.shader)].empty()) {
            continue;
        }
        const std::size_t stufen = grasStufen[static_cast<std::size_t>(b.shader)].size();
        const std::uint32_t ende = std::min<std::uint32_t>(b.firstRun + b.numRuns, static_cast<std::uint32_t>(m.runs.size()));
        for (std::uint32_t r = b.firstRun; r < ende; ++r) {
            const BspMesh::Run& run = m.runs[r];
            if (run.numIndexes < 3U || static_cast<std::size_t>(run.firstIndex) + run.numIndexes > m.indexes.size()) {
                continue;
            }
            GrasFlaeche f;
            f.shader = b.shader;
            f.surface = run.surface;
            if (run.surface < geo.surfaces.size()) { f.nebel = geo.surfaces[run.surface].fog; }
            f.firstIndex = run.firstIndex;
            f.numIndexes = run.numIndexes;
            for (int k = 0; k < 3; ++k) {
                f.mins[k] = 1.0e30F;
                f.maxs[k] = -1.0e30F;
            }
            for (std::uint32_t i = 0; i < run.numIndexes; ++i) {
                const std::uint32_t vi = m.indexes[run.firstIndex + i];
                if (vi >= m.verts.size()) { continue; }
                for (int k = 0; k < 3; ++k) {
                    f.mins[k] = std::min(f.mins[k], m.verts[vi].xyz[k]);
                    f.maxs[k] = std::max(f.maxs[k], m.verts[vi].xyz[k]);
                }
            }
            f.kandidaten.resize(stufen);
            f.gebaut.assign(stufen, 0);
            if (run.surface < geo.surfaces.size()) {
                const BspSurface& bs = geo.surfaces[run.surface];
                if (bs.type == BspSurface::Type::Patch && bs.firstVert >= 0 &&
                    static_cast<std::size_t>(bs.firstVert) + static_cast<std::size_t>(bs.numVerts) <=
                        geo.verts.size() &&
                    bs.patchWidth * bs.patchHeight == bs.numVerts) {
                    // ParseMesh (tr_bsp.cpp MD): die Kontrollpunkte, dann
                    // R_SubdividePatchToGrid; lodOrigin/lodRadius aus
                    // lightmapVecs[0..1].
                    std::vector<gras::PatchPunkt> pp(static_cast<std::size_t>(bs.numVerts));
                    for (int k = 0; k < bs.numVerts; ++k) {
                        const BspVertex& v = geo.verts[static_cast<std::size_t>(bs.firstVert + k)];
                        gras::PatchPunkt& q = pp[static_cast<std::size_t>(k)];
                        for (int c = 0; c < 3; ++c) {
                            q.xyz[c] = v.xyz[c];
                            q.normal[c] = v.normal[c];
                        }
                        for (int c = 0; c < 4; ++c) { q.farbe[c] = v.colour[c]; }
                    }
                    f.gitter = gras::unterteilePatch(bs.patchWidth, bs.patchHeight, pp.data());
                    if (f.gitter.breite >= 2 && f.gitter.hoehe >= 2) {
                        f.patch = true;
                        float b1[3];
                        for (int k = 0; k < 3; ++k) {
                            b1[k] = bs.patchLod[0][k] + bs.patchLod[1][k];
                            f.gitter.lodMitte[k] = b1[k] * 0.5F;
                            f.mins[k] = std::min(f.mins[k], f.gitter.mins[k]);
                            f.maxs[k] = std::max(f.maxs[k], f.gitter.maxs[k]);
                        }
                        const float d[3] = {bs.patchLod[0][0] - f.gitter.lodMitte[0],
                                            bs.patchLod[0][1] - f.gitter.lodMitte[1],
                                            bs.patchLod[0][2] - f.gitter.lodMitte[2]};
                        f.gitter.lodRadius = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                    }
                }
            }
            aus.push_back(std::move(f));
        }
    }
}

void flaechenBauen(const GrasQuelle& gq, GrasStand& gras) {
    const BspMesh& m = *gq.welt;
    if (gras.idx == m.indexes.data() && gras.nIdx == m.indexes.size() && gras.stand == gq.stand) {
        return;
    }
    gras = GrasStand{};
    gras.idx = m.indexes.data();
    gras.nIdx = m.indexes.size();
    gras.stand = gq.stand;
    flaechenAus(gq, m, gras.flaechen);
}

// --- rc605: surfaceSprites auf Brush-Modellen -------------------------------
//
// RB_DrawSurfaceSprites laeuft fuer JEDE Flaeche, die tess fuellt - auch fuer
// die eines Brush-Modells (func_wall, func_door ...), dort mit tess.xyz im Raum
// des Modells. Fuer eine Entity rechnet es Auge und Blickachsen in diesen Raum
// um (tr_surfacesprites.cpp:1471-1489 OpenJK: ssViewOrigin =
// backEnd.ori.viewOrigin, ssViewRight/ssViewUp = R_WorldNormalToEntity der
// viewParms-Achsen); ssfwdvector/ssrightvectors (R_SurfaceSpriteFrameUpdate,
// :163-183) und der Wind bleiben die der Welt. Gezeichnet wird mit der Stellung
// der Entity - hier die Ecken der Vierecke mit der Mover-Matrix in die Welt.
// Sichtbar nur, solange das Modell gezeichnet wird (EF_NODRAW/START_OFF:
// gar nicht im Bild, also auch keine Halme).
struct BrushGras {
    const std::uint32_t* idx = nullptr;
    std::size_t nIdx = 0;
    int stand = -1;
    std::vector<GrasFlaeche> flaechen;
};
// rc608 Teil 13c: je Quelle (Vorschau, Spielbild des Karten-Editors) ein eigener Zwischenspeicher der Flaechen.
struct GrasSatz {
    GrasStand welt;
    std::unordered_map<int, BrushGras> brush;
    gras::WindVerlauf wind;   // GRAS: R_SurfaceSpriteFrameUpdate Bild fuer Bild (bhed/grasflaechen.h)
};
GrasSatz g_grasVorschau;
GrasSatz g_grasEditor;
std::vector<MoverDraw> g_grasBrushStand;   // die Brush-Modelle dieses Bildes der Vorschau (baueGrasNetz)
std::vector<ActorDraw> g_grasFigurStand;   // GRAS: die Figuren dieses Bildes der Vorschau (baueGrasNetz, RB_GrassGatherPushers)
int g_grasDrueckerZahl = 0;                // Selbsttest: grass_num_pushers des letzten Bildes der Vorschau
int g_grasDrueckerLetzt = 0;               // Selbsttest: dasselbe fuer den letzten Bau ueberhaupt (grasNetzProbe)
std::vector<gras::WellenEreignis> g_grasWellenTest;   // Selbsttest: Wellen-Ereignisse dazu (grasWelleTest)
int g_grasWellenZahl = 0;                  // Selbsttest: grass_num_waves des letzten Baus der Vorschau (auch grasNetzProbe)

// GRAS Teil 3: CG_GrassForceWave (cg_players.cpp:5141-5183 MD9) fuer die Machtstoesse der Szene (KAMPF a3,
// KampfPlan::stossBild = ps.powerups[PW_FORCE_PUSH] von/bis). cgame sieht den Stoss im ersten Clientbild ab dem Denkbild,
// das ihn setzte (wie die Brechung in app_macht.cpp); eine Welle gibt es nur an der Flanke - laeuft der vorige Stoss
// derselben Figur im Clientbild davor noch, nicht (pushWasOn). Ort: lerpOrigin der Figur in diesem Bild, Richtung:
// AngleVectors(ps.viewangles) - die Vorschau kennt den Blick als Winkel der Figur. Typ 0, Reichweite 640 (FP_PULL und
// Repulse kennt die Szene noch nicht). Reihenfolge wie die Aufrufe von CG_Player: der Spieler zuerst, dann nach Nummer.
std::vector<gras::WellenEreignis> szenenWellen() {
    static std::uint64_t stand = 0;
    static std::vector<gras::WellenEreignis> merk;
    std::uint64_t h = 0xCBF29CE484222325ULL ^ static_cast<std::uint64_t>(g_app->scene.actors.size());
    for (const Actor& a : g_app->scene.actors) {
        h ^= static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(a.kampf.get()));
        h *= 0x100000001B3ULL;
    }
    if (h == stand) { return merk; }
    stand = h;
    merk.clear();
    constexpr double kClientMs = 8.0;   // com_maxfps 125
    const auto ersterClient = [](double ab) { return std::ceil(ab / kClientMs - 1.0e-9) * kClientMs; };
    std::vector<std::size_t> folge;
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        if (g_app->scene.actors[ai].echterSpieler) {
            folge.insert(folge.begin(), ai);
        } else {
            folge.push_back(ai);
        }
    }
    for (const std::size_t ai : folge) {
        const Actor& a = g_app->scene.actors[ai];
        if (!a.kampf || a.kampf->stossBild.empty()) { continue; }
        const std::vector<std::pair<double, double>>& sb = a.kampf->stossBild;
        for (std::size_t k = 0; k < sb.size(); ++k) {
            const double t0 = ersterClient(sb[k].first);
            if (!(sb[k].second > t0)) { continue; }   // powerups > cg.time
            if (k > 0) {
                const double t1 = ersterClient(sb[k - 1].first);
                if (t1 <= t0 - kClientMs && sb[k - 1].second > t0 - kClientMs) { continue; }   // lief noch: keine Flanke
            }
            const ActorState st = a.at(t0);
            const float ang[3] = {st.angles[0], st.angles[1], 0.0F};
            constexpr float kMpi = 3.14159265358979323846F;   // AngleVectors (q_math.c:1314)
            const float zuBogen = kMpi * 2 / 360;
            const float sy = std::sin(ang[1] * zuBogen);
            const float cy = std::cos(ang[1] * zuBogen);
            const float sp = std::sin(ang[0] * zuBogen);
            const float cp = std::cos(ang[0] * zuBogen);
            const float fwd[3] = {cp * cy, cp * sy, -sp};
            gras::WellenEreignis e;
            e.befehl = gras::wellenBefehl(static_cast<int>(t0), st.pos, fwd, 0, 640.0F);
            e.ausgefuehrt = static_cast<int>(t0 + kClientMs);   // Cbuf_Execute im naechsten Clientbild
            merk.push_back(e);
        }
    }
    return merk;
}

// Die Ereignisse nach der Zeit der Ausfuehrung (dazu die des Selbsttests).
std::vector<gras::WellenEreignis> grasWellenEreignisse() {
    std::vector<gras::WellenEreignis> ev = szenenWellen();
    ev.insert(ev.end(), g_grasWellenTest.begin(), g_grasWellenTest.end());
    std::stable_sort(ev.begin(), ev.end(),
                     [](const gras::WellenEreignis& a, const gras::WellenEreignis& b) { return a.ausgefuehrt < b.ausgefuehrt; });
    return ev;
}

BrushGras* brushFlaechen(const GrasQuelle& gq, GrasSatz& satz, int nr) {
    const auto netz = gq.brushNetze->find(nr);
    if (netz == gq.brushNetze->end()) { return nullptr; }
    const BspMesh& m = netz->second;
    BrushGras& bg = satz.brush[nr];
    if (bg.idx != m.indexes.data() || bg.nIdx != m.indexes.size() || bg.stand != gq.stand) {
        bg = BrushGras{};
        bg.idx = m.indexes.data();
        bg.nIdx = m.indexes.size();
        bg.stand = gq.stand;
        flaechenAus(gq, m, bg.flaechen);
    }
    return &bg;
}

// Abstand vom Auge zum naechsten Punkt des Kastens.
float kastenAbstand(const float* auge, const float* mins, const float* maxs) {
    float d2 = 0.0F;
    for (int k = 0; k < 3; ++k) {
        float d = 0.0F;
        if (auge[k] < mins[k]) { d = mins[k] - auge[k]; }
        else if (auge[k] > maxs[k]) { d = auge[k] - maxs[k]; }
        d2 += d * d;
    }
    return std::sqrt(d2);
}

// Wie weit ein Halm hoechstens aus dem Kasten seiner Flaeche ragt.
float halmUeberstand(const SurfaceSprite& ss) {
    const float h = ss.height * (1.0F + ss.variance[1]) * (1.0F + ss.fxGrow[1]) * (1.0F + std::fabs(ss.vertSkew) * 2.0F);
    const float w = ss.width * (1.0F + ss.variance[0]) * (1.0F + ss.fxGrow[0]) * (1.0F + std::fabs(ss.fadeScale));
    return h * (1.0F + ss.wind + ss.windIdle) + w + 2.0F;
}

// Die Quelle der Vorschau: Welt, Bilder und Brush-Modelle von g_app, die Zeit der Zeitleiste, Regen und Wind ihres Wetters.
GrasQuelle vorschauGrasQuelle() {
    GrasQuelle gq;
    gq.welt = &g_app->mesh;
    gq.geo = &g_app->geo;
    gq.stufen = &g_app->grasStufen;
    gq.stand = g_app->grasStand;
    gq.brushNetze = &g_app->brushMeshes;
    gq.brushStand = &g_grasBrushStand;
    gq.ms = g_app->playMs;
    gq.regnet = wetterFuerGras(gq.wind);
    gq.figuren = &g_grasFigurStand;
    gq.biegen = regelwerkMovieDuels();   // RB_GrassBend gibt es nur im Renderer von Movie Duels
    return gq;
}

}  // namespace

bool grasBiegenAus() {
    static const bool aus = [] {
        const char* e = std::getenv("BHED_GRAS_BIEGEN");
        return e != nullptr && std::string(e) == "0";
    }();
    return aus;
}

float grasWindTempo() { return g_grasWindTempo; }
int grasDrueckerZahl() { return g_grasDrueckerZahl; }
int grasWellenZahl() { return g_grasWellenZahl; }
int grasSzenenWellen(int* ersteMs) {
    const std::vector<gras::WellenEreignis> ev = szenenWellen();
    if (ersteMs != nullptr) { *ersteMs = ev.empty() ? -1 : ev.front().befehl.zeit; }
    return static_cast<int>(ev.size());
}

void grasWelleTest(int cgZeit, const float ort[3], const float blick[3], int typ, float reichweite) {
    if (typ < 0) {
        g_grasWellenTest.clear();
        return;
    }
    gras::WellenEreignis e;
    e.befehl = gras::wellenBefehl(cgZeit, ort, blick, typ, reichweite);
    e.ausgefuehrt = cgZeit + 8;   // Cbuf_Execute im naechsten Clientbild (com_maxfps 125)
    g_grasWellenTest.push_back(e);
}

void grasStufeLaden(const ShaderInfo& info, const ShaderInfo::Stage& st, std::size_t stufenNr, const std::string& name,
                    std::size_t shaderNr, const GrasStufenZiel& ziel) {
    // tr_shade.cpp:2149 MD - nur Stufe 1 .. numUnfoggedPasses-1 wird als
    // Bilder gezeichnet; an Platz 0 gar nicht (auch nicht als Schicht).
    if (stufenNr < 1U) { return; }
    TextureSet::Tex huelle;
    // rc608 Teil 13c: in den Satz, in den loadMapTextures gerade laedt (ladeSatz).
    TextureSet& satz = ladeSatz();
    const std::size_t vorher = satz.byShader.size();
    zusatzstufeLaden(info, st, name, huelle);
    if (huelle.extraStages.empty()) { return; }
    // SQuickSprite: Eckenfarbe (licht, licht, licht, alpha), kein rgbGen,
    // alphaGen oder tcMod der Stufe, beide Seiten (qglDisable(GL_CULL_FACE),
    // tr_quicksprite.cpp StartGroup). Fuer alle Bilder einer animMap.
    for (std::size_t k = vorher; k < satz.byShader.size(); ++k) {
        TextureSet::Tex& z = satz.byShader[k];
        z.rgbVertex = true;
        for (float& c : z.rgbConst) { c = -1.0F; }
        z.rgbWave = Wave{};
        z.alphaGen = AlphaGen::Vertex;
        z.alphaWave = Wave{};
        z.alphaConst = -1.0F;
        z.numTexMods = 0;
        z.texGen = TexGen::Base;
        z.cull = CullMode::Two;
        z.glow = false;
        z.deformWave = Wave{};
        z.deformSpread = 0.0F;
        z.deform2 = DeformZusatz{};
        z.autosprite = false;
        z.lightmapStufe = false;
        z.portalWeite = 0.0F;
    }
    std::vector<std::vector<App::GrasStufe>>& stufen = ziel.stufen != nullptr ? *ziel.stufen : g_app->grasStufen;
    if (shaderNr >= stufen.size()) { stufen.resize(shaderNr + 1U); }
    App::GrasStufe gs;
    gs.platz = huelle.extraStages[0];
    gs.ss = st.ss;
    gs.stufenNr = stufenNr;
    // :1461 - GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE: additiv, Licht statt Alpha
    gs.additiv = (st.srcFactor == BlendFactor::One && st.dstFactor == BlendFactor::One);
    stufen[shaderNr].push_back(gs);
    ++(ziel.stand != nullptr ? *ziel.stand : g_app->grasStand);
}

namespace {

// Die Halme fuer EINE Sicht - RB_DrawSurfaceSprites rechnet mit den
// viewParms des Bildes, das gerade entsteht (auch Kameravorschau und
// Himmelsportal sind eigene Sichten).
void baueGras(const GrasQuelle& gq, const Camera& cam, float reichweite, BspMesh& netz, int& vierecke, int& flaechenZahl) {
    BHED_MESS("Gras");
    // GRAS Teil 3: der Stand der Wellen zu dieser Zeit (auch gezaehlt, wenn gar kein Gras da ist - Selbsttest)
    gras::WellenStand wellen;
    if (gq.biegen && !grasBiegenAus()) { wellen = gras::wellenZu(grasWellenEreignisse(), static_cast<int>(std::max(0.0, gq.ms))); }
    if (!gq.editor) { g_grasWellenZahl = wellen.zahl; }
    netz.verts.clear();
    netz.indexes.clear();
    netz.batches.clear();
    netz.runs.clear();
    vierecke = 0;
    flaechenZahl = 0;
    g_grasPatchZahl = 0;
    if (!g_app->zeigeGras || gq.stufen == nullptr || gq.stufen->empty() || gq.welt == nullptr || gq.welt->indexes.empty()) { return; }
    GrasSatz& satz = gq.editor ? g_grasEditor : g_grasVorschau;
    flaechenBauen(gq, satz.welt);
    if (satz.welt.flaechen.empty()) { return; }

    // R_SurfaceSpriteFrameUpdate (:106) und RB_DrawSurfaceSprites (:1471)
    gras::Rahmen r;
    float rechts[3];
    float vorn[3];
    cam.right(rechts);
    cam.up(r.oben);
    cam.forward(vorn);
    for (int k = 0; k < 3; ++k) {
        r.auge[k] = cam.pos[k];
        r.links[k] = -rechts[k];   // ori.axis[1] zeigt nach links
    }
    r.reichweite = reichweite;
    r.zeitMs = static_cast<int>(std::max(0.0, gq.ms));
    const float* wind = gq.wind;          // R_IsRaining, Wetterzonen
    r.wetter = gq.regnet ? 1.0F : 0.0F;   // :188-195 (r_surfaceWeather 0)
    {
        const float tempo = std::sqrt(wind[0] * wind[0] + wind[1] * wind[1] + wind[2] * wind[2]);
        const float x[3] = {1.0F, 0.0F, 0.0F};   // mGlobalWindDirection ohne Wind
        const float d[3] = {tempo > 0.0F ? wind[0] / tempo : x[0], tempo > 0.0F ? wind[1] / tempo : x[1],
                            tempo > 0.0F ? wind[2] / tempo : x[2]};
        if (grasBiegenAus()) {
            gras::windSetzen(tempo > 0.0F ? tempo : 0.0F, d, r);   // Rot-Schalter: der eingeschwungene Wind von vorher
        } else {
            // GRAS: der Wind Bild fuer Bild wie R_SurfaceSpriteFrameUpdate (Daempfung mit Schwelle, Boeen)
            gras::windAus(satz.wind.zu(r.zeitMs, tempo > 0.0F ? tempo : 0.0F, d), r);
        }
        if (!gq.editor) { g_grasWindTempo = r.windTempo; }
    }
    gras::rahmenFertig(r);
    // GRAS: RB_GrassBend (tr_surfacesprites.cpp:820-913 MD9) mit r_grassWind, r_grassPush und r_grassPushRadius "1"
    // (tr_init.cpp:1766-1768). Die Figuren: RB_GrassGatherPushers (:688-764) ueber die Ghoul2-Modelle dieses Bildes in der
    // Reihenfolge von refdef.entities (cgame: erst der Spieler, dann nach Nummer), Ursprung des refEntity wie CG_Player
    // (cg_players.cpp:17271-17274 MD9: + 24 * (modelScale[2] - 1)).
    float drueckerAlle[gras::kDrueckerMax][4]{};
    float drueckerLokal[gras::kDrueckerMax][4]{};
    int drueckerZahl = 0;
    if (gq.biegen && !grasBiegenAus()) {
        r.wiegen = 1.0F;
        r.druck = 1.0F;
        if (gq.figuren != nullptr) {
            float abstaende[gras::kDrueckerMax]{};
            const auto dazu = [&](const ActorDraw& a) {
                float o[3] = {a.pos[0], a.pos[1], a.pos[2]};
                if (a.skala[2] != 0.0F && a.skala[2] != 1.0F) { o[2] += 24 * (a.skala[2] - 1); }
                gras::drueckerDazu(o, a.skala[0], r.auge, 1.0F, drueckerAlle, abstaende, drueckerZahl);
            };
            const auto spieler = [](const ActorDraw& a) {
                return a.figur >= 0 && static_cast<std::size_t>(a.figur) < g_app->scene.actors.size() &&
                       g_app->scene.actors[static_cast<std::size_t>(a.figur)].echterSpieler;
            };
            for (const ActorDraw& a : *gq.figuren) {
                if (spieler(a)) { dazu(a); }
            }
            for (const ActorDraw& a : *gq.figuren) {
                if (!spieler(a)) { dazu(a); }
            }
        }
    }
    if (!gq.editor && &netz == &g_app->grasNetz) { g_grasDrueckerZahl = drueckerZahl; }
    g_grasDrueckerLetzt = drueckerZahl;
    // GRAS Teil 3: die Wellen (r_grassForceWave "1", tr_init.cpp:1769 MD9) - oben aus den Ereignissen bis zu dieser Zeit
    const gras::Welle* wellenLokal[gras::kWellenMax]{};
    if (wellen.zahl > 0) { r.wellenStaerke = 1.0F; }

    // Je Bild (Textureintrag) ein Zeichenaufruf, wie SQuickSprite je Stufe.
    // Schluessel: Platz und Nebel - je Nebel ein Abschnitt (Run) mit einer
    // Flaeche dieses Nebels, damit zeichneNebel die Halme einfaerbt.
    struct Gruppe {
        std::vector<gras::Quad> quads;
        std::uint32_t flaeche = 0;
    };
    std::unordered_map<long long, Gruppe> jePlatz;
    std::unordered_set<int> additivPlatz;
    std::vector<gras::Quad> quads;
    std::vector<int> lodSp;
    std::vector<int> lodZe;
    int brushQuads = 0;
    double brushZ = 0.0;
    // Eine Flaeche: m ihr Netz, rr/vornL Auge und Achsen in ihrem Raum, welt
    // die Matrix Modell -> Welt (nullptr: die Welt selbst).
    const auto flaeche = [&](GrasFlaeche& f, const BspMesh& m, const gras::Rahmen& rr, const float* vornL,
                             const float* welt) {
        const std::vector<App::GrasStufe>& stufen = (*gq.stufen)[static_cast<std::size_t>(f.shader)];
        bool etwas = false;
        for (std::size_t si = 0; si < stufen.size() && si < f.kandidaten.size(); ++si) {
            const App::GrasStufe& gs = stufen[si];
            if (!gras::stufeZeichnet(gs.ss, gs.stufenNr, rr.wetter)) { continue; }
            // Ausser Reichweite: jede Ecke hat alpha <= 0 (:705, :1316).
            if (kastenAbstand(rr.auge, f.mins, f.maxs) >= gras::reichweite(gs.ss, rr)) { continue; }
            // Ganz hinter der Kamera (Halme eingerechnet): unsichtbar.
            {
                const float rand = halmUeberstand(gs.ss);
                float naechst = -1.0e30F;
                for (int c = 0; c < 8; ++c) {
                    const float p[3] = {((c & 1) != 0 ? f.maxs[0] : f.mins[0]) - rr.auge[0],
                                        ((c & 2) != 0 ? f.maxs[1] : f.mins[1]) - rr.auge[1],
                                        ((c & 4) != 0 ? f.maxs[2] : f.mins[2]) - rr.auge[2]};
                    naechst = std::max(naechst, p[0] * vornL[0] + p[1] * vornL[1] + p[2] * vornL[2]);
                }
                if (naechst < -rand) { continue; }
            }
            quads.clear();
            if (f.patch) {
                // RB_SurfaceGrid: welche Zeilen und Spalten bei dieser Sicht.
                // Aendert sich das, liegen die Halme anders - wie im Spiel.
                gras::gitterLod(f.gitter, rr.auge, vornL, lodSp, lodZe);
                if (lodSp != f.lodSpalten || lodZe != f.lodZeilen || f.dreiecke.empty()) {
                    f.lodSpalten = lodSp;
                    f.lodZeilen = lodZe;
                    f.dreiecke.clear();
                    gras::gitterDreiecke(f.gitter, lodSp, lodZe, f.dreiecke);
                    for (std::size_t k = 0; k < f.gebaut.size(); ++k) {
                        f.gebaut[k] = 0;
                        f.kandidaten[k].clear();
                    }
                }
            }
            // Die Dreiecke der Flaeche: beim Patch die der Engine, sonst die
            // der Karte (dieselben Ecken in derselben Reihenfolge wie tess).
            const std::size_t dreieckZahl = f.patch ? f.dreiecke.size() / 3U : f.numIndexes / 3U;
            const auto dreieckAt = [&](std::size_t n, gras::Ecke e[3]) {
                for (int k = 0; k < 3; ++k) {
                    e[k] = f.patch ? f.dreiecke[n * 3U + static_cast<std::size_t>(k)]
                                   : ecke(m.verts[m.indexes[f.firstIndex + n * 3U + static_cast<std::size_t>(k)]]);
                }
            };
            const bool effekt = (gs.ss.typ == 3 || gs.ss.typ == 4);
            if (!effekt && f.gebaut[si] == 0) {
                for (std::size_t n = 0; n < dreieckZahl; ++n) {
                    gras::Ecke e[3];
                    dreieckAt(n, e);
                    gras::kandidaten(gs.ss, e, f.kandidaten[si]);
                }
                f.gebaut[si] = 1;
            }
            if (effekt) {
                for (std::size_t n = 0; n < dreieckZahl; ++n) {
                    gras::Ecke e[3];
                    dreieckAt(n, e);
                    gras::effektDreieck(gs.ss, e, rr, gs.additiv, quads);
                }
            } else {
                gras::zeichneKandidaten(gs.ss, f.kandidaten[si].data(), f.kandidaten[si].size(), rr, gs.additiv, quads);
            }
            if (!quads.empty()) {
                if (gs.additiv) { additivPlatz.insert(gs.platz); }
                const long long schluessel = (static_cast<long long>(gs.platz) << 20) + (f.nebel + 1);
                Gruppe& ziel = jePlatz[schluessel];
                ziel.flaeche = f.surface;
                if (welt != nullptr) {
                    // rc605: Brush-Modell - die Ecken aus dem Raum des Modells
                    // in die Welt (die Stellung, mit der die Engine zeichnet).
                    brushQuads += static_cast<int>(quads.size());
                    for (gras::Quad& q : quads) {
                        for (auto& p : q.ecke) {
                            const float x = p[0];
                            const float y = p[1];
                            const float z = p[2];
                            for (int k = 0; k < 3; ++k) {
                                p[k] = welt[k * 4] * x + welt[k * 4 + 1] * y + welt[k * 4 + 2] * z + welt[k * 4 + 3];
                            }
                            brushZ += p[2] * 0.25;
                        }
                    }
                }
                ziel.quads.insert(ziel.quads.end(), quads.begin(), quads.end());
                etwas = true;
            }
        }
        if (etwas) {
            ++flaechenZahl;
            if (f.patch) { ++g_grasPatchZahl; }
        }
    };
    for (GrasFlaeche& f : satz.welt.flaechen) {
        // RB_GrassLocalPushers (:766-800): nur die Figuren, die diese Flaeche erreichen koennen - das aendert keinen
        // Halm (jede Figur, die einen Halm biegt, liegt im Kasten), spart nur die Rechnung.
        int lokal = 0;
        for (int i = 0; i < drueckerZahl; ++i) {
            if (gras::drueckerErreicht(drueckerAlle[i], f.mins, f.maxs)) {
                for (int k = 0; k < 4; ++k) { drueckerLokal[lokal][k] = drueckerAlle[i][k]; }
                ++lokal;
            }
        }
        r.druecker = drueckerLokal;
        r.drueckerZahl = lokal;
        int wl = 0;
        for (int i = 0; i < wellen.zahl; ++i) {
            if (gras::welleErreicht(wellen.wellen[i], f.mins, f.maxs)) { wellenLokal[wl++] = &wellen.wellen[i]; }
        }
        r.wellen = wellenLokal;
        r.wellenZahl = wl;
        flaeche(f, *gq.welt, r, vorn, nullptr);
    }
    // Brush-Modelle: backEnd.currentEntity ist nicht die Welt - keine Figuren und Wellen (:770), das Wiegen bleibt.
    r.druecker = nullptr;
    r.drueckerZahl = 0;
    r.wellen = nullptr;
    r.wellenZahl = 0;
    // rc605: die Brush-Modelle dieses Bildes (siehe BrushGras).
    for (const MoverDraw& mv : *gq.brushStand) {
        BrushGras* bg = brushFlaechen(gq, satz, mv.brush);
        if (bg == nullptr || bg->flaechen.empty()) { continue; }
        float welt[16];
        gpu::baueMoverWelt(mv.pivot, mv.offset, mv.yaw, mv.pitch, mv.roll, mv.pitch != 0.0F || mv.roll != 0.0F,
                           welt, mv.scale);
        // backEnd.ori.viewOrigin / R_WorldNormalToEntity: Auge und Achsen
        // mit der Umkehrung der Drehung (Spalten der Matrix) in den Raum des Modells.
        gras::Rahmen rb = r;
        float vornB[3];
        const float d[3] = {r.auge[0] - welt[3], r.auge[1] - welt[7], r.auge[2] - welt[11]};
        for (int c = 0; c < 3; ++c) {
            rb.auge[c] = welt[c] * d[0] + welt[4 + c] * d[1] + welt[8 + c] * d[2];
            rb.links[c] = welt[c] * r.links[0] + welt[4 + c] * r.links[1] + welt[8 + c] * r.links[2];
            rb.oben[c] = welt[c] * r.oben[0] + welt[4 + c] * r.oben[1] + welt[8 + c] * r.oben[2];
            vornB[c] = welt[c] * vorn[0] + welt[4 + c] * vorn[1] + welt[8 + c] * vorn[2];
        }
        const BspMesh& bm = gq.brushNetze->at(mv.brush);
        for (GrasFlaeche& f : bg->flaechen) {
            flaeche(f, bm, rb, vornB, welt);
        }
    }
    if (!gq.editor && &netz == &g_app->grasNetz) {
        g_app->grasBrushVierecke = brushQuads;
        g_app->grasBrushMitteZ = brushQuads > 0 ? brushZ / brushQuads : 0.0;
    }
    // tr_quicksprite.cpp:38 - (1,1) (1,0) (0,0) (0,1); GL_QUADS als zwei Dreiecke
    static const float kSt[4][2] = {{1.0F, 1.0F}, {1.0F, 0.0F}, {0.0F, 0.0F}, {0.0F, 1.0F}};
    std::size_t gesamt = 0;
    for (const auto& [schluessel, g] : jePlatz) { gesamt += g.quads.size(); }
    netz.verts.reserve(gesamt * 4U);
    netz.indexes.reserve(gesamt * 6U);
    for (const auto& [schluessel, g] : jePlatz) {
        const int platz = static_cast<int>(schluessel >> 20);
        const std::vector<gras::Quad>& liste = g.quads;
        BspMesh::Batch b;
        b.lightmap = -1;
        b.shader = platz;
        // Die Eckenfarbe ist das LICHT der Karte (vertexColors, :649), keine
        // fertige Effektfarbe - sie bekommt deshalb dieselbe Helligkeit wie
        // die Flaechen mit rgbGen vertex (kein kRohEcke, gpushader.cpp).
        // Additive Bilder (Regenspritzer) tragen dagegen einen fertigen
        // Helligkeitswert ((128 + licht/2) * alpha, :784) - wie Effekte roh.
        b.vertexColour = additivPlatz.count(platz) != 0U;
        b.firstIndex = static_cast<std::uint32_t>(netz.indexes.size());
        for (const gras::Quad& q : liste) {
            const std::uint32_t basis = static_cast<std::uint32_t>(netz.verts.size());
            for (int i = 0; i < 4; ++i) {
                BspVertex v;
                for (int k = 0; k < 3; ++k) { v.xyz[k] = q.ecke[i][k]; }
                v.st[0] = kSt[i][0];
                v.st[1] = kSt[i][1];
                v.normal[2] = 1.0F;
                v.colour[0] = v.colour[1] = v.colour[2] = q.licht;
                v.colour[3] = q.alpha;
                netz.verts.push_back(v);
            }
            const std::uint32_t idx[6] = {basis, basis + 1U, basis + 2U, basis, basis + 2U, basis + 3U};
            netz.indexes.insert(netz.indexes.end(), idx, idx + 6);
        }
        b.numIndexes = static_cast<std::uint32_t>(netz.indexes.size()) - b.firstIndex;
        BspMesh::Run run;
        run.firstIndex = b.firstIndex;
        run.numIndexes = b.numIndexes;
        run.surface = g.flaeche;
        b.firstRun = static_cast<std::uint32_t>(netz.runs.size());
        b.numRuns = 1;
        netz.runs.push_back(run);
        netz.batches.push_back(b);
    }
    vierecke = static_cast<int>(gesamt);
}

}  // namespace

void baueGrasNetz(const Camera& cam, float reichweite, const std::vector<MoverDraw>* movers,
                  const std::vector<ActorDraw>* figuren) {
    g_app->grasReichweite = reichweite;
    // GRAS: die Figuren dieses Bildes (auch fuer baueGrasNetzNeben im selben Bild) - wer gezeichnet wird, drueckt das Gras.
    if (figuren != nullptr) {
        g_grasFigurStand = *figuren;
    } else {
        g_grasFigurStand.clear();
    }
    // rc605: die Brush-Modelle, die dieses Bild zeichnet (nicht die Zweitmodelle
    // "model2", die entity tragen) - auch fuer baueGrasNetzNeben im selben Bild.
    g_grasBrushStand.clear();
    if (movers != nullptr) {
        for (const MoverDraw& mv : *movers) {
            if (mv.brush > 0 && mv.entity < 0) { g_grasBrushStand.push_back(mv); }
        }
    }
    baueGras(vorschauGrasQuelle(), cam, reichweite, g_app->grasNetz, g_app->grasVierecke, g_app->grasFlaechen);
    g_app->grasPatches = g_grasPatchZahl;
}

void baueGrasNetzNeben(const Camera& cam, float reichweite) {
    int flaechen = 0;
    baueGras(vorschauGrasQuelle(), cam, reichweite, g_app->grasNetzNeben, g_app->grasViereckeNeben, flaechen);
}

int grasNetzProbe(const Camera& cam, bool biegen, const std::vector<ActorDraw>* figuren, BspMesh& netz, int* druecker) {
    GrasQuelle gq = vorschauGrasQuelle();
    gq.biegen = gq.biegen && biegen;
    gq.figuren = figuren;
    int vierecke = 0;
    int flaechen = 0;
    baueGras(gq, cam, g_app->grasReichweite, netz, vierecke, flaechen);
    if (druecker != nullptr) { *druecker = g_grasDrueckerLetzt; }
    return vierecke;
}

int grasNetzFuer(const GrasQuelle& gq, const Camera& cam, float reichweite, BspMesh& netz) {
    int vierecke = 0;
    int flaechen = 0;
    baueGras(gq, cam, reichweite, netz, vierecke, flaechen);
    return vierecke;
}

bool grasTestZiel(float mitte[3], bool alleArten, bool nurPatch) {
    // Die groesste Flaeche der Karte, deren Shader eine senkrechte
    // surfaceSprites-Stufe (vertical/flattened) an Platz >= 1 hat - nach dem
    // Shaderskript, nicht nach dem Geladenen (so prueft es auch einen Stand,
    // der die Stufe noch als Schicht zeichnet).
    const BspMesh& m = g_app->mesh;
    double beste = 0.0;
    bool da = false;
    for (const BspMesh::Batch& b : m.batches) {
        if (b.shader < 0 || static_cast<std::size_t>(b.shader) >= g_app->geo.shaders.size()) { continue; }
        std::string low = g_app->geo.shaders[static_cast<std::size_t>(b.shader)].name;
        for (char& c : low) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        const auto si = g_app->shaderMap.find(low);
        if (si == g_app->shaderMap.end()) { continue; }
        bool gras = false;
        for (std::size_t k = 1; k < si->second.stages.size(); ++k) {
            const int t = si->second.stages[k].ss.typ;
            gras = gras || t == 1 || t == 5 || (alleArten && t != 0);
        }
        if (!gras) { continue; }
        const std::uint32_t ende = std::min<std::uint32_t>(b.firstRun + b.numRuns, static_cast<std::uint32_t>(m.runs.size()));
        for (std::uint32_t r = b.firstRun; r < ende; ++r) {
            const BspMesh::Run& run = m.runs[r];
            if (nurPatch && (run.surface >= g_app->geo.surfaces.size() ||
                             g_app->geo.surfaces[run.surface].type != BspSurface::Type::Patch)) {
                continue;
            }
            // Das groesste Dreieck, auf dem die Engine zeichnet (alle drei
            // Normalen nach oben, :644) - seine Mitte liegt sicher auf dem Boden.
            for (std::uint32_t i = 0; i + 2 < run.numIndexes; i += 3) {
                const BspVertex& va = m.verts[m.indexes[run.firstIndex + i]];
                const BspVertex& vb = m.verts[m.indexes[run.firstIndex + i + 1]];
                const BspVertex& vc = m.verts[m.indexes[run.firstIndex + i + 2]];
                if (va.normal[2] < 0.5F || vb.normal[2] < 0.5F || vc.normal[2] < 0.5F) { continue; }
                const double u[3] = {vb.xyz[0] - va.xyz[0], vb.xyz[1] - va.xyz[1], vb.xyz[2] - va.xyz[2]};
                const double v[3] = {vc.xyz[0] - va.xyz[0], vc.xyz[1] - va.xyz[1], vc.xyz[2] - va.xyz[2]};
                const double kx = u[1] * v[2] - u[2] * v[1];
                const double ky = u[2] * v[0] - u[0] * v[2];
                const double kz = u[0] * v[1] - u[1] * v[0];
                const double A = 0.5 * std::sqrt(kx * kx + ky * ky + kz * kz);
                if (A > beste) {
                    beste = A;
                    g_grasZielShader = g_app->geo.shaders[static_cast<std::size_t>(b.shader)].name;
                    for (int k = 0; k < 3; ++k) {
                        mitte[k] = static_cast<float>((va.xyz[k] + vb.xyz[k] + vc.xyz[k]) / 3.0);
                    }
                    da = true;
                }
            }
        }
    }
    if (da) { diag::detail("Gras: Testziel auf " + g_grasZielShader); }
    return da;
}

}  // namespace bhed::gui
