// app_karte_spielbild.cpp - rc608 Teil 11: "Built map as in the game" im Karten-Editor.
//
// Die gebaute Karte (Schnell-Backen, sonst die Vorlage) laeuft durch denselben Zeichner wie die Vorschau im
// Mission-Tab (gpumap): alle Stufen der Shader mit tcGen, rgbGen, tcMod, Blend und Gluehen, die Himmelsbox
// (RB_StageIteratorSky), der Nebel (RB_FogPass), die Sichtbarkeit (R_MarkLeaves), Lichtstile und am Ende die
// Gamma-Tabelle des Spiels. Es gibt keine zweite Formel: die Texturen laedt loadMapTexturesFuer nach den Regeln
// der Vorschau, gezeichnet wird mit gpu::zeichneKarte/zeichneNebel/zeichneGluehen in einer eigenen Szene
// (gpu::szeneWaehlen(1)) und einem eigenen Zielsatz (gpu::kZielKarteneditor), damit Vorschau und Editor ihre
// Bilder auf der Grafikkarte behalten.
//
// rc608 Teil 13b: dazu ueber denselben Code wie die Vorschau die Kartenmodelle (kartenModelleAufstellen: misc_model_static
// und die festen Modelle, Licht aus dem Lichtgitter wie CG_DrawMiscEnts), das Himmelsportal (CG_DrawSkyBoxPortal: erst
// die Szene vom misc_skyportal aus, die Hauptszene zeigt dann statt des Himmels dieses Bild) und das Wetter
// (wetterTeilchenFuer: fx_rain, fx_snow, fx_spacedust, fx_wind, Weather/<karte>.cfg). misc_model braucht nichts:
// q3map2 baut es in die Welt ein und laesst die Entity weg (UnparseEntities).
//
// rc608 Teil 13c: die Welt ist Modell 0; die Brush-Modelle kommen nur ueber ihre Entity und in ihrer Stellung beim Laden
// ins Bild (brushModelleImSpiel, mit ihnen ein model2), die Gebietsportale gelten (portalOffenImSpiel), die Halme
// (grasNetzFuer) und die fx_runner (fxRunnerAus, buildEffectMesh; Portal-Entities nur im Himmelsportal) wie die Vorschau.
//
// rc609 P: Spiegel und Portalkameras (misc_portal_surface, sort portal) ueber denselben Code wie die Vorschau (bhed/portalsicht,
// portalKarteAus/portalSichtFuer wie spiegelFuer): erst die zweite Sicht in einen eigenen Satz, die Portalflaechen der Hauptszene legen sie unter
// ihre Stufen. Im Spiegeldurchgang fehlt, was auch der Vorschau dort fehlt (Halme, Nebel, Wetter, Gluehen).
//
// Nicht dabei (anders als die Vorschau mit ihrer Mission): Figuren, Mover in Bewegung (ohne Mission benutzt sie nichts),
// das dynamische Licht der Effekte, Emittermodelle.
#include "karte_echtlicht.h"
#include "karteneditor.h"

#include "app_internal.h"
#include "gpumap.h"

#include "bhed/areaportal.h"
#include "bhed/bsp.h"
#include "bhed/bspgeo.h"
#include "bhed/efxvorrat.h"   // EFXGRENZE Teil 3
#include "bhed/gpucam.h"
#include "bhed/gpuskin.h"
#include "bhed/kollision.h"
#include "bhed/karte/npcwege.h"          // TESTER1811: mapEntitaeten
#include "bhed/karte/spielkollision.h"   // TESTER1811: kollisionAusKarte
#include "bhed/md3.h"
#include "bhed/mover.h"
#include "bhed/portalsicht.h"   // rc609 P
#include "bhed/regelwerk.h"
#include "bhed/saberkontakt.h"   // kInhaltFest

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <map>
#include <unordered_map>
#include <unordered_set>

namespace bhed::gui {
std::vector<gpu::NebelGpu> nebelListeFuer(const BspGeometry& geo);   // app_view3d.cpp
EffektNebel effektNebelFuer(const BspGeometry& geo, const std::vector<gpu::NebelGpu>& liste, const float auge[3]);   // app_view3d.cpp, NEBEL3 Punkt 3
int nebelFuerIn(const BspGeometry& geo, const float ort[3]);          // app_view3d.cpp
gpu::NebelStufen nebelStufenFuer(const std::vector<gpu::NebelGpu>& nebel, const float kamera[3], const float vorn[3], float rangedFog,
                                 float distanceCull);   // app_view3d.cpp, NEBEL2 (NEBEL3 Punkt 5: linFogStart)
}

namespace bhed::gui::karteneditor {

namespace {

struct Szene {
    std::uint64_t nummer = 0;
    bool gueltig = false;
    BspGeometry geo;
    BspMesh netz;
    TextureSet bilder;
    std::unordered_set<std::string> bildNamen;
    BildRegister bildRegister;   // MR8 Punkt 1: ein Bild je Name wie im Spiel, in der Reihenfolge dieser Karte
    std::map<std::pair<int, int>, std::vector<char>> pvs;   // je Gebiet und Cluster des Auges
    int pvsGebiet = -3;
    int pvsCluster = -3;
    std::vector<FlaechenKasten> fernKaesten;   // Endrunde rc608: R_CullSurface gegen die ferne Ebene (fernStand)
    FernStand fernZuletzt;
    float distanceCull = 12000.0F;          // tr.distanceCull (worldspawn "distanceCull", R_LoadWorld)
    float rangedFog = 0.0F;                 // NEBEL3 Punkt 5: tr.rangedFog (worldspawn "linFogStart", kartenRangedFogAus)
    float hintergrund[3] = {0.0F, 0.0F, 0.0F};
    bool globalerNebel = false;
    // rc608 Teil 13b
    std::vector<MapEntity> entities;
    std::string kartenName;
    std::map<std::string, Md3Model> md3;
    std::vector<App::MapModel> modelle;
    std::vector<std::string> fehlendeModelle;
    std::map<std::string, BspMesh> modellNetze;   // "Pfad#Bild" wie md3Meshes der Vorschau
    // rc608 Teil 13c: die Brush-Modelle ("*N") nach Nummer wie brushMeshes der Vorschau, und ihre Stellungen
    std::map<int, BspMesh> brushNetze;
    MoverSim moverSim;
    // rc608 Teil 13c: surfaceSprites wie die Vorschau (grasNetzFuer): die Halm-Stufen der Shader, je Sicht ein Netz
    // (RB_DrawSurfaceSprites rechnet je Sicht), die Brush-Modelle dieses Bildes
    std::vector<std::vector<App::GrasStufe>> grasStufen;
    int grasStand = 0;
    BspMesh grasNetz;
    BspMesh grasNetzPortal;
    std::vector<MoverDraw> grasBrush;
    // rc608 Teil 13c: fx_runner wie die Vorschau (fxRunnerAus, effectFollowUpsAt, buildEffectMesh) mit eigenen Dateien und
    // Shaderplaetzen (die Vorschau leert ihre bei jedem Kartenwechsel); je Sicht ein Netz
    std::map<std::string, efx::Effect> effekte;
    EffectShaderSlots effektPlaetze;
    std::vector<EffectInstance> effektLaeufer;
    std::vector<EffectInstance> effektLaeuferPortal;   // Portal-Entities (G_PortalifyEntities): nur im Himmelsportal
    // EFXGRENZE Teil 3: Effekte wie im Spiel - die Buchhaltung des Vorrats (Auge: die Kamera der Hauptsicht), fuer beide Listen
    WanduhrVorrat effektVorrat;
    const ::bhed::EffektVorrat* effektVorratJetzt = nullptr;   // (karteneditor::EffektVorrat ist die Zaehlung von ECHTFX)
    BspMesh effektNetz;
    BspMesh effektNetzPortal;
    AreaPortale portale;   // Stand beim Laden: welche Gebietsportale offen sind (portalOffenImSpiel)
    bool portal = false;
    float portalOrt[3] = {0.0F, 0.0F, 0.0F};
    std::uint64_t nummerZaehler = 0;
    std::shared_ptr<const KollisionsKarte> kollision;
    // rc609 P: die Portalflaechen und misc_portal_surface dieser .bsp (bei neuer Nummer oder neuen Bildern neu)
    std::uint64_t portalNummer = 0;
    std::size_t portalBilder = 0;
    PortalKarte portalKarte;
};

// Welche Sicht sichtZeichnen zeichnet: die Hauptszene, das Himmelsportal oder den Spiegel bzw. die Portalkamera.
enum class Sicht { Haupt, Himmel, Spiegel };

// Ein Kartenmodell oder Brush-Modell in diesem Bild - wie MoverDraw der Vorschau (offset, Drehung, Groesse, Licht).
// Ein Brush-Modell traegt seine Lightmaps (modellLicht false), ein .md3 das Licht aus dem Lichtgitter.
struct ModellBild {
    const BspMesh* netz = nullptr;
    float welt[16]{};
    float ort[3]{};
    bool modellLicht = true;
    GridLight licht;
};
// nie zerstoert: beim Beenden ist das Grafikgeraet schon weg
Szene& g_szene = *new Szene;
SpielbildStand g_stand;
double g_zeitFest = -1.0;   // rc608 Teil 12: spielbildZeitFest

// Die fx_runner der Karte wie loadMapEffects der Vorschau (fxRunnerAus): ohne Mission laeuft nur, wer nicht auf ein use
// wartet (STARTOFF, ONESHOT: fx_runner_link setzt nextthink -1). Dazu die Folgeeffekte aller Stufen samt Shadern
// (ladeFolgeeffekte), damit kein Bild nachladen muss. Laeuft, solange das Ladeziel die Szene des Editors ist.
void effekteAufstellen(Szene& s) {
    s.effektLaeufer.clear();
    s.effekte.clear();
    s.effektPlaetze.clear();
    const EffektZiel ziel{&s.effekte, &s.bilder, &s.effektPlaetze};
    std::vector<const efx::Effect*> offen;
    for (const MapEntity& e : s.entities) {
        if (e.classname != "fx_runner" || !gespawntImSpiel(e)) { continue; }
        EffectInstance inst;
        if (!fxRunnerAus(e, s.entities, ziel, inst) || inst.startMs < 0.0) { continue; }
        s.effektLaeufer.push_back(inst);
        offen.push_back(inst.effect);
    }
    ladeFolgeeffekte(std::move(offen), nullptr, nullptr, ziel);
}

// G_PortalifyEntities (g_misc.cpp:675-701 OpenJK, Movie Duels ebenso): eine Entity im PVS des misc_skyportal (SV_inPVS:
// Cluster und verbundene Gebiete) mit freier Punktspur CONTENTS_SOLID von dort ist eine Portal-Entity. Ihre Effekte spielt
// CFxScheduler nur in der Szene des Himmelsportals (AddScheduledEffects(true), cg_view.cpp:1927), die anderen nur in der
// Hauptszene (:2205). Die Spur trifft auch Brush-Modelle (gi.trace mit Entities) - in ihrer Stellung beim Laden.
bool portalEntitaet(const Szene& s, const float ort[3]) {
    if (!s.portal || !s.kollision) { return false; }
    const int a = s.geo.leafAt(s.portalOrt);
    const int b = s.geo.leafAt(ort);
    if (a < 0 || b < 0 || static_cast<std::size_t>(a) >= s.geo.leafs.size() || static_cast<std::size_t>(b) >= s.geo.leafs.size()) { return false; }
    const BspGeometry::Leaf& la = s.geo.leafs[static_cast<std::size_t>(a)];
    const BspGeometry::Leaf& lb = s.geo.leafs[static_cast<std::size_t>(b)];
    if (!s.geo.clusterVisible(la.cluster, lb.cluster) || !s.portale.verbunden(la.area, lb.area)) { return false; }
    const float null3[3] = {0.0F, 0.0F, 0.0F};
    if (kollisionsSpur(*s.kollision, s.portalOrt, null3, null3, ort, kInhaltFest).fraction < 1.0F) { return false; }
    for (const BrushStellung& m : brushModelleImSpiel(s.entities, s.geo, s.moverSim, 0.0, {})) {
        if (kollisionsSpur(*s.kollision, s.portalOrt, null3, null3, ort, kInhaltFest, m.modell, m.ort, m.winkel).fraction < 1.0F) { return false; }
    }
    return true;
}

void effektePortalTeilen(Szene& s) {
    s.effektLaeuferPortal.clear();
    std::vector<EffectInstance> haupt;
    for (const EffectInstance& l : s.effektLaeufer) { (portalEntitaet(s, l.origin) ? s.effektLaeuferPortal : haupt).push_back(l); }
    s.effektLaeufer = std::move(haupt);
}

// Das Effektnetz einer Sicht wie baueEffektNetz der Vorschau: Laeufer und Folgeeffekte, Vierecke quer zum Blick dieser
// Kamera (CParticle::Cull mit ihrem Auge), die Vollbildblitze (CFlash) dazu.
void effektNetzBauen(Szene& s, const Camera& cam, int breite, int hoehe, float zeit, bool portal, BspMesh& netz) {
    netz = BspMesh{};
    const std::vector<EffectInstance>& laeufer = portal ? s.effektLaeuferPortal : s.effektLaeufer;
    if (!g_app->showEffects || laeufer.empty()) { return; }
    const double ms = static_cast<double>(zeit) * 1000.0;
    std::vector<EffectInstance> alle = laeufer;
    // EFXGRENZE Teil 3: Effekte wie im Spiel (Vorrat MAX_EFFECTS 1200, ein fx_runner nur im Schnappschuss der Kamera, cullrange) -
    // die Hauptsicht bringt die Buchhaltung auf diese Zeit, das Himmelsportal (vorher gezeichnet) nimmt den Stand des letzten Bilds
    if (!portal) {
        s.effektVorratJetzt = wanduhrVorratBis(s.effektVorrat, s.effektLaeufer, s.effektLaeuferPortal, &s.geo, &s.portale, cam.pos, ms);
    }
    wanduhrVorratAnhaengen(g_app->effekteWieImSpiel ? s.effektVorratJetzt : nullptr, alle);
    const std::vector<EffectInstance> folgen = effectFollowUpsAt(alle, ms, &s.geo, [&s](const std::string& name) -> const efx::Effect* {
        const auto it = s.effekte.find("effects/" + name + ".efx");
        return it == s.effekte.end() || it->second.primitives.empty() ? nullptr : &it->second;
    });
    alle.insert(alle.end(), folgen.begin(), folgen.end());
    float vorn[3];
    float rechts[3];
    float hoch[3];
    cam.forward(vorn);
    cam.right(rechts);
    cam.up(hoch);
    EffectCull auge;
    for (int k = 0; k < 3; ++k) { auge.viewer[k] = cam.pos[k]; }
    auge.haveViewer = true;
    auge.sichtTabelle = false;
    // NEBEL3 Punkt 3: der Nebel je Teilchen (R_SpriteFogNum) - im Netz als Abschnitte, der Zeichner blendet je Stufe aus
    const std::vector<gpu::NebelGpu> effektNebelListe = s.geo.nebel.empty() ? std::vector<gpu::NebelGpu>{} : nebelListeFuer(s.geo);
    const EffektNebel effektNebel = effektNebelFuer(s.geo, effektNebelListe, cam.pos);
    netz = buildEffectMesh(alle, ms, rechts, hoch, &s.effektPlaetze, &s.geo, &auge, effektNebel.nebel != nullptr ? &effektNebel : nullptr);
    const float seiten = static_cast<float>(breite) / static_cast<float>(std::max(hoehe, 1));
    const float fovX = 2.0F * std::atan(std::tan(cam.fovY * 3.14159265F / 360.0F) * seiten) * 180.0F / 3.14159265F;
    appendScreenFlashes(netz, effectScreenFlashesAt(alle, ms, cam.pos, vorn), cam.pos, vorn, rechts, hoch, fovX, &s.effektPlaetze);
}

// Die Szene aus der .bsp, wie loadMapFromBytes sie fuer die Vorschau anlegt.
bool aufbauen(const std::string& daten, std::uint64_t nummer) {
    Szene& s = g_szene;
    s.nummer = nummer;
    s.gueltig = false;
    // Die Grafikpuffer der alten Modellnetze (Schluessel: Adresse) in der Szene des Editors freigeben.
    gpu::szeneWaehlen(1);
    for (const auto& [name, netz] : s.modellNetze) { gpu::vergissNetz(&netz); }
    for (const auto& [modell, netz] : s.brushNetze) { gpu::vergissNetz(&netz); }
    gpu::szeneWaehlen(0);
    s.modellNetze.clear();
    s.brushNetze.clear();
    BspGeometry geo;
    MapData m;
    std::string fehlerText;
    if (!readBspGeometry(daten, geo, &fehlerText) || !readBsp(daten, m, &fehlerText)) {
        diag::info("Karten-Editor: Spielbild - " + fehlerText);
        return false;
    }
    const std::array<bool, 256> dyn = lichtStilDynamisch(m.entities);
    (void)stileEinrechnen(geo, lichtStilGewichte(m.entities), &dyn);
    (void)stileAnwenden(geo, lichtStilGewichteZuZeit(m.entities, {}, 0.0));
    s.geo = std::move(geo);
    // rc608 Teil 13c: die Stellungen der Brush-Modelle wie in der Vorschau (InitMover, START_OPEN, START_OFF), ohne
    // Mission: keine Benutzungen, keine Figuren in den Ausloesefeldern - der Stand beim Laden der Karte.
    s.moverSim = MoverSim{};
    s.moverSim.spielstufe = regelwerkSpielstufe();
    s.moverSim.baue(m, s.geo, {}, {}, 0.0);
    // Die Gebietsportale (cm_test.cpp): am Anfang alle zu; offen, wo eine Entity es beim Laden schon ist (eine Tuer
    // steht in ihrer Anfangsstellung, also zu; func_wall/func_usable START_OFF offen). Dieselbe Regel wie die Vorschau.
    {
        int gebiete = 0;
        for (const BspGeometry::Leaf& lf : s.geo.leafs) { gebiete = std::max(gebiete, lf.area + 1); }
        s.portale = AreaPortale{};
        s.portale.anlegen(gebiete);
        for (const PortalEntity& p : portalEntities(m, s.geo, !regelwerkJediOutcast(), [](const MapEntity& e) { return gespawntImSpiel(e); })) {
            if (portalOffenImSpiel(p, s.moverSim, 0.0)) { s.portale.setze(p.gebiete.a, p.gebiete.b, true); }
        }
    }
    s.entities = std::move(m.entities);
    // Die Welt ist Modell 0 (R_AddWorldSurfaces); die anderen Modelle zeichnet das Spiel nur an ihrer Entity
    // (brushModelleImSpiel). Mit Himmel: die Himmelsbox braucht die Himmelsflaechen (RB_ClipSkyPolygons).
    s.netz = s.geo.models.empty() ? buildMesh(s.geo, g_app->meshDetail, false) : buildModelMesh(s.geo, 0, g_app->meshDetail, false);
    s.bilder = TextureSet{};
    s.grasStufen.clear();
    s.md3.clear();
    s.modelle.clear();
    s.fehlendeModelle.clear();
    int modelleDa = 0;
    int modelleFehlen = 0;
    gpu::szeneWaehlen(1);
    // Die Modelle haengen ihre Bilder hinten an, solange das Ladeziel noch die Szene des Editors ist.
    loadMapTexturesFuer(
        s.geo, s.bilder, s.bildNamen, s.bildRegister,
        [&s, &modelleDa, &modelleFehlen] {
            kartenModelleAufstellen({&s.entities, &s.geo, &s.bilder, &s.md3, &s.modelle, &s.fehlendeModelle}, modelleDa, modelleFehlen);
            effekteAufstellen(s);
        },
        GrasStufenZiel{&s.grasStufen, &s.grasStand}, &s.entities);
    gpu::szeneWaehlen(0);
    // CG_DrawSkyBoxPortal: der Ort des misc_skyportal (himmelPortalOrt der Vorschau).
    s.portal = false;
    for (const MapEntity& e : s.entities) {
        if (e.classname != "misc_skyportal" || e.origin.empty()) { continue; }
        s.portal = std::sscanf(e.origin.c_str(), "%f %f %f", &s.portalOrt[0], &s.portalOrt[1], &s.portalOrt[2]) == 3;
        break;
    }
    // Das Wetter braucht ContentsOutside der Karte (nur, wenn eine Wetter-Entity oder Movie Duels eine Wetterdatei hat).
    s.kollision.reset();
    {
        auto k = std::make_shared<KollisionsKarte>();
        if (leseKollision(daten, *k)) { s.kollision = std::move(k); }
    }
    effektePortalTeilen(s);

    s.rangedFog = kartenRangedFogAus(s.entities);   // NEBEL3 Punkt 5
    s.distanceCull = 12000.0F;
    for (const MapEntity& e : s.entities) {
        if (e.classname != "worldspawn") { continue; }
        for (const auto& [k, v] : e.keys) {
            if (k.size() == 12U && std::equal(k.begin(), k.end(), "distancecull", [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == b; })) {
                float wert = 0.0F;
                if (std::sscanf(v.c_str(), "%f", &wert) == 1) { s.distanceCull = wert; }
            }
        }
        break;
    }
    // Hintergrund: die Farbe des globalen Nebels (RB_BeginDrawingView), wie die Vorschau.
    s.globalerNebel = false;
    for (float& c : s.hintergrund) { c = 0.0F; }
    for (const BspGeometry::Nebel& n : s.geo.nebel) {
        if (!n.global || !n.gueltig) { continue; }
        s.globalerNebel = true;
        std::string k = n.shader;
        for (char& ch : k) { ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); }
        const auto it = g_app->nebelMap.find(k);
        if (it != g_app->nebelMap.end()) {
            for (int c = 0; c < 3; ++c) { s.hintergrund[c] = it->second.farbe[c]; }
        }
        break;
    }
    s.pvs.clear();
    s.pvsGebiet = -3;
    s.pvsCluster = -3;
    s.fernKaesten.clear();
    s.fernZuletzt = FernStand{};
    s.gueltig = !s.netz.batches.empty();
    std::size_t halmStufen = 0;
    for (const auto& v : s.grasStufen) { halmStufen += v.size(); }
    diag::detail("Karten-Editor: Spielbild - " + std::to_string(s.netz.batches.size()) + " Stapel, " + std::to_string(s.bilder.found) + " Texturen, " +
                 std::to_string(s.bilder.missing) + " fehlen, " + std::to_string(modelleDa) + " Modelle, " + std::to_string(modelleFehlen) +
                 " fehlen, " + std::to_string(halmStufen) + " Halm-Stufen" + (s.portal ? ", Himmelsportal" : ""));
    return s.gueltig;
}

// Die Kamera des Editors als Kamera der Vorschau: Ort, Blick (der Editor nickt mit umgekehrtem Vorzeichen) und
// derselbe Bildwinkel wie kameraProjektion (das Sichtfeld gilt fuer die laengere Seite).
Camera alsSpielKamera(const karte::Kamera& k, int breite, int hoehe, float sichtfeld) {
    Camera c;
    for (int i = 0; i < 3; ++i) { c.pos[i] = k.ursprung[i]; }
    c.angles[0] = -k.winkel[0];
    c.angles[1] = k.winkel[1];
    c.angles[2] = k.winkel[2];
    const double halb = std::tan(sichtfeld * 0.5 * 3.14159265358979323846 / 180.0);
    const double halbH = breite >= hoehe ? halb * static_cast<double>(hoehe) / static_cast<double>(breite) : halb;
    c.fovY = static_cast<float>(2.0 * std::atan(halbH) * 180.0 / 3.14159265358979323846);
    return c;
}

// Die Brush-Modelle und Kartenmodelle in diesem Bild - wie die Vorschau (app_view3d_bedienung.inc): die Brush-Modelle aus
// brushModelleImSpiel (dieselbe Regel) mit ihren Lightmaps, ein model2 in der Stellung seines Brush-Modells (CG_Mover:
// lerpOrigin/lerpAngles), die Kartenmodelle mit dem Bild der Animation nach der Zeit (20 je Sekunde); Stellung mit
// baueMoverWelt, Licht der Modelle aus dem Lichtgitter am Ort plus lichtHoehe (CG_DrawMiscEnts: origin + zoffset + 1).
std::vector<ModellBild> modelleImBild(Szene& s, float zeit, const Camera& cam) {
    std::vector<ModellBild> aus;
    std::map<int, BrushStellung> brushStand;
    s.grasBrush.clear();
    for (const BrushStellung& b : brushModelleImSpiel(s.entities, s.geo, s.moverSim, static_cast<double>(zeit) * 1000.0, {})) {
        auto netz = s.brushNetze.find(b.modell);
        if (netz == s.brushNetze.end()) { netz = s.brushNetze.emplace(b.modell, buildModelMesh(s.geo, b.modell, g_app->meshDetail, false)).first; }
        if (netz->second.indexes.empty()) { continue; }
        brushStand[b.modell] = b;
        MoverDraw mv;   // fuer die Halme auf Brush-Modellen (baueGras)
        mv.brush = b.modell;
        for (int k = 0; k < 3; ++k) { mv.offset[k] = b.ort[k]; }
        mv.pitch = b.winkel[0];
        mv.yaw = b.winkel[1];
        mv.roll = b.winkel[2];
        s.grasBrush.push_back(mv);
        ModellBild m;
        m.netz = &netz->second;
        m.modellLicht = false;
        gpu::baueMoverWelt(nullptr, b.ort, b.winkel[1], b.winkel[0], b.winkel[2], b.winkel[0] != 0.0F || b.winkel[2] != 0.0F, m.welt);
        for (int k = 0; k < 3; ++k) { m.ort[k] = b.ort[k]; }
        aus.push_back(m);
    }
    for (const App::MapModel& mm : s.modelle) {
        if (mm.anBrush > 0) {
            const auto st = brushStand.find(mm.anBrush);
            if (st == brushStand.end()) { continue; }
            // MRESTE 4: Ghoul2-model2 in der LOD-Stufe dieser Sicht, modelAngles zu den Winkeln des Movers (CG_Mover)
            const int stufe = kartenModellStufe(mm, st->second.ort, cam);
            const std::string pfad = stufe == 0 ? mm.path : mm.path + "|lod" + std::to_string(stufe);
            const auto datei = s.md3.find(pfad);
            if (datei == s.md3.end()) { continue; }
            auto netz = s.modellNetze.find(pfad + "#0");
            if (netz == s.modellNetze.end()) { netz = s.modellNetze.emplace(pfad + "#0", md3ToMesh(datei->second, 0, kartenModellBasis(mm, stufe))).first; }
            if (netz->second.indexes.empty()) { continue; }
            const BrushStellung& b = st->second;
            ModellBild m;
            m.netz = &netz->second;
            const float w[3] = {b.winkel[0] + mm.modellWinkel[0], b.winkel[1] + mm.modellWinkel[1], b.winkel[2] + mm.modellWinkel[2]};
            gpu::baueMoverWelt(nullptr, b.ort, w[1], w[0], w[2], w[0] != 0.0F || w[2] != 0.0F, m.welt, mm.scale);   // MD model2scale
            for (int k = 0; k < 3; ++k) { m.ort[k] = b.ort[k]; }
            m.licht = sampleLightGrid(s.geo, b.ort, false, gpu::kSpielLightmapFaktor);
            aus.push_back(m);
            continue;
        }
        // MRESTE 4: misc_model_ghoul; REST3d: .md3 mit Detailstufen nach dem Radius des Bildes
        const int bildVorher = mm.frames > 1 && !mm.standbild ? static_cast<int>(static_cast<double>(zeit) * 1000.0 * 0.020) % mm.frames : 0;
        const int stufe = kartenModellStufe(mm, mm.origin, cam, bildVorher);
        std::string stufenPfad;
        const std::string& pfad = stufe == 0 ? mm.path : (stufenPfad = mm.path + "|lod" + std::to_string(stufe));
        const auto datei = s.md3.find(pfad);
        if (datei == s.md3.end()) { continue; }
        int bild = 0;
        const int bilder = datei->second.numFrames;
        if (bilder > 1 && !mm.standbild) { bild = static_cast<int>(static_cast<double>(zeit) * 1000.0 * 0.020) % bilder; }
        const std::string key = pfad + "#" + std::to_string(bild);
        auto netz = s.modellNetze.find(key);
        if (netz == s.modellNetze.end()) { netz = s.modellNetze.emplace(key, md3ToMesh(datei->second, bild, kartenModellBasis(mm, stufe))).first; }
        if (netz->second.indexes.empty()) { continue; }
        ModellBild m;
        m.netz = &netz->second;
        const float nullpunkt[3] = {0.0F, 0.0F, 0.0F};
        // Dieselbe Bedingung wie die Vorschau: getaumelt wird nur, wenn Nick oder Roll ungleich null sind.
        gpu::baueMoverWelt(nullpunkt, mm.origin, mm.angles[1], mm.angles[0], mm.angles[2], mm.angles[0] != 0.0F || mm.angles[2] != 0.0F, m.welt,
                           mm.scale);
        for (int k = 0; k < 3; ++k) { m.ort[k] = mm.origin[k]; }
        const float o[3] = {mm.origin[0], mm.origin[1], mm.origin[2] + mm.lichtHoehe};
        m.licht = sampleLightGrid(s.geo, o, false, gpu::kSpielLightmapFaktor);
        aus.push_back(m);
    }
    return aus;
}

// Eine Sicht der Szene in das gewaehlte Ziel: Karte und Modelle deckend, Nebel, Karte und Modelle gemischt, Wetter,
// Gluehen, Gamma. Der Durchgang des Himmelsportals (`portal`) zeichnet wie das Nebenbild der Vorschau kein Wetter,
// kein Gluehen und keine Gamma-Tabelle (nebenbild, imPortalDurchgang).
// MESS2: Zeitmarken der Grafikkarte je Teil des Spielbilds (gpu::Abschnitt), nur mit BHED_GPU_ABSCHNITTE=1 (Selbsttest leistung).
bool abschnitteMessen() {
    static const bool an = [] {
        const char* v = std::getenv("BHED_GPU_ABSCHNITTE");
        return v != nullptr && v[0] == '1';
    }();
    return an;
}
struct Marke {
    gpu::Abschnitt a;
    bool an;
    Marke(gpu::Abschnitt x, bool messen) : a(x), an(messen) {
        if (an) { gpu::beginneMessung(a); }
    }
    ~Marke() {
        if (an) { gpu::beendeMessung(a); }
    }
    Marke(const Marke&) = delete;
    Marke& operator=(const Marke&) = delete;
};

bool g_ohneTabelle = false;   // NEBEL3 Punkt 1: dieses Spielbild ohne r_gammaShaders (spielbildZeichnen, ohneTabelle)

int sichtZeichnen(Szene& s, const Camera& cam, int breite, int hoehe, float zeit, Sicht art, std::string& f, const App::NebenSicht* ns = nullptr) {
    const bool portal = art != Sicht::Haupt;
    const bool messen = !portal && abschnitteMessen();
    const bool spiegel = art == Sicht::Spiegel && ns != nullptr;
    const float fern = kartenFernFuer(s.geo);
    float vp[16];
    gpu::baueViewProj(cam, breite, hoehe, 4.0F, fern, vp);   // r_znear 4
    // Spiegel und Portalkamera wie die Vorschau (gpuBild mit imSpiegelDurchgang): die Welt durch die Abbildung, von der
    // echten Kamera aus; die Schnittebene genau auf portalPlane.
    if (spiegel) {
        gpu::multipliziere(vp, ns->welt, vp);
        gpu::setzeSpiegelung(true, ns->schnitt, ns->umkehren);
    }
    // R_MarkLeaves: das PVS des Clusters, in dem die Kamera steht, und die Gebiete, die mit ihrem verbunden sind (areamask).
    // rc609 P: in der zweiten Sicht von pvsOrigin aus (oldorigin, die Gebietsmaske des Snapshots von dort).
    const float* pvsOrt = spiegel ? ns->pvsOrt : cam.pos;
    const float* sichtOrt = spiegel ? ns->auge : cam.pos;
    const int blatt = s.geo.leafAt(pvsOrt);
    const bool imBaum = blatt >= 0 && static_cast<std::size_t>(blatt) < s.geo.leafs.size();
    const int cluster = imBaum ? s.geo.leafs[static_cast<std::size_t>(blatt)].cluster : -1;
    const int gebiet = imBaum ? s.geo.leafs[static_cast<std::size_t>(blatt)].area : -1;
    // Endrunde rc608: dazu die ferne Ebene (R_SetupFrustum, distanceCull) wie die Vorschau (areaSichtSetzen)
    if (s.fernKaesten.size() != s.geo.surfaces.size()) { s.fernKaesten = flaechenKaesten(s.geo); }
    float blick[3];
    winkelVektoren(cam.angles, blick, nullptr, nullptr);   // AngleVectors: viewParms.ori.axis[0]
    if (spiegel) {
        for (int k = 0; k < 3; ++k) { blick[k] = ns->vorn[k]; }
    }
    FernStand fernJetzt = fernStand(s.geo, s.fernKaesten, fernebeneFuer(sichtOrt, blick, s.distanceCull));
    if (cluster != s.pvsCluster || gebiet != s.pvsGebiet || !(fernJetzt == s.fernZuletzt)) {
        s.pvsCluster = cluster;
        s.pvsGebiet = gebiet;
        s.fernZuletzt = std::move(fernJetzt);
        std::vector<char> mitFern;
        const std::vector<char>* maske = nullptr;
        if (!s.fernZuletzt.blaetter.empty()) {
            mitFern = flaechenAusserSicht(s.geo, s.portale, gebiet, cluster, &s.fernZuletzt);
            maske = &mitFern;
        } else {
            if (s.pvs.size() >= 64U) { s.pvs.clear(); }   // je Eintrag eine Zahl je Flaeche: nicht ohne Grenze wachsen
            auto it = s.pvs.find({gebiet, cluster});
            if (it == s.pvs.end()) { it = s.pvs.emplace(std::make_pair(gebiet, cluster), flaechenAusserSicht(s.geo, s.portale, gebiet, cluster)).first; }
            maske = &it->second;
        }
        gpu::setzeVerdeckteFlaechen(&s.geo, maske);
        if (!portal) {
            g_stand.flaechenVerdeckt = 0;
            for (const char v : *maske) { g_stand.flaechenVerdeckt += v != 0 ? 1U : 0U; }
        }
    }
    gpu::HimmelVorgabe hv;
    for (int i = 0; i < 3; ++i) {
        hv.augeOrt[i] = sichtOrt[i];
        hv.pvsOrt[i] = pvsOrt[i];
    }
    hv.fern = fern;
    hv.distanceCull = s.distanceCull;
    hv.kugelEbenen = regelwerkJediOutcast() ? 4 : 5;
    hv.szeneLoescht = g_app->showGlow && s.globalerNebel;
    gpu::setzeHimmelSicht(hv);
    float vorn[3];
    float rechts[3];
    float hoch[3];
    cam.forward(vorn);
    cam.right(rechts);
    cam.up(hoch);
    if (spiegel) {
        // Der Himmel blickt im Spiegel/Portal in die abgebildete Richtung (wie die Vorschau).
        for (float* v3 : {vorn, rechts, hoch}) {
            const float alt[3] = {v3[0], v3[1], v3[2]};
            for (int z = 0; z < 3; ++z) { v3[z] = ns->achsen[z * 3] * alt[0] + ns->achsen[z * 3 + 1] * alt[1] + ns->achsen[z * 3 + 2] * alt[2]; }
        }
    }
    const float fokus = 1.0F / std::tan(cam.fovY * 3.14159265F / 180.0F * 0.5F);
    const std::vector<ModellBild> modelle = modelleImBild(s, zeit, cam);
    if (!portal) { g_stand.modelle = static_cast<int>(modelle.size()); }
    WetterQuelle wq;
    wq.entities = &s.entities;
    wq.geo = &s.geo;
    wq.karte = s.kartenName;
    wq.stand = s.nummer;
    wq.kollision = s.kollision;
    wq.ms = static_cast<double>(zeit) * 1000.0;
    // RB_DrawSurfaceSprites je Sicht mit ihren viewParms (Hauptbild und Himmelsportal); rangescalefactor 1: die Kamera ist
    // die erste Sicht (R_SurfaceSpriteFrameUpdate nimmt deren Bildwinkel als Standard).
    BspMesh& gras = portal ? s.grasNetzPortal : s.grasNetz;
    if (spiegel) {
        gras = BspMesh{};   // die Vorschau zeichnet im Spiegel keine Halme
    } else {
        GrasQuelle q;
        q.welt = &s.netz;
        q.geo = &s.geo;
        q.stufen = &s.grasStufen;
        q.stand = s.grasStand;
        q.brushNetze = &s.brushNetze;
        q.brushStand = &s.grasBrush;
        q.ms = static_cast<double>(zeit) * 1000.0;
        q.regnet = wetterFuerGrasIn(wq, true, q.wind);
        q.editor = true;
        const int vierecke = grasNetzFuer(q, cam, 1.0F, gras);
        if (!portal) { g_stand.grasVierecke = vierecke; }
    }
    // Im Spiegel das Effektnetz der Hauptsicht (die Vorschau nimmt dort g_app->effectMesh): gebaut fuer die echte Kamera.
    BspMesh& effekte = art == Sicht::Himmel ? s.effektNetzPortal : s.effektNetz;
    effektNetzBauen(s, cam, breite, hoehe, zeit, art == Sicht::Himmel, effekte);
    if (!portal) {
        g_stand.effektVorrat = s.effektVorratJetzt != nullptr ? s.effektVorratJetzt->zahlen().aktiv : -1;
        g_stand.effektGeraeumt = s.effektVorratJetzt != nullptr ? s.effektVorratJetzt->zahlen().geraeumt : 0U;
        g_stand.effektGezogen = letzteEffektNetzZahlen().gezogen;
        g_stand.effektSpielen = 0;
        const double jetztMs = static_cast<double>(zeit) * 1000.0;
        for (const EffectInstance& i : s.effektLaeufer) {
            if (i.effect == nullptr || !i.loops || i.intervalMs <= 1.0F || jetztMs < i.startMs) { continue; }
            const double b = i.startMs + std::floor((jetztMs - i.startMs) / static_cast<double>(i.intervalMs)) * static_cast<double>(i.intervalMs);
            const int q = s.effektVorratJetzt != nullptr ? s.effektVorratJetzt->quelle(wanduhrSchluessel(i)) : -1;
            if (q < 0 || !s.effektVorratJetzt->durchgangGestrichen(q, b)) { ++g_stand.effektSpielen; }
        }
        g_stand.effektLaeufer = static_cast<int>(s.effektLaeufer.size());
        g_stand.effektEcken = static_cast<int>(effekte.verts.size());
    } else if (art == Sicht::Himmel) {
        g_stand.portalEffektEcken = static_cast<int>(effekte.verts.size());
    }
    int aufrufe = 0;
    int modellAufrufe = 0;
    // Die Halme (netzId 3) wie zeichneGras der Vorschau: deckend nach der Karte, gemischt vor ihr; ihr Nebel gleich danach
    // (SQuickSprite::Flush mit tr.fogImage und GLS_DEPTHFUNC_EQUAL).
    const auto halme = [&](gpu::Lage lage, bool erst) {
        if (gras.indexes.empty()) { return; }
        const Marke mk(erst ? gpu::Abschnitt::HalmeDeckend : gpu::Abschnitt::HalmeGemischt, messen);
        std::string fg;
        aufrufe += gpu::zeichneKarte(gras, &s.bilder, &s.geo, vp, cam.pos, zeit, gpu::kSpielLightmapFaktor, 0.0F, 3, vorn, rechts, hoch, fokus, &fg,
                                     nullptr, lage);
        if (f.empty()) { f = fg; }
        if (!spiegel && g_app->showFog && !s.geo.nebel.empty()) {
            static const std::vector<gpu::FigurSchatten> kKeineFiguren;
            std::string fn;
            aufrufe += gpu::zeichneNebel(gras, &s.bilder, &s.geo, vp, zeit, cam.pos, nebelListeFuer(s.geo), kKeineFiguren, &fn, nullptr, -1,
                                         erst ? 1 : 2);
        }
    };
    // NEBEL2 Punkt B/C: der Nebel in den Stufen (r_drawfog 2: GL-Nebel des globalen Nebels; adjustColorsForFog) - im Spiegel wie die
    // Vorschau nicht
    const std::vector<gpu::NebelGpu> stufenNebel = (!spiegel && !s.geo.nebel.empty()) ? nebelListeFuer(s.geo) : std::vector<gpu::NebelGpu>{};
    gpu::NebelStufen stufenLage = nebelStufenFuer(stufenNebel, cam.pos, vorn, s.rangedFog, s.distanceCull);
    gpu::setzeNebelStufen(stufenNebel.empty() ? nullptr : &stufenLage);
    struct NebelStufenWeg {
        ~NebelStufenWeg() { gpu::setzeNebelStufen(nullptr); }
    } nebelStufenWeg;
    // Erst alles Deckende ueber alle Quellen, dann der Nebel dazu (RB_FogPass nach den Stufen), dann alles Gemischte -
    // wie die Vorschau (app_view3d_bedienung.inc, die beiden Durchgaenge).
    for (int durchgang = 0; durchgang < 2; ++durchgang) {
        const gpu::Lage lage = durchgang == 0 ? gpu::Lage::Deckend : gpu::Lage::Gemischt;
        if (durchgang == 1) { halme(lage, false); }
        {
            const Marke mk(durchgang == 0 ? gpu::Abschnitt::KarteDeckend : gpu::Abschnitt::KarteGemischt, messen);
            aufrufe += gpu::zeichneKarte(s.netz, &s.bilder, &s.geo, vp, cam.pos, zeit, gpu::kSpielLightmapFaktor, 0.0F, 0, vorn, rechts, hoch, fokus,
                                         &f, nullptr, lage);
        }
        // Das Effektnetz als zweites Netz nach der Karte (netzId 1), wie die Vorschau.
        if (!effekte.indexes.empty()) {
            const Marke mk(durchgang == 0 ? gpu::Abschnitt::EffekteDeckend : gpu::Abschnitt::EffekteGemischt, messen);
            std::string fe;
            aufrufe += gpu::zeichneKarte(effekte, &s.bilder, &s.geo, vp, cam.pos, zeit, gpu::kSpielLightmapFaktor, 0.0F, 1, vorn, rechts, hoch, fokus,
                                         &fe, nullptr, lage);
            if (f.empty()) { f = fe; }
        }
        if (durchgang == 0) { halme(lage, true); }
        if (!modelle.empty()) {
            const Marke mk(durchgang == 0 ? gpu::Abschnitt::MoverDeckend : gpu::Abschnitt::MoverGemischt, messen);
            for (const ModellBild& m : modelle) {
                std::string fm;
                stufenLage.objektNebel = nebelFuerIn(s.geo, m.ort);   // NEBEL2: Kartenmodelle ohne Abschnitte (R_ComputeFogNum)
                modellAufrufe += gpu::zeichneMover(*m.netz, &s.bilder, &s.geo, vp, m.welt, cam.pos, vorn, rechts, hoch, fokus, zeit,
                                                   gpu::kSpielLightmapFaktor, 0.0F, &fm, nullptr, lage, m.modellLicht ? &m.licht : nullptr);
                if (f.empty()) { f = fm; }
            }
            stufenLage.objektNebel = -1;
        }
        // Die Vorschau zeichnet im Spiegeldurchgang keinen Nebel (imSpiegelDurchgang).
        if (durchgang == 0 && !spiegel && g_app->showFog && !s.geo.nebel.empty()) {
            const Marke mk(gpu::Abschnitt::Nebel, messen);
            static const std::vector<gpu::FigurSchatten> kKeineFiguren;
            const std::vector<gpu::NebelGpu> nebel = nebelListeFuer(s.geo);
            aufrufe += gpu::zeichneNebel(s.netz, &s.bilder, &s.geo, vp, zeit, cam.pos, nebel, kKeineFiguren, &f);
            // Kartenmodelle mit dem Nebel ihres Ursprungs (wie die Vorschau, nebelFuer).
            for (const ModellBild& m : modelle) {
                std::string fn;
                modellAufrufe += gpu::zeichneNebel(*m.netz, &s.bilder, &s.geo, vp, zeit, cam.pos, nebel, kKeineFiguren, &fn, m.welt, nebelFuerIn(s.geo, m.ort));
            }
        }
    }
    aufrufe += modellAufrufe;
    if (!portal) {
        g_stand.modellAufrufe = modellAufrufe;
        // Das Wetter nach allem anderen: additiv, tiefengetestet (wie die Klingen der Vorschau).
        g_stand.wetterTeilchen = 0;
        if (g_app->zeigeWetter) {
            std::vector<gpu::KlingenQuad> teilchen;
            g_stand.wetterTeilchen = wetterTeilchenFuer(wq, true, teilchen, cam);
            if (!teilchen.empty()) {
                const Marke mk(gpu::Abschnitt::Wetter, messen);
                std::string fk;
                aufrufe += gpu::zeichneKlingen(teilchen, vp, &fk);
            }
        }
    }
    // p_render: das Gluehen in jeder Sicht - RB_DrawSurfs (tr_backend.cpp:1335-1389) laeuft fuer jedes RE_RenderScene bzw. jede
    // Spiegelsicht (R_MirrorViewBySurface -> R_RenderView -> eigenes drawSurfs-Kommando), auch fuer die Szene des Himmelsportals
    // (CG_DrawSkyBoxPortal) - jeweils in ihr Ziel, im Spiegel mit dessen Schnitt und Wicklung (setzeSpiegelung gilt noch)
    if (g_app->showGlow && s.bilder.found > 0 && aufrufe > 0) {
        const Marke mk(gpu::Abschnitt::Gluehen, messen);
        std::vector<gpu::GluehQuelle> gluehModelle;
        for (const ModellBild& m : modelle) {
            gpu::GluehQuelle q;
            q.mesh = m.netz;
            std::copy(m.welt, m.welt + 16, q.welt);
            q.modellLicht = m.licht;
            q.nebel = nebelFuerIn(s.geo, m.ort);
            gluehModelle.push_back(q);
        }
        // REST3c: der Nebel der Flaechen mit glow-Stufe geht mit ins Gluehen (RB_FogPass im Gluehdurchgang)
        const std::vector<gpu::NebelGpu> gluehNebel =
            (!spiegel && g_app->showFog) ? nebelListeFuer(s.geo) : std::vector<gpu::NebelGpu>{};
        gpu::gluehenNebel(&gluehNebel, cam.pos);
        // Die Effektteilchen mit glow-Stufe gehen mit ins Gluehen, der Rauch nach dem Schalter der Vorschau.
        gpu::gluehenEffekte(g_app->showEffects ? &effekte : nullptr);
        const int gl = gpu::zeichneGluehen(s.netz, &s.bilder, &s.geo, vp, zeit, gpu::kGluehBreite, gpu::kGluehHoehe, true, &f,
                                           (g_app->showEffects && g_app->rauchImGluehen) ? &effekte : nullptr, gluehModelle);
        aufrufe += gl;
        if (art == Sicht::Spiegel) { g_stand.spiegelGlueh = gl; }
    }
    if (!portal) {
        // r_gammaShaders (nur Movie Duels, die Quelle von OpenJK hat es nicht) - wie die Vorschau. NEBEL3 Punkt 1: nicht, wenn das
        // Echtzeit-Licht der Kamera noch darueber zeichnet (g_ohneTabelle) - die Tabelle kommt dann am Ende des Kamerabilds.
        if (regelwerkMovieDuels() && !g_ohneTabelle) {
            const Marke mk(gpu::Abschnitt::Gamma, messen);
            gpu::spielGammaAnwenden();
        }
    }
    if (spiegel) { gpu::setzeSpiegelung(false, nullptr, false); }
    return aufrufe;
}

}  // namespace

void* spielbildZeichnen(const std::shared_ptr<const std::string>& daten, std::uint64_t nummer, const std::string& kartenName, const karte::Kamera& k,
                        int breite, int hoehe, bool ohneTabelle) {
    if (!daten || breite <= 0 || hoehe <= 0 || !gpu::verfuegbar()) { return nullptr; }
    g_ohneTabelle = ohneTabelle;
    const auto t0 = std::chrono::steady_clock::now();
    if (g_szene.nummer != nummer && !aufbauen(*daten, nummer)) { return nullptr; }
    Szene& s = g_szene;
    if (!s.gueltig) { return nullptr; }
    s.kartenName = kartenName;
    gpu::szeneWaehlen(1);
    void* bild = nullptr;
    gpu::neuesBild();
    if (abschnitteMessen()) { gpu::bildBeginnt(); }
    gpu::setzeMultisample(multisampleWirksam(g_app->settings.rExtMultisample, regelwerkMovieDuels() && !regelwerkJediOutcast()));
    gpu::setzeHintergrund(s.hintergrund[0], s.hintergrund[1], s.hintergrund[2]);
    int aufrufe = 0;
    std::string fehlerText;
    const Camera cam = alsSpielKamera(k, breite, hoehe, editor().kameraE.sichtfeld);
    const float zeit = static_cast<float>(g_zeitFest >= 0.0 ? g_zeitFest : ImGui::GetTime());
    std::string f;
    // CG_DrawSkyBoxPortal: erst die Szene vom Ort des misc_skyportal aus, mit demselben Blick und Bildwinkel, samt
    // Himmelsbox; die Hauptszene zeichnet dann keinen Himmel (RDF_SKYBOXPORTAL) - dort steht das Portalbild. Ohne
    // Himmel (Schalter der Vorschau) nicht.
    g_stand.himmelPortal = false;
    g_stand.portalEffektEcken = 0;
    if (abschnitteMessen()) { gpu::beginneMessung(gpu::Abschnitt::Nebensicht); }
    if (s.portal && g_app->showSky) {
        gpu::waehleZiel(gpu::kZielKarteneditorPortal);
        if (gpu::bereiteZiel(breite, hoehe)) {
            Camera pk = cam;
            for (int i = 0; i < 3; ++i) { pk.pos[i] = s.portalOrt[i]; }
            std::string fp;
            g_stand.himmelPortal = sichtZeichnen(s, pk, breite, hoehe, zeit, Sicht::Himmel, fp) > 0;
        }
    }
    // rc609 P: Spiegel oder Portalkamera wie die Vorschau (spiegelFuer, R_MirrorViewBySurface): erst die zweite Sicht in
    // ihren Satz, ohne Himmelsportal (wie der Spiegeldurchgang der Vorschau, der vor dem Himmelsportal kommt).
    g_stand.spiegel = false;
    g_stand.portalKamera = false;
    g_stand.spiegelGlueh = 0;
    if (s.portalNummer != s.nummer || s.portalBilder != s.bilder.byShader.size()) {
        s.portalNummer = s.nummer;
        s.portalBilder = s.bilder.byShader.size();
        s.portalKarte = portalKarteAus(s.geo, s.bilder, s.entities);
    }
    PortalSicht ps;
    if (portalSichtFuer(s.portalKarte, s.geo, s.portale, cam, breite, hoehe, static_cast<double>(zeit) * 1000.0, ps)) {
        App::NebenSicht ns;
        nebenSichtAus(ps, ns);
        gpu::waehleZiel(gpu::kZielKarteneditorSpiegel);
        if (gpu::bereiteZiel(breite, hoehe)) {
            std::string fs;
            g_stand.spiegel = sichtZeichnen(s, cam, breite, hoehe, zeit, Sicht::Spiegel, fs, &ns) > 0;
            g_stand.portalKamera = g_stand.spiegel && ps.portal;
            std::copy(std::begin(ns.welt), std::end(ns.welt), g_stand.spiegelWelt);
            std::copy(std::begin(ns.schnitt), std::end(ns.schnitt), g_stand.spiegelSchnitt);
        }
    }
    if (abschnitteMessen()) { gpu::beendeMessung(gpu::Abschnitt::Nebensicht); }
    gpu::waehleZiel(gpu::kZielKarteneditor);
    if (gpu::bereiteZiel(breite, hoehe)) {
        if (g_stand.himmelPortal) { gpu::setzeHimmelPortal(gpu::kZielKarteneditorPortal); }
        if (g_stand.spiegel) { gpu::setzeSpiegelBild(gpu::kZielKarteneditorSpiegel); }
        aufrufe = sichtZeichnen(s, cam, breite, hoehe, zeit, Sicht::Haupt, f);
        gpu::setzeHimmelPortal(-1);
        gpu::setzeSpiegelBild(-1);
        bild = gpu::zielTextur();
        fehlerText = f;
    } else {
        fehlerText = "kein Renderziel";
    }
    gpu::waehleZiel(0);
    gpu::kartenPlaetze(g_stand.hoechstesBild, g_stand.hoechsteLightmap);
    g_stand.bildPlaetze = static_cast<int>(s.bilder.byShader.size());
    g_stand.lightmapPlaetze = static_cast<int>(s.geo.lightmaps.size());
    if (abschnitteMessen()) { gpu::bildFertig(); }
    gpu::szeneWaehlen(0);
    if (g_stand.nummer != nummer || (aufrufe > 0) != (g_stand.aufrufe > 0)) {
        diag::detail("Karten-Editor: Spielbild - " + std::to_string(aufrufe) + " Zeichenaufrufe" + (fehlerText.empty() ? std::string() : " (" + fehlerText + ")"));
    }
    g_stand.aufrufe = aufrufe;
    g_stand.nummer = nummer;
    g_stand.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return aufrufe > 0 ? bild : nullptr;
}

SpielbildStand spielbildStand() { return g_stand; }

// rc609 P: Spiegel und Portalkameras in der Echtzeit-Ansicht. Die Flaechen sind die Pinselseiten des Editors mit einem
// Portal-Shader (q3map2 schreibt sie als SF_FACE mit der Ebene der Seite, Normale nach aussen), die misc_portal_surface und
// ihre Kameras sind die Entities des Editors - so folgt die Sicht jedem Verschieben im naechsten Bild. Gewaehlt und
// abgebildet wird ueber denselben Code wie Vorschau und Spielbild (bhed/portalsicht). Patches mit Portal-Shader nimmt die
// Engine mit der Ebene aus den ersten drei Gitterecken (R_PlaneForSurface SF_GRID) - hier wie in der Vorschau nicht dabei.
bool echtPortalSicht(const karte::Kamera& k, int breite, int hoehe, float sichtfeld, std::size_t geoStand, PortalSicht& aus) {
    static std::size_t stand = static_cast<std::size_t>(-1);
    static std::vector<PortalFlaeche> flaechen;
    static std::vector<PortalSchirm> schirme;
    Editor& ed = editor();
    if (stand != geoStand) {
        stand = geoStand;
        flaechen.clear();
        std::vector<MapEntity> ents;
        std::map<std::string, int> rang;   // sortedIndex: die Shader in der Reihenfolge ihres ersten Auftretens
        // TEMPO Teil 3: je genauem Shadernamen einmal spielDarstellung fragen (sie haengt nur am Namen), der letzte vorweg
        struct Antwort {
            bool portal = false;
            bool unsichtbar = false;
            float portalWeite = 0;
        };
        std::unordered_map<std::string, Antwort> antworten;
        const std::string* letzterName = nullptr;
        Antwort letzte;
        ed.tempo.portalNachgeschlagen = 0;
        const auto antwort = [&](const std::string& sh) -> const Antwort& {
            if (letzterName != nullptr && *letzterName == sh) { return letzte; }
            auto it = antworten.find(sh);
            if (it == antworten.end()) {
                const SpielDarstellung& sd = spielDarstellung(sh);
                it = antworten.emplace(sh, Antwort{sd.portal, sd.unsichtbar, sd.portalWeite}).first;
                ++ed.tempo.portalNachgeschlagen;
            }
            letzterName = &sh;
            letzte = it->second;
            return letzte;
        };
        for (const auto& en : ed.karte.entitaeten()) {
            MapEntity m;
            m.classname = en->klassenname();
            for (const auto& [sk, sw] : en->schluessel()) {
                m.keys.emplace_back(sk, sw);
                if (sk == "targetname") { m.targetname = sw; }
                if (sk == "origin") { m.origin = sw; }
            }
            ents.push_back(std::move(m));
            if (!en->sichtbar()) { continue; }
            for (const auto& prim : en->kinder()) {
                if (prim->art() != karte::Primitiv::Art::Pinsel) { continue; }
                auto& pinsel = static_cast<karte::Pinsel&>(*prim);
                if (!pinsel.sichtbar()) { continue; }
                pinsel.bRep(ed.karte.kontext);
                for (const auto& fl : pinsel.flaechen()) {
                    if (!fl || !fl->traegtBei()) { continue; }
                    const Antwort& sd = antwort(fl->shader());
                    if (!sd.portal || sd.unsichtbar) { continue; }
                    const karte::Wicklung& w = fl->wicklung();
                    if (w.numpoints < 3) { continue; }
                    PortalFlaeche f;
                    const karte::Vektor3d& n = fl->ebene().normal();
                    for (int q = 0; q < 3; ++q) { f.ebene[q] = static_cast<float>(n[static_cast<std::size_t>(q)]); }
                    f.ebene[3] = static_cast<float>(fl->ebene().dist());
                    for (std::size_t i = 0; i < w.numpoints; ++i) {
                        f.ecken.push_back({static_cast<float>(w[i].vertex[0]), static_cast<float>(w[i].vertex[1]), static_cast<float>(w[i].vertex[2])});
                        f.normalen.push_back({f.ebene[0], f.ebene[1], f.ebene[2]});
                    }
                    for (std::size_t i = 1; i + 1 < w.numpoints; ++i) {
                        f.indizes.push_back(0);
                        f.indizes.push_back(static_cast<int>(i));
                        f.indizes.push_back(static_cast<int>(i + 1));
                    }
                    f.portalWeite = sd.portalWeite;
                    f.sortierung = rang.emplace(fl->shader(), static_cast<int>(rang.size())).first->second;
                    flaechen.push_back(std::move(f));
                }
            }
        }
        schirme = flaechen.empty() ? std::vector<PortalSchirm>{} : portalSchirme(ents, [](const MapEntity& e) { return gespawntImSpiel(e); });
    }
    if (flaechen.empty() || schirme.empty()) { return false; }
    const Camera cam = alsSpielKamera(k, breite, hoehe, sichtfeld);
    return portalSichtWaehlen(portalAugeAus(cam, breite, hoehe, karte::fernEbene(ed.kameraE)), flaechen, schirme,
                              (g_zeitFest >= 0.0 ? g_zeitFest : ImGui::GetTime()) * 1000.0, aus);
}
void spielbildZeitFest(double sekunden) { g_zeitFest = sekunden; }

// --- TESTER1811 Punkt 2: das Wetter der offenen Karte in der Echtzeit-Ansicht -------------------------------------------------------
//
// Wie das Spielbild (wetterTeilchenFuer, app_wetter.cpp), aber aus den Entities der offenen Karte statt einer gebauten .bsp: aendert
// der Nutzer eine Wetter-Entity, folgt das Bild. Wo es schneit (ContentsOutside), sagt die Kollision der Karte des Editors
// (karte::kollisionAusKarte, derselbe Bau wie "Im Editor spielen"); sie wird erst gebaut, wenn die Karte Wetter hat, und nach einer
// Aenderung der Geometrie erst, wenn diese 400 ms ruht (bis dahin gilt die vorige). WETTER615: eine neu geladene Karte (Open, New map,
// Open .bsp, zuletzt geoeffnete Karten - alle ueber Editor::ladeZaehler) baut ihre sofort; die der vorigen Karte gilt fuer sie nicht.
namespace {

struct EchtWetter {
    std::size_t geoStand = static_cast<std::size_t>(-1);
    std::size_t signatur = 0;
    bool klassen = false;                 // die Karte hat Wetter-Entities
    std::vector<MapEntity> entities;
    std::uint64_t nummer = 0;             // aendert sich mit den Entities (WetterQuelle::stand)
    std::shared_ptr<KollisionsKarte> kollision;
    std::size_t kollisionStand = static_cast<std::size_t>(-1);
    std::uint64_t kollisionNummer = 0;
    std::size_t kollisionLadung = static_cast<std::size_t>(-1);   // WETTER615: Editor::ladeZaehler der Karte, aus der sie gebaut ist
    std::chrono::steady_clock::time_point geaendert;
    std::chrono::steady_clock::time_point start;
    bool laeuft = false;
    // Movie Duels: gibt es Weather/<karte>.cfg? Je Kartenname und Stand der Spielordner einmal gefragt.
    bool mdGefragt = false;
    bool mdDatei = false;
    std::string mdKarte;
    std::uint64_t mdStand = 0;
};
EchtWetter g_echtWetter;
double g_echtWetterZeitFest = -1.0;

bool wetterKlasse(const std::string& k) {
    return k == "fx_rain" || k == "fx_snow" || k == "fx_wind" || k == "fx_spacedust" || k == "fx_lava";
}

std::vector<std::string> echtWetterParms(const std::string& shader) {
    const karte::ShaderEintrag* se = editor().karteSpiel ? editor().karteSpiel->inventar.shaderFinden(shader) : nullptr;
    return se != nullptr ? se->surfaceparms : std::vector<std::string>{};
}

}  // namespace

void echtWetterZeitFest(double ms) { g_echtWetterZeitFest = ms; }

std::string wetterKarte() {
    // WETTER615: die OFFENE Karte (Map_Name; unbenannt: keine). Bis rc614 stand hier Editor::letzteKarte - "LastMap", die beim
    // letzten Beenden offene Karte: unter Movie Duels galt die Weather-Datei jener Karte, und ein Kartenwechsel aenderte nichts.
    const Editor& ed = editor();
    return ed.name == "unnamed.map" ? std::string() : ed.name;
}

int echtWetterTeilchen(const karte::Kamera& k, int breite, int hoehe, std::size_t geoStand, std::vector<gpu::KlingenQuad>& aus,
                       std::vector<std::pair<std::size_t, std::string>>& abschnitte, bool& wartet) {
    Editor& ed = editor();
    EchtWetter& w = g_echtWetter;
    wartet = false;
    const std::string karteName = wetterKarte();
    const auto jetzt = std::chrono::steady_clock::now();
    if (!w.laeuft) {
        w.laeuft = true;
        w.start = jetzt;
    }
    // Die Wetter-Entities: ihre Schluessel je Bild (wenige), die Liste aller Entities nur bei einer Aenderung
    std::size_t sig = 1469598103934665603ULL;
    bool klassen = false;
    for (const auto& en : ed.karte.entitaeten()) {
        if (!wetterKlasse(en->klassenname())) { continue; }
        klassen = true;
        for (const auto& [s, v] : en->schluessel()) {
            for (const unsigned char c : s) { sig = (sig ^ c) * 1099511628211ULL; }
            sig = (sig ^ 0xFFU) * 1099511628211ULL;
            for (const unsigned char c : v) { sig = (sig ^ c) * 1099511628211ULL; }
            sig = (sig ^ 0xFEU) * 1099511628211ULL;
        }
    }
    // Movie Duels: Wetter kann auch aus Weather/<karte>.cfg kommen (IT_LoadWeatherParms) - ob es die Datei gibt
    bool mdDatei = false;
    if (regelwerkMovieDuels() && !regelwerkJediOutcast()) {
        const auto stand = static_cast<std::uint64_t>(g_app->texCacheStand);
        if (!w.mdGefragt || w.mdKarte != karteName || w.mdStand != stand) {
            w.mdGefragt = true;
            w.mdKarte = karteName;
            w.mdStand = stand;
            std::string name = karteName;
            const std::size_t st = name.find_last_of("/\\");
            if (st != std::string::npos) { name.erase(0, st + 1); }
            const std::size_t pt = name.find_last_of('.');
            if (pt != std::string::npos) { name.resize(pt); }
            std::string text;
            w.mdDatei = !name.empty() && readFromArchives("Weather/" + name + ".cfg", text);
        }
        mdDatei = w.mdDatei;
    }
    // Ohne Wetter in der Karte kostet es je Bild nur die Schleife oben: keine Liste der Entities, keine Kollision (sonst baute
    // jede Aenderung an der Geometrie einer grossen Karte beides neu)
    if (!klassen && !mdDatei) {
        w.geoStand = static_cast<std::size_t>(-1);
        w.klassen = false;
        if (w.kollision && w.kollisionLadung != ed.ladeZaehler) {   // WETTER615: Kollision und Entities einer anderen Karte freigeben
            w.kollision.reset();
            w.kollisionStand = static_cast<std::size_t>(-1);
            std::vector<MapEntity>().swap(w.entities);
        }
        return 0;
    }
    if (w.geoStand != geoStand || w.signatur != sig || w.klassen != klassen) {
        if (w.geoStand != geoStand) { w.geaendert = jetzt; }
        w.geoStand = geoStand;
        w.signatur = sig;
        w.klassen = klassen;
        w.entities = karte::mapEntitaeten(ed.karte);
        ++w.nummer;
    }
    // Die Kollision fuer ContentsOutside (nur mit Wetter in der Karte, siehe oben); die einer anderen Karte zaehlt nicht als vorige
    if (w.kollisionStand != geoStand && (!w.kollision || w.kollisionLadung != ed.ladeZaehler || g_echtWetterZeitFest >= 0.0 ||
                                         std::chrono::duration<double>(jetzt - w.geaendert).count() > 0.4)) {
        auto neu = std::make_shared<KollisionsKarte>();
        (void)karte::kollisionAusKarte(ed.karte, echtWetterParms, !regelwerkJediOutcast(), *neu);
        w.kollision = std::move(neu);
        w.kollisionStand = geoStand;
        w.kollisionLadung = ed.ladeZaehler;
        ++w.kollisionNummer;
    }
    // WETTER615: bis die Kollision zur Geometrie passt, zeichnet die Kamera weiter - auch wenn die vorige keine Teilchen liess (bis
    // rc614 blieb das Bild dann ohne Wetter stehen, bis zur naechsten Eingabe)
    wartet = w.kollisionStand != geoStand;
    WetterQuelle wq;
    wq.entities = &w.entities;
    wq.echtzeit = true;
    wq.geoNummer = w.kollisionNummer;
    wq.karte = karteName;
    wq.stand = w.nummer;
    wq.kollision = w.kollision;
    wq.ms = g_echtWetterZeitFest >= 0.0 ? g_echtWetterZeitFest : std::chrono::duration<double, std::milli>(jetzt - w.start).count();
    const Camera cam = alsSpielKamera(k, breite, hoehe, ed.kameraE.sichtfeld);
    return wetterTeilchenFuer(wq, true, aus, cam, &abschnitte);
}
double spielbildZeit() {
    // Selbsttest-Diagnose (TESTER1811): BHED_SPIELBILD_ZEIT=<Sekunden> haelt die Zeit der Stufen im Echtzeit-Licht fest (rgbGen wave,
    // tcMod ...), auch wenn ein Test sie freigibt - fuer Fotos, die sonst von der Phase eines Flackerns abhaengen
    static const double umgebung = [] {
        const char* v = std::getenv("BHED_SPIELBILD_ZEIT");
        return v != nullptr && v[0] != '\0' ? std::atof(v) : -1.0;
    }();
    if (umgebung >= 0.0) { return umgebung; }
    return g_zeitFest >= 0.0 ? g_zeitFest : ImGui::GetTime();
}

const BildRegister* spielbildRegister(std::uint64_t& nummer) {
    if (!g_szene.gueltig) { return nullptr; }
    nummer = g_szene.nummer;
    return &g_szene.bildRegister;
}

}  // namespace bhed::gui::karteneditor
