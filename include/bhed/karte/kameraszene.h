// kameraszene.h - Karten-Editor: was die 3D-Kamera zeichnet.
//
// Portiert aus NetRadiant-Custom 20260114: radiant/renderer.h
// (RenderHighlighted: eFace/ePrimitive fuer Ausgewaehltes und seine Kinder),
// radiant/camwindow.cpp (CamRenderer::addRenderable: $CAM_OVERLAY,
// $CAM_WIRE, $CAM_HIGHLIGHT; Cam_Draw; CamDrawWorkzone::render),
// radiant/brush.h (Winding_Draw: GL_POLYGON mit der Flaechennormale,
// FaceInstance::render: ePrimitiveWire), radiant/patch.h
// (RenderablePatchSolid: GL_QUAD_STRIP), libs/entitylib.h
// (aabb_draw_flatshade, arrow_draw), plugins/entity/generic.cpp,
// plugins/entity/group.cpp (Name und Pfeil in der Mitte der Kinder),
// plugins/entity/light.cpp (light_draw, sphere_construct_fill,
// light_draw_radius_fill, LightRadii), plugins/entity/colour.h
// (read_colour_normalized, m_colour_add = Farbe / 8),
// plugins/entity/namedentity.h (Namen) und radiant/renderstate.cpp (die
// Zustaende "(r g b)" und "{r g b}").
//
// Hier steht nur, welche Dreiecke und Linien in welchem Zustand liegen - das
// Zeichnen macht die Oberflaeche (Direct3D 11).
//
//   Copyright (C) 1999-2006 Id Software, Inc. and contributors.
//   For a list of contributors, see the accompanying CONTRIBUTORS file.
//   This file is part of GtkRadiant.
//
//   GtkRadiant is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free
//   Software Foundation; either version 2 of the License, or (at your option)
//   any later version. GtkRadiant is distributed in the hope that it will be
//   useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
//   Public License for more details (LICENSE).
#ifndef BHED_KARTE_KAMERASZENE_H
#define BHED_KARTE_KAMERASZENE_H

#include "bhed/karte/kamera.h"
#include "bhed/karte/xyansicht.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace bhed::karte {

class NebelTeiler;
class Flaeche;

class Karte;
class Entitaet;
class Primitiv;

// Ein Eckpunkt eines Dreiecks (Position, Normale, Texturkoordinate, Farbe).
struct KameraPunkt {
    Vektor3f pos{0, 0, 0};
    Vektor3f normale{0, 0, 1};
    Vektor2f st{0, 0};
    Farbe farbe = 0xFFFFFFFFU;
};

// Eine Linie. polygon = true: die Kante eines Polygons, das im Linienmodus
// (glPolygonMode GL_LINE) gezeichnet wird - c ist ein weiterer Punkt
// derselben Flaeche (Umlaufsinn fuer das Wegschneiden der Rueckseiten und
// Neigung fuer glPolygonOffset). polygon = false: GL_LINES - c ist die
// Normale, die beim Zeichnen gerade gilt (fuer das Licht).
struct KameraKante {
    Vektor3f a{0, 0, 0};
    Vektor3f b{0, 0, 0};
    Vektor3f c{0, 0, 1};
    Farbe fa = 0xFFFFFFFFU;
    Farbe fb = 0xFFFFFFFFU;
    bool polygon = true;
};

// Ein Zustand mit seinen Objekten: ein Shader (Pinselflaechen und Patches),
// "(r g b)" (Fuellung: Entitaetskaesten, Lichter, Pfeile) oder "{r g b}"
// (Additiv: Lichtradien).
enum class StapelArt { Shader, Fuellung, Additiv };
struct KameraStapel {
    StapelArt art = StapelArt::Shader;
    std::string shader;               // Art Shader
    Farbe farbe = 0xFFFFFFFFU;        // Fuellung/Additiv: m_colour
    std::vector<KameraPunkt> dreiecke;          // je drei
    std::vector<KameraKante> kanten;            // Umrisse (nur mit Optionen::kanten), nicht ausgewaehlt
    std::vector<KameraKante> kantenGewaehlt;    // Umrisse ausgewaehlter Objekte (nur mit Optionen::kanten)
    std::vector<KameraKante> linien;            // GL_LINES (Pfeile)
    // Fuer ShowStats (renderstate.cpp count_prim / count_transform): Objekte
    // (Renderables) und Wechsel der Objekt-Matrix in der Reihenfolge des Zustands.
    std::size_t objekte = 0;
    std::size_t transforms = 0;
    const void* letzteMatrix = nullptr;   // beim Bauen: die Matrix des letzten Objekts
    // NEBEL2 Punkt E: alle Ecken in diesem Nebel (NebelPinsel::index), s und t je Ecke - eine Dreiecksflaeche (misc_model), die
    // q3map2 nicht teilt ("fixme: split triangle surfaces"), und das Stueck eines Patches im Nebel; -1: der Nebel am Ort der Ecke
    int nebelZwang = -1;
    // ECHTGLOW: Flaechen einer Entity, die das Spiel zur Laufzeit zeichnet (Brush-Entities, misc_model_static ...), in einem eigenen
    // Stapel - nur fuer Shader, die auf der Welt anders zeichnen (KameraSzenenOptionen::weltEigen); sonst false
    bool laufzeit = false;
};
// NEBEL2 Punkt E: ein Patch (oder das Stueck eines Patches), der einen Nebel beruehrt - die Echtzeit-Ansicht zeichnet ihn wie das Spiel
// mit dem Gitter aus R_SubdividePatchToGrid und dem LOD je Bild (RB_SurfaceGrid); kontrolle: breite x hoehe, zeilenweise
struct KameraSpielPatch {
    std::string shader;
    int breite = 0;
    int hoehe = 0;
    std::vector<KameraPunkt> kontrolle;
    int nebel = -1;   // wie KameraStapel::nebelZwang
    // die Vorderseite, wie der Editor den ganzen Patch zeichnet: Summe seiner Normalen und der Umlauf seiner Dreiecke zu ihnen
    // (1 gleichsinnig, -1 gegensinnig, 0 unbekannt) - Spiel-Gitter und Editor sollen dieselbe Seite zeigen und beleuchten
    Vektor3f editorNormale{0, 0, 0};
    int editorUmlauf = 0;
};

// Ein Name (RenderableNamedEntity): Ankerpunkt in der Welt, Text, Farbe.
struct KameraName {
    Vektor3f pos{0, 0, 0};
    std::string text;
    Farbe farbe = 0;
    int art = 0;   // eNameNormal 0, eNameSelected 1, eNameChildSelected 2
};

// Teil der Szene (Punkt 12, grosse Karten): die Geometrie (Pinsel und Patches
// in ihren Shader-Stapeln) haengt nicht an der Auswahl und wird nur bei einer
// Aenderung der Karte neu gebaut; der Rest (Punktentitaeten, Gruppen, Namen,
// Lichtradien und alles Ausgewaehlte) bei jedem Wechsel der Auswahl.
enum class KameraTeil { Alles, Geometrie, Rest };

// TEMPO Teil 3 (21.11.): der Plan eines Neubaus der Geometrie (KameraTeil::Geometrie ohne Kanten). Je besuchtem Primitiv (Pinsel, Patch)
// und je besuchter Entity (danach, fuer ihr Modell: misc_model, model2) sein Aenderungsstand und seine Beitraege - je Flaeche bzw.
// Modellflaeche der Stapel, die erste Ecke darin und die Zahl der Ecken - in der Folge des Baus. kameraSzeneTeil rechnet damit nur die
// Geaenderten neu: hat die Karte dieselben Primitive in derselben Folge und fuellt jedes Geaenderte dieselben Stapel mit denselben Zahlen,
// sind alle uebrigen Ecken, die Stapel und ihre Folge dieselben wie bei einem vollen Neubau (stapel() legt Stapel in der Folge des
// ersten Gebrauchs an; die Folge der Aufrufe ist dieselbe).
struct KameraPlanBeitrag {
    std::uint32_t stapel = 0;
    std::size_t erstes = 0;   // Ecke in KameraStapel::dreiecke
    std::size_t anzahl = 0;
};
struct KameraPlanEintrag {
    const void* entitaet = nullptr;
    const void* primitiv = nullptr;   // nullptr: die Entity selbst (danach ihre Modellflaechen)
    std::uint64_t stand = 0;          // Aenderungsstand (Pinsel samt Flaechen und deren Filter; Patch; Entity) und Klasse der Entity
    std::uint32_t von = 0;            // Beitraege [von, bis)
    std::uint32_t bis = 0;
    bool nebelPinsel = false;         // ein Nebelpinsel: seine verdeckten Seiten haengen an anderen Pinseln - immer neu
    bool teilbar = false;             // allein neu rechenbar (Pinsel; Patch ausserhalb der Nebel)
};
struct KameraPlan {
    bool gueltig = false;
    std::vector<KameraPlanEintrag> eintraege;
    std::vector<KameraPlanBeitrag> beitraege;
    std::map<std::string, std::size_t> stapelIndex;   // Shader-Stapel: Schluessel wie stapel() (Shader klein, mit Zusatz fuer laufzeit)
};
// Die neu gerechneten Ecken eines Beitrags (kameraSzeneTeil): sie ersetzen KameraStapel::dreiecke[erstes ..] des Stapels
struct KameraTeilErsatz {
    std::uint32_t stapel = 0;
    std::size_t erstes = 0;
    std::vector<KameraPunkt> punkte;
};

struct KameraSzenenOptionen {
    KameraTeil teil = KameraTeil::Alles;
    bool kanten = false;        // Polygon-Umrisse bauen (Wireframe, Textured+Wire)
    bool winkel = true;         // g_showAngles
    bool namen = true;          // g_showNames
    bool lichtRadien = true;    // g_lightRadii
    bool zielnamen = false;     // g_showTargetNames (KeyIsName::m_nameKey "targetname" statt "classname")
    // NEBEL613: die Nebelpinsel (FogDrawSurfaces). Pinselflaechen werden an ihren Seiten geteilt wie in q3map2
    // (ChopFaceSurfaceByBrush, NebelTeiler in spielkollision.h), damit die Echtzeit-Ansicht s und t je Ecke rechnen kann wie
    // RB_CalcFogTexCoords; der Umriss bleibt die ganze Flaeche. nullptr: nicht teilen (dieselben Dreiecke wie ohne Nebel).
    NebelTeiler* nebel = nullptr;
    std::function<bool(const std::string&)> keinNebel;   // q3map_noFog des Shaders (FogDrawSurfaces: "no fog?")
    // NEBEL613: Seiten eines Nebelpinsels ohne sichtbaren Teil - q3map2 legt sie nicht an (auch nicht ihre Rueckseite im Nebel):
    // nur ihr Umriss, keine Dreiecke
    std::function<bool(const Flaeche&)> nebelSeiteVerdeckt;
    // TESTER1811: nur die Entities, fuer die das true liefert (leer: alle). Die Echtzeit-Ansicht baut die Pinsel der Entities, die
    // sich im Spiel von selbst bewegen (bhed/karte/bewegung.h), je Entity in eine eigene Szene und laesst sie in der Geometrie weg.
    std::function<bool(const Entitaet&)> entitaetWahl;
    // ECHTGLOW: true fuer einen Shader, der auf der Welt anders zeichnet als an einer Entity (rgbGen lightingDiffuse ...: das Spiel
    // zeichnet die Welt mit tr.worldEntity, dessen Licht null ist). Seine Flaechen an Entities, die das Spiel zur Laufzeit zeichnet,
    // kommen in einen eigenen Stapel (KameraStapel::laufzeit). Zur Welt zaehlen worldspawn, func_group (q3map2 legt ihre Pinsel in
    // die Welt) und misc_model (q3map2 backt es ein). Leer: alles wie bisher.
    std::function<bool(const std::string&)> weltEigen;
    // ECHTGLOW (Selbsttest): die Flaechen der Modelle wie bis ECHTGLOW - je Dreieck jede Ecke neu in die Welt (Gegenprobe und
    // Zeitvergleich; dieselben Ecken wie der schnellere Weg)
    bool modellJeDreieck = false;
    // TEMPO Teil 3: nicht leer - ein Neubau der Geometrie (ohne Kanten) zeichnet hier seinen Plan auf (kameraSzeneTeil)
    KameraPlan* plan = nullptr;
    // TEMPO Teil 3: true fuer einen Nebelpinsel (mit nebelSeiteVerdeckt: seine Seiten haengen an anderen Pinseln)
    std::function<bool(const Pinsel&)> nebelPinsel;
    // TEMPO3: nicht leer - liefert den Aenderungsstand eines Primitivs fuer den Plan (derselbe Wert wie kameraPrimitivStand, aus einem
    // gemeinsamen Lauf ueber alle Flaechen, den auch die Schattengeometrie, die Lichter, die Halme und der Nebel nutzen)
    std::function<std::uint64_t(const Primitiv&, const Entitaet&)> primitivStand;
};

struct KameraSzene {
    std::deque<KameraStapel> stapel;   // deque: Verweise bleiben beim Anhaengen gueltig
    // Ausgewaehltes (eFace): $CAM_HIGHLIGHT
    std::vector<KameraPunkt> wahlDreiecke;
    // Ausgewaehltes (ePrimitive): $CAM_OVERLAY - Polygon-Umrisse und Linien
    std::vector<KameraKante> wahlKanten;
    // GL_LINES ausgewaehlter Entities im Zustand $CAM_HIGHLIGHT (Pfeile)
    std::vector<KameraKante> wahlTintLinien;
    std::vector<KameraName> namen;
    std::vector<EtagenKandidat> etagen;   // FloorHeightWalker
    std::size_t dreieckAnzahl = 0;
    // ShowStats: Objekte und Matrix-Wechsel in $CAM_HIGHLIGHT und $CAM_OVERLAY
    std::size_t tintObjekte = 0;
    std::size_t tintTransforms = 0;
    std::size_t overlayObjekte = 0;
    std::size_t overlayTransforms = 0;
    std::size_t wahlPrimitive = 0;   // ausgewaehlte Pinselflaechen und Patches (nicht in $CAM_WIRE)
    std::size_t model2Anzahl = 0;    // p_render: gezeichnete model2 an Brush-Entities
    std::vector<KameraSpielPatch> spielPatches;   // NEBEL2 Punkt E: ihre Dreiecke stehen in keinem Stapel (Umriss und Auswahl schon)
};

[[nodiscard]] KameraSzene kameraSzeneBauen(const Karte& karte, const KameraSzenenOptionen& o);
// TEMPO Teil 3: nur die seit dem Plan geaenderten Primitive neu rechnen (siehe KameraPlan) - true: `ersatz` traegt ihre neuen Ecken, alles
// andere bleibt wie im letzten Neubau, der Plan hat die neuen Staende; `neu` zaehlt die neu gerechneten. false: ein voller Neubau ist noetig
// (andere Primitive oder Folge, andere Zahlen, Patch im Nebel, Modell einer Entity geaendert) - der Plan gilt dann nicht mehr.
// TEMPO3: der Aenderungsstand eines Primitivs fuer den Plan - Pinsel samt Flaechen und ihrem Filter, Patch; die Klasse der Entity
[[nodiscard]] std::uint64_t kameraPrimitivStand(const Primitiv& p, const Entitaet& ent);
[[nodiscard]] bool kameraSzeneTeil(const Karte& karte, const KameraSzenenOptionen& o, KameraPlan& plan, std::vector<KameraTeilErsatz>& ersatz,
                                   std::size_t& neu);

// --- Einzelteile (auch fuer den Test) -----------------------------------------

// Ein konvexes Polygon (GL_POLYGON): Faecher-Dreiecke mit der Normale; mit
// kanten den geschlossenen Umriss.
void polygonFuellung(const std::vector<KameraPunkt>& ecken, std::vector<KameraPunkt>& dreiecke,
                     std::vector<KameraKante>* kanten);
// aabb_draw_flatshade: 6 Vierecke mit aabb_normals.
void kastenFuellung(const Kasten& k, Farbe farbe, std::vector<KameraPunkt>& dreiecke, std::vector<KameraKante>* kanten);
// light_draw: das Oktaeder (mit der Normalenfolge des beleuchteten Zweigs).
void lichtOktaederFuellung(const Kasten& k, Farbe farbe, std::vector<KameraPunkt>& dreiecke,
                           std::vector<KameraKante>* kanten);
// sphere_draw_fill: der Dreiecksstreifen (SPHERE_FILL_POINTS = 553).
void kugelFuellung(const Vektor3f& mitte, float radius, Farbe farbe, std::vector<KameraPunkt>& dreiecke,
                   std::vector<KameraKante>* kanten);
[[nodiscard]] const std::vector<Vektor3f>& kugelPunkte();   // sphere_construct_fill
// arrow_draw als GL_LINES (normale: die beim Zeichnen geltende Normale).
void pfeilLinien(const Vektor3f& ursprung, const Vektor3f& winkel, Farbe farbe, const Vektor3f& normale,
                 std::vector<KameraKante>& aus);

// LightRadii (light.cpp:714-828): die drei Radien und welche zwei gezeichnet
// werden (m_radii_transformed + !isLinear()).
struct LichtRadien {
    std::array<float, 3> r{0, 0, 0};
    bool linear = false;
    [[nodiscard]] std::array<float, 2> gezeichnet() const { return linear ? std::array<float, 2>{r[0], r[1]} : std::array<float, 2>{r[1], r[2]}; }
};
[[nodiscard]] LichtRadien lichtRadien(const std::string& lightUnterstrich, const std::string& light, const std::string& scale,
                                      const std::string& fade, const std::string& spawnflags);
// sphere_draw_wire: drei Kreise mit je 24 Seiten (2D, ausgewaehltes Licht).
void kugelDraht(const Vektor3f& mitte, float radius, Farbe farbe, std::vector<Linie>& aus);

// read_colour_normalized fuer "_color" (Vorgabe 1 1 1).
[[nodiscard]] Vektor3f lichtFarbeNormiert(const std::string& wert);

// CamDrawWorkzone::render (camwindow.cpp:811-918): je Achse gestrichelte
// Linien auf den Kanten der Auswahl, rot und weiss im Wechsel, 1024 ueber die
// Auswahl hinaus ausgeblendet. rot mit glPolygonOffset(-2, 2), weiss mit
// (1, -1).
void workzone3d(const Kasten& grenzen, float raster, std::vector<KameraKante>& rot, std::vector<KameraKante>& weiss);

}  // namespace bhed::karte

#endif
