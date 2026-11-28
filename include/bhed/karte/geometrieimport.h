// geometrieimport.h - Karten-Editor, Stufe 9 Punkt 2: Geometrie zu Brushes
// (eigene Funktion, nicht in NetRadiant-Custom).
//
// Portiert aus q3map2 (NRC 20260114, tools/quake3/q3map2): die Regeln von brush.cpp
// (CreateBrushWindings: jede Ebene ein Kasten-Polygon, an allen anderen beschnitten;
// leere Seiten fallen weg) und facebsp.cpp (SelectSplitPlaneNum: Teilerwahl nach
// Splits und Gleichgewicht) - die Rechnung selbst ist neu geschrieben.
//
//   Copyright (C) 1999-2006 Id Software, Inc. and contributors.
//   This program is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free Software
//   Foundation; either version 2 of the License, or (at your option) any later
//   version (LICENSE).
//
// Ablauf: netzLesen (obj, fbx, glb/gltf ueber assimp 6.0.2, BSD-3, liegt fuer q3map2 schon
// im Baum) liefert Teile (je Netz und Knoten, Lage eingerechnet, Y-oben auf Z-oben, Skala).
// teilUmwandeln macht aus einem Teil Brushes:
//   - geschlossenes Netz: ein BSP aus den Dreiecksebenen (gleiche Ebenen zusammengefasst =
//     planare Flaechen in einer Brush-Seite); jedes feste Blatt ist ein konvexer Brush
//     (die konvexe Zerlegung). Seiten auf einer Netz-Flaeche bekommen deren Material und
//     die UV als Texturmatrix (drei Punkte und ihre st), alle anderen (verdeckt, innen)
//     caulk.
//   - offenes Netz (Deko, Flaechen): jede planare Flaeche als dünnes Prisma nach hinten,
//     Rueckseite und Raender caulk.
//   - kleine oder offene Teile werden detail.
//   - Modell+Clip: das Netz bleibt ein Modell (misc_model), dazu Clip-Brushes aus derselben
//     Zerlegung (geschlossen) bzw. der konvexen Huelle (offen).
//   - Auto: Brushes, wenn geschlossen und hoechstens maxPinsel Stueck, sonst Modell+Clip.
#ifndef BHED_KARTE_GEOMETRIEIMPORT_H
#define BHED_KARTE_GEOMETRIEIMPORT_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bhed::karte {

struct ImportPunkt {
    double x = 0, y = 0, z = 0;
};

struct ImportTeil {
    std::string name;
    std::string material;        // der Name der Textur (diffuse), wenn das Material eine hat, sonst der des Materials
    std::string materialName;    // OBJBRUSH: immer der Name des Materials (usemtl, glTF material.name)
    std::vector<ImportPunkt> punkte;
    std::vector<std::array<double, 2>> uv;           // je Punkt (st: s nach rechts, t nach unten)
    std::vector<std::array<std::uint32_t, 3>> dreiecke;
    bool hatUv = false;
    // Stufe 9 Punkt 3: die Textur des Materials (diffuse) - Name wie in der Datei, die Bytes
    // (eingebettet in .glb/.fbx, oder neben der Datei gelesen: netzLesenDatei) und die Endung
    std::string textur;
    std::string texturDaten;
    std::string texturEndung;
    // rc610 MODOBJ (md3PaketAusModell): ein Shader, den es im Spiel schon gibt (Skript) - die .md3 nennt ihn so,
    // ohne Bild und ohne Eintrag im Shader-Skript des Pakets; und die Normalen des Modells (leer: aus den Dreiecken)
    std::string shaderFest;
    std::vector<ImportPunkt> normalen;
    // ASEB (nachKoerpern): je Dreieck der Shader seiner Modellflaeche - ein Koerper aus mehreren Flaechen (leer: alle wie der Teil)
    std::vector<std::string> dreieckShader;
    // OBJBRUSH (importBilder): der Shader, unter dem das Bild dieses Teils (texturDaten) im Import-Ordner liegt - Brush-Seiten und
    // die Modell+Clip-.obj nennen ihn statt Vorsatz + Material (leer: kein eigenes Bild)
    std::string bildShader;
};

struct ImportNetz {
    std::vector<ImportTeil> teile;
};

struct NetzOptionen {
    double skala = 1.0;
    bool yOben = true;   // Blender/glTF: Y oben -> Q3: Z oben
    // CW-IMPORT Punkt 2 (Clone-Wars-Kette): eigene Achsen statt yOben - die Q3-Achse i ist vorzeichen[i] * Achse achse[i] der Datei
    // (0 x, 1 y, 2 z); eine Spiegelung (Determinante < 0) dreht den Umlauf wie eine gespiegelte Lage im Knoten
    bool achsenGesetzt = false;
    std::array<int, 3> achse{0, 1, 2};
    std::array<int, 3> vorzeichen{1, 1, 1};
    bool umdrehen = false;   // Umlauf und damit die Normalen umdrehen (Modelle, deren Dreiecke andersherum laufen, z. B. Empire at War)
};

// CW-IMPORT Punkt 2: die Vorlagen des Import-Dialogs. Heute = wie bisher (yOben aus dem Dialog, Skala unveraendert, ab Werk gewaehlt).
enum class AchsVorlage : int { Heute = 0, Battlefield3, Battlefront2, Source, Eigene };
inline constexpr int kAchsVorlagen = 5;
struct AchsWerte {
    bool achsenGesetzt = false;
    std::array<int, 3> achse{0, 1, 2};
    std::array<int, 3> vorzeichen{1, 1, 1};
    double skala = 1.0;          // nur mit skalaSetzen
    bool skalaSetzen = false;
};
// Battlefield 3 / Y oben: (x, -z, y) wie yOben; Battlefront 2 / Z oben: wie sie sind; Source/GMod: Z oben, Skala 64 / 72 (die
// Spielfigur: Source SDK 2013 src/game/shared/gamerules.cpp:47-61 g_DefaultViewVectors VEC_HULL_MAX (16, 16, 72), Jedi Academy
// -24 ... 40 = 64 - bg_public.h:51-52); Eigene: die Achsen des Dialogs
[[nodiscard]] AchsWerte achsVorlage(AchsVorlage v);
// +1 Drehung, -1 Spiegelung (Vorzeichen der Permutation mal der Vorzeichen)
[[nodiscard]] int achsDeterminante(const std::array<int, 3>& achse, const std::array<int, 3>& vorzeichen);
// Umlauf (und Normalen) eines Netzes umdrehen
void umlaufUmdrehen(ImportNetz& n);
// OBJBRUSH: laufen die Dreiecke verkehrt herum? +1 richtig (von aussen gegen den Uhrzeiger), -1 verkehrt, 0 nicht zu sagen.
// Geschlossene Teile: das Vorzeichen ihres Volumens. Offene Teile: die waagerechten Flaechen - bei einer Karte ueberwiegen die
// Boeden, und Boeden zeigen nach oben (Decken fehlen oft ganz). Aus einem Spiel geholte Karten (3D Ripper DX) laufen verkehrt herum.
[[nodiscard]] int umlaufRichtung(const ImportNetz& n);

// endung: "obj", "fbx", "glb", "gltf" (klein). false mit Grund, wenn nichts lesbar ist.
[[nodiscard]] bool netzLesen(const std::string& bytes, const std::string& endung, const NetzOptionen& o, ImportNetz& out,
                             std::string* fehler = nullptr);

struct ImportSeite {
    std::array<ImportPunkt, 3> p;    // Ebenenpunkte wie in der .map (Normale = (p2-p0) x (p1-p0))
    std::array<ImportPunkt, 3> st;   // Texturkoordinaten der drei Punkte (nur mit uvGesetzt)
    bool uvGesetzt = false;
    std::string shader;
};

struct ImportPinsel {
    std::vector<ImportSeite> seiten;
    bool detail = false;
};

enum class TeilArt { Auto, Pinsel, ModellClip };

// OBJBRUSH: die Umgebung eines Teils - die gerichteten Kanten aller Dreiecke des ganzen Netzes (Lage auf 1/1000 wie beim
// Verschweissen) mit der Normalen ihres Dreiecks. Damit kennt ein Prisma den Nachbarn jenseits seiner Kante, auch wenn er zu einem
// anderen Teil gehoert (assimp trennt je Material).
struct ImportWindung;   // OBJBRUSH2: die Windungszahl des ganzen Netzes (ein Baum, geometrieimport.cpp)
struct ImportUmgebung {
    std::map<std::array<long long, 6>, std::vector<std::array<double, 3>>> kanten;
    // OBJBRUSH2: die Dreiecke der geschlossenen Teile fuer die Windungszahl - liegt eine Zelle eines Teils ganz im Volumen anderer Teile
    // (ein Bolzen im Rumpf), bekommt sie keinen Brush. Offene Teile umschliessen kein sicheres Volumen (eine Stadt: Loecher).
    std::shared_ptr<const ImportWindung> windung;
};
[[nodiscard]] std::shared_ptr<const ImportUmgebung> importUmgebung(const ImportNetz& n);

struct ZerlegOptionen {
    // die Umgebung fuer die Gehrung der Prismen an Aussenkanten (nullptr: jede Seite senkrecht zur Flaeche, wie bisher)
    std::shared_ptr<const ImportUmgebung> umgebung;
    std::string caulk = "textures/system/caulk";
    std::string clip = "textures/system/clip";
    std::string shaderVorsatz = "textures/";   // + Material (ohne Endung, Kleinbuchstaben)
    std::string ohneMaterial = "textures/system/caulk";
    double dicke = 8.0;            // Prisma fuer offene Flaechen
    double detailGroesse = 64.0;   // Teile, deren groesste Kante kleiner ist, werden detail
    std::size_t maxPinsel = 256;   // Auto: mehr Brushes -> Modell+Clip
    // OBJBRUSH2: Volumen fuellen - die Teile werden in Zellen geteilt, die das Netz umschliesst (ein Brush je Zelle, Flaechen im Inneren
    // ohne Brush); nur was kein Volumen umschliesst, wird ein Prisma. false: wie bis rc613 (offene Teile: je Flaeche ein Prisma)
    bool volumen = true;
    // OBJBRUSH3 T2a: mit volumen - ebene, konvexe Oeffnungen eines offenen Teils (ein Rand aus Kanten mit nur einem Dreieck, alle Punkte
    // in einer Ebene) bekommen einen unsichtbaren Deckel (caulk), damit das Volumen dahinter gefuellt wird; nur wenn das nicht mehr
    // Brushes ergibt und keine Flaeche dadurch verdeckt wird, die vorher von aussen zu sehen war. false: ohne Deckel
    bool deckel = true;
    // OBJBRUSH3 T2b "Simplify curved surfaces": groesste Abweichung in Einheiten (0: genau, ab Werk). Mit volumen und mehr als 0 wird ein
    // offener Teil vorher vereinfacht (vereinfachen in geometrieimport.cpp): gekruemmte Flaechen bekommen weniger, groessere Dreiecke und
    // damit weniger Brushes; kein Punkt der neuen Flaeche liegt weiter als naeherung vom Netz, Raender, Naehte und Atlasgrenzen bleiben.
    double naeherung = 0.0;
};
// OBJBRUSH3 T2b: die Stufen der Abweichung im Fenster (Einheiten; 0 = genau)
inline constexpr double kNaeherungStufen[] = {0.0, 1.0, 2.0, 4.0, 8.0};

struct TeilErgebnis {
    TeilArt art = TeilArt::Pinsel;   // was tatsaechlich gewaehlt wurde (nie Auto)
    bool geschlossen = false;
    bool detail = false;
    std::size_t dreiecke = 0;
    std::size_t ebenen = 0;          // verschiedene Ebenen (planare Flaechen)
    std::vector<ImportPinsel> pinsel;   // Pinsel: die Geometrie; Modell+Clip: die Clip-Brushes
    // OBJBRUSH2 (Volumen fuellen): feste Zellen, davon ausgelaufen (nicht umschlossen), in anderen Teilen, verworfene Splitter, Brushes
    // aus Zellen schmaler als 1, Prismen statt Zellen gewaehlt (gekruemmte offene Flaeche)
    struct Zellen {
        std::size_t fest = 0, ausgelaufen = 0, inAnderen = 0, verworfen = 0, splitter = 0;
        bool prismenGewaehlt = false;
        // OBJBRUSH3 T2a: Raender (Schleifen aus Kanten mit nur einem Dreieck), davon eben und konvex (Deckel moeglich), Deckel genommen;
        // warum nicht: 1 mehr Brushes, 2 eine vorher sichtbare Flaeche waere verdeckt, 3 eine sichtbare Seite laege ueber dem Deckel
        std::size_t raender = 0, ebenKonvex = 0, deckel = 0;
        int deckelNicht = 0;
        // OBJBRUSH3 T2b: Dreiecke nach dem Vereinfachen (0: nicht vereinfacht)
        std::size_t naeherungDreiecke = 0;
        // OBJBRUSH5: Brushes, die der Editor nicht anlegen kann (weggelassen - importEinfuegen verwarf sie bisher wortlos), Splitter, die
        // erst verdickt anzulegen sind, und strukturelle, denen q3map2 weniger als 4 Seiten laesst (detail, wie q3map2 sie selbst macht)
        std::size_t unbaubar = 0, verdickt = 0, q3detail = 0;
        // OBJBRUSH7: Brushes, die in der .map eine Seite verloeren (eine andere hat fast dieselbe Normale) und darum geteilt wurden
        std::size_t geteilt = 0;
    } zellen;
};

[[nodiscard]] bool teilGeschlossen(const ImportTeil& t);
// ASEB: die Flaechen eines Modells (je Shader ein Teil, netzVonModell) zu Koerpern - je Zusammenhang (Punkte gleicher Lage) ein
// Teil mit dreieckShader. Ein Kasten mit zwei Materialien (3ds-Max-Multimaterial) bleibt so ein geschlossener Koerper und wird
// Brushes statt zweier offener Flaechen. Name: Nummer und haeufigster Shader, shaderFest = dieser.
[[nodiscard]] ImportNetz nachKoerpern(const ImportNetz& n);
// Ein Shader, den eine Brush-Seite im .map tragen kann: beginnt mit "textures/" (gross/klein egal) und hat einen Namen danach
[[nodiscard]] bool shaderUnterTextures(const std::string& shader);
// Auto: geschlossen, hoechstens maxPinsel Brushes und alle Shader unter textures/ -> Pinsel, sonst Modell+Clip
[[nodiscard]] TeilErgebnis teilUmwandeln(const ImportTeil& t, TeilArt wahl, const ZerlegOptionen& o);

class Karte;

// Einfuegen (eine Undo-Stufe "importGeometry"): alle Brushes in den worldspawn (gewaehlt,
// detail wie berechnet, Texturmatrix aus den drei st-Punkten - texdefAusSt, im Format der
// Karte), und wenn ein Teil Modell+Clip ist, ein misc_model mit modellPfad (leer: keins).
// ASEB: ersetzt = misc_model, die "In Brushes umwandeln" zu diesen Brushes macht - in derselben Undo-Stufe entfernt.
struct EinfuegeErgebnis {
    std::size_t pinsel = 0;
    std::size_t modelle = 0;
    std::size_t ersetzt = 0;
};
class Entitaet;
// CW-IMPORT Punkt 6: clipEbene >= 0 - die Clip-Brushes der Modell+Clip-Teile kommen in diese Ebene (Collision, nur mit dem Pruefprofil
// Clone-Wars-Kette); -1 wie bisher die aktuelle Ebene
// OBJBRUSH: groessen - Breite und Hoehe der Bilder je Shader, die der Import gerade erst in den Import-Ordner legt (importBilder);
// die Karte kennt sie noch nicht (ihr Suchpfad wird erst danach neu gelesen) und naehme sonst das Ersatzbild 64 x 64
using BildGroessen = std::map<std::string, std::pair<std::size_t, std::size_t>>;
EinfuegeErgebnis importEinfuegen(Karte& k, const std::vector<TeilErgebnis>& teile, const std::string& modellPfad,
                                 const std::vector<const Entitaet*>& ersetzt = {}, int clipEbene = -1, const BildGroessen* groessen = nullptr);

// Die Modell+Clip-Teile als .obj (Y oben: Q3 (x, y, z) als (x, z, -y), usemtl = Shader, vt = s, 1 - t) - so liest
// q3map2 (assimp) das misc_model und nimmt die Shader der Brushes.
[[nodiscard]] std::string modellObj(const std::vector<const ImportTeil*>& teile, const ZerlegOptionen& o);

// Stufe 9 Punkt 3: aus einer Datei lesen - wie netzLesen, dazu die Texturen neben der Datei
// (.mtl einer .obj, externe Bilder einer .fbx/.gltf) in texturDaten.
[[nodiscard]] bool netzLesenDatei(const std::string& pfad, const NetzOptionen& o, ImportNetz& out, std::string* fehler = nullptr);

// Stufe 9 Punkt 10 (Blender hin und zurueck): ein Netz als .glb (glTF 2.0 binaer: je Teil ein
// Knoten mit Netz, POSITION/TEXCOORD_0/Indizes, ein Material je Teil mit dem Namen) - mit yOben
// in Y-oben-Koordinaten (Q3 x, y, z -> glTF x, z, -y), wie netzLesen es wieder umrechnet.
[[nodiscard]] std::string glbSchreiben(const ImportNetz& n, bool yOben);

// Der Shadername eines Materials: Vorsatz + Name ohne Pfad und Endung, klein, nur [a-z0-9_/-].
[[nodiscard]] std::string materialShader(const std::string& material, const ZerlegOptionen& o);
// Der Shader eines Teils (Brush-Seiten, usemtl der Modell+Clip-.obj): shaderFest, wenn gesetzt (ASEB: ein Modell, wie q3map2 es
// einbackt - netzVonModell), dann bildShader (OBJBRUSH: das Bild der Datei), sonst materialShader bzw. ohneMaterial.
[[nodiscard]] std::string teilShader(const ImportTeil& t, const ZerlegOptionen& o);

// OBJBRUSH: die Bilder, die eine Datei mitbringt (texturDaten: .mtl einer .obj, eingebettet in .glb/.fbx), als Texturen der Brushes
// und des Modell+Clip-Modells. Bis dahin kam beim Import als Brushes kein Bild an - die Seiten zeigten "shader not found".
//   Shader    <Vorsatz><stamm>/<bildname> (klein, [a-z0-9_-]; je Datei ein Ordner: zwei Importe mit einem "Tex_1.png" stoeren
//             sich nicht); das Bild liegt als <Shader>.<endung> im Import-Ordner - Editor, q3map2 und Spiel finden es am Namen
//   Ausschnitt  liegt ein Dreieck auf Bildpunkten mit Alpha unter 128 (Gitter, Zaun), traegt es den Shader <Shader>_a mit einem
//             Eintrag im Skript shaders/<stamm>_import.shader: alphaFunc GE128 und Lightmap, surfaceparm alphashadow und trans
//             (ohne Eintrag zeichnete das Spiel die Loecher zu). Alle anderen Dreiecke desselben Bilds bleiben beim Bild ohne
//             Skript - ein Atlas hat fast immer irgendwo ein Feld mit Loechern, der Boden daneben soll deckend bleiben.
struct ImportBild {
    std::string name;      // Bildname ohne Endung, bereinigt
    std::string endung;
    std::string inhalt;    // die Bytes der Datei
    std::string shader;    // importBilderBenennen
    std::string pfad;      // relativ zum Import-Ordner, mit '/'
    std::size_t breite = 0, hoehe = 0;   // 0: das Bild liess sich nicht lesen
    bool alpha = false;        // Bildpunkte mit Alpha unter 255
    bool ausschnitt = false;   // ein Dreieck nutzt Bildpunkte mit Alpha unter 128
    std::vector<std::size_t> teile;   // die Teile des Netzes mit diesem Bild
    // je Teil (wie teile): je Dreieck, ob es auf durchsichtigen Bildpunkten liegt (leer: keines) - diese tragen <shader>_a
    std::vector<std::vector<char>> dreieckAusschnitt;
};
struct ImportBilder {
    std::string stamm;
    std::vector<ImportBild> bilder;
    std::string skriptPfad;   // leer: kein Skript noetig
    std::string skript;
    [[nodiscard]] BildGroessen groessen() const;
};
// Liest die Bilder (Groesse, Alpha) und benennt sie; setzt bildShader der Teile. stamm: der Dateiname ohne Endung.
[[nodiscard]] ImportBilder importBilder(ImportNetz& netz, const std::string& stamm, const ZerlegOptionen& o);
// Nur neu benennen (der Vorsatz hat sich geaendert): Shader, Pfade, Skript, bildShader der Teile
void importBilderBenennen(ImportNetz& netz, ImportBilder& b, const ZerlegOptionen& o);

}  // namespace bhed::karte

#endif
