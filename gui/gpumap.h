// gpumap.h - die Karte ueber die Grafikkarte zeichnen
//
// Der Zustand
// -----------
// Von den fuenf Teilen des GPU-Wegs sind vier geprueft (gpustate, gpushader,
// gpudraw, gpuconst). Der fuenfte - gui/gpumap_win32.cpp - fasst Direct3D an
// und ist beim Schreiben weder uebersetzt noch ausgefuehrt worden.
//
// Deshalb: `verfuegbar()` sagt, ob ueberhaupt ein Geraet dasteht, und der
// Aufrufer entscheidet. Ein GPU-Weg, der sich selbst einschaltet, waere
// nicht abnehmbar - man saehe ein Bild und wuesste nicht, ob es richtig ist.
#ifndef BHED_GUI_GPUMAP_H
#define BHED_GUI_GPUMAP_H

#include <cstdint>
#include <string>
#include <cstring>
#include <vector>

struct ImDrawList;   // mb1a2: zeichneUeberlagerung

#include "bhed/areaportal.h"
#include "bhed/bspgeo.h"
#include "bhed/himmelbox.h"
#include "bhed/gla.h"
#include "bhed/glm.h"
#include "bhed/gpudraw.h"
#include "bhed/mapview.h"

namespace bhed::gpu {

// Steht ein Direct3D-Geraet bereit? false unter OpenGL und vor dem Start.
[[nodiscard]] bool verfuegbar();

// Alle angelegten Puffer, Shader und Zustaende freigeben. Darf mehrfach
// gerufen werden.
void shutdown();

// Alles vergessen, was auf der Grafikkarte an der KARTE haengt: Texturen
// und Lightmaps (nach NUMMER abgelegt - nach einem Wechsel meint dieselbe
// Nummer ein anderes Bild), den Himmel und die Puffer der Mover-Netze. Zu
// rufen, wann immer textures oder geo neu gebaut werden.
void vergissKarte();
// MR6 P22: alle hochgeladenen Bilder der Karte, des Himmels und der Figuren verwerfen (die Lightmaps bleiben); das naechste
// Bild laedt sie neu. Fuer den Wechsel Movie Duels <-> Jedi Academy/Outcast: die Bilder werden dort anders hochgeladen (DXT).
// MR7 P39: in beiden Szenen (Vorschau und Spielbild des Karten-Editors, szeneWaehlen).
void bilderNeuHochladen();
// MR6 P20-P22 (Selbsttest): gezaehlte Hochlade-Vorgaenge seit dem letzten Zuruecksetzen - wie viele Bilder als DXT5 gingen,
// davon die Bilder von Shadern mit einer $lightmap-Stufe und die Himmelsseiten (ohne noTC).
struct BilderDxt {
    int bilder = 0, komprimiert = 0;
    int lightmapStufe = 0, lightmapStufeKomprimiert = 0;   // ohne noTC
    int himmelSeiten = 0, himmelKomprimiert = 0;           // ohne noTC
};
BilderDxt bilderDxt(bool zuruecksetzen);
// MR6 P21 (Selbsttest): sechs Himmelsseiten 8 x 8 wie holeHimmel hochladen (Seiten mit/ohne noTC) und die Zaehlung zurueckgeben;
// leert den Himmelsspeicher.
BilderDxt himmelProbe(bool keinTc);
// Selbsttest: haelt der Zwischenspeicher der Himmelsbox noch ein Netz (vergissKarte leert ihn)?
[[nodiscard]] bool himmelBoxGemerkt();
// rc610 F23 (B3-1), Selbsttest: der hoechste belegte Platz der Bilder und der Lightmaps der gewaehlten Szene (-1: keiner).
void kartenPlaetze(int& bild, int& lightmap);
// Selbsttest: tastet die Karte ihre Lightmaps wie R_LoadLightmaps ab (bilinear ohne Anisotropie, geklemmt)?
[[nodiscard]] bool lightmapAbtasterWieImSpiel();

// Nur die Puffer der Mover-Netze freigeben (Schluessel ist die Adresse des
// Netzes). Zu rufen, wann immer brushMeshes geleert wird - sonst bleiben
// die alten Puffer bis zum Beenden liegen.
void vergissMoverNetze();

// Den Puffer EINES Netzes freigeben - fuer die Kartenmodelle (md3Meshes),
// die bei jedem Szenenaufbau neu entstehen, also auch nach einer
// Skriptaenderung, nicht nur beim Kartenwechsel.
void vergissNetz(const BspMesh* netz);

// Wie oft seit dem Start ein Karten-Bild im Speicher lag, dessen Quelle
// nicht mehr passte (dann wird neu hochgeladen). Mit vergissKarte() an den
// richtigen Stellen bleibt das 0 - der Selbsttest (allekarten) prueft es,
// damit ein vergessener Aufruf auffaellt.
[[nodiscard]] int veralteteKartenBilder();

// Wie viel gerade belegt ist - fuer den Selbsttest, der ueber alle Karten
// nachsieht, ob etwas mit jeder Karte waechst.
struct SpeicherStand {
    int bilder = 0;          // Karten-Texturen
    int lightmaps = 0;
    int moverNetze = 0;
    int figuren = 0;         // Figurenpuffer (nach Modell)
    int figurBilder = 0;
    int figurBildInhalte = 0;   // reste2 Punkt 2: die nach Inhalt geteilten Figurenbilder
    long long grafikBytes = -1;    // DXGI: belegter Grafikspeicher, -1 = unbekannt
    long long prozessBytes = -1;   // private Bytes des Prozesses, -1 = unbekannt
    // rc611b: woher die privaten Bytes kommen - Arbeitssatz, und die Heaps des Prozesses (HeapSummary): zugeteilt = lebende
    // Bloecke (new/malloc und die Heaps der Treiber), belegt = davon festgelegter Speicher. Was privat darueber hinaus
    // belegt ist, kam per VirtualAlloc (Grafiktreiber, Abbilder). -1 = unbekannt.
    long long arbeitsBytes = -1;
    long long heapZugeteilt = -1;
    long long heapBelegt = -1;
};
[[nodiscard]] SpeicherStand speicherStand();

// Die Karte zeichnen.
//
// Gibt zurueck, wie viele Aufrufe abgesetzt wurden - 0 heisst, es ist nichts
// passiert (kein Geraet, kein Netz, oder ein Shader liess sich nicht
// uebersetzen). `fehler` bekommt dann eine Meldung, falls angegeben.
//
// `viewProj` ist die fertige Matrix, zeilenweise (16 float). Sie wird HIER
// nicht gerechnet: die Kameramathematik steckt im Rasterer, und zwei
// Fassungen davon waeren zwei Bilder.
//
// Die Rueckgabe ist wichtig: ein GPU-Weg, der still nichts tut, sieht aus
// wie eine schwarze Karte, und dann sucht man am falschen Ende.
//  wird fuer die LIGHTMAPS gebraucht: die liegen in
// BspGeometry::lightmaps, nicht im Texturensatz. Die Verwechslung war der
// erste Fehler des GPU-Wegs - jede Flaeche mit Lightmap kam schwarz heraus.
// Einen Mover zeichnen - Tuer, Plattform, Schiff.
//
// `welt` ist die Stellungsmatrix aus gpu::baueMoverWelt, zeilenweise. Muss
// NACH der Karte kommen, damit die Tiefe stimmt.
//
// Mover waren beim GPU-Umbau uebersehen worden: sie stehen in renderMap als
// zusaetzliche Quellen, und nachgebaut hatte ich nur den Hauptdurchgang.
// Gemeldet als "die Tueren verschwinden".
// Die Kameraachsen muessen mit, obwohl ein Mover sie nicht braucht:
// `JeBild` ist EIN Puffer fuer alle Aufrufe eines Bildes, und wer sie
// weglaesst, LOESCHT sie fuer die folgenden Durchgaenge.
// `lage` teilt das Bild in zwei Durchgaenge: erst alles Deckende ueber ALLE
// Quellen, dann alles Gemischte. Ohne das stehen die gemischten
// Kartenflaechen vor den deckenden Tueren - siehe Lage in gpudraw.h.
// Lage::Alles ist der alte Ablauf und bleibt zum Vergleichen erhalten.
int zeichneMover(const BspMesh& mesh, const TextureSet* textures,
                 const BspGeometry* geo, const float* viewProj,
                 const float* welt, const float* kameraPos,
                 const float* vorn, const float* rechts, const float* hoch,
                 float fokus, float zeitSekunden, float helligkeit,
                 float grundlicht, std::string* fehler,
                 int* uebersprungenAus = nullptr,
                 Lage lage = Lage::Alles,
                 const GridLight* modellLicht = nullptr);

int zeichneKarte(const BspMesh& mesh, const TextureSet* textures,
                 const BspGeometry* geo, const float* viewProj,
                 const float* kameraPos, float zeitSekunden,
                 float helligkeit, float grundlicht, int netzId,
                 const float* vorn, const float* rechts, const float* hoch,
                 float fokus, std::string* fehler,
                 int* uebersprungenAus = nullptr,
                 Lage lage = Lage::Alles);

// Die Flaechen der Karte hinter geschlossenen Portalen (bhed/areaportal.h): sie bleiben im Indexpuffer
// stehen, aber ohne Dreiecke. nullptr: alle zeichnen. Nur bei Aenderung rufen.
void setzeVerdeckteFlaechen(const BspGeometry* geo, const std::vector<char>* verdeckt);

// rc608 Teil 11: Zwei Szenen mit eigenen Netzpuffern, Bildern, Lightmaps, Himmel und verdeckten Flaechen - 0 die
// Vorschau, 1 die gebaute Karte des Karten-Editors (karteneditor::spielbild). vergissKarte gilt der gewaehlten.
void szeneWaehlen(int nr);
// rc608 Teil 13b: Zahl der Patch-Abschnitte, die der Zeichner nach RB_SurfaceGrid neu geschrieben hat (Selbsttest).
[[nodiscard]] std::uint64_t patchLodAenderungen();
// rc608 Teil 13c: dasselbe fuer die Patches an Movern (zeichneMover, lodOrigin mit der Stellung in die Welt).
[[nodiscard]] std::uint64_t moverPatchLodAenderungen();
[[nodiscard]] int szeneJetzt();
// Der Zielsatz (waehleZiel) des Karten-Editors.
inline constexpr int kZielKarteneditor = 5;
// rc608 Teil 13b: das Himmelsportal (misc_skyportal) des Spielbilds im Karten-Editor.
inline constexpr int kZielKarteneditorPortal = 6;
// rc609 P: die Spiegel- bzw. Portalsicht des Spielbilds im Karten-Editor (wie Satz 3 der Vorschau).
inline constexpr int kZielKarteneditorSpiegel = 7;

// Eine Figur zeichnen.
//
// Muss NACH zeichneKarte kommen: das Renderziel wird nur dort geloescht, und
// die Figur soll auf die Tiefe der Karte treffen.
//
// `welt` ist die 4x4-Matrix, die die Figur in der Welt stellt (Drehung um
// die Hochachse und Verschiebung), zeilenweise. Sie wird HIER nicht
// gerechnet - der Rasterer hat seine eigene Fassung, und zwei davon waeren
// zwei Stellungen.
//
// Gibt die Zahl der Zeichenaufrufe zurueck, 0 bei einem Fehler.
//
// `licht`: das Licht an der Stelle der Figur, schon mal Helligkeit und auf
// 0..1 gebracht. nullptr oder `gitter == false`: die Schattierung aus der
// Normalen, wie ohne Lichtgitter im Rasterer.
// `kappen`: auch die Kappenflaechen (_cap_*) zeigen - App::showCaps.
struct FigurLicht {
    float umgebung[3]{};
    float gerichtet[3]{};
    float richtung[3]{0.0F, 0.0F, 1.0F};
    bool gitter = false;
    // rc602 kartenpruefung, fuer die Shaderstufen (ModelTextures::stufen):
    // das Auge (Welt), die Achsen der Entity (ent->e.axis, Zeilen: vorn,
    // links, oben - fuer tcGen environment in Entity-Koordinaten) und die
    // Zeit fuer rgbGen wave/animMap. Ohne Achsen gelten die Spalten von welt.
    float auge[3]{};
    float achsen[3][3]{{1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}};
    bool achsenGesetzt = false;
    float zeit = 0.0F;
    // MERGE2: Ursprung (ent->e.origin) und Massstab (modelScale je Achse, axis[0..2]) der Entity, deren Raum Glanz und
    // tcGen environment rechnen (R_RotateForEntity) - auch fuer Griffe in ihrer Hand. entSkala[0] == 0: aus der
    // Weltmatrix des Aufrufs (Ursprung und Spaltenlaengen).
    float entUrsprung[3]{};
    float entSkala[3]{};
    // P61: welt traegt die Ghoul2-Wurzel (g2WurzelWelt, baueFigurWelt: Spalte 1 ist -axis[0]). Ohne achsenGesetzt und entSkala
    // kommen Achsen, Massstab und Ursprung dann aus gpu::entityAusWelt(welt, true, ...) - Gegenstaende, Geschuetze, Abwuerfe.
    bool weltMitWurzel = false;
    // Pruefung 4b: shaderRGBA / 255 fuer Stufen mit FigurFarbe::Entity.
    float entityFarbe[3]{1.0F, 1.0F, 1.0F};
    // rc603 Durchsicht, nur fuer den Selbsttest (figurAchsenProbe): zu welcher
    // Figur der Aufruf gehoert (Index in Scene::actors, -1: keiner).
    int besitzer = -1;
    // NEBEL3 Punkt 2: der Nebel der Figur (R_GComputeFogNum; Platz in der Liste von setzeNebelStufen, -1 keiner) fuer die Stufen:
    // im globalen Nebel mit r_drawfog 2 der GL-Nebel je Stufe (Farbe nach mGLFogColorOverride) und adjustColorsForFog der
    // gemischten Stufen eines gemischten Shaders.
    int nebel = -1;
};
// NEBEL3 Punkt 2: der Figuren-Shader mit Nebel ist da (FigurLicht::nebel wirkt); Stufen, die im letzten Hauptbild damit liefen
[[nodiscard]] bool figurNebelBereit();
[[nodiscard]] int figurNebelStufen();
int zeichneFigur(const GlmModel& model, const ModelTextures* textures,
                 const std::vector<BoneMatrix>& knochen, const float* welt,
                 const float* viewProj, std::string* fehler,
                 const FigurLicht* licht = nullptr, bool kappen = false);

// Die Klingen der Lichtschwerter, nach allen Figuren: additiv, testen die
// Tiefe, schreiben sie nicht (wie im Rasterer und in CG_DoSaber).
struct KlingenQuad {
    float ecke[4][3]{};
    float farbe[3]{};                       // 0..255, wenn das Bild fehlt
    const TextureSet::Tex* tex = nullptr;   // blue_glow2 / blue_line
    // Schwertspur (rc592): das Bild (saberBlur) wird mit `farbe` EINGEFAERBT
    // und mit `staerke` ausgeblendet - wie die CTrail-Baender der Engine.
    bool spur = false;
    float staerke = 1.0F;
    // rc602 kartenpruefung: der Shader traegt eine glow-Stufe (die Leucht-
    // klinge gfx/effects/sabers/<farbe>_glow) - sie geht ins Gluehen.
    bool gluehen = false;
    // M3: 0 additiv (GL_ONE GL_ONE), 1 blendFunc blend (schwarze Klingen: Bild mit seinem
    // Alpha, im Menue-Ziel vormultipliziert samt Alpha - siehe zeichneMenueKlingen)
    int mischung = 0;
};
int zeichneKlingen(const std::vector<KlingenQuad>& quads, const float* viewProj,
                   std::string* fehler);
// KAMPF a3b: die Brechung des Machtstosses (CG_ForcePushRefraction, OpenJK cg_renderToTextureFX "1"). Je Kugel kopiert der
// Renderer zuerst einen rad x rad grossen Ausschnitt des bisherigen Bildes (qglCopyTexImage2D nach tr.screenImage,
// tr_backend.cpp:891-925 OJ) und zeichnet dann die Dreiecke der Halbkugel testboom.md3 damit: beidseitig, Tiefe testen ohne zu
// schreiben, GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA (RF_ALPHA_FADE). NACH den Klingen und vor dem Gluehen, in der Reihenfolge der
// Liste. Ecken, Texturkoordinaten (schon mit tcMod) und Ausschnitt rechnet der Aufrufer (gui/app_macht.cpp).
struct BrechungsKugel {
    std::vector<float> ecken;    // je Ecke x, y, z (Welt), s, t (Direct3D) - eine Dreiecksliste
    bool kopieren = false;       // R_WorldCoordToScreenCoord fand den Ort: Ausschnitt kopieren
    int x = 0;                   // linke obere Ecke des Ausschnitts im Ziel (von oben), schon an den Raendern begrenzt
    int y = 0;
    int rad = 32;                // Seitenlaenge: 256, 128, 64 oder 32
    float farbe[4]{1.0F, 1.0F, 1.0F, 1.0F};   // shaderRGBA / 255
};
int zeichneBrechung(const std::vector<BrechungsKugel>& kugeln, const float* viewProj, std::string* fehler);
// Selbsttest: Kopien und Zeichenaufrufe des letzten zeichneBrechung.
void brechungZahlen(int& kopien, int& aufrufe);

// --- Das Modellfenster ----------------------------------------------------
//
// Ein EIGENES Renderziel, denn beide Bilder stehen im selben Bild auf dem
// Schirm. Bis hierher zeichnete das Modellfenster der Rasterer
// (renderModel); der ist entfernt.
[[nodiscard]] bool bereiteModellZiel(int breite, int hoehe);
[[nodiscard]] void* modellZielTextur();
// Hintergrund, dann das Modell. Flaechen ohne Bild bekommen die helle
// Ersatzfarbe des alten Betrachters (226, 220, 208).
int zeichneModellAnsicht(const GlmModel& model, const ModelTextures* textures,
                         const std::vector<BoneMatrix>& knochen,
                         const float* viewProj, bool kappen, std::string* fehler);
// mb1a1: mehrere Modellziele (die vier Ansichten des Model-Tabs, das Foto).
// modellZielWaehlen bestimmt das Ziel, auf das bereiteModellZiel,
// modellZielTextur, zeichneModellAnsicht und leseModellZiel wirken (0..5).
inline constexpr int kModellZiele = 6;
void modellZielWaehlen(int nr);
// Wie das Modellfenster gezeichnet wird: Drahtgitter (F3), beidseitig, Kanten
// ueber der Flaeche (F4).
// Stufe 3: ein Ghost (Onion Skin) - das Modell in einer anderen Pose, einfarbig durchscheinend: erst nur die Tiefe, dann
// die Farbe auf gleicher Tiefe, je Ghost jeder Bildpunkt einmal (Stencil), damit sich die Flaechen eines Ghosts nicht
// gegenseitig abdunkeln. Alpha-getestete Flaechen (Haare) behalten ihre Form (Alpha der Textur unter 0,5 faellt weg).
struct ModellGeist {
    std::vector<BoneMatrix> knochen;
    float farbe[4]{};
};
// MBRASTER: das Bodenraster (3ds Max Home Grid, Blender Overlays Grid/Floor/Axes) als eigener Durchgang - eine Ebene durch
// `ursprung` mit den Richtungen `u` und `v`, gezeichnet als Viereck um `mitte` (halbe Kante `halb`), die Linien im Shader per
// Ableitung gleich duenn (Blender overlay_grid_frag.glsl, get_grid / get_axes). `hinten` (feste Orthoansicht, Blender GRID_BACK):
// nach Hintergrund und grauem Boden, vor der Figur und ohne Tiefentest - die Figur liegt immer davor; sonst nach der Figur mit
// Tiefentest (sie verdeckt es) und einer kleinen Tiefenverschiebung zur Kamera, damit es auf dem grauen Boden nicht flimmert.
struct ModellRaster {
    bool hinten = false;
    bool blender = false;       // Stufen mit Ueberblendung, Ausblenden zum Horizont; sonst 3ds Max: feste Neben- und Hauptlinie
    bool gitter = true;         // die Linien (sonst nur Achsen)
    bool perspektive = true;
    bool ebeneXY = false;       // Blender PLANE_XY: in der freien Orthoansicht nach dem Blickwinkel ausblenden
    float ursprung[3]{};
    float u[3]{};
    float v[3]{};
    float mitte[3]{};
    float halb = 1.0F;
    float ausdehnung = 0.0F;    // 3ds Max Perspektive: das Raster endet bei +-ausdehnung (0: ohne Grenze)
    float stufen[8]{};          // Blender: die Stufen; 3ds Max: [0] Nebenlinie, [1] Hauptlinie
    float kamera[3]{};          // Ort der Kamera (Perspektive)
    float rechts[3]{};          // Rechts der Kamera in Weltrichtung (Blender grid_res)
    float rueck[3]{};           // Rueckwaerts der Kamera (Blender viewinv[2])
    float normale[3]{};
    float fern = 4096.0F;       // Blender grid_buf.distance: ab hier blendet der Boden aus
    float neben[4]{};           // Farbe der Nebenlinien (Blender grid)
    float haupt[4]{};           // Farbe der Hauptlinien (Blender grid_emphasis)
    float achseU[4]{};          // Farbe der Achse entlang u (Alpha 0: aus)
    float achseV[4]{};          // Farbe der Achse entlang v
};
// AP13K: eine Ecke der Formen (Knochen, Griffe) - Ort im Clip-Raum (x, y, z, w), Farbe RGBA 0..255 (nicht vormultipliziert)
struct ModellFormEcke {
    float pos[4];
    std::uint8_t farbe[4];
};
struct ModellAnsichtArt {
    bool drahtgitter = false;
    bool zweiseitig = false;
    bool kantenUeber = false;
    int hintergrund = -1;   // mb1a2: -1 der Verlauf, sonst 0xRRGGBB einfarbig (ModView: glClearColor mit AppVars._R/_G/_B)
    // Stufe 3: Silhouette (Alpha > 0: die Figur und ihre Anbauten deckend in dieser Farbe), Ghosts nach der Figur
    float silhouette[4]{};
    std::vector<ModellGeist> geister;
    std::vector<ModellRaster> raster;   // MBRASTER
    // AP5 (ModView): opak = Alpha-Blending aus (alles deckend, ModView bUseAlpha aus: glDisable(GL_BLEND)); punktFilter = der naechste
    // Bildpunkt statt des Abtasters des Spiels (ModView bBilinear aus: GL_NEAREST)
    bool opak = false;
    bool punktFilter = false;
    // AP13K (R14): Knochen und Griffe des Rigs als Dreiecke im Clip-Raum (die Linien sind auf dem Prozessor zu Streifen in
    // Bildpunkten mit weichem Rand gerechnet - gui/app_modelltab_knochen.cpp). `formenVorn`: ohne Tiefentest ueber der Figur
    // (Blender "In Front"), sonst verdeckt die Figur sie (LESS_EQUAL, schreibt keine Tiefe). `durchsicht` > 0: die Figur mit
    // dieser Deckkraft ueber dem, was hinter ihr liegt (3ds Max See-Through Alt+X, Blender X-Ray Alt+Z mit xray_alpha 0,5) -
    // jeder Bildpunkt einmal, die vorderste Schicht; ohne `formenVorn` scheinen die Formen in der Figur durch sie hindurch,
    // was vor ihr liegt, steht deckend davor.
    std::vector<ModellFormEcke> formen;
    bool formenVorn = true;
    float durchsicht = 0.0F;
};
// Eine weitere Figur im Modellfenster (angebautes Modell, Boden): Stellung
// `welt` 4x4 zeilenweise wie zeichneFigur.
struct ModellZusatz {
    const GlmModel* modell = nullptr;
    const ModelTextures* texturen = nullptr;
    std::vector<BoneMatrix> knochen;
    float welt[16]{};
    bool figur = true;   // Stufe 3: gehoert zur Figur (Silhouette); der Boden nicht
};
int zeichneModellAnsicht(const GlmModel& model, const ModelTextures* textures, const std::vector<BoneMatrix>& knochen,
                         const float* viewProj, bool kappen, std::string* fehler, const ModellAnsichtArt& art,
                         const std::vector<ModellZusatz>& zusatz);
// mb1a2: eine ImGui-Zeichenliste (Ueberlagerung in Bildpunkten des Ziels) ueber das gewaehlte Modellziel legen - fuer
// das Foto mit Knochen, Tags, Nummern usw. (ImGui_ImplDX11_RenderDrawData auf das Ziel statt auf den Schirm).
bool zeichneUeberlagerung(ImDrawList* liste);
// Das Bild des gewaehlten Modellziels (RGBA, Zeilen von oben).
[[nodiscard]] bool leseModellZiel(std::vector<std::uint8_t>& rgba, int& breite, int& hoehe);
// modell1: was das letzte fertig gemessene Neuzeichnen des Modellfensters auf
// der Grafikkarte gekostet hat, in ms (Zeitmarken, zwei bis drei Bilder
// spaeter); -1 ohne Messung.
[[nodiscard]] float modellGpuMs();

// Menue-Editor M2: die Figur eines Menue-Items (ITEM_TYPE_MODEL) in ein eigenes
// Ziel je Nummer, Grund durchsichtig (Alpha 1 nur, wo die Figur steht), mit
// zeichneFigur (Skinning auf der Grafikkarte, Puffer zwischengespeichert).
[[nodiscard]] bool bereiteMenueZiel(int nr, int breite, int hoehe);
[[nodiscard]] void* menueZielTextur(int nr);
int zeichneMenueFigur(int nr, const GlmModel& model, const ModelTextures* textures, const std::vector<BoneMatrix>& knochen,
                      const float* viewProj, const FigurLicht* licht, std::string* fehler);
// Die Klingen eines Menue-Saebers in ein eigenes Ziel (schwarzer Grund, zum additiven Auflegen).
// tiefeVon: das Ziel des Griffs (zeichneMenueFigur, gleiche Groesse) - dessen Tiefe verdeckt
// die Klingen wie im selben Szenenaufruf der Engine; -1: eigene, leere Tiefe.
int zeichneMenueKlingen(int nr, const std::vector<KlingenQuad>& quads, const float* viewProj, std::string* fehler, int tiefeVon = -1);

// Groesse des Gluehpuffers: r_DynamicGlowWidth 320 und r_DynamicGlowHeight 240 (tr_init.cpp:1530-1531 OpenJK,
// :1598-1599 Movie Duels).
inline constexpr int kGluehBreite = 320;
inline constexpr int kGluehHoehe = 240;

// Das Gluehen auflegen.
//
// Zeichnet die leuchtenden Stapel ein zweites Mal in einen kleinen Puffer,
// zeichnet ihn weich und legt ihn auf das Renderziel. Muss NACH allem
// anderen kommen.
//
// `weich` entspricht dem `soft` des Rasterers (src/glow.cpp:255).
//
// `rauch` (rc597): das Effektnetz dieses Bildes. Seine durchscheinenden
// Teilchen (Mischart ... ONE_MINUS_SRC_ALPHA) dunkeln das Gluehen ab, wie sie
// das Bild abdunkeln - sonst leuchtete die Lava hinter dem Rauch verwaschen
// durch. Muss das Netz sein, das gerade als Netz 1 hochgeladen ist.
int zeichneGluehen(const BspMesh& mesh, const TextureSet* textures,
                   const BspGeometry* geo, const float* viewProj,
                   float zeitSekunden, int breite, int hoehe, bool weich,
                   std::string* fehler, const BspMesh* rauch = nullptr);
// Wie viele Rauchaufrufe das letzte Gluehen abgedunkelt haben (Selbsttest).
int gluehenRauchAufrufe();

// --- rc602: das Gluehen der Brush-Entities und Kartenmodelle ---------------
//
// rd-vanilla rendert fuer das Gluehen JEDE Flaeche der Szene, deren Shader
// eine glow-Stufe hat, ein zweites Mal (tr_backend.cpp, RB_DrawSurfs:
// g_bRenderGlowingObjects -> RB_RenderDrawSurfList) - nicht nur die Welt,
// auch Untermodelle (func_wall, func_static, Tueren ...) und md3-Modelle.
// `mesh` muss das Netz sein, das zeichneMover in diesem Bild gezeichnet hat
// (dessen Puffer werden wiederverwendet), `welt` dieselbe Stellung.
struct GluehQuelle {
    const BspMesh* mesh = nullptr;
    float welt[16]{};
    GridLight modellLicht;   // rc608: Licht der Entity, wenn das Netz ein .md3 ist
    int nebel = -1;          // REST3c: Nebel am Ursprung eines .md3 (R_ComputeFogNum), fuer den Nebel im Gluehen
};
int zeichneGluehen(const BspMesh& mesh, const TextureSet* textures,
                   const BspGeometry* geo, const float* viewProj,
                   float zeitSekunden, int breite, int hoehe, bool weich,
                   std::string* fehler, const BspMesh* rauch,
                   const std::vector<GluehQuelle>& weitere);
// Wie viele Aufrufe der weiteren Quellen das letzte Gluehen gezeichnet hat.
int gluehenMoverAufrufe();
// REST3c: vor zeichneGluehen die Nebel der Karte und das Auge nennen (nullptr = keiner): RB_FogPass laeuft im Spiel auch im
// Gluehdurchgang fuer jede Flaeche mit glow-Stufe (tr_shade.cpp:2198-2203 MD) und legt die Nebelfarbe in den Gluehpuffer.
// Gilt nur fuer den naechsten zeichneGluehen; gluehenNebelAufrufe zaehlt die Nebelaufrufe darin (Selbsttest).
struct NebelGpu;
void gluehenNebel(const std::vector<NebelGpu>* nebel, const float auge[3]);
int gluehenNebelAufrufe();
// REST3b: im letzten Gluehen die Aufrufe von Instanzen mit CPU-Ecken (autosprite), die mit den eigenen Ecken (eigen) bzw.
// mit denen einer anderen Instanz desselben Netzes (fremd) zeichneten.
void gluehenCpuInstanzen(int& eigen, int& fremd);
// rc610 R3: Durchgang 2 von zeichneGluehen (RB_BlurGlowTexture, derselbe Code) fuer einen fremden vollen Gluehpuffer -
// das Echtzeit-Licht des Karten-Editors. vollSrv: ID3D11ShaderResourceView* (vollW x vollH, ohne Mehrfachabtastung),
// breite x hoehe: kGluehBreite x kGluehHoehe. Gibt die ID3D11ShaderResourceView* des weichen Puffers zurueck (nullptr:
// kein Geraet, kein Shader); danach sind kein Ziel und kein Eingang gebunden, Viewport und Zustaende setzt der Aufrufer neu.
[[nodiscard]] void* gluehenWeichzeichnen(void* vollSrv, int vollW, int vollH, int breite, int hoehe, bool weich);
// rc602 kartenpruefung: Effektteilchen mit glow-Stufe gehen ins Gluehen.
// Vor zeichneGluehen das Effektnetz dieses Bildes nennen (nullptr = keins);
// gluehenEffektAufrufe zaehlt, was davon gezeichnet wurde (Selbsttest).
// Gilt nur fuer den naechsten zeichneGluehen (der setzt es zurueck), ebenso gluehenKlingen.
void gluehenEffekte(const BspMesh* effekte);
int gluehenEffektAufrufe();
// rc602 kartenpruefung: die Leuchtklingen (KlingenQuad::gluehen) gehen ins
// Gluehen. Vor zeichneGluehen die Klingen dieses Bildes nennen (nullptr =
// keine); gluehenKlingenAufrufe zaehlt, wie viele gezeichnet wurden.
void gluehenKlingen(const std::vector<KlingenQuad>* klingen);
int gluehenKlingenAufrufe();
// rc602 kartenpruefung: die Shaderstufen der Figuren (ModelTextures::stufen).
// Wie viele Stufenaufrufe das letzte Bild gezeichnet hat; figurStufenAus
// zeichnet zum Vergleich wie vorher nur das Bild (Selbsttest).
int figurStufenAufrufe();
void figurStufenAus(bool aus);
// rc604 fix604b (B4): tcMod an Figurenstufen - Zahl der Stufenaufrufe mit tcMod im
// letzten Bild; figurTexModAus(true) zeichnet sie ohne (nur Selbsttest).
int figurTexModAufrufe();
void figurTexModAus(bool aus);
// rc604: Figurstufen mit deformVertexes im letzten Bild; figurDeformAus(true)
// zeichnet sie ohne (nur Selbsttest).
int figurDeformAufrufe();
void figurDeformAus(bool aus);
// rc605: Mover-Aufrufe mit autosprite/autosprite2-Stapeln im letzten Bild;
// moverSpriteAchsenAus(true) zeichnet sie mit den Weltachsen (Selbsttest).
int moverSpriteAufrufe();
void moverSpriteAchsenAus(bool aus);
// REST3: wie viele Ecken die CPU seit dem Start wie RB_DeformTessGeometry verformt hat (autosprite/autosprite2, verformeTess) -
// Selbsttest.
long long spriteCpuEcken();
// REST3b: wie viele Ecken von Patches die CPU so verformt hat (tess wie RB_SurfaceGrid in der Detailstufe des Bildes) - Selbsttest.
long long spritePatchEcken();
// REST3: die letzte Sicht von verformeTess an einem Mover (links, hoch, vorn im Raum des Modells, vornWelt), dazu seine Stellung
// (welt, Zeilen) und die Kameraachsen der Welt (vorn, rechts, hoch); false: noch keine.
bool spriteSichtProbe(float welt[16], float weltAchsen[9], float sicht[12]);
// REST3c: die Blickrichtung (gVorn), mit der der Nebel der Karte im letzten Bild gerechnet wurde - Selbsttest.
void nebelVornProbe(float vorn[3]);
// rc603: der schnelle Stufenweg - dieselben Aufrufe wie rc602, die Werte
// einer Flaeche mit einem Map im Ring, die Zustaende gemerkt.
// figurStufenSchnellAufrufe: seine Stufenaufrufe im letzten Hauptbild;
// figurStufenBezugsweg(true) zeichnet zum Vergleich wie rc602 (Selbsttest:
// Bildpunkt fuer Bildpunkt gleich).
int figurStufenSchnellAufrufe();
void figurStufenBezugsweg(bool bezug);
// rc603 Durchsicht, Selbsttest: je zeichneFigur-Aufruf Modell, Besitzer
// (FigurLicht::besitzer), ob eine Stufe tcGen environment traegt, und die
// Achsen, mit denen b3 rechnet (gAchse0..2). nullptr schaltet ab.
struct FigurAchsenEintrag {
    const GlmModel* model = nullptr;
    int besitzer = -1;
    bool umgebung = false;
    float achsen[3][3]{};
    float welt[16]{};       // P61: die Weltmatrix des Aufrufs
    bool entSkala = false;  // P61: Massstab der Entity als Angabe (gEntSkala), dann in skala
    float skala[3]{};
};
void figurAchsenProbe(std::vector<FigurAchsenEintrag>* ziel);
// rc603: Figurenbilder nach Inhalt teilen (gleiche Bildpunkte = eine
// Textur). figurBilderTeilen verwirft alle hochgeladenen Figurenbilder und
// schaltet das Teilen an/aus (Selbsttest: gleiches Bild); figurBilderZahlen:
// seit dem Start hochgeladen / statt dessen geteilt.
void figurBilderTeilen(bool an);
void figurBilderZahlen(int& hochgeladen, int& geteilt);
// REST Punkt 1 (Painting im Model-Tab): nur das Rechteck x0..x1, y0..y1 (eingeschlossen) des Figurenbilds `t` neu
// hochladen - Stufe 0 und die Pyramide darueber, Bildpunkte gleich dem ganzen Hochladen. Beim ersten Mal bekommt das Bild
// eine eigene, beschreibbare Textur (nicht mehr nach Inhalt geteilt). false: nicht moeglich (kein Geraet, eigene
// Pyramide im Bild) - dann meldet der Rufer neuen Inhalt ueber die Wache (ganzes Bild neu).
bool figurBildBereich(const TextureSet::Tex* t, int x0, int y0, int x1, int y1);
// Selbsttest: Stufe `stufe` der Grafikkarten-Textur des Figurenbilds `t` zuruecklesen; false, wenn nicht hochgeladen.
bool leseFigurBild(const TextureSet::Tex* t, int stufe, std::vector<std::uint8_t>& rgba, int& breite, int& hoehe);
// MR8 Punkt 1 (Selbsttest): Stufe `stufe` des Kartenbilds an Platz `platz` (in der gewaehlten Szene) hochladen und zuruecklesen;
// `stufen` bekommt die Zahl der Mip-Stufen auf der Grafikkarte.
// MR8 Punkt 2 (Selbsttest): die Grafikkarten-Texturen (Adresse der Ressource, Bytes aller Stufen) der Kartenbilder der Szene
// `szene` (0 Vorschau, 1 Spielbild des Karten-Editors), auch wenn sie gerade geparkt ist.
[[nodiscard]] std::vector<std::pair<const void*, long long>> kartenBildTexturen(int szene);
// MR8 Punkt 2: ein fertiges Bild (alle Stufen RGBA8, unveraenderlich) nur einmal auf der Grafikkarte - Vorschau, Spielbild des
// Karten-Editors und Echtzeit-Licht teilen sich gleiche Bytes. Gibt eine eigene Referenz (ID3D11ShaderResourceView*), die der
// Rufer wie jede andere freigibt.
[[nodiscard]] void* stufenBildGeteilt(const unsigned char* const* stufen, const int* breiten, const int* hoehen, int anzahl);
struct BilderTeilen {
    int angelegt = 0;            // neu angelegt
    int geteilt = 0;             // statt neu anzulegen geteilt
    long long angelegtBytes = 0;
    long long geteiltBytes = 0;  // nicht noch einmal belegt
    int lebend = 0;              // jetzt auf der Grafikkarte (nach dem Aufraeumen)
    long long lebendBytes = 0;
};
[[nodiscard]] BilderTeilen bilderTeilen();
bool leseKartenBild(const TextureSet* textures, int platz, int stufe, std::vector<std::uint8_t>& rgba, int& breite, int& hoehe,
                    int* stufen = nullptr);
// rc602: Figuren geben ihre Leuchtstufen (ModelTextures::gluehStufen) dem
// Gluehen. Vor den Figuren des Hauptbildes `gluehenFigurenBeginnen(true)`:
// legt den Gluehpuffer an und loescht ihn; zeichneFigur schreibt dann jede
// Leuchtstufe auch dort hinein (mit der Tiefe der Szene), und zeichneGluehen
// loescht ihn nicht noch einmal. Nach den Figuren `gluehenFigurenEnde()`.
// Mit `false` (Gluehen aus, Nebenbild, Spiegel) schreiben Figuren nur ins Bild.
void gluehenFigurenBeginnen(bool an, int breite, int hoehe);
void gluehenFigurenEnde();
int gluehenFigurAufrufe();

// --- Dynamisches Licht und Blobschatten auf der Karte ----------------------
//
// Was die Engine nach den Stufen einer deckenden Flaeche obendrauf legt:
//
//   * r_dynamiclight - jedes Licht der Szene (Schwerter, Effektlichter)
//     hellt die Waende und den Boden auf (ProjectDlightTexture2).
//   * cg_shadows 1   - unter jeder Figur ein runder Schatten, das
//     Abziehbild `markShadow` (CG_PlayerShadow).
//
// Muss NACH den deckenden Flaechen und den Figuren kommen und VOR den
// durchscheinenden: es zeichnet nur auf schon gezeichnete Kartenflaechen
// (Tiefe LESS_EQUAL, ohne zu schreiben), und eine Figur davor verdeckt es.
struct WeltLicht {
    float ort[3]{};
    float radius = 0.0F;
    float farbe[3] = {1.0F, 1.0F, 1.0F};   // 0..1, wie dl->color
};
struct BlobSchatten {
    float ort[3]{};                         // trace.endpos
    float normale[3] = {0.0F, 0.0F, 1.0F};  // trace.plane.normal
    float radius = 16.0F;
    float alpha = 1.0F;                     // 1 - trace.fraction
};
// `dlichtBild` = gfx/2d/dlight, `schattenBild` = gfx/damage/shadow. Fehlt
// eines, entfaellt der zugehoerige Teil. Rueckgabe: Zeichenaufrufe.
int zeichneLichtUndSchatten(const BspMesh& mesh, const TextureSet* textures,
                            const BspGeometry* geo, const float* viewProj,
                            float zeitSekunden,
                            const std::vector<WeltLicht>& lichter,
                            const std::vector<BlobSchatten>& schatten,
                            const TextureSet::Tex* dlichtBild,
                            const TextureSet::Tex* schattenBild,
                            std::string* fehler, const float* welt = nullptr);
// `welt`: ein Mover (Stellung wie bei zeichneMover). Dann nur das Licht, in
// seinen Raum umgerechnet, und nur fuer Brush-Modelle.

// --- Die Schattenarten 2 und 3 an den Figuren -----------------------------
//
// cg_shadows 2: ein Schattenvolumen je Figur in den Stencil-Puffer (z-fail),
// danach alles darin mit Schwarz zu 50 % abdunkeln (RB_DoShadowTessEnd,
// RB_ShadowFinish). cg_shadows 3: die Figur schwarz auf die Bodenebene
// gedrueckt (RB_ProjectionShadowDeform, Shader projectionShadow).
//
// Nach allem Deckenden - Karte, Mover, Figuren - und vor dem
// Durchscheinenden (RB_ShadowFinish laeuft vor der ersten Sortierstufe ueber
// SS_BANNER).
struct FigurSchatten {
    const GlmModel* model = nullptr;
    const ModelTextures* textures = nullptr;
    std::vector<BoneMatrix> knochen;          // fertig fuer die Haut; leer = starr
    float welt[16]{};                         // wie bei zeichneFigur
    float richtung[3] = {0.0F, 0.0F, 1.0F};   // Lichtrichtung der Figur, zum Licht hin
    float ebene = 0.0F;                       // shadowPlane: Boden + 1
    bool kappen = false;
    // Wirft diese Figur einen Schatten der Art 2/3? Der Eintrag dient auch
    // dem Nebel (`nebel`), und eine Figur im Nebel muss nicht schatten.
    bool schatten = true;
    int nebel = -1;                           // Platz in der Nebelliste, -1 keiner
    // NEBEL3 Punkt 2: die Figur wurde mit FigurLicht::nebel gezeichnet - im globalen Nebel mit r_drawfog 2 liegt der GL-Nebel dann
    // schon in ihren Stufen, der Durchgang hier entfaellt (tr_shade.cpp:2150: kein RB_FogPass)
    bool nebelInStufen = false;
};
int zeichneFigurSchatten(const std::vector<FigurSchatten>& figuren, int art,
                         const float* viewProj, std::string* fehler);

// --- Nebel (r_drawfog 1, RB_FogPass) --------------------------------------
//
// Nach allem Deckenden: jede deckende Kartenflaeche, die in einem Nebel liegt
// (dsurface_t.fogNum), und jede Figur, deren Ursprung in einem Nebel steht
// (R_GComputeFogNum), bekommt die Nebelfarbe darueber gemischt.
struct NebelGpu {
    bool gueltig = false;
    float farbe[3] = {1.0F, 0.0F, 0.0F};
    float tcScale = 1.0F / 2000.0F;           // 1 / (max(1, depthForOpaque) * 8)
    bool hatFlaeche = false;
    float ebene[4]{};                         // BspGeometry::Nebel::ebene
    float tiefe = 250.0F;                     // NEBEL2: depthForOpaque (GL-Nebel: Dichte logtestExp2 / tiefe)
    bool global = false;                      // NEBEL2: der globale Nebel (Pinsel -1, R_LoadFogs globalFog)
};
// --- NEBEL2 Punkt B und C: der Nebel in den Stufen selbst ----------------
//
// r_drawfog wie im Spiel (OpenJK 2, Movie Duels und Jedi Outcast 1; der Nebelschalter aus = 0): mit 2 zeichnet OpenJK den
// globalen Nebel als GL-Nebel GL_EXP2 auf jeder Stufe der Flaechen mit fogPass (RB_IterateStagesGeneric, tr_shade.cpp:1798-1864)
// statt RB_FogPass; adjustColorsForFog (gemischte Stufen im Nebel) gilt immer, auch mit r_drawfog 0 (ComputeColors
// tr_shade.cpp:1629-1648 fragt nur tess.fogNum). zeichneKarte/zeichneMover lesen das fuer ihre Stufen, zeichneNebel laesst mit 2
// den globalen Nebel aus. nullptr: kein Nebel in den Stufen (Spiegeldurchgang, Effekte).
struct NebelStufen {
    const std::vector<NebelGpu>* nebel = nullptr;   // wie zeichneNebel: Platz = fogNum der Flaeche (BspGeometry::Surface::fog)
    int global = -1;                                // Platz des globalen Nebels, -1 keiner
    int drawfog = 1;                                // r_drawfog
    float kamera[3]{};                              // Auge und Blickrichtung (viewParms.ori) in der Welt
    float vorn[3]{};
    int objektNebel = -1;                           // Netze ohne Abschnitte (Kartenmodelle): der Nebel am Ursprung
    bool gluehen = false;                           // im Gluehdurchgang (g_bRenderGlowingObjects)
    // NEBEL3 Punkt 5: tr.rangedFog aus dem worldspawn-Schluessel "linFogStart" (OpenJK tr_bsp.cpp:1296-1300: der Wert mit
    // umgekehrtem Vorzeichen; 0: nicht gesetzt) und tr.distanceCull. Mit r_drawfog 2 ist der GL-Nebel des globalen Nebels dann
    // GL_LINEAR statt GL_EXP2 (tr_shade.cpp:1813-1851, glNebelLinear).
    float rangedFog = 0.0F;
    float distanceCull = 12000.0F;
};
void setzeNebelStufen(const NebelStufen* n);
[[nodiscard]] const NebelStufen* nebelStufen();
int zeichneNebel(const BspMesh& mesh, const TextureSet* textures, const BspGeometry* geo,
                 const float* viewProj, float zeitSekunden, const float* kamera,
                 const std::vector<NebelGpu>& nebel,
                 const std::vector<FigurSchatten>& figuren, std::string* fehler,
                 const float* welt = nullptr, int objektNebel = -1, int grasLage = 0);
// `welt`: ein Mover. Brush-Modelle nehmen den Nebel ihrer Flaechen,
// Kartenmodelle `objektNebel` (der Nebel an ihrem Ursprung).
// `grasLage` (rc604): das Netz der surfaceSprites (netzId 3) - 1 seine
// deckenden Bilder, 2 die gemischten mit depthWrite. Den Nebel nimmt jeder
// Abschnitt von seiner Flaeche (Run::surface), wie SQuickSprite den
// tess.fogNum (tr_quicksprite.cpp Flush, GLS_DEPTHFUNC_EQUAL).

// Das Renderziel auf die gewuenschte Groesse bringen. Legt beim ersten Mal
// und bei jeder Groessenaenderung neu an.
//
// Getrennt von zeichneKarte, weil die Groesse an der Ansicht haengt und
// nicht am Bild: waehrend der Bewegung wird groeber gerastert
// (App::mapScale), und dann aendert sich die Groesse mehrfach je Sekunde.
[[nodiscard]] bool bereiteZiel(int breite, int hoehe);
// rc608 Teil 9b: r_ext_multisample. Die Zielsaetze zeichnen mit `proben` Proben je Bildpunkt (0 oder 1: ohne), wie
// der Bildpuffer des Spiels (SDL_GL_MULTISAMPLESAMPLES); was nur einmal je Bildpunkt rechnet, liest das aufgeloeste
// Bild. Wirkt beim naechsten bereiteZiel. Kann die Grafikkarte die Zahl nicht, gilt die naechstkleinere.
void setzeMultisample(int proben);
// Die Proben des gewaehlten Satzes (1 ohne MSAA).
[[nodiscard]] int zielProben();

// --- Zwei Zielsaetze (rc592) --------------------------------------------
//
// Satz 0 ist die Kartenansicht, Satz 1 die Bild-im-Bild-Vorschau der
// Skriptkamera (2 Himmelsportal, 3 Spiegel, 4 Filmstreifen der Zeitleiste). waehleZiel schaltet um; bereiteZiel, zielTextur, tiefeAbbilden,
// leseFarbe und alles Zeichnen gelten danach fuer den gewaehlten Satz. Nach
// der Vorschau zurueck auf 0 - der Rest des Programms kennt nur den einen.
void waehleZiel(int satz);
// Ein neues Bild der Ansicht beginnt (Code-Pruefung rc593): was je Bild nur
// einmal hochgeladen werden muss (das Effektnetz), gilt bis zum naechsten
// Aufruf.
void neuesBild();
// Die Farbe, mit der jedes Bild der Ansicht geloescht wird (rc600). Das Spiel
// nimmt die Farbe des globalen Nebels der Karte (RB_DrawBuffer: "don't clear
// during menus, wait for real scene"), sonst bleibt es schwarz - auf Taspir
// steht so ueberall, wo nichts gezeichnet wird, der orange Dunst.
void setzeHintergrund(float r, float g, float b);
// Die Textur eines Satzes, unabhaengig davon, welcher gerade gewaehlt ist.
[[nodiscard]] void* zielTexturSatz(int satz);
// Himmelsportal (rc593, misc_skyportal): ab jetzt steht das Bild von Satz `satz` (gleiche Groesse wie das Ziel)
// zu Beginn im Bild und die Karte zeichnet keinen Himmel, wie die Hauptszene mit skyboxportal (RB_StageIteratorSky,
// RB_BeginDrawingView). -1 schaltet zurueck auf die Himmelsbox.
void setzeHimmelPortal(int satz);
// Die Sicht fuer die Himmelsbox (bhed/himmelbox.h) der folgenden zeichneKarte. augeOrt ist tr.ori.viewOrigin (im
// Spiegel der gespiegelte Ort), pvsOrt viewParms.pvsOrigin, fern die ferne Ebene der Projektion. gebiet: CM_SnapPVS.
// szeneLoescht: RB_BeginDrawingView loescht je Szene die Farbe (r_DynamicGlow und globaler Nebel), also bleibt nichts
// von einer Portalszene im Bild.
struct HimmelVorgabe {
    float augeOrt[3]{};
    float pvsOrt[3]{};
    float fern = 8000.0F;
    float distanceCull = 12000.0F;
    const AreaPortale* portale = nullptr;
    int gebiet = -1;
    bool szeneLoescht = false;
    int kugelEbenen = 5;   // HimmelSicht::kugelEbenen: JK2 4
};
void setzeHimmelSicht(const HimmelVorgabe& v);
// Die Rechtecke der zuletzt gezeichneten Karte (Selbsttest).
[[nodiscard]] const std::vector<HimmelRechteck>& himmelRechteckeZuletzt();
// Spiegel (rc593): Portalflaechen bekommen das Bild von Satz `satz` unter
// ihre Stufen gelegt; -1 schaltet ab.
void setzeSpiegelBild(int satz);
// Im Spiegel- oder Portaldurchgang: die Schnittebene (nx, ny, nz, -d) - was
// dahinter liegt, wird verworfen -, die Portalflaechen selbst fallen weg,
// und `umkehren` (nur beim Spiegel) dreht die Wicklung. `an` false stellt
// zurueck.
void setzeSpiegelung(bool an, const float ebene[4], bool umkehren);

// Die Textur des Renderziels, zum Anzeigen. nullptr, wenn keins da ist.
//
// Als void*, damit dieser Kopf ohne Direct3D auskommt - er wird auch unter
// Linux gelesen.
[[nodiscard]] void* zielTextur();

// Den Tiefenpuffer des letzten Bildes der Ansicht zum Lesen abbilden - fuer
// die Ueberlagerung (Gizmos, Entitykreuze), die auf dem GPU-Weg sonst durch
// Waende scheinen wuerde. Die Werte sind roh (0..1); den Abstand zur Kamera
// gibt abstandAusTiefe. Bis tiefeFreigeben() gueltig, dazwischen kein
// anderer Aufruf an die Grafikkarte, der dieselbe Tiefe braucht.
//
// vorigesBild: die Tiefe des vorigen Bildes nehmen, wenn es eines gibt -
// ohne auf die Grafikkarte zu warten (beim Bewegen der Kamera, rc594).
// false, wenn nichts da ist oder die Groesse nicht passt.
struct TiefenSicht {
    const unsigned char* daten = nullptr;
    std::size_t zeile = 0;   // Bytes je Zeile
    std::size_t punkt = 4;   // Bytes je Bildpunkt
    int breite = 0;
    int hoehe = 0;
    [[nodiscard]] float bei(int x, int y) const {
        float t = 1.0F;
        std::memcpy(&t, daten + static_cast<std::size_t>(y) * zeile + static_cast<std::size_t>(x) * punkt, sizeof(t));
        return t;
    }
};
[[nodiscard]] bool tiefeAbbilden(TiefenSicht& sicht, int breite, int hoehe, bool vorigesBild = false);

// Wie viele Shader seit dem Start angelegt wurden (rc596). Fuer den
// Selbsttest: nach dem Laden einer Karte sollen beim Fliegen und Abspielen
// keine mehr dazukommen - jedes Uebersetzen ist ein Ruckler.
[[nodiscard]] int shaderAngelegt();

// Shader und Bilder, die die Karte und ihre Effekte brauchen koennen, vorab
// anlegen (rc596) - sonst entstehen sie beim ersten Gebrauch mitten im Bild.
// Liefert, wie viele Shader dabei neu angelegt wurden.
int vorwaermen(const BspMesh& karte, const TextureSet* textures, const std::vector<int>& effektPlaetze);

// Umriss der Auswahl (rc597): umrissBeginnen schaltet auf eine Maske (mit dem
// Tiefenpuffer der Ansicht) und in einen Modus, in dem zeichneMover und
// zeichneFigur nur weiss hineinzeichnen; umrissBeenden legt um den Rand der
// Maske eine Linie in `farbe` (RGBA 0..1), `dicke` in Bildpunkten (1..4).
[[nodiscard]] bool umrissBeginnen();
// rc610 R2a: umrissMarke(true) um die Aufrufe der gewaehlten Mover im Hauptbild (sie schreiben den Stencil 1, wo sie den
// Tiefentest bestehen); umrissNurSichtbar(true) um die Mover in der Maske: nur Punkte, an denen sie zuletzt im Bild waren.
void umrissMarke(bool an);
void umrissNurSichtbar(bool an);
void umrissBeenden(const float farbe[4], float dicke);
// rc610 R2a, fuer den Selbsttest: die Maske des letzten Umrisses (ein Byte je Bildpunkt, > 0 = gewaehlt)
[[nodiscard]] bool leseUmrissMaske(std::vector<std::uint8_t>& maske, int& breite, int& hoehe);
void tiefeFreigeben();

// Ein roher Tiefenwert als Abstand: Tiefe d = a + b / z mit a = f/(f-n),
// b = -n f/(f-n) (baueViewProj), also z = n f / (f - d (f - n)). d = 1 ist
// "nichts gezeichnet".
[[nodiscard]] inline float abstandAusTiefe(float t, float nah, float fern) {
    return (t >= 0.999999F) ? 1.0e30F : nah * fern / (fern - t * (fern - nah));
}

// Das Farbbild des letzten Kartenbildes lesen (RGBA, Zeile fuer Zeile). Fuer
// den Selbsttest (ablauf), der das Bild nach einer Folge von Schritten mit
// dem nach frischem Laden vergleicht. false, wenn kein Bild da ist.
[[nodiscard]] bool leseFarbe(std::vector<std::uint8_t>& rgba, int& breite, int& hoehe);

// --- Zeitmarken auf der Grafikkarte -------------------------------------
//
// Die Zahl in der Statuszeile sagt, wie lange ein BILD dauert. Sie sagt
// nicht, WO. Bei fuenf Durchgaengen - Karte, Mover, Figuren, Effekte,
// Gluehen - ist das zu grob, um etwas zu entscheiden; die Frage "warum
// sehen die Effekte anders aus als im Rasterer" liess sich deshalb nur mit
// einem Eindruck beantworten, nicht mit einer Zahl.
//
// Gemessen wird mit D3D11_QUERY_TIMESTAMP: die Karte liest ihre eigene Uhr,
// wenn sie an dieser Stelle des Befehlsstroms ankommt. Dazu je Bild EIN
// D3D11_QUERY_TIMESTAMP_DISJOINT - der liefert die Taktfrequenz zum
// Umrechnen UND sagt, ob die Uhr zwischendurch verstellt wurde. Wurde sie
// das, sind die Werte des Bildes wertlos und werden verworfen.
//
// Die wichtigste Eigenschaft: die Werte stehen erst bereit, wenn die Karte
// den Abschnitt wirklich abgearbeitet hat - typisch zwei bis drei Bilder
// spaeter. Wer im selben Bild darauf wartet, misst das Warten und bremst
// nebenbei alles aus. Deshalb laeuft hier ein Ring ueber drei Bilder, und
// abgeholt wird nur, was schon fertig ist (GetData mit DO_NOT_FLUSH).
//
// Ohne Direct3D und auf Geraeten ohne Zeitmarken meldet `millisekunden()`
// einfach -1, und die Anzeige laesst die Spalte weg.
// Je Quelle ZWEI Abschnitte, weil das Bild seit rc432 zweimal ueber alle
// Quellen laeuft (deckend, dann gemischt). Ein Marken-Paar ueber beide
// Durchgaenge wuerde alles messen, was dazwischen liegt - die Zahl saehe
// plausibel aus und waere falsch.
//
// Die Anzeige zaehlt die beiden je Quelle zusammen; getrennt braucht sie
// niemand, aber gemessen werden muessen sie es.
enum class Abschnitt : int {
    KarteDeckend = 0,
    KarteGemischt,
    EffekteDeckend,
    EffekteGemischt,
    MoverDeckend,
    MoverGemischt,
    Figuren,
    Gluehen,
    // MESS2: das Spielbild des Karten-Editors (app_karte_spielbild.cpp) misst mit BHED_GPU_ABSCHNITTE=1 dazu diese Teile;
    // Karte, Effekte, Mover und Gluehen nimmt es von oben.
    HalmeDeckend,
    HalmeGemischt,
    Nebel,
    Nebensicht,   // Himmelsportal und Spiegel/Portalkamera, je eine ganze Szene
    Wetter,
    Gamma,
    kAnzahl
};

// Die beiden Lagen einer Quelle zusammengezaehlt. -1, wenn keine von beiden
// einen Wert hat; sonst die Summe der vorhandenen.
[[nodiscard]] float millisekundenBeide(Abschnitt a, Abschnitt b);

// Welche der beiden Zustandsarten aus rc434 sind eingeschaltet?
// Steuerbar ueber BHED_D3D_STATES (0 keine, 1 Tiefe, 2 Keulen, 3 beide).
// Gehoert in die Anzeige: ein Bild ohne diese Zahl kostet eine Runde.
[[nodiscard]] const char* zustandsLage();
// Dasselbe als Zahl fuer die Anzeige in der Sprache des Programms (reste2 Punkt 6): 0 keine, 1 Tiefe,
// 2 Keulen, 3 beide; -1 ohne Direct3D gebaut.
[[nodiscard]] int zustandsArt();

// --- Was der Bericht braucht -------------------------------------------
//
// Jede Runde dieser Sitzung begann damit, dass ich shank um eine Zahl
// gebeten habe: welche Zustaende laufen, wie viele Aufrufe, was sagt die
// Debugschicht. Das gehoert in EINE Datei, die er anhaengen kann.

// Die Meldungen der Debugschicht, seit dem letzten Abruf.
//
// Die Schicht laeuft seit rc425 immer mit - GELESEN hat ihre Warteschlange
// bis rc447 niemand. Sie schreibt an den Windows-Debugger, und den sieht
// shank nicht. Jede Beanstandung von Direct3D seit rc425 war damit
// unsichtbar, obwohl sie erzeugt wurde.
//
// Gleiche Meldungen werden nur EINMAL gemeldet: die Schicht wiederholt
// dieselbe Beanstandung in jedem Bild, und ein Protokoll mit
// zweihunderttausend gleichen Zeilen ist so wertlos wie keines.
[[nodiscard]] std::vector<std::string> debugMeldungen();

// Welche Grafikkarte, wieviel Speicher, welche Merkmalsstufe.
//
// Der haeufigste Grund, warum ein Bild bei shank anders aussieht als
// erwartet, ist der Treiber - und dazu steht bisher nirgends etwas.
[[nodiscard]] std::string geraetInfo();

// Der GPU-Teil des Berichts: Geraet, Zustaende, Zaehler, Zeiten, Shader.
[[nodiscard]] std::string berichtText();

// --- Was der letzte Zeichendurchgang an BESONDEREN Stapeln hatte --------
//
// Bis rc456 sagte der Bericht viel ueber die Figuren und nichts ueber die
// Karte. Die schwarzen Vierecke auf dem Hologrammtisch waren aber
// KARTENflaechen (`holo1`, `holo11`, `holo111`) - drei Runden lang habe ich
// bei den Figuren gesucht, weil dort die Liste war.
//
// Gesammelt wird je Stapel, der eine der auffaelligen Eigenschaften traegt:
// autosprite, gluehend, oder eine Mischart ausserhalb der sieben bekannten.
// Alles andere ist gewoehnlich und fuellt den Bericht nur.
struct StapelNotiz {
    std::string shader;
    std::string was;      // "autosprite", "glow", "unbekannte Mischart"
    int anzahl = 0;
};
[[nodiscard]] std::vector<StapelNotiz> auffaelligeStapel();

// Name eines Abschnitts, fuer die Anzeige. Immer gueltig, auch fuer
// ungueltige Werte - eine Anzeige soll nicht abstuerzen koennen.
[[nodiscard]] const char* abschnittName(Abschnitt a);

// Klammer um ein Bild. `bildBeginnt` VOR dem ersten `beginneMessung`,
// `bildFertig` NACH dem letzten `beendeMessung`. Ohne diese Klammer wird
// gar nicht gemessen - es entsteht kein halber Messwert.
void bildBeginnt();
// Movie Duels: r_gammaShaders am Ende des Bilds (spielGammaWert, bhed/gpushader.h).
void spielGammaAnwenden();
// Selbsttest: 0 kein Shader fuer das Spielgamma, 1 angelegt am aktuellen Geraet, 2 an einem anderen (altes Geraet).
[[nodiscard]] int spielGammaStand();
void bildFertig();

// Ein Abschnitt, paarweise zu rufen. Ein Abschnitt, der in diesem Bild
// nicht gezeichnet wird, bleibt einfach aus: er behaelt dann seinen letzten
// Wert, statt eine Null vorzutaeuschen.
void beginneMessung(Abschnitt a);
void beendeMessung(Abschnitt a);

// Die zuletzt vollstaendig gemessene Dauer in Millisekunden.
// -1, solange nichts Brauchbares vorliegt.
[[nodiscard]] float millisekunden(Abschnitt a);
// MESS2: alle Werte auf -1 (Selbsttest leistung vor jeder Bildzeit) - ein Abschnitt, der danach nicht mehr gezeichnet wird,
// meldet so keinen Wert eines frueheren Bilds.
void messwerteVergessen();

}  // namespace bhed::gpu

#endif  // BHED_GUI_GPUMAP_H
