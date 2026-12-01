// karte_echtlicht.h - Karten-Editor Stufe 7 Punkt 5: Echtzeit-Licht in der
// Kamera und Schnell-Backen (app_karte_echtlicht.cpp). Eigene Funktion, nicht
// in NetRadiant-Custom (Build-Menue "Real-time light preview" und "Quick bake
// in the background").
#ifndef BHED_GUI_KARTE_ECHTLICHT_H
#define BHED_GUI_KARTE_ECHTLICHT_H

#include "karte_gpu.h"

#include "bhed/bspgeo.h"
#include "bhed/karte/kamera.h"
#include "bhed/karte/mathe.h"
#include "bhed/portalsicht.h"
#include "bhed/shaderscript.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bhed::gpu {
struct KlingenQuad;   // gpumap.h (TESTER1811: echtWetterTeilchen)
}

namespace bhed::karte {
class NebelTeiler;
class Flaeche;
class Entitaet;
class Primitiv;
}

namespace bhed::gui::karteneditor {

// Die Vorschau gilt in diesem Bild (an, Textur-Modus, Direct3D 11 mit Shader-Modell 4.1)
[[nodiscard]] bool echtLichtAktiv();
// NEBEL613: die Nebelpinsel der Karte fuer die Geometrie der Kamera (FogDrawSurfaces/ChopFaceSurfaceByBrush wie q3map2) -
// nullptr ohne Nebelpinsel; stand aendert sich nur, wenn sich die Pinsel der Nebel aendern (0 ohne). shaderOhneNebel: q3map_noFog.
[[nodiscard]] karte::NebelTeiler* nebelTeilerFuer(std::size_t geoStand, std::size_t& stand);
// TEMPO Teil 3: ist p ein Nebelpinsel der Liste von nebelTeilerFuer (seine verdeckten Seiten haengen an anderen Pinseln)?
[[nodiscard]] bool nebelPinselIst(const karte::Pinsel& p);
[[nodiscard]] bool shaderOhneNebel(const std::string& shader);
// NEBEL3 Punkt 3: die Nebel des Bilds als Kaesten in der Reihenfolge der Nebelliste des Echtzeit-Lichts (Platz = der Nebel im
// Shader, Zustand3::nebelZwang) - fuer bhed::objektNebelFuer (R_SpriteFogNum); farbeRG: parms.color[0..1] je Nebel
void echtNebelKaesten(std::size_t geoStand, std::vector<BspGeometry::Nebel>& kaesten, std::vector<std::array<float, 2>>& farbeRG);
// NEBEL613: eine Seite eines Nebelpinsels ohne sichtbaren Teil (q3map2 legt sie und ihre Rueckseite im Nebel nicht an)
[[nodiscard]] bool nebelSeiteVerdeckt(const karte::Flaeche& fl);
// TEMPO3 (21.11.): die Aenderungsstaende aller Entities und Primitive der Karte in ihrer Folge (entitaeten(), kinder()) - EIN Lauf ueber
// alle Flaechen, solange sich nichts aendert (Zaehler aller Aenderungen, zerstoerte Objekte und Stand der Geometrie gleich). Kamera,
// Halme, Nebel, Schattengeometrie und Lichter fragen hier, statt je fuer sich nach jeder Aenderung ueber alle Flaechen zu laufen.
struct AenderungsLauf {
    std::vector<const karte::Entitaet*> entitaeten;
    std::vector<std::uint64_t> entStand;              // je Entity: ihr Aenderungsstand und ihre Klasse
    std::vector<const karte::Primitiv*> primitive;    // alle Primitive in Folge
    std::vector<std::uint32_t> entNr;                 // je Primitiv: die Nummer seiner Entity
    std::vector<std::uint64_t> stand;                 // je Primitiv: Pinsel samt Flaechen, Patch
    std::vector<std::uint64_t> kamera;                // je Primitiv: dazu die Klasse und die Filter der Flaechen (karte::kameraPrimitivStand)
    // der Stand des Primitivs p an Stelle i der Folge bzw. der Entity x an Stelle i - steht dort ein anderes (oder ohne Lauf): selbst gerechnet
    [[nodiscard]] std::uint64_t standVon(std::size_t i, const karte::Primitiv& p) const;
    [[nodiscard]] std::uint64_t entStandVon(std::size_t i, const karte::Entitaet& x) const;
};
[[nodiscard]] const AenderungsLauf& aenderungsLauf();
// TEMPO3: der Kamera-Stand eines Primitivs aus dem Lauf (KameraSzenenOptionen::primitivStand). stelle: wo die Suche in der Folge weitergeht,
// lauf: beim ersten Aufruf geholt
[[nodiscard]] std::uint64_t kameraStandAusLauf(const karte::Primitiv& p, const karte::Entitaet& ent, std::size_t& stelle, const AenderungsLauf*& lauf);
// TEMPO3 (Selbsttest, BHED_TEMPO_VORHER): ohne gemeinsamen Lauf - jeder rechnet wieder selbst ueber alle Flaechen (wie bis TEMPO3)
void aenderungsLaufAus(bool aus);
// Vor beginnen() der Kamera: Lichter der Karte (bei Aenderung neu), Auswahl der
// Lichter fuer dieses Bild, Schattenwuerfel (rc610 LICHT1: je Licht einer, behalten), lichtSetzen.
// teile: die Dreiecke, die Schatten werfen (ohne Himmel und Durchsichtiges).
// Stufe 9c: vp = Kameramatrix (spaltenweise, wie Zustand3::matrix), breite/hoehe
// des Bilds (Kacheln); die Schattengeometrie baut die Funktion selbst aus der Karte.
void echtLichtBildVorbereiten(const karte::Vektor3f& auge, const float* vp, int breite, int hoehe, std::size_t geoStand);
// ECHTRUCKLER: der naechste Aufruf von echtLichtBildVorbereiten faengt die Ansicht neu an und rechnet die ausstehenden
// Schattenwuerfel bis kErstesBildMs statt kBildMs (die Kamera: Echtzeit-Licht gezeigt nach einem Bild ohne, Fenster wieder da)
void echtLichtNeuAnfang();
// ECHTZIEHEN, Selbsttest (Vergleich): die Regel fuer das grosse Budget der Schattenwuerfel - 0 die jetzige (Ereignisse; alle
// Wuerfel neu), 1 bis ECHTRUCKLER (45958daa9, rc613: mehr als 0,25 s seit dem letzten Aufruf), 2 ECHTRUCKLER (karte1 bis
// ECHTZIEHEN: auch wenn eine Aenderung der Karte jeden Wuerfel ungueltig machte)
void echtLichtBudgetRegel(int regel);
// ECHTZIEHEN (Selbsttest): nach jedem Bau Pruefsummen der Schattengeometrie und der Lichter (teile.geoSumme, teile.weltSumme)
void echtLichtSummen(bool an);
// ECHTZIEHEN (Variante 2): ein Ziehen laeuft (ein Befehl bleibt ueber Bilder offen) - das Echtzeit-Licht bleibt in jedem Bild an, Lichter
// aus der Geometrie und Schattengeometrie bleiben bis nach dem Loslassen auf dem Stand davor. echtLichtZiehenWieVorher (Selbsttest):
// wie bis ECHTZIEHEN (neu bauen in jedem Bild ohne neue Stelle, in Bildern mit neuer Geometrie kein Echtzeit-Licht).
[[nodiscard]] bool echtLichtZiehenLaeuft();
void echtLichtZiehenWieVorher(bool an);
// ECHTZIEHEN Schritt 2: der Schatten des Gezogenen laeuft waehrend des Ziehens mit (Vorgabe an; aus: Selbsttest, Messung)
void echtLichtSchattenMitlaufen(bool an);
// TEMPO2 Schritt 3b (Selbsttest): die Schattengeometrie und die Lichter aus der Geometrie nach einer Aenderung immer voll bauen (wie bis
// Schritt 3b; Vorgabe: nur die geaenderten Pinsel und Patches, wo das Ergebnis dasselbe ist)
void echtLichtSchattenTeilAus(bool aus);
// TEMPO3 (Selbsttest): den Nebel der Karte nach jeder Aenderung voll sammeln (wie bis TEMPO3; Vorgabe: er bleibt, wenn nur Pinsel sich
// aenderten, die weder Nebel sind noch einen Pruefpunkt einer Nebelseite beruehren)
void echtNebelTeilAus(bool aus);
// ECHTZIEHEN (Selbsttest, mit echtLichtSummen): Abweichungen der Gegenproben der schnelleren Wege (Raster der Leere, gemerkte
// Antworten der Shader) seit dem Start; proben: wie viele verglichen wurden
[[nodiscard]] std::size_t echtLichtProbeAbweichungen(std::size_t* proben);
// ECHTZIEHEN: ein Licht, dessen Schattenwuerfel nach einer Aenderung der Karte noch aussteht, aber schon einmal gerechnet war,
// mit dem veralteten Wuerfel zeigen statt es wegzulassen (bis der neue fertig ist; danach dasselbe Bild). Vorgabe aus (wie rc613).
void echtLichtVeraltetZeigen(bool an);
// AUTOSPRITE (Selbsttest): die Orte der Punktlichter aus autosprite-Flaechen unter den Lichtern des Echtzeit-Lichts (Stand des letzten Bilds)
[[nodiscard]] std::vector<karte::Vektor3f> echtLichtAutospriteOrte();
// ECHTRENNEN (Selbsttest): der Stand des Echtzeit-Lichts als Text, zum Vergleich vor und nach einem Ziehen - die Wuerfel frisch gezaehlt
// (mit Platz, fertig, mit Inhalt, aus einem Ziehen, ausstehend) und eine Summe ueber Ort, Weite, Platz und Stand je Wuerfel, eine Summe
// ueber die Eimer der Schattengeometrie, die Sonnenkarten (gueltig, fuer den Stand der Schattengeometrie, Richtung)
[[nodiscard]] std::string echtLichtZustandText();
// TEMPO (12.11.2026): echtLichtBildVorbereiten merkt je Blick die Auswahl der Lichter (Kamera und Lichterliste gleich) und
// die Lichtliste fuer die Grafikkarte (dazu der Stand der Schattenwuerfel und Sonnenkarten gleich). Die Zaehler: wie oft
// neu gerechnet, wie oft gemerkt genommen. Gegenprobe echtLichtMerkProbe(true) oder BHED_ECHTLICHT_MERKPROBE=1: bei jedem
// Treffer neu rechnen und Wert fuer Wert vergleichen - abweichungen muss 0 bleiben.
struct EchtLichtMerkStand {
    std::size_t auswahlNeu = 0;
    std::size_t auswahlGemerkt = 0;
    std::size_t listeNeu = 0;
    std::size_t listeGemerkt = 0;
    std::size_t abweichungen = 0;
};
[[nodiscard]] EchtLichtMerkStand echtLichtMerkStand();
void echtLichtMerkProbe(bool an);
// rc610 R2a: eine Stufe eines Shaders, wie die Echtzeit-Ansicht sie zeichnet (ParseStage, tr_shader.cpp): Bild ("?" + Pfad fuer das
// Bildlager), blendFunc (Werte wie SpielDarstellung), alphaFunc, Farbe aus rgbGen/alphaGen const bzw. identity (sonst 1),
// depthWrite (deckend immer), portalRange einer Stufe mit alphaGen portal.
struct SpielStufe {
    std::string bild;
    int mischQuelle = 0;
    int mischZiel = 0;
    int alphaFunktion = 0;
    float alphaRef = 0;
    float farbe[4]{1, 1, 1, 1};
    bool tiefeSchreiben = true;
    float portalWeite = 0;
    bool keinTc = false;   // MR7 P40: noTC beim Lesen der Stufe (ShaderInfo::Stage::keinTc) - ihr Bild bleibt unkomprimiert
    // TESTER1811 Punkt 1d, nur in Shadern mit gemischter erster Stufe: lichtkarte - die Stufe { map $lightmap } hinter den
    // Bildstufen (ohne Bild, das Licht je Bildpunkt mit ihrem blendFunc); eckFarbe - rgbGen vertex / exactVertex (Bild mal Licht)
    bool lichtkarte = false;
    bool eckFarbe = false;
    // p_render: was sich mit der Zeit bzw. dem Ort aendert (tr_shade.cpp ComputeTexCoords/ComputeColors, tr_shade_calc.cpp):
    // animMap mit allen Bildern ("?" + Pfad; R_BindAnimatedImage), tcGen environment/vector, die tcMod-Kette, rgbGen/alphaGen wave
    std::vector<std::string> bilder;
    float animFreq = 0;
    bool animEinmal = false;
    TexGen texGen = TexGen::Base;
    float tcGenVec[6]{0, 0, 0, 0, 0, 0};
    TexMod texMods[kMaxTexMods];
    int numTexMods = 0;
    Wave rgbWave;
    Wave alphaWave;
    // ECHTGLOW: Farb- und Alphaquelle, soweit sie am Ort der Flaeche haengen (ComputeColors, tr_shade.cpp:1369-1600 OpenJK, MD9
    // gleich) - rgbGen vertex/exactVertex/lightingDiffuse(Entity)/entity und alphaGen lightingSpecular; wie die Stufe sie im
    // Echtzeit-Licht bekommt, sagt stufenFarbe. alphaFest: alphaGen const oder wave (dann gilt farbe[3] bzw. die Welle).
    RgbGenArt rgbArt = RgbGenArt::Keins;
    bool glanz = false;
    bool alphaFest = false;
    bool glow = false;
    std::size_t nummer = 0;   // ECHTGLOW: die Nummer der Stufe im Shader (stufenNebel: der GL-Nebel im Gluehdurchgang)
    [[nodiscard]] bool bewegt() const {
        return bilder.size() > 1U || texGen != TexGen::Base || numTexMods > 0 || rgbWave.active() || alphaWave.active();
    }
};
[[nodiscard]] SpielStufe spielStufe(const ShaderInfo::Stage& st);
// ECHTGLOW: wie eine Stufe im Echtzeit-Licht ihre Farbe bekommt. welt: die Flaeche zeichnet das Spiel als Welt (Pinsel der
// worldspawn und func_group, Patches, misc_model - q3map2 backt sie ein); sonst als Entity (Brush-Entities, misc_model_static ...).
//   Fest  - rgbGen identity/identityLighting/const/wave bzw. keins: die Farbe der Stufe, kein Licht
//   Licht - rgbGen vertex/exactVertex (die Eckfarbe, die q3map2 aus dem Licht rechnet) und lightingDiffuse(Entity) einer Entity
//           (das Licht am Ort): Bild mal Licht je Bildpunkt
//   Null  - rgbGen lightingDiffuse/lightingDiffuseEntity/entity auf der Welt: das Spiel zeichnet die Welt mit tr.worldEntity, dessen
//           Licht und shaderRGBA null sind (gpustate.h weltDiffus, REST6) - die Farbe ist 0, das Alpha nach nullAlpha
//   Weg   - rgbGen entity bzw. alphaGen lightingSpecular an einer Entity: shaderRGBA bzw. Lichtrichtung kennt der Editor nicht, die
//           Stufe bleibt weg wie bis ECHTGLOW
enum class StufenFarbe : std::uint8_t { Fest, Licht, Null, Weg };
[[nodiscard]] StufenFarbe stufenFarbe(const SpielStufe& w, bool welt);
// ECHTGLOW: das Alpha einer Stufe mit StufenFarbe::Null (ohne alphaGen const/wave): lightingDiffuse 0 (RB_CalcDiffuseColor schreibt
// ambientLightInt in alle vier Bytes, alphaGen identity wird AGEN_SKIP - ParseStage, tr_shader.cpp:1770-1776 OpenJK), sonst 1
// (lightingDiffuseEntity und entity: AGEN_IDENTITY schreibt 0xff, tr_shade.cpp:1529-1537)
[[nodiscard]] float nullAlpha(const SpielStufe& w);
// ECHTGLOW: der Shader zeichnet auf der Welt anders als auf einer Entity (eine Stufe mit rgbGen lightingDiffuse(Entity) oder entity
// oder mit alphaGen lightingSpecular, die das Echtzeit-Licht zeichnet) - die Kamera legt die Flaechen von Entities dann in einen
// eigenen Stapel
[[nodiscard]] bool shaderWeltEigen(const std::string& shader);
// ECHTGLOW, nur fuer den Selbsttest: BHED_EG_VORHER=1 zeichnet Modell-Shader im Echtzeit-Licht wie bis ECHTGLOW (nur Shader, die
// bhed_q3map2 kennt; Stufen mit rgbGen vertex nur in gemischten Shadern, ohne lightingDiffuse/entity/lightingSpecular, Grundstufe
// immer beleuchtet, Gluehen ohne Nebel und ohne r_DynamicGlow)
[[nodiscard]] bool echtGlowVorher();
// TESTER1811, nur fuer den Selbsttest: ein Teil dieses Auftrags wie vorher, im selben Programm. BHED_T1811_VORHER=1 nimmt die Teile
// der Anzeige zusammen zurueck (wolken, stufen, sonne - dazu an ihren Stellen Wolkenradius und Wetterbild der Vorschau),
// BHED_T1811_OHNE=<teil>[,<teil>] einzelne: wolken (Wolkenschichten des Himmels), stufen (Stufen gemischter Shader), sonne
// (Himmelsseiten zur Leere), bewegung, wetter (die beiden Schalter gelten als aus); sonne4 legt die Himmelsseiten zur Leere als
// Volumen in die Schattengeometrie (Stand bis 19.11., nur fuer den Zeitvergleich).
[[nodiscard]] bool t1811Vorher(const char* teil);
// p_render: das Bild der Stufe zu dieser Zeit (animMap) und Koordinaten (tcGen, tcMod) samt Farbwelle (farbeAuch) in z
[[nodiscard]] std::string stufeBildJetzt(const SpielStufe& w, double zeit);
void stufeJetzt(const SpielStufe& w, double zeit, kartegpu::Zustand3& z, bool farbeAuch);
// rc610 R2a: alle Stufen eines Shaders aus den Spieldaten des Editors (parseShaderScript wie die Vorschau, je Datei einmal, neu
// nach Flush & Reload Shaders); nullptr ohne Skript.
[[nodiscard]] const ShaderInfo* echtShaderInfo(const std::string& shader);
// "Wie im Spiel" (Stufe 9c, Echtzeit-Licht und gebacken): unsichtbar (nodraw),
// Alpha-Test und blendFunc der ersten Stufe; ohne Licht bei blendFunc.
struct SpielDarstellung {
    bool unsichtbar = false;
    int alphaFunktion = 0;   // wie Zustand3 (3 groesser, 2 kleiner, 5 groesser gleich)
    float alphaRef = 0;
    int mischQuelle = 0;
    int mischZiel = 0;
    std::string bild;        // mit alphaFunc/blendFunc: das Bild der ersten Stufe ("?" + Pfad fuer kameraTexturBild)
    // REST2 P2: sonst das Bild der Bildstufe der Grundstufe ("?" + Pfad mit Endung; ohne Lightmap die erste Stufe, sonst die des
    // Paars mit $lightmap) - das Spiel bindet bundle[0] der Stufe (RB_IterateStagesGeneric, rd-vanilla tr_shade.cpp:2001),
    // qer_editorimage ueberliest es (ParseShader, tr_shader.cpp:2220); leer: das Bild des Shaders wie bisher
    std::string grundBild;
    bool keinTc = false;         // MR7 P40: noTC der Bildstufe (ShaderInfo::bildKeinTc) - fuer bild bzw. das Shaderbild
    bool himmelKeinTc = false;   // MR7 P40: noTC beim Lesen von skyParms (ShaderInfo::himmelKeinTc) - fuer die Himmelsbox
    bool nebelFlaeche = false;   // Stufe 9d: fogParms ohne Stufe: nur der Nebel (RB_FogPass)
    bool himmel = false;         // Stufe 9d: C_SKY (surfaceparm sky, Sonne) - mit misc_skyportal zeigt sie das Portalbild
    bool eckLicht = false;       // rc608 Teil 11: C_VERTEXLIT - q3map2 gibt ihr Eckfarben mit _minvertexlight statt einer Lightmap
    bool portal = false;         // rc609 P: sort portal (mit mindestens einer Stufe) - zeigt die Spiegel- bzw. Portalsicht unter ihren Stufen
    float portalWeite = 0;       //   ... portalRange (alphaGen portal)
    std::vector<SpielStufe> weitere;   // rc610 R2a: bei Portalflaechen die Stufen nach der ersten (RB_StageIteratorGeneric)
    // rc610 R3: auch sonst (das Echtzeit-Licht zeichnet sie) - die Stufen nach der Grundstufe bzw. dem Paar aus Lightmap und Bild,
    // soweit die Echtzeit-Ansicht sie genau zeichnen kann (stufeDarstellbar); glueh: alle Stufen mit glow davon (RB_DrawSurfs)
    std::vector<SpielStufe> glueh;
    // p_render: die Bildstufe der Grundstufe (Bild bzw. das Bild des Paars mit der Lightmap), wenn sie sich bewegt (tcMod, tcGen,
    // Wellen, animMap) - das Echtzeit-Licht nimmt ihre Koordinaten, ihre Farbwelle und ihr Bild der Zeit
    bool grundBewegt = false;
    SpielStufe grund;
    // TESTER1811: ein Himmelsshader (skyParms) - seine Bildstufen sind Wolkenschichten ueber der Himmelsbox (RB_StageIteratorSky,
    // tr_sky.cpp:798-849: DrawSkyBox, R_BuildCloudData, RB_StageIteratorGeneric), jede mit ihrem blendFunc auf der Wolkenkuppel
    // der Hoehe wolkenHoehe (skyParms cloudheight); `weitere` und `glueh` bleiben dann leer
    std::vector<SpielStufe> wolken;
    float wolkenHoehe = 0;
    // TESTER1811 Punkt 1d: die feste Farbe einer gemischten ersten Stufe (rgbGen const, alphaGen const - ComputeColors,
    // tr_shade.cpp): eine Fluessigkeit mit alphaGen const 0.5 deckte sonst ganz. ersteFarbeDa: die Stufe traegt eine.
    bool ersteFarbeDa = false;
    float ersteFarbe[4]{1, 1, 1, 1};
    // rgbGen vertex / exactVertex der gemischten ersten Stufe: im Spiel die Eckfarbe aus q3map2 (das Licht an den Ecken einer
    // Flaeche ohne Lightmap) - im Echtzeit-Licht das Licht je Bildpunkt. Vorher zeichnete die Stufe ohne Licht (voll hell).
    bool ersteEckFarbe = false;
    // ECHTGLOW: die erste Stufe eines Shaders ohne Lightmap (deckend oder gemischt) - ihre Farbquelle wie SpielStufe (stufenFarbe):
    // rgbGen identity/const/wave zeichnet das Spiel ohne Licht, vertex mit dem Licht der Ecken, lightingDiffuse auf der Welt schwarz.
    // ersteDa: es gibt sie (sonst die Grundstufe wie bisher - Lightmap und Bild bzw. ein Shader ohne Skript: Licht je Bildpunkt)
    bool ersteDa = false;
    SpielStufe erste;
    // ECHTGLOW: ein Shader, den bhed_q3map2 nicht kennt (nicht in shaderlist.txt), mit cull none/twosided/disable im Eintrag des
    // Spiels - die Flaeche zeichnet das Spiel von beiden Seiten (das Inventar des Editors kennt ihn ebenso wenig)
    bool zweiseitig = false;
};
// TESTER1811 Punkt 2: das Wetter der offenen Karte fuer die Echtzeit-Ansicht (app_karte_spielbild.cpp) - die Teilchen dieses Bilds
// aus den Entities der Karte (fx_snow, fx_rain, fx_wind, fx_spacedust, unter Movie Duels fx_lava und Weather/<karte>.cfg), ohne
// Bauen; `abschnitte`: je Teilchenwolke das erste Quad und ihr Bild. Zurueck: die Zahl der Teilchen. WETTER615: `wartet` - die
// Kollision (wo es draussen ist) steht nach einer Aenderung der Geometrie noch aus (400 ms Ruhe); so lange zeichnet die Kamera weiter,
// auch ohne Teilchen.
int echtWetterTeilchen(const karte::Kamera& k, int breite, int hoehe, std::size_t geoStand, std::vector<bhed::gpu::KlingenQuad>& aus,
                       std::vector<std::pair<std::size_t, std::string>>& abschnitte, bool& wartet);
// WETTER615: die Karte, deren Weather/<name>.cfg unter Movie Duels gilt (IT_LoadWeatherParms) - die offene Karte (ihr Pfad), leer fuer
// eine unbenannte. Fuer die Echtzeit-Ansicht und das Spielbild des Schnell-Backens.
[[nodiscard]] std::string wetterKarte();
// FIX2 P11 (Code-Pruefung seit rc610): je Shader einmal gerechnet und behalten - neu nach Flush & Reload Shaders
// (Editor::neuGeladen), einem anderen Spielkontext und dem Leeren der Shader-Skripte (weltAktualisieren). Die Referenz
// gilt bis zum naechsten dieser Ereignisse (nicht ueber Bilder hinweg merken).
[[nodiscard]] const SpielDarstellung& spielDarstellung(const std::string& shader);
// Der Hinweis in der Kamera-Ecke (Programmsprache): "Vorschau, ohne Bounce und Filter" usw.
[[nodiscard]] std::string echtLichtHinweis();
// Jedes Bild (auch ohne Kamera): Schnell-Backen nach einer Pause ohne Aenderung
// starten, abbrechen, Ergebnis abholen.
void echtLichtSchritt(std::size_t kartenStand);
// REST Punkt 4 (Selbsttest): der Zustand des Schnell-Backens als Text (Stand, laufender Schritt und seit wann)
[[nodiscard]] std::string echtLichtBauZustand();
void echtLichtBeenden();   // beim Beenden: einen laufenden Bau abbrechen
// rc610 LICHT1, fuer den Selbsttest: alle Schattenwuerfel in dieser Groesse (512, 256, 128, 64; 0: nach der Huelle)
void echtLichtWuerfelFest(int groesse);
// Stufe 9 Punkt 1: die .bsp des Schnell-Backens, wenn sie zum Stand passt (sonst leer)
[[nodiscard]] std::string schnellBspFuer(std::size_t kartenStand);
// Die gebackenen Flaechen zeichnen (statt der Pinsel und Patches); false: nichts gebacken/aktuell.
bool gebackenZeichnen(const float* matrix);

// --- rc608 Teil 11: "Gebaute Karte wie im Spiel" ---------------------------------------
//
// Die gebaute Karte (das Schnell-Backen, sonst die Vorlage) laeuft durch denselben Zeichner wie die Vorschau im
// Mission-Tab (gpumap: alle Shader-Stufen, tcGen, rgbGen, Blend, Himmelsbox, Gluehen, Nebel, PVS, Spielgamma, die
// Lightmap mal gpu::kSpielLightmapFaktor). Vor beginnen() der Kamera: das fertige Bild in Kameragroesse
// (ID3D11ShaderResourceView*) oder nullptr (Schalter aus, nichts gebaut, kein Direct3D).
// NEBEL3 Punkt 1: echtFolgt - in diesem Bild zeichnet danach das Echtzeit-Licht; liegt das Spielbild dann nur darunter (Vorlage
// ohne Schnell-Backen), kommt die Tabelle von r_gammaShaders (Movie Duels) erst am Ende des Kamerabilds (kartegpu::spielGammaAnwenden).
[[nodiscard]] void* spielbildFuerKamera(const karte::Kamera& k, int breite, int hoehe, bool echtFolgt = false);
// Nach kartegpu::bildUnterlegen: die Tiefe der gebauten Flaechen, damit Auswahl, Griffe und Linien davor und
// dahinter liegen wie bisher.
void spielbildTiefe(const float* matrix);
// app_karte_spielbild.cpp: die Szene aus der .bsp (bei neuer Nummer neu) und ihr Bild.
// `kartenName`: die Datei der Karte (Movie Duels liest Weather/<name>.cfg). ohneTabelle (NEBEL3 Punkt 1): ohne den Durchgang von
// r_gammaShaders - der Aufrufer legt die Tabelle spaeter ueber das ganze Bild.
[[nodiscard]] void* spielbildZeichnen(const std::shared_ptr<const std::string>& daten, std::uint64_t nummer, const std::string& kartenName,
                                      const karte::Kamera& k, int breite, int hoehe, bool ohneTabelle = false);
// Fuer den Selbsttest: Kennzahlen des letzten Spielbilds (Zeichenaufrufe, ms auf dem Prozessor).
struct SpielbildStand {
    int aufrufe = 0;
    double ms = 0.0;
    std::uint64_t nummer = 0;
    std::size_t flaechenVerdeckt = 0;
    int modelle = 0;           // rc608 Teil 13b: Kartenmodelle im Bild (aufgestellt) und ihre Zeichenaufrufe
    int modellAufrufe = 0;
    bool himmelPortal = false; // das Bild des misc_skyportal stand unter der Hauptszene
    int wetterTeilchen = 0;
    int grasVierecke = 0;      // rc608 Teil 13c: Halme (surfaceSprites) des Hauptbilds
    int effektLaeufer = 0;     // rc608 Teil 13c: laufende fx_runner und die Ecken ihres Netzes im Hauptbild
    int effektEcken = 0;
    int portalEffektEcken = 0; // die Effekte der Portal-Entities in der Szene des Himmelsportals
    // EFXGRENZE Teil 3: Effekte wie im Spiel im Hauptbild - der Vorrat (-1: Schalter aus), vorzeitig geraeumt, Teilchen im Netz,
    // Laeufer, deren letzter Durchgang spielt
    int effektVorrat = -1;
    std::size_t effektGeraeumt = 0;
    std::size_t effektGezogen = 0;
    int effektSpielen = 0;
    bool spiegel = false;      // rc609 P: eine Spiegel- oder Portalsicht stand unter den Portalflaechen
    bool portalKamera = false; //   ... und es war eine misc_portal_camera
    int spiegelGlueh = 0;      // p_render: Gluehaufrufe der Spiegel-/Portalsicht (RB_DrawSurfs je Sicht)
    float spiegelWelt[16]{};   //   ... ihre Abbildung (PortalSicht::welt) und Schnittebene
    float spiegelSchnitt[4]{};
    // rc610 F23 (B3-1): Plaetze der Szene (Bilder samt Modellbildern, Lightmaps) und der hoechste belegte Platz im Grafikspeicher
    int bildPlaetze = 0;
    int lightmapPlaetze = 0;
    int hoechstesBild = -1;
    int hoechsteLightmap = -1;
};
[[nodiscard]] SpielbildStand spielbildStand();
// rc609 P: die Spiegel- bzw. Portalsicht der Echtzeit-Ansicht (Pinsel des Editors, misc_portal_surface des Editors - live)
// ueber denselben Code wie Vorschau und Spielbild (bhed/portalsicht). false: keine.
[[nodiscard]] bool echtPortalSicht(const karte::Kamera& k, int breite, int hoehe, float sichtfeld, std::size_t geoStand, PortalSicht& aus);
// rc608 Teil 12, fuer den Bildvergleich im Selbsttest: feste Shaderzeit des Spielbilds in Sekunden (< 0: die Uhr).
void spielbildZeitFest(double sekunden);
// rc610 R2a: die Shaderzeit des Spielbilds in Sekunden (fest oder die Uhr) - auch fuer die Halme der Echtzeit-Ansicht
[[nodiscard]] double spielbildZeit();

// --- DXR (rc612): Schattenstrahlen als Schattenart des Echtzeit-Lichts (app_karte_dxr.cpp, karte_dxr.h) ---
// Der Menuepunkt (Build, bei den Schatten-Einstellungen): pruefbar, ausgegraut mit dem Grund im Tooltip, wenn es nicht geht.
void strahlenMenuePunkt();
// Die gewaehlte Schattenart: die Einstellung (Editor::echtLicht.schattenStrahlen); BHED_DXR=1 bzw. =0 uebersteuert sie fuer
// einen Lauf (Messung: derselbe Selbsttest einmal mit Schattenkarten, einmal mit Strahlen)
[[nodiscard]] bool strahlenGewaehlt();
// Warum es nicht geht, in der Programmsprache (leer: es geht)
[[nodiscard]] std::string strahlenGrundText();
// Fuer den Selbsttest und die Messung: die Kennzahlen von kartegpu::dxr::stand() und der Grund als Zahl (0 es geht, 1 nicht
// Direct3D 12, 2 kein DXR 1.1, 3 kein DXIL-Shader im Bau, 4 Fehler)
struct StrahlenStand {
    int grund = 0;
    std::size_t teile = 0;
    std::size_t dreiecke = 0;
    std::size_t filterTeile = 0;
    std::size_t gebaut = 0;
    std::size_t schnellGebaut = 0;
    std::size_t nachgezogen = 0;
    std::size_t szenen = 0;
    std::size_t bytes = 0;
    std::size_t strukturBytes = 0;
    std::size_t gebunden = 0;
};
[[nodiscard]] StrahlenStand strahlenStand();

}  // namespace bhed::gui::karteneditor

#endif
