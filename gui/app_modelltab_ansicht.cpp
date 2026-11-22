// app_modelltab_ansicht.cpp - die Ansichten des Model-Tabs (Modell-Block 1a-1)
//
//   eine oder vier Ansichten (Oben, Vorne, Links, Perspektive; Alt+W), je ein
//   eigenes Renderziel (gpu::modellZielWaehlen), gezeichnet ueber den
//   Ghoul2-Weg des Mission-Tabs (zeichneFigurIn);
//   die Pose wie im Spiel: Primaer auf dem ganzen Skelett, Sekundaer ab einem
//   Knochen (Vorgabe lower_lumbar wie SET_ANIM_UPPER), zwischen zwei Bildern
//   gemischt (tr_ghoul2.cpp:1531) oder nicht (ModView "Interpolate");
//   Anbauten am Bolzen (G2_GetBoltMatrixLow: Knochen = Endmatrix *
//   BasePose, Tag-Flaeche = G2_ProcessSurfaceBolt2);
//   die Ueberlagerung wie ModView (Knochen als Bone-Objekte wie 3ds Max,
//   Tags, Normalen, Gewichte, Huelle, Ursprung, Risse, Auswahl);
//   Maus wie 3ds Max: Mitte schieben, Alt+Mitte kreisen, Strg+Alt+Mitte und
//   Rad zoomen, links waehlen (Strg dazu, Alt weg, Rahmen ziehen), Gizmo
//   W/E/R auf den gewaehlten Flaechen (aendert das Dokument, Strg+Z).
//
//   mb1a2 ported parts: ModView (r_surface.cpp, model.cpp; Raven Software, GNU General Public License version 2) and
//   Blender (weight_to_rgb, bone_octahedral_verts, MBRASTER: gizmo_axis_draw and the grid of overlay_grid.hh; Copyright (C)
//   Blender Authors, GNU General Public License version 2 or later). This file is part of BehavEd-Remake and licensed
//   under the GNU General Public License version 2 or later (LICENSE).
#include "app_internal.h"
#include "app_modelltab_knochen.h"   // AP13K: Knochen und Griffe als Formen, Durchsicht
#include "textumbruch.h"
#include "gpumap.h"

#include "bhed/gpucam.h"
#include "bhed/gpuskin.h"
#include "bhed/modell/dokument.h"
#include "bhed/modell/g2.h"
#include "bhed/modell/posiert.h"
#include "bhed/modell/rig.h"
#include "bhed/sicherschreiben.h"   // B24 (PRUEF6): das Foto wie die anderen Schreiber des Model-Tabs

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace bhed::gui {
namespace {

ModellTab& mt() { return g_app->mtab; }

constexpr float kPi = 3.14159265F;

// Die Achsen einer Ansicht (rechts = vorn x hoch wie AngleVectors). Wie 3ds Max und Blender: "Vorne" blickt entlang
// +Y (Blender Ziffernblock 1), "Hinten" entlang -Y, "Links" entlang +X, "Rechts" entlang -X. Eine Figur schaut in ihrer
// .glm nach -Y (REST M9: Gesichtsknochen leye/reye vor dem cranium, Sturmtruppler (0, -3,23, 2,98); die Engine dreht sie
// beim Zeichnen, kActorYawFix in gpuskin.h): "Vorne" zeigt ihr Gesicht. Bis REST zeigte "Vorne" den Ruecken.
void ansichtAchsen(AnsichtArt a, float r[3], float h[3], float v[3]) {
    const auto setze = [](float* x, float a0, float a1, float a2) {
        x[0] = a0;
        x[1] = a1;
        x[2] = a2;
    };
    switch (a) {
        case AnsichtArt::Oben:
            setze(r, 1, 0, 0), setze(h, 0, 1, 0), setze(v, 0, 0, -1);
            break;
        case AnsichtArt::Unten:
            // MBNAV: Blender (RV3D_VIEW_BOTTOM) zeigt von unten +X rechts und -Y oben, 3ds Max -X rechts und +Y oben
            if (modellBlender()) {
                setze(r, 1, 0, 0), setze(h, 0, -1, 0), setze(v, 0, 0, 1);
            } else {
                setze(r, -1, 0, 0), setze(h, 0, 1, 0), setze(v, 0, 0, 1);
            }
            break;
        case AnsichtArt::Vorne:   // Blender Ziffernblock 1
            setze(r, 1, 0, 0), setze(h, 0, 0, 1), setze(v, 0, 1, 0);
            break;
        case AnsichtArt::Links:
            setze(r, 0, -1, 0), setze(h, 0, 0, 1), setze(v, 1, 0, 0);
            break;
        case AnsichtArt::Hinten:   // mb1a2: Blender Strg+Ziffernblock 1
            setze(r, -1, 0, 0), setze(h, 0, 0, 1), setze(v, 0, -1, 0);
            break;
        case AnsichtArt::Rechts:   // mb1a2: Blender Ziffernblock 3
            setze(r, 0, 1, 0), setze(h, 0, 0, 1), setze(v, -1, 0, 0);
            break;
        case AnsichtArt::Perspektive: {
            Camera c = g_app->modelCam;
            c.right(r);
            c.up(h);
            c.forward(v);
            break;
        }
        case AnsichtArt::Orthographisch: {   // MBKOPF: frei gedreht (Max "Orthographic", Blender "User Orthographic")
            Camera c;
            for (int k = 0; k < 3; ++k) { c.angles[k] = mt().orthoWinkel[k]; }
            c.right(r);
            c.up(h);
            c.forward(v);
            break;
        }
    }
}

Str ansichtName(AnsichtArt a) {
    switch (a) {
        case AnsichtArt::Oben: return Str::MbAnsichtOben;
        case AnsichtArt::Vorne: return Str::MbAnsichtVorne;
        case AnsichtArt::Links: return Str::MbAnsichtLinks;
        case AnsichtArt::Unten: return Str::MbAnsichtUnten;
        case AnsichtArt::Hinten: return Str::MbAnsichtHinten;
        case AnsichtArt::Rechts: return Str::MbAnsichtRechts;
        case AnsichtArt::Orthographisch: return Str::MkOrtho;
        case AnsichtArt::Perspektive: break;
    }
    return Str::MbAnsichtPersp;
}

void baueSicht(const ModellAnsicht& a, int w, int h, float* vp) {
    if (a.art == AnsichtArt::Perspektive) {
        gpu::baueViewProj(g_app->modelCam, w, h, 1.0F, 8192.0F, vp);
        return;
    }
    float r[3];
    float o[3];
    float v[3];
    ansichtAchsen(a.art, r, o, v);
    gpu::baueOrtho(r, o, v, a.mitte, a.halbHoehe, w, h, 4096.0F, vp);
}

// Welt -> Schirm ueber die Matrix der Ansicht; `tiefe` z/w (0 nah, 1 fern).
bool aufSchirm(const ModellAnsicht& a, const float p[3], ImVec2& out, float* tiefe = nullptr) {
    const float* m = a.viewProj;
    const float x = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3];
    const float y = m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7];
    const float z = m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11];
    const float w = m[12] * p[0] + m[13] * p[1] + m[14] * p[2] + m[15];
    if (w <= 1e-3F) { return false; }
    out = ImVec2{a.lo[0] + (x / w * 0.5F + 0.5F) * a.groesse[0], a.lo[1] + (0.5F - y / w * 0.5F) * a.groesse[1]};
    if (tiefe != nullptr) { *tiefe = z / w; }
    return true;
}

// --- Pose und Haut auf der CPU ----------------------------------------------------------------

std::vector<BoneMatrix> g_knochen;           // skinM je Knochen (baueKnochenmatrizen)
bool g_bindepose = true;                     // mbvers: die Pose ist exakt die Bindepose (modell::bindepose) oder es gibt kein Skelett
int g_poseStand = 0;                         // zaehlt jede neue Pose
int g_posiertBeiStand = -1;                  // Stufe 3: dok.stand() beim letzten posieren()
std::vector<std::vector<std::array<float, 3>>> g_haut;   // verformte Ecken der Anzeige je Flaeche
int g_hautPose = -1;
int g_hautAnzeige = -1;

int naechstesBild(const AnimEntry& e, int f) {
    if (f + 1 < e.firstFrame + e.numFrames) { return f + 1; }
    const bool schleife = g_app->loopMode == 1 || (g_app->loopMode == 0 && e.loopFrame >= 0);
    return schleife ? e.firstFrame + std::max(e.loopFrame, 0) : f;
}

// Die Pose wie im Spiel: Primaer auf allen Knochen, Sekundaer ab
// sekundaerKnochen (BoneFrameOverride wie SET_ANIM_UPPER auf lower_lumbar),
// gemischt nach dem Bruchteil des Bildes (Interpolation an) oder nicht.
void posieren() {
    ModellTab& t = mt();
    const GlaAnimation& a = g_app->anim;
    g_app->modellWelt.clear();
    g_knochen.clear();
    g_bindepose = true;
    ++g_poseStand;
    // mbvers: ein Modell ohne Skelett (.md3, neues Requisit) bekommt keine Pose. Das Skelett der Figur davor bleibt geladen
    // (g_app->anim), gilt ihm aber nicht: seine Ecken haengen nur der Form halber an Knochen 0 (ausMd3, grundkoerper), und
    // mit dessen Matrix stuende es um den Weg von model_root versetzt in der Ansicht - nicht dort, wo die Datei es fuehrt.
    if (a.bones.empty() || a.numFrames <= 0 || t.dok.inhalt().herkunft == modell::Herkunft::Md3) { return; }
    const int bilder = a.bildZahl();
    const int fA = std::clamp(g_app->animFrame, 0, bilder - 1);
    int fB = fA;
    float anteil = 0.0F;
    const bool primaer = g_app->animIndex >= 0 && static_cast<std::size_t>(g_app->animIndex) < g_app->animList.size();
    if (t.interpolieren && primaer) {
        fB = std::clamp(naechstesBild(g_app->animList[static_cast<std::size_t>(g_app->animIndex)], fA), 0, bilder - 1);
        anteil = std::clamp(g_app->animTime, 0.0F, 1.0F);
    } else if (t.interpolieren && g_app->animPlaying) {
        // MODELLTAB: ohne Sequenz laeuft das Abspielen ueber das aktive Zeitsegment (ab Werk die ganze Datei)
        const ModellSegment g = modellZeitSegment();
        if (g.animiert) {
            fB = std::clamp(fA < g.letztes() ? fA + 1 : (g_app->loopMode == 1 ? g.erstes : fA), 0, bilder - 1);
            anteil = std::clamp(g_app->animTime, 0.0F, 1.0F);
        }
    }
    std::vector<BoneFrameOverride> ueber;
    if (t.sekundaer >= 0 && static_cast<std::size_t>(t.sekundaer) < g_app->animList.size()) {
        const AnimEntry& s = g_app->animList[static_cast<std::size_t>(t.sekundaer)];
        BoneFrameOverride o;
        o.bone = boneIndex(a, t.sekundaerKnochen);
        o.frame = std::clamp(t.sekFrame, 0, bilder - 1);
        if (t.interpolieren) {
            o.next = std::clamp(naechstesBild(s, o.frame), 0, bilder - 1);
            o.fraction = std::clamp(t.sekZeit, 0.0F, 1.0F);
        }
        if (o.bone >= 0) { ueber.push_back(o); }
    }
    // TEST1411 N: im Setup-Modus steht die Figur in ihrer Setup-Pose - der Grundstellung der GLA (CAT: "Setup mode is completely static",
    // die Figur kehrt in ihre Setup-Pose zurueck; Blender: Edit Mode der Armatur zeigt die Ruhestellung) - ohne Sequenz und ohne Schluessel
    if (modellAnimSetup()) {
        g_app->modellWelt = modell::grundstellung(a.bones);
        gpu::baueKnochenmatrizen(g_app->modellWelt, a.bones, g_knochen);
        return;   // g_bindepose bleibt true: das Gezeigte ist die Bindepose
    }
    // Stufe 3: die Schluessel des Control Rigs (FK wie G2API_SetBoneAngles POSTMULT, siehe bhed/modell/rig.h)
    std::vector<std::pair<int, BoneMatrix>> rigM;
    modellRigNachMal(fA, fB, anteil, rigM, ueber);   // Stufe 4: mit IK (auf derselben Welt wie unten)
    a.worldMatricesLerp(fA, fB, anteil, ueber, rigM, g_app->modellWelt);
    (void)modellRtPose(g_app->modellWelt);   // Stufe 5: die Vorschau des Retargetings (gepackt wie im Spiel)
    gpu::baueKnochenmatrizen(g_app->modellWelt, a.bones, g_knochen);
    g_bindepose = modell::bindepose(a.bones, g_app->modellWelt);
    // ENTSCHEID3A (B11): Skin aus wie 3ds Max - die Haut steht in der Bindepose (ihre Knochenmatrizen sind die Einheit), die Knochen
    // behalten ihre Pose (modellWelt); gezeigt, gewaehlt und bearbeitet wird wie in der Bindepose
    if (modellEnt3aSkinAus()) {
        for (BoneMatrix& m : g_knochen) { m = BoneMatrix::identity(); }
        g_bindepose = true;
    }
}

// mbvers: die Pose, in der bearbeitet wird (Knochenmatrizen wie gezeigt) - leer ohne Skelett und in der exakten Bindepose:
// dort ist das Gezeigte die Bindepose selbst, und das Bearbeiten rechnet wie bisher (bitgleich). Das Modell ohne Skelett
// wird hier noch einmal gefragt: im Bild, in dem ein Requisit die Figur abloest (Create auf leerem Dokument legt es selbst
// an), stehen in g_knochen noch die Knochen der Figur.
const std::vector<BoneMatrix>& bearbeitungsPose() {
    static const std::vector<BoneMatrix> keine;
    return g_bindepose || mt().dok.inhalt().herkunft == modell::Herkunft::Md3 ? keine : g_knochen;
}

void verforme(const GlmVertex& v, float out[3]) { modell::gezeigterOrt(g_knochen, v, out); }

const std::vector<std::vector<std::array<float, 3>>>& haut() {
    const ModellTab& t = mt();
    if (g_hautPose == g_poseStand && g_hautAnzeige == t.neuGebaut) { return g_haut; }
    g_haut.assign(t.anzeige.surfaces.size(), {});
    for (std::size_t i = 0; i < t.anzeige.surfaces.size(); ++i) {
        const GlmSurface& s = t.anzeige.surfaces[i];
        g_haut[i].resize(s.verts.size());
        for (std::size_t k = 0; k < s.verts.size(); ++k) { verforme(s.verts[k], g_haut[i][k].data()); }
    }
    g_hautPose = g_poseStand;
    g_hautAnzeige = t.neuGebaut;
    return g_haut;
}

bool gezeichnet(std::size_t i) {
    const ModellTab& t = mt();
    // mb1a2: auch nicht, was im Explorer ausgeblendet ist (Auswahl, Rahmen, Pinsel, Grenzen gehen daran vorbei)
    return i < t.gezeichnet.size() && t.gezeichnet[i] != 0 && !modellTeilVersteckt(static_cast<int>(i));
}

// Die Grenzen der gewaehlten (oder aller gezeichneten) Flaechen in der Pose.
bool grenzen(bool nurAuswahl, float mn[3], float mx[3]) {
    const ModellTab& t = mt();
    const auto& h = haut();
    bool da = false;
    if (nurAuswahl && t.auswahlArt != AuswahlArt::Objekt) {   // mb1a2: die gewaehlten Ecken
        for (const modell::EckOrt& o : t.eckenWahl) {
            if (o.teil < 0 || static_cast<std::size_t>(o.teil) >= h.size() || o.ecke < 0 ||
                static_cast<std::size_t>(o.ecke) >= h[static_cast<std::size_t>(o.teil)].size()) {
                continue;
            }
            const auto& p = h[static_cast<std::size_t>(o.teil)][static_cast<std::size_t>(o.ecke)];
            for (int k = 0; k < 3; ++k) {
                mn[k] = da ? std::min(mn[k], p[static_cast<std::size_t>(k)]) : p[static_cast<std::size_t>(k)];
                mx[k] = da ? std::max(mx[k], p[static_cast<std::size_t>(k)]) : p[static_cast<std::size_t>(k)];
            }
            da = true;
        }
        return da;
    }
    for (std::size_t i = 0; i < h.size(); ++i) {
        const bool rein = nurAuswahl ? std::find(t.auswahl.begin(), t.auswahl.end(), static_cast<int>(i)) != t.auswahl.end() : gezeichnet(i);
        if (!rein) { continue; }
        for (const auto& p : h[i]) {
            for (int k = 0; k < 3; ++k) {
                mn[k] = da ? std::min(mn[k], p[static_cast<std::size_t>(k)]) : p[static_cast<std::size_t>(k)];
                mx[k] = da ? std::max(mx[k], p[static_cast<std::size_t>(k)]) : p[static_cast<std::size_t>(k)];
            }
            da = true;
        }
    }
    return da;
}

// --- Anbauten und Boden ---------------------------------------------------------------------

// Die Stellung eines Anbaus (4x4 zeilenweise) in der Figur.
bool anbauWelt(const ModellAnbau& a, float welt[16]) {
    BoneMatrix m;
    if (a.knochen) {
        // G2_GetBoltMatrixLow: Knochen = Endmatrix * BasePose - die Weltmatrix aus worldMatrices.
        const int b = boneIndex(g_app->anim, a.ziel);
        if (b < 0 || static_cast<std::size_t>(b) >= g_app->modellWelt.size()) { return false; }
        m = g_app->modellWelt[static_cast<std::size_t>(b)];
    } else {
        const int s = surfaceIndex(g_app->model, a.ziel);
        if (s < 0) { return false; }
        const bool ok = g_app->modellWelt.empty() ? boltMatrixRigid(g_app->model, s, m)
                                                  : boltMatrix(g_app->model, s, g_app->modellWelt, g_app->anim, m);
        if (!ok) { return false; }
    }
    const float einheit[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    gpu::baueGriffWelt(einheit, m, welt);
    return true;
}

// Ein Rechteck als zwei Dreiecke, beidseitig (der graue Boden).
void viereck(GlmSurface& s, float x0, float y0, float x1, float y1, float z) {
    const auto ecke = [&](float x, float y) {
        GlmVertex v;
        v.xyz[0] = x;
        v.xyz[1] = y;
        v.xyz[2] = z;
        v.normal[2] = 1.0F;
        v.weights[0] = 1.0F;
        s.verts.push_back(v);
    };
    const auto b = static_cast<std::uint32_t>(s.verts.size());
    ecke(x0, y0);
    ecke(x1, y0);
    ecke(x1, y1);
    ecke(x0, y1);
    for (const std::uint32_t i : {0U, 1U, 2U, 0U, 2U, 3U, 0U, 2U, 1U, 0U, 3U, 2U}) { s.indexes.push_back(b + i); }
}

// Der graue Boden (ModView: grau, Hoehe einstellbar) als Figur ohne Bild - die helle Ersatzfarbe des Modellfensters. Das
// Raster (G) zeichnet seit MBRASTER ein eigener Durchgang (rasterFuer, gpu::ModellRaster).
const GlmModel& bodenModell(float z, float groesse) {
    static GlmModel m;
    static std::string schluessel;
    char k[64];
    std::snprintf(k, sizeof k, "%.2f|%.1f", static_cast<double>(z), static_cast<double>(groesse));
    if (schluessel == k) { return m; }
    GlmModel neu;
    neu.name = "boden";
    GlmSurface s;
    s.name = "boden";
    viereck(s, -groesse, -groesse, groesse, groesse, z);
    neu.surfaces.push_back(std::move(s));
    m = std::move(neu);
    schluessel = k;
    return m;
}

// --- MBRASTER: das Bodenraster -----------------------------------------------------------------------------------
//
// shank 10.11.: "ich habe gesehen es gibt im model Tab keinen boden wie in 3ds max oder blender. Kann man den einfuegen einen
// grid". Wie 3ds Max (Home Grid; Grid and Snap Settings > Home Grid) bzw. Blender (Overlays > Guides; overlay_grid.hh init_3d
// und sync_view, Blender 5.0). Die Linien zeichnet gpu::zeichneModellAnsicht (ModellRaster), hier stehen Ebene, Lage, Stufen
// und Farben. Die Ebene liegt in Bodenhoehe (an.bodenZ, ab Werk -24 wie ModView und DEFAULT_MINS_2): 3ds Max und Blender legen
// ihr Raster auf Z = 0, eine JKA-Figur hat ihren Ursprung aber in der Huefte.

float helligkeit3(const float c[3]) { return c[0] * 0.30F + c[1] * 0.59F + c[2] * 0.11F; }

void achsVektor(float* v, int achse) {
    v[0] = v[1] = v[2] = 0.0F;
    v[achse] = 1.0F;
}

// 3ds Max (Customize User Interface > Colors; Themen ame-dark.clrx / ame-light.clrx von 3ds Max 2027): GridIntensity #696969
// (dunkel) bzw. #9e9e9e (hell) fuer die Linien, "Grid" #000000 fuer die Weltachsen. Die Hauptlinie ist dunkler als die
// Nebenlinie (Hilfe "Home Grid": "heavier or major lines"), Max nennt keinen Wert: 3/4 der Helligkeit - so bleibt sie auf dem
// hellsten Grau des Verlaufs (56) sichtbar (79).
void maxFarben(const float hg[3], gpu::ModellRaster& r) {
    const float neben = (helligkeit3(hg) >= 0.5F ? 158.0F : 105.0F) / 255.0F;
    const float haupt = neben * 0.75F;
    for (int k = 0; k < 3; ++k) {
        r.neben[k] = neben;
        r.haupt[k] = haupt;
        r.achseU[k] = 0.0F;
        r.achseV[k] = 0.0F;
    }
    r.neben[3] = r.haupt[3] = r.achseU[3] = r.achseV[3] = 1.0F;
}

// Blender 5.0 overlay_instance.cc mit dem Thema userdef_default_theme.c: grid = TH_GRID (#545454, Alpha 0x80) um +10 heller;
// grid_emphasis = TH_GRID_MAJOR (#545454) um +20 heller, wenn der Hintergrund dunkler ist als das Raster, sonst um -10;
// die Achsen = TH_GRID zu 0,85 mit TH_AXIS_X/Y/Z (#ff3352, #8bdc00, #2890ff) gemischt und um (grid_axis_brightness 0,46 * 2 - 1)
// * 255 = -20 verschoben (UI_GetThemeColorBlendShade4fv: floor je Kanal).
void blenderFarben(const float hg[3], gpu::ModellRaster& r, float achse[3][4]) {
    const float g = (0x54 + 10) / 255.0F;
    const bool hgDunkler = g * 3.0F + 0.12F > hg[0] + hg[1] + hg[2];
    const float e = static_cast<float>(0x54 + (hgDunkler ? 20 : -10)) / 255.0F;
    for (int k = 0; k < 3; ++k) {
        r.neben[k] = g;
        r.haupt[k] = e;
    }
    r.neben[3] = static_cast<float>(0x80) / 255.0F;
    r.haupt[3] = 1.0F;
    static const int kAchse[3][3] = {{0xFF, 0x33, 0x52}, {0x8B, 0xDC, 0x00}, {0x28, 0x90, 0xFF}};
    for (int a = 0; a < 3; ++a) {
        for (int k = 0; k < 3; ++k) {
            const int c = -20 + static_cast<int>(std::floor(0.15F * 0x54 + 0.85F * static_cast<float>(kAchse[a][k])));
            achse[a][k] = static_cast<float>(std::clamp(c, 0, 255)) / 255.0F;
        }
        achse[a][3] = 1.0F;
    }
}

// Die Linien des Bodenrasters dieser Ansicht (Hoehe des Ziels in Bildpunkten fuer die Stufe in den Orthoansichten).
std::vector<gpu::ModellRaster> rasterFuer(const ModellAnsicht& a, int w, int h) {
    std::vector<gpu::ModellRaster> liste;
    const ModellSchattierung& sch = a.sch;
    const bool bl = modellBlender();
    const Settings& st = g_app->settings;
    const float abstand = std::clamp(st.modellRasterAbstand, 0.125F, 1024.0F);
    const float teilung = static_cast<float>(std::clamp(st.modellRasterHaupt, 2, 100));
    const float boden = mt().an.bodenZ;
    const bool persp = a.art == AnsichtArt::Perspektive;
    // Blender: in der Perspektive und der freien Ansicht (RV3D_VIEW_USER) der Boden auf der Ebene XY, sonst die Ebene der Ansicht
    const bool frei = persp || a.art == AnsichtArt::Orthographisch;
    const int normale = modellRasterNormale(a.art);
    const int achseU = normale == 0 ? 1 : 0;   // XY: X und Y, XZ: X und Z, YZ: Y und Z
    const int achseV = normale == 2 ? 1 : 2;
    float hg[3];
    modellHintergrundFarbe(hg);
    float rechts[3];
    float hoch[3];
    float blick[3];
    ansichtAchsen(a.art, rechts, hoch, blick);
    gpu::ModellRaster r;
    r.blender = bl;
    r.perspektive = persp;
    r.hinten = !frei;
    r.ebeneXY = bl && frei && !persp;
    // 3ds Max: G schaltet das ganze Home Grid; Blender: Grid in den Achsenansichten, Floor sonst, die Achsen einzeln
    r.gitter = bl ? (frei ? sch.rasterBoden : sch.raster) : sch.raster;
    r.ursprung[2] = boden;
    achsVektor(r.u, achseU);
    achsVektor(r.v, achseV);
    achsVektor(r.normale, normale);
    float achse[3][4]{};
    if (bl) {
        blenderFarben(hg, r, achse);
        std::memcpy(r.achseU, achse[achseU], sizeof r.achseU);
        std::memcpy(r.achseV, achse[achseV], sizeof r.achseV);
        if (!sch.achsen[achseU]) { r.achseU[3] = 0.0F; }
        if (!sch.achsen[achseV]) { r.achseV[3] = 0.0F; }
    } else {
        maxFarben(hg, r);
        if (!sch.raster) { r.achseU[3] = r.achseV[3] = 0.0F; }
    }
    for (int k = 0; k < 3; ++k) {
        r.kamera[k] = g_app->modelCam.pos[k];
        r.rechts[k] = rechts[k];
        r.rueck[k] = -blick[k];
    }
    const float pxJeEinheit = static_cast<float>(h) / std::max(2.0F * a.halbHoehe, 1e-3F);
    if (bl) {
        // view3d_grid_steps_ex ohne Einheitensystem: scale * subdiv^i, in den Achsenansichten "3 more subdivisions"
        float s = abstand;
        if (!frei) { s /= teilung * teilung * teilung; }
        for (float& x : r.stufen) {
            x = s;
            s *= teilung;
        }
    } else {
        // 3ds Max: in den Orthoansichten waechst der Abstand mit dem Zoom ("the grid expands indefinitely to keep major
        // divisions"), feiner als der Rasterabstand wird er nicht ("Inhibit Grid Subdivision Below Grid Spacing", ab Werk an);
        // gewechselt wird, wenn die Nebenlinien naeher als 4 Bildpunkte stuenden (Blender: "the grid begins to appear when it
        // comprises 4 pixels" - Max nennt keine Schwelle). In der Perspektive bleibt es fest ("Inhibit Perspective View Grid
        // Resize", ab Werk an).
        float neben = abstand;
        while (!persp && neben * pxJeEinheit < 4.0F && neben < 1.0e6F) { neben *= teilung; }
        r.stufen[0] = neben;
        r.stufen[1] = neben * teilung;
    }
    const float breitHoch = std::max(static_cast<float>(w) / std::max(static_cast<float>(h), 1.0F), 1.0F);
    if (persp && bl) {
        // Blender: um den Ort der Kamera auf der Ebene, so gross wie die Sichtweite (clip_end; hier 8192 wie baueSicht), ab der
        // halben Sichtweite ausgeblendet (grid_buf.distance = clip_end / 2)
        r.mitte[0] = r.kamera[0];
        r.mitte[1] = r.kamera[1];
        r.mitte[2] = boden;
        r.halb = 8192.0F;
        r.fern = 4096.0F;
    } else if (persp) {
        // 3ds Max: fest um den Ursprung, "Perspective View Grid Extent" Linien weit (ab Werk 7: halbe Groesse 7 * Abstand)
        r.ausdehnung = abstand * static_cast<float>(std::clamp(st.modellRasterAusdehnung, 1, 1000));
        r.mitte[2] = boden;
        r.halb = r.ausdehnung + abstand;
    } else if (frei) {
        // freie Orthoansicht: die Bodenebene um den Punkt, der in der Bildmitte liegt
        const float tz = std::fabs(blick[2]) > 1e-3F ? (boden - a.mitte[2]) / blick[2] : 0.0F;
        for (int k = 0; k < 3; ++k) { r.mitte[k] = a.mitte[k] + blick[k] * tz; }
        r.mitte[2] = boden;
        r.halb = std::min(a.halbHoehe * breitHoch / std::max(std::fabs(blick[2]), 0.05F) * 1.5F, 65536.0F);
    } else {
        // feste Orthoansicht: in der Bildebene durch den Ursprung des Rasters, bildfuellend
        for (int k = 0; k < 3; ++k) { r.mitte[k] = a.mitte[k]; }
        r.mitte[normale] = r.ursprung[normale];
        r.halb = a.halbHoehe * breitHoch * 1.5F;
    }
    if (r.gitter || r.achseU[3] > 0.0F || r.achseV[3] > 0.0F) { liste.push_back(r); }
    // Blender: die Z-Achse in der Perspektive und der freien Ansicht senkrecht durch den Ursprung, auf der Ebene XZ oder YZ, die
    // der Kamera am meisten zugewandt ist (overlay_grid.hh sync_view)
    if (bl && frei && sch.achsen[2]) {
        gpu::ModellRaster z = r;
        z.gitter = false;
        z.ebeneXY = false;
        const int n = std::fabs(blick[0]) < std::fabs(blick[1]) ? 1 : 0;
        achsVektor(z.normale, n);
        achsVektor(z.u, n == 1 ? 0 : 1);
        achsVektor(z.v, 2);
        z.achseU[3] = 0.0F;
        std::memcpy(z.achseV, achse[2], sizeof z.achseV);
        for (int k = 0; k < 3; ++k) { z.mitte[k] = persp ? r.kamera[k] : a.mitte[k]; }
        z.mitte[n] = 0.0F;
        z.halb = persp ? 8192.0F : r.halb;
        liste.push_back(z);
    }
    return liste;
}

// Was das Raster einer Ansicht bestimmt (fuer den Stand, nach dem sie neu gezeichnet wird).
std::string rasterStand(const ModellAnsicht& a) {
    const ModellSchattierung& s = a.sch;
    const Settings& st = g_app->settings;
    char k[160];
    std::snprintf(k, sizeof k, "|r%d%d%d%d%d%d|%.3f|%d|%d|%.2f|%d|%d", s.raster ? 1 : 0, s.rasterBoden ? 1 : 0, s.achsen[0] ? 1 : 0, s.achsen[1] ? 1 : 0,
                  s.achsen[2] ? 1 : 0, modellBlender() ? 1 : 0, static_cast<double>(st.modellRasterAbstand), st.modellRasterHaupt, st.modellRasterAusdehnung,
                  static_cast<double>(mt().an.bodenZ), st.modellHintergrund, mt().silhouette ? 1 : 0);
    return k;
}

// --- Ueberlagerung ---------------------------------------------------------------------------

void linie(ImDrawList* dl, const ModellAnsicht& a, const float p[3], const float q[3], ImU32 farbe, float dicke = 1.0F) {
    ImVec2 sp;
    ImVec2 sq;
    if (aufSchirm(a, p, sp) && aufSchirm(a, q, sq)) { dl->AddLine(sp, sq, farbe, dicke); }
}

void kasten(ImDrawList* dl, const ModellAnsicht& a, const float mn[3], const float mx[3], ImU32 farbe) {
    for (int k = 0; k < 12; ++k) {
        // die zwoelf Kanten: je Achse vier
        const int achse = k / 4;
        const int u = (achse + 1) % 3;
        const int v = (achse + 2) % 3;
        float p[3];
        float q[3];
        p[achse] = mn[achse];
        q[achse] = mx[achse];
        p[u] = q[u] = (k & 1) != 0 ? mx[u] : mn[u];
        p[v] = q[v] = (k & 2) != 0 ? mx[v] : mn[v];
        linie(dl, a, p, q, farbe);
    }
}

// AP13K: die Knochen (bis rc611 hier als Linien der Ueberlagerung: knochenZeichnen) stehen jetzt als Formen im Bild der Ansicht -
// Bone-Kasten, Oktaeder, Stick, B-Bone, Huelle, Draht und die Rig-Stile in gui/app_modelltab_knochen.cpp (modellKdFormen in
// zeichenArt). Nur so kann die Figur sie verdecken ("Im Vordergrund" aus) und die Durchsicht sie toenen.

// MBKOPF (4a, shank 10.11.: "die sachen scheinen auch keine funktion zu haben"): Ecken-/Dreiecksnummern und der
// Riss-Finder zeigen sich nur an der gewaehlten Flaeche (ModView: "Show vertex indexes" an der gewaehlten Flaeche) -
// ohne Auswahl sagt die Ansicht, was fehlt, statt still nichts zu zeigen.
void ueberlagerungHinweise(const ModellAnsicht& a, ImDrawList* dl) {
    const ModellTab& t = mt();
    const ModellAnzeige& z = t.an;
    if (!(z.eckNummern || z.dreieckNummern || z.risse) || !t.auswahl.empty() || g_app->model.empty()) { return; }
    std::string was;
    const std::pair<bool, Str> schalter[3] = {{z.eckNummern, Str::MkEckNummern}, {z.dreieckNummern, Str::MkDreieckNummern}, {z.risse, Str::MkRisse}};
    for (const auto& [an, text] : schalter) {
        if (!an) { continue; }
        was += (was.empty() ? "" : ", ") + std::string(tr(text));
    }
    char zeile[400];
    std::snprintf(zeile, sizeof zeile, tr(Str::MkBrauchtFlaeche), was.c_str());
    const float y = a.lo[1] + ImGui::GetFontSize() + 10.0F;   // unter der Kopfzeile (auch im Foto, das eigene Bildpunkte hat)
    const ImVec2 o{a.lo[0] + 6.0F, y};
    const ImVec2 g = cjkTextSize(zeile, nullptr, false, a.groesse[0] - 12.0F);
    dl->AddRectFilled(ImVec2{o.x - 3.0F, o.y - 1.0F}, ImVec2{o.x + g.x + 3.0F, o.y + g.y + 1.0F}, IM_COL32(0, 0, 0, 150), 3.0F);
    cjkAddText(dl, nullptr, 0.0F, o, IM_COL32(255, 220, 90, 255), zeile, nullptr, a.groesse[0] - 12.0F);
    ++mt().ueber[13];
}

// MBKOPF: Statistik (7) je Ansicht - in der Ueberlagerung, damit auch das Foto sie zeigt
void statistikZeichnen(const ModellAnsicht& a, ImDrawList* dl) {
    ModellTab& t = mt();
    if (!a.sch.statistik) { return; }
    int fl = 0;
    int dr = 0;
    int ec = 0;
    for (std::size_t i = 0; i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i)) { continue; }
        ++fl;
        dr += static_cast<int>(t.anzeige.surfaces[i].indexes.size() / 3U);
        ec += static_cast<int>(t.anzeige.surfaces[i].verts.size());
    }
    char z[200];
    std::snprintf(z, sizeof z, trN(Str::MbStatistik, fl, dr, ec), fl, dr, ec);
    dl->AddText(ImVec2{a.lo[0] + 6.0F, a.lo[1] + a.groesse[1] - ImGui::GetFontSize() * 1.4F}, modellUeberGrund(1.0F, false), z);   // TEST1411 M
    ++t.ueber[14];
}

void ueberlagerung(const ModellAnsicht& a, ImDrawList* dl) {
    ModellTab& t = mt();
    const ImVec2 lo{a.lo[0], a.lo[1]};
    const ImVec2 hi{a.lo[0] + a.groesse[0], a.lo[1] + a.groesse[1]};
    dl->PushClipRect(lo, hi, true);
    const ModellAnzeige& z = t.an;
    const bool brauchtHaut = z.normalen || z.gewichte || z.huelle || z.risse || z.tags || z.klammer || !t.auswahl.empty() || !t.eckenWahl.empty();
    const auto& h = brauchtHaut ? haut() : g_haut;
    modellGewichteBereichSchritt();   // AP8 (W10): im Bereich Weights sind die Knochen ab Werk an
    if (z.ursprung) {
        const float o[3] = {0.0F, 0.0F, 0.0F};
        const float ax[3][3] = {{16, 0, 0}, {0, 16, 0}, {0, 0, 16}};
        const ImU32 farben[3] = {IM_COL32(230, 60, 60, 255), IM_COL32(60, 210, 60, 255), IM_COL32(70, 110, 250, 255)};
        for (int k = 0; k < 3; ++k) { linie(dl, a, o, ax[k], farben[k], 2.0F); }
        t.ueber[5] += 3;
    }
    for (std::size_t i = 0; brauchtHaut && i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        const GlmSurface& s = t.anzeige.surfaces[i];
        const bool gew = std::find(t.auswahl.begin(), t.auswahl.end(), static_cast<int>(i)) != t.auswahl.end();
        if (s.isTag()) {
            if (!z.tags || s.indexes.size() < 3U || modellTeilVersteckt(static_cast<int>(i))) { continue; }
            for (int k = 0; k < 3; ++k) {
                linie(dl, a, h[i][s.indexes[static_cast<std::size_t>(k)]].data(), h[i][s.indexes[static_cast<std::size_t>((k + 1) % 3)]].data(),
                      IM_COL32(110, 230, 110, 255));
            }
            ImVec2 sp;
            if (aufSchirm(a, h[i][s.indexes[0]].data(), sp)) {
                // mb1a2: dasselbe Symbol wie im Explorer vor dem Namen
                const float fh = ImGui::GetFontSize();
                uiIcon(dl, UiIcon::MbTag, sp, fh, IM_COL32(110, 230, 110, 255));
                dl->AddText(ImVec2{sp.x + fh * 1.1F, sp.y}, IM_COL32(110, 230, 110, 255), s.name.c_str());
            }
            t.ueber[3] += 3;
            continue;
        }
        if (!gezeichnet(i)) { continue; }
        if (gew) {
            for (std::size_t k = 0; k + 2 < s.indexes.size(); k += 3) {
                for (std::size_t e = 0; e < 3; ++e) {
                    linie(dl, a, h[i][s.indexes[k + e]].data(), h[i][s.indexes[k + (e + 1) % 3]].data(), IM_COL32(255, 160, 40, 170));
                    ++t.ueber[7];
                }
            }
        }
        if (z.normalen) {
            for (std::size_t k = 0; k < s.verts.size(); ++k) {
                float nrm[3] = {s.verts[k].normal[0], s.verts[k].normal[1], s.verts[k].normal[2]};
                if (!g_knochen.empty() && s.verts[k].bones[0] < g_knochen.size()) {
                    const BoneMatrix& m = g_knochen[s.verts[k].bones[0]];
                    const float n0[3] = {nrm[0], nrm[1], nrm[2]};
                    for (int r = 0; r < 3; ++r) { nrm[r] = m.m[r][0] * n0[0] + m.m[r][1] * n0[1] + m.m[r][2] * n0[2]; }
                }
                const float q[3] = {h[i][k][0] + nrm[0] * 2.0F, h[i][k][1] + nrm[1] * 2.0F, h[i][k][2] + nrm[2] * 2.0F};
                linie(dl, a, h[i][k].data(), q, IM_COL32(90, 160, 255, 200));
                ++t.ueber[1];
            }
        }
        if (z.gewichte) {
            for (std::size_t k = 0; k < s.verts.size(); ++k) {
                ImVec2 sp;
                if (!aufSchirm(a, h[i][k].data(), sp)) { continue; }
                const GlmVertex& v = s.verts[k];
                ImU32 farbe = 0;
                if (t.knochenWahl >= 0) {
                    // Gewicht auf dem gewaehlten Knochen: blau (wenig) bis rot (ganz).
                    float g = 0.0F;
                    for (int j = 0; j < 4; ++j) {
                        if (v.weights[j] > 0.0F && v.bones[j] == t.knochenWahl) { g += v.weights[j]; }
                    }
                    if (g <= 0.0F) { continue; }
                    farbe = IM_COL32(static_cast<int>(255.0F * g), 40, static_cast<int>(255.0F * (1.0F - g)), 230);
                } else {
                    int zahl = 0;
                    for (int j = 0; j < 4; ++j) { zahl += v.weights[j] > 0.0F ? 1 : 0; }
                    // mb1a2: die Farben von ModView (GetWeightColour, r_surface.cpp:17-55): 0 weiss, 1 hellgruen,
                    // 2 dunkelgruen, 3 gelb, 4 tuerkis, mehr rot
                    static const ImU32 kFarben[6] = {IM_COL32(255, 255, 255, 230), IM_COL32(0, 255, 0, 230), IM_COL32(0, 128, 0, 230),
                                                     IM_COL32(255, 255, 0, 230),   IM_COL32(0, 255, 255, 230), IM_COL32(255, 0, 0, 230)};
                    farbe = kFarben[std::clamp(zahl, 0, 5)];
                }
                dl->AddRectFilled(ImVec2{sp.x - 1.5F, sp.y - 1.5F}, ImVec2{sp.x + 1.5F, sp.y + 1.5F}, farbe);
                ++t.ueber[2];
            }
        }
        if (gew && (z.eckNummern || z.dreieckNummern)) {
            // mb1a2: ModView "Show vertex indexes" (rot, mit "Gewichte" in der Farbe der Gewichtszahl) und "Show triangle
            // indexes" ("T:%d" in der Mitte, 0/255/255) an der gewaehlten Flaeche (r_surface.cpp:864-935)
            if (z.eckNummern) {
                for (std::size_t k = 0; k < s.verts.size() && k < h[i].size(); ++k) {
                    ImVec2 sp;
                    if (!aufSchirm(a, h[i][k].data(), sp)) { continue; }
                    ImU32 f = IM_COL32(255, 0, 0, 255);
                    if (z.gewichte) {
                        int zahl = 0;
                        for (int j = 0; j < 4; ++j) { zahl += s.verts[k].weights[j] > 0.0F ? 1 : 0; }
                        static const ImU32 kF[6] = {IM_COL32(255, 255, 255, 255), IM_COL32(0, 255, 0, 255), IM_COL32(0, 128, 0, 255),
                                                    IM_COL32(255, 255, 0, 255),   IM_COL32(0, 255, 255, 255), IM_COL32(255, 0, 0, 255)};
                        f = kF[std::clamp(zahl, 0, 5)];
                    }
                    char n[16];
                    std::snprintf(n, sizeof n, " %d", static_cast<int>(k));
                    dl->AddText(ImVec2{sp.x, sp.y - ImGui::GetFontSize()}, f, n);   // Text_Display: ab dem Punkt, Grundlinie
                    ++t.ueber[8];
                }
            }
            if (z.dreieckNummern) {
                for (std::size_t k = 0; k + 2 < s.indexes.size(); k += 3) {
                    float m[3];
                    for (int c = 0; c < 3; ++c) {
                        m[c] = (h[i][s.indexes[k]][static_cast<std::size_t>(c)] + h[i][s.indexes[k + 1]][static_cast<std::size_t>(c)] +
                                h[i][s.indexes[k + 2]][static_cast<std::size_t>(c)]) /
                               3.0F;
                    }
                    ImVec2 sp;
                    if (!aufSchirm(a, m, sp)) { continue; }
                    char n[16];
                    std::snprintf(n, sizeof n, "T:%d", static_cast<int>(k / 3));
                    dl->AddText(ImVec2{sp.x, sp.y - ImGui::GetFontSize()}, IM_COL32(0, 255, 255, 255), n);
                    ++t.ueber[9];
                }
            }
        }
        if (z.risse && gew) {
            // ModView "crack highlight": die Ecken an offenen Kanten der gewaehlten Flaeche.
            const modell::Inhalt& in = t.dok.inhalt();
            if (i < in.teile.size() && static_cast<std::size_t>(t.lodJetzt) < in.teile[i].stufen.size()) {
                const std::vector<char> rand = in.teile[i].stufen[static_cast<std::size_t>(t.lodJetzt)].randEcken();
                for (std::size_t k = 0; k < rand.size() && k < h[i].size(); ++k) {
                    ImVec2 sp;
                    if (rand[k] == 0 || !aufSchirm(a, h[i][k].data(), sp)) { continue; }
                    dl->AddLine(ImVec2{sp.x - 3, sp.y}, ImVec2{sp.x + 3, sp.y}, IM_COL32(60, 255, 60, 255));
                    dl->AddLine(ImVec2{sp.x, sp.y - 3}, ImVec2{sp.x, sp.y + 3}, IM_COL32(60, 255, 60, 255));
                    ++t.ueber[6];
                }
            }
        }
    }
    if (z.lineal) {
        // mb1a2: ModView "Ruler" (model.cpp:2431-2462): ORIGIN_LINE_RADIUS 20, Hoehe 8 * 20 = 160 um den Ursprung, bei
        // x = -20 senkrecht, je Einheit ein Strich nach x = 0 und eine Zahl "%d __" bei x = -(20 + 20/6), Farbe 1/0.5/0.5
        constexpr int kHoehe = 20 * 8;
        const ImU32 f = IM_COL32(255, 128, 128, 255);
        const float oben[3] = {-20.0F, 0.0F, kHoehe / 2.0F};
        const float unten[3] = {-20.0F, 0.0F, -kHoehe / 2.0F};
        linie(dl, a, oben, unten, f);
        for (int i = 0; i < kHoehe; ++i) {
            const float zh = static_cast<float>(i - kHoehe / 2);
            const float p0[3] = {-20.0F, 0.0F, zh};
            const float p1[3] = {0.0F, 0.0F, zh};
            linie(dl, a, p0, p1, f);
            const float tp[3] = {-(20.0F + 20.0F / 6.0F), 0.0F, zh};
            ImVec2 sp;
            if (aufSchirm(a, tp, sp)) {
                char n[24];
                std::snprintf(n, sizeof n, "%d __", i - kHoehe / 2);
                // Text_Display (text.cpp:198-228): glRasterPos - der Text beginnt am Punkt, auf seiner Grundlinie
                dl->AddText(ImVec2{sp.x, sp.y - ImGui::GetFontSize()}, f, n);
            }
        }
        t.ueber[10] += kHoehe + 1;
    }
    for (const modell::EckOrt& o : t.eckenWahl) {   // mb1a2: die gewaehlten Ecken (orange wie die Auswahl)
        if (o.teil < 0 || static_cast<std::size_t>(o.teil) >= h.size() || o.ecke < 0 ||
            static_cast<std::size_t>(o.ecke) >= h[static_cast<std::size_t>(o.teil)].size()) {
            continue;
        }
        ImVec2 sp;
        if (!aufSchirm(a, h[static_cast<std::size_t>(o.teil)][static_cast<std::size_t>(o.ecke)].data(), sp)) { continue; }
        // TEST1411 P (shank: "einzeln wählen"): deutlich markiert - die Groesse folgt der Schrift (bis dahin 5 Bildpunkte, bei 3840 Punkten
        // Breite kaum zu sehen), ein dunkler Rand haelt sie auf hellen Flaechen sichtbar
        const float r = std::max(2.5F, std::floor(ImGui::GetFontSize() * 0.2F));
        dl->AddRectFilled(ImVec2{sp.x - r - 1.0F, sp.y - r - 1.0F}, ImVec2{sp.x + r + 1.0F, sp.y + r + 1.0F}, IM_COL32(0, 0, 0, 200));
        dl->AddRectFilled(ImVec2{sp.x - r, sp.y - r}, ImVec2{sp.x + r, sp.y + r}, IM_COL32(255, 160, 40, 255));
        ++t.ueber[12];
    }
    float mn[3];
    float mx[3];
    if (z.huelle && grenzen(false, mn, mx)) {
        kasten(dl, a, mn, mx, IM_COL32(230, 230, 230, 200));
        t.ueber[4] += 12;
    }
    if (z.klammer && !t.auswahl.empty() && grenzen(true, mn, mx)) {
        // Auswahlklammer: die acht Ecken als kurze Winkel.
        for (int c = 0; c < 8; ++c) {
            const float p[3] = {(c & 1) != 0 ? mx[0] : mn[0], (c & 2) != 0 ? mx[1] : mn[1], (c & 4) != 0 ? mx[2] : mn[2]};
            for (int k = 0; k < 3; ++k) {
                float q[3] = {p[0], p[1], p[2]};
                q[k] += (p[k] == mn[k] ? 1.0F : -1.0F) * (mx[k] - mn[k]) * 0.2F;
                linie(dl, a, p, q, IM_COL32(255, 255, 255, 230));
            }
        }
    }
    modellRigUeberlagerung(a, dl);   // Stufe 3: Griffe und Bewegungspfade
    if (t.bereich == ModellBereich::Modellieren) { modellMeshUeberlagerung(a, dl); }   // Modell-Block 1d: Vielecke, Auswahl
    modellMalenUeberlagerung(a, dl);   // Modell-Block 1c: der Pinsel
    modellGewichteUeberlagerung(a, dl);   // AP8 (W5): Spiegelmodus blau/gruen/gelb, Strecke des Verlaufs
    ueberlagerungHinweise(a, dl);      // MBKOPF: Schalter, die eine gewaehlte Flaeche brauchen
    statistikZeichnen(a, dl);
    // Modell-Block 1b: im Bereich UV die Naehte auf dem Modell (rot wie im UV-Editor; "Naehte dick" gilt auch hier)
    t.uv.nahtStriche3d = 0;
    if (t.bereich == ModellBereich::Uv) {
        const auto& hh = haut();
        const float dicke = modellUvNahtDicke();
        t.uv.nahtDicke3d = dicke;
        for (const std::array<int, 3>& st : modellUvNahtStriche()) {
            const std::size_t teil = static_cast<std::size_t>(st[0]);
            if (teil >= hh.size() || !gezeichnet(teil) || static_cast<std::size_t>(std::max(st[1], st[2])) >= hh[teil].size()) { continue; }
            linie(dl, a, hh[teil][static_cast<std::size_t>(st[1])].data(), hh[teil][static_cast<std::size_t>(st[2])].data(), IM_COL32(230, 50, 40, 255), dicke);
            ++t.uv.nahtStriche3d;
        }
    }
    dl->PopClipRect();
}

// --- Gizmo (W/E/R) ------------------------------------------------------------------------

bool auswahlMitte(float m[3]) {
    if (mt().bereich == ModellBereich::Animation && mt().griffWahl >= 0) { return modellRigGriffMitte(m); }   // Stufe 3
    if (modellAnimKnochenDirekt()) { return modellAnimKnochenMitte(m); }   // TEST1411 I: der gewaehlte Knochen ohne Griff
    float mn[3];
    float mx[3];
    const bool leer = mt().auswahlArt == AuswahlArt::Objekt ? mt().auswahl.empty() : mt().eckenWahl.empty();
    if (leer || !grenzen(true, mn, mx)) { return false; }
    for (int k = 0; k < 3; ++k) { m[k] = (mn[k] + mx[k]) * 0.5F; }
    return true;
}

// Weltlaenge, die bei mitte etwa `px` Punkte ergibt.
float laengeFuerPx(const ModellAnsicht& a, const float m[3], float px) {
    ImVec2 s0;
    ImVec2 s1;
    float r[3];
    float h[3];
    float v[3];
    ansichtAchsen(a.art, r, h, v);
    const float q[3] = {m[0] + h[0], m[1] + h[1], m[2] + h[2]};
    if (!aufSchirm(a, m, s0) || !aufSchirm(a, q, s1)) { return 16.0F; }
    const float proEinheit = std::hypot(s1.x - s0.x, s1.y - s0.y);
    return proEinheit > 1e-4F ? px / proEinheit : 16.0F;
}

void ringPunkt(const float m[3], int achse, float r, float w, float out[3]) {
    const int u = (achse + 1) % 3;
    const int v = (achse + 2) % 3;
    out[0] = m[0];
    out[1] = m[1];
    out[2] = m[2];
    out[u] += std::cos(w) * r;
    out[v] += std::sin(w) * r;
}

float abstandZuStrecke(ImVec2 p, ImVec2 a, ImVec2 b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float l2 = dx * dx + dy * dy;
    float s = l2 > 0.0F ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / l2 : 0.0F;
    s = std::clamp(s, 0.0F, 1.0F);
    return std::hypot(p.x - (a.x + dx * s), p.y - (a.y + dy * s));
}

// Griff unter der Maus: 1..3 Achse, 4..6 Ring (Drehen), 7 Mitte (frei).
int gizmoGriff(const ModellAnsicht& a, const float m[3], ImVec2 maus) {
    const ModellTab& t = mt();
    const float L = laengeFuerPx(a, m, 70.0F * t.gizmoGroesse);
    ImVec2 sm;
    if (!aufSchirm(a, m, sm)) { return 0; }
    const float reich = ImGui::GetFontSize() * 0.45F;
    if (std::hypot(maus.x - sm.x, maus.y - sm.y) < reich * 1.2F) { return 7; }
    if (t.gizmo == 2) {
        int best = 0;
        float bestD = reich;
        for (int k = 0; k < 3; ++k) {
            ImVec2 vor;
            bool hat = false;
            for (int i = 0; i <= 48; ++i) {
                float p[3];
                ringPunkt(m, k, L * 0.8F, static_cast<float>(i) / 48.0F * 2.0F * kPi, p);
                ImVec2 s;
                if (!aufSchirm(a, p, s)) {
                    hat = false;
                    continue;
                }
                if (hat && abstandZuStrecke(maus, vor, s) < bestD) {
                    bestD = abstandZuStrecke(maus, vor, s);
                    best = 4 + k;
                }
                vor = s;
                hat = true;
            }
        }
        return best;
    }
    for (int k = 0; k < 3; ++k) {
        float e[3] = {m[0], m[1], m[2]};
        e[k] += L;
        ImVec2 se;
        if (aufSchirm(a, e, se) && abstandZuStrecke(maus, ImVec2{sm.x + (se.x - sm.x) * 0.2F, sm.y + (se.y - sm.y) * 0.2F}, se) < reich) {
            return k + 1;
        }
    }
    return 0;
}

void gizmoZeichnen(const ModellAnsicht& a, const float m[3]) {
    const ModellTab& t = mt();
    if (t.gizmo == 0) { return; }
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float L = laengeFuerPx(a, m, 70.0F * t.gizmoGroesse);
    const ImU32 farben[3] = {IM_COL32(230, 60, 60, 255), IM_COL32(60, 210, 60, 255), IM_COL32(70, 110, 250, 255)};
    const ImU32 gelb = IM_COL32(255, 230, 60, 255);
    ImVec2 sm;
    if (!aufSchirm(a, m, sm)) { return; }
    for (int k = 0; k < 3; ++k) {
        const bool fest = t.achse == k || t.griff == k + 1 || t.griff == k + 4;
        if (t.gizmo == 2) {
            ImVec2 vor;
            bool hat = false;
            for (int i = 0; i <= 48; ++i) {
                float p[3];
                ringPunkt(m, k, L * 0.8F, static_cast<float>(i) / 48.0F * 2.0F * kPi, p);
                ImVec2 s;
                if (!aufSchirm(a, p, s)) {
                    hat = false;
                    continue;
                }
                if (hat) { dl->AddLine(vor, s, fest ? gelb : farben[k], 2.0F); }
                vor = s;
                hat = true;
            }
            continue;
        }
        float e[3] = {m[0], m[1], m[2]};
        e[k] += L;
        ImVec2 se;
        if (!aufSchirm(a, e, se)) { continue; }
        dl->AddLine(sm, se, fest ? gelb : farben[k], 2.0F);
        if (t.gizmo == 1) {
            dl->AddCircleFilled(se, 4.0F, fest ? gelb : farben[k]);
        } else {
            dl->AddRectFilled(ImVec2{se.x - 4, se.y - 4}, ImVec2{se.x + 4, se.y + 4}, fest ? gelb : farben[k]);
        }
    }
    dl->AddRect(ImVec2{sm.x - 5, sm.y - 5}, ImVec2{sm.x + 5, sm.y + 5}, t.griff == 7 ? gelb : IM_COL32(230, 230, 230, 255));
}

// mb1a2: was eine Umformung trifft - im Objektmodus die gewaehlten Teile (alle LOD-Stufen), sonst die gewaehlten Ecken
// der gezeichneten Stufe. `fn` bekommt jede Ecke (aus `vorher` frisch kopiert) mit Teil, Stufe und Nummer (mbvers: in einer
// Pose rechnet die Umformung mit den Gewichten der Ecke, wie die Ansicht sie zeigt).
using EckFn = std::function<void(modell::Ecke&, std::size_t, std::size_t, std::size_t)>;
// FIX612B P2-10: die Rueckgaengig-Schritte eines laufenden Pinselstrichs und eines Zugs am Gizmo (modellAnsichtOffenesAbbrechen)
std::uint64_t g_strichSchritt = 0;
std::uint64_t g_ziehSchritt = 0;
void fuerAuswahl(modell::Inhalt& x, const modell::Inhalt& vorher, const EckFn& fn) {
    const ModellTab& t = mt();
    if (t.auswahlArt == AuswahlArt::Objekt) {
        for (const int i : t.auswahl) {
            // FIX612B P2-10: `x` kann weniger Teile haben als `vorher` (der Stand vom Anfassen) - vorher wurde dann hinter das Ende geschrieben
            if (i < 0 || static_cast<std::size_t>(i) >= vorher.teile.size() || static_cast<std::size_t>(i) >= x.teile.size()) { continue; }
            modell::Teil& ziel = x.teile[static_cast<std::size_t>(i)];
            ziel = vorher.teile[static_cast<std::size_t>(i)];
            for (std::size_t s = 0; s < ziel.stufen.size(); ++s) {
                for (std::size_t k = 0; k < ziel.stufen[s].ecken.size(); ++k) { fn(ziel.stufen[s].ecken[k], static_cast<std::size_t>(i), s, k); }
            }
        }
        return;
    }
    const auto st = static_cast<std::size_t>(t.lodJetzt);
    for (const modell::EckOrt& o : t.eckenWahl) {
        if (o.teil < 0 || static_cast<std::size_t>(o.teil) >= vorher.teile.size() || st >= vorher.teile[static_cast<std::size_t>(o.teil)].stufen.size() ||
            static_cast<std::size_t>(o.teil) >= x.teile.size() || st >= x.teile[static_cast<std::size_t>(o.teil)].stufen.size()) {
            continue;
        }
        const modell::Netz& nv = vorher.teile[static_cast<std::size_t>(o.teil)].stufen[st];
        modell::Netz& nz = x.teile[static_cast<std::size_t>(o.teil)].stufen[st];
        if (o.ecke < 0 || static_cast<std::size_t>(o.ecke) >= nv.ecken.size() || nz.ecken.size() != nv.ecken.size()) { continue; }
        modell::Ecke e = nv.ecken[static_cast<std::size_t>(o.ecke)];
        fn(e, static_cast<std::size_t>(o.teil), st, static_cast<std::size_t>(o.ecke));
        nz.ecken[static_cast<std::size_t>(o.ecke)] = e;
    }
}

// pfix M6: nach dem Umformen folgen die Normalen der Geometrie (wie 3ds Max Editable Poly / Blender Edit Mode). Neu gerechnet
// werden nur Ecken an Dreiecken, die ihre Richtung geaendert haben (gegen die Drehung `rot` der Umformung - starr bewegte
// behalten die Normale der Datei): Summe der Dreiecksnormalen (nach Flaeche gewichtet) ueber die Dreiecke der Ecke, also mit
// den harten Kanten (getrennte Ecken) der Datei.
// mbvers: der Kern rechnet in dem Raum, in dem umgeformt wurde. `ortVorher(i)`, `ortJetzt(i)` und `normaleVorher(i)` liefern
// je drei Werte vom Typ T - die Bindepose selbst (float, normalenNachUmformen: dieselbe Rechnung wie bisher) oder das Gezeigte
// einer Pose (double, umformenPosiert); `setze(i, n)` bekommt die neue Normale der Ecke in diesem Raum.
template <typename T, typename OrtVorher, typename OrtJetzt, typename NormaleVorher, typename Setze>
void normalenFolgen(const modell::Netz& n, const float rot[3][3], const OrtVorher& ortVorher, const OrtJetzt& ortJetzt, const NormaleVorher& normaleVorher,
                    const Setze& setze) {
    const auto kreuz = [](const T* a, const T* b, const T* c, T* o) {
        const T u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
        const T v[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
        o[0] = u[1] * v[2] - u[2] * v[1];
        o[1] = u[2] * v[0] - u[0] * v[2];
        o[2] = u[0] * v[1] - u[1] * v[0];
    };
    const T winzig = static_cast<T>(1e-12F);
    const std::size_t zahl = n.ecken.size();
    const std::vector<std::uint32_t> idx = n.indizes();
    std::vector<std::array<T, 3>> summe(zahl, {T(0), T(0), T(0)});
    std::vector<char> neu(zahl, 0);
    for (std::size_t d = 0; d + 2 < idx.size(); d += 3) {
        const std::uint32_t e[3] = {idx[d], idx[d + 1], idx[d + 2]};
        if (e[0] >= zahl || e[1] >= zahl || e[2] >= zahl) { continue; }
        T jetzt[3];
        T alt[3];
        kreuz(ortJetzt(e[0]), ortJetzt(e[1]), ortJetzt(e[2]), jetzt);
        kreuz(ortVorher(e[0]), ortVorher(e[1]), ortVorher(e[2]), alt);
        T altGedreht[3];
        for (int k = 0; k < 3; ++k) { altGedreht[k] = rot[k][0] * alt[0] + rot[k][1] * alt[1] + rot[k][2] * alt[2]; }
        const T lj = std::sqrt(jetzt[0] * jetzt[0] + jetzt[1] * jetzt[1] + jetzt[2] * jetzt[2]);
        const T la = std::sqrt(altGedreht[0] * altGedreht[0] + altGedreht[1] * altGedreht[1] + altGedreht[2] * altGedreht[2]);
        const bool gedreht = lj > winzig && la > winzig &&
                             (jetzt[0] * altGedreht[0] + jetzt[1] * altGedreht[1] + jetzt[2] * altGedreht[2]) / (lj * la) < static_cast<T>(1.0F - 1e-6F);
        for (const std::uint32_t k : e) {
            for (int c = 0; c < 3; ++c) { summe[k][static_cast<std::size_t>(c)] += jetzt[c]; }
            if (gedreht || (lj > winzig) != (la > winzig)) { neu[k] = 1; }
        }
    }
    // Ecken am selben Punkt mit derselben alten Normale (UV-Naht, nicht harte Kante) teilen ihre Dreiecke
    std::vector<std::array<T, 3>> gruppe = summe;
    if (n.punktVon.size() == zahl) {
        std::map<int, std::vector<std::size_t>> amPunkt;
        for (std::size_t i = 0; i < zahl; ++i) { amPunkt[n.punktVon[i]].push_back(i); }
        for (const auto& [p, ecken] : amPunkt) {
            for (const std::size_t i : ecken) {
                if (neu[i] == 0) { continue; }
                std::array<T, 3> g = {T(0), T(0), T(0)};
                for (const std::size_t j : ecken) {
                    const T* a = normaleVorher(i);
                    const T* b = normaleVorher(j);
                    if (a[0] * b[0] + a[1] * b[1] + a[2] * b[2] < static_cast<T>(0.9999F)) { continue; }
                    for (std::size_t c = 0; c < 3; ++c) { g[c] += summe[j][c]; }
                }
                gruppe[i] = g;
            }
        }
    }
    for (std::size_t i = 0; i < zahl; ++i) {
        if (neu[i] == 0) { continue; }
        const std::array<T, 3>& s = gruppe[i];
        const T l = std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
        if (l < winzig) { continue; }
        // der Umlauf der Datei (Uhrzeigersinn von aussen): die Seite der alten Normale
        const T* alt = normaleVorher(i);
        T g[3];
        for (int k = 0; k < 3; ++k) { g[k] = rot[k][0] * alt[0] + rot[k][1] * alt[1] + rot[k][2] * alt[2]; }
        const T vz = s[0] * g[0] + s[1] * g[1] + s[2] * g[2] < T(0) ? T(-1) : T(1);
        T nn[3];
        for (int k = 0; k < 3; ++k) { nn[k] = vz * s[static_cast<std::size_t>(k)] / l; }
        setze(i, nn);
    }
}

// Hat die Umformung in diesem Netz eine Ecke bewegt?
bool netzBewegt(const modell::Netz& n, const modell::Netz& v) {
    if (n.ecken.size() != v.ecken.size() || n.ecken.empty()) { return false; }
    for (std::size_t i = 0; i < n.ecken.size(); ++i) {
        if (std::memcmp(n.ecken[i].ort, v.ecken[i].ort, sizeof n.ecken[i].ort) != 0) { return true; }
    }
    return false;
}

// pfix M6 in der Bindepose (ohne Skelett und in der exakten Bindepose)
void normalenNachUmformen(modell::Inhalt& x, const modell::Inhalt& vorher, const float rot[3][3]) {
    for (std::size_t ti = 0; ti < x.teile.size() && ti < vorher.teile.size(); ++ti) {
        for (std::size_t st = 0; st < x.teile[ti].stufen.size() && st < vorher.teile[ti].stufen.size(); ++st) {
            modell::Netz& n = x.teile[ti].stufen[st];
            const modell::Netz& v = vorher.teile[ti].stufen[st];
            if (!netzBewegt(n, v)) { continue; }
            normalenFolgen<float>(
                n, rot, [&](std::size_t i) { return v.ecken[i].ort; }, [&](std::size_t i) { return n.ecken[i].ort; }, [&](std::size_t i) { return v.ecken[i].normale; },
                [&](std::size_t i, const float* nn) { std::memcpy(n.ecken[i].normale, nn, sizeof(float) * 3U); });
            ++x.netzStand;
        }
    }
}

// Eine Drehung um eine beliebige Achse (Einheitsvektor, Grad) als Matrix (Rodrigues).
void drehMatrix(const float achse[3], float grad, float r[3][3]) {
    const float w = grad * kPi / 180.0F;
    const float c = std::cos(w);
    const float s1 = std::sin(w);
    const float t1 = 1.0F - c;
    const float x = achse[0];
    const float y = achse[1];
    const float z = achse[2];
    const float m[3][3] = {{t1 * x * x + c, t1 * x * y - s1 * z, t1 * x * z + s1 * y},
                           {t1 * x * y + s1 * z, t1 * y * y + c, t1 * y * z - s1 * x},
                           {t1 * x * z - s1 * y, t1 * y * z + s1 * x, t1 * z * z + c}};
    std::memcpy(r, m, sizeof m);
}

// mbvers: die gezeigte Mitte der Auswahl des Inhalts `vorher` in einer Pose - wie auswahlMitte (Mitte des Kastens der
// gezeichneten Stufe, dieselbe Rechnung wie haut()), aber fuer den Stand vor der Umformung: der Drehpunkt bleibt die Mitte
// dessen, was gezogen wird, auch wenn die Animation laeuft und die Pose von Bild zu Bild eine andere ist.
bool mitteGezeigt(const modell::Inhalt& vorher, const std::vector<BoneMatrix>& pose, float m[3]) {
    const ModellTab& t = mt();
    const auto st = static_cast<std::size_t>(t.lodJetzt);
    float mn[3] = {0.0F, 0.0F, 0.0F};
    float mx[3] = {0.0F, 0.0F, 0.0F};
    bool da = false;
    const auto dazu = [&](const modell::Netz& n, std::size_t e) {
        float p[3];
        modell::gezeigterOrt(pose, modell::anzeigeVertex(n, e), p);
        for (int k = 0; k < 3; ++k) {
            mn[k] = da ? std::min(mn[k], p[k]) : p[k];
            mx[k] = da ? std::max(mx[k], p[k]) : p[k];
        }
        da = true;
    };
    if (t.auswahlArt == AuswahlArt::Objekt) {
        for (const int i : t.auswahl) {
            if (i < 0 || static_cast<std::size_t>(i) >= vorher.teile.size() || st >= vorher.teile[static_cast<std::size_t>(i)].stufen.size()) { continue; }
            const modell::Netz& n = vorher.teile[static_cast<std::size_t>(i)].stufen[st];
            for (std::size_t e = 0; e < n.ecken.size(); ++e) { dazu(n, e); }
        }
    } else {
        for (const modell::EckOrt& o : t.eckenWahl) {
            if (o.teil < 0 || static_cast<std::size_t>(o.teil) >= vorher.teile.size() || st >= vorher.teile[static_cast<std::size_t>(o.teil)].stufen.size()) {
                continue;
            }
            const modell::Netz& n = vorher.teile[static_cast<std::size_t>(o.teil)].stufen[st];
            if (o.ecke >= 0 && static_cast<std::size_t>(o.ecke) < n.ecken.size()) { dazu(n, static_cast<std::size_t>(o.ecke)); }
        }
    }
    if (!da) { return false; }
    for (int k = 0; k < 3; ++k) { m[k] = (mn[k] + mx[k]) * 0.5F; }
    return true;
}

// mbvers: ein Netz im Gezeigten - je Ecke ihre Mischung, ihr gezeigter Ort vor und nach der Umformung und ihre gezeigte
// Normale davor. In double: starr Bewegtes bleibt bis auf 1e-16 starr, pfix M6 rechnet nur an wirklich verzerrten Dreiecken
// neu (die auf float gerundeten Orte der Ansicht verzerrten jedes kleine Dreieck).
struct NetzGezeigt {
    std::vector<modell::Mischung> mischung;
    std::vector<std::array<double, 3>> vorher;
    std::vector<std::array<double, 3>> jetzt;
    std::vector<std::array<double, 3>> normale;
};

NetzGezeigt netzGezeigt(const modell::Netz& n, const std::vector<BoneMatrix>& pose) {
    NetzGezeigt g;
    const std::size_t zahl = n.ecken.size();
    g.mischung.reserve(zahl);
    g.vorher.resize(zahl);
    g.normale.resize(zahl);
    for (std::size_t i = 0; i < zahl; ++i) {
        g.mischung.push_back(modell::mischung(pose, modell::anzeigeVertex(n, i)));
        modell::ortGezeigt(g.mischung[i], n.ecken[i].ort, g.vorher[i].data());
        modell::normaleGezeigt(g.mischung[i], n.ecken[i].normale, g.normale[i].data());
    }
    g.jetzt = g.vorher;
    return g;
}

// mbvers: eine Umformung im Gezeigten - die lineare Abbildung `lin` um die gezeigte Mitte, dazu der Weg `weg` - je Ecke
// ueber die Umkehrung ihrer Knochenmischung zurueck in die Bindepose (bhed/modell/posiert.h): was man sieht, bewegt sich
// so, wie man zieht. `rot` ist der Drehanteil (ihm folgen die Normalen, wenn `dreht`; pfix M6 misst gegen ihn). Eine Ecke,
// die sich im Gezeigten nicht bewegt, bleibt bitgleich stehen. Ecken, deren Mischung in dieser Pose nicht umkehrbar ist,
// nennt die Meldung.
void umformenPosiert(modell::Inhalt& x, const modell::Inhalt& vorher, const std::vector<BoneMatrix>& pose, const float lin[3][3], const float weg[3],
                     const float rot[3][3], bool dreht) {
    float m[3];
    if (!mitteGezeigt(vorher, pose, m)) { return; }
    double ab[3][3];   // lin - Einheit: Verschieben allein rechnet Ort + Weg, ohne die Mitte
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) { ab[r][c] = static_cast<double>(lin[r][c]) - (r == c ? 1.0 : 0.0); }
    }
    std::map<std::pair<std::size_t, std::size_t>, NetzGezeigt> netze;
    int nichtUmkehrbar = 0;
    fuerAuswahl(x, vorher, [&](modell::Ecke& e, std::size_t ti, std::size_t st, std::size_t i) {
        auto it = netze.find({ti, st});
        if (it == netze.end()) { it = netze.emplace(std::make_pair(ti, st), netzGezeigt(vorher.teile[ti].stufen[st], pose)).first; }
        NetzGezeigt& g = it->second;
        const modell::Mischung& mi = g.mischung[i];
        const std::array<double, 3>& p = g.vorher[i];
        const double d[3] = {p[0] - static_cast<double>(m[0]), p[1] - static_cast<double>(m[1]), p[2] - static_cast<double>(m[2])};
        double q[3];
        for (std::size_t k = 0; k < 3U; ++k) { q[k] = p[k] + ab[k][0] * d[0] + ab[k][1] * d[1] + ab[k][2] * d[2] + static_cast<double>(weg[k]); }
        if (q[0] != p[0] || q[1] != p[1] || q[2] != p[2]) {
            const modell::Rueckweg zurueck = modell::ortZurueck(mi, q, e.ort);
            if (zurueck == modell::Rueckweg::Exakt) {
                g.jetzt[i] = {q[0], q[1], q[2]};
            } else {
                ++nichtUmkehrbar;
                modell::ortGezeigt(mi, e.ort, g.jetzt[i].data());   // wo die Ecke nun wirklich gezeigt wird
            }
        }
        if (dreht) {
            const std::array<double, 3>& ng = g.normale[i];
            double gedreht[3];
            for (int k = 0; k < 3; ++k) {
                gedreht[k] = static_cast<double>(rot[k][0]) * ng[0] + static_cast<double>(rot[k][1]) * ng[1] + static_cast<double>(rot[k][2]) * ng[2];
            }
            if (gedreht[0] != ng[0] || gedreht[1] != ng[1] || gedreht[2] != ng[2]) { modell::normaleZurueck(mi, gedreht, e.normale); }
        }
    });
    // pfix M6 im Gezeigten: die neue Normale dreht der erste Knochen der Ecke zurueck (nInv), auf Laenge 1
    for (auto& [wo, g] : netze) {
        modell::Netz& n = x.teile[wo.first].stufen[wo.second];
        if (!netzBewegt(n, vorher.teile[wo.first].stufen[wo.second])) { continue; }
        const NetzGezeigt& gz = g;
        normalenFolgen<double>(
            n, rot, [&](std::size_t i) { return gz.vorher[i].data(); }, [&](std::size_t i) { return gz.jetzt[i].data(); }, [&](std::size_t i) { return gz.normale[i].data(); },
            [&](std::size_t i, const double* nn) {
                float z[3];
                modell::normaleZurueck(gz.mischung[i], nn, z);
                const float l = std::sqrt(z[0] * z[0] + z[1] * z[1] + z[2] * z[2]);
                if (!(l > 0.0F)) { return; }
                for (int k = 0; k < 3; ++k) { n.ecken[i].normale[k] = z[k] / l; }
            });
        ++x.netzStand;
    }
    if (nichtUmkehrbar > 0) {
        char z[320];
        std::snprintf(z, sizeof z, tr(Str::MbvEntartet), nichtUmkehrbar);
        mt().meldung = z;
    }
}

// Umformen um die Mitte m: art 1 verschieben (wert = Weg), 2 drehen (wert = Grad um X, Y, Z nacheinander), 3 skalieren
// (wert = Faktoren je Achse). Normalen drehen mit. mbvers: Weg, Achsen und Mitte gelten im Gezeigten - in einer Pose rechnet
// umformenPosiert je Ecke zurueck (um die gezeigte Mitte der Auswahl in dieser Pose); ohne Skelett und in der exakten
// Bindepose (bearbeitungsPose leer) ist das Gezeigte die Bindepose, und es bleibt beim bisherigen Rechenweg.
void umformen(modell::Inhalt& x, const modell::Inhalt& vorher, int art, const float m[3], const float wert[3]) {
    float rot[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    const std::vector<BoneMatrix>& pose = bearbeitungsPose();
    mt().umformKnochen = pose;
    if (art == 2) {
        for (int k = 0; k < 3; ++k) {
            if (wert[k] == 0.0F) { continue; }
            float ax[3] = {0.0F, 0.0F, 0.0F};
            ax[k] = 1.0F;
            float r[3][3];
            drehMatrix(ax, wert[k], r);
            float neu[3][3];
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) { neu[i][j] = r[i][0] * rot[0][j] + r[i][1] * rot[1][j] + r[i][2] * rot[2][j]; }
            }
            std::memcpy(rot, neu, sizeof rot);
        }
    }
    if (!pose.empty()) {
        const float eins[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
        const float null[3] = {0.0F, 0.0F, 0.0F};
        if (art == 1) {
            umformenPosiert(x, vorher, pose, eins, wert, eins, false);
        } else if (art == 2) {
            umformenPosiert(x, vorher, pose, rot, null, rot, true);
        } else if (art == 3) {
            const float faktoren[3][3] = {{wert[0], 0, 0}, {0, wert[1], 0}, {0, 0, wert[2]}};
            umformenPosiert(x, vorher, pose, faktoren, null, eins, false);
        }
        return;
    }
    fuerAuswahl(x, vorher, [&](modell::Ecke& e, std::size_t, std::size_t, std::size_t) {
        const float d[3] = {e.ort[0] - m[0], e.ort[1] - m[1], e.ort[2] - m[2]};
        if (art == 1) {
            for (int k = 0; k < 3; ++k) { e.ort[k] += wert[k]; }
        } else if (art == 2) {
            float nn[3];
            for (int k = 0; k < 3; ++k) {
                e.ort[k] = m[k] + rot[k][0] * d[0] + rot[k][1] * d[1] + rot[k][2] * d[2];
                nn[k] = rot[k][0] * e.normale[0] + rot[k][1] * e.normale[1] + rot[k][2] * e.normale[2];
            }
            std::memcpy(e.normale, nn, sizeof nn);
        } else if (art == 3) {
            for (int k = 0; k < 3; ++k) { e.ort[k] = m[k] + d[k] * wert[k]; }
        }
    });
    normalenNachUmformen(x, vorher, rot);   // pfix M6
}

// Waehrend des Ziehens: Griff, Mausweg -> Wert (Verschiebung in Einheiten,
// Winkel in Grad, Faktoren).
void gizmoZiehen(const ModellAnsicht& a, const float m[3]) {
    ModellTab& t = mt();
    const ImVec2 maus = ImGui::GetIO().MousePos;
    const float dx = maus.x - t.ziehStart[0];
    const float dy = maus.y - t.ziehStart[1];
    if (dx == 0.0F && dy == 0.0F && t.ziehVorher.empty()) { return; }
    float wert[3] = {0.0F, 0.0F, 0.0F};
    const float L = laengeFuerPx(a, m, 70.0F * t.gizmoGroesse);
    const float einheitProPx = L / (70.0F * t.gizmoGroesse);
    int achse = t.griff >= 1 && t.griff <= 3 ? t.griff - 1 : (t.griff >= 4 && t.griff <= 6 ? t.griff - 4 : -1);
    if (achse < 0 && t.achse >= 0 && t.achse <= 2) { achse = t.achse; }
    if (t.gizmo == 1) {
        if (achse >= 0) {
            float e[3] = {m[0], m[1], m[2]};
            e[achse] += L;
            ImVec2 s0;
            ImVec2 s1;
            if (aufSchirm(a, m, s0) && aufSchirm(a, e, s1)) {
                const float sx = s1.x - s0.x;
                const float sy = s1.y - s0.y;
                const float l2 = sx * sx + sy * sy;
                if (l2 > 1e-3F) { wert[achse] = (dx * sx + dy * sy) / l2 * L; }
            }
        } else {
            float r[3];
            float h[3];
            float v[3];
            ansichtAchsen(a.art, r, h, v);
            for (int k = 0; k < 3; ++k) { wert[k] = (dx * r[k] - dy * h[k]) * einheitProPx; }
            // F8-Ebenen: XY, YZ, ZX - die dritte Achse bleibt.
            if (t.achse >= 3) { wert[(t.achse - 3 + 2) % 3] = 0.0F; }
        }
    } else if (t.gizmo == 2) {
        wert[achse >= 0 ? achse : 2] = dx * 0.5F;
    } else if (t.gizmo == 3) {
        const float f = std::max(1.0F + dx * 0.01F, 0.01F);
        for (int k = 0; k < 3; ++k) { wert[k] = (achse < 0 || achse == k) ? f : 1.0F; }
    }
    if (t.bereich == ModellBereich::Animation && (t.griffWahl >= 0 || modellAnimKnochenDirekt())) {   // Stufe 3: der Griff (FK), nicht das Netz; TEST1411 I: der Knochen
        if (t.gizmo == 1 || t.gizmo == 2) { modellRigZiehen(t.gizmo, wert); }
        return;
    }
    static const Str kNamen[4] = {Str::MbUndoBewegen, Str::MbUndoBewegen, Str::MbUndoDrehen, Str::MbUndoSkalieren};
    if (t.ziehVorher.empty()) {
        g_ziehSchritt = t.dok.aendern(tr(kNamen[t.gizmo]), [](modell::Inhalt&) {});
        t.ziehVorher.push_back(t.dok.inhalt());
        std::memcpy(t.ziehWeg, m, sizeof t.ziehWeg);   // Drehpunkt: die Mitte beim Anfassen
    }
    const int art = t.gizmo;
    const float mitte[3] = {t.ziehWeg[0], t.ziehWeg[1], t.ziehWeg[2]};
    t.dok.vorschau([&](modell::Inhalt& x) { umformen(x, t.ziehVorher.front(), art, mitte, wert); });
    g_app->modelDirty = true;
}

// --- Auswaehlen ------------------------------------------------------------------------------

// Alle gezeichneten Flaechen unter der Maus nach der Tiefe ihres vordersten Dreiecks an dieser Stelle, die vorderste zuerst.
std::vector<int> flaechenUnter(const ModellAnsicht& a, ImVec2 maus) {
    const ModellTab& t = mt();
    const auto& h = haut();
    std::vector<std::pair<float, int>> treffer;
    for (std::size_t i = 0; i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i)) { continue; }
        const GlmSurface& s = t.anzeige.surfaces[i];
        float vorn = 2.0F;
        for (std::size_t k = 0; k + 2 < s.indexes.size(); k += 3) {
            ImVec2 p[3];
            float d[3];
            bool ok = true;
            for (std::size_t e = 0; e < 3 && ok; ++e) { ok = aufSchirm(a, h[i][s.indexes[k + e]].data(), p[e], &d[e]); }
            if (!ok) { continue; }
            const float flaeche = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
            if (std::fabs(flaeche) < 1e-6F) { continue; }
            const float u = ((p[1].x - maus.x) * (p[2].y - maus.y) - (p[2].x - maus.x) * (p[1].y - maus.y)) / flaeche;
            const float v = ((p[2].x - maus.x) * (p[0].y - maus.y) - (p[0].x - maus.x) * (p[2].y - maus.y)) / flaeche;
            const float w = 1.0F - u - v;
            if (u < 0.0F || v < 0.0F || w < 0.0F) { continue; }
            vorn = std::min(vorn, u * d[0] + v * d[1] + w * d[2]);
        }
        if (vorn < 2.0F) { treffer.emplace_back(vorn, static_cast<int>(i)); }
    }
    std::stable_sort(treffer.begin(), treffer.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    std::vector<int> out;
    out.reserve(treffer.size());
    for (const auto& x : treffer) { out.push_back(x.second); }
    return out;
}

// Die Flaeche unter der Maus (vorderstes Dreieck), -1 keine. ENTSCHEID1 (shank 11.11.: "hindurch auf die flaeche dahinter"): wie
// 3ds Max nimmt eine eingefrorene Flaeche am Treffertest nicht teil (Autodesk-Hilfe "Freezing and Unfreezing Objects": sichtbar, aber
// "cannot be selected"; Blender ebenso mit hide_select) - der Klick waehlt die vorderste nicht eingefrorene Flaeche dahinter. Liegt
// dahinter keine, meldet er die eingefrorene (AP2) und waehlt nichts.
int flaecheUnter(const ModellAnsicht& a, ImVec2 maus) {
    const std::vector<int> f = flaechenUnter(a, maus);
    for (const int i : f) {
        if (modellFlaecheWaehlbar(i, false)) { return i; }
    }
    if (!f.empty()) { (void)modellFlaecheWaehlbar(f.front(), true); }
    return -1;
}

void auswahlAendern(const std::vector<int>& treffer) {
    ModellTab& t = mt();
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.KeyCtrl && !io.KeyAlt) { t.auswahl.clear(); }
    for (const int f : treffer) {
        const auto it = std::find(t.auswahl.begin(), t.auswahl.end(), f);
        if (io.KeyAlt) {
            if (it != t.auswahl.end()) { t.auswahl.erase(it); }
        } else if (it == t.auswahl.end()) {
            t.auswahl.push_back(f);
        }
    }
    t.tagWahl = -1;
}

// Rahmen: jede gezeichnete Flaeche mit einer Ecke im Rahmen (Max: Kreuzen).
std::vector<int> flaechenImRahmen(const ModellAnsicht& a, ImVec2 p, ImVec2 q) {
    const ModellTab& t = mt();
    const auto& h = haut();
    const ImVec2 mn{std::min(p.x, q.x), std::min(p.y, q.y)};
    const ImVec2 mx{std::max(p.x, q.x), std::max(p.y, q.y)};
    std::vector<int> out;
    for (std::size_t i = 0; i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i) || !modellFlaecheWaehlbar(static_cast<int>(i), false)) { continue; }   // AP2: Eingefrorenes nimmt der Rahmen nicht
        for (const auto& e : h[i]) {
            ImVec2 s;
            if (aufSchirm(a, e.data(), s) && s.x >= mn.x && s.x <= mx.x && s.y >= mn.y && s.y <= mx.y) {
                out.push_back(static_cast<int>(i));
                break;
            }
        }
    }
    return out;
}

// --- mb1a2: Unterobjekte (Ecke, Kante, Dreieck, Rand, Element) -------------------------------------------

// Das vorderste Dreieck unter der Maus: Teil und Dreieck, false wenn keins. `nurWaehlbar`: eingefrorene Flaechen zaehlen nicht.
bool dreieckUnter(const ModellAnsicht& a, ImVec2 maus, int& teil, int& dreieck, bool nurWaehlbar = false) {
    const ModellTab& t = mt();
    const auto& h = haut();
    float bestT = 2.0F;
    teil = -1;
    for (std::size_t i = 0; i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i) || (nurWaehlbar && !modellFlaecheWaehlbar(static_cast<int>(i), false))) { continue; }
        const GlmSurface& s = t.anzeige.surfaces[i];
        for (std::size_t k = 0; k + 2 < s.indexes.size(); k += 3) {
            ImVec2 p[3];
            float d[3];
            bool ok = true;
            for (std::size_t e = 0; e < 3 && ok; ++e) { ok = aufSchirm(a, h[i][s.indexes[k + e]].data(), p[e], &d[e]); }
            if (!ok) { continue; }
            const float f = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
            if (std::fabs(f) < 1e-6F) { continue; }
            const float u = ((p[1].x - maus.x) * (p[2].y - maus.y) - (p[2].x - maus.x) * (p[1].y - maus.y)) / f;
            const float v = ((p[2].x - maus.x) * (p[0].y - maus.y) - (p[0].x - maus.x) * (p[2].y - maus.y)) / f;
            const float w = 1.0F - u - v;
            if (u < 0.0F || v < 0.0F || w < 0.0F) { continue; }
            const float tiefe = u * d[0] + v * d[1] + w * d[2];
            if (tiefe < bestT) {
                bestT = tiefe;
                teil = static_cast<int>(i);
                dreieck = static_cast<int>(k / 3);
            }
        }
    }
    return teil >= 0;
}

// KLEIN (rc612): fuer die Auswahl von Unterobjekten (Ecke, Kante, Dreieck, Rand, Element; im Bereich Modellieren Punkt, Kante,
// Vieleck) nimmt eine eingefrorene Flaeche am Treffertest nicht teil - wie beim Klick auf Flaechen (flaecheUnter, ENTSCHEID1; 3ds Max:
// eingefrorene Objekte "cannot be selected"). Bis rc611 traf der Klick ihre Ecken weiter. Das vorderste Dreieck einer nicht
// eingefrorenen Flaeche; liegt an der Stelle nur Eingefrorenes, nennt die Statuszeile die vorderste solche Flaeche, false.
bool dreieckUnterWaehlbar(const ModellAnsicht& a, ImVec2 maus, int& teil, int& dreieck) {
    if (dreieckUnter(a, maus, teil, dreieck, true)) { return true; }
    int frost = -1;
    int dr = -1;
    if (dreieckUnter(a, maus, frost, dr, false)) { (void)modellFlaecheWaehlbar(frost, true); }
    return false;
}

const modell::Netz* netzVon(int teil) {
    const ModellTab& t = mt();
    const modell::Inhalt& in = t.dok.inhalt();
    if (teil < 0 || static_cast<std::size_t>(teil) >= in.teile.size()) { return nullptr; }
    const auto st = static_cast<std::size_t>(t.lodJetzt);
    return st < in.teile[static_cast<std::size_t>(teil)].stufen.size() ? &in.teile[static_cast<std::size_t>(teil)].stufen[st] : nullptr;
}

// Was ein Klick in einer Unterobjekt-Art trifft: die Ecken (Teil, Ecke).
std::vector<modell::EckOrt> eckenUnter(const ModellAnsicht& a, ImVec2 maus) {
    const ModellTab& t = mt();
    std::vector<modell::EckOrt> out;
    int teil = -1;
    int dr = -1;
    if (!dreieckUnterWaehlbar(a, maus, teil, dr)) { return out; }   // KLEIN: durch Eingefrorenes hindurch
    const modell::Netz* n = netzVon(teil);
    if (n == nullptr || static_cast<std::size_t>(dr) * 3U + 2U >= n->kanten.size()) { return out; }
    const auto& h = haut()[static_cast<std::size_t>(teil)];
    const auto schirm = [&](int ecke) {
        ImVec2 p{-1e9F, -1e9F};
        (void)aufSchirm(a, h[static_cast<std::size_t>(ecke)].data(), p);
        return p;
    };
    const int k0 = dr * 3;
    const auto eckeVon = [&](int k) { return n->kanten[static_cast<std::size_t>(k)].ecke; };
    switch (t.auswahlArt) {
        case AuswahlArt::Ecke: {   // die naechste Ecke des getroffenen Dreiecks
            int best = eckeVon(k0);
            float bd = 1e30F;
            for (int k = k0; k < k0 + 3; ++k) {
                const ImVec2 p = schirm(eckeVon(k));
                const float d = std::hypot(p.x - maus.x, p.y - maus.y);
                if (d < bd) {
                    bd = d;
                    best = eckeVon(k);
                }
            }
            out.push_back(modell::EckOrt{teil, best});
            break;
        }
        case AuswahlArt::Kante:
        case AuswahlArt::Rand: {   // die naechste Kante; Rand: die offene Kantenkette daran (3ds Max "Rand")
            int best = k0;
            float bd = 1e30F;
            for (int k = k0; k < k0 + 3; ++k) {
                const float d = abstandZuStrecke(maus, schirm(eckeVon(k)), schirm(eckeVon(n->kanten[static_cast<std::size_t>(k)].naechste)));
                if (d < bd) {
                    bd = d;
                    best = k;
                }
            }
            if (t.auswahlArt == AuswahlArt::Kante || n->kanten[static_cast<std::size_t>(best)].gegen >= 0) {
                out.push_back(modell::EckOrt{teil, eckeVon(best)});
                out.push_back(modell::EckOrt{teil, eckeVon(n->kanten[static_cast<std::size_t>(best)].naechste)});
                break;
            }
            // alle Randkanten, die ueber gemeinsame Punkte an der getroffenen haengen
            std::vector<char> punktDrin(static_cast<std::size_t>(n->punktZahl), 0);
            std::vector<int> rand;
            for (std::size_t k = 0; k < n->kanten.size(); ++k) {
                if (n->kanten[k].gegen < 0) { rand.push_back(static_cast<int>(k)); }
            }
            const auto pk = [&](int k) { return n->kanten[static_cast<std::size_t>(k)].punkt; };
            const auto pn = [&](int k) { return n->kanten[static_cast<std::size_t>(n->kanten[static_cast<std::size_t>(k)].naechste)].punkt; };
            punktDrin[static_cast<std::size_t>(pk(best))] = 1;
            punktDrin[static_cast<std::size_t>(pn(best))] = 1;
            bool weiter = true;
            while (weiter) {
                weiter = false;
                for (const int k : rand) {
                    const bool a1 = punktDrin[static_cast<std::size_t>(pk(k))] != 0;
                    const bool b1 = punktDrin[static_cast<std::size_t>(pn(k))] != 0;
                    if (a1 != b1) {
                        punktDrin[static_cast<std::size_t>(pk(k))] = 1;
                        punktDrin[static_cast<std::size_t>(pn(k))] = 1;
                        weiter = true;
                    }
                }
            }
            for (std::size_t e = 0; e < n->ecken.size(); ++e) {
                if (punktDrin[static_cast<std::size_t>(n->punktVon[e])] != 0) { out.push_back(modell::EckOrt{teil, static_cast<int>(e)}); }
            }
            break;
        }
        case AuswahlArt::Dreieck:
            for (int k = k0; k < k0 + 3; ++k) { out.push_back(modell::EckOrt{teil, eckeVon(k)}); }
            break;
        case AuswahlArt::Element: {   // 3ds Max "Element": alle Dreiecke, die ueber Kanten zusammenhaengen
            std::vector<char> drin(static_cast<std::size_t>(n->dreiecke()), 0);
            std::vector<int> offen = {dr};
            drin[static_cast<std::size_t>(dr)] = 1;
            while (!offen.empty()) {
                const int d0 = offen.back();
                offen.pop_back();
                for (int k = d0 * 3; k < d0 * 3 + 3; ++k) {
                    const int g = n->kanten[static_cast<std::size_t>(k)].gegen;
                    if (g >= 0 && drin[static_cast<std::size_t>(g / 3)] == 0) {
                        drin[static_cast<std::size_t>(g / 3)] = 1;
                        offen.push_back(g / 3);
                    }
                }
            }
            std::vector<char> ecke(n->ecken.size(), 0);
            for (std::size_t d0 = 0; d0 < drin.size(); ++d0) {
                if (drin[d0] == 0) { continue; }
                for (std::size_t k = d0 * 3; k < d0 * 3 + 3; ++k) { ecke[static_cast<std::size_t>(n->kanten[k].ecke)] = 1; }
            }
            for (std::size_t e = 0; e < ecke.size(); ++e) {
                if (ecke[e] != 0) { out.push_back(modell::EckOrt{teil, static_cast<int>(e)}); }
            }
            break;
        }
        case AuswahlArt::Objekt: break;
    }
    return out;
}

std::vector<modell::EckOrt> eckenImRahmen(const ModellAnsicht& a, ImVec2 p, ImVec2 q) {
    const ModellTab& t = mt();
    const auto& h = haut();
    const ImVec2 mn{std::min(p.x, q.x), std::min(p.y, q.y)};
    const ImVec2 mx{std::max(p.x, q.x), std::max(p.y, q.y)};
    std::vector<modell::EckOrt> out;
    // TEST1411 P: wie 3ds Max Skin "Backface Cull Vertices" - nur Ecken eines Dreiecks, das zur Ansicht zeigt (am Schirm im Uhrzeigersinn:
    // die Vorderseite wie im Spiel, FrontCounterClockwise FALSE)
    const bool rueckAus = t.bereich == ModellBereich::Weights && modellGewichte().rueckseitenAus;
    for (std::size_t i = 0; i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i) || !modellFlaecheWaehlbar(static_cast<int>(i), false)) { continue; }   // KLEIN: Eingefrorenes nimmt der Rahmen nicht
        std::vector<char> vorn;
        if (rueckAus) {
            vorn.assign(h[i].size(), 0);
            const auto& ix = t.anzeige.surfaces[i].indexes;
            for (std::size_t k = 0; k + 2 < ix.size(); k += 3) {
                ImVec2 p0;
                ImVec2 p1;
                ImVec2 p2;
                if (ix[k] >= h[i].size() || ix[k + 1] >= h[i].size() || ix[k + 2] >= h[i].size()) { continue; }
                if (!aufSchirm(a, h[i][ix[k]].data(), p0) || !aufSchirm(a, h[i][ix[k + 1]].data(), p1) || !aufSchirm(a, h[i][ix[k + 2]].data(), p2)) { continue; }
                if ((p1.x - p0.x) * (p2.y - p0.y) - (p2.x - p0.x) * (p1.y - p0.y) > 0.0F) { vorn[ix[k]] = vorn[ix[k + 1]] = vorn[ix[k + 2]] = 1; }
            }
        }
        for (std::size_t e = 0; e < h[i].size(); ++e) {
            if (rueckAus && vorn[e] == 0) { continue; }
            ImVec2 sp;
            if (aufSchirm(a, h[i][e].data(), sp) && sp.x >= mn.x && sp.x <= mx.x && sp.y >= mn.y && sp.y <= mx.y) {
                out.push_back(modell::EckOrt{static_cast<int>(i), static_cast<int>(e)});
            }
        }
    }
    return out;
}

// Max: Strg dazu, Alt weg; Blender: Umschalt dazu (Umschalt auf schon Gewaehltes nimmt es heraus).
void eckenWahlAendern(const std::vector<modell::EckOrt>& treffer) {
    ModellTab& t = mt();
    const ImGuiIO& io = ImGui::GetIO();
    const bool blender = g_app->settings.modellBedienung == 1;
    const bool dazu = blender ? io.KeyShift : io.KeyCtrl;
    const bool weg = !blender && io.KeyAlt;
    const auto gleich = [](const modell::EckOrt& x, const modell::EckOrt& y) { return x.teil == y.teil && x.ecke == y.ecke; };
    const auto drin = [&](const modell::EckOrt& o) {
        return std::any_of(t.eckenWahl.begin(), t.eckenWahl.end(), [&](const modell::EckOrt& w) { return gleich(o, w); });
    };
    const bool alleDrin = blender && dazu && !treffer.empty() && std::all_of(treffer.begin(), treffer.end(), drin);
    if (!dazu && !weg) { t.eckenWahl.clear(); }
    for (const modell::EckOrt& o : treffer) {
        const auto it = std::find_if(t.eckenWahl.begin(), t.eckenWahl.end(), [&](const modell::EckOrt& w) { return gleich(o, w); });
        if (weg || alleDrin) {
            if (it != t.eckenWahl.end()) { t.eckenWahl.erase(it); }
        } else if (it == t.eckenWahl.end()) {
            t.eckenWahl.push_back(o);
        }
    }
}

// --- mb1a2: Weights - Farbe je Knochen und der Pinsel --------------------------------------------------

// Blender weight_to_rgb: blau (0) - tuerkis - gruen - gelb - rot (1), je ein Viertel linear.
void gewichtFarbe(float w, unsigned char rgb[3]) {
    w = std::clamp(w, 0.0F, 1.0F);
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
    if (w <= 0.25F) {
        g = w * 4.0F;
        b = 1.0F;
    } else if (w <= 0.5F) {
        g = 1.0F;
        b = 1.0F - (w - 0.25F) * 4.0F;
    } else if (w <= 0.75F) {
        r = (w - 0.5F) * 4.0F;
        g = 1.0F;
    } else {
        r = 1.0F;
        g = 1.0F - (w - 0.75F) * 4.0F;
    }
    rgb[0] = static_cast<unsigned char>(std::lround(r * 255.0F));
    rgb[1] = static_cast<unsigned char>(std::lround(g * 255.0F));
    rgb[2] = static_cast<unsigned char>(std::lround(b * 255.0F));
}

// Die Figur zum Malen: dieselben Ecken (Pose wie im Spiel), als Bild eine Farbleiste; die UV jeder Ecke zeigt auf ihr
// Gewicht - die Grafikkarte mischt das Gewicht ueber das Dreieck und schlaegt die Farbe nach.
GlmModel g_gewModell;
ModelTextures g_gewTex;
std::string g_gewSchluessel;

bool gewichtsAnsicht() {
    const ModellTab& t = mt();
    return t.bereich == ModellBereich::Weights && t.knochenWahl >= 0;
}

const GlmModel& gewichtsModell() {
    const ModellTab& t = mt();
    const std::string schluessel = std::to_string(t.neuGebaut) + "|" + std::to_string(t.knochenWahl) + "|" + std::to_string(t.lodJetzt);
    if (schluessel == g_gewSchluessel) { return g_gewModell; }
    // Die Farbleiste liegt in der mittleren Haelfte des Bildes (links und rechts davon die Endfarben): an den Raendern
    // mischt der Sampler (WRAP) sonst Blau und Rot. Die Stufen der Bildpyramide werden NICHT gemittelt, sondern an der
    // Mitte jedes Bildpunkts neu abgetastet - gemittelt naehme die Farbe bei kleinen Dreiecken (grosser Weg der UV je
    // Bildpunkt) den Mittelwert der ganzen Leiste an, und ein Gewicht 1 sah gruen aus (mb2_g4_f, an der Ecke 0/213/91).
    const auto stufe = [](int breite, std::vector<std::uint8_t>& rgba) {
        rgba.assign(static_cast<std::size_t>(breite) * 4U, 255);
        for (int i = 0; i < breite; ++i) {
            const float u = (static_cast<float>(i) + 0.5F) / static_cast<float>(breite);
            gewichtFarbe(std::clamp((u - 0.25F) * 2.0F, 0.0F, 1.0F), &rgba[static_cast<std::size_t>(i) * 4U]);
        }
    };
    TextureSet::Tex rampe;
    rampe.width = 512;
    rampe.height = 1;
    stufe(rampe.width, rampe.rgba.schreiben());
    for (int b = rampe.width / 2; b >= 1; b /= 2) {
        TextureSet::Tex::Mip m;
        m.width = b;
        m.height = 1;
        stufe(b, m.rgba.schreiben());
        rampe.mips.push_back(std::move(m));
    }
    GlmModel m = modellStapelZeichnung();   // AP13S: mit den Eintraegen des Modifier-Stapels, die rechnen (ohne: t.anzeige)
    ModelTextures tex;
    tex.bySurface.resize(m.surfaces.size());
    for (std::size_t i = 0; i < m.surfaces.size(); ++i) {
        GlmSurface& s = m.surfaces[i];
        s.shader.clear();
        s.texture = "*gewicht";
        const modell::Netz* n = netzVon(static_cast<int>(i));
        const bool ausStapel = modellStapelErsetzt(static_cast<int>(i));   // AP13S: die Ecken tragen ihre Gewichte selbst
        for (std::size_t k = 0; k < s.verts.size(); ++k) {
            float w = 0.0F;
            if (ausStapel) {
                for (int j = 0; j < 4; ++j) { w += s.verts[k].bones[j] == t.knochenWahl ? s.verts[k].weights[j] : 0.0F; }
            } else if (n != nullptr) {
                w = modell::gewichtVon(*n, static_cast<int>(k), t.knochenWahl);
            }
            s.verts[k].st[0] = 0.25F + std::clamp(w, 0.0F, 1.0F) * 0.5F;   // die mittlere Haelfte der Leiste
            s.verts[k].st[1] = 0.5F;
        }
        tex.bySurface[i] = rampe;
        ++tex.found;
    }
    g_gewModell = std::move(m);
    g_gewTex = std::move(tex);
    g_gewSchluessel = schluessel;
    return g_gewModell;
}

// Zeigt die Ecke zur Kamera? Die Normale gedreht wie die Ecke (Knochen 0, wie die Normalen der Ueberlagerung).
bool zurKamera(const ModellAnsicht& a, const GlmVertex& v, const float p[3]) {
    float nrm[3] = {v.normal[0], v.normal[1], v.normal[2]};
    if (!g_knochen.empty() && v.bones[0] < g_knochen.size()) {
        const BoneMatrix& m = g_knochen[v.bones[0]];
        const float n0[3] = {nrm[0], nrm[1], nrm[2]};
        for (int r = 0; r < 3; ++r) { nrm[r] = m.m[r][0] * n0[0] + m.m[r][1] * n0[1] + m.m[r][2] * n0[2]; }
    }
    float zu[3];
    if (a.art == AnsichtArt::Perspektive) {
        for (int k = 0; k < 3; ++k) { zu[k] = g_app->modelCam.pos[k] - p[k]; }
    } else {
        float r[3];
        float h[3];
        float vv[3];
        ansichtAchsen(a.art, r, h, vv);
        for (int k = 0; k < 3; ++k) { zu[k] = -vv[k]; }
    }
    return nrm[0] * zu[0] + nrm[1] * zu[1] + nrm[2] * zu[2] > 0.0F;
}

std::vector<std::string> knochenNamen() {
    std::vector<std::string> namen;
    for (const GlaBone& b : g_app->anim.bones) { namen.push_back(b.name); }
    return namen;
}

}  // namespace

// AP8: die Ecken der Flaechen im Bild einer Ansicht (Pose wie gezeichnet) fuer die Werkzeuge des Bereichs Weights
void modellEckenBild(const ModellAnsicht& a, ModellEckenBild& aus) {
    const ModellTab& t = mt();
    const auto& h = haut();
    float rechts[3];
    float oben[3];
    float blick[3];
    ansichtAchsen(a.art, rechts, oben, blick);
    const std::size_t zahl = std::min(h.size(), t.anzeige.surfaces.size());
    aus.ort.assign(zahl, {});
    aus.ebene.assign(zahl, {});
    aus.imBild.assign(zahl, {});
    aus.vorn.assign(zahl, {});
    for (std::size_t i = 0; i < zahl; ++i) {
        if (!gezeichnet(i)) { continue; }
        const std::size_t ecken = h[i].size();
        aus.ort[i].resize(ecken);
        aus.ebene[i].resize(ecken);
        aus.imBild[i].assign(ecken, 0);
        aus.vorn[i].assign(ecken, 0);
        for (std::size_t k = 0; k < ecken; ++k) {
            const float* p = h[i][k].data();
            ImVec2 sp;
            if (aufSchirm(a, p, sp)) {
                aus.ort[i][k] = {sp.x, sp.y};
                aus.imBild[i][k] = 1;
            }
            aus.ebene[i][k] = {p[0] * rechts[0] + p[1] * rechts[1] + p[2] * rechts[2], p[0] * oben[0] + p[1] * oben[1] + p[2] * oben[2]};
            aus.vorn[i][k] = k < t.anzeige.surfaces[i].verts.size() && zurKamera(a, t.anzeige.surfaces[i].verts[k], p) ? 1 : 0;
        }
    }
}

bool modellTupfer(int ansicht, ImVec2 maus, bool neuerStrich) {
    ModellTab& t = mt();
    if (ansicht < 0 || ansicht >= 4 || t.knochenWahl < 0) { return false; }
    ModellGewichte& gw = modellGewichte();
    if (gw.werkzeug == 2) { return modellGewichteVerlaufSchritt(ansicht, maus, neuerStrich); }   // AP8: Verlauf statt Tupfer
    if (neuerStrich && modellGewichtGesperrt(t.knochenWahl)) {   // AP8 (W12): wie Blender "Active group is locked, aborting"
        t.meldung = tr(Str::MgGesperrtAktiv);
        return false;
    }
    const ModellAnsicht& a = t.ansichten[ansicht];
    const auto& h = haut();
    std::vector<std::vector<modell::Tupfer>> je(t.anzeige.surfaces.size());
    int zahl = 0;
    for (std::size_t i = 0; i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i)) { continue; }
        for (std::size_t k = 0; k < h[i].size(); ++k) {
            ImVec2 sp;
            if (!aufSchirm(a, h[i][k].data(), sp)) { continue; }
            const float f = modell::abfall(std::hypot(sp.x - maus.x, sp.y - maus.y), t.pinselRadius);
            if (f <= 0.0F || !zurKamera(a, t.anzeige.surfaces[i].verts[k], h[i][k].data())) { continue; }
            je[i].push_back(modell::Tupfer{static_cast<int>(k), f * t.pinselStaerke});
            ++zahl;
        }
    }
    t.gemalteEcken = zahl;
    if (neuerStrich) {
        g_strichSchritt = t.dok.aendern(tr(Str::MbUndoMalen), [](modell::Inhalt&) {});   // FIX612B P2-10: Kennung fuer das Abbrechen
        t.malStrich = true;
        if (t.pinselSpiegeln) { modellGewichteSpiegelStand(); }   // AP8: Punkte und Partner mit der Toleranz des Felds
        // MRESTE: wie Blender (km_weight_paint paint.weight_paint): Strg+Linksklick malt umgekehrt (mode INVERT: Hinzufuegen
        // <-> Abziehen), Umschalt+Linksklick glaettet (mode SMOOTH) - fuer den ganzen Strich. Wie 3ds Max: das gewaehlte Werkzeug.
        // FIX612B P2-6: gesetzt beim Beginn des Strichs, auch wenn der erste Tupfer keine Ecke trifft - vorher stand das hinter
        // der Rueckkehr bei 0 Ecken, und der Strich malte mit der Art des vorigen
        t.strichArt = t.pinselArt;
        const ImGuiIO& io = ImGui::GetIO();
        if (modellBlender() && io.KeyShift) {
            t.strichArt = static_cast<int>(modell::PinselArt::Glaetten);
        } else if (modellBlender() && io.KeyCtrl) {
            const auto p = static_cast<modell::PinselArt>(t.pinselArt);
            t.strichArt = static_cast<int>(p == modell::PinselArt::Abziehen ? modell::PinselArt::Hinzufuegen : modell::PinselArt::Abziehen);
        }
    }
    // AP8: die Bewegung des Pinsels seit dem letzten Tupfer (Verwischen); der erste Tupfer eines Strichs hat keine
    gw.bewegung[0] = neuerStrich ? 0.0F : maus.x - t.letzterTupfer[0];
    gw.bewegung[1] = neuerStrich ? 0.0F : maus.y - t.letzterTupfer[1];
    t.letzterTupfer[0] = maus.x;
    t.letzterTupfer[1] = maus.y;
    if (zahl == 0) { return false; }
    const int spiegelK = modellKnochenSpiegel().partnerVon(t.knochenWahl);   // TEST1411e: mit den Paaren von Hand
    const int knochen = t.knochenWahl;
    const float wert = t.pinselGewicht;
    // AP8: Pinsel bzw. Verwischen mit den Regeln (Sperren, Auto-Normalisieren), danach das Spiegeln beim Malen
    t.dok.vorschau([&](modell::Inhalt& x) { modellGewichteTupferAnwenden(x, a, je, knochen, spiegelK, t.strichArt, wert); });
    ++t.tupferZahl;
    g_app->modelDirty = true;
    return true;
}

void modellStrichEnde() {
    mt().malStrich = false;
    modellGewichteStrichEnde();   // AP8: ein Verlauf endet mit dem Loslassen
}

// FIX612B P2-10 (Entscheidung A17): Strg+Z bei gehaltener Taste beendet einen Pinselstrich, einen Verlauf oder einen Zug am
// Gizmo und nimmt ihn zurueck (Strg+Y bringt ihn wieder); Strg+Y beendet ihn nur. Die gehaltene Taste schreibt danach nicht
// weiter. Vorher nahm Rueckgaengig den Schritt weg, waehrend das Ziehen ohne eigenen Schritt weiterschrieb (das naechste Strg+Z
// nahm es mit dem Schritt davor weg). Ein Verlauf ohne Strecke hinterlaesst keinen Schritt (modellGewichteStrichEnde).
bool modellAnsichtOffenesAbbrechen(bool zuruecknehmen) {
    ModellTab& t = mt();
    ModellGewichte& g = modellGewichte();
    std::uint64_t schritt = 0;
    bool war = false;
    if (g.verlaufZieht) {
        schritt = g.verlaufGeaendert ? g.verlaufSchritt : 0U;
        modellGewichteStrichEnde();
        t.malStrich = false;
        war = true;
    } else if (t.malStrich) {
        schritt = g_strichSchritt;
        t.malStrich = false;
        war = true;
    }
    if (t.griff != 0 && !t.ziehVorher.empty()) {
        schritt = g_ziehSchritt;
        t.griff = 0;
        t.ziehVorher.clear();
        t.rahmen = false;
        war = true;
    }
    if (war && zuruecknehmen && schritt != 0U && t.dok.obenIst(schritt)) { (void)t.dok.rueckgaengig(); }
    if (war) { g_app->modelDirty = true; }
    return war;
}

// MRESTE: Blender Umschalt+X (paint.weight_sample): das Gewicht des gewaehlten Knochens an der Ecke unter der Maus (die
// naechste Ecke des getroffenen Dreiecks) wird das Gewicht des Pinsels
bool modellGewichtAufnehmen(int ansicht, ImVec2 maus) {
    ModellTab& t = mt();
    if (ansicht < 0 || ansicht >= 4 || t.knochenWahl < 0) {
        t.meldung = tr(Str::MbGwKnochenWaehlen);
        return false;
    }
    // die naechste zur Kamera zeigende Ecke unter der Maus - dieselben Ecken, die ein Tupfer dort trifft (modellTupfer)
    const ModellAnsicht& a = t.ansichten[ansicht];
    const auto& h = haut();
    int bestTeil = -1;
    int bestEcke = -1;
    float bd = t.pinselRadius;
    for (std::size_t i = 0; i < h.size() && i < t.anzeige.surfaces.size(); ++i) {
        if (!gezeichnet(i)) { continue; }
        for (std::size_t k = 0; k < h[i].size(); ++k) {
            ImVec2 sp;
            if (!aufSchirm(a, h[i][k].data(), sp)) { continue; }
            const float d = std::hypot(sp.x - maus.x, sp.y - maus.y);
            if (d >= bd || !zurKamera(a, t.anzeige.surfaces[i].verts[k], h[i][k].data())) { continue; }
            bd = d;
            bestTeil = static_cast<int>(i);
            bestEcke = static_cast<int>(k);
        }
    }
    const modell::Inhalt& in = t.dok.inhalt();
    if (bestTeil < 0 || static_cast<std::size_t>(bestTeil) >= in.teile.size() ||
        static_cast<std::size_t>(t.lodJetzt) >= in.teile[static_cast<std::size_t>(bestTeil)].stufen.size()) {
        return false;
    }
    t.pinselGewicht = modell::gewichtVon(in.teile[static_cast<std::size_t>(bestTeil)].stufen[static_cast<std::size_t>(t.lodJetzt)], bestEcke, t.knochenWahl);
    char z[160];
    std::snprintf(z, sizeof z, tr(Str::MrGwAufgenommen), static_cast<double>(t.pinselGewicht));
    t.meldung = z;
    return true;
}

// MRESTE: das Ziehen von F / Umschalt+F / Strg+F (wm.radial_control) folgt der Maus in jedem Bild - auch wenn der Klick,
// der es beendet, den Tasten des Model-Tabs nicht gilt (die Ansicht ruft es auf); Klick uebernimmt, Rechtsklick bricht ab.
static void gewichtRadialSchritt() {
    ModellTab& t = mt();
    if (t.gwModal == 0) { return; }
    const ImGuiIO& io = ImGui::GetIO();
    const float dx = io.MousePos.x - t.gwModalStart;
    float* ziel = t.gwModal == 1 ? &t.pinselRadius : t.gwModal == 2 ? &t.pinselStaerke : &t.pinselGewicht;
    if (t.gwModal == 1) {
        *ziel = std::clamp(t.gwModalWert + dx, 2.0F, 400.0F);   // die Grenzen des Reglers im Rollout
    } else {
        *ziel = std::clamp(t.gwModalWert + dx / 200.0F, 0.0F, 1.0F);
    }
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        *ziel = t.gwModalWert;
        t.gwModal = 0;
        t.gwModalEnde = ImGui::GetFrameCount();
    } else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        t.gwModal = 0;
        t.gwModalEnde = ImGui::GetFrameCount();
    }
    g_app->modelDirty = true;
}

// MRESTE: die Tasten im Bereich Weights wie Blender (km_weight_paint): Umschalt+X Gewicht aufnehmen, Strg+X Gewicht auf
// die Auswahl (paint.weight_set), F / Umschalt+F / Strg+F Radius / Staerke / Gewicht ziehen (wm.radial_control). 3ds Max
// hat im Skin-Modifier keine eigenen Tasten dafuer (Weight Tool, Festwerte im Rollout).
bool modellGewichteTasten() {
    ModellTab& t = mt();
    if (modellGewichteEigeneTasten()) { return true; }   // AP8: wie Blender K (Sperren-Menue), auch ohne gewaehlten Knochen
    if (!gewichtsAnsicht() || !modellBlender() || ImGui::GetIO().WantTextInput) { return false; }
    const ImGuiIO& io = ImGui::GetIO();
    if (t.gwModal != 0) {   // Esc / Enter; die Maus folgt in gewichtRadialSchritt (die Ansicht)
        float* ziel = t.gwModal == 1 ? &t.pinselRadius : t.gwModal == 2 ? &t.pinselStaerke : &t.pinselGewicht;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            *ziel = t.gwModalWert;
            t.gwModal = 0;
            t.gwModalEnde = ImGui::GetFrameCount();
        } else if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)) {
            t.gwModal = 0;
            t.gwModalEnde = ImGui::GetFrameCount();
        }
        return true;
    }
    const auto radial = [&](int art, float wert) {
        t.gwModal = art;
        t.gwModalStart = io.MousePos.x;
        t.gwModalWert = wert;
        t.meldung = tr(Str::MrRadialHinweis);
    };
    const auto zaehlen = [&](Str text) {
        ++t.tastenZaehler;
        t.letzteTaste = tr(text);
        g_app->modelDirty = true;
        return true;
    };
    if (ImGui::IsKeyChordPressed(ImGuiMod_Shift | ImGuiKey_X)) {
        (void)modellGewichtAufnehmen(t.aktiv, io.MousePos);
        return zaehlen(Str::MrGwAufnehmen);
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_X)) {
        (void)modellAufAuswahlSetzen();
        return zaehlen(Str::MbGwAufAuswahl);
    }
    if (ImGui::IsKeyChordPressed(ImGuiKey_F)) {
        radial(1, t.pinselRadius);
        return zaehlen(Str::MbGwRadius);
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Shift | ImGuiKey_F)) {
        radial(2, t.pinselStaerke);
        return zaehlen(Str::MbGwStaerke);
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_F)) {
        radial(3, t.pinselGewicht);
        return zaehlen(Str::MbGwGewicht);
    }
    return false;
}

void modellAuswahlArtSetzen(AuswahlArt a) {
    ModellTab& t = mt();
    if (a != AuswahlArt::Objekt) { t.editArt = a; }
    if (t.auswahlArt != a) { t.eckenWahl.clear(); }
    t.auswahlArt = a;
    g_app->modelDirty = true;
}

bool modellGewichtFarbe(int flaeche, int ecke, float& gewicht) {
    const ModellTab& t = mt();
    const modell::Netz* n = netzVon(flaeche);
    if (n == nullptr || t.knochenWahl < 0 || ecke < 0 || static_cast<std::size_t>(ecke) >= n->ecken.size()) { return false; }
    gewicht = modell::gewichtVon(*n, ecke, t.knochenWahl);
    return true;
}

bool modellEckeAufSchirm(int flaeche, int ecke, ImVec2& out) {
    const ModellTab& t = mt();
    const auto& h = haut();
    if (flaeche < 0 || static_cast<std::size_t>(flaeche) >= h.size() || ecke < 0 ||
        static_cast<std::size_t>(ecke) >= h[static_cast<std::size_t>(flaeche)].size()) {
        return false;
    }
    return aufSchirm(t.ansichten[t.aktiv], h[static_cast<std::size_t>(flaeche)][static_cast<std::size_t>(ecke)].data(), out);
}

namespace {

// --- mb1a2: G/R/S wie Blender (transform.translate/rotate/resize, modal) ------------------------------------

float modalZahl(bool& da) {
    const std::string& z = mt().modal.zahl;
    da = !z.empty() && z != "-" && z != "." && z != "-.";
    return da ? static_cast<float>(std::atof(z.c_str())) : 0.0F;
}

void fuerAuswahlDrehen(const modell::Inhalt& vorher, const float rot[3][3], const float m[3]) {
    const std::vector<BoneMatrix>& pose = bearbeitungsPose();
    mt().umformKnochen = pose;
    mt().dok.vorschau([&](modell::Inhalt& x) {
        if (!pose.empty()) {   // mbvers: in einer Pose um die gezeigte Mitte, je Ecke zurueck in die Bindepose
            const float null[3] = {0.0F, 0.0F, 0.0F};
            umformenPosiert(x, vorher, pose, rot, null, rot, true);
            return;
        }
        fuerAuswahl(x, vorher, [&](modell::Ecke& e, std::size_t, std::size_t, std::size_t) {
            const float d[3] = {e.ort[0] - m[0], e.ort[1] - m[1], e.ort[2] - m[2]};
            float nn[3];
            for (int k = 0; k < 3; ++k) {
                e.ort[k] = m[k] + rot[k][0] * d[0] + rot[k][1] * d[1] + rot[k][2] * d[2];
                nn[k] = rot[k][0] * e.normale[0] + rot[k][1] * e.normale[1] + rot[k][2] * e.normale[2];
            }
            std::memcpy(e.normale, nn, sizeof nn);
        });
        normalenNachUmformen(x, vorher, rot);   // pfix M6
    });
}

// Jedes Bild waehrend G/R/S: aus Mausweg, Achse und Zahl die Umformung des Zustands beim Start.
void modalAnwenden() {
    ModellTab& t = mt();
    ModellModal& m = t.modal;
    if (m.art == 0 || t.ziehVorher.empty()) { return; }
    const ModellAnsicht& a = t.ansichten[std::clamp(m.ansicht, 0, 3)];
    const ImVec2 maus = ImGui::GetIO().MousePos;
    bool hatZahl = false;
    const float zahl = modalZahl(hatZahl);
    ImVec2 sm;
    (void)aufSchirm(a, m.mitte, sm);
    float r[3];
    float h[3];
    float v[3];
    ansichtAchsen(a.art, r, h, v);
    const modell::Inhalt& vorher = t.ziehVorher.front();
    if (m.art == 1) {
        float weg[3] = {0.0F, 0.0F, 0.0F};
        if (hatZahl) {
            weg[m.achse >= 0 ? m.achse : 0] = zahl;   // ohne Achse: die Zahl gilt X (Blender)
        } else {
            const float proPx = laengeFuerPx(a, m.mitte, 100.0F) / 100.0F;
            const float dx = maus.x - m.mausStart[0];
            const float dy = maus.y - m.mausStart[1];
            for (int k = 0; k < 3; ++k) { weg[k] = (dx * r[k] - dy * h[k]) * proPx; }
            if (m.achse >= 0 && !m.ebene) {
                const float w = weg[m.achse];
                weg[0] = weg[1] = weg[2] = 0.0F;
                weg[m.achse] = w;
                // entlang der Achse: Mausweg auf die Achse auf dem Schirm projiziert
                float e[3] = {m.mitte[0], m.mitte[1], m.mitte[2]};
                const float L = laengeFuerPx(a, m.mitte, 100.0F);
                e[m.achse] += L;
                ImVec2 se;
                if (aufSchirm(a, e, se)) {
                    const float sx = se.x - sm.x;
                    const float sy = se.y - sm.y;
                    const float l2 = sx * sx + sy * sy;
                    if (l2 > 1e-3F) { weg[m.achse] = (dx * sx + dy * sy) / l2 * L; }
                }
            } else if (m.achse >= 0 && m.ebene) {
                weg[m.achse] = 0.0F;
            }
        }
        t.dok.vorschau([&](modell::Inhalt& x) { umformen(x, vorher, 1, m.mitte, weg); });
    } else if (m.art == 2) {
        float grad = 0.0F;
        if (hatZahl) {
            grad = zahl;
        } else {
            const float w0 = std::atan2(m.mausStart[1] - sm.y, m.mausStart[0] - sm.x);
            const float w1 = std::atan2(maus.y - sm.y, maus.x - sm.x);
            grad = -(w1 - w0) * 180.0F / kPi;   // gegen den Uhrzeigersinn auf dem Schirm = positiv um die Blickachse zum Betrachter
        }
        float achse[3] = {-v[0], -v[1], -v[2]};
        if (m.achse >= 0) {
            achse[0] = achse[1] = achse[2] = 0.0F;
            achse[m.achse] = 1.0F;
        }
        float rot[3][3];
        drehMatrix(achse, grad, rot);
        fuerAuswahlDrehen(vorher, rot, m.mitte);
    } else {
        float f = 1.0F;
        if (hatZahl) {
            f = zahl;
        } else {
            const float d0 = std::max(std::hypot(m.mausStart[0] - sm.x, m.mausStart[1] - sm.y), 1.0F);
            f = std::hypot(maus.x - sm.x, maus.y - sm.y) / d0;
        }
        float fak[3] = {f, f, f};
        if (m.achse >= 0) {
            for (int k = 0; k < 3; ++k) { fak[k] = (k == m.achse) != m.ebene ? f : 1.0F; }
        }
        t.dok.vorschau([&](modell::Inhalt& x) { umformen(x, vorher, 3, m.mitte, fak); });
    }
    g_app->modelDirty = true;
}

}  // namespace

bool modellModalStarten(int art) {
    ModellTab& t = mt();
    float m[3];
    if (!auswahlMitte(m)) {
        t.meldung = tr(Str::MbModalLeer);
        return false;
    }
    static const Str kNamen[4] = {Str::MbUndoBewegen, Str::MbUndoBewegen, Str::MbUndoDrehen, Str::MbUndoSkalieren};
    t.modal = ModellModal{};
    t.modal.art = art;
    t.modal.ansicht = t.aktiv;
    std::memcpy(t.modal.mitte, m, sizeof m);
    t.modal.mausStart[0] = ImGui::GetIO().MousePos.x;
    t.modal.mausStart[1] = ImGui::GetIO().MousePos.y;
    t.modal.schritt = t.dok.aendern(tr(kNamen[std::clamp(art, 0, 3)]), [](modell::Inhalt&) {});
    t.ziehVorher.clear();
    t.ziehVorher.push_back(t.dok.inhalt());
    return true;
}

void modellModalEnde(bool uebernehmen) {
    ModellTab& t = mt();
    if (t.modal.art == 0) { return; }
    if (!uebernehmen) { (void)t.dok.abbrechen(t.modal.schritt); }   // Rechtsklick/Esc: wie vorher, ohne Schritt
    t.modal = ModellModal{};
    t.ziehVorher.clear();
    g_app->modelDirty = true;
}

// Die Tasten waehrend G/R/S (Blender "Transform Modal Map"): X/Y/Z sperren (zweimal lokal, dreimal aus), Umschalt+X/Y/Z
// die Ebene ohne die Achse, Ziffern/Komma/Minus/Ruecktaste fuer die Zahl, Enter/Linksklick fertig, Esc/Rechtsklick
// zurueck.
bool modellModalTasten() {
    ModellTab& t = mt();
    ModellModal& m = t.modal;
    if (m.art == 0) { return false; }
    const ImGuiIO& io = ImGui::GetIO();
    static const ImGuiKey kAchsen[3] = {ImGuiKey_X, ImGuiKey_Y, ImGuiKey_Z};
    for (int k = 0; k < 3; ++k) {
        if (!ImGui::IsKeyPressed(kAchsen[k], false)) { continue; }
        const bool ebene = io.KeyShift;
        if (m.achse == k && m.ebene == ebene) {
            m.achsStufe = m.achsStufe == 1 ? 2 : 0;   // global -> lokal -> aus
            if (m.achsStufe == 0) { m.achse = -1; }
        } else {
            m.achse = k;
            m.ebene = ebene;
            m.achsStufe = 1;
        }
    }
    for (int z = 0; z <= 9; ++z) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_0 + z), false) || ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_Keypad0 + z), false)) {
            m.zahl += static_cast<char>('0' + z);
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Period, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadDecimal, false)) { m.zahl += '.'; }
    if (ImGui::IsKeyPressed(ImGuiKey_Minus, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false)) {
        m.zahl = !m.zahl.empty() && m.zahl[0] == '-' ? m.zahl.substr(1) : "-" + m.zahl;   // Minus kehrt das Vorzeichen um
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Backspace, false) && !m.zahl.empty()) { m.zahl.pop_back(); }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        modellModalEnde(false);
        return true;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false) ||
        ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        modalAnwenden();
        modellModalEnde(true);
        return true;
    }
    return true;
}

namespace {

// --- Die Ansicht ------------------------------------------------------------------------------

void einpassen(ModellAnsicht& a) {
    float mn[3];
    float mx[3];
    // Zoom Grenzen wie 3ds Max: die gewaehlten Flaechen, sonst alle gezeichneten -
    // in der Pose, der Blickwinkel bleibt.
    const bool auswahl = !mt().auswahl.empty() && grenzen(true, mn, mx);
    if (!auswahl && !grenzen(false, mn, mx)) {
        // ohne gezeichnete Flaeche: die Grenzen der Datei. TEST1411 B: ohne Modell der Platz einer stehenden Figur des Spiels (OpenJK
        // code/game/g_client.cpp playerMins/playerMaxs: DEFAULT_MINS_0/1 -16, DEFAULT_MAXS_0/1 16; code/game/bg_public.h DEFAULT_MINS_2
        // -24, DEFAULT_MAXS_2 40) - die leere Szene steht so da wie mit einer Figur, nichts springt beim Laden
        static constexpr float kFigurMin[3] = {-16.0F, -16.0F, -24.0F};
        static constexpr float kFigurMax[3] = {16.0F, 16.0F, 40.0F};
        const bool ohneModell = g_app->model.empty();
        for (int k = 0; k < 3; ++k) {
            mn[k] = ohneModell ? kFigurMin[k] : g_app->model.mins[k];
            mx[k] = ohneModell ? kFigurMax[k] : g_app->model.maxs[k];
        }
    }
    float groesse = 0.0F;
    for (int k = 0; k < 3; ++k) {
        a.mitte[k] = (mn[k] + mx[k]) * 0.5F;
        groesse = std::max(groesse, mx[k] - mn[k]);
    }
    // Das Seitenverhaeltnis zaehlt: in einer schmalen Ansicht bestimmt die
    // Breite, wie weit zurueck es geht (Kasten in Achsen der Ansicht, 10 % Rand).
    float r[3];
    float h[3];
    float v[3];
    ansichtAchsen(a.art, r, h, v);
    float halbB = 0.0F;
    float halbH = 0.0F;
    float halbT = 0.0F;
    for (int k = 0; k < 3; ++k) {
        const float e = (mx[k] - mn[k]) * 0.5F;
        halbB += std::fabs(r[k]) * e;
        halbH += std::fabs(h[k]) * e;
        halbT += std::fabs(v[k]) * e;
    }
    const float seiten = a.groesse[0] > 0.0F && a.groesse[1] > 0.0F ? a.groesse[0] / a.groesse[1] : 1.0F;
    a.halbHoehe = std::max(std::max(halbH, halbB / seiten) * 1.1F, 4.0F);
    if (a.art == AnsichtArt::Perspektive) {
        const float fy = std::tan(g_app->modelCam.fovY * kPi / 360.0F);
        const float noetig = std::max(halbH / fy, halbB / (fy * seiten)) * 1.1F + halbT;
        g_app->modelOrbit.distance = std::max(noetig, std::max(groesse * 0.5F, 8.0F));
        float vorn[3];
        g_app->modelCam.forward(vorn);
        for (int k = 0; k < 3; ++k) { g_app->modelCam.pos[k] = a.mitte[k] - vorn[k] * g_app->modelOrbit.distance; }
    }
    g_app->modelDirty = true;
}

std::string g_eingepasst;                // Modell, fuer das die Ansichten eingepasst sind
constexpr const char* kLeereSzene = "\x01";   // TEST1411 B: g_eingepasst ohne Modell (kein Pfad beginnt mit einem Steuerzeichen)
std::array<std::string, 4> g_sichtStand;   // je Ansicht: was zuletzt gezeichnet wurde

std::vector<gpu::ModellZusatz> zusaetze(const ModellSchattierung& sch) {
    const ModellTab& t = mt();
    std::vector<gpu::ModellZusatz> z;
    for (const ModellAnbau& a : t.anbauten) {
        if (a.versteckt) { continue; }   // mb1a2: Auge im Explorer
        gpu::ModellZusatz x;
        if (!anbauWelt(a, x.welt)) { continue; }
        x.modell = &a.modell;
        x.texturen = g_app->showModelTextures && !sch.weiss && a.texturen.found != 0 ? &a.texturen : nullptr;
        z.push_back(std::move(x));
    }
    if (t.an.boden) {
        float groesse = 0.0F;
        for (int k = 0; k < 2; ++k) { groesse = std::max(groesse, std::fabs(g_app->model.mins[k]) + std::fabs(g_app->model.maxs[k])); }
        groesse = std::max(groesse, 32.0F);
        const float welt[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        gpu::ModellZusatz x;
        x.modell = &bodenModell(t.an.bodenZ, groesse);
        x.figur = false;   // Stufe 3: keine Silhouette
        std::memcpy(x.welt, welt, sizeof x.welt);
        z.push_back(std::move(x));
    }
    return z;
}

gpu::ModellAnsichtArt zeichenArt(const ModellAnsicht& a, int w, int h) {
    const ModellSchattierung& sch = a.sch;
    gpu::ModellAnsichtArt art;
    art.hintergrund = g_app->settings.modellHintergrund;   // mb1a2
    art.drahtgitter = sch.drahtgitter;   // MBKOPF: je Ansicht
    art.kantenUeber = sch.kanten;
    art.zweiseitig = sch.zweiseitig;
    // Stufe 3: Silhouette (Figur schwarz auf hellem Grund) und Ghosts
    if (mt().silhouette) {
        art.silhouette[0] = art.silhouette[1] = art.silhouette[2] = 0.04F;
        art.silhouette[3] = 1.0F;
        art.hintergrund = 0xE8E8E8;
    }
    art.geister = modellGeister();
    art.raster = rasterFuer(a, w, h);   // MBRASTER
    // AP5: Alpha-Blending und Texturfilter wie ModView (P3a); Overlays aus wie Blender (P10): ohne Raster, Boden-Linien, Achsen
    art.opak = !modellPr().alpha;
    art.punktFilter = !modellPr().filter;
    for (int i = 0; i < 4; ++i) {
        if (&mt().ansichten[i] == &a && modellPr().overlaysAus[i]) { art.raster.clear(); }
    }
    modellKdFormen(a, w, h, art);   // AP13K: Knochen und Griffe als Formen im Bild, im Vordergrund, Durchsicht
    return art;
}

// MBKOPF: "Weisse Texturen" der Ansicht (Blender: Solid) zusaetzlich zum Schalter Texturen der Werkzeugleiste
const ModelTextures* texturen(const ModellSchattierung& sch) {
    return (g_app->showModelTextures && !sch.weiss && g_app->modelTextures.found != 0) ? &g_app->modelTextures : nullptr;
}

// TEST1411 B (shank 14.11.: "es sollte leer auch schon so aussehen"): ohne Modell steht mittig ueber dem Raster der aktiven Ansicht der
// Ladehinweis mit den zwei Wegen zu einer Figur - dem NPC-Browser und dem Oeffnen einer .glm (dieselben wie in der Werkzeugleiste)
void leerHinweis(ImVec2 lo, float w, float h) {
    const float fs = ImGui::GetFontSize();
    const ImGuiStyle& st = ImGui::GetStyle();
    const char* titel = tr(Str::T1bLeerTitel);
    const char* text = tr(Str::ModelNone);
    const char* npc = tr(Str::T1bNpcBrowser);
    const char* glm = tr(Str::OpenGlm);
    const float pol = std::floor(fs * 0.8F);
    const float knoepfe = ImGui::CalcTextSize(npc).x + ImGui::CalcTextSize(glm).x + st.FramePadding.x * 4.0F + st.ItemSpacing.x;
    const float titelB = ImGui::CalcTextSize(titel).x;
    const float innen = std::floor(std::min(std::max({titelB, std::min(ImGui::CalcTextSize(text).x, fs * 24.0F), knoepfe}), std::max(w - 2.0F * pol - fs * 2.0F, fs * 6.0F)));
    const float textH = cjkTextSize(text, nullptr, false, innen).y;
    const float hoehe = fs + st.ItemSpacing.y + textH + st.ItemSpacing.y * 2.0F + ImGui::GetFrameHeight();
    const ImVec2 p0{std::floor(lo.x + (w - innen) * 0.5F) - pol, std::floor(lo.y + (h - hoehe) * 0.5F) - pol};
    const ImVec2 p1{p0.x + innen + 2.0F * pol, p0.y + hoehe + 2.0F * pol};
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p0, p1, ImGui::GetColorU32(ImGuiCol_PopupBg, 0.9F), st.PopupRounding);
    dl->AddRect(p0, p1, ImGui::GetColorU32(ImGuiCol_Border), st.PopupRounding);
    const float x0 = p0.x + pol;
    ImGui::SetCursorScreenPos(ImVec2{x0 + std::floor((innen - titelB) * 0.5F), p0.y + pol});
    cjkTextUnformatted(titel);
    ImGui::SetCursorScreenPos(ImVec2{x0, ImGui::GetCursorScreenPos().y});
    ImGui::PushTextWrapPos(x0 + innen - ImGui::GetWindowPos().x);
    cjkTextDisabled("%s", text);
    ImGui::PopTextWrapPos();
    ImGui::SetCursorScreenPos(ImVec2{x0 + std::floor((innen - knoepfe) * 0.5F), ImGui::GetCursorScreenPos().y + st.ItemSpacing.y});
    if (ImGui::Button(npc)) { g_app->npcBrowserOffen = true; }
    ImGui::SetItemTooltip("%s", tr(Str::NpcBrowserHint));
    ImGui::SameLine();
    if (ImGui::Button(glm)) { openModelFile(); }
    ImGui::SetItemTooltip("%s", tr(Str::OpenGlmHint));
}

// Die Bedienung einer Ansicht mit Modell: G/R/S, Malen, Gewichte, Kontextmenue, Bewegungspfade, Gizmo, Griffe, Knochen, Rahmen und
// Auswahl (die Navigation steht davor in eineAnsicht: modellNavMaus).
void ansichtBedienen(int n, ModellAnsicht& a, bool ueber, bool hatMitte, float mitte[3]) {
    ModellTab& t = mt();
    ImGuiIO& io = ImGui::GetIO();
    // mb1a2: G/R/S wie Blender laufen ueber die Maus, bis Klick/Enter/Esc (modellModalTasten)
    if (t.modal.art != 0 && t.modal.ansicht == n) { modalAnwenden(); }
    // mb1a2: im Bereich Weights malt die linke Taste mit dem Pinsel (ein Strich = ein Rueckgaengig-Schritt)
    if (t.aktiv == n) { gewichtRadialSchritt(); }   // MRESTE: F / Umschalt+F / Strg+F
    const bool gewMalen = gewichtsAnsicht() && modellGewichte().malen && t.modal.art == 0 && t.gwModal == 0 && t.gwModalEnde != ImGui::GetFrameCount();   // AP8: Hauptknopf
    // Modell-Block 1c: im Bereich Painting malt die linke Taste auf das Bild (ein Strich = ein Rueckgaengig-Schritt in Kacheln)
    const bool texMalen = modellMalenAktiv() && t.modal.art == 0 && !modellMalenModal();
    if (texMalen && ueber && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && io.KeyAlt && !io.KeyCtrl && !io.KeyShift) {
        (void)modellMalenZielAufnehmen(a, io.MousePos);   // TEST1411 O: Alt+Klick waehlt die Textur der Flaeche als Ziel
        t.aktiv = n;
    } else if (texMalen && ueber && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt) {
        if (!modellMalenAufnehmen(a, io.MousePos)) { (void)modellMalenAnsicht(a, io.MousePos, true); }
        t.aktiv = n;
    } else if (texMalen && t.aktiv == n && ImGui::IsMouseDown(ImGuiMouseButton_Left) && (io.MouseDelta.x != 0.0F || io.MouseDelta.y != 0.0F)) {
        (void)modellMalenAnsicht(a, io.MousePos, false);
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) && !mt().malen.strich2d) { modellMalenEnde(); }
    const bool malen = gewMalen || texMalen;
    if (gewMalen && ueber && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt && t.gwAufnehmenKlick) {
        t.gwAufnehmenKlick = false;
        (void)modellGewichtAufnehmen(n, io.MousePos);
        t.aktiv = n;
    } else if (gewMalen && ueber && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt) {
        (void)modellTupfer(n, io.MousePos, true);
    } else if (gewMalen && t.malStrich && t.aktiv == n && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        // Blender: ein neuer Tupfer nach einem Zehntel des Radius Weg (Pinsel "Spacing" 10 %)
        if (std::hypot(io.MousePos.x - t.letzterTupfer[0], io.MousePos.y - t.letzterTupfer[1]) >= t.pinselRadius * 0.1F) {
            (void)modellTupfer(n, io.MousePos, false);
        }
    }
    if (t.malStrich && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) { modellStrichEnde(); }
    // mb1a2: Rechtsklick ohne Ziehen oeffnet das Menue der Ansicht (Max: Quad-Menue, Blender: Kontextmenue)
    if (ueber && t.modal.art == 0 && t.modalEndeBild != ImGui::GetFrameCount() && ImGui::IsMouseReleased(ImGuiMouseButton_Right) &&
        ImGui::GetMouseDragDelta(ImGuiMouseButton_Right).x == 0.0F && ImGui::GetMouseDragDelta(ImGuiMouseButton_Right).y == 0.0F) {
        t.kontextOeffnen = true;
    }
    // Stufe 3b: ein Punkt eines Bewegungspfads (Becken/Wurzel) zieht vor Gizmo und Rahmen
    const bool pfadKlick = !malen && t.modal.art == 0 && ueber && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt && modellPfadZiehenStart(a, io.MousePos);
    if (t.aktiv == n) { modellPfadZiehenWeiter(a); }
    if (ueber && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) { modellPfadTooltip(a, io.MousePos); }
    if (!pfadKlick && !malen && t.modal.art == 0 && t.modalEndeBild != ImGui::GetFrameCount() && ueber && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
        (!io.KeyAlt || t.auswahlArt != AuswahlArt::Objekt)) {
        t.griff = hatMitte ? gizmoGriff(a, mitte, io.MousePos) : 0;
        t.ziehStart[0] = io.MousePos.x;
        t.ziehStart[1] = io.MousePos.y;
        t.ziehVorher.clear();
        t.rahmen = t.griff == 0;
        t.rahmenStart[0] = io.MousePos.x;
        t.rahmenStart[1] = io.MousePos.y;
    }
    // FIX612C (P3-8): das Ende des Zugs haengt nicht am Gizmo - nimmt eine Taste es bei gehaltener Maus weg (wie 3ds Max Q), endet
    // der Zug sofort; sonst blieben Griff und Rig-Zug offen, und Strg+Z verwarf den Schritt, statt ihn zurueckzunehmen
    if (t.aktiv == n && t.griff != 0) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && hatMitte) {
            gizmoZiehen(a, mitte);
        } else {
            t.griff = 0;
            t.ziehVorher.clear();
            modellRigZiehenEnde();   // Stufe 3
        }
    }
    // Stufe 3: im Bereich Animation waehlt ein Klick auf einen Griff des Rigs (vor dem Netz)
    if (t.aktiv == n && t.rahmen && ImGui::IsMouseReleased(ImGuiMouseButton_Left) && t.bereich == ModellBereich::Animation && modellRigDa() &&
        std::hypot(io.MousePos.x - t.rahmenStart[0], io.MousePos.y - t.rahmenStart[1]) < 4.0F) {
        const int griff = modellRigGriffUnter(a, io.MousePos);
        if (griff >= 0) { t.rahmen = false; }
        modellRigGriffWaehlen(griff);   // daneben: keiner (die Netz-Auswahl geht weiter)
    }
    // TEST1411 I (shank 14.11.: "ich kann keine bones auswählen ... geht das erst wenn ich ein controll rig erzeuge"): wie 3ds Max sind die
    // Knochen von Anfang an waehlbar - ein Klick waehlt den Knochen (seine Form, sonst durch die Figur hindurch), mit und ohne Rig
    if (t.aktiv == n && t.rahmen && ImGui::IsMouseReleased(ImGuiMouseButton_Left) && t.bereich == ModellBereich::Animation &&
        std::hypot(io.MousePos.x - t.rahmenStart[0], io.MousePos.y - t.rahmenStart[1]) < 4.0F && modellAnimKnochenKlick(a, io.MousePos)) {
        t.rahmen = false;
    }
    if (t.aktiv == n && t.rahmen && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        t.rahmen = false;
        const ImVec2 start{t.rahmenStart[0], t.rahmenStart[1]};
        const bool klick = std::hypot(io.MousePos.x - start.x, io.MousePos.y - start.y) < 4.0F;
        if (modellBlKlick(a, klick, start, io.MousePos)) {
            // AP4: Werkzeug Messen bzw. Knochen waehlen (Ansehen/Pruefen)
        } else if (t.bereich == ModellBereich::Modellieren && modellMeshKlick(a, klick, start, io.MousePos)) {
            // Modell-Block 1d: Punkte, Kanten, Raender, Vielecke, Elemente des Arbeitsnetzes (und Cut / Target Weld)
        } else if (t.auswahlArt != AuswahlArt::Objekt) {   // mb1a2: Ecke, Kante, Dreieck, Rand, Element
            eckenWahlAendern(klick ? eckenUnter(a, io.MousePos) : eckenImRahmen(a, start, io.MousePos));
        } else if (klick) {
            const int f = flaecheUnter(a, io.MousePos);
            auswahlAendern(f >= 0 ? std::vector<int>{f} : std::vector<int>{});
        } else {
            auswahlAendern(flaechenImRahmen(a, start, io.MousePos));
        }
        g_app->modelDirty = true;
    }
}

void eineAnsicht(int n, ImVec2 groesse, bool neu) {
    ModellTab& t = mt();
    ModellAnsicht& a = t.ansichten[n];
    const int w = std::max(32, static_cast<int>(groesse.x));
    const int h = std::max(32, static_cast<int>(groesse.y));
    ImGui::PushID(n);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0F, 0.0F});
    ImGui::BeginChild("mtansicht", ImVec2{static_cast<float>(w), static_cast<float>(h)}, ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    const ImVec2 lo = ImGui::GetCursorScreenPos();
    a.lo[0] = lo.x;
    a.lo[1] = lo.y;
    a.groesse[0] = static_cast<float>(w);
    a.groesse[1] = static_cast<float>(h);
    a.sichtbar = true;
    modellAnsichtAnimieren(n);   // MBKOPF: weicher Wechsel von ViewCube/Gizmo
    modellNavVorBild(n);         // MBNAV: weiche Wechsel der Navigation, Verlauf der Ansichtsaenderungen
    baueSicht(a, w, h, a.viewProj);
    ImGuiIO& io = ImGui::GetIO();
    // MBKOPF: Kopfzeile, ViewCube und Gizmo bedienen sich selbst - dort waehlt, kreist und oeffnet kein Klick die Ansicht
    const bool ueberAnsicht = ImGui::IsWindowHovered() && !modellKopfTreffer(a, io.MousePos);
    if (ueberAnsicht && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Middle) ||
                         ImGui::IsMouseClicked(ImGuiMouseButton_Right))) {
        t.aktiv = n;
        t.klickDrinBild = ImGui::GetFrameCount();
    }
    // MBNAV: Rad und Mitteltaste je Bedienmodus wie 3ds Max bzw. Blender (app_modelltab_nav.cpp). Laeuft ein
    // Navigationsmodus (Alt+Z, Strg+P, Strg+R, Strg+W), gehoeren ihm auch die linke und die rechte Taste: die Ansicht
    // waehlt, malt und oeffnet dann nichts.
    const bool ueber = ueberAnsicht && !modellNavMaus(n, a, ueberAnsicht);
    // TEST1411 B: ohne Modell bleibt nur die Navigation (wie 3ds Max in einer leeren Szene) - nichts zu waehlen, zu malen oder zu ziehen
    const bool leer = g_app->model.empty();
    float mitte[3];
    const bool hatMitte = !leer && t.gizmo != 0 && t.modal.art == 0 && auswahlMitte(mitte);
    if (!leer) { ansichtBedienen(n, a, ueber, hatMitte, mitte); }
    // --- Zeichnen -----------------------------------------------------------
    // TEST1411 D (shank 14.11.: "beim Zoomen sehe ich das Modell doppelt"): Rad, Orbit und Verschieben (modellNavMaus) aendern die
    // Kamera NACH baueSicht oben. Gezeichnet wurde mit der alten Matrix, gemerkt aber der Stand der neuen Kamera - im naechsten Bild
    // war der Stand gleich, das Bild blieb eine Raste zurueck, Drahtgitter, Auswahl, Knochen und Griffe standen daneben. Darum hier die
    // Matrix der Kamera, wie sie nach der Eingabe steht; Bild und Ueberlagerung dieses Bilds rechnen mit ihr.
    baueSicht(a, w, h, a.viewProj);
    // REST Punkt 1: mit dem Stand der bemalten Textur - ein Tupfer (3D hier oben, 2D im Bild links) zeigt sich im selben
    // Bild; modelDirty allein kam zu spaet (die Ansichten fragen es vor dem Malen, am Ende des Bilds geht es aus)
    char stand[300];
    std::snprintf(stand, sizeof stand, "%d|%d|%d|%d|%d%d%d%d%d|%.3f|%.3f|%.3f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f", w, h,
                  static_cast<int>(a.art), t.malen.ansichtStand, a.sch.drahtgitter ? 1 : 0, a.sch.kanten ? 1 : 0, a.sch.zweiseitig ? 1 : 0,
                  a.sch.weiss ? 1 : 0, a.sch.raster ? 1 : 0, static_cast<double>(t.orthoWinkel[0]), static_cast<double>(t.orthoWinkel[1]),
                  static_cast<double>(t.orthoWinkel[2]),
                  static_cast<double>(g_app->modelCam.pos[0]), static_cast<double>(g_app->modelCam.pos[1]),
                  static_cast<double>(g_app->modelCam.pos[2]), static_cast<double>(g_app->modelCam.angles[0]),
                  static_cast<double>(g_app->modelCam.angles[1]), static_cast<double>(g_app->modelCam.angles[2]),
                  static_cast<double>(g_app->modelCam.fovY),
                  static_cast<double>(a.mitte[0]), static_cast<double>(a.mitte[1]), static_cast<double>(a.mitte[2]),
                  static_cast<double>(a.halbHoehe), static_cast<double>(g_app->modelOrbit.distance));
    // TEST1411 D: dazu die Matrix, mit der gezeichnet wird, bitgenau - jede Aenderung der Sicht zeichnet neu, auch eine, die die
    // gerundeten Kamerawerte oben nicht zeigen
    char matrix[16 * 9 + 1];
    for (int k = 0; k < 16; ++k) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &a.viewProj[k], sizeof bits);
        std::snprintf(matrix + k * 9, 10, "%08x|", static_cast<unsigned>(bits));
    }
    // MBRASTER, AP5, AP13K; dazu der Geraetestand: nach einem Geraeteverlust ist das Ziel neu und leer (Codepruefung seit rc611, R1)
    const std::string standGanz = std::string(stand) + matrix + rasterStand(a) + modellPrStand(n) + modellKdStand(a, w, h) + "|g" + std::to_string(render::texturStand());
    if (neu || g_sichtStand[static_cast<std::size_t>(n)] != standGanz) {
        gpu::modellZielWaehlen(n);
        if (gpu::bereiteModellZiel(w, h)) {
            const auto ab = std::chrono::steady_clock::now();
            std::string fehler;
            const bool gw = gewichtsAnsicht();
            // AP13S: modellStapelZeichnung() ist t.anzeige, solange kein Eintrag des Modifier-Stapels rechnet
            const int aufrufe = gpu::zeichneModellAnsicht(gw ? gewichtsModell() : modellStapelZeichnung(), gw ? &g_gewTex : texturen(a.sch), g_knochen, a.viewProj,
                                                          true, &fehler, zeichenArt(a, w, h), zusaetze(a.sch));
            if (aufrufe == 0 && !fehler.empty()) { diag::detail("Modellfenster: " + fehler); }
            g_app->modellAufrufe = aufrufe;
            ++g_app->modellNeuGezeichnet;
            g_app->modellCpuMsSumme += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - ab).count();
            g_sichtStand[static_cast<std::size_t>(n)] = standGanz;
        }
    }
    gpu::modellZielWaehlen(n);
    if (gpu::modellZielTextur() != nullptr) {
        ImGui::Image(reinterpret_cast<ImTextureID>(gpu::modellZielTextur()), ImVec2{static_cast<float>(w), static_cast<float>(h)});
    }
    if (!leer && !modellPr().overlaysAus[std::clamp(n, 0, 3)]) { ueberlagerung(a, ImGui::GetWindowDrawList()); }   // AP5 P10: Overlays wie Blender
    if (hatMitte) { gizmoZeichnen(a, mitte); }
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (!leer && gewichtsAnsicht() && ueber && modellGewichte().malen && modellGewichte().werkzeug != 2) {   // mb1a2: der Pinselkreis (AP8: nicht beim Waehlen und beim Verlauf)
        dl->AddCircle(io.MousePos, t.pinselRadius, IM_COL32(255, 255, 255, 200), 48, 1.5F);
        ++t.ueber[11];
    }
    if (t.modal.art != 0 && t.modal.ansicht == n) {   // mb1a2: was G/R/S gerade tut (wie Blenders Kopfzeile)
        static const char* const kArt[4] = {"", "G", "R", "S"};
        char z[120];
        std::snprintf(z, sizeof z, "%s  %s%s  %s", kArt[std::clamp(t.modal.art, 0, 3)], t.modal.ebene ? "Shift+" : "",
                      t.modal.achse >= 0 ? (t.modal.achse == 0 ? "X" : (t.modal.achse == 1 ? "Y" : "Z")) : "", t.modal.zahl.c_str());
        dl->AddText(ImVec2{lo.x + 6.0F, lo.y + ImGui::GetFontSize() * 1.4F}, IM_COL32(255, 230, 60, 255), z);
    }
    if (t.aktiv == n && t.rahmen && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        dl->AddRect(ImVec2{t.rahmenStart[0], t.rahmenStart[1]}, io.MousePos, IM_COL32(255, 255, 255, 200));
    }
    if (t.aktiv == n) { dl->AddRect(lo, ImVec2{lo.x + static_cast<float>(w), lo.y + static_cast<float>(h)}, IM_COL32(230, 180, 40, 255), 0.0F, 0, 2.0F); }
    modellNavUeberlagerung(n, a, dl);   // MBNAV: Name des Navigationsmodus, Kreis des Orbit-Modus, Rahmen des Bereichs
    // MBKOPF: ViewCube bzw. Gizmo und die Kopfzeile wie die Viewport Label Menus von 3ds Max / die Kopfzeile von Blender
    drawModellNavigation(n, a);
    drawModellKopfzeile(n, a);
    modellBlUeberlagerung(n, a, dl);   // AP4: wie Blender "N Seitenleiste - T Werkzeuge", die Messung
    if (!leer) { modellPrUeberlagerung(n, a, dl); }   // AP5: rote Striche, Knochenbezuege, "LOD - Dreiecke" unten rechts
    if (leer && n == t.aktiv) { leerHinweis(lo, static_cast<float>(w), static_cast<float>(h)); }   // TEST1411 B
    ImGui::EndChild();
    ImGui::PopID();
}

}  // namespace

bool modellAufSchirm(const ModellAnsicht& a, const float p[3], ImVec2& out) { return aufSchirm(a, p, out); }
bool modellAuswahlMitteJetzt(float m[3]) { return auswahlMitte(m); }   // TEST1411 G
int modellRasterNormale(AnsichtArt art) {
    if (art == AnsichtArt::Vorne || art == AnsichtArt::Hinten) { return 1; }
    if (art == AnsichtArt::Links || art == AnsichtArt::Rechts) { return 0; }
    return 2;
}
bool modellGrenzen(bool nurAuswahl, float mn[3], float mx[3]) { return grenzen(nurAuswahl, mn, mx); }   // MBNAV
// Modell-Block 1d: fuer das Modellieren (gui/wof/app_modelltab_mesh.cpp)
bool modellDreieckUnter(const ModellAnsicht& a, ImVec2 maus, int& teil, int& dreieck) { return dreieckUnter(a, maus, teil, dreieck); }
bool modellDreieckUnterWaehlbar(const ModellAnsicht& a, ImVec2 maus, int& teil, int& dreieck) { return dreieckUnterWaehlbar(a, maus, teil, dreieck); }
std::vector<int> modellFlaechenUnter(const ModellAnsicht& a, ImVec2 maus) { return flaechenUnter(a, maus); }
void modellAuswahlUmformen(const modell::Inhalt& vorher, int art, const float mitte[3], const float wert[3]) {
    mt().dok.vorschau([&](modell::Inhalt& x) { umformen(x, vorher, art, mitte, wert); });
    g_app->modelDirty = true;
}
const std::vector<std::vector<std::array<float, 3>>>& modellHaut() { return haut(); }

const std::vector<BoneMatrix>& modellBearbeitungsPose() { return bearbeitungsPose(); }
bool modellTeilGezeichnet(int teil) { return teil >= 0 && gezeichnet(static_cast<std::size_t>(teil)); }
const std::vector<std::vector<std::array<float, 3>>>& modellHautOrte() { return haut(); }   // AP5

void modellAnsichtEinpassenAktiv() {
    ModellTab& t = mt();
    einpassen(t.ansichten[t.aktiv]);
}

namespace {
void homeHolen();   // KLEIN: weiter unten bei modellHomeFlug
}

void drawModellArbeitsflaeche() {
    ModellTab& t = mt();
    // TEST1411 B: auch ohne Modell (die leere Szene) - sie wird wie ein eigenes Modell eingepasst, auf den Platz einer Figur (einpassen)
    const bool ohneModell = g_app->model.empty();
    const std::string einpassFuer = ohneModell ? std::string(kLeereSzene) : g_app->modelPath;
    modellPrSchritt();   // AP5: vier Ansichten je Bereich wie 3ds Max (R7), Z wie Blender
    modellAnzeigeAktualisieren();
    if (g_eingepasst != einpassFuer) {
        // Neue Figur: die vier Ansichten (Oben, Vorne, Links, Perspektive) auf sie einpassen.
        const AnsichtArt arten[4] = {AnsichtArt::Oben, AnsichtArt::Vorne, AnsichtArt::Links, AnsichtArt::Perspektive};
        for (int i = 0; i < 4; ++i) {
            t.ansichten[i].art = arten[i];
            t.ansichten[i].animStart = -1.0;
            if (i < 3) { einpassen(t.ansichten[i]); }
        }
        // MBKOPF: die Perspektive von vorne und mittig (shank 10.11.: "das das model immer von vorne angezeigt wird und
        // nicht von der Seite") - eingepasst, sobald die Ansicht ihre Groesse und die Pose kennt
        t.einpassenOffen = true;
        homeHolen();   // KLEIN: ein gesetztes Home gehoert zur Figur - das dieser Figur aus den Einstellungen, sonst keins
        modellNavZuruecksetzen();   // MBNAV
        g_eingepasst = einpassFuer;
    }
    modellDrehteller();
    // Stufe 3: ein Griff, der in der Ansicht gezogen wird, aendert das Dokument erst nach posieren() dieses Bilds - und
    // modelDirty geht am Ende des Bilds aus. Darum: neu posieren, sobald sich das Dokument geaendert hat (mb4_rig1: der
    // gezogene Griff drehte die Hand nicht, 0,00 Grad statt 30).
    if (t.einpassenOffen && t.ansichten[3].groesse[0] > 0.0F) {
        posieren();
        t.einpassenOffen = false;
        // Ein leeres Dokument (neues Requisit) hat nichts zum Einpassen: die Kamera bleibt, wie bis rc611. Eingepasst stand
        // sie 8 Einheiten vor dem leeren Ursprung, und der erste Kasten (64 Einheiten) ragte weit ueber den Rand der Ansicht.
        float mn[3];
        float mx[3];
        const bool leer = !grenzen(false, mn, mx) && !(g_app->model.maxs[0] > g_app->model.mins[0] || g_app->model.maxs[1] > g_app->model.mins[1] ||
                                                       g_app->model.maxs[2] > g_app->model.mins[2]);
        if (!leer || ohneModell) {   // TEST1411 B: ohne Modell der Platz einer Figur
            // die Orthoansichten der vier Ansichten ebenfalls in der Pose: oben beim Laden kannten sie nur die Ecken davor -
            // Vorne und Links standen nach Alt+W unten abgeschnitten (Rahmen y 0,43..1,35)
            for (int i = 0; i < 3; ++i) { einpassen(t.ansichten[i]); }
            modellStartansicht(3);
        }
    }
    // ENTSCHEID3A (B11): ein Auge im Modifier-Stapel (nur Anzeige, kein Schritt des Dokuments) posiert und zeichnet neu - das Feld
    // steht hinter der Ansicht, modelDirty ginge vorher am Ende des Bilds aus
    static int ent3aStand = -1;
    static bool setupVorher = false;   // TEST1411 N: der Wechsel Setup/Animation posiert neu (die Setup-Pose ist die Grundstellung)
    const bool setup = modellAnimSetup();
    const bool neu = g_app->modelDirty || t.dok.stand() != g_posiertBeiStand || modellEnt3a().ansichtStand != ent3aStand || setup != setupVorher;
    setupVorher = setup;
    if (neu) {
        posieren();
        g_posiertBeiStand = t.dok.stand();
        ent3aStand = modellEnt3a().ansichtStand;
    }
    g_app->modellKnochenLinien = 0;
    for (int& u : t.ueber) { u = 0; }
    t.griffeGezeichnet = 0;   // Stufe 3: Zaehler je Bild
    t.ikGezeichnet = 0;       // Stufe 4
    t.pfadPunkte = 0;
    t.pfadSchluessel = 0;
    modellKlickPruefen();
    modellMalenVorschauAbgleich();   // P19
    // AP3: die Bereiche und der Hinweis des Bedienmodus stehen in der Kopfzeile des Tabs (drawModellBereiche in gui/app_modelltab_feld.cpp)
    const ImVec2 frei = ImGui::GetContentRegionAvail();
    // Das Befehlsfeld behaelt seine Breite (AP3: mit der Trennkante ziehbar, Vorgabe 22 Zeichenhoehen), die Ansicht nimmt den Rest.
    const float befehlB = modellFeldBreite(frei.x);
    const float sp = ImGui::GetStyle().ItemSpacing.x;
    // AP1: Dopesheet und Kurveneditor stehen als Spurbereich in der Zeitleiste (app_modelltab_zeit.cpp), nicht mehr hier
    ImVec2 ansichtenG{std::max(frei.x - befehlB - sp, 64.0F), std::max(frei.y, 64.0F)};
    const float hoehe = ansichtenG.y;
    // AP11 (R5): ueber den Ansichten die Reiter der geoeffneten Modelle - links vom rechten Feld, ueber UV-Editor, 2D-Bild, Ansichten
    // und Seitenleiste (Entwurf: die Zeile "kyle/model.glm x | jedi_hm/model.glm x | +" ueber der Ansicht). Platz nur, wenn gebraucht:
    // mit einem Modell und leerer Ablage steht der Model-Tab da wie bisher (Bilder und Selbsttests unveraendert).
    const bool reiterZeile = modellReiterZeileSichtbar();
    if (reiterZeile) {
        ImGui::BeginGroup();
        drawModellReiterZeile(ansichtenG.x);
        ansichtenG.y = std::max(hoehe - modellReiterZeileHoehe() - ImGui::GetStyle().ItemSpacing.y, 64.0F);
    }
    // AP4: wie Blender die Seitenleiste (N) rechts neben den Ansichten
    const float seiteB = modellSeitenleisteBreite(ansichtenG.x);
    if (seiteB > 0.0F) { ansichtenG.x = std::max(ansichtenG.x - seiteB - sp, 64.0F); }
    // Modell-Block 1b: im Bereich UV der UV-Editor links neben den Ansichten (wie Blenders Arbeitsbereich "UV Editing" und
    // der UV-Editor von WhiteoutFlakes); Platz nur, solange er offen ist
    if (const float uvB = modellUvEditorBreite(ansichtenG.x); uvB > 0.0F) {
        drawModellUvEditor(ImVec2{uvB, ansichtenG.y});
        ImGui::SameLine(0.0F, sp);
        ansichtenG.x = std::max(ansichtenG.x - uvB - sp - 5.0F, 64.0F);
    }
    // Modell-Block 1c: im Bereich Painting das 2D-Bild links (wie Blenders Arbeitsbereich "Texture Paint")
    if (const float malB = modellMalEditorBreite(ansichtenG.x); malB > 0.0F) {
        drawModellMalEditor(ImVec2{malB, ansichtenG.y});
        ImGui::SameLine(0.0F, sp);
        ansichtenG.x = std::max(ansichtenG.x - malB - sp - 5.0F, 64.0F);
    }
    ImGui::BeginChild("mtansichten", ansichtenG, ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    for (ModellAnsicht& a : t.ansichten) { a.sichtbar = false; }
    if (t.vierAnsichten) {
        const ImVec2 g{std::floor((ansichtenG.x - 2.0F) * 0.5F), std::floor((ansichtenG.y - 2.0F) * 0.5F)};
        for (int i = 0; i < 4; ++i) {
            if (i % 2 == 1) { ImGui::SameLine(0.0F, 2.0F); }
            eineAnsicht(modellNavVierPlatz(i), g, neu);   // MBNAV: die Anordnung von 3ds Max bzw. Blender (Quad View)
        }
    } else {
        eineAnsicht(t.aktiv, ansichtenG, neu);
    }
    ImGui::EndChild();
    if (seiteB > 0.0F) {
        ImGui::SameLine(0.0F, sp);
        ImGui::BeginChild("mtseitenleiste", ImVec2{seiteB, ansichtenG.y}, ImGuiChildFlags_Borders);
        drawModellSeitenleiste(ImGui::GetContentRegionAvail());
        ImGui::EndChild();
    }
    if (reiterZeile) { ImGui::EndGroup(); }   // AP11
    ImGui::SameLine(0.0F, 0.0F);
    modellFeldTrenner(sp, hoehe, frei.x);   // AP3: die Trennkante - ziehen aendert die Breite des Felds
    ImGui::SameLine(0.0F, 0.0F);
    // AP4: wie Blender oben der Outliner (der Baum von AP2), darunter der Eigenschaften-Editor; wie 3ds Max nur das Befehlsfeld
    const bool outliner = modellBlender();
    if (outliner) { ImGui::BeginGroup(); }
    const float feldH = outliner ? drawModellBlOutliner(befehlB, hoehe) : hoehe;
    ImGui::BeginChild("mtbefehlsfeld", ImVec2{befehlB, feldH}, ImGuiChildFlags_Borders);
    drawModellBefehlsfeld();
    ImGui::EndChild();
    modellBl().feld = ImRect{ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
    if (outliner) {
        ImGui::EndGroup();
    } else {
        modellBl().outliner = ImRect{};
    }
    drawModellAktionen();
    drawModellRigUebersicht();   // Stufe 3
    drawModellAnimEditor();      // Stufe 3b: Dopesheet / Kurveneditor
    drawModellModusMenue();
    drawModellUvPopups();   // Modell-Block 1b
    drawModellMeshPopups();   // Modell-Block 1d
    drawModellNavPopups();    // MBNAV: Menue der Ansichten (V), Kuchenmenue View (`)
    drawModellAutoSkinFenster();   // AP12
    drawModellGewichtTabelle();    // TEST1411 P: Weight Table (3ds Max Skin)
    drawModellGlaListe();          // TEST1411 C
    if (t.kontextOeffnen) {
        ImGui::OpenPopup("##mtkontext");
        t.kontextOeffnen = false;
    }
    drawModellKontextMenue();
    g_app->modelDirty = false;
}

// mb1a2: Ansichten wie Blenders Ziffernblock (view3d.view_axis, view_persportho, view_orbit): die Mitte und die Groesse
// bleiben, nur die Richtung wechselt - anders als 3ds Max P/T/F/L, die zugleich einpassen.
void modellAnsichtSetzen(AnsichtArt art) {
    ModellTab& t = mt();
    ModellAnsicht& a = t.ansichten[t.aktiv];
    const float tanH = std::tan(g_app->modelCam.fovY * kPi / 360.0F);
    if (a.art == AnsichtArt::Perspektive && art != AnsichtArt::Perspektive) {
        g_app->modelOrbit.pivot(g_app->modelCam, a.mitte);
        a.halbHoehe = std::max(g_app->modelOrbit.distance * tanH, 0.5F);
    } else if (a.art != AnsichtArt::Perspektive && art == AnsichtArt::Perspektive) {
        // in dieselbe Richtung schauen: Quake-Winkel (pitch, yaw) aus der Blickachse der Ansicht
        float r[3];
        float h[3];
        float v[3];
        ansichtAchsen(a.art, r, h, v);
        g_app->modelCam.angles[0] = -std::asin(std::clamp(v[2], -1.0F, 1.0F)) * 180.0F / kPi;
        g_app->modelCam.angles[1] = std::atan2(v[1], v[0]) * 180.0F / kPi;
        g_app->modelCam.angles[2] = 0.0F;
        g_app->modelOrbit.distance = std::max(a.halbHoehe / std::max(tanH, 1e-3F), 8.0F);
        for (int k = 0; k < 3; ++k) { g_app->modelCam.pos[k] = a.mitte[k] - v[k] * g_app->modelOrbit.distance; }
    }
    a.art = art;
    g_app->modelDirty = true;
}

// Ziffernblock 5 und der Knopf des Gizmos: Blender view3d.view_persportho - Perspektive <-> orthographisch, die Richtung
// bleibt (MBNAV; bis rc611 sprang die Perspektive auf die naechste Achsenansicht).
void modellPerspektiveUmschalten() { modellNavBlPerspOrtho(); }

// Ziffernblock 4/6/8/2: Blender view3d.view_orbit - 15 Grad (Preferences > Navigation > Rotation Amount), weich, auch
// ueber den Pol; nur eine Achsenansicht wird dabei zur Perspektive (Auto Perspective). `gier` > 0: Orbit Left (die
// Kamera geht nach links), < 0: Orbit Right; `nick` > 0: Orbit Up (die Kamera steigt), < 0: Orbit Down. MBNAV: bis rc611
// drehte Orbit Left die Kamera nach rechts.
void modellKreisenSchritt(float gier, float nick) { modellNavBlKreisen(gier > 0.0F ? 0 : (gier < 0.0F ? 1 : (nick > 0.0F ? 2 : 3))); }

// --- MBKOPF: Blickrichtung, weicher Wechsel, Startansicht --------------------------------------------------------

const char* modellAnsichtText(AnsichtArt a) { return tr(ansichtName(a)); }

ModellSchattierung& modellSch() {
    ModellTab& t = mt();
    return t.ansichten[std::clamp(t.aktiv, 0, 3)].sch;
}

// MBRASTER: der Hintergrund der Ansicht - einfarbig (mb1a2), die Silhouette (E8E8E8, zeichenArt) oder der Verlauf 34..56
// (modellHintergrundPixelShaderHlsl) als sein Mittel 45.
// TEST1411 M (shank 14.11.: "bei silhouette siehst du links oben die schrift nicht mehr"): wie 3ds Max auf hellem Grund dunkle Schrift.
// Nach der relativen Leuchtdichte L des Grunds (WCAG 2, sRGB) Weiss oder Schwarz, je nachdem, was den groesseren Kontrast gibt; die
// schlechteste Stelle liegt bei L = 0,179 mit 4,58:1 - auf jedem Grund also mindestens die 4,5:1 der WCAG (mit Grau 220/22 statt Weiss/
// Schwarz waeren es dort nur 3,6:1). Unter der Maus wie die Labels von 3ds Max gelblich, solange das Gelb (L 0,75) noch 4,5:1 hat
// (Grund L <= 0,128), sonst Weiss bzw. Schwarz - die Hervorhebung zeigt dann der helle Grund des Felds.
ImU32 modellUeberGrund(float alpha, bool hervor) {
    float g[3];
    modellHintergrundFarbe(g);
    const auto lin = [](float c) { return c <= 0.03928F ? c / 12.92F : std::pow((c + 0.055F) / 1.055F, 2.4F); };
    const float l = 0.2126F * lin(g[0]) + 0.7152F * lin(g[1]) + 0.0722F * lin(g[2]);
    const bool dunkleSchrift = (l + 0.05F) / 0.05F > 1.05F / (l + 0.05F);
    const float gelb = 0.2126F * lin(1.0F) + 0.7152F * lin(222.0F / 255.0F) + 0.0722F * lin(120.0F / 255.0F);
    ImU32 c = 0;
    if (dunkleSchrift) {
        c = IM_COL32(0, 0, 0, 255);
    } else if (hervor && (gelb + 0.05F) / (l + 0.05F) >= 4.5F) {
        c = IM_COL32(255, 222, 120, 255);
    } else {
        c = IM_COL32(255, 255, 255, 255);
    }
    const auto a = static_cast<ImU32>(std::clamp(255.0F * alpha, 0.0F, 255.0F));
    return (c & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

void modellHintergrundFarbe(float rgb[3]) {
    const int h = mt().silhouette ? 0xE8E8E8 : g_app->settings.modellHintergrund;
    if (h < 0) {
        rgb[0] = rgb[1] = rgb[2] = 45.0F / 255.0F;
        return;
    }
    rgb[0] = static_cast<float>((h >> 16) & 0xFF) / 255.0F;
    rgb[1] = static_cast<float>((h >> 8) & 0xFF) / 255.0F;
    rgb[2] = static_cast<float>(h & 0xFF) / 255.0F;
}

// MBRASTER (Abnahme MBKOPF): die Achsenkugeln des Navigations-Gizmos wie Blender view3d_gizmo_navigate_type.cc gizmo_axis_draw
// (Copyright Blender Authors, GPL-2.0-or-later) - von hinten nach vorn (`kugeln` nach der Tiefe sortiert): die vordere Kugel
// liegt oben. Die Farbe zur Hintergrundfarbe hin ausgeblendet ((Tiefe + 1) * 0,25 + 0,5), die Kugel 0,92 bis 1,08 gross; die
// Gegenkugel innen zu 25 % in der Achsfarbe, ab der Mitte deckend (Alpha min(Tiefe + 1, 1)) - bis MBRASTER war sie immer halb
// durchsichtig, und die Kugel Y schien durch die vordere -Y. Genau entlang einer Achse fehlt die hintere Kugel, die vordere hat
// einen hellen Rand und ihre Beschriftung. Beschriftung schwarz, unter der Maus weiss. Achsfarben wie Blenders Thema
// (TH_AXIS_X/Y/Z), Linie gizmo_size / 40, Ring gizmo_size / 60.
void modellGizmoKugelnZeichnen(ImDrawList* dl, const ModellGizmoKugel* kugeln, ImVec2 mitte, float kugelR, float groesse, int unter, int ausgerichtet) {
    static const float kAchse[3][3] = {{1.0F, 0x33 / 255.0F, 0x52 / 255.0F}, {0x8B / 255.0F, 0xDC / 255.0F, 0.0F}, {0x28 / 255.0F, 0x90 / 255.0F, 1.0F}};
    static const float kWeiss[3] = {1.0F, 1.0F, 1.0F};
    static const char* const kName[3] = {"X", "Y", "Z"};
    static const char* const kNameNeg[3] = {"-X", "-Y", "-Z"};
    float hg[3];
    modellHintergrundFarbe(hg);
    const auto mische = [](const float* a, const float* b, float f, float deck) {
        return ImGui::ColorConvertFloat4ToU32(ImVec4{a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f, deck});
    };
    const float linie = std::max(groesse / 40.0F, 1.0F);
    const float ring = std::max(groesse / 60.0F, 1.0F);
    for (int n = 0; n < 6; ++n) {
        const ModellGizmoKugel& x = kugeln[n];
        const int k = x.i / 2;
        const bool positiv = (x.i % 2) == 0;
        const bool hinten = x.tiefe <= 0.01F * (positiv ? -1.0F : 1.0F);   // AXIS_DEPTH_BIAS
        const bool vorneAus = ausgerichtet == k && !hinten;
        const bool hintenAus = ausgerichtet == k && hinten;
        const ImU32 blass = mische(hg, kAchse[k], (x.tiefe + 1.0F) * 0.25F + 0.5F, 1.0F);
        if (positiv || ausgerichtet >= 0) {
            // die Linie von der Mitte (halb zwischen Grund und Achse) zur Kugel (ausgeblendet)
            const ImVec2 halb{(mitte.x + x.ort.x) * 0.5F, (mitte.y + x.ort.y) * 0.5F};
            dl->AddLine(mitte, halb, mische(hg, kAchse[k], 0.75F, 1.0F), linie);
            dl->AddLine(halb, x.ort, blass, linie);
        }
        if (!hintenAus) {
            ImU32 innen = blass;
            ImU32 rand = blass;
            if (!positiv) {
                const float deck = std::min(x.tiefe + 1.0F, 1.0F);
                if (vorneAus) {
                    rand = mische(kWeiss, kAchse[k], 0.5F, deck);
                } else {
                    innen = mische(hg, kAchse[k], 0.25F, deck);
                }
            }
            const float rad = kugelR * ((x.tiefe + 1.0F) * 0.08F + 0.92F);
            dl->AddCircleFilled(x.ort, rad, innen, 24);
            dl->AddCircle(x.ort, rad, rand, 24, ring);
        }
        if ((positiv || unter == x.i || k == ausgerichtet) && !hintenAus) {
            const char* name = positiv ? kName[k] : kNameNeg[k];
            const ImVec2 g = ImGui::CalcTextSize(name);
            const ImU32 farbe = unter == x.i ? IM_COL32(255, 255, 255, 255) : IM_COL32(0, 0, 0, unter >= 0 ? 255 : 230);
            dl->AddText(ImVec2{std::round(x.ort.x - g.x * (positiv ? 0.5F : 0.55F)), std::round(x.ort.y - g.y * 0.5F)}, farbe, name);
        }
    }
}

// MBRASTER: der Boden (Raster und grauer Boden) unter dem tiefsten Punkt der gezeichneten Figur in der Pose, auf 1/8 abgerundet.
void modellBodenAufTiefstenPunkt() {
    float z = 1e9F;
    const auto& h = haut();
    for (std::size_t i = 0; i < h.size(); ++i) {
        if (!gezeichnet(i)) { continue; }
        for (const auto& p : h[i]) { z = std::min(z, p[2]); }
    }
    if (z > 1e8F) { return; }
    mt().an.bodenZ = std::floor(z * 8.0F) / 8.0F;
    g_app->modelDirty = true;
}

// Blender: Preferences > Viewport > Smooth Rotation, Vorgabe 200 ms (userdef_default.c: .smooth_viewtx = 200). Der
// ViewCube im Modus wie 3ds Max dreht in 0,28 s wie seine Vorlage (WhiteoutDex max_viewcube.h, State::duration).
float modellBlickDauer() { return modellBlender() ? 0.2F : 0.28F; }

namespace {

// Winkel aus Blick- und Rechtsachse: die Umkehrung von Camera::forward/right mit Rollwinkel 0. Senkrecht (Oben/Unten)
// legt die Rechtsachse den Gierwinkel fest (right = (sin y, -cos y, 0)).
void winkelAusAchsen(const float r[3], const float v[3], float w[3]) {
    w[0] = -std::asin(std::clamp(v[2], -1.0F, 1.0F)) * 180.0F / kPi;
    w[1] = std::fabs(v[2]) < 0.999F ? std::atan2(v[1], v[0]) * 180.0F / kPi : std::atan2(r[0], -r[1]) * 180.0F / kPi;
    w[2] = 0.0F;
}

float winkelDiff(float a, float b) {   // b - a auf dem kuerzesten Weg
    float d = std::fmod(b - a, 360.0F);
    if (d > 180.0F) { d -= 360.0F; }
    if (d < -180.0F) { d += 360.0F; }
    return d;
}

// Die Perspektive auf die Winkel `w` drehen, der Drehpunkt bleibt (wie Orbit::turn, aber absolut und ohne Kappen auf
// 89 Grad - Oben/Unten sind 90).
void kameraWinkel(const float w[3]) {
    float p[3];
    g_app->modelOrbit.pivot(g_app->modelCam, p);
    for (int k = 0; k < 3; ++k) { g_app->modelCam.angles[k] = w[k]; }
    float f[3];
    g_app->modelCam.forward(f);
    for (int k = 0; k < 3; ++k) { g_app->modelCam.pos[k] = p[k] - f[k] * g_app->modelOrbit.distance; }
}

// Die Perspektive ganz setzen: Winkel, Abstand und Drehpunkt.
void kameraFlug(const float w[3], float abstand, const float punkt[3]) {
    for (int k = 0; k < 3; ++k) { g_app->modelCam.angles[k] = w[k]; }
    g_app->modelOrbit.distance = abstand;
    float f[3];
    g_app->modelCam.forward(f);
    for (int k = 0; k < 3; ++k) { g_app->modelCam.pos[k] = punkt[k] - f[k] * abstand; }
}

void zielAnwenden(int n, AnsichtArt art, const float w[3]) {
    ModellTab& t = mt();
    ModellAnsicht& a = t.ansichten[n];
    if (art == AnsichtArt::Perspektive) {
        if (a.art != AnsichtArt::Perspektive) { modellAnsichtSetzenIn(n, AnsichtArt::Perspektive); }
        kameraWinkel(w);
    } else if (art == AnsichtArt::Orthographisch) {
        if (a.art == AnsichtArt::Perspektive) { modellAnsichtSetzenIn(n, AnsichtArt::Orthographisch); }
        for (int k = 0; k < 3; ++k) { t.orthoWinkel[k] = w[k]; }
        a.art = AnsichtArt::Orthographisch;
    } else {
        modellAnsichtSetzenIn(n, art);
    }
    g_app->modelDirty = true;
}

}  // namespace

void modellAnsichtWinkel(const ModellAnsicht& a, float winkel[3]) {
    if (a.art == AnsichtArt::Perspektive) {
        for (int k = 0; k < 3; ++k) { winkel[k] = g_app->modelCam.angles[k]; }
        return;
    }
    if (a.art == AnsichtArt::Orthographisch) {
        for (int k = 0; k < 3; ++k) { winkel[k] = mt().orthoWinkel[k]; }
        return;
    }
    float r[3];
    float h[3];
    float v[3];
    ansichtAchsen(a.art, r, h, v);
    winkelAusAchsen(r, v, winkel);
}

void modellBlickSetzen(int n, AnsichtArt art, const float winkel[3], bool weich) {
    ModellTab& t = mt();
    if (n < 0 || n > 3) { return; }
    ModellAnsicht& a = t.ansichten[n];
    float ziel[3] = {0.0F, 0.0F, 0.0F};
    if (art == AnsichtArt::Perspektive || art == AnsichtArt::Orthographisch) {
        for (int k = 0; k < 3; ++k) { ziel[k] = winkel[k]; }
    } else {
        ModellAnsicht probe;
        probe.art = art;
        modellAnsichtWinkel(probe, ziel);
    }
    if (!weich || modellBlickDauer() <= 0.0F) {
        a.animStart = -1.0;
        zielAnwenden(n, art, ziel);
        return;
    }
    modellAnsichtWinkel(a, a.animVon);
    for (int k = 0; k < 3; ++k) { a.animZu[k] = a.animVon[k] + winkelDiff(a.animVon[k], ziel[k]); }
    a.animArt = art;
    a.animDauer = modellBlickDauer();
    a.animFlug = false;
    a.animStart = ImGui::GetTime();
    // eine Achsenansicht dreht als freie Orthographische (Max: "Orthographic"), die Perspektive bleibt Perspektive
    if (a.art != AnsichtArt::Perspektive && a.art != AnsichtArt::Orthographisch) {
        for (int k = 0; k < 3; ++k) { t.orthoWinkel[k] = a.animVon[k]; }
        a.art = AnsichtArt::Orthographisch;
    }
    g_app->modelDirty = true;
}

// MBNAV (Blender ED_view3d_smooth_view_force_finish): ein laufender Wechsel endet sofort an seinem Ziel.
void modellAnsichtFertig(int n) {
    if (n < 0 || n > 3) { return; }
    ModellAnsicht& a = mt().ansichten[n];
    if (a.animStart < 0.0) { return; }
    a.animStart = 0.0;
    a.animDauer = 1e-6F;
    modellAnsichtAnimieren(n);
}

void modellAnsichtAnimieren(int n) {
    ModellTab& t = mt();
    ModellAnsicht& a = t.ansichten[n];
    if (a.animStart < 0.0) { return; }
    float s = static_cast<float>((ImGui::GetTime() - a.animStart) / static_cast<double>(std::max(a.animDauer, 1e-3F)));
    if (s >= 1.0F) {
        a.animStart = -1.0;
        if (a.animFlug) {   // genau die Home-Ansicht: Winkel, Abstand, Drehpunkt
            a.animFlug = false;
            kameraFlug(a.animEnde, a.animAbstand[1], a.animZiel[1]);
            g_app->modelDirty = true;
            return;
        }
        zielAnwenden(n, a.animArt, a.animZu);
        return;
    }
    s = std::clamp(s, 0.0F, 1.0F);
    s = 3.0F * s * s - 2.0F * s * s * s;   // Blender view3d_smoothview_apply: step = 3 s^2 - 2 s^3 (max_viewcube.h ebenso)
    float w[3];
    for (int k = 0; k < 3; ++k) { w[k] = a.animVon[k] + (a.animZu[k] - a.animVon[k]) * s; }
    if (a.animFlug) {
        // max_viewcube.h: der Abstand geometrisch (gleichmaessiges Zoomen fuer das Auge), der Drehpunkt geradlinig
        const float d = a.animAbstand[0] > 0.0F && a.animAbstand[1] > 0.0F ? a.animAbstand[0] * std::pow(a.animAbstand[1] / a.animAbstand[0], s)
                                                                         : a.animAbstand[0] + (a.animAbstand[1] - a.animAbstand[0]) * s;
        float p[3];
        for (int k = 0; k < 3; ++k) { p[k] = a.animZiel[0][k] + (a.animZiel[1][k] - a.animZiel[0][k]) * s; }
        kameraFlug(w, d, p);
    } else if (a.art == AnsichtArt::Perspektive) {
        kameraWinkel(w);
    } else {
        for (int k = 0; k < 3; ++k) { t.orthoWinkel[k] = w[k]; }
    }
    g_app->modelDirty = true;
}

// Home (3ds Max ViewCube "Home", Blender Pos1 "Frame All" bzw. Startansicht): die Figur von vorne - ihr Gesicht schaut
// in der .glm nach -Y (REST M9), die Kamera also entlang +Y (Gier 90) - und mittig: eingepasst auf die gezeichneten
// Flaechen in der Pose.
void modellStartansicht(int n) {
    ModellTab& t = mt();
    if (n < 0 || n > 3) { return; }
    ModellAnsicht& a = t.ansichten[n];
    a.animStart = -1.0;
    if (a.art != AnsichtArt::Perspektive) { modellAnsichtSetzenIn(n, AnsichtArt::Perspektive); }
    const float w[3] = {0.0F, 90.0F, 0.0F};
    kameraWinkel(w);
    modellAllesEinpassenIn(n);
}

namespace {

// KLEIN (rc612): ein gesetztes Home gehoert zur Figur (3ds Max sichert es mit der Szene) - es steht je Figur in den Einstellungen
// (Settings::modellHome) und ist nach einer anderen Figur und nach dem Neustart wieder da. Bis rc611 galt es nur bis zur naechsten
// Figur. Der Eintrag einer Figur: "<Neigung> <Gier> <Rollen> <Abstand> <Drehpunkt x y z>|<Pfad>".
std::vector<std::string>::iterator homeEintrag(const std::string& pfad) {
    std::vector<std::string>& liste = g_app->settings.modellHome;
    return std::find_if(liste.begin(), liste.end(), [&](const std::string& e) {
        const std::size_t strich = e.find('|');
        return strich != std::string::npos && e.compare(strich + 1, std::string::npos, pfad) == 0;
    });
}

void homeMerken() {
    const ModellTab& t = mt();
    const std::string& pfad = g_app->modelPath;
    if (pfad.empty()) { return; }   // ein neues Requisit ohne Datei: Home gilt, solange es offen ist
    std::vector<std::string>& liste = g_app->settings.modellHome;
    if (const auto alt = homeEintrag(pfad); alt != liste.end()) { liste.erase(alt); }
    char z[256];
    std::snprintf(z, sizeof z, "%.9g %.9g %.9g %.9g %.9g %.9g %.9g|", static_cast<double>(t.homeWinkel[0]), static_cast<double>(t.homeWinkel[1]),
                  static_cast<double>(t.homeWinkel[2]), static_cast<double>(t.homeAbstand), static_cast<double>(t.homeZiel[0]),
                  static_cast<double>(t.homeZiel[1]), static_cast<double>(t.homeZiel[2]));
    liste.insert(liste.begin(), z + pfad);
    if (liste.size() > Settings::kMaxModellHome) { liste.resize(Settings::kMaxModellHome); }
}

// Das gesetzte Home der geladenen Figur aus den Einstellungen (keins: Home ist die Startansicht).
void homeHolen() {
    ModellTab& t = mt();
    t.homeDa = false;
    const auto e = homeEintrag(g_app->modelPath);
    if (g_app->modelPath.empty() || e == g_app->settings.modellHome.end()) { return; }
    float w[7];
    if (std::sscanf(e->c_str(), "%f %f %f %f %f %f %f", &w[0], &w[1], &w[2], &w[3], &w[4], &w[5], &w[6]) != 7 || !(w[3] > 0.0F)) { return; }
    for (int k = 0; k < 3; ++k) {
        t.homeWinkel[k] = w[k];
        t.homeZiel[k] = w[4 + k];
    }
    t.homeAbstand = w[3];
    t.homeDa = true;
}

}  // namespace

// Home wie 3ds Max und die Vorlage (max_viewcube.h goHome): die Kamera fliegt hin - Winkel, Abstand und Drehpunkt
// zusammen in 0,5 s. Ohne gesetztes Home ist das Ziel die Startansicht (von vorne, eingepasst). Home ist eine Perspektive.
void modellHomeFlug(int n) {
    ModellTab& t = mt();
    if (n < 0 || n > 3) { return; }
    ModellAnsicht& a = t.ansichten[n];
    a.animStart = -1.0;
    if (a.art != AnsichtArt::Perspektive) { modellAnsichtSetzenIn(n, AnsichtArt::Perspektive); }
    const Camera vorher = g_app->modelCam;
    const float abstandVorher = g_app->modelOrbit.distance;
    g_app->modelOrbit.pivot(vorher, a.animZiel[0]);
    if (t.homeDa) {
        for (int k = 0; k < 3; ++k) {
            a.animEnde[k] = t.homeWinkel[k];
            a.animZiel[1][k] = t.homeZiel[k];
        }
        a.animAbstand[1] = t.homeAbstand;
    } else {
        modellStartansicht(n);   // das Ziel ausrechnen lassen, dann zurueck an den Anfang des Flugs
        for (int k = 0; k < 3; ++k) { a.animEnde[k] = g_app->modelCam.angles[k]; }
        a.animAbstand[1] = g_app->modelOrbit.distance;
        g_app->modelOrbit.pivot(g_app->modelCam, a.animZiel[1]);
        g_app->modelCam = vorher;
        g_app->modelOrbit.distance = abstandVorher;
    }
    for (int k = 0; k < 3; ++k) {
        a.animVon[k] = vorher.angles[k];
        a.animZu[k] = a.animVon[k] + winkelDiff(a.animVon[k], a.animEnde[k]);
    }
    a.animAbstand[0] = abstandVorher;
    a.animArt = AnsichtArt::Perspektive;
    a.animFlug = true;
    a.animDauer = 0.5F;   // max_viewcube.h goHome: st.duration = 0.5
    a.animStart = ImGui::GetTime();
    g_app->modelDirty = true;
}

// ViewCube Rechtsklick "Aktuelle Ansicht als Home setzen": Winkel, Abstand und Drehpunkt der Ansicht (eine Orthoansicht
// mit dem Abstand, in dem die Perspektive dasselbe zeigt).
void modellHomeSetzen(int n) {
    ModellTab& t = mt();
    if (n < 0 || n > 3) { return; }
    const ModellAnsicht& a = t.ansichten[n];
    modellAnsichtWinkel(a, t.homeWinkel);
    if (a.art == AnsichtArt::Perspektive) {
        t.homeAbstand = g_app->modelOrbit.distance;
        g_app->modelOrbit.pivot(g_app->modelCam, t.homeZiel);
    } else {
        t.homeAbstand = std::max(a.halbHoehe / std::max(std::tan(g_app->modelCam.fovY * kPi / 360.0F), 1e-3F), 8.0F);
        for (int k = 0; k < 3; ++k) { t.homeZiel[k] = a.mitte[k]; }
    }
    t.homeDa = true;
    homeMerken();   // KLEIN: bleibt fuer diese Figur, auch ueber den Neustart
}

// KLEIN (rc612): Home ist wieder die Startansicht (von vorne, eingepasst), der Eintrag der Figur in den Einstellungen ist weg.
// Im Rechtsklick des ViewCube und in "Alle Aktionen suchen" als "Home zuruecksetzen" (Entscheidung A12, 12.11.).
void modellHomeZuruecksetzen() {
    mt().homeDa = false;
    std::vector<std::string>& liste = g_app->settings.modellHome;
    if (const auto e = homeEintrag(g_app->modelPath); e != liste.end()) { liste.erase(e); }
}

void modellAnsichtSetzenIn(int n, AnsichtArt art) {
    ModellTab& t = mt();
    const int alt = t.aktiv;
    t.aktiv = std::clamp(n, 0, 3);
    t.ansichten[t.aktiv].animStart = -1.0;
    modellAnsichtSetzen(art);
    t.aktiv = alt;
}

void modellAnsichtEinpassenIn(int n) {
    if (n < 0 || n > 3) { return; }
    einpassen(mt().ansichten[n]);
}

// Die ganze Figur, nicht die Auswahl (3ds Max Zoom Grenzen ohne Auswahl, Blender Pos1 view3d.view_all): die Richtung bleibt.
void modellAllesEinpassenIn(int n) {
    ModellTab& t = mt();
    if (n < 0 || n > 3) { return; }
    const std::vector<int> auswahl = t.auswahl;
    const std::vector<modell::EckOrt> ecken = t.eckenWahl;
    t.auswahl.clear();
    t.eckenWahl.clear();
    einpassen(t.ansichten[n]);
    t.auswahl = auswahl;
    t.eckenWahl = ecken;
}

// Blender Umschalt+Ziffernblock 4/6 (view3d.view_roll, 15 Grad wie das Kreisen): eine Achsenansicht rollt als
// "User Orthographic", die Perspektive um ihre Blickachse.
// MBNAV: `grad` < 0 ist Roll Left - die Szene dreht im Bild gegen den Uhrzeigersinn (bis rc611 andersherum).
void modellRollenSchritt(float grad) { modellNavBlRollen(grad < 0.0F); }

// Blender Ziffernblock 9 (view3d.view_orbit angle=pi, ORBITRIGHT): auf die Gegenseite - eine Achsenansicht wird zu ihrer
// Gegenansicht (Oben <-> Unten ...), sonst 180 Grad um die senkrechte Achse.
void modellGegenseite() {
    ModellTab& t = mt();
    ModellAnsicht& a = t.ansichten[t.aktiv];
    static const AnsichtArt kGegen[8] = {AnsichtArt::Unten, AnsichtArt::Hinten, AnsichtArt::Rechts, AnsichtArt::Perspektive,
                                         AnsichtArt::Oben,  AnsichtArt::Vorne,  AnsichtArt::Links,  AnsichtArt::Orthographisch};
    if (a.art != AnsichtArt::Perspektive && a.art != AnsichtArt::Orthographisch) {
        modellAnsichtSetzen(kGegen[static_cast<int>(a.art)]);
        return;
    }
    float w[3];
    modellAnsichtWinkel(a, w);
    w[1] += 180.0F;
    modellBlickSetzen(t.aktiv, a.art, w, false);
}

// mb1a2: das Foto mit der Ueberlagerung (Knochen, Tags, Nummern, Lineal ...) wie in der Ansicht - die Linien und Texte
// gehen ueber dieselbe Zeichenliste wie auf dem Schirm, nur in Bildpunkten des Fotos.
bool modellFotoMitUeberlagerung(int breite, std::vector<unsigned char>& rgba, int& bw, int& bh) {
    ModellTab& t = mt();
    if (g_app->model.empty()) { return false; }
    modellAnzeigeAktualisieren();   // AP5: das Foto zeigt den Stand der Schalter (Knochengewicht-Schwelle), nicht das letzte Bild
    const bool overlays = !modellPr().overlaysAus[std::clamp(t.aktiv, 0, 3)];
    ModellAnsicht a = t.ansichten[t.aktiv];
    const float seiten = a.groesse[0] > 0.0F && a.groesse[1] > 0.0F ? a.groesse[1] / a.groesse[0] : 9.0F / 16.0F;
    const int w = std::max(breite, static_cast<int>(a.groesse[0]));
    const int h = std::max(static_cast<int>(static_cast<float>(w) * seiten), 32);
    baueSicht(a, w, h, a.viewProj);
    a.lo[0] = 0.0F;
    a.lo[1] = 0.0F;
    a.groesse[0] = static_cast<float>(w);
    a.groesse[1] = static_cast<float>(h);
    gpu::modellZielWaehlen(4);
    std::string fehler;
    const bool gw = gewichtsAnsicht();
    if (!gpu::bereiteModellZiel(w, h) ||
        gpu::zeichneModellAnsicht(gw ? gewichtsModell() : modellStapelZeichnung(), gw ? &g_gewTex : texturen(a.sch), g_knochen, a.viewProj, true, &fehler,
                                  [&] {
                                      gpu::ModellAnsichtArt art = zeichenArt(a, w, h);
                                      if (!overlays) { art.raster.clear(); }   // AP5 P10
                                      return art;
                                  }(),
                                  zusaetze(a.sch)) <= 0) {
        return false;
    }
    ImDrawList liste(ImGui::GetDrawListSharedData());
    liste._ResetForNewFrame();
    liste.PushTexture(ImGui::GetIO().Fonts->TexRef);
    liste.PushClipRect(ImVec2{0.0F, 0.0F}, ImVec2{static_cast<float>(w), static_cast<float>(h)});
    if (overlays) {
        ueberlagerung(a, &liste);
        modellPrUeberlagerung(-1, a, &liste);   // AP5: rote Striche, Knochenbezuege
    }
    (void)gpu::zeichneUeberlagerung(&liste);
    return gpu::leseModellZiel(rgba, bw, bh);
}

// --- Foto --------------------------------------------------------------------------------------

// B24 (PRUEF6): ueber bhed::sicherSchreiben wie die anderen Schreiber des Model-Tabs (erst daneben, dann umbenennen) - bis hier fopen
// direkt in die Zieldatei und fclose ungeprueft: ein Fehler beim Schreiben oder Schliessen (volles Laufwerk) liess eine halbe .bmp an der
// Stelle der alten. Die Bytes sind dieselben.
bool modellBmp(const std::string& pfad, int w, int h, const std::vector<unsigned char>& rgba) {
    const auto bild = static_cast<std::uint32_t>(w) * static_cast<std::uint32_t>(h) * 4U;
    std::string daten(54U + static_cast<std::size_t>(bild), '\0');
    auto* kopf = reinterpret_cast<unsigned char*>(daten.data());
    kopf[0] = 'B';
    kopf[1] = 'M';
    const auto u32 = [&](int at, std::uint32_t v) {
        for (int k = 0; k < 4; ++k) { kopf[at + k] = static_cast<unsigned char>(v >> (8 * k)); }
    };
    u32(2, 54U + bild);
    u32(10, 54U);
    u32(14, 40U);
    u32(18, static_cast<std::uint32_t>(w));
    u32(22, static_cast<std::uint32_t>(-h));   // von oben
    kopf[26] = 1;
    kopf[28] = 32;
    u32(34, bild);
    for (int y = 0; y < h; ++y) {
        const unsigned char* q = rgba.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(w) * 4U;
        unsigned char* zeile = kopf + 54U + static_cast<std::size_t>(y) * static_cast<std::size_t>(w) * 4U;
        for (int x = 0; x < w; ++x) {   // RGBA -> BGRA
            zeile[static_cast<std::size_t>(x) * 4U + 0U] = q[x * 4 + 2];
            zeile[static_cast<std::size_t>(x) * 4U + 1U] = q[x * 4 + 1];
            zeile[static_cast<std::size_t>(x) * 4U + 2U] = q[x * 4 + 0];
            zeile[static_cast<std::size_t>(x) * 4U + 3U] = 255;
        }
    }
    std::string fehler;
    if (!sicherSchreiben(pfad, daten, &fehler)) {
        diag::detail("Model-Tab: Foto - " + fehler);
        return false;
    }
    return true;
}

bool modellFotoSpeichern(const std::string& pfad, int breite) {
    ModellTab& t = mt();
    std::vector<unsigned char> rgba;
    int bw = 0;
    int bh = 0;
    // mb1a2: mit der Ueberlagerung der Ansicht (bis 1a-1 nur das gezeichnete Modell)
    const bool foto = modellFotoMitUeberlagerung(breite, rgba, bw, bh);
    const bool ok = foto && modellBmp(pfad, bw, bh, rgba);
    if (ok) {
        char z[400];
        std::snprintf(z, sizeof z, tr(Str::MbFotoGespeichert), pfad.c_str(), bw, bh);
        t.meldung = z;
        diag::detail(std::string("Model-Tab: ") + z);
    } else if (foto) {   // B24 (PRUEF6): das Schreiben scheiterte - die alte Datei bleibt, die Meldung sagt es
        char z[600];
        std::snprintf(z, sizeof z, tr(Str::MbSpFehler), pfad.c_str());
        t.meldung = z;
    }
    return ok;
}

bool modellFotoPixel(int breite, int hoehe, std::vector<unsigned char>& rgba, bool ueberDokument) {
    if (g_app->model.empty()) { return false; }
    float vp[16];
    gpu::baueViewProj(g_app->modelCam, breite, hoehe, 1.0F, 8192.0F, vp);
    gpu::modellZielWaehlen(5);
    if (!gpu::bereiteModellZiel(breite, hoehe)) { return false; }
    std::string fehler;
    int n = 0;
    if (ueberDokument) {
        modellAnzeigeAktualisieren();
        posieren();
        n = gpu::zeichneModellAnsicht(modellStapelZeichnung(), texturen(ModellSchattierung{}), g_knochen, vp, true, &fehler, gpu::ModellAnsichtArt{}, {});
    } else {
        // Der Weg bis rc610 (drawModelView): das gelesene Modell, das Bild der
        // Animation ohne Mischen, Kappen nach der Leiste.
        std::vector<BoneMatrix> welt;
        std::vector<BoneMatrix> knochen;
        if (!g_app->anim.bones.empty() && g_app->anim.numFrames > 0) {
            g_app->anim.worldMatrices(std::clamp(g_app->animFrame, 0, g_app->anim.numFrames - 1), welt);
            gpu::baueKnochenmatrizen(welt, g_app->anim.bones, knochen);
        }
        n = gpu::zeichneModellAnsicht(g_app->model, texturen(ModellSchattierung{}), knochen, vp, g_app->showCaps, &fehler);
    }
    int w = 0;
    int h = 0;
    return n >= 0 && gpu::leseModellZiel(rgba, w, h) && w == breite && h == hoehe;
}

// --- Fuer den Selbsttest --------------------------------------------------------------------

void modellAnsichtAchsenVon(AnsichtArt a, float rechts[3], float hoch[3], float blick[3]) { ansichtAchsen(a, rechts, hoch, blick); }

bool modellAnsichtPixel(int ansicht, std::vector<unsigned char>& rgba, int& breite, int& hoehe) {
    if (ansicht < 0 || ansicht >= 4) { return false; }
    gpu::modellZielWaehlen(ansicht);
    return gpu::leseModellZiel(rgba, breite, hoehe);
}

bool modellFlaecheAufSchirm(int flaeche, ImVec2& out) {
    const ModellTab& t = mt();
    const auto& h = haut();
    if (flaeche < 0 || static_cast<std::size_t>(flaeche) >= h.size() || h[static_cast<std::size_t>(flaeche)].empty()) { return false; }
    float m[3] = {0.0F, 0.0F, 0.0F};
    for (const auto& p : h[static_cast<std::size_t>(flaeche)]) {
        for (int k = 0; k < 3; ++k) { m[k] += p[static_cast<std::size_t>(k)]; }
    }
    for (float& k : m) { k /= static_cast<float>(h[static_cast<std::size_t>(flaeche)].size()); }
    return aufSchirm(t.ansichten[t.aktiv], m, out);
}

bool modellPunktAufSchirm(int ansicht, const GlmModel& m, ImVec2& out) {
    if (ansicht < 0 || ansicht >= 4) { return false; }
    const float p[3] = {(m.mins[0] + m.maxs[0]) * 0.5F, (m.mins[1] + m.maxs[1]) * 0.5F, (m.mins[2] + m.maxs[2]) * 0.5F};
    return aufSchirm(mt().ansichten[ansicht], p, out);
}

bool modellAuswahlMitte(float mitte[3]) { return auswahlMitte(mitte); }

bool modellGizmoGriffOrt(int griff, ImVec2& out) {
    const ModellTab& t = mt();
    float m[3];
    if (griff < 1 || griff > 3 || !auswahlMitte(m)) { return false; }
    const ModellAnsicht& a = t.ansichten[t.aktiv];
    const float L = laengeFuerPx(a, m, 70.0F * t.gizmoGroesse);
    float e[3] = {m[0], m[1], m[2]};
    e[griff - 1] += L * 0.8F;
    return aufSchirm(a, e, out);
}

// Stufe 3, Selbsttest: ein Punkt auf dem Ring der Achse (Drehen, E) unter dem Winkel `grad`.
bool modellGizmoRingOrt(int achse, float grad, ImVec2& out) {
    const ModellTab& t = mt();
    float m[3];
    if (achse < 0 || achse > 2 || !auswahlMitte(m)) { return false; }
    const ModellAnsicht& a = t.ansichten[t.aktiv];
    float p[3];
    ringPunkt(m, achse, laengeFuerPx(a, m, 70.0F * t.gizmoGroesse) * 0.8F, grad * kPi / 180.0F, p);
    return aufSchirm(a, p, out);
}

bool modellAnbauWelt(int anbau, float welt[16]) {
    const ModellTab& t = mt();
    if (anbau < 0 || static_cast<std::size_t>(anbau) >= t.anbauten.size()) { return false; }
    return anbauWelt(t.anbauten[static_cast<std::size_t>(anbau)], welt);
}


// AP11 (Modelle in Tabs): "fuer welches Modell sind die Ansichten eingepasst" gehoert dem Modell - sonst passte der Wechsel zurueck
// die Ansichten neu ein (und verloere Kamera, Ansichtsart und Home des Reiters). Pose, Haut, Gewichtsbild und die Bilder der vier
// Ansichten gehoeren dem alten Modell: verworfen, modellAnsichtNachWechsel rechnet die Pose des neuen.
void modellAnsichtTauschen(ModellFachZeiger& f) {
    struct Fach : ModellFach {
        std::string eingepasst;
    };
    if (!f) { f = std::make_unique<Fach>(); }
    std::swap(g_eingepasst, static_cast<Fach&>(*f).eingepasst);
    g_knochen.clear();
    g_bindepose = true;
    ++g_poseStand;
    g_posiertBeiStand = -1;
    g_haut.clear();
    g_hautPose = -1;
    g_hautAnzeige = -1;
    g_strichSchritt = 0;
    g_ziehSchritt = 0;
    g_gewModell = GlmModel{};
    g_gewTex = ModelTextures{};
    g_gewSchluessel.clear();
    for (std::string& s : g_sichtStand) { s.clear(); }
}

void modellAnsichtNachWechsel() {
    modellAnzeigeAktualisieren();
    posieren();
    g_posiertBeiStand = mt().dok.stand();
    for (std::string& s : g_sichtStand) { s.clear(); }
    g_app->modelDirty = true;
}

}  // namespace bhed::gui
