// grasflaechen.h - surfaceSprites wie im Spiel (rc604)
//
// Gras, Buesche, Blumen, Ranken und Regenspritzer auf den Flaechen einer
// Karte. Im Spiel steht dafuer in einer Shaderstufe
//
//     surfaceSprites <vertical|oriented|effect|flattened> <breite> <hoehe>
//                    <dichte> <fadedist>
//     ssFademax / ssFadescale / ssVariance / ssWind / ssWindIdle / ssHangdown
//     ssFaceup / ssAnyangle / ssVertskew / ssFXDuration / ssFXGrow
//     ssFXAlphaRange / ssFXWeather
//
// Die Engine zeichnet diese Stufe NICHT als Schicht auf die Flaeche
// (tr_shade.cpp:1888 MD: "We check for surfacesprites AFTER drawing
// everything else" - continue), sondern nach allen anderen Stufen viele
// kleine Vierecke darauf (tr_shade.cpp:2147 MD -> RB_DrawSurfaceSprites,
// tr_surfacesprites.cpp:1440). Jedes Dreieck der Flaeche bekommt seine
// Bilder an Stellen, die NUR von seinen Ecken abhaengen (randomindex aus der
// Summe der Koordinaten, randomchart) - an derselben Stelle stehen also im
// Spiel und hier dieselben Halme.
//
// Hier steht die Rechnung ohne GPU: aus Dreieck, Shaderstufe und Sicht die
// Vierecke, die SQuickSprite.Add (tr_quicksprite.cpp) bekaeme.
// Zeilenangaben: tr_surfacesprites.cpp aus OpenJK code/rd-vanilla (Movie
// Duels' rd-vanilla ist dieselbe Datei mit umbenannten Variablen).
#pragma once

#include "bhed/shaderscript.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace bhed::gras {

// randomchart, tr_surfacesprites.cpp:41.
extern const float kZufall[256];

// Q_rsqrt (q_math.c) - die schnelle Wurzel der Engine, mit ihrem Fehler.
[[nodiscard]] float qRsqrt(float zahl) noexcept;

// Float nach byte wie MSVC: erst nach int abschneiden, dann die unteren
// acht Bit ((byte)(v1[0]+v1[1]+...), tr_surfacesprites.cpp:725).
[[nodiscard]] std::uint8_t alsByte(float v) noexcept;

// Eine Ecke von tess: input->xyz, input->normal[2] und
// input->vertexColors[..][2] (die BLAUE Farbe ist das Licht, :649).
struct Ecke {
    float xyz[3]{};
    float normalZ = 0.0F;
    float licht = 255.0F;
};

// GRAS Teil 3: eine Welle durchs Gras (grassWave_t, tr_surfacesprites.cpp:497-505 MD9) - Machtstoss (0), -ziehen (1),
// Repulse (2), aus dem Befehl grass_wave der cgame (CG_GrassForceWave, cg_players.cpp:5141-5183 MD9).
struct Welle {
    int zeit = 0;            // cg.time beim Start
    float ort[3]{};
    float richtung[2]{};     // waagerecht, Laenge 1
    int typ = 0;             // 0 Stoss (Kegel, weg), 1 Ziehen (Kegel, hin), 2 Repulse (rundum, weg)
    float reichweite = 0.0F;
    float alter = 0.0F;      // Sekunden seit dem Start, in diesem Bild
};

// Sicht und Wind eines Bildes - die globalen Werte von
// R_SurfaceSpriteFrameUpdate (:106) und RB_DrawSurfaceSprites (:1471).
struct Rahmen {
    float auge[3]{};               // ssViewOrigin = viewParms.ori.origin
    float links[3]{0.0F, 1.0F, 0.0F};   // ssViewRight = ori.axis[1] - zeigt nach LINKS
    float oben[3]{0.0F, 0.0F, 1.0F};    // ssViewUp = ori.axis[2]
    float reichweite = 1.0F;       // rangescalefactor (:96)
    int zeitMs = 0;                // tr.refdef.time
    float windTempo = 0.0F;        // curWindSpeed
    float grasWind[3]{};           // curWindGrassDir
    float blasWind[3]{};           // curWindBlowVect
    float wetter = 0.0F;           // curWeatherAmount
    // Von rahmenFertig gesetzt: ssfwdvector und ssrightvectors[4].
    float vorn[3]{};
    float rechts[4][3]{};
    // GRAS (21.11.2026): RB_GrassBend, nur Movie Duels (tr_surfacesprites.cpp:820-913 MD9). wiegen = r_grassWind
    // (Vorgabe 1, 0: aus wie OpenJK), druck = r_grassPush (Vorgabe 1). druecker: die Figuren, die DIESE Flaeche
    // erreichen koennen (RB_GrassLocalPushers :766-800, je x y z Radius), in der Reihenfolge von grass_pushers - nur fuer
    // Flaechen der Welt (backEnd.currentEntity == &tr.worldEntity, :770).
    float wiegen = 0.0F;
    float druck = 0.0F;
    const float (*druecker)[4] = nullptr;
    int drueckerZahl = 0;
    // GRAS Teil 3: die Wellen, die DIESE Flaeche erreichen (grass_local_waves, :802-817), und r_grassForceWave (Vorgabe 1).
    const Welle* const* wellen = nullptr;
    int wellenZahl = 0;
    float wellenStaerke = 0.0F;
};

// RB_GrassGatherPushers (:688-764 MD9): GRASS_MAX_PUSHERS 32, GRASS_PUSH_RADIUS 32, GRASS_PUSH_RANGE 2048.
inline constexpr int kDrueckerMax = 32;
// Eine Figur des Bildes in der Reihenfolge von refdef.entities: Ursprung des refEntity (ent->e.origin) und
// modelScale[0]. Haengt sie an `liste` (hoechstens kDrueckerMax, die naechsten an der Kamera) wie die Schleife :709-763;
// abstaende ist der Begleitspeicher dists[].
void drueckerDazu(const float ursprung[3], float skalaX, const float auge[3], float pushRadius, float liste[kDrueckerMax][4],
                  float abstaende[kDrueckerMax], int& zahl) noexcept;
// RB_GrassLocalPushers (:785-796): reicht die Figur p (x y z Radius) an die Flaeche mit dem Kasten mins/maxs heran?
[[nodiscard]] bool drueckerErreicht(const float p[4], const float mins[3], const float maxs[3]) noexcept;
// RB_GrassBend (:820-913): bewegt die Spitze loc2 eines Halms (Wiegen, Wellen, Figuren).
void grasBiegen(const float loc[3], float loc2[3], float height, int hangdown, const Rahmen& r) noexcept;

// --- GRAS Teil 3: Wellen (tr_surfacesprites.cpp:491-686 MD9) -----------------
inline constexpr int kWellenMax = 4;   // GRASS_MAX_WAVES
struct WellenStand {
    Welle wellen[kWellenMax];          // grass_waves
    int zahl = 0;                      // grass_num_waves
};
// R_GrassAddWave (:515-558) fuer die Typen 0-2 (3 ist das Schneiden).
void welleDazu(WellenStand& s, int zeit, const float ort[3], const float richtung[2], int typ, float reichweite) noexcept;
// RB_GrassGatherWaves (:561-587) ohne den Schutz "einmal je Bild": wirft fertige Wellen hinaus (auch solche von nach
// jetzt + 250 ms), setzt das Alter der uebrigen.
void wellenSammeln(WellenStand& s, int jetzt) noexcept;
// RB_GrassLocalPushers (:802-817): erreicht die Welle die Flaeche mit dem Kasten mins/maxs?
[[nodiscard]] bool welleErreicht(const Welle& w, const float mins[3], const float maxs[3]) noexcept;
// Der Befehl der cgame (cg_players.cpp:5181-5182 MD9): "grass_wave %d %.0f %.0f %.0f %.3f %.3f %d %.0f" und zurueck mit
// atoi/atof (R_GrassWave_f, tr_init.cpp:1643-1651) - dieselben Rundungen wie im Spiel.
struct WellenBefehl {
    int zeit = 0;
    float ort[3]{};
    float richtung[2]{};
    int typ = 0;
    float reichweite = 0.0F;
};
[[nodiscard]] WellenBefehl wellenBefehl(int cgZeit, const float lerpOrigin[3], const float fwd[3], int typ, float reichweite);
// Ein Ereignis der Szene: CG_GrassForceWave sah in dem Clientbild `zeit` einen Stoss, ein Ziehen oder einen Repulse
// beginnen. Der Befehl wird im naechsten Bild ausgefuehrt (Cbuf_Execute vor dem Zeichnen).
struct WellenEreignis {
    WellenBefehl befehl;
    int ausgefuehrt = 0;   // Zeit des Bildes, in dem R_GrassAddWave laeuft
};
// Der Stand zur Zeit jetzt ohne Gedaechtnis: alle Ereignisse bis jetzt der Reihe nach (nach `ausgefuehrt`), dazwischen
// RB_GrassGatherWaves in jedem Clientbild (8 ms), solange Wellen laufen; am Ende das Sammeln bei jetzt.
[[nodiscard]] WellenStand wellenZu(const std::vector<WellenEreignis>& ereignisse, int jetzt);

// :163-183 - der waagerechte Blick nach vorn und die vier leicht
// gedrehten "rechts"-Vektoren der senkrechten Bilder.
void rahmenFertig(Rahmen& r) noexcept;

// :129-161 - rangescalefactor bei einem anderen Bildwinkel als dem ersten
// (fov_x waagerecht in Grad; standardFovX: der erste zwischen 50 und 135).
[[nodiscard]] float reichweiteFaktor(float fovX, float standardFovX) noexcept;

// :186-292 im eingeschwungenen Zustand: R_GetWindSpeed/R_GetWindVector
// (tr_WorldEffects.cpp:380/397) liefern den Wind der Wetterzonen;
// windTempo, grasWind und blasWind sind dann das, wogegen die Daempfung
// (r_windDampFactor) laeuft. Boeen (Q_flrand) gibt es nur bei Wind ab 50.
// Nur noch fuer windstille Sichten (Echtzeit-Licht des Karten-Editors) und Tests;
// das Spielbild nimmt WindVerlauf (unten).
void windSetzen(float tempo, const float richtung[3], Rahmen& r) noexcept;

// --- GRAS (21.11.2026): der Wind Bild fuer Bild ------------------------------
//
// R_SurfaceSpriteFrameUpdate (:186-292 OpenJK, tr_surfacesprites.cpp:196-298 Movie Duels 9 - dieselbe Rechnung)
// setzt den Wind NICHT auf sein Ziel, sondern zieht ihn je Bild nach: ratio = (1 - r_windDampFactor)^(dt/50), und
// curWindSpeed nur, wenn |Ziel - cur| > ratio (:276-279). Bei 8 ms je Bild ist ratio ~0,983 - ein Wind unter ~49
// (targetspeed = Wind * 0,02 < ratio) laesst curWindSpeed auf 0, die Halme neigen sich dann im Spiel gar nicht
// (ssWind nur bei curWindSpeed > 0,001, :382); darueber bleibt curWindSpeed knapp ratio unter dem Ziel. Ab Wind 50
// (targetspeed >= 1) kommen Boeen: gustLeft = Q_flrand(0,75, 1,5) hebt das Ziel, faellt um 1/2500 je ms, die naechste
// nach curWindGust * 1000 * Q_flrand(1, 4) ms (:202-235).
struct WindStand {
    int letzteZeit = 0;            // lastSSUpdateTime (startet mit 0)
    float tempo = 0.0F;            // curWindSpeed
    float boe = 5.0F;              // curWindGust
    int naechsteBoe = 0;           // nextGustTime
    float boeRest = 0.0F;          // gustLeft
    float grasWind[3]{};           // curWindGrassDir
    float blasWind[3]{};           // curWindBlowVect
    // Q_flrand: im Spiel teilt sich der Renderer holdrand mit den Wetterteilchen (tr_WorldEffects.cpp) - die Folge ist
    // nicht nachzurechnen. Die Vorschau zieht wie bei den anderen Effekten aus einer festen Saat (der Anfang von holdrand
    // in q_math.c:223), damit das Spulen dieselben Boeen zeigt.
    std::uint32_t zufall = 0x89abcdefU;
};

// Ein Bild: zeitMs = backEnd.refdef.time, tempo/richtung = R_GetWindSpeed/R_GetWindVector (mGlobalWindSpeed,
// mGlobalWindDirection). Gleiche Zeit wie das letzte Bild: nichts (:115).
void windBild(WindStand& s, int zeitMs, float tempo, const float richtung[3]) noexcept;

// Der Wind des Standes in r (curWindSpeed, curWindGrassDir, curWindBlowVect).
void windAus(const WindStand& s, Rahmen& r) noexcept;

// Der Stand zur Zeit zeitMs ohne Gedaechtnis aus der Zeit: die Bilder liegen im Raster von com_maxfps 125 (8 ms) ab 0,
// dazu ein Bild bei zeitMs selbst. Gleiche Zeit und gleicher Wind geben denselben Stand, egal woher die Zeitleiste
// kommt. Zwischenstaende alle 1024 Bilder, damit ein Sprung zurueck nicht von 0 an rechnet.
class WindVerlauf {
public:
    const WindStand& zu(int zeitMs, float tempo, const float richtung[3]);
    [[nodiscard]] int bilderGerechnet() const noexcept { return gerechnet_; }

private:
    static constexpr int kMarke = 1024;
    float tempo_ = -1.0F;
    float richtung_[3]{};
    std::vector<WindStand> marken_;   // Stand nach Bild kMarke * i
    WindStand stand_;                 // Stand nach Bild schritt_ (Zeit 8 * schritt_)
    int schritt_ = 0;
    WindStand ergebnis_;
    int gerechnet_ = 0;               // Bilder insgesamt gerechnet (Selbsttest)
};

// Ein Viereck wie SQuickSprite.Add: Ecken unten rechts, oben rechts,
// oben links, unten links (Texturkoordinaten (1,1) (1,0) (0,0) (0,1),
// tr_quicksprite.cpp:38), Farbe (licht, licht, licht, alpha).
struct Quad {
    float ecke[4][3]{};
    std::uint8_t licht = 255;
    std::uint8_t alpha = 255;
};

// Ein moeglicher Halm eines Dreiecks (vertical, flattened, oriented):
// alles, was NICHT von der Sicht abhaengt. Welche davon gezeichnet werden,
// entscheidet der Abstand (alpha) in jedem Bild - genau wie im Spiel, nur
// ohne die Zufallstabelle in jedem Bild neu zu durchlaufen.
struct Kandidat {
    float p[3]{};          // curpoint
    float s = 0.0F;        // fa*|v1|^2 + fb*|v2|^2 + fc*|v3|^2 (fuer alphapos)
    float zufallFade = 0.0F;   // randomchart[randomindex] fuer thisspritesfadestart
    float breite = 0.0F;   // width mit Vorzeichen (vor ssFadescale)
    float hoehe = 0.0F;
    float schief[2]{};     // skew (ssVertskew)
    float licht = 0.0F;    // l1*fa + l2*fb + l3*fc
    std::uint8_t rechts = 0;   // rightvectorcount
};

// Die Schleife von RB_DrawVerticalSurfaceSprites (:631-859) bzw.
// RB_DrawOrientedSurfaceSprites (:981-1113) fuer EIN Dreieck, ohne Sicht.
// Haengt an die Liste an; 0 Kandidaten, wenn die Normalen nicht passen.
void kandidaten(const SurfaceSprite& ss, const Ecke e[3], std::vector<Kandidat>& aus);

// Der Rest derselben Schleife fuer ein Bild: alpha aus dem Abstand,
// ssFadescale, additives Licht, und das Viereck (RB_VerticalSurfaceSprite
// :342 / RB_OrientedSurfaceSprite :845).
void zeichneKandidaten(const SurfaceSprite& ss, const Kandidat* k, std::size_t n, const Rahmen& r, bool additiv,
                       std::vector<Quad>& aus);

// RB_DrawEffectSurfaceSprites (:1203) fuer EIN Dreieck - die Stellen
// wandern mit der Zeit, deshalb in jedem Bild ganz.
void effektDreieck(const SurfaceSprite& ss, const Ecke e[3], const Rahmen& r, bool additiv, std::vector<Quad>& aus);

// Alles fuer ein Dreieck, wie RB_DrawSurfaceSprites (:1492) verteilt.
void dreieck(const SurfaceSprite& ss, const Ecke e[3], const Rahmen& r, bool additiv, std::vector<Quad>& aus);

// Wie weit die Bilder einer Stufe hoechstens reichen: cutdist (:574).
[[nodiscard]] inline float reichweite(const SurfaceSprite& ss, const Rahmen& r) noexcept {
    return ss.fadeMax * r.reichweite;
}

// Zeichnet die Engine die Stufe ueberhaupt als Bilder? RB_StageIteratorGeneric
// fragt nur die Stufen 1 .. numUnfoggedPasses-1 (tr_shade.cpp:2149 MD) -
// eine surfaceSprites-Stufe an Platz 0 wird weder als Schicht noch als
// Bilder gezeichnet. weatherfx nur, wenn es regnet (:1256).
[[nodiscard]] bool stufeZeichnet(const SurfaceSprite& ss, std::size_t stufenNr, float wetter) noexcept;

// --- Patches: die Dreiecke, auf denen die Engine die Halme verteilt ---------
//
// Die Stellen der Halme haengen an den Ecken jedes Dreiecks. Auf einer
// gebogenen Flaeche (Patch) sind das NICHT die Dreiecke, mit denen behaved
// die Flaeche zeichnet, sondern die der Engine: R_SubdividePatchToGrid
// (tr_curve.cpp, beim Laden, r_subdivisions 4) und in jedem Bild
// RB_SurfaceGrid (tr_surface.cpp:1523 MD), das je nach Abstand Zeilen und
// Spalten weglaesst (LodErrorForVolume, r_lodCurveError 250). Movie Duels'
// rd-vanilla naeht Patches NICHT aneinander (kein R_StitchAllPatches).
struct PatchPunkt {
    float xyz[3]{};
    float normal[3]{};
    std::uint8_t farbe[4]{};   // color[0] (die erste Lichtstufe)
};

struct PatchGitter {
    int breite = 0;
    int hoehe = 0;
    std::vector<PatchPunkt> punkte;   // [zeile * breite + spalte] wie srfGridMesh_t::verts
    std::vector<float> fehlerBreite;  // widthLodError
    std::vector<float> fehlerHoehe;   // heightLodError
    float lodMitte[3]{};              // lodOrigin (ParseMesh: Mitte von lightmapVecs[0..1])
    float lodRadius = 0.0F;
    float mins[3]{};                  // meshBounds
    float maxs[3]{};
};

// R_SubdividePatchToGrid (tr_curve.cpp:292 MD). `punkte`: breite x hoehe
// Kontrollpunkte, zeilenweise wie im .bsp.
[[nodiscard]] PatchGitter unterteilePatch(int breite, int hoehe, const PatchPunkt* punkte,
                                          float subdivisions = 4.0F);

// RB_SurfaceGrid (tr_surface.cpp:1523 MD): die benutzten Spalten und Zeilen
// fuer die Sicht `auge`/`vorn` (viewParms.ori.origin, axis[0]).
void gitterLod(const PatchGitter& g, const float auge[3], const float vorn[3], std::vector<int>& spalten,
               std::vector<int>& zeilen, float lodCurveError = 250.0F);

// Die Dreiecke daraus in der Reihenfolge von RB_SurfaceGrid (v2 v3 v1,
// v1 v3 v4 je Zelle), je drei Ecken.
void gitterDreiecke(const PatchGitter& g, const std::vector<int>& spalten, const std::vector<int>& zeilen,
                    std::vector<Ecke>& aus);

}  // namespace bhed::gras
