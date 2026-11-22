// karte_gpu.h - Karten-Editor: Zeichnen ueber Direct3D 11.
//
// NRC zeichnet jede Ansicht mit OpenGL in ein eigenes FBO mit MSAA
// (xywindow.cpp:477-496, camwindow.cpp:1606-1623) und blendet es ein. Hier
// dasselbe mit Direct3D 11: je Ansicht ein Renderziel (mit Mehrfachabtastung,
// aufgeloest in eine Textur, die ImGui zeigt). Linien in Weltkoordinaten mit
// einer Matrix (Projektion x Modelview), Breite 1 oder breiter (glLineWidth:
// ueber einen Geometrie-Shader zu Rechtecken in Bildpunkten).
//
// Ohne Direct3D (OpenGL-Rueckfall der Oberflaeche) zeichnet die Oberflaeche
// dieselben Linien mit ImGui (verfuegbar() == false).
#ifndef BHED_GUI_KARTE_GPU_H
#define BHED_GUI_KARTE_GPU_H

#include "bhed/karte/xyansicht.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace bhed::gui::kartegpu {

[[nodiscard]] bool verfuegbar();

// Ein Linienpuffer auf der Grafikkarte (z. B. alle Pinselkanten einer
// Ansicht) - einmal fuellen, oft zeichnen.
class Puffer {
public:
    Puffer() = default;
    ~Puffer();
    Puffer(const Puffer&) = delete;
    Puffer& operator=(const Puffer&) = delete;
    void setzen(const std::vector<karte::Linie>& linien);
    [[nodiscard]] std::size_t anzahl() const { return m_anzahl; }

private:
    friend void zeichnen(const Puffer& p, const float* matrix, float breite);
    friend void zeichnen(const Puffer& p, const float* matrix, float breite, unsigned muster, int faktor);
    friend void zeichnenBereich(const Puffer& p, std::size_t erste, std::size_t anzahl, const float* matrix, float breite);
    void* m_vb = nullptr;      // ID3D11Buffer*
    std::size_t m_platz = 0;   // Linien, fuer die der Puffer Platz hat
    std::size_t m_anzahl = 0;
    unsigned m_stand = ~0U;    // render::texturStand() beim Anlegen
};

// In das Renderziel "kennung" zeichnen (anlegen bzw. neu anlegen bei anderer
// Groesse/MSAA). hinten: Loeschfarbe RGBA 0..1.
bool beginnen(int kennung, int breite, int hoehe, int msaa, const float* hinten, bool tiefe = false);
// matrix: 4x4 spaltenweise (wie OpenGL: Clip = M * Welt).
void zeichnen(const Puffer& p, const float* matrix, float breite);
// TEMPO5: nur die Linien erste .. erste + anzahl - 1 (derselbe Zustand wie zeichnen; mehrere Bereiche nacheinander zeichnen dieselben
// Linien in derselben Folge wie ein Aufruf)
void zeichnenBereich(const Puffer& p, std::size_t erste, std::size_t anzahl, const float* matrix, float breite);
// Dasselbe mit glLineStipple( faktor, muster ) (RENDER_LINESTIPPLE, z. B.
// $XY_OVERLAY: Faktor 3, Muster 0xaaaa).
void zeichnen(const Puffer& p, const float* matrix, float breite, unsigned muster, int faktor);
// Einmal-Linien (Raster, Overlay) ueber einen gemeinsamen Puffer.
void zeichnen(const std::vector<karte::Linie>& linien, const float* matrix, float breite);
// Punkte wie GL_POINTS mit glPointSize( groesse ): ein Quadrat je Linie am
// Punkt "a" (b wird nicht gebraucht), ohne Tiefentest.
void punkte(const std::vector<karte::Linie>& punkte, const float* matrix, float groesse);
// XORRectangle::render (libs/gtkutil/xorrectangle.h): das Auswahlrechteck in
// Geraetekoordinaten (-1..1) - drei Fuellungen (additiv, Filter, Alpha) und
// der Rand. art: 0 auswaehlen, 1 abwaehlen, 2 umschalten (rect_t::EModifier).
void auswahlRechteck(float x0, float y0, float x1, float y1, int art);
// Aufloesen und die vorigen Renderziele wiederherstellen.
void beenden();
// Die Textur eines Renderziels fuer ImGui::Image (nullptr, wenn keine).
[[nodiscard]] void* textur(int kennung);
void freigeben();

// --- 3D (Kamera, camwindow.cpp Cam_Draw) ------------------------------------
//
// NRC zeichnet die Kamera mit der festen OpenGL-Pipeline: Zustaende aus
// renderstate.cpp (Tiefentest, Mischen, Wegschneiden mit glFrontFace(GL_CW),
// Alpha-Test, Licht aus Blickrichtung, glPolygonOffset fuer Linien im
// Polygonmodus GL_LINE, Strichelmuster). Hier dasselbe mit Shadern; die
// Tiefe ist D24 wie Qts FBO (GL_DEPTH_COMPONENT24).

// Ein Eckpunkt eines Dreiecks.
struct Punkt3 {
    float pos[3];
    float normale[3];
    float st[2];
    std::uint32_t farbe;
};
// Ein Linienende: extra.w = 1 - Kante eines Polygons im Linienmodus, extra.xyz
// ein weiterer Punkt der Flaeche (Wegschneiden, Polygon-Versatz); extra.w = 0
// - GL_LINES, extra.xyz die beim Zeichnen geltende Normale.
struct LinienPunkt {
    float pos[3];
    std::uint32_t farbe;
    float extra[4];
};

// Ein Puffer auf der Grafikkarte (Dreiecke oder Linien), einmal fuellen.
class Puffer3 {
public:
    Puffer3() = default;
    ~Puffer3();
    Puffer3(const Puffer3&) = delete;
    Puffer3& operator=(const Puffer3&) = delete;
    void setzen(const void* daten, std::size_t bytes);
    // TEMPO Teil 3: einen Bereich ersetzen (ab Byte `ab`, im vorhandenen Puffer); false, wenn der Puffer fehlt oder zu klein ist
    bool teilSetzen(std::size_t ab, const void* daten, std::size_t bytes);
    [[nodiscard]] bool gueltig() const;

private:
    friend struct Zugriff3;
    void* m_vb = nullptr;
    std::size_t m_platz = 0;
    unsigned m_stand = ~0U;
};

enum class TiefenTest { Aus, Kleiner, KleinerGleich, Groesser, Gleich };   // GL_LESS, GL_LEQUAL, GL_GREATER, GL_EQUAL (NEBEL3: RB_FogPass)
// SRC_ALPHA/ONE_MINUS_SRC_ALPHA, ONE/ONE; Spiel: mischQuelle/mischZiel (Stufe 9c); NurTiefe: keine Farbe (rc608 Teil 11)
enum class Mischen { Aus, Alpha, Additiv, Spiel, NurTiefe };
struct Zustand3 {
    const float* matrix = nullptr;      // projection * modelview (spaltenweise)
    float farbe[4]{1, 1, 1, 1};         // glColor (mal Eckenfarbe)
    bool licht = false;                 // RENDER_LIGHTING
    float vpn[3]{0, 0, 1};              // Lichtrichtung (Blick zurueck)
    void* bild = nullptr;               // RENDER_TEXTURE (GL_MODULATE)
    void* himmel = nullptr;             // Skybox-Wuerfel (skybox_fp.glsl)
    float auge[3]{0, 0, 0};             // u_view_origin, Wegschneiden der Linien
    int alphaFunktion = 0;              // 0 immer, 1 gleich, 2 kleiner, 3 groesser, 4 kleiner gleich, 5 groesser gleich
    float alphaRef = 0;
    TiefenTest tiefe = TiefenTest::Kleiner;
    bool tiefeSchreiben = true;
    bool wegschneiden = true;           // RENDER_CULLFACE
    Mischen mischen = Mischen::Aus;
    bool versatz = false;               // RENDER_OFFSETLINE
    float versatzFaktor = -1;           // glPolygonOffset(-1, 1)
    float versatzEinheiten = 1;
    unsigned muster = 0;                // RENDER_LINESTIPPLE: Muster (0 = aus)
    int musterFaktor = 1;
    float breite = 1;                   // glLineWidth (nur Linien)
    // RENDER_FOG mit GL_EXP (prtview, Stufe 3 Punkt 5): rgb die Farbe, a die
    // Dichte (0 = aus); f = exp(-Dichte * Abstand), Abstand = -z im Auge (= w).
    float nebel[4]{0, 0, 0, 0};
    // Stufe 7: Echtzeit-Licht (lichtSetzen) statt des Lichts aus Blickrichtung
    bool echtLicht = false;
    // Stufe 9c: blendFunc der ersten Stufe wie im Spiel (ShaderSkript: 1 ONE, 2 ZERO,
    // 3 SRC_ALPHA, 4 ONE_MINUS_SRC_ALPHA, 5 DST_COLOR, 6 ONE_MINUS_DST_COLOR,
    // 7 SRC_COLOR, 8 ONE_MINUS_SRC_COLOR, 9 DST_ALPHA, 10 ONE_MINUS_DST_ALPHA)
    int mischQuelle = 0;
    int mischZiel = 0;
    // Stufe 9d: eine Nebelflaeche (Shader mit fogParms ohne Stufe): nur RB_FogPass mit FP_LE - die
    // Farbe des Nebels, an dessen Rand die Stelle liegt, mit seiner Dichte (nur mit echtLicht)
    bool nebelNur = false;
    // NEBEL2 Punkt D: q3map_noFog - die Flaeche hat im Spiel keinen Nebel (q3map2 FogDrawSurfaces: fogNum -1)
    bool keinNebel = false;
    // NEBEL2 Punkt C: adjustColorsForFog einer gemischten Stufe (bhed::NebelAnpassung: 1 Farbe, 2 Alpha, 3 beides; 0 keine) - mit
    // echtLicht aus und Nebel in der Karte zeichnet die Echtzeit-Ansicht sie mit 1 - R_FogFactor je Ecke
    int nebelAnpassung = 0;
    // NEBEL2 Punkt E: alle Ecken in diesem Nebel (s und t je Ecke wie im Spiel, auch ausserhalb des Pinsels) - eine Dreiecksflaeche, die
    // q3map2 nicht teilt, und das Stueck eines Patches im Nebel; -1: der Nebel am Ort (nebelFuer)
    int nebelZwang = -1;
    // NEBEL3 Punkt 4: ein Shader mit weiteren Stufen im Echtzeit-Licht - RB_FogPass kommt im Spiel nach ALLEN Stufen
    // (RB_StageIteratorGeneric, tr_shade.cpp:2130-2154 OpenJK). nebelSpaeter: die Grundstufe (echtLicht) mischt den Nebel der
    // Pinsel nicht selbst; nebelNach (mit echtLicht): nur der Nebeldurchgang ueber die fertige Flaeche (FP_EQUAL: Mischen::Alpha,
    // TiefenTest::Gleich, ohne Tiefe zu schreiben). glNebelStufe: eine weitere Stufe im globalen Nebel mit r_drawfog 2 bekommt
    // den GL-Nebel mit der Farbe nach mGLFogColorOverride (1 die Nebelfarbe, 2 schwarz, 3 weiss; 0 keinen)
    bool nebelSpaeter = false;
    bool nebelNach = false;
    int glNebelStufe = 0;
    // Stufe 9d: misc_skyportal - eine Himmelsflaeche zeigt dieses Bild an derselben Bildstelle
    void* himmelPortal = nullptr;
    // MR9 Punkt 4: das Bild mit GL_CLAMP (clampMap dessen, der es im Spiel zuerst geladen hat, R_CreateImage tr_image.cpp:1040-1053)
    // statt GL_REPEAT - derselbe Filter wie abtasterSetzen, nur an den Raendern geklemmt
    bool klammern = false;
    // rc608 Teil 11: Flaeche ohne Lightmap (C_VERTEXLIT) - das Mindestlicht ist minimumEcken (_minvertexlight)
    bool eckLicht = false;
    // rc609 P: Spiegel und Portalkamera (bhed/portalsicht). schnitt: portalPlane als (n, -d), behalten wird n.p - d >= 0
    // ((0 0 0 1): aus); wicklungUmkehren: die Spiegelsicht dreht die Wicklung um; portalWeite > 0: alphaGen portal
    // (RB_CalcAlphaFromPortal) mit diesem portalRange.
    float schnitt[4]{0, 0, 0, 1};
    bool wicklungUmkehren = false;
    float portalWeite = 0;
    // rc610 R2a: Halme (surfaceSprites) im Echtzeit-Licht - vom Licht nur der blaue Anteil, grau (die Engine nimmt die blaue
    // Eckenfarbe, tr_surfacesprites.cpp:649)
    bool grauLicht = false;
    // p_render: Koordinaten der Stufe (ComputeTexCoords, tr_shade.cpp): tcGen 0 base, 1 environment (RB_CalcEnvironmentTexCoords),
    // 2 vector (tcGenVec s, t); danach die tcMod-Kette je Schritt (FIX4 P33, gpu::tcKette/tcKetteLegen): vorn tcM0, tcO01,
    // hinten tcM1..3, tcO23, tcArt
    int tcGen = 0;
    float tcGenVec[6]{0, 0, 0, 0, 0, 0};
    float tcVorn[8]{0, 0, 0, 0, 0, 0, 0, 0};
    float tcHinten[20]{};
    // TESTER1811: > 0 - die Wolkenstufe eines Himmelsshaders (RB_StageIteratorSky: R_BuildCloudData, tr_sky.cpp): `bild` an den
    // Koordinaten der Wolkenkuppel aus der Blickrichtung des Bildpunkts (R_InitSkyTexCoords), darauf die tcMod-Kette; unter dem
    // Horizont nichts (FillCloudBox). Der Wert ist cloudHeight (skyParms) durch radiusWorld (bhed::himmelWolkenRadius).
    float wolkenHoehe = 0;
    // TESTER1811: ein Teil, das sich bewegt (func_bobbing ...): `matrix` traegt seine Lage, das Echtzeit-Licht rechnet weiter am Ort
    // der Ruhelage (die Lightmap wandert im Spiel mit dem Teil). Die Lichter kommen dann nicht aus der Kachel und Tiefenstufe des
    // Bildpunkts (er steht woanders im Bild), sondern aus der ganzen Lichtliste des Bilds.
    bool alleLichter = false;
    // ... und sein Kasten an diesem Platz (mins, maxs): der Zeichner nimmt aus der Lichtliste nur die Lichter, deren Huelle ihn
    // trifft (je Zeichenaufruf eine Maske) - sonst liefe je Bildpunkt die ganze Liste
    float lichtKasten[6]{0, 0, 0, 0, 0, 0};
    // ECHTGLOW: alphaGen lightingSpecular auf der Welt - das Alpha je Ecke aus RB_CalcSpecularAlpha (tr_shade_calc.cpp:1044-1099
    // OpenJK, MD9 :993-1043): Licht vom festen lightOrigin (-960 1980 96), gespiegelt an der Normale, gegen den Blick vom Auge
    bool glanz = false;
};
// Punkte wie punkte(), aber mit Tiefentest gegen die Tiefe der Kamera (fuer
// $DEEPPOINT: erst die verdeckten mit GL_GREATER, dann die sichtbaren).
void punkte(const std::vector<karte::Linie>& punkte, const float* matrix, float groesse, TiefenTest test);
// In das Renderziel mit Tiefe zeichnen (beginnen(..., true) vorher).
void dreiecke(const Puffer3& p, std::size_t erstes, std::size_t anzahl, const Zustand3& z);
void linien(const Puffer3& p, std::size_t erstes, std::size_t anzahl, const Zustand3& z);
void dreiecke(const std::vector<Punkt3>& p, const Zustand3& z);
void dreiecke(const Punkt3* p, std::size_t anzahl, const Zustand3& z);   // ECHTFX: dasselbe aus einem Speicherbereich
void linien(const std::vector<LinienPunkt>& p, const Zustand3& z);
// ECHTFX: die Einmal-Puffer von dreiecke()/linien() mit std::vector seit dem Start - Aufrufe, geschriebene Bytes und wie oft
// (und wie viele Bytes) ein Map(WRITE_DISCARD) dabei verworfen hat. Haengt nicht an der Last des Rechners (Selbsttest).
struct EinmalZahlen {
    std::uint64_t aufrufe = 0;
    std::uint64_t geschrieben = 0;
    std::uint64_t verworfen = 0;
    std::uint64_t verworfenBytes = 0;
    // ... und der Einmal-Puffer der 2D-Ansichten (zeichnen()/punkte() mit std::vector, auswahlRechteck)
    std::uint64_t aufrufe2d = 0;
    std::uint64_t geschrieben2d = 0;
    std::uint64_t verworfen2d = 0;
    std::uint64_t verworfen2dBytes = 0;
};
[[nodiscard]] EinmalZahlen einmalZahlen();
// BILDSPEICHER: die Konstanten der Zeichenaufrufe (cb3) - hochgeladen (Map(WRITE_DISCARD)) bzw. gleich wie die zuletzt hochgeladenen
// (nicht noch einmal hochgeladen). Selbsttest: konstantenImmerHochladen(true) laedt wie bis BILDSPEICHER bei jedem Aufruf hoch
// (Vergleich im selben Lauf: dasselbe Bild).
struct KonstantenZahlen {
    std::uint64_t hochgeladen = 0;
    std::uint64_t gleich = 0;
};
[[nodiscard]] KonstantenZahlen konstantenZahlen();
void konstantenImmerHochladen(bool an);

// Bilder: 2D mit Mipmaps (GL_LINEAR_MIPMAP_LINEAR, anisotrop, GL_REPEAT) und
// Wuerfel (6 gleich grosse Seiten +X -X +Y -Y +Z -Z, GL_LINEAR, GL_CLAMP).
// Das Ergebnis gilt, solange geraetStand() gleich bleibt.
// mipStufe: GL_TEXTURE_BASE_LEVEL ("Texture Quality"), als MostDetailedMip
[[nodiscard]] void* bildAnlegen(const unsigned char* rgba, int breite, int hoehe, int mipStufe = 0);
// Die Mip-Stufen von bildAnlegen selbst rechnen wie das Spiel (R_MipMap, tr_image.cpp:466 - TextureSet::Tex::buildMips) statt
// mit ID3D11DeviceContext::GenerateMips. Dessen Regel legt der Treiber fest: bei Groessen, die keine Zweierpotenz sind, weichen
// Direct3D 11 und Direct3D 12 um 1-2/255 voneinander ab (Selbsttest grafik, Bild grafik_mipstufen). Selbst gerechnet sind die
// Stufen unter beiden gleich. VORGABE AN seit rc612 (Entscheidung shank 11.11.: "wie im Spiel", fuer beide Schnittstellen);
// die Stufen des Treibers mit der Editor-Einstellung "BhedMipsLikeGame" = 0 (behaved.cfg: karte=BhedMipsLikeGame=0) oder
// BHED_KARTE_MIPS=treiber.
void mipsWieSpiel(bool an);
[[nodiscard]] bool mipsWieSpiel();
// TEMPO6: bildAnlegen mit mipsWieSpiel aus fertigen Stufen (Stufe 0 und die von TextureSet::Tex::buildMips) - das Bildlager rechnet sie im
// Arbeitsfaden; dieselbe Textur wie bildAnlegen(rgba, breite, hoehe, mipStufe).
[[nodiscard]] void* bildAnlegenStufen(const unsigned char* const* stufen, const int* breiten, const int* hoehen, int anzahl, int mipStufe);
// MR7 P40: ein Bild mit fertigen Mip-Stufen (Echtzeit-Licht unter JKA/JK2-Regeln: die Stufen wie Upload32), ohne Gamma und
// Basisstufe des Editors - wie die Vorschau (gpumap ladeMitStufen).
// MR8 Punkt 2 (Selbsttest): die Ressource hinter einem Bild (Adresse), nullptr ohne Bild.
[[nodiscard]] const void* bildRessource(void* bild);
[[nodiscard]] void* bildStufenAnlegen(const unsigned char* const* stufen, const int* breiten, const int* hoehen, int anzahl);
// SetTexParameters / SetTexAnisotropy (textures.cpp:89-128): der Abtaster der Texturen
void abtasterSetzen(int modus, bool anisotropie);
// Fuer Bilder, die ImGui zeichnet (Texturbrowser): ab hier ohne Mischen
// (glDisable( GL_BLEND )), bis ImDrawCallback_ResetRenderState kommt.
// dl ist eine ImDrawList*.
void ohneMischen(void* dl);
[[nodiscard]] void* wuerfelAnlegen(const unsigned char* const seiten[6], int groesse);
// Freigeben erst nach dem laufenden Bild: ImGuis Zeichenlisten dieses Bildes
// koennen das Bild noch nennen (RefreshShaders aus dem Menue oder einem
// Schritt nach dem Zeichnen - Lauf k11e: Absturz 0x87D). aufraeumen() gibt
// die Bilder frueherer Bilder frei (zu Beginn jedes Editor-Bildes).
void bildFreigeben(void* bild);
void aufraeumen();
[[nodiscard]] unsigned geraetStand();
// --- Stufe 7/9c: Echtzeit-Licht (eigene Funktion, Vorschau) ----------------
//
// Die Grafikkarte rechnet das direkte Licht je Bildpunkt mit den Formeln von
// q3map2 (bhed/karte/echtlicht.h). Stufe 9c: die Lichter des Bilds in einem
// Puffer, je Kachel (kKachel Bildpunkte) eine Bitmaske der Lichter, deren
// Huelle die Kachel trifft; Flaechenlichter mit ihren Ecken (Formfaktor).
// rc610 LICHT1: ohne Grenze je Bild - die Sonnen vorn, dann die Lichter nach der
// Tiefe ihres Mittelpunkts; je Tiefenstufe (kZbins, exponentiell ab kZbinNah) der
// Bereich der Lichter, deren Huelle die Stufe trifft (z-binning): ein Bildpunkt
// prueft nur die Lichter seiner Kachel UND seiner Tiefe.
// Schatten: Schattenwuerfel im Atlas (bhed/schattenatlas.h, je Licht einer,
// behalten, bis sich in seiner Huelle etwas aendert), die Sonne in zwei Kaskaden
// (ganze Karte, um die Kamera) und die Sonnen von q3map_skyLight je eine Karte; der
// Strahl zur Sonne endet am Himmel wie in q3map2 (Himmelstiefe S, darunter die
// Verdecker O).
inline constexpr int kHimmelSonnenMax = 16;    // Sonnen mit eigener Karte (1024 x 1024)
inline constexpr int kKaskadeGroesse = 2048;   // Bildpunkte je Seite einer Sonnenkaskade
inline constexpr int kKachel = 32;             // Bildpunkte je Kachel der Lichtliste
inline constexpr int kZbins = 128;             // rc610 LICHT1: Tiefenstufen der Lichtliste
inline constexpr float kZbinNah = 8.0F;        //   ... die erste endet hier (Einheiten vor dem Auge)
inline constexpr float kZbinJeOktave = 128.0F / 13.0F;   //   ... je Verdopplung der Tiefe (bis 8 * 2^13 = 65536)
// Die Tiefenstufe einer Tiefe (wie der Shader)
[[nodiscard]] inline int zbinFuer(float tiefe) {
    const float t = tiefe > kZbinNah ? tiefe : kZbinNah;
    const int b = static_cast<int>(std::floor(std::log2(t / kZbinNah) * kZbinJeOktave));
    return b < 0 ? 0 : (b >= kZbins ? kZbins - 1 : b);
}
struct LichtGpu {
    float pos[4];        // xyz Ursprung, w photons
    float farbe[4];      // rgb, a Art (0 Punkt, 1 Spot, 2 Sonne, 3 Flaeche)
    float richtung[4];   // xyz Spot-/Flaechennormale bzw. zur Sonne, w radiusByDist
    float werte[4];      // x linear, y Winkel, z fade, w Huelle
    float mehr[4];       // x Schatten: Wuerfel im Atlas ((Seite * 64 + Ecke x / 64) * 64 + Ecke y / 64) >= 0, Sonne: Himmelskarte >= 0 oder -3 Kaskaden; -1 ohne; y Weite; z angleScale; w extraDist
    float flaeche[4];    // x add, y zweiseitig, z erste Ecke, w Eckenzahl (0: Naeherung ohne Ecken)
    float zusatz[4];     // x 1 negativ, y Flaeche (Flaechenlicht), z Radius des Stuecks, w Groesse des Wuerfels
};
// Ein Teil der Schattengeometrie (Punkt3-Ecken): art 0 deckende Dreiecke
// (Strahlen aller Lichter), 1 nur Volumen (strukturelle deckende Pinsel, die
// q3map2 als feste Blaetter sieht: Punkt- und Flaechenlichter), 2 Himmel (die
// Himmelstiefe der Sonne), 3 alphashadow (mit Alpha-Test des Bilds).
struct SchattenTeil {
    const Puffer3* puffer = nullptr;
    std::size_t erstes = 0;
    std::size_t anzahl = 0;
    int art = 0;
    void* bild = nullptr;        // art 3
    int himmel = -1;             // TESTER2111, art 2: die Nummer des Himmels (skyIndex), -1 ein Himmel ohne Sonne und Himmelslicht
    float mn[3]{0, 0, 0};        // Grenzen (Ausschnitt je Licht)
    float mx[3]{0, 0, 0};
};
[[nodiscard]] bool echtLichtVerfuegbar();
// Lichter (erst `sonnen` Sonnen, dann nach Tiefe), Ecken der Flaechenlichter (xyz je Ecke), die Kachelmasken (worte je
// Kachel, kachelnX * kachelnY Kacheln), je Tiefenstufe der Bereich [von, bis) der Lichter (2 * kZbins Werte), Umgebung
// und Minimum (rgb).
void lichtSetzen(const std::vector<LichtGpu>& lichter, int sonnen, const std::vector<float>& ecken, const std::vector<std::uint32_t>& kacheln,
                 int kachelnX, int kachelnY, int worte, const std::vector<std::uint32_t>& zbins, const float* umgebung, const float* minimum,
                 const float* minimumEcken);
// rc610 LICHT1: der Atlas der Schattenwuerfel mit so vielen Seiten (bhed/schattenatlas.h; was in den bleibenden
// Seiten schon gerechnet ist, bleibt). Vor beginnen(). false: kein Grafikspeicher.
bool schattenAtlasSeiten(int seiten);
[[nodiscard]] std::size_t schattenAtlasBytes();
// Den Schattenwuerfel `wuerfel` der Seite `seite` (Groesse `groesse`) fuer ein Licht an pos (Weite = Huelle) aus den
// Teilen der Arten 0 bis 4 rendern. Vor beginnen().
bool schattenWuerfel(int seite, int wuerfel, int groesse, const float* pos, float weite, const std::vector<SchattenTeil>& teile);
// Das Budget des Grafikspeichers (DXGI, lokal; 0: unbekannt)
[[nodiscard]] std::size_t grafikBudget();
// Eine Sonnenkaskade (0: ganze Karte, 1: um die Kamera): richtung zur Sonne,
// Kasten um mitte mit halb (quer) und tiefe (laengs).
bool sonnenKaskade(int stufe, const float* richtung, const float* mitte, float halb, float tiefe, const std::vector<SchattenTeil>& teile);
// Die Karte einer Sonne aus q3map_skyLight (Schicht < kHimmelSonnenMax), ganze Karte.
bool himmelsSonne(int schicht, const float* richtung, const float* mitte, float halb, float tiefe, const std::vector<SchattenTeil>& teile);
void sonnenSchattenAus();
// Stufe 9d: Nebel wie im Spiel (RB_FogPass, RB_CalcFogTexCoords, R_FogFactor) in der Echtzeit-Ansicht:
// je Bildpunkt der erste Nebel, dessen Pinsel die Stelle enthaelt (q3map2 schneidet die Flaechen an
// den Seiten des Nebelpinsels), sonst der globale. Je Nebel: farbe rgb + w tcScale, flaeche (t =
// dot(p, xyz) + w), info x erste Ebene, y Zahl der Ebenen (0 global), z mit Flaeche, w eye_t.
inline constexpr int kNebelMax = 16;
inline constexpr int kNebelEbenenMax = 128;
struct NebelEcht {
    float farbe[4];
    float flaeche[4];
    float info[4];
};
// vorn: xyz Blickrichtung, w dot(Auge, vorn); ebenen je vier (Normale nach aussen, Abstand). NEBEL2: drawfog wie r_drawfog im Spiel
// (0 kein Nebeldurchgang, 1 RB_FogPass, 2 der globale als GL-Nebel GL_EXP2 mit glDichte = logtestExp2 / depthForOpaque).
// NEBEL3 Punkt 5: glLinear (drei Werte aus gpu::glNebelLinear, nullptr: ohne) - mit dem worldspawn-Schluessel linFogStart ist der
// GL-Nebel GL_LINEAR statt GL_EXP2
void nebelSetzen(const std::vector<NebelEcht>& nebel, const std::vector<float>& ebenen, int global, const float* vorn, int drawfog = 1,
                 float glDichte = 0.0F, const float* glLinear = nullptr);
// NEBEL613: die Karte hat Nebel - die Echtzeit-Ansicht zeichnet mit der Fassung der Shader mit s und t je Ecke (NEBEL_ECKE); ohne
// Nebel mit der ohne (dasselbe Bild, ohne das Interpolat)
[[nodiscard]] bool nebelJeEcke();

// Schnell-Backen (Stufe 7 Punkt 5b): die gebauten Flaechen einer .bsp mit ihren
// echten Lightmaps. Ecke wie bhed::BspVertex (xyz, st, Lightmap-st, Normale, Farbe).
struct GebackenPunkt {
    float pos[3];
    float st[2];
    float lm[2];
    float normale[3];
    std::uint32_t farbe;
};
class GebackenNetz {
public:
    GebackenNetz() = default;
    ~GebackenNetz();
    GebackenNetz(const GebackenNetz&) = delete;
    GebackenNetz& operator=(const GebackenNetz&) = delete;
    bool setzen(const std::vector<GebackenPunkt>& punkte, const std::vector<std::uint32_t>& indizes);
    void leeren();
    [[nodiscard]] bool gueltig() const;

private:
    friend struct ZugriffGebacken;
    void* m_vb = nullptr;
    void* m_ib = nullptr;
    unsigned m_stand = ~0U;
};
// Eine 128x128-Lightmap (RGB) als Bild ohne Mipmaps; mit bildFreigeben freigeben.
[[nodiscard]] void* lightmapAnlegen(const std::uint8_t* rgb, int breite, int hoehe);
// Einen Bereich zeichnen: Textur (z.bild) mal Lightmap (nullptr: die Eckfarbe,
// LIGHTMAP_BY_VERTEX) mal gpu::kSpielLightmapFaktor, Zustand wie dreiecke().
void gebackenZeichnen(const GebackenNetz& netz, std::uint32_t erster, std::uint32_t anzahl, void* lightmap, const Zustand3& z);

// rc608 Teil 11: ein fertiges Bild gleicher Groesse (das Spielbild aus gpu::, eine ID3D11ShaderResourceView*)
// ins laufende Ziel legen - ohne Tiefe; die Tiefe kommt danach mit Mischen::NurTiefe.
void bildUnterlegen(void* srv);
// rc610 R3: das Gluehen im Echtzeit-Licht wie RB_DrawSurfs (tr_backend.cpp:1335-1389). gluehenBeginnen: ab hier zeichnen
// dreiecke() usw. in einen schwarzen Puffer gleicher Groesse mit der Tiefe des laufenden Ziels (false: kein Ziel mit Tiefe);
// gluehenVoll: zurueck ins Ziel, der Puffer aufgeloest als ID3D11ShaderResourceView* (zum Weichzeichnen, gpu::gluehenWeichzeichnen);
// gluehenAuflegen: das weiche Bild ueber das Ziel (RB_DrawGlowOverlay; soft = r_DynamicGlowSoft).
[[nodiscard]] bool gluehenBeginnen();
[[nodiscard]] void* gluehenVoll(int& breite, int& hoehe);
void gluehenAuflegen(void* weich, bool soft);
// NEBEL3 Punkt 1: r_gammaShaders von Movie Duels im Echtzeit-Licht (md9 code/rd-vanilla: Vorgabe "1" tr_init.cpp:1720;
// RB_GammaCorrectRender tr_backend.cpp:1650-1727, am Ende des Bilds in RB_SwapBuffers :1749-1753). Das laufende Ziel wird in eine
// Kopie aufgeloest (glCopyTexImage2D aus dem Bildpuffer) und ueber das ganze Ziel durch die Tabelle gezeichnet
// (gpu::spielGammaLadenPixelShaderHlsl - dieselbe Rechnung wie gpu::spielGammaAnwenden von Vorschau und Spielbild), nur die Farbe
// (glColorMask ohne Alpha), ohne Tiefe. Nach der Szene und dem Gluehen, vor Auswahl, Griffen und Linien des Editors.
void spielGammaAnwenden();
// Fuer den Selbsttest: die Kopie des Bilds VOR der Tabelle (ID3D11ShaderResourceView* fuer texturLesen), wenn der Durchgang im
// letzten Bild dieses Ziels lief; sonst nullptr.
[[nodiscard]] void* spielGammaVorher(int kennung);
// Fuer den Selbsttest: ein Bildpunkt des aufgeloesten Renderziels.
bool pixel(int kennung, int x, int y, unsigned char rgba[4]);
// Stufe 9c: das ganze Bild (RGBA, Zeilen von oben) fuer die Lichtmessung.
bool bildLesen(int kennung, std::vector<unsigned char>& rgba, int& breite, int& hoehe);
// MR7 P40 (Selbsttest): eine Mip-Stufe eines Bilds aus bildAnlegen (RGBA, Zeilen von oben); stufen: wie viele es hat.
bool texturLesen(void* srv, int stufe, std::vector<unsigned char>& rgba, int& breite, int& hoehe, int& stufen);
// Fuer den Selbsttest: die Abtastungen (MSAA) des Renderziels, 0 ohne Ziel.
[[nodiscard]] int abtastungen(int kennung);

}  // namespace bhed::gui::kartegpu

#endif
